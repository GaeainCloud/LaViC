/**
 * Benchmark Runner — runs air-strike scenarios through the runtime-agent
 * pipeline and measures decision quality and token consumption.
 *
 * Usage:
 *   Mock provider:  npm run demo:bench
 *   Real provider:  RUNTIME_AGENT_LLM_PROVIDER=openai-compatible \
 *                   RUNTIME_AGENT_LLM_API_KEY=sk-... \
 *                   RUNTIME_AGENT_LLM_BASE_URL=https://api.deepseek.com/v1 \
 *                   npm run demo:bench
 *
 * Env vars:
 *   RUNTIME_AGENT_LLM_PROVIDER      "mock" | "openai-compatible" (default: mock)
 *   RUNTIME_AGENT_LLM_API_KEY       API key string
 *   RUNTIME_AGENT_LLM_BASE_URL      API base URL
 *   RUNTIME_AGENT_LLM_PLANNER_MODEL  Model for planner agents
 *   RUNTIME_AGENT_LLM_REVIEWER_MODEL Model for reviewer agents
 *   BENCH_SCENARIOS                  Comma-separated indices: "1" or "1,2,3" (default: all)
 *   BENCH_MAX_TICKS                  Limit ticks per scenario (default: fixture count)
 *   LOG_LEVEL                        pino log level (default: info)
 */

import path from "node:path";
import { tmpdir } from "node:os";

import pino from "pino";

import { AgentExecutor } from "../agents/executor.js";
import { RuntimeAuditLogger } from "../audit/runtime-audit.js";
import {
  type LlmProvider,
  OpenAiCompatibleLlmProvider,
  createLlmProvider,
} from "../llm/provider.js";
import { RuntimeManager } from "../runtime/runtime-manager.js";
import type { RuntimeAgentConfig } from "../schemas/runtime.js";
import { FixtureControlPlane } from "./benchmark/fixture-control-plane.js";
import { loadFixture, type FixtureManifest } from "./benchmark/fixture-loader.js";
import { printReport, writeReportJson } from "./benchmark/report.js";
import { TokenTracker, type ScenarioTokenSummary } from "./benchmark/token-tracker.js";

// ── Fixture paths (relative to project root) ──────────────────────────────

const FIXTURE_DIR = path.join(process.cwd(), "fixtures", "benchmark");
const SCENARIO_FILES = [
  path.join(FIXTURE_DIR, "scenario-1-simple-strike.json"),
  path.join(FIXTURE_DIR, "scenario-2-sequential-strikes.json"),
  path.join(FIXTURE_DIR, "scenario-3-concurrent-multi-target.json"),
];

// ── Config ─────────────────────────────────────────────────────────────────

function buildConfig(): RuntimeAgentConfig {
  const provider =
    (process.env.RUNTIME_AGENT_LLM_PROVIDER as "mock" | "openai-compatible" | undefined) ??
    "mock";

  return {
    server: { host: "127.0.0.1", port: 8098 },
    controlPlane: {
      baseUrl: "http://127.0.0.1:3013",
      requestTimeoutMs: 5000,
      reconnectDelayMs: 1000,
    },
    runtime: {
      defaultTickHz: 1,
      snapshotCacheMs: 300,
      proposalTimeoutMs: 300,
      reviewTimeoutMs: 150,
    },
    models: {
      defaults: {
        planner:
          process.env.RUNTIME_AGENT_LLM_PLANNER_MODEL ?? "deepseek-chat",
        reviewer:
          process.env.RUNTIME_AGENT_LLM_REVIEWER_MODEL ?? "deepseek-chat",
        extractor:
          process.env.RUNTIME_AGENT_LLM_EXTRACTOR_MODEL ?? "deepseek-chat",
      },
    },
    llm: {
      provider,
      baseUrl:
        process.env.RUNTIME_AGENT_LLM_BASE_URL ?? "https://api.openai.com/v1",
      apiKeyEnv: process.env.RUNTIME_AGENT_LLM_API_KEY_ENV ?? "OPENAI_API_KEY",
      apiKey: process.env.RUNTIME_AGENT_LLM_API_KEY,
      temperature: process.env.RUNTIME_AGENT_LLM_TEMPERATURE
        ? Number(process.env.RUNTIME_AGENT_LLM_TEMPERATURE)
        : 0.2,
    },
    logging: {
      level: (process.env.LOG_LEVEL as RuntimeAgentConfig["logging"]["level"]) ?? "info",
      auditFilePath: path.join(tmpdir(), "benchmark.audit.ndjson"),
    },
    workspaces: {
      root: path.join(process.cwd(), "examples"),
    },
  } satisfies RuntimeAgentConfig;
}

// ── Runner ─────────────────────────────────────────────────────────────────

