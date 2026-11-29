import { describe, expect, it } from "vitest";

import { validateProposalAgainstSnapshot } from "../../src/llm/validator.js";
import type { ProposalTask } from "../../src/llm/provider.js";
import type { Proposal } from "../../src/schemas/runtime.js";

function forestFireTask(proposal: Proposal): ProposalTask {
  return {
    kind: "proposal",
    agent: {
      agentId: "forest-fire-incident-commander",
      kind: "dispatcher",
      role: "incident_commander",
      tickHz: 1,
      priority: 95,
      capabilities: ["command.fire_response"],
      inputs: ["proposal.uav_observation_task"],
      outputs: ["proposal.dispatch_order"],
      reviewChain: [],
      policyPacks: [],
      dispatchableActions: [],
      allowedCommands: ["world.entity.command.action"],
      requiredScopes: ["world.write"],
      blackboardView: {
        include: [],
        exclude: [],
      },
      soul: "",
      user: "",
      tools: "",
      memory: "",
      prompt: "",
      sourcePath: "/tmp/forest-fire-incident-commander.md",
    },
    scenario: {
      recordSig: "sr_forest_fire_validator",
      workspacePath: "/tmp/workspace-forest-fire",
      runtime: {
        recordSig: "sr_forest_fire_validator",
        tickHz: 1,
        phases: ["observe"],
        agents: ["forest-fire-incident-commander"],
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
              llm: {
                entityValidatedArtifacts: [
                  "fire_detection",
                  "uav_observation_task",
                  "dispatch_order",
                ],
              },
            },
          },
        },
      ],
    },
    snapshot: {
      recordSig: "sr_forest_fire_validator",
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
          status: "ready",
        },
        {
          agentId: "airtanker-01",
          id: "airtanker-01",
          agentInstId: "airtanker-01",
          agentName: "运-5灭火飞机 01",
          status: "ready",
        },
      ],
      tracks: [],
      targets: [
        {
          targetId: "fire-source-001",
          type: "fire_source",
          targetName: "火源 001",
          location: { lon: 119.992, lat: 30.789, hgt: 200 },
        },
      ],
      formations: [],
      resourceState: [],
      recentEvents: [
        {
          type: "target_detected",
          sourceAgentId: "uav-01",
          targetId: "fire-source-001",
          location: { lon: 119.992, lat: 30.789, hgt: 200 },
        },
      ],
      commandAcks: [],
      health: {
        gaeactor: "ready",
      },
    },
    tickId: 1,
    previousTicks: [],
    upstreamProposals: [proposal],
  };
}

describe("LLM domain artifact validation", () => {
  it("keeps forest-fire UAV observation artifacts bound to a known UAV", () => {
    const proposal: Proposal = {
      proposalId: "proposal_uav_observation",
      agentId: "forest-fire-incident-commander",
      tickId: 1,
      type: "command",
      confidence: 0.9,
      rationale: "dispatch UAV observation",
      actions: [],
      commands: [],
      artifacts: [
        {
          type: "uav_observation_task",
          fireSourceId: "fire-source-001",
          observedBy: "uav-01",
          action: "NewHeading",
        },
        {
          type: "dispatch_order",
          fireSourceId: "fire-source-001",
          observedBy: "uav-01",
          commands: [
            {
              name: "world.entity.command.action",
              payload: {
                agent_id: "uav-01",
                action: "NewHeading",
                params: {
                  targetId: "fire-source-001",
                },
              },
            },
          ],
        },
      ],
      consumes: ["snapshot"],
    };

    const validated = validateProposalAgainstSnapshot(proposal, forestFireTask(proposal));

    expect(validated.artifacts.map((artifact) => artifact.type)).toEqual([
      "uav_observation_task",
      "dispatch_order",
    ]);
  });

  it("strips forest-fire UAV observation artifacts bound to an unknown UAV", () => {
    const proposal: Proposal = {
      proposalId: "proposal_bad_uav_observation",
      agentId: "forest-fire-incident-commander",
      tickId: 1,
      type: "command",
      confidence: 0.9,
      rationale: "dispatch UAV observation",
      actions: [],
      commands: [],
      artifacts: [
        {
          type: "uav_observation_task",
          fireSourceId: "fire-source-001",
          observedBy: "missing-uav",
          action: "NewHeading",
        },
      ],
      consumes: ["snapshot"],
    };

    const validated = validateProposalAgainstSnapshot(proposal, forestFireTask(proposal));

    expect(validated.artifacts).toEqual([]);
    expect(validated.rationale).toContain("Validated:");
  });
});
