import pino from "pino";
import { describe, expect, it } from "vitest";

import type { DecisionContext } from "../../src/runtime/decision-strategy.js";
import {
  createDefaultFastExecutorRegistry,
  HybridAccelerationStrategy,
} from "../../src/runtime/strategies/hybrid-acceleration-strategy.js";
import type { LoadedScenario, RuntimeSnapshot } from "../../src/schemas/runtime.js";

describe("HybridAccelerationStrategy", () => {
  it("does not bypass runtime action executors with legacy full-target strike dispatch", async () => {
    const registry = createDefaultFastExecutorRegistry();
    expect(registry.all().map((executor) => executor.executorId)).not.toContain(
      "air-strike-legacy",
    );

    const result = await new HybridAccelerationStrategy(registry).execute(ctx());

    expect(result.reviewDecision.approvedCommands.map((command) => command.payload.action))
      .not.toContain("wTWpSCUl");
  });
});

function ctx(): DecisionContext {
  return {
    recordSig: "sr_hybrid_strategy_test",
    tickId: 1,
    scenario: scenario(),
    snapshot: snapshot(),
    blackboard: {} as DecisionContext["blackboard"],
    messageBus: {} as DecisionContext["messageBus"],
    agentPool: {} as DecisionContext["agentPool"],
    previousTicks: [],
    executionMemory: [],
    shouldContinue: () => true,
    logger: pino({ enabled: false }),
  };
}

function scenario(): LoadedScenario {
  return {
    recordSig: "sr_hybrid_strategy_test",
    workspacePath: "/tmp/runtime-agent-hybrid-strategy-test",
    runtime: {
      recordSig: "sr_hybrid_strategy_test",
      tickHz: 1,
      decisionArchitecture: "hybrid",
      adaptiveTick: {
        enabled: false,
        idleTickHz: 0.25,
        activeTickHz: 1,
        activateOnEventTypes: [],
        activateOnKeywords: [],
      },
      phases: [],
      agents: [],
      workflows: ["default"],
      slowDecision: {
        enabled: true,
        maxRuntimeMs: 120000,
        minIntervalMs: 60000,
        timeoutBackoffMs: 120000,
        todoEnabled: true,
        todoIntervalMs: 10000,
        todoMaxPerCycle: 3,
        llmAnalysisInterval: 5,
      },
      defaults: {
        proposalTimeoutMs: 300,
        reviewTimeoutMs: 150,
      },
    },
    rules: {
      agents: "",
      soul: "",
      tools: "",
      scenario: "",
      memory: "",
      user: "",
    },
    agents: [],
    workflows: [{ name: "default", sourcePath: "/tmp/default.md", body: "", agentRefs: [] }],
    plans: [
      {
        name: "red-air-strike-v1",
        sourcePath: "/tmp/plan.md",
        body: "",
        data: {
          planId: "red-air-strike-v1",
          goals: [
            {
              id: "maintain-flight-profile",
              platformSelector: { label: "SWE" },
              desired: { heading: 110, speed: 300, height: 3000 },
            },
            {
              id: "strike-detected-target",
              trigger: { targetTypes: ["bunker"] },
              policy: {
                strikeAssetLabels: ["UYK"],
                assignBeforeStrike: false,
                allowDirectStrikeWithoutHandle: true,
                launchWpk: "route0",
              },
            },
          ],
        },
      },
    ],
  };
}

function snapshot(): RuntimeSnapshot {
  return {
    recordSig: "sr_hybrid_strategy_test",
    sessionId: "session_hybrid_strategy_test",
    schemaVersion: "v1",
    snapshotRef: "snap_hybrid_strategy_test",
    tickTime: 1,
    simTime: 1,
    stepFreq: 1,
    platforms: [
      {
        agentId: "red-aircraft-01",
        id: "red-aircraft-01",
        label: "SWE",
        iffcode: "red",
        heading: 110,
        speed: 300,
        hgt: 3000,
      },
      {
        agentId: "red-missile-01",
        id: "red-missile-01",
        label: "UYK",
        iffcode: "red",
        parentAgentId: "red-aircraft-01",
        status: "loaded",
      },
      {
        agentId: "red-missile-02",
        id: "red-missile-02",
        label: "UYK",
        iffcode: "red",
        parentAgentId: "red-aircraft-01",
        status: "loaded",
      },
    ],
    tracks: [],
    targets: [
      {
        targetId: "blue-bunker-01",
        sourceAgentId: "red-aircraft-01",
        targetName: "blue-bunker-01",
        targetType: "bunker",
        location: { lon: 120.2, lat: 23.5, hgt: 0 },
      },
    ],
    formations: [],
    resourceState: [],
    recentEvents: [
      {
        eventId: "evt_target_1",
        eventType: "target_detected",
        targetId: "blue-bunker-01",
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
