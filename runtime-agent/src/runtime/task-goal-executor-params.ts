import type { ExecutorCatalogEntry } from "./executor-catalog.js";
import {
  geographicBearingDegrees,
  geographicDestination,
  geographicDistanceMeters,
  isUsableGeographicCoordinate,
  type GeographicPoint,
} from "./geospatial.js";
import type { TaskGoal, TaskGoalPatch } from "./task-goal-types.js";
import { omitIncompleteTargetResolvedLocation } from "./lavic-location-params.js";

export interface TaskGoalPatchParamContext {
  existingGoal?: TaskGoal;
  catalogExecutor?: ExecutorCatalogEntry;
}

const INTERNAL_WEAPON_ACTIONS = new Set([
  "ghw3ih5f",
  "lifespaninvalidstopstepclearres",
  "recycle",
]);

/** Engine-owned detonation and lifecycle actions are not planning operations. */
export function isPlannerInternalExecutor(entry: ExecutorCatalogEntry): boolean {
  return INTERNAL_WEAPON_ACTIONS.has(comparableToken(entry.engineAction) ?? "");
}

/** Recover a target-bound strike when the model selected the weapon's internal
 * detonation action instead of the launch action on the same instance. */
export function normalizeTargetBoundWeaponExecutor(
  patch: TaskGoalPatch,
  entries: readonly ExecutorCatalogEntry[],
): TaskGoalPatch {
  if (patch.op !== "create" || (patch.kind ?? "action") !== "action") return patch;
  const selected = entries.find((entry) => entry.executorId === patch.executorId);
  if (!selected || !isPlannerInternalExecutor(selected)) return patch;
  const targetId = targetIdFromParams(patch.executorParams) ??
    targetIdFromParams(patch.successCriteria) ??
    targetIdFromParams(patch.preconditions);
  if (!targetId) return patch;
  const selectedActor = firstString(
    selected.agentId,
    selected.agentInstanceId,
    selected.instanceSelector.instanceId,
  );
  if (!selectedActor) return patch;
  const launch = entries.find((entry) =>
    entry.availability === "available" &&
    comparableToken(entry.engineAction) === "wtwpscul" &&
    firstString(entry.agentId, entry.agentInstanceId, entry.instanceSelector.instanceId) === selectedActor
  );
  if (!launch) return patch;
  return normalizeTaskGoalPatchExecutorParams({
    ...patch,
    executorId: launch.executorId,
    executorParams: { ...patch.executorParams, targetId },
  }, { catalogExecutor: launch });
}

export function normalizeTaskGoalPatchExecutorParams(
  patch: TaskGoalPatch,
  context: TaskGoalPatchParamContext = {},
): TaskGoalPatch {
  if (patch.op === "create") {
    const executorParams = withEvidenceTargetId(
      patch.executorParams,
      patch.preconditions,
      patch.successCriteria,
    );
    return {
      ...patch,
      executorParams: normalizeTaskGoalExecutorParams(executorParams, {
        executorId: patch.executorId,
        catalogExecutor: context.catalogExecutor,
      }),
    };
  }

  if (patch.op === "update" && patch.changes.executorParams) {
    return {
      ...patch,
      changes: {
        ...patch.changes,
        executorParams: normalizeTaskGoalExecutorParams(patch.changes.executorParams, {
          executorId: patch.changes.executorId ?? context.existingGoal?.executorId,
          existingParams: context.existingGoal?.executorParams,
          catalogExecutor: context.catalogExecutor,
        }),
      },
    };
  }

  return patch;
}

function withEvidenceTargetId(
  params: Record<string, unknown>,
  preconditions?: Record<string, unknown>,
  successCriteria?: Record<string, unknown>,
): Record<string, unknown> {
  if (targetIdFromParams(params)) return params;
  const targetId = targetIdFromParams(successCriteria ?? {}) ??
    targetIdFromParams(preconditions ?? {});
  return targetId ? { ...params, targetId } : params;
}

