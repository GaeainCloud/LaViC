import type { ControlPlaneCommand, Proposal, RuntimeSnapshot } from "../../schemas/runtime.js";
import type {
  FastExecutor,
  FastExecutorInput,
  FastExecutorOutput,
  RuntimeActionBinding,
} from "../fast-executor.js";
import type { TodoItem } from "../todo-types.js";

type RuntimeActionParams = Record<string, unknown>;

export interface RuntimeActionDescriptor {
  keyword: string;
  actionKey: string;
  name?: string;
  dynamicKind?: string;
  source?: string;
  poiCmd?: boolean;
  paramsSchema?: Record<string, unknown>;
  rawAction?: Record<string, unknown>;
}

export function runtimeActionExecutorId(
  instanceId: string,
  actionKeyword: string,
  actionKey = actionKeyword,
): string {
  return `runtime-action:${sanitizeId(instanceId)}:${sanitizeId(actionKey || actionKeyword)}`;
}

export function createRuntimeActionExecutors(snapshot: RuntimeSnapshot): RuntimeActionExecutor[] {
  const executors: RuntimeActionExecutor[] = [];
  const seen = new Set<string>();
  for (const platform of snapshot.platforms as Array<Record<string, unknown>>) {
    const instanceId = String(platform.agentId ?? platform.id ?? "");
    if (!instanceId) continue;
    const actions = runtimeActionsFromPlatform(platform);
    for (const action of actions) {
      const executorId = runtimeActionExecutorId(instanceId, action.keyword, action.actionKey);
      if (seen.has(executorId)) continue;
      seen.add(executorId);
      executors.push(
        new RuntimeActionExecutor({
          executorId,
          binding: {
            instanceId,
            instanceLabel: platformDisplayName(platform, instanceId),
            engineAgentId: stringValue(platform.agentId),
            agentInstanceId: stringValue(
              platform.agentInstanceId ?? platform.agentInstId ?? platform.instanceId,
            ),
            agentName: stringValue(platform.agentName),
            agentNameI18n: stringValue(platform.agentNameI18n),
            actionKey: action.actionKey,
            actionKeyword: action.keyword,
            actionName: action.name,
            agentType: platformAgentType(platform),
            dynamicKind: action.dynamicKind,
            source: action.source,
            poiCmd: action.poiCmd ?? action.source !== "AgentLoadedInfos.agentData.axns",
            paramsSchema: action.paramsSchema,
            rawAction: action.rawAction,
          },
        }),
      );
    }
  }
  return executors;
}

function platformAgentType(platform: Record<string, unknown>): string | undefined {
  for (const value of [
    platform.agentType,
    platform.agentKey,
    platform.entityType,
    platform.type,
    platform.dynamicKind,
  ]) {
    if (typeof value === "string" && value.trim().length > 0) return value.trim();
  }
  return undefined;
}

export class RuntimeActionExecutor implements FastExecutor {
  readonly executorId: string;
  readonly runtimeBinding: RuntimeActionBinding;
  readonly handlesGoalTypes: string[];
  readonly handlesTodoTypes: string[];

  constructor(input: {
    executorId?: string;
    binding: RuntimeActionBinding;
  }) {
    this.executorId =
      input.executorId ??
      runtimeActionExecutorId(
        input.binding.instanceId,
        input.binding.actionKeyword,
        input.binding.actionKey,
      );
    this.runtimeBinding = input.binding;
    const action = input.binding.actionKeyword;
    this.handlesGoalTypes = [`runtime-action:${action}`, `action:${action}`];
    this.handlesTodoTypes = [
      `runtime-action:${action}`,
      `action:${action}`,
      "runtime-action",
    ];
    if (isStrikeAction(action)) {
      this.handlesTodoTypes.push("strike-runtime-action", "strike-detected-target");
    }
    if (isFlightProfileAction(action)) {
      this.handlesGoalTypes.push(
        "flight-profile",
        "maintain-flight-profile",
      );
      this.handlesTodoTypes.push("flight-profile", "maintain-flight-profile");
    }
  }

