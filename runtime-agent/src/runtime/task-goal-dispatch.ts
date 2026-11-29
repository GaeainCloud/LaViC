import type { ControlPlaneCommand, RuntimeSnapshot } from "../schemas/runtime.js";
import type { AgentCommand } from "../control-plane/agent-command.js";
import type { ExecutorCatalogEntry } from "./executor-catalog.js";
import type { TaskGoal } from "./task-goal-types.js";
import {
  stableCommandId,
  stableSemanticKey,
  type DispatchPlan,
  type PlatformOutcome,
} from "./command-ledger.js";
import {
  isEngineResolvedTargetReference,
  omitIncompleteTargetResolvedLocation,
} from "./lavic-location-params.js";

export type ExecutorContractReadiness =
  | { ready: true }
  | {
      ready: false;
      code: "executor_contract_unavailable";
      reason: string;
    };

/**
 * Engine-backed executors must carry the contract that describes their actual
 * dispatch and approval policy. A missing contract is a recoverable catalog
 * condition, not evidence that a human approval is required.
 */
export function executorContractReadiness(
  entry: ExecutorCatalogEntry,
): ExecutorContractReadiness {
  if (entry.contract || entry.catalogSource === "runtime_internal") {
    return { ready: true };
  }
  const contractRequired =
    entry.catalogSource === "agent_api" ||
    entry.catalogSource === "runtime_fallback" ||
    entry.riskLevel === "high" ||
    Boolean(entry.commandExecutorId || entry.contractId || entry.contractRef);
  if (!contractRequired) return { ready: true };
  return {
    ready: false,
    code: "executor_contract_unavailable",
    reason: `执行器契约不可用，等待目录刷新：${entry.executorId}`,
  };
}

export function compileTaskGoalDispatchPlan(input: {
  catalogEntry: ExecutorCatalogEntry;
  taskGoal: TaskGoal;
  snapshot?: RuntimeSnapshot;
  approvalPolicy?: "risk_fallback" | "explicit_contract_only";
}): DispatchPlan {
  const rawParams = objectRecord(input.taskGoal.executorParams);
  const params = canonicalExecutorParams(input.catalogEntry, rawParams);
  const targetRefs = targetRefsFromParams(rawParams);
  const resourceSelectors = resourceSelectorsForTaskGoal(input.catalogEntry, rawParams);
  const semanticKey = stableSemanticKey([
    "task-goal-dispatch",
    input.taskGoal.taskGoalId,
    input.taskGoal.executorId,
    input.catalogEntry.engineAction,
    targetRefs,
    params,
  ]);
  const effectiveTaskGoal = taskGoalWithEffectiveSuccessCriteria(
    input.catalogEntry,
    input.taskGoal,
  );
  const successCriteria = effectiveTaskGoal.successCriteria;

  return {
    dispatchPlanId: stableCommandId("dp", semanticKey),
    taskGoalId: input.taskGoal.taskGoalId,
    executorId: input.taskGoal.executorId,
    commandExecutorId: input.catalogEntry.commandExecutorId ?? input.taskGoal.executorId,
    contractId: input.catalogEntry.contractId ?? input.catalogEntry.contractRef,
    contractDigest: input.catalogEntry.contractDigest ?? input.catalogEntry.contract?.contractDigest,
    invocationKind: input.catalogEntry.invocationKind,
    actionKeyword: input.catalogEntry.engineAction,
    targetRefs,
    resourceSelectors,
    params,
    riskLevel: input.catalogEntry.riskLevel,
    // Legacy/V1 selects explicit_contract_only after checking contract
    // readiness. The default retains the existing policy for other runtimes.
    approvalRequired: input.catalogEntry.contract?.requiresApproval ??
      (input.approvalPolicy === "explicit_contract_only"
        ? false
        : input.catalogEntry.riskLevel === "high"),
    retryPolicy: input.catalogEntry.contract?.invocation.retryPolicy,
    completionEvidenceRequired: Object.keys(successCriteria).length > 0,
    semanticKey,
    snapshotRef: input.snapshot?.snapshotRef,
  };
}

export function resourceLockIdsForDispatchPlan(plan: DispatchPlan): string[] {
  return Array.from(new Set([
    ...plan.resourceSelectors,
    ...plan.targetRefs.map((targetRef) => `target:${targetRef}`),
  ]));
}

export type FlightWaypoint = {
  lon: number;
  lat: number;
  hgt: number;
  speed: number;
};

export function isFlyWaypointsExecutor(entry: ExecutorCatalogEntry): boolean {
  return comparableAction(entry.engineAction) === "flywaypoints" ||
    comparableAction(entry.commandExecutorId ?? entry.executorId).endsWith("flywaypoints");
}

