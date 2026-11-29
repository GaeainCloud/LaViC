import { commandRuntimeContextSchema } from "./runtime-control.js";
import { z } from "zod";

export const executorCatalogItemSchema = z.object({
  executorId: z.string().min(1),
  name: z.string().min(1),
  agentId: z.string().min(1).optional(),
  agentInstanceId: z.string().min(1).optional(),
  agentName: z.string().min(1).optional(),
  agentNameI18n: z.string().min(1).optional(),
  agentType: z.string().min(1).optional(),
  actionKeyword: z.string().min(1),
  availability: z.object({
    available: z.boolean(),
    reason: z.string().nullable().default(null),
  }),
  invocationKind: z.enum([
    "one_shot",
    "repeatable",
    "continuous",
    "stateful",
    "script_only",
  ]),
  riskLevel: z.enum(["low", "medium", "high"]),
  contractRef: z.string().min(1),
  contractDigest: z.string().min(1).optional(),
});

export const executorCatalogResponseSchema = z.object({
  catalogVersion: z.string().min(1),
  etag: z.string().min(1),
  view: z.enum(["flat", "tree"]),
  executors: z.array(executorCatalogItemSchema).optional(),
  nodes: z.array(z.object({
    categoryId: z.string().min(1),
    name: z.string().min(1),
    children: z.array(executorCatalogItemSchema),
  })).optional(),
});

export const executorContractSchema = z.object({
  contractId: z.string().min(1),
  contractDigest: z.string().min(1).optional(),
  contractVersion: z.number().int().positive(),
  executorId: z.string().min(1),
  name: z.string().min(1),
  agentId: z.string().min(1).optional(),
  agentInstanceId: z.string().min(1).optional(),
  agentName: z.string().min(1).optional(),
  agentNameI18n: z.string().min(1).optional(),
  agentType: z.string().min(1).optional(),
  actionKeyword: z.string().min(1),
  // Legacy bridge contracts intentionally have no direct dynamics target.
  dynKeyword: z.string().min(1).nullable().optional(),
  dynMode: z.number().int().nullable().optional(),
  dispatch: z.object({
    kind: z.enum(["direct", "legacy_poi_cmd"]),
    directCapable: z.boolean().default(false),
    legacyFallback: z.boolean().default(false),
  }),
  invocation: z.object({
    kind: z.enum([
      "one_shot",
      "repeatable",
      "continuous",
      "stateful",
      "script_only",
    ]),
    idempotency: z.string().min(1),
    concurrency: z.string().min(1),
    cooldownMs: z.number().int().nonnegative().default(0),
    maxInvocations: z.number().int().positive().nullable().default(null),
    requiresCompletionBeforeNext: z.boolean().default(false),
    retryPolicy: z.object({
      agentMayRetry: z.boolean(),
      retryRequiresNewCommandId: z.boolean(),
    }),
  }).passthrough(),
  paramSchema: z.record(z.string(), z.unknown()),
  requestSchema: z.record(z.string(), z.unknown()).optional(),
  executionSchema: z.record(z.string(), z.unknown()).optional(),
  resolvers: z.array(z.record(z.string(), z.unknown())).optional(),
  contractErrors: z.array(z.record(z.string(), z.unknown())).optional(),
  paramMapping: z.object({
    normalizedFields: z.array(z.string().min(1)).optional(),
    orderedParams: z.array(z.string().min(1)).default([]),
    legacyAxnVarsFields: z.array(z.string().min(1)).optional(),
  }).passthrough(),
  resourceBinding: z.record(z.string(), z.unknown()).default({}),
  preconditions: z.array(z.string()).default([]),
  effects: z.array(z.record(z.string(), z.unknown())).default([]),
  successCriteria: z.record(z.string(), z.unknown()).default({}),
  riskLevel: z.enum(["low", "medium", "high"]),
  requiresApproval: z.boolean().default(false),
  source: z.record(z.string(), z.unknown()).default({}),
}).passthrough();