  execute(ctx: FastExecutorInput): FastExecutorOutput {
    const goal = firstGoal(ctx.planGoal.data);
    const params = isRecord(goal?.params) ? goal.params : {};
    return this.#executeWithParams(ctx, params, "plan_goal");
  }

  executeTodo(ctx: FastExecutorInput, todo: TodoItem): FastExecutorOutput {
    return this.#executeWithParams(ctx, todo.executorParams, todo.todoId);
  }

  #executeWithParams(
    ctx: FastExecutorInput,
    rawParams: Record<string, unknown>,
    source: string,
  ): FastExecutorOutput {
    const targetId = targetIdFromParams(rawParams);
    if (
      targetId &&
      ctx.executionMemory.some((record) =>
        record.status === "accepted" &&
        record.agentId === this.runtimeBinding.instanceId &&
        record.action === this.runtimeBinding.actionKeyword &&
        record.targetId === targetId,
      )
    ) {
      return this.#empty(ctx.tickId, "already satisfied");
    }

    const target = targetId ? findTarget(ctx.snapshot, targetId) : undefined;
    const semanticParams = this.#normalizeParams(rawParams, target, ctx.snapshot);
    const engineParams = this.#engineParamsFromSemanticParams(semanticParams);
    if (isWaypointAction(this.runtimeBinding.actionKeyword)) {
      if (waypointParamsFromRuntimeParams(engineParams).length === 0) {
        return this.#empty(ctx.tickId, "runtime waypoint action missing valid waypoint params");
      }
    }
    if (isStrikeAction(this.runtimeBinding.actionKeyword)) {
      if (!stringValue(engineParams.targetId)) {
        return this.#empty(ctx.tickId, "runtime strike action missing targetId");
      }
      if (!locationFromUnknown(engineParams.Location)) {
        return this.#empty(ctx.tickId, "runtime strike action missing or invalid target Location");
      }
    }

    const command = this.#makeCommand(ctx.tickId, engineParams, targetId);
    const proposal: Proposal = {
      proposalId: `rt_action_${sanitizeId(this.runtimeBinding.instanceId)}_${sanitizeId(this.runtimeBinding.actionKeyword)}_${ctx.tickId}`,
      agentId: this.executorId,
      tickId: ctx.tickId,
      type: "command",
      confidence: 0.96,
      rationale: `runtime action ${this.runtimeBinding.actionKeyword} bound to ${this.runtimeBinding.instanceLabel ?? this.runtimeBinding.instanceId}`,
      actions: [],
      commands: [command],
      artifacts: [
        {
          type: "runtime_action_decision",
          source,
          executorId: this.executorId,
          binding: this.runtimeBinding,
          inputSummary: {
            targetId: targetId ?? null,
            targetName: target
              ? String(target.targetName ?? target.label ?? target.id ?? targetId)
              : null,
            location: locationFromUnknown(semanticParams.Location) ??
              locationFromUnknown(semanticParams.targetLocation) ??
              locationFromUnknown(semanticParams.dropLocation) ??
              locationFromUnknown(semanticParams.waypoint) ??
              waypointParamsFromRuntimeParams(semanticParams)[0] ??
              null,
          },
          plannerAction: {
            action: "dispatch_runtime_action",
            commandId: command.commandId,
            params: engineParams,
            semanticParams,
          },
        },
      ],
      consumes: targetId ? [`target:${targetId}`] : [],
    };

    return {
      proposals: [proposal],
      reviewDecision: {
        tickId: ctx.tickId,
        approvedActions: [],
        approvedCommands: [command],
        rejectedActions: [],
        notes: [
          `runtime action executor ${this.executorId} approved ${this.runtimeBinding.actionKeyword}`,
        ],
      },
    };
  }

  #normalizeParams(
    rawParams: Record<string, unknown>,
    target: Record<string, unknown> | undefined,
    snapshot: RuntimeSnapshot,
  ): RuntimeActionParams {
    const explicitParams = rawParams.params;
    if (isWaypointAction(this.runtimeBinding.actionKeyword)) {
      const explicitWaypoints = waypointArrayFromUnknown(explicitParams);
      const waypoint =
        explicitWaypoints[0] ??
        locationFromUnknown(rawParams.waypoint) ??
        locationFromUnknown(rawParams.targetLocation) ??
        locationFromUnknown(rawParams.dropLocation) ??
        locationFromUnknown(rawParams.location) ??
        locationFromUnknown(target?.location) ??
        locationFromUnknown(target?.position) ??
        locationFromUnknown(target?.detectionLocation) ??
        locationFromUnknown(target?.entityLocation);
      const waypoints = explicitWaypoints.length > 0
        ? explicitWaypoints
        : waypoint ? [waypoint] : [];
      const targetId = targetIdFromParams(rawParams) ?? stringValue(target?.targetId ?? target?.id);
      const actorLocation = locationFromPlatform(snapshot, this.runtimeBinding.instanceId);
      const commandHeading =
        actorLocation && waypoint ? bearingDegrees(actorLocation, waypoint) : undefined;
      return removeUndefined({
        targetId,
        fireSourceId: rawParams.fireSourceId,
        observedBy: rawParams.observedBy,
        params: waypoints,
        waypoints,
        waypoint,
        lon: waypoint?.lon,
        lat: waypoint?.lat,
        hgt: waypoint?.hgt,
        heading: commandHeading,
        target_heading: commandHeading,
        CommandHeadingDeg: commandHeading,
        targetLocation: rawParams.targetLocation ?? waypoint,
      });
    }

    const explicitParamRecord = isRecord(explicitParams) ? explicitParams : {};
    const params: Record<string, unknown> = { ...explicitParamRecord };
    const internalKeys = new Set([
      "params",
      "executorId",
      "agentId",
      "instanceId",
      "runtimeInstanceId",
      "action",
      "actionKeyword",
      "runtimeBinding",
      "target",
      "targetRecord",
      "targetLabel",
      "targetName",
      "confidence",
    ]);
    for (const [key, value] of Object.entries(rawParams)) {
      if (!internalKeys.has(key) && value !== undefined) {
        params[key] = value;
      }
    }

    if (isFlightProfileAction(this.runtimeBinding.actionKeyword)) {
      return removeUndefined(stripRuntimeContextParams(
        this.#withDerivedFlightProfileParams(params, target, snapshot),
      ));
    }

    if (!isStrikeAction(this.runtimeBinding.actionKeyword)) {
      return removeUndefined(params);
    }

    const targetId = targetIdFromParams(params) ?? targetIdFromParams(rawParams) ?? stringValue(target?.targetId ?? target?.id);
    const location =
      locationFromUnknown(params.Location) ??
      locationFromUnknown(params.location) ??
      locationFromUnknown(target?.location) ??
      locationFromUnknown(target?.position) ??
      locationFromUnknown(target?.detectionLocation) ??
      locationFromUnknown(target?.entityLocation) ??
      locationFromPlatform(snapshot, targetId);
    const strikeParams: Record<string, unknown> = {
      targetId,
      LaunchWpk: params.LaunchWpk ?? params.launchWpk ?? "route0",
      Location: location,
    };
    return removeUndefined(strikeParams);
  }

  #engineParamsFromSemanticParams(params: RuntimeActionParams): RuntimeActionParams {
    if (isWaypointAction(this.runtimeBinding.actionKeyword)) {
      const waypoints = waypointParamsFromRuntimeParams(params);
      const actionWaypoints = this.runtimeBinding.actionKeyword === "NewHeading"
        ? waypoints.slice(0, 1)
        : waypoints;
      if (
        this.runtimeBinding.actionKeyword === "NewHeading" &&
        waypointActionUsesLocationParam(this.runtimeBinding.paramsSchema) &&
        actionWaypoints[0]
      ) {
        return { params: locationEngineParam(actionWaypoints[0]) };
      }
      return actionWaypoints.length > 0 ? { params: actionWaypoints } : {};
    }
    if (isStrikeAction(this.runtimeBinding.actionKeyword)) {
      return removeUndefined(params);
    }

    const schemaKeys = actionParamKeysFromSchema(this.runtimeBinding.paramsSchema);
    if (schemaKeys.length > 0) {
      const engineParams: Record<string, unknown> = {};
      for (const key of schemaKeys) {
        if (params[key] !== undefined) {
          engineParams[key] = params[key];
        }
      }
      return removeUndefined(engineParams);
    }

    if (isFlightProfileAction(this.runtimeBinding.actionKeyword)) {
      return removeUndefined(stripRuntimeContextParams(params));
    }

    return removeUndefined(params);
  }

  #withDerivedFlightProfileParams(
    params: Record<string, unknown>,
    target: Record<string, unknown> | undefined,
    snapshot: RuntimeSnapshot,
  ): Record<string, unknown> {
    if (this.runtimeBinding.actionKeyword !== "setAircraftSpeedHeadingHeight") {
      return params;
    }
    if (finiteNumber(params.CommandHeadingDeg) !== undefined) {
      return params;
    }
    const actorLocation = locationFromPlatform(snapshot, this.runtimeBinding.instanceId);
    const targetLocation =
      locationFromUnknown(params.targetLocation) ??
      locationFromUnknown(params.dropLocation) ??
      locationFromUnknown(params.location) ??
      locationFromUnknown(params.Location) ??
      locationFromUnknown(target?.location) ??
      locationFromUnknown(target?.position) ??
      locationFromUnknown(target?.detectionLocation) ??
      locationFromUnknown(target?.entityLocation);
    if (!actorLocation || !targetLocation) return params;
    return {
      ...params,
      CommandHeadingDeg: bearingDegrees(actorLocation, targetLocation),
    };
  }

  #makeCommand(tickId: number, params: RuntimeActionParams, explicitTargetId?: string): ControlPlaneCommand {
    const targetId = explicitTargetId ?? stringValue(params.targetId) ?? "direct";
    const commandId = [
      "rt",
      sanitizeId(this.runtimeBinding.instanceId),
      sanitizeId(this.runtimeBinding.actionKeyword),
      sanitizeId(targetId),
      tickId,
    ].join("_");
    return {
      commandId,
      actor: {
        actorId: this.runtimeBinding.instanceId,
        actorType: "agent",
        roles: ["runtime_action_executor"],
        scopes: ["environment.read", "world.write"],
        sourceAdapter: "runtime-agent",
      },
      name: "world.entity.command.action",
      version: "v1",
      execution: { dryRun: false, priority: "high", idempotencyKey: commandId },
      payload: {
        agent_id: this.runtimeBinding.instanceId,
        action: this.runtimeBinding.actionKeyword,
        ...(explicitTargetId ? { targetId: explicitTargetId } : {}),
        params,
      },
    };
  }

  #empty(tickId: number, note: string): FastExecutorOutput {
    return {
      proposals: [],
      reviewDecision: {
        tickId,
        approvedActions: [],
        approvedCommands: [],
        rejectedActions: [],
        notes: [note],
      },
    };
  }
}

