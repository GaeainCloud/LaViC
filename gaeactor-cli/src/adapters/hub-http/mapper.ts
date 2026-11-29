import type {
  CommandPayloadMap,
  ValidatedCommandEnvelope,
} from "../../schemas/command.js";
import type { CommandResultEnvelope } from "../../schemas/result.js";
import { commandError } from "../../command/errors.js";
import { createCommandResult } from "../../command/result.js";

export type HubHttpRequest = {
  method: "GET" | "POST";
  path: string;
  body?: Record<string, unknown>;
};

function looksLikeRecordSig(value: string | undefined): boolean {
  return typeof value === "string" && value.startsWith("sr_");
}

export function mapHubCommandToHttp(
  command: ValidatedCommandEnvelope,
): HubHttpRequest {
  switch (command.name) {
    case "world.entity.query.loaded":
      return { method: "GET", path: "/AgentLoadedInstances" };
    case "world.entity.query.runtime": {
      const payload =
        command.payload as CommandPayloadMap["world.entity.query.runtime"];
      return {
        method: "POST",
        path: "/AgentRuntimeQuery",
        body: {
          agentRuntimeIds: payload.entity_ids.map(String),
        },
      };
    }
    case "world.entity.command.action": {
      const payload =
        command.payload as CommandPayloadMap["world.entity.command.action"];
      const agentId = payload.agent_id ?? String(payload.entity_ids?.[0] ?? "");
      const recordSig = payload.recordSig ?? command.session_id;
      const shouldUsePoiCmd =
        Object.keys(payload.params).length > 0 || looksLikeRecordSig(recordSig);

      if (shouldUsePoiCmd) {
        return {
          method: "POST",
          path: "/PoiCmd",
          body: {
            recordSig,
            patternId: payload.patternId ?? "test",
            agentId,
            parameters: [
              {
                axnKeyword: payload.action,
                axnVars: [JSON.stringify(payload.params)],
              },
            ],
          },
        };
      }

      return {
        method: "POST",
        path: "/AgentAction",
        body: {
          agentId,
          axnKeyword: payload.action,
        },
      };
    }
    case "simulation.runtime.speed.set": {
      const payload =
        command.payload as CommandPayloadMap["simulation.runtime.speed.set"];
      return {
        method: "POST",
        path: "/RunningSpeed",
        body: {
          speed: payload.speed,
          stepinterval: "",
          ctrltype: "prgctrl",
          ctrlparam: String(payload.speed),
        },
      };
    }
    case "events.query.page": {
      const payload = command.payload as CommandPayloadMap["events.query.page"];
      return {
        method: "POST",
        path: "/EventsPageQuery",
        body: {
          pageNum: payload.page,
          agentsPerPage: payload.page_size,
        },
      };
    }
    default:
      throw new Error(`Unsupported hub command: ${command.name}`);
  }
}

export function mapHubResponseToResult(
  command: ValidatedCommandEnvelope,
  request: HubHttpRequest,
  response: unknown,
  statusCode: number,
  target: string,
): CommandResultEnvelope {
  if (statusCode >= 400) {
    return createCommandResult(command, {
      accepted: false,
      status: "failed",
      handled_by: "hub.http",
      trace: {
        adapter: "HubHttpAdapter",
        legacy_method: request.path,
        target,
      },
      data: response,
      errors: [
        commandError("backend_error", `Hub HTTP request failed with ${statusCode}`, {
          command: command.name,
          statusCode,
          target,
        }),
      ],
    });
  }

  return createCommandResult(command, {
    accepted: true,
    status: command.execution.dry_run ? "accepted" : "applied",
    handled_by: "hub.http",
    trace: {
      adapter: "HubHttpAdapter",
      legacy_method: request.path,
      target,
    },
    data: response,
  });
}
