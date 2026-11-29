import { createHash } from "node:crypto";

import type { RuntimeSnapshot } from "../schemas/runtime.js";
import { isUsableGeographicCoordinate } from "./geospatial.js";

export type PreTaskTrackFusionConfig = {
  enabled: boolean;
  confirmationMode: "distinct_ticks" | "ooda_update";
  minDistinctTicks: number;
  maxAgeTicks: number;
  requireOpposingIff: boolean;
};

export const DEFAULT_PRE_TASK_TRACK_FUSION_CONFIG: PreTaskTrackFusionConfig = {
  enabled: false,
  confirmationMode: "distinct_ticks",
  minDistinctTicks: 2,
  maxAgeTicks: 30,
  requireOpposingIff: true,
};

export type TrackFusionTransition = {
  type: "confirmed" | "removed" | "expired";
  trackId: string;
  sourceAgentId: string;
  targetId: string;
  sourceIffcode?: string;
  targetIffcode?: string;
  distinctTickCount: number;
  firstSeenTick?: number;
  lastSeenTick?: number;
  eventId?: string;
};

export type TrackFusionResult = {
  tracks: Array<Record<string, unknown>>;
  transitions: TrackFusionTransition[];
  nativeTrackCount: number;
  synthesizedTrackCount: number;
  collectingTrackCount: number;
};

type TrackEvidenceEntry = {
  trackId: string;
  sourceAgentId: string;
  targetId: string;
  sourceIffcode?: string;
  targetIffcode?: string;
  eventIds: Set<string>;
  distinctTicks: Set<string>;
  firstSeenTick?: number;
  lastSeenTick?: number;
  firstRuntimeTick: number;
  lastRuntimeTick: number;
  lastEventOrder: EventOrder;
  observationCount: number;
  confirmed: boolean;
  latest: Record<string, unknown>;
};

type EntityIndex = Map<string, Record<string, unknown>>;
type EventOrder = { time: number; sequence: number };

const OBSERVATION_EVENT_TYPES = new Set(["target_detected", "target_updated"]);
const REMOVAL_EVENT_TYPES = new Set(["target_removed", "target_destroyed", "target_disabled"]);
const REMOVAL_EFFECT_STATES = new Set(["destroyed", "disabled", "invalid"]);

/**
 * Deterministically turns raw sensor events into confirmed pre-TaskGoal tracks.
 * This ledger is session-scoped and intentionally independent from the
 * post-command TemporalEvidenceLedger.
 */
export class PreTaskTrackFusionLedger {
  readonly config: PreTaskTrackFusionConfig;

  #entries = new Map<string, TrackEvidenceEntry>();
  #seenEvents = new Set<string>();
  #seenEventQueue: string[] = [];
  #lastRemovalOrderByKey = new Map<string, EventOrder>();

  constructor(config: Partial<PreTaskTrackFusionConfig> = {}) {
    this.config = {
      ...DEFAULT_PRE_TASK_TRACK_FUSION_CONFIG,
      ...config,
      minDistinctTicks: Math.max(
        1,
        Math.round(config.minDistinctTicks ?? DEFAULT_PRE_TASK_TRACK_FUSION_CONFIG.minDistinctTicks),
      ),
      maxAgeTicks: Math.max(
        1,
        Math.round(config.maxAgeTicks ?? DEFAULT_PRE_TASK_TRACK_FUSION_CONFIG.maxAgeTicks),
      ),
    };
  }

