import { describe, expect, it, vi } from "vitest";

import { routeCommand } from "../../src/routing/router.js";
import type { ValidatedCommandEnvelope } from "../../src/schemas/command.js";
import { Dispatcher } from "../../src/routing/dispatcher.js";

const baseCommand: ValidatedCommandEnvelope = {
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
    priority: "normal",
  },
  payload: {},
};

describe("router", () => {
  it("routes to the environment adapter for environment commands", () => {
    const adapter = {
      adapterName: () => "EnvIpcAdapter",
      backendName: () => "legacy-cpp",
      supportedCommands: () => ["environment.query.overview"],
      isConfigured: () => true,
      execute: vi.fn(),
    };

    const selected = routeCommand(
      baseCommand,
      new Map([
        ["env-ipc", adapter],
        [
          "hub-http",
          {
            adapterName: () => "HubHttpAdapter",
            backendName: () => "legacy-cpp",
            supportedCommands: () => [],
            isConfigured: () => false,
            execute: vi.fn(),
          },
        ],
      ]),
    );

    expect(selected.adapterName()).toBe("EnvIpcAdapter");
  });

  it("returns unsupported for a configured command whose adapter is unavailable", async () => {
    const dispatcher = new Dispatcher({
      adapters: new Map([
        [
          "env-ipc",
          {
            adapterName: () => "EnvIpcAdapter",
            backendName: () => "legacy-cpp",
            supportedCommands: () => ["environment.query.overview"],
            isConfigured: () => true,
            execute: vi.fn(async () => {
              throw new Error("not used");
            }),
          },
        ],
      ]),
      auditLogger: { info: vi.fn() } as never,
    });

    const result = await dispatcher.dispatch({
      ...baseCommand,
      name: "simulation.runtime.speed.set",
      payload: { speed: 2 },
    });

    expect(result.status).toBe("unsupported");
    expect(result.errors[0]?.code).toBe("capability_missing");
  });
});
