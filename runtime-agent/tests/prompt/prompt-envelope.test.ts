import { describe, expect, it } from "vitest";

import { buildPromptEnvelopeForTask } from "../../src/prompt/prompt-envelope-builder.js";
import type { AgentSpec } from "../../src/schemas/agent-spec.js";
import type { LoadedScenario, RuntimeSnapshot } from "../../src/schemas/runtime.js";

describe("PromptEnvelope", () => {
  it("keeps stable prefix hash stable across ticks while dynamic payload changes", () => {
    const first = buildPromptEnvelopeForTask({
      task: {
        kind: "proposal",
        agent: agent(),
        scenario: scenario(),
        snapshot: snapshot({ tickTime: 1, simTime: 10 }),
        tickId: 1,
        previousTicks: [],
        upstreamProposals: [],
      },
      model: "planner-model",
      temperature: 0.2,
    });
    const second = buildPromptEnvelopeForTask({
      task: {
        kind: "proposal",
        agent: agent(),
        scenario: scenario(),
        snapshot: snapshot({ tickTime: 2, simTime: 11 }),
        tickId: 2,
        previousTicks: [],
        upstreamProposals: [],
      },
      model: "planner-model",
      temperature: 0.2,
    });

    expect(second.stablePrefixHash).toBe(first.stablePrefixHash);
    expect(second.dynamicPayloadHash).not.toBe(first.dynamicPayloadHash);
    expect(first.cacheKey).toBe(second.cacheKey);
  });

  it("separates cache keys by agent, stage, and model", () => {
    const base = {
      scenario: scenario(),
      snapshot: snapshot({ tickTime: 1, simTime: 10 }),
      tickId: 1,
    };
    const proposal = buildPromptEnvelopeForTask({
      task: {
        kind: "proposal",
        agent: agent("planner-a"),
        ...base,
        previousTicks: [],
        upstreamProposals: [],
      },
      model: "planner-model",
      temperature: 0.2,
    });
    const review = buildPromptEnvelopeForTask({
      task: {
        kind: "review",
        agent: agent("reviewer-a", "reviewer"),
        ...base,
        proposals: [],
      },
      model: "reviewer-model",
      temperature: 0.2,
    });

    expect(proposal.cacheKey).not.toBe(review.cacheKey);
  });
});

function agent(agentId = "planner-a", kind: AgentSpec["kind"] = "dispatcher"): AgentSpec {
  return {
    agentId,
    kind,
    role: agentId,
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
    prompt: "# Agent\nStable contract",
    sourcePath: `/tmp/${agentId}.md`,
  };
}

function scenario(): LoadedScenario {
  return {
    recordSig: "sr_prompt_test",
    workspacePath: "/tmp/workspace",
    runtime: {
      recordSig: "sr_prompt_test",
      tickHz: 1,
      phases: [],
      agents: [],
      workflows: ["default"],
      contextPolicy: {
        enabled: true,
      },
      defaults: {
        proposalTimeoutMs: 300,
        reviewTimeoutMs: 150,
      },
    },
    rules: {
      agents: "stable runtime rules",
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
        body: "large body must stay out of dynamic hash-and-goals payload",
        data: {
          planId: "plan-1",
          goals: [{ id: "g1", type: "observe", title: "Observe target" }],
        },
      },
    ],
  };
}

function snapshot(input: { tickTime: number; simTime: number }): RuntimeSnapshot {
  return {
    recordSig: "sr_prompt_test",
    schemaVersion: "v1",
    tickTime: input.tickTime,
    simTime: input.simTime,
    stepFreq: 1,
    platforms: [{ agentId: "uav-1", label: "UAV" }],
    tracks: [],
    targets: [],
    formations: [],
    resourceState: [],
    recentEvents: [],
    commandAcks: [],
    health: { gaeactor: "ready" },
  };
}