export function normalizeTaskGoalExecutorParams(
  params: Record<string, unknown>,
  context: {
    executorId?: string;
    existingParams?: Record<string, unknown>;
    catalogExecutor?: ExecutorCatalogEntry;
  } = {},
): Record<string, unknown> {
  const action = actionKeywordFromParams(params, context);
  let normalized = removeUndefined({ ...params });

  if (isWaypointAction(action)) {
    const nestedParams = isRecord(params.params) ? params.params : undefined;
    const commandParams = isRecord(params.commandParams) ? params.commandParams : undefined;
    const waypoints = constrainObservationWaypoints(params, waypointArrayFromParams(params));
    const usesLocationParam = waypointActionUsesLocationParam(context.catalogExecutor?.paramSchema);
    const waypointParams = waypoints.length > 0
      ? usesLocationParam
        ? locationParamFromLocation(waypoints[0])
        : waypoints
      : undefined;
    const targetId = targetIdFromParams(params, context.existingParams);

    normalized = {
      ...params,
      ...(action && !params.action ? { action } : {}),
      ...(targetId && !params.targetId ? { targetId } : {}),
      ...(waypointParams ? { params: waypointParams } : {}),
    };

    // Waypoint aliases are accepted on input, but TaskGoal executorParams are the
    // executor contract. Keep the contract canonical so UI, audit, and dispatch
    // all show the same shape.
    for (const key of [
      "commandParams",
      "waypoints",
      "waypoint",
      "targetLocation",
      "dropLocation",
      "location",
      "lon",
      "lat",
      "hgt",
    ]) {
      delete normalized[key];
    }
  }

  const bound = bindExecutorContractParams(
    removeUndefined(normalized),
    params,
    context.catalogExecutor?.paramSchema,
    context.existingParams,
  );
  return omitIncompleteTargetResolvedLocation(context.catalogExecutor, bound);
}

function bindExecutorContractParams(
  normalized: Record<string, unknown>,
  source: Record<string, unknown>,
  schema: Record<string, unknown> | undefined,
  existingParams?: Record<string, unknown>,
): Record<string, unknown> {
  if (!schema) return normalized;
  const properties = isRecord(schema.properties) ? schema.properties : {};
  const location = executorLocationFromParams(source);
  const targetId = targetIdFromParams(source, existingParams);
  const next = { ...normalized };

  for (const [key, rawProperty] of Object.entries(properties)) {
    const property = isRecord(rawProperty) ? rawProperty : {};
    const enumValues = Array.isArray(property.enum) ? property.enum : [];
    const constant = property.const ?? (enumValues.length === 1 ? enumValues[0] : undefined);
    if (constant !== undefined && (next[key] === undefined || !enumValues.includes(next[key]))) {
      next[key] = constant;
      continue;
    }
    if (next[key] !== undefined) continue;

    const token = key.toLowerCase().replace(/[^a-z0-9]+/g, "");
    if (targetId && (
      token === "targetid"
      || token.endsWith("targetid")
      || (token.startsWith("target") && token.endsWith("id"))
    )) {
      next[key] = targetId;
      continue;
    }
    const locationValue = locationComponentForParam(token, location);
    if (locationValue !== undefined) {
      next[key] = locationValue;
      continue;
    }
    if (property.default !== undefined) {
      next[key] = property.default;
    }
  }
  return removeUndefined(next);
}

function executorLocationFromParams(params: Record<string, unknown>): Record<string, number> | undefined {
  const nested = isRecord(params.params) ? params.params : undefined;
  const commandParams = isRecord(params.commandParams) ? params.commandParams : undefined;
  for (const value of [
    params.Location,
    params.targetLocation,
    params.dropLocation,
    params.location,
    params.waypoint,
    nested?.Location,
    nested?.targetLocation,
    nested?.dropLocation,
    commandParams?.Location,
    commandParams?.targetLocation,
    commandParams?.dropLocation,
  ]) {
    const location = locationFromUnknown(value);
    if (location) return location;
  }
  return waypointArrayFromParams(params)[0];
}

function locationComponentForParam(
  token: string,
  location: Record<string, number> | undefined,
): number | undefined {
  if (!location || !token.includes("loc")) return undefined;
  if (token.endsWith("lon") || token.endsWith("longitude")) return location.lon;
  if (token.endsWith("lat") || token.endsWith("latitude")) return location.lat;
  if (token.endsWith("hgt") || token.endsWith("height") || token.endsWith("altitude")) {
    return location.hgt;
  }
  if (token.endsWith("ref") || token.endsWith("referenceframe")) return location.ref;
  if (token.endsWith("simtime") || token.endsWith("timestamp")) return location.simTime;
  return undefined;
}

