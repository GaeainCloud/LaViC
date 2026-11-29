import type {
  BatchDispatchRequest,
  BatchDispatchResponse,
  ControlPlaneCommand,
  LoadedScenario,
  Proposal,
  ReviewDecision,
  RuntimeSnapshot,
} from "../schemas/runtime.js";
import { hasDomainProfile } from "./domain-config.js";

type Severity = "info" | "warn" | "error";

type Position = {
  lon: number;
  lat: number;
  alt: number;
};

export type OodaTraceDiagnostic = {
  code: string;
  severity: Severity;
  message: string;
  details?: Record<string, unknown>;
};

export type OodaTraceRecord = {
  traceVersion: "v1";
  traceId: string;
  recordSig: string;
  tickId: number;
  simTime: number;
  snapshotRef: string | null;
  workflow: string;
  architecture: string;
  lane?: string;
  status: "completed" | "idle" | "stopped";
  reason?: string;
  snapshot: {
    counts: {
      platforms: number;
      tracks: number;
      targets: number;
      formations: number;
      resourceState: number;
      recentEvents: number;
      commandAcks: number;
    };
    platforms: Array<Record<string, unknown>>;
    targets: Array<Record<string, unknown>>;
    recentEvents: Array<Record<string, unknown>>;
  };
  diagnostics: OodaTraceDiagnostic[];
  agents: Array<Record<string, unknown>>;
  ooda: {
    observe: Record<string, unknown>;
    orient: Record<string, unknown>;
    decide: Record<string, unknown>;
    act: Record<string, unknown>;
  };
};

export function buildOodaTrace(input: {
  recordSig: string;
  tickId: number;
  workflow: string;
  architecture: string;
  lane?: string;
  status?: OodaTraceRecord["status"];
  reason?: string;
  snapshot: RuntimeSnapshot;
  scenario?: LoadedScenario;
  proposals?: Proposal[];
  rawReviewDecision?: ReviewDecision;
  reviewDecision: ReviewDecision;
  dispatchRequest?: BatchDispatchRequest;
  dispatchResult: BatchDispatchResponse;
}): OodaTraceRecord {
  const proposals = input.proposals ?? [];
  const dispatchCommands = input.dispatchRequest?.commands ?? input.reviewDecision.approvedCommands;
  const eventSummaries = input.snapshot.recentEvents.map((event) =>
    summarizeEvent(event),
  );
  const forestFireTraceEnabled = input.scenario
    ? hasDomainProfile(input.scenario, "forest-fire")
    : false;
  const fireDetections = forestFireTraceEnabled
    ? eventSummaries.filter((event) => isFireDetectionEvent(event, input.snapshot))
    : [];
  const diagnostics = buildDiagnostics(input.snapshot, eventSummaries, fireDetections);
  const agentMeta = new Map(
    (input.scenario?.agents ?? []).map((agent) => [agent.agentId, agent]),
  );
  const promptSlices = promptSliceMap(input.scenario);
  const observe: Record<string, unknown> = {
    eventCount: input.snapshot.recentEvents.length,
    targetCount: input.snapshot.targets.length,
    observedTargets: input.snapshot.targets.slice(0, 16).map(summarizeTarget),
    diagnostics: diagnostics.filter((diagnostic) =>
      diagnostic.code.startsWith("observe_") ||
      diagnostic.code === "empty_snapshot_no_platforms" ||
      (
        forestFireTraceEnabled &&
        diagnostic.code.startsWith("fire_detection")
      ),
    ),
  };
  if (forestFireTraceEnabled) {
    observe.fireDetectionCount = fireDetections.length;
    observe.fireDetections = fireDetections;
  }

  return {
    traceVersion: "v1",
    traceId: `ooda:${input.recordSig}:${input.tickId}`,
    recordSig: input.recordSig,
    tickId: input.tickId,
    simTime: input.snapshot.simTime,
    snapshotRef: input.snapshot.snapshotRef ?? null,
    workflow: input.workflow,
    architecture: input.architecture,
    lane: input.lane,
    status: input.status ?? "completed",
    reason: input.reason,
    snapshot: {
      counts: {
        platforms: input.snapshot.platforms.length,
        tracks: input.snapshot.tracks.length,
        targets: input.snapshot.targets.length,
        formations: input.snapshot.formations.length,
        resourceState: input.snapshot.resourceState.length,
        recentEvents: input.snapshot.recentEvents.length,
        commandAcks: input.snapshot.commandAcks.length,
      },
      platforms: input.snapshot.platforms.slice(0, 16).map(summarizePlatform),
      targets: input.snapshot.targets.slice(0, 16).map(summarizeTarget),
      recentEvents: eventSummaries,
    },
    diagnostics,
    agents: (input.scenario?.agents ?? []).map((agent) => ({
      agentId: agent.agentId,
      kind: agent.kind,
      role: agent.role,
      priority: agent.priority,
      capabilities: agent.capabilities,
      inputs: agent.inputs,
      outputs: agent.outputs,
      allowedCommands: agent.allowedCommands,
      sourcePath: agent.sourcePath,
      promptSlice: promptSlices.get(agent.agentId) ?? null,
    })),
    ooda: {
      observe,
      orient: {
        proposalCount: proposals.length,
        proposals: proposals.map((proposal) => summarizeProposal(proposal, agentMeta)),
        artifactCountsByType: countBy(
          proposals.flatMap((proposal) =>
            proposal.artifacts.map((artifact) => String(artifact.type ?? "artifact")),
          ),
        ),
      },
      decide: {
        rawApprovedCommandCount: input.rawReviewDecision?.approvedCommands.length ?? null,
        approvedCommandCount: input.reviewDecision.approvedCommands.length,
        approvedActionCount: input.reviewDecision.approvedActions.length,
        rejectedActionCount: input.reviewDecision.rejectedActions.length,
        approvedCommands: input.reviewDecision.approvedCommands.map(summarizeCommand),
        rejectedActions: input.reviewDecision.rejectedActions,
        notes: input.reviewDecision.notes,
      },
      act: {
        commandCount: dispatchCommands.length,
        commands: dispatchCommands.map(summarizeCommand),
        dispatchResults: input.dispatchResult.results.map((result) => ({
          commandId: result.commandId,
          status: result.status,
          handledBy: result.handledBy ?? null,
          policy: result.policy ?? null,
          errors: result.errors,
        })),
      },
    },
  };
}