export function flightWaypointsFromParams(
  params: Record<string, unknown>,
): FlightWaypoint[] | undefined {
  const candidates = [params.params, params.waypoints, params.route];
  const raw = candidates.find(Array.isArray);
  if (!Array.isArray(raw) || raw.length === 0) return undefined;
  const waypoints: FlightWaypoint[] = [];
  for (const value of raw) {
    if (!isObjectRecord(value)) return undefined;
    const lon = numberValue(value.lon ?? value.longitude);
    const lat = numberValue(value.lat ?? value.latitude);
    const hgt = numberValue(value.hgt ?? value.alt ?? value.altitude ?? value.height);
    const speed = numberValue(value.speed ?? value.speedMps ?? value.speed_mps);
    if (lon === undefined || lat === undefined || hgt === undefined || speed === undefined) {
      return undefined;
    }
    waypoints.push({ lon, lat, hgt, speed });
  }
  return waypoints;
}

export function taskGoalWithEffectiveSuccessCriteria(
  entry: ExecutorCatalogEntry,
  taskGoal: TaskGoal,
): TaskGoal {
  const baseCriteria = Object.keys(taskGoal.successCriteria).length > 0
    ? taskGoal.successCriteria
    : entry.contract?.successCriteria ?? {};
  if (!isFlyWaypointsExecutor(entry)) {
    return baseCriteria === taskGoal.successCriteria
      ? taskGoal
      : { ...taskGoal, successCriteria: baseCriteria };
  }

  const waypoints = flightWaypointsFromParams(objectRecord(taskGoal.executorParams));
  const finalWaypoint = waypoints?.at(-1);
  const effectResourceId = stringValue(entry.instanceSelector.instanceId) ??
    stringValue(taskGoal.executorParams.agentId) ??
    stringValue(taskGoal.executorParams.agent_id);
  if (!finalWaypoint || !effectResourceId) {
    return { ...taskGoal, successCriteria: baseCriteria };
  }
  const requiredPlatformEffects = Array.from(new Set([
    ...stringArray(baseCriteria.requiredPlatformEffects),
    "arrived",
  ]));
  return {
    ...taskGoal,
    successCriteria: {
      ...baseCriteria,
      requiredPlatformEffects,
      effectResourceId,
      arrivalLocation: {
        lon: finalWaypoint.lon,
        lat: finalWaypoint.lat,
        hgt: finalWaypoint.hgt,
      },
      horizontalToleranceMeters: numberValue(baseCriteria.horizontalToleranceMeters) ?? 1_000,
      altitudeToleranceMeters: numberValue(baseCriteria.altitudeToleranceMeters) ?? 500,
    },
  };
}

export function agentCommandFromDispatchPlan(plan: DispatchPlan): AgentCommand {
  const agentId = agentIdFromDispatchPlan(plan);
  return {
    commandId: stableCommandId("tgcmd", plan.semanticKey),
    taskGoalId: plan.taskGoalId,
    executorId: plan.commandExecutorId ?? plan.executorId,
    contractId: plan.contractId,
    contractDigest: plan.contractDigest,
    agentId,
    params: plan.params,
    dryRun: false,
  };
}

export function canonicalExecutorParams(
  entry: ExecutorCatalogEntry,
  params: Record<string, unknown>,
): Record<string, unknown> {
  const commandExecutorId = entry.commandExecutorId ?? entry.executorId;
  if (
    isPointFlightAction(entry.engineAction, commandExecutorId, params) &&
    usesPointFlightScalarParams(entry, commandExecutorId)
  ) {
    const location = locationFromParams(params);
    if (location) {
      return {
        point_lon: location.lon,
        point_lat: location.lat,
        point_hgt: location.hgt,
      };
    }
  }

  const nested = isObjectRecord(params.params)
    ? objectRecord(params.params)
    : undefined;
  const flattened = nested
    ? { ...nested, ...withoutKey(params, "params") }
    : { ...params };
  const targetResolved = omitIncompleteTargetResolvedLocation(entry, flattened);
  const schema = entry.paramSchema;
  const properties = objectRecord(schema.properties);
  if (schema.additionalProperties !== false || Object.keys(properties).length === 0) {
    return targetResolved;
  }
  return Object.fromEntries(
    Object.entries(targetResolved).filter(([key]) =>
      key in properties || isEngineResolvedTargetReference({ entry, field: key })
    ),
  );
}

function usesPointFlightScalarParams(
  entry: ExecutorCatalogEntry,
  commandExecutorId: string,
): boolean {
  if (comparableAction(commandExecutorId) === "execuavctbrpointflight") {
    return true;
  }
  const properties = objectRecord(entry.paramSchema.properties);
  return ["point_lon", "point_lat", "point_hgt"].every((key) => key in properties);
}

