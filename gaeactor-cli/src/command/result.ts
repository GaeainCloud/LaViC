import type {
  CommandError,
  CommandResultEnvelope,
  ResultStatus,
} from "../schemas/result.js";
import type { ValidatedCommandEnvelope } from "../schemas/command.js";

type ResultOptions = {
  status: ResultStatus;
  accepted: boolean;
  handled_by: string;
  backend?: string;
  trace?: CommandResultEnvelope["trace"];
  data?: unknown;
  errors?: CommandError[];
};

export function createCommandResult(
  command: {
    command_id: string;
    session_id: string;
    execution: {
      dry_run: boolean;
    };
  },
  options: ResultOptions,
): CommandResultEnvelope {
  return {
    command_id: command.command_id,
    session_id: command.session_id,
    accepted: options.accepted,
    status: options.status,
    handled_by: options.handled_by,
    backend: options.backend ?? "legacy-cpp",
    dry_run: command.execution.dry_run,
    policy: {
      allowed: options.accepted,
      rule_id: options.accepted ? "phase-one-default-allow" : undefined,
    },
    trace: options.trace,
    data: options.data,
    errors: options.errors ?? [],
  };
}
