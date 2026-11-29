import { z } from "zod";

export const errorCodeSchema = z.enum([
  "invalid_command",
  "invalid_payload",
  "session_not_found",
  "permission_denied",
  "capability_missing",
  "backend_timeout",
  "backend_error",
  "unsupported",
]);

export const commandErrorSchema = z.object({
  code: errorCodeSchema,
  message: z.string().min(1),
  details: z.record(z.string(), z.unknown()).optional(),
});

export const resultStatusSchema = z.enum([
  "rejected",
  "accepted",
  "applied",
  "failed",
  "unsupported",
]);

export const policySchema = z.object({
  allowed: z.boolean(),
  rule_id: z.string().min(1).optional(),
});

export const traceSchema = z.object({
  adapter: z.string().min(1),
  legacy_method: z.string().min(1).optional(),
  target: z.string().min(1).optional(),
});

export const commandResultEnvelopeSchema = z.object({
  command_id: z.string().min(1),
  session_id: z.string().min(1),
  accepted: z.boolean(),
  status: resultStatusSchema,
  handled_by: z.string().min(1),
  backend: z.string().min(1),
  dry_run: z.boolean(),
  policy: policySchema,
  trace: traceSchema.optional(),
  data: z.unknown().optional(),
  errors: z.array(commandErrorSchema).default([]),
});

export type ErrorCode = z.infer<typeof errorCodeSchema>;
export type CommandError = z.infer<typeof commandErrorSchema>;
export type ResultStatus = z.infer<typeof resultStatusSchema>;
export type CommandResultEnvelope = z.infer<typeof commandResultEnvelopeSchema>;
