import type { AgentRunRecord } from "../agents/agent-run-record.js";
import type {
  TaskGoal,
} from "./task-goal-types.js";
import type { GlobalGoal } from "./runtime-manager-taskgoal.js";
import type {
  TaskGoalPatch,
} from "./task-goal-types.js";
import type {
  PermissionDecision,
  ApprovalTaskPayload,
} from "./permission-arbiter.js";
import type {
  CommandLedgerEntry,
  DispatchPlan,
  EngineFeedback,
  PlatformOutcome,
} from "./command-ledger.js";
import type { ResourceLock } from "./resource-lock-manager.js";
import type { EventRouterJournalEvent } from "./event-router.js";
import type { TemporalEvidenceLedgerState } from "./temporal-evidence-ledger.js";
import type { AgentGlobalGoalConclusion, GlobalGoalExecutionReport } from "./global-goal-report.js";

// ---------------------------------------------------------------------------
// Session journal event types (13 event types)
// ---------------------------------------------------------------------------

export type SessionJournalEvent =
  | EventRouterJournalEvent
  | { type: "session.started"; sessionId: string; recordSig: string; at: string }
  | { type: "global_goal.created"; globalGoal: GlobalGoal }
  | { type: "global_goal.updated"; before: GlobalGoal; after: GlobalGoal; reason: string }
  | { type: "global_goal.state.changed"; before: GlobalGoal; after: GlobalGoal; reason: string }
  | {
      type: "global_goal.conclusion.rejected";
      globalGoalId: string;
      agentId: string;
      agentRunId: string;
      tickId: number;
      conclusion: AgentGlobalGoalConclusion;
      reason: string;
    }
  | { type: "global_goal.conclusion.accepted"; before: GlobalGoal; after: GlobalGoal; report: GlobalGoalExecutionReport }
  | { type: "global_goal.closure.ready"; globalGoalId: string; tickId: number; worldSnapshotHash: string; reason: string }
  | { type: "global_goal.runtime_concluded"; before: GlobalGoal; after: GlobalGoal; report: GlobalGoalExecutionReport; reason: string }
  | { type: "global_goal.report.generated"; globalGoal: GlobalGoal; report: GlobalGoalExecutionReport }
  | { type: "world.tick.synced"; tickId: number; worldSnapshotHash: string; eventCursor?: string }
  | {
      type: "executor.catalog.refreshed";
      tickId: number;
      catalogVersion: string;
      source?: "agent_api" | "runtime_fallback";
      etag?: string;
      executorCount?: number;
      skippedExecutorIds?: string[];
    }
  | {
      type: "global_goal.planning_opportunity.changed";
      globalGoalId: string;
      tickId: number;
      previousFingerprint: string;
      opportunity: import("./runtime-manager-taskgoal.js").GlobalPlanningOpportunity;
    }
  | {
      type: "global_goal.actionable_idle_wake";
      globalGoalId: string;
      tickId: number;
      opportunity: import("./runtime-manager-taskgoal.js").GlobalPlanningOpportunity;
    }
  | { type: "agent.run.started"; record: AgentRunRecord }
  | {
      type: "agent.run.skipped";
      agentId: string;
      trigger: AgentRunRecord["trigger"];
      tickId: number;
      reason: string;
      activeRunKey?: string;
      skippedRunKey: string;
    }
  | {
      type: "agent.run.coalesced";
      agentId: string;
      trigger: AgentRunRecord["trigger"];
      tickId: number;
      reason: string;
      activeRunKey: string;
      pendingRunKey: string;
      replacedRunKey?: string;
      coalescedCount: number;
    }
  | {
      type: "agent.run.pending_started";
      agentId: string;
      trigger: AgentRunRecord["trigger"];
      tickId: number;
      reason: string;
      activeRunKey: string;
      pendingRunKey: string;
      coalescedCount: number;
    }
  | {
      type: "agent.run.pending_debounced";
      agentId: string;
      trigger: AgentRunRecord["trigger"];
      tickId: number;
      reason: string;
      activeRunKey: string;
      pendingRunKey: string;
      activeTickId: number;
      pendingTickId: number;
      minTickInterval: number;
      coalescedCount: number;
    }
  | {
      type: "agent.run.semantic_deduped";
      agentId: string;
      trigger: AgentRunRecord["trigger"];
      tickId: number;
      reason: string;
      semanticKey: string;
      referenceSource: "started" | "pending";
      referenceRunKey: string;
      referenceAgentRunId?: string;
      referenceTickId: number;
      minTickInterval: number;
      graphRevision: number;
      skippedRunKey: string;
      activeRunKey?: string;
    }
  | {
      type: "agent.run.noop_cache_hit";
      agentId: string;
      trigger: AgentRunRecord["trigger"];
      tickId: number;
      semanticKey: string;
      materialFingerprint: string;
      graphRevision: number;
      executorCatalogVersion: string;
      referenceRunKey: string;
      referenceAgentRunId?: string;
      referenceTickId: number;
      skippedRunKey: string;
    }
  | { type: "agent.run.completed"; record: AgentRunRecord }
  | {
      type: "plan.commit.succeeded";
      agentRunId: string;
      planId?: string;
      planningSnapshotId?: string;
      patchCount: number;
      graphRevision: number;
      reconciled?: boolean;
    }
  | {
      type: "plan.commit.rejected";
      agentRunId: string;
      planId?: string;
      planningSnapshotId?: string;
      code: string;
      reason: string;
      repairAttempts?: number;
    }
  | {
      type: "plan.executor.rebound";
      agentRunId: string;
      taskGoalId: string;
      targetId: string;
      previousExecutorId: string;
      executorId: string;
      catalogVersion: string;
      reason: string;
    }
  | {
      type: "global_goal.planning_retry_scheduled";
      globalGoalId: string;
      agentId: string;
      graphRevision: number;
      reason: string;
    }
  | { type: "task_goal.patch.proposed"; agentRunId: string; patch: TaskGoalPatch }
  | { type: "task_goal.patch.permission_decided"; agentRunId: string; decision: PermissionDecision }
  | { type: "task_goal.patch.validation_failed"; agentRunId: string; patch: TaskGoalPatch; errors: Array<{ code: string; message: string; path: string[] }> }
  | { type: "task_goal.patch.apply_failed"; agentRunId: string; patch: TaskGoalPatch; code: string; reason: string }
  | { type: "task_goal.state.changed"; before?: TaskGoal; after: TaskGoal; reason: string }
  | { type: "task_goal.replan.target_already_satisfied"; taskGoalId: string; attemptNo: number; tickId: number; reason: string }
  | {
      type: "task_goal.replan.deterministic_created";
      taskGoalId: string;
      successorTaskGoalId: string;
      attemptNo: number;
      physicalAttemptNo?: number;
      consumedPhysicalAttempt?: boolean;
      previousExecutorId: string;
      executorId: string;
      targetRole?: string;
      executorRole?: string;
      compatibilityReason?: string;
      tickId: number;
    }
  | { type: "task_goal.replan.waiting_executor"; taskGoalId: string; attemptNo: number; tickId: number; reason: string }
  | { type: "task_goal.replan.model_escalated"; taskGoalId: string; attemptNo: number; tickId: number; reason: string }
  | { type: "task_goal.replan.model_retry_scheduled"; taskGoalId: string; tickId: number; attempt: number; reason: string }
  | { type: "task_goal.replan.model_deferred"; taskGoalId: string; tickId: number; reason: string }
  | { type: "task_goal.replan.model_retry_exhausted"; taskGoalId: string; tickId: number; reason: string }
  | { type: "task_goal.replan.deadlock_released"; taskGoalId: string; tickId: number; reason: string }
  | {
      type: "task_goal.stage_gate.binding";
      taskGoalId: string;
      parentGlobalGoalId: string;
      tickId: number;
      status: "waiting" | "recovered";
      code: string;
      reason: string;
      targetId?: string;
    }
  | { type: "approval.task.created"; taskId: string; payload: ApprovalTaskPayload }
  | { type: "approval.task.resolved"; taskId: string; taskGoalId?: string; result: string; decidedBy?: string; reason?: string }
  | { type: "dispatch.plan.created"; taskGoalId: string; dispatchPlan: DispatchPlan }
  | {
      type: "dispatch.contract.unavailable";
      taskGoalId: string;
      executorId: string;
      catalogVersion: string;
      tickId: number;
      code: "executor_contract_unavailable";
      reason: string;
    }
  | {
      type: "dispatch.contract.recovered";
      taskGoalId: string;
      executorId: string;
      catalogVersion: string;
      tickId: number;
    }
  | { type: "dispatch.command.created"; taskGoalId: string; commandId: string; ledgerEntry?: CommandLedgerEntry }
  | { type: "dispatch.command.deduplicated"; taskGoalId: string; commandId: string; semanticKey: string }
  | { type: "dispatch.command.ack"; taskGoalId: string; commandId: string; status: string; ledgerEntry?: CommandLedgerEntry }
  | { type: "dispatch.command.feedback"; taskGoalId: string; commandId: string; feedback: EngineFeedback }
  | {
      type: "dispatch.command.launch_confirmed";
      taskGoalId: string;
      commandId: string;
      evidence?: Record<string, unknown>;
      tickId: number;
    }
  | {
      type: "dispatch.command.projectile_terminal";
      taskGoalId: string;
      commandId: string;
      evidence?: Record<string, unknown>;
      tickId: number;
    }
  | {
      type: "temporal_evidence.updated";
      taskGoalId: string;
      commandId: string;
      state: TemporalEvidenceLedgerState;
      reason: string;
    }
  | { type: "dispatch.command.outcome"; taskGoalId: string; commandId: string; outcome: PlatformOutcome }
  | { type: "resource.lock.changed"; lock: ResourceLock; reason: string };

