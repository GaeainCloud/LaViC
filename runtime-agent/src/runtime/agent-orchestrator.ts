import { createHash } from "node:crypto";
import type { MissionGoal } from "./mission-goal.js";

import type { AgentContract } from "../agents/agent-contract.js";
import type { AgentRunRecord } from "../agents/agent-run-record.js";
import type {
  TaskGoal,
  TaskGoalPatch,
  TaskGoalApplyResult,
} from "./task-goal-types.js";
import type {
  ExecutorCatalogEntry,
} from "./executor-catalog.js";
import type { EventPlanningTrigger } from "./event-router.js";
import type {
  PermissionDecision,
  ApprovalTaskPayload,
} from "./permission-arbiter.js";
import { PermissionArbiter } from "./permission-arbiter.js";
import type { PermissionContext } from "./permission-arbiter.js";
import { TaskGoalValidator } from "./task-goal-validator.js";
import { TaskGoalGraph } from "./task-goal-graph.js";
import { SessionJournal } from "./session-journal.js";
import type { SessionJournalEvent } from "./session-journal.js";
import { ExecutorCatalogStore } from "./executor-catalog.js";
import type { ApprovalTaskClient, ApprovalTaskCreated } from "./approval-task-client.js";
import type { AgentLoopRunner, AgentLoopInput, AgentLoopResult } from "../agents/agent-loop-runner.js";
import {
  normalizeTaskGoalExecutorParams,
  normalizeTaskGoalPatchExecutorParams,
  taskGoalSemanticKey,
} from "./task-goal-executor-params.js";
import {
  selectTaskGoalsForAgentLoop,
  scopeTaskGoalRecentEventsForAgent,
  scopeTaskGoalWorldStateForAgent,
} from "./task-goal-context-view.js";
import {
  buildDeterministicAssignment,
  canonicalizeDeterministicAssignmentPatches,
  type DeterministicAssignmentPolicy,
} from "./deterministic-assignment.js";

const MIN_PENDING_FOLLOW_UP_TICK_INTERVAL = 4;
const MIN_SEMANTIC_TRIGGER_TICK_INTERVAL = 8;
const MAX_NOOP_CACHE_ENTRIES = 2_048;

function mustPreservePendingTrigger(
  active: AgentRunRecord["trigger"],
  pending: AgentRunRecord["trigger"],
): boolean {
  if (pending.type === "global_goal_closure") return true;
  const failureTypes = new Set(["task_goal_failed", "task_goal_blocked"]);
  return failureTypes.has(pending.type) &&
    (pending.id !== active.id || pending.type !== active.type);
}

function durablePendingTriggerKey(trigger: AgentRunRecord["trigger"]): string | undefined {
  if (
    trigger.type !== "task_goal_failed" &&
    trigger.type !== "task_goal_blocked" &&
    trigger.type !== "global_goal_closure"
  ) {
    return undefined;
  }
  return `${trigger.type}:${trigger.id}`;
}

// ---------------------------------------------------------------------------
// AgentOrchestrator config
// ---------------------------------------------------------------------------

export interface AgentOrchestratorConfig {
  beforeRun?: (agent: AgentContract, context: AgentPlanningContext) => boolean;
  applyResult?: (agent: AgentContract, result: AgentLoopResult, input: AgentLoopInput) => void;
  applyConclusion?: (agent: AgentContract, result: AgentLoopResult, input: AgentLoopInput) => void;
  onRunCompleted?: (agent: AgentContract, result: AgentLoopResult, input: AgentLoopInput) => void;
  /** Called after the default patch pipeline has committed or rejected a run. */
  onRunApplied?: (
    agent: AgentContract,
    result: AgentLoopResult,
    input: AgentLoopInput,
    outcome: AgentPatchApplyOutcome,
  ) => void;
  contracts: AgentContract[];
  catalog: ExecutorCatalogStore;
  graph: TaskGoalGraph;
  journal: SessionJournal;
  audit?: {
    write(entry: Record<string, unknown>): Promise<void>;
  };
  arbiter: PermissionArbiter;
  validator: TaskGoalValidator;
  approvalClient: ApprovalTaskClient;
  loopRunner: AgentLoopRunner;
  assignmentPolicies?: DeterministicAssignmentPolicy[];
  /** Maximum attempt number in one same-target retry branch. */
  sameTargetRetryLimit?: number;
  normalizePatch?: (
    patch: TaskGoalPatch,
    goals: Map<string, TaskGoal>,
    context: AgentPatchSubmitContext,
  ) => TaskGoalPatch;
  mode: "shadow" | "active";
}

export type AgentPatchApplyOutcome = {
  status: "not_applicable" | "committed" | "partially_applied" | "rejected" | "delegated";
  graphRevision: number;
  appliedTaskGoalIds: string[];
  code?: string;
  reason?: string;
};

export interface AgentPlanningContext {
  missionGoal?: MissionGoal;
  globalGoal?: { globalGoalId: string; objective: string; state?: string };
  tickId: number;
  worldSnapshotHash: string;
  eventCursor?: string;
  worldStateSummary?: Record<string, unknown>;
  /** Complete faction-visible evidence used for deterministic stage-gate binding and validation. */
  stageGateEvidenceState?: Record<string, unknown>;
  recentEvents?: Array<Record<string, unknown>>;
  deferredRecoveryTaskGoalIds?: string[];
  sessionMemory?: string;
}

type PendingAgentRun = {
  agent: AgentContract;
  trigger: AgentRunRecord["trigger"];
  context: AgentPlanningContext;
  activeRunKey: string;
  runKey: string;
  semanticKey?: string;
  graphRevision: number;
  coalescedCount: number;
};

type LastSemanticAgentRun = {
  tickId: number;
  graphRevision: number;
  runKey: string;
};

type PendingSemanticAgentRun = LastSemanticAgentRun & {
  activeRunKey: string;
};

type LastNoopAgentRun = {
  agentRunId: string;
  semanticKey: string;
  tickId: number;
  graphRevision: number;
  executorCatalogVersion: string;
  materialFingerprint: string;
  runKey: string;
};

type AgentPatchSubmitContext = Omit<PermissionContext, "catalogExecutor"> & {
  /** Canonical root for every create patch produced in this planning run. */
  globalGoalId?: string;
  recentEvents?: Array<Record<string, unknown>>;
  worldStateSummary?: Record<string, unknown>;
  stageGateEvidenceState?: Record<string, unknown>;
  /** Executor ids already reserved by sibling actions in the same atomic plan. */
  reservedExecutorIds?: string[];
};

export type TaskGoalApprovalRecord = {
  taskGoalId: string;
  taskId?: string;
  status: "pending" | "approved" | "rejected";
  approvalType: ApprovalTaskPayload["approvalType"];
  reason: string;
  requestedBy: string;
  requestedAtTick: number;
  decidedBy?: string;
  decidedAtTick?: number;
  decisionReason?: string;
};

type InternalTaskGoalApproval = TaskGoalApprovalRecord & {
  payload: ApprovalTaskPayload;
  pendingPatch?: TaskGoalPatch;
  patchApplied: boolean;
  priorState?: TaskGoal["state"];
  agentGroup?: string;
  worldStateSummary?: Record<string, unknown>;
};

// ---------------------------------------------------------------------------
// AgentOrchestrator
// ---------------------------------------------------------------------------

export class AgentOrchestrator {
  #closed = false;
  #abort = new AbortController();
  #config: AgentOrchestratorConfig;
  #activeRuns: Map<string, Promise<AgentLoopResult>> = new Map();
  #activeRunKeyByAgent = new Map<string, string>();
  #pendingRunsByAgent = new Map<string, PendingAgentRun[]>();
  #lastSemanticRunByKey = new Map<string, LastSemanticAgentRun>();
  #pendingSemanticRunByKey = new Map<string, PendingSemanticAgentRun>();
  #noopRunByCacheKey = new Map<string, LastNoopAgentRun>();
  #agentsWithEmptyExecutorCatalog = new Set<string>();
  #approvalsByTaskGoal = new Map<string, InternalTaskGoalApproval>();

  constructor(config: AgentOrchestratorConfig) {
    this.#config = config;
  }

  get config(): Readonly<AgentOrchestratorConfig> {
    return this.#config;
  }

  stop(): void {
    this.#closed = true;
    this.#abort.abort();
    this.#pendingRunsByAgent.clear();
  }

