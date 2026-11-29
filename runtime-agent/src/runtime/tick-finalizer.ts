import { createHash } from "node:crypto";

import pino from "pino";

import { RuntimeAuditLogger } from "../audit/runtime-audit.js";
import type { ControlPlaneGateway } from "../control-plane/client.js";
import { compileDispatchRequest } from "../planner/dispatch.js";
import type {
  BatchDispatchResponse,
  LoadedScenario,
  Proposal,
  ReviewDecision,
  RuntimeSnapshot,
} from "../schemas/runtime.js";
import { CommandGate, type RuntimeCommandLedgerEntry } from "./command-gate.js";
import {
  buildOodaTrace,
  summarizeOodaTraceForLog,
  type OodaTraceRecord,
} from "./ooda-trace.js";

// ---------------------------------------------------------------------------
// Tick record
// ---------------------------------------------------------------------------

/**
 * Immutable snapshot of a completed tick, stored in the session's
 * tick-history ring-buffer for the frontend inspection API.
 */
export type TickRecord = {
  tickId: number;
  snapshot: RuntimeSnapshot;
  proposals: Proposal[];
  reviewDecision: ReviewDecision;
  dispatchResult: BatchDispatchResponse;
  oodaTrace?: OodaTraceRecord;
};

export const MAX_TICK_HISTORY_ENTRIES = 60;

/**
 * Keep UI/audit tick history useful without retaining the repeated runtime
 * action catalogs carried by every live platform snapshot.
 */
export function appendTickHistory(
  history: Map<number, TickRecord>,
  record: TickRecord,
): void {
  history.set(record.tickId, {
    ...record,
    snapshot: compactSnapshotForTickHistory(record.snapshot),
  });
  while (history.size > MAX_TICK_HISTORY_ENTRIES) {
    const firstTick = Math.min(...history.keys());
    history.delete(firstTick);
  }
}

export function compactSnapshotForTickHistory(snapshot: RuntimeSnapshot): RuntimeSnapshot {
  return {
    ...snapshot,
    platforms: snapshot.platforms.map((platform) => {
      const {
        runtimeActions: _runtimeActions,
        actionCatalog: _actionCatalog,
        actions: _actions,
        ...compact
      } = platform;
      return compact;
    }),
  };
}

// ---------------------------------------------------------------------------
// TickFinalizer
// ---------------------------------------------------------------------------

/**
 * Shared post-decision pipeline used by both the legacy
 * (StagedPipelineStrategy) and hybrid (HybridAccelerationStrategy) tick
 * paths.
 *
 * All external dependencies are injected via the constructor; no hardcoded
 * configuration or side-channel data.
 */
export class TickFinalizer {
  #controlPlane: ControlPlaneGateway;
  #audit: RuntimeAuditLogger;
  #commandGate: CommandGate;
  #logger: pino.Logger;

  constructor(input: {
    controlPlane: ControlPlaneGateway;
    audit: RuntimeAuditLogger;
    commandGate: CommandGate;
    logger: pino.Logger;
  }) {
    this.#controlPlane = input.controlPlane;
    this.#audit = input.audit;
    this.#commandGate = input.commandGate;
    this.#logger = input.logger;
  }

  // -----------------------------------------------------------------------
  // finalize
  // -----------------------------------------------------------------------

