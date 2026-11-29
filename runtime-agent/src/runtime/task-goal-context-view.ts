import type { RuntimeSnapshot } from "../schemas/runtime.js";
import type { AgentRunRecord } from "../agents/agent-run-record.js";
import type { TaskGoal } from "./task-goal-types.js";
import { projectCurrentTargets } from "./current-target-view.js";

const TERMINAL_TASK_GOAL_STATES = new Set(["succeeded", "cancelled"]);
const URGENT_TASK_GOAL_STATES = new Set([
  "failed",
  "replan_required",
  "manual_required",
  "replanning",
  "blocked",
  "executing",
  "waiting_engine_ack",
  "waiting_launch_confirmation",
  "waiting_projectile_outcome",
  "waiting_engine_feedback",
  "feedback_received",
  "dispatch_planned",
  "ready_to_dispatch",
]);

export function buildTaskGoalWorldStateSummary(
  snapshot: RuntimeSnapshot,
  options: { priorityTargetIds?: readonly string[] } = {},
): Record<string, unknown> {
  const entitySemantics = snapshot.platforms.map(summarizeEntitySemantic);
  const allTargets = prioritizeTargets(
    aggregateTargetObservations(snapshot.targets),
    options.priorityTargetIds ?? [],
  );
  const terminalTargets = allTargets
    .filter(isTerminalTargetEvidence)
    .sort((left, right) =>
      operationalTargetRolePriority(right.targetRole) - operationalTargetRolePriority(left.targetRole) ||
      Number(right.lastUpdateTick ?? 0) - Number(left.lastUpdateTick ?? 0)
    )
    .slice(0, 8);
  const terminalTargetIds = targetIdentitySet(terminalTargets);
  const targets = allTargets.filter((target) => !isTerminalTargetEvidence(target));
  const currentTargets = projectCurrentTargets({
    targets: snapshot.targets,
    tracks: snapshot.tracks,
    terminalTargets,
    recentEvents: snapshot.recentEvents,
  });
  return {
    recordSig: snapshot.recordSig,
    simTime: snapshot.simTime,
    health: snapshot.health,
    counts: {
      platforms: snapshot.platforms.length,
      targets: snapshot.targets.length,
      tracks: snapshot.tracks.length,
      formations: snapshot.formations.length,
      resourceState: snapshot.resourceState.length,
      commandAcks: snapshot.commandAcks.length,
    },
    entitySemantics,
    platforms: [...snapshot.platforms]
      .sort(compareOperationalPlatforms)
      .slice(0, 15)
      .map(summarizePlatform),
    targets: targets.slice(0, 12),
    currentTargets: currentTargets.slice(0, 12),
    terminalTargets,
    tracks: [...snapshot.tracks]
      .filter((track) => !targetIdentifiers(track).some((id) => terminalTargetIds.has(id)))
      .sort(compareOperationalTracks)
      .slice(0, 12)
      .map(summarizeTrack),
    resourceState: snapshot.resourceState.slice(0, 12).map(summarizeResourceState),
    commandAcks: snapshot.commandAcks.slice(-8).map(summarizeCommandAck),
  };
}

/**
 * Deterministic stage-gate evidence must not depend on prompt-size limits.
 * This view keeps every faction-visible entity while removing raw action and
 * sensing payloads that are irrelevant to milestone evaluation.
 */
export function buildTaskGoalStageGateEvidenceState(
  snapshot: RuntimeSnapshot,
): Record<string, unknown> {
  const targets = aggregateTargetObservations(snapshot.targets);
  return {
    recordSig: snapshot.recordSig,
    simTime: snapshot.simTime,
    platforms: snapshot.platforms.map(summarizePlatform),
    targets,
    tracks: snapshot.tracks.map(summarizeTrack),
    currentTargets: projectCurrentTargets({
      targets,
      tracks: snapshot.tracks,
      recentEvents: snapshot.recentEvents,
    }),
  };
}

export function compactTaskGoalRecentEvents(
  events: unknown[],
  maxGroups = 8,
): Array<Record<string, unknown>> {
  const groups = new Map<string, EventGroup>();
  for (const event of events) {
    const summary = summarizeEvent(event);
    const key = eventGroupKey(summary);
    const existing = groups.get(key);
    if (existing) {
      existing.count += 1;
      existing.last = summary;
      existing.eventIds.push(String(summary.eventId ?? summary.id ?? ""));
      continue;
    }
    groups.set(key, {
      count: 1,
      first: summary,
      last: summary,
      eventIds: [String(summary.eventId ?? summary.id ?? "")],
    });
  }
  return Array.from(groups.values())
    .sort((left, right) => eventSortValue(right.last) - eventSortValue(left.last))
    .slice(0, maxGroups)
    .map((group) => compactEventGroup(group));
}

export function compactTaskGoalsForAgentLoop(
  goals: TaskGoal[],
  maxGoals = 16,
): TaskGoal[] {
  const supersededIds = new Set(goals
    .map((goal) => goal.supersedesTaskGoalId)
    .filter((value): value is string => Boolean(value)));
  return goals
    .filter((goal) => goal.kind === "milestone" || !supersededIds.has(goal.taskGoalId))
    .sort((left, right) => {
      const priorityDelta = taskGoalPromptPriority(right) - taskGoalPromptPriority(left);
      if (priorityDelta !== 0) return priorityDelta;
      return right.updatedAtTick - left.updatedAtTick;
    })
    .slice(0, maxGoals);
}

/**
 * Keep the failed/blocked goal and its local graph neighbourhood ahead of the
 * general priority list. A replan prompt must never lose the physical attempt
 * that caused the wake-up merely because several other goals are also urgent.
 */
export function selectTaskGoalsForAgentLoop(
  goals: TaskGoal[],
  trigger: AgentRunRecord["trigger"],
  maxGoals = 12,
): TaskGoal[] {
  const selected: TaskGoal[] = [];
  const seen = new Set<string>();
  const add = (goal: TaskGoal | undefined) => {
    if (!goal || seen.has(goal.taskGoalId) || selected.length >= maxGoals) return;
    seen.add(goal.taskGoalId);
    selected.push(goal);
  };
  const byId = new Map(goals.map((goal) => [goal.taskGoalId, goal]));
  const triggered = isTaskGoalTrigger(trigger) ? byId.get(trigger.id) : undefined;

  add(triggered);
  add(triggered?.parentTaskGoalId ? byId.get(triggered.parentTaskGoalId) : undefined);
  add(triggered?.supersedesTaskGoalId ? byId.get(triggered.supersedesTaskGoalId) : undefined);
  for (const dependencyId of triggered?.dependsOn ?? []) add(byId.get(dependencyId));
  if (triggered) {
    for (const goal of goals) {
      if (
        goal.parentTaskGoalId === triggered.parentTaskGoalId ||
        goal.parentTaskGoalId === triggered.taskGoalId ||
        goal.supersedesTaskGoalId === triggered.taskGoalId
      ) add(goal);
    }
  }
  for (const goal of compactTaskGoalsForAgentLoop(goals, maxGoals)) add(goal);
  return selected;
}

