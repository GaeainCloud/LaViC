import { describe, expect, it } from "vitest";
import {
  isWaitingConfiguredStageGate,
  milestoneStageGateEvidence,
  normalizeTaskGoalStageGateDependencies,
  normalizeTaskGoalStageGateSource,
  stableMilestoneTaskGoalId,
  suppressionStageGateBindingIssue,
  taskGoalStageGateBlocker,
} from "../../src/runtime/task-goal-stage-gate.js";
import { createTaskGoal, createTaskGoalPatch } from "../helpers/taskgoal-fakes.js";

const gate = {
  id: "suppression-before-strike",
  prerequisiteContribution: "suppression_window",
  blockActionGoals: true,
};

describe("task goal stage gates", () => {
  it("canonicalizes a configured stage milestone and reuses its stable id", () => {
    const proposed = createTaskGoalPatch("create", {
      taskGoalId: "llm-generated-id",
      parentGlobalGoalId: "mission-red",
      kind: undefined,
      contribution: "suppression_window",
      decompositionStatus: undefined,
      executorId: "accidental-executor",
      executorParams: { unused: true },
      successCriteria: {
        stageGate: {
          type: "target_effect",
          targetId: "radar-01",
          sourceAgentId: "ew-uav-01",
          eventTypes: ["target_updated"],
        },
      },
    });
    const normalized = normalizeTaskGoalStageGateDependencies(proposed, new Map(), [gate]);

    expect(normalized).toMatchObject({
      op: "create",
      taskGoalId: stableMilestoneTaskGoalId("mission-red", "suppression_window", "radar-01"),
      contribution: "suppression_window",
      decompositionStatus: "sealed",
      kind: "milestone",
      executorId: "",
      executorParams: {},
    });
  });

  it("turns a repeated stage milestone create into an update of the canonical goal", () => {
    const canonicalId = stableMilestoneTaskGoalId("mission-red", "suppression_window", "radar-01");
    const existing = createTaskGoal({
      taskGoalId: canonicalId,
      parentGlobalGoalId: "mission-red",
      kind: "milestone",
      contribution: "suppression_window",
      decompositionStatus: "sealed",
      executorId: "",
      revision: 3,
    });
    const proposed = createTaskGoalPatch("create", {
      taskGoalId: "another-llm-id",
      parentGlobalGoalId: "mission-red",
      kind: "milestone",
      contribution: "suppression_window",
      successCriteria: {
        stageGate: {
          type: "target_effect",
          targetId: "radar-01",
          sourceAgentId: "ew-uav-01",
          eventTypes: ["target_updated"],
        },
      },
    });

    expect(normalizeTaskGoalStageGateDependencies(
      proposed,
      new Map([[canonicalId, existing]]),
      [gate],
    )).toMatchObject({
      op: "update",
      taskGoalId: canonicalId,
      expectedRevision: 3,
    });
  });

  it("does not infer a strike-effect milestone as the suppression contribution", () => {
    const proposed = createTaskGoalPatch("create", {
      taskGoalId: "strike-effect-radar-01",
      parentGlobalGoalId: "mission-red",
      kind: "milestone",
      contribution: undefined,
      executorId: "",
      successCriteria: {
        stageGate: {
          type: "target_effect",
          targetId: "radar-01",
          sourceAgentId: "weapon-01",
          acceptedEffects: ["destroyed"],
        },
      },
    });

    expect(normalizeTaskGoalStageGateDependencies(proposed, new Map(), [gate])).toEqual(proposed);
  });

  it("rebinds a suppression milestone from an observation tower to the unique EW platform", () => {
    const proposed = createTaskGoalPatch("create", {
      kind: "milestone",
      contribution: "suppression_window",
      executorId: "",
      successCriteria: {
        stageGate: {
          type: "target_effect",
          targetId: "radar-01",
          sourceAgentId: "tower-red",
          eventTypes: ["target_updated"],
        },
      },
    });
    const normalized = normalizeTaskGoalStageGateSource(proposed, {
      platforms: [
        { id: "tower-red", type: "scenario2_red_command_tower", label: "AWC" },
        { id: "ew-uav-01", type: "scenario2_red_ew_uav", label: "AWG" },
      ],
    });

    expect(normalized.op).toBe("create");
    if (normalized.op === "create") {
      expect(normalized.successCriteria.stageGate).toMatchObject({ sourceAgentId: "ew-uav-01" });
    }
  });

  it("rebinds an ECS mistakenly declared as a radar to the unique resolved opposing radar", () => {
    const proposed = createTaskGoalPatch("create", {
      parentGlobalGoalId: "mission-red",
      kind: "milestone",
      contribution: "suppression_window",
      executorId: "",
      successCriteria: {
        stageGate: {
          type: "target_effect",
          targetId: "ecs-01",
          sourceAgentId: "ew-uav-01",
          targetRole: "fire_control_radar",
          acceptedEffects: ["scan_inactive"],
        },
      },
    });
    const evidence = {
      platforms: [{ id: "ew-uav-01", type: "electronic_warfare_uav" }],
      targets: [
        { targetId: "ecs-01", targetRole: "engagement_control", identityStatus: "resolved", affiliation: "opposing" },
        { targetId: "radar-01", targetRole: "fire_control_radar", identityStatus: "resolved", affiliation: "opposing" },
      ],
    };

    const rebound = normalizeTaskGoalStageGateSource(proposed, evidence);
    const normalized = normalizeTaskGoalStageGateDependencies(rebound, new Map(), [gate]);

    expect(normalized).toMatchObject({
      op: "create",
      taskGoalId: stableMilestoneTaskGoalId("mission-red", "suppression_window", "radar-01"),
      successCriteria: {
        stageGate: {
          targetId: "radar-01",
          targetRole: "fire_control_radar",
          sourceAgentId: "ew-uav-01",
        },
      },
    });
  });

  it("does not guess between multiple resolved opposing radars", () => {
    const proposed = createTaskGoalPatch("create", {
      kind: "milestone",
      contribution: "suppression_window",
      executorId: "",
      successCriteria: {
        stageGate: {
          type: "target_effect",
          targetId: "ecs-01",
          sourceAgentId: "ew-uav-01",
          targetRole: "fire_control_radar",
          acceptedEffects: ["scan_inactive"],
        },
      },
    });
    const evidence = {
      targets: [
        { targetId: "ecs-01", targetRole: "engagement_control", identityStatus: "resolved", affiliation: "opposing" },
        { targetId: "radar-01", targetRole: "fire_control_radar", identityStatus: "resolved", affiliation: "opposing" },
        { targetId: "radar-02", targetRole: "fire_control_radar", identityStatus: "resolved", affiliation: "opposing" },
      ],
    };

    const normalized = normalizeTaskGoalStageGateSource(proposed, evidence);
    expect(normalized.op).toBe("create");
    if (normalized.op === "create") {
      expect(normalized.successCriteria.stageGate).toMatchObject({ targetId: "ecs-01" });
      expect(suppressionStageGateBindingIssue(
        normalized.successCriteria.stageGate,
        evidence,
      )).toMatchObject({ code: "suppression_target_role_mismatch" });
    }
  });

  it("keeps planning asleep while a stage-gate target identity is temporarily contradictory", () => {
    const milestone = createTaskGoal({
      kind: "milestone",
      contribution: "suppression_window",
      decompositionStatus: "sealed",
      executorId: "",
      state: "validating",
      successCriteria: {
        stageGate: {
          type: "target_effect",
          targetId: "ecs-01",
          sourceAgentId: "ew-uav-01",
          targetRole: "fire_control_radar",
          acceptedEffects: ["scan_inactive"],
        },
      },
    });

    expect(isWaitingConfiguredStageGate(milestone, [gate], {
      targets: [{
        targetId: "ecs-01",
        targetRole: "engagement_control",
        identityStatus: "resolved",
        affiliation: "opposing",
      }],
    })).toBe(true);
  });

  it("blocks an action while the prerequisite milestone is unfinished", () => {
    const milestone = createTaskGoal({
      taskGoalId: "suppression-window",
      kind: "milestone",
      contribution: "suppression_window",
      executorId: "",
      state: "validating",
    });
    const action = createTaskGoal({ taskGoalId: "strike-radar", kind: "action" });
    const blocker = taskGoalStageGateBlocker(
      action,
      new Map([[milestone.taskGoalId, milestone]]),
      [gate],
    );
    expect(blocker).toMatchObject({
      gateId: "suppression-before-strike",
      prerequisiteTaskGoalId: "suppression-window",
    });
  });

  it("adds the successful stage milestone as an explicit action dependency", () => {
    const milestone = createTaskGoal({
      taskGoalId: "suppression-window",
      kind: "milestone",
      contribution: "suppression_window",
      executorId: "",
      state: "succeeded",
    });
    const patch = createTaskGoalPatch("create", {
      taskGoalId: "strike-radar",
      kind: "action",
      dependsOn: [],
    });
    const normalized = normalizeTaskGoalStageGateDependencies(
      patch,
      new Map([[milestone.taskGoalId, milestone]]),
      [gate],
    );
    expect(normalized.op).toBe("create");
    if (normalized.op === "create") {
      expect(normalized.dependsOn).toEqual(["suppression-window"]);
    }
  });

  it("does not treat an in-range target update as successful suppression", () => {
    const milestone = createTaskGoal({
      kind: "milestone",
      contribution: "suppression_window",
      executorId: "",
      successCriteria: {
        stageGate: {
          type: "target_effect",
          targetId: "radar-01",
          sourceAgentId: "tower-red",
          targetRole: "fire_control_radar",
          eventTypes: [],
          acceptedEffects: ["scan_inactive"],
        },
      },
    });
    const stillVisible = milestoneStageGateEvidence(milestone, {
      recentEvents: [{
        eventId: "evt-update",
        type: "target_updated",
        targetId: "radar-01",
        sourceAgentId: "tower-red",
        targetRole: "fire_control_radar",
        distance: 90_000,
      }],
    });
    expect(stillVisible.satisfied).toBe(false);
  });

  it("accepts an engine-confirmed destroyed fire-control radar as a completed suppression prerequisite", () => {
    const milestone = createTaskGoal({
      kind: "milestone",
      contribution: "suppression_window",
      executorId: "",
      successCriteria: {
        stageGate: {
          type: "target_effect",
          targetId: "radar-01",
          sourceAgentId: "ew-uav-01",
          targetRole: "fire_control_radar",
          eventTypes: [],
          acceptedEffects: ["scan_inactive"],
        },
      },
    });

    const result = milestoneStageGateEvidence(milestone, {
      worldStateSummary: {
        targets: [{
          targetId: "radar-01",
          targetRole: "fire_control_radar",
          identityStatus: "resolved",
          affiliation: "opposing",
          discoveryStatus: "terminal",
          effectState: "destroyed",
          effectSourceAgentId: "weapon-01",
          engineStatus: "removed",
        }],
      },
    });

    expect(result).toMatchObject({
      configured: true,
      satisfied: true,
      reason: "suppression gate target radar-01 is explicitly neutralized by engine state",
      evidenceRefs: ["target:radar-01"],
    });
  });

  it("accepts only engine-confirmed scan-inactive state from the bound suppressor", () => {
    const milestone = createTaskGoal({
      kind: "milestone",
      contribution: "suppression_window",
      executorId: "",
      successCriteria: {
        stageGate: {
          type: "target_effect",
          targetId: "radar-01",
          sourceAgentId: "ew-uav-01",
          targetRole: "fire_control_radar",
          eventTypes: [],
          acceptedEffects: ["scan_inactive"],
        },
      },
    });
    const wrongSource = milestoneStageGateEvidence(milestone, {
      worldStateSummary: {
        targets: [{
          targetId: "radar-01",
          targetRole: "fire_control_radar",
          ewSuppressed: true,
          radarScanState: "sleep",
          effectState: "scan_inactive",
          effectSourceAgentId: "ew-uav-02",
        }],
      },
    });
    expect(wrongSource.satisfied).toBe(false);

    const suppressed = milestoneStageGateEvidence(milestone, {
      worldStateSummary: {
        targets: [{
          targetId: "radar-01",
          targetRole: "fire_control_radar",
          ewSuppressed: true,
          radarScanState: "sleep",
          effectState: "scan_inactive",
          effectSourceAgentId: "ew-uav-01",
        }],
      },
    });
    expect(suppressed).toMatchObject({
      configured: true,
      satisfied: true,
      evidenceRefs: ["target:radar-01"],
    });
  });

  it("normalizes suppression gates away from distance and generic update inference", () => {
    const milestone = createTaskGoal({
      kind: "milestone",
      contribution: "suppression_window",
      executorId: "",
      successCriteria: {
        stageGate: {
          type: "target_effect",
          targetId: "radar-01",
          sourceAgentId: "ew-uav-01",
          eventTypes: ["target_updated"],
          maxDistanceMeters: 100_000,
          acceptedEffects: ["suppressed"],
        },
      },
    });

    const normalized = normalizeTaskGoalStageGateSource(createTaskGoalPatch("create", {
      kind: milestone.kind,
      contribution: milestone.contribution,
      successCriteria: milestone.successCriteria,
    }), {
      platforms: [{ id: "ew-uav-01", type: "scenario2_red_ew_uav" }],
    });
    expect(normalized.op).toBe("create");
    if (normalized.op === "create") {
      expect(normalized.successCriteria.stageGate).toEqual({
        type: "target_effect",
        targetId: "radar-01",
        sourceAgentId: "ew-uav-01",
        eventTypes: [],
        acceptedEffects: ["scan_inactive"],
      });
    }
  });
});
