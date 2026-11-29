import { z } from "zod";
import { factionRunScopeSchema } from "./faction-registry.js";
import { authorityLevelSchema } from "../agents/agent-contract.js";

// ---------------------------------------------------------------------------
// TaskGoal state
// ---------------------------------------------------------------------------

export const taskGoalStateSchema = z.enum([
  "proposed",
  "validating",
  "validated",
  "dispatch_planned",
  "waiting_approval",
  "ready_to_dispatch",
  "waiting_engine_ack",
  "waiting_launch_confirmation",
  "waiting_projectile_outcome",
  "waiting_engine_feedback",
  "feedback_received",
  "outcome_evaluated",
  "manual_required",
  "queued",
  "assigned",
  "executing",
  "succeeded",
  "blocked",
  "failed",
  "replanning",
  "replan_required",
  "cancelled",
  "escalated",
]);

export const TERMINAL_STATES: TaskGoalState[] = ["succeeded", "cancelled"];
export const ACTIVE_STATES: TaskGoalState[] = [
  "proposed",
  "validating",
  "validated",
  "dispatch_planned",
  "waiting_approval",
  "ready_to_dispatch",
  "waiting_engine_ack",
  "waiting_launch_confirmation",
  "waiting_projectile_outcome",
  "waiting_engine_feedback",
  "feedback_received",
  "outcome_evaluated",
  "manual_required",
  "queued",
  "assigned",
  "executing",
  "blocked",
  "failed",
  "replanning",
  "replan_required",
  "escalated",
];

// ---------------------------------------------------------------------------
// TaskGoal trigger
// ---------------------------------------------------------------------------

export const taskGoalTriggerSchema = z.discriminatedUnion("type", [
  z.object({ type: z.literal("immediate") }),
  z.object({
    type: z.literal("on_event"),
    eventTypes: z.array(z.string().min(1)).min(1),
  }),
  z.object({
    type: z.literal("on_tick"),
    everyTicks: z.number().int().positive(),
  }),
  z.object({
    type: z.literal("on_blackboard_change"),
    blackboardRegion: z.string().min(1),
    blackboardKey: z.string().min(1).optional(),
    minRevision: z.number().int().nonnegative().optional(),
  }),
]);

// ---------------------------------------------------------------------------
// TaskGoal schema
// ---------------------------------------------------------------------------

export const taskGoalSchema = z.object({
  taskGoalId: z.string().min(1),
  parentGlobalGoalId: z.string().min(1),
  kind: z.enum(["action", "milestone"]).optional(),
  parentTaskGoalId: z.string().min(1).optional(),
  coordinationGroupId: z.string().min(1).optional(),
  executionMode: z.enum(["sequential", "parallel"]).optional(),
  maxConcurrency: z.number().int().positive().max(100).optional(),
  completionPolicy: z.enum(["all", "any"]).optional(),
  supersedesTaskGoalId: z.string().min(1).optional(),
  attemptNo: z.number().int().positive().optional(),
  physicalAttemptNo: z.number().int().positive().optional(),
  contribution: z.string().min(1).optional(),
  decompositionStatus: z.enum(["open", "sealed"]).optional(),
  scope: factionRunScopeSchema.optional(),
  ownerAgentId: z.string().min(1),
  group: z.string().min(1).optional(),
  authorityLevel: authorityLevelSchema,
  state: taskGoalStateSchema,
  objective: z.string().min(1),
  executorId: z.string().default(""),
  executorParams: z.record(z.string(), z.unknown()).default({}),
  preconditions: z.record(z.string(), z.unknown()).default({}),
  successCriteria: z.record(z.string(), z.unknown()).default({}),
  dependsOn: z.array(z.string().min(1)).default([]),
  priority: z.number().int().default(50),
  trigger: taskGoalTriggerSchema,
  createdAtTick: z.number().int().nonnegative(),
  updatedAtTick: z.number().int().nonnegative(),
  lastAttemptTick: z.number().int().nonnegative().optional(),
  failureReason: z.string().optional(),
  escalationTaskId: z.string().optional(),
  sourceAgentRunId: z.string().min(1),
  revision: z.number().int().nonnegative(),
});

// ---------------------------------------------------------------------------
// TaskGoalPatch (discriminated union)
// ---------------------------------------------------------------------------

