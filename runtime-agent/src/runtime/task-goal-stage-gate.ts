import type { TaskGoal, TaskGoalPatch } from "./task-goal-types.js";
import { geographicDistanceMeters, isUsableGeographicCoordinate } from "./geospatial.js";

export interface TaskGoalStageGate {
  id: string;
  prerequisiteContribution: string;
  blockActionGoals: boolean;
}

export interface TaskGoalStageGateBlocker {
  gateId: string;
  prerequisiteContribution: string;
  reason: string;
  prerequisiteTaskGoalId?: string;
}

export interface SuppressionStageGateBindingIssue {
  code:
    | "suppression_target_unresolved"
    | "suppression_target_role_mismatch"
    | "suppression_target_identity_unresolved"
    | "suppression_target_affiliation_invalid"
    | "suppression_declared_role_invalid";
  reason: string;
  targetId?: string;
  actualTargetRole?: string;
}

export function normalizeTaskGoalStageGateDependencies(
  patch: TaskGoalPatch,
  goals: Map<string, TaskGoal>,
  gates: TaskGoalStageGate[],
): TaskGoalPatch {
  if (patch.op === "cancel" || gates.length === 0) return patch;
  if (patch.op === "create" && recordValue(patch.successCriteria.stageGate)) {
    const criterion = recordValue(patch.successCriteria.stageGate);
    if (!criterion) return patch;
    // A stage gate must identify its own contribution.  Inferring the only
    // configured contribution caused later strike-effect milestones to be
    // rewritten into the already completed suppression gate.
    const contribution = patch.contribution;
    const configured = contribution && gates.some((gate) =>
      gate.prerequisiteContribution === contribution
    );
    if (!configured) return patch;
    const targetId = stringValue(criterion.targetId);
    const canonicalTaskGoalId = contribution && targetId
      ? stableMilestoneTaskGoalId(patch.parentGlobalGoalId, contribution, targetId)
      : patch.taskGoalId;
    const normalized: Extract<TaskGoalPatch, { op: "create" }> = {
      ...patch,
      taskGoalId: canonicalTaskGoalId,
      kind: "milestone",
      contribution,
      decompositionStatus: "sealed",
      executorId: "",
      executorParams: {},
    };
    const existing = goals.get(canonicalTaskGoalId);
    if (!existing || existing.state === "succeeded" || existing.state === "cancelled") {
      return normalized;
    }
    return {
      op: "update",
      taskGoalId: existing.taskGoalId,
      expectedRevision: existing.revision,
      changes: {
        objective: normalized.objective,
        decompositionStatus: "sealed",
        executorParams: {},
        preconditions: normalized.preconditions,
        successCriteria: normalized.successCriteria,
        dependsOn: normalized.dependsOn,
        priority: normalized.priority,
        trigger: normalized.trigger,
      },
      sourceAgentRunId: normalized.sourceAgentRunId,
      reason: `duplicate stage-gate create converted to update: ${normalized.reason}`,
    };
  }
  const existing = goals.get(patch.taskGoalId);
  const kind = patch.op === "create" ? patch.kind ?? "action" : existing?.kind ?? "action";
  if (kind !== "action") return patch;

  const parentGlobalGoalId = patch.op === "create"
    ? patch.parentGlobalGoalId
    : existing?.parentGlobalGoalId;
  if (!parentGlobalGoalId) return patch;

  const satisfiedIds = gates
    .filter((gate) => gate.blockActionGoals)
    .flatMap((gate) => goalsForGate(goals, parentGlobalGoalId, gate))
    .filter((goal) => goal.state === "succeeded")
    .map((goal) => goal.taskGoalId);
  if (satisfiedIds.length === 0) return patch;

  if (patch.op === "create") {
    return { ...patch, dependsOn: uniqueStrings([...patch.dependsOn, ...satisfiedIds]) };
  }
  const dependencies = patch.changes.dependsOn ?? existing?.dependsOn ?? [];
  return {
    ...patch,
    changes: {
      ...patch.changes,
      dependsOn: uniqueStrings([...dependencies, ...satisfiedIds]),
    },
  };
}

