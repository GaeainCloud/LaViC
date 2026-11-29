import { describe, expect, it } from "vitest";

import type { RuntimeSnapshot } from "../../src/schemas/runtime.js";
import { enrichSnapshotWorldEvents } from "../../src/runtime/world-event-display.js";

describe("world event display", () => {
  it("normalizes and aggregates low-value target echo updates", () => {
    const snapshot: RuntimeSnapshot = {
      recordSig: "sr_fire",
      schemaVersion: "v1",
      tickTime: 42,
      simTime: 120,
      stepFreq: 1,
      platforms: [
        {
          agentId: "uav-4202",
          displayName: "巡查无人机 4202",
        },
      ],
      targets: [
        { targetId: "fire-001", targetName: "火源 001" },
        { targetId: "air-4196", targetName: "运-5灭火机 4196" },
        { targetId: "air-4197", targetName: "运-5灭火机 4197" },
        { targetId: "bomb-4201", targetName: "灭火弹 4201" },
      ],
      tracks: [],
      formations: [],
      resourceState: [],
      commandAcks: [],
      health: { gaeactor: "ready" },
      recentEvents: [
        {
          eventId: "evt-detect-fire",
          type: "fire_source_detected",
          recordSig: "sr_fire",
          tickId: 42,
          simTime: 120,
          source: { subsystem: "test" },
          payload: {
            sourceAgentId: "uav-4202",
            targetId: "fire-001",
            location: { lon: 119.93, lat: 30.74, hgt: 0 },
          },
        },
        ...["air-4196", "air-4197", "bomb-4201"].map((targetId, index) => ({
          eventId: `evt-update-${index}`,
          type: "target_updated",
          recordSig: "sr_fire",
          tickId: 43 + index,
          simTime: 121 + index,
          source: { subsystem: "test" },
          payload: {
            oodaStage: "observe",
            sourceAgentId: "uav-4202",
            targetId,
            confidence: 0.8,
            distance: 900 + index,
            location: { lon: 119.94 + index * 0.001, lat: 30.75, hgt: 200 },
          },
        })),
      ],
    };

    const enriched = enrichSnapshotWorldEvents(snapshot, { domainProfile: "forest-fire" });

    expect(enriched.recentEvents[0].display).toMatchObject({
      rawEventType: "fire_source_detected",
      eventTypeLabel: "发现火源",
      severity: "critical",
      targetLabel: "火源 001",
      timeLabel: "T+120",
      quality: "exact",
    });
    expect(enriched.worldEventState.keyEventCount).toBe(1);
    expect(enriched.worldEventState.aggregatedCount).toBe(1);
    expect(enriched.worldEventState.events).toEqual(
      expect.arrayContaining([
        expect.objectContaining({
          title: "目标回波更新 3 条",
          isAggregated: true,
          aggregateCount: 3,
          metrics: expect.arrayContaining([
            expect.objectContaining({ label: "聚合数量", value: "3 条" }),
          ]),
        }),
      ]),
    );
  });

  it("falls back with explicit display quality for unknown raw events", () => {
    const enriched = enrichSnapshotWorldEvents({
      recordSig: "sr_fire",
      schemaVersion: "v1",
      tickTime: 1,
      simTime: 1,
      stepFreq: 1,
      platforms: [],
      targets: [],
      tracks: [],
      formations: [],
      resourceState: [],
      commandAcks: [],
      health: { gaeactor: "ready" },
      recentEvents: [
        {
          eventId: "evt-unknown",
          type: "vendor_private_signal",
          recordSig: "sr_fire",
          tickId: 1,
          source: { subsystem: "test" },
          payload: {},
        },
      ],
    });

    expect(enriched.recentEvents[0].display).toMatchObject({
      rawEventType: "vendor_private_signal",
      quality: "fallback",
      eventTypeLabel: "事件 vendor_private_signal",
      missingFields: expect.arrayContaining(["sourceId", "targetId", "location"]),
    });
  });

  it("resolves aliased runtime target ids consistently for generic fire target detections", () => {
    const enriched = enrichSnapshotWorldEvents({
      recordSig: "sr_fire",
      schemaVersion: "v1",
      tickTime: 78,
      simTime: 78,
      stepFreq: 1,
      platforms: [
        {
          agentId: "233169447719174202",
          displayName: "大疆巡查无人机 02",
        },
      ],
      targets: [
        {
          id: "233169447719174208",
          targetId: "233169447719174208",
          canonicalTargetId: "fire-source-002",
          semanticId: "fire-source-002",
          targetAliases: ["233169447719174208", "fire-source-002"],
          type: "fire_source",
          targetType: "fire_source",
          targetName: "德清森林火源 002",
          location: { lon: 119.875, lat: 30.6928, hgt: 200 },
        },
      ],
      tracks: [],
      formations: [],
      resourceState: [],
      commandAcks: [],
      health: { gaeactor: "ready" },
      recentEvents: [
        {
          eventId: "evt-fire-002",
          type: "target_detected",
          recordSig: "sr_fire",
          tickId: 78,
          simTime: 78,
          source: { subsystem: "test" },
          payload: {
            sourceAgentId: "233169447719174202",
            entityId: "233169447719174208",
            canonicalTargetId: "fire-source-002",
            targetAliases: ["233169447719174208", "fire-source-002"],
            location: { lon: 119.875, lat: 30.6928, hgt: 200 },
          },
        },
      ],
    }, { domainProfile: "forest-fire" });

    expect(enriched.recentEvents[0].display).toMatchObject({
      rawEventType: "target_detected",
      eventTypeLabel: "发现火源",
      severity: "critical",
      targetId: "233169447719174208",
      targetLabel: "德清森林火源 002",
      sourceLabel: "大疆巡查无人机 02",
    });
    expect(enriched.worldEventState.keyEventCount).toBe(1);
  });

  it("aggregates repeated fire detections for the same source and fire target", () => {
    const snapshot: RuntimeSnapshot = {
      recordSig: "sr_fire_repeat",
      schemaVersion: "v1",
      tickTime: 21,
      simTime: 21,
      stepFreq: 1,
      platforms: [
        {
          agentId: "uav-01",
          displayName: "巡查无人机 01",
        },
      ],
      targets: [
        {
          targetId: "fire-source-001",
          targetName: "德清森林火源 001",
          type: "fire_source",
          targetType: "fire_source",
        },
      ],
      tracks: [],
      formations: [],
      resourceState: [],
      commandAcks: [],
      health: { gaeactor: "ready" },
      recentEvents: [0, 1, 2, 3].map((index) => ({
        eventId: `evt-fire-repeat-${index}`,
        type: "fire_source_detected",
        recordSig: "sr_fire_repeat",
        tickId: 21,
        simTime: 21,
        payload: {
          sourceAgentId: "uav-01",
          fireSourceId: "fire-source-001",
          targetId: "fire-source-001",
          confidence: 0.9,
          location: { lon: 119.952 + index * 0.00001, lat: 30.752, hgt: 200 },
        },
      })),
    };

    const enriched = enrichSnapshotWorldEvents(snapshot, { domainProfile: "forest-fire" });

    expect(enriched.worldEventState.rawCount).toBe(4);
    expect(enriched.worldEventState.displayCount).toBe(1);
    expect(enriched.worldEventState.aggregatedCount).toBe(1);
    expect(enriched.worldEventState.keyEventCount).toBe(1);
    expect(enriched.worldEventState.events[0]).toMatchObject({
      title: "发现火源 4 条",
      isAggregated: true,
      aggregateCount: 4,
      sourceLabel: "巡查无人机 01",
      targetLabel: "德清森林火源 001",
      severity: "critical",
    });
  });
});
