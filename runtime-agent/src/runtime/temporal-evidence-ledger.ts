import type { CommandLedgerEntry, EngineFeedback } from "./command-ledger.js";
import { geographicDistanceMeters, isUsableGeographicCoordinate } from "./geospatial.js";
import type { TaskGoal } from "./task-goal-types.js";

const DEFAULT_SOURCE_FIELDS = ["sourceAgentId", "detectedBy", "observedBy", "sensorId"];
const DEFAULT_TARGET_FIELDS = [
  "fireSourceId",
  "canonicalTargetId",
  "semanticId",
  "targetId",
  "entityId",
  "id",
];
const MAX_EVIDENCE_REFS = 128;
const MAX_SEEN_FEEDBACK_IDS = 512;

export interface TemporalEvidenceRule {
  ruleId: string;
  eventTypes: string[];
  sourceParam: string;
  targetParam: string;
  sourceFields: string[];
  targetFields: string[];
  after: "command_accepted" | "goal_created";
  excludePreconditionEventIds: boolean;
  locationRequired: boolean;
  minValidEvents: number;
  minDistinctTicks: number;
  maxGapTicks?: number;
  maxLocationJumpMeters?: number;
}

export interface TemporalEvidenceLocation {
  lon: number;
  lat: number;
}

export interface TemporalEvidenceLedgerState {
  ledgerKey: string;
  taskGoalId: string;
  ruleId: string;
  sourceId: string;
  targetId: string;
  status: "collecting" | "satisfied";
  validEventCount: number;
  distinctEvidenceTicks: number[];
  evidenceRefs: string[];
  seenFeedbackIds: string[];
  firstEvidenceTick?: number;
  lastEvidenceTick?: number;
  lastObservedAtTick?: number;
  lastLocation?: TemporalEvidenceLocation;
  resetCount: number;
  lastResetReason?: string;
  updatedAtTick: number;
  version: number;
}

export interface TemporalEvidenceObservation {
  configured: boolean;
  satisfied: boolean;
  changed: boolean;
  reason: string;
  evidenceRefs: string[];
  state?: TemporalEvidenceLedgerState;
}

export interface ObserveTemporalEvidenceInput {
  taskGoal: TaskGoal;
  command: CommandLedgerEntry;
  feedback: EngineFeedback[];
  tickId: number;
}

export function temporalEvidenceRuleFromCriteria(
  criteria: Record<string, unknown>,
): TemporalEvidenceRule | undefined {
  const raw = objectRecord(criteria.temporalEvidence) ?? objectRecord(criteria.eventEvidence);
  if (!raw) return undefined;
  return {
    ruleId: stringValue(raw.ruleId) ?? "temporal-evidence",
    eventTypes: stringArray(raw.eventTypes ?? raw.events),
    sourceParam: stringValue(raw.sourceParam) ?? "observedBy",
    targetParam: stringValue(raw.targetParam) ?? "targetId",
    sourceFields: stringArray(raw.sourceFields).length > 0
      ? stringArray(raw.sourceFields)
      : DEFAULT_SOURCE_FIELDS,
    targetFields: stringArray(raw.targetFields).length > 0
      ? stringArray(raw.targetFields)
      : DEFAULT_TARGET_FIELDS,
    after: raw.after === "goal_created" ? "goal_created" : "command_accepted",
    excludePreconditionEventIds: raw.excludePreconditionEventIds !== false,
    locationRequired: raw.locationRequired === true,
    minValidEvents: positiveInteger(raw.minValidEvents ?? raw.minCount, 1),
    minDistinctTicks: positiveInteger(raw.minDistinctTicks, 1),
    maxGapTicks: optionalPositiveInteger(raw.maxGapTicks),
    maxLocationJumpMeters: optionalPositiveNumber(raw.maxLocationJumpMeters),
  };
}

export class TemporalEvidenceLedger {
  #states = new Map<string, TemporalEvidenceLedgerState>();