  fuse(snapshot: RuntimeSnapshot, runtimeTick: number): TrackFusionResult {
    if (!this.config.enabled) {
      return {
        tracks: snapshot.tracks,
        transitions: [],
        nativeTrackCount: snapshot.tracks.length,
        synthesizedTrackCount: 0,
        collectingTrackCount: 0,
      };
    }

    const transitions: TrackFusionTransition[] = [];
    const platformIndex = buildEntityIndex(snapshot.platforms);
    const targetIndex = buildEntityIndex(snapshot.targets);

    for (const rawEvent of snapshot.recentEvents) {
      const event = flattenEvent(rawEvent);
      const eventType = normalizedEventType(event);
      if (REMOVAL_EVENT_TYPES.has(eventType) || REMOVAL_EFFECT_STATES.has(normalizedEffectState(event))) {
        this.#removeFromEvent(event, transitions);
        continue;
      }
      if (!OBSERVATION_EVENT_TYPES.has(eventType)) continue;
      this.#observeEvent({
        event,
        eventType,
        runtimeTick,
        platformIndex,
        targetIndex,
        transitions,
      });
    }

    if (this.config.confirmationMode === "distinct_ticks") {
      for (const [key, entry] of this.#entries) {
        if (runtimeTick - entry.lastRuntimeTick <= this.config.maxAgeTicks) continue;
        this.#entries.delete(key);
        transitions.push(transitionFromEntry("expired", entry));
      }
    }

    const synthesizedTracks = Array.from(this.#entries.values())
      .filter((entry) => entry.confirmed)
      .sort((left, right) => left.trackId.localeCompare(right.trackId))
      .map(trackFromEntry);
    const tracks = mergeTracks(snapshot.tracks, synthesizedTracks);

    return {
      tracks,
      transitions,
      nativeTrackCount: snapshot.tracks.length,
      synthesizedTrackCount: synthesizedTracks.length,
      collectingTrackCount: Array.from(this.#entries.values())
        .filter((entry) => !entry.confirmed).length,
    };
  }

  list(): Array<Record<string, unknown>> {
    return Array.from(this.#entries.values()).map((entry) => ({
      ...trackFromEntry(entry),
      status: entry.confirmed ? "confirmed" : "collecting",
      confirmed: entry.confirmed,
    }));
  }

  #observeEvent(input: {
    event: Record<string, unknown>;
    eventType: string;
    runtimeTick: number;
    platformIndex: EntityIndex;
    targetIndex: EntityIndex;
    transitions: TrackFusionTransition[];
  }): void {
    const sourceAgentId = firstString(input.event, [
      "sourceAgentId",
      "detectedBy",
      "sensorId",
    ]);
    const targetId = firstString(input.event, [
      "targetId",
      "entityId",
      "canonicalTargetId",
      "semanticId",
    ]);
    if (!sourceAgentId || !targetId || sourceAgentId === targetId) return;

    const source = input.platformIndex.get(sourceAgentId);
    if (this.config.confirmationMode === "ooda_update") {
      // The faction view contains only owned platforms. A projected target has
      // no opponent truth/IFF, so the sensor event itself must carry a usable fix.
      if (!source || input.platformIndex.has(targetId) || !hasUsableLocation(input.event)) return;
    }
    const target = input.platformIndex.get(targetId) ?? input.targetIndex.get(targetId);
    const sourceIffcode = firstString(input.event, ["sourceIffcode", "sensorIffcode"]) ??
      iffcodeOf(source) ??
      iffcodeOf(input.targetIndex.get(sourceAgentId));
    const targetIffcode = firstString(input.event, ["targetIffcode", "entityIffcode"]) ??
      iffcodeOf(target);
    if (this.config.confirmationMode === "ooda_update") {
      if (sourceIffcode && targetIffcode && sourceIffcode === targetIffcode) return;
    } else if (this.config.requireOpposingIff) {
      if (
        !sourceIffcode ||
        !targetIffcode ||
        sourceIffcode === targetIffcode ||
        isNeutralIff(sourceIffcode) ||
        isNeutralIff(targetIffcode)
      ) return;
    }
    if (this.config.confirmationMode === "distinct_ticks" && (!sourceIffcode || !targetIffcode)) return;

    const eventTick = numericValue(input.event.simTime) ?? numericValue(input.event.tickId);
    if (eventTick === undefined) return;
    const eventOrder = orderOf(input.event, eventTick, this.config.confirmationMode);
    const eventTickKey = String(eventTick);
    const eventId = firstString(input.event, ["eventId", "id"]);
    const semanticEventKey = [input.eventType, sourceAgentId, targetId, eventOrder.time, eventOrder.sequence].join(":");
    const key = trackEvidenceKey(sourceAgentId, targetId);
    const lastRemovalOrder = targetIdentifierValues(input.event).reduce<EventOrder | undefined>(
      (latest, identifier) => latestOrder(
        latest,
        latestOrder(
          this.#lastRemovalOrderByKey.get(trackEvidenceKey(sourceAgentId, identifier)),
          this.#lastRemovalOrderByKey.get(trackEvidenceKey("", identifier)),
        ),
      ),
      undefined,
    );
    if ((lastRemovalOrder && compareOrder(eventOrder, lastRemovalOrder) <= 0) ||
      (!eventId && this.#seenEvents.has(semanticEventKey))) return;
    const existing = this.#entries.get(key);
    if (eventId && this.#seenEvents.has(`id:${eventId}`)) return;
    if (existing && compareOrder(eventOrder, existing.lastEventOrder) < 0) return;
    this.#rememberEvent(eventId ? `id:${eventId}` : semanticEventKey);

    const wasConfirmed = existing?.confirmed ?? false;
    const entry = existing ?? {
      trackId: stableTrackId(sourceAgentId, targetId),
      sourceAgentId,
      targetId,
      sourceIffcode,
      targetIffcode,
      eventIds: new Set<string>(),
      distinctTicks: new Set<string>(),
      firstRuntimeTick: input.runtimeTick,
      lastRuntimeTick: input.runtimeTick,
      lastEventOrder: eventOrder,
      observationCount: 0,
      confirmed: false,
      latest: {},
    };
    if (eventId) {
      entry.eventIds.add(eventId);
      if (entry.eventIds.size > 8) entry.eventIds.delete(entry.eventIds.values().next().value!);
    }
    entry.distinctTicks.add(eventTickKey);
    entry.firstSeenTick = entry.firstSeenTick === undefined
      ? eventTick
      : Math.min(entry.firstSeenTick, eventTick);
    entry.lastSeenTick = entry.lastSeenTick === undefined
      ? eventTick
      : Math.max(entry.lastSeenTick, eventTick);
    entry.lastRuntimeTick = input.runtimeTick;
    entry.lastEventOrder = eventOrder;
    entry.observationCount += 1;
    entry.sourceIffcode = sourceIffcode;
    entry.targetIffcode = targetIffcode;
    entry.latest = {
      ...entry.latest,
      ...latestTrackMetadata(input.event, source, target),
    };
    entry.confirmed = this.config.confirmationMode === "ooda_update"
      ? wasConfirmed || input.eventType === "target_updated"
      : entry.distinctTicks.size >= this.config.minDistinctTicks;
    this.#entries.set(key, entry);

    if (!wasConfirmed && entry.confirmed) {
      input.transitions.push(transitionFromEntry("confirmed", entry, eventId));
    }
  }

  #removeFromEvent(
    event: Record<string, unknown>,
    transitions: TrackFusionTransition[],
  ): void {
    const targetIds = targetIdentifierValues(event);
    const targetId = targetIds[0];
    if (!targetId) return;
    const sourceAgentId = firstString(event, ["sourceAgentId", "detectedBy", "sensorId"]);
    const removalType = normalizedEventType(event);
    const removalEffect = normalizedEffectState(event);
    const removesAllSources = removalType === "target_destroyed" ||
      removalType === "target_disabled" ||
      REMOVAL_EFFECT_STATES.has(removalEffect);
    const eventId = firstString(event, ["eventId", "id"]);
    const eventTick = numericValue(event.simTime) ?? numericValue(event.tickId);
    const eventOrder = eventTick === undefined
      ? undefined
      : orderOf(event, eventTick, this.config.confirmationMode);
    const semanticEventKey = ["target_removed", sourceAgentId ?? "", targetId,
      eventOrder?.time ?? "", eventOrder?.sequence ?? ""].join(":");
    if (this.#seenEvents.has(eventId ? `id:${eventId}` : semanticEventKey)) return;
    this.#rememberEvent(eventId ? `id:${eventId}` : semanticEventKey);
    if (eventOrder !== undefined) {
      for (const identifier of targetIds) {
        const key = trackEvidenceKey(sourceAgentId ?? "", identifier);
        this.#lastRemovalOrderByKey.set(key, latestOrder(eventOrder, this.#lastRemovalOrderByKey.get(key))!);
        if (!sourceAgentId || removesAllSources) {
          const sourceAgnosticKey = trackEvidenceKey("", identifier);
          this.#lastRemovalOrderByKey.set(sourceAgnosticKey, latestOrder(
            eventOrder,
            this.#lastRemovalOrderByKey.get(sourceAgnosticKey),
          )!);
        }
      }
    }
    for (const [key, entry] of this.#entries) {
      const entryTargetIds = new Set([entry.targetId, ...targetIdentifierValues(entry.latest)]);
      if (!targetIds.some((identifier) => entryTargetIds.has(identifier))) continue;
      if (sourceAgentId && !removesAllSources && entry.sourceAgentId !== sourceAgentId) continue;
      if (eventOrder !== undefined && compareOrder(eventOrder, entry.lastEventOrder) < 0) continue;
      this.#entries.delete(key);
      transitions.push(transitionFromEntry("removed", entry, eventId));
    }
  }

  #rememberEvent(key: string): void {
    this.#seenEvents.add(key);
    this.#seenEventQueue.push(key);
    // V1 only replays its most recent 20 events; retain a wider bounded window.
    if (this.#seenEventQueue.length > 4096) {
      this.#seenEvents.delete(this.#seenEventQueue.shift()!);
    }
  }
}

