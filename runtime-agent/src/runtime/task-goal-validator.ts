import type {
  ExecutorCatalogEntry,
} from "./executor-catalog.js";
import type { ExecutorCatalogStore } from "./executor-catalog.js";
import type {
  TaskGoal,
  TaskGoalPatch,
  TaskGoalValidationResult,
} from "./task-goal-types.js";
import {
  canonicalExecutorParams,
  flightWaypointsFromParams,
  isFlyWaypointsExecutor,
  targetRefsFromParams,
} from "./task-goal-dispatch.js";
import { isUsableGeographicCoordinate } from "./geospatial.js";
import {
  suppressionStageGateBindingIssue,
  taskGoalStageGateBlocker,
  type TaskGoalStageGate,
} from "./task-goal-stage-gate.js";

export type TaskGoalValidationContext = {
  agentGroup?: string;
  worldStateSummary?: Record<string, unknown>;
};

// ---------------------------------------------------------------------------
// TaskGoalValidator
// ---------------------------------------------------------------------------

export class TaskGoalValidator {
  constructor(
    private catalog: ExecutorCatalogStore,
    private options: {
      stageGates?: TaskGoalStageGate[];
      maxDeterministicReplans?: number;
    } = {},
  ) {}

  validatePatch(
    patch: TaskGoalPatch,
    existingGoals: Map<string, TaskGoal>,
    context: TaskGoalValidationContext = {},
  ): TaskGoalValidationResult {
    const errors: Array<{ code: string; message: string; path: string[] }> = [];

    if (
      patch.op === "create" &&
      patch.supersedesTaskGoalId &&
      this.options.maxDeterministicReplans !== undefined &&
      (patch.physicalAttemptNo ?? patch.attemptNo ?? 1) > this.options.maxDeterministicReplans + 1
    ) {
      errors.push({
        code: "replan_attempt_limit_exceeded",
        message: `Same-target physical attempt ${patch.physicalAttemptNo ?? patch.attemptNo ?? 1} exceeds the configured limit ${this.options.maxDeterministicReplans + 1}; cancel the exhausted goal or create a materially revised target branch`,
        path: ["physicalAttemptNo"],
      });
    }

    const kind = patch.op === "create" ? patch.kind : existingGoals.get(patch.taskGoalId)?.kind;
    if (kind === "milestone") {
      return this.#validateMilestonePatch(patch, existingGoals, context);
    }

    // Resolve executorId from patch
    let executorId: string;
    if (patch.op === "create") {
      executorId = patch.executorId;
    } else if (patch.op === "update" && patch.changes.executorId) {
      executorId = patch.changes.executorId;
    } else if (patch.op === "update") {
      // Update without changing executor — check existing goal's executor
      const existing = existingGoals.get(patch.taskGoalId);
      if (!existing) {
        return { ok: false, errors: [{ code: "task_goal_not_found", message: `TaskGoal ${patch.taskGoalId} not found`, path: ["taskGoalId"] }] };
      }
      executorId = existing.executorId;
    } else {
      // cancel op — no executor check needed
      return { ok: true, errors: [] };
    }

    // Check executor exists
    const entry = this.catalog.get(executorId);
    if (!entry) {
      errors.push({
        code: "executor_not_found",
        message: `Executor "${executorId}" not found in catalog`,
        path: ["executorId"],
      });
      return { ok: false, errors };
    }

    // Check executor is available
    if (entry.availability !== "available") {
      errors.push({
        code: "executor_unavailable",
        message: `Executor "${executorId}" is ${entry.availability}`,
        path: ["executorId"],
      });
      return { ok: false, errors };
    }

    // Check param schema if provided
    const params: Record<string, unknown> = {};
    if (patch.op === "create") {
      Object.assign(params, patch.executorParams);
    } else if (patch.op === "update" && patch.changes.executorParams) {
      Object.assign(params, patch.changes.executorParams);
    }

    if (Object.keys(params).length > 0) {
      const paramResult = this.catalog.validateExecutorParams(
        entry,
        canonicalExecutorParams(entry, params),
      );
      for (const err of paramResult.errors) {
        errors.push(err);
      }
    }

    for (const err of this.#flightWaypointErrors(entry, params, patch)) {
      errors.push(err);
    }

    for (const err of this.#executorBindingErrors(entry, patch, existingGoals)) {
      errors.push(err);
    }

    for (const err of this.#unknownEntityReferenceErrors(patch)) {
      errors.push(err);
    }

    for (const err of this.#worldBindingErrors(
      entry,
      patch,
      existingGoals,
      context,
    )) {
      errors.push(err);
    }

