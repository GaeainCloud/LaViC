import { describe, expect, it } from "vitest";

import { ExecutorCatalogStore } from "../../src/runtime/executor-catalog.js";
import { TaskGoalValidator } from "../../src/runtime/task-goal-validator.js";
import { TaskGoalGraph } from "../../src/runtime/task-goal-graph.js";
import {
  createExecutorCatalogEntry,
  createTaskGoal,
  createTaskGoalPatch,
} from "../helpers/taskgoal-fakes.js";

function validator(): TaskGoalValidator {
  const catalog = new ExecutorCatalogStore();
  catalog.loadFromResponse({
    catalogVersion: "test-v1",
    generatedAt: "2026-01-01T00:00:00Z",
    recordSig: "sig-001",
    executors: [createExecutorCatalogEntry({ executorId: "exec-001" })],
  }, 1);
  return new TaskGoalValidator(catalog);
}

function validatorWithExecutors(
  executors: ReturnType<typeof createExecutorCatalogEntry>[],
): TaskGoalValidator {
  const catalog = new ExecutorCatalogStore();
  catalog.loadFromResponse({
    catalogVersion: "test-v2",
    generatedAt: "2026-01-01T00:00:00Z",
    recordSig: "sig-001",
    executors,
  }, 1);
  return new TaskGoalValidator(catalog);
}

