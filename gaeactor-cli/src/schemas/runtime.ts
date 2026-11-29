import { z } from "zod";

export const runtimeSnapshotQuerySchema = z.object({
  recordSig: z.string().min(1),
  view: z.enum(["compact", "full"]).default("compact"),
});

export const primitiveActionSchema = z.object({
  commandId: z.string().min(1),
  type: z.enum([
    "POINT_FLY",
    "SET_ROUTE",
    "SET_SPEED",
    "SET_TARGET",
    "SET_HANDLE_AGENTS",
    "FIRE",
    "DETONATE",
    "PAUSE",
    "RESUME",
    "STOP",
  ]),
  agentId: z.string().min(1),
  targetId: z.string().min(1).optional(),
  params: z.record(z.string(), z.unknown()).default({}),
  idempotencyKey: z.string().min(1).optional(),
});

export const runtimeBatchCommandSchema = z.object({
  commandId: z.string().min(1),
  actor: z.object({
    actorId: z.string().min(1),
    actorType: z.enum(["human", "agent", "service", "script"]),
    roles: z.array(z.string().min(1)).min(1),
    scopes: z.array(z.string().min(1)).default([]),
    sourceAdapter: z.string().min(1),
  }),
  name: z.string().min(1),
  version: z.literal("v1"),
  execution: z.object({
    dryRun: z.boolean(),
    idempotencyKey: z.string().min(1).optional(),
    priority: z.enum(["low", "normal", "high"]).default("normal"),
  }),
  payload: z.record(z.string(), z.unknown()),
});

export const runtimeBatchDispatchRequestSchema = z.object({
  recordSig: z.string().min(1),
  sessionId: z.string().min(1).optional(),
  tickId: z.number().int().nonnegative(),
  planId: z.string().min(1).optional(),
  commands: z.array(runtimeBatchCommandSchema).default([]),
  actions: z.array(primitiveActionSchema).default([]),
});

export const runtimeBatchDispatchResultSchema = z.object({
  commandId: z.string().min(1),
  status: z.string().min(1),
  handledBy: z.string().min(1).optional(),
  policy: z
    .object({
      allowed: z.boolean(),
      ruleId: z.string().min(1).optional(),
    })
    .optional(),
  errors: z.array(z.record(z.string(), z.unknown())).default([]),
});

export const runtimeBatchDispatchResponseSchema = z.object({
  recordSig: z.string().min(1),
  tickId: z.number().int().nonnegative(),
  results: z.array(runtimeBatchDispatchResultSchema),
});

export const runtimeAuditTickRequestSchema = z.object({
  recordSig: z.string().min(1),
  sessionId: z.string().min(1).optional(),
  tickId: z.number().int().nonnegative(),
  snapshotHash: z.string().min(1).optional(),
  proposals: z.array(z.record(z.string(), z.unknown())).default([]),
  reviewDecision: z.record(z.string(), z.unknown()).default({}),
  dispatchResult: z.record(z.string(), z.unknown()).default({}),
  commandResults: z.array(z.record(z.string(), z.unknown())).default([]),
  controlPlaneTrace: z.record(z.string(), z.unknown()).default({}),
});

export type RuntimeSnapshotQuery = z.infer<typeof runtimeSnapshotQuerySchema>;
export type PrimitiveAction = z.infer<typeof primitiveActionSchema>;
export type RuntimeBatchCommand = z.infer<typeof runtimeBatchCommandSchema>;
export type RuntimeBatchDispatchRequest = z.infer<
  typeof runtimeBatchDispatchRequestSchema
>;
export type RuntimeBatchDispatchResponse = z.infer<
  typeof runtimeBatchDispatchResponseSchema
>;
export type RuntimeAuditTickRequest = z.infer<
  typeof runtimeAuditTickRequestSchema
>;