export function isWaitingConfiguredStageGate(
  goal: TaskGoal,
  gates: TaskGoalStageGate[],
  _worldStateSummary?: Record<string, unknown>,
): boolean {
  if (
    goal.kind !== "milestone" ||
    goal.state !== "validating" ||
    goal.decompositionStatus !== "sealed" ||
    !recordValue(goal.successCriteria.stageGate)
  ) {
    return false;
  }
  // Missing, ambiguous or temporarily inconsistent identity is still a wait
  // condition. Deterministic source normalization will rebind when the
  // evidence becomes authoritative and unique; observation churn must not
  // wake the LLM loop.
  return gates.some((gate) =>
    gate.blockActionGoals && gate.prerequisiteContribution === goal.contribution
  );
}

export function stableMilestoneTaskGoalId(
  parentGlobalGoalId: string,
  contribution: string,
  targetId: string,
): string {
  return ["tg", parentGlobalGoalId, contribution, targetId]
    .map((part) => part.toLowerCase().replace(/[^a-z0-9]+/g, "-").replace(/^-+|-+$/g, ""))
    .filter(Boolean)
    .join("-");
}

export function normalizeTaskGoalStageGateSource(
  patch: TaskGoalPatch,
  worldStateSummary?: Record<string, unknown>,
  goals: Map<string, TaskGoal> = new Map(),
): TaskGoalPatch {
  if (patch.op === "cancel") return patch;
  const existing = goals.get(patch.taskGoalId);
  const kind = patch.op === "create" ? patch.kind : existing?.kind;
  const contribution = patch.op === "create" ? patch.contribution : existing?.contribution;
  if (kind !== "milestone" || contribution !== "suppression_window") return patch;
  const successCriteria = patch.op === "create"
    ? patch.successCriteria
    : patch.changes.successCriteria ?? existing?.successCriteria ?? {};
  const stageGate = recordValue(successCriteria.stageGate);
  if (!stageGate || stageGate.type !== "target_effect") return patch;
  const configuredTargetId = stringValue(stageGate.targetId);
  const configuredTarget = suppressionTargetRecords(worldStateSummary)
    .find((target) => entityIds(target).some((id) => identifiersMatch(id, configuredTargetId)));
  const configuredTargetValid = configuredTarget && isSuppressionTargetCandidate(configuredTarget);
  const targetCandidates = uniqueSuppressionTargetCandidates(worldStateSummary);
  const reboundTarget = configuredTargetValid
    ? configuredTarget
    : targetCandidates.length === 1
      ? targetCandidates[0]
      : undefined;
  const targetId = reboundTarget
    ? preferredTargetId(reboundTarget) ?? configuredTargetId
    : configuredTargetId;
  const platforms = recordArray(worldStateSummary?.platforms);
  const configuredSourceId = stringValue(stageGate.sourceAgentId);
  const configuredSource = platforms.find((platform) => entityIds(platform).includes(configuredSourceId ?? ""));
  let sourceAgentId = configuredSourceId;
  if (!configuredSource || !isElectronicWarfarePlatform(configuredSource)) {
    const candidates = platforms.filter(isElectronicWarfarePlatform);
    if (candidates.length === 1) sourceAgentId = entityIds(candidates[0])[0] ?? sourceAgentId;
  }
  const { maxDistanceMeters: _ignoredDistance, ...engineEffectGate } = stageGate;
  const normalizedStageGate = {
    ...engineEffectGate,
    targetId,
    ...(reboundTarget ? { targetRole: "fire_control_radar" } : {}),
    sourceAgentId,
    eventTypes: [],
    acceptedEffects: ["scan_inactive"],
  };
  if (JSON.stringify(normalizedStageGate) === JSON.stringify(stageGate)) return patch;
  const normalizedSuccessCriteria = {
    ...successCriteria,
    stageGate: normalizedStageGate,
  };
  return patch.op === "create"
    ? { ...patch, successCriteria: normalizedSuccessCriteria }
    : {
        ...patch,
        changes: {
          ...patch.changes,
          successCriteria: normalizedSuccessCriteria,
        },
      };
}