async function runScenario(
  manifest: FixtureManifest,
  config: RuntimeAgentConfig,
  logger: pino.Logger,
  maxTicks?: number,
): Promise<ScenarioTokenSummary> {
  const recordSig = `${manifest.name.replace(/\s+/g, "_").toLowerCase()}_bench`;
  const workspacePath = path.join(config.workspaces.root, "workspace-air-strike");
  const repoTmpPath = path.join(process.cwd(), "tmp");

  await import("node:fs/promises").then(({ mkdir }) =>
    mkdir(repoTmpPath, { recursive: true }),
  );

  // Components
  const controlPlane = new FixtureControlPlane(recordSig, manifest);
  const tokenTracker = new TokenTracker();

  const llmProvider = createLlmProvider(config);
  if (llmProvider instanceof OpenAiCompatibleLlmProvider) {
    llmProvider.setUsageCallback((record) => tokenTracker.recordUsage(record));
  }

  const agentExecutor = new AgentExecutor({ provider: llmProvider });
  const audit = new RuntimeAuditLogger(
    path.join(repoTmpPath, `bench-${recordSig}.audit.ndjson`),
  );

  const manager = new RuntimeManager({
    controlPlane,
    agentExecutor,
    llmProvider,
    audit,
    logger,
    config,
  });

  // Load and start
  const loadResult = await manager.loadScenario({
    recordSig,
    workspacePath,
  });
  logger.info(loadResult, `Scenario loaded: ${manifest.name}`);

  await manager.startSession({
    recordSig,
    workflow: "default",
    mode: "decide",
    autoWorldTick: false,
    autoDecision: true,
  });

  // Run remaining ticks (startSession already ran tick 1)
  const totalTicks = maxTicks != null ? Math.min(maxTicks, manifest.tickCount) : manifest.tickCount;
  for (let i = 1; i < totalTicks; i++) {
    await manager.runTick(recordSig);
    if ((i + 1) % 10 === 0 || i + 1 === totalTicks) {
      logger.info(
        { tick: i + 1, total: totalTicks },
        `Benchmark progress: ${manifest.name}`,
      );
    }
  }

  // Cleanup
  await manager.close();

  const summary = tokenTracker.buildScenarioSummary(manifest.name, totalTicks);
  logger.info(
    {
      totalTokens: summary.totalTokens,
      totalCalls: summary.totalCalls,
      avgTokensPerTick: summary.avgTokensPerTick,
    },
    `Scenario complete: ${manifest.name}`,
  );

  return summary;
}

// ── Main ───────────────────────────────────────────────────────────────────

async function main() {
  const totalStartTime = Date.now();
  const config = buildConfig();
  const logger = pino({ level: config.logging.level });

  // Parse optional env vars
  const maxTicksEnv = process.env.BENCH_MAX_TICKS;
  const maxTicks = maxTicksEnv ? Number(maxTicksEnv) : undefined;
  const scenarioFilter = process.env.BENCH_SCENARIOS
    ? new Set(process.env.BENCH_SCENARIOS.split(",").map((s) => Number(s.trim())))
    : null;

  logger.info(
    {
      provider: config.llm.provider,
      model: config.models.defaults.planner,
      maxTicks: maxTicks ?? "unlimited",
      scenarios: scenarioFilter ? [...scenarioFilter].join(",") : "all",
    },
    "Starting runtime-agent benchmark",
  );

  // Load and filter fixtures
  const manifests: FixtureManifest[] = [];
  for (let i = 0; i < SCENARIO_FILES.length; i++) {
    if (scenarioFilter && !scenarioFilter.has(i + 1)) continue;
    const fixturePath = SCENARIO_FILES[i];
    const manifest = await loadFixture(fixturePath);
    const runTicks = maxTicks != null ? Math.min(maxTicks, manifest.tickCount) : manifest.tickCount;
    logger.info(
      { name: manifest.name, tickCount: manifest.tickCount, runTicks, path: fixturePath },
      "Fixture loaded",
    );
    manifests.push(manifest);
  }

  // Run selected scenarios
  const summaries: ScenarioTokenSummary[] = [];
  for (const manifest of manifests) {
    const runTicks = maxTicks != null ? Math.min(maxTicks, manifest.tickCount) : manifest.tickCount;
    logger.info(`Running scenario: ${manifest.name} (${runTicks} / ${manifest.tickCount} ticks)`);
    const summary = await runScenario(manifest, config, logger, maxTicks);
    summaries.push(summary);
  }

  const totalRuntimeMs = Date.now() - totalStartTime;

  // Print report
  const reportPath = path.join(
    process.cwd(),
    "tmp",
    `runtime-agent-benchmark-${new Date().toISOString().replace(/[:.]/g, "-")}.json`,
  );
  await writeReportJson({
    summaries,
    provider: config.llm.provider,
    model: config.models.defaults.planner,
    totalRuntimeMs,
    outputPath: reportPath,
  });

  const lines = printReport({
    summaries,
    provider: config.llm.provider,
    model: config.models.defaults.planner,
    totalRuntimeMs,
    reportPath: path.relative(process.cwd(), reportPath),
  });
  for (const line of lines) {
    console.log(line);
  }
}

void main().catch((error) => {
  console.error("Benchmark failed:", error);
  process.exitCode = 1;
});
