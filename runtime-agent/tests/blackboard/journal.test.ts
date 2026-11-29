// MIR-162 RA-BB-005
import { describe, it, expect } from "vitest";
import { mkdtempSync, rmSync } from "node:fs";
import { tmpdir } from "node:os";
import { Journal } from "../../src/blackboard/journal.js";
import { FactStore } from "../../src/blackboard/store.js";

describe("Journal", () => {
  // RA-BB-005: journal replay rebuilds store matching original
  it("RA-BB-005: journal replay restores facts", async () => {
    const dir = mkdtempSync(`${tmpdir()}/bb-journal-test-`);

    try {
      const journal = new Journal(dir, "test_recsig");
      const originalStore = new FactStore();

      // Write facts
      const f1 = originalStore.appendFact({
        factType: "world.entity",
        region: "platforms",
        key: "P-1",
        tickId: 1,
        simTime: 100,
        source: "snapshot",
        provenance: {},
        value: { entityId: "P-1", displayName: "Fighter-1" },
      });
      await journal.append(f1);

      const tombstone = originalStore.appendFact({
        factType: "world.tombstone",
        region: "targets",
        key: "T-1",
        tickId: 2,
        simTime: 200,
        source: "snapshot",
        provenance: {},
        value: { entityId: "T-1", vanishedAtTick: 2 },
        tombstone: true,
      });
      await journal.append(tombstone);

      const f3 = originalStore.appendFact({
        factType: "world.entity",
        region: "targets",
        key: "T-2",
        tickId: 3,
        simTime: 300,
        source: "snapshot",
        provenance: {},
        value: { entityId: "T-2", displayName: "Target-2" },
      });
      await journal.append(f3);

      // Replay into a new store
      const rebuilt = new FactStore();
      const replayed: Array<Parameters<FactStore["appendFact"]>[0]> = [];
      for await (const fact of journal.replay()) {
        const { factId: _, revision: __, ...rest } = fact as unknown as { factId: string; revision: number; [k: string]: unknown };
        replayed.push(rest as unknown as Parameters<FactStore["appendFact"]>[0]);
      }

      for (const f of replayed) {
        rebuilt.appendFact(f);
      }

      // Verify rebuilt store matches
      expect(rebuilt.currentRevision()).toBeGreaterThanOrEqual(1);
      const rebuiltP1 = rebuilt.read("platforms", "P-1");
      expect(rebuiltP1).toBeDefined();
      expect((rebuiltP1?.value as Record<string, unknown>)?.entityId).toBe("P-1");

      // T-1 should not be active (tombstoned)
      expect(rebuilt.read("targets", "T-1")).toBeUndefined();

      // T-2 should be active
      const rebuiltT2 = rebuilt.read("targets", "T-2");
      expect(rebuiltT2).toBeDefined();
      expect((rebuiltT2?.value as Record<string, unknown>)?.entityId).toBe("T-2");
    } finally {
      rmSync(dir, { recursive: true, force: true });
    }
  });
});