export function runtimeActionsFromPlatform(
  platform: Record<string, unknown>,
): RuntimeActionDescriptor[] {
  const descriptors: RuntimeActionDescriptor[] = [];
  const seen = new Set<string>();
  for (const entry of actionRecordsFromPlatform(platform)) {
    const descriptor = actionDescriptorFromRecord(entry);
    if (!descriptor || seen.has(descriptor.actionKey)) continue;
    seen.add(descriptor.actionKey);
    descriptors.push(descriptor);
  }
  return descriptors;
}

function actionRecordsFromPlatform(platform: Record<string, unknown>): Array<Record<string, unknown>> {
  const fields = [
    ["runtimeActions", "runtimeActions"],
    ["actionCatalog", "actionCatalog"],
    ["actions", "actions"],
    ["freelanceableDynamics", "freelanceable"],
    ["locatableDynamics", "locatable"],
    ["navigatableDynamics", "navigatable"],
    ["missionableDynamics", "missionable"],
  ] as const;
  const records: Array<Record<string, unknown>> = [];
  for (const [field, dynamicKind] of fields) {
    const values = Array.isArray(platform[field]) ? platform[field] : [];
    const inferredDynamicKind =
      field === "runtimeActions" || field === "actionCatalog" || field === "actions"
        ? undefined
        : dynamicKind;
    for (const value of values) {
      if (!isRecord(value)) continue;
      const nestedActions = Array.isArray(value.actions) ? value.actions : undefined;
      if (nestedActions) {
        for (const nested of nestedActions) {
          if (isRecord(nested)) {
            records.push({
              ...nested,
              dynamicKind: nested.dynamicKind ?? inferredDynamicKind,
              source: nested.source ?? field,
            });
          }
        }
        continue;
      }
      records.push({
        ...value,
        dynamicKind: value.dynamicKind ?? inferredDynamicKind,
        source: value.source ?? field,
      });
    }
  }
  return records;
}

