import { z } from "zod";

import { agentSpecSchema } from "./agent-spec.js";

export const controlPlaneCommandNameSchema = z.enum([
  "environment.query.overview",
  "environment.patch.apply.weather",
  "environment.query.collision",
  "world.entity.query.loaded",
  "world.entity.query.runtime",
  "world.entity.command.action",
  "simulation.runtime.speed.set",
  "events.query.page",
]);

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
  ttlMs: z.number().int().positive().optional(),
  idempotencyKey: z.string().min(1),
});

export const controlPlaneCommandSchema = z.object({
  commandId: z.string().min(1),
  actor: z.object({
    actorId: z.string().min(1),
    actorType: z.enum(["human", "agent", "service", "script"]),
    roles: z.array(z.string().min(1)).min(1),
    scopes: z.array(z.string().min(1)).default([]),
    sourceAdapter: z.string().min(1),
  }),
  name: controlPlaneCommandNameSchema,
  version: z.literal("v1"),
  execution: z.object({
    dryRun: z.boolean(),
    idempotencyKey: z.string().min(1).optional(),
    priority: z.enum(["low", "normal", "high"]).default("normal"),
  }),
  payload: z.record(z.string(), z.unknown()),
});

export const proposalSchema = z.object({
  proposalId: z.string().min(1),
  agentId: z.string().min(1),
  tickId: z.number().int().nonnegative(),
  type: z.enum(["action", "command"]),
  confidence: z.number().min(0).max(1),
  rationale: z.string().min(1),
  actions: z.array(primitiveActionSchema).default([]),
  commands: z.array(controlPlaneCommandSchema).default([]),
  artifacts: z.array(z.record(z.string(), z.unknown())).default([]),
  consumes: z.array(z.string().min(1)).default([]),
});

export const rejectedActionSchema = z.object({
  commandId: z.string().min(1),
  reason: z.string().min(1),
  agentId: z.string().min(1),
});

export const reviewDecisionSchema = z.object({
  tickId: z.number().int().nonnegative(),
  approvedActions: z.array(primitiveActionSchema).default([]),
  approvedCommands: z.array(controlPlaneCommandSchema).default([]),
  rejectedActions: z.array(rejectedActionSchema).default([]),
  notes: z.array(z.string().min(1)).default([]),
});

export const adaptiveTickConfigSchema = z
  .object({
    enabled: z.boolean().default(false),
    idleTickHz: z.number().positive().default(0.25),
    activeTickHz: z.number().positive().default(1),
    activateOnEventTypes: z.array(z.string().min(1)).default([]),
    activateOnKeywords: z.array(z.string().min(1)).default([]),
  })
  .default({
    enabled: false,
    idleTickHz: 0.25,
    activeTickHz: 1,
    activateOnEventTypes: [],
    activateOnKeywords: [],
  });

const promptEnvelopeConfigSchema = z.object({
  enabled: z.boolean().default(false),
  cacheKeyMode: z.enum(["stable-prefix-hash"]).default("stable-prefix-hash"),
  debug: z.boolean().default(true),
}).partial().optional();

const scenarioContextIndexConfigSchema = z.object({
  enabled: z.boolean().default(false),
  legacyAgentPromptCompat: z.boolean().default(true),
}).partial().optional();

const contextPolicyConfigSchema = z.object({
  enabled: z.boolean().default(false),
  maxPlatforms: z.number().int().positive().default(6),
  maxTracks: z.number().int().positive().default(4),
  maxTargets: z.number().int().positive().default(4),
  maxEvents: z.number().int().positive().default(4),
  maxCommandAcks: z.number().int().positive().default(8),
  includeFailedAcksAlways: z.boolean().default(true),
  activePlanMode: z.enum(["hash-and-goals", "full"]).default("hash-and-goals"),
}).partial().optional();

const runtimeLlmPolicyConfigSchema = z.object({
  enabled: z.boolean().default(false),
  maxLlmCallsPerTick: z.number().int().positive().default(1),
  maxLlmCallsPerMinute: z.number().int().positive().default(4),
  maxUncachedPromptTokensPerMinute: z.number().int().positive().default(20_000),
  idleSlowDecision: z.boolean().default(false),
}).partial().optional();

const decisionPluginsConfigSchema = z.object({
  enabled: z.boolean().default(false),
  plugins: z.array(z.string().min(1)).default([]),
}).partial().optional();

