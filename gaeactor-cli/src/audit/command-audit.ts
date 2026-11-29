import type pino from "pino";

import type { ValidatedCommandEnvelope } from "../schemas/command.js";
import type { CommandResultEnvelope } from "../schemas/result.js";

export type CommandAuditLogger = pino.Logger;

export function auditCommandResult(
  logger: CommandAuditLogger,
  command: ValidatedCommandEnvelope | undefined,
  result: CommandResultEnvelope,
): void {
  logger.info({
    timestamp: new Date().toISOString(),
    session_id: result.session_id,
    command_id: result.command_id,
    command_name: command?.name ?? "unknown",
    actor_id: command?.actor.actor_id ?? "unknown",
    policy_allowed: result.policy.allowed,
    adapter: result.trace?.adapter ?? "unknown",
    backend: result.backend,
    result_status: result.status,
    error_code: result.errors[0]?.code,
  });
}
