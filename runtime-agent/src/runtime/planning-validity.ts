import { createHash } from "node:crypto";
import { z } from "zod";

import type { AgentContract } from "../agents/agent-contract.js";
import type { ExecutorCatalogEntry } from "./executor-catalog.js";
import {
  isPlannerInternalExecutor,
  normalizeTaskGoalExecutorParams,
} from "./task-goal-executor-params.js";
import {
  isEngineResolvedLocationRequirement,
  isTargetResolvedAction,
} from "./lavic-location-params.js";
import {
  executorDisplayLabel,
  executorDistanceToTarget,
  executorTargetCompatibility,
  type ExecutorMissionRole,
  type ExecutorTargetCompatibility,
} from "./executor-target-compatibility.js";
import type { TaskGoal, TaskGoalPatch } from "./task-goal-types.js";
import { projectCurrentTargets } from "./current-target-view.js";

const TERMINAL_VALUES = new Set([
  "terminal",
  "removed",
  "destroyed",
  "disabled",
  "invalid",
  "dead",
]);
const DEFAULT_MAX_ATTEMPTS = 3;
const MAX_ASSIGNMENTS_PER_PLAN = 12;
const MAX_EXECUTORS_PER_TARGET = 3;
const DEFAULT_TARGET_EFFECTS = ["destroyed", "disabled", "invalid"];

const ACTION_IN_FLIGHT_STATES = new Set([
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
  "replanning",
]);

const ONE_SHOT_CONSUMING_STATES = new Set([
  "waiting_engine_ack",
  "waiting_launch_confirmation",
  "waiting_projectile_outcome",
  "waiting_engine_feedback",
  "feedback_received",
  "outcome_evaluated",
  "executing",
  "succeeded",
  "failed",
  "replan_required",
  "escalated",
]);

const RECOVERABLE_STATES = new Set([
  "failed",
  "replan_required",
  "cancelled",
  "escalated",
]);

export const planProposalSchema = z.object({
  decision: z.enum([
    "create_batch",
    "wait_for_event",
    "goal_satisfied",
    "goal_unachievable",
  ]),
  objective: z.string().trim().min(1).max(1200).optional(),
  executionMode: z.enum(["parallel", "sequential"]).default("parallel"),
  maxConcurrency: z.number().int().positive().max(MAX_ASSIGNMENTS_PER_PLAN).default(1),
  completionPolicy: z.enum(["all", "any"]).default("all"),
  assignments: z.array(z.object({
    targetCandidateId: z.string().min(1),
    executorCandidateId: z.string().min(1),
    priority: z.number().int().min(0).max(100).default(50),
    reason: z.string().trim().min(1).max(800),
  })).max(MAX_ASSIGNMENTS_PER_PLAN).default([]),
  deferredTargets: z.array(z.object({
    targetCandidateId: z.string().min(1),
    reason: z.string().trim().min(1).max(800),
  })).max(32).default([]),
  waitFor: z.enum([
    "target_discovery",
    "stage_gate_effect",
    "executor_available",
    "active_action_outcome",
    "world_state_change",
  ]).optional(),
  reason: z.string().trim().min(1).max(1200).optional(),
}).superRefine((value, context) => {
  if (value.decision === "create_batch" && value.assignments.length === 0) {
    context.addIssue({
      code: "custom",
      message: "create_batch requires at least one assignment",
      path: ["assignments"],
    });
  }
  if (value.decision !== "create_batch" && value.assignments.length > 0) {
    context.addIssue({
      code: "custom",
      message: `${value.decision} cannot contain assignments`,
      path: ["assignments"],
    });
  }
  if (value.completionPolicy === "any" && value.assignments.length > 1) {
    context.addIssue({
      code: "custom",
      message: "multi-target batches require completionPolicy=all",
      path: ["completionPolicy"],
    });
  }
  if (value.decision === "wait_for_event" && !value.waitFor) {
    context.addIssue({
      code: "custom",
      message: "wait_for_event requires waitFor",
      path: ["waitFor"],
    });
  }
});

export type PlanProposal = z.infer<typeof planProposalSchema>;

export type PlanningTargetState =
  | "eligible"
  | "recovery_required"
  | "in_flight"
  | "already_satisfied"
  | "ineligible";

export interface PlanningTargetCandidate {
  candidateId: string;
  targetId: string;
  canonicalTargetId: string;
  targetRole: string;
  targetName?: string;
  identityStatus: string;
  affiliation: string;
  discoveryStatus: string;
  confirmed: boolean;
  trackId?: string;
  sourceAgentId?: string;
  lastUpdateTick?: number;
  distanceMeters?: number;
  planningState: PlanningTargetState;
  reasonCode?: string;
  activeTaskGoalId?: string;
  recoveryFromTaskGoalId?: string;
  previousAttemptCount: number;
  usedExecutorIds: string[];
}

