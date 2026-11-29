import type { TaskGoalGraph } from "./task-goal-graph.js";
import type { TaskGoal, TaskGoalState } from "./task-goal-types.js";

const IN_FLIGHT_STATES = new Set<TaskGoalState>([
  "dispatch_planned",
  "ready_to_dispatch",
  "waiting_engine_ack",
  "waiting_launch_confirmation",
  "waiting_projectile_outcome",
  "waiting_engine_feedback",
  "feedback_received",
  "executing",
]);

export interface CoordinationAdmission {
  allowed: boolean;
  groupId?: string;
  limit?: number;
  active: number;
}

export function taskGoalCoordinationAdmission(
  graph: TaskGoalGraph,
  goal: TaskGoal,
): CoordinationAdmission {
  const membership = coordinationMembership(graph, goal);
  if (!membership.groupId || !membership.limit) return { allowed: true, groupId: membership.groupId, active: 0 };
  const active = graph.list().filter((candidate) => {
    const candidateMembership = coordinationMembership(graph, candidate);
    return candidateMembership.groupId === membership.groupId && IN_FLIGHT_STATES.has(candidate.state);
  }).length;
  return {
    allowed: active < membership.limit,
    groupId: membership.groupId,
    limit: membership.limit,
    active,
  };
}

function coordinationMembership(
  graph: TaskGoalGraph,
  goal: TaskGoal,
): { groupId?: string; limit?: number } {
  const parent = goal.parentTaskGoalId ? graph.get(goal.parentTaskGoalId) : undefined;
  const groupId = goal.coordinationGroupId ??
    (parent?.executionMode ? parent.coordinationGroupId ?? parent.taskGoalId : undefined);
  const limit = parent?.executionMode === "sequential" ? 1 : parent?.maxConcurrency;
  return { groupId, limit };
}