export type TaskGoalAgentContextHint = {
  agentId?: string;
  promptBody?: string;
};

export type TaskGoalContextScopeOptions = {
  trigger?: AgentRunRecord["trigger"];
  taskGoals?: TaskGoal[];
};

type TaskGoalContextRole =
  | "observe_fire"
  | "plan_suppression"
  | "assign_resources"
  | "build_commands"
  | "review_dispatch"
  | "default";

export function scopeTaskGoalWorldStateForAgent(
  summary: Record<string, unknown> | undefined,
  agent: TaskGoalAgentContextHint,
  options: TaskGoalContextScopeOptions = {},
): Record<string, unknown> | undefined {
  if (!summary) return undefined;
  const role = taskGoalContextRole(agent);
  const scope = buildTaskGoalTriggerScope(options);

  if (role === "default") {
    return boundedDefaultWorldState(summary, scope);
  }

  const terminalTargetIds = targetIdentitySet([
    ...recordArray(summary.targets).filter(isTerminalTargetEvidence),
    ...recordArray(summary.terminalTargets),
  ]);
  const platforms = recordArray(summary.platforms)
    .filter((platform) => platformMatchesRole(platform, role))
    .sort((left, right) => recordScopeScore(right, scope) - recordScopeScore(left, scope))
    .filter((platform, index, array) =>
      role === "assign_resources" || keepScopedOrFallback(platform, index, array, scope),
    )
    .slice(0, platformLimitForRole(role, scope))
    .map((platform) => platformForRole(platform, role));
  const targets = recordArray(summary.targets)
    .filter((target) => targetMatchesRole(target, role))
    .sort((left, right) => recordScopeScore(right, scope) - recordScopeScore(left, scope))
    .filter((target, index, array) => keepScopedOrFallback(target, index, array, scope))
    .slice(0, targetLimitForRole(role, scope))
    .map(targetForRole);
  const tracks = dedupeTargetRecords(recordArray(summary.tracks), scope)
    .filter((track) => !targetIdentifiers(track).some((id) => terminalTargetIds.has(id)))
    .filter((track) => targetMatchesRole(track, role))
    .sort((left, right) => recordScopeScore(right, scope) - recordScopeScore(left, scope))
    .filter((track, index, array) => keepScopedOrFallback(track, index, array, scope))
    .slice(0, targetLimitForRole(role, scope))
    .map(targetForRole);
  const resourceState = recordArray(summary.resourceState)
    .filter((resource) => resourceMatchesRole(resource, role))
    .sort((left, right) => recordScopeScore(right, scope) - recordScopeScore(left, scope))
    .filter((resource, index, array) => keepScopedOrFallback(resource, index, array, scope))
    .slice(0, resourceLimitForRole(role, scope))
    .map(resourceForRole);
  const commandAcks = recordArray(summary.commandAcks)
    .filter((ack) => commandAckMatchesRole(ack, role))
    .sort((left, right) => recordScopeScore(right, scope) - recordScopeScore(left, scope))
    .filter((ack, index, array) => keepScopedOrFallback(ack, index, array, scope))
    .slice(0, commandAckLimitForRole(role, scope))
    .map(commandAckForRole);
  const terminalTargets = prioritizeScopedRecords(
    dedupeTargetRecords(recordArray(summary.terminalTargets), scope),
    scope,
  ).slice(0, scope.active ? 4 : 8);
  const currentTargets = projectCurrentTargets({ targets, tracks, terminalTargets });

  return pickDefined({
    recordSig: summary.recordSig,
    tickId: summary.tickId,
    simTime: summary.simTime,
    health: summary.health,
    closureEvidence: summary.closureEvidence,
    viewRole: role,
    counts: {
      platforms: platforms.length,
      targets: targets.length,
      tracks: tracks.length,
      currentTargets: currentTargets.length,
      resourceState: resourceState.length,
      commandAcks: commandAcks.length,
    },
    scope: triggerScopeSummary(scope),
    platforms: nonEmptyArray(platforms),
    targets: nonEmptyArray(targets),
    tracks: nonEmptyArray(tracks),
    currentTargets: nonEmptyArray(currentTargets),
    resourceState: nonEmptyArray(resourceState),
    commandAcks: nonEmptyArray(commandAcks),
    terminalTargets: nonEmptyArray(terminalTargets),
  });
}

export function scopeTaskGoalRecentEventsForAgent(
  events: Array<Record<string, unknown>> | undefined,
  agent: TaskGoalAgentContextHint,
  options: TaskGoalContextScopeOptions = {},
): Array<Record<string, unknown>> | undefined {
  if (!events || events.length === 0) return events;
  const role = taskGoalContextRole(agent);
  const scope = buildTaskGoalTriggerScope(options);
  if (role === "default") {
    const scoped = scope.active
      ? events.filter((event) => recordMatchesScope(event, scope))
      : [];
    return (scoped.length > 0 ? scoped : events).slice(0, scope.active ? 4 : 6);
  }
  const scoped = scope.active
    ? events.filter((event) => recordMatchesScope(event, scope))
    : [];
  const roleFiltered = events.filter((event) => eventMatchesRole(event, role));
  const selected = scoped.length > 0 ? scoped : roleFiltered;
  const limit = scope.active ? 4 : 6;
  return selected.length > 0
    ? selected.slice(0, Math.min(selected.length, limit))
    : events.slice(0, Math.min(events.length, 4));
}

type EventGroup = {
  count: number;
  first: Record<string, unknown>;
  last: Record<string, unknown>;
  eventIds: string[];
};

type TaskGoalTriggerScope = {
  active: boolean;
  ids: Set<string>;
  triggerEntityIds: string[];
  taskGoalIds: string[];
};

