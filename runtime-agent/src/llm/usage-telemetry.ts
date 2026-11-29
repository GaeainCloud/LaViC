import type { PromptEnvelope } from "../prompt/prompt-envelope.js";
import type { LlmUsageRecord } from "./types.js";

export type OpenAiCompatibleUsage = {
  prompt_tokens?: number;
  completion_tokens?: number;
  total_tokens?: number;
  prompt_tokens_details?: {
    cached_tokens?: number;
  };
  prompt_cache_hit_tokens?: number;
  prompt_cache_miss_tokens?: number;
  completion_tokens_details?: {
    reasoning_tokens?: number;
  };
};

export function buildLlmUsageRecord(input: {
  roundId: string;
  envelope: PromptEnvelope;
  tickId: number;
  provider: string;
  latencyMs: number;
  usage?: OpenAiCompatibleUsage;
  decisionReason?: string;
  finishReason?: string;
}): LlmUsageRecord {
  const promptTokens = nonNegativeInteger(input.usage?.prompt_tokens);
  const cachedPromptTokens = Math.min(
    promptTokens,
    nonNegativeInteger(
      input.usage?.prompt_tokens_details?.cached_tokens,
      nonNegativeInteger(input.usage?.prompt_cache_hit_tokens),
    ),
  );
  const completionTokens = nonNegativeInteger(input.usage?.completion_tokens);
  const reasoningTokens = Math.min(
    completionTokens,
    nonNegativeInteger(
      input.usage?.completion_tokens_details?.reasoning_tokens,
    ),
  );
  const visibleCompletionTokens = Math.max(
    completionTokens - reasoningTokens,
    0,
  );
  const totalTokens = nonNegativeInteger(
    input.usage?.total_tokens,
    promptTokens + completionTokens,
  );
  return {
    roundId: input.roundId,
    agentId: input.envelope.agentId,
    stage: input.envelope.stage,
    model: input.envelope.model,
    tickId: input.tickId,
    promptTokens,
    cachedPromptTokens,
    uncachedPromptTokens: Math.max(promptTokens - cachedPromptTokens, 0),
    completionTokens,
    reasoningTokens,
    visibleCompletionTokens,
    reasoningRatio: completionTokens > 0
      ? reasoningTokens / completionTokens
      : 0,
    totalTokens,
    ...(input.finishReason ? { finishReason: input.finishReason } : {}),
    latencyMs: input.latencyMs,
    timestamp: Date.now(),
    provider: input.provider,
    cacheKey: input.envelope.cacheKey,
    stablePrefixHash: input.envelope.stablePrefixHash,
    dynamicPayloadHash: input.envelope.dynamicPayloadHash,
    requestBodyChars: input.envelope.requestBodyChars,
    ...(input.decisionReason ? { decisionReason: input.decisionReason } : {}),
  };
}

export function cacheHitRatio(input: {
  promptTokens: number;
  cachedPromptTokens: number;
}): number {
  return input.promptTokens > 0
    ? input.cachedPromptTokens / input.promptTokens
    : 0;
}

function nonNegativeInteger(value: unknown, fallback = 0): number {
  const parsed = Number(value);
  return Number.isFinite(parsed) && parsed > 0
    ? Math.floor(parsed)
    : fallback;
}
