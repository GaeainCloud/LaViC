/**
 * Benchmark Report — formats and outputs benchmark results to console and JSON.
 */

import { writeFile, mkdir } from "node:fs/promises";
import path from "node:path";
import type { ScenarioTokenSummary } from "./token-tracker.js";

const HLINE =
  "\u2550\u2550\u2550\u2550\u2550\u2550\u2550\u2550\u2550\u2550\u2550\u2550\u2550\u2550\u2550\u2550\u2550\u2550\u2550\u2550\u2550\u2550\u2550\u2550\u2550\u2550\u2550\u2550\u2550\u2550\u2550\u2550\u2550\u2550\u2550\u2550\u2550\u2550\u2550\u2550\u2550\u2550";

function padRight(text: string, width: number): string {
  return text.padEnd(width);
}

function formatNumber(value: number): string {
  return value.toLocaleString();
}

function formatMs(ms: number): string {
  if (ms >= 60_000) {
    const minutes = Math.floor(ms / 60_000);
    const seconds = Math.round((ms % 60_000) / 1000);
    return `${minutes}m ${seconds}s`;
  }
  if (ms >= 1000) {
    return `${(ms / 1000).toFixed(1)}s`;
  }
  return `${Math.round(ms)}ms`;
}

function formatPercent(value: number): string {
  return `${(value * 100).toFixed(2)}%`;
}

function printScenarioSummary(summary: ScenarioTokenSummary): string[] {
  const lines: string[] = [];
  const labelW = 26;

  lines.push(`  ${summary.scenarioName} (${summary.tickCount} ticks)`);
  lines.push(`  ${"Total tokens:".padEnd(labelW)}${formatNumber(summary.totalTokens)}`);
  lines.push(
    `  ${"Prompt tokens:".padEnd(labelW)}${formatNumber(summary.totalPromptTokens)}`,
  );
  lines.push(
    `  ${"Cached prompt:".padEnd(labelW)}${formatNumber(summary.totalCachedPromptTokens)} (${formatPercent(summary.cacheHitRatio)})`,
  );
  lines.push(
    `  ${"Uncached prompt:".padEnd(labelW)}${formatNumber(summary.totalUncachedPromptTokens)}`,
  );
  lines.push(
    `  ${"Completion tokens:".padEnd(labelW)}${formatNumber(summary.totalCompletionTokens)}`,
  );
  lines.push(
    `  ${"Reasoning tokens:".padEnd(labelW)}${formatNumber(summary.totalReasoningTokens)} (${formatPercent(summary.reasoningRatio)})`,
  );
  lines.push(
    `  ${"Visible completion:".padEnd(labelW)}${formatNumber(summary.totalVisibleCompletionTokens)}`,
  );
  lines.push(
    `  ${"Avg tokens/tick:".padEnd(labelW)}${formatNumber(summary.avgTokensPerTick)}`,
  );
  lines.push(
    `  ${"Avg latency/call:".padEnd(labelW)}${formatMs(summary.avgLatencyPerCallMs)}`,
  );
  lines.push(
    `  ${"LLM calls:".padEnd(labelW)}${formatNumber(summary.totalCalls)}`,
  );
  lines.push(
    `  ${"Total latency:".padEnd(labelW)}${formatMs(summary.totalLatencyMs)}`,
  );
  lines.push("");

  // Per-agent breakdown
  if (summary.byAgent.size > 0) {
    lines.push(`  Agent breakdown:`);
    for (const [agentId, stats] of summary.byAgent) {
      lines.push(
        `    ${agentId}: ${formatNumber(stats.calls)} calls, ${formatNumber(stats.tokens)} tokens (avg ${formatNumber(stats.avgTokensPerCall)}/call)`,
      );
    }
    lines.push("");
  }

  // Per-stage breakdown
  if (summary.byStage.size > 0) {
    lines.push(`  Stage breakdown:`);
    for (const [stage, stats] of summary.byStage) {
      lines.push(
        `    ${stage}: ${formatNumber(stats.calls)} calls, ${formatNumber(stats.tokens)} tokens, cache ${formatPercent(stats.cacheHitRatio)}`,
      );
    }
    lines.push("");
  }

  if (summary.byCacheKey.size > 0) {
    lines.push(`  Cache key breakdown:`);
    for (const [cacheKey, stats] of Array.from(summary.byCacheKey).slice(0, 8)) {
      lines.push(
        `    ${cacheKey}: ${formatNumber(stats.calls)} calls, prompt ${formatNumber(stats.promptTokens)}, cached ${formatPercent(stats.cacheHitRatio)}`,
      );
    }
    lines.push("");
  }

  return lines;
}