function summarizePlatform(platform: Record<string, unknown>): Record<string, unknown> {
  return pickDefined({
    id: platform.id,
    agentId: platform.agentId,
    label: platform.label,
    displayName: platform.displayName,
    agentName: platform.agentName,
    agentNameI18n: platform.agentNameI18n,
    agentInstanceId: platform.agentInstanceId ?? platform.agentInstId,
    iffcode: platform.iffcode,
    side: platform.side ?? platform.group,
    status: platform.status,
    speed: platform.speed,
    heading: platform.heading,
    missionPhase: platform.missionPhase ?? platform.mission_phase,
    payloadType: platform.payloadType,
    fireBombsRemaining: platform.fireBombsRemaining,
    carrierAircraftId: platform.carrierAircraftId,
    runtimeActionCount: platform.runtimeActionCount,
    sensingInfoCount: platform.sensingInfoCount,
    position: platform.position ?? platform.location,
    entitySignature: platform.entitySignature,
    agentKeyword: platform.agentKeyword,
    targetAliases: trimArray(platform.targetAliases, 4),
    sensing: summarizeSensing(platform.sensingDomains),
  });
}

function summarizeEntitySemantic(entity: Record<string, unknown>): Record<string, unknown> {
  return pickDefined({
    id: entity.id ?? entity.agentId,
    agentId: entity.agentId ?? entity.id,
    semanticId: entity.semanticId,
    entitySignature: entity.entitySignature,
    agentInstanceId: entity.agentInstanceId ?? entity.agentInstId,
    label: entity.label,
    displayName: entity.displayName,
    agentName: entity.agentName,
    agentNameI18n: entity.agentNameI18n,
    agentKeyword: entity.agentKeyword,
    type: entity.type ?? entity.kind,
    iffcode: entity.iffcode,
    side: entity.side ?? entity.group,
  });
}

function summarizeTarget(target: Record<string, unknown>): Record<string, unknown> {
  return pickDefined({
    id: target.id,
    targetId: target.targetId,
    canonicalTargetId: target.canonicalTargetId,
    semanticId: target.semanticId,
    fireSourceId: target.fireSourceId ?? target.canonicalTargetId ?? target.semanticId,
    targetAliases: trimArray(target.targetAliases, 4),
    targetName: target.targetName,
    targetType: target.targetType,
    targetRole: target.targetRole,
    semanticTags: trimArray(target.semanticTags, 8),
    identityStatus: target.identityStatus,
    identitySource: target.identitySource,
    identityRevision: target.identityRevision,
    affiliation: target.affiliation,
    discoveryStatus: target.discoveryStatus,
    type: target.type,
    status: target.status,
    ewSuppressed: target.ewSuppressed,
    radarScanState: target.radarScanState,
    suppressionSourceAgentId: target.suppressionSourceAgentId,
    effectState: target.effectState,
    effectSourceAgentId: target.effectSourceAgentId,
    effect: target.effect,
    effectReason: target.effectReason,
    engineStatus: target.engineStatus,
    confidence: target.confidence,
    remainingBombs: target.remainingBombs,
    requiredBombs: target.requiredBombs,
    sourceAgentId: target.sourceAgentId,
    detectedBy: target.detectedBy,
    lastUpdateTick: target.lastUpdateTick,
    observedAt: target.observedAt,
    location: target.location ?? target.position,
  });
}

function aggregateTargetObservations(
  targets: Array<Record<string, unknown>>,
): Array<Record<string, unknown>> {
  const aggregated = new Map<string, Record<string, unknown>>();
  const anonymous: Array<Record<string, unknown>> = [];
  for (const target of targets) {
    const summary = summarizeTarget(target);
    const key = targetIdentity(summary);
    if (!key) {
      anonymous.push(summary);
      continue;
    }
    const existing = aggregated.get(key);
    if (!existing) {
      aggregated.set(key, {
        ...summary,
        observationSourceAgentIds: observationSourceIds(summary),
      });
      continue;
    }
    const preferIncoming = targetEvidenceScore(summary) >= targetEvidenceScore(existing);
    const merged = preferIncoming
      ? { ...existing, ...summary }
      : { ...summary, ...existing };
    merged.observationSourceAgentIds = uniqueStrings([
      ...stringArray(existing.observationSourceAgentIds),
      ...observationSourceIds(summary),
    ]);
    if (existing.ewSuppressed === true || summary.ewSuppressed === true) {
      merged.ewSuppressed = true;
    }
    aggregated.set(key, merged);
  }
  return [...aggregated.values(), ...anonymous];
}

function prioritizeTargets(
  targets: Array<Record<string, unknown>>,
  priorityTargetIds: readonly string[],
): Array<Record<string, unknown>> {
  if (priorityTargetIds.length === 0) return targets;
  const priority = new Set(priorityTargetIds.map(normalizeIdentifier).filter(Boolean));
  return targets
    .map((target, index) => ({ target, index }))
    .sort((left, right) => {
      const rightPriority = Number(targetIdentifiers(right.target).some((id) => priority.has(id)));
      const leftPriority = Number(targetIdentifiers(left.target).some((id) => priority.has(id)));
      return rightPriority - leftPriority || left.index - right.index;
    })
    .map(({ target }) => target);
}

function targetIdentity(target: Record<string, unknown>): string | undefined {
  return targetIdentifiers(target)[0];
}

function targetIdentifiers(target: Record<string, unknown>): string[] {
  return uniqueStrings([
    target.targetId,
    target.canonicalTargetId,
    target.semanticId,
    target.id,
  ].map(stringValue).filter((value): value is string => Boolean(value)))
    .map(normalizeIdentifier)
    .filter(Boolean);
}

function observationSourceIds(target: Record<string, unknown>): string[] {
  return uniqueStrings([
    target.sourceAgentId,
    target.detectedBy,
  ].map(stringValue).filter((value): value is string => Boolean(value)));
}

function targetEvidenceScore(target: Record<string, unknown>): number {
  let score = 0;
  if (target.ewSuppressed === true) score += 1_000_000_000_000_000;
  if (stringValue(target.effectState)) score += 100_000_000_000_000;
  if (stringValue(target.effectSourceAgentId ?? target.suppressionSourceAgentId)) score += 10_000_000_000_000;
  if (target.identityStatus === "resolved") score += 1_000_000_000_000;
  score += finiteNumber(target.lastUpdateTick) ?? finiteNumber(target.observedAt) ?? 0;
  return score;
}

