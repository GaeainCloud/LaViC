import type { AgentContract } from "../agents/agent-contract.js";
import type {
  AgentLoopInput,
  AgentLoopResult,
  AgentLoopRunner,
} from "../agents/agent-loop-runner.js";
import type { LoadedScenario } from "../schemas/runtime.js";
import { TaskGoalGraph } from "./task-goal-graph.js";
import { ExecutorCatalogStore, type ExecutorCatalogEntry } from "./executor-catalog.js";
import { PermissionArbiter } from "./permission-arbiter.js";
import { TaskGoalValidator } from "./task-goal-validator.js";
import { SessionJournal } from "./session-journal.js";
import { AgentOrchestrator } from "./agent-orchestrator.js";
import type {
  AgentOrchestratorConfig,
  AgentPatchApplyOutcome,
  TaskGoalApprovalRecord,
} from "./agent-orchestrator.js";
import {
  DEFAULT_EVENT_ROUTER_CONFIG,
  EventRouter,
  type EventRouterConfig,
} from "./event-router.js";
import type { ApprovalTaskClient } from "./approval-task-client.js";
import type { FastExecutorRegistry } from "./fast-executor.js";
import type { TaskGoal, TaskGoalPatch, TaskGoalState } from "./task-goal-types.js";
import type {
  AgentGlobalGoalConclusion,
  GlobalGoalExecutionReport,
} from "./global-goal-report.js";
import type { TodoItem, TodoState } from "./todo-types.js";
import {
  loadTaskGoalAutomationConfig,
  type DeterministicAssignmentPolicy,
  type TaskGoalCleanupRule,
} from "./deterministic-assignment.js";
import { TemporalEvidenceLedger } from "./temporal-evidence-ledger.js";
import {
  isWaitingConfiguredStageGate,
  milestoneStageGateEvidence,
  normalizeTaskGoalStageGateDependencies,
  normalizeTaskGoalStageGateSource,
  suppressionStageGateBindingIssue,
  taskGoalStageGateBlocker,
  type TaskGoalStageGate,
  type TaskGoalStageGateBlocker,
} from "./task-goal-stage-gate.js";
import {
  isPlannerInternalExecutor,
  normalizeTargetBoundWeaponExecutor,
  normalizeTaskGoalPatchExecutorParams,
} from "./task-goal-executor-params.js";
import { isTargetResolvedAction } from "./lavic-location-params.js";
import {
  executorDistanceToTarget,
  executorMissionRole,
  executorTargetCompatibility,
  type ExecutorTargetCompatibility,
} from "./executor-target-compatibility.js";
import { currentTargetId, projectCurrentTargets } from "./current-target-view.js";
import { buildPlanningCandidateSet } from "./planning-validity.js";

// ---------------------------------------------------------------------------
// TaskGoalRuntimeConfig
// ---------------------------------------------------------------------------

export interface TaskGoalRuntimeConfig {
  enabled: boolean;
  mode: "shadow" | "active";
  decisionIntervalTicks?: number;
  maxDecisionIntervalTicks?: number;
  decisionBackoffMultiplier?: number;
  maxDeterministicReplans?: number;
  globalPlanningEnabled?: boolean;
  autoCompleteGlobalGoalOnChildSuccess?: boolean;
  eventDriven?: Partial<EventRouterConfig>;
  stageGates?: TaskGoalStageGate[];
}

export interface ResolvedTaskGoalRuntimeConfig {
  enabled: boolean;
  mode: "shadow" | "active";
  decisionIntervalTicks: number;
  maxDecisionIntervalTicks: number;
  decisionBackoffMultiplier: number;
  maxDeterministicReplans: number;
  globalPlanningEnabled: boolean;
  autoCompleteGlobalGoalOnChildSuccess: boolean;
  eventDriven: EventRouterConfig;
  stageGates: TaskGoalStageGate[];
}

export const DEFAULT_TASKGOAL_CONFIG: ResolvedTaskGoalRuntimeConfig = {
  enabled: false,
  mode: "shadow",
  decisionIntervalTicks: 5,
  maxDecisionIntervalTicks: 160,
  decisionBackoffMultiplier: 2,
  maxDeterministicReplans: 2,
  globalPlanningEnabled: true,
  autoCompleteGlobalGoalOnChildSuccess: true,
  eventDriven: {
    ...DEFAULT_EVENT_ROUTER_CONFIG,
    enabled: false,
  },
  stageGates: [],
};

