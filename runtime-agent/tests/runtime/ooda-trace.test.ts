import { describe, expect, it } from "vitest";

import { buildOodaTrace } from "../../src/runtime/ooda-trace.js";
import type {
  BatchDispatchResponse,
  LoadedScenario,
  ReviewDecision,
  RuntimeSnapshot,
} from "../../src/schemas/runtime.js";

function forestScenario(): LoadedScenario {
  return {
    recordSig: "sr_ooda_fire_test",
    workspacePath: "/tmp/runtime-agent-ooda-fire-test",
    runtime: {
      recordSig: "sr_ooda_fire_test",
      tickHz: 1,
      phases: [],
      agents: [],
      workflows: ["default"],
      defaults: {
        proposalTimeoutMs: 300,
        reviewTimeoutMs: 150,
      },
    },
    rules: {
      agents: "",
      soul: "",
      tools: "",
      scenario: "",
      memory: "",
      user: "",
    },
    agents: [],
    workflows: [{ name: "default", sourcePath: "/tmp/workflow.md", body: "", agentRefs: [] }],
    plans: [
      {
        name: "forest-fire-suppression.md",
        sourcePath: "/tmp/forest-fire-suppression.md",
        body: "forest fire test plan",
        data: {
          domainRuntime: {
            profile: "forest-fire",
          },
        },
      },
    ],
  };
}

describe("ooda trace", () => {
  it("counts generic target detections as fire detections when target metadata identifies a fire source", () => {
    const snapshot: RuntimeSnapshot = {
      recordSig: "sr_ooda_fire_test",
      sessionId: "ooda-test-session",
      schemaVersion: "v1",
      snapshotRef: "snap-fire-002",
      tickTime: 2,
      simTime: 78,
      stepFreq: 1,
      platforms: [
        {
          id: "233169447719174202",
          agentId: "233169447719174202",
          displayName: "大疆巡查无人机 02",
          position: { lon: 119.874, lat: 30.692, hgt: 600 },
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
      recentEvents: [
        {
          eventId: "evt-fire-002",
          type: "target_detected",
          tickId: 78,
          simTime: 78,
          targetId: "233169447719174208",
          entityId: "233169447719174208",
          sourceAgentId: "233169447719174202",
          sensorId: "233169447719174202",
        },
      ],
      commandAcks: [],
      health: { gaeactor: "ready" },
    };
    const reviewDecision: ReviewDecision = {
      tickId: 78,
      approvedActions: [],
      approvedCommands: [],
      rejectedActions: [],
      notes: [],
    };
    const dispatchResult: BatchDispatchResponse = {
      recordSig: "sr_ooda_fire_test",
      tickId: 78,
      results: [],
    };

    const trace = buildOodaTrace({
      recordSig: "sr_ooda_fire_test",
      tickId: 78,
      workflow: "default",
      architecture: "hybrid",
      snapshot,
      scenario: forestScenario(),
      reviewDecision,
      dispatchResult,
    });

    const observe = trace.ooda.observe as {
      fireDetectionCount: number;
      fireDetections: Array<Record<string, unknown>>;
    };
    expect(observe.fireDetectionCount).toBe(1);
    expect(observe.fireDetections[0]).toMatchObject({
      type: "target_detected",
      targetId: "233169447719174208",
    });
  });

  it("treats repeated fire detections from patrol sweeps as informational observation updates", () => {
    const snapshot: RuntimeSnapshot = {
      recordSig: "sr_ooda_fire_repeat_test",
      sessionId: "ooda-test-session",
      schemaVersion: "v1",
      snapshotRef: "snap-fire-repeat",
      tickTime: 12,
      simTime: 12,
      stepFreq: 1,
      platforms: [
        {
          id: "uav-01",
          agentId: "uav-01",
          displayName: "巡查无人机 01",
          position: { lon: 119.95, lat: 30.75, hgt: 600 },
        },
      ],
      targets: [
        {
          id: "fire-source-001",
          targetId: "fire-source-001",
          type: "fire_source",
          targetType: "fire_source",
          targetName: "德清森林火源 001",
          location: { lon: 119.952, lat: 30.752, hgt: 200 },
        },
      ],
      tracks: [],
      formations: [],
      resourceState: [],
      recentEvents: [1, 2, 3].map((index) => ({
        eventId: `evt-fire-repeat-${index}`,
        type: "fire_source_detected",
        tickId: 12,
        simTime: 12,
        sourceAgentId: "uav-01",
        fireSourceId: "fire-source-001",
        targetId: "fire-source-001",
        location: { lon: 119.952 + index * 0.00001, lat: 30.752, hgt: 200 },
      })),
      commandAcks: [],
      health: { gaeactor: "ready" },
    };
    const reviewDecision: ReviewDecision = {
      tickId: 12,
      approvedActions: [],
      approvedCommands: [],
      rejectedActions: [],
      notes: [],
    };
    const dispatchResult: BatchDispatchResponse = {
      recordSig: "sr_ooda_fire_repeat_test",
      tickId: 12,
      results: [],
    };

    const trace = buildOodaTrace({
      recordSig: "sr_ooda_fire_repeat_test",
      tickId: 12,
      workflow: "default",
      architecture: "hybrid",
      snapshot,
      scenario: forestScenario(),
      reviewDecision,
      dispatchResult,
    });

    expect(trace.ooda.observe.fireDetectionCount).toBe(3);
    expect(trace.diagnostics).toEqual(
      expect.arrayContaining([
        expect.objectContaining({
          code: "observe_fire_detection_batch_same_reporter_tick",
          severity: "info",
          details: expect.objectContaining({
            reporter: "uav-01",
            count: 3,
            observationsByFireSource: { "fire-source-001": 3 },
          }),
        }),
      ]),
    );
    expect(trace.diagnostics).not.toEqual(
      expect.arrayContaining([
        expect.objectContaining({
          code: "observe_multiple_fire_detections_same_reporter_tick",
        }),
      ]),
    );
  });
});