  async waitForIdle(): Promise<void> {
    while (this.#activeRuns.size) await Promise.allSettled([...this.#activeRuns.values()]);
  }
  hasActiveRuns(): boolean { return this.#activeRuns.size > 0; }

  approvals(): TaskGoalApprovalRecord[] {
    return [...this.#approvalsByTaskGoal.values()].map(({ payload: _payload, pendingPatch: _patch, patchApplied: _applied, priorState: _state, agentGroup: _group, worldStateSummary: _world, ...record }) =>
      structuredClone(record)
    );
  }

  approvalFor(taskGoalId: string): TaskGoalApprovalRecord | undefined {
    const approval = this.#approvalsByTaskGoal.get(taskGoalId);
    if (!approval) return undefined;
    const { payload: _payload, pendingPatch: _patch, patchApplied: _applied, priorState: _state, agentGroup: _group, worldStateSummary: _world, ...record } = approval;
    return structuredClone(record);
  }

  isApprovalGranted(taskGoalId: string): boolean {
    return this.#approvalsByTaskGoal.get(taskGoalId)?.status === "approved";
  }

  requestTaskGoalApproval(input: {
    taskGoal: TaskGoal;
    tickId: number;
    reason: string;
    approvalType?: ApprovalTaskPayload["approvalType"];
  }): TaskGoalApprovalRecord {
    const previous = this.#approvalsByTaskGoal.get(input.taskGoal.taskGoalId);
    if (previous?.status === "pending") return this.approvalFor(input.taskGoal.taskGoalId)!;
    const agent = this.#config.contracts.find((candidate) =>
      candidate.agentId === input.taskGoal.ownerAgentId
    );
    const payload: ApprovalTaskPayload = {
      approvalType: input.approvalType ?? "high_risk_executor",
      agentRunId: input.taskGoal.sourceAgentRunId,
      requestingAgentId: input.taskGoal.ownerAgentId,
      requiredAuthority: "human_required",
      taskGoalPatch: taskGoalAsCreatePatch(input.taskGoal, input.reason),
      worldSnapshotHash: `tick-${input.tickId}`,
      taskGoalGraphRevision: this.#config.graph.revision(),
      executorCatalogVersion: this.#config.catalog.version(),
      agentContractHash: agent?.sourceHash ?? "runtime-dispatch",
      reason: input.reason,
      options: ["approve", "reject", "request_replan"],
    };
    this.#registerApproval({
      payload,
      taskGoal: input.taskGoal,
      tickId: input.tickId,
      patchApplied: true,
    });
    return this.approvalFor(input.taskGoal.taskGoalId)!;
  }

  async resolveTaskGoalApproval(input: {
    taskGoalId: string;
    decision: "approve" | "reject";
    decidedBy: string;
    reason?: string;
    tickId: number;
  }): Promise<TaskGoalApprovalRecord> {
    const approval = this.#approvalsByTaskGoal.get(input.taskGoalId);
    if (!approval) throw new Error(`TaskGoal ${input.taskGoalId} has no pending approval`);
    if (approval.status !== "pending") throw new Error(`TaskGoal ${input.taskGoalId} approval is already ${approval.status}`);
    if (approval.taskId && this.#config.approvalClient.resolveApprovalTask) {
      const current = await this.#config.approvalClient.getApprovalResult(approval.taskId);
      if (current.status === "pending") {
        await this.#config.approvalClient.resolveApprovalTask(
          approval.taskId,
          input.decision,
          input.decidedBy,
          input.reason,
        );
      }
    }

    const goal = this.#config.graph.get(input.taskGoalId);
    if (!goal) throw new Error(`TaskGoal ${input.taskGoalId} no longer exists`);
    let after = goal;
    if (input.decision === "approve") {
      if (!approval.patchApplied && approval.pendingPatch) {
        const patch = withCurrentRevision(approval.pendingPatch, goal.revision);
        const validation = this.#config.validator.validatePatch(
          patch,
          this.#config.graph.snapshotMap(),
          { agentGroup: approval.agentGroup, worldStateSummary: approval.worldStateSummary },
        );
        if (!validation.ok) throw new Error(`Approved TaskGoal no longer validates: ${validation.errors.map((error) => error.code).join(", ")}`);
        const applied = this.#config.graph.applyPatch({ patch, tickId: input.tickId });
        if (!applied.ok) throw new Error(applied.reason);
        after = applied.taskGoal;
      }
      if (after.state === "waiting_approval") {
        const target = approval.priorState === "manual_required"
          ? "replan_required"
          : after.kind === "milestone" ? "validating" : "validated";
        const moved = this.#config.graph.markState({
          taskGoalId: after.taskGoalId,
          from: "waiting_approval",
          to: target,
          tickId: input.tickId,
          reason: input.reason ?? "human approved TaskGoal",
        });
        if (!moved.ok) throw new Error(moved.reason);
        after = moved.taskGoal;
      }
    } else if (after.state === "waiting_approval") {
      const rejectedState = approval.patchApplied ? "cancelled" : approval.priorState;
      if (!rejectedState) throw new Error(`TaskGoal ${after.taskGoalId} approval has no prior state`);
      const cancelled = this.#config.graph.markState({
        taskGoalId: after.taskGoalId,
        from: "waiting_approval",
        to: rejectedState,
        tickId: input.tickId,
        reason: input.reason ?? (approval.patchApplied
          ? "human rejected TaskGoal"
          : "human rejected proposed TaskGoal change"),
      });
      if (!cancelled.ok) throw new Error(cancelled.reason);
      after = cancelled.taskGoal;
    }

    approval.status = input.decision === "approve" ? "approved" : "rejected";
    approval.decidedBy = input.decidedBy;
    approval.decidedAtTick = input.tickId;
    approval.decisionReason = input.reason;
    this.#appendAuditedEvent({
      type: "approval.task.resolved",
      taskId: approval.taskId ?? `task-goal:${approval.taskGoalId}`,
      taskGoalId: approval.taskGoalId,
      result: approval.status,
      decidedBy: input.decidedBy,
      reason: input.reason,
    });
    this.#appendAuditedEvent({
      type: "task_goal.state.changed",
      before: goal,
      after,
      reason: input.reason ?? `human ${approval.status} TaskGoal`,
    });
    return this.approvalFor(input.taskGoalId)!;
  }

  // ---------------------------------------------------------------------------
  // Public API — called from RuntimeManager during tick
  // ---------------------------------------------------------------------------

  /**
   * Called when a new global goal is created.
   * Selects supervisor or coordinator agents to plan initial TaskGoals.
   */
  onGlobalGoalCreated(globalGoalId: string): void {
    this.onGlobalGoalPlanningTick(globalGoalId, {
      tickId: this.#config.graph.revision(),
      worldSnapshotHash: "pending",
    });
  }

  onGlobalGoalPlanningTick(
    globalGoalId: string,
    context: AgentPlanningContext,
  ): void {
    const { contracts } = this.#config;

    if (context.missionGoal) {
      // Every faction role plans against the same mission; its contract still
      // restricts executor selection, goal visibility and permitted operations.
      for (const agent of contracts.filter((c) => c.authorityLevel !== "human_required")) {
        this.#startAgentRun(agent, { type: "global_goal", id: globalGoalId }, context);
      }
      return;
    }
    // Once the runtime reaches global planning, frontline roles must also run:
    // they are the only roles that receive the concrete executor catalog.
    for (const agent of contracts.filter((c) => c.authorityLevel !== "human_required")) {
      this.#startAgentRun(agent, {
        type: "global_goal",
        id: globalGoalId,
      }, context);
    }
  }

  /** One highest-authority role authors the current stage boundary. */
  onGlobalGoalStagePlanningTick(
    globalGoalId: string,
    context: AgentPlanningContext,
  ): number {
    const rank: Record<AgentContract["authorityLevel"], number> = {
      supervisor: 0,
      coordinator: 1,
      frontline: 2,
      human_required: 3,
    };
    const author = this.#config.contracts
      .filter((contract) => contract.authorityLevel !== "human_required")
      .sort((left, right) => rank[left.authorityLevel] - rank[right.authorityLevel])[0];
    if (!author) return 0;
    this.#startAgentRun(author, { type: "global_goal", id: globalGoalId }, context);
    return 1;
  }

  /** Post-gate physical actions are authored by execution roles. */
  onGlobalGoalExecutionPlanningTick(
    globalGoalId: string,
    context: AgentPlanningContext,
  ): number {
    const frontline = this.#config.contracts.filter((contract) =>
      contract.authorityLevel === "frontline",
    );
    const coordinators = this.#config.contracts.filter((contract) =>
      contract.authorityLevel === "coordinator",
    );
    const supervisors = this.#config.contracts.filter((contract) =>
      contract.authorityLevel === "supervisor",
    );
    const authors = frontline.length > 0
      ? frontline
      : coordinators.length > 0
        ? coordinators.slice(0, 1)
        : supervisors.slice(0, 1);
    for (const author of authors) {
      this.#startAgentRun(author, { type: "global_goal", id: globalGoalId }, context);
    }
    return authors.length;
  }

  /** Closure is a supervisor-only assessment and must not wake planning roles. */
  onGlobalGoalClosureReady(
    globalGoalId: string,
    context: AgentPlanningContext,
  ): number {
    const supervisors = this.#config.contracts.filter((contract) =>
      contract.authorityLevel === "supervisor",
    );
    for (const agent of supervisors) {
      this.#startAgentRun(agent, {
        type: "global_goal_closure",
        id: globalGoalId,
        globalGoalId,
      }, context);
    }
    return supervisors.length;
  }

  /** Final operational review excludes supervisors; closure uses its own compact run. */
  onGlobalGoalOperationalReviewTick(
    globalGoalId: string,
    context: AgentPlanningContext,
  ): number {
    const planners = this.#config.contracts.filter((contract) =>
      contract.authorityLevel !== "supervisor" && contract.authorityLevel !== "human_required",
    );
    for (const agent of planners) {
      this.#startAgentRun(agent, { type: "global_goal", id: globalGoalId }, context);
    }
    return planners.length;
  }

  /** Schedule one mission author at a time so each role sees the accepted graph revision. */
  onMissionPlanningTick(missionGoalId: string, agentId: string, context: AgentPlanningContext): void {
    const agent = this.#config.contracts.find(contract => contract.agentId === agentId && contract.authorityLevel !== "human_required");
    if (agent) this.#startAgentRun(agent, { type: "global_goal", id: missionGoalId }, context);
  }

  onEventPlanningTrigger(
    trigger: EventPlanningTrigger,
    context: AgentPlanningContext,
  ): void {
    const agent = this.#config.contracts.find((contract) =>
      contract.agentId === trigger.agentId,
    );
    if (!agent) return;
    this.#startAgentRun(agent, {
      type: "world_event",
      id: trigger.triggerId,
      globalGoalId: trigger.globalGoalId,
      subscriptionId: trigger.subscriptionId,
      eventIds: trigger.eventIds,
      eventTypes: trigger.eventTypes,
      entityIds: trigger.entityIds,
      semanticKeys: trigger.semanticKeys,
      dedupeKey: trigger.dedupeKey,
    }, {
      ...context,
      recentEvents: trigger.events.map((event) => ({
        ...event.raw,
        type: event.raw.type ?? event.raw.eventType ?? event.eventType,
        tickId: event.raw.tickId ?? event.tickId,
        simTime: event.raw.simTime ?? event.simTime,
        sourceAgentId: event.raw.sourceAgentId ?? event.sourceIds[0],
        entityId: event.raw.entityId ?? event.entityIds[0],
        location: event.raw.location ?? event.location,
      })),
    });
  }

  /**
   * Called when a TaskGoal has failed and needs replanning.
   */
  onTaskGoalFailed(
    failedGoal: TaskGoal,
    context?: AgentPlanningContext,
  ): void {
    const owner = this.#config.contracts.find(
      (c) => c.agentId === failedGoal.ownerAgentId,
    );
    if (owner) {
      this.#startAgentRun(owner, {
        type: "task_goal_failed",
        id: failedGoal.taskGoalId,
      }, context ?? {
          tickId: failedGoal.updatedAtTick,
          worldSnapshotHash: `tick-${failedGoal.updatedAtTick}`,
        });
    }
  }

  /**
   * Called when a TaskGoal is blocked.
   */
  onTaskGoalBlocked(blockedGoal: TaskGoal): void {
    // If coordinator exists for this group, notify them
    const coordinators = this.#config.contracts.filter(
      (c) => c.authorityLevel === "coordinator" && c.group === blockedGoal.group,
    );
    for (const agent of coordinators) {
      this.#startAgentRun(agent, {
        type: "task_goal_blocked",
        id: blockedGoal.taskGoalId,
      }, {
        tickId: blockedGoal.updatedAtTick,
        worldSnapshotHash: `tick-${blockedGoal.updatedAtTick}`,
      });
    }
  }

  /**
   * Handle an approval result that has been resolved.
   */
  async onApprovalReturned(taskId: string): Promise<void> {
    const result = await this.#config.approvalClient.getApprovalResult(taskId);
    const approval = [...this.#approvalsByTaskGoal.values()].find((candidate) =>
      candidate.taskId === taskId
    );
    if (!approval || approval.status !== "pending" || result.status === "pending") return;
    if (result.status === "approved" || result.status === "rejected") {
      await this.resolveTaskGoalApproval({
        taskGoalId: approval.taskGoalId,
        decision: result.status === "approved" ? "approve" : "reject",
        decidedBy: result.decidedBy,
        reason: result.reason,
        tickId: this.#config.graph.revision(),
      });
    }
  }

  /**
   * Submit a batch of patches through the full pipeline:
   * permission -> validation -> graph -> journal
   */
  submitPatches(
    agent: AgentContract,
    runRecord: AgentRunRecord,
    patches: TaskGoalPatch[],
    context: AgentPatchSubmitContext,
  ): AgentPatchApplyOutcome {
    const { graph, arbiter, validator } = this.#config;
    const beforeRevision = graph.revision();
    const createdInSubmission = new Set<string>();
    const missionRootedPatches = patches.map((patch) =>
      normalizeCreatePatchMissionRoot(patch, context.globalGoalId),
    );
    const dependencyNormalizedPatches = normalizePatchDependencyIds(
      missionRootedPatches,
      graph.list(),
    );
    const batchNormalizedPatches = normalizeActionBatchMembership(
      dependencyNormalizedPatches,
      graph.list(),
    );

    if (runRecord.output.planning?.status === "compiled") {
      return this.#submitCompiledPlanAtomically(
        agent,
        runRecord,
        batchNormalizedPatches,
        context,
      );
    }

    for (const patch of orderPatchesForHierarchy(batchNormalizedPatches)) {
      // Journal: patch proposed
      this.#appendAuditedEvent({
        type: "task_goal.patch.proposed",
        agentRunId: runRecord.agentRunId,
        patch,
      });

      const lineageNormalizedPatch = normalizeReplanBranchMembership(
        patch,
        patch.op === "create" && patch.supersedesTaskGoalId
          ? graph.get(patch.supersedesTaskGoalId)
          : undefined,
        this.#config.sameTargetRetryLimit,
      );
      const initialExistingGoal = graph.get(lineageNormalizedPatch.taskGoalId);
      const initialCatalogExecutor = catalogExecutorForPatch(
        lineageNormalizedPatch,
        initialExistingGoal,
        this.#config.catalog,
      );
      const normalizedPatch = normalizeTaskGoalPatchExecutorParams(lineageNormalizedPatch, {
        existingGoal: initialExistingGoal,
        catalogExecutor: initialCatalogExecutor,
      });
      const idDedupedPatch = normalizeDuplicateCreatePatch(
        normalizedPatch,
        graph.get(normalizedPatch.taskGoalId),
      );
      const policyNormalizedPatch = this.#config.normalizePatch
        ? this.#config.normalizePatch(idDedupedPatch, graph.snapshotMap(), context)
        : idDedupedPatch;
      const effectivePatch = normalizeSemanticDuplicateCreatePatch(
        policyNormalizedPatch,
        graph.list(),
        this.#config.catalog,
        agent,
      );

      // Resolve existing goal for update/cancel
      let existingGoal: TaskGoal | undefined;
      if (effectivePatch.op === "update" || effectivePatch.op === "cancel") {
        existingGoal = graph.get(effectivePatch.taskGoalId);
      }

      if (
        effectivePatch.op === "update" &&
        (existingGoal?.state === "replan_required" || existingGoal?.state === "failed") &&
        !materiallyChangesReplan(existingGoal, effectivePatch, this.#config.catalog)
      ) {
        this.#appendAuditedEvent({
          type: "task_goal.patch.apply_failed",
          agentRunId: runRecord.agentRunId,
          patch: effectivePatch,
          code: "replan_no_material_change",
          reason: "Replanning must change the executor, target, or effective executor parameters",
        });
        continue;
      }

      // Resolve catalog executor for risk check
      const catalogExecutor = catalogExecutorForPatch(
        effectivePatch,
        existingGoal,
        this.#config.catalog,
      );

      // Permission check
      const decision = arbiter.evaluate(agent, effectivePatch, existingGoal, {
        ...context,
        catalogExecutor,
      });
      this.#appendAuditedEvent({
        type: "task_goal.patch.permission_decided",
        agentRunId: runRecord.agentRunId,
        decision,
      });

      if (decision.status !== "allowed") {
        if (decision.status === "human_required") {
          const validation = validator.validatePatch(effectivePatch, graph.snapshotMap(), {
            agentGroup: agent.group,
            worldStateSummary: context.stageGateEvidenceState ?? context.worldStateSummary,
          });
          if (!validation.ok) {
            this.#appendAuditedEvent({
              type: "task_goal.patch.validation_failed",
              agentRunId: runRecord.agentRunId,
              patch: effectivePatch,
              errors: validation.errors,
            });
            continue;
          }
          let approvalGoal = existingGoal;
          let patchApplied = false;
          if (effectivePatch.op === "create") {
            const applied = graph.applyPatch({
              patch: effectivePatch,
              tickId: context.tickId ?? context.taskGoalGraphRevision,
              allowSealedParentExpansion: Boolean(
                effectivePatch.parentTaskGoalId && (
                  createdInSubmission.has(effectivePatch.parentTaskGoalId) ||
                  isEmptySealedParent(graph.list(), effectivePatch.parentTaskGoalId)
                )
              ),
            });
            if (!applied.ok) {
              this.#appendAuditedEvent({
                type: "task_goal.patch.apply_failed",
                agentRunId: runRecord.agentRunId,
                patch: effectivePatch,
                code: applied.code,
                reason: applied.reason,
              });
              continue;
            }
            approvalGoal = applied.taskGoal;
            createdInSubmission.add(effectivePatch.taskGoalId);
            patchApplied = true;
            this.#appendAuditedEvent({
              type: "task_goal.state.changed",
              before: existingGoal,
              after: applied.taskGoal,
              reason: `Patch applied pending human approval: ${effectivePatch.op}`,
            });
          }
          if (approvalGoal) {
            this.#registerApproval({
              payload: decision.taskPayload,
              taskGoal: approvalGoal,
              tickId: context.tickId ?? context.taskGoalGraphRevision,
              pendingPatch: patchApplied ? undefined : effectivePatch,
              patchApplied,
              agentGroup: agent.group,
              worldStateSummary: context.stageGateEvidenceState ?? context.worldStateSummary,
            });
          }
        }
        // For redirect: in full impl, create a higher-authority agent run
        continue;
      }

      const protectedCancelReason = transientTargetRemovedCancelProtectionReason(
        effectivePatch,
        existingGoal,
        context.recentEvents ?? [],
      );
      if (protectedCancelReason) {
        this.#appendAuditedEvent({
          type: "task_goal.patch.apply_failed",
          agentRunId: runRecord.agentRunId,
          patch: effectivePatch,
          code: "transient_target_removed_ignored",
          reason: protectedCancelReason,
        });
        continue;
      }

      // Validation
      const validation = validator.validatePatch(effectivePatch, graph.snapshotMap(), {
        agentGroup: agent.group,
        worldStateSummary: context.stageGateEvidenceState ?? context.worldStateSummary,
      });
      if (!validation.ok) {
        this.#appendAuditedEvent({
          type: "task_goal.patch.validation_failed",
          agentRunId: runRecord.agentRunId,
          patch: effectivePatch,
          errors: validation.errors,
        });
        continue;
      }

      // Apply to graph
      const applyResult: TaskGoalApplyResult = graph.applyPatch({
        patch: effectivePatch,
        tickId: context.tickId ?? context.taskGoalGraphRevision,
        allowSealedParentExpansion: effectivePatch.op === "create" && Boolean(
          effectivePatch.parentTaskGoalId && (
            createdInSubmission.has(effectivePatch.parentTaskGoalId) ||
            isEmptySealedParent(graph.list(), effectivePatch.parentTaskGoalId)
          )
        ),
      });

      if (applyResult.ok) {
        if (effectivePatch.op === "create") createdInSubmission.add(effectivePatch.taskGoalId);
        this.#appendAuditedEvent({
          type: "task_goal.state.changed",
          before: existingGoal,
          after: applyResult.taskGoal,
          reason: `Patch applied: ${effectivePatch.op}`,
        });

        if (
          effectivePatch.op === "update" &&
          (existingGoal?.state === "replan_required" || existingGoal?.state === "failed")
        ) {
          this.#advanceAcceptedReplan(
            applyResult.taskGoal,
            existingGoal.state,
            context.tickId ?? context.taskGoalGraphRevision,
          );
        }

        // In active mode, dispatch commands
        if (this.#config.mode === "active") {
          // Would dispatch through control-plane here
        }
      } else {
        this.#appendAuditedEvent({
          type: "task_goal.patch.apply_failed",
          agentRunId: runRecord.agentRunId,
          patch: effectivePatch,
          code: applyResult.code,
          reason: applyResult.reason,
        });
      }
    }
    const afterRevision = graph.revision();
    const appliedTaskGoalIds = patches
      .map((patch) => patch.taskGoalId)
      .filter((taskGoalId) => {
        const goal = graph.get(taskGoalId);
        return Boolean(goal && goal.sourceAgentRunId === runRecord.agentRunId);
      });
    return {
      status: afterRevision === beforeRevision
        ? "rejected"
        : appliedTaskGoalIds.length === patches.length ? "committed" : "partially_applied",
      graphRevision: afterRevision,
      appliedTaskGoalIds,
      ...(afterRevision === beforeRevision
        ? { code: "patch_set_not_applied", reason: "no proposed patch changed the TaskGoal graph" }
        : {}),
    };
  }

  // ---------------------------------------------------------------------------
  // Private
  // ---------------------------------------------------------------------------

  #submitCompiledPlanAtomically(
    agent: AgentContract,
    runRecord: AgentRunRecord,
    patches: TaskGoalPatch[],
    context: AgentPatchSubmitContext,
  ): AgentPatchApplyOutcome {
    const { graph, arbiter, validator } = this.#config;
    const effectivePatches: TaskGoalPatch[] = [];
    const validOriginalExecutorIds = patches.flatMap((patch) =>
      patch.op === "create" && (patch.kind ?? "action") === "action" &&
        this.#config.catalog.getAvailable(patch.executorId)
        ? [patch.executorId]
        : []
    );
    const approvalByTaskGoal = new Map<string, ApprovalTaskPayload>();
    const reject = (code: string, reason: string, patch?: TaskGoalPatch): AgentPatchApplyOutcome => {
      if (patch) {
        this.#appendAuditedEvent({
          type: "task_goal.patch.apply_failed",
          agentRunId: runRecord.agentRunId,
          patch,
          code,
          reason,
        });
      }
      this.#appendAuditedEvent({
        type: "plan.commit.rejected",
        agentRunId: runRecord.agentRunId,
        planId: runRecord.output.planning?.planId,
        planningSnapshotId: runRecord.output.planning?.planningSnapshotId,
        code,
        reason,
        repairAttempts: runRecord.output.planning?.repairAttempts,
      });
      return {
        status: "rejected",
        graphRevision: graph.revision(),
        appliedTaskGoalIds: [],
        code,
        reason,
      };
    };

    for (const patch of orderPatchesForHierarchy(patches)) {
      this.#appendAuditedEvent({
        type: "task_goal.patch.proposed",
        agentRunId: runRecord.agentRunId,
        patch,
      });
      const lineagePatch = normalizeReplanBranchMembership(
        patch,
        patch.op === "create" && patch.supersedesTaskGoalId
          ? graph.get(patch.supersedesTaskGoalId)
          : undefined,
        this.#config.sameTargetRetryLimit,
      );
      const existing = graph.get(lineagePatch.taskGoalId);
      const catalogExecutor = catalogExecutorForPatch(lineagePatch, existing, this.#config.catalog);
      const parameterized = normalizeTaskGoalPatchExecutorParams(lineagePatch, {
        existingGoal: existing,
        catalogExecutor,
      });
      const deduplicated = normalizeDuplicateCreatePatch(parameterized, existing);
      const policyNormalized = this.#config.normalizePatch
        ? this.#config.normalizePatch(deduplicated, graph.snapshotMap(), {
            ...context,
            reservedExecutorIds: Array.from(new Set([
              ...validOriginalExecutorIds.filter((executorId) =>
                lineagePatch.op !== "create" || executorId !== lineagePatch.executorId
              ),
              ...effectivePatches.flatMap((candidate) =>
                candidate.op === "create" && (candidate.kind ?? "action") === "action"
                  ? [candidate.executorId]
                  : []
              ),
            ])),
          })
        : deduplicated;
      const effective = normalizeSemanticDuplicateCreatePatch(
        policyNormalized,
        graph.list(),
        this.#config.catalog,
        agent,
      );
      const effectiveExisting = graph.get(effective.taskGoalId);
      const effectiveExecutor = catalogExecutorForPatch(
        effective,
        effectiveExisting,
        this.#config.catalog,
      );
      const decision = arbiter.evaluate(agent, effective, effectiveExisting, {
        ...context,
        catalogExecutor: effectiveExecutor,
      });
      this.#appendAuditedEvent({
        type: "task_goal.patch.permission_decided",
        agentRunId: runRecord.agentRunId,
        decision,
      });
      if (decision.status === "human_required") {
        if (effective.op !== "create") {
          return reject("atomic_plan_approval_requires_create", decision.reason, effective);
        }
        approvalByTaskGoal.set(effective.taskGoalId, decision.taskPayload);
      } else if (decision.status !== "allowed") {
        return reject(`atomic_plan_permission_${decision.status}`, decision.reason, effective);
      }
      effectivePatches.push(effective);
    }

    const expectedRevision = runRecord.input.taskGoalGraphRevision;
    const applyAtomically = (revision: number) => graph.applyPatchSetAtomically({
      patches: effectivePatches,
      expectedRevision: revision,
      tickId: context.tickId ?? revision,
      validate: (patch, candidate) => {
        const validation = validator.validatePatch(patch, candidate, {
          agentGroup: agent.group,
          worldStateSummary: context.stageGateEvidenceState ?? context.worldStateSummary,
        });
        if (!validation.ok) {
          throw new Error(validation.errors
            .map((error) => `${error.code}:${error.path.join(".")}:${error.message}`)
            .join("; "));
        }
      },
    });
    let reconciled = false;
    let result = applyAtomically(expectedRevision);
    if (!result.ok && result.code === "stale_planning_context") {
      reconciled = true;
      result = applyAtomically(graph.revision());
    }
    if (!result.ok) {
      return reject(result.code, result.reason, result.patch);
    }

    for (const taskGoal of result.taskGoals) {
      this.#appendAuditedEvent({
        type: "task_goal.state.changed",
        after: taskGoal,
        reason: "Patch applied atomically: create",
      });
      const approval = approvalByTaskGoal.get(taskGoal.taskGoalId);
      if (approval) {
        this.#registerApproval({
          payload: approval,
          taskGoal,
          tickId: context.tickId ?? result.graphRevision,
          patchApplied: true,
          agentGroup: agent.group,
          worldStateSummary: context.stageGateEvidenceState ?? context.worldStateSummary,
        });
      }
    }
    this.#appendAuditedEvent({
      type: "plan.commit.succeeded",
      agentRunId: runRecord.agentRunId,
      planId: runRecord.output.planning?.planId,
      planningSnapshotId: runRecord.output.planning?.planningSnapshotId,
      patchCount: effectivePatches.length,
      graphRevision: result.graphRevision,
      reconciled,
    });
    return {
      status: "committed",
      graphRevision: result.graphRevision,
      appliedTaskGoalIds: result.taskGoals.map((taskGoal) => taskGoal.taskGoalId),
    };
  }

  #advanceAcceptedReplan(
    goal: TaskGoal,
    from: "replan_required" | "failed",
    tickId: number,
  ): void {
    const replanning = this.#config.graph.markState({
      taskGoalId: goal.taskGoalId,
      from,
      to: "replanning",
      tickId,
      reason: "material replanning patch accepted",
    });
    if (!replanning.ok) return;
    this.#appendAuditedEvent({
      type: "task_goal.state.changed",
      before: goal,
      after: replanning.taskGoal,
      reason: "material replanning patch accepted",
    });
    const validating = this.#config.graph.markState({
      taskGoalId: goal.taskGoalId,
      from: "replanning",
      to: "validating",
      tickId,
      reason: "replanned action requires fresh validation",
    });
    if (!validating.ok) return;
    this.#appendAuditedEvent({
      type: "task_goal.state.changed",
      before: replanning.taskGoal,
      after: validating.taskGoal,
      reason: "replanned action requires fresh validation",
    });
  }

  #registerApproval(input: {
    payload: ApprovalTaskPayload;
    taskGoal: TaskGoal;
    tickId: number;
    pendingPatch?: TaskGoalPatch;
    patchApplied: boolean;
    agentGroup?: string;
    worldStateSummary?: Record<string, unknown>;
  }): void {
    const existing = this.#approvalsByTaskGoal.get(input.taskGoal.taskGoalId);
    if (existing?.status === "pending") return;
    const approval: InternalTaskGoalApproval = {
      taskGoalId: input.taskGoal.taskGoalId,
      status: "pending",
      approvalType: input.payload.approvalType,
      reason: input.payload.reason,
      requestedBy: input.payload.requestingAgentId,
      requestedAtTick: input.tickId,
      payload: input.payload,
      pendingPatch: input.pendingPatch,
      patchApplied: input.patchApplied,
      priorState: input.taskGoal.state,
      agentGroup: input.agentGroup,
      worldStateSummary: input.worldStateSummary,
    };
    this.#approvalsByTaskGoal.set(input.taskGoal.taskGoalId, approval);

    if (input.taskGoal.state !== "waiting_approval") {
      const moved = this.#config.graph.markState({
        taskGoalId: input.taskGoal.taskGoalId,
        from: input.taskGoal.state,
        to: "waiting_approval",
        tickId: input.tickId,
        reason: input.payload.reason,
      });
      if (moved.ok) {
        this.#appendAuditedEvent({
          type: "task_goal.state.changed",
          before: input.taskGoal,
          after: moved.taskGoal,
          reason: `human approval required: ${input.payload.reason}`,
        });
      }
    }

    void this.#config.approvalClient.createApprovalTask(input.payload).then((created: ApprovalTaskCreated) => {
      const current = this.#approvalsByTaskGoal.get(input.taskGoal.taskGoalId);
      if (current) current.taskId = created.taskId;
      this.#appendAuditedEvent({
        type: "approval.task.created",
        taskId: created.taskId,
        payload: input.payload,
      });
    }).catch((error: unknown) => {
      void this.#config.audit?.write({
        ts: new Date().toISOString(),
        kind: "task_goal_agent_loop",
        type: "approval.task.create_failed",
        taskGoalId: input.taskGoal.taskGoalId,
        error: error instanceof Error ? error.message : String(error),
      }).catch(() => undefined);
    });
  }

  #startAgentRun(
    agent: AgentContract,
    trigger: AgentRunRecord["trigger"],
    context: AgentPlanningContext,
  ): void {
    if (this.#closed) return;
    const { graph, journal, catalog } = this.#config;
    const runKey = `${agent.agentId}:${trigger.type}:${trigger.id}`;
    const graphRevision = graph.revision();
    const executorCatalogVersion = catalog.version();
    if (this.#activeRuns.has(runKey) && trigger.type !== "global_goal_closure") {
      this.#recordSkippedRun({
        agentId: agent.agentId,
        trigger,
        tickId: context.tickId,
        reason: "trigger_in_flight",
        activeRunKey: runKey,
        skippedRunKey: runKey,
      });
      return;
    }
    const activeRunKey = this.#activeRunKeyByAgent.get(agent.agentId);
    const semanticKey = semanticTriggerKey(agent.agentId, trigger);
    const materialFingerprint = semanticKey
      ? materialTriggerFingerprint(trigger, context.recentEvents)
      : undefined;
    const noopCache = semanticKey && materialFingerprint
      ? this.#noopCacheCandidate({
        semanticKey,
        graphRevision,
        executorCatalogVersion,
        materialFingerprint,
      })
      : undefined;
    if (semanticKey && materialFingerprint && noopCache) {
      this.#recordNoopCacheHit({
        agentId: agent.agentId,
        trigger,
        tickId: context.tickId,
        semanticKey,
        materialFingerprint,
        graphRevision,
        executorCatalogVersion,
        referenceRunKey: noopCache.runKey,
        referenceAgentRunId: noopCache.agentRunId,
        referenceTickId: noopCache.tickId,
        skippedRunKey: runKey,
      });
      return;
    }
    const semanticDedupe = semanticKey
      ? this.#semanticDedupeCandidate({
        semanticKey,
        tickId: context.tickId,
        graphRevision,
      })
      : undefined;
    if (semanticKey && semanticDedupe) {
      this.#recordSemanticDedupedRun({
        agentId: agent.agentId,
        trigger,
        tickId: context.tickId,
        reason: activeRunKey ? "semantic_in_flight_cooldown" : "semantic_cooldown",
        semanticKey,
        referenceSource: "started",
        referenceRunKey: semanticDedupe.runKey,
        referenceTickId: semanticDedupe.tickId,
        minTickInterval: MIN_SEMANTIC_TRIGGER_TICK_INTERVAL,
        graphRevision,
        skippedRunKey: runKey,
        activeRunKey,
      });
      return;
    }
    if (activeRunKey) {
      if (semanticKey) {
        const pendingSemanticDedupe = this.#pendingSemanticDedupeCandidate({
          semanticKey,
          tickId: context.tickId,
          graphRevision,
          activeRunKey,
        });
        if (pendingSemanticDedupe) {
          this.#recordSemanticDedupedRun({
            agentId: agent.agentId,
            trigger,
            tickId: context.tickId,
            reason: "semantic_pending_cooldown",
            semanticKey,
            referenceSource: "pending",
            referenceRunKey: pendingSemanticDedupe.runKey,
            referenceTickId: pendingSemanticDedupe.tickId,
            minTickInterval: MIN_SEMANTIC_TRIGGER_TICK_INTERVAL,
            graphRevision,
            skippedRunKey: runKey,
            activeRunKey,
          });
          return;
        }
      }
      const queue = this.#pendingRunsByAgent.get(agent.agentId) ?? [];
      const durableKey = durablePendingTriggerKey(trigger);
      const replaceIndex = durableKey
        ? queue.findIndex((candidate) => durablePendingTriggerKey(candidate.trigger) === durableKey)
        : queue.findIndex((candidate) => !durablePendingTriggerKey(candidate.trigger));
      const previous = replaceIndex >= 0 ? queue[replaceIndex] : undefined;
      const pending: PendingAgentRun = {
        agent,
        trigger,
        context,
        activeRunKey,
        runKey,
        semanticKey,
        graphRevision,
        coalescedCount: (previous?.coalescedCount ?? 0) + 1,
      };
      if (previous) {
        this.#deletePendingSemanticRun(previous);
        queue[replaceIndex] = pending;
      } else {
        queue.push(pending);
      }
      this.#pendingRunsByAgent.set(agent.agentId, queue);
      if (semanticKey) {
        this.#pendingSemanticRunByKey.set(semanticKey, {
          tickId: context.tickId,
          graphRevision,
          runKey,
          activeRunKey,
        });
      }
      this.#recordCoalescedRun({
        agentId: agent.agentId,
        trigger,
        tickId: context.tickId,
        reason: "agent_in_flight",
        activeRunKey,
        pendingRunKey: runKey,
        replacedRunKey: previous?.runKey,
        coalescedCount: pending.coalescedCount,
      });
      return;
    }

    const runId = `run-${agent.agentId}-${context.tickId}-${Date.now()}`;
    const visibleTaskGoals = this.#visibleTaskGoals(agent, trigger);
    const availableExecutors = catalog.filterByPolicy(agent);
    const canCreateTaskGoals = agent.outputPolicy.includes("task_goal.create");
    if (canCreateTaskGoals && agent.inputPolicy.executorCatalog.length > 0 && availableExecutors.length === 0) {
      if (!this.#agentsWithEmptyExecutorCatalog.has(agent.agentId)) {
        const availableCatalogEntryCount = catalog.all()
          .filter((entry) => entry.availability === "available").length;
        const reason = availableCatalogEntryCount === 0 ? "runtime_catalog_empty" : "policy_filter_empty";
        void this.#config.audit?.write({
          ts: new Date().toISOString(),
          kind: "task_goal_agent_loop",
          type: "agent.executor_catalog.empty",
          code: "agent_executor_scope_empty",
          agentId: agent.agentId,
          agentRunId: runId,
          tickId: context.tickId,
          reason,
          configuredExecutorSelectors: agent.inputPolicy.executorCatalog,
          catalogEntryCount: catalog.all().length,
          availableCatalogEntryCount,
          executorCatalogVersion,
        }).catch(() => undefined);
      }
      this.#agentsWithEmptyExecutorCatalog.add(agent.agentId);
    } else {
      this.#agentsWithEmptyExecutorCatalog.delete(agent.agentId);
    }
    const assignmentDecision = buildDeterministicAssignment({
      policies: this.#config.assignmentPolicies ?? [],
      agentId: agent.agentId,
      agentRunId: runId,
      trigger,
      worldStateSummary: context.worldStateSummary,
      recentEvents: context.recentEvents,
      taskGoals: graph.list(),
      executors: availableExecutors,
    });
    if (assignmentDecision.status === "unavailable") {
      void this.#config.audit?.write({
        ts: new Date().toISOString(),
        kind: "task_goal_agent_loop",
        type: "agent.run.deterministic_noop",
        agentId: agent.agentId,
        agentRunId: runId,
        tickId: context.tickId,
        policyId: assignmentDecision.policyId,
        targetId: assignmentDecision.targetId,
        reason: assignmentDecision.reason,
        resourceDiagnostics: assignmentDecision.resourceDiagnostics,
      }).catch(() => undefined);
      return;
    }
    const scopedWorldState = scopeTaskGoalWorldStateForAgent(context.worldStateSummary, agent, {
      trigger,
      taskGoals: visibleTaskGoals,
    });
    const input: AgentLoopInput = {
      missionGoal: context.missionGoal ? structuredClone(context.missionGoal) : undefined,
      globalGoal: context.globalGoal ? structuredClone(context.globalGoal) : undefined,
      abortSignal: this.#abort.signal,
      agent,
      agentRunId: runId,
      trigger,
      worldSnapshotHash: context.worldSnapshotHash,
      eventCursor: context.eventCursor,
      worldStateSummary: assignmentDecision.status === "eligible" && scopedWorldState
        ? { ...scopedWorldState, deterministicAssignmentCandidate: assignmentDecision }
        : scopedWorldState,
      stageGateEvidenceState: context.stageGateEvidenceState,
      recentEvents: scopeTaskGoalRecentEventsForAgent(context.recentEvents, agent, {
        trigger,
        taskGoals: visibleTaskGoals,
      }),
      taskGoalGraphRevision: graphRevision,
      executorCatalogVersion,
      sameTargetRetryLimit: this.#config.sameTargetRetryLimit,
      availableExecutors,
      deferredRecoveryTaskGoalIds: context.deferredRecoveryTaskGoalIds,
      visibleTaskGoals,
      sessionMemory: context.sessionMemory,
    };

    if (this.#config.beforeRun && !this.#config.beforeRun(agent, context)) return;
    journal.append({ type: "agent.run.started", record: { ...this.#makePendingRecord(input) } });
    if (semanticKey) {
      this.#lastSemanticRunByKey.set(semanticKey, {
        tickId: context.tickId,
        graphRevision,
        runKey,
      });
    }

    // Launch async — tick must not wait
    const runPromise = this.#config.loopRunner.run(input);
    this.#activeRuns.set(runKey, runPromise);
    this.#activeRunKeyByAgent.set(agent.agentId, runKey);
    void runPromise.then((result) => {
      if (this.#closed) return;
      const proposedPatchCount = result.patches.length;
      const canonical = canonicalizeDeterministicAssignmentPatches(assignmentDecision, result.patches);
      result.patches = canonical.patches;
      result.record.output.patches = canonical.patches;
      if (canonical.outcome === "canonicalized" || canonical.outcome === "rejected") {
        void this.#config.audit?.write({
          ts: new Date().toISOString(),
          kind: "task_goal_agent_loop",
          type: "task_goal.assignment.canonicalized",
          agentId: agent.agentId,
          agentRunId: runId,
          tickId: context.tickId,
          outcome: canonical.outcome,
          policyId: assignmentDecision.status === "eligible" ? assignmentDecision.policyId : undefined,
          targetId: assignmentDecision.status === "eligible" ? assignmentDecision.targetId : undefined,
          resourceIds: assignmentDecision.status === "eligible" ? assignmentDecision.resourceIds : undefined,
        }).catch(() => undefined);
      }
      if (
        semanticKey &&
        materialFingerprint &&
        result.record.status === "completed" &&
        proposedPatchCount === 0 &&
        !result.conclusion
      ) {
        this.#rememberNoopRun({
          agentRunId: result.record.agentRunId,
          semanticKey,
          tickId: context.tickId,
          graphRevision,
          executorCatalogVersion,
          materialFingerprint,
          runKey,
        });
      } else if (semanticKey) {
        this.#deleteNoopRuns(semanticKey);
      }
      journal.append({ type: "agent.run.completed", record: result.record });
      if (result.record.output.planning?.status === "rejected") {
        this.#appendAuditedEvent({
          type: "plan.commit.rejected",
          agentRunId: result.record.agentRunId,
          planId: result.record.output.planning.planId,
          planningSnapshotId: result.record.output.planning.planningSnapshotId,
          code: "plan_proposal_rejected",
          reason: result.record.output.planning.reason ?? result.record.error ?? "PlanProposal rejected",
          repairAttempts: result.record.output.planning.repairAttempts,
        });
      }
      this.#config.onRunCompleted?.(agent, result, input);
      let applyOutcome: AgentPatchApplyOutcome = {
        status: "not_applicable",
        graphRevision: graph.revision(),
        appliedTaskGoalIds: [],
      };
      if (result.record.status === "completed" && result.conclusion) {
        this.#config.applyConclusion?.(agent, result, input);
        this.#config.onRunApplied?.(agent, result, input, applyOutcome);
        return;
      }

      if (result.record.status === "completed" && result.patches.length > 0) {
        if (this.#config.applyResult) {
          this.#config.applyResult(agent, result, input);
          applyOutcome = {
            status: "delegated",
            graphRevision: graph.revision(),
            appliedTaskGoalIds: [],
          };
        } else {
          applyOutcome = this.submitPatches(agent, result.record, result.patches, {
            agentRunId: runId,
            globalGoalId: context.globalGoal?.globalGoalId ?? context.missionGoal?.missionGoalId,
            worldSnapshotHash: context.worldSnapshotHash,
            taskGoalGraphRevision: graph.revision(),
            executorCatalogVersion: catalog.version(),
            tickId: context.tickId,
            recentEvents: context.recentEvents,
            worldStateSummary: context.worldStateSummary,
            stageGateEvidenceState: context.stageGateEvidenceState,
          });
        }
      }
      this.#config.onRunApplied?.(agent, result, input, applyOutcome);
    }).catch((error: unknown) => {
      void this.#config.audit?.write({
        ts: new Date().toISOString(),
        kind: "task_goal_agent_loop",
        type: "agent.run.pipeline_failed",
        agentId: agent.agentId,
        runKey,
        tickId: context.tickId,
        error: error instanceof Error ? error.message : String(error),
      }).catch(() => undefined);
    }).finally(() => {
      if (this.#activeRuns.get(runKey) === runPromise) {
        this.#activeRuns.delete(runKey);
      }
      if (this.#activeRunKeyByAgent.get(agent.agentId) === runKey) {
        this.#activeRunKeyByAgent.delete(agent.agentId);
        const queue = this.#pendingRunsByAgent.get(agent.agentId);
        while (queue?.length) {
          const pending = queue.shift()!;
          if (queue.length === 0) this.#pendingRunsByAgent.delete(agent.agentId);
          this.#deletePendingSemanticRun(pending);
          const tickDelta = pending.context.tickId - context.tickId;
          if (
            tickDelta < MIN_PENDING_FOLLOW_UP_TICK_INTERVAL &&
            !mustPreservePendingTrigger(trigger, pending.trigger)
          ) {
            this.#recordPendingDebounced({
              agentId: agent.agentId,
              trigger: pending.trigger,
              tickId: pending.context.tickId,
              reason: "pending_tick_interval",
              activeRunKey: runKey,
              pendingRunKey: pending.runKey,
              activeTickId: context.tickId,
              pendingTickId: pending.context.tickId,
              minTickInterval: MIN_PENDING_FOLLOW_UP_TICK_INTERVAL,
              coalescedCount: pending.coalescedCount,
            });
            continue;
          }
          this.#recordPendingStarted({
            agentId: agent.agentId,
            trigger: pending.trigger,
            tickId: pending.context.tickId,
            reason: "agent_in_flight",
            activeRunKey: runKey,
            pendingRunKey: pending.runKey,
            coalescedCount: pending.coalescedCount,
          });
          this.#startAgentRun(pending.agent, pending.trigger, pending.context);
          break;
        }
      }
    });
  }

  #visibleTaskGoals(
    agent: AgentContract,
    trigger: AgentRunRecord["trigger"],
  ): TaskGoal[] {
    const graph = this.#config.graph;
    switch (agent.inputPolicy.taskGoals) {
      case "all":
        return selectTaskGoalsForAgentLoop(graph.list(), trigger);
      case "group":
        return agent.group
          ? selectTaskGoalsForAgentLoop(graph.list({ group: agent.group }), trigger)
          : [];
      case "assigned":
      case "own":
        return selectTaskGoalsForAgentLoop(
          graph.list({ ownerAgentId: agent.agentId }),
          trigger,
        );
    }
  }

  #makePendingRecord(input: AgentLoopInput): AgentRunRecord {
    return {
      agentRunId: input.agentRunId,
      agentId: input.agent.agentId,
      authorityLevel: input.agent.authorityLevel,
      trigger: input.trigger,
      input: {
        worldSnapshotHash: input.worldSnapshotHash,
        taskGoalGraphRevision: input.taskGoalGraphRevision,
        executorCatalogVersion: input.executorCatalogVersion,
        agentContractHash: input.agent.sourceHash,
      },
      output: { patches: [], notes: [] },
      status: "running",
      startedAt: new Date().toISOString(),
    };
  }

  #semanticDedupeCandidate(input: {
    semanticKey: string;
    tickId: number;
    graphRevision: number;
  }): LastSemanticAgentRun | undefined {
    const previous = this.#lastSemanticRunByKey.get(input.semanticKey);
    if (!previous) return undefined;
    if (previous.graphRevision !== input.graphRevision) return undefined;
    const tickDelta = input.tickId - previous.tickId;
    if (tickDelta < 0 || tickDelta >= MIN_SEMANTIC_TRIGGER_TICK_INTERVAL) {
      return undefined;
    }
    return previous;
  }

  #pendingSemanticDedupeCandidate(input: {
    semanticKey: string;
    tickId: number;
    graphRevision: number;
    activeRunKey: string;
  }): PendingSemanticAgentRun | undefined {
    const previous = this.#pendingSemanticRunByKey.get(input.semanticKey);
    if (!previous) return undefined;
    if (previous.activeRunKey !== input.activeRunKey) return undefined;
    if (previous.graphRevision !== input.graphRevision) return undefined;
    const tickDelta = input.tickId - previous.tickId;
    if (tickDelta < 0 || tickDelta >= MIN_SEMANTIC_TRIGGER_TICK_INTERVAL) {
      return undefined;
    }
    return previous;
  }

  #noopCacheCandidate(input: {
    semanticKey: string;
    graphRevision: number;
    executorCatalogVersion: string;
    materialFingerprint: string;
  }): LastNoopAgentRun | undefined {
    const cacheKey = noopCacheKey(input.semanticKey, input.materialFingerprint);
    const previous = this.#noopRunByCacheKey.get(cacheKey);
    if (!previous) return undefined;
    if (previous.graphRevision !== input.graphRevision) return undefined;
    if (previous.executorCatalogVersion !== input.executorCatalogVersion) return undefined;
    if (previous.materialFingerprint !== input.materialFingerprint) return undefined;
    return previous;
  }

  #rememberNoopRun(run: LastNoopAgentRun): void {
    const cacheKey = noopCacheKey(run.semanticKey, run.materialFingerprint);
    this.#noopRunByCacheKey.delete(cacheKey);
    this.#noopRunByCacheKey.set(cacheKey, run);
    while (this.#noopRunByCacheKey.size > MAX_NOOP_CACHE_ENTRIES) {
      const oldestKey = this.#noopRunByCacheKey.keys().next().value;
      if (typeof oldestKey !== "string") break;
      this.#noopRunByCacheKey.delete(oldestKey);
    }
  }

  #deleteNoopRuns(semanticKey: string): void {
    for (const [cacheKey, run] of this.#noopRunByCacheKey) {
      if (run.semanticKey === semanticKey) this.#noopRunByCacheKey.delete(cacheKey);
    }
  }

  #deletePendingSemanticRun(pending: PendingAgentRun): void {
    if (!pending.semanticKey) return;
    const current = this.#pendingSemanticRunByKey.get(pending.semanticKey);
    if (current?.runKey !== pending.runKey) return;
    this.#pendingSemanticRunByKey.delete(pending.semanticKey);
  }

  #appendAuditedEvent(event: SessionJournalEvent): void {
    this.#config.journal.append(event);
    void this.#config.audit?.write({
      ts: new Date().toISOString(),
      kind: "task_goal_agent_loop",
      ...event,
    }).catch(() => undefined);
  }

  #recordSkippedRun(input: {
    agentId: string;
    trigger: AgentRunRecord["trigger"];
    tickId: number;
    reason: string;
    activeRunKey?: string;
    skippedRunKey: string;
  }): void {
    const event: Extract<SessionJournalEvent, { type: "agent.run.skipped" }> = {
      type: "agent.run.skipped",
      ...input,
    };
    this.#config.journal.append(event);
    void this.#config.audit?.write({
      ts: new Date().toISOString(),
      kind: "task_goal_agent_loop",
      ...event,
    }).catch(() => undefined);
  }

  #recordCoalescedRun(input: {
    agentId: string;
    trigger: AgentRunRecord["trigger"];
    tickId: number;
    reason: string;
    activeRunKey: string;
    pendingRunKey: string;
    replacedRunKey?: string;
    coalescedCount: number;
  }): void {
    const event: Extract<SessionJournalEvent, { type: "agent.run.coalesced" }> = {
      type: "agent.run.coalesced",
      ...input,
    };
    this.#config.journal.append(event);
    void this.#config.audit?.write({
      ts: new Date().toISOString(),
      kind: "task_goal_agent_loop",
      ...event,
    }).catch(() => undefined);
  }

  #recordSemanticDedupedRun(input: {
    agentId: string;
    trigger: AgentRunRecord["trigger"];
    tickId: number;
    reason: string;
    semanticKey: string;
    referenceSource: "started" | "pending";
    referenceRunKey: string;
    referenceAgentRunId?: string;
    referenceTickId: number;
    minTickInterval: number;
    graphRevision: number;
    skippedRunKey: string;
    activeRunKey?: string;
  }): void {
    const event: Extract<SessionJournalEvent, { type: "agent.run.semantic_deduped" }> = {
      type: "agent.run.semantic_deduped",
      ...input,
    };
    this.#config.journal.append(event);
    void this.#config.audit?.write({
      ts: new Date().toISOString(),
      kind: "task_goal_agent_loop",
      ...event,
    }).catch(() => undefined);
  }

  #recordNoopCacheHit(input: {
    agentId: string;
    trigger: AgentRunRecord["trigger"];
    tickId: number;
    semanticKey: string;
    materialFingerprint: string;
    graphRevision: number;
    executorCatalogVersion: string;
    referenceRunKey: string;
    referenceAgentRunId?: string;
    referenceTickId: number;
    skippedRunKey: string;
  }): void {
    const event: Extract<SessionJournalEvent, { type: "agent.run.noop_cache_hit" }> = {
      type: "agent.run.noop_cache_hit",
      ...input,
    };
    this.#appendAuditedEvent(event);
  }

  #recordPendingDebounced(input: {
    agentId: string;
    trigger: AgentRunRecord["trigger"];
    tickId: number;
    reason: string;
    activeRunKey: string;
    pendingRunKey: string;
    activeTickId: number;
    pendingTickId: number;
    minTickInterval: number;
    coalescedCount: number;
  }): void {
    const event: Extract<SessionJournalEvent, { type: "agent.run.pending_debounced" }> = {
      type: "agent.run.pending_debounced",
      ...input,
    };
    this.#config.journal.append(event);
    void this.#config.audit?.write({
      ts: new Date().toISOString(),
      kind: "task_goal_agent_loop",
      ...event,
    }).catch(() => undefined);
  }

  #recordPendingStarted(input: {
    agentId: string;
    trigger: AgentRunRecord["trigger"];
    tickId: number;
    reason: string;
    activeRunKey: string;
    pendingRunKey: string;
    coalescedCount: number;
  }): void {
    const event: Extract<SessionJournalEvent, { type: "agent.run.pending_started" }> = {
      type: "agent.run.pending_started",
      ...input,
    };
    this.#config.journal.append(event);
    void this.#config.audit?.write({
      ts: new Date().toISOString(),
      kind: "task_goal_agent_loop",
      ...event,
    }).catch(() => undefined);
  }
}