export function suppressionStageGateBindingIssue(
  stageGateValue: unknown,
  worldStateSummary?: Record<string, unknown>,
): SuppressionStageGateBindingIssue | undefined {
  const stageGate = recordValue(stageGateValue);
  if (!stageGate || stageGate.type !== "target_effect") return undefined;
  const declaredRole = normalize(stageGate.targetRole);
  if (declaredRole && declaredRole !== "fire_control_radar") {
    return {
      code: "suppression_declared_role_invalid",
      reason: `suppression stage gate declares targetRole ${declaredRole}; expected fire_control_radar`,
      targetId: stringValue(stageGate.targetId),
      actualTargetRole: declaredRole,
    };
  }
  const targetId = stringValue(stageGate.targetId);
  if (!targetId || !worldStateSummary) return undefined;
  const records = suppressionTargetRecords(worldStateSummary);
  if (records.length === 0) return undefined;
  const targetRecords = records.filter((target) =>
    entityIds(target).some((id) => identifiersMatch(id, targetId))
  );
  if (targetRecords.length === 0) {
    return {
      code: "suppression_target_unresolved",
      reason: `suppression target ${targetId} is not present in the faction evidence view`,
      targetId,
    };
  }
  const target = targetRecords.find((record) => normalize(record.targetRole) === "fire_control_radar") ?? targetRecords[0];
  const actualTargetRole = normalize(target.targetRole);
  if (actualTargetRole !== "fire_control_radar") {
    return {
      code: "suppression_target_role_mismatch",
      reason: `suppression target ${targetId} is classified as ${actualTargetRole || "unknown"}; expected fire_control_radar`,
      targetId,
      actualTargetRole: actualTargetRole || undefined,
    };
  }
  const identityStatus = normalize(target.identityStatus);
  if (identityStatus && identityStatus !== "resolved") {
    return {
      code: "suppression_target_identity_unresolved",
      reason: `suppression target ${targetId} identity is ${identityStatus}; expected resolved`,
      targetId,
      actualTargetRole,
    };
  }
  const affiliation = normalize(target.affiliation);
  if (affiliation && affiliation !== "opposing") {
    return {
      code: "suppression_target_affiliation_invalid",
      reason: `suppression target ${targetId} affiliation is ${affiliation}; expected opposing`,
      targetId,
      actualTargetRole,
    };
  }
  return undefined;
}

export function taskGoalStageGateBlocker(
  goal: Pick<TaskGoal, "kind" | "parentGlobalGoalId">,
  goals: Map<string, TaskGoal>,
  gates: TaskGoalStageGate[],
): TaskGoalStageGateBlocker | undefined {
  if ((goal.kind ?? "action") !== "action") return undefined;
  for (const gate of gates) {
    if (!gate.blockActionGoals) continue;
    const prerequisites = goalsForGate(goals, goal.parentGlobalGoalId, gate);
    const succeeded = prerequisites.find((candidate) => candidate.state === "succeeded");
    if (succeeded) continue;
    const prerequisite = prerequisites[0];
    return {
      gateId: gate.id,
      prerequisiteContribution: gate.prerequisiteContribution,
      prerequisiteTaskGoalId: prerequisite?.taskGoalId,
      reason: prerequisite
        ? `stage gate ${gate.id} is waiting for ${prerequisite.taskGoalId} to succeed (current state: ${prerequisite.state})`
        : `stage gate ${gate.id} requires a milestone with contribution ${gate.prerequisiteContribution}`,
    };
  }
  return undefined;
}

