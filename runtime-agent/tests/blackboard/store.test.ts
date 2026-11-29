// MIR-162 RA-BB-001, RA-BB-002
import { describe, it, expect } from "vitest";
import { FactStore } from "../../src/blackboard/store.js";

describe("FactStore", () => {
  // RA-BB-001: appendFact revision monotonically increases
  it("RA-BB-001: appendFact produces monotonically increasing revisions", () => {
    const store = new FactStore();

    const f1 = store.appendFact({
      factType: "world.entity",
      region: "platforms",
      key: "P-1",
      tickId: 1,
      simTime: 100,
      source: "snapshot",
      provenance: {},
      value: { entityId: "P-1", data: {} },
    });

    const f2 = store.appendFact({
      factType: "world.entity",
      region: "platforms",
      key: "P-2",
      tickId: 1,
      simTime: 100,
      source: "snapshot",
      provenance: {},
      value: { entityId: "P-2", data: {} },
    });

    const f3 = store.appendFact({
      factType: "world.entity",
      region: "targets",
      key: "T-1",
      tickId: 2,
      simTime: 200,
      source: "snapshot",
      provenance: {},
      value: { entityId: "T-1", data: {} },
    });

    expect(f1.revision).toBe(1);
    expect(f2.revision).toBe(2);
    expect(f3.revision).toBe(3);
    expect(store.currentRevision()).toBe(3);
  });

  // RA-BB-002: freeze view is immutable — later appends don't affect frozen view
  it("RA-BB-002: freeze provides immutable view", () => {
    const store = new FactStore();

    store.appendFact({
      factType: "world.entity",
      region: "platforms",
      key: "P-1",
      tickId: 1,
      simTime: 100,
      source: "snapshot",
      provenance: {},
      value: { entityId: "P-1" },
    });

    const frozen = store.freeze(1);
    expect(frozen.revision).toBe(1);
    expect(frozen.tickId).toBe(1);

    // Append after freeze
    store.appendFact({
      factType: "world.entity",
      region: "targets",
      key: "T-1",
      tickId: 2,
      simTime: 200,
      source: "snapshot",
      provenance: {},
      value: { entityId: "T-1" },
    });

    // Frozen view should NOT contain the new fact
    expect(frozen.regions.has("targets")).toBe(false);

    // Store should reflect the new state
    expect(store.currentRevision()).toBe(2);
    expect(store.read("targets", "T-1")).toBeDefined();
  });

  // Tombstone: reading a tombstoned key returns undefined
  it("tombstone fact removes active entry", () => {
    const store = new FactStore();

    store.appendFact({
      factType: "world.entity",
      region: "platforms",
      key: "P-1",
      tickId: 1,
      simTime: 100,
      source: "snapshot",
      provenance: {},
      value: { entityId: "P-1" },
    });

    expect(store.read("platforms", "P-1")).toBeDefined();

    // Write tombstone
    store.appendFact({
      factType: "world.tombstone",
      region: "platforms",
      key: "P-1",
      tickId: 2,
      simTime: 200,
      source: "snapshot",
      provenance: {},
      value: { entityId: "P-1", vanishedAtTick: 2 },
      tombstone: true,
    });

    // Tombstone removes from active region
    expect(store.read("platforms", "P-1")).toBeUndefined();
  });

  it("bounds the replay cache while preserving lifetime revisions and active facts", () => {
    const store = new FactStore({ maxJournalFacts: 3 });
    for (let index = 0; index < 10; index += 1) {
      store.appendFact({
        factType: "world.entity",
        region: "platforms",
        key: `P-${index}`,
        tickId: index,
        simTime: index,
        source: "snapshot",
        provenance: {},
        value: { entityId: `P-${index}` },
      });
    }

    expect(store.totalFactCount()).toBe(10);
    expect(store.currentRevision()).toBe(10);
    expect(store.retainedFactCount()).toBe(3);
    expect(store.entryCount()).toBe(10);
    expect(store.read("platforms", "P-0")).toBeDefined();
  });
});