export function commandFromDispatchPlan(plan: DispatchPlan): ControlPlaneCommand {
  const actorId = plan.resourceSelectors[0] ?? stringValue(plan.params.agentId) ?? "runtime-agent";
  const commandId = stableCommandId("tgcmd", plan.semanticKey);
  return {
    commandId,
    actor: {
      actorId,
      actorType: "agent",
      roles: ["task_goal_executor"],
      scopes: ["world.write"],
      sourceAdapter: "runtime-agent",
    },
    name: "world.entity.command.action",
    version: "v1",
    execution: {
      dryRun: false,
      idempotencyKey: commandId,
      priority: plan.riskLevel === "high" ? "high" : "normal",
    },
    payload: {
      action: plan.actionKeyword,
      agent_id: actorId,
      entity_ids: plan.targetRefs.length > 0 ? plan.targetRefs : undefined,
      params: plan.params,
    },
  };
}

export function platformOutcomeFromAgentCommandState(input: {
  commandId: string;
  plan: DispatchPlan;
  state: unknown;
  tickId: number;
}): PlatformOutcome | undefined {
  const state = String(input.state ?? "").toLowerCase();
  if (["succeeded", "success", "completed", "complete"].includes(state)) {
    if (input.plan.completionEvidenceRequired) {
      return undefined;
    }
    return {
      outcomeId: `outcome_${input.commandId}_${input.tickId}`,
      taskGoalId: input.plan.taskGoalId,
      commandId: input.commandId,
      result: "succeeded",
      reason: `command state ${state} returned by AgentCommand status`,
      evidenceRefs: [input.commandId],
      nextAction: "release_resources",
      evaluatedAtTick: input.tickId,
    };
  }

  if (state === "timeout") {
    const manualRequired = input.plan.invocationKind === "one_shot" ||
      input.plan.retryPolicy?.agentMayRetry === false;
    return {
      outcomeId: `outcome_${input.commandId}_${input.tickId}`,
      taskGoalId: input.plan.taskGoalId,
      commandId: input.commandId,
      result: manualRequired ? "manual_required" : "replan_required",
      reason: manualRequired
        ? `${input.plan.invocationKind ?? "command"} timed out; automatic retry is not allowed by the contract retry policy`
        : "command timed out; replanning is required",
      evidenceRefs: [input.commandId],
      nextAction: manualRequired ? "manual_review" : "replan",
      evaluatedAtTick: input.tickId,
    };
  }

  if (["failed", "failure", "error"].includes(state)) {
    return {
      outcomeId: `outcome_${input.commandId}_${input.tickId}`,
      taskGoalId: input.plan.taskGoalId,
      commandId: input.commandId,
      result: "failed",
      reason: `command state ${state} returned by AgentCommand status`,
      evidenceRefs: [input.commandId],
      nextAction: "release_resources",
      evaluatedAtTick: input.tickId,
    };
  }

  if (state === "rejected") {
    return {
      outcomeId: `outcome_${input.commandId}_${input.tickId}`,
      taskGoalId: input.plan.taskGoalId,
      commandId: input.commandId,
      result: "replan_required",
      reason: "command was rejected by AgentCommand status",
      attemptResult: "cancelled",
      evidenceRefs: [input.commandId],
      nextAction: "replan",
      evaluatedAtTick: input.tickId,
    };
  }

  return undefined;
}

export function resourceSelectorsForTaskGoal(
  entry: ExecutorCatalogEntry,
  params: Record<string, unknown>,
): string[] {
  const explicit = stringArray(params.resourceIds ?? params.resourceId);
  if (entry.resourceBindingPolicy === "explicit_resource") {
    return explicit;
  }
  if (entry.resourceBindingPolicy === "none") {
    return [];
  }
  const selector = objectRecord(entry.instanceSelector);
  const instanceId =
    stringValue(selector.instanceId) ??
    stringValue(params.agentId) ??
    stringValue(params.agent_id) ??
    explicit[0];
  return instanceId ? [instanceId] : [];
}

export function targetRefsFromParams(params: Record<string, unknown>): string[] {
  return Array.from(new Set([
    ...stringArray(params.targetRefs),
    ...stringArray(params.targetIds),
    stringValue(params.targetId),
    stringValue(params.target_id),
    stringValue(params.fireSourceId),
    stringValue(params.TargetFireSourceId),
    stringValue(params.entityId),
  ].filter((value): value is string => Boolean(value))));
}

function objectRecord(value: unknown): Record<string, unknown> {
  if (!value || typeof value !== "object" || Array.isArray(value)) return {};
  return { ...(value as Record<string, unknown>) };
}