function orderPatchesForHierarchy(patches: TaskGoalPatch[]): TaskGoalPatch[] {
  const pending = [...patches];
  const ordered: TaskGoalPatch[] = [];
  const created = new Set<string>();
  const createIds = new Set(patches.filter((patch) => patch.op === "create").map((patch) => patch.taskGoalId));
  while (pending.length > 0) {
    const index = pending.findIndex((patch) =>
      patch.op !== "create" ||
      !patch.parentTaskGoalId ||
      !createIds.has(patch.parentTaskGoalId) ||
      created.has(patch.parentTaskGoalId)
    );
    if (index < 0) return [...ordered, ...pending];
    const [patch] = pending.splice(index, 1);
    ordered.push(patch);
    if (patch.op === "create") created.add(patch.taskGoalId);
  }
  return ordered;
}

function normalizeCreatePatchMissionRoot(
  patch: TaskGoalPatch,
  globalGoalId?: string,
): TaskGoalPatch {
  if (patch.op !== "create" || !globalGoalId || patch.parentGlobalGoalId === globalGoalId) {
    return patch;
  }
  return { ...patch, parentGlobalGoalId: globalGoalId };
}

/**
 * Recover dependency references whose punctuation differs from a real graph
 * id (for example `tg-sr_123` versus `tg-sr-123`). A reference is rewritten
 * only when its punctuation-insensitive form identifies exactly one goal.
 */