export function summarizeOodaTraceForLog(trace: OodaTraceRecord): Record<string, unknown> {
  const summary: Record<string, unknown> = {
    traceId: trace.traceId,
    recordSig: trace.recordSig,
    tickId: trace.tickId,
    status: trace.status,
    reason: trace.reason,
    workflow: trace.workflow,
    architecture: trace.architecture,
    lane: trace.lane,
    counts: trace.snapshot.counts,
    proposalCount: Number(trace.ooda.orient.proposalCount ?? 0),
    approvedCommandCount: Number(trace.ooda.decide.approvedCommandCount ?? 0),
    dispatchCommandCount: Number(trace.ooda.act.commandCount ?? 0),
    diagnostics: trace.diagnostics.map((diagnostic) => ({
      code: diagnostic.code,
      severity: diagnostic.severity,
      message: diagnostic.message,
      details: diagnostic.details,
    })),
  };
  if (typeof trace.ooda.observe.fireDetectionCount === "number") {
    summary.fireDetectionCount = trace.ooda.observe.fireDetectionCount;
  }
  return summary;
}

function buildDiagnostics(
  snapshot: RuntimeSnapshot,
  events: Array<Record<string, unknown>>,
  fireDetections: Array<Record<string, unknown>>,
): OodaTraceDiagnostic[] {
  const diagnostics: OodaTraceDiagnostic[] = [];
  if (snapshot.platforms.length === 0) {
    diagnostics.push({
      code: "empty_snapshot_no_platforms",
      severity: "error",
      message: "World snapshot contains no platforms; decision inputs are incomplete.",
      details: {
        targetCount: snapshot.targets.length,
        recentEventCount: snapshot.recentEvents.length,
      },
    });
  }

  const detectionsByReporter = new Map<string, Array<Record<string, unknown>>>();
  for (const detection of fireDetections) {
    const reporter = stringValue(detection.reportedBy) ??
      stringValue(detection.sourceAgentId) ??
      stringValue(detection.agentId) ??
      "unknown";
    const current = detectionsByReporter.get(reporter) ?? [];
    current.push(detection);
    detectionsByReporter.set(reporter, current);

    const eventLocation = positionValue(detection.location);
    const observerPosition = findPlatformPosition(snapshot, reporter);
    if (eventLocation && observerPosition) {
      diagnostics.push({
        code: "fire_detection_observer_distance",
        severity: "info",
        message: "Fire detection includes observer-to-fire distance evidence.",
        details: {
          reporter,
          fireSourceId: detection.fireSourceId ?? detection.targetId ?? null,
          distanceMeters: round(distanceMeters(observerPosition, eventLocation), 1),
          observerPosition,
          fireLocation: eventLocation,
        },
      });
    }
  }

  for (const [reporter, detections] of detectionsByReporter.entries()) {
    if (detections.length <= 1) continue;
    const observationsByFireSource = countBy(
      detections.map((event) =>
        String(event.fireSourceId ?? event.targetId ?? event.eventId ?? "unknown"),
      ),
    );
    diagnostics.push({
      code: "observe_fire_detection_batch_same_reporter_tick",
      severity: "info",
      message: "One reporter produced multiple fire source observations in the same tick; treated as patrol/sweep observation updates.",
      details: {
        reporter,
        count: detections.length,
        fireSourceIds: Object.keys(observationsByFireSource),
        observationsByFireSource,
      },
    });
  }

  const duplicateEventIds = duplicateStrings(events.map((event) => stringValue(event.eventId)));
  if (duplicateEventIds.length > 0) {
    diagnostics.push({
      code: "observe_duplicate_event_ids",
      severity: "warn",
      message: "Snapshot contains duplicate recent event IDs.",
      details: { eventIds: duplicateEventIds },
    });
  }

  return diagnostics;
}

