import { describe, expect, it } from "vitest";

import type { AgentSpec } from "../../src/schemas/agent-spec.js";
import type {
  ControlPlaneCommand,
  LoadedScenario,
  Proposal,
  RuntimeSnapshot,
} from "../../src/schemas/runtime.js";
import { normalizeReview } from "../../src/llm/normalizer.js";
import { summarizeCommand } from "../../src/llm/summaries.js";

describe("LLM review normalization", () => {
  it("keeps nested NewHeading waypoint params in command summaries", () => {
    const summary = summarizeCommand(newHeadingCommand());

    expect(summary).toMatchObject({
      payload: {
        agent_id: "uav-001",
        action: "NewHeading",
        params: {
          targetId: "fire-source-001",
          params: [{ lon: 119.992, lat: 30.789, hgt: 200 }],
        },
      },
    });
  });

  it("aligns simplified forest-fire approved commands back to proposal commands", () => {
    const proposalCommand = newHeadingCommand();
    const proposal: Proposal = {
      proposalId: "proposal-newheading",
      agentId: "forest-fire-incident-commander",
      tickId: 12,
      type: "command",
      confidence: 0.9,
      rationale: "dispatch UAV observation",
      actions: [],
      commands: [proposalCommand],
      artifacts: [],
      consumes: [],
    };

    const review = normalizeReview({
      approvedCommands: [
        {
          name: "world.entity.command.action",
          payload: {
            agent_id: "uav-001",
            action: "NewHeading",
            params: {
              targetId: "fire-source-001",
            },
          },
        },
      ],
      rejectedActions: [],
      notes: ["批准 UAV 指点观测"],
    }, {
      kind: "review",
      agent: agent(),
      scenario: forestFireScenario(),
      snapshot: snapshot(),
      tickId: 12,
      proposals: [proposal],
    });

    expect(review.approvedCommands).toHaveLength(1);
    expect(review.approvedCommands[0].payload).toMatchObject({
      agent_id: "uav-001",
      action: "NewHeading",
      params: {
        targetId: "fire-source-001",
        params: [{ lon: 119.992, lat: 30.789, hgt: 200 }],
      },
    });
  });
});

function newHeadingCommand(): ControlPlaneCommand {
  return {
    commandId: "cmd-newheading",
    actor: {
      actorId: "uav-001",
      actorType: "agent",
      roles: ["runtime-agent"],
      scopes: ["world.write"],
      sourceAdapter: "runtime-agent",
    },
    name: "world.entity.command.action",
    version: "v1",
    execution: {
      dryRun: false,
      priority: "normal",
      idempotencyKey: "cmd-newheading",
    },
    payload: {
      agent_id: "uav-001",
      action: "NewHeading",
      params: {
        targetId: "fire-source-001",
        params: [{ lon: 119.992, lat: 30.789, hgt: 200 }],
      },
    },
  };
}

function agent(): AgentSpec {
  return {
    agentId: "forest-fire-safety-reviewer",
    kind: "reviewer",
    role: "safety_reviewer",
    tickHz: 1,
    priority: 100,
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
    prompt: "review forest-fire commands",
    sourcePath: "/tmp/reviewer.md",
  };
}

function forestFireScenario(): LoadedScenario {
  return {
    recordSig: "sr_forest_fire_example",
    workspacePath: "/tmp/workspace-forest-fire",
    runtime: {},
    rules: {},
    agents: [],
    workflows: [],
    plans: [
      {
        name: "forest-fire-suppression",
        sourcePath: "/tmp/plan.md",
        body: "forest fire plan",
        data: {
          domainRuntime: {
            profile: "forest-fire",
          },
        },
      },
    ],
  } as unknown as LoadedScenario;
}

function snapshot(): RuntimeSnapshot {
  return {
    recordSig: "sr_forest_fire_example",
    sessionId: "session-001",
    schemaVersion: "v1",
    tickTime: 0,
    simTime: 0,
    stepFreq: 1,
    platforms: [],
    targets: [],
    tracks: [],
    formations: [],
    resourceState: [],
    recentEvents: [],
    commandAcks: [],
    health: { gaeactor: "ready" },
  } as RuntimeSnapshot;
}