    if (patch.op === "create" && patch.coordinationGroupId) {
      const targetRefs = targetRefsFromParams(patch.executorParams);
      const duplicate = Array.from(existingGoals.values()).find((goal) =>
        goal.kind === "action" &&
        goal.taskGoalId !== patch.taskGoalId &&
        goal.coordinationGroupId === patch.coordinationGroupId &&
        goal.taskGoalId !== patch.supersedesTaskGoalId &&
        goal.state !== "cancelled" &&
        targetRefsFromParams(goal.executorParams).some((targetRef) => targetRefs.includes(targetRef))
      );
      if (duplicate && targetRefs.length > 0) {
        errors.push({
          code: "coordination_target_already_assigned",
          message: `coordination group target is already assigned by ${duplicate.taskGoalId}`,
          path: ["executorParams", "targetId"],
        });
      }
    }

    const existing = existingGoals.get(patch.taskGoalId);
    const candidate = patch.op === "create"
      ? {
          kind: patch.kind,
          parentGlobalGoalId: patch.parentGlobalGoalId,
        }
      : existing;
    if (candidate) {
      const blocker = taskGoalStageGateBlocker(candidate, existingGoals, this.options.stageGates ?? []);
      if (blocker) {
        errors.push({
          code: "stage_gate_unsatisfied",
          message: blocker.reason,
          path: patch.op === "create" ? ["dependsOn"] : ["changes", "dependsOn"],
        });
      }
    }

    // Check dependencies exist
    if (patch.op === "create" && patch.dependsOn.length > 0) {
      for (const depId of patch.dependsOn) {
        if (!existingGoals.has(depId)) {
          errors.push({
            code: "dependency_not_found",
            message: `Dependency "${depId}" does not exist`,
            path: ["dependsOn"],
          });
        }
      }
    }

    // Check dependency cycles for update
    if (patch.op === "update" && patch.changes.dependsOn) {
      for (const depId of patch.changes.dependsOn) {
        if (!existingGoals.has(depId)) {
          errors.push({
            code: "dependency_not_found",
            message: `Dependency "${depId}" does not exist`,
            path: ["changes", "dependsOn"],
          });
        }
      }
    }

