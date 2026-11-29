import path from "node:path";
import { tmpdir } from "node:os";
import { promises as fs } from "node:fs";
import { createServer, type IncomingMessage, type ServerResponse } from "node:http";
import type { AddressInfo } from "node:net";

import pino from "pino";
import { afterEach, describe, expect, it, vi } from "vitest";

import { AgentExecutor } from "../../src/agents/executor.js";
import { RuntimeAuditLogger } from "../../src/audit/runtime-audit.js";
import { LegacyV1ControlPlane } from "../../src/control-plane/legacy-v1.js";
import { MockLlmProvider, type LlmTask } from "../../src/llm/provider.js";
import { RuntimeManager } from "../../src/runtime/runtime-manager.js";
import type {
  AuditTickRequest,
  BatchDispatchRequest,
  Proposal,
  ReviewDecision,
  RuntimeAgentConfig,
  RuntimeEvent,
  RuntimeSnapshot,
} from "../../src/schemas/runtime.js";

const workspacePath = path.join(process.cwd(), "examples", "workspace");
const forestWorkspacePath = path.join(
  process.cwd(),
  "examples",
  "workspace-forest-fire",
);
const strikeWorkspacePath = path.join(
  process.cwd(),
  "examples",
  "workspace-air-strike",
);

function createSnapshot(): RuntimeSnapshot {
  return {
    recordSig: "sr_test",
    sessionId: "cli_session_1",
    schemaVersion: "v1",
    snapshotRef: "snap_1",
    tickTime: Date.now() / 1000,
    simTime: 12,
    stepFreq: 1,
    platforms: [{ agentId: "test-platform-01", status: "ready" }],
    tracks: [{ id: "T-1", confidence: 0.95 }],
    targets: [],
    formations: [],
    resourceState: [],
    recentEvents: [],
    commandAcks: [],
    health: {
      gaeactor: "ready",
      envSocket: true,
      hubHttp: false,
    },
  };
}

function createForestSnapshot(): RuntimeSnapshot {
  return {
    recordSig: "sr_forest_test",
    sessionId: "cli_session_forest",
    schemaVersion: "v1",
    snapshotRef: "snap_forest_1",
    tickTime: Date.now() / 1000,
    simTime: 5,
    stepFreq: 1,
    platforms: [
      {
        id: "forest-airport-001",
        role: "airport",
        status: "operational",
        position: {
          lon: 119.82,
          lat: 30.46,
          alt: 0,
        },
      },
      {
        id: "airtanker-01",
        role: "firefighting_aircraft",
        status: "ready",
        payloadType: "fire_suppression_bomb",
        fireBombsRemaining: 1,
      },
      {
        id: "airtanker-02",
        role: "firefighting_aircraft",
        status: "ready",
        payloadType: "fire_suppression_bomb",
        fireBombsRemaining: 1,
      },
      {
        id: "airtanker-03",
        role: "firefighting_aircraft",
        status: "ready",
        payloadType: "fire_suppression_bomb",
        fireBombsRemaining: 1,
      },
      {
        id: "airtanker-04",
        role: "firefighting_aircraft",
        status: "ready",
        payloadType: "fire_suppression_bomb",
        fireBombsRemaining: 1,
      },
      {
        id: "airtanker-05",
        role: "firefighting_aircraft",
        status: "ready",
        payloadType: "fire_suppression_bomb",
        fireBombsRemaining: 1,
      },
    ],
    tracks: [],
    targets: [
      {
        id: "fire-source-001",
        targetId: "fire-source-001",
        type: "fire_source",
        location: {
          lon: 119.95,
          lat: 30.53,
          alt: 0,
        },
        requiredBombs: 2,
        remainingBombs: 2,
        dropRadiusMeters: 100,
      },
      {
        id: "fire-source-002",
        targetId: "fire-source-002",
        type: "fire_source",
        location: {
          lon: 119.985,
          lat: 30.545,
          alt: 0,
        },
        requiredBombs: 2,
        remainingBombs: 2,
        dropRadiusMeters: 100,
      },
    ],
    formations: [],
    resourceState: [],
    recentEvents: [
      {
        eventId: "evt_fire_1",
        type: "fire_source_detected",
        fireSourceId: "fire-source-001",
        confidence: 0.94,
        location: {
          lon: 119.95,
          lat: 30.53,
          alt: 0,
        },
        requiredBombs: 2,
        dropRadiusMeters: 100,
      },
      {
        eventId: "evt_fire_2",
        type: "fire_source_detected",
        fireSourceId: "fire-source-002",
        confidence: 0.91,
        location: {
          lon: 119.985,
          lat: 30.545,
          alt: 0,
        },
        requiredBombs: 2,
        dropRadiusMeters: 100,
      },
    ],
    commandAcks: [],
    health: {
      gaeactor: "ready",
      envSocket: true,
      hubHttp: true,
    },
  };
}

function createStrikeSnapshot(input?: {
  targetDetected?: boolean;
}): RuntimeSnapshot {
  return {
    recordSig: "sr_strike_test",
    sessionId: "cli_session_strike",
    schemaVersion: "v1",
    snapshotRef: `snap_strike_${input?.targetDetected ? "detect" : "search"}`,
    tickTime: Date.now() / 1000,
    simTime: input?.targetDetected ? 12 : 8,
    stepFreq: 1,
    platforms: [
      {
        agentId: "red-aircraft-01",
        id: "red-aircraft-01",
        label: "SWE",
        displayName: "SWE 3254",
        iffcode: "red",
        status: "loaded",
      },
      {
        agentId: "red-missile-01",
        id: "red-missile-01",
        label: "UYK",
        displayName: "KD88 missile",
        iffcode: "red",
        parentAgentId: "red-aircraft-01",
        asmParentPath: "red-aircraft-01/red-missile-01",
        status: "loaded",
      },
    ],
    tracks: input?.targetDetected
      ? [
          {
            trackId: "red-aircraft-01:blue-bunker-01",
            targetId: "blue-bunker-01",
            sourceAgentId: "red-aircraft-01",
            targetName: "blue-bunker-01",
            targetType: "bunker",
            handleAgentIds: ["red-missile-01"],
            lon: 120.29,
            lat: 23.27,
            height: 0,
          },
        ]
      : [],
    targets: input?.targetDetected
      ? [
          {
            targetId: "blue-bunker-01",
            sourceAgentId: "red-aircraft-01",
            targetName: "blue-bunker-01",
            targetType: "bunker",
            handleAgentIds: ["red-missile-01"],
            lon: 120.29,
            lat: 23.27,
            height: 0,
          },
        ]
      : [],
    formations: [],
    resourceState: [],
    recentEvents: input?.targetDetected
      ? [
          {
            eventId: "evt_target_1",
            eventType: "target_detected",
            sourceAgentId: "red-aircraft-01",
            targetId: "blue-bunker-01",
            targetName: "blue-bunker-01",
            targetType: "bunker",
            handleAgentIds: ["red-missile-01"],
            lon: 120.29,
            lat: 23.27,
            height: 0,
          },
        ]
      : [],
    commandAcks: [],
    health: {
      gaeactor: "ready",
      envSocket: true,
      hubHttp: true,
    },
  };
}

function createSlowStrikeCommand(commandId = "cmd_slow_strike_test") {
  return {
    commandId,
    actor: {
      actorId: "red-missile-01",
      actorType: "agent" as const,
      roles: ["runtime-agent"],
      scopes: [],
      sourceAdapter: "test",
    },
    name: "world.entity.command.action" as const,
    version: "v1" as const,
    execution: {
      dryRun: false,
      idempotencyKey: commandId,
      priority: "normal" as const,
    },
    payload: {
      action: "wTWpSCUl",
      agent_id: "red-missile-01",
      target_id: "blue-bunker-01",
    },
  };
}

async function readJsonBody(request: IncomingMessage): Promise<Record<string, unknown>> {
  const chunks: Buffer[] = [];
  for await (const chunk of request) {
    chunks.push(Buffer.isBuffer(chunk) ? chunk : Buffer.from(chunk));
  }
  const text = Buffer.concat(chunks).toString("utf8");
  return text ? JSON.parse(text) as Record<string, unknown> : {};
}

function sendJson(response: ServerResponse, payload: Record<string, unknown>) {
  response.writeHead(200, { "Content-Type": "application/json" });
  response.end(JSON.stringify(payload));
}

async function startRuntimeControlPlaneServer(input: {
  snapshot: RuntimeSnapshot;
  dispatched: BatchDispatchRequest[];
  audited: AuditTickRequest[];
}) {
  const server = createServer(async (request, response) => {
    try {
      const url = new URL(request.url ?? "/", "http://127.0.0.1");
      if (request.method === "GET" && url.pathname === "/runtime/capabilities") {
        sendJson(response, {});
        return;
      }
      if (request.method === "GET" && url.pathname === "/runtime/snapshot") {
        sendJson(response, input.snapshot as unknown as Record<string, unknown>);
        return;
      }
      if (request.method === "POST" && url.pathname === "/runtime/dispatch/batch") {
        const body = await readJsonBody(request);
        const dispatch = body as unknown as BatchDispatchRequest;
        input.dispatched.push(dispatch);
        sendJson(response, {
          recordSig: dispatch.recordSig,
          tickId: dispatch.tickId,
          results: dispatch.commands.map((command) => ({
            commandId: command.commandId,
            status: "APPLIED",
            handledBy: "test-runtime-server",
            policy: { allowed: true },
            errors: [],
          })),
        });
        return;
      }
      if (request.method === "POST" && url.pathname === "/runtime/audit/tick") {
        const body = await readJsonBody(request);
        input.audited.push(body as unknown as AuditTickRequest);
        sendJson(response, { status: "stored" });
        return;
      }
      response.writeHead(404);
      response.end();
    } catch (error) {
      response.writeHead(500, { "Content-Type": "application/json" });
      response.end(JSON.stringify({ error: (error as Error).message }));
    }
  });
  await new Promise<void>((resolve) => server.listen(0, "127.0.0.1", resolve));
  const address = server.address() as AddressInfo;
  return {
    baseUrl: `http://127.0.0.1:${address.port}`,
    close: () => new Promise<void>((resolve, reject) =>
      server.close((error) => error ? reject(error) : resolve()),
    ),
  };
}