export interface PlanningExecutorCandidate {
  candidateId: string;
  targetCandidateId: string;
  executorId: string;
  executorInstanceId: string;
  engineAction: string;
  method: string;
  executorLabel: string;
  agentType?: string;
  executorRole: ExecutorMissionRole;
  compatibilityScore: number;
  compatibilityReason: string;
  distanceMeters?: number;
  resourceKey: string;
  normalizedParams: Record<string, unknown>;
  successCriteria: Record<string, unknown>;
  recoveryBranch: boolean;
}

export interface PlanningCandidateSet {
  planningSnapshotId: string;
  worldSnapshotHash: string;
  graphRevision: number;
  executorCatalogVersion: string;
  targets: PlanningTargetCandidate[];
  executors: PlanningExecutorCandidate[];
  /** Failed leaves that this planning turn must explicitly disposition. */
  requiredRecoveryTaskGoalIds: string[];
  diagnostics: {
    observedTargetCount: number;
    terminalTargetCount: number;
    eligibleTargetCount: number;
    recoveryTargetCount: number;
    excludedTargetCount: number;
    stageGateBlockedCount: number;
    executorOptionCount: number;
    uniqueExecutorResourceCount: number;
    blockingReasons: Record<string, number>;
  };
}

export interface CompiledPlanProposal {
  planId: string;
  patches: TaskGoalPatch[];
  assignmentCount: number;
  recoveryDisposition: {
    decision: PlanProposal["decision"];
    requiredTaskGoalIds: string[];
    assignedTaskGoalIds: string[];
    satisfiedTaskGoalIds: string[];
    waitingTaskGoalIds: string[];
    unachievableTaskGoalIds: string[];
  };
}

export interface PlanningCompileContext {
  proposal: PlanProposal;
  candidates: PlanningCandidateSet;
  agent: AgentContract;
  agentRunId: string;
  globalGoalId: string;
}