function actionDescriptorFromRecord(
  record: Record<string, unknown>,
): RuntimeActionDescriptor | undefined {
  const rawAction = isRecord(record.rawAction) ? record.rawAction : record;
  const keyword = stringValue(
    record.keyword ??
      record.axnKeyword ??
      record.actionKeyword ??
      record.actionTypeOODA ??
      record.action,
  );
  if (!keyword) return undefined;
  const paramsSchema = paramsSchemaFromRecord(record, rawAction);
  const dynamicKind = stringValue(record.dynamicKind) ?? "runtime";
  const source = stringValue(record.source) ?? "runtime-entity-action";
  const actionRecordId = stringValue(
    record.actionId ??
      record.actionSig ??
      record.axnSig ??
      record.id ??
      record.sig ??
      record.uuid,
  );
  const actionKey =
    stringValue(record.actionKey) ??
    (actionRecordId
      ? `${dynamicKind}:${actionRecordId}:${keyword}`
      : `${dynamicKind}:${keyword}`);
  return {
    keyword,
    actionKey,
    name: stringValue(
      record.axnNameI18n ??
        record.actionNameI18n ??
        record.nameI18n ??
        record.name ??
        record.axnName ??
        record.title,
    ) ?? keyword,
    dynamicKind,
    source,
    poiCmd: typeof record.poiCmd === "boolean"
      ? record.poiCmd
      : source === "AgentLoadedInfos.agentData.axns"
        ? false
        : undefined,
    ...(Object.keys(paramsSchema).length > 0 ? { paramsSchema } : {}),
    rawAction,
  };
}