  /**
   * Execute the full post-decision pipeline:
   *
   *   1. Log proposals (logger.info + push a decision_proposed event).
   *   2. Apply the command gate (dedup) to the raw review decision.
   *   3. Log the post-gate review decision.
   *   4. Compile a dispatch request and send it to the control plane.
   *   5. Update the command ledger from dispatch results.
   *   6. Log dispatch results.
   *   7. Audit the tick on the control plane.
   *   8. Write a local file audit entry.
   *   9. Update the session's `lastDispatch` timestamp.
   *  10. Invoke the optional cadence-update callback.
   *  11. Record the tick in the session's tick-history ring-buffer.
   */
  async finalize(input: {
    recordSig: string;
    tickId: number;
    workflow: string;
    snapshot: RuntimeSnapshot;
    proposals: Proposal[];
    rawReviewDecision: ReviewDecision;
    scenario: LoadedScenario;

    /**
     * Human-readable label used in log messages, e.g.
     * `"tick"` for the legacy path or `"hybrid fast"` for the fast lane.
     */
    logLabel: string;

    /**
     * Stage name keyspace.  The proposal, review, and dispatch stages are
     * logged as `${stageDesignator}proposal` /
     * `${stageDesignator}review` / `${stageDesignator}dispatch`.
     *
     * Legacy: `""`   (yields "proposal", "review", "dispatch")
     * Hybrid: `"hybrid_fast_"` (yields "hybrid_fast_proposal", …)
     */
    stageDesignator: string;

    /**
     * Extra fields merged into the `decision_proposed`,
     * `decision_reviewed`, and `decision_dispatched` event payloads.
     * Typically `{ architecture, lane?, planId? }`.
     */
    extraEventPayload: Record<string, unknown>;

    /**
     * Populated `controlPlaneTrace` object sent to `auditTick`.
     */
    controlPlaneTrace: Record<string, unknown>;

    /**
     * Function that extracts a human-readable name from a command,
     * used in the proposals and dispatch log messages.  The legacy path
     * uses `command.name` while the hybrid path uses
     * `String(command.payload.action ?? command.name)`.
     */
    commandNameFn: (command: Record<string, unknown>) => string;

    // --- Session mutable state ---
    commandLedger: Map<string, RuntimeCommandLedgerEntry>;
    commandIdToLedgerKey: Map<string, string>;
    tickHistory: Map<number, TickRecord>;
    lastDispatch: string | null;

    // --- Callbacks ---
    pushEvent: (
      eventId: string,
      type: string,
      tickId: number,
      simTime: number,
      payload: Record<string, unknown>,
    ) => void;
    onUpdateCadence?: () => void;
    /** MIR-162: write command.ack facts */
    blackboard?: import("./blackboard.js").InMemoryBlackboard;
    /**
     * Some background lanes, such as the TODO scheduler, reuse the same
     * dispatch/audit path without owning the foreground tick-history slot.
     */
    recordTickHistory?: boolean;
  }): Promise<BatchDispatchResponse> {
    const {
      recordSig,
      tickId,
      workflow,
      snapshot,
      proposals,
      rawReviewDecision,
      scenario,
      logLabel,
      stageDesignator,
      extraEventPayload,
      controlPlaneTrace,
      commandNameFn,
      commandLedger,
      commandIdToLedgerKey,
      tickHistory,
      lastDispatch,
      pushEvent,
      onUpdateCadence,
      blackboard,
      recordTickHistory = true,
    } = input;

    // ---- Step 1: log proposals --------------------------------
    this.#logger.info(
      {
        recordSig,
        tickId,
        stage: `${stageDesignator}proposal`,
        agents: proposals.map((proposal) => proposal.agentId),
        artifacts: proposals.flatMap((proposal) => {
          const artifacts = proposal.artifacts as
            | Array<Record<string, unknown>>
            | undefined;
          return (artifacts ?? []).map(
            (artifact) => String(artifact.type ?? "artifact"),
          );
        }),
        commands: proposals.flatMap((proposal) => {
          const commands = proposal.commands as
            | Array<Record<string, unknown>>
            | undefined;
          return (commands ?? []).map((command) => commandNameFn(command));
        }),
      },
      `runtime ${logLabel} proposals`,
    );
    pushEvent(
      `evt_decision_proposed_${recordSig}_${tickId}`,
      "decision_proposed",
      tickId,
      snapshot.simTime,
      {
        ...extraEventPayload,
        proposalCount: proposals.length,
        agents: proposals.map((proposal) => String(proposal.agentId ?? "")),
        artifacts: proposals.flatMap((proposal) => {
          const artifacts = proposal.artifacts as
            | Array<Record<string, unknown>>
            | undefined;
          return (artifacts ?? []).map(
            (artifact) => String(artifact.type ?? "artifact"),
          );
        }),
        commands: proposals.flatMap((proposal) => {
          const commands = proposal.commands as
            | Array<Record<string, unknown>>
            | undefined;
          return (commands ?? []).map((command) => commandNameFn(command));
        }),
      },
    );