export const workspaceRuntimeSchema = z.object({
  recordSig: z.string().min(1),
  tickHz: z.number().positive().default(1),
  decisionArchitecture: z.enum(["legacy", "hybrid"]).default("legacy"),
  promptEnvelope: promptEnvelopeConfigSchema,
  scenarioContextIndex: scenarioContextIndexConfigSchema,
  contextPolicy: contextPolicyConfigSchema,
  llmPolicy: runtimeLlmPolicyConfigSchema,
  decisionPlugins: decisionPluginsConfigSchema,
  taskGoal: z
    .object({
      decisionLoop: z.enum(["legacy", "task_goal"]).default("legacy"),
      todoSourceMode: z.enum(["legacy_planner", "task_goal_executor"]).optional(),
      globalPlanningEnabled: z.boolean().default(true),
      maxDecisionIntervalTicks: z.number().int().positive().default(160),
      decisionBackoffMultiplier: z.number().min(1).default(2),
      maxDeterministicReplans: z.number().int().nonnegative().max(20).default(2),
      recoveryModelTimeoutMs: z.number().int().positive().max(300_000).default(60_000),
      recoveryMaxCompletionTokens: z.number().int().positive().max(32_768).default(4_096),
      autoCompleteGlobalGoalOnChildSuccess: z.boolean().optional(),
      eventDriven: z
        .object({
          enabled: z.boolean().default(false),
          defaultDebounceTicks: z.number().int().nonnegative().default(1),
          defaultMaxBatchSize: z.number().int().positive().default(8),
          maxTriggersPerTick: z.number().int().positive().default(12),
          maxRunsPerAgentPerTick: z.number().int().positive().default(3),
          seenEventRetentionTicks: z.number().int().positive().default(600),
        })
        .default({
          enabled: false,
          defaultDebounceTicks: 1,
          defaultMaxBatchSize: 8,
          maxTriggersPerTick: 12,
          maxRunsPerAgentPerTick: 3,
          seenEventRetentionTicks: 600,
        }),
      trackFusion: z
        .object({
          enabled: z.boolean().default(false),
          confirmationMode: z.enum(["distinct_ticks", "ooda_update"]).default("distinct_ticks"),
          minDistinctTicks: z.number().int().positive().default(2),
          maxAgeTicks: z.number().int().positive().default(30),
          requireOpposingIff: z.boolean().default(true),
        })
        .default({
          enabled: false,
          confirmationMode: "distinct_ticks",
          minDistinctTicks: 2,
          maxAgeTicks: 30,
          requireOpposingIff: true,
        }),
      stageGates: z.array(z.object({
        id: z.string().min(1),
        prerequisiteContribution: z.string().min(1),
        blockActionGoals: z.boolean().default(true),
      })).default([]),
    })
    .default({
      decisionLoop: "legacy",
      globalPlanningEnabled: true,
      maxDecisionIntervalTicks: 160,
      decisionBackoffMultiplier: 2,
      maxDeterministicReplans: 2,
      recoveryModelTimeoutMs: 60_000,
      recoveryMaxCompletionTokens: 4_096,
      eventDriven: {
        enabled: false,
        defaultDebounceTicks: 1,
        defaultMaxBatchSize: 8,
        maxTriggersPerTick: 12,
        maxRunsPerAgentPerTick: 3,
        seenEventRetentionTicks: 600,
      },
      trackFusion: {
        enabled: false,
        confirmationMode: "distinct_ticks",
        minDistinctTicks: 2,
        maxAgeTicks: 30,
        requireOpposingIff: true,
      },
      stageGates: [],
    }),
  adaptiveTick: adaptiveTickConfigSchema,
  phases: z.array(z.string().min(1)).default([]),
  agents: z.array(z.string().min(1)).default([]),
  workflows: z.array(z.string().min(1)).default([]),
  slowDecision: z
    .object({
      enabled: z.boolean().default(false),
      maxRuntimeMs: z.number().int().positive().default(120000),
      minIntervalMs: z.number().int().positive().default(60000),
      timeoutBackoffMs: z.number().int().positive().default(120000),
      todoEnabled: z.boolean().default(false),
      todoIntervalMs: z.number().int().positive().default(10000),
      todoMaxPerCycle: z.number().int().positive().default(3),
      llmAnalysisInterval: z.number().int().positive().default(5),
    })
    .default({
      enabled: false,
      maxRuntimeMs: 120000,
      minIntervalMs: 60000,
      timeoutBackoffMs: 120000,
      todoEnabled: false,
      todoIntervalMs: 10000,
      todoMaxPerCycle: 3,
      llmAnalysisInterval: 5,
    }),
  defaults: z
    .object({
      proposalTimeoutMs: z.number().int().positive().default(300),
      reviewTimeoutMs: z.number().int().positive().default(150),
    })
    .default({
      proposalTimeoutMs: 300,
      reviewTimeoutMs: 150,
    }),
});