function paramsSchemaFromRecord(
  record: Record<string, unknown>,
  rawAction = record,
): Record<string, unknown> {
  const keys = [
    "params",
    "parameters",
    "inputVar",
    "inputVars",
    "axnVars",
    "vardefs",
    "varDefs",
    "defaultVars",
  ];
  const result: Record<string, unknown> = isRecord(record.paramsSchema)
    ? { ...record.paramsSchema }
    : isRecord(rawAction.paramsSchema)
      ? { ...rawAction.paramsSchema }
      : {};
  for (const source of [rawAction, record]) {
    for (const key of keys) {
      if (source[key] !== undefined) {
        result[key] = source[key];
      }
    }
  }
  return result;
}

function firstGoal(data: Record<string, unknown> | undefined): Record<string, unknown> | undefined {
  const goals = Array.isArray(data?.goals) ? data.goals : [];
  const first = goals[0];
  return isRecord(first) ? first : undefined;
}

function findTarget(snapshot: RuntimeSnapshot, targetId: string): Record<string, unknown> | undefined {
  return [...snapshot.targets, ...snapshot.tracks, ...snapshot.platforms].find((entry) =>
    String(entry.targetId ?? entry.id ?? entry.agentId ?? "") === targetId,
  ) as Record<string, unknown> | undefined;
}

