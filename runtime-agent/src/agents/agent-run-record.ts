import type { AuthorityLevel } from "./agent-contract.js";
import type { TaskGoalPatch } from "../runtime/task-goal-types.js";
import type { AgentGlobalGoalConclusion } from "../runtime/global-goal-report.js";

// ---------------------------------------------------------------------------
// AgentRunRecord
// ---------------------------------------------------------------------------

export interface AgentRunRecord {
  agentRunId: string;
  parentRunId?: string;
  agentId: string;
  authorityLevel: AuthorityLevel;
  trigger: {
    type:
      | "global_goal"
      | "global_goal_closure"
      | "event"
      | "world_event"
      | "task_goal_failed"
      | "task_goal_blocked"
      | "approval_returned"
      | "executor_catalog_changed";
    id: string;
    globalGoalId?: string;
    subscriptionId?: string;
    eventIds?: string[];
    eventTypes?: string[];
    entityIds?: string[];
    semanticKeys?: string[];
    dedupeKey?: string;
  };
  input: {
    worldSnapshotHash: string;
    eventCursor?: string;
    taskGoalGraphRevision: number;
    executorCatalogVersion: string;
    agentContractHash: string;
    summary?: {
      missionGoalId?: string;
      globalGoalId?: string;
      snapshotRef?: string;
      visiblePlatforms: number;
      visibleTargets: number;
      visibleCurrentTargets?: number;
      visibleTerminalTargets?: number;
      visibleTracks: number;
      visibleEvents: number;
      visibleTaskGoals: number;
      availableExecutors: number;
      worldStatePolicy: string[];
      eventPolicy: string[];
    };
  };
  output: {
    patches: TaskGoalPatch[];
    notes: string[];
    conclusion?: AgentGlobalGoalConclusion;
    planning?: {
      mode: "candidate_plan";
      status: "compiled" | "no_batch" | "rejected";
      planningSnapshotId: string;
      planId?: string;
      decision?: string;
      targetCandidateCount: number;
      executorCandidateCount: number;
      uniqueExecutorResourceCount?: number;
      assignmentCount: number;
      compiledPatchCount: number;
      repairAttempts?: number;
      reason?: string;
      recoveryDisposition?: {
        decision: string;
        requiredTaskGoalIds: string[];
        assignedTaskGoalIds: string[];
        satisfiedTaskGoalIds: string[];
        waitingTaskGoalIds: string[];
        unachievableTaskGoalIds: string[];
      };
    };
  };
  status: "running" | "completed" | "failed" | "cancelled";
  startedAt: string;
  completedAt?: string;
  error?: string;
}