    // ---- MIR-162: write command.intent facts before gate ---------
    if (blackboard) {
      for (const cmd of rawReviewDecision.approvedCommands) {
        blackboard.write(
          "command",
          `intent_${cmd.commandId}`,
          {
            commandId: cmd.commandId,
            action: (cmd.payload as Record<string, unknown>).action ?? cmd.name,
            agentId: (cmd.payload as Record<string, unknown>).agent_id ?? cmd.actor.actorId,
            status: "intent",
          },
          { agentId: "runtime" },
        );
      }
    }

    // ---- Step 2: apply command gate ----------------------------
    const reviewDecision = this.#commandGate.apply({
      ledger: commandLedger,
      keyMap: commandIdToLedgerKey,
      reviewDecision: rawReviewDecision,
      tickId,
      onSuppress: (suppressed) => {
        this.#logger.info(
          { recordSig, tickId, suppressed },
          "runtime command gate suppressed duplicate commands",
        );
        pushEvent(
          `evt_decision_command_suppressed_${recordSig}_${tickId}`,
          "decision_command_suppressed",
          tickId,
          snapshot.simTime,
          { suppressed },
        );
      },
    });

    // ---- Step 3: log review ------------------------------------
    this.#logger.info(
      {
        recordSig,
        tickId,
        stage: `${stageDesignator}review`,
        approvedCommands: reviewDecision.approvedCommands.map(
          (command) => command.name,
        ),
        approvedActions: reviewDecision.approvedActions.map(
          (action) => action.type,
        ),
        rejectedActions: reviewDecision.rejectedActions,
        notes: reviewDecision.notes,
      },
      `runtime ${logLabel} review decision`,
    );
    pushEvent(
      `evt_decision_reviewed_${recordSig}_${tickId}`,
      "decision_reviewed",
      tickId,
      snapshot.simTime,
      {
        ...extraEventPayload,
        ...this.#reviewPayload(reviewDecision),
      },
    );

    // ---- Step 4: compile dispatch & send -----------------------
    const dispatchRequest = compileDispatchRequest({
      agents: scenario.agents,
      recordSig,
      reviewDecision,
      snapshot,
    });
    const dispatchResult: BatchDispatchResponse =
      dispatchRequest.commands.length > 0
        ? await this.#controlPlane.dispatchBatch(dispatchRequest)
        : { recordSig, tickId, results: [] };

    const oodaTrace = buildOodaTrace({
      recordSig,
      tickId,
      workflow,
      snapshot,
      proposals,
      rawReviewDecision,
      reviewDecision,
      scenario,
      dispatchRequest,
      dispatchResult,
      architecture: String(extraEventPayload.architecture ?? "unknown"),
      lane: typeof extraEventPayload.lane === "string" ? extraEventPayload.lane : undefined,
    });

    this.#logger.info(
      summarizeOodaTraceForLog(oodaTrace),
      `runtime ${logLabel} ooda trace recorded`,
    );
    for (const diagnostic of oodaTrace.diagnostics) {
      if (diagnostic.severity === "info") continue;
      const level = diagnostic.severity === "error" ? "error" : "warn";
      this.#logger[level](
        {
          traceId: oodaTrace.traceId,
          recordSig,
          tickId,
          code: diagnostic.code,
          details: diagnostic.details,
        },
        diagnostic.message,
      );
    }

    // ---- Step 5: update ledger from dispatch -------------------
    this.#commandGate.updateFromDispatch({
      ledger: commandLedger,
      keyMap: commandIdToLedgerKey,
      results: dispatchResult.results,
    });

    // ---- MIR-162: write command.ack facts to blackboard ---------
    if (blackboard) {
      for (const r of dispatchResult.results) {
        const st = String(r.status ?? "");
        const status = ["accepted", "applied", "ok", "success", "succeeded"].includes(
          st.toLowerCase(),
        )
          ? "accepted"
          : "rejected";
        blackboard.write(
          "command",
          String(r.commandId),
          {
            commandId: r.commandId,
            status,
            handledBy: r.handledBy ?? null,
          },
          { agentId: "runtime" },
        );
      }
    }

    // ---- Step 6: log dispatch ----------------------------------
    this.#logger.info(
      {
        recordSig,
        tickId,
        stage: `${stageDesignator}dispatch`,
        commands: dispatchRequest.commands.map((command) => ({
          commandId: command.commandId,
          name: command.name,
        })),
        results: dispatchResult.results.map((result) => ({
          commandId: result.commandId,
          status: result.status,
          handledBy: result.handledBy,
        })),
      },
      `runtime ${logLabel} dispatch result`,
    );
    pushEvent(
      `evt_decision_dispatched_${recordSig}_${tickId}`,
      "decision_dispatched",
      tickId,
      snapshot.simTime,
      {
        ...extraEventPayload,
        commandCount: dispatchRequest.commands.length,
        results: dispatchResult.results.map((result) => ({
          commandId: result.commandId,
          status: result.status,
          handledBy: result.handledBy,
        })),
      },
    );

    // ---- Step 7: audit to control plane ------------------------
    await this.#controlPlane.auditTick({
      recordSig,
      sessionId: snapshot.sessionId,
      tickId,
      snapshotHash: createHash("sha256")
        .update(JSON.stringify(snapshot))
        .digest("hex"),
      proposals,
      reviewDecision,
      dispatchResult,
      commandResults: dispatchResult.results,
      controlPlaneTrace,
    });

    // ---- Step 8: write file audit ------------------------------
    await this.#audit.write({
      ts: new Date().toISOString(),
      kind: "tick_summary",
      recordSig,
      tickId,
      workflow,
      snapshotRef: snapshot.snapshotRef,
      proposalCount: proposals.length,
      approvedActions: reviewDecision.approvedActions.length,
      approvedCommands: reviewDecision.approvedCommands.length,
      dispatchCount: dispatchResult.results.length,
    });
    await this.#audit.write({
      ts: new Date().toISOString(),
      kind: "ooda_trace",
      ...oodaTrace,
    });

    if (blackboard) {
      blackboard.write(
        "decisionTrace",
        oodaTrace.traceId,
        oodaTrace,
        { agentId: "runtime-manager" },
      );
      blackboard.write(
        "decisionTrace",
        "ooda_latest",
        oodaTrace,
        { agentId: "runtime-manager" },
      );
    }

    // ---- Step 9: update lastDispatch ---------------------------
    // `lastDispatch` is a property on the input object (passed by
    // reference).  The caller reads it back after finalize() returns.
    const newLastDispatch =
      dispatchResult.results.length > 0
        ? new Date().toISOString()
        : input.lastDispatch;
    input.lastDispatch = newLastDispatch;

    // ---- Step 10: update cadence -------------------------------
    onUpdateCadence?.();

    // ---- Step 11: record tick history --------------------------
    if (recordTickHistory) {
      appendTickHistory(tickHistory, {
        tickId,
        snapshot,
        proposals,
        reviewDecision,
        dispatchResult,
        oodaTrace,
      });
    }

    return dispatchResult;
  }

  // -----------------------------------------------------------------------
  // Private helpers
  // -----------------------------------------------------------------------

  #reviewPayload(reviewDecision: ReviewDecision): Record<string, unknown> {
    return {
      approvedCommands: reviewDecision.approvedCommands.map((command) => ({
        commandId: command.commandId,
        name: command.name,
      })),
      approvedActions: reviewDecision.approvedActions.map((action) => ({
        commandId: action.commandId,
        type: action.type,
      })),
      rejectedActions: reviewDecision.rejectedActions,
      notes: reviewDecision.notes,
    };
  }
}