function locationFromPlatform(
  snapshot: RuntimeSnapshot,
  targetId: string | undefined,
): Record<string, number> | undefined {
  if (!targetId) return undefined;
  const platform = snapshot.platforms.find((entry) =>
    String(entry.agentId ?? entry.id ?? "") === targetId,
  ) as Record<string, unknown> | undefined;
  return locationFromUnknown(platform?.position) ?? locationFromUnknown(platform);
}

function locationFromUnknown(value: unknown): Record<string, number> | undefined {
  if (Array.isArray(value)) {
    const lon = Number(value[0]);
    const lat = Number(value[1]);
    const hgt = Number(value[2] ?? 0);
    return validLocation(lon, lat, hgt);
  }
  if (!isRecord(value)) return undefined;
  const lon = Number(value.lon ?? value.lng ?? value.longitude);
  const lat = Number(value.lat ?? value.latitude);
  const hgt = Number(value.hgt ?? value.alt ?? value.height ?? 0);
  return validLocation(lon, lat, hgt);
}

function validLocation(
  lon: number,
  lat: number,
  hgt: number,
): Record<string, number> | undefined {
  if (!Number.isFinite(lon) || !Number.isFinite(lat)) return undefined;
  if (lon < -180 || lon > 180 || lat < -90 || lat > 90) return undefined;
  const safeHgt = Number.isFinite(hgt) ? hgt : 0;
  if (safeHgt < -10_000 || safeHgt > 1_000_000) return undefined;
  return { lon, lat, hgt: safeHgt };
}

function platformDisplayName(platform: Record<string, unknown>, instanceId: string): string {
  return String(
    platform.displayName ??
      platform.instanceName ??
      platform.agentName ??
      platform.label ??
      platform.agentLabel ??
      instanceId,
  );
}

function isStrikeAction(actionKeyword: string): boolean {
  return actionKeyword === "wTWpSCUl";
}

function targetIdFromParams(params: Record<string, unknown>): string | undefined {
  return stringValue(
    params.targetId ??
      params.target_id ??
      params.fireSourceId ??
      params.fire_source_id ??
      params.TargetFireSourceId ??
      params.canonicalTargetId ??
      params.semanticId,
  );
}

function isFlightProfileAction(actionKeyword: string): boolean {
  return [
    "Heading",
    "Height",
    "Speed",
    "setAircraftSpeedHeadingHeight",
  ].includes(actionKeyword);
}

function isWaypointAction(actionKeyword: string): boolean {
  return [
    "NewHeading",
    "NewHeadings",
    "PolygonHeadings",
  ].includes(actionKeyword);
}

function waypointParamsFromRuntimeParams(params: RuntimeActionParams): Record<string, number>[] {
  return waypointArrayFromUnknown(params.params);
}

function waypointArrayFromUnknown(value: unknown): Record<string, number>[] {
  const directLocation = locationFromUnknown(value);
  if (directLocation) return [directLocation];
  if (!Array.isArray(value)) {
    return [];
  }
  return value.flatMap((entry) => {
    const location = locationFromUnknown(entry);
    return location ? [location] : [];
  });
}

function stripRuntimeContextParams(params: Record<string, unknown>): Record<string, unknown> {
  const contextKeys = new Set([
    "targetId",
    "target_id",
    "targetLocation",
    "fireSourceId",
    "fire_source_id",
    "TargetFireSourceId",
    "canonicalTargetId",
    "semanticId",
    "assignmentKey",
    "assignmentId",
    "planId",
    "agentId",
    "agent_id",
    "actorId",
    "actor_id",
    "observedBy",
    "observed_by",
    "observerId",
    "detectedBy",
    "aircraftId",
    "aircraft_id",
    "payloadId",
    "payload_id",
    "dropLocation",
    "dropRadiusMeters",
    "completionRadiusMeters",
    "arrivalRadiusMeters",
    "approachRadiusMeters",
    "observationRadiusMeters",
    "releaseRadiusMeters",
    "sourceArtifactType",
    "sourceProposalId",
  ]);
  return Object.fromEntries(
    Object.entries(params).filter(([key]) => !contextKeys.has(key)),
  );
}

