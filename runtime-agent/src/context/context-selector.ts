import type { AgentSpec } from "../schemas/agent-spec.js";
import type {
  LoadedScenario,
  Proposal,
  RuntimeSnapshot,
} from "../schemas/runtime.js";
import type { PromptStage } from "../prompt/prompt-envelope.js";
import {
  summarizeCommandExecutionResults,
  summarizeProposal,
} from "../llm/summaries.js";
import {
  isCompletedExecutionStatus,
  isFailedExecutionStatus,
} from "../llm/shared.js";
import { reduceRuntimeSnapshot, type RuntimeContextPolicy } from "./snapshot-reducer.js";
import { compactRuntimeHistory, summarizeReviewerProposals, summarizeUpstreamProposals } from "./history-compactor.js";
import { selectActivePlanSlice } from "./plan-slice-selector.js";

export interface ContextSelectionInput {
  scenario: LoadedScenario;
  agent: AgentSpec;
  stage: PromptStage;
  snapshot: RuntimeSnapshot;
  tickId: number;
  previousTicks?: Array<Record<string, unknown>>;
  upstreamProposals?: Proposal[];
  proposals?: Proposal[];
  derivedContext?: unknown;
  policy?: RuntimeContextPolicy;
}

export interface SelectedRuntimeContext {
  tickId: number;
  agent: {
    agentId: string;
    role: string;
    kind: string;
  };
  state: unknown;
  activePlan?: unknown;
  executionFeedback?: unknown;
  missionState?: unknown;
  history?: unknown;
  upstream?: unknown;
  proposals?: unknown;
  derivedContext?: unknown;
}

export function selectRuntimeContext(input: ContextSelectionInput): SelectedRuntimeContext {
  const previousTicks = input.previousTicks ?? [];
  const baseResults = [
    ...summarizeCommandExecutionResults(previousTicks),
    ...input.snapshot.commandAcks.flatMap((ack) => {
      const params =
        ack.params && typeof ack.params === "object"
          ? (ack.params as Record<string, unknown>)
          : {};
      return typeof ack.commandId === "string"
        ? [{
            tickId: input.tickId,
            commandId: ack.commandId,
            status: typeof ack.status === "string" ? ack.status : undefined,
            handledBy: typeof ack.handledBy === "string" ? ack.handledBy : undefined,
            action: typeof ack.action === "string" ? ack.action : undefined,
            agentId:
              typeof ack.agentId === "string"
                ? ack.agentId
                : typeof ack.agent_id === "string"
                  ? ack.agent_id
                  : undefined,
            targetId:
              typeof ack.targetId === "string"
                ? ack.targetId
                : typeof params.targetId === "string"
                  ? params.targetId
                  : undefined,
          }]
        : [];
    }),
  ];
  const proposalResults = input.stage === "review"
    ? (input.proposals ?? []).flatMap((proposal) =>
        proposal.commands.map((command) => {
          const payload = objectRecord(command.payload);
          const params = objectRecord(payload?.params);
          return {
            tickId: input.tickId,
            commandId: command.commandId,
            status: "proposed",
            name: command.name,
            action: typeof payload?.action === "string" ? payload.action : undefined,
            agentId: typeof payload?.agent_id === "string" ? payload.agent_id : undefined,
            targetId: typeof params?.targetId === "string" ? params.targetId : undefined,
          };
        }),
      )
    : [];
  const executionResults = [...baseResults, ...proposalResults];
  const executionFeedback = executionResults.length > 0
    ? {
        lastCommandResults: executionResults.slice(-12),
        summary: {
          total: executionResults.length,
          accepted: executionResults.filter((result) =>
            isCompletedExecutionStatus(result.status),
          ).length,
          rejected: executionResults.filter((result) =>
            isFailedExecutionStatus(result.status),
          ).length,
          pending: executionResults.filter((result) =>
            !isCompletedExecutionStatus(result.status) &&
            !isFailedExecutionStatus(result.status),
          ).length,
        },
      }
    : undefined;

  return {
    tickId: input.tickId,
    agent: {
      agentId: input.agent.agentId,
      role: input.agent.role,
      kind: input.agent.kind,
    },
    state: reduceRuntimeSnapshot({
      snapshot: input.snapshot,
      focusAgentId: input.agent.agentId,
      policy: input.policy,
    }),
    derivedContext: input.derivedContext,
    activePlan: selectActivePlanSlice({
      scenario: input.scenario,
      policy: input.policy,
    }),
    executionFeedback,
    history: input.stage === "proposal"
      ? compactRuntimeHistory(previousTicks)
      : undefined,
    upstream: input.stage === "proposal"
      ? summarizeUpstreamProposals(input.upstreamProposals)
      : undefined,
    proposals: input.stage === "review"
      ? summarizeReviewerProposals(input.proposals)
      : undefined,
  };
}

function objectRecord(value: unknown): Record<string, unknown> | undefined {
  return value && typeof value === "object" && !Array.isArray(value)
    ? value as Record<string, unknown>
    : undefined;
}
