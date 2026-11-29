import type {
  CommandPayloadMap,
  ValidatedCommandEnvelope,
} from "../../schemas/command.js";
import type { CommandResultEnvelope } from "../../schemas/result.js";
import { commandError } from "../../command/errors.js";
import { createCommandResult } from "../../command/result.js";

export type EnvIpcRequest = {
  method: string;
  params: Record<string, unknown>;
};

export function mapEnvCommandToLegacy(
  command: ValidatedCommandEnvelope,
): EnvIpcRequest {
  switch (command.name) {
    case "environment.query.overview":
      return { method: "getOverview", params: {} };
    case "environment.patch.apply.weather": {
      const payload =
        command.payload as CommandPayloadMap["environment.patch.apply.weather"];
      return {
        method: "setCustomWeather",
        params: {
          areaId: payload.area_id,
          model: payload.model,
        },
      };
    }
    case "environment.query.collision": {
      const payload =
        command.payload as CommandPayloadMap["environment.query.collision"];
      return {
        method: "checkCollision",
        params: {
          objects: payload.objects,
          options: payload.options,
        },
      };
    }
    default:
      throw new Error(`Unsupported environment command: ${command.name}`);
  }
}

export function mapEnvResponseToResult(
  command: ValidatedCommandEnvelope,
  request: EnvIpcRequest,
  response: Record<string, unknown>,
  target: string,
): CommandResultEnvelope {
  if (typeof response.error === "string" && response.error.length > 0) {
    return createCommandResult(command, {
      accepted: false,
      status: "failed",
      handled_by: "env.ipc",
      trace: {
        adapter: "EnvIpcAdapter",
        legacy_method: request.method,
        target,
      },
      data: response,
      errors: [
        commandError("backend_error", response.error, {
          command: command.name,
          target,
        }),
      ],
    });
  }

  return createCommandResult(command, {
    accepted: true,
    status: command.execution.dry_run ? "accepted" : "applied",
    handled_by: "env.ipc",
    trace: {
      adapter: "EnvIpcAdapter",
      legacy_method: request.method,
      target,
    },
    data: response,
  });
}
