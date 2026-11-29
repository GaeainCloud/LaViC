import { describe, expect, it } from "vitest";

import { AirStrikeFastPlugin } from "../../src/runtime/plugins/air-strike-fast-plugin.js";
import type { LoadedScenario, RuntimeSnapshot } from "../../src/schemas/runtime.js";

describe("DecisionPlugin", () => {
  it("supports air-strike workspaces and returns deterministic results", () => {
    const plugin = new AirStrikeFastPlugin();
    const input = {
      scenario: scenario(),
      snapshot: snapshot(),
      tickId: 1,
      previousTicks: [],
      executionMemory: [],
    };

    expect(plugin.supports(input)).toBe(true);
    const first = plugin.decide(input);
    for (let index = 0; index < 100; index += 1) {
      expect(plugin.decide(input)).toEqual(first);
    }
  });
});

function scenario(): LoadedScenario {
  return {
    recordSig: "sr_air_strike",
    workspacePath: "/tmp/workspace-air-strike",
    runtime: {
      recordSig: "sr_air_strike",
      tickHz: 1,
      decisionArchitecture: "hybrid",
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
    agents: [],
    workflows: [{ name: "default", sourcePath: "builtin", body: "default", agentRefs: [] }],
    plans: [
      {
        name: "red-air-strike.md",
        sourcePath: "/tmp/red-air-strike.md",
        body: "",
        data: {
          planId: "plan-air-strike",
          domainRuntime: { profile: "air-strike" },
          goals: [
            {
              id: "maintain-flight-profile",
              desired: { heading: 110, speed: 300, height: 3000 },
            },
          ],
        },
      },
    ],
  };
}

function snapshot(): RuntimeSnapshot {
  return {
    recordSig: "sr_air_strike",
    schemaVersion: "v1",
    tickTime: 1,
    simTime: 1,
    stepFreq: 1,
    platforms: [
      {
        agentId: "red-1",
        label: "red",
        heading: 0,
        speed: 100,
        height: 1000,
      },
    ],
    tracks: [],
    targets: [],
    formations: [],
    resourceState: [],
    recentEvents: [],
    commandAcks: [],
    health: { gaeactor: "ready" },
  };
}
