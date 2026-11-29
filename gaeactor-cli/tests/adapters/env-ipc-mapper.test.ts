import { describe, expect, it } from "vitest";

import {
  mapEnvCommandToLegacy,
  mapEnvResponseToResult,
} from "../../src/adapters/env-ipc/mapper.js";
import type { ValidatedCommandEnvelope } from "../../src/schemas/command.js";

const weatherCommand: ValidatedCommandEnvelope<"environment.patch.apply.weather"> =
  {
    command_id: "cmd-1",
    session_id: "ses-1",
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
      priority: "normal",
    },
    payload: {
      area_id: "area-1",
      model: {
        wind: 3,
      },
    },
  };

describe("env ipc mapper", () => {
  it("maps a weather command to the legacy method signature", () => {
    expect(mapEnvCommandToLegacy(weatherCommand)).toEqual({
      method: "setCustomWeather",
      params: {
        areaId: "area-1",
        model: {
          wind: 3,
        },
      },
    });
  });

  it("normalizes backend errors into the result envelope", () => {
    const request = mapEnvCommandToLegacy(weatherCommand);
    const result = mapEnvResponseToResult(
      weatherCommand,
      request,
      { error: "boom" },
      "/tmp/gaeactor-env-svc",
    );

    expect(result.status).toBe("failed");
    expect(result.errors[0]?.code).toBe("backend_error");
  });
});
