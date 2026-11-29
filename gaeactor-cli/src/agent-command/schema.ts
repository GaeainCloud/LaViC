import { z } from "zod";

export const invocationKindSchema = z.enum([
  "one_shot",
  "repeatable",
  "continuous",
  "stateful",
  "script_only",
]);

export const commandStateSchema = z.enum([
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
]);

export const commandErrorSchema = z.object({
  code: z.string().min(1),
  message: z.string().min(1),
  path: z.array(z.union([z.string(), z.number()])).default([]),
  details: z.record(z.string(), z.unknown()).nullable().optional(),
});

export const executorAvailabilitySchema = z.object({
  available: z.boolean(),
  reason: z.string().nullable().default(null),
});

export const executorCatalogItemSchema = z.object({
  executorId: z.string().min(1),
  name: z.string().min(1),
  agentId: z.string().min(1).optional(),
  agentInstanceId: z.string().min(1).optional(),
  agentName: z.string().min(1).optional(),
  agentNameI18n: z.string().min(1).optional(),
  agentType: z.string().min(1).optional(),
  actionKeyword: z.string().min(1),
  availability: executorAvailabilitySchema,
  invocationKind: invocationKindSchema,
  riskLevel: z.enum(["low", "medium", "high"]),
  contractRef: z.string().min(1),
  contractDigest: z.string().min(1).optional(),
  runtimeSafe: z.boolean().optional(),
  entityReferences: z.array(z.record(z.string(), z.unknown())).optional(),
}).passthrough();

export const executorCatalogNodeSchema: z.ZodType<{
  categoryId: string;
  name: string;
  children: Array<z.infer<typeof executorCatalogItemSchema>>;
}> = z.object({
  categoryId: z.string().min(1),
  name: z.string().min(1),
  children: z.array(executorCatalogItemSchema),
});

export const executorCatalogResponseSchema = z.object({
  catalogVersion: z.string().min(1),
  etag: z.string().min(1),
  view: z.enum(["flat", "tree"]),
  executors: z.array(executorCatalogItemSchema).optional(),
  nodes: z.array(executorCatalogNodeSchema).optional(),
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
  dynKeyword: z.string().min(1).nullable().optional(),
  dynMode: z.number().int().nullable().optional(),
  dispatch: z.object({
    kind: z.enum(["direct", "legacy_poi_cmd"]),
    directCapable: z.boolean().default(false),
    legacyFallback: z.boolean().default(false),
  }),
  invocation: z.object({
    kind: invocationKindSchema,
    idempotency: z.string().min(1),
    concurrency: z.string().min(1),
    cooldownMs: z.number().int().nonnegative().default(0),
    maxInvocations: z.number().int().positive().nullable().default(null),
    requiresCompletionBeforeNext: z.boolean().default(false),
    retryPolicy: z.object({
      agentMayRetry: z.boolean(),
      retryRequiresNewCommandId: z.boolean(),
    }),
  }),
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
  resourceBinding: z.object({
    scope: z.string().min(1),
    resourceIds: z.array(z.string().min(1)).default([]),
    lockPolicy: z.string().min(1).default("none"),
  }),
  preconditions: z.array(z.string()).default([]),
  effects: z.array(z.record(z.string(), z.unknown())).default([]),
  successCriteria: z.record(z.string(), z.unknown()).default({}),
  riskLevel: z.enum(["low", "medium", "high"]),
  requiresApproval: z.boolean().default(false),
  runtimeSafe: z.boolean().optional(),
  entityReferences: z.array(z.record(z.string(), z.unknown())).optional(),
  source: z.record(z.string(), z.unknown()).default({}),
}).passthrough();

export const agentCommandSchema = z.object({
  runtimeContext: z.object({
    runId: z.string().min(1).optional(),
    sideId: z.string().min(1).optional(),
    recordSig: z.string().min(1),
    battleRunId: z.string().min(1),
    factionId: z.string().min(1),
    runtimeSessionId: z.string().min(1),
    controllerEpoch: z.number().int().positive(),
    engineInstanceId: z.string().min(1).optional(),
    observationVersion: z.string().min(1).optional(),
    missionGoalId: z.string().min(1).optional(),
    taskGoalId: z.string().min(1).optional(),
    taskGoalRevision: z.number().int().nonnegative().optional(),
    invocationId: z.string().min(1).optional(),
    ownershipRevision: z.string().min(1).optional(),
    expectedEntityRevisions: z.record(z.string(), z.string()).optional(),
    validUntilWallTime: z.string().datetime().optional(),
    deadlineSimTime: z.number().finite().optional(),
  }).strict().optional(),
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
}).strict();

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
  errors: z.array(commandErrorSchema).default([]),
});

export const commandEventSchema = z.object({
  commandId: z.string().min(1),
  taskGoalId: z.string().min(1).nullable().optional(),
  state: commandStateSchema,
  timestamp: z.string().min(1),
  reason: z.string().optional(),
  error: commandErrorSchema.nullable().optional(),
  evidence: z.record(z.string(), z.unknown()).optional(),
});

export const commandStatusSchema = z.object({
  accepted: z.boolean(),
  commandId: z.string().min(1),
  taskGoalId: z.string().min(1).nullable().optional(),
  executorId: z.string().min(1).optional(),
  contractId: z.string().min(1).optional(),
  contractDigest: z.string().min(1).optional(),
  state: commandStateSchema,
  message: z.string().optional(),
  executionEvidence: z.record(z.string(), z.unknown()).optional(),
  normalizedParams: z.record(z.string(), z.unknown()).optional(),
  requestParams: z.record(z.string(), z.unknown()).optional(),
  resolvedParams: z.record(z.string(), z.unknown()).optional(),
  executionParams: z.record(z.string(), z.unknown()).optional(),
  orderedParams: z.array(z.unknown()).optional(),
  dispatchPlan: agentCommandValidationResultSchema.shape.dispatchPlan,
  errors: z.array(commandErrorSchema).default([]),
});

export type InvocationKind = z.infer<typeof invocationKindSchema>;
export type CommandState = z.infer<typeof commandStateSchema>;
export type CommandError = z.infer<typeof commandErrorSchema>;
export type ExecutorCatalogItem = z.infer<typeof executorCatalogItemSchema>;
export type ExecutorCatalogResponse = z.infer<typeof executorCatalogResponseSchema>;
export type ExecutorContract = z.infer<typeof executorContractSchema>;
export type AgentCommand = z.infer<typeof agentCommandSchema>;
export type AgentCommandValidationResult = z.infer<typeof agentCommandValidationResultSchema>;
export type CommandEvent = z.infer<typeof commandEventSchema>;
export type CommandStatus = z.infer<typeof commandStatusSchema>;
