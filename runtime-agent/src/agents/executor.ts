import type pino from "pino";

import { writeLlmDebugEntry, type LlmProvider } from "../llm/provider.js";
import type { AgentSpec } from "../schemas/agent-spec.js";
import {
  proposalSchema,
  reviewDecisionSchema,
  type LoadedScenario,
  type Proposal,
  type ReviewDecision,
  type RuntimeSnapshot,
} from "../schemas/runtime.js";

// ---------------------------------------------------------------------------
// Pipeline configuration (injected, not hardcoded)
// ---------------------------------------------------------------------------

export interface PipelineStage {
  kinds: AgentSpec["kind"][];
}

export const DEFAULT_PROPOSAL_STAGES: PipelineStage[] = [
  { kinds: ["state"] },
  { kinds: ["tactic", "custom"] },
  { kinds: ["coordinator"] },
  { kinds: ["dispatcher"] },
];

export const DEFAULT_REVIEWER_KINDS: AgentSpec["kind"][] = ["reviewer"];

// ---------------------------------------------------------------------------
// AgentExecutor
// ---------------------------------------------------------------------------

export class AgentExecutor {
  #provider: LlmProvider;
  #proposalStages: PipelineStage[];
  #reviewerKinds: AgentSpec["kind"][];
  #logger?: pino.Logger;

  constructor(input: {
    provider: LlmProvider;
    proposalStages?: PipelineStage[];
    reviewerKinds?: AgentSpec["kind"][];
    logger?: pino.Logger;
  }) {
    this.#provider = input.provider;
    this.#proposalStages = input.proposalStages ?? DEFAULT_PROPOSAL_STAGES;
    this.#reviewerKinds = input.reviewerKinds ?? DEFAULT_REVIEWER_KINDS;
    this.#logger = input.logger;
  }