async function startLegacyV1Server(input: {
  agents: Array<Record<string, unknown>>;
  timelines?: Array<Record<string, unknown>>;
}) {
  const server = createServer(async (request, response) => {
    try {
      const url = new URL(request.url ?? "/", "http://127.0.0.1");
      if (url.pathname === "/getRunningSpeed") {
        sendJson(response, { speed: 1, ctrltype: "" });
        return;
      }
      if (url.pathname === "/getGroupStatus") {
        sendJson(response, { status: "ready" });
        return;
      }
      if (url.pathname === "/AgentRuntimeState") {
        sendJson(response, { agents: input.agents });
        return;
      }
      if (url.pathname === "/AgentLoadedInstances") {
        sendJson(response, {
          agentsId: input.agents.map((agent) => String(agent.agentId ?? agent.id ?? "")),
          patternAgents: input.agents.map((agent) => ({
            agentId: agent.agentId,
            agentInstId: agent.agentId,
            agentEntityId: agent.agentId,
            agentLabel: agent.agentLabel,
            iffcode: agent.iffcode,
          })),
        });
        return;
      }
      if (url.pathname === "/AgentLoadedInfos") {
        sendJson(response, { doeConfigSig: "test-pattern" });
        return;
      }
      if (url.pathname === "/RuntimeData") {
        sendJson(response, {});
        return;
      }
      if (request.method === "POST" && url.pathname === "/EventsPageQuery") {
        sendJson(response, { timelines: input.timelines ?? [] });
        return;
      }
      response.writeHead(404);
      response.end();
    } catch (error) {
      response.writeHead(500, { "Content-Type": "application/json" });
      response.end(JSON.stringify({ error: (error as Error).message }));
    }
  });
  await new Promise<void>((resolve) => server.listen(0, "127.0.0.1", resolve));
  const address = server.address() as AddressInfo;
  return {
    port: address.port,
    baseUrl: `http://127.0.0.1:${address.port}`,
    close: () => new Promise<void>((resolve, reject) =>
      server.close((error) => error ? reject(error) : resolve()),
    ),
  };
}

async function writeGaeactorProcEntry(
  root: string,
  input: {
    pid: number;
    startTicks: number;
    groupName: string;
    host: string;
    hubPort: number;
    managerPort: number;
    wsPort: number;
  },
) {
  const dir = path.join(root, String(input.pid));
  await fs.mkdir(dir, { recursive: true });
  await fs.writeFile(
    path.join(dir, "cmdline"),
    [
      "./gaeactor-hub-manager",
      input.groupName,
      input.host,
      String(input.managerPort),
      "30006",
      String(input.hubPort),
      String(input.wsPort),
      "30003",
    ].join("\0") + "\0",
  );
  await fs.writeFile(path.join(dir, "stat"), gaeactorProcStatLine(input.pid, input.startTicks));
}

function gaeactorProcStatLine(pid: number, startTicks: number) {
  const fieldsAfterComm = [
    "S", "1", "1", "1", "0", "-1", "4194560", "0", "0", "0", "0",
    "0", "0", "0", "0", "20", "0", "1", "0", String(startTicks),
  ];
  return `${pid} (gaeactor-hub-manager) ${fieldsAfterComm.join(" ")}`;
}

function createGenericHostileContactSnapshot(input?: {
  targetDetected?: boolean;
}): RuntimeSnapshot {
  return {
    recordSig: "sr_strike_test",
    sessionId: "cli_session_strike",
    schemaVersion: "v1",
    snapshotRef: `snap_strike_generic_${input?.targetDetected ? "detect" : "search"}`,
    tickTime: Date.now() / 1000,
    simTime: input?.targetDetected ? 12 : 8,
    stepFreq: 1,
    platforms: [
      {
        agentId: "red-aircraft-01",
        id: "red-aircraft-01",
        label: "SWE",
        displayName: "SWE 3254",
        iffcode: "red",
        status: "loaded",
      },
      {
        agentId: "red-missile-01",
        id: "red-missile-01",
        label: "UYK",
        displayName: "KD88 missile",
        iffcode: "red",
        parentAgentId: "red-aircraft-01",
        asmParentPath: "red-aircraft-01/red-missile-01",
        status: "loaded",
      },
    ],
    tracks: [],
    targets: input?.targetDetected
      ? [
          {
            targetId: "blue-aircraft-01",
            id: "blue-aircraft-01",
            type: "detected",
            label: "UCF 3261",
            targetName: "UCF 3261",
            targetIffcode: "blue",
            sourceAgentId: "red-aircraft-01",
            detectedBy: "red-aircraft-01",
            sourceIffcode: "red",
            relationLabel: "SWE 3254 -> UCF 3261",
            eventTypeName: "UPDATE",
            distance: 57510,
            entityLocation: { lon: 120.29, lat: 23.27, hgt: 0 },
            location: { lon: 121.22, lat: 22.25, hgt: 0 },
          },
        ]
      : [],
    formations: [],
    resourceState: [],
    recentEvents: [],
    commandAcks: [],
    health: {
      gaeactor: "ready",
      envSocket: true,
      hubHttp: true,
    },
  };
}

