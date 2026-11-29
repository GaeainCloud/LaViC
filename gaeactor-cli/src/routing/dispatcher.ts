import { commandError, CommandRoutingError } from "../command/errors.js";
import { createCommandResult } from "../command/result.js";
import { validateCommandEnvelope } from "../command/envelope.js";
import { routeCommand, type CommandAdapter } from "./router.js";
import type { AdapterKey } from "../command/registry.js";
import type { CommandResultEnvelope } from "../schemas/result.js";
import type { ValidatedCommandEnvelope } from "../schemas/command.js";
import { auditCommandResult, type CommandAuditLogger } from "../audit/command-audit.js";
import { buildCapabilitySnapshot, type CapabilitySnapshot } from "../capabilities/registry.js";

export type DispatchDependencies = {
  adapters: Map<AdapterKey, CommandAdapter>;
  auditLogger: CommandAuditLogger;
};

export class Dispatcher {
  constructor(private readonly dependencies: DispatchDependencies) {}

  async dispatch(input: unknown): Promise<CommandResultEnvelope> {
    let command: ValidatedCommandEnvelope | undefined;
    let result: CommandResultEnvelope;

    try {
      command = validateCommandEnvelope(input);
      const adapter = routeCommand(command, this.dependencies.adapters);
      result = await adapter.execute(command);
    } catch (error) {
      result = this.handleDispatchError(input, command, error);
    }

    auditCommandResult(this.dependencies.auditLogger, command, result);
    return result;
  }

  private handleDispatchError(
    input: unknown,
    command: ValidatedCommandEnvelope | undefined,
    error: unknown,
  ): CommandResultEnvelope {
    const fallbackCommand = {
      command_id:
        typeof input === "object" &&
        input !== null &&
        "command_id" in input &&
        typeof input.command_id === "string"
          ? input.command_id
          : "unknown-command",
      session_id:
        typeof input === "object" &&
        input !== null &&
        "session_id" in input &&
        typeof input.session_id === "string"
          ? input.session_id
          : "unknown-session",
      execution: {
        dry_run:
          typeof input === "object" &&
          input !== null &&
          "execution" in input &&
          typeof input.execution === "object" &&
          input.execution !== null &&
          "dry_run" in input.execution &&
          typeof input.execution.dry_run === "boolean"
            ? input.execution.dry_run
            : false,
      },
    };

    if (error instanceof CommandRoutingError) {
      return createCommandResult(command ?? fallbackCommand, {
        accepted: false,
        status:
          error.code === "unsupported" || error.code === "capability_missing"
            ? "unsupported"
            : "rejected",
        handled_by: "dispatcher",
        trace: {
          adapter: "Dispatcher",
        },
        errors: [commandError(error.code, error.message, error.details)],
      });
    }

    return createCommandResult(command ?? fallbackCommand, {
      accepted: false,
      status: "failed",
      handled_by: "dispatcher",
      trace: {
        adapter: "Dispatcher",
      },
      errors: [
        commandError("backend_error", "Unhandled dispatch error", {
          cause: error instanceof Error ? error.message : String(error),
        }),
      ],
    });
  }

  getCapabilitySnapshot(): CapabilitySnapshot {
    return buildCapabilitySnapshot(this.dependencies.adapters);
  }
}