export function buildPlanningCandidateSet(input: {
  worldStateSummary?: Record<string, unknown>;
  visibleTaskGoals: TaskGoal[];
  availableExecutors: ExecutorCatalogEntry[];
  worldSnapshotHash: string;
  graphRevision: number;
  executorCatalogVersion: string;
  maxAttempts?: number;
  maxExecutorsPerTarget?: number;
  requiredRecoveryTaskGoalIds?: string[];
  deferredRecoveryTaskGoalIds?: string[];
}): PlanningCandidateSet {
  const world = input.worldStateSummary ?? {};
  const maxAttempts = Math.max(1, input.maxAttempts ?? DEFAULT_MAX_ATTEMPTS);
  const maxExecutorsPerTarget = Math.max(1, input.maxExecutorsPerTarget ?? MAX_EXECUTORS_PER_TARGET);
  const currentTargets = projectCurrentTargets(world);
  const hasAuthoritativeCurrentTargets = Array.isArray(world.currentTargets);
  const currentTargetIds = new Set(currentTargets.flatMap(exactTargetIdentifiers));
  const rawTerminalRows = [
    ...recordArray(world.terminalTargets),
    ...recordArray(world.targets).filter(isTerminalEvidence),
  ];
  const terminalRows = hasAuthoritativeCurrentTargets
    ? rawTerminalRows.filter((row) =>
        !exactTargetIdentifiers(row).some((id) => currentTargetIds.has(id))
      )
    : rawTerminalRows;
  const targetRows = hasAuthoritativeCurrentTargets
    ? [...currentTargets, ...terminalRows]
    : [
        ...recordArray(world.targets),
        ...recordArray(world.tracks),
        ...currentTargets,
      ];
  const terminalIds = new Set(terminalRows.flatMap(exactTargetIdentifiers));
  const pendingStageGates = input.visibleTaskGoals.filter(isPendingStageGate);
  const deferredRecoveryIds = new Set(input.deferredRecoveryTaskGoalIds ?? []);
  const requiredRecoveryIds = new Set(input.requiredRecoveryTaskGoalIds ?? []);
  const facts = mergeTargetFacts(targetRows);
  const leafGoals = uniqueBy([
    ...latestActionLeaves(input.visibleTaskGoals),
    ...input.visibleTaskGoals.filter((goal) =>
      (goal.kind ?? "action") === "action" && requiredRecoveryIds.has(goal.taskGoalId)
    ),
  ], (goal) => goal.taskGoalId);
  const goalsByTarget = new Map<string, TaskGoal[]>();
  for (const goal of leafGoals) {
    const targetId = taskGoalTargetId(goal);
    if (!targetId) continue;
    const key = normalizeId(targetId);
    goalsByTarget.set(key, [...(goalsByTarget.get(key) ?? []), goal]);
  }

  const targets: PlanningTargetCandidate[] = [];
  for (const fact of facts) {
    const targetId = firstString(
      fact.targetId,
      fact.canonicalTargetId,
      fact.semanticId,
    );
    if (!targetId) continue;
    const aliases = exactTargetIdentifiers(fact);
    const canonicalTargetId = firstString(fact.canonicalTargetId, fact.semanticId, targetId)!;
    const relatedGoals = uniqueBy(
      aliases.flatMap((id) => goalsByTarget.get(id) ?? []),
      (goal) => goal.taskGoalId,
    );
    const succeeded = relatedGoals.find((goal) => goal.state === "succeeded");
    const inFlight = relatedGoals.find((goal) => ACTION_IN_FLIGHT_STATES.has(goal.state));
    const recoverableGoals = [...relatedGoals]
      .filter((goal) => RECOVERABLE_STATES.has(goal.state))
      .sort((left, right) => (right.attemptNo ?? 1) - (left.attemptNo ?? 1));
    const recoverable = recoverableGoals.find((goal) => requiredRecoveryIds.has(goal.taskGoalId)) ??
      recoverableGoals[0];
    const attemptCount = Math.max(0, ...relatedGoals.map((goal) => goal.attemptNo ?? 1));
    const terminal = aliases.some((id) => terminalIds.has(id)) || isTerminalEvidence(fact) || Boolean(succeeded);
    const identityStatus = String(fact.identityStatus ?? "unknown").trim().toLowerCase();
    const affiliation = String(fact.affiliation ?? "unknown").trim().toLowerCase();
    const discoveryStatus = String(fact.discoveryStatus ?? fact.status ?? "unknown").trim().toLowerCase();
    const confirmed = fact.confirmed === true || discoveryStatus === "stable" || discoveryStatus === "confirmed";
    const current = aliases.some((id) => currentTargetIds.has(id));
    let planningState: PlanningTargetState = "eligible";
    let reasonCode: string | undefined;

    if (terminal) {
      planningState = "already_satisfied";
      reasonCode = "authoritative_terminal_evidence";
    } else if (inFlight) {
      planningState = "in_flight";
      reasonCode = "active_leaf_action";
    } else if (affiliation !== "opposing") {
      planningState = "ineligible";
      reasonCode = affiliation === "friendly" ? "friendly_target" : "affiliation_unresolved";
    } else if (identityStatus !== "resolved") {
      planningState = "ineligible";
      reasonCode = "identity_unresolved";
    } else if (!confirmed) {
      planningState = "ineligible";
      reasonCode = "target_not_stable";
    } else if (!current) {
      planningState = "ineligible";
      reasonCode = "target_not_current";
    } else if (pendingStageGates.length > 0) {
      planningState = "ineligible";
      reasonCode = "stage_gate_pending";
    } else if (recoverable && deferredRecoveryIds.has(recoverable.taskGoalId)) {
      planningState = "ineligible";
      reasonCode = "recovery_waiting_event";
    } else if (recoverable && attemptCount >= maxAttempts) {
      planningState = "recovery_required";
      reasonCode = "retry_budget_exhausted";
    } else if (recoverable) {
      planningState = "ineligible";
      reasonCode = "deterministic_replan_pending";
    }

    const target: PlanningTargetCandidate = {
      candidateId: `target:${targetId}`,
      targetId,
      canonicalTargetId,
      targetRole: String(fact.targetRole ?? "unknown"),
      targetName: firstString(fact.targetName, fact.displayName, fact.agentNameI18n, fact.agentName),
      identityStatus,
      affiliation,
      discoveryStatus,
      confirmed,
      trackId: firstString(fact.trackId, String(fact.id ?? "").startsWith("runtime-track-") ? fact.id : undefined),
      sourceAgentId: firstString(fact.sourceAgentId, fact.detectedBy, fact.observedBy),
      lastUpdateTick: finiteNumber(fact.lastUpdateTick ?? fact.lastSeenTick),
      distanceMeters: targetDistanceMeters(fact),
      planningState,
      reasonCode,
      activeTaskGoalId: inFlight?.taskGoalId,
      // Keep the exact failed leaf association even when current evidence has
      // made the target terminal or temporarily ineligible.  The compiler
      // needs this to prove that a recovery run dispositioned its trigger.
      recoveryFromTaskGoalId: recoverable?.taskGoalId,
      previousAttemptCount: attemptCount,
      usedExecutorIds: relatedGoals.map((goal) => goal.executorId).filter(Boolean),
    };
    targets.push(target);
  }

  const resourceByExecutorId = new Map(input.availableExecutors.map((entry) => [
    entry.executorId,
    executorResourceKey(entry),
  ]));
  const occupiedResources = new Set(
    leafGoals
      .filter((goal) => ACTION_IN_FLIGHT_STATES.has(goal.state))
      .map((goal) => resourceByExecutorId.get(goal.executorId) ?? executorResourceKeyFromId(goal.executorId)),
  );
  const executorById = new Map(input.availableExecutors.map((entry) => [entry.executorId, entry]));
  const consumedOneShotResources = new Set(
    input.visibleTaskGoals
      .filter((goal) =>
        (goal.kind ?? "action") === "action" && ONE_SHOT_CONSUMING_STATES.has(goal.state)
      )
      .flatMap((goal) => {
        const entry = executorById.get(goal.executorId);
        return entry && isOneShotExecutor(entry) ? [executorResourceKey(entry)] : [];
      }),
  );
  const executors: PlanningExecutorCandidate[] = [];
  for (const target of targets.filter((candidate) =>
    candidate.planningState === "eligible" || candidate.planningState === "recovery_required"
  )) {
    const options = input.availableExecutors
      .filter((entry) => entry.availability === "available")
      .filter((entry) => !isPlannerInternalExecutor(entry))
      .filter((entry) => isTargetResolvedAction(entry.engineAction))
      .filter(executorAcceptsTargetId)
      .filter((entry) => {
        const resourceKey = executorResourceKey(entry);
        return !occupiedResources.has(resourceKey) && !consumedOneShotResources.has(resourceKey);
      })
      .filter((entry) => target.planningState !== "recovery_required" || !target.usedExecutorIds.includes(entry.executorId))
      .map((entry) => ({
        entry,
        compatibility: executorTargetCompatibility(target.targetRole, entry),
        distanceMeters: executorDistanceToTarget(entry, target.targetId, world),
      }))
      .filter((option) => option.compatibility.compatible)
      .sort(compareExecutorCandidates)
      .slice(0, maxExecutorsPerTarget);
    for (const option of options) {
      const { entry, compatibility } = option;
      const normalizedParams = normalizeTaskGoalExecutorParams({ targetId: target.targetId }, {
        executorId: entry.executorId,
        catalogExecutor: entry,
      });
      if (!executorRequiredParamsResolved(entry, normalizedParams)) continue;
      executors.push({
        candidateId: `option:${target.targetId}:${executorInstanceId(entry)}:${entry.engineAction}`,
        targetCandidateId: target.candidateId,
        executorId: entry.executorId,
        executorInstanceId: executorInstanceId(entry),
        engineAction: entry.engineAction,
        method: entry.name ?? entry.description ?? entry.engineAction,
        executorLabel: executorDisplayLabel(entry),
        agentType: entry.agentType,
        executorRole: compatibility.executorRole,
        compatibilityScore: compatibility.score,
        compatibilityReason: compatibility.reason,
        distanceMeters: option.distanceMeters,
        resourceKey: executorResourceKey(entry),
        normalizedParams,
        successCriteria: isRecord(entry.contract?.successCriteria)
          ? structuredClone(entry.contract.successCriteria)
          : {},
        recoveryBranch: target.planningState === "recovery_required",
      });
    }
  }

  const terminalTargetCount = targets.filter((target) => target.planningState === "already_satisfied").length;
  const eligibleTargetCount = targets.filter((target) => target.planningState === "eligible").length;
  const recoveryTargetCount = targets.filter((target) => target.planningState === "recovery_required").length;
  return {
    planningSnapshotId: `ps_${digest({
      worldSnapshotHash: input.worldSnapshotHash,
      graphRevision: input.graphRevision,
      executorCatalogVersion: input.executorCatalogVersion,
      requiredRecoveryTaskGoalIds: uniqueStrings(input.requiredRecoveryTaskGoalIds ?? []),
      deferredRecoveryTaskGoalIds: uniqueStrings(input.deferredRecoveryTaskGoalIds ?? []),
      targets: targets.map((target) => [target.targetId, target.planningState]),
      executors: executors.map((executor) => executor.candidateId),
    }).slice(0, 20)}`,
    worldSnapshotHash: input.worldSnapshotHash,
    graphRevision: input.graphRevision,
    executorCatalogVersion: input.executorCatalogVersion,
    requiredRecoveryTaskGoalIds: uniqueStrings(input.requiredRecoveryTaskGoalIds ?? []),
    targets,
    executors,
    diagnostics: {
      observedTargetCount: targets.length,
      terminalTargetCount,
      eligibleTargetCount,
      recoveryTargetCount,
      excludedTargetCount: targets.length - eligibleTargetCount - recoveryTargetCount,
      stageGateBlockedCount: targets.filter((target) => target.reasonCode === "stage_gate_pending").length,
      executorOptionCount: executors.length,
      uniqueExecutorResourceCount: new Set(executors.map((executor) => executor.resourceKey)).size,
      blockingReasons: targets.reduce<Record<string, number>>((counts, target) => {
        if (target.reasonCode) counts[target.reasonCode] = (counts[target.reasonCode] ?? 0) + 1;
        return counts;
      }, {}),
    },
  };
}

