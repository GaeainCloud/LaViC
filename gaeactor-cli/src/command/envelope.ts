import { ZodError } from "zod";

import {
  commandEnvelopeBaseSchema,
  commandPayloadSchemas,
  type CommandEnvelopeBase,
  type ValidatedCommandEnvelope,
} from "../schemas/command.js";
import { CommandRoutingError } from "./errors.js";

function normalizeZodError(error: ZodError): string {
  return error.issues
    .map((issue) => `${issue.path.join(".") || "root"}: ${issue.message}`)
    .join("; ");
}

export function validateCommandEnvelope(
  input: unknown,
): ValidatedCommandEnvelope {
  let base: CommandEnvelopeBase;

  try {
    base = commandEnvelopeBaseSchema.parse(input);
  } catch (error) {
    if (error instanceof ZodError) {
      throw new CommandRoutingError("invalid_command", normalizeZodError(error), {
        issues: error.issues,
      });
    }

    throw error;
  }

  const payloadSchema = commandPayloadSchemas[base.name];

  try {
    const payload = payloadSchema.parse(base.payload);
    return { ...base, payload } as ValidatedCommandEnvelope;
  } catch (error) {
    if (error instanceof ZodError) {
      throw new CommandRoutingError("invalid_payload", normalizeZodError(error), {
        command: base.name,
        issues: error.issues,
      });
    }

    throw error;
  }
}