  async runProposalAgents(input: {
    scenario: LoadedScenario;
    snapshot: RuntimeSnapshot;
    tickId: number;
    previousTicks: Array<Record<string, unknown>>;
    shouldContinue?: () => boolean;
    abortSignal?: AbortSignal;
    traceId?: string;
  }): Promise<Proposal[]> {
    const collected: Proposal[] = [];

    for (const stage of this.#proposalStages) {
      if (input.shouldContinue && !input.shouldContinue()) {
        return collected;
      }
      const agents = input.scenario.agents
        .filter((agent) => stage.kinds.includes(agent.kind))
        .sort((left, right) => right.priority - left.priority);
      if (agents.length === 0) {
        continue;
      }

      for (const agent of agents) {
        if (input.shouldContinue && !input.shouldContinue()) {
          return collected;
        }
        const startedAtMs = Date.now();
        await this.#writeAgentDebug({
          traceId: input.traceId,
          stage: "agent_start",
          kind: "proposal",
          scenario: input.scenario,
          agent,
          tickId: input.tickId,
          payload: {
            agentKind: agent.kind,
            priority: agent.priority,
            upstreamProposalCount: collected.length,
            snapshotPlatformCount: input.snapshot.platforms.length,
            snapshotTargetCount: input.snapshot.targets.length,
            snapshotTrackCount: input.snapshot.tracks.length,
            aborted: input.abortSignal?.aborted ?? false,
          },
        });
        this.#logger?.info(
          {
            traceId: input.traceId,
            recordSig: input.scenario.recordSig,
            tickId: input.tickId,
            agentId: agent.agentId,
            agentKind: agent.kind,
            upstreamProposalCount: collected.length,
          },
          "llm proposal agent started",
        );
        let result: Proposal;
        try {
          result = proposalSchema.parse(
            await this.#provider.runTask({
              kind: "proposal",
              agent,
              scenario: input.scenario,
              snapshot: input.snapshot,
              tickId: input.tickId,
              previousTicks: input.previousTicks,
              upstreamProposals: collected,
              abortSignal: input.abortSignal,
              traceId: input.traceId,
            }),
          );
        } catch (error) {
          const durationMs = Date.now() - startedAtMs;
          await this.#writeAgentDebug({
            traceId: input.traceId,
            stage: "agent_error",
            kind: "proposal",
            scenario: input.scenario,
            agent,
            tickId: input.tickId,
            payload: {
              durationMs,
              aborted: input.abortSignal?.aborted ?? false,
              message: error instanceof Error ? error.message : String(error),
            },
          });
          this.#logger?.warn(
            {
              err: error,
              traceId: input.traceId,
              recordSig: input.scenario.recordSig,
              tickId: input.tickId,
              agentId: agent.agentId,
              durationMs,
              aborted: input.abortSignal?.aborted ?? false,
            },
            "llm proposal agent failed",
          );
          throw error;
        }
        await this.#writeAgentDebug({
          traceId: input.traceId,
          stage: "agent_complete",
          kind: "proposal",
          scenario: input.scenario,
          agent,
          tickId: input.tickId,
          payload: {
            durationMs: Date.now() - startedAtMs,
            actionCount: result.actions.length,
            commandCount: result.commands.length,
            artifactCount: result.artifacts.length,
            kept:
              result.actions.length > 0 ||
              result.commands.length > 0 ||
              result.artifacts.length > 0,
          },
        });
        this.#logger?.info(
          {
            traceId: input.traceId,
            recordSig: input.scenario.recordSig,
            tickId: input.tickId,
            agentId: agent.agentId,
            durationMs: Date.now() - startedAtMs,
            actionCount: result.actions.length,
            commandCount: result.commands.length,
            artifactCount: result.artifacts.length,
          },
          "llm proposal agent completed",
        );
        if (
          result.actions.length > 0 ||
          result.commands.length > 0 ||
          result.artifacts.length > 0
        ) {
          collected.push(result);
        }
        if (input.shouldContinue && !input.shouldContinue()) {
          return collected;
        }
      }
    }

    return collected;
  }

  async runReviewerAgents(input: {
    scenario: LoadedScenario;
    snapshot: RuntimeSnapshot;
    tickId: number;
    proposals: Proposal[];
    shouldContinue?: () => boolean;
    abortSignal?: AbortSignal;
    traceId?: string;
  }): Promise<ReviewDecision> {
    if (input.shouldContinue && !input.shouldContinue()) {
      return reviewDecisionSchema.parse({
        tickId: input.tickId,
        approvedActions: [],
        approvedCommands: [],
        rejectedActions: [],
        notes: ["Runtime stopped before reviewer agents ran."],
      });
    }
    const reviewerAgents = input.scenario.agents
      .filter((agent) => this.#reviewerKinds.includes(agent.kind))
      .sort((left, right) => right.priority - left.priority);

    if (reviewerAgents.length === 0) {
      return reviewDecisionSchema.parse({
        tickId: input.tickId,
        approvedActions: input.proposals.flatMap((proposal) => proposal.actions),
        approvedCommands: input.proposals.flatMap((proposal) => proposal.commands),
        rejectedActions: [],
        notes: ["No reviewer agents configured; auto-approving proposals."],
      });
    }

    const reviewResults: ReviewDecision[] = [];
    for (const agent of reviewerAgents) {
      if (input.shouldContinue && !input.shouldContinue()) {
        break;
      }
      const startedAtMs = Date.now();
      await this.#writeAgentDebug({
        traceId: input.traceId,
        stage: "agent_start",
        kind: "review",
        scenario: input.scenario,
        agent,
        tickId: input.tickId,
        payload: {
          agentKind: agent.kind,
          priority: agent.priority,
          proposalCount: input.proposals.length,
          aborted: input.abortSignal?.aborted ?? false,
        },
      });
      this.#logger?.info(
        {
          traceId: input.traceId,
          recordSig: input.scenario.recordSig,
          tickId: input.tickId,
          agentId: agent.agentId,
          proposalCount: input.proposals.length,
        },
        "llm review agent started",
      );
      try {
        const review = reviewDecisionSchema.parse(
          await this.#provider.runTask({
            kind: "review",
            agent,
            scenario: input.scenario,
            snapshot: input.snapshot,
            tickId: input.tickId,
            proposals: input.proposals,
            abortSignal: input.abortSignal,
            traceId: input.traceId,
          }),
        );
        reviewResults.push(review);
        await this.#writeAgentDebug({
          traceId: input.traceId,
          stage: "agent_complete",
          kind: "review",
          scenario: input.scenario,
          agent,
          tickId: input.tickId,
          payload: {
            durationMs: Date.now() - startedAtMs,
            approvedActionCount: review.approvedActions.length,
            approvedCommandCount: review.approvedCommands.length,
            rejectedActionCount: review.rejectedActions.length,
            noteCount: review.notes.length,
          },
        });
        this.#logger?.info(
          {
            traceId: input.traceId,
            recordSig: input.scenario.recordSig,
            tickId: input.tickId,
            agentId: agent.agentId,
            durationMs: Date.now() - startedAtMs,
            approvedCommandCount: review.approvedCommands.length,
            rejectedActionCount: review.rejectedActions.length,
          },
          "llm review agent completed",
        );
      } catch (error) {
        const durationMs = Date.now() - startedAtMs;
        await this.#writeAgentDebug({
          traceId: input.traceId,
          stage: "agent_error",
          kind: "review",
          scenario: input.scenario,
          agent,
          tickId: input.tickId,
          payload: {
            durationMs,
            aborted: input.abortSignal?.aborted ?? false,
            message: error instanceof Error ? error.message : String(error),
          },
        });
        this.#logger?.warn(
          {
            err: error,
            traceId: input.traceId,
            recordSig: input.scenario.recordSig,
            tickId: input.tickId,
            agentId: agent.agentId,
            durationMs,
            aborted: input.abortSignal?.aborted ?? false,
          },
          "llm review agent failed",
        );
        throw error;
      }
    }
    if (reviewResults.length === 0) {
      return reviewDecisionSchema.parse({
        tickId: input.tickId,
        approvedActions: [],
        approvedCommands: [],
        rejectedActions: [],
        notes: ["Runtime stopped before reviewer agents completed."],
      });
    }

    return this.#mergeReviewDecisions(reviewResults, reviewerAgents);
  }

  async #writeAgentDebug(input: {
    traceId?: string;
    stage: "agent_start" | "agent_complete" | "agent_error";
    kind: "proposal" | "review";
    scenario: LoadedScenario;
    agent: AgentSpec;
    tickId: number;
    payload: Record<string, unknown>;
  }) {
    await writeLlmDebugEntry({
      traceId: input.traceId,
      stage: input.stage,
      kind: input.kind,
      recordSig: input.scenario.recordSig,
      agentId: input.agent.agentId,
      role: input.agent.role,
      model: "agent-executor",
      tickId: input.tickId,
      payload: input.payload,
    });
  }

  #mergeReviewDecisions(
    decisions: ReviewDecision[],
    reviewerAgents: AgentSpec[],
  ): ReviewDecision {
    const approvedCommandMap = new Map<string, Proposal["commands"][number]>();
    const approvedActionMap = new Map<string, Proposal["actions"][number]>();
    const rejectedActionMap = new Map<
      string,
      ReviewDecision["rejectedActions"][number]
    >();
    const notes: string[] = [];

    for (const [index, decision] of decisions.entries()) {
      for (const command of decision.approvedCommands) {
        approvedCommandMap.set(command.commandId, command);
      }
      for (const action of decision.approvedActions) {
        approvedActionMap.set(action.commandId, action);
      }
      for (const rejected of decision.rejectedActions) {
        rejectedActionMap.set(rejected.commandId, rejected);
        approvedActionMap.delete(rejected.commandId);
        approvedCommandMap.delete(rejected.commandId);
      }
      notes.push(
        ...(decision.notes.length > 0
          ? decision.notes
          : [`Reviewer ${reviewerAgents[index]?.agentId ?? index} returned no notes.`]),
      );
    }

    return reviewDecisionSchema.parse({
      tickId: decisions[0]?.tickId ?? 0,
      approvedActions: Array.from(approvedActionMap.values()),
      approvedCommands: Array.from(approvedCommandMap.values()),
      rejectedActions: Array.from(rejectedActionMap.values()),
      notes,
    });
  }
}