export function planningCandidatePromptView(candidates: PlanningCandidateSet): Record<string, unknown> {
  const selectable = candidates.targets.filter((target) =>
    target.planningState === "eligible" || target.planningState === "recovery_required"
  );
  return {
    planningSnapshotId: candidates.planningSnapshotId,
    graphRevision: candidates.graphRevision,
    catalogVersion: candidates.executorCatalogVersion,
    requiredRecoveryTaskGoalIds: candidates.requiredRecoveryTaskGoalIds,
    diagnostics: candidates.diagnostics,
    targets: selectable.map((target) => compactDefined({
      candidateId: target.candidateId,
      targetId: target.targetId,
      targetRole: target.targetRole,
      targetName: target.targetName,
      state: target.planningState,
      trackId: target.trackId,
      sourceAgentId: target.sourceAgentId,
      lastUpdateTick: target.lastUpdateTick,
      distanceMeters: target.distanceMeters,
      previousAttemptCount: target.previousAttemptCount || undefined,
      recoveryFromTaskGoalId: target.recoveryFromTaskGoalId,
    })),
    executorOptions: candidates.executors.map((executor) => ({
      candidateId: executor.candidateId,
      targetCandidateId: executor.targetCandidateId,
      executorInstanceId: executor.executorInstanceId,
      executorLabel: executor.executorLabel,
      agentType: executor.agentType,
      executorRole: executor.executorRole,
      action: executor.engineAction,
      method: executor.method,
      compatibilityReason: executor.compatibilityReason,
      distanceMeters: executor.distanceMeters,
      recoveryBranch: executor.recoveryBranch,
    })),
  };
}