function summarizeProposal(
  proposal: Proposal,
  agentMeta: Map<string, LoadedScenario["agents"][number]>,
): Record<string, unknown> {
  const agent = agentMeta.get(proposal.agentId);
  return {
    proposalId: proposal.proposalId,
    agentId: proposal.agentId,
    kind: agent?.kind ?? null,
    role: agent?.role ?? null,
    type: proposal.type,
    confidence: proposal.confidence,
    rationale: proposal.rationale,
    consumes: proposal.consumes,
    artifactCount: proposal.artifacts.length,
    artifacts: proposal.artifacts.map(summarizeArtifact),
    commandCount: proposal.commands.length,
    commands: proposal.commands.map(summarizeCommand),
    actionCount: proposal.actions.length,
    actions: proposal.actions.map((action) => ({
      commandId: action.commandId,
      type: action.type,
      agentId: action.agentId,
      targetId: action.targetId ?? null,
    })),
  };
}

function summarizeCommand(command: ControlPlaneCommand): Record<string, unknown> {
  const payload = objectValue(command.payload);
  const rawParams = payload.params;
  const params = objectValue(rawParams);
  return {
    commandId: command.commandId,
    name: command.name,
    actorId: command.actor.actorId,
    priority: command.execution.priority,
    idempotencyKey: command.execution.idempotencyKey ?? null,
    action: stringValue(payload.action) ?? null,
    agentId: stringValue(payload.agent_id) ?? stringValue(payload.agentId) ?? null,
    targetId:
      stringValue(params.targetId) ??
      stringValue(params.TargetFireSourceId) ??
      stringValue(payload.target_id) ??
      stringValue(payload.targetId) ??
      null,
    params: summarizeParams(rawParams),
  };
}