function normalizePatchDependencyIds(
  patches: TaskGoalPatch[],
  existingGoals: TaskGoal[],
): TaskGoalPatch[] {
  const ids = new Set([
    ...existingGoals.map((goal) => goal.taskGoalId),
    ...patches.filter((patch) => patch.op === "create").map((patch) => patch.taskGoalId),
  ]);
  const idsByCanonical = new Map<string, string[]>();
  for (const id of ids) {
    const canonical = canonicalTaskGoalReference(id);
    idsByCanonical.set(canonical, [...(idsByCanonical.get(canonical) ?? []), id]);
  }
  const normalizeDependencies = (dependencies: string[]): string[] => dependencies.map((dependency) => {
    if (ids.has(dependency)) return dependency;
    const matches = idsByCanonical.get(canonicalTaskGoalReference(dependency)) ?? [];
    return matches.length === 1 ? matches[0] : dependency;
  });

  return patches.map((patch) => {
    if (patch.op === "create") {
      return { ...patch, dependsOn: normalizeDependencies(patch.dependsOn) };
    }
    if (patch.op === "update" && patch.changes.dependsOn) {
      return {
        ...patch,
        changes: {
          ...patch.changes,
          dependsOn: normalizeDependencies(patch.changes.dependsOn),
        },
      };
    }
    return patch;
  });
}

