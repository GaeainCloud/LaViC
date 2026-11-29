import { describe, expect, it } from "vitest";

import {
  appendTickHistory,
  MAX_TICK_HISTORY_ENTRIES,
  type TickRecord,
} from "../../src/runtime/tick-finalizer.js";

describe("tick history retention", () => {
  it("keeps a bounded history and removes repeated platform action catalogs", () => {
    const history = new Map<number, TickRecord>();
    for (let tickId = 1; tickId <= MAX_TICK_HISTORY_ENTRIES + 5; tickId += 1) {
      appendTickHistory(history, {
        tickId,
        snapshot: {
          recordSig: "record",
          tickTime: tickId,
          simTime: tickId,
          stepFreq: 1,
          schemaVersion: "v1",
          platforms: [{
            agentId: "platform-01",
            runtimeActions: [{ keyword: "fire", script: "large" }],
            actionCatalog: [{ keyword: "fire", script: "large" }],
            actions: [{ keyword: "fire", script: "large" }],
            runtimeActionCount: 1,
          }],
          tracks: [],
          targets: [],
          formations: [],
          resourceState: [],
          recentEvents: [],
          commandAcks: [],
          health: { gaeactor: "ready" },
        },
        proposals: [],
        reviewDecision: {
          tickId,
          approvedActions: [],
          approvedCommands: [],
          rejectedActions: [],
          notes: [],
        },
        dispatchResult: { recordSig: "record", tickId, results: [] },
      });
    }

    expect(history.size).toBe(MAX_TICK_HISTORY_ENTRIES);
    expect(history.has(1)).toBe(false);
    const platform = history.get(MAX_TICK_HISTORY_ENTRIES + 5)?.snapshot.platforms[0];
    expect(platform).toMatchObject({ agentId: "platform-01", runtimeActionCount: 1 });
    expect(platform).not.toHaveProperty("runtimeActions");
    expect(platform).not.toHaveProperty("actionCatalog");
    expect(platform).not.toHaveProperty("actions");
  });
});