function flattenEvent(event: Record<string, unknown>): Record<string, unknown> {
  const payload = objectRecord(event.payload);
  return payload ? { ...payload, ...event } : event;
}

function normalizedEventType(event: Record<string, unknown>): string {
  const value = firstString(event, ["type", "eventType", "eventTypeName"]);
  if (!value) return "";
  const normalized = value.trim().toLowerCase();
  if (normalized === "add") return "target_detected";
  if (normalized === "update") return "target_updated";
  if (normalized === "remove") return "target_removed";
  return normalized;
}

function normalizedEffectState(event: Record<string, unknown>): string {
  return String(event.effectState ?? event.effect ?? event.status ?? "").trim().toLowerCase();
}

function buildEntityIndex(records: Array<Record<string, unknown>>): EntityIndex {
  const index: EntityIndex = new Map();
  for (const record of records) {
    for (const field of [
      "id",
      "agentId",
      "targetId",
      "entityId",
      "canonicalTargetId",
      "semanticId",
    ]) {
      const value = stringValue(record[field]);
      if (value) index.set(value, record);
    }
  }
  return index;
}

function latestTrackMetadata(
  event: Record<string, unknown>,
  source: Record<string, unknown> | undefined,
  target: Record<string, unknown> | undefined,
): Record<string, unknown> {
  const location = objectRecord(event.location) ??
    objectRecord(event.position) ??
    objectRecord(event.detectionLocation) ??
    objectRecord(target?.location) ??
    objectRecord(target?.position);
  return pickDefined({
    canonicalTargetId: event.canonicalTargetId ?? target?.canonicalTargetId,
    semanticId: event.semanticId ?? target?.semanticId,
    targetAliases: event.targetAliases ?? target?.targetAliases,
    targetName: event.targetName ?? target?.targetName ?? target?.displayName ?? target?.label,
    targetType: event.targetType ?? target?.targetType,
    targetRole: event.targetRole ?? target?.targetRole,
    semanticTags: event.semanticTags ?? target?.semanticTags,
    identityStatus: event.identityStatus ?? target?.identityStatus,
    identitySource: event.identitySource ?? target?.identitySource,
    identityRevision: event.identityRevision ?? target?.identityRevision,
    affiliation: event.affiliation ?? target?.affiliation,
    discoveryStatus: event.discoveryStatus ?? target?.discoveryStatus,
    sourceName: event.sourceName ?? source?.displayName ?? source?.label,
    location,
    position: location,
    speed: event.speed ?? target?.speed,
    heading: event.heading ?? target?.heading,
    distance: event.distance,
    confidence: event.confidence ?? target?.confidence ?? 0.8,
  });
}