function canonicalTaskGoalReference(value: string): string {
  return value.toLowerCase().replace(/[^a-z0-9]/g, "");
}

/**
 * Models occasionally emit a parallel milestone and its actions in one
 * response but omit the child linkage. Attach only when the batch key and
 * mission identify one unambiguous milestone created in the same response.
 */
function normalizeActionBatchMembership(
  patches: TaskGoalPatch[],
  existingGoals: TaskGoal[],
): TaskGoalPatch[] {
  const milestoneRefs = [
    ...existingGoals
      .filter((goal) => goal.kind === "milestone")
      .map((goal) => ({
        taskGoalId: goal.taskGoalId,
        parentGlobalGoalId: goal.parentGlobalGoalId,
        coordinationGroupId: goal.coordinationGroupId,
        createdInSubmission: false,
      })),
    ...patches
      .filter((patch): patch is Extract<TaskGoalPatch, { op: "create" }> =>
        patch.op === "create" && patch.kind === "milestone"
      )
      .map((patch) => ({
        taskGoalId: patch.taskGoalId,
        parentGlobalGoalId: patch.parentGlobalGoalId,
        coordinationGroupId: patch.coordinationGroupId,
        createdInSubmission: true,
      })),
  ];

  return patches.map((patch) => {
    if (patch.op !== "create" || patch.kind !== "action") return patch;
    if (patch.parentTaskGoalId) {
      const parent = milestoneRefs.find((candidate) => candidate.taskGoalId === patch.parentTaskGoalId);
      return parent?.coordinationGroupId && !patch.coordinationGroupId
        ? { ...patch, coordinationGroupId: parent.coordinationGroupId }
        : patch;
    }

    let candidates = patch.coordinationGroupId
      ? milestoneRefs.filter((candidate) =>
          candidate.parentGlobalGoalId === patch.parentGlobalGoalId &&
          candidate.coordinationGroupId === patch.coordinationGroupId
        )
      : [];
    if (candidates.length === 0) {
      const batchKey = taskGoalBatchKey(patch.taskGoalId);
      if (!batchKey) return patch;
      candidates = milestoneRefs.filter((candidate) =>
        candidate.createdInSubmission &&
        candidate.parentGlobalGoalId === patch.parentGlobalGoalId &&
        taskGoalBatchKey(candidate.taskGoalId) === batchKey
      );
    }
    if (candidates.length !== 1) return patch;
    return {
      ...patch,
      parentTaskGoalId: candidates[0].taskGoalId,
      coordinationGroupId: patch.coordinationGroupId ?? candidates[0].coordinationGroupId,
      reason: `normalized batch membership: ${patch.reason}`,
    };
  });
}

