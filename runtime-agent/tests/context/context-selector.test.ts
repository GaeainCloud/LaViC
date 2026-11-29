import { describe, expect, it } from "vitest";

import { selectRuntimeContext } from "../../src/context/context-selector.js";
import { reduceRuntimeSnapshot } from "../../src/context/snapshot-reducer.js";
import type { AgentSpec } from "../../src/schemas/agent-spec.js";
import type { LoadedScenario, RuntimeSnapshot } from "../../src/schemas/runtime.js";

describe("ContextSelector", () => {
  it("keeps failed and rejected command acks while trimming ordinary acks", () => {
    const state = reduceRuntimeSnapshot({
      snapshot: {
        ...snapshot(),
        commandAcks: [
          { commandId: "ok-1", status: "accepted" },
          { commandId: "ok-2", status: "accepted" },
          { commandId: "failed-1", status: "failed" },
          { commandId: "rejected-1", status: "rejected" },
          { commandId: "ok-3", status: "accepted" },
        ],
      },
      policy: {
        enabled: true,
        maxCommandAcks: 2,
        includeFailedAcksAlways: true,
      },
    });

    expect(state.commandAcks.map((ack) => ack.commandId)).toEqual([
      "failed-1",
      "rejected-1",
    ]);
  });

  it("passes active plan hash and selected goals without plan body", () => {
    const selected = selectRuntimeContext({
      scenario: scenario(),
      agent: agent(),
      stage: "proposal",
      snapshot: snapshot(),
      tickId: 1,
      previousTicks: [],
      upstreamProposals: [],
      policy: {
        enabled: true,
        activePlanMode: "hash-and-goals",
      },
    });
    const activePlanJson = JSON.stringify(selected.activePlan);

    expect(activePlanJson).toContain("contentHash");
    expect(activePlanJson).toContain("selectedGoals");
    expect(activePlanJson).not.toContain("DO NOT SEND THIS PLAN BODY");
  });
});

function agent(): AgentSpec {
  return {
    agentId: "agent-1",
    kind: "dispatcher",
    role: "dispatcher",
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
    prompt: "# Agent\ncontract",
    sourcePath: "/tmp/agent.md",
  };
}

function scenario(): LoadedScenario {
  return {
    recordSig: "sr_context_test",
    workspacePath: "/tmp/workspace",
    runtime: {
      recordSig: "sr_context_test",
      tickHz: 1,
      phases: [],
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
      scenario: "",
      memory: "",
      user: "",
    },
    agents: [agent()],
    workflows: [{ name: "default", sourcePath: "builtin", body: "default", agentRefs: [] }],
    plans: [
      {
        name: "plan.md",
        sourcePath: "/tmp/plan.md",
        body: "DO NOT SEND THIS PLAN BODY",
        data: {
          planId: "plan-1",
          goals: [{ id: "goal-1", type: "observe", title: "Observe" }],
        },
      },
    ],
  };
}

function snapshot(): RuntimeSnapshot {
  return {
    recordSig: "sr_context_test",
    schemaVersion: "v1",
    tickTime: 1,
    simTime: 1,
    stepFreq: 1,
    platforms: [{ agentId: "agent-1" }],
    tracks: [],
    targets: [],
    formations: [],
    resourceState: [],
    recentEvents: [],
    commandAcks: [],
    health: { gaeactor: "ready" },
  };
}