export function milestoneStageGateEvidence(
  goal: TaskGoal,
  input: {
    worldStateSummary?: Record<string, unknown>;
    recentEvents?: Array<Record<string, unknown>>;
  },
): { configured: boolean; satisfied: boolean; reason: string; evidenceRefs: string[] } {
  const raw = recordValue(goal.successCriteria.stageGate);
  if (!raw) {
    return { configured: false, satisfied: false, reason: "milestone has no structured stageGate criterion", evidenceRefs: [] };
  }
  if (raw.type !== "target_effect") {
    return { configured: true, satisfied: false, reason: "stageGate criterion type must be target_effect", evidenceRefs: [] };
  }
  const targetId = stringValue(raw.targetId);
  const sourceAgentId = stringValue(raw.sourceAgentId);
  const targetRole = stringValue(raw.targetRole);
  const eventTypes = stringArray(raw.eventTypes).map(normalize);
  const acceptedEffects = stringArray(raw.acceptedEffects).map(normalize);
  const maxDistanceMeters = positiveNumber(raw.maxDistanceMeters);
  if (!targetId || !sourceAgentId || (eventTypes.length === 0 && acceptedEffects.length === 0)) {
    return {
      configured: true,
      satisfied: false,
      reason: "stageGate criterion requires targetId, sourceAgentId and eventTypes or acceptedEffects",
      evidenceRefs: [],
    };
  }

  const events = input.recentEvents ?? [];
  for (const event of events) {
    if (goal.contribution === "suppression_window") continue;
    if (!recordMatchesTarget(event, targetId)) continue;
    if (sourceAgentId && !recordMatchesSource(event, sourceAgentId)) continue;
    if (targetRole && stringValue(event.targetRole) && normalize(event.targetRole) !== normalize(targetRole)) continue;
    const eventType = normalize(event.type ?? event.eventType);
    const effects = candidateEffects(event);
    const effectMatched = acceptedEffects.length > 0 &&
      effects.some((effect) => acceptedEffects.includes(effect));
    const distance = finiteNumber(event.latestDistance ?? event.distance) ??
      stageGateDistanceFromWorld(input.worldStateSummary, sourceAgentId, targetId, event);
    const eventMatched = eventTypes.length > 0 && eventTypes.includes(eventType) &&
      (maxDistanceMeters === undefined || (distance !== undefined && distance <= maxDistanceMeters));
    if (eventMatched || effectMatched) {
      return {
        configured: true,
        satisfied: true,
        reason: `stage gate evidence matched target ${targetId}: ${eventType || effects[0]}`,
        evidenceRefs: eventRefs(event),
      };
    }
  }

  for (const target of recordArray(input.worldStateSummary?.targets)) {
    if (!recordMatchesTarget(target, targetId)) continue;
    if (targetRole && stringValue(target.targetRole) && normalize(target.targetRole) !== normalize(targetRole)) continue;
    const effects = candidateEffects(target);
    const effectMatched = acceptedEffects.some((effect) => effects.includes(effect));
    if (goal.contribution === "suppression_window" && radarIsExplicitlyNeutralized(target)) {
      return {
        configured: true,
        satisfied: true,
        reason: `suppression gate target ${targetId} is explicitly neutralized by engine state`,
        evidenceRefs: [`target:${targetId}`],
      };
    }
    if (goal.contribution === "suppression_window" &&
        !engineSuppressionStateMatches(target, sourceAgentId, acceptedEffects)) {
      continue;
    }
    if (effectMatched) {
      return {
        configured: true,
        satisfied: true,
        reason: `stage gate target state matched ${targetId}: ${effects.find((effect) => acceptedEffects.includes(effect))}`,
        evidenceRefs: [`target:${targetId}`],
      };
    }
  }
  return {
    configured: true,
    satisfied: false,
    reason: `waiting for configured effect evidence on target ${targetId}`,
    evidenceRefs: [],
  };
}

