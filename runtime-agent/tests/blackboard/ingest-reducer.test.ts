// MIR-162 RA-BB-003, RA-BB-004
import { describe, it, expect } from "vitest";
import { ingestSnapshot, activeIdSet } from "../../src/blackboard/ingest-reducer.js";
import { DEFAULT_REGION_MAPPING, DEFAULT_METADATA_MAPPING } from "../../src/runtime/blackboard.js";
import type { RuntimeSnapshot } from "../../src/schemas/runtime.js";

function makeSnapshot(overrides: Partial<RuntimeSnapshot> = {}): RuntimeSnapshot {
  return {
    recordSig: "test",
    sessionId: "s1",
    tickTime: 1,
    simTime: 100,
    stepFreq: 1,
    schemaVersion: "v1",
    platforms: [],
    tracks: [],
    targets: [],
    formations: [],
    resourceState: [],
    recentEvents: [],
    commandAcks: [],
    health: { gaeactor: "running" },
    ...overrides,
  };
}

describe("IngestReducer", () => {
  // RA-BB-003: snapshot new entity writes world fact with lastSeenTick
  it("RA-BB-003: new entity in snapshot writes world.entity fact", () => {
    const snapshot = makeSnapshot({
      targets: [
        { id: "T-1", targetType: "bunker", targetId: "T-1" },
      ],
    });

    const facts = ingestSnapshot(snapshot, 1, DEFAULT_REGION_MAPPING, DEFAULT_METADATA_MAPPING);

    const targetFacts = facts.filter((f) => f.region === "targets");
    expect(targetFacts.length).toBe(1);

    const tf = targetFacts[0];
    expect(tf.factType).toBe("world.entity");
    expect(tf.key).toBe("T-1");
    expect(tf.observedTick).toBe(1);
    expect(tf.lastSeenTick).toBe(1);
    expect(tf.tombstone).toBe(false);
  });

  // RA-BB-004: vanished entity writes world.tombstone
  it("RA-BB-004: vanished entity writes tombstone", () => {
    // Tick 1: has T-1
    const s1 = makeSnapshot({
      targets: [
        { id: "T-1", targetType: "bunker", targetId: "T-1" },
      ],
    });
    const ids1 = activeIdSet(DEFAULT_REGION_MAPPING, s1);

    // Tick 2: no T-1
    const s2 = makeSnapshot({
      targets: [],
    });
    const facts = ingestSnapshot(s2, 2, DEFAULT_REGION_MAPPING, DEFAULT_METADATA_MAPPING, ids1);

    const tombstoneFacts = facts.filter((f) => f.factType === "world.tombstone");
    expect(tombstoneFacts.length).toBe(1);

    const tf = tombstoneFacts[0];
    expect(tf.key).toBe("T-1");
    expect(tf.region).toBe("targets");
    expect(tf.tombstone).toBe(true);
  });

  // Metadata fact
  it("produces runtime.snapshot metadata fact", () => {
    const snapshot = makeSnapshot();
    const facts = ingestSnapshot(snapshot, 1, DEFAULT_REGION_MAPPING, DEFAULT_METADATA_MAPPING);

    const metaFacts = facts.filter((f) => f.region === "snapshot");
    expect(metaFacts.length).toBeGreaterThanOrEqual(1);
    expect(metaFacts[0].factType).toBe("runtime.event");
  });
});