function summarizeArtifact(artifact: Record<string, unknown>): Record<string, unknown> {
  return pickDefined({
    type: artifact.type ?? "artifact",
    fireSourceId: artifact.fireSourceId,
    targetId: artifact.targetId,
    aircraftId: artifact.aircraftId,
    payloadId: artifact.payloadId,
    payloadType: artifact.payloadType,
    payloadCount: artifact.payloadCount,
    requiredBombs: artifact.requiredBombs,
    remainingBombs: artifact.remainingBombs,
    confidence: artifact.confidence,
    location: artifact.location,
    dropLocation: artifact.dropLocation,
    dropRadiusMeters: artifact.dropRadiusMeters,
    reason: artifact.reason,
    rationale: artifact.rationale,
  });
}

function summarizeEvent(event: Record<string, unknown>): Record<string, unknown> {
  const payload = objectValue(event.payload);
  const type = stringValue(event.type) ?? stringValue(event.eventType) ?? stringValue(payload.type) ?? "event";
  return pickDefined({
    eventId: event.eventId ?? event.id ?? payload.eventId,
    type,
    tickId: event.tickId ?? payload.tickId,
    simTime: event.simTime ?? payload.simTime,
    sourceSubsystem: objectValue(event.source).subsystem ?? payload.sourceSubsystem,
    agentId: event.agentId ?? payload.agentId,
    sourceAgentId: event.sourceAgentId ?? payload.sourceAgentId,
    reportedBy: event.reportedBy ?? payload.reportedBy,
    entityId: event.entityId ?? payload.entityId,
    role: event.role ?? payload.role,
    targetId: event.targetId ?? payload.targetId,
    fireSourceId: event.fireSourceId ?? payload.fireSourceId,
    confidence: event.confidence ?? payload.confidence,
    commandId: event.commandId ?? payload.commandId,
    status: event.status ?? payload.status,
    action: event.action ?? payload.action,
    location: event.location ?? payload.location,
    position: event.position ?? payload.position,
    params: event.params ?? payload.params,
  });
}

function summarizePlatform(platform: Record<string, unknown>): Record<string, unknown> {
  return pickDefined({
    id: platform.id,
    agentId: platform.agentId,
    label: platform.label,
    displayName: platform.displayName,
    role: platform.role,
    status: platform.status,
    iffcode: platform.iffcode,
    payloadType: platform.payloadType,
    fireBombsRemaining: platform.fireBombsRemaining,
    position: platform.position ?? platform.location ?? platform.entityLocation,
    runtimeActionCount: Array.isArray(platform.runtimeActions) ? platform.runtimeActions.length : undefined,
  });
}

function summarizeTarget(target: Record<string, unknown>): Record<string, unknown> {
  return pickDefined({
    id: target.id,
    targetId: target.targetId,
    canonicalTargetId: target.canonicalTargetId,
    semanticId: target.semanticId,
    targetAliases: target.targetAliases,
    targetName: target.targetName,
    targetType: target.targetType,
    targetRole: target.targetRole,
    semanticTags: target.semanticTags,
    identityStatus: target.identityStatus,
    identitySource: target.identitySource,
    identityRevision: target.identityRevision,
    affiliation: target.affiliation,
    discoveryStatus: target.discoveryStatus,
    type: target.type,
    status: target.status,
    sourceAgentId: target.sourceAgentId,
    detectedBy: target.detectedBy,
    confidence: target.confidence,
    requiredBombs: target.requiredBombs,
    appliedBombs: target.appliedBombs,
    remainingBombs: target.remainingBombs,
    dropRadiusMeters: target.dropRadiusMeters,
    location: target.location ?? target.entityLocation,
  });
}

function summarizeParams(rawParams: unknown): Record<string, unknown> {
  const params = objectValue(rawParams);
  const waypointLocation = positionValue(params.params ?? rawParams);
  const waypointParams = waypointLocation
    ? [waypointLocation]
    : Array.isArray(params.params)
      ? params.params
      : Array.isArray(rawParams)
        ? rawParams
        : [];
  return pickDefined({
    targetId: params.targetId,
    TargetFireSourceId: params.TargetFireSourceId,
    fireSourceId: params.fireSourceId,
    observedBy: params.observedBy,
    missionType: params.missionType,
    payloadType: params.payloadType,
    payloadCount: params.payloadCount,
    targetLocation: params.targetLocation,
    waypointCount: waypointParams.length > 0 ? waypointParams.length : undefined,
    waypoints: waypointParams.length > 0 ? waypointParams.slice(0, 4) : undefined,
    dropLocation: params.dropLocation,
    dropRadiusMeters: params.dropRadiusMeters,
    LaunchWpk: params.LaunchWpk,
    CommandSpeedMps: params.CommandSpeedMps,
    CommandHeadingDeg: params.CommandHeadingDeg,
    CommandHeightM: params.CommandHeightM,
  });
}