/**
 * Keep ordinary replacements in the branch recorded by the previous attempt.
 * Once that branch has exhausted its bounded retry budget, a model may create
 * a materially revised recovery branch under a newly declared batch. The
 * supersedes edge is retained for audit/UI lineage while the branch-local
 * attempt counter restarts at one.
 */
function normalizeReplanBranchMembership(
  patch: TaskGoalPatch,
  superseded?: TaskGoal,
  sameTargetRetryLimit?: number,
): TaskGoalPatch {
  if (patch.op !== "create" || !patch.supersedesTaskGoalId || !superseded) return patch;
  if (!superseded.parentTaskGoalId && !superseded.coordinationGroupId) return patch;
  const requestedDifferentBranch = Boolean(
    patch.parentTaskGoalId &&
    patch.coordinationGroupId &&
    (patch.parentTaskGoalId !== superseded.parentTaskGoalId ||
      patch.coordinationGroupId !== superseded.coordinationGroupId),
  );
  const exhausted = sameTargetRetryLimit !== undefined &&
    (superseded.physicalAttemptNo ?? superseded.attemptNo ?? 1) >= sameTargetRetryLimit;
  const retryNumberSignalsRecovery = patch.attemptNo === 1 ||
    (sameTargetRetryLimit !== undefined && (patch.attemptNo ?? 1) > sameTargetRetryLimit);
  const recoverableState = ["replan_required", "failed", "cancelled", "escalated"].includes(
    superseded.state,
  );
  const materiallyChangedExecutor = Boolean(
    patch.executorId && superseded.executorId && patch.executorId !== superseded.executorId,
  );
  if (
    requestedDifferentBranch &&
    exhausted &&
    retryNumberSignalsRecovery &&
    recoverableState &&
    materiallyChangedExecutor
  ) {
    return {
      ...patch,
      attemptNo: 1,
      physicalAttemptNo: 1,
      reason: `materially revised recovery branch after exhausted attempt ${superseded.attemptNo ?? 1}: ${patch.reason}`,
    };
  }
  return {
    ...patch,
    parentTaskGoalId: superseded.parentTaskGoalId,
    coordinationGroupId: superseded.coordinationGroupId,
  };
}

