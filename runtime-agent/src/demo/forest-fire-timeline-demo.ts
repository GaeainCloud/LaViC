import { promises as fs } from "node:fs";
import path from "node:path";
import { tmpdir } from "node:os";

import pino from "pino";

import { AgentExecutor } from "../agents/executor.js";
import { RuntimeAuditLogger } from "../audit/runtime-audit.js";
import {
  TimelineDemoControlPlane,
  createForestFireDemoFrames,
} from "../control-plane/timeline-demo.js";
import { createLlmProvider } from "../llm/provider.js";
import { RuntimeManager } from "../runtime/runtime-manager.js";
import type { RuntimeAgentConfig } from "../schemas/runtime.js";

async function main() {
  const recordSig = "sr_forest_fire_timeline_demo";
  const extraTicks = process.env.RUNTIME_AGENT_DEMO_EXTRA_TICKS
    ? Number(process.env.RUNTIME_AGENT_DEMO_EXTRA_TICKS)
    : 2;
  const fastFireMode = process.env.RUNTIME_AGENT_DEMO_FAST_FIRE === "1";
  const workspacePath = path.join(
    process.cwd(),
    "examples",
    "workspace-forest-fire",
  );
  const repoTmpPath = path.join(process.cwd(), "tmp");
  const outputPath = path.join(
    repoTmpPath,
    "runtime-agent-forest-fire-demo.json",
  );
  const logPath = path.join(
    repoTmpPath,
    "runtime-agent-forest-fire-demo.log",
  );
  await fs.mkdir(repoTmpPath, { recursive: true });
  const logger = pino(
    { level: "info" },
    pino.destination({
      dest: logPath,
      sync: true,
    }),
  );
  const config = {
    server: { host: "127.0.0.1", port: 8096 },
    controlPlane: {
      baseUrl: "http://127.0.0.1:3013",
      requestTimeoutMs: 1000,
      reconnectDelayMs: 250,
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
          process.env.RUNTIME_AGENT_LLM_PLANNER_MODEL ?? "mock-planner",
        reviewer:
          process.env.RUNTIME_AGENT_LLM_REVIEWER_MODEL ?? "mock-reviewer",
        extractor:
          process.env.RUNTIME_AGENT_LLM_EXTRACTOR_MODEL ?? "mock-extractor",
      },
    },
    llm: {
      provider:
        (process.env.RUNTIME_AGENT_LLM_PROVIDER as "mock" | "openai-compatible" | undefined) ??
        "mock",
      baseUrl:
        process.env.RUNTIME_AGENT_LLM_BASE_URL ?? "https://api.openai.com/v1",
      apiKeyEnv:
        process.env.RUNTIME_AGENT_LLM_API_KEY_ENV ?? "OPENAI_API_KEY",
      apiKey: process.env.RUNTIME_AGENT_LLM_API_KEY,
      temperature: process.env.RUNTIME_AGENT_LLM_TEMPERATURE
        ? Number(process.env.RUNTIME_AGENT_LLM_TEMPERATURE)
        : 0.2,
    },
    logging: {
      level: "info",
      auditFilePath: path.join(tmpdir(), "runtime-agent-forest-fire-demo.audit"),
    },
    workspaces: {
      root: path.join(process.cwd(), "examples"),
    },
  } satisfies RuntimeAgentConfig;

  const manager = new RuntimeManager({
    controlPlane: new TimelineDemoControlPlane({
      recordSig,
      frames: fastFireMode
        ? (() => {
            const fastFrame = createForestFireDemoFrames(recordSig)[1];
            const reorderedEvents = [...(fastFrame?.events ?? [])].sort((left, right) =>
              left.type === "fire_source_detected" ? -1 : right.type === "fire_source_detected" ? 1 : 0,
            );
            return [
              {
                ...fastFrame,
                tickId: 1,
                simTime: 1,
                events: reorderedEvents.map((event, index) => ({
                  ...event,
                  tickId: 1,
                  simTime: 1,
                  eventId: `${event.eventId}_fast_${index}`,
                })),
              },
            ];
          })()
        : undefined,
    }),
    audit: new RuntimeAuditLogger(
      path.join(tmpdir(), "runtime-agent-forest-fire-demo.audit.ndjson"),
    ),
    logger,
    config,
    agentExecutor: new AgentExecutor({ provider: createLlmProvider(config) }),
  });

  try {
    await manager.loadScenario({ recordSig, workspacePath });
    await manager.startSession({
      recordSig,
      workflow: "default",
      autoSchedule: false,
    });
    for (let tick = 0; tick < extraTicks; tick += 1) {
      await manager.runTick(recordSig);
    }

    const totalTicks = 1 + extraTicks;

    const transcript = {
      recordSig,
      workspacePath,
      logPath,
      llmProvider: config.llm.provider,
      plannerModel: config.models.defaults.planner,
      reviewerModel: config.models.defaults.reviewer,
      fastFireMode,
      totalTicks,
      session: manager.getSessionState(recordSig),
      events: manager.getSessionEvents(recordSig, 20).events,
      ticks: Array.from({ length: totalTicks }, (_, index) =>
        manager.getTickDetail(recordSig, index + 1),
      ),
    };

    await fs.writeFile(outputPath, `${JSON.stringify(transcript, null, 2)}\n`);
    console.log(JSON.stringify({ outputPath, logPath, recordSig }, null, 2));
  } finally {
    await manager.close();
  }
}

void main().catch((error) => {
  console.error(error);
  process.exitCode = 1;
});
