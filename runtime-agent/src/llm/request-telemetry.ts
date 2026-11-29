import { z } from "zod";

const count = z.number().int().nonnegative().nullable();
export const tokenCountsSchema = z.object({
  input: count, cachedInput: count, uncachedInput: count,
  output: count, reasoning: count, visibleOutput: count, total: count,
});
export type TokenCounts = z.infer<typeof tokenCountsSchema>;
export interface ModelRequestRecord {
  requestId: string; agentRunId: string; agentId: string; model: string; provider: string;
  attempt: number; status: "running" | "completed" | "failed" | "cancelled" | "interrupted";
  startedAt: number; completedAt?: number; latencyMs?: number;
  tokens: TokenCounts; finishReason?: string; error?: string;
}
/** Missing provider counters are unknown, including absent cache/reasoning details. */
export function readTokenCounts(raw: unknown): TokenCounts {
  const object = (v: unknown): Record<string, unknown> => v !== null && typeof v === "object" ? v as Record<string, unknown> : {};
  const integer = (v: unknown): number | null => typeof v === "number" && Number.isSafeInteger(v) && v >= 0 ? v : null;
  const u = object(raw);
  const input = integer(u.prompt_tokens ?? u.input_tokens);
  const output = integer(u.completion_tokens ?? u.output_tokens);
  const bounded = (v: unknown, bound: number | null) => { const n = integer(v); return n === null || (bound !== null && n > bound) ? null : n; };
  const cachedInput = bounded(object(u.prompt_tokens_details ?? u.input_tokens_details).cached_tokens ?? u.prompt_cache_hit_tokens, input);
  const reasoning = bounded(object(u.completion_tokens_details ?? u.output_tokens_details).reasoning_tokens, output);
  return { input, output, cachedInput, reasoning,
    uncachedInput: input !== null && cachedInput !== null ? input - cachedInput : null,
    visibleOutput: output !== null && reasoning !== null ? output - reasoning : null,
    total: input !== null && output !== null ? input + output : integer(u.total_tokens) };
}
export const unknownTokens = (): TokenCounts => readTokenCounts(undefined);