function taskGoalBatchKey(taskGoalId: string): string | undefined {
  return taskGoalId.toLowerCase().match(/(?:^|[-_])(b\d+)(?:[-_]|$)/)?.[1];
}

function semanticTriggerKey(
  agentId: string,
  trigger: AgentRunRecord["trigger"],
): string | undefined {
  if (trigger.type !== "event" && trigger.type !== "world_event") {
    return undefined;
  }
  const semanticParts = uniqueNormalizedStrings(trigger.semanticKeys ?? []);
  const fallbackParts = [
    ...uniqueNormalizedStrings(trigger.eventTypes ?? []).map((value) => `event:${value}`),
    ...uniqueNormalizedStrings(trigger.entityIds ?? []).map((value) => `entity:${value}`),
  ];
  const parts = semanticParts.length > 0
    ? semanticParts.map((value) => `semantic:${value}`)
    : [
      ...uniqueNormalizedStrings(trigger.dedupeKey ? [trigger.dedupeKey] : []).map((value) => `dedupe:${value}`),
      ...fallbackParts,
    ];
  if (parts.length === 0) return undefined;
  return [
    `agent:${normalizeSemanticKeyPart(agentId)}`,
    `type:${trigger.type}`,
    `subscription:${normalizeSemanticKeyPart(trigger.subscriptionId ?? "none")}`,
    ...parts,
  ].join("|");
}

function uniqueNormalizedStrings(values: string[]): string[] {
  return Array.from(new Set(
    values
      .map(normalizeSemanticKeyPart)
      .filter((value) => value.length > 0),
  )).sort();
}

function normalizeSemanticKeyPart(value: string): string {
  return value.trim().toLowerCase();
}

const VOLATILE_EVENT_FIELD_NAMES = new Set([
  "count",
  "createdat",
  "cursor",
  "eventid",
  "firstsimtime",
  "firsttickid",
  "generatedat",
  "lastsimtime",
  "lasttickid",
  "receivedat",
  "seq",
  "sequence",
  "simtime",
  "tickid",
  "time",
  "timestamp",
  "timestampms",
  "updatedat",
  "updatetimestamp",
]);

function materialTriggerFingerprint(
  trigger: AgentRunRecord["trigger"],
  recentEvents: Array<Record<string, unknown>> | undefined,
): string | undefined {
  if (trigger.type !== "event" && trigger.type !== "world_event") return undefined;
  const materialEvents = Array.from(new Set(
    (recentEvents ?? [])
      .map((event) => stableSerialize(materialEventValue(event)))
      .filter((value) => value !== "null"),
  )).sort();
  if (materialEvents.length === 0) return undefined;
  const material = stableSerialize({
    dedupeKey: normalizeSemanticKeyPart(trigger.dedupeKey ?? ""),
    entityIds: uniqueNormalizedStrings(trigger.entityIds ?? []),
    eventTypes: uniqueNormalizedStrings(trigger.eventTypes ?? []),
    events: materialEvents,
    semanticKeys: uniqueNormalizedStrings(trigger.semanticKeys ?? []),
    subscriptionId: normalizeSemanticKeyPart(trigger.subscriptionId ?? ""),
  });
  return createHash("sha256").update(material).digest("hex");
}

function noopCacheKey(semanticKey: string, materialFingerprint: string): string {
  return `${semanticKey}|material:${materialFingerprint}`;
}

function materialEventValue(value: unknown, fieldName?: string): unknown {
  if (fieldName && VOLATILE_EVENT_FIELD_NAMES.has(normalizeEventFieldName(fieldName))) {
    return undefined;
  }
  if (value === null || typeof value === "string" || typeof value === "boolean") {
    return value;
  }
  if (typeof value === "number") {
    if (!Number.isFinite(value)) return String(value);
    return Math.round(value * 1_000_000) / 1_000_000;
  }
  if (Array.isArray(value)) {
    return value
      .map((entry) => materialEventValue(entry))
      .filter((entry) => entry !== undefined);
  }
  if (!isRecordValue(value)) return undefined;
  const result: Record<string, unknown> = {};
  for (const key of Object.keys(value).sort()) {
    const material = materialEventValue(value[key], key);
    if (material !== undefined) result[key] = material;
  }
  return result;
}

function normalizeEventFieldName(value: string): string {
  return value.replace(/[_-]/g, "").toLowerCase();
}

function stableSerialize(value: unknown): string {
  if (Array.isArray(value)) {
    return `[${value.map((entry) => stableSerialize(entry)).join(",")}]`;
  }
  if (isRecordValue(value)) {
    return `{${Object.keys(value).sort().map((key) =>
      `${JSON.stringify(key)}:${stableSerialize(value[key])}`
    ).join(",")}}`;
  }
  return JSON.stringify(value) ?? "null";
}

function normalizeDuplicateCreatePatch(
  patch: TaskGoalPatch,
  existing?: TaskGoal,
): TaskGoalPatch {
  if (patch.op !== "create" || !existing) return patch;
  if (existing.state === "succeeded" || existing.state === "cancelled") return patch;
  return {
    op: "update",
    taskGoalId: patch.taskGoalId,
    expectedRevision: existing.revision,
    changes: {
      objective: patch.objective,
      maxConcurrency: patch.maxConcurrency,
      executorId: patch.executorId,
      executorParams: patch.executorParams,
      preconditions: patch.preconditions,
      successCriteria: patch.successCriteria,
      dependsOn: patch.dependsOn,
      priority: patch.priority,
      trigger: patch.trigger,
    },
    sourceAgentRunId: patch.sourceAgentRunId,
    reason: `duplicate create converted to update: ${patch.reason}`,
  };
}