export function compilePlanProposal(input: PlanningCompileContext): CompiledPlanProposal {
  const { proposal, candidates, agent, agentRunId, globalGoalId } = input;
  const planId = `plan_${digest({ agentRunId, proposal }).slice(0, 20)}`;
  const requiredRecoveryTargets = candidates.requiredRecoveryTaskGoalIds.map((taskGoalId) => ({
    taskGoalId,
    target: candidates.targets.find((target) => target.recoveryFromTaskGoalId === taskGoalId),
  }));
  const selectedTargetCandidateIds = new Set(proposal.assignments.map((assignment) =>
    assignment.targetCandidateId
  ));
  if (proposal.decision === "create_batch") {
    for (const required of requiredRecoveryTargets) {
      if (required.target?.planningState === "already_satisfied") continue;
      if (!required.target) {
        throw new Error(`planning_required_recovery_target_missing:${required.taskGoalId}`);
      }
      if (required.target.planningState !== "recovery_required") {
        throw new Error(
          `planning_required_recovery_target_not_actionable:${required.taskGoalId}:${required.target.reasonCode ?? required.target.planningState}`,
        );
      }
      if (!selectedTargetCandidateIds.has(required.target.candidateId)) {
        throw new Error(`planning_required_recovery_target_omitted:${required.taskGoalId}`);
      }
    }
  }
  if (proposal.decision === "goal_satisfied" && requiredRecoveryTargets.some((required) =>
    required.target?.planningState !== "already_satisfied"
  )) {
    throw new Error("planning_recovery_goal_satisfied_without_terminal_evidence");
  }
  if (proposal.decision === "wait_for_event") {
    const executableRequiredTarget = requiredRecoveryTargets.find((required) =>
      required.target?.planningState === "recovery_required" &&
      candidates.executors.some((executor) => executor.targetCandidateId === required.target?.candidateId)
    );
    if (executableRequiredTarget) {
      throw new Error(`planning_recovery_wait_with_available_executor:${executableRequiredTarget.taskGoalId}`);
    }
    const executableTarget = candidates.targets.find((target) =>
      ["eligible", "recovery_required"].includes(target.planningState) &&
      candidates.executors.some((executor) => executor.targetCandidateId === target.candidateId)
    );
    if (executableTarget) {
      throw new Error(`planning_wait_with_available_executor:${executableTarget.targetId}`);
    }
  }
  if (proposal.decision === "goal_satisfied" && candidates.targets.some(isUnresolvedPlanningTarget)) {
    throw new Error("planning_goal_satisfied_conflicts_with_unresolved_targets");
  }
  const recoveryDisposition = {
    decision: proposal.decision,
    requiredTaskGoalIds: candidates.requiredRecoveryTaskGoalIds,
    assignedTaskGoalIds: requiredRecoveryTargets
      .filter((required) => required.target && selectedTargetCandidateIds.has(required.target.candidateId))
      .map((required) => required.taskGoalId),
    satisfiedTaskGoalIds: proposal.decision === "goal_satisfied"
      ? candidates.requiredRecoveryTaskGoalIds
      : requiredRecoveryTargets
        .filter((required) => required.target?.planningState === "already_satisfied")
        .map((required) => required.taskGoalId),
    waitingTaskGoalIds: proposal.decision === "wait_for_event"
      ? candidates.requiredRecoveryTaskGoalIds
      : [],
    unachievableTaskGoalIds: proposal.decision === "goal_unachievable"
      ? candidates.requiredRecoveryTaskGoalIds
      : [],
  };
  if (proposal.decision !== "create_batch") {
    return {
      planId,
      patches: [],
      assignmentCount: 0,
      recoveryDisposition,
    };
  }

  const targetMap = new Map(candidates.targets.map((target) => [target.candidateId, target]));
  const executorMap = new Map(candidates.executors.map((executor) => [executor.candidateId, executor]));
  const targetIds = new Set<string>();
  const resourceKeys = new Set<string>();
  const selected = proposal.assignments.map((assignment) => {
    const target = targetMap.get(assignment.targetCandidateId);
    if (!target || !["eligible", "recovery_required"].includes(target.planningState)) {
      throw new Error(`planning_target_candidate_invalid:${assignment.targetCandidateId}`);
    }
    const canonicalTargetId = normalizeId(target.canonicalTargetId);
    if (targetIds.has(canonicalTargetId)) {
      throw new Error(`planning_target_duplicate:${target.targetId}`);
    }
    targetIds.add(canonicalTargetId);
    const executor = executorMap.get(assignment.executorCandidateId);
    if (!executor || executor.targetCandidateId !== target.candidateId) {
      throw new Error(`planning_executor_candidate_invalid:${assignment.executorCandidateId}`);
    }
    if (resourceKeys.has(executor.resourceKey)) {
      throw new Error(`planning_executor_resource_conflict:${executor.resourceKey}`);
    }
    resourceKeys.add(executor.resourceKey);
    return { assignment, target, executor };
  });

  for (const deferred of proposal.deferredTargets) {
    if (!targetMap.has(deferred.targetCandidateId)) {
      throw new Error(`planning_deferred_target_invalid:${deferred.targetCandidateId}`);
    }
  }

  const suffix = digest({ agentRunId, targets: selected.map((item) => item.target.targetId) }).slice(0, 10);
  const rootToken = safeToken(globalGoalId).slice(-36);
  const milestoneId = `tg-${rootToken}-batch-${suffix}`;
  const coordinationGroupId = `cg-${rootToken}-batch-${suffix}`;
  const actionIds = new Map(selected.map(({ target }) => [
    target.candidateId,
    `tg-${rootToken}-action-${safeToken(target.targetId).slice(-24)}-${suffix}`,
  ]));
  const manifest = selected.map(({ target }) => ({
    targetId: target.targetId,
    targetRole: target.targetRole,
    disposition: "action",
    actionTaskGoalId: actionIds.get(target.candidateId),
  }));
  const milestone: Extract<TaskGoalPatch, { op: "create" }> = {
    op: "create",
    taskGoalId: milestoneId,
    parentGlobalGoalId: globalGoalId,
    kind: "milestone",
    coordinationGroupId,
    executionMode: proposal.executionMode,
    maxConcurrency: Math.min(proposal.maxConcurrency, selected.length),
    completionPolicy: proposal.completionPolicy,
    decompositionStatus: "sealed",
    ownerAgentId: agent.agentId,
    group: agent.group,
    authorityLevel: agent.authorityLevel,
    objective: proposal.objective ?? `执行 ${selected.length} 个候选目标的本轮任务批次`,
    executorId: "",
    executorParams: {},
    preconditions: {},
    successCriteria: {
      planId,
      planningSnapshotId: candidates.planningSnapshotId,
      targetManifest: manifest,
    },
    dependsOn: [],
    priority: Math.max(...selected.map((item) => item.assignment.priority), 50),
    trigger: { type: "immediate" },
    sourceAgentRunId: agentRunId,
    reason: `compiled from constrained PlanProposal ${planId}`,
  };
  const actions: Array<Extract<TaskGoalPatch, { op: "create" }>> = selected.map(({ assignment, target, executor }) => {
    const targetRole = target.targetRole;
    const acceptedTargetEffects = stringArray(executor.successCriteria.acceptedTargetEffects);
    return {
      op: "create",
      taskGoalId: actionIds.get(target.candidateId)!,
      parentGlobalGoalId: globalGoalId,
      kind: "action",
      parentTaskGoalId: milestoneId,
      coordinationGroupId,
      ...(target.planningState === "recovery_required" && target.recoveryFromTaskGoalId
        ? { supersedesTaskGoalId: target.recoveryFromTaskGoalId, attemptNo: 1, physicalAttemptNo: 1 }
        : { attemptNo: 1, physicalAttemptNo: 1 }),
      ownerAgentId: agent.agentId,
      group: agent.group,
      authorityLevel: agent.authorityLevel,
      objective: `${executor.method}实例${executor.executorInstanceId}对目标${target.targetId}（${targetRole}）执行任务`,
      executorId: executor.executorId,
      executorParams: executor.normalizedParams,
      preconditions: compactDefined({
        confirmedTrackId: target.trackId,
        sourceAgentId: target.sourceAgentId,
        targetId: target.targetId,
        targetRole,
        confirmed: target.confirmed,
        identityStatus: target.identityStatus,
        affiliation: target.affiliation,
        discoveryStatus: target.discoveryStatus,
        planningSnapshotId: candidates.planningSnapshotId,
      }),
      successCriteria: {
        ...executor.successCriteria,
        targetId: target.targetId,
        targetRole,
        acceptedTargetEffects: acceptedTargetEffects.length > 0
          ? acceptedTargetEffects
          : DEFAULT_TARGET_EFFECTS,
        planId,
      },
      dependsOn: [],
      priority: assignment.priority,
      trigger: { type: "immediate" },
      sourceAgentRunId: agentRunId,
      reason: assignment.reason,
    };
  });

  return {
    planId,
    patches: [milestone, ...actions],
    assignmentCount: actions.length,
    recoveryDisposition,
  };
}