function targetIdFromParams(
  params: Record<string, unknown>,
  existingParams?: Record<string, unknown>,
): string | undefined {
  const nestedParams = isRecord(params.params) ? params.params : undefined;
  const commandParams = isRecord(params.commandParams) ? params.commandParams : undefined;
  return firstString(
    params.targetId,
    params.target_id,
    params.fireSourceId,
    params.fire_source_id,
    params.TargetFireSourceId,
    params.canonicalTargetId,
    params.semanticId,
    nestedParams?.targetId,
    nestedParams?.target_id,
    nestedParams?.fireSourceId,
    nestedParams?.fire_source_id,
    nestedParams?.TargetFireSourceId,
    commandParams?.targetId,
    commandParams?.target_id,
    commandParams?.fireSourceId,
    commandParams?.fire_source_id,
    commandParams?.TargetFireSourceId,
    existingParams?.targetId,
    existingParams?.fireSourceId,
  );
}

export function taskGoalSemanticKey(
  input: {
    executorId?: string;
    executorParams?: Record<string, unknown>;
    catalogExecutor?: ExecutorCatalogEntry;
  },
): string | undefined {
  const params = input.executorParams ?? {};
  const parsedExecutor = parseRuntimeActionExecutorId(input.executorId);
  const action = comparableToken(actionKeywordFromParams(params, {
    executorId: input.executorId,
    catalogExecutor: input.catalogExecutor,
  }) ?? parsedExecutor?.action);
  const actor = comparableToken(firstString(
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
    input.catalogExecutor?.resourceBindingPolicy === "executor_instance"
      ? input.catalogExecutor.instanceSelector.instanceId
      : undefined,
    parsedExecutor?.actor,
  ));
  const target = comparableToken(firstString(
    params.targetId,
    params.target_id,
    params.fireSourceId,
    params.fire_source_id,
    params.TargetFireSourceId,
    params.canonicalTargetId,
    params.semanticId,
    params.entityId,
    params.entity_id,
  ));

  if (!action || !actor || !target) return undefined;
  return `action:${action}:actor:${actor}:target:${target}`;
}

function actionKeywordFromParams(
  params: Record<string, unknown>,
  context: {
    executorId?: string;
    existingParams?: Record<string, unknown>;
    catalogExecutor?: ExecutorCatalogEntry;
  },
): string | undefined {
  const nestedParams = isRecord(params.params) ? params.params : undefined;
  const commandParams = isRecord(params.commandParams) ? params.commandParams : undefined;
  return firstString(
    params.action,
    params.actionKeyword,
    params.runtimeAction,
    params.engineAction,
    nestedParams?.action,
    nestedParams?.actionKeyword,
    nestedParams?.runtimeAction,
    nestedParams?.engineAction,
    commandParams?.action,
    commandParams?.actionKeyword,
    commandParams?.runtimeAction,
    commandParams?.engineAction,
    context.existingParams?.action,
    context.existingParams?.actionKeyword,
    context.existingParams?.runtimeAction,
    context.existingParams?.engineAction,
    context.catalogExecutor?.engineAction,
    parseRuntimeActionExecutorId(context.executorId)?.action,
  );
}

type ExecutorLocation = Record<string, number> & GeographicPoint;

function waypointArrayFromParams(params: Record<string, unknown>): ExecutorLocation[] {
  const inlineParams = isRecord(params.params) ? params.params : undefined;
  const commandParams = isRecord(params.commandParams) ? params.commandParams : undefined;
  const candidates = [
    params.params,
    inlineParams?.params,
    inlineParams?.waypoints,
    commandParams?.params,
    commandParams?.waypoints,
    params.waypoints,
  ];
  for (const value of candidates) {
    const waypoints = waypointArrayFromUnknown(value);
    if (waypoints.length > 0) return waypoints;
  }

  return [
    params.waypoint,
    inlineParams?.waypoint,
    commandParams?.waypoint,
    params.targetLocation,
    inlineParams?.targetLocation,
    commandParams?.targetLocation,
    params.location,
    inlineParams?.location,
    commandParams?.location,
    params.dropLocation,
    inlineParams?.dropLocation,
    commandParams?.dropLocation,
  ].flatMap((entry) => {
    const location = locationFromUnknown(entry);
    return location ? [location] : [];
  });
}

