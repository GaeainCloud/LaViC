import { describe, expect, it } from "vitest";

import {
  buildTaskGoalStageGateEvidenceState,
  buildTaskGoalWorldStateSummary,
  compactTaskGoalRecentEvents,
  compactTaskGoalsForAgentLoop,
  selectTaskGoalsForAgentLoop,
  scopeTaskGoalWorldStateForAgent,
} from "../../src/runtime/task-goal-context-view.js";
import type { RuntimeEvent, RuntimeSnapshot } from "../../src/schemas/runtime.js";
import { createTaskGoal } from "../helpers/taskgoal-fakes.js";

describe("task-goal-context-view", () => {
  it("keeps the triggered failed goal and its local graph neighbourhood within the prompt limit", () => {
    const goals = Array.from({ length: 24 }, (_, index) => createTaskGoal({
      taskGoalId: `goal-${index}`,
      state: index < 18 ? "succeeded" : "validating",
      updatedAtTick: index,
    }));
    const failed = createTaskGoal({
      taskGoalId: "strike-target-819-a1",
      parentTaskGoalId: "strike-batch-4",
      supersedesTaskGoalId: "strike-target-819-a0",
      state: "replan_required",
      updatedAtTick: 100,
    });
    const parent = createTaskGoal({ taskGoalId: "strike-batch-4", kind: "milestone" });
    const prior = createTaskGoal({ taskGoalId: "strike-target-819-a0", state: "cancelled" });
    const sibling = createTaskGoal({ taskGoalId: "strike-target-802-a2", parentTaskGoalId: "strike-batch-4" });

    const selected = selectTaskGoalsForAgentLoop(
      [...goals, parent, prior, sibling, failed],
      { type: "task_goal_failed", id: failed.taskGoalId },
    );

    expect(selected).toHaveLength(12);
    expect(selected.slice(0, 4).map((goal) => goal.taskGoalId)).toEqual([
      "strike-target-819-a1",
      "strike-batch-4",
      "strike-target-819-a0",
      "strike-target-802-a2",
    ]);
  });

  it("collapses superseded retry attempts from ordinary planning context", () => {
    const goals = [
      createTaskGoal({ taskGoalId: "batch", kind: "milestone", state: "validating" }),
      createTaskGoal({ taskGoalId: "strike-a1", parentTaskGoalId: "batch", state: "cancelled" }),
      createTaskGoal({ taskGoalId: "strike-a2", parentTaskGoalId: "batch", supersedesTaskGoalId: "strike-a1", state: "cancelled" }),
      createTaskGoal({ taskGoalId: "strike-a3", parentTaskGoalId: "batch", supersedesTaskGoalId: "strike-a2", state: "succeeded" }),
    ];

    expect(compactTaskGoalsForAgentLoop(goals).map((goal) => goal.taskGoalId)).toEqual([
      "batch",
      "strike-a3",
    ]);
  });

  it("keeps the electronic-warfare platform visible when mounted weapons exceed the context limit", () => {
    const snapshot = snapshotWithVerboseSensing();
    snapshot.platforms = [
      ...Array.from({ length: 16 }, (_, index) => ({
        id: `weapon-${index}`,
        agentId: `weapon-${index}`,
        label: "RED;WEAPON;MISSILE",
        status: "running",
      })),
      {
        id: "red-uav1",
        agentId: "red-uav1",
        label: "RED;ELECTRONIC_WARFARE;UAV1",
        status: "running",
      },
    ];

    const summary = buildTaskGoalWorldStateSummary(snapshot);
    const platforms = summary.platforms as Array<Record<string, unknown>>;
    expect(platforms).toHaveLength(15);
    expect(platforms[0]).toMatchObject({ agentId: "red-uav1" });
  });

  it("preserves pre-task track confirmation gates in the planning summary", () => {
    const snapshot = snapshotWithVerboseSensing();
    snapshot.tracks = [{
      trackId: "runtime-track-001",
      targetId: "red-target-01",
      sourceAgentId: "blue-ucav-01",
      sourceName: "Blue UCAV 01",
      sourceIffcode: "blue",
      targetIffcode: "red",
      targetName: "AN/MPQ-65 Radar",
      targetType: "scenario2_blue_an_mpq_65_radar",
      targetRole: "fire_control_radar",
      semanticTags: ["BLUE", "PATRIOT_RADAR", "EMITTER"],
      identityStatus: "resolved",
      identitySource: "observed_instance_metadata",
      affiliation: "opposing",
      discoveryStatus: "stable",
      status: "confirmed",
      confirmed: true,
      observationCount: 3,
      distinctTickCount: 2,
      firstSeenTick: 904,
      lastSeenTick: 921,
      provenance: "runtime_pre_task_track_fusion",
      location: { lon: 120.1, lat: 30.2, hgt: 1000 },
    }];

    const summary = buildTaskGoalWorldStateSummary(snapshot);

    expect(summary.tracks).toEqual([
      expect.objectContaining({
        confirmed: true,
        sourceIffcode: "blue",
        targetIffcode: "red",
        distinctTickCount: 2,
        firstSeenTick: 904,
        lastSeenTick: 921,
        provenance: "runtime_pre_task_track_fusion",
        sourceName: "Blue UCAV 01",
        targetName: "AN/MPQ-65 Radar",
        targetRole: "fire_control_radar",
        identityStatus: "resolved",
        identitySource: "observed_instance_metadata",
        affiliation: "opposing",
        discoveryStatus: "stable",
      }),
    ]);
    expect(summary.entitySemantics).toEqual([
      expect.objectContaining({
        id: "aircraft-001",
        agentId: "aircraft-001",
        displayName: "airtanker 001",
      }),
    ]);
  });

  it("removes terminal targets from active targets and suppresses their stale tracks", () => {
    const snapshot = snapshotWithVerboseSensing();
    snapshot.targets = [{
      targetId: "target-destroyed",
      affiliation: "opposing",
      discoveryStatus: "terminal",
      effectState: "destroyed",
      engineStatus: "removed",
    }];
    snapshot.tracks = [{
      trackId: "stale-track",
      targetId: "target-destroyed",
      affiliation: "opposing",
      discoveryStatus: "stable",
      status: "confirmed",
      confirmed: true,
    }];

    const summary = buildTaskGoalWorldStateSummary(snapshot);

    expect(summary.targets).toEqual([]);
    expect(summary.terminalTargets).toEqual([
      expect.objectContaining({ targetId: "target-destroyed", effectState: "destroyed" }),
    ]);
    expect(summary.tracks).toEqual([]);
  });

  it("preserves engine-confirmed suppression state through summary and role scoping", () => {
    const snapshot = snapshotWithVerboseSensing();
    Object.assign(snapshot.targets[0], {
      targetRole: "fire_control_radar",
      ewSuppressed: true,
      radarScanState: "sleep",
      suppressionSourceAgentId: "red-ew-01",
      effectState: "scan_inactive",
      effectSourceAgentId: "red-ew-01",
      effect: "scan_inactive",
    });

    const summary = buildTaskGoalWorldStateSummary(snapshot);
    const scoped = scopeTaskGoalWorldStateForAgent(summary, {
      agentId: "red-runtime-staff",
      promptBody: "plan_suppression",
    });

    expect((summary.targets as Array<Record<string, unknown>>)[0]).toMatchObject({
      ewSuppressed: true,
      radarScanState: "sleep",
      suppressionSourceAgentId: "red-ew-01",
      effectState: "scan_inactive",
      effectSourceAgentId: "red-ew-01",
    });
    expect((scoped?.targets as Array<Record<string, unknown>>)[0]).toMatchObject({
      ewSuppressed: true,
      radarScanState: "sleep",
      suppressionSourceAgentId: "red-ew-01",
      effectState: "scan_inactive",
      effectSourceAgentId: "red-ew-01",
    });
  });

  it("keeps complete deduplicated stage-gate evidence outside the prompt limit", () => {
    const snapshot = snapshotWithVerboseSensing();
    snapshot.targets = [
      ...Array.from({ length: 14 }, (_, index) => ({
        targetId: `target-${index}`,
        sourceAgentId: "tower-01",
      })),
      {
        targetId: "radar-01",
        sourceAgentId: "tower-01",
        targetRole: "fire_control_radar",
        ewSuppressed: true,
        radarScanState: "sleep",
        effectState: "scan_inactive",
        effectSourceAgentId: "ew-uav-01",
      },
      {
        targetId: "radar-01",
        sourceAgentId: "ew-uav-01",
        targetRole: "fire_control_radar",
        ewSuppressed: true,
        radarScanState: "sleep",
        effectState: "scan_inactive",
        effectSourceAgentId: "ew-uav-01",
      },
    ];

    const summary = buildTaskGoalWorldStateSummary(snapshot, {
      priorityTargetIds: ["radar-01"],
    });
    const evidence = buildTaskGoalStageGateEvidenceState(snapshot);
    const summaryTargets = summary.targets as Array<Record<string, unknown>>;
    const evidenceTargets = evidence.targets as Array<Record<string, unknown>>;

    expect(summaryTargets).toHaveLength(12);
    expect(summaryTargets[0]).toMatchObject({ targetId: "radar-01" });
    expect(evidenceTargets).toHaveLength(15);
    expect(evidenceTargets.find((target) => target.targetId === "radar-01")).toMatchObject({
      effectState: "scan_inactive",
      observationSourceAgentIds: ["tower-01", "ew-uav-01"],
    });
  });

  it("keeps engine-terminal high-value targets visible after active targets fill the prompt limit", () => {
    const snapshot = snapshotWithVerboseSensing();
    snapshot.targets = [
      ...Array.from({ length: 14 }, (_, index) => ({
        targetId: `active-${index}`,
        targetRole: "short_range_air_defense",
        discoveryStatus: "stable",
        effectState: "active",
        lastUpdateTick: 100 + index,
      })),
      {
        targetId: "radar-terminal",
        targetRole: "fire_control_radar",
        identityStatus: "resolved",
        affiliation: "opposing",
        discoveryStatus: "terminal",
        effectState: "destroyed",
        effectReason: "physical_hit",
        effectSourceAgentId: "weapon-01",
        engineStatus: "removed",
        lastUpdateTick: 99,
      },
    ];

    const summary = buildTaskGoalWorldStateSummary(snapshot);
    const scoped = scopeTaskGoalWorldStateForAgent(summary, {
      agentId: "red-runtime-staff",
      promptBody: "plan_suppression",
    });

    expect(summary.targets).toHaveLength(12);
    expect(summary.targets).not.toEqual(expect.arrayContaining([
      expect.objectContaining({ targetId: "radar-terminal" }),
    ]));
    expect(summary.terminalTargets).toEqual([
      expect.objectContaining({
        targetId: "radar-terminal",
        targetRole: "fire_control_radar",
        discoveryStatus: "terminal",
        effectState: "destroyed",
        effectReason: "physical_hit",
        engineStatus: "removed",
      }),
    ]);
    expect(scoped?.terminalTargets).toEqual(summary.terminalTargets);
  });

  it("summarizes world state without raw sensor/plugin payloads", () => {
    const summary = buildTaskGoalWorldStateSummary(snapshotWithVerboseSensing());
    const text = JSON.stringify(summary);

    expect(text).toContain("Visual Field");
    expect(text).toContain("sensorcluster_direct");
    expect(text).not.toContain("rawField");
    expect(text).not.toContain("rawSensingMedia");
    expect(text).not.toContain("pluginDescription");
    expect(text).not.toContain("large plugin payload");
    expect(text.length).toBeLessThan(2500);
  });

  it("compacts repeated target update events into grouped summaries", () => {
    const events = Array.from({ length: 6 }, (_, index) =>
      targetUpdatedEvent(index, {
        fireSourceId: "fire-source-001",
        sourceAgentId: "uav-001",
        lon: 119.9 + index / 1000,
      }),
    );

    const compacted = compactTaskGoalRecentEvents(events);

    expect(compacted).toHaveLength(1);
    expect(compacted[0]).toMatchObject({
      type: "target_updated",
      count: 6,
      firstEventId: "event-0",
      lastEventId: "event-5",
      fireSourceId: "fire-source-001",
      sourceAgentId: "uav-001",
      latestLocation: { lon: 119.905, lat: 30.7, hgt: 200 },
    });
  });

  it("keeps authoritative engine damage details in compact decision events", () => {
    const compacted = compactTaskGoalRecentEvents([{
      eventId: "damage-1",
      type: "target_destroyed",
      recordSig: "scenario-1",
      source: { subsystem: "v1-agent-runtime-state" },
      tickId: 600,
      payload: {
        targetId: "blue-radar-01",
        effectState: "destroyed",
        effectReason: "physical_hit",
        effectSourceAgentId: "red-missile-01",
        engineStatus: "removed",
      },
    } satisfies RuntimeEvent]);

    expect(compacted).toEqual([expect.objectContaining({
      type: "target_destroyed",
      targetId: "blue-radar-01",
      effectState: "destroyed",
      effectReason: "physical_hit",
      effectSourceAgentId: "red-missile-01",
      engineStatus: "removed",
    })]);
  });

  it("scopes compact world state to the TaskGoal agent role", () => {
    const summary = buildTaskGoalWorldStateSummary(snapshotWithMixedForestAssets());

    const observeView = scopeTaskGoalWorldStateForAgent(summary, {
      agentId: "uav-fire-scene-observer",
      promptBody: "你是 `observe_fire` step 的观察 agent。",
    });
    const assignView = scopeTaskGoalWorldStateForAgent(summary, {
      agentId: "air-resource-coordinator",
      promptBody: "你是 `assign_resources` step 的资源协调 agent。",
    });

    const observeText = JSON.stringify(observeView);
    const assignText = JSON.stringify(assignView);
    expect(observeView).toMatchObject({ viewRole: "observe_fire" });
    expect(assignView).toMatchObject({ viewRole: "assign_resources" });
    expect(observeText).toContain("uav;dji;observer");
    expect(observeText).toContain("fire-source;deqing");
    expect(observeText).not.toContain("airtanker;y5");
    expect(observeText).not.toContain("fire-suppression-bomb");
    expect(assignText).toContain("airtanker;y5");
    expect(assignText).toContain("fire-suppression-bomb");
    expect(assignText).toContain("fire-source;deqing");
    expect(assignText).not.toContain("uav;dji;observer");
    expect(observeText.length).toBeLessThan(JSON.stringify(summary).length);
    expect(assignText.length).toBeLessThan(JSON.stringify(summary).length);
  });

  it("keeps resource candidates when assign_resources is triggered by a fire source", () => {
    const summary = buildTaskGoalWorldStateSummary(snapshotWithScopedForestAssets());
    const view = scopeTaskGoalWorldStateForAgent(summary, {
      agentId: "air-resource-coordinator",
      promptBody: "你是 `assign_resources` step 的资源协调 agent。",
    }, {
      trigger: {
        type: "world_event",
        id: "trigger-fire-source-001",
        entityIds: ["target-001", "fire-source-001"],
        semanticKeys: ["target_updated:target-001:uav-001"],
        dedupeKey: "target-001",
      },
    });

    const text = JSON.stringify(view);
    expect(text).toContain("fire-source-001");
    expect(text).toContain("aircraft-001");
    expect(text).toContain("bomb-001");
  });

  it("narrows build_commands world state to trigger entities and matching TaskGoals", () => {
    const summary = buildTaskGoalWorldStateSummary(snapshotWithScopedForestAssets());
    const view = scopeTaskGoalWorldStateForAgent(summary, {
      agentId: "forest-fire-incident-commander",
      promptBody: "你是 `build_commands` step 的指挥 agent。",
    }, {
      trigger: {
        type: "world_event",
        id: "trigger-fire-source-001",
        entityIds: ["target-001", "fire-source-001"],
        semanticKeys: ["target_updated:target-001:uav-001"],
        dedupeKey: "target-001",
      },
      taskGoals: [
        createTaskGoal({
          taskGoalId: "position-aircraft-aircraft-001-for-fire-source-001",
          state: "executing",
          objective: "Position aircraft-001 near fire-source-001",
          executorId: "runtime-action:aircraft-001:setAircraftSpeedHeadingHeight",
          executorParams: {
            aircraftId: "aircraft-001",
            payloadId: "bomb-001",
            targetId: "fire-source-001",
          },
        }),
        createTaskGoal({
          taskGoalId: "position-aircraft-aircraft-002-for-fire-source-002",
          state: "executing",
          objective: "Position aircraft-002 near fire-source-002",
          executorId: "runtime-action:aircraft-002:setAircraftSpeedHeadingHeight",
          executorParams: {
            aircraftId: "aircraft-002",
            payloadId: "bomb-002",
            targetId: "fire-source-002",
          },
        }),
      ],
    });

    const text = JSON.stringify(view);
    expect(view).toMatchObject({
      viewRole: "build_commands",
      scope: {
        taskGoalIds: ["position-aircraft-aircraft-001-for-fire-source-001"],
      },
    });
    expect(text).toContain("fire-source-001");
    expect(text).toContain("uav-001");
    expect(text).toContain("aircraft-001");
    expect(text).toContain("bomb-001");
    expect(text).toContain("cmd-aircraft-001");
    expect(text).not.toContain("fire-source-002");
    expect(text).not.toContain("uav-002");
    expect(text).not.toContain("aircraft-002");
    expect(text).not.toContain("bomb-002");
    expect(text).not.toContain("airport-001");
  });

  it("narrows observe_fire world state to the triggered fire source and observer", () => {
    const summary = buildTaskGoalWorldStateSummary(snapshotWithScopedForestAssets());
    const view = scopeTaskGoalWorldStateForAgent(summary, {
      agentId: "uav-fire-scene-observer",
      promptBody: "你是 `observe_fire` step 的观察 agent。",
    }, {
      trigger: {
        type: "world_event",
        id: "trigger-fire-source-002",
        entityIds: ["target-002", "fire-source-002"],
        semanticKeys: ["target_updated:target-002:uav-002"],
        dedupeKey: "target-002:uav-002",
      },
    });

    const text = JSON.stringify(view);
    expect(view).toMatchObject({ viewRole: "observe_fire" });
    expect(text).toContain("fire-source-002");
    expect(text).toContain("uav-002");
    expect(text).not.toContain("fire-source-001");
    expect(text).not.toContain("uav-001");
    expect(text).not.toContain("aircraft-001");
    expect(text).not.toContain("bomb-001");
  });

  it("keeps active TaskGoals before terminal evidence when limiting prompt input", () => {
    const terminal = Array.from({ length: 20 }, (_, index) =>
      createTaskGoal({
        taskGoalId: `done-${index}`,
        state: "succeeded",
        updatedAtTick: index,
      }),
    );
    const active = [
      createTaskGoal({ taskGoalId: "failed-goal", state: "failed", updatedAtTick: 1 }),
      createTaskGoal({ taskGoalId: "executing-goal", state: "executing", updatedAtTick: 2 }),
    ];

    const compacted = compactTaskGoalsForAgentLoop([...terminal, ...active], 4);

    expect(compacted.map((goal) => goal.taskGoalId).slice(0, 2)).toEqual([
      "executing-goal",
      "failed-goal",
    ]);
    expect(compacted).toHaveLength(4);
  });
});