function isTerminalTargetEvidence(target: Record<string, unknown>): boolean {
  return [
    target.discoveryStatus,
    target.engineStatus,
    target.effectState,
    target.effect,
    target.status,
    target.state,
  ].map((value) => String(value ?? "").trim().toLowerCase())
    .some((value) => ["terminal", "removed", "destroyed", "disabled", "invalid", "dead"]
      .some((terminal) => value === terminal || value.includes(terminal)));
}

function normalizeIdentifier(value: string): string {
  return value.trim().toLowerCase();
}

function summarizeTrack(track: Record<string, unknown>): Record<string, unknown> {
  return pickDefined({
    id: track.id,
    trackId: track.trackId,
    targetId: track.targetId,
    canonicalTargetId: track.canonicalTargetId,
    semanticId: track.semanticId,
    sourceAgentId: track.sourceAgentId,
    sourceName: track.sourceName,
    sourceIffcode: track.sourceIffcode,
    targetIffcode: track.targetIffcode,
    targetName: track.targetName,
    targetType: track.targetType,
    targetRole: track.targetRole,
    semanticTags: trimArray(track.semanticTags, 8),
    identityStatus: track.identityStatus,
    identitySource: track.identitySource,
    identityRevision: track.identityRevision,
    affiliation: track.affiliation,
    discoveryStatus: track.discoveryStatus,
    status: track.status,
    confirmed: track.confirmed,
    observationCount: track.observationCount,
    distinctTickCount: track.distinctTickCount,
    firstSeenTick: track.firstSeenTick,
    lastSeenTick: track.lastSeenTick,
    provenance: track.provenance,
    confidence: track.confidence,
    location: track.location ?? track.position,
    handleAgentIds: trimArray(track.handleAgentIds, 4),
  });
}

function compareOperationalTracks(
  left: Record<string, unknown>,
  right: Record<string, unknown>,
): number {
  const confirmedDelta = Number(right.confirmed === true) - Number(left.confirmed === true);
  if (confirmedDelta !== 0) return confirmedDelta;
  const opposingDelta = Number(isOperationalOpposingTrack(right)) - Number(isOperationalOpposingTrack(left));
  if (opposingDelta !== 0) return opposingDelta;
  const resolvedDelta = Number(right.identityStatus === "resolved") - Number(left.identityStatus === "resolved");
  if (resolvedDelta !== 0) return resolvedDelta;
  const roleDelta = operationalTargetRolePriority(right.targetRole) - operationalTargetRolePriority(left.targetRole);
  if (roleDelta !== 0) return roleDelta;
  const tickDelta = Number(right.lastSeenTick ?? 0) - Number(left.lastSeenTick ?? 0);
  if (tickDelta !== 0) return tickDelta;
  return String(left.trackId ?? left.id ?? "").localeCompare(String(right.trackId ?? right.id ?? ""));
}

function compareOperationalPlatforms(
  left: Record<string, unknown>,
  right: Record<string, unknown>,
): number {
  const priorityDelta = operationalPlatformPriority(right) - operationalPlatformPriority(left);
  if (priorityDelta !== 0) return priorityDelta;
  return String(left.agentId ?? left.id ?? "").localeCompare(String(right.agentId ?? right.id ?? ""));
}

function operationalPlatformPriority(platform: Record<string, unknown>): number {
  const text = searchableText(platform);
  if (/(electronic[_\s-]*warfare|电子战|\bew\b|uav[_\s-]*1|uav1)/i.test(text)) return 100;
  if (/(tower|塔台|command|指挥|early[_\s-]*warning|预警)/i.test(text)) return 90;
  if (/(strike[_\s-]*platform|j16|uav[_\s-]*[234]|攻击无人机)/i.test(text)) return 70;
  if (/(weapon|missile|bomb|导弹|炸弹|弹药)/i.test(text)) return 10;
  return 50;
}

function operationalTargetRolePriority(value: unknown): number {
  return ({
    fire_control_radar: 70,
    engagement_control: 60,
    short_range_air_defense: 50,
    long_range_launcher: 40,
    airfield_fixed_target: 30,
    incoming_weapon: 20,
    air_defense_support: 10,
    other: 1,
    unknown: 0,
  } as Record<string, number>)[String(value ?? "unknown")] ?? 0;
}

function isOperationalOpposingTrack(track: Record<string, unknown>): boolean {
  const source = String(track.sourceIffcode ?? "").trim().toLowerCase();
  const target = String(track.targetIffcode ?? "").trim().toLowerCase();
  return Boolean(source && target && source !== target && !isNeutralIff(source) && !isNeutralIff(target));
}

function isNeutralIff(value: string): boolean {
  return value === "000000000" || value === "neutral" || value === "unknown" || value === "none";
}

function summarizeResourceState(resource: Record<string, unknown>): Record<string, unknown> {
  return pickDefined({
    id: resource.id,
    resourceId: resource.resourceId,
    agentId: resource.agentId,
    entityId: resource.entityId,
    type: resource.type ?? resource.resourceType,
    status: resource.status ?? resource.state,
    assignedTo: resource.assignedTo,
    boundTo: resource.boundTo,
    targetId: resource.targetId,
    fireSourceId: resource.fireSourceId,
    taskGoalId: resource.taskGoalId,
  });
}

function summarizeCommandAck(ack: Record<string, unknown>): Record<string, unknown> {
  const params = objectRecord(ack.params);
  return pickDefined({
    commandId: ack.commandId,
    status: ack.status,
    handledBy: ack.handledBy,
    action: ack.action,
    agentId: ack.agentId ?? ack.agent_id ?? params.agentId ?? params.agent_id,
    targetId: ack.targetId ?? params.targetId ?? params.target_id,
    fireSourceId: ack.fireSourceId ?? params.fireSourceId ?? params.fire_source_id,
    taskGoalId: ack.taskGoalId ?? params.taskGoalId,
  });
}

function summarizeSensing(value: unknown): Array<Record<string, unknown>> | undefined {
  if (!Array.isArray(value) || value.length === 0) {
    return undefined;
  }
  return value.slice(0, 3).map((entry) => {
    const record = objectRecord(entry);
    return pickDefined({
      id: record.id,
      label: record.label,
      type: record.type,
      rangeMeters: record.rangeMeters ?? record.radius,
      usage: record.usage,
      passive: record.passive,
      sensorCorePlugin: record.sensorCorePlugin,
    });
  });
}