export const taskGoalPatchSchema = z.discriminatedUnion("op", [
  z.object({
    op: z.literal("create"),
    taskGoalId: z.string().min(1),
    parentGlobalGoalId: z.string().min(1),
    kind: z.enum(["action", "milestone"]).optional(),
    parentTaskGoalId: z.string().min(1).optional(),
    coordinationGroupId: z.string().min(1).optional(),
    executionMode: z.enum(["sequential", "parallel"]).optional(),
    maxConcurrency: z.number().int().positive().max(100).optional(),
    completionPolicy: z.enum(["all", "any"]).optional(),
    supersedesTaskGoalId: z.string().min(1).optional(),
    attemptNo: z.number().int().positive().optional(),
    physicalAttemptNo: z.number().int().positive().optional(),
    contribution: z.string().min(1).optional(),
    decompositionStatus: z.enum(["open", "sealed"]).optional(),
    ownerAgentId: z.string().min(1),
    group: z.string().min(1).optional(),
    authorityLevel: authorityLevelSchema,
    objective: z.string().min(1),
    executorId: z.string().default(""),
    executorParams: z.record(z.string(), z.unknown()).default({}),
    preconditions: z.record(z.string(), z.unknown()).default({}),
    successCriteria: z.record(z.string(), z.unknown()).default({}),
    dependsOn: z.array(z.string().min(1)).default([]),
    priority: z.number().int().default(50),
    trigger: taskGoalTriggerSchema,
    sourceAgentRunId: z.string().min(1),
    reason: z.string().min(1),
  }),
  z.object({
    op: z.literal("update"),
    taskGoalId: z.string().min(1),
    expectedRevision: z.number().int().nonnegative(),
    changes: z.object({
      objective: z.string().min(1).optional(),
      decompositionStatus: z.enum(["open", "sealed"]).optional(),
      maxConcurrency: z.number().int().positive().max(100).optional(),
      executorId: z.string().min(1).optional(),
      executorParams: z.record(z.string(), z.unknown()).optional(),
      preconditions: z.record(z.string(), z.unknown()).optional(),
      successCriteria: z.record(z.string(), z.unknown()).optional(),
      dependsOn: z.array(z.string().min(1)).optional(),
      priority: z.number().int().optional(),
      trigger: taskGoalTriggerSchema.optional(),
    }).refine(
      (value) => Object.keys(value).length > 0,
      { message: "At least one change field must be provided" },
    ),
    sourceAgentRunId: z.string().min(1),
    reason: z.string().min(1),
  }),
  z.object({
    op: z.literal("cancel"),
    taskGoalId: z.string().min(1),
    expectedRevision: z.number().int().nonnegative(),
    sourceAgentRunId: z.string().min(1),
    reason: z.string().min(1),
  }),
]);

// ---------------------------------------------------------------------------
// State transition table
// ---------------------------------------------------------------------------

export const ALLOWED_TRANSITIONS: Record<TaskGoalState, TaskGoalState[]> = {
  proposed: ["validating"],
  validating: ["validated", "waiting_approval", "queued", "blocked", "escalated"],
  validated: ["dispatch_planned", "waiting_approval", "ready_to_dispatch", "queued", "blocked", "escalated"],
  dispatch_planned: ["waiting_approval", "ready_to_dispatch", "replan_required", "failed", "blocked"],
  waiting_approval: ["validating", "validated", "dispatch_planned", "ready_to_dispatch", "waiting_engine_ack", "waiting_launch_confirmation", "waiting_projectile_outcome", "waiting_engine_feedback", "feedback_received", "outcome_evaluated", "manual_required", "queued", "assigned", "executing", "replanning", "replan_required", "blocked", "failed", "cancelled", "escalated"],
  ready_to_dispatch: ["waiting_engine_ack", "replan_required", "failed"],
  waiting_engine_ack: ["waiting_launch_confirmation", "waiting_projectile_outcome", "waiting_engine_feedback", "succeeded", "failed", "replan_required", "manual_required"],
  waiting_launch_confirmation: ["waiting_projectile_outcome", "waiting_engine_feedback", "succeeded", "failed", "replan_required", "manual_required"],
  waiting_projectile_outcome: ["waiting_engine_feedback", "feedback_received", "succeeded", "failed", "replan_required", "manual_required"],
  waiting_engine_feedback: ["feedback_received", "succeeded", "failed", "replan_required", "manual_required"],
  feedback_received: ["outcome_evaluated", "succeeded", "failed", "replan_required", "manual_required"],
  outcome_evaluated: ["succeeded", "failed", "replan_required", "manual_required"],
  manual_required: ["waiting_approval", "replanning", "cancelled", "escalated"],
  queued: ["assigned"],
  assigned: ["executing"],
  executing: ["succeeded", "failed"],
  succeeded: [], // terminal
  blocked: ["replanning"],
  failed: ["replanning"],
  replanning: ["queued", "validating"],
  replan_required: ["replanning", "validated", "dispatch_planned", "queued", "succeeded", "failed", "escalated"],
  cancelled: [], // terminal
  escalated: [], // stays until human action
};

export function isStateTransitionAllowed(from: TaskGoalState, to: TaskGoalState): boolean {
  return (ALLOWED_TRANSITIONS[from] ?? []).includes(to);
}

// ---------------------------------------------------------------------------
// Types
// ---------------------------------------------------------------------------

export type TaskGoalState = z.infer<typeof taskGoalStateSchema>;
export type TaskGoalTrigger = z.infer<typeof taskGoalTriggerSchema>;
export type TaskGoal = z.infer<typeof taskGoalSchema>;
export type TaskGoalPatch = z.infer<typeof taskGoalPatchSchema>;

export type TaskGoalApplyResult =
  | { ok: true; taskGoal: TaskGoal; graphRevision: number }
  | { ok: false; code: string; reason: string; graphRevision: number };

export interface TaskGoalValidationResult {
  ok: boolean;
  errors: Array<{ code: string; message: string; path: string[] }>;
}
