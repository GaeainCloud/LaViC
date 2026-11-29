import path from "node:path";
import { tmpdir } from "node:os";
import Fastify from "fastify";
import pino from "pino";

import { AgentExecutor } from "../agents/executor.js";
import { RuntimeAuditLogger } from "../audit/runtime-audit.js";
import { registerHttpRoutes } from "../api/http/routes.js";
import { createLlmProvider } from "../llm/provider.js";
import { RuntimeManager } from "../runtime/runtime-manager.js";
import type { ControlPlaneGateway } from "../control-plane/client.js";
import { LegacyV1ControlPlane } from "../control-plane/legacy-v1.js";
import { assertV1Mode, resolveV1Config } from "../control-plane/v1-config.js";
import type {
  AuditTickRequest,
  BatchDispatchRequest,
  BatchDispatchResponse,
  RuntimeEvent,
  RuntimeSnapshot,
  RuntimeAgentConfig,
} from "../schemas/runtime.js";

/** Air-strike demo control plane with multi-tick scenario */
class AirStrikeDemoControlPlane implements ControlPlaneGateway {
  #recordSig: string;
  #tick = 0;
  #subscribers = new Set<(event: RuntimeEvent) => void>();
  #latestAcks: Record<string, unknown>[] = [];

  // Frame data: each tick has a phase
  #frames: Array<{
    phase: string;
    simTime: number;
    hasTarget: boolean;
    events: Array<Record<string, unknown>>;
  }> = [
    // Tick 1: Searching
    { phase: "searching", simTime: 1, hasTarget: false, events: [
      { eventId: "evt_pos_1", type: "platform_status", entityId: "SWE", speed: 290, heading: 107 },
    ]},
    // Tick 2: Transit — still no target
    { phase: "transit", simTime: 3, hasTarget: false, events: [
      { eventId: "evt_pos_2", type: "platform_status", entityId: "SWE", speed: 295, heading: 109 },
    ]},
    // Tick 3: TARGET DETECTED
    { phase: "detected", simTime: 6, hasTarget: true, events: [
      { eventId: "evt_pos_3", type: "platform_status", entityId: "SWE", speed: 300, heading: 110 },
      { eventId: "evt_detect_1", type: "target_detected", targetId: "bunker-alpha", targetName: "蓝方碉堡-Alpha", targetType: "bunker", sourceAgentId: "SWE", location: { lon: 120.55, lat: 30.18, hgt: 50 }, handleAgentIds: ["UYK"], confidence: 0.95 },
    ]},
    // Tick 4: Assign — ASSIGN_HANDLE_AGENTS dispatched
    { phase: "assigned", simTime: 8, hasTarget: true, events: [
      { eventId: "evt_pos_4", type: "platform_status", entityId: "SWE", speed: 300, heading: 110 },
    ]},
    // Tick 5: Strike — wTWpSCUl dispatched
    { phase: "striking", simTime: 10, hasTarget: true, events: [
      { eventId: "evt_pos_5", type: "platform_status", entityId: "SWE", speed: 300, heading: 110 },
    ]},
    // Tick 6: Post-strike assessment — BDA confirms hit
    { phase: "struck", simTime: 13, hasTarget: true, events: [
      { eventId: "evt_pos_6", type: "platform_status", entityId: "SWE", speed: 300, heading: 110 },
      { eventId: "evt_bda_1", type: "battle_damage_assessment", targetId: "bunker-alpha", result: "destroyed", confidence: 0.92 },
    ]},
    // Tick 7: Mission complete
    { phase: "struck", simTime: 15, hasTarget: true, events: [
      { eventId: "evt_pos_7", type: "platform_status", entityId: "SWE", speed: 300, heading: 110 },
    ]},
    // Tick 8: Idle
    { phase: "struck", simTime: 18, hasTarget: true, events: [
      { eventId: "evt_pos_8", type: "platform_status", entityId: "SWE", speed: 300, heading: 110 },
    ]},
  ];

  constructor(recordSig: string) {
    this.#recordSig = recordSig;
  }

  async getCapabilities(): Promise<Record<string, unknown>> {
    return { runtime: { snapshot: true, events: true, dispatch: true }, demo: { mode: "air-strike" } };
  }

  async healthCheck(): Promise<{ ok: boolean; error?: string }> {
    return { ok: true };
  }

  async getCommandSchema(_name: string): Promise<Record<string, unknown>> {
    return { name: _name, version: "v1", source: "air-strike-demo" };
  }

  async getSnapshot(): Promise<RuntimeSnapshot> {
    const idx = Math.min(this.#tick, this.#frames.length - 1);
    const frame = this.#frames[idx];
    const tickId = idx + 1;
    this.#tick = idx + 1;

    const detectedEvent = frame.events.find((e) => e.type === "target_detected");
    const bdaEvent = frame.events.find((e) => e.type === "battle_damage_assessment");
    const targetState = frame.hasTarget
      ? {
          targetId: String(detectedEvent?.targetId ?? "bunker-alpha"),
          targetName: String(detectedEvent?.targetName ?? "蓝方碉堡-Alpha"),
          targetType: String(detectedEvent?.targetType ?? "bunker"),
          sourceAgentId: String(detectedEvent?.sourceAgentId ?? "SWE"),
          location:
            detectedEvent?.location ?? {
              lon: 120.55,
              lat: 30.18,
              hgt: 50,
            },
          handleAgentIds: Array.isArray(detectedEvent?.handleAgentIds)
            ? detectedEvent.handleAgentIds
            : ["UYK"],
          confidence:
            typeof detectedEvent?.confidence === "number"
              ? detectedEvent.confidence
              : 0.95,
        }
      : null;

    // Emit events to subscribers
    queueMicrotask(() => {
      for (const evt of frame.events) {
        this.#emit({
          eventId: String(evt.eventId),
          type: String(evt.type),
          recordSig: this.#recordSig,
          tickId,
          simTime: frame.simTime,
          source: { subsystem: "air-strike-demo" },
          payload: evt,
        });
      }
    });

    return {
      recordSig: this.#recordSig,
      sessionId: "air_strike_demo_session",
      schemaVersion: "v1",
      snapshotRef: `snap_air_${tickId}`,
      tickTime: frame.simTime,
      simTime: frame.simTime,
      stepFreq: 1,
      platforms: [
        {
          id: "SWE",
          agentId: "SWE",
          label: "SWE",
          role: "strike_platform",
          group: "red_force",
          status: detectedEvent ? "target_acquired" : bdaEvent ? "mission_complete" : "transit",
          capabilities: ["strike", "observe"],
          position: { lon: 120.2 + idx * 0.05, lat: 30.28 - idx * 0.02, alt: 3000 },
          speed: 300,
          heading: 110,
          health: 1,
        },
        {
          id: "UYK",
          agentId: "UYK",
          label: "UYK",
          role: "mounted_asset",
          group: "red_force",
          status: bdaEvent ? "expended" : "ready",
          capabilities: ["precision_strike"],
          position: { lon: 120.2 + idx * 0.05, lat: 30.28 - idx * 0.02, alt: 3000 },
          health: 1,
        },
      ],
      tracks: targetState
        ? [{
            id: targetState.targetId,
            targetId: targetState.targetId,
            targetType: targetState.targetType,
            type: targetState.targetType,
            label: targetState.targetName,
            targetName: targetState.targetName,
            sourceAgentId: targetState.sourceAgentId,
            confidence: targetState.confidence,
            position: targetState.location,
            location: targetState.location,
          }]
        : [],
      targets: targetState
        ? [{
            id: targetState.targetId,
            targetId: targetState.targetId,
            type: targetState.targetType,
            targetType: targetState.targetType,
            label: targetState.targetName,
            targetName: targetState.targetName,
            detectedBy: targetState.sourceAgentId,
            sourceAgentId: targetState.sourceAgentId,
            handleAgentIds: targetState.handleAgentIds,
            confidence: targetState.confidence,
            location: targetState.location,
          }]
        : [],
      formations: [],
      resourceState: [
        { agentId: "SWE", fuel: 0.75 - idx * 0.05, ammunition: { strike: bdaEvent ? 0 : 1 }, status: bdaEvent ? "mission_complete" : "operational" },
        { agentId: "UYK", ammunition: { precision_strike: bdaEvent ? 0 : 1 }, status: bdaEvent ? "expended" : "ready" },
      ],
      recentEvents: frame.events,
      commandAcks: this.#latestAcks,
      health: { gaeactor: "ready", envSocket: true, hubHttp: true },
    };
  }

  async dispatchBatch(input: BatchDispatchRequest): Promise<BatchDispatchResponse> {
    // Parse commands to generate intelligent acks
    const results = input.commands.map((cmd) => {
      const payload = typeof cmd.payload === "object" && cmd.payload ? cmd.payload as Record<string, unknown> : {};
      const action = String(payload.action || "");
      const actionMap: Record<string, string> = {
        Heading: "accepted",
        Height: "accepted",
        Speed: "accepted",
        ASSIGN_HANDLE_AGENTS: "accepted",
        wTWpSCUl: "accepted",
      };
      return {
        commandId: cmd.commandId,
        status: actionMap[action] || "accepted",
        handledBy: "gaeactor-rust-via-air-strike-demo",
        policy: { allowed: true },
        errors: [],
      };
    });

    this.#latestAcks = results.map((r) => ({
      commandId: r.commandId,
      status: r.status,
      action:
        (input.commands.find((c) => c.commandId === r.commandId)?.payload as
          | Record<string, unknown>
          | undefined)?.action,
      agentId:
        (input.commands.find((c) => c.commandId === r.commandId)?.payload as
          | Record<string, unknown>
          | undefined)?.agent_id,
      targetId:
        (((input.commands.find((c) => c.commandId === r.commandId)?.payload as
          | Record<string, unknown>
          | undefined)?.params as Record<string, unknown> | undefined)?.targetId),
      handledBy: r.handledBy,
      timestamp: new Date().toISOString(),
    }));

    return {
      recordSig: input.recordSig,
      tickId: input.tickId,
      results,
    };
  }

  async auditTick(input: AuditTickRequest): Promise<Record<string, unknown>> {
    return { status: "stored", tickId: input.tickId };
  }

  subscribeEvents(options: {
    recordSig: string;
    onEvent: (event: RuntimeEvent) => void;
    onError?: (error: Error) => void;
  }) {
    if (options.recordSig !== this.#recordSig) {
      throw new Error(`unknown recordSig: ${options.recordSig}`);
    }
    this.#subscribers.add(options.onEvent);
    return { close: () => { this.#subscribers.delete(options.onEvent); } };
  }

  #emit(event: RuntimeEvent) {
    for (const sub of this.#subscribers) {
      sub(event);
    }
  }
}