function taskGoalAsCreatePatch(goal: TaskGoal, reason: string): Extract<TaskGoalPatch, { op: "create" }> {
  return {
    op: "create",
    taskGoalId: goal.taskGoalId,
    parentGlobalGoalId: goal.parentGlobalGoalId,
    kind: goal.kind,
    parentTaskGoalId: goal.parentTaskGoalId,
    coordinationGroupId: goal.coordinationGroupId,
    executionMode: goal.executionMode,
    maxConcurrency: goal.maxConcurrency,
    completionPolicy: goal.completionPolicy,
    supersedesTaskGoalId: goal.supersedesTaskGoalId,
    attemptNo: goal.attemptNo,
    physicalAttemptNo: goal.physicalAttemptNo,
    contribution: goal.contribution,
    decompositionStatus: goal.decompositionStatus,
    ownerAgentId: goal.ownerAgentId,
    group: goal.group,
    authorityLevel: goal.authorityLevel,
    objective: goal.objective,
    executorId: goal.executorId,
    executorParams: goal.executorParams,
    preconditions: goal.preconditions,
    successCriteria: goal.successCriteria,
    dependsOn: goal.dependsOn,
    priority: goal.priority,
    trigger: goal.trigger,
    sourceAgentRunId: goal.sourceAgentRunId,
    reason,
  };
}

function withCurrentRevision(patch: TaskGoalPatch, revision: number): TaskGoalPatch {
  if (patch.op === "create") return patch;
  return { ...patch, expectedRevision: revision };
}

function normalizeSemanticDuplicateCreatePatch(
  patch: TaskGoalPatch,
  existingGoals: TaskGoal[],
  catalog: ExecutorCatalogStore,
  agent: AgentContract,
): TaskGoalPatch {
  if (patch.op !== "create") return patch;
  if (patch.supersedesTaskGoalId) return patch;
  if (!agent.outputPolicy.includes("task_goal.update")) return patch;

  const patchKey = taskGoalSemanticKey({
    executorId: patch.executorId,
    executorParams: patch.executorParams,
    catalogExecutor: catalog.get(patch.executorId),
  });
  if (!patchKey) return patch;

  const duplicate = existingGoals
    .filter((goal) => canReuseSemanticDuplicate(goal, agent))
    .map((goal) => ({
      goal,
      key: taskGoalSemanticKey({
        executorId: goal.executorId,
        executorParams: goal.executorParams,
        catalogExecutor: catalog.get(goal.executorId),
      }),
      rank: semanticDuplicateRank(goal),
    }))
    .filter((entry) => entry.key === patchKey)
    .sort((left, right) => left.rank - right.rank || left.goal.createdAtTick - right.goal.createdAtTick)[0]?.goal;

  if (!duplicate) return patch;
  return createPatchAsUpdate(patch, duplicate, "semantic duplicate create converted to update");
}

function createPatchAsUpdate(
  patch: Extract<TaskGoalPatch, { op: "create" }>,
  existing: TaskGoal,
  prefix: string,
): TaskGoalPatch {
  return {
    op: "update",
    taskGoalId: existing.taskGoalId,
    expectedRevision: existing.revision,
    changes: {
      objective: patch.objective,
      maxConcurrency: patch.maxConcurrency,
      executorId: patch.executorId,
      executorParams: patch.executorParams,
      preconditions: patch.preconditions,
      successCriteria: patch.successCriteria,
      dependsOn: patch.dependsOn,
      priority: patch.priority,
      trigger: patch.trigger,
    },
    sourceAgentRunId: patch.sourceAgentRunId,
    reason: `${prefix}: ${patch.reason}`,
  };
}

function canReuseSemanticDuplicate(
  goal: TaskGoal,
  agent: AgentContract,
): boolean {
  if (["succeeded", "cancelled", "failed", "escalated"].includes(goal.state)) {
    return false;
  }
  if (goal.ownerAgentId === agent.agentId) {
    return agent.canUpdate.ownTaskGoals;
  }
  const sameGroup = Boolean(goal.group && agent.group && goal.group === agent.group);
  if (sameGroup && agent.canUpdate.groupTaskGoals) return true;
  return agent.canUpdate.allTaskGoals || agent.authorityLevel === "supervisor";
}

function semanticDuplicateRank(goal: TaskGoal): number {
  if (["validating", "validated", "queued", "assigned", "executing"].includes(goal.state)) {
    return 0;
  }
  if (["dispatch_planned", "ready_to_dispatch", "waiting_engine_ack", "waiting_launch_confirmation", "waiting_projectile_outcome", "waiting_engine_feedback"].includes(goal.state)) {
    return 1;
  }
  if (["feedback_received", "outcome_evaluated", "replanning", "replan_required", "manual_required", "proposed"].includes(goal.state)) {
    return 2;
  }
  return 3;
}

function materiallyChangesReplan(
  existing: TaskGoal,
  patch: Extract<TaskGoalPatch, { op: "update" }>,
  catalog: ExecutorCatalogStore,
): boolean {
  const nextExecutorId = patch.changes.executorId ?? existing.executorId;
  const existingEntry = catalog.get(existing.executorId);
  const nextEntry = catalog.get(nextExecutorId);
  const beforeParams = normalizeTaskGoalExecutorParams(existing.executorParams, {
    executorId: existing.executorId,
    catalogExecutor: existingEntry,
  });
  const afterParams = normalizeTaskGoalExecutorParams(
    patch.changes.executorParams ?? existing.executorParams,
    {
      executorId: nextExecutorId,
      existingParams: existing.executorParams,
      catalogExecutor: nextEntry,
    },
  );
  return stableReplanValue({ executorId: existing.executorId, params: beforeParams }) !==
    stableReplanValue({ executorId: nextExecutorId, params: afterParams });
}

function stableReplanValue(value: unknown): string {
  if (Array.isArray(value)) return `[${value.map(stableReplanValue).join(",")}]`;
  if (value && typeof value === "object") {
    const record = value as Record<string, unknown>;
    return `{${Object.keys(record).sort().map((key) =>
      `${JSON.stringify(key)}:${stableReplanValue(record[key])}`
    ).join(",")}}`;
  }
  return JSON.stringify(value);
}

function transientTargetRemovedCancelProtectionReason(
  patch: TaskGoalPatch,
  existingGoal: TaskGoal | undefined,
  recentEvents: Array<Record<string, unknown>>,
): string | undefined {
  if (patch.op !== "cancel" || !existingGoal) return undefined;
  if (!isTargetRemovedReason(patch.reason)) return undefined;
  if (!isActiveObservationGoal(existingGoal)) return undefined;
  const targetIds = taskGoalTargetIds(existingGoal);
  if (targetIds.length === 0) return undefined;
  const hasFreshUpdate = recentEvents.some((event) =>
    isObservationUpdateEvent(event) &&
    eventTargetIds(event).some((eventTargetId) => targetIds.includes(eventTargetId)),
  );
  if (!hasFreshUpdate) return undefined;
  return `ignored transient target_removed cancel for active observation goal ${existingGoal.taskGoalId}; fresh target update still present`;
}

function isTargetRemovedReason(reason: string): boolean {
  const normalized = reason.toLowerCase();
  return normalized.includes("target_removed") ||
    normalized.includes("target removed") ||
    normalized.includes("target-remove") ||
    normalized.includes("目标离开") ||
    normalized.includes("目标移除");
}

function isActiveObservationGoal(goal: TaskGoal): boolean {
  if (!["assigned", "executing", "waiting_engine_ack", "waiting_launch_confirmation", "waiting_projectile_outcome", "waiting_engine_feedback"].includes(goal.state)) {
    return false;
  }
  const text = [
    goal.taskGoalId,
    goal.objective,
    goal.executorId,
    goal.executorParams.action,
    goal.executorParams.actionKeyword,
    goal.executorParams.runtimeAction,
  ].map((value) => String(value ?? "").toLowerCase()).join(" ");
  return text.includes("observe") ||
    text.includes("observation") ||
    text.includes("newheading") ||
    text.includes("target_updated");
}

function taskGoalTargetIds(goal: TaskGoal): string[] {
  return uniqueStrings([
    goal.executorParams.targetId,
    goal.executorParams.target_id,
    goal.executorParams.canonicalTargetId,
    goal.executorParams.semanticId,
    goal.executorParams.entityId,
    goal.executorParams.entity_id,
  ]);
}

function isObservationUpdateEvent(event: Record<string, unknown>): boolean {
  const type = String(event.type ?? event.eventType ?? event.eventTypeName ?? "").toLowerCase();
  if (type.includes("remove")) return false;
  return type.includes("updated") ||
    type.includes("detected") ||
    type.includes("detection_event");
}

function eventTargetIds(event: Record<string, unknown>): string[] {
  const payload = isRecordValue(event.payload) ? event.payload : {};
  const target = isRecordValue(event.target) ? event.target : {};
  return uniqueStrings([
    event.targetId,
    event.target_id,
    event.entityId,
    event.entity_id,
    event.canonicalTargetId,
    event.semanticId,
    payload.targetId,
    payload.target_id,
    payload.entityId,
    payload.entity_id,
    payload.canonicalTargetId,
    payload.semanticId,
    target.targetId,
    target.target_id,
    target.entityId,
    target.entity_id,
    target.canonicalTargetId,
    target.semanticId,
    event.targetAliases,
    payload.targetAliases,
    target.targetAliases,
  ]);
}

function uniqueStrings(values: unknown[]): string[] {
  const result: string[] = [];
  const seen = new Set<string>();
  const visit = (value: unknown) => {
    if (Array.isArray(value)) {
      for (const entry of value) visit(entry);
      return;
    }
    if (typeof value !== "string") return;
    const trimmed = value.trim();
    if (!trimmed || seen.has(trimmed)) return;
    seen.add(trimmed);
    result.push(trimmed);
  };
  for (const value of values) visit(value);
  return result;
}

function isRecordValue(value: unknown): value is Record<string, unknown> {
  return Boolean(value && typeof value === "object" && !Array.isArray(value));
}

function isEmptySealedParent(goals: TaskGoal[], parentTaskGoalId: string): boolean {
  const parent = goals.find((goal) => goal.taskGoalId === parentTaskGoalId);
  if (!parent || parent.kind !== "milestone" || parent.decompositionStatus !== "sealed") {
    return false;
  }
  return !goals.some((goal) => goal.parentTaskGoalId === parentTaskGoalId);
}

function catalogExecutorForPatch(
  patch: TaskGoalPatch,
  existingGoal: TaskGoal | undefined,
  catalog: ExecutorCatalogStore,
): ExecutorCatalogEntry | undefined {
  if (patch.op === "create") {
    return catalog.get(patch.executorId);
  }
  if (patch.op === "update") {
    return catalog.get(patch.changes.executorId ?? existingGoal?.executorId ?? "");
  }
  return undefined;
}