export function planProposalJsonSchema(): Record<string, unknown> {
  const { $schema: _schema, ...schema } = z.toJSONSchema(planProposalSchema);
  return { anyOf: [{ type: "null" }, schema] };
}

function mergeTargetFacts(rows: Array<Record<string, unknown>>): Array<Record<string, unknown>> {
  const groups: Array<{ identifiers: Set<string>; fact: Record<string, unknown> }> = [];
  for (const row of rows) {
    const identifiers = new Set(exactTargetIdentifiers(row));
    if (identifiers.size === 0) continue;
    const matching = groups.filter((group) =>
      [...identifiers].some((identifier) => group.identifiers.has(identifier))
    );
    let fact = { ...row };
    for (const group of matching) {
      for (const identifier of group.identifiers) identifiers.add(identifier);
      fact = mergeTargetFact(group.fact, fact);
    }
    for (const group of matching) groups.splice(groups.indexOf(group), 1);
    fact.targetAliases = uniqueStrings([
      ...identifiers,
      ...exactTargetIdentifiers(fact),
    ]);
    groups.push({ identifiers, fact });
  }
  return groups.map((group) => group.fact);
}

function mergeTargetFact(
  existing: Record<string, unknown>,
  incoming: Record<string, unknown>,
): Record<string, unknown> {
  const merged = targetFactScore(incoming) >= targetFactScore(existing)
    ? { ...existing, ...incoming }
    : { ...incoming, ...existing };
  // Target records are loaded before track records. Preserve their exact
  // engine target reference while still taking fresher identity/track fields.
  const targetId = firstString(existing.targetId, incoming.targetId);
  const canonicalTargetId = firstString(existing.canonicalTargetId, incoming.canonicalTargetId);
  return {
    ...merged,
    ...(targetId ? { targetId } : {}),
    ...(canonicalTargetId ? { canonicalTargetId } : {}),
  };
}

