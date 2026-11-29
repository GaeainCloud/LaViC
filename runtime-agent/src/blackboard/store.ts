// ---------------------------------------------------------------------------
// MIR-162 §4.2 — BlackboardStore: revisioned fact store
// ---------------------------------------------------------------------------

import type { BlackboardFact } from "./facts.js";
import { newFactId } from "./facts.js";

export interface BlackboardStore {
  appendFact<T>(fact: Omit<BlackboardFact<T>, "factId" | "revision">): BlackboardFact<T>;
  appendFacts<T>(facts: Array<Omit<BlackboardFact<T>, "factId" | "revision">>): BlackboardFact<T>[];
  read<T>(region: string, key: string): BlackboardFact<T> | undefined;
  readRegion<T>(region: string): Map<string, BlackboardFact<T>>;
  freeze(tickId: number): FrozenBlackboardView;
  currentRevision(): number;
  /** Return number of active (non-tombstone) entries */
  entryCount(): number;
  /** Simple count of all accumulated facts */
  totalFactCount(): number;
  /** Number of facts retained in the bounded in-memory replay cache. */
  retainedFactCount(): number;
  /** Clear all state (for testing) */
  clear(): void;
}

export interface FrozenBlackboardView {
  readonly tickId: number;
  readonly revision: number;
  readonly regions: ReadonlyMap<string, ReadonlyMap<string, BlackboardFact>>;
}

/**
 * In-memory FactStore — the canonical blackboard data store.
 *
 * Maintains:
 * - Per-region maps of active (non-tombstone) facts
 * - A monotonically-increasing global revision counter
 * - An in-memory journal array (hot cache) for replay
 *
 * Tombstone facts: are stored in the journal but filtered out of read()/readRegion().
 */
export class FactStore implements BlackboardStore {
  static readonly DEFAULT_MAX_JOURNAL_FACTS = 4096;

  #regions = new Map<string, Map<string, BlackboardFact>>();
  #journal: BlackboardFact[] = [];
  #revision = 0;
  #totalFactCount = 0;
  #maxJournalFacts: number;

  constructor(options: { maxJournalFacts?: number } = {}) {
    const configured = options.maxJournalFacts ?? FactStore.DEFAULT_MAX_JOURNAL_FACTS;
    this.#maxJournalFacts = Number.isFinite(configured)
      ? Math.max(0, Math.floor(configured))
      : FactStore.DEFAULT_MAX_JOURNAL_FACTS;
  }

  appendFact<T>(
    fact: Omit<BlackboardFact<T>, "factId" | "revision">,
  ): BlackboardFact<T> {
    const revision = ++this.#revision;
    const factId = newFactId();
    const full: BlackboardFact<T> = { ...fact, factId, revision } as unknown as BlackboardFact<T>;

    this.#totalFactCount += 1;
    if (this.#maxJournalFacts > 0) {
      this.#journal.push(full as BlackboardFact);
      if (this.#journal.length > this.#maxJournalFacts) {
        this.#journal.splice(0, this.#journal.length - this.#maxJournalFacts);
      }
    }

    // Active region: only non-tombstone facts
    if (!full.tombstone) {
      let region = this.#regions.get(full.region);
      if (!region) {
        region = new Map();
        this.#regions.set(full.region, region);
      }
      region.set(full.key, full as BlackboardFact);
    } else {
      // Tombstone: remove any existing active entry with same key
      const region = this.#regions.get(full.region);
      if (region) {
        region.delete(full.key);
      }
    }

    return full;
  }

  appendFacts<T>(
    facts: Array<Omit<BlackboardFact<T>, "factId" | "revision">>,
  ): BlackboardFact<T>[] {
    return facts.map((f) => this.appendFact(f));
  }

  read<T>(region: string, key: string): BlackboardFact<T> | undefined {
    return this.#regions.get(region)?.get(key) as BlackboardFact<T> | undefined;
  }

  readRegion<T>(region: string): Map<string, BlackboardFact<T>> {
    const active = this.#regions.get(region);
    if (!active) return new Map();
    return new Map(active) as Map<string, BlackboardFact<T>>;
  }

  freeze(tickId: number): FrozenBlackboardView {
    // Deep-copy all region maps
    const regions = new Map<string, ReadonlyMap<string, BlackboardFact>>();
    for (const [name, map] of this.#regions) {
      regions.set(name, new Map(map));
    }
    return {
      tickId,
      revision: this.#revision,
      regions,
    };
  }

  currentRevision(): number {
    return this.#revision;
  }

  entryCount(): number {
    let count = 0;
    for (const region of this.#regions.values()) {
      count += region.size;
    }
    return count;
  }

  totalFactCount(): number {
    return this.#totalFactCount;
  }

  retainedFactCount(): number {
    return this.#journal.length;
  }

  clear(): void {
    this.#regions.clear();
    this.#journal = [];
    this.#revision = 0;
    this.#totalFactCount = 0;
  }
}
