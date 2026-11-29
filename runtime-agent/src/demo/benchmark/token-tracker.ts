/**
 * Token Tracker — accumulates token usage across benchmark runs.
 */

export interface TokenUsageRecord {
  /** Unique round identifier */
  roundId: string;
  /** Agent ID that made the LLM call */
  agentId: string;
  /** "proposal" or "review" */
  stage: string;
  /** Model name used */
  model: string;
  /** Tick number */
  tickId: number;
  /** Prompt tokens consumed */
  promptTokens: number;
  /** Prompt tokens reported as served from provider cache */
  cachedPromptTokens?: number;
  /** Prompt tokens not served from provider cache */
  uncachedPromptTokens?: number;
  /** Completion tokens consumed */
  completionTokens: number;
  /** Completion tokens used for hidden/provider reasoning */
  reasoningTokens?: number;
  /** Completion tokens remaining after reasoning tokens are removed */
  visibleCompletionTokens?: number;
  /** Total tokens (prompt + completion) */
  totalTokens: number;
  /** Provider stop reason, including `length` when an output cap truncates JSON */
  finishReason?: string;
  /** Wall-clock latency in milliseconds */
  latencyMs: number;
  /** Timestamp of the call */
  timestamp: number;
  /** Provider name */
  provider?: string;
  /** Stable cache key for this request */
  cacheKey?: string;
  /** Stable prefix hash */
  stablePrefixHash?: string;
  /** Dynamic payload hash */
  dynamicPayloadHash?: string;
  /** Serialized request body size */
  requestBodyChars?: number;
  /** Decision reason from the policy layer */
  decisionReason?: string;
}

export interface TickTokenSummary {
  tickId: number;
  calls: number;
  promptTokens: number;
  cachedPromptTokens: number;
  uncachedPromptTokens: number;
  completionTokens: number;
  reasoningTokens: number;
  visibleCompletionTokens: number;
  reasoningRatio: number;
  totalTokens: number;
  latencyMs: number;
  byAgent: Map<string, { calls: number; tokens: number }>;
}

export interface ScenarioTokenSummary {
  scenarioName: string;
  tickCount: number;
  totalCalls: number;
  totalPromptTokens: number;
  totalCachedPromptTokens: number;
  totalUncachedPromptTokens: number;
  totalCompletionTokens: number;
  totalReasoningTokens: number;
  totalVisibleCompletionTokens: number;
  reasoningRatio: number;
  totalTokens: number;
  totalLatencyMs: number;
  avgTokensPerTick: number;
  avgLatencyPerCallMs: number;
  cacheHitRatio: number;
  ticks: TickTokenSummary[];
  byAgent: Map<string, { calls: number; tokens: number; avgTokensPerCall: number }>;
  byStage: Map<string, { calls: number; tokens: number; cachedPromptTokens: number; uncachedPromptTokens: number; cacheHitRatio: number }>;
  byCacheKey: Map<string, { calls: number; promptTokens: number; cachedPromptTokens: number; uncachedPromptTokens: number; cacheHitRatio: number }>;
}

export class TokenTracker {
  #records: TokenUsageRecord[] = [];

  recordUsage(record: TokenUsageRecord): void {
    this.#records.push(record);
  }

  get records(): readonly TokenUsageRecord[] {
    return this.#records;
  }

  get totalTokens(): number {
    return this.#records.reduce((sum, r) => sum + r.totalTokens, 0);
  }

  get totalPromptTokens(): number {
    return this.#records.reduce((sum, r) => sum + r.promptTokens, 0);
  }

  get totalCompletionTokens(): number {
    return this.#records.reduce((sum, r) => sum + r.completionTokens, 0);
  }

  get totalReasoningTokens(): number {
    return this.#records.reduce((sum, r) => sum + (r.reasoningTokens ?? 0), 0);
  }