function targetFactScore(row: Record<string, unknown>): number {
  return Number(row.identityStatus === "resolved") * 1_000_000 +
    Number(row.confirmed === true || row.discoveryStatus === "stable") * 100_000 +
    (finiteNumber(row.lastUpdateTick ?? row.lastSeenTick ?? row.observedAt) ?? 0);
}

function latestActionLeaves(goals: TaskGoal[]): TaskGoal[] {
  const superseded = new Set(goals
    .map((goal) => goal.supersedesTaskGoalId)
    .filter((value): value is string => Boolean(value)));
  return goals.filter((goal) => (goal.kind ?? "action") === "action" && !superseded.has(goal.taskGoalId));
}

function taskGoalTargetId(goal: TaskGoal): string | undefined {
  return firstString(
    goal.executorParams.targetId,
    goal.executorParams.target_id,
    goal.successCriteria.targetId,
    goal.preconditions.targetId,
  );
}

function isStageGate(goal: TaskGoal): boolean {
  return goal.kind === "milestone" && isRecord(goal.successCriteria.stageGate);
}

function isPendingStageGate(goal: TaskGoal): boolean {
  return isStageGate(goal) && goal.state !== "succeeded" && goal.state !== "cancelled";
}

function isUnresolvedPlanningTarget(target: PlanningTargetCandidate): boolean {
  return ["eligible", "recovery_required", "in_flight"].includes(target.planningState) ||
    target.reasonCode === "stage_gate_pending" ||
    target.reasonCode === "deterministic_replan_pending";
}

/**
 * Runtime planning correlates only authoritative entity identities.  V1
 * targetAliases may contain a model keyword, an AGENTKEY shared by every copy
 * of a template, or sibling instance ids.  Treating those values as entity
 * equality leaks terminal state and retry lineage across distinct targets.
 */
function exactTargetIdentifiers(row: Record<string, unknown>): string[] {
  return uniqueStrings([
    row.targetId,
    row.canonicalTargetId,
    row.semanticId,
    row.fireSourceId,
  ].map((value) => firstString(value)).filter((value): value is string => Boolean(value)))
    .map(normalizeId);
}

function isTerminalEvidence(row: Record<string, unknown>): boolean {
  return [row.discoveryStatus, row.engineStatus, row.effectState, row.effect, row.status, row.state]
    .map((value) => String(value ?? "").trim().toLowerCase())
    .some((value) => TERMINAL_VALUES.has(value));
}