export const agentCommandSchema = z.object({
  runtimeContext: commandRuntimeContextSchema.optional(),
  commandId: z.string().min(1),
  taskGoalId: z.string().min(1).optional(),
  executorId: z.string().min(1),
  contractId: z.string().min(1).optional(),
  contractDigest: z.string().min(1).optional(),
  agentId: z.string().min(1).optional(),
  params: z.record(z.string(), z.unknown()).default({}),
  dryRun: z.boolean().default(false),
  approval: z.object({
    approved: z.boolean().default(false),
    approvedBy: z.string().min(1).optional(),
  }).optional(),
  traceId: z.string().min(1).optional(),
});

export const agentCommandValidationResultSchema = z.object({
  valid: z.boolean(),
  commandId: z.string().min(1),
  contractId: z.string().min(1).optional(),
  contractDigest: z.string().min(1).optional(),
  requestParams: z.record(z.string(), z.unknown()).optional(),
  resolvedParams: z.record(z.string(), z.unknown()).optional(),
  executionParams: z.record(z.string(), z.unknown()).optional(),
  normalizedParams: z.record(z.string(), z.unknown()).default({}),
  orderedParams: z.array(z.unknown()).default([]),
  dispatchPlan: z.object({
    adapter: z.enum(["AgentDirectAdapter", "LegacyPoiCmdAdapter"]),
    engineEndpoint: z.string().min(1),
  }).optional(),
  errors: z.array(z.record(z.string(), z.unknown())).default([]),
});

export const agentCommandStatusSchema = z.object({
  accepted: z.boolean(),
  commandId: z.string().min(1),
  taskGoalId: z.string().min(1).nullable().optional(),
  executorId: z.string().min(1).optional(),
  contractId: z.string().min(1).optional(),
  contractDigest: z.string().min(1).optional(),
  state: z.enum([
    "received",
    "validated",
    "normalized",
    "dispatching",
    "dynamics_accepted",
    "launch_started",
    "running",
    "projectile_terminal",
    "target_effect",
    "succeeded",
    "failed",
    "rejected",
    "timeout",
    "cancelled",
  ]),
  message: z.string().optional(),
  executionEvidence: z.record(z.string(), z.unknown()).optional(),
  normalizedParams: z.record(z.string(), z.unknown()).optional(),
  requestParams: z.record(z.string(), z.unknown()).optional(),
  resolvedParams: z.record(z.string(), z.unknown()).optional(),
  executionParams: z.record(z.string(), z.unknown()).optional(),
  orderedParams: z.array(z.unknown()).optional(),
  dispatchPlan: agentCommandValidationResultSchema.shape.dispatchPlan,
  errors: z.array(z.record(z.string(), z.unknown())).default([]),
});

export const agentCommandEventSchema = z.object({
  commandId: z.string().min(1),
  taskGoalId: z.string().min(1).nullable().optional(),
  state: agentCommandStatusSchema.shape.state,
  timestamp: z.string().min(1),
  reason: z.string().optional(),
  error: z.record(z.string(), z.unknown()).nullable().optional(),
  evidence: z.record(z.string(), z.unknown()).optional(),
});

export const agentCommandEventsResponseSchema = z.object({
  commandId: z.string().min(1),
  events: z.array(agentCommandEventSchema),
});

export type ExecutorCatalogItem = z.infer<typeof executorCatalogItemSchema>;
export type ExecutorCatalogResponse = z.infer<typeof executorCatalogResponseSchema>;
export type ExecutorContract = z.infer<typeof executorContractSchema>;
export type AgentCommand = z.infer<typeof agentCommandSchema>;
export type AgentCommandValidationResult = z.infer<typeof agentCommandValidationResultSchema>;
export type AgentCommandStatus = z.infer<typeof agentCommandStatusSchema>;
export type AgentCommandEvent = z.infer<typeof agentCommandEventSchema>;