export function printReport(params: {
  summaries: ScenarioTokenSummary[];
  provider: string;
  model: string;
  totalRuntimeMs: number;
  reportPath?: string;
}): string[] {
  const lines: string[] = [];

  lines.push("");
  lines.push(HLINE);
  lines.push("  runtime-agent Benchmark Report");
  lines.push(
    `  Timestamp: ${new Date().toISOString()}`,
  );
  lines.push(`  Provider:  ${params.provider}`);
  lines.push(`  Model:     ${params.model}`);
  lines.push(HLINE);
  lines.push("");

  for (const summary of params.summaries) {
    lines.push(...printScenarioSummary(summary));
  }

  // Overall stats
  const totalTokens = params.summaries.reduce((s, r) => s + r.totalTokens, 0);
  const totalCalls = params.summaries.reduce((s, r) => s + r.totalCalls, 0);
  const totalLatency = params.summaries.reduce((s, r) => s + r.totalLatencyMs, 0);
  const totalPromptTokens = params.summaries.reduce((s, r) => s + r.totalPromptTokens, 0);
  const totalCachedPromptTokens = params.summaries.reduce((s, r) => s + r.totalCachedPromptTokens, 0);
  const totalUncachedPromptTokens = params.summaries.reduce((s, r) => s + r.totalUncachedPromptTokens, 0);
  const totalCompletionTokens = params.summaries.reduce((s, r) => s + r.totalCompletionTokens, 0);
  const totalReasoningTokens = params.summaries.reduce((s, r) => s + r.totalReasoningTokens, 0);
  const totalVisibleCompletionTokens = params.summaries.reduce((s, r) => s + r.totalVisibleCompletionTokens, 0);

  lines.push(HLINE);
  lines.push("  Overall");
  lines.push(HLINE);
  lines.push(
    `  ${"Total tokens:".padEnd(26)}${formatNumber(totalTokens)}`,
  );
  lines.push(
    `  ${"Prompt tokens:".padEnd(26)}${formatNumber(totalPromptTokens)}`,
  );
  lines.push(
    `  ${"Cached prompt:".padEnd(26)}${formatNumber(totalCachedPromptTokens)} (${formatPercent(totalPromptTokens > 0 ? totalCachedPromptTokens / totalPromptTokens : 0)})`,
  );
  lines.push(
    `  ${"Uncached prompt:".padEnd(26)}${formatNumber(totalUncachedPromptTokens)}`,
  );
  lines.push(
    `  ${"Completion tokens:".padEnd(26)}${formatNumber(totalCompletionTokens)}`,
  );
  lines.push(
    `  ${"Reasoning tokens:".padEnd(26)}${formatNumber(totalReasoningTokens)} (${formatPercent(totalCompletionTokens > 0 ? totalReasoningTokens / totalCompletionTokens : 0)})`,
  );
  lines.push(
    `  ${"Visible completion:".padEnd(26)}${formatNumber(totalVisibleCompletionTokens)}`,
  );
  lines.push(
    `  ${"Total LLM calls:".padEnd(26)}${formatNumber(totalCalls)}`,
  );
  lines.push(
    `  ${"Total LLM latency:".padEnd(26)}${formatMs(totalLatency)}`,
  );
  lines.push(
    `  ${"Total runtime:".padEnd(26)}${formatMs(params.totalRuntimeMs)}`,
  );
  lines.push(`  ${"Scenarios:".padEnd(26)}${params.summaries.length}`);
  lines.push(HLINE);

  if (params.reportPath) {
    lines.push("");
    lines.push(`  Report saved: ${params.reportPath}`);
    lines.push("");
  }

  return lines;
}