function targetIdentifierValues(record: Record<string, unknown>): string[] {
  const values: string[] = [];
  const primaryValues = [
    record.targetId,
    record.entityId,
    record.canonicalTargetId,
    record.semanticId,
    record.id,
  ];
  for (const value of primaryValues) {
    const identifier = stringValue(value);
    if (identifier && !values.includes(identifier)) values.push(identifier);
  }
  const sharedMetadata = new Set([
    record.targetType,
    record.agentKeyword,
    record.agentKey,
    record.agentInstId,
    record.entitySignature,
  ].map(stringValue).filter((value): value is string => Boolean(value)));
  for (const value of Array.isArray(record.targetAliases) ? record.targetAliases : []) {
    const identifier = stringValue(value);
    if (!identifier || sharedMetadata.has(identifier) || /^AGENTKEY_/i.test(identifier)) continue;
    if (!values.includes(identifier)) values.push(identifier);
  }
  return values;
}

function hasUsableLocation(event: Record<string, unknown>): boolean {
  const location = objectRecord(event.location) ??
    objectRecord(event.position) ??
    objectRecord(event.detectionLocation);
  if (!location) return false;
  const lon = numericValue(location.lon ?? location.longitude);
  const lat = numericValue(location.lat ?? location.latitude);
  return lon !== undefined && lat !== undefined && isUsableGeographicCoordinate(lon, lat);
}

function trackFromEntry(entry: TrackEvidenceEntry): Record<string, unknown> {
  return pickDefined({
    ...entry.latest,
    id: entry.trackId,
    trackId: entry.trackId,
    status: "confirmed",
    confirmed: true,
    discoveryStatus: "stable",
    sourceAgentId: entry.sourceAgentId,
    targetId: entry.targetId,
    sourceIffcode: entry.sourceIffcode,
    targetIffcode: entry.targetIffcode,
    observationCount: entry.observationCount,
    distinctTickCount: entry.distinctTicks.size,
    firstSeenTick: entry.firstSeenTick,
    lastSeenTick: entry.lastSeenTick,
    evidenceEventIds: Array.from(entry.eventIds).slice(-8),
    provenance: "runtime_pre_task_track_fusion",
  });
}

