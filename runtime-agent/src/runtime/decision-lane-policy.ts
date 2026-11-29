export interface TokenBudgetState {
  promptTokensThisTick: number;
  completionTokensThisTick: number;
  llmCallsThisTick: number;
  promptTokensThisMinute: number;
  llmCallsThisMinute: number;
}

export interface RuntimeLlmPolicy {
  enabled?: boolean;
  maxLlmCallsPerTick?: number;
  maxLlmCallsPerMinute?: number;
  maxUncachedPromptTokensPerMinute?: number;
  idleSlowDecision?: boolean;
  minSlowIntervalMs?: number;
}

export interface DecisionLanePolicyInput {
  tickId: number;
  simTime: number;
  snapshotChanged: boolean;
  hasNewEvents: boolean;
  hasFailedAcks: boolean;
  activePlanChanged: boolean;
  humanRequested: boolean;
  elapsedSinceLastSlowMs: number;
  budgetState: TokenBudgetState;
  scenarioPolicy?: RuntimeLlmPolicy;
}

export interface DecisionLaneDecision {
  runFast: boolean;
  runSlow: boolean;
  runTodo: boolean;
  runTaskGoal: boolean;
  reason: string;
  budgetLimit?: {
    maxPromptTokens?: number;
    maxCompletionTokens?: number;
  };
}

export const DEFAULT_RUNTIME_LLM_POLICY: Required<RuntimeLlmPolicy> = {
  enabled: false,
  maxLlmCallsPerTick: 1,
  maxLlmCallsPerMinute: 4,
  maxUncachedPromptTokensPerMinute: 20_000,
  idleSlowDecision: false,
  minSlowIntervalMs: 0,
};

export function decideLane(input: DecisionLanePolicyInput): DecisionLaneDecision {
  const policy = {
    ...DEFAULT_RUNTIME_LLM_POLICY,
    ...(input.scenarioPolicy ?? {}),
  };
  const budgetReason = budgetExceededReason(input.budgetState, policy);
  if (budgetReason) {
    return {
      runFast: true,
      runSlow: false,
      runTodo: false,
      runTaskGoal: false,
      reason: `budget:${budgetReason}`,
      budgetLimit: {
        maxPromptTokens: policy.maxUncachedPromptTokensPerMinute,
      },
    };
  }

  const triggerReasons = [
    input.hasNewEvents ? "new_event" : "",
    input.hasFailedAcks ? "failed_ack" : "",
    input.activePlanChanged ? "plan_changed" : "",
    input.humanRequested ? "human_requested" : "",
  ].filter(Boolean);
  const intervalSatisfied = input.elapsedSinceLastSlowMs >= policy.minSlowIntervalMs;
  if (!intervalSatisfied) {
    return {
      runFast: true,
      runSlow: false,
      runTodo: false,
      runTaskGoal: false,
      reason: `min_interval:${policy.minSlowIntervalMs}ms`,
    };
  }

  if (triggerReasons.length > 0) {
    return {
      runFast: true,
      runSlow: true,
      runTodo: true,
      runTaskGoal: true,
      reason: triggerReasons.join(","),
    };
  }

  if (policy.idleSlowDecision) {
    return {
      runFast: true,
      runSlow: true,
      runTodo: true,
      runTaskGoal: true,
      reason: "idle_slow_decision_enabled",
    };
  }

  return {
    runFast: true,
    runSlow: false,
    runTodo: false,
    runTaskGoal: false,
    reason: input.snapshotChanged ? "idle_snapshot_changed" : "idle",
  };
}

function budgetExceededReason(
  state: TokenBudgetState,
  policy: Required<RuntimeLlmPolicy>,
): string | undefined {
  if (state.llmCallsThisTick >= policy.maxLlmCallsPerTick) {
    return `calls_per_tick:${state.llmCallsThisTick}/${policy.maxLlmCallsPerTick}`;
  }
  if (state.llmCallsThisMinute >= policy.maxLlmCallsPerMinute) {
    return `calls_per_minute:${state.llmCallsThisMinute}/${policy.maxLlmCallsPerMinute}`;
  }
  if (state.promptTokensThisMinute >= policy.maxUncachedPromptTokensPerMinute) {
    return `uncached_prompt_tokens_per_minute:${state.promptTokensThisMinute}/${policy.maxUncachedPromptTokensPerMinute}`;
  }
  return undefined;
}