export async function writeReportJson(params: {
  summaries: ScenarioTokenSummary[];
  provider: string;
  model: string;
  totalRuntimeMs: number;
  outputPath: string;
}): Promise<void> {
  await mkdir(path.dirname(params.outputPath), { recursive: true });

  const report = {
    title: "runtime-agent Benchmark Report",
    timestamp: new Date().toISOString(),
    provider: params.provider,
    model: params.model,
    totalRuntimeMs: params.totalRuntimeMs,
    overall: {
      totalTokens: params.summaries.reduce((s, r) => s + r.totalTokens, 0),
      totalPromptTokens: params.summaries.reduce((s, r) => s + r.totalPromptTokens, 0),
      totalCachedPromptTokens: params.summaries.reduce((s, r) => s + r.totalCachedPromptTokens, 0),
      totalUncachedPromptTokens: params.summaries.reduce((s, r) => s + r.totalUncachedPromptTokens, 0),
      totalCompletionTokens: params.summaries.reduce((s, r) => s + r.totalCompletionTokens, 0),
      totalReasoningTokens: params.summaries.reduce((s, r) => s + r.totalReasoningTokens, 0),
      totalVisibleCompletionTokens: params.summaries.reduce((s, r) => s + r.totalVisibleCompletionTokens, 0),
      reasoningRatio: (() => {
        const completion = params.summaries.reduce((s, r) => s + r.totalCompletionTokens, 0);
        const reasoning = params.summaries.reduce((s, r) => s + r.totalReasoningTokens, 0);
        return completion > 0 ? reasoning / completion : 0;
      })(),
      cacheHitRatio: (() => {
        const prompt = params.summaries.reduce((s, r) => s + r.totalPromptTokens, 0);
        const cached = params.summaries.reduce((s, r) => s + r.totalCachedPromptTokens, 0);
        return prompt > 0 ? cached / prompt : 0;
      })(),
      totalCalls: params.summaries.reduce((s, r) => s + r.totalCalls, 0),
      totalLatencyMs: params.summaries.reduce((s, r) => s + r.totalLatencyMs, 0),
      scenarioCount: params.summaries.length,
    },
    scenarios: params.summaries.map((s) => ({
      name: s.scenarioName,
      tickCount: s.tickCount,
      totalTokens: s.totalTokens,
      totalPromptTokens: s.totalPromptTokens,
      totalCachedPromptTokens: s.totalCachedPromptTokens,
      totalUncachedPromptTokens: s.totalUncachedPromptTokens,
      cacheHitRatio: s.cacheHitRatio,
      totalCompletionTokens: s.totalCompletionTokens,
      totalReasoningTokens: s.totalReasoningTokens,
      totalVisibleCompletionTokens: s.totalVisibleCompletionTokens,
      reasoningRatio: s.reasoningRatio,
      totalCalls: s.totalCalls,
      totalLatencyMs: s.totalLatencyMs,
      avgTokensPerTick: s.avgTokensPerTick,
      avgLatencyPerCallMs: s.avgLatencyPerCallMs,
      byAgent: Object.fromEntries(s.byAgent),
      byStage: Object.fromEntries(s.byStage),
      byCacheKey: Object.fromEntries(s.byCacheKey),
      perTick: s.ticks.map((t) => ({
        tickId: t.tickId,
        calls: t.calls,
        promptTokens: t.promptTokens,
        cachedPromptTokens: t.cachedPromptTokens,
        uncachedPromptTokens: t.uncachedPromptTokens,
        completionTokens: t.completionTokens,
        reasoningTokens: t.reasoningTokens,
        visibleCompletionTokens: t.visibleCompletionTokens,
        reasoningRatio: t.reasoningRatio,
        totalTokens: t.totalTokens,
        latencyMs: t.latencyMs,
        byAgent: Object.fromEntries(t.byAgent),
      })),
    })),
  };

  await writeFile(params.outputPath, JSON.stringify(report, null, 2), "utf-8");
}
