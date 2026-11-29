import type { RuntimeSnapshot } from "../schemas/runtime.js";
import type { BlackboardEntry } from "../schemas/blackboard.js";
import type { FactType, BlackboardFact } from "../blackboard/facts.js";
import { FactStore } from "../blackboard/store.js";
import type { FrozenBlackboardView } from "../blackboard/store.js";
import { ingestSnapshot, activeIdSet, type IdSet } from "../blackboard/ingest-reducer.js";
import { isTodoItem, type TodoItem } from "./todo-types.js";

// ---------------------------------------------------------------------------
// Region mapping (injected, not hardcoded)
// ---------------------------------------------------------------------------

export interface BlackboardRegionMapping {
  sourceField: string;
  keyFields: string[];
  preserve?: boolean;
}

export interface BlackboardMetadataMapping {
  field: string;
  key: string;
}

export const DEFAULT_REGION_MAPPING: BlackboardRegionMapping[] = [
  { sourceField: "platforms", keyFields: ["id", "agentId"] },
  { sourceField: "tracks", keyFields: ["id", "agentId"] },
  { sourceField: "targets", keyFields: ["id", "targetId", "agentId"] },
  { sourceField: "formations", keyFields: ["id", "formationId", "agentId"] },
  { sourceField: "resourceState", keyFields: ["agentId", "id"] },
  { sourceField: "recentEvents", keyFields: ["eventId", "id", "commandId"] },
  { sourceField: "commandAcks", keyFields: ["commandId", "id"] },
];

export const DEFAULT_METADATA_MAPPING: BlackboardMetadataMapping[] = [
  { field: "recordSig", key: "recordSig" },
  { field: "simTime", key: "simTime" },
  { field: "stepFreq", key: "stepFreq" },
  { field: "health", key: "health" },
];

// ---------------------------------------------------------------------------
// Blackboard interfaces (backward-compatible facade)
// ---------------------------------------------------------------------------

export interface BlackboardRegion {
  name: string;
  entries: Map<string, BlackboardEntry>;
  preserved: boolean;
}

export interface BlackboardView {
  include: string[];
  exclude: string[];
}

export interface Blackboard {
  write(region: string, key: string, value: unknown, provenance: { agentId: string }): BlackboardEntry;
  read<T>(region: string, key: string): BlackboardEntry<T> | undefined;
  readRegion(region: string): Map<string, BlackboardEntry>;
  delta(sinceVersions: Map<string, number>): BlackboardEntry[];
  readVisible(agentId: string, view: BlackboardView): BlackboardEntry[];
  populateFromSnapshot(snapshot: RuntimeSnapshot, tickId: number): void;
  prune(currentTick: number): void;
  clear(): void;
  readonly globalVersion: number;
}

// ---------------------------------------------------------------------------
// InMemoryBlackboard — backward-compatible facade delegating to FactStore
// ---------------------------------------------------------------------------

export class InMemoryBlackboard implements Blackboard {
  #store = new FactStore();
  #regionMappings: BlackboardRegionMapping[];
  #metadataMappings: BlackboardMetadataMapping[];
  #tickId = 0;
  #previousActiveIds: IdSet | undefined;
  /** Legacy preserved regions for prune compatibility */
  #preservedRegions = new Set<string>();

  constructor(input?: {
    regionMappings?: BlackboardRegionMapping[];
    metadataMappings?: BlackboardMetadataMapping[];
  }) {
    this.#regionMappings = input?.regionMappings ?? DEFAULT_REGION_MAPPING;
    this.#metadataMappings = input?.metadataMappings ?? DEFAULT_METADATA_MAPPING;
  }

  get globalVersion(): number {
    return this.#store.currentRevision();
  }

  write(
    region: string,
    key: string,
    value: unknown,
    provenance: { agentId: string },
  ): BlackboardEntry {
    return this.writeFact(region, key, value, provenance);
  }