function executorAcceptsTargetId(entry: ExecutorCatalogEntry): boolean {
  const schema = entry.paramSchema ?? {};
  const properties = isRecord(schema.properties) ? schema.properties : {};
  if (Object.keys(properties).some((key) => normalizeId(key) === "targetid")) return true;
  const contract = entry.contract as unknown as Record<string, unknown> | undefined;
  const refs = Array.isArray(contract?.entityReferences) ? contract.entityReferences : [];
  return refs.some((ref) => isRecord(ref) && normalizeId(String(ref.path ?? "")) === "targetid");
}

function executorRequiredParamsResolved(
  entry: ExecutorCatalogEntry,
  params: Record<string, unknown>,
): boolean {
  const required = Array.isArray(entry.paramSchema.required)
    ? entry.paramSchema.required.filter((value): value is string => typeof value === "string")
    : [];
  return required.every((field) => {
    if (isEngineResolvedLocationRequirement({ entry, field, params })) return true;
    const value = params[field];
    return value !== undefined && value !== null && value !== "";
  });
}

function executorInstanceId(entry: ExecutorCatalogEntry): string {
  return firstString(
    entry.instanceSelector.instanceId,
    entry.instanceSelector.engineAgentId,
    entry.agentInstanceId,
    entry.agentId,
  ) ?? entry.executorId;
}

function executorResourceKey(entry: ExecutorCatalogEntry): string {
  return entry.resourceBindingPolicy === "none"
    ? `executor:${entry.executorId}`
    : `instance:${executorInstanceId(entry)}`;
}

function executorResourceKeyFromId(executorId: string): string {
  const match = /^exec\.agent\.([^.]+)\./.exec(executorId);
  return match?.[1] ? `instance:${match[1]}` : `executor:${executorId}`;
}

function isOneShotExecutor(entry: ExecutorCatalogEntry): boolean {
  return entry.invocationKind === "one_shot" ||
    entry.contract?.invocation.kind === "one_shot" ||
    entry.contract?.invocation.maxInvocations === 1;
}

function compareExecutorCandidates(
  left: { entry: ExecutorCatalogEntry; compatibility: ExecutorTargetCompatibility; distanceMeters?: number },
  right: { entry: ExecutorCatalogEntry; compatibility: ExecutorTargetCompatibility; distanceMeters?: number },
): number {
  const compatibility = right.compatibility.score - left.compatibility.score;
  if (compatibility !== 0) return compatibility;
  const leftDistance = left.distanceMeters ?? Number.POSITIVE_INFINITY;
  const rightDistance = right.distanceMeters ?? Number.POSITIVE_INFINITY;
  if (leftDistance !== rightDistance) return leftDistance - rightDistance;
  const action = left.entry.engineAction.localeCompare(right.entry.engineAction);
  if (action !== 0) return action;
  return executorInstanceId(left.entry).localeCompare(executorInstanceId(right.entry)) ||
    left.entry.executorId.localeCompare(right.entry.executorId);
}

function targetDistanceMeters(row: Record<string, unknown>): number | undefined {
  const distance = isRecord(row.distance) ? row.distance : undefined;
  const value = finiteNumber(
    row.distanceMeters ?? row.distanceM ?? distance?.meters ?? distance?.distanceMeters ?? row.distance,
  );
  return value !== undefined && value >= 0 ? value : undefined;
}

function compactDefined(input: Record<string, unknown>): Record<string, unknown> {
  return Object.fromEntries(Object.entries(input).filter(([, value]) => value !== undefined));
}

function recordArray(value: unknown): Array<Record<string, unknown>> {
  return Array.isArray(value)
    ? value.filter((entry): entry is Record<string, unknown> => isRecord(entry))
    : [];
}

function isRecord(value: unknown): value is Record<string, unknown> {
  return Boolean(value && typeof value === "object" && !Array.isArray(value));
}

function firstString(...values: unknown[]): string | undefined {
  return values.map((value) => typeof value === "string" ? value.trim() : "").find(Boolean);
}

function finiteNumber(value: unknown): number | undefined {
  const number = Number(value);
  return Number.isFinite(number) ? number : undefined;
}

function normalizeId(value: string): string {
  return value.trim().toLowerCase().replace(/[^a-z0-9]+/g, "");
}

function safeToken(value: string): string {
  return value.trim().replace(/[^a-zA-Z0-9_-]+/g, "-").replace(/^-+|-+$/g, "") || "goal";
}

function uniqueStrings(values: string[]): string[] {
  return [...new Set(values.filter(Boolean))];
}

function stringArray(value: unknown): string[] {
  return Array.isArray(value)
    ? value.filter((entry): entry is string => typeof entry === "string" && entry.length > 0)
    : [];
}

function uniqueBy<T>(values: T[], key: (value: T) => string): T[] {
  const seen = new Set<string>();
  return values.filter((value) => {
    const id = key(value);
    if (seen.has(id)) return false;
    seen.add(id);
    return true;
  });
}

function digest(value: unknown): string {
  return createHash("sha256").update(JSON.stringify(value)).digest("hex");
}