function snapshotWithVerboseSensing(): RuntimeSnapshot {
  return {
    recordSig: "sr-test",
    schemaVersion: "v1",
    tickTime: 1,
    simTime: 10,
    stepFreq: 1,
    platforms: [
      {
        id: "aircraft-001",
        agentId: "aircraft-001",
        label: "airtanker",
        displayName: "airtanker 001",
        status: "running",
        position: { lon: 119.9, lat: 30.7, hgt: 200 },
        sensingInfoCount: 1,
        sensingDomains: [
          {
            id: "sensing-001",
            label: "Visual Field",
            type: "sensing",
            rangeMeters: 500,
            sensorCorePlugin: "sensorcluster_direct",
            rawField: { pluginDescription: "large plugin payload".repeat(200) },
            rawSensingMedia: { pluginDescription: "large plugin payload".repeat(200) },
          },
        ],
        targetAliases: ["aircraft-001", "airtanker-001"],
      },
    ],
    targets: [
      {
        id: "target-001",
        targetId: "target-001",
        canonicalTargetId: "fire-source-001",
        type: "fire_source",
        confidence: 0.8,
        location: { lon: 119.91, lat: 30.71, hgt: 200 },
      },
    ],
    tracks: [],
    formations: [],
    resourceState: [],
    recentEvents: [],
    commandAcks: [],
    health: { gaeactor: "ready" },
  } as RuntimeSnapshot;
}

