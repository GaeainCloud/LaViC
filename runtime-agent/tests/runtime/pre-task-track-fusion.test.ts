import { describe, expect, it } from "vitest";

import { PreTaskTrackFusionLedger } from "../../src/runtime/pre-task-track-fusion.js";
import type { RuntimeSnapshot } from "../../src/schemas/runtime.js";

describe("PreTaskTrackFusionLedger", () => {
  it("PTTF-01: confirms an opposing-IFF track only after two distinct event ticks", () => {
    const ledger = enabledLedger();
    const snapshot = baseSnapshot();
    snapshot.recentEvents = [detectionEvent("evt-10", 10)];

    const collecting = ledger.fuse(snapshot, 1);
    snapshot.recentEvents = [
      detectionEvent("evt-10", 10),
      detectionEvent("evt-11", 11),
    ];
    const confirmed = ledger.fuse(snapshot, 2);

    expect(collecting.tracks).toEqual([]);
    expect(collecting.collectingTrackCount).toBe(1);
    expect(confirmed.transitions).toEqual([
      expect.objectContaining({
        type: "confirmed",
        sourceAgentId: "blue-sensor-01",
        targetId: "red-target-01",
        distinctTickCount: 2,
        firstSeenTick: 10,
        lastSeenTick: 11,
      }),
    ]);
    expect(confirmed.tracks).toEqual([
      expect.objectContaining({
        status: "confirmed",
        confirmed: true,
        sourceIffcode: "blue",
        targetIffcode: "red",
        observationCount: 2,
        distinctTickCount: 2,
        provenance: "runtime_pre_task_track_fusion",
      }),
    ]);
  });

  it("PTTF-02: repeated delivery and same-tick events cannot fake confirmation", () => {
    const ledger = enabledLedger();
    const snapshot = baseSnapshot();
    snapshot.recentEvents = [
      detectionEvent("evt-a", 10),
      detectionEvent("evt-b", 10, "target_updated"),
    ];

    const first = ledger.fuse(snapshot, 1);
    const repeated = ledger.fuse(snapshot, 2);

    expect(first.tracks).toEqual([]);
    expect(repeated.tracks).toEqual([]);
    expect(ledger.list()).toEqual([
      expect.objectContaining({
        confirmed: false,
        observationCount: 2,
        distinctTickCount: 1,
      }),
    ]);
  });

  it("PTTF-03: rejects same-side and missing-IFF observations", () => {
    const ledger = enabledLedger();
    const sameSide = baseSnapshot();
    sameSide.platforms[1].iffcode = "blue";
    sameSide.targets[0].targetIffcode = "blue";
    sameSide.recentEvents = [detectionEvent("evt-same", 10)];
    const missingIff = baseSnapshot();
    delete missingIff.platforms[1].iffcode;
    delete missingIff.targets[0].targetIffcode;
    missingIff.recentEvents = [detectionEvent("evt-missing", 11)];

    expect(ledger.fuse(sameSide, 1).collectingTrackCount).toBe(0);
    expect(ledger.fuse(missingIff, 2).collectingTrackCount).toBe(0);
  });

  it("PTTF-03b: rejects neutral IFF even when it differs from the observer", () => {
    const ledger = enabledLedger();
    const neutral = baseSnapshot();
    neutral.platforms[1].iffcode = "000000000";
    neutral.targets[0].targetIffcode = "000000000";
    neutral.recentEvents = [detectionEvent("evt-neutral", 10)];

    expect(ledger.fuse(neutral, 1).collectingTrackCount).toBe(0);
    expect(ledger.list()).toEqual([]);
  });

  it("PTTF-04: target_removed immediately withdraws a confirmed track", () => {
    const ledger = enabledLedger();
    const snapshot = confirmedSnapshot(ledger);
    snapshot.recentEvents = [
      removalEvent("evt-remove", 12),
    ];

    const removed = ledger.fuse(snapshot, 3);

    expect(removed.tracks).toEqual([]);
    expect(removed.transitions).toEqual([
      expect.objectContaining({
        type: "removed",
        eventId: "evt-remove",
        targetId: "red-target-01",
      }),
    ]);
  });

  it("PTTF-05: expires a track without new evidence", () => {
    const ledger = enabledLedger({ maxAgeTicks: 2 });
    const snapshot = confirmedSnapshot(ledger);
    snapshot.recentEvents = [];

    const expired = ledger.fuse(snapshot, 5);

    expect(expired.tracks).toEqual([]);
    expect(expired.transitions).toEqual([
      expect.objectContaining({ type: "expired", targetId: "red-target-01" }),
    ]);
  });

  it("PTTF-06: preserves native tracks and avoids duplicate source-target pairs", () => {
    const ledger = enabledLedger();
    const snapshot = baseSnapshot();
    const nativeTrack = {
      trackId: "native-01",
      sourceAgentId: "blue-sensor-01",
      targetId: "red-target-01",
      status: "confirmed",
    };
    snapshot.tracks = [nativeTrack];
    snapshot.recentEvents = [
      detectionEvent("evt-10", 10),
      detectionEvent("evt-11", 11),
    ];

    const result = ledger.fuse(snapshot, 2);

    expect(result.nativeTrackCount).toBe(1);
    expect(result.synthesizedTrackCount).toBe(1);
    expect(result.tracks).toEqual([nativeTrack]);
  });

  it("PTTF-07: accepts fields nested in an event payload", () => {
    const ledger = enabledLedger();
    const snapshot = baseSnapshot();
    snapshot.recentEvents = [
      { eventId: "wrapped-10", type: "target_detected", payload: detectionEvent("inner-10", 10) },
      { eventId: "wrapped-11", type: "target_updated", payload: detectionEvent("inner-11", 11) },
    ];

    const result = ledger.fuse(snapshot, 2);

    expect(result.tracks).toEqual([
      expect.objectContaining({
        sourceAgentId: "blue-sensor-01",
        targetId: "red-target-01",
        distinctTickCount: 2,
      }),
    ]);
  });

  it("PTTF-08: confirms a faction-visible target on its first valid OODA update", () => {
    const ledger = oodaLedger();
    const snapshot = factionSnapshot();
    snapshot.recentEvents = [detectionEvent("add-10", 10)];
    expect(ledger.fuse(snapshot, 1)).toMatchObject({ tracks: [], collectingTrackCount: 1 });

    snapshot.recentEvents = [
      detectionEvent("add-10", 10),
      detectionEvent("update-11", 11, "target_updated"),
    ];
    const updated = ledger.fuse(snapshot, 2);
    expect(updated.transitions).toEqual([expect.objectContaining({
      type: "confirmed", sourceAgentId: "blue-sensor-01", targetId: "red-target-01",
      eventId: "update-11",
    })]);
    expect(updated.tracks).toEqual([expect.objectContaining({
      confirmed: true, status: "confirmed", sourceAgentId: "blue-sensor-01",
      targetId: "red-target-01", location: expect.objectContaining({ lon: expect.any(Number) }),
    })]);
    expect(updated.tracks[0]).not.toHaveProperty("targetIffcode");
  });

  it("PTTF-09: remove withdraws discovery and replayed updates cannot resurrect it", () => {
    const ledger = oodaLedger();
    const snapshot = factionSnapshot();
    const update = detectionEvent("update-11", 11, "target_updated");
    const remove = removalEvent("remove-12", 12);
    snapshot.recentEvents = [update];
    expect(ledger.fuse(snapshot, 1).tracks).toHaveLength(1);

    snapshot.recentEvents = [update, remove];
    const removed = ledger.fuse(snapshot, 2);
    expect(removed.tracks).toEqual([]);
    expect(removed.transitions).toEqual([expect.objectContaining({ type: "removed", eventId: "remove-12" })]);
    expect(ledger.fuse(snapshot, 3)).toMatchObject({ tracks: [], transitions: [] });

    snapshot.recentEvents = [detectionEvent("late-update-11", 11, "target_updated")];
    expect(ledger.fuse(snapshot, 4).tracks).toEqual([]);
    snapshot.recentEvents = [detectionEvent("new-update-13", 13, "target_updated")];
    expect(ledger.fuse(snapshot, 5).tracks).toHaveLength(1);
  });

  it("PTTF-10: ignores self, friendly, unowned and invalid-position updates", () => {
    const ledger = oodaLedger();
    const snapshot = factionSnapshot();
    snapshot.recentEvents = [
      { ...detectionEvent("self", 10, "target_updated"), targetId: "blue-sensor-01" },
      { ...detectionEvent("friendly", 11, "target_updated"), targetId: "blue-wing-02" },
      { ...detectionEvent("unowned", 12, "target_updated"), sourceAgentId: "other-sensor" },
      { ...detectionEvent("null-island", 13, "target_updated"), location: { lon: 0, lat: 0 } },
      { ...detectionEvent("missing-location", 14, "target_updated"), location: undefined },
    ];
    expect(ledger.fuse(snapshot, 1)).toMatchObject({ tracks: [], collectingTrackCount: 0 });
  });

  it("PTTF-11: applies update, remove and rediscovery in order within one millisecond", () => {
    const ledger = oodaLedger();
    const snapshot = factionSnapshot();
    const update = { ...detectionEvent("u1", 10, "target_updated"), observedAt: 1_000, eventSequence: 1 };
    const remove = { ...removalEvent("r1", 10), observedAt: 1_000, eventSequence: 2 };
    const rediscovery = { ...detectionEvent("u2", 10, "target_updated"), observedAt: 1_000, eventSequence: 3 };
    snapshot.recentEvents = [update, remove, rediscovery];

    const result = ledger.fuse(snapshot, 1);
    expect(result.transitions.map((transition) => transition.type)).toEqual([
      "confirmed", "removed", "confirmed",
    ]);
    expect(result.tracks).toHaveLength(1);
    expect(ledger.fuse(snapshot, 2).transitions).toEqual([]);
  });

  it("PTTF-12: retains OODA discoveries until remove and propagates resolved identity", () => {
    const ledger = enabledLedger({
      confirmationMode: "ooda_update",
      requireOpposingIff: false,
      maxAgeTicks: 1,
    });
    const snapshot = factionSnapshot();
    snapshot.recentEvents = [{
      ...detectionEvent("identified-update", 20, "target_updated"),
      targetName: "AN/MPQ-65 Radar",
      targetType: "scenario2_blue_an_mpq_65_radar",
      targetRole: "fire_control_radar",
      semanticTags: ["BLUE", "PATRIOT_RADAR", "EMITTER"],
      identityStatus: "resolved",
      identitySource: "observed_instance_metadata",
      affiliation: "opposing",
    }];

    const confirmed = ledger.fuse(snapshot, 1);
    expect(confirmed.tracks[0]).toMatchObject({
      targetName: "AN/MPQ-65 Radar",
      targetRole: "fire_control_radar",
      identityStatus: "resolved",
      affiliation: "opposing",
      discoveryStatus: "stable",
    });

    snapshot.recentEvents = [];
    expect(ledger.fuse(snapshot, 100).tracks).toHaveLength(1);
    expect(ledger.fuse(snapshot, 100).transitions).toEqual([]);
  });

  it.each([
    { type: "target_destroyed", effectState: "destroyed" },
    { type: "target_effect_changed", effectState: "destroyed" },
  ])("withdraws a confirmed OODA track on terminal engine effect $type", ({ type, effectState }) => {
    const ledger = oodaLedger();
    const snapshot = factionSnapshot();
    const update = detectionEvent("update-before-destroy", 20, "target_updated");
    snapshot.recentEvents = [update];
    expect(ledger.fuse(snapshot, 1).tracks).toHaveLength(1);

    snapshot.recentEvents = [{
      ...removalEvent("engine-destroyed", 21),
      type,
      effectState,
    }];
    const removed = ledger.fuse(snapshot, 2);
    expect(removed.tracks).toEqual([]);
    expect(removed.transitions).toEqual([
      expect.objectContaining({ type: "removed", targetId: "red-target-01", eventId: "engine-destroyed" }),
    ]);
  });

  it("withdraws a mounted-entity track when destruction is reported through its parent alias", () => {
    const ledger = oodaLedger();
    const snapshot = factionSnapshot();
    snapshot.recentEvents = [{
      ...detectionEvent("mounted-update", 30, "target_updated"),
      targetId: "mounted-radar-01",
      entityId: "mounted-radar-01",
      canonicalTargetId: "radar-platform-01",
      semanticId: "radar-platform-01",
      targetAliases: ["mounted-radar-01", "radar-platform-01"],
    }];
    expect(ledger.fuse(snapshot, 1).tracks).toEqual([
      expect.objectContaining({ targetId: "mounted-radar-01" }),
    ]);

    snapshot.recentEvents = [{
      ...removalEvent("parent-destroyed", 31),
      type: "target_destroyed",
      targetId: "radar-platform-01",
      entityId: "radar-platform-01",
      targetAliases: ["mounted-radar-01", "radar-platform-01"],
      effectState: "destroyed",
    }];
    const removed = ledger.fuse(snapshot, 2);

    expect(removed.tracks).toEqual([]);
    expect(removed.transitions).toEqual([
      expect.objectContaining({ type: "removed", targetId: "mounted-radar-01", eventId: "parent-destroyed" }),
    ]);
  });

  it("does not remove surviving same-type targets through shared metadata aliases", () => {
    const ledger = oodaLedger();
    const snapshot = factionSnapshot();
    snapshot.recentEvents = [
      {
        ...detectionEvent("update-target-a", 40, "target_updated"),
        targetId: "target-a",
        entityId: "target-a",
        targetType: "scenario2_blue_m167_vulcan",
        agentKey: "AGENTKEY_M167",
        targetAliases: ["target-a", "scenario2_blue_m167_vulcan", "AGENTKEY_M167"],
      },
      {
        ...detectionEvent("update-target-b", 40, "target_updated"),
        targetId: "target-b",
        entityId: "target-b",
        targetType: "scenario2_blue_m167_vulcan",
        agentKey: "AGENTKEY_M167",
        targetAliases: ["target-b", "scenario2_blue_m167_vulcan", "AGENTKEY_M167"],
      },
    ];
    expect(ledger.fuse(snapshot, 1).tracks.map((track) => track.targetId).sort()).toEqual([
      "target-a",
      "target-b",
    ]);

    snapshot.recentEvents = [{
      ...removalEvent("destroy-target-a", 41),
      type: "target_destroyed",
      targetId: "target-a",
      entityId: "target-a",
      targetType: "scenario2_blue_m167_vulcan",
      agentKey: "AGENTKEY_M167",
      targetAliases: ["target-a", "scenario2_blue_m167_vulcan", "AGENTKEY_M167"],
      effectState: "destroyed",
    }];

    const result = ledger.fuse(snapshot, 2);
    expect(result.tracks.map((track) => track.targetId)).toEqual(["target-b"]);
    expect(result.transitions).toEqual([
      expect.objectContaining({ type: "removed", targetId: "target-a" }),
    ]);
  });
});