function promptSliceMap(scenario: LoadedScenario | undefined): Map<string, Record<string, unknown>> {
  const output = new Map<string, Record<string, unknown>>();
  for (const plan of scenario?.plans ?? []) {
    const slices = objectValue(plan.data.promptSlices);
    for (const [agentId, rawSlice] of Object.entries(slices)) {
      const slice = objectValue(rawSlice);
      if (Object.keys(slice).length > 0) {
        output.set(agentId, slice);
      }
    }
  }
  return output;
}

function countBy(values: string[]): Record<string, number> {
  const counts: Record<string, number> = {};
  for (const value of values) {
    counts[value] = (counts[value] ?? 0) + 1;
  }
  return counts;
}

function findPlatformPosition(snapshot: RuntimeSnapshot, id: string): Position | undefined {
  if (!id || id === "unknown") return undefined;
  for (const platform of snapshot.platforms) {
    const platformId = String(platform.id ?? platform.agentId ?? "");
    const agentId = String(platform.agentId ?? platform.id ?? "");
    if (platformId !== id && agentId !== id) continue;
    return positionValue(platform.position ?? platform.location ?? platform.entityLocation);
  }
  return undefined;
}

function positionValue(value: unknown): Position | undefined {
  if (Array.isArray(value)) {
    const lon = numberValue(value[0]);
    const lat = numberValue(value[1]);
    const alt = numberValue(value[2] ?? 0);
    if (lon === undefined || lat === undefined) return undefined;
    return { lon, lat, alt: alt ?? 0 };
  }
  const record = objectValue(value);
  const lon = numberValue(record.lon ?? record.lng ?? record.longitude);
  const lat = numberValue(record.lat ?? record.latitude);
  const alt = numberValue(record.alt ?? record.hgt ?? record.height ?? record.amsl ?? 0);
  if (lon === undefined || lat === undefined) return undefined;
  return { lon, lat, alt: alt ?? 0 };
}

function distanceMeters(left: Position, right: Position): number {
  const earthRadiusMeters = 6_371_000;
  const toRadians = (value: number) => value * Math.PI / 180;
  const deltaLat = toRadians(right.lat - left.lat);
  const deltaLon = toRadians(right.lon - left.lon);
  const leftLat = toRadians(left.lat);
  const rightLat = toRadians(right.lat);
  const haversine =
    Math.sin(deltaLat / 2) ** 2 +
    Math.cos(leftLat) * Math.cos(rightLat) * Math.sin(deltaLon / 2) ** 2;
  return 2 * earthRadiusMeters * Math.atan2(Math.sqrt(haversine), Math.sqrt(1 - haversine));
}

function normalizeEventType(value: unknown): string {
  return String(value ?? "").trim().toLowerCase().replaceAll("-", "_");
}

function isFireDetectionEvent(
  event: Record<string, unknown>,
  snapshot: RuntimeSnapshot,
): boolean {
  const type = normalizeEventType(event.type);
  if (type.includes("fire_source_detected") || type.includes("fire_source")) {
    return true;
  }
  if (
    !type.includes("target_detected") &&
    !type.includes("target_updated") &&
    !type.includes("gaeactor_detection_event")
  ) {
    return false;
  }
  const ids = eventTargetIds(event);
  if (ids.length === 0) return false;
  return ids.some((id) => {
    const target = findSnapshotEntity(snapshot, id);
    return isFireSourceEntity(target) || isFireSourceText(id);
  });
}

function findSnapshotEntity(
  snapshot: RuntimeSnapshot,
  entityId: string,
): Record<string, unknown> | undefined {
  return [...snapshot.targets, ...snapshot.tracks, ...snapshot.platforms].find((entity) => {
    const record = objectValue(entity);
    return entityIds(record).includes(entityId);
  });
}