function transitionFromEntry(
  type: TrackFusionTransition["type"],
  entry: TrackEvidenceEntry,
  eventId?: string,
): TrackFusionTransition {
  return {
    type,
    trackId: entry.trackId,
    sourceAgentId: entry.sourceAgentId,
    targetId: entry.targetId,
    sourceIffcode: entry.sourceIffcode,
    targetIffcode: entry.targetIffcode,
    distinctTickCount: entry.distinctTicks.size,
    firstSeenTick: entry.firstSeenTick,
    lastSeenTick: entry.lastSeenTick,
    eventId,
  };
}

function mergeTracks(
  nativeTracks: Array<Record<string, unknown>>,
  synthesizedTracks: Array<Record<string, unknown>>,
): Array<Record<string, unknown>> {
  const merged = [...nativeTracks];
  const existingKeys = new Set(nativeTracks.flatMap((track) => trackIdentityKeys(track)));
  for (const track of synthesizedTracks) {
    const keys = trackIdentityKeys(track);
    if (keys.some((key) => existingKeys.has(key))) continue;
    merged.push(track);
    keys.forEach((key) => existingKeys.add(key));
  }
  return merged;
}

function trackIdentityKeys(track: Record<string, unknown>): string[] {
  const trackId = firstString(track, ["trackId", "id"]);
  const sourceAgentId = firstString(track, ["sourceAgentId", "detectedBy", "sensorId"]);
  const targetId = firstString(track, ["targetId", "entityId", "canonicalTargetId"]);
  return [
    trackId ? `id:${trackId}` : undefined,
    sourceAgentId && targetId ? `pair:${sourceAgentId}:${targetId}` : undefined,
  ].filter((value): value is string => Boolean(value));
}

function trackEvidenceKey(sourceAgentId: string, targetId: string): string {
  return `${sourceAgentId}\u0000${targetId}`;
}

function stableTrackId(sourceAgentId: string, targetId: string): string {
  const digest = createHash("sha256")
    .update(`${sourceAgentId}\u0000${targetId}`)
    .digest("hex")
    .slice(0, 16);
  return `runtime-track-${digest}`;
}

function iffcodeOf(record: Record<string, unknown> | undefined): string | undefined {
  if (!record) return undefined;
  return firstString(record, ["iffcode", "group", "side", "targetIffcode", "sourceIffcode"]);
}

function isNeutralIff(value: string): boolean {
  const normalized = value.trim().toLowerCase();
  return normalized === "000000000" ||
    normalized === "neutral" ||
    normalized === "unknown" ||
    normalized === "none";
}

function firstString(
  record: Record<string, unknown>,
  fields: string[],
): string | undefined {
  for (const field of fields) {
    const value = stringValue(record[field]);
    if (value) return value;
  }
  return undefined;
}

function stringValue(value: unknown): string | undefined {
  if (typeof value !== "string" && typeof value !== "number") return undefined;
  const normalized = String(value).trim();
  return normalized.length > 0 && normalized !== "0" ? normalized : undefined;
}

function numericValue(value: unknown): number | undefined {
  const parsed = Number(value);
  return Number.isFinite(parsed) ? parsed : undefined;
}

function orderOf(
  event: Record<string, unknown>,
  eventTick: number,
  mode: PreTaskTrackFusionConfig["confirmationMode"],
): EventOrder {
  return mode === "ooda_update"
    ? { time: numericValue(event.observedAt) ?? eventTick,
      sequence: numericValue(event.eventSequence) ?? 0 }
    : { time: eventTick, sequence: 0 };
}

function compareOrder(left: EventOrder, right: EventOrder): number {
  return left.time - right.time || left.sequence - right.sequence;
}

function latestOrder(left?: EventOrder, right?: EventOrder): EventOrder | undefined {
  if (!left) return right;
  if (!right) return left;
  return compareOrder(left, right) >= 0 ? left : right;
}

function objectRecord(value: unknown): Record<string, unknown> | undefined {
  return value && typeof value === "object" && !Array.isArray(value)
    ? value as Record<string, unknown>
    : undefined;
}

function pickDefined(record: Record<string, unknown>): Record<string, unknown> {
  return Object.fromEntries(Object.entries(record).filter(([, value]) => value !== undefined));
}
