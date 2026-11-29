import type { Proposal, ReviewDecision } from "../schemas/runtime.js";
import type { InMemoryBlackboard } from "./blackboard.js";
import type { InMemoryMessageBus } from "./message-bus.js";
import type { InMemoryAgentPool } from "../agents/lifecycle.js";
import type { CommandLedgerEntry } from "./command-gate.js";

// ---------------------------------------------------------------------------
// DecisionStrategy — the architectural seam
// ---------------------------------------------------------------------------

export interface SlowLaneStatus {
  running: boolean;
  lastResult?: "completed" | "timeout" | "error";
  lastCompletedTick?: number;
  lastStartedTick?: number;
}

export interface DecisionContext {
  recordSig: string;
  tickId: number;
  scenario: import("../schemas/runtime.js").LoadedScenario;
  snapshot: import("../schemas/runtime.js").RuntimeSnapshot;
  blackboard: InMemoryBlackboard;
  messageBus: InMemoryMessageBus;
  agentPool: InMemoryAgentPool;
  previousTicks: Array<{
    tickId: number;
    snapshot: import("../schemas/runtime.js").RuntimeSnapshot;
    proposals: Proposal[];
    reviewDecision: ReviewDecision;
    dispatchResult: import("../schemas/runtime.js").BatchDispatchResponse;
  }>;
  /** Execution ledger entries for idempotency (fast executors) */
  executionMemory: CommandLedgerEntry[];
  shouldContinue: () => boolean;
  logger: import("pino").Logger;
}

export interface DecisionResult {
  proposals: Proposal[];
  reviewDecision: ReviewDecision;
  slowLaneStatus?: SlowLaneStatus;
}

export interface DecisionStrategy {
  readonly name: string;

  execute(ctx: DecisionContext): Promise<DecisionResult>;
}
