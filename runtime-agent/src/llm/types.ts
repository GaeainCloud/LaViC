import type { AgentSpec } from "../schemas/agent-spec.js";
import type {
  ControlPlaneCommand,
  LoadedScenario,
  Proposal,
  ReviewDecision,
  RuntimeSnapshot,
} from "../schemas/runtime.js";
import type { PromptStage } from "../prompt/prompt-envelope.js";

export type ProposalTask = {
  kind: "proposal";
  agent: AgentSpec;
  scenario: LoadedScenario;
  snapshot: RuntimeSnapshot;
  tickId: number;
  previousTicks: Array<Record<string, unknown>>;
  upstreamProposals: Proposal[];
  abortSignal?: AbortSignal;
  traceId?: string;
};

export type ReviewTask = {
  kind: "review";
  agent: AgentSpec;
  scenario: LoadedScenario;
  snapshot: RuntimeSnapshot;
  tickId: number;
  proposals: Proposal[];
  abortSignal?: AbortSignal;
  traceId?: string;
};

export type LlmTask = ProposalTask | ReviewTask;

export type TodoPromptMessage = {
  system: string;
  user: string;
  promptStats: {
    systemChars: number;
    userChars: number;
  };
};

export interface LlmProvider {
  runTask(task: LlmTask): Promise<Proposal | ReviewDecision>;
  ping(): Promise<{ ok: boolean; latencyMs: number; model: string; error?: string }>;
}

export interface LlmUsageRecord {
  roundId: string;
  agentId: string;
  stage: PromptStage;
  model: string;
  tickId: number;
  promptTokens: number;
  cachedPromptTokens: number;
  uncachedPromptTokens: number;
  completionTokens: number;
  reasoningTokens: number;
  visibleCompletionTokens: number;
  reasoningRatio: number;
  totalTokens: number;
  finishReason?: string;
  latencyMs: number;
  timestamp: number;
  provider: string;
  cacheKey?: string;
  stablePrefixHash?: string;
  dynamicPayloadHash?: string;
  requestBodyChars?: number;
  decisionReason?: string;
}