    return { ok: errors.length === 0, errors };
  }

  #validateMilestonePatch(
    patch: TaskGoalPatch,
    existingGoals: Map<string, TaskGoal>,
    context: TaskGoalValidationContext,
  ): TaskGoalValidationResult {
    const existing = existingGoals.get(patch.taskGoalId);
    if (patch.op === "cancel") {
      if (
        existing?.contribution === "suppression_window" &&
        this.#recordValue(existing.successCriteria.stageGate)
      ) {
        return {
          ok: false,
          errors: [{
            code: "milestone_stage_gate_cancel_forbidden",
            message: "an active suppression stage gate must wait for evidence or be rebound; it cannot be cancelled by a planning patch",
            path: ["taskGoalId"],
          }],
        };
      }
      return { ok: true, errors: [] };
    }
    const errors: TaskGoalValidationResult["errors"] = [];
    const root = patch.op === "create" ? [] : ["changes"];
    const executorId = patch.op === "create"
      ? patch.executorId
      : patch.changes.executorId ?? existing?.executorId ?? "";
    if (executorId) {
      errors.push({
        code: "milestone_has_executor",
        message: "milestones cannot dispatch",
        path: [...root, "executorId"],
      });
    }

    const contribution = patch.op === "create" ? patch.contribution : existing?.contribution;
    const decompositionStatus = patch.op === "create"
      ? patch.decompositionStatus
      : patch.changes.decompositionStatus ?? existing?.decompositionStatus;
    const successCriteria = patch.op === "create"
      ? patch.successCriteria
      : patch.changes.successCriteria ?? existing?.successCriteria ?? {};
    const completionPolicy = patch.op === "create"
      ? patch.completionPolicy
      : existing?.completionPolicy;
    const stageGate = this.#recordValue(successCriteria.stageGate);
    const configuredContributions = new Set(
      (this.options.stageGates ?? [])
        .filter((gate) => gate.blockActionGoals)
        .map((gate) => gate.prerequisiteContribution),
    );
    const requiresStageGate = Boolean(contribution && configuredContributions.has(contribution));
    if (!stageGate && requiresStageGate) {
      errors.push({
        code: "milestone_stage_gate_required",
        message: `milestone contribution "${contribution}" requires a structured stageGate criterion`,
        path: [...root, "successCriteria", "stageGate"],
      });
    }
    if (!stageGate) {
      if (completionPolicy) {
        if (decompositionStatus !== "sealed") {
          errors.push({
            code: "aggregate_milestone_not_sealed",
            message: "aggregate milestones must use decompositionStatus=sealed after their initial child set is declared",
            path: [...root, "decompositionStatus"],
          });
        }
        return { ok: errors.length === 0, errors };
      }
      if ((this.options.stageGates ?? []).length > 0) {
        errors.push({
          code: "milestone_evidence_required",
          message: "milestones in a gated runtime require either a structured stageGate criterion or an aggregate completionPolicy",
          path: [...root, "successCriteria", "stageGate"],
        });
      }
      return { ok: errors.length === 0, errors };
    }

    if (!contribution) {
      errors.push({
        code: "milestone_contribution_required",
        message: "stage-gate milestones require contribution",
        path: patch.op === "create" ? ["contribution"] : ["contribution"],
      });
    } else if (configuredContributions.size > 0 && !configuredContributions.has(contribution)) {
      errors.push({
        code: "milestone_contribution_unconfigured",
        message: `milestone contribution "${contribution}" is not a configured stage gate`,
        path: patch.op === "create" ? ["contribution"] : ["contribution"],
      });
    }
    if (decompositionStatus !== "sealed") {
      errors.push({
        code: "milestone_not_sealed",
        message: "stage-gate milestones must use decompositionStatus=sealed",
        path: [...root, "decompositionStatus"],
      });
    }
    if (stageGate.type !== "target_effect") {
      errors.push({
        code: "milestone_stage_gate_type_invalid",
        message: "stageGate type must be target_effect",
        path: [...root, "successCriteria", "stageGate", "type"],
      });
    }
    for (const field of ["targetId", "sourceAgentId"] as const) {
      if (!this.#stringValue(stageGate[field])) {
        errors.push({
          code: "milestone_stage_gate_binding_required",
          message: `stageGate requires ${field}`,
          path: [...root, "successCriteria", "stageGate", field],
        });
      }
    }
    if (contribution === "suppression_window") {
      const sourceAgentId = this.#stringValue(stageGate.sourceAgentId);
      const sourcePlatform = this.#recordArray(context.worldStateSummary?.platforms)
        .find((platform) => this.#entityIds(platform).includes(sourceAgentId ?? ""));
      if (sourcePlatform && !this.#isElectronicWarfarePlatform(sourcePlatform)) {
        errors.push({
          code: "milestone_suppression_source_role_mismatch",
          message: `suppression_window source "${sourceAgentId}" is not an electronic-warfare platform`,
          path: [...root, "successCriteria", "stageGate", "sourceAgentId"],
        });
      }
      const targetBindingIssue = suppressionStageGateBindingIssue(
        stageGate,
        context.worldStateSummary,
      );
      if (targetBindingIssue) {
        errors.push({
          code: `milestone_${targetBindingIssue.code}`,
          message: targetBindingIssue.reason,
          path: [...root, "successCriteria", "stageGate", targetBindingIssue.code === "suppression_declared_role_invalid" ? "targetRole" : "targetId"],
        });
      }
    }
    const eventTypes = this.#stringArray(stageGate.eventTypes);
    const acceptedEffects = this.#stringArray(stageGate.acceptedEffects);
    if (contribution === "suppression_window") {
      if (eventTypes.length > 0 || stageGate.maxDistanceMeters !== undefined) {
        errors.push({
          code: "milestone_suppression_inference_forbidden",
          message: "suppression_window must not use eventTypes or maxDistanceMeters; it requires engine-confirmed radar scan state",
          path: [...root, "successCriteria", "stageGate"],
        });
      }
      if (!acceptedEffects.some((effect) => effect.trim().toLowerCase().replace(/[\s-]+/g, "_") === "scan_inactive")) {
        errors.push({
          code: "milestone_suppression_effect_required",
          message: "suppression_window requires acceptedEffects to include scan_inactive",
          path: [...root, "successCriteria", "stageGate", "acceptedEffects"],
        });
      }
    }
    if (eventTypes.length === 0 && acceptedEffects.length === 0) {
      errors.push({
        code: "milestone_stage_gate_evidence_required",
        message: "stageGate requires eventTypes or acceptedEffects",
        path: [...root, "successCriteria", "stageGate"],
      });
    }
    if (stageGate.maxDistanceMeters !== undefined) {
      const distance = Number(stageGate.maxDistanceMeters);
      if (!Number.isFinite(distance) || distance <= 0) {
        errors.push({
          code: "milestone_stage_gate_distance_invalid",
          message: "stageGate maxDistanceMeters must be a positive number",
          path: [...root, "successCriteria", "stageGate", "maxDistanceMeters"],
        });
      }
    }
    return { ok: errors.length === 0, errors };
  }

  #flightWaypointErrors(
    entry: ExecutorCatalogEntry,
    params: Record<string, unknown>,
    patch: TaskGoalPatch,
  ): Array<{ code: string; message: string; path: string[] }> {
    if (!isFlyWaypointsExecutor(entry)) return [];
    const root = patch.op === "create"
      ? ["executorParams", "params"]
      : ["changes", "executorParams", "params"];
    const route = params.params ?? params.waypoints ?? params.route;
    if (!Array.isArray(route) || route.length === 0) {
      return [{
        code: "flight_waypoints_required",
        message: "flyWaypoints requires at least one waypoint",
        path: root,
      }];
    }
    const parsed = flightWaypointsFromParams(params);
    if (!parsed) {
      return [{
        code: "flight_waypoint_invalid",
        message: "Every waypoint must contain finite lon, lat, hgt and positive speed values",
        path: root,
      }];
    }
    const errors: Array<{ code: string; message: string; path: string[] }> = [];
    parsed.forEach((waypoint, index) => {
      if (!isUsableGeographicCoordinate(waypoint.lon, waypoint.lat)) {
        errors.push({
          code: "flight_waypoint_coordinate_invalid",
          message: `Waypoint ${index} has an invalid or Null-Island coordinate`,
          path: [...root, String(index)],
        });
      }
      if (waypoint.hgt < 0 || waypoint.hgt > 100_000) {
        errors.push({
          code: "flight_waypoint_altitude_invalid",
          message: `Waypoint ${index} altitude must be between 0 and 100000 meters`,
          path: [...root, String(index), "hgt"],
        });
      }
      if (waypoint.speed <= 0 || waypoint.speed > 2_000) {
        errors.push({
          code: "flight_waypoint_speed_invalid",
          message: `Waypoint ${index} speed must be between 0 and 2000 m/s`,
          path: [...root, String(index), "speed"],
        });
      }
    });
    return errors;
  }

  #worldBindingErrors(
    entry: ExecutorCatalogEntry,
    patch: TaskGoalPatch,
    existingGoals: Map<string, TaskGoal>,
    context: TaskGoalValidationContext,
  ): Array<{ code: string; message: string; path: string[] }> {
    const summary = context.worldStateSummary;
    if (!summary) return [];
    const errors: Array<{ code: string; message: string; path: string[] }> = [];
    errors.push(...this.#observedTargetBindingErrors(entry, patch, existingGoals, summary));
    const semantics = this.#recordArray(summary.entitySemantics);
    if (semantics.length === 0) return errors;

    const selectorId = this.#stringValue(entry.instanceSelector.instanceId);
    const actor = selectorId
      ? semantics.find((entity) => this.#entityIds(entity).includes(selectorId))
      : undefined;
    const existing = patch.op === "create" ? undefined : existingGoals.get(patch.taskGoalId);
    const group = patch.op === "create" ? patch.group : existing?.group;
    const expectedSide = this.#sideFromText(group ?? context.agentGroup);
    const actorSide = actor ? this.#entitySide(actor, semantics) : undefined;

    if (selectorId && entry.resourceBindingPolicy === "executor_instance" && !actor) {
      errors.push({
        code: "executor_entity_not_found",
        message: `Executor instance "${selectorId}" is absent from the current world entity map`,
        path: patch.op === "create" ? ["executorId"] : ["changes", "executorId"],
      });
    } else if (expectedSide && actorSide && expectedSide !== actorSide) {
      errors.push({
        code: "executor_side_mismatch",
        message: `Task group "${group ?? context.agentGroup}" cannot command ${actorSide}-side instance "${selectorId}"`,
        path: patch.op === "create" ? ["executorId"] : ["changes", "executorId"],
      });
    }

    const objective = patch.op === "create"
      ? patch.objective
      : patch.op === "update"
        ? patch.changes.objective ?? existing?.objective ?? ""
        : existing?.objective ?? "";
    const expectedActorRole = this.#actorRoleFromObjective(objective);
    if (actor && expectedActorRole && !this.#entityMatchesActorRole(actor, expectedActorRole)) {
      errors.push({
        code: "executor_role_mismatch",
        message: `Task objective requires ${expectedActorRole.label}, but executor instance "${selectorId}" is bound to a different platform role`,
        path: patch.op === "create" ? ["executorId"] : ["changes", "executorId"],
      });
    }
    if (!this.#isInterceptObjective(objective)) return errors;

    const preconditions = patch.op === "create"
      ? patch.preconditions
      : patch.op === "update"
        ? { ...(existing?.preconditions ?? {}), ...(patch.changes.preconditions ?? {}) }
        : existing?.preconditions ?? {};
    const trackId = this.#firstString(preconditions.confirmedTrackId, preconditions.trackId);
    const sourceAgentId = this.#firstString(
      preconditions.sourceAgentId,
      preconditions.sensorId,
      preconditions.detectedBy,
    );
    const targetId = this.#firstString(preconditions.targetId, preconditions.canonicalTargetId);
    const evidencePath = patch.op === "create" ? ["preconditions"] : ["changes", "preconditions"];
    if (!trackId || !sourceAgentId || !targetId) {
      errors.push({
        code: "intercept_track_evidence_required",
        message: "Intercept goals require confirmedTrackId, sourceAgentId and targetId preconditions",
        path: evidencePath,
      });
      return errors;
    }
    const track = this.#recordArray(summary.tracks).find((candidate) =>
      this.#firstString(candidate.trackId, candidate.id) === trackId &&
      this.#firstString(candidate.sourceAgentId, candidate.detectedBy, candidate.sensorId) === sourceAgentId &&
      this.#firstString(candidate.targetId, candidate.canonicalTargetId, candidate.entityId) === targetId
    );
    if (!track || track.confirmed !== true || String(track.status ?? "").toLowerCase() !== "confirmed") {
      errors.push({
        code: "intercept_track_evidence_mismatch",
        message: `Confirmed track "${trackId}" does not match source "${sourceAgentId}" and target "${targetId}"`,
        path: evidencePath,
      });
    }
    return errors;
  }

  #observedTargetBindingErrors(
    entry: ExecutorCatalogEntry,
    patch: TaskGoalPatch,
    existingGoals: Map<string, TaskGoal>,
    summary: Record<string, unknown>,
  ): Array<{ code: string; message: string; path: string[] }> {
    const tracks = this.#recordArray(summary.tracks);
    // Existing workspaces that do not yet carry discovered identity remain compatible.
    if (!tracks.some((track) => Object.hasOwn(track, "identityStatus"))) return [];

    const existing = patch.op === "create" ? undefined : existingGoals.get(patch.taskGoalId);
    const params = this.#effectiveExecutorParams(patch, existingGoals);
    const nestedParams = params.params && typeof params.params === "object" && !Array.isArray(params.params)
      ? params.params as Record<string, unknown>
      : {};
    const preconditions = patch.op === "create"
      ? patch.preconditions
      : patch.op === "update"
        ? { ...(existing?.preconditions ?? {}), ...(patch.changes.preconditions ?? {}) }
        : existing?.preconditions ?? {};
    const targetId = this.#firstString(
      targetRefsFromParams({ ...params, ...nestedParams })[0],
      params.canonicalTargetId,
      nestedParams.canonicalTargetId,
      preconditions.targetId,
      preconditions.canonicalTargetId,
      preconditions.fireSourceId,
    );
    if (!targetId || targetId === "0") return [];

    const path = patch.op === "create" ? ["executorParams", "targetId"] : ["changes", "executorParams", "targetId"];
    const track = tracks.find((candidate) =>
      candidate.confirmed === true &&
      ["confirmed", "stable"].includes(
        String(candidate.discoveryStatus ?? candidate.status ?? "").toLowerCase(),
      ) &&
      this.#uniqueStrings([
        candidate.targetId,
        candidate.canonicalTargetId,
        candidate.semanticId,
        candidate.entityId,
      ]).some((candidateId) => this.#idsMatch(candidateId, targetId))
    );
    if (!track) {
      return [{
        code: "target_track_evidence_required",
        message: `Target "${targetId}" is not present in this faction's confirmed discovery tracks`,
        path,
      }];
    }
    if (track.identityStatus !== "resolved") {
      return [{
        code: "target_identity_unresolved",
        message: `Target "${targetId}" has no resolved observed-instance identity`,
        path,
      }];
    }
    if (track.affiliation !== "opposing") {
      return [{
        code: "target_affiliation_invalid",
        message: `Target "${targetId}" is not identified as opposing in this faction view`,
        path,
      }];
    }

    const objective = patch.op === "create"
      ? patch.objective
      : patch.op === "update"
        ? patch.changes.objective ?? existing?.objective ?? ""
        : existing?.objective ?? "";
    const successCriteria = patch.op === "create"
      ? patch.successCriteria
      : patch.op === "update"
        ? { ...(existing?.successCriteria ?? {}), ...(patch.changes.successCriteria ?? {}) }
        : existing?.successCriteria ?? {};
    const declaredTargetRole = this.#firstString(
      successCriteria.targetRole,
      preconditions.targetRole,
      params.targetRole,
      nestedParams.targetRole,
    );
    const required = declaredTargetRole
      ? { label: `target role "${declaredTargetRole}"`, roles: new Set([declaredTargetRole]) }
      : this.#targetRolesFromIntent([
          objective,
          entry.engineAction,
          params.action,
          params.actionKeyword,
          params.runtimeAction,
        ].filter((value): value is string => typeof value === "string").join(" "));
    if (required && !required.roles.has(String(track.targetRole ?? "unknown"))) {
      return [{
        code: "target_role_mismatch",
        message: `Task intent requires ${required.label}, but target "${targetId}" is classified as "${String(track.targetRole ?? "unknown")}"`,
        path,
      }];
    }
    return [];
  }

  #targetRolesFromIntent(
    value: string,
  ): { label: string; roles: Set<string> } | undefined {
    const normalized = value.trim().toLowerCase();
    const roles = new Set<string>();
    const labels: string[] = [];
    if (/(近程防空|点防御|short[\s_-]*range|airfield[\s_-]*point[\s_-]*defen[cs]e|\baaa\b|m167|vulcan)/i.test(normalized)) {
      roles.add("short_range_air_defense");
      labels.push("a short-range air-defense target");
    }
    if (/(远程防空|远程发射|long[\s_-]*range|patriot|m901|launcher)/i.test(normalized)) {
      roles.add("long_range_launcher");
      labels.push("a long-range air-defense launcher");
    }
    if (/(机场固定目标|机场目标|固定目标|airfield[\s_-]*(?:fixed[\s_-]*)?(?:target|objective)|static[\s_-]*target)/i.test(normalized)) {
      roles.add("airfield_fixed_target");
      labels.push("an airfield fixed target");
    }
    if (/(交战控制|engagement[\s_-]*control|patriot[\s_-]*ecs|\becs\b|c2[\s_-]*node)/i.test(normalized)) {
      roles.add("engagement_control");
      labels.push("an engagement-control target");
    }
    if (/(火控|反辐射|雷达压制|fire[\s_-]*control|anti[\s_-]*radiation|patriot[\s_-]*radar|an[\s_-]*mpq)/i.test(normalized)) {
      roles.add("fire_control_radar");
      labels.push("a fire-control radar target");
    }
    return roles.size > 0 ? { label: labels.join(" or "), roles } : undefined;
  }

  #executorBindingErrors(
    entry: ExecutorCatalogEntry,
    patch: TaskGoalPatch,
    existingGoals: Map<string, TaskGoal>,
  ): Array<{ code: string; message: string; path: string[] }> {
    const params = this.#effectiveExecutorParams(patch, existingGoals);
    const errors: Array<{ code: string; message: string; path: string[] }> = [];
    const expectedAction = this.#firstString(
      params.action,
      params.actionKeyword,
      params.runtimeAction,
      params.engineAction,
    );

    if (expectedAction && !this.#executorMatchesAction(entry, expectedAction)) {
      errors.push({
        code: "executor_action_mismatch",
        message: `Executor "${entry.executorId}" does not provide action "${expectedAction}"`,
        path: patch.op === "create" ? ["executorParams", "action"] : ["changes", "executorParams", "action"],
      });
    }

    const actorIds = this.#actorReferenceValues(params);
    if (actorIds.length === 0) {
      return errors;
    }

    const selectorId = this.#stringValue(entry.instanceSelector.instanceId);
    if (entry.resourceBindingPolicy !== "executor_instance" || !selectorId) {
      errors.push({
        code: "executor_not_runtime_bound",
        message: `Executor "${entry.executorId}" is not bound to a concrete runtime instance but executorParams identify actor "${actorIds[0]}"`,
        path: patch.op === "create" ? ["executorId"] : ["changes", "executorId"],
      });
      return errors;
    }

    if (!actorIds.some((actorId) => this.#idsMatch(actorId, selectorId))) {
      errors.push({
        code: "executor_actor_mismatch",
        message: `Executor "${entry.executorId}" is bound to "${selectorId}" but executorParams identify actor "${actorIds[0]}"`,
        path: patch.op === "create" ? ["executorId"] : ["changes", "executorId"],
      });
    }

    return errors;
  }

  #effectiveExecutorParams(
    patch: TaskGoalPatch,
    existingGoals: Map<string, TaskGoal>,
  ): Record<string, unknown> {
    if (patch.op === "create") {
      return patch.executorParams;
    }
    if (patch.op === "update") {
      const existing = existingGoals.get(patch.taskGoalId);
      return {
        ...(existing?.executorParams ?? {}),
        ...(patch.changes.executorParams ?? {}),
      };
    }
    return {};
  }

  #executorMatchesAction(
    entry: ExecutorCatalogEntry,
    action: string,
  ): boolean {
    const expected = this.#normalizeComparable(action);
    if (!expected) return false;
    if (this.#genericExecutorAllowsLogicalAction(entry, expected)) return true;
    return [
      entry.engineAction,
      entry.description,
      entry.executorId,
    ].some((value) => this.#normalizeComparable(value).includes(expected));
  }

  #genericExecutorAllowsLogicalAction(
    entry: ExecutorCatalogEntry,
    normalizedAction: string,
  ): boolean {
    if (entry.resourceBindingPolicy !== "none") return false;
    if (this.#normalizeComparable(entry.engineAction) !== "unknown") return false;
    return [
      "plansuppression",
      "resourceassignment",
      "resourcecoordination",
      "targetbinding",
    ].includes(normalizedAction);
  }

  #actorReferenceValues(params: Record<string, unknown>): string[] {
    return this.#uniqueStrings([
      params.agentId,
      params.agent_id,
      params.actorId,
      params.actor_id,
      params.observedBy,
      params.observed_by,
      params.aircraftId,
      params.aircraft_id,
      params.payloadId,
      params.payload_id,
      params.platformId,
      params.platform_id,
      params.instanceId,
      params.runtimeInstanceId,
    ]);
  }

  #uniqueStrings(values: unknown[]): string[] {
    const seen = new Set<string>();
    const result: string[] = [];
    for (const value of values) {
      const text = this.#stringValue(value);
      if (!text) continue;
      const key = this.#normalizeComparable(text);
      if (seen.has(key)) continue;
      seen.add(key);
      result.push(text);
    }
    return result;
  }

  #firstString(...values: unknown[]): string | undefined {
    return this.#uniqueStrings(values)[0];
  }

  #stringValue(value: unknown): string | undefined {
    if (typeof value === "string" && value.trim().length > 0) return value.trim();
    if (typeof value === "number" && Number.isFinite(value)) return String(value);
    return undefined;
  }

  #stringArray(value: unknown): string[] {
    return Array.isArray(value)
      ? value.map((entry) => this.#stringValue(entry)).filter((entry): entry is string => Boolean(entry))
      : [];
  }

  #recordValue(value: unknown): Record<string, unknown> | undefined {
    return value && typeof value === "object" && !Array.isArray(value)
      ? value as Record<string, unknown>
      : undefined;
  }

  #isElectronicWarfarePlatform(platform: Record<string, unknown>): boolean {
    const signature = [
      platform.type,
      platform.agentType,
      platform.entityType,
      platform.label,
      platform.displayName,
      platform.name,
      ...(Array.isArray(platform.semanticTags) ? platform.semanticTags : []),
    ].map((value) => String(value ?? "").toLowerCase()).join(" ");
    return /electronic.?warfare|(?:^|[^a-z])ew(?:[^a-z]|$)|ew.?uav|red.?ew|电子战|干扰|(?:^|[^a-z])awg(?:[^a-z]|$)/i.test(signature);
  }

  #idsMatch(left: string, right: string): boolean {
    return left === right || this.#normalizeComparable(left) === this.#normalizeComparable(right);
  }

  #normalizeComparable(value: unknown): string {
    return typeof value === "string"
      ? value.trim().toLowerCase().replace(/[^a-z0-9]+/g, "")
      : "";
  }

  #unknownEntityReferenceErrors(
    patch: TaskGoalPatch,
  ): Array<{ code: string; message: string; path: string[] }> {
    const roots: Array<{ path: string[]; value: Record<string, unknown> }> = [];
    if (patch.op === "create") {
      roots.push(
        { path: ["executorParams"], value: patch.executorParams },
        { path: ["preconditions"], value: patch.preconditions },
        { path: ["successCriteria"], value: patch.successCriteria },
      );
    } else if (patch.op === "update") {
      if (patch.changes.executorParams) {
        roots.push({ path: ["changes", "executorParams"], value: patch.changes.executorParams });
      }
      if (patch.changes.preconditions) {
        roots.push({ path: ["changes", "preconditions"], value: patch.changes.preconditions });
      }
      if (patch.changes.successCriteria) {
        roots.push({ path: ["changes", "successCriteria"], value: patch.changes.successCriteria });
      }
    }

    const errors: Array<{ code: string; message: string; path: string[] }> = [];
    for (const root of roots) {
      this.#visitRecord(root.value, root.path, errors);
    }
    return errors;
  }

  #visitRecord(
    value: Record<string, unknown>,
    path: string[],
    errors: Array<{ code: string; message: string; path: string[] }>,
  ): void {
    for (const [key, entry] of Object.entries(value)) {
      const entryPath = [...path, key];
      if (this.#isEntityReferenceKey(key) && this.#isUnknownEntityReference(entry)) {
        errors.push({
          code: "unknown_entity_reference",
          message: `Entity reference "${key}" cannot be "${String(entry)}"`,
          path: entryPath,
        });
        continue;
      }
      if (entry && typeof entry === "object" && !Array.isArray(entry)) {
        this.#visitRecord(entry as Record<string, unknown>, entryPath, errors);
      }
    }
  }

  #isEntityReferenceKey(key: string): boolean {
    const normalized = key.toLowerCase().replace(/[^a-z0-9]+/g, "");
    return normalized.endsWith("id") &&
      (
        normalized.includes("target") ||
        normalized.includes("entity") ||
        normalized.includes("firesource") ||
        normalized.includes("aircraft") ||
        normalized.includes("payload")
      );
  }

  #isUnknownEntityReference(value: unknown): boolean {
    if (typeof value !== "string") return false;
    const normalized = value.trim().toLowerCase().replace(/[^a-z0-9]+/g, "_");
    return normalized === "unknown" ||
      normalized === "unknown_id" ||
      normalized === "unknown_target" ||
      normalized === "unknown_fire_source" ||
      normalized === "unknown_firesource";
  }

  #recordArray(value: unknown): Array<Record<string, unknown>> {
    return Array.isArray(value)
      ? value.filter((entry): entry is Record<string, unknown> =>
          Boolean(entry) && typeof entry === "object" && !Array.isArray(entry),
        )
      : [];
  }

  #entityIds(entity: Record<string, unknown>): string[] {
    return this.#uniqueStrings([
      entity.id,
      entity.agentId,
      entity.entityId,
      entity.semanticId,
      entity.entitySignature,
      entity.agentInstanceId,
      entity.agentInstId,
    ]);
  }

  #entitySide(
    entity: Record<string, unknown>,
    allEntities: Array<Record<string, unknown>>,
  ): string | undefined {
    const explicit = this.#sideFromText(entity.side) ?? this.#sideFromText([
      entity.semanticId,
      entity.entitySignature,
      entity.agentInstanceId,
      entity.agentInstId,
      entity.label,
      entity.displayName,
      entity.agentName,
      entity.agentNameI18n,
      entity.agentKeyword,
    ].join(" "));
    if (explicit) return explicit;
    const iffcode = this.#stringValue(entity.iffcode);
    if (!iffcode) return undefined;
    for (const candidate of allEntities) {
      if (this.#stringValue(candidate.iffcode) !== iffcode) continue;
      const side = this.#sideFromText([
        candidate.side,
        candidate.semanticId,
        candidate.entitySignature,
        candidate.agentInstanceId,
        candidate.agentInstId,
        candidate.label,
        candidate.displayName,
        candidate.agentName,
        candidate.agentNameI18n,
        candidate.agentKeyword,
      ].join(" "));
      if (side) return side;
    }
    return undefined;
  }

  #sideFromText(value: unknown): string | undefined {
    if (typeof value !== "string") return undefined;
    const normalized = value.trim().toLowerCase();
    if (/(^|[^a-z])(blue|蓝方|蓝军)([^a-z]|$)/.test(normalized)) return "blue";
    if (/(^|[^a-z])(red|红方|红军)([^a-z]|$)/.test(normalized)) return "red";
    return undefined;
  }

  #isInterceptObjective(objective: string): boolean {
    const normalized = objective.toLowerCase();
    return normalized.includes("intercept") || normalized.includes("截击") || normalized.includes("拦截");
  }

  #actorRoleFromObjective(
    objective: string,
  ): { label: string; patterns: RegExp[] } | undefined {
    const actorPrefix = objective.trim().toLowerCase();
    const sidePrefix = "(?:(?:blue|red|蓝方|红方|蓝军|红军)[\\s_-]*)?";
    const roles: Array<{
      label: string;
      objective: RegExp;
      patterns: RegExp[];
    }> = [
      {
        label: "an AWACS/预警机 actor",
        objective: new RegExp(`^${sidePrefix}(?:awacs|预警机)`, "i"),
        patterns: [/awacs/i, /预警机/],
      },
      {
        label: "an electronic-warfare/电子战机 actor",
        objective: new RegExp(`^${sidePrefix}(?:electronic[\\s_-]*warfare[\\s_-]*aircraft|ew[\\s_-]*aircraft|电子战机)`, "i"),
        patterns: [/electronic[\s_-]*warfare/i, /(?:^|[\s_-])ew(?:[\s_-]|$)/i, /电子战机/],
      },
      {
        label: "an interceptor/截击机 actor",
        objective: new RegExp(`^${sidePrefix}(?:interceptor|截击机)`, "i"),
        patterns: [/interceptor/i, /截击机/],
      },
      {
        label: "a strike/攻击机 actor",
        objective: new RegExp(`^${sidePrefix}(?:strike[\\s_-]*aircraft|攻击机)`, "i"),
        patterns: [/strike/i, /攻击机/],
      },
      {
        label: "a reconnaissance UAV/侦察无人机 actor",
        objective: new RegExp(`^${sidePrefix}(?:recon(?:naissance)?[\\s_-]*(?:uav|ucav)|侦察无人机)`, "i"),
        patterns: [/recon/i, /u[ac]v/i, /侦察无人机/],
      },
    ];
    const match = roles.find((role) => role.objective.test(actorPrefix));
    return match ? { label: match.label, patterns: match.patterns } : undefined;
  }

  #entityMatchesActorRole(
    entity: Record<string, unknown>,
    role: { patterns: RegExp[] },
  ): boolean {
    const identity = [
      entity.semanticId,
      entity.entitySignature,
      entity.agentInstanceId,
      entity.agentInstId,
      entity.label,
      entity.displayName,
      entity.agentName,
      entity.agentNameI18n,
      entity.agentKeyword,
      entity.type,
    ].filter((value): value is string => typeof value === "string").join(" ");
    return role.patterns.some((pattern) => pattern.test(identity));
  }
}