export const loadedWorkflowSchema = z.object({
  name: z.string().min(1),
  sourcePath: z.string().min(1),
  body: z.string().min(1),
  agentRefs: z.array(z.string().min(1)).default([]),
});

export const loadedPlanSchema = z.object({
  name: z.string().min(1),
  sourcePath: z.string().min(1),
  body: z.string().default(""),
  data: z.record(z.string(), z.unknown()).default({}),
});

export const loadedScenarioSchema = z.object({
  recordSig: z.string().min(1),
  workspacePath: z.string().min(1),
  workspaceVersion: z.string().length(64),
  runtime: workspaceRuntimeSchema,
  rules: z.object({
    agents: z.string().default(""),
    soul: z.string().default(""),
    tools: z.string().default(""),
    scenario: z.string().default(""),
    memory: z.string().default(""),
    user: z.string().default(""),
  }).default({
    agents: "",
    soul: "",
    tools: "",
    scenario: "",
    memory: "",
    user: "",
  }),
  agents: z.array(agentSpecSchema).min(1),
  workflows: z.array(loadedWorkflowSchema).min(1),
  plans: z.array(loadedPlanSchema).default([]),
  contextIndex: z.unknown().optional(),
});

export const runtimeSnapshotSchema = z.object({
  simulationTime: z.number().finite().optional(),
  snapshotHash: z.string().min(1).optional(),
  recordSig: z.string().min(1),
  sessionId: z.string().min(1).optional(),
  schemaVersion: z.string().min(1).default("v1"),
  snapshotRef: z.string().min(1).optional(),
  tickTime: z.number(),
  simTime: z.number().default(0),
  stepFreq: z.number().default(0),
  platforms: z.array(z.record(z.string(), z.unknown())).default([]),
  tracks: z.array(z.record(z.string(), z.unknown())).default([]),
  targets: z.array(z.record(z.string(), z.unknown())).default([]),
  formations: z.array(z.record(z.string(), z.unknown())).default([]),
  resourceState: z.array(z.record(z.string(), z.unknown())).default([]),
  recentEvents: z.array(z.record(z.string(), z.unknown())).default([]),
  commandAcks: z.array(z.record(z.string(), z.unknown())).default([]),
  health: z
    .object({
      gaeactor: z.string().min(1).default("unknown"),
      envSocket: z.boolean().optional(),
      hubHttp: z.boolean().optional(),
      connectWs: z.boolean().optional(),
      logWs: z.boolean().optional(),
    })
    .default({ gaeactor: "unknown" }),
});

export const runtimeEventSchema = z.object({
  eventId: z.string().min(1),
  sessionId: z.string().min(1).optional(),
  type: z.string().min(1),
  recordSig: z.string().min(1),
  tickId: z.number().int().nonnegative().optional(),
  simTime: z.number().optional(),
  source: z
    .object({
      subsystem: z.string().min(1),
    })
    .default({ subsystem: "gaeactor-cli" }),
  payload: z.record(z.string(), z.unknown()).default({}),
});

export const batchDispatchRequestSchema = z.object({
  recordSig: z.string().min(1),
  sessionId: z.string().min(1).optional(),
  tickId: z.number().int().nonnegative(),
  planId: z.string().min(1).optional(),
  commands: z.array(controlPlaneCommandSchema).default([]),
});

export const batchDispatchResultSchema = z.object({
  commandId: z.string().min(1),
  status: z.string().min(1),
  handledBy: z.string().min(1).optional(),
  policy: z
    .object({
      allowed: z.boolean(),
      ruleId: z.string().min(1).optional(),
    })
    .optional(),
  executionCommand: z.record(z.string(), z.unknown()).optional(),
  errors: z.array(z.record(z.string(), z.unknown())).default([]),
});

export const batchDispatchResponseSchema = z.object({
  recordSig: z.string().min(1),
  tickId: z.number().int().nonnegative(),
  results: z.array(batchDispatchResultSchema),
});

