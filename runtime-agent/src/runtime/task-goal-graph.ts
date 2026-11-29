import { FactionError, scopeKey, type FactionRunScope } from "./faction-registry.js";
import type {
  TaskGoal,
  TaskGoalPatch,
  TaskGoalApplyResult,
  TaskGoalState,
} from "./task-goal-types.js";
import {
  isStateTransitionAllowed,
  TERMINAL_STATES,
} from "./task-goal-types.js";
import { targetRefsFromParams } from "./task-goal-dispatch.js";

// ---------------------------------------------------------------------------
// TaskGoalGraph
// ---------------------------------------------------------------------------

export class TaskGoalGraph {
  #goals: Map<string, TaskGoal> = new Map();
  #revision = 0;

  exportState() { return { revision: this.#revision, goals: structuredClone(this.list()) }; }
  restore(state: { revision: number; goals: TaskGoal[] }): void {
    this.#goals = new Map(structuredClone(state.goals).map((g) => [g.taskGoalId, g]));
    this.#revision = state.revision;
  }

  revision(): number {
    return this.#revision;
  }

  list(filter?: {
    state?: TaskGoalState[];
    ownerAgentId?: string;
    group?: string;
  }): TaskGoal[] {
    let results = Array.from(this.#goals.values());
    if (filter) {
      if (filter.state) {
        results = results.filter((g) => filter.state!.includes(g.state));
      }
      if (filter.ownerAgentId) {
        results = results.filter((g) => g.ownerAgentId === filter.ownerAgentId);
      }
      if (filter.group) {
        results = results.filter((g) => g.group === filter.group);
      }
    }
    return results;
  }

  get(taskGoalId: string): TaskGoal | undefined {
    return this.#goals.get(taskGoalId);
  }

  snapshotMap(): Map<string, TaskGoal> {
    return new Map(this.#goals);
  }

  /**
   * Validate and apply one compiled planning unit against an isolated graph.
   * The live graph is replaced only after every patch and the sealed target
   * manifest have passed, so a batch can never leave an empty milestone or a
   * partial set of action children behind.
   */
  applyPatchSetAtomically(input: {
    patches: TaskGoalPatch[];
    expectedRevision: number;
    tickId: number;
    validate: (patch: TaskGoalPatch, candidate: Map<string, TaskGoal>) => void;
  }):
    | { ok: true; taskGoals: TaskGoal[]; graphRevision: number }
    | { ok: false; code: string; reason: string; patch?: TaskGoalPatch; graphRevision: number } {
    if (input.expectedRevision !== this.#revision) {
      return {
        ok: false,
        code: "stale_planning_context",
        reason: `Expected graph revision ${input.expectedRevision}, actual ${this.#revision}`,
        graphRevision: this.#revision,
      };
    }
    const next = new TaskGoalGraph();
    next.restore(this.exportState());
    const createdIds = new Set(
      input.patches.filter((patch) => patch.op === "create").map((patch) => patch.taskGoalId),
    );
    const applied: TaskGoal[] = [];
    let pending = [...input.patches];
    while (pending.length > 0) {
      const ready = pending.filter((patch) => patch.op !== "create" || (
        patch.dependsOn.every((id) => next.#goals.has(id)) &&
        (!patch.parentTaskGoalId || next.#goals.has(patch.parentTaskGoalId)) &&
        (!patch.supersedesTaskGoalId || next.#goals.has(patch.supersedesTaskGoalId))
      ));
      if (ready.length === 0) {
        return {
          ok: false,
          code: "atomic_plan_dependency_unresolved",
          reason: "Compiled plan contains a missing or cyclic dependency",
          graphRevision: this.#revision,
        };
      }
      for (const patch of ready) {
        try {
          input.validate(patch, next.snapshotMap());
        } catch (error) {
          return {
            ok: false,
            code: "atomic_plan_validation_failed",
            reason: error instanceof Error ? error.message : String(error),
            patch,
            graphRevision: this.#revision,
          };
        }
        const result = next.applyPatch({
          patch,
          tickId: input.tickId,
          allowSealedParentExpansion: patch.op === "create" && Boolean(
            patch.parentTaskGoalId && createdIds.has(patch.parentTaskGoalId)
          ),
        });
        if (!result.ok) {
          return { ...result, patch, graphRevision: this.#revision };
        }
        applied.push(result.taskGoal);
      }
      const readyIds = new Set(ready.map((patch) => patch.taskGoalId));
      pending = pending.filter((patch) => !readyIds.has(patch.taskGoalId));
    }

    for (const patch of input.patches) {
      if (patch.op !== "create" || patch.kind !== "milestone" || patch.decompositionStatus !== "sealed") continue;
      const manifest = Array.isArray(patch.successCriteria.targetManifest)
        ? patch.successCriteria.targetManifest
        : [];
      const expectedActionIds = new Set(manifest.flatMap((entry) => {
        if (!entry || typeof entry !== "object") return [];
        const id = (entry as Record<string, unknown>).actionTaskGoalId;
        return typeof id === "string" && id ? [id] : [];
      }));
      const childIds = new Set(next.list()
        .filter((goal) => goal.parentTaskGoalId === patch.taskGoalId && (goal.kind ?? "action") === "action")
        .map((goal) => goal.taskGoalId));
      if (expectedActionIds.size === 0 ||
        expectedActionIds.size !== childIds.size ||
        [...expectedActionIds].some((id) => !childIds.has(id))) {
        return {
          ok: false,
          code: "atomic_plan_manifest_incomplete",
          reason: `Sealed milestone ${patch.taskGoalId} target manifest does not match its action children`,
          patch,
          graphRevision: this.#revision,
        };
      }
    }

    this.#goals = next.#goals;
    this.#revision = next.#revision;
    return { ok: true, taskGoals: applied, graphRevision: this.#revision };
  }

  /** Apply a faction plan atomically, including forward references in a create batch. */
  applyBatch(input: {
    patches: TaskGoalPatch[];
    expectedRevision: number;
    tickId: number;
    scope: FactionRunScope;
    missionGoalId: string;
    maxDepth: number;
    maxActiveGoals: number;
    validate: (patch: TaskGoalPatch, candidate: Map<string, TaskGoal>) => void;
  }): void {
    if (input.expectedRevision !== this.#revision) throw new FactionError("STALE_PLANNING_CONTEXT", "graph revision changed");
    const next = new TaskGoalGraph();
    next.#goals = structuredClone(this.#goals);
    next.#revision = this.#revision;
    const ids = new Set<string>();
    const createdInBatch = new Set(input.patches.filter((patch) => patch.op === "create").map((patch) => patch.taskGoalId));
    for (const patch of input.patches) {
      if (ids.has(patch.taskGoalId)) throw new FactionError("INVALID_PLAN", "one operation per goal in a batch");
      ids.add(patch.taskGoalId);
      const existing = next.get(patch.taskGoalId);
      if (patch.op === "create") {
        if (patch.parentGlobalGoalId !== input.missionGoalId) throw new FactionError("CROSS_FACTION_GOAL_LINK_DENIED", "wrong root mission");
        if ((patch.kind === "milestone") !== (patch.executorId === "")) throw new FactionError("INVALID_PLAN", "only action nodes bind an executor");
      } else {
        if (!existing?.scope || scopeKey(existing.scope) !== scopeKey(input.scope) || existing.parentGlobalGoalId !== input.missionGoalId) {
          throw new FactionError("CROSS_FACTION_GOAL_LINK_DENIED", "goal is outside this mission scope");
        }
        if (["dispatch_planned", "ready_to_dispatch", "waiting_engine_ack", "waiting_launch_confirmation", "waiting_projectile_outcome", "waiting_engine_feedback", "executing"].includes(existing.state)) {
          throw new FactionError("COMMAND_IN_FLIGHT", "reconcile the invocation before changing its goal");
        }
      }
    }
    let pending = [...input.patches];
    while (pending.length) {
      const ready = pending.filter((p) => p.op !== "create" || (
        p.dependsOn.every((id) => next.#goals.has(id)) &&
        (!p.parentTaskGoalId || next.#goals.has(p.parentTaskGoalId)) &&
        (!p.supersedesTaskGoalId || next.#goals.has(p.supersedesTaskGoalId))
      ));
      if (!ready.length) throw new FactionError("INVALID_PLAN", "missing or cyclic dependencies");
      for (const patch of ready) {
        const applied = next.applyPatch({
          patch,
          tickId: input.tickId,
          allowSealedParentExpansion: patch.op === "create" && Boolean(patch.parentTaskGoalId && createdInBatch.has(patch.parentTaskGoalId)),
        });
        if (!applied.ok) throw new FactionError(applied.code, applied.reason);
        next.#goals.set(patch.taskGoalId, { ...applied.taskGoal, scope: { ...input.scope } });
      }
      const appliedIds = new Set(ready.map((p) => p.taskGoalId));
      pending = pending.filter((p) => !appliedIds.has(p.taskGoalId));
    }
    // Completion dependencies include both explicit prerequisites and a milestone's children.
    const edges = new Map<string, string[]>();
    for (const goal of next.#goals.values()) {
      if ((goal.kind === "milestone") !== (goal.executorId === "")) throw new FactionError("INVALID_PLAN", "milestone/action executor mismatch");
      edges.set(goal.taskGoalId, [...goal.dependsOn]);
      for (const depId of goal.dependsOn) {
        const dep = next.get(depId);
        if (!dep || dep.parentGlobalGoalId !== goal.parentGlobalGoalId || !dep.scope || !goal.scope || scopeKey(dep.scope) !== scopeKey(goal.scope)) {
          throw new FactionError("CROSS_FACTION_GOAL_LINK_DENIED", "invalid dependency scope");
        }
      }
      let cursor = goal;
      const ancestors = new Set([goal.taskGoalId]);
      while (cursor.parentTaskGoalId) {
        const parent = next.get(cursor.parentTaskGoalId);
        if (!parent || parent.kind !== "milestone" || parent.parentGlobalGoalId !== goal.parentGlobalGoalId ||
          !parent.scope || !goal.scope || scopeKey(parent.scope) !== scopeKey(goal.scope)) {
          throw new FactionError("CROSS_FACTION_GOAL_LINK_DENIED", "invalid parent");
        }
        if (ancestors.has(parent.taskGoalId) || ancestors.size >= input.maxDepth) throw new FactionError("INVALID_PLAN", "cyclic or excessive hierarchy");
        ancestors.add(parent.taskGoalId);
        cursor = parent;
      }
      if (goal.supersedesTaskGoalId) {
        const superseded = next.get(goal.supersedesTaskGoalId);
        if (!superseded || superseded.kind !== "action" || goal.kind !== "action" ||
          superseded.parentGlobalGoalId !== goal.parentGlobalGoalId ||
          !validReplanLineage(superseded, goal)) {
          throw new FactionError("INVALID_PLAN", "invalid replanning lineage");
        }
      }
    }
    for (const goal of next.#goals.values()) if (goal.parentTaskGoalId) edges.get(goal.parentTaskGoalId)!.push(goal.taskGoalId);
    const visiting = new Set<string>();
    const visited = new Set<string>();
    const visit = (id: string) => {
      if (visiting.has(id)) throw new FactionError("INVALID_PLAN", "completion dependency cycle");
      if (visited.has(id)) return;
      visiting.add(id);
      for (const dep of edges.get(id) ?? []) visit(dep);
      visiting.delete(id);
      visited.add(id);
    };
    for (const id of edges.keys()) visit(id);
    if (next.list().filter((g) => g.parentGlobalGoalId === input.missionGoalId && !TERMINAL_STATES.includes(g.state)).length > input.maxActiveGoals) throw new FactionError("PLANNING_BUDGET_EXHAUSTED", "too many active goals");
    for (const patch of input.patches) input.validate(patch, next.snapshotMap());
    this.#goals = next.#goals;
    this.#revision = next.#revision;
  }

  // -------------------------------------------------------------------------
  // applyPatch
  // -------------------------------------------------------------------------

  applyPatch(input: {
    patch: TaskGoalPatch;
    tickId: number;
    allowSealedParentExpansion?: boolean;
  }): TaskGoalApplyResult {
    const { patch, tickId } = input;

    switch (patch.op) {
      case "create":
        return this.#handleCreate(patch, tickId, input.allowSealedParentExpansion === true);
      case "update":
        return this.#handleUpdate(patch, tickId);
      case "cancel":
        return this.#handleCancel(patch, tickId);
    }
  }

  /** Only deterministic milestone evaluation may use this transition; action nodes require engine feedback. */
  completeMilestone(
    id: string,
    tickId: number,
    evidenceSatisfied?: (goal: TaskGoal) => boolean,
  ): void {
    const goal = this.#goals.get(id);
    if (!goal || goal.kind !== "milestone" || goal.decompositionStatus !== "sealed" || !["validating", "validated"].includes(goal.state)) {
      throw new FactionError("INVALID_PLAN", "milestone is not ready for outcome evaluation");
    }
    const aggregate = this.milestoneAggregate(id, evidenceSatisfied);
    if ((aggregate.configured && !aggregate.satisfied) ||
      (!aggregate.configured && this.list().some((g) => g.parentTaskGoalId === id && g.state !== "succeeded")) ||
      goal.dependsOn.some((dependency) => this.get(dependency)?.state !== "succeeded")) {
      throw new FactionError("INVALID_PLAN", "milestone prerequisites are unfinished");
    }
    this.#goals.set(id, { ...goal, state: "succeeded", updatedAtTick: tickId, revision: goal.revision + 1 });
    this.#revision++;
  }

  /** Runtime-only closure for an action whose target is already terminal in authoritative world evidence. */
  completeActionFromEvidence(id: string, tickId: number): TaskGoalApplyResult {
    const goal = this.#goals.get(id);
    if (!goal) {
      return { ok: false, code: "task_goal_not_found", reason: `TaskGoal ${id} not found`, graphRevision: this.#revision };
    }
    if ((goal.kind ?? "action") !== "action") {
      return { ok: false, code: "task_goal_not_action", reason: `TaskGoal ${id} is not an action`, graphRevision: this.#revision };
    }
    if (goal.state === "succeeded") return { ok: true, taskGoal: goal, graphRevision: this.#revision };
    const updated: TaskGoal = {
      ...goal,
      state: "succeeded",
      updatedAtTick: tickId,
      revision: goal.revision + 1,
    };
    this.#goals.set(id, updated);
    this.#revision++;
    return { ok: true, taskGoal: updated, graphRevision: this.#revision };
  }

  /**
   * Recover milestones that an older runtime accidentally sent through the
   * executable TODO lifecycle. Milestones are evaluated only from structured
   * evidence or child aggregation, so queued/assigned/failed are invalid
   * states for them.
   */
  repairMilestoneEvaluation(id: string, tickId: number): TaskGoalApplyResult {
    const goal = this.#goals.get(id);
    if (!goal) {
      return {
        ok: false,
        code: "task_goal_not_found",
        reason: `TaskGoal ${id} not found`,
        graphRevision: this.#revision,
      };
    }
    if (goal.kind !== "milestone") {
      return {
        ok: false,
        code: "task_goal_not_milestone",
        reason: `TaskGoal ${id} is not a milestone`,
        graphRevision: this.#revision,
      };
    }
    if (goal.state === "succeeded" || goal.state === "cancelled") {
      return {
        ok: false,
        code: "terminal_state",
        reason: `Cannot repair milestone already in terminal state ${goal.state}`,
        graphRevision: this.#revision,
      };
    }
    if (goal.state === "validating") {
      return { ok: true, taskGoal: goal, graphRevision: this.#revision };
    }
    const repaired: TaskGoal = {
      ...goal,
      state: "validating",
      updatedAtTick: tickId,
      revision: goal.revision + 1,
    };
    this.#goals.set(id, repaired);
    this.#revision++;
    return { ok: true, taskGoal: repaired, graphRevision: this.#revision };
  }

  /** Evaluate only the latest action in each retry lineage. Historical attempts remain auditable. */
  milestoneAggregate(id: string, evidenceSatisfied?: (goal: TaskGoal) => boolean): {
    configured: boolean;
    satisfied: boolean;
    latestChildIds: string[];
    succeededChildIds: string[];
    evidenceSatisfiedChildIds: string[];
  } {
    const goal = this.#goals.get(id);
    if (!goal?.completionPolicy) return { configured: false, satisfied: false, latestChildIds: [], succeededChildIds: [], evidenceSatisfiedChildIds: [] };
    const children = this.list().filter((candidate) => candidate.parentTaskGoalId === id);
    const supersededIds = new Set(children.map((candidate) => candidate.supersedesTaskGoalId).filter((value): value is string => Boolean(value)));
    const latestLeaves = children.filter((candidate) => !supersededIds.has(candidate.taskGoalId));
    const manifest = Array.isArray(goal.successCriteria.targetManifest)
      ? goal.successCriteria.targetManifest
      : undefined;
    const manifestActionIds = manifest?.flatMap((entry) => {
      if (!entry || typeof entry !== "object") return [];
      const actionId = (entry as Record<string, unknown>).actionTaskGoalId;
      return typeof actionId === "string" && actionId ? [actionId] : [];
    });
    const childrenById = new Map(children.map((child) => [child.taskGoalId, child]));
    const latest = manifestActionIds
      ? manifestActionIds.flatMap((actionId) => {
          const leaf = latestLeaves.find((candidate) =>
            taskGoalLineageContains(candidate, actionId, childrenById)
          );
          return leaf ? [leaf] : [];
        })
      : latestLeaves;
    const completeManifest = !manifestActionIds || (
      manifestActionIds.length === (manifest?.length ?? 0) &&
      latest.length === manifestActionIds.length &&
      new Set(latest.map((candidate) => candidate.taskGoalId)).size === latest.length
    );
    const succeeded = latest.filter((candidate) => candidate.state === "succeeded");
    const externallySatisfied = latest.filter((candidate) =>
      candidate.state !== "succeeded" && evidenceSatisfied?.(candidate),
    );
    const satisfiedCount = succeeded.length + externallySatisfied.length;
    return {
      configured: true,
      satisfied: latest.length > 0 && completeManifest && (goal.completionPolicy === "any"
        ? satisfiedCount > 0
        : satisfiedCount === latest.length),
      latestChildIds: latest.map((candidate) => candidate.taskGoalId),
      succeededChildIds: succeeded.map((candidate) => candidate.taskGoalId),
      evidenceSatisfiedChildIds: externallySatisfied.map((candidate) => candidate.taskGoalId),
    };
  }

  // -------------------------------------------------------------------------
  // markState
  // -------------------------------------------------------------------------

  markState(input: {
    taskGoalId: string;
    from?: TaskGoalState;
    to: TaskGoalState;
    tickId: number;
    reason: string;
  }): TaskGoalApplyResult {
    const existing = this.#goals.get(input.taskGoalId);
    if (!existing) {
      return {
        ok: false,
        code: "task_goal_not_found",
        reason: `TaskGoal ${input.taskGoalId} not found`,
        graphRevision: this.#revision,
      };
    }

    if (existing.kind === "milestone") {
      return {
        ok: false,
        code: "milestone_runtime_owned",
        reason: "Milestones can only be completed by deterministic evidence evaluation or cancelled by a plan patch",
        graphRevision: this.#revision,
      };
    }

    if (input.from && existing.state !== input.from) {
      return {
        ok: false,
        code: "state_mismatch",
        reason: `Expected state ${input.from}, actual ${existing.state}`,
        graphRevision: this.#revision,
      };
    }

    if (!isStateTransitionAllowed(existing.state, input.to)) {
      return {
        ok: false,
        code: "invalid_state_transition",
        reason: `Cannot transition from ${existing.state} to ${input.to}`,
        graphRevision: this.#revision,
      };
    }

    const updated: TaskGoal = {
      ...existing,
      state: input.to,
      updatedAtTick: input.tickId,
      revision: existing.revision + 1,
    };
    this.#goals.set(input.taskGoalId, updated);
    this.#revision += 1;
    return { ok: true, taskGoal: updated, graphRevision: this.#revision };
  }

  // -------------------------------------------------------------------------
  // Private: handleCreate
  // -------------------------------------------------------------------------

  #handleCreate(
    patch: Extract<TaskGoalPatch, { op: "create" }>,
    tickId: number,
    allowSealedParentExpansion: boolean,
  ): TaskGoalApplyResult {
    if (this.#goals.has(patch.taskGoalId)) {
      return {
        ok: false,
        code: "duplicate_task_goal",
        reason: `TaskGoal ${patch.taskGoalId} already exists`,
        graphRevision: this.#revision,
      };
    }

    const parent = patch.parentTaskGoalId ? this.#goals.get(patch.parentTaskGoalId) : undefined;
    if (patch.parentTaskGoalId && (!parent || parent.kind !== "milestone" || parent.parentGlobalGoalId !== patch.parentGlobalGoalId)) {
      return { ok: false, code: "invalid_parent", reason: `Parent ${patch.parentTaskGoalId} is not a milestone in this mission`, graphRevision: this.#revision };
    }
    const superseded = patch.supersedesTaskGoalId ? this.#goals.get(patch.supersedesTaskGoalId) : undefined;
    const repairsLegacyOrphan = Boolean(
      superseded &&
      !superseded.parentTaskGoalId &&
      !superseded.coordinationGroupId &&
      patch.parentTaskGoalId &&
      parent?.taskGoalId === patch.parentTaskGoalId &&
      parent.coordinationGroupId === patch.coordinationGroupId,
    );
    const validLegacyOrphanRepair = Boolean(
      repairsLegacyOrphan &&
      superseded &&
      patch.attemptNo === (superseded.attemptNo ?? 1) + 1 &&
      sameGoalTargets(superseded, patch),
    );
    if (patch.supersedesTaskGoalId && (!superseded || superseded.kind !== "action" || patch.kind !== "action" ||
      superseded.parentGlobalGoalId !== patch.parentGlobalGoalId ||
      (!validReplanLineage(superseded, patch) && !validLegacyOrphanRepair))) {
      return { ok: false, code: "invalid_replan_lineage", reason: `Superseded goal ${patch.supersedesTaskGoalId} is not an action in the same branch`, graphRevision: this.#revision };
    }
    if (parent?.decompositionStatus === "sealed" && !superseded && !allowSealedParentExpansion) {
      return { ok: false, code: "sealed_parent", reason: "cannot add a new branch to a sealed milestone", graphRevision: this.#revision };
    }

    // Check dependency cycle prevention for create
    if (patch.dependsOn.length > 0) {
      for (const depId of patch.dependsOn) {
        const dep = this.#goals.get(depId);
        if (!dep) {
          return {
            ok: false,
            code: "dependency_missing",
            reason: `Dependency ${depId} not found in graph`,
            graphRevision: this.#revision,
          };
        }
      }
      const cycleResult = this.#detectCycle(patch.taskGoalId, patch.dependsOn);
      if (!cycleResult.ok) {
        return cycleResult;
      }
    }

    const goal: TaskGoal = {
      taskGoalId: patch.taskGoalId,
      kind: patch.kind,
      parentTaskGoalId: patch.parentTaskGoalId,
      coordinationGroupId: patch.coordinationGroupId,
      executionMode: patch.executionMode,
      maxConcurrency: patch.maxConcurrency,
      completionPolicy: patch.completionPolicy,
      supersedesTaskGoalId: patch.supersedesTaskGoalId,
      attemptNo: patch.attemptNo,
      physicalAttemptNo: patch.physicalAttemptNo,
      contribution: patch.contribution,
      decompositionStatus: patch.decompositionStatus,
      parentGlobalGoalId: patch.parentGlobalGoalId,
      ownerAgentId: patch.ownerAgentId,
      group: patch.group,
      authorityLevel: patch.authorityLevel,
      state: "validating",
      objective: patch.objective,
      executorId: patch.executorId,
      executorParams: patch.executorParams,
      preconditions: patch.preconditions,
      successCriteria: patch.successCriteria,
      dependsOn: patch.dependsOn,
      priority: patch.priority,
      trigger: patch.trigger,
      createdAtTick: tickId,
      updatedAtTick: tickId,
      sourceAgentRunId: patch.sourceAgentRunId,
      revision: 0,
    };

    this.#goals.set(patch.taskGoalId, goal);
    this.#revision += 1;
    return { ok: true, taskGoal: goal, graphRevision: this.#revision };
  }

  // -------------------------------------------------------------------------
  // Private: handleUpdate
  // -------------------------------------------------------------------------

  #handleUpdate(patch: Extract<TaskGoalPatch, { op: "update" }>, tickId: number): TaskGoalApplyResult {
    const existing = this.#goals.get(patch.taskGoalId);
    if (!existing) {
      return {
        ok: false,
        code: "task_goal_not_found",
        reason: `TaskGoal ${patch.taskGoalId} not found`,
        graphRevision: this.#revision,
      };
    }

    // Revision check (optimistic locking)
    if (existing.revision !== patch.expectedRevision) {
      return {
        ok: false,
        code: "revision_mismatch",
        reason: `Expected revision ${patch.expectedRevision}, actual ${existing.revision}`,
        graphRevision: this.#revision,
      };
    }

    // Cannot update terminal goals
    if (TERMINAL_STATES.includes(existing.state)) {
      return {
        ok: false,
        code: "terminal_state",
        reason: `Cannot update TaskGoal in terminal state ${existing.state}`,
        graphRevision: this.#revision,
      };
    }

    // Dependency cycle check if dependsOn changed
    if (patch.changes.dependsOn) {
      const cycleResult = this.#detectCycle(patch.taskGoalId, patch.changes.dependsOn);
      if (!cycleResult.ok) {
        return cycleResult;
      }
    }

    const updated: TaskGoal = {
      ...existing,
      objective: patch.changes.objective ?? existing.objective,
      decompositionStatus: patch.changes.decompositionStatus ?? existing.decompositionStatus,
      maxConcurrency: patch.changes.maxConcurrency ?? existing.maxConcurrency,
      executorId: patch.changes.executorId ?? existing.executorId,
      executorParams: patch.changes.executorParams ?? existing.executorParams,
      preconditions: patch.changes.preconditions ?? existing.preconditions,
      successCriteria: patch.changes.successCriteria ?? existing.successCriteria,
      dependsOn: patch.changes.dependsOn ?? existing.dependsOn,
      priority: patch.changes.priority ?? existing.priority,
      trigger: patch.changes.trigger ?? existing.trigger,
      updatedAtTick: tickId,
      revision: existing.revision + 1,
    };

    this.#goals.set(patch.taskGoalId, updated);
    this.#revision += 1;
    return { ok: true, taskGoal: updated, graphRevision: this.#revision };
  }

  // -------------------------------------------------------------------------
  // Private: handleCancel
  // -------------------------------------------------------------------------

  #handleCancel(patch: Extract<TaskGoalPatch, { op: "cancel" }>, tickId: number): TaskGoalApplyResult {
    const existing = this.#goals.get(patch.taskGoalId);
    if (!existing) {
      return {
        ok: false,
        code: "task_goal_not_found",
        reason: `TaskGoal ${patch.taskGoalId} not found`,
        graphRevision: this.#revision,
      };
    }

    // Revision check
    if (existing.revision !== patch.expectedRevision) {
      return {
        ok: false,
        code: "revision_mismatch",
        reason: `Expected revision ${patch.expectedRevision}, actual ${existing.revision}`,
        graphRevision: this.#revision,
      };
    }

    // Cannot cancel terminal goals
    if (TERMINAL_STATES.includes(existing.state)) {
      return {
        ok: false,
        code: "terminal_state",
        reason: `Cannot cancel TaskGoal already in terminal state ${existing.state}`,
        graphRevision: this.#revision,
      };
    }

    const updated: TaskGoal = {
      ...existing,
      state: "cancelled",
      updatedAtTick: tickId,
      revision: existing.revision + 1,
    };

    this.#goals.set(patch.taskGoalId, updated);
    this.#revision += 1;
    return { ok: true, taskGoal: updated, graphRevision: this.#revision };
  }

  // -------------------------------------------------------------------------
  // Cycle detection (deterministic, not dependent on insertion order)
  // -------------------------------------------------------------------------

  #detectCycle(
    newTaskGoalId: string,
    newDeps: string[],
  ): TaskGoalApplyResult {
    // Build adjacency: each goal -> its dependsOn
    // And add the new goal's edges
    const adj = new Map<string, Set<string>>();
    for (const [id, goal] of this.#goals) {
      adj.set(id, new Set(goal.dependsOn));
    }
    adj.set(newTaskGoalId, new Set(newDeps));

    // Ensure all nodes are in adj
    for (const depId of newDeps) {
      if (!adj.has(depId)) {
        adj.set(depId, new Set());
      }
    }

    // Perform DFS for cycle detection using WHITE/GRAY/BLACK colors
    const WHITE = 0;
    const GRAY = 1;
    const BLACK = 2;
    const color = new Map<string, number>();

    const sortedKeys = Array.from(adj.keys()).sort();

    const hasCycle = (node: string): boolean => {
      if (!color.has(node)) return false;
      if (color.get(node) === GRAY) return true;
      if (color.get(node) === BLACK) return false;

      color.set(node, GRAY);
      const neighbors = adj.get(node) ?? new Set();
      for (const neighbor of Array.from(neighbors).sort()) {
        if (hasCycle(neighbor)) return true;
      }
      color.set(node, BLACK);
      return false;
    };

    for (const node of sortedKeys) {
      if (!color.has(node)) {
        color.set(node, WHITE);
      }
    }

    for (const node of sortedKeys) {
      if (color.get(node) === WHITE) {
        if (hasCycle(node)) {
          return {
            ok: false,
            code: "dependency_cycle",
            reason: "Adding this dependency would create a cycle",
            graphRevision: this.#revision,
          };
        }
      }
    }

    return { ok: true, taskGoal: null as unknown as TaskGoal, graphRevision: this.#revision };
  }
}

function taskGoalLineageContains(
  leaf: TaskGoal,
  ancestorId: string,
  goalsById: Map<string, TaskGoal>,
): boolean {
  let current: TaskGoal | undefined = leaf;
  const visited = new Set<string>();
  while (current && !visited.has(current.taskGoalId)) {
    if (current.taskGoalId === ancestorId) return true;
    visited.add(current.taskGoalId);
    current = current.supersedesTaskGoalId
      ? goalsById.get(current.supersedesTaskGoalId)
      : undefined;
  }
  return false;
}

function sameGoalTargets(
  left: Pick<TaskGoal, "executorParams" | "preconditions" | "successCriteria">,
  right: Pick<TaskGoal, "executorParams" | "preconditions" | "successCriteria"> |
    Extract<TaskGoalPatch, { op: "create" }>,
): boolean {
  const targetRefs = (goal: typeof left | typeof right) => Array.from(new Set([
    ...targetRefsFromParams(goal.executorParams),
    ...targetRefsFromParams(goal.preconditions),
    ...targetRefsFromParams(goal.successCriteria),
  ])).sort();
  const leftTargets = targetRefs(left);
  const rightTargets = targetRefs(right);
  return leftTargets.length > 0 &&
    leftTargets.length === rightTargets.length &&
    leftTargets.every((target, index) => target === rightTargets[index]);
}

function validReplanLineage(
  superseded: TaskGoal,
  replacement: Pick<TaskGoal, "parentTaskGoalId" | "coordinationGroupId" | "attemptNo" | "physicalAttemptNo" | "executorParams" | "preconditions" | "successCriteria">,
): boolean {
  if (!sameGoalTargets(superseded, replacement)) return false;
  const sameBranch = superseded.parentTaskGoalId === replacement.parentTaskGoalId &&
    superseded.coordinationGroupId === replacement.coordinationGroupId;
  if (sameBranch) {
    const previousPhysicalAttempt = superseded.physicalAttemptNo ?? superseded.attemptNo ?? 1;
    const replacementPhysicalAttempt = replacement.physicalAttemptNo ?? replacement.attemptNo ?? 1;
    return replacement.attemptNo === (superseded.attemptNo ?? 1) + 1 &&
      [previousPhysicalAttempt, previousPhysicalAttempt + 1].includes(replacementPhysicalAttempt);
  }
  const recoverableState = ["replan_required", "failed", "cancelled", "escalated"].includes(
    superseded.state,
  );
  return recoverableState &&
    Boolean(replacement.parentTaskGoalId && replacement.coordinationGroupId) &&
    replacement.attemptNo === 1 &&
    (replacement.physicalAttemptNo ?? 1) === 1;
}