  list(): TemporalEvidenceLedgerState[] {
    return Array.from(this.#states.values()).map((state) => cloneState(state));
  }

  get(ledgerKey: string): TemporalEvidenceLedgerState | undefined {
    const state = this.#states.get(ledgerKey);
    return state ? cloneState(state) : undefined;
  }

  restore(states: Iterable<TemporalEvidenceLedgerState>): void {
    for (const candidate of states) {
      if (!candidate.ledgerKey || !candidate.taskGoalId || !candidate.ruleId) continue;
      const existing = this.#states.get(candidate.ledgerKey);
      if (existing && existing.version > candidate.version) continue;
      this.#states.set(candidate.ledgerKey, cloneState(candidate));
    }
  }

  restoreFromJournal(
    events: Iterable<{ type: string; state?: TemporalEvidenceLedgerState }>,
  ): void {
    this.restore(
      Array.from(events)
        .filter((event): event is { type: string; state: TemporalEvidenceLedgerState } =>
          event.type === "temporal_evidence.updated" && Boolean(event.state),
        )
        .map((event) => event.state),
    );
  }

  observe(input: ObserveTemporalEvidenceInput): TemporalEvidenceObservation {
    const rule = temporalEvidenceRuleFromCriteria(input.taskGoal.successCriteria);
    if (!rule) {
      return {
        configured: false,
        satisfied: false,
        changed: false,
        reason: "TaskGoal has no temporal evidence rule",
        evidenceRefs: [],
      };
    }

    const sourceId = stringAtPath(input.taskGoal.executorParams, rule.sourceParam);
    const targetId = stringAtPath(input.taskGoal.executorParams, rule.targetParam);
    if (!sourceId || !targetId) {
      return {
        configured: true,
        satisfied: false,
        changed: false,
        reason: `temporal evidence binding missing: ${!sourceId ? rule.sourceParam : rule.targetParam}`,
        evidenceRefs: [],
      };
    }

    const ledgerKey = [input.taskGoal.taskGoalId, rule.ruleId, sourceId, targetId]
      .map(encodeURIComponent)
      .join("|");
    const existing = this.#states.get(ledgerKey);
    const state: TemporalEvidenceLedgerState = existing
      ? cloneState(existing)
      : {
          ledgerKey,
          taskGoalId: input.taskGoal.taskGoalId,
          ruleId: rule.ruleId,
          sourceId,
          targetId,
          status: "collecting",
          validEventCount: 0,
          distinctEvidenceTicks: [],
          evidenceRefs: [],
          seenFeedbackIds: [],
          resetCount: 0,
          updatedAtTick: input.tickId,
          version: 0,
        };
    const before = JSON.stringify(state);

    if (
      state.status !== "satisfied" &&
      rule.maxGapTicks !== undefined &&
      state.lastObservedAtTick !== undefined &&
      input.tickId - state.lastObservedAtTick > rule.maxGapTicks
    ) {
      this.#resetWindow(
        state,
        `evidence gap exceeded ${rule.maxGapTicks} runtime tick(s)`,
        input.tickId,
      );
    }

    const boundaryTick = rule.after === "goal_created"
      ? input.taskGoal.createdAtTick
      : input.command.ack?.status === "accepted"
        ? input.command.ack.receivedAtTick
        : undefined;
    if (boundaryTick !== undefined && state.status !== "satisfied") {
      const ordered = [...input.feedback].sort((left, right) =>
        left.receivedAtTick - right.receivedAtTick || left.feedbackId.localeCompare(right.feedbackId),
      );
      const excludedEventIds = rule.excludePreconditionEventIds
        ? stringArray(input.taskGoal.preconditions.eventIds)
        : [];
      for (const evidence of ordered) {
        if (state.seenFeedbackIds.includes(evidence.feedbackId)) continue;
        if (evidence.receivedAtTick < boundaryTick) continue;
        this.#rememberSeen(state, evidence.feedbackId);
        if (this.#matchesExcludedEventId(evidence, excludedEventIds)) continue;
        if (!this.#matchesEventType(evidence, rule.eventTypes)) continue;
        if (!this.#matchesBoundId(evidence.payload, rule.sourceFields, sourceId)) continue;
        if (!this.#matchesBoundId(evidence.payload, rule.targetFields, targetId)) continue;

        const location = locationFromRecord(evidence.payload);
        if (rule.locationRequired && !location) continue;
        const evidenceTick = evidenceTickFromFeedback(evidence);
        if (
          rule.maxGapTicks !== undefined &&
          state.lastEvidenceTick !== undefined &&
          evidenceTick - state.lastEvidenceTick > rule.maxGapTicks
        ) {
          this.#resetWindow(
            state,
            `evidence tick gap exceeded ${rule.maxGapTicks}`,
            input.tickId,
          );
        }
        if (
          location &&
          state.lastLocation &&
          rule.maxLocationJumpMeters !== undefined &&
          geographicDistanceMeters(state.lastLocation, location) > rule.maxLocationJumpMeters
        ) {
          this.#resetWindow(
            state,
            `evidence location jump exceeded ${rule.maxLocationJumpMeters}m`,
            input.tickId,
          );
        }

        state.validEventCount += 1;
        state.distinctEvidenceTicks = Array.from(
          new Set([...state.distinctEvidenceTicks, evidenceTick]),
        ).sort((left, right) => left - right);
        state.evidenceRefs = appendBounded(
          state.evidenceRefs,
          evidence.feedbackId,
          MAX_EVIDENCE_REFS,
        );
        state.firstEvidenceTick ??= evidenceTick;
        state.lastEvidenceTick = evidenceTick;
        state.lastObservedAtTick = evidence.receivedAtTick;
        if (location) state.lastLocation = location;
        if (
          state.validEventCount >= rule.minValidEvents &&
          state.distinctEvidenceTicks.length >= rule.minDistinctTicks
        ) {
          state.status = "satisfied";
          break;
        }
      }
    }

    const changed = before !== JSON.stringify(state);
    if (changed) {
      state.updatedAtTick = input.tickId;
      state.version += 1;
      this.#states.set(ledgerKey, cloneState(state));
    } else if (!existing) {
      this.#states.set(ledgerKey, cloneState(state));
    }

    const progress = `${state.validEventCount}/${rule.minValidEvents} event(s), ` +
      `${state.distinctEvidenceTicks.length}/${rule.minDistinctTicks} distinct tick(s)`;
    return {
      configured: true,
      satisfied: state.status === "satisfied",
      changed,
      reason: state.status === "satisfied"
        ? `temporal evidence satisfied: ${progress}`
        : `collecting temporal evidence: ${progress}`,
      evidenceRefs: [...state.evidenceRefs],
      state: cloneState(state),
    };
  }

  #resetWindow(state: TemporalEvidenceLedgerState, reason: string, tickId: number): void {
    state.status = "collecting";
    state.validEventCount = 0;
    state.distinctEvidenceTicks = [];
    state.evidenceRefs = [];
    state.firstEvidenceTick = undefined;
    state.lastEvidenceTick = undefined;
    state.lastObservedAtTick = undefined;
    state.lastLocation = undefined;
    state.resetCount += 1;
    state.lastResetReason = reason;
    state.updatedAtTick = tickId;
  }

  #rememberSeen(state: TemporalEvidenceLedgerState, feedbackId: string): void {
    state.seenFeedbackIds = appendBounded(
      state.seenFeedbackIds,
      feedbackId,
      MAX_SEEN_FEEDBACK_IDS,
    );
  }