/**
 * Generic observation contract: when semantic params declare an observation
 * center and radius, keep a model-proposed waypoint inside that radius. The
 * scenario chooses the distances; runtime only applies the declared geometry.
 */
function constrainObservationWaypoints(
  params: Record<string, unknown>,
  waypoints: ExecutorLocation[],
): ExecutorLocation[] {
  if (waypoints.length === 0) return waypoints;
  const nestedParams = isRecord(params.params) ? params.params : undefined;
  const commandParams = isRecord(params.commandParams) ? params.commandParams : undefined;
  const center = [
    params.observationCenter,
    params.referenceLocation,
    params.pointOfInterestLocation,
    params.fireLocation,
    nestedParams?.observationCenter,
    nestedParams?.referenceLocation,
    nestedParams?.pointOfInterestLocation,
    nestedParams?.fireLocation,
    commandParams?.observationCenter,
    commandParams?.referenceLocation,
    commandParams?.pointOfInterestLocation,
    commandParams?.fireLocation,
  ].map(locationFromUnknown).find(Boolean);
  const maxDistance = firstPositiveFiniteNumber(
    params.observationRadiusMeters,
    params.maxObservationDistanceMeters,
    nestedParams?.observationRadiusMeters,
    nestedParams?.maxObservationDistanceMeters,
    commandParams?.observationRadiusMeters,
    commandParams?.maxObservationDistanceMeters,
  );
  if (!center || maxDistance === undefined) return waypoints;
  const preferredDistance = Math.min(
    firstPositiveFiniteNumber(
      params.preferredObservationDistanceMeters,
      nestedParams?.preferredObservationDistanceMeters,
      commandParams?.preferredObservationDistanceMeters,
    ) ?? maxDistance,
    maxDistance,
  );
  const minimumDistance = Math.min(
    firstPositiveFiniteNumber(
      params.minimumObservationDistanceMeters,
      nestedParams?.minimumObservationDistanceMeters,
      commandParams?.minimumObservationDistanceMeters,
    ) ?? 0,
    maxDistance,
  );
  const normalizedDistance = Math.max(preferredDistance, minimumDistance);

  return waypoints.map((waypoint) => {
    const distance = geographicDistanceMeters(center, waypoint);
    if (distance >= minimumDistance && distance <= maxDistance) return waypoint;
    const fallbackBearing = firstFiniteNumber(
      params.observationBearingDegrees,
      nestedParams?.observationBearingDegrees,
      commandParams?.observationBearingDegrees,
    ) ?? 0;
    const projected = geographicDestination(
      center,
      distance > 0 ? geographicBearingDegrees(center, waypoint) : fallbackBearing,
      normalizedDistance,
    );
    return { ...waypoint, ...projected };
  });
}

function waypointArrayFromUnknown(value: unknown): ExecutorLocation[] {
  if (!Array.isArray(value)) {
    const location = locationFromUnknown(value);
    return location ? [location] : [];
  }
  return value.flatMap((entry) => {
    const location = locationFromUnknown(entry);
    return location ? [location] : [];
  });
}

function locationFromUnknown(value: unknown): ExecutorLocation | undefined {
  if (Array.isArray(value)) {
    const lon = finiteNumber(value[0]);
    const lat = finiteNumber(value[1]);
    const hgt = finiteNumber(value[2]);
    const ref = finiteNumber(value[3]);
    const simTime = finiteNumber(value[4]);
    return validLocation(lon, lat, hgt, ref, simTime);
  }
  if (!isRecord(value)) return undefined;
  const lon = finiteNumber(value.lon ?? value.lng ?? value.longitude);
  const lat = finiteNumber(value.lat ?? value.latitude);
  const hgt = finiteNumber(value.hgt ?? value.alt ?? value.height ?? value.altitude);
  const ref = finiteNumber(value.ref ?? value.referenceFrame ?? value.reference_frame);
  const simTime = finiteNumber(value.simTime ?? value.sim_timestamp ?? value.t);
  return validLocation(lon, lat, hgt, ref, simTime);
}

function validLocation(
  lon: number | undefined,
  lat: number | undefined,
  hgt: number | undefined,
  ref: number | undefined,
  simTime: number | undefined,
): ExecutorLocation | undefined {
  if (lon === undefined || lat === undefined || !isUsableGeographicCoordinate(lon, lat)) return undefined;
  return removeUndefined({ lon, lat, hgt, ref, simTime }) as ExecutorLocation;
}