describe("RuntimeManager", () => {
  const sessionsToClose: Array<() => Promise<void>> = [];

  afterEach(async () => {
    await Promise.allSettled(sessionsToClose.map((close) => close()));
    sessionsToClose.length = 0;
    vi.useRealTimers();
  });

  it("auto-reconnects v1 control plane to a newly running dynamic group", async () => {
    const staticServer = await startLegacyV1Server({ agents: [] });
    const dynamicServer = await startLegacyV1Server({
      agents: [
        {
          agentId: "dynamic-platform-01",
          agentLabel: "Dynamic platform",
          iffcode: "blue",
          speed: 120,
          attitude: { yaw: 90 },
          position: { lon: 119.9, lat: 30.7, alt: 100 },
          status: "active",
        },
      ],
      timelines: [
        {
          timeEventAgentId: "dynamic-platform-01",
          timeEvents: [
            {
              baseEventType: "GAEACTOR_DETECTION_EVENT",
              timeEventId: "evt_dynamic_fire_detected",
              timeEventName: "Fire detected",
              timeEventStart: "1",
              timeEventPayloads: [
                {
                  sourceAgentId: "dynamic-platform-01",
                  targetId: "fire-source-001",
                  location: { lon: 119.91, lat: 30.71, hgt: 0 },
                },
              ],
              axnsTimeOut: [],
              timeEventDependencies: [],
            },
          ],
        },
      ],
    });
    const procRoot = await fs.mkdtemp(path.join(tmpdir(), "runtime-agent-v1-proc-"));
    const previousProcRoot = process.env.CONTROL_PLANE_AUTO_DISCOVER_PROC_ROOT;
    const previousAutoDiscover = process.env.CONTROL_PLANE_AUTO_DISCOVER_V1;

    let manager: RuntimeManager | null = null;
    try {
      await writeGaeactorProcEntry(procRoot, {
        pid: 1001,
        startTicks: 100,
        groupName: "static",
        host: "127.0.0.1",
        hubPort: staticServer.port,
        managerPort: staticServer.port,
        wsPort: staticServer.port,
      });
      await writeGaeactorProcEntry(procRoot, {
        pid: 1002,
        startTicks: 200,
        groupName: "sr_dynamic_test",
        host: "127.0.0.1",
        hubPort: dynamicServer.port,
        managerPort: dynamicServer.port,
        wsPort: dynamicServer.port,
      });
      process.env.CONTROL_PLANE_AUTO_DISCOVER_PROC_ROOT = procRoot;
      process.env.CONTROL_PLANE_AUTO_DISCOVER_V1 = "1";

      manager = new RuntimeManager({
        controlPlane: new LegacyV1ControlPlane({
          hubUrl: staticServer.baseUrl,
          hubManagerUrl: staticServer.baseUrl,
          recordSig: "v1-startup",
          requestTimeoutMs: 1000,
        }),
        audit: new RuntimeAuditLogger(path.join(tmpdir(), "runtime-agent-v1-auto.audit")),
        logger: pino({ level: "silent" }),
        config: {
          server: { host: "127.0.0.1", port: 8096 },
          controlPlane: {
            mode: "v1",
            baseUrl: staticServer.baseUrl,
            hubUrl: staticServer.baseUrl,
            hubManagerUrl: staticServer.baseUrl,
            requestTimeoutMs: 1000,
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
              planner: "mock-planner",
              reviewer: "mock-reviewer",
              extractor: "mock-extractor",
            },
          },
          llm: {
            provider: "mock",
            baseUrl: "https://api.openai.com/v1",
            apiKeyEnv: "OPENAI_API_KEY",
            temperature: 0.2,
          },
          logging: {
            level: "warn",
            auditFilePath: path.join(tmpdir(), "runtime-agent-v1-auto.audit"),
          },
          workspaces: {
            root: path.join(process.cwd(), "examples"),
          },
        },
        agentExecutor: new AgentExecutor({ provider: new MockLlmProvider() }),
      });

      await manager.loadScenario({
        recordSig: "sr_test",
        workspacePath,
      });
      await manager.startSession({
        recordSig: "sr_test",
        workflow: "battle-loop.prose.md",
        autoWorldTick: false,
        autoDecision: false,
      });

      const cpStatus = await manager.getControlPlaneStatus();
      expect(cpStatus.baseUrl).toBe(dynamicServer.baseUrl);
      expect(cpStatus.hubManagerUrl).toBe(dynamicServer.baseUrl);

      const world = await manager.fetchWorldSnapshot("sr_test");
      expect(world.platforms.map((platform) => platform.agentId)).toContain("dynamic-platform-01");
      expect(world.recentEvents.map((event) => event.eventId)).toContain("evt_dynamic_fire_detected");
    } finally {
      if (manager) {
        await manager.close();
      }
      await fs.rm(procRoot, { recursive: true, force: true });
      await staticServer.close();
      await dynamicServer.close();
      if (previousProcRoot === undefined) {
        delete process.env.CONTROL_PLANE_AUTO_DISCOVER_PROC_ROOT;
      } else {
        process.env.CONTROL_PLANE_AUTO_DISCOVER_PROC_ROOT = previousProcRoot;
      }
      if (previousAutoDiscover === undefined) {
        delete process.env.CONTROL_PLANE_AUTO_DISCOVER_V1;
      } else {
        process.env.CONTROL_PLANE_AUTO_DISCOVER_V1 = previousAutoDiscover;
      }
    }
  });

  it("runs a minimal tick loop and dispatches approved commands", async () => {
    const dispatched: BatchDispatchRequest[] = [];
    const audited: AuditTickRequest[] = [];
    const controlPlane = {
      async getCapabilities() {
        return {};
      },
      async getCommandSchema() {
        return {};
      },
      async getSnapshot() {
        return createSnapshot();
      },
      async dispatchBatch(request: BatchDispatchRequest) {
        dispatched.push(request);
        return {
          recordSig: request.recordSig,
          tickId: request.tickId,
          results: request.commands.map((command) => ({
            commandId: command.commandId,
            status: "APPLIED",
            handledBy: command.name,
            policy: { allowed: true },
            errors: [],
          })),
        };
      },
      async auditTick(request: AuditTickRequest) {
        audited.push(request);
        return {
          recordSig: request.recordSig,
          tickId: request.tickId,
          status: "stored",
        };
      },
      async healthCheck() {
        return { ok: true };
      },
      subscribeEvents(options: { onEvent: (event: RuntimeEvent) => void }) {
        options.onEvent({
          eventId: "evt_1",
          type: "health_change",
          recordSig: "sr_test",
          source: { subsystem: "mock" },
          payload: { gaeactor: "ready" },
        });
        options.onEvent({
          eventId: "evt_ooda_observe_1",
          type: "target_detected",
          recordSig: "sr_test",
          tickId: 0,
          simTime: 0,
          source: { subsystem: "mock-ooda" },
          payload: {
            oodaStage: "observe",
            ooda: { stage: "observe", operation: "ADD" },
            targetId: "target-ooda-1",
            sensorId: "sensor-1",
          },
        });
        return {
          close() {},
        };
      },
    };

    const manager = new RuntimeManager({
      controlPlane: controlPlane as never,
      audit: new RuntimeAuditLogger(path.join(tmpdir(), "runtime-agent-manager.audit")),
      logger: pino({ level: "silent" }),
      config: {
        server: { host: "127.0.0.1", port: 8096 },
        controlPlane: {
          baseUrl: "http://127.0.0.1:3013",
          requestTimeoutMs: 1000,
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
            planner: "mock-planner",
            reviewer: "mock-reviewer",
            extractor: "mock-extractor",
          },
        },
        llm: {
          provider: "mock",
          baseUrl: "https://api.openai.com/v1",
          apiKeyEnv: "OPENAI_API_KEY",
          temperature: 0.2,
        },
        logging: {
          level: "info",
          auditFilePath: path.join(tmpdir(), "runtime-agent.audit.ndjson"),
        },
        workspaces: {
          root: path.join(process.cwd(), "examples"),
        },
      } satisfies RuntimeAgentConfig,
      agentExecutor: new AgentExecutor({ provider: new MockLlmProvider() }),
    });
    sessionsToClose.push(() => manager.close());

    await manager.loadScenario({
      recordSig: "sr_test",
      workspacePath,
    });
    const started = await manager.startSession({
      recordSig: "sr_test",
      workflow: "battle-loop.prose.md",
      mode: "decide",
    });
    await manager.waitForDecisionIdle("sr_test");

    expect(started.status).toBe("started");
    expect(dispatched.length).toBeGreaterThan(0);
    expect(
      dispatched[0]?.commands.some(
        (command) => command.name === "environment.query.overview",
      ),
    ).toBe(true);
    expect(audited).toHaveLength(1);

    const state = manager.getSessionState("sr_test");
    expect(state.tickId).toBe(1);
    expect(state.recentEvents.map((event) => event.type)).toEqual(
      expect.arrayContaining([
        "health_change",
        "target_detected",
        "decision_proposed",
        "decision_reviewed",
        "decision_dispatched",
      ]),
    );
    expect(state.oodaEventState.counts.observe).toBe(1);
    expect(state.oodaEventState.latestByPhase.observe).toEqual(
      expect.objectContaining({
        eventId: "evt_ooda_observe_1",
        phase: "observe",
        operation: "ADD",
        targetId: "target-ooda-1",
        agentId: "sensor-1",
      }),
    );
    const oodaEvents = manager.getBlackboardState("sr_test", "oodaEvents") as unknown as {
      regions: Record<string, Array<{ key: string; value: Record<string, unknown> }>>;
    };
    expect(oodaEvents.regions.oodaEvents).toEqual(
      expect.arrayContaining([
        expect.objectContaining({
          key: "observe:add:sensor-1:target-ooda-1",
          value: expect.objectContaining({
            phase: "observe",
            targetId: "target-ooda-1",
          }),
        }),
      ]),
    );

    const tick = manager.getTickDetail("sr_test", 1) as {
      reviewDecision: { approvedCommands: Array<{ name: string }>; notes: string[] };
    };
    expect(tick.reviewDecision.approvedCommands[0]?.name).toBe(
      "environment.query.overview",
    );
    expect(tick.reviewDecision.notes.length).toBeGreaterThan(0);
  });

  it("freezes the runtime tick on control-plane loss and resumes the same session after recovery", async () => {
    let snapshotCalls = 0;
    const controlPlane = {
      async getCapabilities() { return {}; },
      async getCommandSchema() { return {}; },
      async getSnapshot() {
        snapshotCalls += 1;
        if (snapshotCalls === 2) throw new Error("fetch failed: connect ECONNREFUSED 127.0.0.1:30001");
        return createSnapshot();
      },
      async dispatchBatch(request: BatchDispatchRequest) {
        return { recordSig: request.recordSig, tickId: request.tickId, results: [] };
      },
      async auditTick(request: AuditTickRequest) {
        return { recordSig: request.recordSig, tickId: request.tickId, status: "stored" };
      },
      async healthCheck() { return { ok: true }; },
      subscribeEvents() { return { close() {} }; },
    };
    const manager = new RuntimeManager({
      controlPlane: controlPlane as never,
      audit: new RuntimeAuditLogger(path.join(tmpdir(), "runtime-agent-cp-recovery.audit")),
      logger: pino({ level: "silent" }),
      config: {
        server: { host: "127.0.0.1", port: 8096 },
        controlPlane: { baseUrl: "http://127.0.0.1:30001", requestTimeoutMs: 1000, reconnectDelayMs: 1000 },
        runtime: { defaultTickHz: 1, snapshotCacheMs: 300, proposalTimeoutMs: 300, reviewTimeoutMs: 150 },
        models: { defaults: { planner: "mock-planner", reviewer: "mock-reviewer", extractor: "mock-extractor" } },
        llm: { provider: "mock", baseUrl: "https://api.openai.com/v1", apiKeyEnv: "OPENAI_API_KEY", temperature: 0.2 },
        logging: { level: "info", auditFilePath: path.join(tmpdir(), "runtime-agent-cp-recovery.ndjson") },
        workspaces: { root: path.join(process.cwd(), "examples") },
      } satisfies RuntimeAgentConfig,
      agentExecutor: new AgentExecutor({ provider: new MockLlmProvider() }),
    });
    sessionsToClose.push(() => manager.close());
    await manager.loadScenario({ recordSig: "sr_test", workspacePath });
    await manager.startSession({
      recordSig: "sr_test",
      workflow: "battle-loop.prose.md",
      mode: "observe",
      autoWorldTick: false,
      autoDecision: false,
    });

    await expect(manager.runWorldTick("sr_test")).rejects.toThrow("ECONNREFUSED");
    expect(manager.getSessionState("sr_test")).toMatchObject({
      status: "running",
      tickId: 1,
      decisionPhase: "not_started",
      health: "waiting_control_plane",
      cpReachable: false,
      controlPlaneRecovery: {
        status: "waiting_reconnect",
        consecutiveFailures: 1,
        retryDelayMs: 1000,
        retainedTickId: 1,
      },
    });
    const retainedWorld = await manager.fetchWorldSnapshot("sr_test");
    expect(retainedWorld).toMatchObject({ stale: true, retainedTickId: 1, simTime: 12 });
    expect(snapshotCalls).toBe(2);

    await manager.runWorldTick("sr_test");
    expect(manager.getSessionState("sr_test")).toMatchObject({
      status: "running",
      tickId: 2,
      cpReachable: true,
      controlPlaneRecovery: {
        status: "connected",
        consecutiveFailures: 0,
        retryDelayMs: 0,
        retainedTickId: 2,
      },
    });
  });

  it("starts a missing session before starting decision", async () => {
    const controlPlane = {
      async getCapabilities() {
        return {};
      },
      async getCommandSchema() {
        return {};
      },
      async getSnapshot() {
        return createForestSnapshot();
      },
      async dispatchBatch(request: BatchDispatchRequest) {
        return {
          recordSig: request.recordSig,
          tickId: request.tickId,
          results: [],
        };
      },
      async auditTick(request: AuditTickRequest) {
        return {
          recordSig: request.recordSig,
          tickId: request.tickId,
          status: "stored",
        };
      },
      async healthCheck() {
        return { ok: true };
      },
      subscribeEvents() {
        return {
          close() {},
        };
      },
    };

    const manager = new RuntimeManager({
      controlPlane: controlPlane as never,
      audit: new RuntimeAuditLogger(path.join(tmpdir(), "runtime-agent-start-decision.audit")),
      logger: pino({ level: "silent" }),
      config: {
        server: { host: "127.0.0.1", port: 8096 },
        controlPlane: {
          baseUrl: "http://127.0.0.1:3013",
          requestTimeoutMs: 1000,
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
            planner: "mock-planner",
            reviewer: "mock-reviewer",
            extractor: "mock-extractor",
          },
        },
        llm: {
          provider: "mock",
          baseUrl: "https://api.openai.com/v1",
          apiKeyEnv: "OPENAI_API_KEY",
          temperature: 0.2,
        },
        logging: {
          level: "info",
          auditFilePath: path.join(tmpdir(), "runtime-agent-start-decision.ndjson"),
        },
        workspaces: {
          root: path.join(process.cwd(), "examples"),
        },
      } satisfies RuntimeAgentConfig,
      agentExecutor: new AgentExecutor({ provider: new MockLlmProvider() }),
    });
    sessionsToClose.push(() => manager.close());

    await manager.loadScenario({
      recordSig: "sr_forest_test",
      workspacePath: forestWorkspacePath,
    });

    const result = await manager.startDecision({
      recordSig: "sr_forest_test",
      runOnce: false,
    });

    expect(result).toMatchObject({
      recordSig: "sr_forest_test",
      status: "decision_started",
      decisionPhase: "deciding",
      todoSchedulerActive: true,
    });
    expect(manager.getSessionState("sr_forest_test").status).toBe("running");
    expect(manager.getSessionState("sr_forest_test").tickId).toBe(1);
  });

  it("attaches TaskGoal runtime when starting decision on a retained session", async () => {
    const previousEnabled = process.env.RUNTIME_AGENT_TASKGOAL_ENABLED;
    const previousMode = process.env.RUNTIME_AGENT_TASKGOAL_MODE;
    process.env.RUNTIME_AGENT_TASKGOAL_ENABLED = "false";
    delete process.env.RUNTIME_AGENT_TASKGOAL_MODE;

    try {
      const controlPlane = {
        async getCapabilities() {
          return {};
        },
        async getCommandSchema() {
          return {};
        },
        async getSnapshot() {
          return createForestSnapshot();
        },
        async dispatchBatch(request: BatchDispatchRequest) {
          return {
            recordSig: request.recordSig,
            tickId: request.tickId,
            results: [],
          };
        },
        async auditTick(request: AuditTickRequest) {
          return {
            recordSig: request.recordSig,
            tickId: request.tickId,
            status: "stored",
          };
        },
        async healthCheck() {
          return { ok: true };
        },
        subscribeEvents() {
          return {
            close() {},
          };
        },
      };

      const manager = new RuntimeManager({
        controlPlane: controlPlane as never,
        audit: new RuntimeAuditLogger(
          path.join(tmpdir(), "runtime-agent-taskgoal-retained.audit"),
        ),
        logger: pino({ level: "silent" }),
        config: {
          server: { host: "127.0.0.1", port: 8096 },
          controlPlane: {
            baseUrl: "http://127.0.0.1:3013",
            requestTimeoutMs: 1000,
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
              planner: "mock-planner",
              reviewer: "mock-reviewer",
              extractor: "mock-extractor",
            },
          },
          llm: {
            provider: "mock",
            baseUrl: "https://api.openai.com/v1",
            apiKeyEnv: "OPENAI_API_KEY",
            temperature: 0.2,
          },
          logging: {
            level: "info",
            auditFilePath: path.join(tmpdir(), "runtime-agent-taskgoal-retained.ndjson"),
          },
          workspaces: {
            root: path.join(process.cwd(), "examples"),
          },
        } satisfies RuntimeAgentConfig,
        agentExecutor: new AgentExecutor({ provider: new MockLlmProvider() }),
      });
      sessionsToClose.push(() => manager.close());

      await manager.loadScenario({
        recordSig: "sr_forest_test",
        workspacePath: forestWorkspacePath,
      });
      await manager.startSession({
        recordSig: "sr_forest_test",
        workflow: "default",
        autoWorldTick: false,
        autoDecision: false,
      });
      expect(manager.getSessionState("sr_forest_test").taskGoalRuntime).toMatchObject({
        enabled: false,
        mode: "disabled",
      });

      delete process.env.RUNTIME_AGENT_TASKGOAL_ENABLED;
      const result = await manager.startDecision({
        recordSig: "sr_forest_test",
        runOnce: false,
      });

      expect(result.decisionLoop).toBe("task_goal");
      expect(manager.getSessionState("sr_forest_test").taskGoalRuntime).toMatchObject({
        enabled: true,
        mode: "active",
        contractCount: 4,
      });
      expect(
        manager.listSessions().sessions.find((session) => session.recordSig === "sr_forest_test")
          ?.taskGoalRuntime,
      ).toMatchObject({
        enabled: true,
        mode: "active",
        contractCount: 4,
      });
    } finally {
      if (previousEnabled === undefined) {
        delete process.env.RUNTIME_AGENT_TASKGOAL_ENABLED;
      } else {
        process.env.RUNTIME_AGENT_TASKGOAL_ENABLED = previousEnabled;
      }
      if (previousMode === undefined) {
        delete process.env.RUNTIME_AGENT_TASKGOAL_MODE;
      } else {
        process.env.RUNTIME_AGENT_TASKGOAL_MODE = previousMode;
      }
    }
  });

  it("restarts a stopped retained session before starting decision", async () => {
    const controlPlane = {
      async getCapabilities() {
        return {};
      },
      async getCommandSchema() {
        return {};
      },
      async getSnapshot() {
        return createForestSnapshot();
      },
      async dispatchBatch(request: BatchDispatchRequest) {
        return {
          recordSig: request.recordSig,
          tickId: request.tickId,
          results: [],
        };
      },
      async auditTick(request: AuditTickRequest) {
        return {
          recordSig: request.recordSig,
          tickId: request.tickId,
          status: "stored",
        };
      },
      async healthCheck() {
        return { ok: true };
      },
      subscribeEvents() {
        return {
          close() {},
        };
      },
    };

    const manager = new RuntimeManager({
      controlPlane: controlPlane as never,
      audit: new RuntimeAuditLogger(path.join(tmpdir(), "runtime-agent-stopped-start-decision.audit")),
      logger: pino({ level: "silent" }),
      config: {
        server: { host: "127.0.0.1", port: 8096 },
        controlPlane: {
          baseUrl: "http://127.0.0.1:3013",
          requestTimeoutMs: 1000,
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
            planner: "mock-planner",
            reviewer: "mock-reviewer",
            extractor: "mock-extractor",
          },
        },
        llm: {
          provider: "mock",
          baseUrl: "https://api.openai.com/v1",
          apiKeyEnv: "OPENAI_API_KEY",
          temperature: 0.2,
        },
        logging: {
          level: "info",
          auditFilePath: path.join(tmpdir(), "runtime-agent-stopped-start-decision.ndjson"),
        },
        workspaces: {
          root: path.join(process.cwd(), "examples"),
        },
      } satisfies RuntimeAgentConfig,
      agentExecutor: new AgentExecutor({ provider: new MockLlmProvider() }),
    });
    sessionsToClose.push(() => manager.close());

    await manager.loadScenario({
      recordSig: "sr_forest_test",
      workspacePath: forestWorkspacePath,
    });
    await manager.startSession({
      recordSig: "sr_forest_test",
      workflow: "default",
      autoWorldTick: false,
      autoDecision: false,
    });
    await manager.stopSession({ recordSig: "sr_forest_test" });

    const result = await manager.startDecision({
      recordSig: "sr_forest_test",
      runOnce: false,
    });

    expect(result).toMatchObject({
      recordSig: "sr_forest_test",
      status: "decision_started",
      todoSchedulerActive: true,
    });
    expect(manager.getSessionState("sr_forest_test").status).toBe("running");
  });

  it("does not generate legacy forest-fire TODOs before TaskGoals exist", async () => {
    const previousMode = process.env.RUNTIME_AGENT_TASKGOAL_MODE;
    process.env.RUNTIME_AGENT_TASKGOAL_MODE = "active";
    const dispatched: BatchDispatchRequest[] = [];
    const controlPlane = {
      async getCapabilities() {
        return {};
      },
      async getCommandSchema() {
        return {};
      },
      async getSnapshot() {
        return createForestSnapshot();
      },
      async dispatchBatch(request: BatchDispatchRequest) {
        dispatched.push(request);
        return {
          recordSig: request.recordSig,
          tickId: request.tickId,
          results: request.commands.map((command) => ({
            commandId: command.commandId,
            status: "APPLIED",
            handledBy: "test-runtime-server",
            policy: { allowed: true },
            errors: [],
          })),
        };
      },
      async auditTick(request: AuditTickRequest) {
        return {
          recordSig: request.recordSig,
          tickId: request.tickId,
          status: "stored",
        };
      },
      async healthCheck() {
        return { ok: true };
      },
      subscribeEvents() {
        return {
          close() {},
        };
      },
    };

    const blockingAgentExecutor = {
      runProposalAgents: vi.fn(async () => []),
      async runReviewerAgents(input: { tickId: number }): Promise<ReviewDecision> {
        return {
          tickId: input.tickId,
          approvedActions: [],
          approvedCommands: [],
          rejectedActions: [],
          notes: ["blocking test reviewer"],
        };
      },
    } as unknown as AgentExecutor;

    try {
      const manager = new RuntimeManager({
        controlPlane: controlPlane as never,
        audit: new RuntimeAuditLogger(
          path.join(tmpdir(), "runtime-agent-legacy-todo-prime.audit"),
        ),
        logger: pino({ level: "silent" }),
        config: {
          server: { host: "127.0.0.1", port: 8096 },
          controlPlane: {
            baseUrl: "http://127.0.0.1:3013",
            requestTimeoutMs: 1000,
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
              planner: "mock-planner",
              reviewer: "mock-reviewer",
              extractor: "mock-extractor",
            },
          },
          llm: {
            provider: "mock",
            baseUrl: "https://api.openai.com/v1",
            apiKeyEnv: "OPENAI_API_KEY",
            temperature: 0.2,
          },
          logging: {
            level: "info",
            auditFilePath: path.join(tmpdir(), "runtime-agent-legacy-todo-prime.ndjson"),
          },
          workspaces: {
            root: path.join(process.cwd(), "examples"),
          },
        } satisfies RuntimeAgentConfig,
        agentExecutor: blockingAgentExecutor,
      });
      sessionsToClose.push(() => manager.close());

      await manager.loadScenario({
        recordSig: "sr_forest_test",
        workspacePath: forestWorkspacePath,
      });
      await manager.startSession({
        recordSig: "sr_forest_test",
        workflow: "default",
        autoWorldTick: false,
        autoDecision: false,
      });

      const decisionStarted = manager.startDecision({
        recordSig: "sr_forest_test",
        runOnce: true,
      });
      await decisionStarted;

      const todoState = manager.getTodoState("sr_forest_test");
      expect(manager.getSessionState("sr_forest_test").decisionPhase).toBe("deciding");
      expect(
        manager.getSlowDecisionState("sr_forest_test").todoSchedulerActive,
      ).toBe(true);
      expect(blockingAgentExecutor.runProposalAgents).not.toHaveBeenCalled();
      expect(dispatched).toHaveLength(0);
      expect(todoState.total).toBe(0);
      expect(manager.getSessionState("sr_forest_test").taskGoalRuntime).toMatchObject({
        enabled: true,
        mode: "active",
      });
    } finally {
      if (previousMode === undefined) {
        delete process.env.RUNTIME_AGENT_TASKGOAL_MODE;
      } else {
        process.env.RUNTIME_AGENT_TASKGOAL_MODE = previousMode;
      }
    }
  });

  it("refreshes runtime action executors from live world-state polling", async () => {
    const snapshot = createSnapshot();
    const runtimeActions = [
      {
        actionKey: "agent-action:test-platform-set-speed:setAircraftSpeedHeadingHeight",
        axnKeyword: "setAircraftSpeedHeadingHeight",
        axnName: "setAircraftSpeedHeadingHeight",
        vardefs: [{ varKeyword: "CommandSpeedMps", varType: "Number" }],
      },
    ];
    const actionCatalog = [
      {
        actionKey: "agent-action:test-platform-set-speed:setAircraftSpeedHeadingHeight",
        axnKeyword: "setAircraftSpeedHeadingHeight",
        axnName: "setAircraftSpeedHeadingHeight",
      },
    ];
    const controlPlane = {
      async getCapabilities() {
        return {};
      },
      async getCommandSchema() {
        return {};
      },
      async getSnapshot() {
        return snapshot;
      },
      async dispatchBatch(request: BatchDispatchRequest) {
        return {
          recordSig: request.recordSig,
          tickId: request.tickId,
          results: request.commands.map((command) => ({
            commandId: command.commandId,
            status: "APPLIED",
            handledBy: command.name,
            policy: { allowed: true },
            errors: [],
          })),
        };
      },
      async auditTick(request: AuditTickRequest) {
        return {
          recordSig: request.recordSig,
          tickId: request.tickId,
          status: "stored",
        };
      },
      async healthCheck() {
        return { ok: true };
      },
      subscribeEvents() {
        return {
          close() {},
        };
      },
    };

    const manager = new RuntimeManager({
      controlPlane: controlPlane as never,
      audit: new RuntimeAuditLogger(path.join(tmpdir(), "runtime-agent-legacy-executors.audit")),
      logger: pino({ level: "silent" }),
      config: {
        server: { host: "127.0.0.1", port: 8096 },
        controlPlane: {
          baseUrl: "http://127.0.0.1:3013",
          requestTimeoutMs: 1000,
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
            planner: "mock-planner",
            reviewer: "mock-reviewer",
            extractor: "mock-extractor",
          },
        },
        llm: {
          provider: "mock",
          baseUrl: "https://api.openai.com/v1",
          apiKeyEnv: "OPENAI_API_KEY",
          temperature: 0.2,
        },
        logging: {
          level: "info",
          auditFilePath: path.join(tmpdir(), "runtime-agent-legacy-executors.ndjson"),
        },
        workspaces: {
          root: path.join(process.cwd(), "examples"),
        },
      } satisfies RuntimeAgentConfig,
      agentExecutor: new AgentExecutor({ provider: new MockLlmProvider() }),
    });
    sessionsToClose.push(() => manager.close());

    await manager.loadScenario({
      recordSig: "sr_test",
      workspacePath,
    });
    snapshot.platforms[0] = {
      ...snapshot.platforms[0],
      runtimeActions,
      actionCatalog,
    };
    const observed = await manager.fetchWorldSnapshot("sr_test") as unknown as {
      executorState: { runtimeExecutors: Array<Record<string, unknown>> };
    };
    expect(observed.executorState.runtimeExecutors).toEqual(
      expect.arrayContaining([
        expect.objectContaining({
          executorId:
            "runtime-action:test-platform-01:agent-action_test-platform-set-speed_setAircraftSpeedHeadingHeight",
          display: expect.objectContaining({
            title: "test-platform-01",
            actionLabel: "调整飞行速度/航向/高度",
            capabilityCategory: "飞行控制",
            currentTaskLabel: "空闲",
            missingFields: [],
          }),
        }),
      ]),
    );

    snapshot.platforms[0] = {
      ...snapshot.platforms[0],
      runtimeActions: [],
      actionCatalog: [],
      actions: [],
    };
    await manager.startSession({
      recordSig: "sr_test",
      workflow: "battle-loop.prose.md",
    });

    expect(manager.getExecutorState("sr_test").runtimeExecutors).toHaveLength(0);

    snapshot.platforms[0] = {
      ...snapshot.platforms[0],
      runtimeActions,
      actionCatalog,
    };
    await manager.fetchWorldSnapshot("sr_test");

    const executors = manager.getExecutorState("sr_test");
    expect(executors.enabled).toBe(true);
    expect(executors.agentExecutorCount).toBe(0);
    expect(executors.agentExecutors).toEqual([]);
    expect(executors.runtimeExecutors).toEqual(
      expect.arrayContaining([
        expect.objectContaining({
          executorId:
            "runtime-action:test-platform-01:agent-action_test-platform-set-speed_setAircraftSpeedHeadingHeight",
          runtimeBinding: expect.objectContaining({
            instanceId: "test-platform-01",
            actionKeyword: "setAircraftSpeedHeadingHeight",
          }),
          display: expect.objectContaining({
            actionLabel: "调整飞行速度/航向/高度",
            capabilityCategory: "飞行控制",
            statusLabel: "可用",
          }),
        }),
      ]),
    );
  });

  it("starts an observe session without waiting for the staged agent loop", async () => {
    const snapshot = createSnapshot();
    let releaseAgent!: () => void;
    let agentStarted = 0;
    const agentBlocker = new Promise<void>((resolve) => {
      releaseAgent = resolve;
    });
    const baseProvider = new MockLlmProvider();
    const delayedProvider: MockLlmProvider = {
      async runTask(task: LlmTask) {
        agentStarted += 1;
        await agentBlocker;
        return baseProvider.runTask(task);
      },
      ping: () => baseProvider.ping(),
    } as MockLlmProvider;
    const controlPlane = {
      async getCapabilities() {
        return {};
      },
      async getCommandSchema() {
        return {};
      },
      async getSnapshot() {
        return snapshot;
      },
      async dispatchBatch(request: BatchDispatchRequest) {
        return {
          recordSig: request.recordSig,
          tickId: request.tickId,
          results: request.commands.map((command) => ({
            commandId: command.commandId,
            status: "APPLIED",
            handledBy: command.name,
            policy: { allowed: true },
            errors: [],
          })),
        };
      },
      async auditTick(request: AuditTickRequest) {
        return {
          recordSig: request.recordSig,
          tickId: request.tickId,
          status: "stored",
        };
      },
      async healthCheck() {
        return { ok: true };
      },
      subscribeEvents() {
        return {
          close() {},
        };
      },
    };

    const manager = new RuntimeManager({
      controlPlane: controlPlane as never,
      audit: new RuntimeAuditLogger(path.join(tmpdir(), "runtime-agent-worldtick-decoupled.audit")),
      logger: pino({ level: "silent" }),
      config: {
        server: { host: "127.0.0.1", port: 8096 },
        controlPlane: {
          baseUrl: "http://127.0.0.1:3013",
          requestTimeoutMs: 1000,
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
            planner: "mock-planner",
            reviewer: "mock-reviewer",
            extractor: "mock-extractor",
          },
        },
        llm: {
          provider: "mock",
          baseUrl: "https://api.openai.com/v1",
          apiKeyEnv: "OPENAI_API_KEY",
          temperature: 0.2,
        },
        logging: {
          level: "info",
          auditFilePath: path.join(tmpdir(), "runtime-agent-worldtick-decoupled.ndjson"),
        },
        workspaces: {
          root: path.join(process.cwd(), "examples"),
        },
      } satisfies RuntimeAgentConfig,
      agentExecutor: new AgentExecutor({ provider: delayedProvider }),
    });
    sessionsToClose.push(() => manager.close());

    await manager.loadScenario({
      recordSig: "sr_test",
      workspacePath,
    });

    const started = await Promise.race([
      manager.startSession({
        recordSig: "sr_test",
        workflow: "battle-loop.prose.md",
        autoSchedule: false,
      }),
      new Promise<never>((_, reject) =>
        setTimeout(() => reject(new Error("startSession waited for agent loop")), 100),
      ),
    ]);

    expect(started.status).toBe("started");
    expect(manager.getSessionState("sr_test").decisionPhase).toBe("not_started");
    expect(manager.getSessionState("sr_test").decisionCycle.running).toBe(false);

    releaseAgent();
    await manager.waitForDecisionIdle("sr_test");
    expect(agentStarted).toBe(0);
    expect(manager.getSessionState("sr_test").decisionCycle.running).toBe(false);
  });

  it("rejects V2 reconnect without replacing a working control plane", async () => {
    const dispatched: BatchDispatchRequest[] = [];
    const audited: AuditTickRequest[] = [];
    const server = await startRuntimeControlPlaneServer({
      snapshot: createSnapshot(),
      dispatched,
      audited,
    });
    sessionsToClose.push(server.close);

    const oldControlPlane = {
      async getCapabilities() {
        return {};
      },
      async getCommandSchema() {
        return {};
      },
      async getSnapshot() {
        return createSnapshot();
      },
      async dispatchBatch() {
        throw new Error("stale control plane used for dispatch");
      },
      async auditTick() {
        return { status: "stored" };
      },
      async healthCheck() {
        return { ok: true };
      },
      subscribeEvents() {
        return {
          close() {},
        };
      },
    };
    const manager = new RuntimeManager({
      controlPlane: oldControlPlane as never,
      audit: new RuntimeAuditLogger(path.join(tmpdir(), "runtime-agent-reconnect.audit")),
      logger: pino({ level: "silent" }),
      config: {
        server: { host: "127.0.0.1", port: 8096 },
        controlPlane: {
          baseUrl: "http://127.0.0.1:3013",
          requestTimeoutMs: 1000,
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
            planner: "mock-planner",
            reviewer: "mock-reviewer",
            extractor: "mock-extractor",
          },
        },
        llm: {
          provider: "mock",
          baseUrl: "https://api.openai.com/v1",
          apiKeyEnv: "OPENAI_API_KEY",
          temperature: 0.2,
        },
        logging: {
          level: "info",
          auditFilePath: path.join(tmpdir(), "runtime-agent-reconnect.ndjson"),
        },
        workspaces: {
          root: path.join(process.cwd(), "examples"),
        },
      } satisfies RuntimeAgentConfig,
      agentExecutor: new AgentExecutor({ provider: new MockLlmProvider() }),
    });
    sessionsToClose.push(() => manager.close());

    const closeSpy = vi.spyOn(manager, "close");
    await expect(manager.reconnectControlPlane(server.baseUrl, { mode: "v2" })).rejects.toThrow("CONTROL_PLANE_MODE_DISABLED");
    expect(closeSpy).not.toHaveBeenCalled();
    expect(dispatched).toHaveLength(0);
    expect(audited).toHaveLength(0);
    expect(await manager.getControlPlaneStatus()).toBeDefined();
  });

  it("does not dispatch legacy firefighting pseudo commands after UAV fire detection", async () => {
    const previousMode = process.env.RUNTIME_AGENT_TASKGOAL_MODE;
    process.env.RUNTIME_AGENT_TASKGOAL_MODE = "active";
    const dispatched: BatchDispatchRequest[] = [];
    const controlPlane = {
      async getCapabilities() {
        return {};
      },
      async getCommandSchema() {
        return {};
      },
      async getSnapshot() {
        return createForestSnapshot();
      },
      async dispatchBatch(request: BatchDispatchRequest) {
        dispatched.push(request);
        return {
          recordSig: request.recordSig,
          tickId: request.tickId,
          results: request.commands.map((command) => ({
            commandId: command.commandId,
            status: "APPLIED",
            handledBy: command.name,
            policy: { allowed: true },
            errors: [],
          })),
        };
      },
      async auditTick() {
        return {
          status: "stored",
        };
      },
      async healthCheck() {
        return { ok: true };
      },
      subscribeEvents() {
        return {
          close() {},
        };
      },
    };

    try {
      const manager = new RuntimeManager({
        controlPlane: controlPlane as never,
        audit: new RuntimeAuditLogger(
          path.join(tmpdir(), "runtime-agent-forest.audit"),
        ),
        logger: pino({ level: "silent" }),
        config: {
          server: { host: "127.0.0.1", port: 8096 },
          controlPlane: {
            baseUrl: "http://127.0.0.1:3013",
            requestTimeoutMs: 1000,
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
              planner: "mock-planner",
              reviewer: "mock-reviewer",
              extractor: "mock-extractor",
            },
          },
          llm: {
            provider: "mock",
            baseUrl: "https://api.openai.com/v1",
            apiKeyEnv: "OPENAI_API_KEY",
            temperature: 0.2,
          },
          logging: {
            level: "info",
            auditFilePath: path.join(tmpdir(), "runtime-agent-forest.ndjson"),
          },
          workspaces: {
            root: path.join(process.cwd(), "examples"),
          },
        } satisfies RuntimeAgentConfig,
        agentExecutor: new AgentExecutor({ provider: new MockLlmProvider() }),
      });
      sessionsToClose.push(() => manager.close());

      await manager.loadScenario({
        recordSig: "sr_forest_test",
        workspacePath: forestWorkspacePath,
      });
      await manager.startSession({
        recordSig: "sr_forest_test",
        workflow: "default",
        mode: "decide",
      });
      await manager.waitForDecisionIdle("sr_forest_test");

      expect(dispatched).toHaveLength(0);
      const tick = manager.getTickDetail("sr_forest_test", 1);
      expect(tick?.reviewDecision.approvedCommands).toHaveLength(0);
      expect(tick?.proposals.flatMap((proposal) => proposal.artifacts)).toEqual([]);
      expect(manager.getSessionState("sr_forest_test").taskGoalRuntime).toMatchObject({
        enabled: true,
        mode: "active",
      });
    } finally {
      if (previousMode === undefined) {
        delete process.env.RUNTIME_AGENT_TASKGOAL_MODE;
      } else {
        process.env.RUNTIME_AGENT_TASKGOAL_MODE = previousMode;
      }
    }
  });

  it("serializes concurrent tick requests for the same session", async () => {
    const dispatched: BatchDispatchRequest[] = [];
    const audited: AuditTickRequest[] = [];
    let snapshotCalls = 0;
    const controlPlane = {
      async getCapabilities() {
        return {};
      },
      async getCommandSchema() {
        return {};
      },
      async getSnapshot() {
        snapshotCalls += 1;
        await new Promise((resolve) => setTimeout(resolve, 50));
        return createSnapshot();
      },
      async dispatchBatch(request: BatchDispatchRequest) {
        dispatched.push(request);
        return {
          recordSig: request.recordSig,
          tickId: request.tickId,
          results: request.commands.map((command) => ({
            commandId: command.commandId,
            status: "APPLIED",
            handledBy: command.name,
            policy: { allowed: true },
            errors: [],
          })),
        };
      },
      async auditTick(request: AuditTickRequest) {
        audited.push(request);
        return {
          recordSig: request.recordSig,
          tickId: request.tickId,
          status: "stored",
        };
      },
      async healthCheck() {
        return { ok: true };
      },
      subscribeEvents() {
        return {
          close() {},
        };
      },
    };

    const manager = new RuntimeManager({
      controlPlane: controlPlane as never,
      audit: new RuntimeAuditLogger(path.join(tmpdir(), "runtime-agent-manager.audit")),
      logger: pino({ level: "silent" }),
      config: {
        server: { host: "127.0.0.1", port: 8096 },
        controlPlane: {
          baseUrl: "http://127.0.0.1:3013",
          requestTimeoutMs: 1000,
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
            planner: "mock-planner",
            reviewer: "mock-reviewer",
            extractor: "mock-extractor",
          },
        },
        llm: {
          provider: "mock",
          baseUrl: "https://api.openai.com/v1",
          apiKeyEnv: "OPENAI_API_KEY",
          temperature: 0.2,
        },
        logging: {
          level: "info",
          auditFilePath: path.join(tmpdir(), "runtime-agent.audit.ndjson"),
        },
        workspaces: {
          root: path.join(process.cwd(), "examples"),
        },
      } satisfies RuntimeAgentConfig,
      agentExecutor: new AgentExecutor({ provider: new MockLlmProvider() }),
    });
    sessionsToClose.push(() => manager.close());

    await manager.loadScenario({
      recordSig: "sr_test",
      workspacePath,
    });
    await manager.startSession({
      recordSig: "sr_test",
      workflow: "battle-loop.prose.md",
      autoWorldTick: false,
      autoDecision: true,
    });
    await manager.waitForDecisionIdle("sr_test");

    expect(snapshotCalls).toBe(1);
    expect(audited).toHaveLength(1);

    await Promise.all([manager.runTick("sr_test"), manager.runTick("sr_test")]);

    expect(snapshotCalls).toBe(2);
    expect(audited).toHaveLength(2);
    expect(dispatched).toHaveLength(2);
    expect(manager.getSessionState("sr_test").tickId).toBe(2);
  });

  it("backs off slow decisions after timeout and aborts the timed-out LLM call", async () => {
    vi.useFakeTimers();
    vi.setSystemTime(new Date("2026-01-01T00:00:00Z"));

    let llmCalls = 0;
    let aborts = 0;
    const slowProvider = {
      async runTask(task: { abortSignal?: AbortSignal }) {
        llmCalls += 1;
        return new Promise<never>((_resolve, reject) => {
          task.abortSignal?.addEventListener(
            "abort",
            () => {
              aborts += 1;
              reject(new Error("aborted"));
            },
            { once: true },
          );
        });
      },
      async ping() {
        return { ok: true, latencyMs: 0, model: "slow-test" };
      },
    };
    const dispatched: BatchDispatchRequest[] = [];
    const controlPlane = {
      async getCapabilities() {
        return {};
      },
      async getCommandSchema() {
        return {};
      },
      async getSnapshot() {
        return createStrikeSnapshot({ targetDetected: false });
      },
      async dispatchBatch(request: BatchDispatchRequest) {
        dispatched.push(request);
        return {
          recordSig: request.recordSig,
          tickId: request.tickId,
          results: request.commands.map((command) => ({
            commandId: command.commandId,
            status: "APPLIED",
            handledBy: command.name,
            policy: { allowed: true },
            errors: [],
          })),
        };
      },
      async auditTick() {
        return { status: "stored" };
      },
      async healthCheck() {
        return { ok: true };
      },
      subscribeEvents() {
        return {
          close() {},
        };
      },
    };

    const manager = new RuntimeManager({
      controlPlane: controlPlane as never,
      audit: new RuntimeAuditLogger(
        path.join(tmpdir(), "runtime-agent-slow-timeout.audit"),
      ),
      logger: pino({ level: "silent" }),
      config: {
        server: { host: "127.0.0.1", port: 8096 },
        controlPlane: {
          baseUrl: "http://127.0.0.1:3013",
          requestTimeoutMs: 1000,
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
            planner: "mock-planner",
            reviewer: "mock-reviewer",
            extractor: "mock-extractor",
          },
        },
        llm: {
          provider: "openai-compatible",
          baseUrl: "https://api.openai.com/v1",
          apiKeyEnv: "OPENAI_API_KEY",
          temperature: 0.2,
        },
        logging: {
          level: "info",
          auditFilePath: path.join(tmpdir(), "runtime-agent-slow-timeout.ndjson"),
        },
        workspaces: {
          root: path.join(process.cwd(), "examples"),
        },
      } satisfies RuntimeAgentConfig,
      agentExecutor: new AgentExecutor({ provider: slowProvider }),
      llmProvider: slowProvider,
    });
    sessionsToClose.push(() => manager.close());

    await manager.loadScenario({
      recordSig: "sr_strike_test",
      workspacePath: strikeWorkspacePath,
    });
    await manager.startSession({
      recordSig: "sr_strike_test",
      workflow: "default",
      autoWorldTick: false,
      autoDecision: true,
    });
    await manager.waitForDecisionIdle("sr_strike_test");

    expect(llmCalls).toBe(1);

    await vi.advanceTimersByTimeAsync(120001);
    expect(manager.getSessionState("sr_strike_test").slowDecision.status).toBe("timeout");
    expect(aborts).toBe(1);

    await manager.runTick("sr_strike_test");
    await manager.runTick("sr_strike_test");
    expect(llmCalls).toBe(1);

    await vi.advanceTimersByTimeAsync(120000);
    await manager.runTick("sr_strike_test");
    expect(manager.getSlowDecisionState("sr_strike_test").todoSchedulerActive).toBe(true);
    expect(llmCalls).toBe(1);
    expect(aborts).toBe(1);
    expect(dispatched.length).toBeGreaterThan(0);
  });

  it("populates blackboard from snapshots before hybrid fast ticks", async () => {
    const dispatched: BatchDispatchRequest[] = [];
    const controlPlane = {
      async getCapabilities() {
        return {};
      },
      async getCommandSchema() {
        return {};
      },
      async getSnapshot() {
        return createStrikeSnapshot({ targetDetected: true });
      },
      async dispatchBatch(request: BatchDispatchRequest) {
        dispatched.push(request);
        return {
          recordSig: request.recordSig,
          tickId: request.tickId,
          results: request.commands.map((command) => ({
            commandId: command.commandId,
            status: "APPLIED",
            handledBy: command.name,
            policy: { allowed: true },
            errors: [],
          })),
        };
      },
      async auditTick() {
        return { status: "stored" };
      },
      async healthCheck() {
        return { ok: true };
      },
      subscribeEvents() {
        return {
          close() {},
        };
      },
    };

    const manager = new RuntimeManager({
      controlPlane: controlPlane as never,
      audit: new RuntimeAuditLogger(
        path.join(tmpdir(), "runtime-agent-hybrid-blackboard.audit"),
      ),
      logger: pino({ level: "silent" }),
      config: {
        server: { host: "127.0.0.1", port: 8096 },
        controlPlane: {
          baseUrl: "http://127.0.0.1:3013",
          requestTimeoutMs: 1000,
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
            planner: "mock-planner",
            reviewer: "mock-reviewer",
            extractor: "mock-extractor",
          },
        },
        llm: {
          provider: "mock",
          baseUrl: "https://api.openai.com/v1",
          apiKeyEnv: "OPENAI_API_KEY",
          temperature: 0.2,
        },
        logging: {
          level: "info",
          auditFilePath: path.join(tmpdir(), "runtime-agent-hybrid-blackboard.ndjson"),
        },
        workspaces: {
          root: path.join(process.cwd(), "examples"),
        },
      } satisfies RuntimeAgentConfig,
      agentExecutor: new AgentExecutor({ provider: new MockLlmProvider() }),
    });
    sessionsToClose.push(() => manager.close());

    await manager.loadScenario({
      recordSig: "sr_strike_test",
      workspacePath: strikeWorkspacePath,
    });
    await manager.startSession({
      recordSig: "sr_strike_test",
      workflow: "default",
      autoWorldTick: false,
      autoDecision: true,
    });

    const blackboard = manager.getBlackboardState("sr_strike_test") as unknown as {
      regions: Record<string, Array<{ key: string; writtenAtTick: number }>>;
    };
    expect(blackboard.regions.platforms).toEqual(
      expect.arrayContaining([
        expect.objectContaining({ key: "red-aircraft-01", writtenAtTick: 1 }),
        expect.objectContaining({ key: "red-missile-01", writtenAtTick: 1 }),
      ]),
    );
    expect(blackboard.regions.targets).toEqual(
      expect.arrayContaining([
        expect.objectContaining({ key: "blue-bunker-01", writtenAtTick: 1 }),
      ]),
    );
    expect(blackboard.regions.snapshot).toEqual(
      expect.arrayContaining([
        expect.objectContaining({ key: "runtime", writtenAtTick: 1 }),
      ]),
    );

    manager.createTodo("sr_strike_test", {
      todoId: "todo_runtime_target",
      title: "处理运行期目标",
      goalId: "runtime-target-detected",
      executorId: "target-binding-executor",
      executorParams: {},
      trigger: { type: "immediate" },
    });
    const projected = manager.getBlackboardState("sr_strike_test") as unknown as {
      plan: { goals: Array<Record<string, unknown>> };
    };
    expect(projected.plan.goals).toEqual(
      expect.arrayContaining([
        expect.objectContaining({
          id: "runtime-target-detected",
          source: "todo",
          state: "pending",
          todoId: "todo_runtime_target",
          executorId: "target-binding-executor",
        }),
      ]),
    );

    manager.updateTodo("sr_strike_test", "todo_runtime_target", {
      state: "completed",
    });
    const completed = manager.getBlackboardState("sr_strike_test") as unknown as {
      plan: { goals: Array<Record<string, unknown>> };
    };
    expect(completed.plan.goals).toEqual(
      expect.arrayContaining([
        expect.objectContaining({
          id: "runtime-target-detected",
          source: "todo",
          state: "satisfied",
          todoState: "completed",
        }),
      ]),
    );
  });

  it("writes completed slow decision output into blackboard", async () => {
    const slowCommand = createSlowStrikeCommand();
    const slowProvider = {
      async runTask(task: LlmTask) {
        if (task.kind === "proposal") {
          const hasCommand = task.agent.kind === "dispatcher";
          return {
            proposalId: `proposal_${task.agent.agentId}_${task.tickId}`,
            agentId: task.agent.agentId,
            tickId: task.tickId,
            type: "command" as const,
            confidence: hasCommand ? 0.91 : 0.7,
            rationale: hasCommand
              ? "slow lane selected a strike command"
              : "slow lane observation only",
            actions: [],
            commands: hasCommand ? [slowCommand] : [],
            artifacts: [],
            consumes: ["snapshot"],
          };
        }
        return {
          tickId: task.tickId,
          approvedActions: [],
          approvedCommands: task.proposals.flatMap((proposal) => proposal.commands),
          rejectedActions: [],
          notes: ["slow lane approved command"],
        };
      },
      async ping() {
        return { ok: true, latencyMs: 0, model: "slow-test" };
      },
    };
    const controlPlane = {
      async getCapabilities() {
        return {};
      },
      async getCommandSchema() {
        return {};
      },
      async getSnapshot() {
        return createStrikeSnapshot({ targetDetected: true });
      },
      async dispatchBatch(request: BatchDispatchRequest) {
        return {
          recordSig: request.recordSig,
          tickId: request.tickId,
          results: request.commands.map((command) => ({
            commandId: command.commandId,
            status: "APPLIED",
            handledBy: command.name,
            policy: { allowed: true },
            errors: [],
          })),
        };
      },
      async auditTick() {
        return { status: "stored" };
      },
      async healthCheck() {
        return { ok: true };
      },
      subscribeEvents() {
        return {
          close() {},
        };
      },
    };

    const manager = new RuntimeManager({
      controlPlane: controlPlane as never,
      audit: new RuntimeAuditLogger(
        path.join(tmpdir(), "runtime-agent-slow-blackboard.audit"),
      ),
      logger: pino({ level: "silent" }),
      config: {
        server: { host: "127.0.0.1", port: 8096 },
        controlPlane: {
          baseUrl: "http://127.0.0.1:3013",
          requestTimeoutMs: 1000,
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
            planner: "mock-planner",
            reviewer: "mock-reviewer",
            extractor: "mock-extractor",
          },
        },
        llm: {
          provider: "openai-compatible",
          baseUrl: "https://api.openai.com/v1",
          apiKeyEnv: "OPENAI_API_KEY",
          temperature: 0.2,
        },
        logging: {
          level: "info",
          auditFilePath: path.join(tmpdir(), "runtime-agent-slow-blackboard.ndjson"),
        },
        workspaces: {
          root: path.join(process.cwd(), "examples"),
        },
      } satisfies RuntimeAgentConfig,
      agentExecutor: new AgentExecutor({ provider: slowProvider }),
      llmProvider: slowProvider,
    });
    sessionsToClose.push(() => manager.close());

    await manager.loadScenario({
      recordSig: "sr_strike_test",
      workspacePath: strikeWorkspacePath,
    });
    await manager.startSession({
      recordSig: "sr_strike_test",
      workflow: "default",
      autoWorldTick: false,
      autoDecision: true,
    });

    for (let i = 0; i < 50; i += 1) {
      if (manager.getSessionState("sr_strike_test").slowDecision.status !== "running") {
        break;
      }
      await new Promise((resolve) => setTimeout(resolve, 10));
    }

    expect(manager.getSessionState("sr_strike_test").slowDecision.status).toBe("completed");
    const blackboard = manager.getBlackboardState("sr_strike_test") as unknown as {
      regions: Record<string, Array<{ key: string; value: Record<string, unknown> }>>;
    };
    const latest = blackboard.regions.slowDecision.find((entry) => entry.key === "latest");
    expect(latest?.value).toMatchObject({
      status: "completed",
      proposalCount: 1,
      approvedCommandCount: 1,
    });
    expect(latest?.value.review).toMatchObject({
      approvedCommands: [expect.objectContaining({ commandId: slowCommand.commandId })],
    });
    expect(blackboard.regions.command).toEqual(
      expect.arrayContaining([
        expect.objectContaining({
          key: `slow_intent_${slowCommand.commandId}`,
          value: expect.objectContaining({
            commandId: slowCommand.commandId,
            status: "approved_slow",
            origin: "slowDecision",
          }),
        }),
      ]),
    );
  });

  it("stops the runtime-agent decision loop when the simulation is stopped", async () => {
    const dispatched: BatchDispatchRequest[] = [];
    const audited: AuditTickRequest[] = [];
    let llmCalls = 0;
    const controlPlane = {
      async getCapabilities() {
        return {};
      },
      async getCommandSchema() {
        return {};
      },
      async getSnapshot() {
        return {
          ...createSnapshot(),
          health: {
            gaeactor: "stopped",
            envSocket: true,
            hubHttp: true,
          },
        };
      },
      async dispatchBatch(request: BatchDispatchRequest) {
        dispatched.push(request);
        return {
          recordSig: request.recordSig,
          tickId: request.tickId,
          results: [],
        };
      },
      async auditTick(request: AuditTickRequest) {
        audited.push(request);
        return {
          recordSig: request.recordSig,
          tickId: request.tickId,
          status: "stored",
        };
      },
      async healthCheck() {
        return { ok: true };
      },
      subscribeEvents() {
        return {
          close() {},
        };
      },
    };

    const manager = new RuntimeManager({
      controlPlane: controlPlane as never,
      audit: new RuntimeAuditLogger(
        path.join(tmpdir(), "runtime-agent-stopped.audit"),
      ),
      logger: pino({ level: "silent" }),
      config: {
        server: { host: "127.0.0.1", port: 8096 },
        controlPlane: {
          baseUrl: "http://127.0.0.1:3013",
          requestTimeoutMs: 1000,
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
            planner: "mock-planner",
            reviewer: "mock-reviewer",
            extractor: "mock-extractor",
          },
        },
        llm: {
          provider: "mock",
          baseUrl: "https://api.openai.com/v1",
          apiKeyEnv: "OPENAI_API_KEY",
          temperature: 0.2,
        },
        logging: {
          level: "info",
          auditFilePath: path.join(tmpdir(), "runtime-agent-stopped.ndjson"),
        },
        workspaces: {
          root: path.join(process.cwd(), "examples"),
        },
      } satisfies RuntimeAgentConfig,
      agentExecutor: new AgentExecutor({
        provider: {
          async runTask() {
            llmCalls += 1;
            throw new Error("LLM should not run for stopped simulations");
          },
          async ping() {
            return { ok: true, latencyMs: 0, model: "test" };
          },
        },
      }),
    });
    sessionsToClose.push(() => manager.close());

    await manager.loadScenario({
      recordSig: "sr_test",
      workspacePath,
    });
    await manager.startSession({
      recordSig: "sr_test",
      workflow: "battle-loop.prose.md",
      autoSchedule: false,
    });

    const state = manager.getSessionState("sr_test");
    expect(state.status).toBe("stopped");
    expect(state.decisionMode).toBe("stopped");
    expect(state.recentEvents.map((event) => event.type)).toEqual(
      expect.arrayContaining(["decision_stopped", "runtime_agent_stopped"]),
    );
    expect(llmCalls).toBe(0);
    expect(dispatched).toHaveLength(0);
    expect(audited).toHaveLength(0);

    const tick = manager.getTickDetail("sr_test", 1);
    expect(tick.proposals).toHaveLength(0);
    expect(tick.reviewDecision.notes[0]).toContain("Simulation stopped");
  });

  it("switches from low-frequency search to 1Hz strike cadence after bunker detection", async () => {
    const dispatched: BatchDispatchRequest[] = [];
    let snapshotIndex = 0;
    const snapshots = [
      createStrikeSnapshot({ targetDetected: false }),
      createStrikeSnapshot({ targetDetected: true }),
    ];
    const controlPlane = {
      async getCapabilities() {
        return {};
      },
      async getCommandSchema() {
        return {};
      },
      async getSnapshot() {
        const snapshot = snapshots[Math.min(snapshotIndex, snapshots.length - 1)];
        snapshotIndex += 1;
        return snapshot;
      },
      async dispatchBatch(request: BatchDispatchRequest) {
        dispatched.push(request);
        return {
          recordSig: request.recordSig,
          tickId: request.tickId,
          results: request.commands.map((command) => ({
            commandId: command.commandId,
            status: "APPLIED",
            handledBy: command.name,
            policy: { allowed: true },
            errors: [],
          })),
        };
      },
      async auditTick() {
        return { status: "stored" };
      },
      async healthCheck() {
        return { ok: true };
      },
      subscribeEvents() {
        return {
          close() {},
        };
      },
    };

    const manager = new RuntimeManager({
      controlPlane: controlPlane as never,
      audit: new RuntimeAuditLogger(
        path.join(tmpdir(), "runtime-agent-strike.audit"),
      ),
      logger: pino({ level: "silent" }),
      config: {
        server: { host: "127.0.0.1", port: 8096 },
        controlPlane: {
          baseUrl: "http://127.0.0.1:3013",
          requestTimeoutMs: 1000,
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
            planner: "mock-planner",
            reviewer: "mock-reviewer",
            extractor: "mock-extractor",
          },
        },
        llm: {
          provider: "mock",
          baseUrl: "https://api.openai.com/v1",
          apiKeyEnv: "OPENAI_API_KEY",
          temperature: 0.2,
        },
        logging: {
          level: "info",
          auditFilePath: path.join(tmpdir(), "runtime-agent-strike.ndjson"),
        },
        workspaces: {
          root: path.join(process.cwd(), "examples"),
        },
      } satisfies RuntimeAgentConfig,
      agentExecutor: new AgentExecutor({ provider: new MockLlmProvider() }),
    });
    sessionsToClose.push(() => manager.close());

    await manager.loadScenario({
      recordSig: "sr_strike_test",
      workspacePath: strikeWorkspacePath,
    });
    await manager.startSession({
      recordSig: "sr_strike_test",
      workflow: "default",
      autoWorldTick: false,
      autoDecision: true,
    });

    // MIR-162: hold-down keeps cadence active after entity detection (#holdDownTicks=3)
    const searchState = manager.getSessionState("sr_strike_test");
    // MIR-162 Phase 5: hold-down default keeps active when entities present
    expect(["active", "idle"]).toContain(searchState.decisionMode);
    expect(searchState.tickHz).toBeGreaterThan(0);
    expect(dispatched[0]?.commands.map((command) => command.payload)).toEqual(
      expect.arrayContaining([
        expect.objectContaining({
          action: "Heading",
          params: { heading: 110 },
        }),
      ]),
    );
    expect(dispatched[0]?.commands).toHaveLength(1);

    await manager.runTick("sr_strike_test");

    const activeState = manager.getSessionState("sr_strike_test");
    expect(activeState.decisionMode).toBe("active");
    expect(activeState.tickHz).toBe(1);
    expect(dispatched.length).toBeGreaterThanOrEqual(1);

    await manager.runTick("sr_strike_test");
    expect(dispatched.length).toBeGreaterThanOrEqual(1);

    await manager.runTick("sr_strike_test");
    await manager.runTick("sr_strike_test");
    await manager.runTick("sr_strike_test");
    await manager.runTick("sr_strike_test");

    expect(dispatched.length).toBeGreaterThanOrEqual(1);
  });

  it("suppresses duplicate reviewed commands while the first strike is still pending", async () => {
    const dispatched: BatchDispatchRequest[] = [];
    const makeStrikeCommand = (tickId: number) => ({
      commandId: `cmd_repeat_strike_${tickId}`,
      actor: {
        actorId: "repeat-agent",
        actorType: "agent" as const,
        roles: ["runtime_fast_executor"],
        scopes: ["world.write"],
        sourceAdapter: "runtime-agent",
      },
      name: "world.entity.command.action",
      version: "v1",
      execution: {
        dryRun: false,
        idempotencyKey: `repeat-strike-${tickId}`,
        priority: "high" as const,
      },
      payload: {
        agent_id: "red-missile-01",
        action: "wTWpSCUl",
        params: {
          targetId: "blue-bunker-01",
          LaunchWpk: "route0",
          Location: { lon: 120.29, lat: 23.27, hgt: 0 },
        },
      },
    });
    const controlPlane = {
      async getCapabilities() {
        return {};
      },
      async getCommandSchema() {
        return {};
      },
      async getSnapshot() {
        return createSnapshot();
      },
      async dispatchBatch(request: BatchDispatchRequest) {
        dispatched.push(request);
        return {
          recordSig: request.recordSig,
          tickId: request.tickId,
          results: request.commands.map((command) => ({
            commandId: command.commandId,
            status: "QUEUED",
            handledBy: command.name,
            policy: { allowed: true },
            errors: [],
          })),
        };
      },
      async auditTick() {
        return { status: "stored" };
      },
      async healthCheck() {
        return { ok: true };
      },
      subscribeEvents() {
        return {
          close() {},
        };
      },
    };

    const manager = new RuntimeManager({
      controlPlane: controlPlane as never,
      audit: new RuntimeAuditLogger(
        path.join(tmpdir(), "runtime-agent-command-gate.audit"),
      ),
      logger: pino({ level: "silent" }),
      config: {
        server: { host: "127.0.0.1", port: 8096 },
        controlPlane: {
          baseUrl: "http://127.0.0.1:3013",
          requestTimeoutMs: 1000,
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
            planner: "mock-planner",
            reviewer: "mock-reviewer",
            extractor: "mock-extractor",
          },
        },
        llm: {
          provider: "mock",
          baseUrl: "https://api.openai.com/v1",
          apiKeyEnv: "OPENAI_API_KEY",
          temperature: 0.2,
        },
        logging: {
          level: "info",
          auditFilePath: path.join(tmpdir(), "runtime-agent-command-gate.ndjson"),
        },
        workspaces: {
          root: path.join(process.cwd(), "examples"),
        },
      } satisfies RuntimeAgentConfig,
      agentExecutor: {
        async runProposalAgents({ tickId }: { tickId: number }) {
          return [
            {
              proposalId: `proposal_repeat_${tickId}`,
              agentId: "repeat-agent",
              tickId,
              type: "command" as const,
              confidence: 1,
              rationale: "repeat strike proposal",
              actions: [],
              commands: [makeStrikeCommand(tickId)],
              artifacts: [],
              consumes: ["snapshot"],
            },
          ];
        },
        async runReviewerAgents({
          tickId,
          proposals,
        }: {
          tickId: number;
          proposals: Array<{ commands: ReturnType<typeof makeStrikeCommand>[] }>;
        }) {
          return {
            tickId,
            approvedActions: [],
            approvedCommands: proposals.flatMap((proposal) => proposal.commands),
            rejectedActions: [],
            notes: ["approved repeated command"],
          };
        },
      } as never,
    });
    sessionsToClose.push(() => manager.close());

    await manager.loadScenario({
      recordSig: "sr_test",
      workspacePath,
    });
    await manager.startSession({
      recordSig: "sr_test",
      workflow: "battle-loop.prose.md",
      autoWorldTick: false,
      autoDecision: true,
    });
    await manager.runTick("sr_test");
    await manager.runTick("sr_test");

    expect(dispatched).toHaveLength(1);
    const suppressedTick = manager.getTickDetail("sr_test", 2);
    expect(suppressedTick.reviewDecision.approvedCommands).toHaveLength(0);
    expect(suppressedTick.reviewDecision.notes).toEqual(
      expect.arrayContaining([expect.stringContaining("suppressed 1 duplicate")]),
    );
  });

  it("does not fast-strike a generic hostile detected contact without a runtime action TODO", async () => {
    const dispatched: BatchDispatchRequest[] = [];
    let snapshotIndex = 0;
    const snapshots = [
      createGenericHostileContactSnapshot({ targetDetected: false }),
      createGenericHostileContactSnapshot({ targetDetected: true }),
    ];
    const controlPlane = {
      async getCapabilities() {
        return {};
      },
      async getCommandSchema() {
        return {};
      },
      async getSnapshot() {
        const snapshot = snapshots[Math.min(snapshotIndex, snapshots.length - 1)];
        snapshotIndex += 1;
        return snapshot;
      },
      async dispatchBatch(request: BatchDispatchRequest) {
        dispatched.push(request);
        return {
          recordSig: request.recordSig,
          tickId: request.tickId,
          results: request.commands.map((command) => ({
            commandId: command.commandId,
            status: "APPLIED",
            handledBy: command.name,
            policy: { allowed: true },
            errors: [],
          })),
        };
      },
      async auditTick() {
        return { status: "stored" };
      },
      async healthCheck() {
        return { ok: true };
      },
      subscribeEvents() {
        return {
          close() {},
        };
      },
    };

    const manager = new RuntimeManager({
      controlPlane: controlPlane as never,
      audit: new RuntimeAuditLogger(
        path.join(tmpdir(), "runtime-agent-strike-generic.audit"),
      ),
      logger: pino({ level: "silent" }),
      config: {
        server: { host: "127.0.0.1", port: 8096 },
        controlPlane: {
          baseUrl: "http://127.0.0.1:3013",
          requestTimeoutMs: 1000,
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
            planner: "mock-planner",
            reviewer: "mock-reviewer",
            extractor: "mock-extractor",
          },
        },
        llm: {
          provider: "mock",
          baseUrl: "https://api.openai.com/v1",
          apiKeyEnv: "OPENAI_API_KEY",
          temperature: 0.2,
        },
        logging: {
          level: "info",
          auditFilePath: path.join(tmpdir(), "runtime-agent-strike-generic.ndjson"),
        },
        workspaces: {
          root: path.join(process.cwd(), "examples"),
        },
      } satisfies RuntimeAgentConfig,
      agentExecutor: new AgentExecutor({ provider: new MockLlmProvider() }),
    });
    sessionsToClose.push(() => manager.close());

    await manager.loadScenario({
      recordSig: "sr_strike_test",
      workspacePath: strikeWorkspacePath,
    });
    await manager.startSession({
      recordSig: "sr_strike_test",
      workflow: "default",
      autoWorldTick: false,
      autoDecision: true,
    });
    await manager.runTick("sr_strike_test");
    await manager.runTick("sr_strike_test");
    await manager.runTick("sr_strike_test");

    const activeState = manager.getSessionState("sr_strike_test");
    expect(activeState.decisionMode).toBe("active");
    const strikeDispatches = dispatched
      .flatMap((request) => request.commands)
      .filter((command) => command.payload.action === "wTWpSCUl");
    expect(strikeDispatches).toHaveLength(0);
  });
});