function eventTargetIds(event: Record<string, unknown>): string[] {
  return uniqueStrings([
    event.fireSourceId,
    event.fire_source_id,
    event.targetId,
    event.target_id,
    event.entityId,
    event.entity_id,
    event.canonicalTargetId,
    event.semanticId,
    event.targetAliases,
  ]);
}

function entityIds(entity: Record<string, unknown>): string[] {
  const ids = uniqueStrings([
    entity.id,
    entity.targetId,
    entity.target_id,
    entity.canonicalTargetId,
    entity.semanticId,
    entity.fireSourceId,
    entity.fire_source_id,
    entity.entityId,
    entity.entity_id,
    entity.agentId,
    entity.agent_id,
    entity.agentInstId,
    entity.runtime_agent_id,
    entity.entitySignature,
    entity.agentKeyword,
    entity.agentKey,
    entity.targetAliases,
  ]);
  for (const value of [
    entity.entitySignature,
    entity.agentKeyword,
    entity.agentKey,
    entity.targetName,
    entity.label,
    entity.displayName,
    entity.agentName,
    entity.instanceName,
  ]) {
    const alias = fireSourceAlias(value);
    if (alias && !ids.includes(alias)) ids.push(alias);
  }
  return ids;
}

function isFireSourceEntity(entity: Record<string, unknown> | undefined): boolean {
  if (!entity) return false;
  if (entityIds(entity).some(isFireSourceText)) return true;
  return [
    entity.type,
    entity.targetType,
    entity.role,
    entity.label,
    entity.targetName,
    entity.displayName,
    entity.agentName,
    entity.instanceName,
    entity.entitySignature,
    entity.agentKeyword,
    entity.agentKey,
  ].some(isFireSourceText);
}

function isFireSourceText(value: unknown): boolean {
  const text = String(value ?? "").toLowerCase();
  return text.includes("fire_source") ||
    text.includes("fire-source") ||
    text.includes("fire source") ||
    text.includes("火源");
}

function fireSourceAlias(value: unknown): string | undefined {
  if (typeof value !== "string") return undefined;
  const text = value.trim();
  if (!text) return undefined;
  const normalized = text.toLowerCase().replaceAll("_", "-");
  const match = normalized.match(/fire\s*-?\s*source\s*-?\s*0*(\d+)/) ??
    normalized.match(/fire-source-0*(\d+)/) ??
    text.match(/火源\s*0*(\d+)/);
  return match ? `fire-source-${match[1].padStart(3, "0")}` : undefined;
}

function uniqueStrings(values: unknown[]): string[] {
  const result: string[] = [];
  const seen = new Set<string>();
  const visit = (value: unknown) => {
    if (Array.isArray(value)) {
      for (const entry of value) visit(entry);
      return;
    }
    const string = stringValue(value);
    if (!string || seen.has(string)) return;
    seen.add(string);
    result.push(string);
  };
  for (const value of values) visit(value);
  return result;
}

function objectValue(value: unknown): Record<string, unknown> {
  return value && typeof value === "object" && !Array.isArray(value)
    ? value as Record<string, unknown>
    : {};
}

function stringValue(value: unknown): string | undefined {
  return typeof value === "string" && value.trim().length > 0 ? value.trim() : undefined;
}

function numberValue(value: unknown): number | undefined {
  const parsed = Number(value);
  return Number.isFinite(parsed) ? parsed : undefined;
}

function pickDefined(value: Record<string, unknown>): Record<string, unknown> {
  return Object.fromEntries(
    Object.entries(value).filter(([, entry]) => entry !== undefined),
  );
}

function duplicateStrings(values: Array<string | undefined>): string[] {
  const counts = new Map<string, number>();
  for (const value of values) {
    if (!value) continue;
    counts.set(value, (counts.get(value) ?? 0) + 1);
  }
  return Array.from(counts.entries())
    .filter(([, count]) => count > 1)
    .map(([value]) => value);
}

function round(value: number, digits: number): number {
  const factor = 10 ** digits;
  return Math.round(value * factor) / factor;
}
