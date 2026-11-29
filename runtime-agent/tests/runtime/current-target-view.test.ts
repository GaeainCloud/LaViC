import { describe, expect, it } from "vitest";

import { projectCurrentTargets } from "../../src/runtime/current-target-view.js";

describe("current target view", () => {
  it("keeps a stable opposing track current when targets is temporarily empty", () => {
    expect(projectCurrentTargets({
      targets: [],
      tracks: [{
        trackId: "runtime-track-launcher-01",
        targetId: "launcher-01",
        targetName: "M901",
        targetRole: "long_range_launcher",
        affiliation: "opposing",
        identityStatus: "resolved",
        discoveryStatus: "stable",
        confirmed: true,
        lastUpdateTick: 1063,
      }],
    })).toMatchObject([{
      targetId: "launcher-01",
      targetRole: "long_range_launcher",
      discoveryStatus: "stable",
    }]);
  });

  it("removes a stable track only after explicit remove or terminal evidence", () => {
    const track = {
      trackId: "runtime-track-launcher-01",
      targetId: "launcher-01",
      affiliation: "opposing",
      identityStatus: "resolved",
      discoveryStatus: "stable",
      confirmed: true,
    };
    expect(projectCurrentTargets({
      targets: [],
      tracks: [track],
      recentEvents: [{ type: "target_removed", payload: { targetId: "launcher-01" } }],
    })).toEqual([]);
    expect(projectCurrentTargets({
      targets: [],
      tracks: [track],
      terminalTargets: [{ targetId: "launcher-01", effectState: "destroyed" }],
    })).toEqual([]);
  });

  it("deduplicates target and track records while preserving the executable target id", () => {
    const current = projectCurrentTargets({
      targets: [{
        targetId: "launcher-01",
        targetRole: "long_range_launcher",
        affiliation: "opposing",
        identityStatus: "resolved",
        lastUpdateTick: 10,
      }],
      tracks: [{
        id: "runtime-track-launcher-01",
        trackId: "runtime-track-launcher-01",
        targetId: "launcher-01",
        targetName: "M901",
        affiliation: "opposing",
        identityStatus: "resolved",
        discoveryStatus: "stable",
        confirmed: true,
        lastUpdateTick: 12,
      }],
    });
    expect(current).toHaveLength(1);
    expect(current[0]).toMatchObject({
      targetId: "launcher-01",
      trackId: "runtime-track-launcher-01",
      targetName: "M901",
      lastUpdateTick: 12,
    });
  });

  it("treats an explicit currentTargets view as authoritative over stale terminal rows", () => {
    expect(projectCurrentTargets({
      currentTargets: [{
        targetId: "launcher-current",
        targetRole: "long_range_launcher",
        affiliation: "opposing",
        identityStatus: "resolved",
        discoveryStatus: "stable",
        confirmed: true,
        lastUpdateTick: 42,
      }],
      terminalTargets: [{ targetId: "launcher-current", effectState: "destroyed" }],
      recentEvents: [{ type: "target_removed", targetId: "launcher-current", tickId: 12 }],
    })).toMatchObject([{ targetId: "launcher-current", lastUpdateTick: 42 }]);
  });
});