function snapshotWithMixedForestAssets(): RuntimeSnapshot {
  return {
    recordSig: "sr-forest",
    schemaVersion: "v1",
    tickTime: 1,
    simTime: 20,
    stepFreq: 1,
    platforms: [
      {
        id: "uav-001",
        agentId: "uav-001",
        label: "uav;dji;observer",
        status: "running",
        position: { lon: 119.9, lat: 30.7, hgt: 200 },
        entitySignature: "uav-observer-01",
        agentKeyword: "slmh_evtol",
        sensingInfoCount: 1,
        sensingDomains: [{ id: "sensing-001", label: "探测", rangeMeters: 1200 }],
      },
      {
        id: "aircraft-001",
        agentId: "aircraft-001",
        label: "airtanker;y5",
        status: "running",
        position: { lon: 119.93, lat: 30.74, hgt: 200 },
        entitySignature: "airtanker-01",
        agentKeyword: "airtanker_01",
        runtimeActionCount: 1,
      },
      {
        id: "bomb-001",
        agentId: "bomb-001",
        label: "munition;fire-suppression-bomb",
        status: "running",
        position: { lon: 119.93, lat: 30.74, hgt: 200 },
        entitySignature: "fire-bomb-01",
        agentKeyword: "fire_suppression_bomb_01",
        payloadType: "fire_suppression_bomb",
      },
      {
        id: "fire-source-platform-001",
        agentId: "fire-source-platform-001",
        label: "fire-source;deqing",
        status: "running",
        position: { lon: 119.91, lat: 30.71, hgt: 200 },
        entitySignature: "fire-source-001",
        agentKeyword: "fire_source_001",
      },
    ],
    targets: [
      {
        id: "target-001",
        targetId: "target-001",
        canonicalTargetId: "fire-source-001",
        type: "fire_source",
        confidence: 0.8,
        location: { lon: 119.91, lat: 30.71, hgt: 200 },
        requiredBombs: 1,
      },
    ],
    tracks: [],
    formations: [],
    resourceState: [
      {
        resourceId: "bomb-001",
        agentId: "bomb-001",
        type: "fire_suppression_bomb",
        status: "available",
      },
    ],
    recentEvents: [],
    commandAcks: [
      {
        commandId: "cmd-uav",
        status: "accepted",
        action: "NewHeading",
        agentId: "uav-001",
        targetId: "fire-source-001",
      },
      {
        commandId: "cmd-bomb",
        status: "accepted",
        action: "releaseFireSuppressionBomb",
        agentId: "bomb-001",
        targetId: "fire-source-001",
      },
    ],
    health: { gaeactor: "ready" },
  } as RuntimeSnapshot;
}