// ---------------------------------------------------------------------------
// SessionJournal
// ---------------------------------------------------------------------------

export interface ReplayResult {
  events: SessionJournalEvent[];
  warnings: string[];
  /** Number of events that were dropped (corrupted lines) */
  droppedEvents: number;
}

export class SessionJournal {
  #events: SessionJournalEvent[] = [];
  #sessionId?: string;

  constructor(private maxEvents = Infinity, private onAppend?: (event: SessionJournalEvent) => void) {}

  restore(events: readonly SessionJournalEvent[]): void { this.#events = structuredClone([...events]); }

  append(event: SessionJournalEvent): void {
    this.#events.push(event);
    this.onAppend?.(event);
    if (this.#events.length > this.maxEvents) this.#events.splice(0, this.#events.length - this.maxEvents);
  }

  events(): readonly SessionJournalEvent[] {
    return this.#events;
  }

  sessionId(): string | undefined {
    return this.#sessionId;
  }

  // ---------------------------------------------------------------------------
  // NDJSON serialization
  // ---------------------------------------------------------------------------

  toNdjson(): string {
    return this.#events.map((ev) => JSON.stringify(ev)).join("\n");
  }

  writeNdjson(filePath: string, _fs: typeof import("node:fs/promises") = require("node:fs/promises")): void {
    // Async write — called manually by integrator
    // Intentionally not awaited; journal is fire-and-forget
  }

  // ---------------------------------------------------------------------------
  // Replay from NDJSON
  // ---------------------------------------------------------------------------

  static replayFromNdjson(ndjson: string): ReplayResult {
    const lines = ndjson.split("\n").filter((line) => line.trim().length > 0);
    const events: SessionJournalEvent[] = [];
    const warnings: string[] = [];
    let droppedEvents = 0;

    for (let i = 0; i < lines.length; i++) {
      try {
        const event = JSON.parse(lines[i]) as SessionJournalEvent;
        if (!event.type) {
          warnings.push(`Line ${i + 1}: missing event type, dropping`);
          droppedEvents++;
          continue;
        }
        events.push(event);
      } catch {
        warnings.push(`Line ${i + 1}: failed to parse JSON, dropping`);
        droppedEvents++;
      }
    }

    return { events, warnings, droppedEvents };
  }
}