function isObjectRecord(value: unknown): value is Record<string, unknown> {
  return Boolean(value) && typeof value === "object" && !Array.isArray(value);
}

function stringValue(value: unknown): string | undefined {
  return typeof value === "string" && value.trim().length > 0
    ? value.trim()
    : undefined;
}

function agentIdFromDispatchPlan(plan: DispatchPlan): string | undefined {
  return plan.resourceSelectors[0] ??
    stringValue(plan.params.agentId) ??
    stringValue(plan.params.agent_id) ??
    runtimeActionAgentId(plan.executorId);
}

function runtimeActionAgentId(executorId: string): string | undefined {
  return /^runtime-action:([^:]+):/.exec(executorId)?.[1];
}

function isPointFlightAction(
  actionKeyword: string,
  executorId: string,
  params: Record<string, unknown>,
): boolean {
  const action = comparableAction(
    actionKeyword ||
      stringValue(params.action) ||
      stringValue(params.engineAction) ||
      runtimeActionName(executorId) ||
      "",
  );
  return action === "newheading" ||
    action === "pointflight" ||
    action === "uavctbrpointflight";
}

function runtimeActionName(executorId: string): string | undefined {
  return /^runtime-action:[^:]+:(.+)$/.exec(executorId)?.[1];
}

function comparableAction(value: string): string {
  return value.replace(/[^a-zA-Z0-9]/g, "").toLowerCase();
}

function locationFromParams(params: Record<string, unknown>): { lon: number; lat: number; hgt: number } | undefined {
  const direct = locationFromRecord(params, {
    lonKeys: ["point_lon", "lon", "longitude"],
    latKeys: ["point_lat", "lat", "latitude"],
    hgtKeys: ["point_hgt", "hgt", "alt", "altitude", "height"],
  });
  if (direct) return direct;

  const nested = objectRecord(params.params);
  if (nested) {
    const fromNested = locationFromRecord(nested, {
      lonKeys: ["point_lon", "lon", "longitude"],
      latKeys: ["point_lat", "lat", "latitude"],
      hgtKeys: ["point_hgt", "hgt", "alt", "altitude", "height"],
    });
    if (fromNested) return fromNested;
  }

  for (const value of [
    params.params,
    nested?.params,
    params.waypoint,
    params.location,
    params.targetLocation,
  ]) {
    const fromArray = locationFromArray(value);
    if (fromArray) return fromArray;
    const fromRecord = objectRecord(value)
      ? locationFromRecord(objectRecord(value)!, {
          lonKeys: ["lon", "longitude", "point_lon"],
          latKeys: ["lat", "latitude", "point_lat"],
          hgtKeys: ["hgt", "alt", "altitude", "height", "point_hgt"],
        })
      : undefined;
    if (fromRecord) return fromRecord;
  }

  return undefined;
}

function locationFromRecord(
  record: Record<string, unknown>,
  keys: { lonKeys: string[]; latKeys: string[]; hgtKeys: string[] },
): { lon: number; lat: number; hgt: number } | undefined {
  const lon = numberFromKeys(record, keys.lonKeys);
  const lat = numberFromKeys(record, keys.latKeys);
  const hgt = numberFromKeys(record, keys.hgtKeys);
  if (lon === undefined || lat === undefined || hgt === undefined) return undefined;
  return { lon, lat, hgt };
}

function locationFromArray(value: unknown): { lon: number; lat: number; hgt: number } | undefined {
  if (!Array.isArray(value) || value.length < 3) return undefined;
  const lon = numberValue(value[0]);
  const lat = numberValue(value[1]);
  const hgt = numberValue(value[2]);
  if (lon === undefined || lat === undefined || hgt === undefined) return undefined;
  return { lon, lat, hgt };
}

function numberFromKeys(record: Record<string, unknown>, keys: string[]): number | undefined {
  for (const key of keys) {
    const value = numberValue(record[key]);
    if (value !== undefined) return value;
  }
  return undefined;
}

function numberValue(value: unknown): number | undefined {
  if (typeof value === "number" && Number.isFinite(value)) return value;
  if (typeof value === "string" && value.trim().length > 0) {
    const parsed = Number(value);
    if (Number.isFinite(parsed)) return parsed;
  }
  return undefined;
}

function withoutKey(
  value: Record<string, unknown>,
  excluded: string,
): Record<string, unknown> {
  return Object.fromEntries(Object.entries(value).filter(([key]) => key !== excluded));
}

function stringArray(value: unknown): string[] {
  if (Array.isArray(value)) {
    return value
      .filter((entry): entry is string => typeof entry === "string" && entry.trim().length > 0)
      .map((entry) => entry.trim());
  }
  const single = stringValue(value);
  return single ? [single] : [];
}