  get totalVisibleCompletionTokens(): number {
    return this.#records.reduce(
      (sum, r) => sum + (r.visibleCompletionTokens ?? Math.max(
        r.completionTokens - (r.reasoningTokens ?? 0),
        0,
      )),
      0,
    );
  }

  get totalCachedPromptTokens(): number {
    return this.#records.reduce((sum, r) => sum + (r.cachedPromptTokens ?? 0), 0);
  }

  get totalUncachedPromptTokens(): number {
    return this.#records.reduce((sum, r) => sum + (r.uncachedPromptTokens ?? r.promptTokens), 0);
  }

  get totalCalls(): number {
    return this.#records.length;
  }

  get totalLatencyMs(): number {
    return this.#records.reduce((sum, r) => sum + r.latencyMs, 0);
  }

  /** Reset all accumulated data */
  reset(): void {
    this.#records = [];
  }

  /** Build per-tick summaries */
  buildTickSummaries(): TickTokenSummary[] {
    const byTick = new Map<number, TokenUsageRecord[]>();
    for (const r of this.#records) {
      const list = byTick.get(r.tickId) ?? [];
      list.push(r);
      byTick.set(r.tickId, list);
    }

    const summaries: TickTokenSummary[] = [];
    for (const [tickId, records] of byTick) {
      const byAgent = new Map<string, { calls: number; tokens: number }>();
      for (const r of records) {
        const entry = byAgent.get(r.agentId) ?? { calls: 0, tokens: 0 };
        entry.calls += 1;
        entry.tokens += r.totalTokens;
        byAgent.set(r.agentId, entry);
      }

      const completionTokens = records.reduce((s, r) => s + r.completionTokens, 0);
      const reasoningTokens = records.reduce((s, r) => s + (r.reasoningTokens ?? 0), 0);
      summaries.push({
        tickId,
        calls: records.length,
        promptTokens: records.reduce((s, r) => s + r.promptTokens, 0),
        cachedPromptTokens: records.reduce((s, r) => s + (r.cachedPromptTokens ?? 0), 0),
        uncachedPromptTokens: records.reduce((s, r) => s + (r.uncachedPromptTokens ?? r.promptTokens), 0),
        completionTokens,
        reasoningTokens,
        visibleCompletionTokens: records.reduce(
          (s, r) => s + (r.visibleCompletionTokens ?? Math.max(
            r.completionTokens - (r.reasoningTokens ?? 0),
            0,
          )),
          0,
        ),
        reasoningRatio: completionTokens > 0
          ? reasoningTokens / completionTokens
          : 0,
        totalTokens: records.reduce((s, r) => s + r.totalTokens, 0),
        latencyMs: records.reduce((s, r) => s + r.latencyMs, 0),
        byAgent,
      });
    }

    summaries.sort((a, b) => a.tickId - b.tickId);
    return summaries;
  }

  /** Build a full scenario summary */
  buildScenarioSummary(scenarioName: string, tickCount: number): ScenarioTokenSummary {
    const ticks = this.buildTickSummaries();
    const byAgent = new Map<string, { calls: number; tokens: number; avgTokensPerCall: number }>();
    const byStage = new Map<string, { calls: number; tokens: number; cachedPromptTokens: number; uncachedPromptTokens: number; cacheHitRatio: number }>();
    const byCacheKey = new Map<string, { calls: number; promptTokens: number; cachedPromptTokens: number; uncachedPromptTokens: number; cacheHitRatio: number }>();

    for (const r of this.#records) {
      const agentEntry = byAgent.get(r.agentId) ?? { calls: 0, tokens: 0, avgTokensPerCall: 0 };
      agentEntry.calls += 1;
      agentEntry.tokens += r.totalTokens;
      agentEntry.avgTokensPerCall = Math.round(agentEntry.tokens / agentEntry.calls);
      byAgent.set(r.agentId, agentEntry);

      const stageEntry = byStage.get(r.stage) ?? {
        calls: 0,
        tokens: 0,
        cachedPromptTokens: 0,
        uncachedPromptTokens: 0,
        cacheHitRatio: 0,
      };
      stageEntry.calls += 1;
      stageEntry.tokens += r.totalTokens;
      stageEntry.cachedPromptTokens += r.cachedPromptTokens ?? 0;
      stageEntry.uncachedPromptTokens += r.uncachedPromptTokens ?? r.promptTokens;
      const stagePromptTokens = stageEntry.cachedPromptTokens + stageEntry.uncachedPromptTokens;
      stageEntry.cacheHitRatio = stagePromptTokens > 0
        ? stageEntry.cachedPromptTokens / stagePromptTokens
        : 0;
      byStage.set(r.stage, stageEntry);

      const cacheKey = r.cacheKey ?? `${r.agentId}:${r.stage}:${r.model}:no-cache-key`;
      const cacheEntry = byCacheKey.get(cacheKey) ?? {
        calls: 0,
        promptTokens: 0,
        cachedPromptTokens: 0,
        uncachedPromptTokens: 0,
        cacheHitRatio: 0,
      };
      cacheEntry.calls += 1;
      cacheEntry.promptTokens += r.promptTokens;
      cacheEntry.cachedPromptTokens += r.cachedPromptTokens ?? 0;
      cacheEntry.uncachedPromptTokens += r.uncachedPromptTokens ?? r.promptTokens;
      cacheEntry.cacheHitRatio = cacheEntry.promptTokens > 0
        ? cacheEntry.cachedPromptTokens / cacheEntry.promptTokens
        : 0;
      byCacheKey.set(cacheKey, cacheEntry);
    }

    return {
      scenarioName,
      tickCount,
      totalCalls: this.totalCalls,
      totalPromptTokens: this.totalPromptTokens,
      totalCachedPromptTokens: this.totalCachedPromptTokens,
      totalUncachedPromptTokens: this.totalUncachedPromptTokens,
      totalCompletionTokens: this.totalCompletionTokens,
      totalReasoningTokens: this.totalReasoningTokens,
      totalVisibleCompletionTokens: this.totalVisibleCompletionTokens,
      reasoningRatio: this.totalCompletionTokens > 0
        ? this.totalReasoningTokens / this.totalCompletionTokens
        : 0,
      totalTokens: this.totalTokens,
      totalLatencyMs: this.totalLatencyMs,
      avgTokensPerTick: tickCount > 0 ? Math.round(this.totalTokens / tickCount) : 0,
      avgLatencyPerCallMs:
        this.totalCalls > 0
          ? Math.round((this.totalLatencyMs / this.totalCalls) * 100) / 100
          : 0,
      cacheHitRatio:
        this.totalPromptTokens > 0
          ? this.totalCachedPromptTokens / this.totalPromptTokens
          : 0,
      ticks,
      byAgent,
      byStage,
      byCacheKey,
    };
  }
}