export const auditTickRequestSchema = z.object({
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

export const runtimeAgentConfigSchema = z.object({
  server: z.object({
    host: z.string().min(1).default("127.0.0.1"),
    port: z.number().int().positive().default(8096),
  }),
  controlPlane: z.object({
    baseUrl: z.string().url().default("http://127.0.0.1:3013"),
    requestTimeoutMs: z.number().int().positive().default(5000),
    reconnectDelayMs: z.number().int().positive().default(1000),
    mode: z.enum(["v1", "legacy-v1", "v2"]).optional(),
    hubUrl: z.string().url().optional(),
    hubManagerUrl: z.string().url().optional(),
    lavicBaseUrl: z.string().url().optional(),
    wsUrl: z.string().url().optional(),
    iffcode: z.string().optional(),
  }),
  runtime: z.object({
    defaultTickHz: z.number().positive().default(1),
    snapshotCacheMs: z.number().int().nonnegative().default(300),
    proposalTimeoutMs: z.number().int().positive().default(300),
    reviewTimeoutMs: z.number().int().positive().default(150),
  }),
  models: z.object({
    defaults: z.object({
      planner: z.string().min(1).default("gpt-5-mini"),
      reviewer: z.string().min(1).default("gpt-5-mini"),
      extractor: z.string().min(1).default("gpt-5-mini"),
    }),
  }).default({
    defaults: {
      planner: "gpt-5-mini",
      reviewer: "gpt-5-mini",
      extractor: "gpt-5-mini",
    },
  }),
  llm: z.object({
    provider: z.enum(["mock", "openai-compatible"]).default("mock"),
    baseUrl: z.string().url().default("https://api.openai.com/v1"),
    apiKeyEnv: z.string().min(1).default("OPENAI_API_KEY"),
    apiKey: z.string().min(1).optional(),
    temperature: z.number().min(0).max(2).default(0.2),
    thinkingMode: z
      .enum(["auto", "provider-default", "enabled", "disabled"])
      .optional(),
    maxCompletionTokens: z.number().int().positive().optional(),
  }).default({
    provider: "mock",
    baseUrl: "https://api.openai.com/v1",
    apiKeyEnv: "OPENAI_API_KEY",
    temperature: 0.2,
  }),
  logging: z.object({
    level: z.enum(["fatal", "error", "warn", "info", "debug", "trace"]).default("info"),
    auditFilePath: z.string().min(1).default("/tmp/runtime-agent.audit.ndjson"),
  }),
  workspaces: z.object({
    root: z.string().min(1),
  }),
});

export type ControlPlaneCommandName = z.infer<
  typeof controlPlaneCommandNameSchema
>;
export type PrimitiveAction = z.infer<typeof primitiveActionSchema>;
export type ControlPlaneCommand = z.infer<typeof controlPlaneCommandSchema>;
export type Proposal = z.infer<typeof proposalSchema>;
export type ReviewDecision = z.infer<typeof reviewDecisionSchema>;
export type AdaptiveTickConfig = z.infer<typeof adaptiveTickConfigSchema>;
type ParsedWorkspaceRuntime = z.infer<typeof workspaceRuntimeSchema>;
export type WorkspaceRuntime = Omit<
  ParsedWorkspaceRuntime,
  "adaptiveTick" | "decisionArchitecture" | "slowDecision" | "taskGoal"
> & {
  adaptiveTick?: AdaptiveTickConfig;
  decisionArchitecture?: ParsedWorkspaceRuntime["decisionArchitecture"];
  slowDecision?: ParsedWorkspaceRuntime["slowDecision"];
  taskGoal?: ParsedWorkspaceRuntime["taskGoal"];
};
export type LoadedWorkflow = z.infer<typeof loadedWorkflowSchema>;
export type LoadedPlan = z.infer<typeof loadedPlanSchema>;
export type LoadedScenario = Omit<
  z.infer<typeof loadedScenarioSchema>,
  "runtime" | "plans" | "contextIndex" | "workspaceVersion"
> & {
  runtime: WorkspaceRuntime;
  plans?: LoadedPlan[];
  contextIndex?: import("../workspace/context-index.js").ScenarioContextIndex;
  /** Always populated by the workspace loader; optional for lightweight test fixtures. */
  workspaceVersion?: string;
};
export type RuntimeSnapshot = z.infer<typeof runtimeSnapshotSchema>;
export type RuntimeEvent = z.infer<typeof runtimeEventSchema>;
export type BatchDispatchRequest = z.infer<typeof batchDispatchRequestSchema>;
export type BatchDispatchResponse = z.infer<typeof batchDispatchResponseSchema>;
export type AuditTickRequest = z.infer<typeof auditTickRequestSchema>;
export type RuntimeAgentConfig = z.infer<typeof runtimeAgentConfigSchema>;