const ACTION_STATES_THAT_PAUSE_GLOBAL_PLANNING = new Set<TaskGoalState>([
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

// Compatibility fallback for legacy executor catalogs that do not yet expose
// target-effect criteria. New target-resolved executors are classified by
// engine action or contract instead of their display text.
const LEGACY_DESTRUCTIVE_ACTION_HINT = /weapon|missile|bomb|attack|strike|anti.?radiation|导弹|炸弹|打击|发射/;

const COMMAND_IN_FLIGHT_ACTION_STATES = new Set<TaskGoalState>([
  "dispatch_planned",
  "ready_to_dispatch",
  "waiting_engine_ack",
  "waiting_launch_confirmation",
  "waiting_projectile_outcome",
  "waiting_engine_feedback",
  "feedback_received",
  "outcome_evaluated",
  "queued",
  "assigned",
  "executing",
]);

const MAX_REPLAN_MODEL_RUNS_WITHOUT_DISPOSITION = 2;
const MAX_REPLAN_MODEL_DEFERRALS = 2;
const REPLAN_WAKE_EVENT_TYPES = new Set([
  "target_detected",
  "target_removed",
  "target_destroyed",
  "target_disabled",
  "target_effect_changed",
  "resource_changed",
  "executor_unavailable",
  "command_failed",
  "command_rejected",
  "suppression_established",
  "suppression_lost",
]);

export type GlobalGoalState = "active" | "succeeded" | "failed" | "cancelled";

export interface GlobalGoal {
  globalGoalId: string;
  objective: string;
  state: GlobalGoalState;
  source: "workspace" | "manual";
  createdAtTick: number;
  updatedAtTick: number;
  planId?: string;
  executionReport?: GlobalGoalExecutionReport;
}

export interface GlobalPlanningOpportunity {
  globalGoalId: string;
  targetCandidateCount: number;
  executorOptionCount: number;
  uniqueExecutorResourceCount: number;
  actionable: boolean;
  fingerprint: string;
  evaluatedAtTick: number;
}

export interface TaskGoalRuntimeTickInput {
  recordSig: string;
  tickId: number;
  worldSnapshotHash: string;
  eventCursor?: string;
  executorRegistry?: FastExecutorRegistry;
  worldStateSummary?: Record<string, unknown>;
  /** Full faction-visible compact evidence, never truncated for LLM context. */
  stageGateEvidenceState?: Record<string, unknown>;
  recentEvents?: Array<Record<string, unknown>>;
  sessionMemory?: string;
  planningEnabled?: boolean;
  forceGlobalPlanning?: boolean;
}

// ---------------------------------------------------------------------------
// TaskGoalRuntime — encapsulates the v2 TaskGoal runtime
// ---------------------------------------------------------------------------

export class TaskGoalRuntime {
  readonly config: ResolvedTaskGoalRuntimeConfig;
  readonly graph: TaskGoalGraph;
  readonly catalog: ExecutorCatalogStore;
  readonly arbiter: PermissionArbiter;
  readonly journal: SessionJournal;
  readonly eventRouter: EventRouter;
  readonly temporalEvidenceLedger: TemporalEvidenceLedger;
  orchestrator?: AgentOrchestrator;

  #contracts: AgentContract[] = [];
  #globalGoals: Map<string, GlobalGoal> = new Map();
  #lastDecisionTickByGlobalGoal = new Map<string, number>();
  #decisionIntervalByGlobalGoal = new Map<string, number>();
  #lastPlanningGraphRevisionByGlobalGoal = new Map<string, number>();
  #globalPlanningWakeGoalIds = new Set<string>();
  #lastClosureFingerprintByGlobalGoal = new Map<string, string>();
  #lastNoopPlanningRevisionByGlobalGoal = new Map<string, number>();
  #lastReplanWakeRevisionByTaskGoal = new Map<string, number>();
  #coalescedReplanGoalIdsByTrigger = new Map<string, string[]>();
  #failedReplanRunRetryIds = new Set<string>();
  #failedReplanModelAttemptsByTaskGoal = new Map<string, number>();
  #replanEscalationReasons = new Map<string, string>();
  #deferredReplanGoalIds = new Set<string>();
  #deferredReplanSinceTick = new Map<string, number>();
  #replanModelDeferralsByTaskGoal = new Map<string, number>();
  #lastWaitingExecutorFingerprintByTaskGoal = new Map<string, string>();
  #failedGlobalPlanningRetryByGoal = new Map<string, {
    graphRevision: number;
    attempts: number;
    catalogVersion: string;
  }>();
  #consumedGlobalPlanningEventIds = new Set<string>();
  #planningOpportunityByGlobalGoal = new Map<string, GlobalPlanningOpportunity>();
  #lastPlanningOpportunityFingerprintByGlobalGoal = new Map<string, string>();
  #actionableIdleSinceTickByGlobalGoal = new Map<string, number>();
  #lastActionableIdleWakeFingerprintByGlobalGoal = new Map<string, string>();
  #executorCatalogSignature?: string;
  #pendingRuntimeEvents: Array<Record<string, unknown>> = [];
  #assignmentPolicies: DeterministicAssignmentPolicy[] = [];
  #cleanupRules: TaskGoalCleanupRule[] = [];
  #cancellationReasons = new Map<string, string>();
  #lastStageGateBindingIssueByTaskGoal = new Map<string, {
    code: string;
    reason: string;
    targetId?: string;
  }>();
  #lastWorldStateSummary?: Record<string, unknown>;
  #lastWorldSnapshotHash?: string;

  constructor(config: TaskGoalRuntimeConfig) {
    const eventDrivenConfig: EventRouterConfig = {
      ...DEFAULT_TASKGOAL_CONFIG.eventDriven,
      ...(config.eventDriven ?? {}),
      enabled: config.eventDriven?.enabled ?? DEFAULT_TASKGOAL_CONFIG.eventDriven.enabled,
    };
    this.config = {
      ...DEFAULT_TASKGOAL_CONFIG,
      ...config,
      decisionIntervalTicks: Math.max(1, config.decisionIntervalTicks ?? DEFAULT_TASKGOAL_CONFIG.decisionIntervalTicks ?? 5),
      maxDecisionIntervalTicks: Math.max(
        config.decisionIntervalTicks ?? DEFAULT_TASKGOAL_CONFIG.decisionIntervalTicks,
        config.maxDecisionIntervalTicks ?? DEFAULT_TASKGOAL_CONFIG.maxDecisionIntervalTicks,
      ),
      decisionBackoffMultiplier: Math.max(
        1,
        config.decisionBackoffMultiplier ?? DEFAULT_TASKGOAL_CONFIG.decisionBackoffMultiplier,
      ),
      maxDeterministicReplans: Math.max(
        0,
        Math.floor(config.maxDeterministicReplans ?? DEFAULT_TASKGOAL_CONFIG.maxDeterministicReplans),
      ),
      globalPlanningEnabled: config.globalPlanningEnabled ?? DEFAULT_TASKGOAL_CONFIG.globalPlanningEnabled,
      autoCompleteGlobalGoalOnChildSuccess:
        config.autoCompleteGlobalGoalOnChildSuccess ??
        (eventDrivenConfig.enabled ? false : DEFAULT_TASKGOAL_CONFIG.autoCompleteGlobalGoalOnChildSuccess),
      eventDriven: eventDrivenConfig,
      stageGates: structuredClone(config.stageGates ?? DEFAULT_TASKGOAL_CONFIG.stageGates),
    };
    this.graph = new TaskGoalGraph();
    this.catalog = new ExecutorCatalogStore();
    this.arbiter = new PermissionArbiter();
    this.journal = new SessionJournal();
    this.eventRouter = new EventRouter(this.config.eventDriven);
    this.temporalEvidenceLedger = new TemporalEvidenceLedger();
  }

  get contracts(): AgentContract[] {
    return this.#contracts;
  }

  /** Load AgentContract list without replacing existing workspace loader */
  setContracts(contracts: AgentContract[]): void {
    this.#contracts = contracts;
  }

  get globalGoals(): GlobalGoal[] {
    return Array.from(this.#globalGoals.values());
  }

  initializeGlobalGoalsFromScenario(scenario: LoadedScenario, tickId = 0): GlobalGoal[] {
    const automation = loadTaskGoalAutomationConfig(scenario);
    this.#assignmentPolicies = automation.assignmentPolicies;
    this.#cleanupRules = automation.cleanupRules;
    const plan = scenario.plans?.[0];
    const planData = plan?.data ?? {};
    const planId = this.#nonEmptyString(planData.planId) ?? plan?.name ?? scenario.recordSig;
    const objective = this.#objectiveText(planData.objective) ??
      this.#nonEmptyString(planData.title) ??
      this.#nonEmptyString(planData.name) ??
      plan?.body.split("\n").find((line) => line.trim().length > 0)?.trim() ??
      `Runtime mission ${scenario.recordSig}`;

    return [
      this.ensureGlobalGoal({
        globalGoalId: planId,
        objective,
        source: "workspace",
        tickId,
        planId,
      }),
    ];
  }

  ensureGlobalGoal(input: {
    globalGoalId: string;
    objective: string;
    source: GlobalGoal["source"];
    tickId: number;
    planId?: string;
  }): GlobalGoal {
    const existing = this.#globalGoals.get(input.globalGoalId);
    if (existing) {
      return existing;
    }
    const globalGoal: GlobalGoal = {
      globalGoalId: input.globalGoalId,
      objective: input.objective,
      state: "active",
      source: input.source,
      createdAtTick: input.tickId,
      updatedAtTick: input.tickId,
      planId: input.planId,
    };
    this.#globalGoals.set(globalGoal.globalGoalId, globalGoal);
    this.journal.append({ type: "global_goal.created", globalGoal });
    return globalGoal;
  }

  setOperatorGlobalGoal(objective: string, tickId: number): GlobalGoal {
    const text = objective.trim();
    if (!text) throw new Error("final goal objective is required");
    const current = [...this.#globalGoals.values()][0];
    if (!current) throw new Error("global goal is not initialized");
    if (this.graph.list().length && current.objective !== text)
      throw new Error("final goal cannot change after TaskGoals have been generated; stop and restart the session");
    if (current.objective === text && current.source === "manual") return current;
    const next: GlobalGoal = {
      ...current,
      objective: text,
      source: "manual",
      state: "active",
      updatedAtTick: tickId,
      executionReport: undefined,
    };
    this.#globalGoals.set(current.globalGoalId, next);
    this.journal.append({ type: "global_goal.updated", before: current, after: next, reason: "operator_input" });
    return next;
  }

  initializeOrchestrator(
    approvalClient: ApprovalTaskClient,
    loopRunner: AgentLoopRunner,
    audit?: AgentOrchestratorConfig["audit"],
  ): void {
    const validator = new TaskGoalValidator(this.catalog, {
      stageGates: this.config.stageGates,
      maxDeterministicReplans: this.config.maxDeterministicReplans,
    });
    const orchConfig: AgentOrchestratorConfig = {
      contracts: this.#contracts,
      catalog: this.catalog,
      graph: this.graph,
      journal: this.journal,
      arbiter: this.arbiter,
      validator,
      approvalClient,
      loopRunner,
      audit,
      assignmentPolicies: this.#assignmentPolicies,
      sameTargetRetryLimit: this.config.maxDeterministicReplans + 1,
      normalizePatch: (patch, goals, context) =>
        this.#normalizeDestructiveActionOutcome(
          normalizeTaskGoalStageGateDependencies(
            normalizeTaskGoalStageGateSource(
              patch,
              context.stageGateEvidenceState ?? context.worldStateSummary,
              goals,
            ),
            goals,
            this.config.stageGates,
          ),
          context.worldStateSummary,
          context.reservedExecutorIds,
        ),
      applyConclusion: (agent, result, input) => {
        this.#applyGlobalGoalConclusion(agent, result.conclusion, input);
      },
      onRunCompleted: (agent, result, input) => {
        if (input.trigger.type === "global_goal_closure") {
          if (result.conclusion) return;
          result.patches = [];
          result.record.output.patches = [];
          this.#completeGlobalGoalFromRuntimeEvidence(
            input.trigger.id,
            input,
            result.record.status === "completed"
              ? "supervisor closure returned without a conclusion"
              : `supervisor closure failed: ${result.record.error ?? "unknown error"}`,
          );
          return;
        }
        if (
          input.trigger.type === "global_goal" &&
          agent.authorityLevel !== "supervisor" &&
          result.record.status === "completed" &&
          result.patches.length === 0 &&
          !result.conclusion
        ) {
          this.#lastNoopPlanningRevisionByGlobalGoal.set(
            input.trigger.id,
            input.taskGoalGraphRevision,
          );
        }
      },
      onRunApplied: (_agent, result, input, outcome) => {
        if (input.trigger.type === "task_goal_failed") {
          this.#finalizeReplanModelRun(result, input, outcome);
        }
        if (input.trigger.type === "global_goal") {
          this.#finalizeGlobalPlanningRun(_agent, result, input, outcome);
        }
      },
      mode: this.config.mode,
    };
    this.orchestrator = new AgentOrchestrator(orchConfig);
  }

  #normalizeDestructiveActionOutcome(
    patch: import("./task-goal-types.js").TaskGoalPatch,
    worldStateSummary?: Record<string, unknown>,
    reservedExecutorIds: string[] = [],
  ): import("./task-goal-types.js").TaskGoalPatch {
    const normalizedPatch = normalizeTargetBoundWeaponExecutor(patch, this.catalog.all());
    const executablePatch = this.#rebindUnavailablePlannedExecutor(
      normalizedPatch,
      worldStateSummary,
      reservedExecutorIds,
    );
    if (executablePatch.op !== "create" || (executablePatch.kind ?? "action") !== "action") {
      return executablePatch;
    }
    const targetId = this.#nonEmptyString(
      executablePatch.executorParams.targetId ?? executablePatch.executorParams.target_id,
    );
    if (!targetId) return executablePatch;
    const targets = Array.isArray(worldStateSummary?.targets)
      ? worldStateSummary.targets.filter((value): value is Record<string, unknown> =>
          Boolean(value && typeof value === "object" && !Array.isArray(value))
        )
      : [];
    const target = targets.find((candidate) =>
      [candidate.targetId, candidate.id, candidate.canonicalTargetId]
        .some((value) => String(value ?? "") === targetId)
    );
    const targetRole = this.#nonEmptyString(target?.targetRole);
    if (!targetRole) return executablePatch;
    const executor = this.catalog.get(executablePatch.executorId);
    const contractEffects = this.#nonEmptyStrings(executor?.contract?.successCriteria.acceptedTargetEffects);
    const signature = [
      executor?.engineAction,
      executor?.name,
      executor?.description,
      executor?.agentType,
      executor?.agentName,
      executablePatch.objective,
    ].map((value) => String(value ?? "").toLowerCase()).join(" ");
    const destructiveAction = isTargetResolvedAction(executor?.engineAction) ||
      contractEffects.length > 0 ||
      LEGACY_DESTRUCTIVE_ACTION_HINT.test(signature);
    if (!destructiveAction) {
      return executablePatch;
    }
    const patchEffects = this.#nonEmptyStrings(executablePatch.successCriteria.acceptedTargetEffects);
    return {
      ...executablePatch,
      successCriteria: {
        ...executablePatch.successCriteria,
        targetId,
        targetRole,
        acceptedTargetEffects: patchEffects.length > 0
          ? patchEffects
          : contractEffects.length > 0
            ? contractEffects
            : ["destroyed", "disabled", "invalid"],
      },
    };
  }

  #rebindUnavailablePlannedExecutor(
    patch: TaskGoalPatch,
    worldStateSummary: Record<string, unknown> | undefined,
    reservedExecutorIds: string[],
  ): TaskGoalPatch {
    if (patch.op !== "create" || (patch.kind ?? "action") !== "action") return patch;
    if (this.catalog.getAvailable(patch.executorId)) return patch;

    const targetId = this.#nonEmptyString(
      patch.executorParams.targetId ?? patch.executorParams.target_id ??
      patch.successCriteria.targetId ?? patch.preconditions.targetId,
    );
    const selected = this.catalog.get(patch.executorId);
    const engineAction = selected?.engineAction ?? this.#engineActionFromExecutorId(patch.executorId);
    if (!targetId || !engineAction || !isTargetResolvedAction(engineAction)) return patch;

    const targetRole = this.#nonEmptyString(
      patch.preconditions.targetRole ?? patch.successCriteria.targetRole,
    ) ?? this.#targetRoleFromWorld(targetId, worldStateSummary);
    const reservedResources = new Set(reservedExecutorIds.map((executorId) => {
      const entry = this.catalog.get(executorId);
      return entry ? this.#executorResourceKey(entry) : this.#executorResourceKeyFromId(executorId);
    }));
    const occupiedResources = new Set(this.graph.list()
      .filter((goal) =>
        (goal.kind ?? "action") === "action" &&
        ACTION_STATES_THAT_PAUSE_GLOBAL_PLANNING.has(goal.state)
      )
      .map((goal) => {
        const entry = this.catalog.get(goal.executorId);
        return entry ? this.#executorResourceKey(entry) : this.#executorResourceKeyFromId(goal.executorId);
      }));
    const consumedOneShotResources = this.#consumedOneShotResources();
    const candidates = this.catalog.all()
      .filter((entry) => entry.availability === "available")
      .filter((entry) => entry.engineAction.toLowerCase() === engineAction.toLowerCase())
      .filter((entry) => !isPlannerInternalExecutor(entry))
      .filter((entry) => {
        const resource = this.#executorResourceKey(entry);
        return !reservedResources.has(resource) &&
          !occupiedResources.has(resource) &&
          !consumedOneShotResources.has(resource);
      })
      .map((entry) => ({
        entry,
        compatibility: executorTargetCompatibility(targetRole, entry),
        distanceMeters: executorDistanceToTarget(entry, targetId, worldStateSummary),
      }))
      .filter((candidate) => candidate.compatibility.compatible)
      .sort((left, right) =>
        right.compatibility.score - left.compatibility.score ||
        (left.distanceMeters ?? Number.POSITIVE_INFINITY) -
          (right.distanceMeters ?? Number.POSITIVE_INFINITY) ||
        left.entry.executorId.localeCompare(right.entry.executorId)
      );
    const replacement = candidates[0]?.entry;
    if (!replacement) return patch;

    const rebound = normalizeTaskGoalPatchExecutorParams({
      ...patch,
      executorId: replacement.executorId,
      executorParams: { ...patch.executorParams, targetId },
      reason: `${patch.reason}; commit-time executor rebound from ${patch.executorId} to ${replacement.executorId}`,
    }, { catalogExecutor: replacement });
    this.journal.append({
      type: "plan.executor.rebound",
      agentRunId: patch.sourceAgentRunId,
      taskGoalId: patch.taskGoalId,
      targetId,
      previousExecutorId: patch.executorId,
      executorId: replacement.executorId,
      catalogVersion: this.catalog.version(),
      reason: selected
        ? `selected executor became ${selected.availability} before commit`
        : "selected executor disappeared from the live catalog before commit",
    });
    return rebound;
  }

  #targetRoleFromWorld(
    targetId: string,
    worldStateSummary?: Record<string, unknown>,
  ): string | undefined {
    for (const collection of [worldStateSummary?.targets, worldStateSummary?.tracks]) {
      if (!Array.isArray(collection)) continue;
      const target = collection.find((value) => {
        if (!value || typeof value !== "object" || Array.isArray(value)) return false;
        const row = value as Record<string, unknown>;
        return [row.targetId, row.canonicalTargetId, row.semanticId, row.id]
          .some((candidate) => String(candidate ?? "") === targetId);
      }) as Record<string, unknown> | undefined;
      const role = this.#nonEmptyString(target?.targetRole);
      if (role) return role;
    }
    return undefined;
  }

  #consumedOneShotResources(): Set<string> {
    const consumedStates = new Set<TaskGoalState>([
      "waiting_engine_ack",
      "waiting_launch_confirmation",
      "waiting_projectile_outcome",
      "waiting_engine_feedback",
      "feedback_received",
      "outcome_evaluated",
      "succeeded",
      "failed",
      "replan_required",
      "escalated",
      "executing",
    ]);
    return new Set(this.graph.list().flatMap((goal) => {
      if ((goal.kind ?? "action") !== "action" || !consumedStates.has(goal.state)) return [];
      const entry = this.catalog.get(goal.executorId);
      if (!entry || !this.#isOneShotExecutor(entry)) return [];
      return [this.#executorResourceKey(entry)];
    }));
  }

  #isOneShotExecutor(entry: ExecutorCatalogEntry): boolean {
    return entry.invocationKind === "one_shot" ||
      entry.contract?.invocation.kind === "one_shot" ||
      entry.contract?.invocation.maxInvocations === 1;
  }

  #finalizeGlobalPlanningRun(
    agent: AgentContract,
    result: AgentLoopResult,
    input: AgentLoopInput,
    outcome: AgentPatchApplyOutcome,
  ): void {
    const goalId = input.trigger.id;
    const noPatchDecision = result.record.status === "completed" &&
      (result.patches.length === 0 || Boolean(result.conclusion));
    const committed = outcome.status === "committed" || outcome.status === "delegated";
    if (noPatchDecision || committed) {
      this.#failedGlobalPlanningRetryByGoal.delete(goalId);
      return;
    }

    const previous = this.#failedGlobalPlanningRetryByGoal.get(goalId);
    const attempts = previous?.graphRevision === input.taskGoalGraphRevision
      ? previous.attempts + 1
      : 1;
    this.#failedGlobalPlanningRetryByGoal.set(goalId, {
      graphRevision: input.taskGoalGraphRevision,
      attempts,
      catalogVersion: this.catalog.version(),
    });

    // Retry once immediately. Further attempts wait for a material catalog or
    // world-state wake, avoiding both permanent sleep and per-tick model calls.
    if (attempts !== 1) return;
    this.#globalPlanningWakeGoalIds.add(goalId);
    this.journal.append({
      type: "global_goal.planning_retry_scheduled",
      globalGoalId: goalId,
      agentId: agent.agentId,
      graphRevision: input.taskGoalGraphRevision,
      reason: outcome.reason ?? result.record.error ??
        `planning run ended with patch outcome ${outcome.status}`,
    });
  }

  /** Called once per tick to sync catalog, advance graph state and trigger planning */
  onTick(input: number | TaskGoalRuntimeTickInput): void {
    if (!this.config.enabled) return;
    const normalized: TaskGoalRuntimeTickInput = typeof input === "number"
      ? {
          recordSig: "unknown",
          tickId: input,
          worldSnapshotHash: `tick-${input}`,
        }
      : input;
    this.#lastWorldStateSummary = normalized.worldStateSummary;
    this.#lastWorldSnapshotHash = normalized.worldSnapshotHash;

    if (
      normalized.executorRegistry &&
      this.#shouldRefreshExecutorCatalog(normalized.executorRegistry)
    ) {
      this.catalog.refreshFromFastExecutorRegistry(
        normalized.executorRegistry,
        normalized.recordSig,
        normalized.tickId,
      );
      this.journal.append({
        type: "executor.catalog.refreshed",
        tickId: normalized.tickId,
        catalogVersion: this.catalog.version(),
        source: "runtime_fallback",
        executorCount: this.catalog.all().length,
      });
    }

    this.journal.append({
      type: "world.tick.synced",
      tickId: normalized.tickId,
      worldSnapshotHash: normalized.worldSnapshotHash,
      eventCursor: normalized.eventCursor,
    });

    this.#applyConfiguredCleanupRules(normalized.tickId);
    this.#promoteValidatingGoals(normalized);
    this.#processFailedActionReplans(normalized);
    this.#refreshGlobalGoalStates(normalized.tickId);
    if (normalized.planningEnabled !== false) {
      this.#maybeStartReplanEscalations(normalized);
      if (this.#maybeStartGlobalGoalClosure(normalized)) return;
      this.#maybeStartEventPlanningRuns(normalized);
      if (this.config.globalPlanningEnabled || normalized.forceGlobalPlanning) {
        this.#maybeStartPlanningRuns(normalized);
      }
    }
  }

  /** Reconcile authoritative execution outcomes before the active dispatcher
   * runs again in the same world tick. This lane is deterministic and never
   * starts an LLM planning run. */
  reconcileExecutionOutcomes(input: TaskGoalRuntimeTickInput): void {
    if (!this.config.enabled) return;
    this.#lastWorldStateSummary = input.worldStateSummary;
    this.#lastWorldSnapshotHash = input.worldSnapshotHash;
    this.#processFailedActionReplans(input);
    this.#promoteValidatingGoals(input);
    this.#refreshGlobalGoalStates(input.tickId);
  }

  syncTaskGoalsToTodos(input: {
    tickId: number;
    todos: TodoItem[];
    writeTodo: (todo: TodoItem) => void;
  }): void {
    if (!this.config.enabled) return;

    const todosByGoal = new Map(input.todos.map((todo) => [todo.goalId, todo]));
    for (const goal of this.graph.list()) {
      const todo = todosByGoal.get(goal.taskGoalId);
      if (goal.kind === "milestone") {
        // Milestones have no executor. They are completed only by structured
        // world evidence or child aggregation and must never enter the TODO
        // scheduler. Cancel artifacts written by older runtimes so they cannot
        // feed blocked/failed state back into the TaskGoal graph.
        if (todo && todo.state !== "cancelled") {
          input.writeTodo({
            ...todo,
            state: "cancelled",
            updatedAtTick: input.tickId,
            completedAtTick: input.tickId,
            blockedReason: "runtime milestone is evaluated from deterministic evidence and is not executable",
          });
        }
        continue;
      }
      if (goal.state === "cancelled" || goal.state === "succeeded") {
        const terminalTodo = todo;
        if (goal.state === "cancelled" && terminalTodo && terminalTodo.state !== "cancelled") {
          const cancellationReason = this.#cancellationReasons.get(goal.taskGoalId);
          input.writeTodo({
            ...terminalTodo,
            state: "cancelled",
            updatedAtTick: input.tickId,
            completedAtTick: input.tickId,
            blockedReason: cancellationReason ?? terminalTodo.blockedReason,
          });
        }
        continue;
      }
      if (todo) {
        this.#reflectTodoState(goal, todo, input.tickId);
        continue;
      }
      if (!["validating", "validated", "queued", "replanning"].includes(goal.state)) {
        continue;
      }
      if (this.stageGateBlocker(goal)) {
        continue;
      }
      if (!this.#dependenciesSatisfied(goal)) {
        if (this.#dependenciesTerminallyUnsatisfied(goal)) {
          this.#moveGoal(goal.taskGoalId, "blocked", input.tickId, "dependency terminal without success");
        }
        continue;
      }
      const ready = this.#moveGoal(goal.taskGoalId, "queued", input.tickId, "ready for executor dispatch");
      if (!ready || ready.state !== "queued") {
        continue;
      }
      const newTodo = this.#todoFromTaskGoal(ready, input.tickId);
      input.writeTodo(newTodo);
      this.#moveGoal(goal.taskGoalId, "assigned", input.tickId, "task goal bound to todo executor");
    }

    this.#refreshGlobalGoalStates(input.tickId);
  }

  #shouldRefreshExecutorCatalog(registry: FastExecutorRegistry): boolean {
    const signature = this.#executorRegistrySignature(registry);
    if (signature === this.#executorCatalogSignature) {
      return false;
    }
    this.#executorCatalogSignature = signature;
    return true;
  }

  #applyConfiguredCleanupRules(tickId: number): void {
    if (this.#cleanupRules.length === 0) return;
    for (const goal of this.graph.list()) {
      if (goal.state === "cancelled" || goal.state === "succeeded") continue;
      const rule = this.#cleanupRules.find((entry) =>
        entry.ownerAgentIds.includes(goal.ownerAgentId) ||
        entry.taskGoalIdPrefixes.some((prefix) => goal.taskGoalId.startsWith(prefix)),
      );
      if (!rule) continue;
      const result = this.graph.applyPatch({
        tickId,
        patch: {
          op: "cancel",
          taskGoalId: goal.taskGoalId,
          expectedRevision: goal.revision,
          sourceAgentRunId: `runtime-cleanup-${rule.id}`,
          reason: rule.reason,
        },
      });
      if (result.ok) {
        this.#cancellationReasons.set(goal.taskGoalId, rule.reason);
        this.journal.append({
          type: "task_goal.state.changed",
          before: goal,
          after: result.taskGoal,
          reason: rule.reason,
        });
      }
    }
  }

  #executorRegistrySignature(registry: FastExecutorRegistry): string {
    return JSON.stringify(
      registry.all()
        .map((executor) => ({
          executorId: executor.executorId,
          handlesGoalTypes: [...executor.handlesGoalTypes].sort(),
          handlesTodoTypes: [...(executor.handlesTodoTypes ?? executor.handlesGoalTypes)].sort(),
          runtimeBinding: executor.runtimeBinding
            ? {
                actionKeyword: executor.runtimeBinding.actionKeyword,
                actionName: executor.runtimeBinding.actionName,
                agentType: executor.runtimeBinding.agentType,
                dynamicKind: executor.runtimeBinding.dynamicKind,
                poiCmd: executor.runtimeBinding.poiCmd,
                paramsSchema: executor.runtimeBinding.paramsSchema ?? {},
              }
            : null,
        }))
        .sort((left, right) => left.executorId.localeCompare(right.executorId)),
    );
  }

  /** Expose state for session API */
  state(): {
    enabled: boolean;
    mode: string;
    decisionIntervalTicks: number;
    currentDecisionIntervalTicks: number;
    maxDeterministicReplans: number;
    contractCount: number;
    globalGoalCount: number;
    taskGoalCount: number;
    activeTaskGoalCount: number;
    executingTaskGoalCount: number;
    planningRequiredTaskGoalCount: number;
    waitingMilestoneCount: number;
    catalogVersion: string;
    catalogHealth: ReturnType<ExecutorCatalogStore["health"]>;
    executors: ReturnType<ExecutorCatalogStore["all"]>;
    graphRevision: number;
    eventRouter: ReturnType<EventRouter["state"]>;
    journalEventCount: number;
    temporalEvidence: ReturnType<TemporalEvidenceLedger["list"]>;
    approvals: TaskGoalApprovalRecord[];
    planningOpportunities: GlobalPlanningOpportunity[];
    globalGoals: GlobalGoal[];
    taskGoals: TaskGoal[];
  } {
    const taskGoals = this.graph.list();
    return {
      enabled: this.config.enabled,
      mode: this.config.mode,
      decisionIntervalTicks: this.config.decisionIntervalTicks,
      currentDecisionIntervalTicks: Math.max(
        this.config.decisionIntervalTicks,
        ...this.#decisionIntervalByGlobalGoal.values(),
      ),
      maxDeterministicReplans: this.config.maxDeterministicReplans,
      contractCount: this.#contracts.length,
      globalGoalCount: this.#globalGoals.size,
      taskGoalCount: taskGoals.length,
      activeTaskGoalCount: taskGoals.filter((goal) =>
        !["succeeded", "cancelled"].includes(goal.state),
      ).length,
      executingTaskGoalCount: taskGoals.filter((goal) =>
        (goal.kind ?? "action") === "action" && COMMAND_IN_FLIGHT_ACTION_STATES.has(goal.state)
      ).length,
      planningRequiredTaskGoalCount: taskGoals.filter((goal) =>
        (goal.kind ?? "action") === "action" &&
        ["replan_required", "failed", "blocked", "escalated", "manual_required"].includes(goal.state)
      ).length,
      waitingMilestoneCount: taskGoals.filter((goal) =>
        goal.kind === "milestone" && goal.state === "validating"
      ).length,
      catalogVersion: this.catalog.version(),
      catalogHealth: this.catalog.health(),
      executors: this.catalog.all(),
      graphRevision: this.graph.revision(),
      eventRouter: this.eventRouter.state(),
      journalEventCount: this.journal.events().length,
      temporalEvidence: this.temporalEvidenceLedger.list(),
      approvals: this.approvals(),
      planningOpportunities: [...this.#planningOpportunityByGlobalGoal.values()],
      globalGoals: this.globalGoals,
      taskGoals,
    };
  }

  /** Resolve mechanical retries before any planning agent is considered. */
  #processFailedActionReplans(input: TaskGoalRuntimeTickInput): void {
    const goals = this.graph.list();
    const supersededGoalIds = new Set(
      goals.map((goal) => goal.supersedesTaskGoalId).filter((value): value is string => Boolean(value)),
    );
    const evidence = input.stageGateEvidenceState ?? input.worldStateSummary;
    for (const snapshotGoal of goals) {
      if (
        (snapshotGoal.kind ?? "action") !== "action" ||
        supersededGoalIds.has(snapshotGoal.taskGoalId)
      ) continue;
      const goal = this.graph.get(snapshotGoal.taskGoalId);
      if (!goal || !["replan_required", "failed", "cancelled"].includes(goal.state)) continue;
      const parentGlobalGoal = this.#globalGoals.get(goal.parentGlobalGoalId);
      if (parentGlobalGoal && parentGlobalGoal.state !== "active") continue;

      if (this.#taskGoalTargetSatisfied(goal, evidence)) {
        const completed = this.graph.completeActionFromEvidence(goal.taskGoalId, input.tickId);
        if (completed.ok) {
          const reason = "authoritative world evidence already satisfies the failed action target";
          this.journal.append({ type: "task_goal.state.changed", before: goal, after: completed.taskGoal, reason });
          this.journal.append({
            type: "task_goal.replan.target_already_satisfied",
            taskGoalId: goal.taskGoalId,
            attemptNo: goal.attemptNo ?? 1,
            tickId: input.tickId,
            reason,
          });
          this.#clearReplanTracking(goal.taskGoalId);
        }
        continue;
      }
      if (goal.state === "cancelled") continue;

      const attemptNo = goal.attemptNo ?? 1;
      const physicalAttemptNo = goal.physicalAttemptNo ?? attemptNo;
      const consumedPhysicalAttempt = this.#failureConsumedPhysicalAttempt(goal);
      const physicalAttemptsSpent = Math.max(0, physicalAttemptNo - (consumedPhysicalAttempt ? 0 : 1));
      if (physicalAttemptsSpent > this.config.maxDeterministicReplans) {
        this.#queueReplanEscalation(
          goal,
          input.tickId,
          `deterministic retry budget exhausted after ${physicalAttemptsSpent} physical attempt(s) at lineage attempt ${attemptNo}; maximum physical attempts is ${this.config.maxDeterministicReplans + 1}`,
        );
        continue;
      }

      const selection = this.#deterministicReplanCandidates(goal, input.worldStateSummary);
      if (selection.candidates.length === 0) {
        if (selection.waiting) {
          const fingerprint = `${goal.revision}:${this.catalog.version()}:${selection.reason}`;
          if (this.#lastWaitingExecutorFingerprintByTaskGoal.get(goal.taskGoalId) !== fingerprint) {
            this.#lastWaitingExecutorFingerprintByTaskGoal.set(goal.taskGoalId, fingerprint);
            this.journal.append({
              type: "task_goal.replan.waiting_executor",
              taskGoalId: goal.taskGoalId,
              attemptNo,
              tickId: input.tickId,
              reason: selection.reason,
            });
          }
        } else {
          this.#queueReplanEscalation(goal, input.tickId, selection.reason);
        }
        continue;
      }

      const validator = new TaskGoalValidator(this.catalog, {
        stageGates: this.config.stageGates,
        maxDeterministicReplans: this.config.maxDeterministicReplans,
      });
      let applied = false;
      const validationErrors: string[] = [];
      for (const candidate of selection.candidates) {
        const executor = candidate.entry;
        const nextAttemptNo = attemptNo + 1;
        const nextPhysicalAttemptNo = physicalAttemptsSpent + 1;
        const successorId = this.#nextReplanTaskGoalId(goal.taskGoalId, nextAttemptNo);
        const refreshedBinding = this.#currentTargetBinding(goal, input.worldStateSummary);
        const rawPatch: Extract<TaskGoalPatch, { op: "create" }> = {
          op: "create",
          taskGoalId: successorId,
          parentGlobalGoalId: goal.parentGlobalGoalId,
          kind: "action",
          parentTaskGoalId: goal.parentTaskGoalId,
          coordinationGroupId: goal.coordinationGroupId,
          executionMode: goal.executionMode,
          maxConcurrency: goal.maxConcurrency,
          completionPolicy: goal.completionPolicy,
          supersedesTaskGoalId: goal.taskGoalId,
          attemptNo: nextAttemptNo,
          physicalAttemptNo: nextPhysicalAttemptNo,
          contribution: goal.contribution,
          decompositionStatus: goal.decompositionStatus,
          ownerAgentId: goal.ownerAgentId,
          group: goal.group,
          authorityLevel: goal.authorityLevel,
          objective: goal.objective,
          executorId: executor.executorId,
          executorParams: structuredClone(goal.executorParams),
          preconditions: {
            ...structuredClone(goal.preconditions),
            ...refreshedBinding,
          },
          successCriteria: structuredClone(goal.successCriteria),
          dependsOn: [...goal.dependsOn],
          priority: goal.priority,
          trigger: structuredClone(goal.trigger),
          sourceAgentRunId: `runtime-replan-${input.tickId}-${goal.taskGoalId}`,
          reason: `deterministic executor reassignment after attempt ${attemptNo}`,
        };
        const normalizedPatch = this.#normalizeDestructiveActionOutcome(rawPatch, input.worldStateSummary);
        if (normalizedPatch.op !== "create") continue;
        const validation = validator.validatePatch(normalizedPatch, this.graph.snapshotMap(), {
          agentGroup: goal.group,
          worldStateSummary: input.worldStateSummary,
        });
        if (!validation.ok) {
          validationErrors.push(`${executor.executorId}: ${validation.errors.map((error) => error.code).join(",")}`);
          continue;
        }
        const created = this.graph.applyPatch({ patch: normalizedPatch, tickId: input.tickId });
        if (!created.ok) {
          validationErrors.push(`${executor.executorId}: ${created.code}`);
          continue;
        }
        const cancelled = this.graph.applyPatch({
          tickId: input.tickId,
          patch: {
            op: "cancel",
            taskGoalId: goal.taskGoalId,
            expectedRevision: goal.revision,
            sourceAgentRunId: normalizedPatch.sourceAgentRunId,
            reason: `superseded by deterministic attempt ${nextAttemptNo}`,
          },
        });
        this.journal.append({
          type: "task_goal.state.changed",
          after: created.taskGoal,
          reason: `deterministic replan selected executor ${executor.executorId}`,
        });
        if (cancelled.ok) {
          this.#cancellationReasons.set(goal.taskGoalId, `superseded by ${created.taskGoal.taskGoalId}`);
          this.journal.append({
            type: "task_goal.state.changed",
            before: goal,
            after: cancelled.taskGoal,
            reason: `superseded by deterministic attempt ${nextAttemptNo}`,
          });
        }
        this.journal.append({
          type: "task_goal.replan.deterministic_created",
          taskGoalId: goal.taskGoalId,
          successorTaskGoalId: created.taskGoal.taskGoalId,
          attemptNo: nextAttemptNo,
          physicalAttemptNo: nextPhysicalAttemptNo,
          consumedPhysicalAttempt,
          previousExecutorId: goal.executorId,
          executorId: executor.executorId,
          targetRole: this.#taskGoalTargetRole(goal),
          executorRole: candidate.compatibility.executorRole,
          compatibilityReason: candidate.compatibility.reason,
          tickId: input.tickId,
        });
        this.#clearReplanTracking(goal.taskGoalId);
        applied = true;
        break;
      }
      if (!applied) {
        this.#queueReplanEscalation(
          goal,
          input.tickId,
          `compatible executors failed TaskGoal validation: ${validationErrors.join("; ")}`,
        );
      }
    }
  }

  #deterministicReplanCandidates(goal: TaskGoal, worldStateSummary?: Record<string, unknown>): {
    candidates: Array<{
      entry: ExecutorCatalogEntry;
      compatibility: ExecutorTargetCompatibility;
      distanceMeters?: number;
    }>;
    waiting: boolean;
    reason: string;
  } {
    const currentExecutor = this.catalog.get(goal.executorId);
    // One-shot weapon instances disappear from the live catalog immediately
    // after launch. Their stable executor ID still carries the action keyword,
    // so retain deterministic reassignment instead of waking an LLM merely
    // because the spent instance is no longer listed.
    const engineAction = currentExecutor?.engineAction ?? this.#engineActionFromExecutorId(goal.executorId);
    if (!engineAction || engineAction === "unknown") {
      return { candidates: [], waiting: false, reason: `executor ${goal.executorId} has no stable engine action for deterministic reassignment` };
    }
    const lineageIds = new Set<string>();
    const usedExecutorIds = new Set<string>();
    const usedResourceKeys = new Set<string>();
    let cursor: TaskGoal | undefined = goal;
    while (cursor && !lineageIds.has(cursor.taskGoalId)) {
      lineageIds.add(cursor.taskGoalId);
      if (cursor.executorId) {
        usedExecutorIds.add(cursor.executorId);
        const entry = this.catalog.get(cursor.executorId);
        usedResourceKeys.add(entry
          ? this.#executorResourceKey(entry)
          : this.#executorResourceKeyFromId(cursor.executorId));
      }
      cursor = cursor.supersedesTaskGoalId ? this.graph.get(cursor.supersedesTaskGoalId) : undefined;
    }
    const compatibleUnused = this.catalog.all().filter((entry) =>
      entry.engineAction === engineAction &&
      !usedExecutorIds.has(entry.executorId) &&
      !usedResourceKeys.has(this.#executorResourceKey(entry))
    );
    if (compatibleUnused.length === 0) {
      return { candidates: [], waiting: false, reason: `no unused executor remains for engine action ${engineAction}` };
    }
    const occupiedExecutorIds = new Set(this.graph.list()
      .filter((candidate) =>
        !lineageIds.has(candidate.taskGoalId) &&
        (candidate.kind ?? "action") === "action" &&
        ACTION_STATES_THAT_PAUSE_GLOBAL_PLANNING.has(candidate.state)
      )
      .map((candidate) => candidate.executorId));
    const occupiedResourceKeys = new Set([...occupiedExecutorIds]
      .map((executorId) => this.catalog.get(executorId))
      .filter((entry): entry is ExecutorCatalogEntry => Boolean(entry))
      .map((entry) => this.#executorResourceKey(entry)));
    const available = compatibleUnused.filter((entry) =>
      entry.availability === "available" &&
      !occupiedExecutorIds.has(entry.executorId) &&
      !occupiedResourceKeys.has(this.#executorResourceKey(entry))
    );
    if (available.length === 0) {
      return { candidates: [], waiting: true, reason: `compatible executors for ${engineAction} are temporarily unavailable or occupied` };
    }
    const targetRole = this.#taskGoalTargetRole(goal);
    const targetId = this.#taskGoalTargetId(goal);
    const compatible = available.map((entry) => ({
      entry,
      compatibility: executorTargetCompatibility(targetRole, entry),
      distanceMeters: executorDistanceToTarget(entry, targetId, worldStateSummary),
    })).filter((candidate) => candidate.compatibility.compatible);
    if (compatible.length === 0) {
      return { candidates: [], waiting: false, reason: `no unused executor is compatible with target role ${targetRole}` };
    }
    const currentRole = currentExecutor ? executorMissionRole(currentExecutor) : undefined;
    compatible.sort((left, right) => {
      const score = right.compatibility.score - left.compatibility.score;
      if (score !== 0) return score;
      const leftType = left.compatibility.executorRole === currentRole ? 0 : 1;
      const rightType = right.compatibility.executorRole === currentRole ? 0 : 1;
      if (leftType !== rightType) return leftType - rightType;
      const leftDistance = left.distanceMeters ?? Number.POSITIVE_INFINITY;
      const rightDistance = right.distanceMeters ?? Number.POSITIVE_INFINITY;
      if (leftDistance !== rightDistance) return leftDistance - rightDistance;
      const leftInstance = String(left.entry.instanceSelector.instanceId ?? left.entry.agentInstanceId ?? left.entry.agentId ?? "");
      const rightInstance = String(right.entry.instanceSelector.instanceId ?? right.entry.agentInstanceId ?? right.entry.agentId ?? "");
      return leftInstance.localeCompare(rightInstance) || left.entry.executorId.localeCompare(right.entry.executorId);
    });
    return { candidates: compatible, waiting: false, reason: "available target-compatible executor found" };
  }

  #failureConsumedPhysicalAttempt(goal: TaskGoal): boolean {
    const outcome = [...this.journal.events()].reverse().find((event) =>
      event.type === "dispatch.command.outcome" && event.taskGoalId === goal.taskGoalId
    );
    if (!outcome || outcome.type !== "dispatch.command.outcome") return true;
    return !(
      outcome.outcome.result === "replan_required" &&
      (outcome.outcome.attemptResult === "cancelled" ||
        /command was rejected by AgentCommand status/i.test(outcome.outcome.reason))
    );
  }

  #taskGoalTargetId(goal: TaskGoal): string | undefined {
    return this.#nonEmptyString(
      goal.executorParams.targetId ?? goal.executorParams.target_id ??
      goal.preconditions.targetId ?? goal.successCriteria.targetId,
    );
  }

  #taskGoalTargetRole(goal: TaskGoal): string {
    return this.#nonEmptyString(
      goal.preconditions.targetRole ?? goal.successCriteria.targetRole,
    ) ?? "unknown";
  }

  #currentTargetBinding(
    goal: TaskGoal,
    worldStateSummary?: Record<string, unknown>,
  ): Record<string, unknown> {
    const targetId = this.#taskGoalTargetId(goal);
    if (!targetId || !worldStateSummary) return {};
    const rows = [
      ...(Array.isArray(worldStateSummary.tracks) ? worldStateSummary.tracks : []),
      ...(Array.isArray(worldStateSummary.targets) ? worldStateSummary.targets : []),
    ].filter((value): value is Record<string, unknown> =>
      Boolean(value && typeof value === "object" && !Array.isArray(value))
    ).filter((row) =>
      [row.targetId, row.canonicalTargetId, row.semanticId]
        .some((value) => String(value ?? "") === targetId)
    ).filter((row) => {
      const affiliation = String(row.affiliation ?? "").toLowerCase();
      const identity = String(row.identityStatus ?? "").toLowerCase();
      const discovery = String(row.discoveryStatus ?? row.status ?? "").toLowerCase();
      return (!affiliation || affiliation === "opposing") &&
        (!identity || identity === "resolved") &&
        (row.confirmed === true || ["stable", "confirmed"].includes(discovery));
    }).sort((left, right) =>
      Number(right.lastUpdateTick ?? right.lastSeenTick ?? 0) -
      Number(left.lastUpdateTick ?? left.lastSeenTick ?? 0)
    );
    const current = rows[0];
    if (!current) return {};
    const rowId = this.#nonEmptyString(current.id);
    const targetRole = this.#nonEmptyString(current.targetRole);
    const trackId = this.#nonEmptyString(current.trackId) ??
      (rowId?.startsWith("runtime-track-") ? rowId : undefined);
    const sourceAgentId = this.#nonEmptyString(
      current.sourceAgentId ?? current.detectedBy ?? current.observedBy,
    );
    return {
      targetId,
      ...(targetRole ? { targetRole } : {}),
      ...(trackId ? { confirmedTrackId: trackId } : {}),
      ...(sourceAgentId ? { sourceAgentId } : {}),
    };
  }

  #executorResourceKey(entry: ExecutorCatalogEntry): string {
    if (entry.resourceBindingPolicy === "none") return `executor:${entry.executorId}`;
    const instanceId = entry.instanceSelector.instanceId ??
      entry.instanceSelector.engineAgentId ??
      entry.agentInstanceId ??
      entry.agentId;
    return instanceId ? `instance:${String(instanceId)}` : `executor:${entry.executorId}`;
  }

  #engineActionFromExecutorId(executorId: string): string | undefined {
    const match = /^exec\.agent\.[^.]+\.(.+)$/.exec(executorId);
    return this.#nonEmptyString(match?.[1]);
  }

  #executorResourceKeyFromId(executorId: string): string {
    const match = /^exec\.agent\.([^.]+)\./.exec(executorId);
    return match?.[1] ? `instance:${match[1]}` : `executor:${executorId}`;
  }

  #nextReplanTaskGoalId(taskGoalId: string, attemptNo: number): string {
    const base = taskGoalId.replace(/-a\d+$/i, "");
    let candidate = `${base}-a${attemptNo}`;
    let suffix = 2;
    while (this.graph.get(candidate)) candidate = `${base}-a${attemptNo}-${suffix++}`;
    return candidate;
  }

  #queueReplanEscalation(goal: TaskGoal, tickId: number, reason: string): void {
    if (this.#replanEscalationReasons.get(goal.taskGoalId) === reason) return;
    this.#replanEscalationReasons.set(goal.taskGoalId, reason);
    this.#lastWaitingExecutorFingerprintByTaskGoal.delete(goal.taskGoalId);
    this.journal.append({
      type: "task_goal.replan.model_escalated",
      taskGoalId: goal.taskGoalId,
      attemptNo: goal.attemptNo ?? 1,
      tickId,
      reason,
    });
  }

  #clearReplanTracking(taskGoalId: string): void {
    this.#replanEscalationReasons.delete(taskGoalId);
    this.#lastReplanWakeRevisionByTaskGoal.delete(taskGoalId);
    this.#failedReplanRunRetryIds.delete(taskGoalId);
    this.#failedReplanModelAttemptsByTaskGoal.delete(taskGoalId);
    this.#deferredReplanGoalIds.delete(taskGoalId);
    this.#deferredReplanSinceTick.delete(taskGoalId);
    this.#replanModelDeferralsByTaskGoal.delete(taskGoalId);
    this.#lastWaitingExecutorFingerprintByTaskGoal.delete(taskGoalId);
  }

  /**
   * A recovery model call is acknowledged only after its disposition is
   * visible in the committed graph. Merely parsing a valid response must not
   * clear the failed branch, otherwise global planning can sleep forever
   * behind an unresolved latest leaf.
   */
  #finalizeReplanModelRun(
    result: AgentLoopResult,
    input: AgentLoopInput,
    outcome: AgentPatchApplyOutcome,
  ): void {
    const coalescedIds = this.#coalescedReplanGoalIdsByTrigger.get(input.trigger.id) ?? [];
    this.#coalescedReplanGoalIdsByTrigger.delete(input.trigger.id);
    const disposition = result.record.output.planning?.recoveryDisposition;
    const requiredIds = [...new Set([
      input.trigger.id,
      ...coalescedIds,
      ...(disposition?.requiredTaskGoalIds ?? []),
    ])];
    const evidence = input.stageGateEvidenceState ?? input.worldStateSummary;
    const tickId = this.#tickIdFromSnapshot(evidence);
    const unachievableIds = new Set(disposition?.unachievableTaskGoalIds ?? []);
    const waitingIds = new Set(disposition?.waitingTaskGoalIds ?? []);
    const handledIds = new Set<string>();

    for (const taskGoalId of requiredIds) {
      let goal = this.graph.get(taskGoalId);
      if (!goal) {
        this.#clearReplanTracking(taskGoalId);
        handledIds.add(taskGoalId);
        continue;
      }

      if (this.#taskGoalTargetSatisfied(goal, evidence)) {
        const completed = this.graph.completeActionFromEvidence(taskGoalId, tickId);
        if (completed.ok) {
          this.journal.append({
            type: "task_goal.state.changed",
            before: goal,
            after: completed.taskGoal,
            reason: "recovery source target is already terminal in authoritative evidence",
          });
          goal = completed.taskGoal;
        }
      }

      if (["succeeded", "cancelled"].includes(goal.state)) {
        this.#clearReplanTracking(taskGoalId);
        handledIds.add(taskGoalId);
        continue;
      }

      const committedSuccessor = this.graph.list().some((candidate) =>
        candidate.sourceAgentRunId === result.record.agentRunId &&
        candidate.supersedesTaskGoalId === taskGoalId
      );
      if (outcome.status === "committed" && committedSuccessor) {
        this.#clearReplanTracking(taskGoalId);
        handledIds.add(taskGoalId);
        continue;
      }

      // Legacy/raw recovery patches may update the failed node in place. The
      // graph state, rather than the patch count, is the authoritative result.
      if (!["replan_required", "failed"].includes(goal.state)) {
        this.#clearReplanTracking(taskGoalId);
        handledIds.add(taskGoalId);
        continue;
      }

      if (
        result.record.status === "completed" &&
        disposition?.decision === "goal_unachievable" &&
        unachievableIds.has(taskGoalId)
      ) {
        const cancelled = this.graph.applyPatch({
          patch: {
            op: "cancel",
            taskGoalId,
            expectedRevision: goal.revision,
            sourceAgentRunId: result.record.agentRunId,
            reason: "recovery planner determined the branch is not achievable",
          },
          tickId,
        });
        if (cancelled.ok) {
          this.#cancellationReasons.set(taskGoalId, "recovery_goal_unachievable");
          this.journal.append({
            type: "task_goal.state.changed",
            before: goal,
            after: cancelled.taskGoal,
            reason: "recovery planner explicitly abandoned an unachievable branch",
          });
          this.#clearReplanTracking(taskGoalId);
          handledIds.add(taskGoalId);
          continue;
        }
      }

      if (
        result.record.status === "completed" &&
        disposition?.decision === "wait_for_event" &&
        waitingIds.has(taskGoalId)
      ) {
        const deferralCount = (this.#replanModelDeferralsByTaskGoal.get(taskGoalId) ?? 0) + 1;
        if (deferralCount >= MAX_REPLAN_MODEL_DEFERRALS) {
          const reason = "recovery planner remained unable to assign an executor after a bounded event wait";
          const cancelled = this.graph.applyPatch({
            patch: {
              op: "cancel",
              taskGoalId,
              expectedRevision: goal.revision,
              sourceAgentRunId: `runtime-replan-wait-${tickId}`,
              reason,
            },
            tickId,
          });
          if (cancelled.ok) {
            this.#cancellationReasons.set(taskGoalId, "replan_wait_exhausted");
            this.#clearReplanTracking(taskGoalId);
            this.#globalPlanningWakeGoalIds.add(goal.parentGlobalGoalId);
            this.journal.append({
              type: "task_goal.state.changed",
              before: goal,
              after: cancelled.taskGoal,
              reason,
            });
            this.journal.append({
              type: "task_goal.replan.deadlock_released",
              taskGoalId,
              tickId,
              reason,
            });
            handledIds.add(taskGoalId);
            continue;
          }
        }
        this.#replanModelDeferralsByTaskGoal.set(taskGoalId, deferralCount);
        this.#deferredReplanGoalIds.add(taskGoalId);
        this.#deferredReplanSinceTick.set(taskGoalId, tickId);
        this.#failedReplanRunRetryIds.delete(taskGoalId);
        this.#failedReplanModelAttemptsByTaskGoal.delete(taskGoalId);
        this.#lastReplanWakeRevisionByTaskGoal.set(taskGoalId, goal.revision);
        this.#globalPlanningWakeGoalIds.add(goal.parentGlobalGoalId);
        this.journal.append({
          type: "task_goal.replan.model_deferred",
          taskGoalId,
          tickId,
          reason: "recovery planner is waiting for a material target, resource, executor, or command event",
        });
        handledIds.add(taskGoalId);
      }
    }

    const unresolvedIds = requiredIds.filter((taskGoalId) => !handledIds.has(taskGoalId));
    if (unresolvedIds.length === 0) return;

    const failureReason = outcome.status === "rejected"
      ? `recovery plan was not committed: ${outcome.code ?? "commit_rejected"}: ${outcome.reason ?? "unknown reason"}`
      : result.record.status !== "completed"
        ? `recovery model run failed: ${result.record.error ?? "unknown error"}`
        : "recovery plan did not disposition every required failed branch";
    for (const taskGoalId of unresolvedIds) {
      const goal = this.graph.get(taskGoalId);
      if (!goal || !["replan_required", "failed"].includes(goal.state)) {
        this.#clearReplanTracking(taskGoalId);
        continue;
      }
      const attempt = (this.#failedReplanModelAttemptsByTaskGoal.get(taskGoalId) ?? 0) + 1;
      if (attempt < MAX_REPLAN_MODEL_RUNS_WITHOUT_DISPOSITION) {
        this.#failedReplanModelAttemptsByTaskGoal.set(taskGoalId, attempt);
        this.#failedReplanRunRetryIds.add(taskGoalId);
        this.#lastReplanWakeRevisionByTaskGoal.delete(taskGoalId);
        this.journal.append({
          type: "task_goal.replan.model_retry_scheduled",
          taskGoalId,
          tickId,
          attempt,
          reason: failureReason,
        });
        continue;
      }

      const cancelled = this.graph.applyPatch({
        patch: {
          op: "cancel",
          taskGoalId,
          expectedRevision: goal.revision,
          sourceAgentRunId: `runtime-replan-deadlock-${tickId}`,
          reason: `bounded recovery attempts exhausted: ${failureReason}`,
        },
        tickId,
      });
      if (!cancelled.ok) {
        // Preserve a retry signal if an unexpected revision race prevents the
        // breaker from closing the branch during this callback.
        this.#failedReplanRunRetryIds.add(taskGoalId);
        this.#lastReplanWakeRevisionByTaskGoal.delete(taskGoalId);
        continue;
      }
      this.#cancellationReasons.set(taskGoalId, "replan_deadlock_released");
      this.#clearReplanTracking(taskGoalId);
      this.#globalPlanningWakeGoalIds.add(goal.parentGlobalGoalId);
      this.journal.append({
        type: "task_goal.state.changed",
        before: goal,
        after: cancelled.taskGoal,
        reason: "bounded model recovery failed to disposition the branch; released global planning",
      });
      this.journal.append({
        type: "task_goal.replan.model_retry_exhausted",
        taskGoalId,
        tickId,
        reason: failureReason,
      });
      this.journal.append({
        type: "task_goal.replan.deadlock_released",
        taskGoalId,
        tickId,
        reason: failureReason,
      });
    }
  }

  #maybeStartReplanEscalations(input: TaskGoalRuntimeTickInput): void {
    if (!this.orchestrator || this.#contracts.length === 0) return;
    const hasMaterialWakeEvent = (input.recentEvents ?? []).some((event) =>
      REPLAN_WAKE_EVENT_TYPES.has(
        String(event.type ?? event.eventType ?? event.event_type ?? "").trim().toLowerCase(),
      )
    );
    for (const taskGoalId of [...this.#deferredReplanGoalIds]) {
      const deferredAtTick = this.#deferredReplanSinceTick.get(taskGoalId) ?? input.tickId;
      const leaseExpired = input.tickId - deferredAtTick >= this.config.maxDecisionIntervalTicks;
      if (hasMaterialWakeEvent || leaseExpired) {
        this.#deferredReplanGoalIds.delete(taskGoalId);
        this.#deferredReplanSinceTick.delete(taskGoalId);
        this.#lastReplanWakeRevisionByTaskGoal.delete(taskGoalId);
        this.#failedReplanRunRetryIds.add(taskGoalId);
      }
    }
    const retryIds = new Set(this.#failedReplanRunRetryIds);
    const pending: Array<{ goal: TaskGoal; reason: string; retry: boolean }> = [];
    for (const [taskGoalId, escalationReason] of [...this.#replanEscalationReasons]) {
      const goal = this.graph.get(taskGoalId);
      if (!goal || !["replan_required", "failed"].includes(goal.state)) {
        this.#clearReplanTracking(taskGoalId);
        continue;
      }
      if (this.#deferredReplanGoalIds.has(taskGoalId)) continue;
      const retry = retryIds.has(taskGoalId);
      if (!retry && this.#lastReplanWakeRevisionByTaskGoal.get(taskGoalId) === goal.revision) continue;
      pending.push({ goal, reason: escalationReason, retry });
    }
    const groups = new Map<string, typeof pending>();
    for (const entry of pending) {
      const branch = entry.goal.coordinationGroupId ?? entry.goal.parentTaskGoalId ?? "root";
      const key = `${entry.goal.parentGlobalGoalId}:${branch}`;
      groups.set(key, [...(groups.get(key) ?? []), entry]);
    }
    const goals = this.graph.list();
    const supersededIds = new Set(goals
      .map((goal) => goal.supersedesTaskGoalId)
      .filter((value): value is string => Boolean(value)));
    const inFlightGlobalGoalIds = new Set(goals
      .filter((goal) => (goal.kind ?? "action") === "action")
      .filter((goal) => !supersededIds.has(goal.taskGoalId))
      .filter((goal) => COMMAND_IN_FLIGHT_ACTION_STATES.has(goal.state))
      .map((goal) => goal.parentGlobalGoalId));

    for (const entries of groups.values()) {
      if (entries.length === 0) continue;
      if (inFlightGlobalGoalIds.has(entries[0].goal.parentGlobalGoalId)) continue;
      entries.sort((left, right) =>
        Number(right.retry) - Number(left.retry) ||
        right.goal.priority - left.goal.priority ||
        left.goal.updatedAtTick - right.goal.updatedAtTick ||
        left.goal.taskGoalId.localeCompare(right.goal.taskGoalId)
      );
      const representative = entries[0];
      const taskGoalId = representative.goal.taskGoalId;
      const coalescedTaskGoalIds = entries.map((entry) => entry.goal.taskGoalId);
      for (const entry of entries) {
        this.#failedReplanRunRetryIds.delete(entry.goal.taskGoalId);
        this.#lastReplanWakeRevisionByTaskGoal.set(entry.goal.taskGoalId, entry.goal.revision);
      }
      this.#coalescedReplanGoalIdsByTrigger.set(taskGoalId, coalescedTaskGoalIds);
      const lineage: Array<Record<string, unknown>> = [];
      let cursor: TaskGoal | undefined = representative.goal;
      const seen = new Set<string>();
      while (cursor && !seen.has(cursor.taskGoalId)) {
        seen.add(cursor.taskGoalId);
        lineage.push({
          taskGoalId: cursor.taskGoalId,
          attemptNo: cursor.attemptNo ?? 1,
          physicalAttemptNo: cursor.physicalAttemptNo ?? cursor.attemptNo ?? 1,
          executorId: cursor.executorId,
          state: cursor.state,
          failureReason: cursor.failureReason,
        });
        cursor = cursor.supersedesTaskGoalId ? this.graph.get(cursor.supersedesTaskGoalId) : undefined;
      }
      this.orchestrator.onTaskGoalFailed(representative.goal, {
        globalGoal: this.#globalGoals.get(representative.goal.parentGlobalGoalId),
        tickId: input.tickId,
        worldSnapshotHash: input.worldSnapshotHash,
        eventCursor: input.eventCursor,
        worldStateSummary: input.worldStateSummary,
        stageGateEvidenceState: input.stageGateEvidenceState,
        deferredRecoveryTaskGoalIds: [...this.#deferredReplanGoalIds],
        recentEvents: [{
          type: representative.retry ? "task_goal_replan_model_retry" : "deterministic_replan_exhausted",
          taskGoalId,
          taskGoalIds: coalescedTaskGoalIds,
          tickId: input.tickId,
          reason: entries.map((entry) => `${entry.goal.taskGoalId}: ${entry.reason}`).join("; "),
          maxDeterministicReplans: this.config.maxDeterministicReplans,
          retryLineage: lineage,
          failedBranches: entries.map((entry) => ({
            taskGoalId: entry.goal.taskGoalId,
            targetId: this.#taskGoalTargetId(entry.goal),
            attemptNo: entry.goal.attemptNo ?? 1,
            physicalAttemptNo: entry.goal.physicalAttemptNo ?? entry.goal.attemptNo ?? 1,
            reason: entry.reason,
          })),
          instruction: "make one recovery decision for all listed failed branches; keep same-target replacements in their lineage and create independent actions for different target ids",
        }],
        sessionMemory: input.sessionMemory,
      });
    }
  }

  #maybeStartEventPlanningRuns(input: TaskGoalRuntimeTickInput): void {
    if (!this.orchestrator || this.#contracts.length === 0) {
      return;
    }
    if (!this.config.eventDriven.enabled) return;
    const activeGlobalGoalIds = Array.from(this.#globalGoals.values())
      .filter((globalGoal) => globalGoal.state === "active")
      .map((globalGoal) => globalGoal.globalGoalId);
    const routedRuntimeEvents: Array<Record<string, unknown>> = [];
    for (const event of this.#pendingRuntimeEvents) {
      const type = this.#nonEmptyString(event.type ?? event.eventType);
      if (type === "task_goal_state_changed") {
        // Intermediate TaskGoal transitions are deterministic runtime work.
        // They must not wake LLM agents merely to acknowledge state changes.
        continue;
      }
      if (type === "dispatch.command.feedback" && !this.#isFailureEvent(event)) {
        continue;
      }
      routedRuntimeEvents.push(event);
    }
    const plan = this.eventRouter.route({
      tickId: input.tickId,
      contracts: this.#contracts,
      recentEvents: [
        ...routedRuntimeEvents,
        ...(input.recentEvents ?? []),
      ],
      worldStateSummary: input.worldStateSummary,
      activeGlobalGoalIds,
    });
    this.#pendingRuntimeEvents = [];
    for (const event of plan.journalEvents) {
      this.journal.append(event);
    }
    for (const trigger of plan.triggers) {
      this.orchestrator.onEventPlanningTrigger(trigger, {
        globalGoal: trigger.globalGoalId ? this.#globalGoals.get(trigger.globalGoalId) : undefined,
        tickId: input.tickId,
        worldSnapshotHash: input.worldSnapshotHash,
        eventCursor: input.eventCursor,
        worldStateSummary: input.worldStateSummary,
        stageGateEvidenceState: input.stageGateEvidenceState,
        deferredRecoveryTaskGoalIds: [...this.#deferredReplanGoalIds],
        sessionMemory: input.sessionMemory,
      });
    }
  }

  #maybeStartPlanningRuns(input: TaskGoalRuntimeTickInput): void {
    if (!this.orchestrator || this.#contracts.length === 0) {
      return;
    }
    // Let an accepted run settle before another role reads the graph. This
    // prevents periodic ticks from queueing stale duplicate decisions.
    if (this.orchestrator.hasActiveRuns()) return;
    const meaningfulEventWake = this.#consumeMeaningfulPlanningEvent(input.recentEvents ?? []);
    for (const globalGoal of this.#globalGoals.values()) {
      if (globalGoal.state !== "active") continue;
      const opportunity = this.#planningOpportunity(globalGoal, input);
      const previousOpportunityFingerprint =
        this.#lastPlanningOpportunityFingerprintByGlobalGoal.get(globalGoal.globalGoalId);
      const candidateChanged = previousOpportunityFingerprint !== undefined &&
        previousOpportunityFingerprint !== opportunity.fingerprint;
      this.#lastPlanningOpportunityFingerprintByGlobalGoal.set(
        globalGoal.globalGoalId,
        opportunity.fingerprint,
      );
      this.#planningOpportunityByGlobalGoal.set(globalGoal.globalGoalId, opportunity);
      if (candidateChanged) {
        this.journal.append({
          type: "global_goal.planning_opportunity.changed",
          globalGoalId: globalGoal.globalGoalId,
          tickId: input.tickId,
          previousFingerprint: previousOpportunityFingerprint,
          opportunity,
        });
      }
      const failedPlanning = this.#failedGlobalPlanningRetryByGoal.get(globalGoal.globalGoalId);
      const catalogRecoveryWake = Boolean(
        failedPlanning && failedPlanning.catalogVersion !== this.catalog.version()
      );
      let meaningfulWake = this.#globalPlanningWakeGoalIds.has(globalGoal.globalGoalId) ||
        meaningfulEventWake || catalogRecoveryWake || (candidateChanged && opportunity.actionable);
      if (
        !input.forceGlobalPlanning &&
        this.graph.list().some((goal) =>
          goal.parentGlobalGoalId === globalGoal.globalGoalId &&
          isWaitingConfiguredStageGate(
            goal,
            this.config.stageGates,
            input.stageGateEvidenceState ?? input.worldStateSummary,
          )
        )
      ) {
        continue;
      }
      const missionGoals = this.graph.list().filter((goal) =>
        goal.parentGlobalGoalId === globalGoal.globalGoalId
      );
      const supersededGoalIds = new Set(
        missionGoals
          .map((goal) => goal.supersedesTaskGoalId)
          .filter((value): value is string => Boolean(value)),
      );
      const hasInFlightAction = missionGoals.some((goal) =>
        (goal.kind ?? "action") === "action" &&
        !supersededGoalIds.has(goal.taskGoalId) &&
        ACTION_STATES_THAT_PAUSE_GLOBAL_PLANNING.has(goal.state)
      );
      if (hasInFlightAction) {
        this.#actionableIdleSinceTickByGlobalGoal.delete(globalGoal.globalGoalId);
        if (!input.forceGlobalPlanning) continue;
      }
      if (opportunity.actionable) {
        const idleSince = this.#actionableIdleSinceTickByGlobalGoal.get(globalGoal.globalGoalId) ?? input.tickId;
        this.#actionableIdleSinceTickByGlobalGoal.set(globalGoal.globalGoalId, idleSince);
        const alreadyWokeFingerprint = this.#lastActionableIdleWakeFingerprintByGlobalGoal
          .get(globalGoal.globalGoalId);
        if (
          input.tickId - idleSince >= 2 &&
          alreadyWokeFingerprint !== opportunity.fingerprint
        ) {
          meaningfulWake = true;
          this.#lastActionableIdleWakeFingerprintByGlobalGoal.set(
            globalGoal.globalGoalId,
            opportunity.fingerprint,
          );
          this.journal.append({
            type: "global_goal.actionable_idle_wake",
            globalGoalId: globalGoal.globalGoalId,
            tickId: input.tickId,
            opportunity,
          });
        }
      } else {
        this.#actionableIdleSinceTickByGlobalGoal.delete(globalGoal.globalGoalId);
        this.#lastActionableIdleWakeFingerprintByGlobalGoal.delete(globalGoal.globalGoalId);
      }
      const hasRecoverableFailedAction = missionGoals.some((goal) =>
        (goal.kind ?? "action") === "action" &&
        !supersededGoalIds.has(goal.taskGoalId) &&
        !this.#deferredReplanGoalIds.has(goal.taskGoalId) &&
        (goal.state === "replan_required" || goal.state === "failed")
      );
      if (
        !input.forceGlobalPlanning &&
        this.config.eventDriven.enabled &&
        hasRecoverableFailedAction
      ) continue;
      const lastTick = this.#lastDecisionTickByGlobalGoal.get(globalGoal.globalGoalId);
      const previousGraphRevision = this.#lastPlanningGraphRevisionByGlobalGoal.get(globalGoal.globalGoalId);
      const graphChanged = previousGraphRevision !== undefined && previousGraphRevision !== this.graph.revision();
      // Event-driven planning sleeps until a material event or graph change.
      // decisionIntervalTicks is a debounce floor, not an LLM polling timer.
      if (
        !input.forceGlobalPlanning &&
        this.config.eventDriven.enabled &&
        lastTick !== undefined &&
        !meaningfulWake &&
        !graphChanged
      ) continue;
      if (graphChanged || meaningfulWake) {
        this.#decisionIntervalByGlobalGoal.set(globalGoal.globalGoalId, this.config.decisionIntervalTicks);
      }
      const decisionInterval = this.#decisionIntervalByGlobalGoal.get(globalGoal.globalGoalId) ??
        this.config.decisionIntervalTicks;
      if (
        !meaningfulWake &&
        !input.forceGlobalPlanning &&
        lastTick !== undefined &&
        input.tickId - lastTick < decisionInterval
      ) {
        continue;
      }
      this.#lastDecisionTickByGlobalGoal.set(globalGoal.globalGoalId, input.tickId);
      if (opportunity.actionable) {
        this.#lastActionableIdleWakeFingerprintByGlobalGoal.set(
          globalGoal.globalGoalId,
          opportunity.fingerprint,
        );
      }
      this.#lastPlanningGraphRevisionByGlobalGoal.set(globalGoal.globalGoalId, this.graph.revision());
      this.#globalPlanningWakeGoalIds.delete(globalGoal.globalGoalId);
      this.#decisionIntervalByGlobalGoal.set(
        globalGoal.globalGoalId,
        meaningfulWake || graphChanged
          ? this.config.decisionIntervalTicks
          : Math.min(
              this.config.maxDecisionIntervalTicks,
              Math.max(
                this.config.decisionIntervalTicks,
                Math.ceil(decisionInterval * this.config.decisionBackoffMultiplier),
              ),
            ),
      );
      const planningContext = {
        globalGoal,
        tickId: input.tickId,
        worldSnapshotHash: input.worldSnapshotHash,
        eventCursor: input.eventCursor,
        worldStateSummary: input.worldStateSummary,
        stageGateEvidenceState: input.stageGateEvidenceState,
        deferredRecoveryTaskGoalIds: [...this.#deferredReplanGoalIds],
        recentEvents: input.recentEvents,
        sessionMemory: input.sessionMemory,
      };
      if (this.#globalGoalPhysicalClosureCandidate(
        globalGoal,
        input.stageGateEvidenceState ?? input.worldStateSummary,
      )) {
        this.orchestrator.onGlobalGoalOperationalReviewTick(globalGoal.globalGoalId, planningContext);
      } else if (
        this.config.stageGates.length > 0 &&
        !missionGoals.some((goal) =>
          goal.kind === "milestone" &&
          goal.state === "succeeded" &&
          this.config.stageGates.some((gate) => gate.prerequisiteContribution === goal.contribution)
        )
      ) {
        this.orchestrator.onGlobalGoalStagePlanningTick(globalGoal.globalGoalId, planningContext);
      } else if (this.config.stageGates.length > 0) {
        this.orchestrator.onGlobalGoalExecutionPlanningTick(globalGoal.globalGoalId, planningContext);
      } else {
        this.orchestrator.onGlobalGoalPlanningTick(globalGoal.globalGoalId, planningContext);
      }
    }
  }

  #planningOpportunity(
    globalGoal: GlobalGoal,
    input: TaskGoalRuntimeTickInput,
  ): GlobalPlanningOpportunity {
    const candidates = buildPlanningCandidateSet({
      worldStateSummary: input.stageGateEvidenceState ?? input.worldStateSummary,
      visibleTaskGoals: this.graph.list().filter((goal) =>
        goal.parentGlobalGoalId === globalGoal.globalGoalId
      ),
      availableExecutors: this.catalog.all(),
      worldSnapshotHash: input.worldSnapshotHash,
      graphRevision: this.graph.revision(),
      executorCatalogVersion: this.catalog.version(),
      maxAttempts: this.config.maxDeterministicReplans + 1,
      deferredRecoveryTaskGoalIds: [...this.#deferredReplanGoalIds],
    });
    const targetRows = candidates.targets
      .filter((target) => ["eligible", "recovery_required"].includes(target.planningState))
      .map((target) => [target.targetId, target.planningState, target.targetRole])
      .sort((left, right) => String(left[0]).localeCompare(String(right[0])));
    const resourceKeys = Array.from(new Set(candidates.executors.map((executor) => executor.resourceKey))).sort();
    return {
      globalGoalId: globalGoal.globalGoalId,
      targetCandidateCount: targetRows.length,
      executorOptionCount: candidates.executors.length,
      uniqueExecutorResourceCount: resourceKeys.length,
      actionable: candidates.executors.length > 0,
      fingerprint: JSON.stringify({ targets: targetRows, resources: resourceKeys }),
      evaluatedAtTick: input.tickId,
    };
  }

  stageGateBlocker(goal: TaskGoal): TaskGoalStageGateBlocker | undefined {
    return taskGoalStageGateBlocker(goal, this.graph.snapshotMap(), this.config.stageGates);
  }

  approvals(): TaskGoalApprovalRecord[] {
    return this.orchestrator?.approvals() ?? [];
  }

  isApprovalGranted(taskGoalId: string): boolean {
    return this.orchestrator?.isApprovalGranted(taskGoalId) ?? false;
  }

  requestTaskGoalApproval(input: {
    taskGoal: TaskGoal;
    tickId: number;
    reason: string;
    approvalType?: import("./permission-arbiter.js").ApprovalTaskPayload["approvalType"];
  }): TaskGoalApprovalRecord | undefined {
    return this.orchestrator?.requestTaskGoalApproval({
      ...input,
      approvalType: input.approvalType ?? "high_risk_executor",
    });
  }

  async resolveTaskGoalApproval(input: {
    taskGoalId: string;
    decision: "approve" | "reject";
    decidedBy: string;
    reason?: string;
    tickId: number;
  }): Promise<TaskGoalApprovalRecord> {
    if (!this.orchestrator) throw new Error("TaskGoal approval runtime is unavailable");
    const before = this.graph.get(input.taskGoalId);
    const result = await this.orchestrator.resolveTaskGoalApproval(input);
    const after = this.graph.get(input.taskGoalId);
    if (this.config.eventDriven.enabled && before && after && before.state !== after.state) {
      this.#pendingRuntimeEvents.push({
        eventId: `taskgoal-approval-${this.#sanitizeId(input.taskGoalId)}-${after.revision}-${input.tickId}`,
        type: "task_goal_state_changed",
        tickId: input.tickId,
        taskGoalId: input.taskGoalId,
        parentGlobalGoalId: after.parentGlobalGoalId,
        ownerAgentId: after.ownerAgentId,
        group: after.group,
        executorId: after.executorId,
        fromState: before.state,
        toState: after.state,
        approvalDecision: input.decision,
      });
    }
    return result;
  }

  #promoteValidatingGoals(input: TaskGoalRuntimeTickInput): void {
    const stageGateEvidenceState = input.stageGateEvidenceState ?? input.worldStateSummary;
    const repairableMilestones = this.graph.list().filter((goal) =>
      goal.kind === "milestone" &&
      goal.state !== "validating" &&
      goal.state !== "succeeded" &&
      goal.state !== "cancelled"
    );
    for (const milestone of repairableMilestones) {
      const repaired = this.graph.repairMilestoneEvaluation(milestone.taskGoalId, input.tickId);
      if (!repaired.ok) continue;
      this.journal.append({
        type: "task_goal.state.changed",
        before: milestone,
        after: repaired.taskGoal,
        reason: "recovered milestone from invalid executable lifecycle state",
      });
    }
    for (const listedGoal of this.graph.list({ state: ["validating"] })) {
      let goal = listedGoal;
      if (goal.kind === "milestone") {
        const aggregate = this.graph.milestoneAggregate(
          goal.taskGoalId,
          (child) => this.#taskGoalTargetSatisfied(child, stageGateEvidenceState),
        );
        if (aggregate.configured && aggregate.satisfied) {
          const before = goal;
          try {
            this.graph.completeMilestone(
              goal.taskGoalId,
              input.tickId,
              (child) => this.#taskGoalTargetSatisfied(child, stageGateEvidenceState),
            );
          } catch {
            continue;
          }
          const after = this.graph.get(goal.taskGoalId);
          if (after) {
            this.#globalPlanningWakeGoalIds.add(after.parentGlobalGoalId);
            this.journal.append({
              type: "task_goal.state.changed",
              before,
              after,
              reason: `aggregate milestone ${goal.completionPolicy} policy satisfied by ${[
                ...aggregate.succeededChildIds,
                ...aggregate.evidenceSatisfiedChildIds,
              ].join(",")}`,
            });
            if (this.config.eventDriven.enabled) {
              this.#pendingRuntimeEvents.push({
                eventId: `taskgoal-aggregate-${this.#sanitizeId(goal.taskGoalId)}-${input.tickId}`,
                type: "task_goal_state_changed",
                tickId: input.tickId,
                taskGoalId: goal.taskGoalId,
                parentGlobalGoalId: goal.parentGlobalGoalId,
                ownerAgentId: goal.ownerAgentId,
                group: goal.group,
                fromState: before.state,
                toState: after.state,
                completionPolicy: goal.completionPolicy,
                completedChildTaskGoalIds: [
                  ...aggregate.succeededChildIds,
                  ...aggregate.evidenceSatisfiedChildIds,
                ],
              });
            }
          }
          continue;
        }
        if (aggregate.configured) {
          const allGoals = this.graph.list();
          const branchChildren = allGoals.filter((candidate) =>
            candidate.parentTaskGoalId === goal.taskGoalId && (candidate.kind ?? "action") === "action"
          );
          const supersededWithinBranch = new Set(branchChildren
            .map((candidate) => candidate.supersedesTaskGoalId)
            .filter((value): value is string => Boolean(value)));
          const branchLeaves = branchChildren.filter((candidate) =>
            !supersededWithinBranch.has(candidate.taskGoalId)
          );
          const externallyTransferredIds = new Set(allGoals
            .filter((candidate) => candidate.parentTaskGoalId !== goal.taskGoalId)
            .map((candidate) => candidate.supersedesTaskGoalId)
            .filter((value): value is string => Boolean(value)));
          const hasTransferredLeaf = branchLeaves.some((candidate) =>
            externallyTransferredIds.has(candidate.taskGoalId)
          );
          const hasCancelledLeaf = branchLeaves.some((candidate) => candidate.state === "cancelled");
          const everyLeafSettledOrTransferred = branchLeaves.length > 0 && branchLeaves.every((candidate) =>
            candidate.state === "succeeded" ||
            candidate.state === "cancelled" ||
            externallyTransferredIds.has(candidate.taskGoalId)
          );
          if ((hasTransferredLeaf || hasCancelledLeaf) && everyLeafSettledOrTransferred) {
            const closureReason = hasTransferredLeaf
              ? "aggregate batch superseded by recovery branch"
              : "aggregate batch closed after abandoned recovery branch";
            const closed = this.graph.applyPatch({
              patch: {
                op: "cancel",
                taskGoalId: goal.taskGoalId,
                expectedRevision: goal.revision,
                sourceAgentRunId: `runtime-recovery-transfer-${input.tickId}`,
                reason: closureReason,
              },
              tickId: input.tickId,
            });
            if (closed.ok) {
              this.#cancellationReasons.set(
                goal.taskGoalId,
                hasTransferredLeaf ? "recovery_branch_created" : "recovery_branch_abandoned",
              );
              this.journal.append({
                type: "task_goal.state.changed",
                before: goal,
                after: closed.taskGoal,
                reason: hasTransferredLeaf
                  ? "all unresolved aggregate leaves were transferred to recovery branches"
                  : "all aggregate leaves settled after bounded recovery was abandoned",
              });
              continue;
            }
          }
        }
        const sourcePatch = normalizeTaskGoalStageGateSource({
          op: "update",
          taskGoalId: goal.taskGoalId,
          expectedRevision: goal.revision,
          changes: { successCriteria: goal.successCriteria },
          sourceAgentRunId: `runtime-stage-gate-source-${input.tickId}`,
          reason: "normalize suppression stage-gate target and source binding",
        }, stageGateEvidenceState, this.graph.snapshotMap());
        if (
          sourcePatch.op === "update" &&
          sourcePatch.changes.successCriteria &&
          JSON.stringify(sourcePatch.changes.successCriteria) !== JSON.stringify(goal.successCriteria)
        ) {
          const normalized = this.graph.applyPatch({ patch: sourcePatch, tickId: input.tickId });
          if (normalized.ok) {
            this.journal.append({
              type: "task_goal.state.changed",
              before: goal,
              after: normalized.taskGoal,
              reason: "suppression stage gate rebound to authoritative target and source instances",
            });
            goal = normalized.taskGoal;
          }
        }
        const bindingIssue = goal.contribution === "suppression_window"
          ? suppressionStageGateBindingIssue(goal.successCriteria.stageGate, stageGateEvidenceState)
          : undefined;
        if (bindingIssue) {
          const previous = this.#lastStageGateBindingIssueByTaskGoal.get(goal.taskGoalId);
          if (
            !previous ||
            previous.code !== bindingIssue.code ||
            previous.reason !== bindingIssue.reason ||
            previous.targetId !== bindingIssue.targetId
          ) {
            this.#lastStageGateBindingIssueByTaskGoal.set(goal.taskGoalId, bindingIssue);
            this.journal.append({
              type: "task_goal.stage_gate.binding",
              taskGoalId: goal.taskGoalId,
              parentGlobalGoalId: goal.parentGlobalGoalId,
              tickId: input.tickId,
              status: "waiting",
              code: bindingIssue.code,
              reason: bindingIssue.reason,
              targetId: bindingIssue.targetId,
            });
          }
          continue;
        }
        const recoveredBindingIssue = this.#lastStageGateBindingIssueByTaskGoal.get(goal.taskGoalId);
        if (recoveredBindingIssue) {
          this.#lastStageGateBindingIssueByTaskGoal.delete(goal.taskGoalId);
          this.journal.append({
            type: "task_goal.stage_gate.binding",
            taskGoalId: goal.taskGoalId,
            parentGlobalGoalId: goal.parentGlobalGoalId,
            tickId: input.tickId,
            status: "recovered",
            code: recoveredBindingIssue.code,
            reason: `suppression stage-gate binding recovered after: ${recoveredBindingIssue.reason}`,
            targetId: recoveredBindingIssue.targetId,
          });
        }
        const evidence = milestoneStageGateEvidence(goal, {
          worldStateSummary: stageGateEvidenceState,
          recentEvents: input.recentEvents,
        });
        if (!evidence.configured || !evidence.satisfied) continue;
        const before = goal;
        try {
          this.graph.completeMilestone(goal.taskGoalId, input.tickId);
        } catch {
          continue;
        }
        const after = this.graph.get(goal.taskGoalId);
        if (after) {
          this.#globalPlanningWakeGoalIds.add(after.parentGlobalGoalId);
          this.journal.append({
            type: "task_goal.state.changed",
            before,
            after,
            reason: evidence.reason,
          });
          if (this.config.eventDriven.enabled) {
            this.#pendingRuntimeEvents.push({
              eventId: `taskgoal-stage-gate-${this.#sanitizeId(goal.taskGoalId)}-${input.tickId}`,
              type: "task_goal_state_changed",
              tickId: input.tickId,
              taskGoalId: goal.taskGoalId,
              parentGlobalGoalId: goal.parentGlobalGoalId,
              ownerAgentId: goal.ownerAgentId,
              group: goal.group,
              fromState: before.state,
              toState: after.state,
              stageGateEvidenceRefs: evidence.evidenceRefs,
            });
          }
        }
        continue;
      }
      if (!this.catalog.getAvailable(goal.executorId)) {
        this.#moveGoal(goal.taskGoalId, "blocked", input.tickId, `executor unavailable: ${goal.executorId}`);
        continue;
      }
      this.#moveGoal(
        goal.taskGoalId,
        this.config.mode === "active" ? "validated" : "queued",
        input.tickId,
        "executor validated",
      );
    }
  }

  #reflectTodoState(goal: TaskGoal, todo: TodoItem, tickId: number): void {
    const target = this.#goalStateFromTodoState(todo.state);
    if (!target) return;
    this.#moveGoal(goal.taskGoalId, target, tickId, `todo ${todo.todoId} is ${todo.state}`);
  }

  #goalStateFromTodoState(state: TodoState): TaskGoalState | undefined {
    switch (state) {
      case "pending":
      case "assigned":
        return "assigned";
      case "in_progress":
        return "executing";
      case "completed":
        return "succeeded";
      case "blocked":
        return "failed";
      case "cancelled":
        return "cancelled";
    }
  }

  #moveGoal(
    taskGoalId: string,
    target: TaskGoalState,
    tickId: number,
    reason: string,
  ): TaskGoal | undefined {
    let current = this.graph.get(taskGoalId);
    if (!current || current.state === target) return current;
    const path = this.#transitionPath(current.state, target);
    if (path.length === 0) return current;

    for (const next of path) {
      current = this.graph.get(taskGoalId);
      if (!current || current.state === next) continue;
      const before = current;
      const result = this.graph.markState({
        taskGoalId,
        from: current.state,
        to: next,
        tickId,
        reason,
      });
      if (!result.ok) {
        return this.graph.get(taskGoalId);
      }
      this.journal.append({
        type: "task_goal.state.changed",
        before,
        after: result.taskGoal,
        reason,
      });
      if (this.config.eventDriven.enabled) {
        this.#pendingRuntimeEvents.push({
          eventId: `taskgoal-state-${this.#sanitizeId(taskGoalId)}-${result.taskGoal.revision}-${tickId}`,
          type: "task_goal_state_changed",
          tickId,
          taskGoalId,
          parentGlobalGoalId: result.taskGoal.parentGlobalGoalId,
          ownerAgentId: result.taskGoal.ownerAgentId,
          group: result.taskGoal.group,
          executorId: result.taskGoal.executorId,
          fromState: before.state,
          toState: result.taskGoal.state,
          objective: result.taskGoal.objective,
          executorParams: result.taskGoal.executorParams,
        });
      }
      if (next === "succeeded") {
        this.#globalPlanningWakeGoalIds.add(result.taskGoal.parentGlobalGoalId);
      }
    }
    return this.graph.get(taskGoalId);
  }

  transitionTaskGoal(input: {
    taskGoalId: string;
    target: TaskGoalState;
    tickId: number;
    reason: string;
  }): TaskGoal | undefined {
    return this.#moveGoal(input.taskGoalId, input.target, input.tickId, input.reason);
  }

  #transitionPath(from: TaskGoalState, target: TaskGoalState): TaskGoalState[] {
    if (from === target) return [];
    const paths: Partial<Record<TaskGoalState, Partial<Record<TaskGoalState, TaskGoalState[]>>>> = {
      proposed: {
        validating: ["validating"],
        validated: ["validating", "validated"],
        dispatch_planned: ["validating", "validated", "dispatch_planned"],
        ready_to_dispatch: ["validating", "validated", "dispatch_planned", "ready_to_dispatch"],
        waiting_engine_ack: ["validating", "validated", "dispatch_planned", "ready_to_dispatch", "waiting_engine_ack"],
        waiting_launch_confirmation: ["validating", "validated", "dispatch_planned", "ready_to_dispatch", "waiting_engine_ack", "waiting_launch_confirmation"],
        waiting_projectile_outcome: ["validating", "validated", "dispatch_planned", "ready_to_dispatch", "waiting_engine_ack", "waiting_launch_confirmation", "waiting_projectile_outcome"],
        waiting_engine_feedback: ["validating", "validated", "dispatch_planned", "ready_to_dispatch", "waiting_engine_ack", "waiting_engine_feedback"],
        feedback_received: ["validating", "validated", "dispatch_planned", "ready_to_dispatch", "waiting_engine_ack", "waiting_engine_feedback", "feedback_received"],
        outcome_evaluated: ["validating", "validated", "dispatch_planned", "ready_to_dispatch", "waiting_engine_ack", "waiting_engine_feedback", "feedback_received", "outcome_evaluated"],
        manual_required: ["validating", "validated", "dispatch_planned", "ready_to_dispatch", "waiting_engine_ack", "manual_required"],
        queued: ["validating", "queued"],
        assigned: ["validating", "queued", "assigned"],
        executing: ["validating", "queued", "assigned", "executing"],
        succeeded: ["validating", "queued", "assigned", "executing", "succeeded"],
        failed: ["validating", "queued", "assigned", "executing", "failed"],
        blocked: ["validating", "blocked"],
        cancelled: ["validating", "queued", "assigned", "executing", "failed", "replanning", "queued", "assigned", "executing", "failed"],
      },
      validating: {
        validated: ["validated"],
        dispatch_planned: ["validated", "dispatch_planned"],
        ready_to_dispatch: ["validated", "dispatch_planned", "ready_to_dispatch"],
        waiting_engine_ack: ["validated", "dispatch_planned", "ready_to_dispatch", "waiting_engine_ack"],
        waiting_launch_confirmation: ["validated", "dispatch_planned", "ready_to_dispatch", "waiting_engine_ack", "waiting_launch_confirmation"],
        waiting_projectile_outcome: ["validated", "dispatch_planned", "ready_to_dispatch", "waiting_engine_ack", "waiting_launch_confirmation", "waiting_projectile_outcome"],
        waiting_engine_feedback: ["validated", "dispatch_planned", "ready_to_dispatch", "waiting_engine_ack", "waiting_engine_feedback"],
        feedback_received: ["validated", "dispatch_planned", "ready_to_dispatch", "waiting_engine_ack", "waiting_engine_feedback", "feedback_received"],
        outcome_evaluated: ["validated", "dispatch_planned", "ready_to_dispatch", "waiting_engine_ack", "waiting_engine_feedback", "feedback_received", "outcome_evaluated"],
        manual_required: ["validated", "dispatch_planned", "ready_to_dispatch", "waiting_engine_ack", "manual_required"],
        replan_required: ["validated", "dispatch_planned", "replan_required"],
        queued: ["queued"],
        assigned: ["queued", "assigned"],
        executing: ["queued", "assigned", "executing"],
        succeeded: ["queued", "assigned", "executing", "succeeded"],
        failed: ["queued", "assigned", "executing", "failed"],
        blocked: ["blocked"],
        escalated: ["escalated"],
      },
      validated: {
        dispatch_planned: ["dispatch_planned"],
        ready_to_dispatch: ["dispatch_planned", "ready_to_dispatch"],
        waiting_engine_ack: ["dispatch_planned", "ready_to_dispatch", "waiting_engine_ack"],
        waiting_launch_confirmation: ["dispatch_planned", "ready_to_dispatch", "waiting_engine_ack", "waiting_launch_confirmation"],
        waiting_projectile_outcome: ["dispatch_planned", "ready_to_dispatch", "waiting_engine_ack", "waiting_launch_confirmation", "waiting_projectile_outcome"],
        waiting_engine_feedback: ["dispatch_planned", "ready_to_dispatch", "waiting_engine_ack", "waiting_engine_feedback"],
        feedback_received: ["dispatch_planned", "ready_to_dispatch", "waiting_engine_ack", "waiting_engine_feedback", "feedback_received"],
        outcome_evaluated: ["dispatch_planned", "ready_to_dispatch", "waiting_engine_ack", "waiting_engine_feedback", "feedback_received", "outcome_evaluated"],
        succeeded: ["dispatch_planned", "ready_to_dispatch", "waiting_engine_ack", "waiting_engine_feedback", "feedback_received", "outcome_evaluated", "succeeded"],
        manual_required: ["dispatch_planned", "ready_to_dispatch", "waiting_engine_ack", "manual_required"],
        failed: ["dispatch_planned", "failed"],
        blocked: ["dispatch_planned", "blocked"],
        replan_required: ["dispatch_planned", "replan_required"],
        queued: ["queued"],
      },
      dispatch_planned: {
        ready_to_dispatch: ["ready_to_dispatch"],
        waiting_engine_ack: ["ready_to_dispatch", "waiting_engine_ack"],
        waiting_launch_confirmation: ["ready_to_dispatch", "waiting_engine_ack", "waiting_launch_confirmation"],
        waiting_projectile_outcome: ["ready_to_dispatch", "waiting_engine_ack", "waiting_launch_confirmation", "waiting_projectile_outcome"],
        waiting_engine_feedback: ["ready_to_dispatch", "waiting_engine_ack", "waiting_engine_feedback"],
        feedback_received: ["ready_to_dispatch", "waiting_engine_ack", "waiting_engine_feedback", "feedback_received"],
        outcome_evaluated: ["ready_to_dispatch", "waiting_engine_ack", "waiting_engine_feedback", "feedback_received", "outcome_evaluated"],
        succeeded: ["ready_to_dispatch", "waiting_engine_ack", "waiting_engine_feedback", "feedback_received", "outcome_evaluated", "succeeded"],
        manual_required: ["ready_to_dispatch", "waiting_engine_ack", "manual_required"],
        failed: ["failed"],
        blocked: ["blocked"],
        replan_required: ["replan_required"],
      },
      waiting_approval: {
        ready_to_dispatch: ["ready_to_dispatch"],
        cancelled: ["cancelled"],
        escalated: ["escalated"],
      },
      ready_to_dispatch: {
        waiting_engine_ack: ["waiting_engine_ack"],
        waiting_projectile_outcome: ["waiting_engine_ack", "waiting_launch_confirmation", "waiting_projectile_outcome"],
        waiting_engine_feedback: ["waiting_engine_ack", "waiting_engine_feedback"],
        feedback_received: ["waiting_engine_ack", "waiting_engine_feedback", "feedback_received"],
        outcome_evaluated: ["waiting_engine_ack", "waiting_engine_feedback", "feedback_received", "outcome_evaluated"],
        succeeded: ["waiting_engine_ack", "waiting_engine_feedback", "feedback_received", "outcome_evaluated", "succeeded"],
        failed: ["failed"],
        replan_required: ["replan_required"],
      },
      waiting_engine_ack: {
        waiting_launch_confirmation: ["waiting_launch_confirmation"],
        waiting_projectile_outcome: ["waiting_launch_confirmation", "waiting_projectile_outcome"],
        waiting_engine_feedback: ["waiting_engine_feedback"],
        feedback_received: ["waiting_engine_feedback", "feedback_received"],
        outcome_evaluated: ["waiting_engine_feedback", "feedback_received", "outcome_evaluated"],
        succeeded: ["waiting_engine_feedback", "feedback_received", "outcome_evaluated", "succeeded"],
        manual_required: ["manual_required"],
        failed: ["failed"],
        replan_required: ["replan_required"],
      },
      waiting_launch_confirmation: {
        waiting_projectile_outcome: ["waiting_projectile_outcome"],
        waiting_engine_feedback: ["waiting_engine_feedback"],
        feedback_received: ["waiting_engine_feedback", "feedback_received"],
        outcome_evaluated: ["waiting_engine_feedback", "feedback_received", "outcome_evaluated"],
        succeeded: ["waiting_engine_feedback", "feedback_received", "outcome_evaluated", "succeeded"],
        manual_required: ["manual_required"],
        failed: ["failed"],
        replan_required: ["replan_required"],
      },
      waiting_projectile_outcome: {
        waiting_engine_feedback: ["waiting_engine_feedback"],
        feedback_received: ["feedback_received"],
        outcome_evaluated: ["feedback_received", "outcome_evaluated"],
        succeeded: ["feedback_received", "outcome_evaluated", "succeeded"],
        manual_required: ["manual_required"],
        failed: ["failed"],
        replan_required: ["replan_required"],
      },
      waiting_engine_feedback: {
        feedback_received: ["feedback_received"],
        outcome_evaluated: ["feedback_received", "outcome_evaluated"],
        succeeded: ["feedback_received", "outcome_evaluated", "succeeded"],
        manual_required: ["manual_required"],
        failed: ["failed"],
        replan_required: ["replan_required"],
      },
      feedback_received: {
        outcome_evaluated: ["outcome_evaluated"],
        succeeded: ["outcome_evaluated", "succeeded"],
        failed: ["outcome_evaluated", "failed"],
        manual_required: ["outcome_evaluated", "manual_required"],
        replan_required: ["outcome_evaluated", "replan_required"],
      },
      outcome_evaluated: {
        succeeded: ["succeeded"],
        failed: ["failed"],
        manual_required: ["manual_required"],
        replan_required: ["replan_required"],
      },
      queued: {
        assigned: ["assigned"],
        executing: ["assigned", "executing"],
        succeeded: ["assigned", "executing", "succeeded"],
        failed: ["assigned", "executing", "failed"],
      },
      assigned: {
        executing: ["executing"],
        succeeded: ["executing", "succeeded"],
        failed: ["executing", "failed"],
      },
      executing: {
        succeeded: ["succeeded"],
        failed: ["failed"],
      },
      failed: {
        replanning: ["replanning"],
        queued: ["replanning", "queued"],
        assigned: ["replanning", "queued", "assigned"],
        executing: ["replanning", "queued", "assigned", "executing"],
        succeeded: ["replanning", "queued", "assigned", "executing", "succeeded"],
      },
      blocked: {
        replanning: ["replanning"],
        queued: ["replanning", "queued"],
        assigned: ["replanning", "queued", "assigned"],
        executing: ["replanning", "queued", "assigned", "executing"],
      },
      replanning: {
        queued: ["queued"],
        assigned: ["queued", "assigned"],
        executing: ["queued", "assigned", "executing"],
        succeeded: ["queued", "assigned", "executing", "succeeded"],
        failed: ["queued", "assigned", "executing", "failed"],
      },
      replan_required: {
        replanning: ["replanning"],
        validated: ["validated"],
        dispatch_planned: ["validated", "dispatch_planned"],
        queued: ["replanning", "queued"],
        succeeded: ["succeeded"],
        failed: ["failed"],
        escalated: ["escalated"],
      },
      manual_required: {
        replanning: ["replanning"],
        cancelled: ["cancelled"],
        escalated: ["escalated"],
      },
    };
    return paths[from]?.[target] ?? [];
  }

  #dependenciesSatisfied(goal: TaskGoal): boolean {
    return goal.dependsOn.every((depId) => this.graph.get(depId)?.state === "succeeded");
  }

  #dependenciesTerminallyUnsatisfied(goal: TaskGoal): boolean {
    return goal.dependsOn.some((depId) => {
      const dep = this.graph.get(depId);
      return !dep || dep.state === "cancelled" || dep.state === "failed";
    });
  }

  #todoFromTaskGoal(goal: TaskGoal, tickId: number): TodoItem {
    if (goal.kind === "milestone") {
      throw new Error(`MILESTONE_NOT_EXECUTABLE: ${goal.taskGoalId}`);
    }
    const taskGoalDependsOn = goal.dependsOn;
    const todoDependsOn = taskGoalDependsOn.map((depId) => this.#todoIdFromTaskGoalId(depId));
    return {
      todoId: this.#todoIdFromTaskGoalId(goal.taskGoalId),
      title: goal.objective,
      description: goal.objective,
      state: "pending",
      goalId: goal.taskGoalId,
      executorId: goal.executorId,
      executorParams: goal.executorParams,
      priority: goal.priority,
      dependsOn: todoDependsOn,
      trigger: goal.trigger,
      createdAtTick: tickId,
      updatedAtTick: tickId,
      metadata: {
        source: "task-goal-runtime",
        taskGoalId: goal.taskGoalId,
        taskGoalDependsOn,
        todoDependsOn,
        parentGlobalGoalId: goal.parentGlobalGoalId,
      },
    };
  }

  /**
   * Final-goal closure is deliberately separate from periodic planning. Once
   * every physical branch is resolved and no faction-visible opposing target
   * remains actionable, only a supervisor receives the compact assessment
   * prompt. This prevents another full three-role planning round at the end.
   */
  #maybeStartGlobalGoalClosure(input: TaskGoalRuntimeTickInput): boolean {
    if (!this.orchestrator) return false;
    const evidenceState = input.stageGateEvidenceState ?? input.worldStateSummary;
    let started = false;
    for (const globalGoal of this.#globalGoals.values()) {
      if (!this.#globalGoalClosureReady(globalGoal, evidenceState)) continue;
      const fingerprint = `${this.graph.revision()}:${input.worldSnapshotHash}`;
      if (this.#lastClosureFingerprintByGlobalGoal.get(globalGoal.globalGoalId) === fingerprint) {
        continue;
      }
      this.#lastClosureFingerprintByGlobalGoal.set(globalGoal.globalGoalId, fingerprint);
      this.journal.append({
        type: "global_goal.closure.ready",
        globalGoalId: globalGoal.globalGoalId,
        tickId: input.tickId,
        worldSnapshotHash: input.worldSnapshotHash,
        reason: "all physical branches are resolved and no actionable opposing target remains",
      });
      const closureEvidence = {
        currentTargetCount: this.#remainingActionableTargets(evidenceState).length,
        unresolvedPhysicalAttemptCount: this.graph.list().filter((goal) =>
          goal.parentGlobalGoalId === globalGoal.globalGoalId &&
          (goal.kind ?? "action") === "action" &&
          COMMAND_IN_FLIGHT_ACTION_STATES.has(goal.state)
        ).length,
        availableOperationalExecutorCount: this.catalog.all().filter((entry) =>
          entry.availability === "available" &&
          !isPlannerInternalExecutor(entry) &&
          isTargetResolvedAction(entry.engineAction)
        ).length,
      };
      const closureWorldState = {
        ...(input.worldStateSummary ?? {}),
        closureEvidence,
      };
      const closureStageGateEvidence = {
        ...(input.stageGateEvidenceState ?? input.worldStateSummary ?? {}),
        closureEvidence,
      };
      const supervisorCount = this.orchestrator.onGlobalGoalClosureReady(globalGoal.globalGoalId, {
        globalGoal,
        tickId: input.tickId,
        worldSnapshotHash: input.worldSnapshotHash,
        eventCursor: input.eventCursor,
        worldStateSummary: closureWorldState,
        stageGateEvidenceState: closureStageGateEvidence,
        recentEvents: input.recentEvents,
        sessionMemory: input.sessionMemory,
      });
      if (supervisorCount === 0) {
        this.#completeGlobalGoalFromRuntimeEvidence(globalGoal.globalGoalId, {
          agentRunId: `runtime-closure-${input.tickId}`,
          parentRunId: undefined,
          agent: {
            agentId: "runtime-evidence-evaluator",
            authorityLevel: "supervisor",
          } as AgentContract,
          trigger: { type: "global_goal_closure", id: globalGoal.globalGoalId, globalGoalId: globalGoal.globalGoalId },
          worldSnapshotHash: input.worldSnapshotHash,
          eventCursor: input.eventCursor,
          taskGoalGraphRevision: this.graph.revision(),
          executorCatalogVersion: this.catalog.version(),
          availableExecutors: [],
          visibleTaskGoals: this.graph.list(),
          globalGoal,
          worldStateSummary: closureWorldState,
          stageGateEvidenceState: closureStageGateEvidence,
          recentEvents: input.recentEvents,
          sessionMemory: input.sessionMemory,
        }, "no supervisor is configured for final closure");
      }
      started = true;
    }
    return started;
  }

  #globalGoalClosureReady(
    globalGoal: GlobalGoal,
    worldStateSummary?: Record<string, unknown>,
  ): boolean {
    if (!this.#globalGoalPhysicalClosureCandidate(globalGoal, worldStateSummary)) return false;
    const hasOperationalPlanner = this.#contracts.some((contract) =>
      contract.authorityLevel !== "supervisor" && contract.authorityLevel !== "human_required",
    );
    return !hasOperationalPlanner ||
      this.#lastNoopPlanningRevisionByGlobalGoal.get(globalGoal.globalGoalId) === this.graph.revision();
  }

  #globalGoalPhysicalClosureCandidate(
    globalGoal: GlobalGoal,
    worldStateSummary?: Record<string, unknown>,
  ): boolean {
    if (globalGoal.state !== "active") return false;
    const children = this.graph.list().filter((goal) => goal.parentGlobalGoalId === globalGoal.globalGoalId);
    if (!children.some((goal) => (goal.kind ?? "action") === "action")) return false;
    if (children.some((goal) => !this.#taskGoalResolvedForClosure(goal, worldStateSummary))) return false;
    return this.#remainingActionableTargets(worldStateSummary).length === 0;
  }

  #taskGoalResolvedForClosure(
    goal: TaskGoal,
    worldStateSummary?: Record<string, unknown>,
  ): boolean {
    if (["succeeded", "cancelled"].includes(goal.state)) return true;
    return (goal.kind ?? "action") === "action" &&
      this.#taskGoalTargetSatisfied(goal, worldStateSummary);
  }

  #taskGoalTargetSatisfied(
    goal: TaskGoal,
    worldStateSummary?: Record<string, unknown>,
  ): boolean {
    if ((goal.kind ?? "action") !== "action") return false;
    const targetId = this.#nonEmptyString(
      goal.successCriteria.targetId ??
      goal.executorParams.targetId ??
      goal.executorParams.target_id ??
      goal.preconditions.targetId,
    );
    if (!targetId) return false;
    const accepted = new Set(
      (Array.isArray(goal.successCriteria.acceptedTargetEffects)
        ? goal.successCriteria.acceptedTargetEffects
        : ["destroyed", "disabled", "invalid", "removed"])
        .map((value) => String(value).trim().toLowerCase())
        .filter(Boolean),
    );
    const target = this.#targetEvidenceRecords(worldStateSummary).find((candidate) =>
      [candidate.targetId, candidate.id, candidate.canonicalTargetId, candidate.semanticId, candidate.fireSourceId]
        .some((value) => String(value ?? "") === targetId),
    );
    if (!target) return false;
    const effects = [
      target.effectState,
      target.effect,
      target.engineStatus,
      target.discoveryStatus,
      target.status,
      target.state,
    ].map((value) => String(value ?? "").trim().toLowerCase()).filter(Boolean);
    return effects.some((effect) =>
      [...accepted].some((value) => effect === value || effect.includes(value)) ||
      ["destroyed", "disabled", "invalid", "removed", "terminal", "dead"]
        .some((value) => effect === value || effect.includes(value)),
    );
  }

  #remainingActionableTargets(
    worldStateSummary?: Record<string, unknown>,
  ): Array<Record<string, unknown>> {
    return projectCurrentTargets(worldStateSummary);
  }

  #targetEvidenceRecords(
    worldStateSummary?: Record<string, unknown>,
  ): Array<Record<string, unknown>> {
    return [
      ...this.#recordArray(worldStateSummary?.targets),
      ...this.#recordArray(worldStateSummary?.terminalTargets),
      ...this.#recordArray(worldStateSummary?.tracks),
    ];
  }

  #targetRecordIds(target: Record<string, unknown>): string[] {
    return Array.from(new Set([
      target.targetId,
      target.id,
      target.canonicalTargetId,
      target.semanticId,
      target.fireSourceId,
    ].map((value) => this.#nonEmptyString(value)).filter((value): value is string => Boolean(value))));
  }

  #targetRecordTerminal(target: Record<string, unknown>): boolean {
    return [
      target.effectState,
      target.effect,
      target.engineStatus,
      target.discoveryStatus,
      target.status,
      target.state,
    ].map((value) => String(value ?? "").trim().toLowerCase())
      .some((value) => ["destroyed", "disabled", "invalid", "removed", "terminal", "dead"]
        .some((terminal) => value === terminal || value.includes(terminal)));
  }

  #recordArray(value: unknown): Array<Record<string, unknown>> {
    return Array.isArray(value)
      ? value.filter((entry): entry is Record<string, unknown> =>
          Boolean(entry && typeof entry === "object" && !Array.isArray(entry)))
      : [];
  }

  #refreshGlobalGoalStates(tickId: number): void {
    if (!this.config.autoCompleteGlobalGoalOnChildSuccess) return;
    for (const globalGoal of this.#globalGoals.values()) {
      if (globalGoal.state !== "active") continue;
      const children = this.graph.list()
        .filter((goal) => goal.parentGlobalGoalId === globalGoal.globalGoalId);
      if (children.length === 0) continue;
      const actionChildren = children.filter((goal) => (goal.kind ?? "action") === "action");
      if (actionChildren.length === 0) continue;
      const allSucceeded = children.every((goal) => goal.state === "succeeded");
      if (!allSucceeded) continue;
      const before = globalGoal;
      const after: GlobalGoal = {
        ...globalGoal,
        state: "succeeded",
        updatedAtTick: tickId,
        executionReport: this.#buildGlobalGoalExecutionReport({
          globalGoal,
          conclusion: {
            outcome: "succeeded",
            reason: "all child TaskGoals completed successfully",
            summary: "运行时证据表明最终目标下的全部行动与阶段目标均已成功。",
            assessment: ["全部子 TaskGoal 已进入 succeeded 状态"],
            remainingWork: [],
            evidenceRefs: children.map((goal) => `task-goal:${goal.taskGoalId}:succeeded`),
          },
          assessedByAgentId: "runtime-evidence-evaluator",
          agentRunId: `runtime-auto-complete-${tickId}`,
          authority: "runtime_evidence",
          tickId,
          worldSnapshotHash: this.#lastWorldSnapshotHash,
          worldStateSummary: this.#lastWorldStateSummary,
        }),
      };
      this.#globalGoals.set(after.globalGoalId, after);
      this.journal.append({
        type: "global_goal.state.changed",
        before,
        after,
        reason: "all child task goals succeeded",
      });
      this.journal.append({
        type: "global_goal.report.generated",
        globalGoal: after,
        report: after.executionReport!,
      });
    }
  }

  #applyGlobalGoalConclusion(
    agent: AgentContract,
    conclusion: AgentGlobalGoalConclusion | undefined,
    input: import("../agents/agent-loop-runner.js").AgentLoopInput,
  ): void {
    if (!conclusion) return;
    const globalGoalId = input.globalGoal?.globalGoalId ?? input.missionGoal?.missionGoalId;
    const globalGoal = globalGoalId ? this.#globalGoals.get(globalGoalId) : undefined;
    const reject = (reason: string) => {
      this.journal.append({
        type: "global_goal.conclusion.rejected",
        globalGoalId: globalGoalId ?? "unknown",
        agentId: agent.agentId,
        agentRunId: input.agentRunId,
        tickId: this.#tickIdFromSnapshot(input.worldStateSummary),
        conclusion,
        reason,
      });
    };
    if (agent.authorityLevel !== "supervisor") return reject("only a supervisor may conclude the final goal");
    if (!globalGoal || globalGoal.state !== "active") return reject("final goal is not active");
    const tickId = this.#tickIdFromSnapshot(input.worldStateSummary);
    const evidenceState = input.stageGateEvidenceState ?? input.worldStateSummary;
    const conclusionEvidenceState = this.#lastWorldStateSummary ?? evidenceState;
    const remainingTargets = this.#remainingActionableTargets(conclusionEvidenceState);
    if (remainingTargets.length > 0) {
      this.#lastClosureFingerprintByGlobalGoal.delete(globalGoal.globalGoalId);
      this.#globalPlanningWakeGoalIds.add(globalGoal.globalGoalId);
      return reject(`current opposing targets remain: ${remainingTargets
        .map((target) => currentTargetId(target))
        .filter((value): value is string => Boolean(value))
        .join(", ")}`);
    }
    for (const goal of this.graph.list().filter((candidate) =>
      candidate.parentGlobalGoalId === globalGoal.globalGoalId &&
      (candidate.kind ?? "action") === "action" &&
      !["succeeded", "cancelled"].includes(candidate.state) &&
      this.#taskGoalTargetSatisfied(candidate, conclusionEvidenceState)
    )) {
      const completed = this.graph.completeActionFromEvidence(goal.taskGoalId, tickId);
      if (!completed.ok) continue;
      this.journal.append({
        type: "task_goal.state.changed",
        before: goal,
        after: completed.taskGoal,
        reason: "authoritative target evidence finalized action before global-goal conclusion",
      });
    }
    const children = this.graph.list().filter((goal) => goal.parentGlobalGoalId === globalGoal.globalGoalId);
    const actionChildren = children.filter((goal) => (goal.kind ?? "action") === "action");
    if (actionChildren.length === 0) return reject("at least one physical action TaskGoal is required before convergence");
    const unresolved = children.filter((goal) =>
      !this.#taskGoalResolvedForClosure(
        goal,
        conclusionEvidenceState,
      ),
    );
    if (unresolved.length > 0) {
      return reject(`TaskGoals are still unresolved: ${unresolved.map((goal) => goal.taskGoalId).join(", ")}`);
    }

    const report = this.#buildGlobalGoalExecutionReport({
      globalGoal,
      conclusion,
      assessedByAgentId: agent.agentId,
      agentRunId: input.agentRunId,
      authority: "agent_assessment",
      tickId,
      worldSnapshotHash: input.worldSnapshotHash,
      worldStateSummary: conclusionEvidenceState,
    });
    const after: GlobalGoal = {
      ...globalGoal,
      state: conclusion.outcome === "succeeded" ? "succeeded" : "failed",
      updatedAtTick: tickId,
      executionReport: report,
    };
    this.#globalGoals.set(after.globalGoalId, after);
    this.journal.append({ type: "global_goal.conclusion.accepted", before: globalGoal, after, report });
    this.journal.append({
      type: "global_goal.state.changed",
      before: globalGoal,
      after,
      reason: `supervisor conclusion: ${conclusion.outcome}`,
    });
    this.journal.append({ type: "global_goal.report.generated", globalGoal: after, report });
    this.orchestrator?.stop();
  }

  #completeGlobalGoalFromRuntimeEvidence(
    globalGoalId: string,
    input: import("../agents/agent-loop-runner.js").AgentLoopInput,
    reason: string,
  ): void {
    const globalGoal = this.#globalGoals.get(globalGoalId);
    const evidenceState = this.#lastWorldStateSummary ?? input.stageGateEvidenceState ?? input.worldStateSummary;
    if (!globalGoal || !this.#globalGoalClosureReady(globalGoal, evidenceState)) return;
    const children = this.graph.list().filter((goal) => goal.parentGlobalGoalId === globalGoalId);
    const tickId = this.#tickIdFromSnapshot(input.worldStateSummary);
    const conclusion: AgentGlobalGoalConclusion = {
      outcome: "succeeded",
      reason: "运行时证据确认所有物理任务分支已经结束，且当前阵营不存在可继续分配的敌方目标。",
      summary: "最终目标已经完成收束：相关阶段目标与打击任务均已获得终态证据，没有剩余有效行动需要继续规划。",
      assessment: [
        `共形成 ${children.length} 个 TaskGoal，其中行动 ${children.filter((goal) => (goal.kind ?? "action") === "action").length} 个。`,
        "范围毁伤和其他行动产生的目标终态证据均按任务目标完成结果计入，原始命令结果仍保留用于执行质量评估。",
        `指挥员汇总未能完成，已使用确定性运行时证据生成兜底报告：${reason}。`,
      ],
      remainingWork: [],
      evidenceRefs: children
        .filter((goal) => this.#taskGoalResolvedForClosure(goal, evidenceState))
        .map((goal) => `task-goal:${goal.taskGoalId}:${goal.state}`),
    };
    const report = this.#buildGlobalGoalExecutionReport({
      globalGoal,
      conclusion,
      assessedByAgentId: "runtime-evidence-evaluator",
      agentRunId: input.agentRunId,
      authority: "runtime_evidence",
      tickId,
      worldSnapshotHash: input.worldSnapshotHash,
      worldStateSummary: evidenceState,
    });
    const after: GlobalGoal = {
      ...globalGoal,
      state: "succeeded",
      updatedAtTick: tickId,
      executionReport: report,
    };
    this.#globalGoals.set(globalGoalId, after);
    this.journal.append({ type: "global_goal.runtime_concluded", before: globalGoal, after, report, reason });
    this.journal.append({
      type: "global_goal.state.changed",
      before: globalGoal,
      after,
      reason: "runtime evidence closure fallback",
    });
    this.journal.append({ type: "global_goal.report.generated", globalGoal: after, report });
    this.orchestrator?.stop();
  }

  #buildGlobalGoalExecutionReport(input: {
    globalGoal: GlobalGoal;
    conclusion: AgentGlobalGoalConclusion;
    assessedByAgentId: string;
    agentRunId: string;
    authority: GlobalGoalExecutionReport["authority"];
    tickId: number;
    worldSnapshotHash?: string;
    worldStateSummary?: Record<string, unknown>;
  }): GlobalGoalExecutionReport {
    const children = this.graph.list().filter((goal) => goal.parentGlobalGoalId === input.globalGoal.globalGoalId);
    const completed = children.filter((goal) =>
      this.#taskGoalResolvedForClosure(goal, input.worldStateSummary),
    );
    const unresolved = children.filter((goal) =>
      !this.#taskGoalResolvedForClosure(goal, input.worldStateSummary),
    );
    const childIds = new Set(children.map((goal) => goal.taskGoalId));
    const commandIds = new Set<string>();
    const outcomes = new Map<string, Extract<import("./session-journal.js").SessionJournalEvent, { type: "dispatch.command.outcome" }>>();
    for (const event of this.journal.events()) {
      if (event.type === "dispatch.command.created" && childIds.has(event.taskGoalId)) {
        commandIds.add(event.commandId);
      }
      if (event.type === "dispatch.command.outcome" && childIds.has(event.taskGoalId)) {
        commandIds.add(event.commandId);
        outcomes.set(event.commandId, event);
      }
    }
    const outcomeEvents = [...outcomes.values()];
    const remainingTargets = this.#remainingActionableTargets(input.worldStateSummary).map((target) => ({
      targetId: currentTargetId(target)!,
      targetName: this.#nonEmptyString(target.targetName ?? target.name ?? target.displayName),
      targetRole: this.#nonEmptyString(target.targetRole),
      discoveryStatus: this.#nonEmptyString(target.discoveryStatus ?? target.status),
      lastUpdateTick: this.#finiteInteger(target.lastUpdateTick ?? target.updatedAtTick),
    }));
    return {
      reportId: `${input.globalGoal.globalGoalId}:report:${input.tickId}:${input.agentRunId}`,
      globalGoalId: input.globalGoal.globalGoalId,
      objective: input.globalGoal.objective,
      outcome: input.conclusion.outcome,
      reason: input.conclusion.reason,
      summary: input.conclusion.summary,
      assessedByAgentId: input.assessedByAgentId,
      agentRunId: input.agentRunId,
      authority: input.authority,
      tickId: input.tickId,
      worldSnapshotHash: input.worldSnapshotHash,
      snapshotRef: this.#nonEmptyString(input.worldStateSummary?.snapshotRef),
      createdAt: new Date().toISOString(),
      taskGoals: {
        total: children.length,
        actions: children.filter((goal) => (goal.kind ?? "action") === "action").length,
        milestones: children.filter((goal) => goal.kind === "milestone").length,
        succeeded: children.filter((goal) => goal.state === "succeeded").length,
        cancelled: children.filter((goal) => goal.state === "cancelled").length,
        unresolved: unresolved.length,
        completedTaskGoalIds: completed.map((goal) => goal.taskGoalId),
        unresolvedTaskGoalIds: unresolved.map((goal) => goal.taskGoalId),
      },
      execution: {
        commandCount: commandIds.size,
        succeeded: outcomeEvents.filter((event) => event.outcome.result === "succeeded").length,
        replanRequired: outcomeEvents.filter((event) => event.outcome.result === "replan_required").length,
        offTarget: outcomeEvents.filter((event) => event.outcome.attemptResult === "off_target").length,
        failed: outcomeEvents.filter((event) => event.outcome.result === "failed").length,
      },
      remainingTargets,
      assessment: [...input.conclusion.assessment],
      remainingWork: [...input.conclusion.remainingWork],
      evidenceRefs: [...input.conclusion.evidenceRefs],
    };
  }

  #tickIdFromSnapshot(worldStateSummary?: Record<string, unknown>): number {
    return this.#finiteInteger(worldStateSummary?.tickId ?? worldStateSummary?.tickTime) ?? 0;
  }

  #finiteInteger(value: unknown): number | undefined {
    const parsed = typeof value === "number" ? value : Number(value);
    return Number.isFinite(parsed) && parsed >= 0 ? Math.trunc(parsed) : undefined;
  }

  #objectiveText(value: unknown): string | undefined {
    if (typeof value === "string" && value.trim().length > 0) {
      return value.trim();
    }
    if (value && typeof value === "object") {
      const record = value as Record<string, unknown>;
      const type = this.#nonEmptyString(record.type);
      const successSignal = this.#nonEmptyString(record.successSignal);
      return [type, successSignal ? `success=${successSignal}` : undefined]
        .filter((entry): entry is string => Boolean(entry))
        .join(" ");
    }
    return undefined;
  }

  #nonEmptyString(value: unknown): string | undefined {
    return typeof value === "string" && value.trim().length > 0
      ? value.trim()
      : undefined;
  }

  #nonEmptyStrings(value: unknown): string[] {
    return Array.isArray(value)
      ? value.filter((entry): entry is string => typeof entry === "string" && entry.trim().length > 0)
      : [];
  }

  #consumeMeaningfulPlanningEvent(events: Array<Record<string, unknown>>): boolean {
    const meaningful = new Set([
      "target_detected",
      "target_removed",
      "target_destroyed",
      "target_disabled",
      "target_effect_changed",
      "resource_changed",
      "executor_unavailable",
      "command_failed",
      "command_rejected",
      "suppression_established",
      "suppression_lost",
    ]);
    let found = false;
    for (const event of events) {
      const type = String(event.type ?? event.eventType ?? event.event_type ?? "").trim().toLowerCase();
      if (!meaningful.has(type)) continue;
      const eventId = this.#nonEmptyString(event.eventId ?? event.id) ?? [
        type,
        String(event.tickId ?? event.tick ?? "unknown"),
        String(event.targetId ?? event.entityId ?? event.agentId ?? "unknown"),
      ].join(":");
      if (this.#consumedGlobalPlanningEventIds.has(eventId)) continue;
      this.#consumedGlobalPlanningEventIds.add(eventId);
      found = true;
    }
    if (this.#consumedGlobalPlanningEventIds.size > 4096) {
      const retained = [...this.#consumedGlobalPlanningEventIds].slice(-2048);
      this.#consumedGlobalPlanningEventIds = new Set(retained);
    }
    return found;
  }

  #isFailureEvent(event: Record<string, unknown>): boolean {
    const feedback = event.feedback && typeof event.feedback === "object" && !Array.isArray(event.feedback)
      ? event.feedback as Record<string, unknown>
      : {};
    const payload = feedback.payload && typeof feedback.payload === "object" && !Array.isArray(feedback.payload)
      ? feedback.payload as Record<string, unknown>
      : {};
    return [feedback.type, payload.type, payload.status, payload.result, payload.outcome]
      .some((value) => ["failed", "failure", "error", "rejected", "timeout", "aborted"]
        .includes(String(value ?? "").trim().toLowerCase()));
  }

  #sanitizeId(value: string): string {
    const sanitized = value.replace(/[^a-zA-Z0-9_-]+/g, "_");
    return sanitized.length > 0 ? sanitized : "unknown";
  }

  #todoIdFromTaskGoalId(taskGoalId: string): string {
    return `taskgoal_${this.#sanitizeId(taskGoalId)}`;
  }
}