function summarizeEvent(value: unknown): Record<string, unknown> {
  const event = objectRecord(value);
  const payload = objectRecord(event.payload);
  const target = objectRecord(event.target ?? payload.target);
  const source = objectRecord(event.source);
  return pickDefined({
    eventId: event.eventId ?? event.id ?? payload.eventId,
    id: event.id ?? payload.id,
    type: event.type ?? event.eventType ?? payload.type ?? payload.eventType,
    eventType: event.eventType ?? payload.eventType ?? payload.eventTypeName,
    tickId: event.tickId ?? payload.tickId,
    simTime: event.simTime ?? payload.simTime,
    sourceSubsystem: source.subsystem ?? payload.sourceSubsystem,
    sourceAgentId: event.sourceAgentId ?? payload.sourceAgentId ?? payload.source_agent_id,
    detectedBy: event.detectedBy ?? payload.detectedBy ?? payload.detected_by,
    sensorId: event.sensorId ?? payload.sensorId ?? payload.sensor_id,
    targetId: event.targetId ?? event.target_id ?? payload.targetId ?? payload.target_id ?? target.targetId ?? target.id,
    entityId: event.entityId ?? payload.entityId ?? payload.entity_id,
    fireSourceId: event.fireSourceId ?? event.fire_source_id ?? payload.fireSourceId ?? payload.fire_source_id,
    canonicalTargetId: event.canonicalTargetId ?? payload.canonicalTargetId ?? target.canonicalTargetId,
    semanticId: event.semanticId ?? payload.semanticId ?? target.semanticId,
    confidence: event.confidence ?? payload.confidence,
    status: event.status ?? payload.status,
    state: event.state ?? payload.state,
    result: event.result ?? payload.result,
    effect: event.effect ?? payload.effect,
    effectState: event.effectState ?? payload.effectState ?? payload.effect_state,
    effectReason: event.effectReason ?? payload.effectReason ?? payload.effect_reason,
    effectSourceAgentId: event.effectSourceAgentId
      ?? payload.effectSourceAgentId
      ?? payload.effect_source_agent_id,
    engineStatus: event.engineStatus ?? payload.engineStatus ?? payload.engine_status,
    targetEffect: event.targetEffect ?? payload.targetEffect ?? payload.target_effect,
    targetRole: event.targetRole ?? payload.targetRole ?? target.targetRole,
    commandId: event.commandId ?? payload.commandId ?? payload.command_id,
    location: event.location ?? payload.location ?? payload.detectionLocation ?? payload.position,
    sensorLocation: event.sensorLocation ?? payload.sensorLocation,
    distance: event.distance ?? payload.distance,
  });
}

function compactEventGroup(group: EventGroup): Record<string, unknown> {
  const latest = group.last;
  return pickDefined({
    type: latest.type ?? latest.eventType,
    eventType: latest.eventType ?? latest.type,
    count: group.count,
    firstEventId: group.first.eventId ?? group.first.id,
    lastEventId: latest.eventId ?? latest.id,
    recentEventIds: group.eventIds.filter(Boolean).slice(-4),
    firstTickId: group.first.tickId,
    lastTickId: latest.tickId,
    firstSimTime: group.first.simTime,
    lastSimTime: latest.simTime,
    sourceSubsystem: latest.sourceSubsystem,
    sourceAgentId: latest.sourceAgentId,
    detectedBy: latest.detectedBy,
    sensorId: latest.sensorId,
    targetId: latest.targetId,
    entityId: latest.entityId,
    fireSourceId: latest.fireSourceId,
    canonicalTargetId: latest.canonicalTargetId,
    semanticId: latest.semanticId,
    confidence: latest.confidence,
    status: latest.status,
    state: latest.state,
    result: latest.result,
    effect: latest.effect,
    effectState: latest.effectState,
    effectReason: latest.effectReason,
    effectSourceAgentId: latest.effectSourceAgentId,
    engineStatus: latest.engineStatus,
    targetEffect: latest.targetEffect,
    targetRole: latest.targetRole,
    commandId: latest.commandId,
    latestLocation: latest.location,
    latestSensorLocation: latest.sensorLocation,
    latestDistance: latest.distance,
  });
}

function eventGroupKey(event: Record<string, unknown>): string {
  return [
    event.type ?? event.eventType ?? "unknown",
    event.fireSourceId ?? event.canonicalTargetId ?? event.targetId ?? event.entityId ?? "none",
    event.sourceAgentId ?? event.detectedBy ?? event.sensorId ?? "unknown",
  ].map((value) => String(value)).join(":");
}

function eventSortValue(event: Record<string, unknown>): number {
  const tick = Number(event.tickId);
  if (Number.isFinite(tick)) return tick;
  const simTime = Number(event.simTime);
  return Number.isFinite(simTime) ? simTime : 0;
}

function taskGoalPromptPriority(goal: TaskGoal): number {
  if (URGENT_TASK_GOAL_STATES.has(goal.state)) return 30;
  if (!TERMINAL_TASK_GOAL_STATES.has(goal.state)) return 20;
  return 10;
}

function taskGoalContextRole(agent: TaskGoalAgentContextHint): TaskGoalContextRole {
  const text = `${agent.agentId ?? ""}\n${agent.promptBody ?? ""}`.toLowerCase();
  if (text.includes("observe_fire") || text.includes("uav-fire-scene-observer")) {
    return "observe_fire";
  }
  if (text.includes("plan_suppression") || text.includes("fire-suppression-planner")) {
    return "plan_suppression";
  }
  if (text.includes("assign_resources") || text.includes("air-resource-coordinator")) {
    return "assign_resources";
  }
  if (text.includes("build_commands") || text.includes("forest-fire-incident-commander")) {
    return "build_commands";
  }
  if (text.includes("review_dispatch") || text.includes("safety-reviewer")) {
    return "review_dispatch";
  }
  return "default";
}