  #matchesEventType(feedback: EngineFeedback, expected: string[]): boolean {
    if (expected.length === 0) return true;
    const candidates = [
      feedback.type,
      stringValue(feedback.payload.type),
      stringValue(feedback.payload.eventType),
      stringValue(feedback.payload.event_type),
    ].filter((value): value is string => Boolean(value))
      .map((value) => value.toLowerCase());
    return expected.some((value) => candidates.includes(value.toLowerCase()));
  }

  #matchesBoundId(payload: Record<string, unknown>, fields: string[], expected: string): boolean {
    return fields.some((field) => valuesForField(payload, field).includes(expected));
  }

  #matchesExcludedEventId(feedback: EngineFeedback, excluded: string[]): boolean {
    if (excluded.length === 0) return false;
    const candidates = [
      feedback.feedbackId,
      stringValue(feedback.payload.eventId),
      stringValue(feedback.payload.id),
    ].filter((value): value is string => Boolean(value));
    return candidates.some((candidate) => excluded.includes(candidate));
  }
}

function evidenceTickFromFeedback(feedback: EngineFeedback): number {
  const payloadTick = numberValue(feedback.payload.lastTickId) ??
    numberValue(feedback.payload.tickId) ??
    numberValue(feedback.payload.frameId) ??
    numberValue(feedback.payload.simTime);
  return payloadTick ?? feedback.simTime ?? feedback.receivedAtTick;
}