function radarIsExplicitlyNeutralized(record: Record<string, unknown>): boolean {
  const role = normalize(record.targetRole);
  if (role && role !== "fire_control_radar") return false;
  return candidateEffects(record).some((effect) =>
    ["destroyed", "disabled", "invalid", "removed", "target_destroyed", "target_disabled"]
      .includes(effect)
  );
}

function engineSuppressionStateMatches(
  record: Record<string, unknown>,
  sourceAgentId: string,
  acceptedEffects: string[],
): boolean {
  if (record.ewSuppressed !== true || normalize(record.radarScanState) !== "sleep") return false;
  const effectSourceAgentId = stringValue(
    record.effectSourceAgentId ?? record.suppressionSourceAgentId,
  );
  if (!effectSourceAgentId || normalize(effectSourceAgentId) !== normalize(sourceAgentId)) return false;
  return candidateEffects(record).some((effect) => acceptedEffects.includes(effect));
}

function goalsForGate(
  goals: Map<string, TaskGoal>,
  parentGlobalGoalId: string,
  gate: TaskGoalStageGate,
): TaskGoal[] {
  return Array.from(goals.values()).filter((candidate) =>
    candidate.parentGlobalGoalId === parentGlobalGoalId &&
    candidate.kind === "milestone" &&
    candidate.contribution === gate.prerequisiteContribution &&
    candidate.state !== "cancelled",
  );
}

function recordMatchesTarget(record: Record<string, unknown>, targetId: string): boolean {
  const candidates = [record.targetId, record.canonicalTargetId, record.entityId, record.id]
    .map(stringValue)
    .filter((value): value is string => Boolean(value));
  return candidates.some((candidate) => candidate === targetId || normalize(candidate) === normalize(targetId));
}

function recordMatchesSource(record: Record<string, unknown>, sourceAgentId: string): boolean {
  return [record.sourceAgentId, record.detectedBy, record.sensorId]
    .map(stringValue)
    .filter((value): value is string => Boolean(value))
    .some((candidate) => candidate === sourceAgentId || normalize(candidate) === normalize(sourceAgentId));
}

function stageGateDistanceFromWorld(
  worldStateSummary: Record<string, unknown> | undefined,
  sourceAgentId: string,
  targetId: string,
  event: Record<string, unknown>,
): number | undefined {
  const source = recordArray(worldStateSummary?.platforms)
    .find((candidate) => entityIds(candidate).includes(sourceAgentId));
  const sourceLocation = geographicPoint(source);
  const eventLocation = geographicPoint(event);
  const target = [
    ...recordArray(worldStateSummary?.targets),
    ...recordArray(worldStateSummary?.tracks),
  ].find((candidate) => entityIds(candidate).includes(targetId));
  const targetLocation = eventLocation ?? geographicPoint(target);
  if (!sourceLocation || !targetLocation) return undefined;
  return geographicDistanceMeters(sourceLocation, targetLocation);
}

function geographicPoint(record: Record<string, unknown> | undefined): { lon: number; lat: number } | undefined {
  if (!record) return undefined;
  const nested = recordValue(
    record.position ?? record.location ?? record.latestLocation ?? record.targetLocation,
  );
  const lon = finiteNumber(nested?.lon ?? record.lon);
  const lat = finiteNumber(nested?.lat ?? record.lat);
  return lon !== undefined && lat !== undefined && isUsableGeographicCoordinate(lon, lat)
    ? { lon, lat }
    : undefined;
}

function entityIds(record: Record<string, unknown>): string[] {
  return uniqueStrings([
    record.id,
    record.agentId,
    record.instanceId,
    record.platformId,
    record.targetId,
    record.canonicalTargetId,
    record.semanticId,
    record.entityId,
  ].map(stringValue).filter((value): value is string => Boolean(value)));
}

function suppressionTargetRecords(
  worldStateSummary?: Record<string, unknown>,
): Array<Record<string, unknown>> {
  const targets = recordArray(worldStateSummary?.targets);
  return targets.length > 0 ? targets : recordArray(worldStateSummary?.tracks);
}

