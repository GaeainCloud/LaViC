import { z } from "zod";

// ---------------------------------------------------------------------------
// Authority levels
// ---------------------------------------------------------------------------

export const authorityLevelSchema = z.enum([
  "frontline",
  "coordinator",
  "supervisor",
  "human_required",
]);

export type AuthorityLevel = z.infer<typeof authorityLevelSchema>;

// ---------------------------------------------------------------------------
// TaskGoal operations
// ---------------------------------------------------------------------------

export const taskGoalOperationSchema = z.enum([
  "task_goal.create",
  "task_goal.update",
  "task_goal.cancel",
]);

export type TaskGoalOperation = z.infer<typeof taskGoalOperationSchema>;

// ---------------------------------------------------------------------------
// Event subscriptions
// ---------------------------------------------------------------------------

export const agentEventSubscriptionSchema = z.object({
  id: z.string().min(1).optional(),
  eventTypes: z.array(z.string().min(1)).min(1),
  entityTypes: z.array(z.string().min(1)).default([]),
  sourceEntityTypes: z.array(z.string().min(1)).default([]),
  targetEntityTypes: z.array(z.string().min(1)).default([]),
  phases: z.array(z.string().min(1)).default([]),
  priority: z.number().int().default(50),
  debounceTicks: z.number().int().nonnegative().default(1),
  dedupeKey: z.string().min(1).optional(),
  maxBatchSize: z.number().int().positive().default(8),
});

export type AgentEventSubscription = z.infer<typeof agentEventSubscriptionSchema>;

// ---------------------------------------------------------------------------
// AgentContract
// ---------------------------------------------------------------------------

export const agentContractSchema = z.object({
  agentId: z.string().min(1),
  factionId: z.string().min(1).optional(),
  displayName: z.string().min(1).optional(),
  authorityLevel: authorityLevelSchema,
  group: z.string().min(1).optional(),
  missionScope: z.array(z.string().min(1)).min(1),
  inputPolicy: z.object({
    worldState: z.array(z.string().min(1)).default([]),
    events: z.array(z.string().min(1)).default([]),
    eventSubscriptions: z.array(agentEventSubscriptionSchema).optional(),
    taskGoals: z.enum(["own", "assigned", "group", "all"]).default("own"),
    executorCatalog: z.array(z.string().min(1)).default([]),
    memory: z.enum(["none", "session"]).default("session"),
  }),
  outputPolicy: z.array(taskGoalOperationSchema).min(1),
  canUpdate: z.object({
    ownTaskGoals: z.boolean().default(true),
    groupTaskGoals: z.boolean().default(false),
    allTaskGoals: z.boolean().default(false),
  }),
  requiresReviewFor: z.array(z.string().min(1)).default([]),
  failureStrategy: z.array(z.enum([
    "replan",
    "switch_executor",
    "split_goal",
    "escalate",
  ])).default(["replan", "escalate"]),
  memoryScope: z.enum(["none", "session"]).default("session"),
  sourceFile: z.string().min(1),
  sourceHash: z.string().min(1),
  promptBody: z.string().min(1),
});

export type AgentContract = z.infer<typeof agentContractSchema>;

// ---------------------------------------------------------------------------
// Snake_case to camelCase mapping for Agent.md frontmatter
// ---------------------------------------------------------------------------

export interface RawAgentEventSubscription {
  id?: string;
  event_types?: string[];
  eventTypes?: string[];
  entity_types?: string[];
  entityTypes?: string[];
  source_entity_types?: string[];
  sourceEntityTypes?: string[];
  target_entity_types?: string[];
  targetEntityTypes?: string[];
  phases?: string[];
  priority?: number;
  debounce_ticks?: number;
  debounceTicks?: number;
  dedupe_key?: string;
  dedupeKey?: string;
  max_batch_size?: number;
  maxBatchSize?: number;
}

export interface RawFrontmatter {
  faction_id?: string;
  factionId?: string;
  agent_id?: string;
  agentId?: string;
  display_name?: string;
  displayName?: string;
  authority_level?: string;
  authorityLevel?: string;
  kind?: string;
  role?: string;
  mission_scope?: string[];
  missionScope?: string[];
  group?: string;
  inputs?: {
    world_state?: { include?: string[] };
    events?: {
      include?: string[];
      subscriptions?: RawAgentEventSubscription[];
      event_subscriptions?: RawAgentEventSubscription[];
    };
    task_goals?: { include?: string };
    executor_catalog?: { include?: string[] };
    memory?: { scope?: string };
  } | string[];
  event_subscriptions?: RawAgentEventSubscription[];
  eventSubscriptions?: RawAgentEventSubscription[];
  outputs?: string[];
  can_update?: {
    own_task_goals?: boolean;
    group_task_goals?: boolean;
    all_task_goals?: boolean;
  };
  requires_review_for?: string[];
  failure_strategy?: string[];
  memory?: { scope?: string };
}
