import { describe, expect, it } from "vitest";

import { buildLlmUsageRecord, cacheHitRatio } from "../../src/llm/usage-telemetry.js";
import type { PromptEnvelope } from "../../src/prompt/prompt-envelope.js";

describe("LLM usage telemetry", () => {
  it("extracts cached and uncached prompt tokens from OpenAI-compatible usage", () => {
    const record = buildLlmUsageRecord({
      roundId: "round-1",
      envelope,
      tickId: 1,
      provider: "openai-compatible",
      latencyMs: 12,
      usage: {
        prompt_tokens: 120,
        completion_tokens: 30,
        total_tokens: 150,
        prompt_tokens_details: {
          cached_tokens: 100,
        },
        completion_tokens_details: {
          reasoning_tokens: 24,
        },
      },
      finishReason: "stop",
    });

    expect(record.cachedPromptTokens).toBe(100);
    expect(record.uncachedPromptTokens).toBe(20);
    expect(record.reasoningTokens).toBe(24);
    expect(record.visibleCompletionTokens).toBe(6);
    expect(record.reasoningRatio).toBeCloseTo(24 / 30);
    expect(record.finishReason).toBe("stop");
    expect(cacheHitRatio(record)).toBeCloseTo(100 / 120);
  });

  it("defaults cached tokens to zero when provider omits details", () => {
    const record = buildLlmUsageRecord({
      roundId: "round-1",
      envelope,
      tickId: 1,
      provider: "openai-compatible",
      latencyMs: 12,
      usage: {
        prompt_tokens: 10,
      },
    });

    expect(record.cachedPromptTokens).toBe(0);
    expect(record.uncachedPromptTokens).toBe(10);
    expect(record.reasoningTokens).toBe(0);
    expect(record.visibleCompletionTokens).toBe(0);
    expect(record.reasoningRatio).toBe(0);
  });

  it("clamps provider reasoning tokens to completion tokens", () => {
    const record = buildLlmUsageRecord({
      roundId: "round-2",
      envelope,
      tickId: 2,
      provider: "openai-compatible",
      latencyMs: 12,
      usage: {
        completion_tokens: 20,
        completion_tokens_details: {
          reasoning_tokens: 25,
        },
      },
    });

    expect(record.reasoningTokens).toBe(20);
    expect(record.visibleCompletionTokens).toBe(0);
    expect(record.reasoningRatio).toBe(1);
  });

  it("supports DeepSeek prompt cache usage fields", () => {
    const record = buildLlmUsageRecord({
      roundId: "round-3",
      envelope,
      tickId: 3,
      provider: "openai-compatible",
      latencyMs: 12,
      usage: {
        prompt_tokens: 120,
        prompt_cache_hit_tokens: 96,
        prompt_cache_miss_tokens: 24,
      },
    });

    expect(record.cachedPromptTokens).toBe(96);
    expect(record.uncachedPromptTokens).toBe(24);
  });
});

const envelope: PromptEnvelope = {
  workspaceId: "/tmp/workspace",
  recordSig: "sr_usage",
  agentId: "agent-a",
  stage: "proposal",
  model: "model-a",
  schemaVersion: "v1",
  cacheKey: "cache-key",
  stablePrefixHash: "stable",
  dynamicPayloadHash: "dynamic",
  requestBodyChars: 100,
  stablePrefix: [{ role: "system", content: "stable" }],
  dynamicPayload: { tickId: 1 },
  outputSchemaHint: "{}",
};