  writeFact(
    region: string,
    key: string,
    value: unknown,
    provenance: { agentId: string },
    options?: {
      factType?: FactType;
      source?: BlackboardFact["source"];
      tombstone?: boolean;
    },
  ): BlackboardEntry {
    const fact = this.#store.appendFact({
      factType: options?.factType ?? "world.entity",
      region,
      key,
      tickId: this.#tickId,
      simTime: 0,
      source: options?.source ?? "runtime",
      provenance: { agentId: provenance.agentId },
      value,
      tombstone: options?.tombstone ?? false,
    });
    return {
      key: fact.key,
      value: fact.value,
      region: fact.region,
      version: fact.revision,
      writtenBy: provenance.agentId,
      writtenAtTick: fact.tickId,
    };
  }

  read<T>(region: string, key: string): BlackboardEntry<T> | undefined {
    const fact = this.#store.read<unknown>(region, key);
    if (!fact) return undefined;
    return {
      key: fact.key,
      value: fact.value as T,
      region: fact.region,
      version: fact.revision,
      writtenBy: fact.provenance.agentId ?? "system",
      writtenAtTick: fact.tickId,
    };
  }

  readRegion(region: string): Map<string, BlackboardEntry> {
    const facts = this.#store.readRegion<unknown>(region);
    const result = new Map<string, BlackboardEntry>();
    for (const [key, fact] of facts) {
      result.set(key, {
        key: fact.key,
        value: fact.value,
        region: fact.region,
        version: fact.revision,
        writtenBy: fact.provenance.agentId ?? "system",
        writtenAtTick: fact.tickId,
      });
    }
    return result;
  }

  delta(sinceVersions: Map<string, number>): BlackboardEntry[] {
    const result: BlackboardEntry[] = [];
    for (const regionName of sinceVersions.keys()) {
      const facts = this.#store.readRegion<unknown>(regionName);
      for (const [, fact] of facts) {
        result.push({
          key: fact.key,
          value: fact.value,
          region: fact.region,
          version: fact.revision,
          writtenBy: fact.provenance.agentId ?? "system",
          writtenAtTick: fact.tickId,
        });
      }
    }
    return result;
  }

  readVisible(_agentId: string, view: BlackboardView): BlackboardEntry[] {
    const result: BlackboardEntry[] = [];
    const includeSet = view.include.length > 0 ? new Set(view.include) : null;
    const excludeSet = view.exclude.length > 0 ? new Set(view.exclude) : null;

    const allRegions = ["platforms", "tracks", "targets", "formations", "resourceState", "recentEvents", "commandAcks", "snapshot", "todo"];
    for (const region of allRegions) {
      const facts = this.#store.readRegion<unknown>(region);
      for (const [, fact] of facts) {
        const fullKey = `${fact.region}.${fact.key}`;
        if (excludeSet && this.#matchesAny(fullKey, excludeSet)) continue;
        if (includeSet && !this.#matchesAny(fullKey, includeSet)) continue;
        result.push({
          key: fact.key,
          value: fact.value,
          region: fact.region,
          version: fact.revision,
          writtenBy: fact.provenance.agentId ?? "system",
          writtenAtTick: fact.tickId,
        });
      }
    }
    return result;
  }

  // MIR-162: ingest with tombstone generation
  populateFromSnapshot(snapshot: RuntimeSnapshot, tickId: number): void {
    this.#tickId = tickId;

    const facts = ingestSnapshot(
      snapshot,
      tickId,
      this.#regionMappings,
      this.#metadataMappings,
      this.#previousActiveIds,
    );

    this.#store.appendFacts(facts);

    // Track preserved regions
    for (const mapping of this.#regionMappings) {
      if (mapping.preserve) this.#preservedRegions.add(mapping.sourceField);
    }
    this.#preservedRegions.add("snapshot");

    // Remember active IDs for next tick's tombstone detection
    this.#previousActiveIds = activeIdSet(this.#regionMappings, snapshot);
  }

  /** MIR-162: return frozen immutable view at current revision */
  freeze(): FrozenBlackboardView {
    return this.#store.freeze(this.#tickId);
  }

  /** MIR-162: expose internal FactStore for PlanReducer */
  getStore() { return this.#store; }

  readTodoRegion(): TodoItem[] {
    return Array.from(this.readRegion("todo").values())
      .map((entry) => entry.value)
      .filter(isTodoItem)
      .sort((left, right) => {
        if (left.state !== right.state) {
          return left.state.localeCompare(right.state);
        }
        if (right.priority !== left.priority) {
          return right.priority - left.priority;
        }
        return left.todoId.localeCompare(right.todoId);
      });
  }

  /** MIR-162: read active plan from blackboard */
  getActivePlan(): Record<string, unknown> | undefined {
    const fact = this.#store.read("plan", "active");
    return fact?.value as Record<string, unknown> | undefined;
  }

  /** MIR-162: load goals from scenario plan file into blackboard */
  loadGoalsFromScenario(scenario: unknown): void {
    const s = scenario as Record<string, unknown>;
    const plans = Array.isArray(s?.plans) ? s.plans as Record<string, unknown>[] : [];
    const planData = (plans[0]?.data ?? {}) as Record<string, unknown>;
    const goals = Array.isArray(planData?.goals) ? planData.goals : [];
    this.#store.appendFact({
      factType: "plan.revision",
      region: "plan",
      key: "goals",
      tickId: 0,
      simTime: 0,
      source: "runtime",
      provenance: {},
      value: { goals, policy: planData?.policy ?? {} },
    });
  }

  /** MIR-162: current store revision */
  currentRevision(): number {
    return this.#store.currentRevision();
  }

  prune(currentTick: number): void {
    // Legacy prune compatibility: tombstone entries are auto-filtered by store
    // Keep preserved regions alive by not clearing them
    void currentTick; // unused — store handles TTL via tombstone facts
  }

  clear(): void {
    this.#store.clear();
    this.#tickId = 0;
    this.#previousActiveIds = undefined;
    this.#preservedRegions.clear();
  }

  // --- private helpers ---

  #matchesAny(key: string, patterns: Set<string>): boolean {
    for (const pattern of patterns) {
      if (this.#matchPattern(key, pattern)) return true;
    }
    return false;
  }

  #matchPattern(key: string, pattern: string): boolean {
    if (pattern === "*" || pattern === "**") return true;
    if (pattern.endsWith(".*")) {
      const prefix = pattern.slice(0, -2);
      if (key === prefix || key.startsWith(prefix + ".")) return true;
    }
    if (pattern.endsWith(".**")) {
      const prefix = pattern.slice(0, -3);
      if (key === prefix || key.startsWith(prefix + ".")) return true;
    }
    return key === pattern;
  }
}