function uniqueSuppressionTargetCandidates(
  worldStateSummary?: Record<string, unknown>,
): Array<Record<string, unknown>> {
  const candidates = new Map<string, Record<string, unknown>>();
  for (const target of suppressionTargetRecords(worldStateSummary)) {
    if (!isSuppressionTargetCandidate(target)) continue;
    const targetId = preferredTargetId(target);
    if (targetId) candidates.set(normalize(targetId), target);
  }
  return [...candidates.values()];
}

function isSuppressionTargetCandidate(target: Record<string, unknown>): boolean {
  if (normalize(target.targetRole) !== "fire_control_radar") return false;
  const identityStatus = normalize(target.identityStatus);
  if (identityStatus && identityStatus !== "resolved") return false;
  const affiliation = normalize(target.affiliation);
  if (affiliation && affiliation !== "opposing") return false;
  return Boolean(preferredTargetId(target));
}

function preferredTargetId(target: Record<string, unknown>): string | undefined {
  return [
    target.targetId,
    target.canonicalTargetId,
    target.entityId,
    target.instanceId,
    target.id,
    target.semanticId,
  ].map(stringValue).find((value): value is string => Boolean(value));
}

function identifiersMatch(left: string, right: string | undefined): boolean {
  return Boolean(right) && (left === right || normalize(left) === normalize(right));
}

function isElectronicWarfarePlatform(platform: Record<string, unknown>): boolean {
  const signature = [
    platform.type,
    platform.agentType,
    platform.entityType,
    platform.label,
    platform.displayName,
    platform.name,
    ...unknownArray(platform.semanticTags),
  ].map((value) => String(value ?? "").toLowerCase()).join(" ");
  return /electronic.?warfare|(?:^|[^a-z])ew(?:[^a-z]|$)|ew.?uav|red.?ew|电子战|干扰|(?:^|[^a-z])awg(?:[^a-z]|$)/i.test(signature);
}

function candidateEffects(record: Record<string, unknown>): string[] {
  return uniqueStrings([
    record.effect,
    record.effectState,
    record.targetEffect,
    record.status,
    record.state,
    record.result,
  ].map(normalize).filter(Boolean));
}

function eventRefs(event: Record<string, unknown>): string[] {
  return uniqueStrings([
    event.eventId,
    event.id,
    event.lastEventId,
    ...unknownArray(event.recentEventIds),
  ].map(stringValue).filter((value): value is string => Boolean(value)));
}

function recordValue(value: unknown): Record<string, unknown> | undefined {
  return value && typeof value === "object" && !Array.isArray(value)
    ? value as Record<string, unknown>
    : undefined;
}

function recordArray(value: unknown): Array<Record<string, unknown>> {
  return Array.isArray(value) ? value.map(recordValue).filter((entry): entry is Record<string, unknown> => Boolean(entry)) : [];
}

function unknownArray(value: unknown): unknown[] {
  return Array.isArray(value) ? value : [];
}

function stringArray(value: unknown): string[] {
  return unknownArray(value).map(stringValue).filter((entry): entry is string => Boolean(entry));
}

function stringValue(value: unknown): string | undefined {
  if (typeof value === "string" && value.trim()) return value.trim();
  if (typeof value === "number" && Number.isFinite(value)) return String(value);
  return undefined;
}

function normalize(value: unknown): string {
  return stringValue(value)?.toLowerCase().replace(/[\s-]+/g, "_") ?? "";
}

function finiteNumber(value: unknown): number | undefined {
  const parsed = typeof value === "number" ? value : typeof value === "string" ? Number(value) : Number.NaN;
  return Number.isFinite(parsed) ? parsed : undefined;
}

function positiveNumber(value: unknown): number | undefined {
  const parsed = finiteNumber(value);
  return parsed !== undefined && parsed > 0 ? parsed : undefined;
}

function uniqueStrings(values: string[]): string[] {
  return [...new Set(values)];
}