function snapshotWithScopedForestAssets(): RuntimeSnapshot {
  return {
    recordSig: "sr-forest-scope",
    schemaVersion: "v1",
    tickTime: 1,
    simTime: 40,
    stepFreq: 1,
    platforms: [
      {
        id: "airport-001",
        agentId: "airport-001",
        label: "airbase;deqing",
        status: "running",
        position: { lon: 0, lat: 0, hgt: 0 },
      },
      {
        id: "uav-001",
        agentId: "uav-001",
        label: "uav;dji;observer",
        status: "running",
        position: { lon: 119.99, lat: 30.78, hgt: 200 },
        entitySignature: "uav-observer-01",
        agentKeyword: "slmh_evtol",
        sensingInfoCount: 1,
      },
      {
        id: "uav-002",
        agentId: "uav-002",
        label: "uav;dji;observer",
        status: "running",
        position: { lon: 119.87, lat: 30.69, hgt: 200 },
        entitySignature: "uav-observer-02",
        agentKeyword: "slmh_evtol",
        sensingInfoCount: 1,
      },
      {
        id: "aircraft-001",
        agentId: "aircraft-001",
        label: "airtanker;y5",
        status: "running",
        position: { lon: 119.94, lat: 30.74, hgt: 200 },
        entitySignature: "airtanker-01",
        runtimeActionCount: 1,
      },
      {
        id: "aircraft-002",
        agentId: "aircraft-002",
        label: "airtanker;y5",
        status: "running",
        position: { lon: 119.88, lat: 30.71, hgt: 200 },
        entitySignature: "airtanker-02",
        runtimeActionCount: 1,
      },
      {
        id: "bomb-001",
        agentId: "bomb-001",
        label: "munition;fire-suppression-bomb",
        status: "running",
        position: { lon: 119.94, lat: 30.74, hgt: 200 },
        entitySignature: "fire-bomb-01",
        payloadType: "fire_suppression_bomb",
      },
      {
        id: "bomb-002",
        agentId: "bomb-002",
        label: "munition;fire-suppression-bomb",
        status: "running",
        position: { lon: 119.88, lat: 30.71, hgt: 200 },
        entitySignature: "fire-bomb-02",
        payloadType: "fire_suppression_bomb",
      },
      {
        id: "target-001",
        agentId: "target-001",
        label: "fire-source;deqing",
        status: "running",
        position: { lon: 119.992, lat: 30.789, hgt: 200 },
        entitySignature: "fire-source-001",
        agentKeyword: "fire_source_001",
      },
      {
        id: "target-002",
        agentId: "target-002",
        label: "fire-source;deqing",
        status: "running",
        position: { lon: 119.875, lat: 30.6928, hgt: 200 },
        entitySignature: "fire-source-002",
        agentKeyword: "fire_source_002",
      },
    ],
    targets: [
      {
        id: "target-001",
        targetId: "target-001",
        canonicalTargetId: "fire-source-001",
        semanticId: "fire-source-001",
        type: "fire_source",
        confidence: 0.8,
        sourceAgentId: "uav-001",
        detectedBy: "uav-001",
        location: { lon: 119.992, lat: 30.789, hgt: 200 },
      },
      {
        id: "target-002",
        targetId: "target-002",
        canonicalTargetId: "fire-source-002",
        semanticId: "fire-source-002",
        type: "fire_source",
        confidence: 0.8,
        sourceAgentId: "uav-002",
        detectedBy: "uav-002",
        location: { lon: 119.875, lat: 30.6928, hgt: 200 },
      },
    ],
    tracks: [],
    formations: [],
    resourceState: [
      {
        resourceId: "bomb-001",
        agentId: "bomb-001",
        type: "fire_suppression_bomb",
        status: "assigned",
        targetId: "fire-source-001",
      },
      {
        resourceId: "bomb-002",
        agentId: "bomb-002",
        type: "fire_suppression_bomb",
        status: "available",
        targetId: "fire-source-002",
      },
    ],
    recentEvents: [],
    commandAcks: [
      {
        commandId: "cmd-aircraft-001",
        status: "accepted",
        action: "setAircraftSpeedHeadingHeight",
        agentId: "aircraft-001",
        targetId: "fire-source-001",
      },
      {
        commandId: "cmd-aircraft-002",
        status: "accepted",
        action: "setAircraftSpeedHeadingHeight",
        agentId: "aircraft-002",
        targetId: "fire-source-002",
      },
    ],
    health: { gaeactor: "ready" },
  } as RuntimeSnapshot;
}

function targetUpdatedEvent(
  index: number,
  input: { fireSourceId: string; sourceAgentId: string; lon: number },
): RuntimeEvent {
  return {
    eventId: `event-${index}`,
    type: "target_updated",
    recordSig: "sr-test",
    source: { subsystem: "test" },
    tickId: index,
    simTime: index,
    payload: {
      eventType: "target_updated",
      sourceAgentId: input.sourceAgentId,
      detectedBy: input.sourceAgentId,
      targetId: "target-001",
      entityId: "target-001",
      fireSourceId: input.fireSourceId,
      location: { lon: input.lon, lat: 30.7, hgt: 200 },
    },
  } as RuntimeEvent;
}