function firstPositiveFiniteNumber(...values: unknown[]): number | undefined {
  return values
    .map(finiteNumber)
    .find((value): value is number => value !== undefined && value > 0);
}

function firstFiniteNumber(...values: unknown[]): number | undefined {
  return values
    .map(finiteNumber)
    .find((value): value is number => value !== undefined);
}

function locationParamFromLocation(location: Record<string, number> | undefined): string[] | undefined {
  if (!location) return undefined;
  const lon = Number(location.lon);
  const lat = Number(location.lat);
  if (!Number.isFinite(lon) || !Number.isFinite(lat)) return undefined;
  const hgt = Number(location.hgt ?? 0);
  const ref = Number(location.ref ?? 0);
  const simTime = Number(location.simTime ?? location.sim_timestamp ?? location.t ?? 0);
  return [
    String(lon),
    String(lat),
    String(Number.isFinite(hgt) ? hgt : 0),
    String(Number.isFinite(ref) ? ref : 0),
    String(Number.isFinite(simTime) ? simTime : 0),
  ];
}

function parseRuntimeActionExecutorId(
  executorId: string | undefined,
): { actor: string; action: string } | undefined {
  if (!executorId) return undefined;
  const parts = executorId.split(":");
  if (parts.length < 3 || parts[0] !== "runtime-action") return undefined;
  const action = parts.slice(2).join(":");
  if (!parts[1] || !action) return undefined;
  return { actor: parts[1], action };
}

function isWaypointAction(action: string | undefined): boolean {
  return [
    "NewHeading",
    "NewHeadings",
    "PolygonHeadings",
  ].includes(action ?? "");
}

function waypointActionUsesLocationParam(
  schema: Record<string, unknown> | undefined,
): boolean {
  return actionParamTypeFromSchema(schema, "params") === "location";
}

function actionParamTypeFromSchema(
  schema: Record<string, unknown> | undefined,
  targetKey: string,
): string | undefined {
  if (!schema || Object.keys(schema).length === 0) return undefined;
  const target = targetKey.trim().toLowerCase();
  const visitVardefs = (value: unknown): string | undefined => {
    if (!Array.isArray(value)) return undefined;
    for (const entry of value) {
      if (!isRecord(entry)) continue;
      const key = firstString(entry.varKeyword, entry.varSig, entry.name, entry.keyword);
      if (key?.trim().toLowerCase() !== target) continue;
      const type = firstString(entry.varType, entry.type, entry.valueType);
      if (type) return type.trim().toLowerCase();
    }
    return undefined;
  };

  const properties = isRecord(schema.properties) ? schema.properties : undefined;
  const property = properties
    ? Object.entries(properties).find(([key]) => key.trim().toLowerCase() === target)?.[1]
    : undefined;
  const propertyRecord = isRecord(property) ? property : undefined;
  const propertyType = firstString(
    propertyRecord?.lavicType,
    propertyRecord?.valueType,
  );

  return visitVardefs(schema.vardefs) ??
    visitVardefs(schema.varDefs) ??
    visitVardefs(schema.defaultVars) ??
    visitVardefs(schema.parameters) ??
    propertyType?.trim().toLowerCase();
}

function firstString(...values: unknown[]): string | undefined {
  for (const value of values) {
    if (typeof value !== "string") continue;
    const trimmed = value.trim();
    if (trimmed.length > 0) return trimmed;
  }
  return undefined;
}

function comparableToken(value: string | undefined): string | undefined {
  if (!value) return undefined;
  const normalized = value.trim().toLowerCase().replace(/[^a-z0-9]+/g, "");
  return normalized.length > 0 ? normalized : undefined;
}

function finiteNumber(value: unknown): number | undefined {
  const parsed = Number(value);
  return Number.isFinite(parsed) ? parsed : undefined;
}

function isRecord(value: unknown): value is Record<string, unknown> {
  return Boolean(value) && typeof value === "object" && !Array.isArray(value);
}

function removeUndefined(value: Record<string, unknown>): Record<string, unknown> {
  const result: Record<string, unknown> = {};
  for (const [key, entry] of Object.entries(value)) {
    if (entry !== undefined) result[key] = entry;
  }
  return result;
}