async function main() {
  const recordSig = "sr_air_strike_workspace";
  const port = process.env.PORT ? Number(process.env.PORT) : 8097;

  const workspacePath = path.join(process.cwd(), "examples", "workspace-air-strike");
  const repoTmpPath = path.join(process.cwd(), "tmp");
  const { mkdir } = await import("node:fs/promises");
  await mkdir(repoTmpPath, { recursive: true });

  const logger = pino({ level: "info" });

  // Disable pino auto-logging of request/response for cleaner output
  const serverLogger = pino({ level: "warn" });

  const config = {
    server: { host: "127.0.0.1", port },
    controlPlane: { baseUrl: "http://127.0.0.1:19088", requestTimeoutMs: 1000, reconnectDelayMs: 250 },
    runtime: { defaultTickHz: 1, snapshotCacheMs: 300, proposalTimeoutMs: 300, reviewTimeoutMs: 150 },
    models: {
      defaults: {
        planner: process.env.RUNTIME_AGENT_LLM_PLANNER_MODEL ?? "mock-planner",
        reviewer: process.env.RUNTIME_AGENT_LLM_REVIEWER_MODEL ?? "mock-reviewer",
        extractor: process.env.RUNTIME_AGENT_LLM_EXTRACTOR_MODEL ?? "mock-extractor",
      },
    },
    llm: {
      provider:
        (process.env.RUNTIME_AGENT_LLM_PROVIDER as "mock" | "openai-compatible" | undefined) ??
        "mock",
      baseUrl: process.env.RUNTIME_AGENT_LLM_BASE_URL ?? "https://api.openai.com/v1",
      apiKeyEnv: process.env.RUNTIME_AGENT_LLM_API_KEY_ENV ?? "OPENAI_API_KEY",
      apiKey: process.env.RUNTIME_AGENT_LLM_API_KEY,
      temperature: process.env.RUNTIME_AGENT_LLM_TEMPERATURE
        ? Number(process.env.RUNTIME_AGENT_LLM_TEMPERATURE)
        : 0.2,
    },
    logging: { level: "info" as const, auditFilePath: path.join(tmpdir(), "air-strike-demo.audit.ndjson") },
    workspaces: { root: path.join(process.cwd(), "examples") },
  } satisfies RuntimeAgentConfig;

  // Control plane: use real Gaeactor/LaViC if GAEACTOR_URL is set, otherwise fixture
  const gaeactorUrl = process.env.GAEACTOR_CONTROL_PLANE_URL;
  const controlPlane: ControlPlaneGateway = gaeactorUrl
    ? new LegacyV1ControlPlane({ ...resolveV1Config({ ...config.controlPlane, mode: assertV1Mode(process.env.CONTROL_PLANE_MODE),
        baseUrl: gaeactorUrl, hubManagerUrl: process.env.CONTROL_PLANE_HUB_MANAGER_URL }), recordSig })
    : new AirStrikeDemoControlPlane(recordSig);

  // Pre-flight health check when using real control plane
  let cpConnected = true;
  if (gaeactorUrl) {
    const health = await controlPlane.healthCheck();
    cpConnected = health.ok;
    if (!health.ok) {
      logger.warn(
        { url: gaeactorUrl, error: health.error },
        "Control plane is unreachable; demo will start but session operations will fail",
      );
    } else {
      logger.info({ url: gaeactorUrl }, "Control plane health check passed");
    }
  }
  const llmProvider = createLlmProvider(config);
  const agentExecutor = new AgentExecutor({ provider: llmProvider });
  const audit = new RuntimeAuditLogger(path.join(repoTmpPath, "air-strike-demo.audit.ndjson"));
  const manager = new RuntimeManager({ controlPlane, agentExecutor, audit, logger, config });

  // Build and start Fastify app FIRST so browser can connect immediately
  const app = Fastify({ loggerInstance: serverLogger });
  void registerHttpRoutes(app, manager);
  app.addHook("onClose", async () => { await manager.close(); });

  await app.listen({ host: "127.0.0.1", port });

  console.log("");
  console.log("═══════════════════════════════════════════════════════");
  console.log("  Air-Strike Demo — Live Decision Trace");
  console.log("═══════════════════════════════════════════════════════");
  console.log("");
  console.log("  作战指挥室:  http://127.0.0.1:" + port + "/runtime/command-center");
  console.log("  决策追溯:    http://127.0.0.1:" + port + "/runtime/decision-trace");
  console.log("  API:         http://127.0.0.1:" + port + "/api/runtime/sessions");
  console.log("");
  console.log("  LaViC: " + (gaeactorUrl ? gaeactorUrl + (cpConnected ? " [connected]" : " [unreachable]") : "fixture (内置)"));
  console.log("  LLM:  " + config.llm.provider + " | planner: " + config.models.defaults.planner + " | reviewer: " + config.models.defaults.reviewer);
  console.log("═══════════════════════════════════════════════════════");
  console.log("  想定已加载  —  请在指挥室页面中配置 LLM 并点击「开始决策」");
  console.log("═══════════════════════════════════════════════════════");
  console.log("");

  // Load scenario and keep server alive — wait for web commands
  await manager.loadScenario({ recordSig, workspacePath });
  logger.info("Scenario loaded, waiting for session start from web UI");
  // No auto-start session, no auto tick loop.
  // User starts/stops decision from the command-center page.
}

void main().catch((error) => {
  console.error(error);
  process.exitCode = 1;
});