function valuesForField(value: unknown, field: string, depth = 0): string[] {
  if (!value || typeof value !== "object" || depth > 5) return [];
  const record = value as Record<string, unknown>;
  const direct = stringValue(record[field]);
  const nested = Object.values(record).flatMap((entry) => valuesForField(entry, field, depth + 1));
  return Array.from(new Set([...(direct ? [direct] : []), ...nested]));
}

function locationFromRecord(value: unknown, depth = 0): TemporalEvidenceLocation | undefined {
  if (!value || typeof value !== "object" || depth > 5) return undefined;
  const record = value as Record<string, unknown>;
  const lon = numberValue(record.lon ?? record.longitude ?? record.lng);
  const lat = numberValue(record.lat ?? record.latitude);
  if (lon !== undefined && lat !== undefined && isUsableGeographicCoordinate(lon, lat)) {
    return { lon, lat };
  }
  const preferredKeys = ["location", "position", "latestLocation", "targetLocation", "coordinates"];
  for (const key of preferredKeys) {
    const nested = locationFromRecord(record[key], depth + 1);
    if (nested) return nested;
  }
  for (const nestedValue of Object.values(record)) {
    const nested = locationFromRecord(nestedValue, depth + 1);
    if (nested) return nested;
  }
  return undefined;
}

function stringAtPath(record: Record<string, unknown>, path: string): string | undefined {
  let current: unknown = record;
  for (const part of path.split(".").filter(Boolean)) {
    if (!current || typeof current !== "object") return undefined;
    current = (current as Record<string, unknown>)[part];
  }
  return stringValue(current);
}

function appendBounded(values: string[], value: string, limit: number): string[] {
  if (values.includes(value)) return values;
  return [...values, value].slice(-limit);
}

function cloneState(state: TemporalEvidenceLedgerState): TemporalEvidenceLedgerState {
  return {
    ...state,
    distinctEvidenceTicks: [...state.distinctEvidenceTicks],
    evidenceRefs: [...state.evidenceRefs],
    seenFeedbackIds: [...state.seenFeedbackIds],
    lastLocation: state.lastLocation ? { ...state.lastLocation } : undefined,
  };
}

function objectRecord(value: unknown): Record<string, unknown> | undefined {
  return value && typeof value === "object" && !Array.isArray(value)
    ? value as Record<string, unknown>
    : undefined;
}

function stringValue(value: unknown): string | undefined {
  return typeof value === "string" && value.trim().length > 0 ? value.trim() : undefined;
}

function stringArray(value: unknown): string[] {
  if (Array.isArray(value)) {
    return value.filter((entry): entry is string =>
      typeof entry === "string" && entry.trim().length > 0,
    ).map((entry) => entry.trim());
  }
  const single = stringValue(value);
  return single ? [single] : [];
}

function numberValue(value: unknown): number | undefined {
  if (typeof value === "number" && Number.isFinite(value)) return value;
  if (typeof value === "string" && value.trim().length > 0) {
    const parsed = Number(value);
    return Number.isFinite(parsed) ? parsed : undefined;
  }
  return undefined;
}

function positiveInteger(value: unknown, fallback: number): number {
  const parsed = numberValue(value);
  return parsed !== undefined && parsed > 0 ? Math.floor(parsed) : fallback;
}

function optionalPositiveInteger(value: unknown): number | undefined {
  const parsed = numberValue(value);
  return parsed !== undefined && parsed > 0 ? Math.floor(parsed) : undefined;
}

function optionalPositiveNumber(value: unknown): number | undefined {
  const parsed = numberValue(value);
  return parsed !== undefined && parsed > 0 ? parsed : undefined;
}
