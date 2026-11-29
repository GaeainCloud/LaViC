import path from "node:path";
import { tmpdir } from "node:os";
import { readFileSync } from "node:fs";

import pino from "pino";
import { afterEach, describe, expect, it } from "vitest";

import { AgentExecutor } from "../../src/agents/executor.js";
import { RuntimeAuditLogger } from "../../src/audit/runtime-audit.js";
import {
  TimelineDemoControlPlane,
  createForestFireDemoFrames,
} from "../../src/control-plane/timeline-demo.js";
import { MockLlmProvider } from "../../src/llm/provider.js";
import { RuntimeManager } from "../../src/runtime/runtime-manager.js";
import type { RuntimeAgentConfig } from "../../src/schemas/runtime.js";

describe("forest-fire timeline demo", () => {
  const closers: Array<() => Promise<void>> = [];
  const forestFireWorkspacePath = path.join(
    process.cwd(),
    "examples",
    "workspace-forest-fire",
  );

  afterEach(async () => {
    await Promise.allSettled(closers.map((close) => close()));
    closers.length = 0;
  });

  it("defines 2000 meter visual sensing domains for firefighting aircraft", () => {
    const scenario = JSON.parse(
      readFileSync(
        path.join(
          forestFireWorkspacePath,
          "lavic-scenario",
          "forest-fire-lavic-scenario.json",
        ),
        "utf8",
      ),
    ) as Array<{
      agents?: Array<Record<string, unknown>>;
      agentInstances?: Array<Record<string, unknown>>;
    }>;
    const agents = scenario[0]?.agents ?? [];
    const agentInstances = scenario[0]?.agentInstances ?? [];
    const agentsByKey = new Map(
      agents.map((agent) => [String(agent.agentKey ?? ""), agent]),
    );
    const aircraft = agents.filter((agent) =>
      /^airtanker-\d+$/.test(String(agent.entitySignature ?? "")),
    );
    const aircraftInstances = agentInstances.filter((agent) =>
      /^airtanker-\d+$/.test(String(agent.agentId ?? "")),
    );
    const uavInstances = agentInstances.filter((agent) =>
      /^uav-observer-\d+$/.test(String(agent.agentId ?? "")),
    );

    expect(aircraft).toHaveLength(5);
    for (const agent of aircraft) {
      const domains = agent.fldmds as Array<Record<string, unknown>>;
      const visual = domains[0] as {
        fldmdName?: string;
        passive?: boolean;
        smds?: Array<Record<string, unknown>>;
      };
      const sensingMedia = visual.smds?.[0];

      expect(visual.fldmdName).toBe("肉眼感知");
      expect(visual.passive).toBe(true);
      expect(sensingMedia).toMatchObject({
        radius: 2000,
        emgwpty: 64,
        frqusage: 8,
        sensorCorePlugin: "sensorcluster_direct",
      });
    }
    expect(aircraftInstances).toHaveLength(5);
    for (const instance of aircraftInstances) {
      expect(instance).not.toHaveProperty("fldmds");
      const template = agentsByKey.get(String(instance.agentKey ?? ""));
      expect(template?.entitySignature).toBe(instance.agentId);
      const domains = template?.fldmds as Array<Record<string, unknown>>;
      const visual = domains[0] as {
        fldmdName?: string;
        passive?: boolean;
        smds?: Array<Record<string, unknown>>;
      };
      expect(visual.fldmdName).toBe("肉眼感知");
      expect(visual.smds?.[0]).toMatchObject({
        radius: 2000,
        emgwpty: 64,
        frqusage: 8,
        sensorCorePlugin: "sensorcluster_direct",
      });
    }
    expect(uavInstances).toHaveLength(3);
    for (const instance of uavInstances) {
      expect(instance).not.toHaveProperty("fldmds");
      const template = agentsByKey.get(String(instance.agentKey ?? ""));
      expect(template?.entitySignature).toBe(instance.agentId);
      const domains = template?.fldmds as Array<Record<string, unknown>>;
      expect(domains[0]?.fldmdName).toBe("探测");
      expect((domains[0]?.smds as Array<Record<string, unknown>> | undefined)?.[0]).toMatchObject({
        radius: 1200,
      });
    }
  });

  it("updates entity positions, emits fire detection, and records decision events", async () => {
    const recordSig = "sr_forest_fire_timeline_demo_test";
    const previousTaskGoalEnabled = process.env.RUNTIME_AGENT_TASKGOAL_ENABLED;
    process.env.RUNTIME_AGENT_TASKGOAL_ENABLED = "false";
    closers.push(async () => {
      if (previousTaskGoalEnabled === undefined) {
        delete process.env.RUNTIME_AGENT_TASKGOAL_ENABLED;
      } else {
        process.env.RUNTIME_AGENT_TASKGOAL_ENABLED = previousTaskGoalEnabled;
      }
    });
    const manager = new RuntimeManager({
      controlPlane: new TimelineDemoControlPlane({ recordSig }),
      audit: new RuntimeAuditLogger(
        path.join(tmpdir(), "runtime-agent-forest-fire-demo-test.audit"),
      ),
      logger: pino({ level: "silent" }),
      config: {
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
          auditFilePath: path.join(tmpdir(), "runtime-agent-forest-fire-demo.ndjson"),
        },
        workspaces: {
          root: path.join(process.cwd(), "examples"),
        },
      } satisfies RuntimeAgentConfig,
      agentExecutor: new AgentExecutor({ provider: new MockLlmProvider() }),
    });
    closers.push(() => manager.close());

    await manager.loadScenario({
      recordSig,
      workspacePath: forestFireWorkspacePath,
    });
    await manager.startSession({ recordSig, workflow: "default", mode: "decide" });
    await manager.runTick(recordSig);
    await manager.runTick(recordSig);

    const tick1 = manager.getTickDetail(recordSig, 1) as unknown as {
      snapshot: {
        platforms: Array<{ id: string; position?: { lon: number; lat: number; alt: number } }>;
      };
      reviewDecision: { approvedCommands: Array<{ name: string }> };
      dispatchResult: { results: Array<unknown> };
    };
    const tick2 = manager.getTickDetail(recordSig, 2) as unknown as {
      snapshot: {
        platforms: Array<{
          id: string;
          role?: string;
          status?: string;
          position?: { lon: number; lat: number; alt: number };
          fireBombsRemaining?: number;
          sensingInfoCount?: number;
          sensingDomains?: Array<Record<string, unknown>>;
        }>;
        targets: Array<{
          id: string;
          targetId: string;
          requiredBombs?: number;
          remainingBombs?: number;
          dropRadiusMeters?: number;
        }>;
      };
      proposals: Array<{ agentId: string }>;
      reviewDecision: {
        approvedCommands: Array<{
          name: string;
          payload: {
            agent_id?: string;
            action?: string;
            params?: Record<string, unknown>;
          };
        }>;
      };
      dispatchResult: { results: Array<{ status: string }> };
      oodaTrace: {
        diagnostics: Array<{ code: string; severity: string; details?: Record<string, unknown> }>;
        agents: Array<{ agentId: string; kind: string; role: string; promptSlice?: Record<string, unknown> | null }>;
        ooda: {
          observe: { fireDetectionCount: number };
          orient: { proposalCount: number; artifactCountsByType: Record<string, number> };
          decide: { approvedCommandCount: number };
          act: { commandCount: number };
        };
      };
    };
    const tick3 = manager.getTickDetail(recordSig, 3) as unknown as {
      snapshot: {
        targets: Array<{
          id: string;
          status?: string;
          appliedBombs?: number;
          remainingBombs?: number;
        }>;
        commandAcks: Array<{
          status?: string;
          action?: string;
          agentId?: string;
          targetId?: string;
        }>;
      };
      dispatchResult: { results: Array<{ status: string }> };
    };
    const events = manager.getSessionEvents(recordSig, 20).events;

    expect(
      tick1.snapshot.platforms.find((platform) => platform.id === "uav-01")?.position,
    ).toMatchObject({
      lon: 119.9,
      lat: 30.5,
      alt: 1200,
    });
    expect(
      tick2.snapshot.platforms.find((platform) => platform.id === "uav-01")?.position,
    ).toMatchObject({
      lon: 119.95,
      lat: 30.53,
      alt: 1100,
    });
    expect(tick1.dispatchResult.results).toHaveLength(1);
    expect(tick1.reviewDecision.approvedCommands[0]?.name).toBe(
      "environment.query.overview",
    );
    expect(tick2.proposals.map((proposal) => proposal.agentId)).toEqual([
      "uav-fire-scene-observer",
      "air-resource-coordinator",
      "forest-fire-incident-commander",
    ]);
    expect(tick2.oodaTrace.ooda.observe.fireDetectionCount).toBe(2);
    expect(tick2.oodaTrace.ooda.orient.proposalCount).toBe(3);
    expect(tick2.oodaTrace.ooda.orient.artifactCountsByType).toMatchObject({
      fire_detection: 2,
      uav_observation_task: 2,
      resource_assignment: 4,
      dispatch_order: 2,
    });
    expect(tick2.oodaTrace.ooda.decide.approvedCommandCount).toBe(2);
    expect(tick2.oodaTrace.ooda.act.commandCount).toBe(2);
    expect(tick2.oodaTrace.diagnostics).toEqual(
      expect.arrayContaining([
        expect.objectContaining({
          code: "observe_fire_detection_batch_same_reporter_tick",
          severity: "info",
          details: expect.objectContaining({
            reporter: "uav-01",
            count: 2,
          }),
        }),
      ]),
    );
    expect(tick2.oodaTrace.agents).toEqual(
      expect.arrayContaining([
        expect.objectContaining({
          agentId: "uav-fire-scene-observer",
          kind: "state",
          role: "fire_source_observer",
          promptSlice: expect.objectContaining({
            focus: "detect_fire_sources",
          }),
        }),
        expect.objectContaining({
          agentId: "air-resource-coordinator",
          kind: "coordinator",
          role: "resource_coordinator",
        }),
      ]),
    );
    expect(
      tick2.snapshot.platforms.find((platform) => platform.id === "forest-airport-001"),
    ).toMatchObject({
      role: "airport",
      status: "operational",
      position: {
        lon: 119.82,
        lat: 30.46,
        alt: 0,
      },
    });
    const firefightingAircraft = tick2.snapshot.platforms.filter(
      (platform) => platform.role === "firefighting_aircraft",
    );
    expect(firefightingAircraft).toHaveLength(5);
    expect(firefightingAircraft.map((platform) => platform.fireBombsRemaining)).toEqual([
      1,
      1,
      1,
      1,
      1,
    ]);
    expect(firefightingAircraft.map((platform) => platform.sensingInfoCount)).toEqual([
      1,
      1,
      1,
      1,
      1,
    ]);
    expect(firefightingAircraft[0]?.sensingDomains?.[0]).toMatchObject({
      type: "visual",
      label: "肉眼感知",
      rangeMeters: 2000,
      emwType: "visible_light",
      emgwpty: 64,
      usage: "detection",
      frqusage: 8,
      sensorCorePlugin: "sensorcluster_direct",
    });
    const fireBombs = tick2.snapshot.platforms.filter(
      (platform) => platform.role === "fire_suppression_bomb",
    );
    expect(fireBombs).toHaveLength(5);
    expect(fireBombs.map((platform) => platform.status)).toEqual([
      "mounted_ready",
      "mounted_ready",
      "mounted_ready",
      "mounted_ready",
      "mounted_ready",
    ]);
    expect(tick2.snapshot.targets.map((target) => target.targetId)).toEqual([
      "fire-source-001",
      "fire-source-002",
    ]);
    expect(tick2.snapshot.targets.map((target) => target.requiredBombs)).toEqual([2, 2]);
    expect(tick2.snapshot.targets.map((target) => target.dropRadiusMeters)).toEqual([100, 100]);
    expect(
      tick2.reviewDecision.approvedCommands.some(
        (command) => command.payload.action === "EXECUTE_FIRE_SUPPRESSION",
      ),
    ).toBe(false);
    expect(tick2.reviewDecision.approvedCommands).toEqual([
      expect.objectContaining({
        payload: expect.objectContaining({
          action: "NewHeading",
          agent_id: "uav-01",
          targetId: "fire-source-001",
        }),
      }),
      expect.objectContaining({
        payload: expect.objectContaining({
          action: "NewHeading",
          agent_id: "uav-01",
          targetId: "fire-source-002",
        }),
      }),
    ]);
    expect(tick2.dispatchResult.results).toEqual([
      expect.objectContaining({ status: "APPLIED" }),
      expect.objectContaining({ status: "APPLIED" }),
    ]);
    expect(tick3.snapshot.targets.map((target) => target.status)).toEqual([
      "burning",
      "burning",
    ]);
    expect(tick3.snapshot.targets.map((target) => target.appliedBombs)).toEqual([0, 0]);
    expect(tick3.snapshot.targets.map((target) => target.remainingBombs)).toEqual([2, 2]);
    expect(events.map((event) => event.type)).toEqual(
      expect.arrayContaining([
        "entity_position_update",
        "fire_source_detected",
        "decision_proposed",
        "decision_reviewed",
        "decision_dispatched",
      ]),
    );
  });

  it("rejects suppression drops outside the 100 meter fire-source radius", async () => {
    const recordSig = "sr_forest_fire_radius_test";
    const controlPlane = new TimelineDemoControlPlane({
      recordSig,
      frames: createForestFireDemoFrames(recordSig),
    });

    await controlPlane.getSnapshot();
    await controlPlane.getSnapshot();
    await controlPlane.getSnapshot();

    const response = await controlPlane.dispatchBatch({
      recordSig,
      sessionId: "timeline_demo_session",
      tickId: 2,
      planId: "radius_rejection",
      commands: [
        {
          commandId: "cmd_radius_reject",
          actor: {
            actorId: "forest-fire-incident-commander",
            actorType: "agent",
            roles: ["incident_commander"],
            scopes: ["world.write"],
            sourceAdapter: "runtime-agent",
          },
          name: "world.entity.command.action",
          version: "v1",
          execution: {
            dryRun: false,
            idempotencyKey: "radius-rejection",
            priority: "high",
          },
          payload: {
            agent_id: "fire-bomb-01",
            action: "releaseFireSuppressionBomb",
            params: {
              TargetFireSourceId: "fire-source-001",
              Location: {
                lon: 119.97,
                lat: 30.56,
                alt: 0,
              },
              dropRadiusMeters: 100,
            },
          },
        },
      ],
    });

    expect(response.results[0]?.status).toBe("REJECTED");
    expect(response.results[0]?.errors).toEqual(
      expect.arrayContaining([
        expect.objectContaining({
          message: "dropLocation outside allowed fire-source radius",
          targetId: "fire-source-001",
          maxMeters: 100,
        }),
      ]),
    );
  });

  it("accepts fire suppression bomb releases from mounted bomb entities near the fire source", async () => {
    const recordSig = "sr_forest_fire_release_test";
    const controlPlane = new TimelineDemoControlPlane({
      recordSig,
      frames: createForestFireDemoFrames(recordSig),
    });

    await controlPlane.getSnapshot();
    await controlPlane.getSnapshot();
    await controlPlane.getSnapshot();

    const response = await controlPlane.dispatchBatch({
      recordSig,
      sessionId: "timeline_demo_session",
      tickId: 3,
      planId: "release_accept",
      commands: [
        {
          commandId: "cmd_release_accept",
          actor: {
            actorId: "runtime-action:fire-bomb-01:release",
            actorType: "agent",
            roles: ["runtime_action_executor"],
            scopes: ["world.write"],
            sourceAdapter: "runtime-agent",
          },
          name: "world.entity.command.action",
          version: "v1",
          execution: {
            dryRun: false,
            idempotencyKey: "release-accept",
            priority: "high",
          },
          payload: {
            agent_id: "fire-bomb-01",
            action: "releaseFireSuppressionBomb",
            params: {
              TargetFireSourceId: "fire-source-001",
              TargetLoc_lon: 119.95,
              TargetLoc_lat: 30.53,
              TargetLoc_hgt: 0,
              LaunchWpk: "bomb_route_01",
            },
          },
        },
      ],
    });

    expect(response.results[0]?.status).toBe("APPLIED");
    const snapshot = await controlPlane.getSnapshot();
    expect(snapshot.commandAcks).toEqual(
      expect.arrayContaining([
        expect.objectContaining({
          commandId: "cmd_release_accept",
          action: "releaseFireSuppressionBomb",
          agentId: "fire-bomb-01",
          targetId: "fire-source-001",
          status: "APPLIED",
        }),
      ]),
    );
    expect(
      snapshot.targets.find((target) => target.targetId === "fire-source-001"),
    ).toMatchObject({
      status: "burning",
      appliedBombs: 1,
      remainingBombs: 1,
    });
  });

  it("rejects legacy suppression pseudo commands", async () => {
    const recordSig = "sr_forest_fire_legacy_action_test";
    const controlPlane = new TimelineDemoControlPlane({
      recordSig,
      frames: createForestFireDemoFrames(recordSig),
    });

    await controlPlane.getSnapshot();
    await controlPlane.getSnapshot();

    const response = await controlPlane.dispatchBatch({
      recordSig,
      sessionId: "timeline_demo_session",
      tickId: 2,
      planId: "payload_rejection",
      commands: [
        {
          commandId: "cmd_payload_reject",
          actor: {
            actorId: "forest-fire-incident-commander",
            actorType: "agent",
            roles: ["incident_commander"],
            scopes: ["world.write"],
            sourceAdapter: "runtime-agent",
          },
          name: "world.entity.command.action",
          version: "v1",
          execution: {
            dryRun: false,
            idempotencyKey: "payload-rejection",
            priority: "high",
          },
          payload: {
            agent_id: "airtanker-01",
            action: "EXECUTE_FIRE_SUPPRESSION",
            params: {
              targetId: "fire-source-001",
              dropLocation: {
                lon: 119.95,
                lat: 30.53,
                alt: 0,
              },
              dropRadiusMeters: 100,
            },
          },
        },
      ],
    });

    expect(response.results[0]?.status).toBe("REJECTED");
    expect(response.results[0]?.errors).toEqual(
      expect.arrayContaining([
        expect.objectContaining({
          message: "unsupported legacy fire suppression action",
        }),
      ]),
    );
  });
});
