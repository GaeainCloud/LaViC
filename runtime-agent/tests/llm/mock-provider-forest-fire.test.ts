import { describe, expect, it } from "vitest";

import { buildMockProposal, type ProposalTask } from "../../src/llm/provider.js";
import type { AgentSpec } from "../../src/schemas/agent-spec.js";
import type { LoadedScenario, RuntimeSnapshot } from "../../src/schemas/runtime.js";

function agent(input: Partial<AgentSpec> & Pick<AgentSpec, "agentId" | "role">): AgentSpec {
  return {
    kind: "custom",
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
    blackboardView: {
      include: [],
      exclude: [],
    },
    soul: "",
    user: "",
    tools: "",
    memory: "",
    prompt: input.role,
    sourcePath: `/tmp/${input.agentId}.md`,
    ...input,
  };
}

function scenario(): LoadedScenario {
  return {
    recordSig: "sr_mock_forest_fire",
    workspacePath: "/tmp/workspace-forest-fire",
    runtime: {
      recordSig: "sr_mock_forest_fire",
      tickHz: 1,
      phases: ["observe", "decide"],
      agents: [],
      workflows: ["default"],
      defaults: {
        proposalTimeoutMs: 300,
        reviewTimeoutMs: 150,
      },
    },
    rules: {
      agents: "",
      soul: "",
      tools: "",
      scenario: "forest fire",
      memory: "",
      user: "",
    },
    agents: [],
    workflows: [],
    plans: [
      {
        name: "forest-fire-suppression.md",
        sourcePath: "/tmp/forest-fire-suppression.md",
        body: "",
        data: {
          domainRuntime: {
            profile: "forest-fire",
          },
        },
      },
    ],
  };
}

function snapshot(input?: { sustainedObservation?: boolean }): RuntimeSnapshot {
  return {
    recordSig: "sr_mock_forest_fire",
    sessionId: "session_1",
    schemaVersion: "v1",
    snapshotRef: "snap_1",
    tickTime: Date.now() / 1000,
    simTime: 10,
    stepFreq: 1,
    platforms: [
      {
        agentId: "uav-01",
        id: "uav-01",
        agentInstId: "uav-01",
        agentName: "巡查无人机 01",
        role: "uav",
        status: "ready",
      },
      {
        agentId: "airtanker-01",
        id: "airtanker-01",
        agentInstId: "airtanker-01",
        agentName: "运-5灭火飞机 01",
        role: "firefighting_aircraft",
        status: "ready",
        fireBombsRemaining: 1,
      },
      {
        agentId: "fire-bomb-01",
        id: "fire-bomb-01",
        agentInstId: "fire-bomb-01",
        agentName: "灭火弹 01",
        role: "fire_suppression_bomb",
        parentAgentId: "airtanker-01",
        runtimeActions: [
          {
            keyword: "releaseFireSuppressionBomb",
            actionKey: "fire-bomb-01:releaseFireSuppressionBomb",
          },
        ],
      },
    ],
    tracks: [],
    targets: [
      {
        targetId: "fire-source-001",
        id: "fire-source-001",
        type: "fire_source",
        targetType: "fire_source",
        targetName: "火源 001",
        location: { lon: 119.992, lat: 30.789, hgt: 200 },
        requiredBombs: 1,
      },
    ],
    formations: [],
    resourceState: [],
    recentEvents: [
      {
        eventId: "evt-fire-001",
        type: "target_detected",
        sourceAgentId: "uav-01",
        targetId: "fire-source-001",
        location: { lon: 119.992, lat: 30.789, hgt: 200 },
      },
    ],
    commandAcks: input?.sustainedObservation
      ? [
          {
            commandId: "cmd_uav_01_observe_fire_001",
            status: "accepted",
            action: "NewHeading",
            agentId: "uav-01",
            targetId: "fire-source-001",
          },
        ]
      : [],
    health: {
      gaeactor: "ready",
      envSocket: true,
      hubHttp: true,
    },
  };
}

function task(input: {
  agent: AgentSpec;
  snapshot: RuntimeSnapshot;
  upstreamProposals?: ProposalTask["upstreamProposals"];
}): ProposalTask {
  return {
    kind: "proposal",
    agent: input.agent,
    scenario: scenario(),
    snapshot: input.snapshot,
    tickId: 1,
    previousTicks: [],
    upstreamProposals: input.upstreamProposals ?? [],
  };
}

describe("forest-fire mock provider strategy", () => {
  it("turns first fire discovery into UAV sustained-observation work only", () => {
    const proposal = buildMockProposal(task({
      agent: agent({
        agentId: "forest-fire-scene-observer",
        role: "fire_source_observer",
      }),
      snapshot: snapshot(),
    }));

    expect(proposal.artifacts.map((artifact) => artifact.type)).toEqual([
      "fire_detection",
      "uav_observation_task",
    ]);
    expect(proposal.artifacts[0]).toMatchObject({
      fireSourceId: "fire-source-001",
      observedBy: "uav-01",
      confirmedForSuppression: false,
      observationStatus: "initial_detection_needs_sustained_observation",
    });
    expect(proposal.commands).toEqual([]);
  });

  it("plans suppression only after UAV heading ack and continued fire observation", () => {
    const observerProposal = buildMockProposal(task({
      agent: agent({
        agentId: "forest-fire-scene-observer",
        role: "fire_source_observer",
      }),
      snapshot: snapshot({ sustainedObservation: true }),
    }));
    const plannerProposal = buildMockProposal(task({
      agent: agent({
        agentId: "fire-suppression-planner",
        role: "air_attack_planner",
      }),
      snapshot: snapshot({ sustainedObservation: true }),
      upstreamProposals: [observerProposal],
    }));

    expect(observerProposal.artifacts).toContainEqual(
      expect.objectContaining({
        type: "fire_detection",
        confirmedForSuppression: true,
        observationStatus: "sustained_observation_established",
      }),
    );
    expect(plannerProposal.artifacts).toEqual([
      expect.objectContaining({
        type: "air_attack_plan",
        fireSourceId: "fire-source-001",
        aircraftId: "airtanker-01",
        payloadId: "fire-bomb-01",
      }),
    ]);
  });
});