function actionParamKeysFromSchema(
  schema: Record<string, unknown> | undefined,
): string[] {
  if (!schema || Object.keys(schema).length === 0) return [];
  const keys = new Set<string>();
  const visitVardefs = (value: unknown) => {
    if (!Array.isArray(value)) return;
    for (const entry of value) {
      if (!isRecord(entry)) continue;
      const key = stringValue(entry.varKeyword ?? entry.varSig ?? entry.name ?? entry.keyword);
      if (key) keys.add(key);
    }
  };

  visitVardefs(schema.vardefs);
  visitVardefs(schema.varDefs);
  visitVardefs(schema.defaultVars);

  if (isRecord(schema.properties)) {
    for (const key of Object.keys(schema.properties)) {
      if (key.trim().length > 0) keys.add(key);
    }
  }

  const parameters = Array.isArray(schema.parameters) ? schema.parameters : [];
  for (const parameter of parameters) {
    if (!isRecord(parameter)) continue;
    const key = stringValue(parameter.varKeyword ?? parameter.varSig ?? parameter.name ?? parameter.keyword);
    if (key) keys.add(key);
    visitVardefs(parameter.vardefs);
    visitVardefs(parameter.varDefs);
  }

  const containerKeys = new Set([
    "paramsSchema",
    "parameters",
    "inputVar",
    "inputVars",
    "axnVars",
    "vardefs",
    "varDefs",
    "defaultVars",
    "properties",
    "required",
    "type",
  ]);
  for (const [key, value] of Object.entries(schema)) {
    if (containerKeys.has(key)) continue;
    if (value === undefined) continue;
    keys.add(key);
  }

  return Array.from(keys);
}

function waypointActionUsesLocationParam(
  schema: Record<string, unknown> | undefined,
): boolean {
  return actionParamTypeFromSchema(schema, "params") === "location";
}

function locationEngineParam(location: Record<string, number>): string[] {
  const lon = Number(location.lon);
  const lat = Number(location.lat);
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
      const key = stringValue(entry.varKeyword ?? entry.varSig ?? entry.name ?? entry.keyword);
      if (key?.trim().toLowerCase() !== target) continue;
      const type = stringValue(entry.varType ?? entry.type ?? entry.valueType);
      if (type) return type.trim().toLowerCase();
    }
    return undefined;
  };

  return visitVardefs(schema.vardefs) ??
    visitVardefs(schema.varDefs) ??
    visitVardefs(schema.defaultVars) ??
    visitVardefs(schema.parameters);
}

function removeUndefined(value: Record<string, unknown>): Record<string, unknown> {
  const result: Record<string, unknown> = {};
  for (const [key, entry] of Object.entries(value)) {
    if (entry !== undefined) result[key] = entry;
  }
  return result;
}

function finiteNumber(value: unknown): number | undefined {
  const parsed = Number(value);
  return Number.isFinite(parsed) ? parsed : undefined;
}

function bearingDegrees(
  from: Record<string, number>,
  to: Record<string, number>,
): number {
  const lat1 = from.lat * Math.PI / 180;
  const lat2 = to.lat * Math.PI / 180;
  const deltaLon = (to.lon - from.lon) * Math.PI / 180;
  const y = Math.sin(deltaLon) * Math.cos(lat2);
  const x =
    Math.cos(lat1) * Math.sin(lat2) -
    Math.sin(lat1) * Math.cos(lat2) * Math.cos(deltaLon);
  return Math.round(((Math.atan2(y, x) * 180 / Math.PI) + 360) % 360);
}

function stringValue(value: unknown): string | undefined {
  return typeof value === "string" && value.trim().length > 0
    ? value.trim()
    : undefined;
}

function isRecord(value: unknown): value is Record<string, unknown> {
  return Boolean(value && typeof value === "object" && !Array.isArray(value));
}

function sanitizeId(value: string): string {
  const sanitized = value.replace(/[^a-zA-Z0-9_-]+/g, "_");
  return sanitized.length > 0 ? sanitized : "unknown";
}
