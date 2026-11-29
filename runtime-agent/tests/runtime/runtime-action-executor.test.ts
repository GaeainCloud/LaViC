import { describe, expect, it } from "vitest";

import type { FastExecutorInput, MemoryMdConfig, ToolMdConfig } from "../../src/runtime/fast-executor.js";
import {
  createRuntimeActionExecutors,
  runtimeActionExecutorId,
} from "../../src/runtime/executors/runtime-action-executor.js";
import type { LoadedScenario, RuntimeSnapshot } from "../../src/schemas/runtime.js";
import type { TodoItem } from "../../src/runtime/todo-types.js";

describe("RuntimeActionExecutor", () => {
  it("generates instance-bound executors from runtime actions and emits PoiCmd-compatible commands", () => {
    const snap = snapshot();
    const executors = createRuntimeActionExecutors(snap);
    const strikeExecutor = executors.find((executor) =>
      executor.runtimeBinding.actionKeyword === "wTWpSCUl",
    );

    expect(strikeExecutor?.executorId).toBe(
      runtimeActionExecutorId("missile-1", "wTWpSCUl", "missionable:wTWpSCUl"),
    );
    expect(strikeExecutor?.runtimeBinding).toMatchObject({
      instanceId: "missile-1",
      actionKey: "missionable:wTWpSCUl",
      actionKeyword: "wTWpSCUl",
      dynamicKind: "missionable",
      source: "missionableDynamics",
      poiCmd: true,
      paramsSchema: { targetId: "string", Location: "point" },
    });

    const todo: TodoItem = {
      todoId: "todo_strike_target_1",
      title: "Strike target",
      description: "Strike target",
      state: "pending",
      goalId: "strike-detected-target",
      executorId: strikeExecutor!.executorId,
      executorParams: {
        targetId: "target-1",
        LaunchWpk: "route0",
      },
      priority: 95,
      dependsOn: [],
      trigger: { type: "immediate" },
      createdAtTick: 3,
      updatedAtTick: 3,
    };

    const output = strikeExecutor!.executeTodo(ctx(snap), todo);
    expect(output.reviewDecision.approvedCommands).toHaveLength(1);
    expect(output.reviewDecision.approvedCommands[0]).toMatchObject({
      name: "world.entity.command.action",
      payload: {
        agent_id: "missile-1",
        action: "wTWpSCUl",
        params: {
          targetId: "target-1",
          LaunchWpk: "route0",
          Location: { lon: 120.1, lat: 23.2, hgt: 0 },
        },
      },
    });
    expect(output.proposals[0]?.artifacts[0]).toMatchObject({
      type: "runtime_action_decision",
      executorId: strikeExecutor!.executorId,
    });
  });

  it("does not dispatch strike commands with invalid target coordinates", () => {
    const snap = snapshot();
    (snap.targets[0] as Record<string, unknown>).location = {
      lon: 0.0000065,
      lat: 0,
      hgt: -1.4536774485912138e132,
    };
    const strikeExecutor = createRuntimeActionExecutors(snap).find((executor) =>
      executor.runtimeBinding.actionKeyword === "wTWpSCUl",
    );
    const todo: TodoItem = {
      todoId: "todo_strike_bad_location",
      title: "Strike target",
      description: "Strike target",
      state: "pending",
      goalId: "strike-detected-target",
      executorId: strikeExecutor!.executorId,
      executorParams: {
        targetId: "target-1",
        LaunchWpk: "route0",
      },
      priority: 95,
      dependsOn: [],
      trigger: { type: "immediate" },
      createdAtTick: 3,
      updatedAtTick: 3,
    };

    const output = strikeExecutor!.executeTodo(ctx(snap), todo);

    expect(output.reviewDecision.approvedCommands).toHaveLength(0);
    expect(output.reviewDecision.notes).toContain(
      "runtime strike action missing or invalid target Location",
    );
  });

  it("marks AgentLoadedInfos actions for AgentCommand and preserves instance metadata", () => {
    const snap = snapshot();
    snap.platforms = [{
      agentId: "233169447719174196",
      agentInstId: "airtanker-01",
      agentName: "Airtanker 01",
      agentNameI18n: "运-5灭火飞机 01",
      agentType: "airtanker_01",
      actions: [{
        axnKeyword: "setAircraftSpeedHeadingHeight",
        axnNameI18n: "速度航向高度统一控制",
        source: "AgentLoadedInfos.agentData.axns",
        poiCmd: false,
        vardefs: [],
      }],
    }];

    const [executor] = createRuntimeActionExecutors(snap);

    expect(executor.runtimeBinding).toMatchObject({
      instanceId: "233169447719174196",
      engineAgentId: "233169447719174196",
      agentInstanceId: "airtanker-01",
      agentName: "Airtanker 01",
      agentNameI18n: "运-5灭火飞机 01",
      source: "AgentLoadedInfos.agentData.axns",
      poiCmd: false,
    });
  });

  it("keeps pre-normalized LaViC action bindings readable", () => {
    const snap = snapshot();
    snap.platforms[0].runtimeActions = [
      {
        keyword: "wTWpSCUl",
        actionKey: "agent-action:action-strike:wTWpSCUl",
        name: "Launch",
        dynamicKind: "agent-action",
        source: "AgentLoadedInfos.agentData.axns",
        paramsSchema: { vardefs: [{ varKeyword: "Location", varType: "Location" }] },
        rawAction: {
          scriptId: "action-strike",
          axnKeyword: "wTWpSCUl",
          vardefs: [{ varKeyword: "Location", varType: "Location" }],
        },
      },
    ];

    const [executor] = createRuntimeActionExecutors(snap);

    expect(executor.runtimeBinding).toMatchObject({
      actionKey: "agent-action:action-strike:wTWpSCUl",
      actionKeyword: "wTWpSCUl",
      paramsSchema: {
        vardefs: [{ varKeyword: "Location", varType: "Location" }],
      },
      rawAction: {
        scriptId: "action-strike",
        axnKeyword: "wTWpSCUl",
        vardefs: [{ varKeyword: "Location", varType: "Location" }],
      },
    });
    expect(executor.runtimeBinding.rawAction).not.toHaveProperty("rawAction");
    expect(executor.runtimeBinding.paramsSchema).not.toHaveProperty("paramsSchema");
  });

  it("keeps LaViC action records as separate executors when keywords overlap", () => {
    const snap = snapshot();
    snap.platforms[0].runtimeActions = [
      {
        keyword: "Inspect",
        axnSig: "mission-inspect",
        name: "Mission inspect",
        dynamicKind: "missionable",
        source: "missionableDynamics",
      },
      {
        keyword: "Inspect",
        axnSig: "nav-inspect",
        name: "Navigation inspect",
        dynamicKind: "navigatable",
        source: "navigatableDynamics",
      },
      {
        keyword: "Inspect",
        axnSig: "mission-inspect",
        name: "Duplicate mission inspect",
        dynamicKind: "missionable",
        source: "missionableDynamics",
      },
    ];

    const executors = createRuntimeActionExecutors(snap).filter(
      (executor) => executor.runtimeBinding.actionKeyword === "Inspect",
    );

    expect(executors).toHaveLength(2);
    expect(executors.map((executor) => executor.executorId).sort()).toEqual([
      runtimeActionExecutorId("missile-1", "Inspect", "missionable:mission-inspect:Inspect"),
      runtimeActionExecutorId("missile-1", "Inspect", "navigatable:nav-inspect:Inspect"),
    ].sort());
    expect(executors).toEqual(
      expect.arrayContaining([
        expect.objectContaining({
          runtimeBinding: expect.objectContaining({
            actionKey: "missionable:mission-inspect:Inspect",
            source: "missionableDynamics",
            rawAction: expect.objectContaining({ axnSig: "mission-inspect" }),
          }),
        }),
        expect.objectContaining({
          runtimeBinding: expect.objectContaining({
            actionKey: "navigatable:nav-inspect:Inspect",
            source: "navigatableDynamics",
            rawAction: expect.objectContaining({ axnSig: "nav-inspect" }),
          }),
        }),
      ]),
    );
  });

  it("wraps waypoint params with semantic target context for waypoint runtime actions", () => {
    const snap = snapshot();
    snap.platforms[0].agentId = "uav-1";
    snap.platforms[0].id = "uav-1";
    snap.platforms[0].position = { lon: 119.93, lat: 30.74, hgt: 120 };
    snap.platforms[0].runtimeActions = [
      {
        keyword: "NewHeading",
        actionKey: "agent-action:NewHeading",
        name: "New heading",
        dynamicKind: "agent-action",
        source: "AgentLoadedInfos.agentData.axns",
        paramsSchema: {
          vardefs: [{ varKeyword: "params", varType: "Location" }],
        },
      },
    ];
    const [executor] = createRuntimeActionExecutors(snap);
    const waypoint = { lon: 119.875, lat: 30.6928, hgt: 200 };
    const todo: TodoItem = {
      todoId: "taskgoal_uav_observe_fire_source_002",
      title: "Observe fire source",
      description: "Observe fire source",
      state: "pending",
      goalId: "uav-observe-fire-source-002",
      executorId: executor.executorId,
      executorParams: {
        action: "NewHeading",
        targetId: "fire-source-002",
        params: [waypoint],
      },
      priority: 50,
      dependsOn: [],
      trigger: { type: "immediate" },
      createdAtTick: 3,
      updatedAtTick: 3,
      metadata: {
        source: "task-goal-runtime",
        taskGoalId: "uav-observe-fire-source-002",
      },
    };

    const output = executor.executeTodo(ctx(snap), todo);
    const params = output.reviewDecision.approvedCommands[0].payload.params as Record<string, unknown>;

    expect(output.reviewDecision.approvedCommands[0]).toMatchObject({
      commandId: "rt_uav-1_NewHeading_fire-source-002_3",
      payload: {
        agent_id: "uav-1",
        action: "NewHeading",
        targetId: "fire-source-002",
        params: {
          params: ["119.875", "30.6928", "200", "0", "0"],
        },
      },
    });
    expect(params).not.toHaveProperty("targetLocation");
    expect(params).not.toHaveProperty("waypoints");
    expect(params).not.toHaveProperty("CommandHeadingDeg");
    expect(output.proposals[0]?.artifacts[0]).toMatchObject({
      plannerAction: {
        semanticParams: {
          targetId: "fire-source-002",
          waypoints: [waypoint],
          waypoint,
          lon: waypoint.lon,
          lat: waypoint.lat,
          hgt: waypoint.hgt,
        },
      },
    });
  });

  it("derives waypoint arrays from target locations for waypoint runtime actions", () => {
    const snap = snapshot();
    snap.platforms[0].agentId = "uav-1";
    snap.platforms[0].id = "uav-1";
    snap.platforms[0].runtimeActions = [
      {
        keyword: "NewHeading",
        actionKey: "agent-action:NewHeading",
        name: "New heading",
        dynamicKind: "agent-action",
        source: "AgentLoadedInfos.agentData.axns",
        paramsSchema: {
          vardefs: [{ varKeyword: "params", varType: "Location" }],
        },
      },
    ];
    const [executor] = createRuntimeActionExecutors(snap);
    const waypoint = { lon: 119.875, lat: 30.6928, hgt: 200 };
    const todo: TodoItem = {
      todoId: "taskgoal_uav_observe_fire_source_002",
      title: "Observe fire source",
      description: "Observe fire source",
      state: "pending",
      goalId: "uav-observe-fire-source-002",
      executorId: executor.executorId,
      executorParams: {
        action: "NewHeading",
        targetId: "fire-source-002",
        params: [],
        targetLocation: waypoint,
      },
      priority: 50,
      dependsOn: [],
      trigger: { type: "immediate" },
      createdAtTick: 3,
      updatedAtTick: 3,
    };

    const output = executor.executeTodo(ctx(snap), todo);

    expect(output.reviewDecision.approvedCommands[0]).toMatchObject({
      payload: {
        agent_id: "uav-1",
        action: "NewHeading",
        targetId: "fire-source-002",
        params: {
          params: ["119.875", "30.6928", "200", "0", "0"],
        },
      },
    });
    const params = output.reviewDecision.approvedCommands[0].payload.params as Record<string, unknown>;
    expect(params).not.toHaveProperty("targetLocation");
    expect(params).not.toHaveProperty("waypoints");
  });

  it("does not dispatch waypoint runtime actions without a valid waypoint", () => {
    const snap = snapshot();
    snap.platforms[0].agentId = "uav-1";
    snap.platforms[0].id = "uav-1";
    snap.platforms[0].runtimeActions = [
      {
        keyword: "NewHeading",
        actionKey: "agent-action:NewHeading",
        name: "New heading",
        dynamicKind: "agent-action",
        source: "AgentLoadedInfos.agentData.axns",
      },
    ];
    const [executor] = createRuntimeActionExecutors(snap);
    const todo: TodoItem = {
      todoId: "taskgoal_uav_observe_missing_waypoint",
      title: "Observe fire source",
      description: "Observe fire source",
      state: "pending",
      goalId: "uav-observe-fire-source",
      executorId: executor.executorId,
      executorParams: {
        action: "NewHeading",
        targetId: "missing-fire-source",
      },
      priority: 50,
      dependsOn: [],
      trigger: { type: "immediate" },
      createdAtTick: 3,
      updatedAtTick: 3,
    };

    const output = executor.executeTodo(ctx(snap), todo);

    expect(output.reviewDecision.approvedCommands).toHaveLength(0);
    expect(output.reviewDecision.notes).toContain(
      "runtime waypoint action missing valid waypoint params",
    );
  });

  it("derives heading for target-bound speed-heading-height runtime actions", () => {
    const snap = snapshot();
    snap.platforms[0] = {
      agentId: "airtanker-01",
      id: "airtanker-01",
      label: "Airtanker 01",
      position: { lon: 119.93, lat: 30.74, hgt: 200 },
      runtimeActions: [
        {
          keyword: "setAircraftSpeedHeadingHeight",
          actionKey: "aircraft-01:setAircraftSpeedHeadingHeight",
          name: "setAircraftSpeedHeadingHeight",
          paramsSchema: {
            vardefs: [
              { varKeyword: "CommandSpeedMps", varType: "Number" },
              { varKeyword: "CommandHeadingDeg", varType: "Number" },
              { varKeyword: "CommandHeightM", varType: "Number" },
            ],
          },
        },
      ],
    };
    const [executor] = createRuntimeActionExecutors(snap);
    const targetLocation = { lon: 119.875, lat: 30.6928, hgt: 200 };
    const todo: TodoItem = {
      todoId: "taskgoal_position_aircraft",
      title: "Position aircraft",
      description: "Position aircraft",
      state: "pending",
      goalId: "position-aircraft",
      executorId: executor.executorId,
      executorParams: {
        action: "setAircraftSpeedHeadingHeight",
        targetId: "fire-source-002",
        targetLocation,
        CommandSpeedMps: 65,
        CommandHeightM: 900,
      },
      priority: 80,
      dependsOn: [],
      trigger: { type: "immediate" },
      createdAtTick: 3,
      updatedAtTick: 3,
    };

    const output = executor.executeTodo(ctx(snap), todo);
    const params = output.reviewDecision.approvedCommands[0].payload.params as Record<string, unknown>;

    expect(params).toMatchObject({
      CommandSpeedMps: 65,
      CommandHeightM: 900,
    });
    expect(typeof params.CommandHeadingDeg).toBe("number");
    expect(params.CommandHeadingDeg).not.toBe(0);
    expect(params).not.toHaveProperty("targetId");
    expect(params).not.toHaveProperty("targetLocation");
  });

  it("does not synthesize executors from legacy instance labels", () => {
    const snap = snapshot();
    snap.platforms[0].runtimeActions = [];
    snap.platforms[0].actionCatalog = [];
    snap.platforms[0].actions = [];
    snap.platforms[0].missionableDynamics = [];

    expect(createRuntimeActionExecutors(snap)).toHaveLength(0);
  });
});

