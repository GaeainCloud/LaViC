import type { CommandError, ErrorCode } from "../schemas/result.js";

export class CommandRoutingError extends Error {
  constructor(
    readonly code: ErrorCode,
    message: string,
    readonly details?: Record<string, unknown>,
  ) {
    super(message);
    this.name = "CommandRoutingError";
  }
}

export function commandError(
  code: ErrorCode,
  message: string,
  details?: Record<string, unknown>,
): CommandError {
  return { code, message, details };
}