function buildTaskGoalTriggerScope(
  options: TaskGoalContextScopeOptions,
): TaskGoalTriggerScope {
  const scope: TaskGoalTriggerScope = {
    active: false,
    ids: new Set<string>(),
    triggerEntityIds: [],
    taskGoalIds: [],
  };
  const trigger = options.trigger;
  if (trigger) {
    if (isTaskGoalTrigger(trigger)) {
      addExactIdentifier(scope, trigger.id);
      scope.taskGoalIds.push(trigger.id);
    }
    for (const entityId of trigger.entityIds ?? []) {
      addIdentifier(scope, entityId);
      scope.triggerEntityIds.push(entityId);
    }
    for (const eventId of trigger.eventIds ?? []) {
      addExactIdentifier(scope, eventId);
    }
    for (const semanticKey of trigger.semanticKeys ?? []) {
      addIdentifiersFromString(scope, semanticKey);
    }
    addIdentifiersFromString(scope, trigger.dedupeKey);
  }

  const triggeredGoal = isTaskGoalTrigger(trigger)
    ? options.taskGoals?.find((goal) => goal.taskGoalId === trigger.id)
    : undefined;
  if (triggeredGoal) addIdentifiersFromValue(scope, triggeredGoal);

  const triggerOnlyIds = new Set(scope.ids);
  const triggerOnlyScope: TaskGoalTriggerScope = {
    ...scope,
    active: triggerOnlyIds.size > 0,
    ids: triggerOnlyIds,
  };
  for (const goal of options.taskGoals ?? []) {
    if (!triggerOnlyScope.active || !taskGoalMatchesScope(goal, triggerOnlyScope)) {
      continue;
    }
    if (!scope.taskGoalIds.includes(goal.taskGoalId)) scope.taskGoalIds.push(goal.taskGoalId);
    addIdentifiersFromValue(scope, goal);
  }

  scope.active = scope.ids.size > 0;
  return scope;
}

function isTaskGoalTrigger(
  trigger: AgentRunRecord["trigger"] | undefined,
): trigger is AgentRunRecord["trigger"] & {
  type: "task_goal_failed" | "task_goal_blocked" | "approval_returned";
} {
  return trigger?.type === "task_goal_failed" ||
    trigger?.type === "task_goal_blocked" ||
    trigger?.type === "approval_returned";
}

function boundedDefaultWorldState(
  summary: Record<string, unknown>,
  scope: TaskGoalTriggerScope,
): Record<string, unknown> {
  const targetLimit = scope.active ? 6 : 12;
  const trackLimit = scope.active ? 6 : 12;
  const terminalTargetRecords = dedupeTargetRecords([
    ...recordArray(summary.targets).filter(isTerminalTargetEvidence),
    ...recordArray(summary.terminalTargets),
  ], scope);
  const terminalTargetIds = targetIdentitySet(terminalTargetRecords);
  const targets = prioritizeScopedRecords(
    dedupeTargetRecords(recordArray(summary.targets), scope)
      .filter((target) => !isTerminalTargetEvidence(target)),
    scope,
  ).slice(0, targetLimit);
  const tracks = prioritizeScopedRecords(
    dedupeTargetRecords(recordArray(summary.tracks), scope)
      .filter((track) => !targetIdentifiers(track).some((id) => terminalTargetIds.has(id))),
    scope,
  ).slice(0, trackLimit);
  const platforms = prioritizeScopedRecords(recordArray(summary.platforms), scope)
    .slice(0, scope.active ? 8 : 10);
  const terminalTargets = prioritizeScopedRecords(
    terminalTargetRecords,
    scope,
  ).slice(0, scope.active ? 4 : 8);
  const resourceState = prioritizeScopedRecords(recordArray(summary.resourceState), scope)
    .slice(0, scope.active ? 6 : 8);
  const commandAcks = prioritizeScopedRecords(recordArray(summary.commandAcks), scope)
    .slice(0, scope.active ? 4 : 6);
  const executionFeedback = prioritizeScopedRecords(recordArray(summary.executionFeedback), scope)
    .slice(0, scope.active ? 4 : 8);
  const currentTargets = projectCurrentTargets({ targets, tracks, terminalTargets });
  return pickDefined({
    recordSig: summary.recordSig,
    snapshotRef: summary.snapshotRef,
    tickId: summary.tickId,
    tickTime: summary.tickTime,
    simTime: summary.simTime,
    simulationClockAvailable: summary.simulationClockAvailable,
    health: summary.health,
    closureEvidence: summary.closureEvidence,
    counts: {
      platforms: platforms.length,
      targets: targets.length,
      tracks: tracks.length,
      currentTargets: currentTargets.length,
      terminalTargets: terminalTargets.length,
      resourceState: resourceState.length,
      commandAcks: commandAcks.length,
      executionFeedback: executionFeedback.length,
    },
    scope: triggerScopeSummary(scope),
    platforms: nonEmptyArray(platforms),
    targets: nonEmptyArray(targets),
    tracks: nonEmptyArray(tracks),
    currentTargets: nonEmptyArray(currentTargets),
    terminalTargets: nonEmptyArray(terminalTargets),
    resourceState: nonEmptyArray(resourceState),
    commandAcks: nonEmptyArray(commandAcks),
    executionFeedback: nonEmptyArray(executionFeedback),
    deterministicAssignmentCandidate: summary.deterministicAssignmentCandidate,
  });
}

function targetIdentitySet(records: Array<Record<string, unknown>>): Set<string> {
  return new Set(records.flatMap(targetIdentifiers));
}

function dedupeTargetRecords(
  records: Array<Record<string, unknown>>,
  scope: TaskGoalTriggerScope,
): Array<Record<string, unknown>> {
  const selected = new Map<string, Record<string, unknown>>();
  const anonymous: Array<Record<string, unknown>> = [];
  for (const record of records) {
    const key = targetRecordIdentity(record);
    if (!key) {
      anonymous.push(record);
      continue;
    }
    const current = selected.get(key);
    if (!current || planningRecordEvidenceScore(record, scope) > planningRecordEvidenceScore(current, scope)) {
      selected.set(key, record);
    }
  }
  return [...selected.values(), ...anonymous];
}

function targetRecordIdentity(record: Record<string, unknown>): string | undefined {
  for (const value of [record.targetId, record.canonicalTargetId, record.semanticId, record.fireSourceId]) {
    const id = stringValue(value);
    if (id) return normalizeIdentifier(id);
  }
  return undefined;
}

function prioritizeScopedRecords(
  records: Array<Record<string, unknown>>,
  scope: TaskGoalTriggerScope,
): Array<Record<string, unknown>> {
  return [...records].sort((left, right) =>
    planningRecordEvidenceScore(right, scope) - planningRecordEvidenceScore(left, scope));
}

function planningRecordEvidenceScore(
  record: Record<string, unknown>,
  scope: TaskGoalTriggerScope,
): number {
  let score = recordScopeScore(record, scope) * 1_000_000_000;
  if (record.confirmed === true) score += 100_000_000;
  if (record.identityStatus === "resolved") score += 10_000_000;
  if (record.affiliation === "opposing") score += 1_000_000;
  score += finiteNumber(record.lastSeenTick) ?? finiteNumber(record.lastUpdateTick) ?? 0;
  return score;
}