function snapshot(): RuntimeSnapshot {
  return {
    recordSig: "sr_runtime_action_test",
    sessionId: "runtime-action-test",
    schemaVersion: "v1",
    snapshotRef: "snap-runtime-action",
    tickTime: 3,
    simTime: 3,
    stepFreq: 1,
    platforms: [
      {
        agentId: "missile-1",
        id: "missile-1",
        label: "UYK",
        runtimeActions: [
          {
            keyword: "wTWpSCUl",
            name: "Strike",
            dynamicKind: "missionable",
            source: "missionableDynamics",
            paramsSchema: { targetId: "string", Location: "point" },
          },
        ],
      },
    ],
    tracks: [],
    targets: [
      {
        targetId: "target-1",
        label: "Blue target",
        confidence: 0.8,
        location: { lon: 120.1, lat: 23.2, hgt: 0 },
      },
    ],
    formations: [],
    resourceState: [],
    recentEvents: [],
    commandAcks: [],
    health: {
      gaeactor: "ready",
    },
  };
}

function ctx(snapshotValue: RuntimeSnapshot): FastExecutorInput {
  return {
    scenario: scenario(),
    snapshot: snapshotValue,
    tickId: 3,
    toolConfig: emptyToolConfig(),
    memoryConfig: emptyMemoryConfig(),
    planGoal: {
      name: "strike-detected-target",
      sourcePath: "blackboard:todo",
      body: "Strike target",
      data: {
        goals: [],
      },
    },
    executionMemory: [],
    previousTicks: [],
  };
}

