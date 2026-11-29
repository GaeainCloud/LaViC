import { createHash } from "node:crypto";
import type { RuntimeSnapshot } from "../schemas/runtime.js";
import { FactionRegistry } from "./faction-registry.js";

const observationFields = [
  "id", "targetId", "entityId", "observedEntityId", "eventId", "type", "eventType", "sourceAgentId",
  "eventTypeName", "lastUpdateTick", "lastSeenTick",
  "observedBy", "sensorId", "detectedBy", "simTime", "observedAt", "receivedAt",
  "eventSequence",
  "confidence", "quality", "location", "position", "distance", "state", "status",
  "canonicalTargetId", "semanticId", "fireSourceId", "targetName", "targetType",
  "targetRole", "identityStatus", "identitySource", "identityRevision",
  "discoveryStatus", "semanticTags", "targetAliases",
  "ewSuppressed", "radarScanState", "suppressionSourceAgentId",
  "effectState", "effectSourceAgentId", "effectReason", "effect", "engineStatus",
  "commandId", "effectCommandId", "taskGoalId", "reason",
] as const;

function sourceId(record: Record<string, unknown>): string {
  return String(record.sourceAgentId ?? record.observedBy ?? record.sensorId ?? record.detectedBy ?? "");
}

function targetId(record: Record<string, unknown>): string {
  return String(record.targetId ?? record.entityId ?? record.canonicalTargetId ?? record.semanticId ?? "");
}

function terminalObservation(record: Record<string, unknown>): boolean {
  return [record.discoveryStatus, record.engineStatus, record.effectState, record.effect, record.status]
    .map(value => String(value ?? "").trim().toLowerCase())
    .some(value => ["terminal", "removed", "destroyed", "disabled", "invalid", "dead"]
      .some(terminal => value === terminal || value.includes(terminal)));
}

const coordinateFields = ["lon", "lat", "alt", "longitude", "latitude", "height", "x", "y", "z"] as const;
function observedValue(key: string, value: unknown): unknown {
  if (key === "location" || key === "position") {
    if (!value || typeof value !== "object" || Array.isArray(value)) return undefined;
    const position = value as Record<string, unknown>;
    return Object.fromEntries(coordinateFields.filter(field => typeof position[field] === "number" && Number.isFinite(position[field]))
      .map(field => [field, position[field]]));
  }
  if (key === "semanticTags" || key === "targetAliases") {
    if (!Array.isArray(value)) return undefined;
    const strings = value
      .filter((entry): entry is string => typeof entry === "string")
      .map((entry) => entry.trim())
      .filter(Boolean)
      .slice(0, 12);
    return strings.length > 0 ? strings : undefined;
  }
  return typeof value === "string" || typeof value === "number" || typeof value === "boolean" ? value : undefined;
}

/** Projection precedes summarization/fusion. No truth-table enrichment of observations. */
export function projectFactionView(input: {
  snapshot: RuntimeSnapshot;
  registry: FactionRegistry;
  factionId: string;
  battleRunId: string;
  commandIds?: ReadonlySet<string>;
}): RuntimeSnapshot {
  const { snapshot, registry, factionId } = input;
  const own = (id: string) => Boolean(id) && registry.owner(id) === factionId;
  const friendlyTarget = (record: Record<string, unknown>) => {
    const id = targetId(record);
    return Boolean(id) && registry.observedOwner(id) === factionId;
  };
  const visibleObservation = (record: Record<string, unknown>) => {
    const source = sourceId(record);
    const sourceVisible = own(source) ||
      (terminalObservation(record) && registry.observedOwner(source) === factionId);
    return sourceVisible && !friendlyTarget(record);
  };
  const observation = (record: Record<string, unknown>) => {
    const projected = Object.fromEntries(observationFields.flatMap(key => {
      const value = observedValue(key, record[key]);
      return value === undefined ? [] : [[key, value]];
    }));
    const targetId = String(record.targetId ?? record.entityId ?? "");
    if (record.identityStatus !== undefined && targetId) {
      const relation = registry.relation(factionId, registry.observedOwner(targetId));
      projected.affiliation = relation === "hostile" ? "opposing" : relation;
    }
    return projected;
  };
  const platformFields = ["id", "agentId", "agentInstanceId", "agentInstId", "instanceId", "label", "displayName", "agentName", "agentNameI18n", "instanceName", "agentKeyword", "agentType", "agentKey", "entityType", "type", "dynamicKind",
    "iffcode", "status", "mode", "entityRevision", "position", "speed", "heading", "ncycles", "capabilities", "group",
    "ewSuppressed", "radarScanState", "suppressionSourceAgentId", "effectState", "effectSourceAgentId", "effect",
    // These describe actions of an already-owned platform and are needed by the original executor discovery path.
    "runtimeActions", "actionCatalog", "actions"];
  const platforms = snapshot.platforms.filter((p) => own(String(p.agentId ?? p.id ?? "")))
    .map((p) => ({ ...Object.fromEntries(platformFields.filter((key) => p[key] !== undefined).map((key) => [key, structuredClone(p[key])])), factionId, role: "friendly" }));
  const targets = snapshot.targets.filter(visibleObservation).map(observation);
  const tracks = snapshot.tracks.filter(visibleObservation).map(observation);
  const recentEvents = snapshot.recentEvents.filter((event) => {
    if (!own(sourceId(event))) return false;
    const commandId = String(event.commandId ?? "");
    return !friendlyTarget(event) || Boolean(commandId && input.commandIds?.has(commandId));
  }).map(observation);
  // Resource/accounting records without an unambiguous owner never reach an agent.
  const resourceState = snapshot.resourceState.filter((r) => own(String(r.agentId ?? r.ownerAgentId ?? ""))).map((r) => structuredClone(r));
  const commandAcks = snapshot.commandAcks.filter((a) => input.commandIds?.has(String(a.commandId ?? "")))
    .map((a) => structuredClone(a));
  const view = {
    recordSig: snapshot.recordSig,
    sessionId: JSON.stringify([input.battleRunId, factionId]),
    schemaVersion: snapshot.schemaVersion,
    snapshotRef: snapshot.snapshotRef,
    tickTime: snapshot.tickTime,
    simTime: snapshot.simTime,
    simulationTime: snapshot.simulationTime,
    stepFreq: snapshot.stepFreq,
    platforms, targets, tracks, resourceState, commandAcks, recentEvents,
    formations: [],
    health: structuredClone(snapshot.health),
  };
  // Hidden opponent changes must not invalidate a faction's decision context.
  const snapshotHash = createHash("sha256").update(JSON.stringify({
    platforms, targets, tracks, resourceState, commandAcks, recentEvents,
  })).digest("hex");
  return { ...view, snapshotHash };
}