function triggerScopeSummary(scope: TaskGoalTriggerScope): Record<string, unknown> | undefined {
  if (!scope.active) return undefined;
  return pickDefined({
    entityIds: Array.from(scope.ids).slice(0, 20),
    triggerEntityIds: scope.triggerEntityIds.slice(0, 12),
    taskGoalIds: nonEmptyStrings(scope.taskGoalIds.slice(0, 8)),
  });
}

function keepScopedOrFallback(
  record: Record<string, unknown>,
  _index: number,
  records: Array<Record<string, unknown>>,
  scope: TaskGoalTriggerScope,
): boolean {
  if (!scope.active) return true;
  if (recordMatchesScope(record, scope)) return true;
  return !records.some((candidate) => recordMatchesScope(candidate, scope));
}

function recordMatchesScope(
  record: Record<string, unknown>,
  scope: TaskGoalTriggerScope,
): boolean {
  return recordScopeScore(record, scope) > 0;
}

function recordScopeScore(
  record: Record<string, unknown>,
  scope: TaskGoalTriggerScope,
): number {
  if (!scope.active) return 0;
  const text = collectStringValues(record).join(" ").toLowerCase();
  let score = 0;
  for (const id of scope.ids) {
    if (!id || !text.includes(id)) continue;
    score += id.includes("fire-source") || id.includes("fire_source") ? 12 : 8;
  }
  return score;
}

function taskGoalMatchesScope(goal: TaskGoal, scope: TaskGoalTriggerScope): boolean {
  return recordMatchesScope({
    taskGoalId: goal.taskGoalId,
    objective: goal.objective,
    executorId: goal.executorId,
    executorParams: goal.executorParams,
    preconditions: goal.preconditions,
    successCriteria: goal.successCriteria,
    dependsOn: goal.dependsOn,
  }, scope);
}

function addIdentifiersFromValue(scope: TaskGoalTriggerScope, value: unknown): void {
  for (const text of collectStringValues(value)) {
    addIdentifiersFromString(scope, text);
  }
}

function addIdentifiersFromString(
  scope: TaskGoalTriggerScope,
  value: unknown,
): void {
  if (typeof value !== "string" || value.length === 0) return;
  const patterns = [
    /\b\d{6,}\b/g,
    /\bfire[-_]source[-_][a-z0-9]+\b/gi,
    /\buav[-_][a-z0-9]+\b/gi,
    /\b(?:aircraft|airtanker)[-_][a-z0-9]+\b/gi,
    /\bfire[-_]bomb[-_][a-z0-9]+\b/gi,
    /\bbomb[-_][a-z0-9]+\b/gi,
    /\bpayload[-_][a-z0-9]+\b/gi,
  ];
  for (const pattern of patterns) {
    for (const match of value.matchAll(pattern)) {
      addIdentifier(scope, match[0]);
    }
  }
}

function addIdentifier(scope: TaskGoalTriggerScope, value: unknown): void {
  if (typeof value !== "string" || value.trim().length === 0) return;
  addExactIdentifier(scope, value);
  if (value.includes("-")) {
    addExactIdentifier(scope, value.replaceAll("-", "_"));
  }
  if (value.includes("_")) {
    addExactIdentifier(scope, value.replaceAll("_", "-"));
  }
}

function addExactIdentifier(scope: TaskGoalTriggerScope, value: unknown): void {
  if (typeof value !== "string") return;
  const normalized = value.trim().toLowerCase();
  if (normalized.length === 0) return;
  scope.ids.add(normalized);
}

function platformLimitForRole(role: TaskGoalContextRole, scope: TaskGoalTriggerScope): number {
  if (!scope.active) return 15;
  if (role === "observe_fire" || role === "plan_suppression") return 4;
  if (role === "build_commands") return 6;
  if (role === "assign_resources") return 8;
  return 8;
}

function targetLimitForRole(_role: TaskGoalContextRole, scope: TaskGoalTriggerScope): number {
  return scope.active ? 4 : 12;
}

function resourceLimitForRole(_role: TaskGoalContextRole, scope: TaskGoalTriggerScope): number {
  return scope.active ? 6 : 12;
}

function commandAckLimitForRole(_role: TaskGoalContextRole, scope: TaskGoalTriggerScope): number {
  return scope.active ? 4 : 8;
}

function platformMatchesRole(
  platform: Record<string, unknown>,
  role: TaskGoalContextRole,
): boolean {
  const text = searchableText(platform);
  if (role === "observe_fire" || role === "plan_suppression") {
    return isUav(text) || isFireSource(text);
  }
  if (role === "assign_resources") {
    return isAirtanker(text) || isMunition(text) || isFireSource(text);
  }
  return true;
}

function targetMatchesRole(
  target: Record<string, unknown>,
  _role: TaskGoalContextRole,
): boolean {
  const text = searchableText(target);
  return isFireSource(text) || text.includes("target") || text.includes("track");
}

function resourceMatchesRole(
  resource: Record<string, unknown>,
  role: TaskGoalContextRole,
): boolean {
  if (role !== "assign_resources" && role !== "build_commands" && role !== "review_dispatch") {
    return false;
  }
  const text = searchableText(resource);
  return text.length === 0 || isAirtanker(text) || isMunition(text) || isFireSource(text);
}

function commandAckMatchesRole(
  ack: Record<string, unknown>,
  role: TaskGoalContextRole,
): boolean {
  const action = String(ack.action ?? "").toLowerCase();
  if (role === "observe_fire" || role === "plan_suppression") {
    return action === "newheading" || action.includes("heading");
  }
  if (role === "assign_resources") {
    return action === "newheading" ||
      action.toLowerCase().includes("setaircraftspeedheadingheight") ||
      action.toLowerCase().includes("releasefiresuppressionbomb");
  }
  return true;
}

function eventMatchesRole(
  event: Record<string, unknown>,
  role: TaskGoalContextRole,
): boolean {
  const text = searchableText(event);
  if (role === "observe_fire" || role === "plan_suppression") {
    return isFireSource(text) || text.includes("target_") || text.includes("fire_source");
  }
  if (role === "assign_resources") {
    return isFireSource(text) ||
      text.includes("newheading") ||
      text.includes("setaircraftspeedheadingheight") ||
      text.includes("releasefiresuppressionbomb");
  }
  return true;
}

