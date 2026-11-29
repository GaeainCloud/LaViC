import type {
  AdaptiveTickConfig,
  LoadedScenario,
  RuntimeSnapshot,
} from "../schemas/runtime.js";

// ---------------------------------------------------------------------------
// Default constants (exported so RuntimeManager can pass them in)
// ---------------------------------------------------------------------------

/**
 * Status/health strings that indicate the simulation has stopped.
 * Matched after normalizing (lowercased, whitespace/_/- removed).
 */
export const DEFAULT_STOPPED_STATUSES: string[] = [
  "stopped",
  "stopping",
  "stop",
  "finished",
  "finish",
  "completed",
  "complete",
  "terminated",
  "terminate",
  "ended",
  "end",
  "notrunning",
  "unstart",
];

/**
 * Substring patterns that indicate the simulation has stopped.
 * Checked against the lowercased normalized form of a candidate value.
 */
export const DEFAULT_STOPPED_PATTERNS: string[] = [
  "simulationstopped",
  "simulationfinished",
  "simulationterminated",
];

/**
 * Keys to probe when scanning a generic record for a stopped reason.
 * The first key whose value matches a stopped status wins.
 */
export const DEFAULT_STOPPED_FIELD_KEYS: string[] = [
  "simulationStatus",
  "status",
  "state",
  "gaeactor",
  "health",
];

// ---------------------------------------------------------------------------
// SimulationDetector
// ---------------------------------------------------------------------------

/**
 * Self-contained detector for simulation lifecycle events.
 *
 * All configuration (status lists, field keys) is injected via the
 * constructor so the RuntimeManager can override or extend them.
 */
export class SimulationDetector {
  #stoppedStatuses: ReadonlySet<string>;
  #stoppedPatterns: readonly string[];
  #stoppedFieldKeys: readonly string[];
  // MIR-162 Phase 5: hold-down ticks for adaptive cadence
  #idleTicksSinceActive = 0;
  #holdDownTicks: number;

