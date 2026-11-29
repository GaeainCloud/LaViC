import { describe, expect, it } from "vitest";

import {
  commandEventSchema,
  commandStatusSchema,
} from "../../src/agent-command/schema.js";

describe("AgentCommand launch evidence schema", () => {
  it("preserves authoritative launch evidence in status and event payloads", () => {
    const evidence = {
      kind: "launch_started",
      evidenceSource: "engine_runtime",
      projectileAgentId: "748",
      targetId: "772",
      position: { lon: 120.1, lat: 30.2, alt: 5000, ref: 0 },
      speed: 320,
      dynamicsMode: 1,
    };
    expect(commandStatusSchema.parse({
      accepted: true,
      commandId: "cmd-launch",
      state: "launch_started",
      executionEvidence: evidence,
      errors: [],
    }).executionEvidence).toEqual(evidence);
    expect(commandEventSchema.parse({
      commandId: "cmd-launch",
      state: "launch_started",
      timestamp: "2026-10-14T00:00:00.000Z",
      evidence,
    }).evidence).toEqual(evidence);
  });

  it("accepts projectile terminal and target-effect command events", () => {
    expect(commandEventSchema.parse({
      commandId: "cmd-launch",
      state: "projectile_terminal",
      timestamp: "2026-10-14T00:00:05.000Z",
      evidence: {
        kind: "projectile_terminal",
        projectileAgentId: "748",
        intendedTargetId: "772",
        actualTargetId: "773",
        outcome: "hit_other",
        terminalReason: "physical_hit",
      },
    }).state).toBe("projectile_terminal");
    expect(commandEventSchema.parse({
      commandId: "cmd-launch",
      state: "target_effect",
      timestamp: "2026-10-14T00:00:05.000Z",
      evidence: {
        kind: "target_effect",
        targetId: "773",
        effectState: "destroyed",
        effectSourceAgentId: "748",
      },
    }).state).toBe("target_effect");
  });
});