function enabledLedger(
  overrides: Partial<ConstructorParameters<typeof PreTaskTrackFusionLedger>[0]> = {},
): PreTaskTrackFusionLedger {
  return new PreTaskTrackFusionLedger({
    enabled: true,
    minDistinctTicks: 2,
    maxAgeTicks: 30,
    requireOpposingIff: true,
    ...overrides,
  });
}

function oodaLedger(): PreTaskTrackFusionLedger {
  return enabledLedger({ confirmationMode: "ooda_update", requireOpposingIff: false });
}

function factionSnapshot(): RuntimeSnapshot {
  const snapshot = baseSnapshot();
  snapshot.platforms = [snapshot.platforms[0], { id: "blue-wing-02", iffcode: "blue" }];
  snapshot.targets = [{
    targetId: "red-target-01", sourceAgentId: "blue-sensor-01",
    location: { lon: 120.1, lat: 30.2, hgt: 1000 },
  }];
  return snapshot;
}

function confirmedSnapshot(ledger: PreTaskTrackFusionLedger): RuntimeSnapshot {
  const snapshot = baseSnapshot();
  snapshot.recentEvents = [detectionEvent("evt-10", 10)];
  ledger.fuse(snapshot, 1);
  snapshot.recentEvents = [detectionEvent("evt-11", 11)];
  ledger.fuse(snapshot, 2);
  return snapshot;
}