  constructor(input?: {
    stoppedStatuses?: string[];
    stoppedPatterns?: string[];
    stoppedFieldKeys?: string[];
    /** MIR-162: number of consecutive idle ticks before dropping to idle cadence */
    holdDownTicks?: number;
  }) {
    this.#stoppedStatuses = new Set(
      (input?.stoppedStatuses ?? DEFAULT_STOPPED_STATUSES).map(
        (value) => value.trim().toLowerCase().replace(/[\s_-]+/g, ""),
      ),
    );
    this.#stoppedPatterns =
      input?.stoppedPatterns ?? DEFAULT_STOPPED_PATTERNS;
    this.#stoppedFieldKeys =
      input?.stoppedFieldKeys ?? DEFAULT_STOPPED_FIELD_KEYS;
    this.#holdDownTicks = input?.holdDownTicks ?? 3;
  }

  // -----------------------------------------------------------------------
  // Stop reason detection from a snapshot
  // -----------------------------------------------------------------------

  /**
   * Inspect a snapshot to determine whether the simulation has stopped.
   *
   * Checks:
   *  1. `snapshot.health.gaeactor` against the stopped-status set.
   *  2. Each entry in `snapshot.recentEvents` via {@link findStoppedReasonFromRecord}.
   *
   * @returns A human-readable reason string, or `null` if the simulation
   *          appears to still be running.
   */
  findStoppedReasonFromSnapshot(
    snapshot: RuntimeSnapshot,
  ): string | null {
    const healthStatus = this.#matchStoppedStatus(snapshot.health.gaeactor);
    if (healthStatus) {
      return `health.gaeactor=${healthStatus}`;
    }

    for (const event of snapshot.recentEvents) {
      const eventReason = this.findStoppedReasonFromRecord(event);
      if (eventReason) {
        return `snapshot.event:${eventReason}`;
      }
    }

    return null;
  }

  // -----------------------------------------------------------------------
  // Stop reason detection from an individual event-like record
  // -----------------------------------------------------------------------

  /**
   * Detect a stopped reason from a generic record.
   *
   * The record is expected to have at least a `type` / `eventType` / `kind`
   * field (checked first) and optionally one of the stopped-field-keys
   * {@link DEFAULT_STOPPED_FIELD_KEYS | DEFAULT_STOPPED_FIELD_KEYS}.
   */
  findStoppedReasonFromRecord(
    record: Record<string, unknown>,
  ): string | null {
    const typeStatus = this.#matchStoppedStatus(
      String(record.eventType ?? record.type ?? record.kind ?? ""),
    );
    if (typeStatus) {
      return `type=${typeStatus}`;
    }

    for (const key of this.#stoppedFieldKeys) {
      const value = record[key];
      if (typeof value !== "string") {
        continue;
      }
      const status = this.#matchStoppedStatus(value);
      if (status) {
        return `${key}=${status}`;
      }
    }

    return null;
  }

  // -----------------------------------------------------------------------
  // Adaptive cadence activation
  // -----------------------------------------------------------------------

  /**
   * Determine whether adaptive cadence should switch from idle to active
   * based on the latest snapshot content.
   *
   * Inspects `snapshot.recentEvents`, `snapshot.targets`, and
   * `snapshot.tracks` for candidate entries whose event-type and/or
   * serialized payload match the configured {@link AdaptiveTickConfig}.
   *
   * @returns A reason string describing what triggered activation, or
   *          `null` if no activation condition was met.
   */
  matchAdaptiveActivation(
    snapshot: RuntimeSnapshot,
    adaptiveTick: AdaptiveTickConfig,
  ): string | null {
    const eventTypes = new Set(
      adaptiveTick.activateOnEventTypes.map((value) => value.toLowerCase()),
    );
    const keywords = adaptiveTick.activateOnKeywords.map((value) =>
      value.toLowerCase(),
    );
    const candidates = [
      ...snapshot.recentEvents.map((event) => ({
        source: "event",
        eventType: String(event.eventType ?? event.type ?? event.kind ?? ""),
        payload: event,
      })),
      ...snapshot.targets.map((target) => ({
        source: "target",
        eventType: "target_detected",
        payload: target,
      })),
      ...snapshot.tracks.map((track) => ({
        source: "track",
        eventType: "target_detected",
        payload: track,
      })),
    ];

    for (const candidate of candidates) {
      const normalizedEventType = candidate.eventType.toLowerCase();
      if (eventTypes.size > 0 && !eventTypes.has(normalizedEventType)) {
        continue;
      }

      const serializedPayload =
        `${candidate.eventType} ${JSON.stringify(candidate.payload)}`.toLowerCase();
      const keyword = keywords.find((entry) =>
        serializedPayload.includes(entry),
      );
      if (keyword) {
        return `${candidate.source}:${candidate.eventType}:${keyword}`;
      }
      if (
        keywords.length === 0 ||
        !/[a-zA-Z\u4e00-\u9fa5]/.test(serializedPayload)
      ) {
        return `${candidate.source}:${candidate.eventType}`;
      }
    }

    return null;
  }

  // -----------------------------------------------------------------------
  // Initial tick Hz
  // -----------------------------------------------------------------------

  /**
   * Resolve the initial tick frequency for a newly loaded scenario.
   *
   * When adaptive tick is enabled the idle tick Hz is used; otherwise falls
   * back to the scenario's `tickHz` or the runtime agent `defaultTickHz`.
   */
  resolveInitialTickHz(
    scenario: LoadedScenario,
    defaultTickHz: number,
  ): number {
    const adaptiveTick = scenario.runtime.adaptiveTick;
    if (adaptiveTick?.enabled) {
      return adaptiveTick.idleTickHz;
    }

    return scenario.runtime.tickHz ?? defaultTickHz;
  }

  // -----------------------------------------------------------------------
  // Initial decision mode
  // -----------------------------------------------------------------------

  /**
   * Derive the starting decision mode for a scenario.
   *
   * Adaptive tick -> "idle"; otherwise "baseline".
   */
  initialDecisionMode(
    scenario: LoadedScenario,
  ): "idle" | "baseline" {
    return scenario.runtime.adaptiveTick?.enabled ? "idle" : "baseline";
  }

  /** MIR-162 Phase 5: check if cadence should stay active despite no current trigger */
  shouldHoldActive(isActiveThisTick: boolean): boolean {
    if (isActiveThisTick) {
      this.#idleTicksSinceActive = 0;
      return true;
    }
    this.#idleTicksSinceActive++;
    return this.#idleTicksSinceActive <= this.#holdDownTicks;
  }

  // -----------------------------------------------------------------------
  // Private helpers
  // -----------------------------------------------------------------------

  #matchStoppedStatus(value: string): string | null {
    const normalized = value.trim().toLowerCase().replace(/[\s_-]+/g, "");
    if (!normalized) {
      return null;
    }

    if (this.#stoppedStatuses.has(normalized)) {
      return value;
    }

    if (
      this.#stoppedPatterns.some((pattern) =>
        normalized.includes(pattern),
      )
    ) {
      return value;
    }

    return null;
  }
}