describe("task-goal-validator", () => {
  it("rejects a same-target successor beyond the configured deterministic retry limit", () => {
    const catalog = new ExecutorCatalogStore();
    catalog.loadFromResponse({
      catalogVersion: "retry-limit",
      generatedAt: "2026-01-01T00:00:00Z",
      recordSig: "sig-001",
      executors: [createExecutorCatalogEntry({ executorId: "exec-001" })],
    }, 1);
    const validate = new TaskGoalValidator(catalog, { maxDeterministicReplans: 2 });
    const exhausted = createTaskGoal({
      taskGoalId: "strike-a3",
      kind: "action",
      state: "replan_required",
      attemptNo: 3,
      executorParams: { targetId: "target-a" },
    });
    const patch = createTaskGoalPatch("create", {
      taskGoalId: "strike-a4",
      kind: "action",
      supersedesTaskGoalId: "strike-a3",
      attemptNo: 4,
      executorParams: { targetId: "target-a" },
    });

    expect(validate.validatePatch(patch, new Map([[exhausted.taskGoalId, exhausted]])).errors)
      .toEqual(expect.arrayContaining([
        expect.objectContaining({ code: "replan_attempt_limit_exceeded" }),
      ]));
  });

  it("rejects an analysis-only milestone without deterministic evidence in a gated runtime", () => {
    const validate = new TaskGoalValidator(new ExecutorCatalogStore(), {
      stageGates: [{
        id: "suppression-before-strike",
        prerequisiteContribution: "suppression_window",
        blockActionGoals: true,
      }],
    });
    const patch = createTaskGoalPatch("create", {
      kind: "milestone",
      contribution: undefined,
      decompositionStatus: "sealed",
      executorId: "",
      successCriteria: { summary: "strike is ready" },
    });

    expect(validate.validatePatch(patch, new Map()).errors).toEqual(expect.arrayContaining([
      expect.objectContaining({ code: "milestone_evidence_required" }),
    ]));
  });

  it("accepts a sealed aggregate milestone for an explicit parallel action group", () => {
    const validate = new TaskGoalValidator(new ExecutorCatalogStore(), {
      stageGates: [{ id: "suppression-before-strike", prerequisiteContribution: "suppression_window", blockActionGoals: true }],
    });
    const aggregate = createTaskGoalPatch("create", {
      kind: "milestone", executorId: "", successCriteria: {}, decompositionStatus: "sealed",
      executionMode: "parallel", maxConcurrency: 3, completionPolicy: "all",
      coordinationGroupId: "site-clearance",
    });
    expect(validate.validatePatch(aggregate, new Map())).toEqual({ ok: true, errors: [] });
    const open = createTaskGoalPatch("create", {
      ...aggregate, taskGoalId: "open-group", decompositionStatus: "open",
    });
    expect(validate.validatePatch(open, new Map()).errors).toEqual(expect.arrayContaining([
      expect.objectContaining({ code: "aggregate_milestone_not_sealed" }),
    ]));
  });

  it("rejects duplicate target assignment inside one coordination group but permits an explicit replacement", () => {
    const validate = validator();
    const existing = createTaskGoal({
      taskGoalId: "strike-a-1", kind: "action", state: "replan_required",
      coordinationGroupId: "site-clearance", executorParams: { targetId: "target-a" },
    });
    const goals = new Map([[existing.taskGoalId, existing]]);
    const duplicate = createTaskGoalPatch("create", {
      taskGoalId: "strike-a-duplicate", kind: "action", coordinationGroupId: "site-clearance",
      executorParams: { targetId: "target-a" },
    });
    expect(validate.validatePatch(duplicate, goals).errors).toEqual(expect.arrayContaining([
      expect.objectContaining({ code: "coordination_target_already_assigned" }),
    ]));
    const replacement = createTaskGoalPatch("create", {
      ...duplicate, taskGoalId: "strike-a-2", supersedesTaskGoalId: "strike-a-1", attemptNo: 2,
    });
    expect(validate.validatePatch(replacement, goals).errors).not.toEqual(expect.arrayContaining([
      expect.objectContaining({ code: "coordination_target_already_assigned" }),
    ]));
  });

  it("keeps replanning lineage when the same targetId is carried by success criteria", () => {
    const graph = new TaskGoalGraph();
    graph.restore({ revision: 1, goals: [createTaskGoal({
      taskGoalId: "strike-778-attempt-1",
      parentGlobalGoalId: "mission",
      kind: "action",
      state: "replan_required",
      executorParams: { targetId: "778" },
      successCriteria: { targetId: "778", targetRole: "short_range_air_defense" },
      attemptNo: 1,
    })] });
    const result = graph.applyPatch({
      tickId: 20,
      patch: createTaskGoalPatch("create", {
        taskGoalId: "strike-778-attempt-2",
        parentGlobalGoalId: "mission",
        kind: "action",
        executorParams: {},
        preconditions: { targetId: "778" },
        successCriteria: { targetId: "778", targetRole: "short_range_air_defense" },
        supersedesTaskGoalId: "strike-778-attempt-1",
        attemptNo: 2,
      }),
    });
    expect(result.ok).toBe(true);
  });

  it("rejects an incomplete configured stage milestone", () => {
    const validate = new TaskGoalValidator(new ExecutorCatalogStore(), {
      stageGates: [{
        id: "suppression-before-strike",
        prerequisiteContribution: "suppression_window",
        blockActionGoals: true,
      }],
    });
    const patch = createTaskGoalPatch("create", {
      kind: "milestone",
      contribution: "suppression_window",
      decompositionStatus: "open",
      executorId: "",
      successCriteria: {
        stageGate: {
          type: "target_effect",
          targetId: "radar-01",
          eventTypes: ["target_updated"],
          maxDistanceMeters: 0,
        },
      },
    });

    expect(validate.validatePatch(patch, new Map()).errors).toEqual(expect.arrayContaining([
      expect.objectContaining({ code: "milestone_not_sealed" }),
      expect.objectContaining({ code: "milestone_stage_gate_binding_required" }),
      expect.objectContaining({ code: "milestone_stage_gate_distance_invalid" }),
    ]));
  });

  it("rejects a stage milestone whose contribution is not configured", () => {
    const validate = new TaskGoalValidator(new ExecutorCatalogStore(), {
      stageGates: [{
        id: "suppression-before-strike",
        prerequisiteContribution: "suppression_window",
        blockActionGoals: true,
      }],
    });
    const patch = createTaskGoalPatch("create", {
      kind: "milestone",
      contribution: "other_stage",
      decompositionStatus: "sealed",
      executorId: "",
      successCriteria: {
        stageGate: {
          type: "target_effect",
          targetId: "radar-01",
          sourceAgentId: "ew-uav-01",
          acceptedEffects: ["suppressed"],
        },
      },
    });

    expect(validate.validatePatch(patch, new Map()).errors).toEqual(expect.arrayContaining([
      expect.objectContaining({ code: "milestone_contribution_unconfigured" }),
    ]));
  });

  it("rejects a suppression milestone bound to a non-EW observation source", () => {
    const validate = new TaskGoalValidator(new ExecutorCatalogStore(), {
      stageGates: [{
        id: "suppression-before-strike",
        prerequisiteContribution: "suppression_window",
        blockActionGoals: true,
      }],
    });
    const patch = createTaskGoalPatch("create", {
      kind: "milestone",
      contribution: "suppression_window",
      decompositionStatus: "sealed",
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

    expect(validate.validatePatch(patch, new Map(), {
      worldStateSummary: {
        platforms: [
          { id: "tower-red", type: "scenario2_red_command_tower", label: "AWC" },
          { id: "ew-uav-01", type: "scenario2_red_ew_uav", label: "AWG" },
        ],
      },
    }).errors).toEqual(expect.arrayContaining([
      expect.objectContaining({ code: "milestone_suppression_source_role_mismatch" }),
    ]));
  });

  it("rejects a suppression milestone whose bound instance is an engagement-control node", () => {
    const validate = new TaskGoalValidator(new ExecutorCatalogStore(), {
      stageGates: [{
        id: "suppression-before-strike",
        prerequisiteContribution: "suppression_window",
        blockActionGoals: true,
      }],
    });
    const patch = createTaskGoalPatch("create", {
      kind: "milestone",
      contribution: "suppression_window",
      decompositionStatus: "sealed",
      executorId: "",
      successCriteria: {
        stageGate: {
          type: "target_effect",
          targetId: "ecs-01",
          sourceAgentId: "ew-uav-01",
          targetRole: "fire_control_radar",
          eventTypes: [],
          acceptedEffects: ["scan_inactive"],
        },
      },
    });

    const result = validate.validatePatch(patch, new Map(), {
      worldStateSummary: {
        platforms: [{ id: "ew-uav-01", type: "electronic_warfare_uav" }],
        targets: [{
          targetId: "ecs-01",
          targetRole: "engagement_control",
          identityStatus: "resolved",
          affiliation: "opposing",
        }],
      },
    });

    expect(result.errors).toEqual(expect.arrayContaining([
      expect.objectContaining({ code: "milestone_suppression_target_role_mismatch" }),
    ]));
  });

  it("rejects an agent cancellation of an active suppression stage gate", () => {
    const validate = new TaskGoalValidator(new ExecutorCatalogStore(), {
      stageGates: [{
        id: "suppression-before-strike",
        prerequisiteContribution: "suppression_window",
        blockActionGoals: true,
      }],
    });
    const milestone = createTaskGoal({
      taskGoalId: "suppression-radar-01",
      kind: "milestone",
      state: "validating",
      contribution: "suppression_window",
      decompositionStatus: "sealed",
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
    const patch = createTaskGoalPatch("cancel", {
      taskGoalId: milestone.taskGoalId,
      expectedRevision: milestone.revision,
    });

    expect(validate.validatePatch(patch, new Map([[milestone.taskGoalId, milestone]])).errors)
      .toEqual(expect.arrayContaining([
        expect.objectContaining({ code: "milestone_stage_gate_cancel_forbidden" }),
      ]));
  });

  it("accepts a suppression milestone only for a resolved opposing fire-control radar", () => {
    const validate = new TaskGoalValidator(new ExecutorCatalogStore(), {
      stageGates: [{
        id: "suppression-before-strike",
        prerequisiteContribution: "suppression_window",
        blockActionGoals: true,
      }],
    });
    const patch = createTaskGoalPatch("create", {
      kind: "milestone",
      contribution: "suppression_window",
      decompositionStatus: "sealed",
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
    const baseWorld = {
      platforms: [{ id: "ew-uav-01", type: "electronic_warfare_uav" }],
      targets: [{
        targetId: "radar-01",
        targetRole: "fire_control_radar",
        identityStatus: "resolved",
        affiliation: "opposing",
      }],
    };

    expect(validate.validatePatch(patch, new Map(), {
      worldStateSummary: baseWorld,
    })).toEqual({ ok: true, errors: [] });
    expect(validate.validatePatch(patch, new Map(), {
      worldStateSummary: {
        ...baseWorld,
        targets: [{ ...baseWorld.targets[0], identityStatus: "ambiguous" }],
      },
    }).errors).toEqual(expect.arrayContaining([
      expect.objectContaining({ code: "milestone_suppression_target_identity_unresolved" }),
    ]));
    expect(validate.validatePatch(patch, new Map(), {
      worldStateSummary: {
        ...baseWorld,
        targets: [{ ...baseWorld.targets[0], affiliation: "friendly" }],
      },
    }).errors).toEqual(expect.arrayContaining([
      expect.objectContaining({ code: "milestone_suppression_target_affiliation_invalid" }),
    ]));
  });

  it("rejects action adoption until the configured stage milestone succeeds", () => {
    const catalog = new ExecutorCatalogStore();
    catalog.loadFromResponse({
      catalogVersion: "test-stage-gate",
      generatedAt: "2026-01-01T00:00:00Z",
      recordSig: "sig-001",
      executors: [createExecutorCatalogEntry({ executorId: "exec-001" })],
    }, 1);
    const validate = new TaskGoalValidator(catalog, {
      stageGates: [{
        id: "suppression-before-strike",
        prerequisiteContribution: "suppression_window",
        blockActionGoals: true,
      }],
    });
    const milestone = createTaskGoal({
      taskGoalId: "suppression-window",
      kind: "milestone",
      contribution: "suppression_window",
      executorId: "",
      state: "validating",
    });
    const action = createTaskGoalPatch("create", {
      taskGoalId: "strike-radar",
      kind: "action",
      executorId: "exec-001",
    });
    const goals = new Map([[milestone.taskGoalId, milestone]]);

    expect(validate.validatePatch(action, goals).errors).toEqual(expect.arrayContaining([
      expect.objectContaining({ code: "stage_gate_unsatisfied" }),
    ]));

    goals.set(milestone.taskGoalId, { ...milestone, state: "succeeded" });
    expect(validate.validatePatch(action, goals)).toEqual({ ok: true, errors: [] });
  });

  it("rejects unknown placeholders in entity reference fields", () => {
    const result = validator().validatePatch(
      createTaskGoalPatch("create", {
        executorParams: {
          TargetFireSourceId: "unknown",
        },
      }),
      new Map(),
    );

    expect(result.ok).toBe(false);
    expect(result.errors).toEqual(
      expect.arrayContaining([
        expect.objectContaining({
          code: "unknown_entity_reference",
          path: ["executorParams", "TargetFireSourceId"],
        }),
      ]),
    );
  });

  it("does not reject non-entity text that happens to say unknown", () => {
    const result = validator().validatePatch(
      createTaskGoalPatch("create", {
        executorParams: {
          note: "unknown",
        },
      }),
      new Map(),
    );

    expect(result.ok).toBe(true);
  });

  it("rejects concrete runtime action params bound to a generic executor", () => {
    const result = validatorWithExecutors([
      createExecutorCatalogEntry({
        executorId: "target-binding-executor",
        engineAction: "unknown",
        instanceSelector: { instanceId: "target-binding-executor" },
        resourceBindingPolicy: "none",
      }),
    ]).validatePatch(
      createTaskGoalPatch("create", {
        executorId: "target-binding-executor",
        executorParams: {
          action: "releaseFireSuppressionBomb",
          payloadId: "fire-bomb-01",
          targetId: "fire-source-001",
          Location: { lon: 119.95, lat: 30.53, hgt: 0 },
        },
      }),
      new Map(),
    );

    expect(result.ok).toBe(false);
    expect(result.errors).toEqual(
      expect.arrayContaining([
        expect.objectContaining({ code: "executor_action_mismatch" }),
        expect.objectContaining({ code: "executor_not_runtime_bound" }),
      ]),
    );
  });

  it("accepts logical planning actions bound to a generic executor", () => {
    const result = validatorWithExecutors([
      createExecutorCatalogEntry({
        executorId: "target-binding-executor",
        engineAction: "unknown",
        instanceSelector: { instanceId: "target-binding-executor" },
        resourceBindingPolicy: "none",
      }),
    ]).validatePatch(
      createTaskGoalPatch("create", {
        executorId: "target-binding-executor",
        executorParams: {
          action: "planSuppression",
          targetId: "fire-source-001",
          fireSourceId: "fire-source-001",
          requiredBombs: 1,
          targetLocation: { lon: 119.95, lat: 30.53, hgt: 0 },
        },
      }),
      new Map(),
    );

    expect(result.ok).toBe(true);
  });

  it("accepts concrete actor params when they match the runtime action executor", () => {
    const result = validatorWithExecutors([
      createExecutorCatalogEntry({
        executorId: "runtime-action:fire-bomb-01:releaseFireSuppressionBomb",
        engineAction: "releaseFireSuppressionBomb",
        instanceSelector: { instanceId: "fire-bomb-01" },
        resourceBindingPolicy: "executor_instance",
      }),
    ]).validatePatch(
      createTaskGoalPatch("create", {
        executorId: "runtime-action:fire-bomb-01:releaseFireSuppressionBomb",
        executorParams: {
          action: "releaseFireSuppressionBomb",
          payloadId: "fire-bomb-01",
          aircraftId: "airtanker-01",
          targetId: "fire-source-001",
          Location: { lon: 119.95, lat: 30.53, hgt: 0 },
        },
      }),
      new Map(),
    );

    expect(result.ok).toBe(true);
  });

  it("rejects concrete actor params when they do not match the bound executor instance", () => {
    const result = validatorWithExecutors([
      createExecutorCatalogEntry({
        executorId: "runtime-action:airtanker-01:setAircraftSpeedHeadingHeight",
        engineAction: "setAircraftSpeedHeadingHeight",
        instanceSelector: { instanceId: "airtanker-01" },
        resourceBindingPolicy: "executor_instance",
      }),
    ]).validatePatch(
      createTaskGoalPatch("create", {
        executorId: "runtime-action:airtanker-01:setAircraftSpeedHeadingHeight",
        executorParams: {
          action: "setAircraftSpeedHeadingHeight",
          aircraftId: "airtanker-02",
          targetId: "fire-source-001",
          dropLocation: { lon: 119.95, lat: 30.53, hgt: 200 },
        },
      }),
      new Map(),
    );

    expect(result.ok).toBe(false);
    expect(result.errors).toEqual(
      expect.arrayContaining([
        expect.objectContaining({ code: "executor_actor_mismatch" }),
      ]),
    );
  });

  it("rejects flyWaypoints without complete non-zero coordinates and speed", () => {
    const result = validatorWithExecutors([
      createExecutorCatalogEntry({
        executorId: "exec.agent.blue-awacs-01.flyWaypoints",
        engineAction: "flyWaypoints",
        instanceSelector: { instanceId: "blue-awacs-01" },
        resourceBindingPolicy: "executor_instance",
        paramSchema: {
          type: "object",
          required: ["params"],
          properties: { params: { type: "array", items: { type: "object" } } },
        },
      }),
    ]).validatePatch(
      createTaskGoalPatch("create", {
        executorId: "exec.agent.blue-awacs-01.flyWaypoints",
        executorParams: { params: [{ lon: 0, lat: 0, hgt: 8500 }] },
      }),
      new Map(),
    );

    expect(result.ok).toBe(false);
    expect(result.errors).toEqual(expect.arrayContaining([
      expect.objectContaining({ code: "flight_waypoint_invalid" }),
    ]));
  });

  it("rejects an explicit AWACS objective bound to a same-side electronic-warfare aircraft", () => {
    const result = validatorWithExecutors([
      createExecutorCatalogEntry({
        executorId: "exec.agent.blue-ew-runtime-id.flyWaypoints",
        engineAction: "flyWaypoints",
        instanceSelector: { instanceId: "blue-ew-runtime-id" },
        resourceBindingPolicy: "executor_instance",
        paramSchema: {
          type: "object",
          required: ["params"],
          properties: { params: { type: "array", items: { type: "object" } } },
        },
      }),
    ]).validatePatch(
      createTaskGoalPatch("create", {
        group: "blue_force",
        objective: "AWACS 执行支援航线，保持态势感知",
        executorId: "exec.agent.blue-ew-runtime-id.flyWaypoints",
        executorParams: {
          params: [{ lon: 121.9, lat: 29.9, hgt: 7000, speed: 180 }],
        },
      }),
      new Map(),
      {
        agentGroup: "blue_force",
        worldStateSummary: {
          entitySemantics: [{
            id: "blue-ew-runtime-id",
            entitySignature: "blue-ew-01",
            agentNameI18n: "蓝方电子战机",
            iffcode: "100000001",
          }],
        },
      },
    );

    expect(result.ok).toBe(false);
    expect(result.errors).toEqual(expect.arrayContaining([
      expect.objectContaining({ code: "executor_role_mismatch" }),
    ]));
  });

  it("accepts an explicit AWACS objective bound to the same-side AWACS", () => {
    const result = validatorWithExecutors([
      createExecutorCatalogEntry({
        executorId: "exec.agent.blue-awacs-runtime-id.flyWaypoints",
        engineAction: "flyWaypoints",
        instanceSelector: { instanceId: "blue-awacs-runtime-id" },
        resourceBindingPolicy: "executor_instance",
        paramSchema: {
          type: "object",
          required: ["params"],
          properties: { params: { type: "array", items: { type: "object" } } },
        },
      }),
    ]).validatePatch(
      createTaskGoalPatch("create", {
        group: "blue_force",
        objective: "蓝方预警机执行支援航线",
        executorId: "exec.agent.blue-awacs-runtime-id.flyWaypoints",
        executorParams: {
          params: [{ lon: 121.9, lat: 29.9, hgt: 8500, speed: 180 }],
        },
      }),
      new Map(),
      {
        agentGroup: "blue_force",
        worldStateSummary: {
          entitySemantics: [{
            id: "blue-awacs-runtime-id",
            entitySignature: "blue-awacs-01",
            agentNameI18n: "蓝方预警机",
            iffcode: "100000001",
          }],
        },
      },
    );

    expect(result).toEqual({ ok: true, errors: [] });
  });

  it("keeps ordinary same-side route objectives role-neutral", () => {
    const result = validatorWithExecutors([
      createExecutorCatalogEntry({
        executorId: "exec.agent.blue-ew-runtime-id.flyWaypoints",
        engineAction: "flyWaypoints",
        instanceSelector: { instanceId: "blue-ew-runtime-id" },
        resourceBindingPolicy: "executor_instance",
        paramSchema: {
          type: "object",
          required: ["params"],
          properties: { params: { type: "array", items: { type: "object" } } },
        },
      }),
    ]).validatePatch(
      createTaskGoalPatch("create", {
        group: "blue_force",
        objective: "执行北侧支援航线",
        executorId: "exec.agent.blue-ew-runtime-id.flyWaypoints",
        executorParams: {
          params: [{ lon: 121.9, lat: 29.9, hgt: 7000, speed: 180 }],
        },
      }),
      new Map(),
      {
        agentGroup: "blue_force",
        worldStateSummary: {
          entitySemantics: [{
            id: "blue-ew-runtime-id",
            entitySignature: "blue-ew-01",
            iffcode: "100000001",
          }],
        },
      },
    );

    expect(result).toEqual({ ok: true, errors: [] });
  });

  it("rejects cross-side executors and intercept goals without matching confirmed-track evidence", () => {
    const result = validatorWithExecutors([
      createExecutorCatalogEntry({
        executorId: "exec.agent.blue-strike-01.flyWaypoints",
        engineAction: "flyWaypoints",
        instanceSelector: { instanceId: "blue-strike-runtime-id" },
        resourceBindingPolicy: "executor_instance",
        paramSchema: {
          type: "object",
          required: ["params"],
          properties: { params: { type: "array", items: { type: "object" } } },
        },
      }),
    ]).validatePatch(
      createTaskGoalPatch("create", {
        group: "red_force",
        objective: "红方截击机拦截蓝方攻击机",
        executorId: "exec.agent.blue-strike-01.flyWaypoints",
        executorParams: {
          params: [{ lon: 122.1, lat: 29.9, hgt: 6500, speed: 230 }],
        },
        preconditions: {},
      }),
      new Map(),
      {
        agentGroup: "red_force",
        worldStateSummary: {
          entitySemantics: [{
            id: "blue-strike-runtime-id",
            entitySignature: "blue-strike-01",
            iffcode: "100000001",
          }],
          tracks: [],
        },
      },
    );

    expect(result.ok).toBe(false);
    expect(result.errors).toEqual(expect.arrayContaining([
      expect.objectContaining({ code: "executor_side_mismatch" }),
      expect.objectContaining({ code: "intercept_track_evidence_required" }),
    ]));
  });

  it("accepts a same-side intercept route bound to exact confirmed-track evidence", () => {
    const result = validatorWithExecutors([
      createExecutorCatalogEntry({
        executorId: "exec.agent.red-interceptor-01.flyWaypoints",
        engineAction: "flyWaypoints",
        instanceSelector: { instanceId: "red-interceptor-runtime-id" },
        resourceBindingPolicy: "executor_instance",
        paramSchema: {
          type: "object",
          required: ["params"],
          properties: { params: { type: "array", items: { type: "object" } } },
        },
      }),
    ]).validatePatch(
      createTaskGoalPatch("create", {
        group: "red_force",
        objective: "红方截击机前往拦截点",
        executorId: "exec.agent.red-interceptor-01.flyWaypoints",
        executorParams: {
          params: [{ lon: 122.1, lat: 29.9, hgt: 6500, speed: 230 }],
        },
        preconditions: {
          confirmedTrackId: "track-ewr-strike-01",
          sourceAgentId: "red-ewr-runtime-id",
          targetId: "blue-strike-runtime-id",
        },
      }),
      new Map(),
      {
        agentGroup: "red_force",
        worldStateSummary: {
          entitySemantics: [
            { id: "red-interceptor-runtime-id", entitySignature: "red-interceptor-01", iffcode: "200000001" },
            { id: "red-ewr-runtime-id", entitySignature: "red-ewr-01", iffcode: "200000001" },
            { id: "blue-strike-runtime-id", entitySignature: "blue-strike-01", iffcode: "100000001" },
          ],
          tracks: [{
            trackId: "track-ewr-strike-01",
            sourceAgentId: "red-ewr-runtime-id",
            targetId: "blue-strike-runtime-id",
            status: "confirmed",
            confirmed: true,
          }],
        },
      },
    );

    expect(result).toEqual({ ok: true, errors: [] });
  });

  it("accepts a targeted suppression goal only when observed identity matches the intent", () => {
    const executor = createExecutorCatalogEntry({
      executorId: "exec.agent.red-ew.releaseAntiRadiationMissile",
      engineAction: "releaseAntiRadiationMissile",
      instanceSelector: { instanceId: "red-ew" },
      resourceBindingPolicy: "executor_instance",
    });
    const validate = (targetRole: string) => validatorWithExecutors([executor]).validatePatch(
      createTaskGoalPatch("create", {
        group: "red_force",
        objective: "对已识别火控雷达实施反辐射压制",
        executorId: executor.executorId,
        executorParams: { agentId: "red-ew", targetId: "blue-target" },
        preconditions: {
          confirmedTrackId: "track-blue-target",
          sourceAgentId: "red-awacs",
          targetId: "blue-target",
        },
      }),
      new Map(),
      {
        agentGroup: "red_force",
        worldStateSummary: {
          entitySemantics: [{ id: "red-ew", entitySignature: "red-ew", iffcode: "R" }],
          tracks: [{
            trackId: "track-blue-target", sourceAgentId: "red-awacs", targetId: "blue-target",
            status: "confirmed", confirmed: true, identityStatus: "resolved",
            affiliation: "opposing", targetRole,
          }],
        },
      },
    );

    expect(validate("fire_control_radar")).toEqual({ ok: true, errors: [] });
    expect(validate("short_range_air_defense").errors).toEqual(expect.arrayContaining([
      expect.objectContaining({ code: "target_role_mismatch" }),
    ]));
  });

  it("recognizes a resolved M901 as a long-range launcher target", () => {
    const executor = createExecutorCatalogEntry({
      executorId: "exec.agent.red-striker.wTWpSCUl",
      engineAction: "wTWpSCUl",
      instanceSelector: { instanceId: "red-striker" },
      resourceBindingPolicy: "executor_instance",
    });
    const validate = (targetRole: string) => validatorWithExecutors([executor]).validatePatch(
      createTaskGoalPatch("create", {
        group: "red_force",
        objective: "打击已识别的 M901 远程防空发射车",
        executorId: executor.executorId,
        executorParams: { targetId: "launcher-744" },
        preconditions: { confirmedTrackId: "track-744", sourceAgentId: "red-tower", targetId: "launcher-744" },
      }),
      new Map(),
      {
        agentGroup: "red_force",
        worldStateSummary: {
          tracks: [{
            trackId: "track-744", sourceAgentId: "red-tower", targetId: "launcher-744",
            status: "confirmed", confirmed: true, identityStatus: "resolved",
            affiliation: "opposing", targetRole,
          }],
        },
      },
    );
    expect(validate("long_range_launcher")).toEqual({ ok: true, errors: [] });
    expect(validate("short_range_air_defense").errors).toEqual(expect.arrayContaining([
      expect.objectContaining({ code: "target_role_mismatch" }),
    ]));
  });

  it("uses the structured current target role when the objective mentions later-stage target roles", () => {
    const executor = createExecutorCatalogEntry({
      executorId: "exec.agent.red-missile.releaseAntiRadiationMissile",
      engineAction: "releaseAntiRadiationMissile",
      instanceSelector: { instanceId: "red-missile" },
      resourceBindingPolicy: "executor_instance",
    });
    const result = validatorWithExecutors([executor]).validatePatch(
      createTaskGoalPatch("create", {
        group: "red_force",
        objective: "打击火控雷达并确认毁伤，为后续 ECS 与近程防空并行清除建立前提",
        executorId: executor.executorId,
        executorParams: { agentId: "red-missile", targetId: "blue-radar" },
        preconditions: {
          confirmedTrackId: "track-blue-radar",
          sourceAgentId: "red-awacs",
          targetId: "blue-radar",
        },
        successCriteria: {
          targetId: "blue-radar",
          targetRole: "fire_control_radar",
          acceptedTargetEffects: ["destroyed", "disabled"],
        },
      }),
      new Map(),
      {
        agentGroup: "red_force",
        worldStateSummary: {
          entitySemantics: [{ id: "red-missile", entitySignature: "red-missile", iffcode: "R" }],
          tracks: [{
            trackId: "track-blue-radar", sourceAgentId: "red-awacs", targetId: "blue-radar",
            status: "confirmed", confirmed: true, identityStatus: "resolved",
            affiliation: "opposing", targetRole: "fire_control_radar",
          }],
        },
      },
    );

    expect(result).toEqual({ ok: true, errors: [] });
  });

  it("rejects a target that is not in this faction's resolved confirmed tracks", () => {
    const executor = createExecutorCatalogEntry({
      executorId: "exec.agent.red-ew.releaseAntiRadiationMissile",
      engineAction: "releaseAntiRadiationMissile",
      instanceSelector: { instanceId: "red-ew" },
      resourceBindingPolicy: "executor_instance",
    });
    const result = validatorWithExecutors([executor]).validatePatch(
      createTaskGoalPatch("create", {
        group: "red_force",
        objective: "压制火控雷达",
        executorId: executor.executorId,
        executorParams: { agentId: "red-ew", targetId: "unseen-blue-target" },
      }),
      new Map(),
      {
        worldStateSummary: {
          entitySemantics: [{ id: "red-ew", entitySignature: "red-ew", iffcode: "R" }],
          tracks: [{ identityStatus: "resolved", status: "confirmed", confirmed: true, targetId: "other" }],
        },
      },
    );

    expect(result.errors).toEqual(expect.arrayContaining([
      expect.objectContaining({ code: "target_track_evidence_required" }),
    ]));
  });
});