function baseSnapshot(): RuntimeSnapshot {
  return {
    recordSig: "sr-track-fusion",
    schemaVersion: "v1",
    tickTime: 0,
    simTime: 0,
    stepFreq: 1,
    platforms: [
      {
        id: "blue-sensor-01",
        agentId: "blue-sensor-01",
        iffcode: "blue",
        displayName: "Blue Sensor",
      },
      {
        id: "red-target-01",
        agentId: "red-target-01",
        iffcode: "red",
        displayName: "Red Target",
        position: { lon: 120.1, lat: 30.2, hgt: 1000 },
      },
    ],
    targets: [
      {
        id: "red-target-01",
        targetId: "red-target-01",
        sourceAgentId: "blue-sensor-01",
        sourceIffcode: "blue",
        targetIffcode: "red",
        targetName: "Red Target",
        targetType: "aircraft",
        location: { lon: 120.1, lat: 30.2, hgt: 1000 },
      },
    ],
    tracks: [],
    formations: [],
    resourceState: [],
    recentEvents: [],
    commandAcks: [],
    health: { gaeactor: "ready" },
  };
}

function detectionEvent(
  eventId: string,
  tickId: number,
  type = "target_detected",
): Record<string, unknown> {
  return {
    eventId,
    type,
    tickId,
    simTime: tickId,
    sourceAgentId: "blue-sensor-01",
    sensorId: "blue-sensor-01",
    targetId: "red-target-01",
    entityId: "red-target-01",
    location: { lon: 120.1 + tickId / 10_000, lat: 30.2, hgt: 1000 },
    confidence: 0.8,
  };
}

function removalEvent(eventId: string, tickId: number): Record<string, unknown> {
  return {
    ...detectionEvent(eventId, tickId, "target_removed"),
    type: "target_removed",
  };
}