function scenario(): LoadedScenario {
  return {
    recordSig: "sr_runtime_action_test",
    workspacePath: "/tmp/runtime-action-test",
    runtime: {
      recordSig: "sr_runtime_action_test",
      tickHz: 1,
      decisionArchitecture: "hybrid",
      adaptiveTick: {
        enabled: false,
        idleTickHz: 0.25,
        activeTickHz: 1,
        activateOnEventTypes: [],
        activateOnKeywords: [],
      },
      phases: [],
      agents: [],
      workflows: ["default"],
      slowDecision: {
        enabled: true,
        maxRuntimeMs: 120000,
        minIntervalMs: 60000,
        timeoutBackoffMs: 120000,
        todoEnabled: true,
        todoIntervalMs: 10000,
        todoMaxPerCycle: 3,
        llmAnalysisInterval: 5,
      },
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
    plans: [],
  };
}

function emptyToolConfig(): ToolMdConfig {
  return {
    entities: [],
    findEntityByInstanceId() {
      return undefined;
    },
    findActionsByTrigger() {
      return [];
    },
    isActionAllowed() {
      return true;
    },
  };
}

function emptyMemoryConfig(): MemoryMdConfig {
  return {
    entityRelations: {},
    phaseHistory: { current: "idle", transitions: [] },
    pendingGoals: [],
    getChildrenOfType() {
      return [];
    },
    isGoalPending() {
      return false;
    },
  };
}
