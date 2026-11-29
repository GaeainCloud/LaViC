import { describe, expect, it } from "vitest";

import { validateCommandEnvelope } from "../../src/command/envelope.js";

describe("command envelope validation", () => {
  it("accepts a valid environment overview command", () => {
    const command = validateCommandEnvelope({
      command_id: "cmd-1",
      session_id: "ses-1",
      actor: {
        actor_id: "user-1",
        actor_type: "human",
        roles: ["admin"],
        scopes: ["environment.read"],
        source_adapter: "cli",
      },
      name: "environment.query.overview",
      version: "v1",
      timing: {
        apply_mode: "immediate",
      },
      execution: {
        dry_run: false,
      },
      payload: {},
    });

    expect(command.name).toBe("environment.query.overview");
    expect(command.payload).toEqual({});
  });

  it("rejects an invalid weather payload", () => {
    expect(() =>
      validateCommandEnvelope({
        command_id: "cmd-2",
        session_id: "ses-2",
        actor: {
          actor_id: "user-1",
          actor_type: "human",
          roles: ["admin"],
          scopes: ["environment.write"],
          source_adapter: "cli",
        },
        name: "environment.patch.apply.weather",
        version: "v1",
        timing: {
          apply_mode: "immediate",
        },
        execution: {
          dry_run: false,
        },
        payload: {
          model: {},
        },
      }),
    ).toThrow(/invalid/i);
  });
});