function platformForRole(
  platform: Record<string, unknown>,
  role: TaskGoalContextRole,
): Record<string, unknown> {
  const includeSensing = role === "observe_fire" || role === "plan_suppression";
  return pickDefined({
    id: platform.id,
    agentId: platform.agentId,
    label: platform.label,
    status: platform.status,
    position: platform.position,
    entitySignature: platform.entitySignature,
    agentKeyword: platform.agentKeyword,
    payloadType: platform.payloadType,
    fireBombsRemaining: platform.fireBombsRemaining,
    carrierAircraftId: platform.carrierAircraftId,
    runtimeActionCount: platform.runtimeActionCount,
    sensingInfoCount: platform.sensingInfoCount,
    sensing: includeSensing ? platform.sensing : undefined,
  });
}

function targetForRole(target: Record<string, unknown>): Record<string, unknown> {
  return pickDefined({
    id: target.id,
    targetId: target.targetId,
    canonicalTargetId: target.canonicalTargetId,
    semanticId: target.semanticId,
    fireSourceId: target.fireSourceId,
    targetType: target.targetType,
    targetName: target.targetName,
    targetRole: target.targetRole,
    semanticTags: trimArray(target.semanticTags, 8),
    identityStatus: target.identityStatus,
    identitySource: target.identitySource,
    identityRevision: target.identityRevision,
    affiliation: target.affiliation,
    discoveryStatus: target.discoveryStatus,
    type: target.type,
    status: target.status,
    ewSuppressed: target.ewSuppressed,
    radarScanState: target.radarScanState,
    suppressionSourceAgentId: target.suppressionSourceAgentId,
    effectState: target.effectState,
    effectSourceAgentId: target.effectSourceAgentId,
    effect: target.effect,
    confidence: target.confidence,
    remainingBombs: target.remainingBombs,
    requiredBombs: target.requiredBombs,
    sourceAgentId: target.sourceAgentId,
    sourceIffcode: target.sourceIffcode,
    targetIffcode: target.targetIffcode,
    confirmed: target.confirmed,
    observationCount: target.observationCount,
    distinctTickCount: target.distinctTickCount,
    firstSeenTick: target.firstSeenTick,
    lastSeenTick: target.lastSeenTick,
    provenance: target.provenance,
    detectedBy: target.detectedBy,
    location: target.location,
  });
}

function resourceForRole(resource: Record<string, unknown>): Record<string, unknown> {
  return pickDefined({
    id: resource.id,
    resourceId: resource.resourceId,
    agentId: resource.agentId,
    entityId: resource.entityId,
    type: resource.type,
    status: resource.status,
    assignedTo: resource.assignedTo,
    boundTo: resource.boundTo,
    targetId: resource.targetId,
    fireSourceId: resource.fireSourceId,
    taskGoalId: resource.taskGoalId,
  });
}

function commandAckForRole(ack: Record<string, unknown>): Record<string, unknown> {
  return pickDefined({
    commandId: ack.commandId,
    status: ack.status,
    action: ack.action,
    agentId: ack.agentId,
    targetId: ack.targetId,
    fireSourceId: ack.fireSourceId,
    taskGoalId: ack.taskGoalId,
  });
}

function searchableText(record: Record<string, unknown>): string {
  return [
    record.id,
    record.agentId,
    record.label,
    record.displayName,
    record.entitySignature,
    record.agentKeyword,
    record.targetId,
    record.canonicalTargetId,
    record.semanticId,
    record.fireSourceId,
    record.targetName,
    record.targetType,
    record.type,
    record.action,
  ].filter((value) => typeof value === "string" && value.length > 0)
    .join(" ")
    .toLowerCase();
}

function collectStringValues(value: unknown, depth = 0): string[] {
  if (depth > 4) return [];
  if (typeof value === "string") return [value];
  if (typeof value === "number" || typeof value === "boolean") return [String(value)];
  if (Array.isArray(value)) {
    return value.flatMap((entry) => collectStringValues(entry, depth + 1));
  }
  if (value && typeof value === "object") {
    return Object.values(value as Record<string, unknown>)
      .flatMap((entry) => collectStringValues(entry, depth + 1));
  }
  return [];
}

function isUav(text: string): boolean {
  return text.includes("uav") ||
    text.includes("observer") ||
    text.includes("evtol") ||
    text.includes("slmh");
}

function isAirtanker(text: string): boolean {
  return text.includes("airtanker") || text.includes("aircraft");
}

function isMunition(text: string): boolean {
  return text.includes("munition") ||
    text.includes("fire-bomb") ||
    text.includes("fire_suppression_bomb") ||
    text.includes("suppression-bomb");
}

function isFireSource(text: string): boolean {
  return text.includes("fire-source") ||
    text.includes("fire_source") ||
    text.includes("fire source");
}

function trimArray(value: unknown, limit: number): unknown[] | undefined {
  if (!Array.isArray(value)) return undefined;
  return value.slice(0, limit);
}

function recordArray(value: unknown): Array<Record<string, unknown>> {
  return Array.isArray(value)
    ? value.map(objectRecord).filter((entry) => Object.keys(entry).length > 0)
    : [];
}

function nonEmptyArray(value: Array<Record<string, unknown>>): Array<Record<string, unknown>> | undefined {
  return value.length > 0 ? value : undefined;
}

function nonEmptyStrings(value: string[]): string[] | undefined {
  return value.length > 0 ? value : undefined;
}

function objectRecord(value: unknown): Record<string, unknown> {
  return value && typeof value === "object" && !Array.isArray(value)
    ? value as Record<string, unknown>
    : {};
}

function pickDefined(value: Record<string, unknown>): Record<string, unknown> {
  return Object.fromEntries(
    Object.entries(value).filter(([, entry]) => entry !== undefined),
  );
}

function stringValue(value: unknown): string | undefined {
  if (typeof value === "string" && value.trim().length > 0) return value.trim();
  if (typeof value === "number" && Number.isFinite(value)) return String(value);
  return undefined;
}

function finiteNumber(value: unknown): number | undefined {
  const parsed = typeof value === "number"
    ? value
    : typeof value === "string"
      ? Number(value)
      : Number.NaN;
  return Number.isFinite(parsed) ? parsed : undefined;
}

function stringArray(value: unknown): string[] {
  return Array.isArray(value)
    ? value.map(stringValue).filter((entry): entry is string => Boolean(entry))
    : [];
}

function uniqueStrings(values: string[]): string[] {
  return [...new Set(values)];
}
