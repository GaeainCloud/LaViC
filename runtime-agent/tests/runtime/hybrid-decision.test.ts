import { describe, expect, it } from "vitest";

import { buildHybridFastDecision } from "../../src/runtime/hybrid-decision.js";
import type { LoadedScenario, RuntimeSnapshot } from "../../src/schemas/runtime.js";

function scenario(): LoadedScenario {
  return {
    recordSig: "sr_hybrid_test",
    workspacePath: "/tmp/runtime-agent-hybrid-test",
    runtime: {
      recordSig: "sr_hybrid_test",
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
        enabled: false,
        maxRuntimeMs: 5000,
        minIntervalMs: 15000,
        timeoutBackoffMs: 30000,
        todoEnabled: false,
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
    agents: [
      {
        agentId: "fast-strike-executor",
        kind: "custom",
        role: "runtime_fast_executor",
        tickHz: 1,
        priority: 50,
        capabilities: [],
        inputs: [],
        outputs: [],
        reviewChain: [],
        policyPacks: [],
        dispatchableActions: [],
        allowedCommands: [],
        requiredScopes: [],
        blackboardView: { include: [], exclude: [] },
        soul: "",
        user: "",
        tools: "",
        memory: "",
        prompt: "fast executor",
        sourcePath: "/tmp/fast.md",
      },
    ],
    workflows: [
      {
        name: "default",
        sourcePath: "/tmp/default.md",
        body: "default",
        agentRefs: [],
      },
    ],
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

function snapshot(input?: {
  targets?: Array<Record<string, unknown>>;
  missiles?: Array<Record<string, unknown>>;
}): RuntimeSnapshot {
  return {
    recordSig: "sr_hybrid_test",
    sessionId: "session_hybrid_test",
    schemaVersion: "v1",
    snapshotRef: "snap_hybrid_test",
    tickTime: Date.now() / 1000,
    simTime: 100,
    stepFreq: 1,
    platforms: [
      {
        agentId: "red-aircraft-01",
        id: "red-aircraft-01",
        label: "SWE",
        iffcode: "red",
        heading: 110,
        speed: 300,
        position: { lon: 120.1, lat: 23.4, hgt: 3000 },
      },
      ...(input?.missiles ?? []),
    ],
    tracks: [],
    targets: input?.targets ?? [],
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

describe("buildHybridFastDecision", () => {
  it("does not resend flight profile commands when the platform already matches", () => {
    const decision = buildHybridFastDecision({
      scenario: scenario(),
      snapshot: snapshot(),
      tickId: 401,
      previousTicks: [],
    });

    expect(
      decision.reviewDecision.approvedCommands.map((command) => command.payload.action),
    ).not.toEqual(expect.arrayContaining(["Heading", "Speed", "Height"]));
    expect(decision.reviewDecision.approvedCommands).toHaveLength(0);
  });

  it("retries a strike asset when accepted launch is not confirmed in world state", () => {
    const decision = buildHybridFastDecision({
      scenario: scenario(),
      snapshot: snapshot({
        missiles: [
          {
            agentId: "red-missile-01",
            id: "red-missile-01",
            label: "UYK",
            iffcode: "red",
            parentAgentId: "red-aircraft-01",
            position: { lon: 120.1, lat: 23.4, hgt: 3000 },
            status: "running",
          },
          {
            agentId: "red-missile-02",
            id: "red-missile-02",
            label: "UYK",
            iffcode: "red",
            parentAgentId: "red-aircraft-01",
            position: { lon: 120.1, lat: 23.4, hgt: 3000 },
            status: "loaded",
          },
        ],
        targets: [
          {
            targetId: "blue-bunker-02",
            sourceAgentId: "red-aircraft-01",
            targetName: "blue-bunker-02",
            targetType: "bunker",
            location: { lon: 120.2, lat: 23.5, hgt: 0 },
            distance: 10000,
          },
        ],
      }),
      tickId: 402,
      previousTicks: [],
      executionMemory: [
        {
          commandId: "cmd_old_strike",
          status: "accepted",
          action: "wTWpSCUl",
          agentId: "red-missile-01",
          targetId: "blue-bunker-01",
          params: { targetId: "blue-bunker-01" },
        },
      ],
    });

    expect(decision.reviewDecision.approvedCommands).toHaveLength(1);
    expect(decision.reviewDecision.approvedCommands[0]?.payload).toEqual(
      expect.objectContaining({
        agent_id: "red-missile-01",
        action: "wTWpSCUl",
      }),
    );
  });

  it("does not reuse a strike asset after accepted launch is confirmed", () => {
    const decision = buildHybridFastDecision({
      scenario: scenario(),
      snapshot: snapshot({
        missiles: [
          {
            agentId: "red-missile-01",
            id: "red-missile-01",
            label: "UYK",
            iffcode: "red",
            position: { lon: 120.15, lat: 23.45, hgt: 2800 },
            status: "inflight",
          },
          {
            agentId: "red-missile-02",
            id: "red-missile-02",
            label: "UYK",
            iffcode: "red",
            parentAgentId: "red-aircraft-01",
            position: { lon: 120.1, lat: 23.4, hgt: 3000 },
            status: "loaded",
          },
        ],
        targets: [
          {
            targetId: "blue-bunker-02",
            sourceAgentId: "red-aircraft-01",
            targetName: "blue-bunker-02",
            targetType: "bunker",
            location: { lon: 120.2, lat: 23.5, hgt: 0 },
            distance: 10000,
          },
        ],
      }),
      tickId: 402,
      previousTicks: [],
      executionMemory: [
        {
          commandId: "cmd_old_strike",
          status: "accepted",
          action: "wTWpSCUl",
          agentId: "red-missile-01",
          targetId: "blue-bunker-01",
          params: { targetId: "blue-bunker-01" },
        },
      ],
    });

    expect(decision.reviewDecision.approvedCommands).toHaveLength(1);
    expect(decision.reviewDecision.approvedCommands[0]?.payload).toEqual(
      expect.objectContaining({
        agent_id: "red-missile-02",
        action: "wTWpSCUl",
      }),
    );
  });

  it("strikes multiple unhandled detected targets with distinct strike assets", () => {
    const decision = buildHybridFastDecision({
      scenario: scenario(),
      snapshot: snapshot({
        missiles: [
          {
            agentId: "red-missile-01",
            id: "red-missile-01",
            label: "UYK",
            iffcode: "red",
            parentAgentId: "red-aircraft-01",
            position: { lon: 120.1, lat: 23.4, hgt: 3000 },
            status: "loaded",
          },
          {
            agentId: "red-missile-02",
            id: "red-missile-02",
            label: "UYK",
            iffcode: "red",
            parentAgentId: "red-aircraft-01",
            position: { lon: 120.1, lat: 23.4, hgt: 3000 },
            status: "loaded",
          },
        ],
        targets: [
          {
            targetId: "blue-bunker-01",
            sourceAgentId: "red-aircraft-01",
            targetName: "blue-bunker-01",
            targetType: "bunker",
            location: { lon: 120.2, lat: 23.5, hgt: 0 },
            distance: 10000,
          },
          {
            targetId: "blue-bunker-02",
            sourceAgentId: "red-aircraft-01",
            targetName: "blue-bunker-02",
            targetType: "bunker",
            location: { lon: 120.3, lat: 23.6, hgt: 0 },
            distance: 12000,
          },
        ],
      }),
      tickId: 403,
      previousTicks: [],
    });

    expect(decision.reviewDecision.approvedCommands.map((command) => command.payload)).toEqual([
      expect.objectContaining({
        agent_id: "red-missile-01",
        action: "wTWpSCUl",
        params: expect.objectContaining({ targetId: "blue-bunker-01" }),
      }),
      expect.objectContaining({
        agent_id: "red-missile-02",
        action: "wTWpSCUl",
        params: expect.objectContaining({ targetId: "blue-bunker-02" }),
      }),
    ]);
  });

  it("falls back to hostile platforms when no target events are cached", () => {
    const decision = buildHybridFastDecision({
      scenario: scenario(),
      snapshot: snapshot({
        missiles: [
          {
            agentId: "red-missile-01",
            id: "red-missile-01",
            label: "UYK",
            iffcode: "red",
            parentAgentId: "red-aircraft-01",
            position: { lon: 120.1, lat: 23.4, hgt: 3000 },
            status: "loaded",
          },
          {
            agentId: "blue-platform-01",
            id: "blue-platform-01",
            label: "UCF",
            iffcode: "blue",
            position: { lon: 120.2, lat: 23.5, hgt: 0 },
            status: "running",
          },
        ],
        targets: [],
      }),
      tickId: 405,
      previousTicks: [],
    });

    expect(decision.reviewDecision.approvedCommands).toHaveLength(1);
    expect(decision.reviewDecision.approvedCommands[0]?.payload).toEqual(
      expect.objectContaining({
        agent_id: "red-missile-01",
        action: "wTWpSCUl",
        params: expect.objectContaining({
          targetId: "blue-platform-01",
          Location: { lon: 120.2, lat: 23.5, hgt: 0 },
        }),
      }),
    );
  });

  it("does not let an already struck nearest target block another unhandled target", () => {
    const decision = buildHybridFastDecision({
      scenario: scenario(),
      snapshot: snapshot({
        missiles: [
          {
            agentId: "red-missile-02",
            id: "red-missile-02",
            label: "UYK",
            iffcode: "red",
            parentAgentId: "red-aircraft-01",
            position: { lon: 120.1, lat: 23.4, hgt: 3000 },
            status: "loaded",
          },
        ],
        targets: [
          {
            targetId: "blue-bunker-01",
            sourceAgentId: "red-aircraft-01",
            targetName: "blue-bunker-01",
            targetType: "bunker",
            location: { lon: 120.2, lat: 23.5, hgt: 0 },
            distance: 10000,
          },
          {
            targetId: "blue-bunker-02",
            sourceAgentId: "red-aircraft-01",
            targetName: "blue-bunker-02",
            targetType: "bunker",
            location: { lon: 120.3, lat: 23.6, hgt: 0 },
            distance: 12000,
          },
        ],
      }),
      tickId: 404,
      previousTicks: [],
      executionMemory: [
        {
          commandId: "cmd_struck_bunker_01",
          status: "accepted",
          action: "wTWpSCUl",
          agentId: "red-missile-01",
          targetId: "blue-bunker-01",
          params: { targetId: "blue-bunker-01" },
        },
      ],
    });

    expect(decision.reviewDecision.approvedCommands).toHaveLength(1);
    expect(decision.reviewDecision.approvedCommands[0]?.payload).toEqual(
      expect.objectContaining({
        agent_id: "red-missile-02",
        action: "wTWpSCUl",
        params: expect.objectContaining({ targetId: "blue-bunker-02" }),
      }),
    );
    expect(decision.proposals[0]?.artifacts.map((artifact) => artifact.targetId)).toEqual([
      "blue-bunker-02",
    ]);
  });
});
