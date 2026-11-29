import pino from "pino";
import { describe, expect, it, vi } from "vitest";

import type { ControlPlaneCommand, LoadedScenario, RuntimeSnapshot } from "../../src/schemas/runtime.js";
import { InMemoryBlackboard } from "../../src/runtime/blackboard.js";
import {
  FastExecutorRegistry,
  type FastExecutor,
  type FastExecutorInput,
  type FastExecutorOutput,
} from "../../src/runtime/fast-executor.js";
import {
  createRuntimeActionExecutors,
  runtimeActionExecutorId,
} from "../../src/runtime/executors/runtime-action-executor.js";
import { TodoScheduler } from "../../src/runtime/todo-scheduler.js";
import type { TodoItem } from "../../src/runtime/todo-types.js";

const forestFireDomainRuntime = {
  domainRuntime: {
    profile: "forest-fire",
    todo: {
      executorPromptPatterns: [
        "runtime-action:releaseFireSuppressionBomb",
        "action:releaseFireSuppressionBomb",
      ],
      targetIdParamKeys: [
        "targetId",
        "target_id",
        "TargetFireSourceId",
        "fireSourceId",
        "fire_source_id",
      ],
      eventTargetIdFields: ["fireSourceId", "fire_source_id"],
      goalTargetIdFields: ["fireSourceId", "fire_source_id"],
      targetEffects: [
        {
          id: "fire-suppression-effect",
          titleTemplate: "投放第 {index}/{total} 发灭火弹至 {targetId}",
          descriptionTemplate: "根据 plan goal {goalId} 生成灭火效果任务。",
          blockedReason: "无可用灭火弹投放执行器",
          goalTypeIncludes: ["fire-suppression", "extinguish"],
          actionKeywords: ["releaseFireSuppressionBomb"],
          requiredEffectKey: "fire_suppression_hit",
          defaultTriggerEventTypes: ["fire_source_detected", "fire-source-detected"],
          detectionEventTypes: ["fire_source_detected", "fire-source-detected", "fire_source"],
          detectionEventTypeIncludes: [
            "fire_source",
            "target_detected",
            "target_updated",
            "gaeactor_detection_event",
          ],
          targetTextIncludes: ["fire-source", "fire_source", "fire source", "fire", "火源"],
          releaseTodoMarkers: [
            "releaseFireSuppressionBomb",
            "fire-suppression-effect",
            "fire-suppression",
            "extinguish-fire-source",
          ],
          targetParamKeys: ["targetId", "TargetFireSourceId"],
          targetMatchParamKeys: [
            "targetId",
            "target_id",
            "TargetFireSourceId",
            "fireSourceId",
            "fire_source_id",
          ],
          goalParamFields: [
            "dropRadiusMeters",
            "releaseRadiusMeters",
            "releaseDistanceMeters",
            "suppression_radius_m",
            "payloadType",
            "payloadCount",
            "carrierAircraftId",
          ],
          locationFields: ["dropLocation", "location", "targetLocation"],
          radiusParamKeys: [
            "releaseRadiusMeters",
            "releaseDistanceMeters",
            "dropRadiusMeters",
            "suppression_radius_m",
          ],
          defaultRadiusMeters: 100,
          locationParamKey: "Location",
          locationComponentParams: {
            lon: "TargetLoc_lon",
            lat: "TargetLoc_lat",
            hgt: "TargetLoc_hgt",
          },
          launchParamKey: "LaunchWpk",
          launchParamPrefix: "bomb_route_",
        },
      ],
    },
    identity: {
      entityIdFields: ["fireSourceId", "fire_source_id"],
      eventTargetIdFields: ["fireSourceId", "fire_source_id"],
      semanticAliases: [
        { pattern: "fire\\s*-?\\s*source\\s*-?\\s*0*(\\d+)", template: "fire-source-{pad3:1}" },
        { pattern: "fire-source-0*(\\d+)", template: "fire-source-{pad3:1}" },
        { pattern: "火源\\s*0*(\\d+)", template: "fire-source-{pad3:1}" },
      ],
    },
  },
} satisfies Record<string, unknown>;

function isRecord(value: unknown): value is Record<string, unknown> {
  return Boolean(value && typeof value === "object" && !Array.isArray(value));
}

function scenario(
  goals: Array<Record<string, unknown>>,
  data: Record<string, unknown> = {},
): LoadedScenario {
  return {
    recordSig: "sr_todo_test",
    workspacePath: "/tmp/runtime-agent-todo-test",
    runtime: {
      recordSig: "sr_todo_test",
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
    plans: [
      {
        name: "todo-plan.md",
        sourcePath: "/tmp/todo-plan.md",
        body: "todo test plan",
        data: {
          planId: "todo-plan",
          ...data,
          goals,
        },
      },
    ],
  };
}

function forestScenario(
  goals: Array<Record<string, unknown>>,
  data: Record<string, unknown> = {},
): LoadedScenario {
  return scenario(goals, {
    ...forestFireDomainRuntime,
    ...data,
    domainRuntime: {
      ...(forestFireDomainRuntime.domainRuntime as Record<string, unknown>),
      ...(isRecord(data.domainRuntime) ? data.domainRuntime : {}),
    },
  });
}

function snapshot(input?: {
  targetDetected?: boolean;
  eventType?: string;
}): RuntimeSnapshot {
  return {
    recordSig: "sr_todo_test",
    sessionId: "todo-session",
    schemaVersion: "v1",
    snapshotRef: input?.targetDetected ? "snap-target" : "snap-empty",
    tickTime: Date.now() / 1000,
    simTime: input?.targetDetected ? 20 : 10,
    stepFreq: 1,
    platforms: [{ agentId: "red-1", id: "red-1", label: "SWE", heading: 90, speed: 250, hgt: 2000 }],
    tracks: [],
    targets: input?.targetDetected
      ? [
          {
            targetId: "target-1",
            sourceAgentId: "red-1",
            targetType: "bunker",
            handleAgentIds: ["asset-1"],
          },
        ]
      : [],
    formations: [],
    resourceState: [],
    recentEvents: input?.targetDetected
      ? [
          {
            eventId: "evt-target-1",
            eventType: input.eventType ?? "target_detected",
            targetId: "target-1",
          },
        ]
      : [],
    commandAcks: [],
    health: {
      gaeactor: "ready",
      envSocket: true,
      hubHttp: true,
    },
  };
}

function command(commandId: string): ControlPlaneCommand {
  return {
    commandId,
    actor: {
      actorId: "todo-test-executor",
      actorType: "agent",
      roles: ["runtime_fast_executor"],
      scopes: ["world.write"],
      sourceAdapter: "runtime-agent",
    },
    name: "world.entity.command.action",
    version: "v1",
    execution: { dryRun: false, idempotencyKey: commandId, priority: "high" },
    payload: {
      agent_id: "red-1",
      action: "TestAction",
      params: {},
    },
  };
}

function output(ctx: FastExecutorInput, commandId = `cmd_todo_${ctx.tickId}`): FastExecutorOutput {
  const approvedCommand = command(commandId);
  return {
    proposals: [
      {
        proposalId: `proposal_${commandId}`,
        agentId: "todo-test-executor",
        tickId: ctx.tickId,
        type: "command",
        confidence: 1,
        rationale: "todo test",
        actions: [],
        commands: [approvedCommand],
        artifacts: [],
        consumes: [],
      },
    ],
    reviewDecision: {
      tickId: ctx.tickId,
      approvedActions: [],
      approvedCommands: [approvedCommand],
      rejectedActions: [],
      notes: ["approved"],
    },
  };
}

function acknowledgeTodoCommands(
  runtimeSnapshot: RuntimeSnapshot,
  todo: TodoItem,
  status = "APPLIED",
): void {
  runtimeSnapshot.commandAcks = (todo.lastCommandIds ?? []).map((commandId) => ({
    commandId,
    status,
    handledBy: "test-control-plane",
  }));
}

function createScheduler(input: {
  scenario: LoadedScenario;
  registry: FastExecutorRegistry;
  blackboard: InMemoryBlackboard;
  snapshot: RuntimeSnapshot;
  tickId?: number;
  llmAnalysisInterval?: number;
  sourceMode?: ConstructorParameters<typeof TodoScheduler>[0]["sourceMode"];
  llmRunner?: ConstructorParameters<typeof TodoScheduler>[0]["llmRunner"];
  dispatch?: (todo: TodoItem, result: FastExecutorOutput) => Promise<{ accepted: boolean; commandIds: string[]; error?: string }>;
}) {
  return new TodoScheduler({
    intervalMs: 10000,
    maxPerCycle: 3,
    llmAnalysisInterval: input.llmAnalysisInterval ?? 1,
    sourceMode: input.sourceMode,
    logger: pino({ enabled: false }),
    llmRunner: input.llmRunner,
    cycleInput: () => ({
      recordSig: "sr_todo_test",
      scenario: input.scenario,
      tickId: input.tickId ?? 1,
      snapshot: input.snapshot,
      blackboard: input.blackboard,
      executorRegistry: input.registry,
      executionMemory: [],
      previousTicks: [],
    }),
    dispatchTodoOutput:
      input.dispatch ??
      (async (_todo, result) => ({
        accepted: true,
        commandIds: result.reviewDecision.approvedCommands.map((entry) => entry.commandId),
      })),
  });
}

describe("TodoScheduler", () => {
  it("task_goal_executor mode only executes TaskGoal-derived TODOs", async () => {
    const registry = new FastExecutorRegistry();
    const taskGoalExecute = vi.fn((ctx: FastExecutorInput) => output(ctx, "cmd_taskgoal"));
    const legacyExecute = vi.fn((ctx: FastExecutorInput) => output(ctx, "cmd_legacy"));
    registry.register({
      executorId: "task-goal-executor",
      handlesGoalTypes: ["tg-goal"],
      handlesTodoTypes: ["tg-goal"],
      execute: taskGoalExecute,
      executeTodo: taskGoalExecute,
    });
    registry.register({
      executorId: "legacy-executor",
      handlesGoalTypes: ["legacy-goal"],
      handlesTodoTypes: ["legacy-goal"],
      execute: legacyExecute,
      executeTodo: legacyExecute,
    });
    const blackboard = new InMemoryBlackboard();
    const taskGoalTodo: TodoItem = {
      todoId: "taskgoal_tg-001",
      title: "TaskGoal todo",
      description: "TaskGoal todo",
      state: "pending",
      goalId: "tg-001",
      executorId: "task-goal-executor",
      executorParams: {},
      priority: 100,
      dependsOn: [],
      trigger: { type: "immediate" },
      createdAtTick: 1,
      updatedAtTick: 1,
      metadata: {
        source: "task-goal-runtime",
        taskGoalId: "tg-001",
      },
    };
    const legacyTodo: TodoItem = {
      todoId: "todo_legacy",
      title: "Legacy todo",
      description: "Legacy todo",
      state: "pending",
      goalId: "legacy-goal",
      executorId: "legacy-executor",
      executorParams: {},
      priority: 90,
      dependsOn: [],
      trigger: { type: "immediate" },
      createdAtTick: 1,
      updatedAtTick: 1,
    };
    blackboard.write("todo", taskGoalTodo.todoId, taskGoalTodo, { agentId: "test" });
    blackboard.write("todo", legacyTodo.todoId, legacyTodo, { agentId: "test" });
    blackboard.write("slowDecision", "latest", {
      tickId: 1,
      proposals: [
        {
          proposalId: "legacy_artifact",
          artifacts: [
            {
              type: "resource_assignment",
              actorId: "legacy-actor",
              targetId: "target-1",
            },
          ],
        },
      ],
    }, { agentId: "test" });
    const llmRunner = vi.fn(async () =>
      JSON.stringify({
        todos: [
          {
            todoId: "todo_from_llm",
            goalId: "legacy-goal",
            executorId: "legacy-executor",
          },
        ],
      }),
    );
    const runtimeSnapshot = snapshot({ targetDetected: true });
    runtimeSnapshot.platforms.push({
      agentId: "asset-1",
      id: "asset-1",
      label: "Asset 1",
      runtimeActions: [{ keyword: "wTWpSCUl", name: "Strike" }],
    });
    const scheduler = createScheduler({
      scenario: scenario([
        { id: "legacy-goal", title: "Legacy goal" },
        { id: "strike-detected-target", title: "Legacy strike" },
      ], {
        todoDerivation: {
          assignmentTodos: [
            {
              id: "legacy-derived",
              goalId: "legacy-derived",
              sourceArtifacts: ["resource_assignment"],
              action: "LegacyAction",
            },
          ],
        },
      }),
      registry,
      blackboard,
      snapshot: runtimeSnapshot,
      sourceMode: "task_goal_executor",
      llmAnalysisInterval: 1,
      llmRunner,
    });

    await scheduler.runOnce();

    expect(taskGoalExecute).toHaveBeenCalledTimes(1);
    expect(legacyExecute).not.toHaveBeenCalled();
    expect(llmRunner).not.toHaveBeenCalled();
    const todos = blackboard.readTodoRegion();
    expect(todos.map((todo) => todo.todoId).sort()).toEqual([
      "taskgoal_tg-001",
      "todo_legacy",
    ]);
    expect(todos.find((todo) => todo.todoId === "taskgoal_tg-001")).toMatchObject({
      state: "in_progress",
      lastCommandIds: ["cmd_taskgoal"],
    });
    expect(todos.find((todo) => todo.todoId === "todo_legacy")).toMatchObject({
      state: "pending",
    });
  });

  it("resolves TaskGoal-derived TODO dependencies by todoId or raw goalId and exposes pending diagnostics", async () => {
    const registry = new FastExecutorRegistry();
    const executeTodo = vi.fn((ctx: FastExecutorInput) => output(ctx, "cmd_release"));
    registry.register({
      executorId: "release-executor",
      handlesGoalTypes: ["release"],
      handlesTodoTypes: ["release"],
      execute: executeTodo,
      executeTodo,
    });
    const blackboard = new InMemoryBlackboard();
    const prerequisite: TodoItem = {
      todoId: "taskgoal_position-aircraft-01-for-fire-source-001",
      title: "Position aircraft",
      description: "Position aircraft",
      state: "pending",
      goalId: "position-aircraft-01-for-fire-source-001",
      executorId: "position-executor",
      executorParams: {},
      priority: 100,
      dependsOn: [],
      trigger: { type: "immediate" },
      createdAtTick: 1,
      updatedAtTick: 1,
      metadata: {
        source: "task-goal-runtime",
        taskGoalId: "position-aircraft-01-for-fire-source-001",
      },
    };
    const releaseTodo: TodoItem = {
      todoId: "taskgoal_release-payload-01-for-fire-source-001",
      title: "Release payload",
      description: "Release payload",
      state: "pending",
      goalId: "release-payload-01-for-fire-source-001",
      executorId: "release-executor",
      executorParams: {},
      priority: 90,
      dependsOn: ["position-aircraft-01-for-fire-source-001"],
      trigger: { type: "immediate" },
      createdAtTick: 1,
      updatedAtTick: 1,
      metadata: {
        source: "task-goal-runtime",
        taskGoalId: "release-payload-01-for-fire-source-001",
      },
    };
    blackboard.write("todo", prerequisite.todoId, prerequisite, { agentId: "test" });
    blackboard.write("todo", releaseTodo.todoId, releaseTodo, { agentId: "test" });
    const runtimeSnapshot = snapshot();
    const scheduler = createScheduler({
      scenario: scenario([]),
      registry,
      blackboard,
      snapshot: runtimeSnapshot,
      sourceMode: "task_goal_executor",
    });

    await scheduler.runOnce();

    expect(executeTodo).not.toHaveBeenCalled();
    expect(blackboard.read<TodoItem>("todo", releaseTodo.todoId)?.value).toMatchObject({
      state: "pending",
      pendingReason: "waiting_dependency",
      waitingDependencyIds: ["taskgoal_position-aircraft-01-for-fire-source-001"],
      metadata: {
        dependencyResolution: {
          complete: false,
          waitingDependencyIds: ["taskgoal_position-aircraft-01-for-fire-source-001"],
          missingDependencyIds: [],
        },
      },
    });

    blackboard.write("todo", prerequisite.todoId, {
      ...prerequisite,
      state: "completed",
      updatedAtTick: 2,
      completedAtTick: 2,
    }, { agentId: "test" });
    await scheduler.runOnce();

    expect(executeTodo).toHaveBeenCalledTimes(1);
    expect(blackboard.read<TodoItem>("todo", releaseTodo.todoId)?.value).toMatchObject({
      state: "in_progress",
      pendingReason: undefined,
      waitingDependencyIds: undefined,
      lastCommandIds: ["cmd_release"],
    });
  });

  it("generates executable TODOs from plan goals and drives state to completed", async () => {
    const registry = new FastExecutorRegistry();
    const executeTodo = vi.fn((ctx: FastExecutorInput) => output(ctx));
    const executor: FastExecutor = {
      executorId: "todo-test-executor",
      handlesGoalTypes: ["sample-goal"],
      handlesTodoTypes: ["sample-goal"],
      execute: (ctx) => output(ctx),
      executeTodo,
    };
    registry.register(executor);
    const blackboard = new InMemoryBlackboard();
    const writes: TodoItem[] = [];
    const originalWriteFact = blackboard.writeFact.bind(blackboard);
    blackboard.writeFact = ((region, key, value, provenance, options) => {
      if (region === "todo") writes.push(value as TodoItem);
      return originalWriteFact(region, key, value, provenance, options);
    }) as InMemoryBlackboard["writeFact"];
    const runtimeSnapshot = snapshot();

    const scheduler = createScheduler({
      scenario: scenario([{ id: "sample-goal", title: "Sample goal" }]),
      registry,
      blackboard,
      snapshot: runtimeSnapshot,
    });

    await scheduler.runOnce();

    expect(executeTodo).toHaveBeenCalledTimes(1);
    const latest = blackboard.readTodoRegion();
    expect(latest).toHaveLength(1);
    expect(latest[0]).toMatchObject({
      goalId: "sample-goal",
      executorId: "todo-test-executor",
      state: "in_progress",
      lastCommandIds: ["cmd_todo_1"],
    });
    expect(writes.map((item) => item.state)).toEqual([
      "pending",
      "assigned",
      "in_progress",
      "in_progress",
    ]);

    acknowledgeTodoCommands(runtimeSnapshot, latest[0]);
    await scheduler.runOnce();

    expect(executeTodo).toHaveBeenCalledTimes(1);
    expect(blackboard.readTodoRegion()[0]).toMatchObject({
      goalId: "sample-goal",
      executorId: "todo-test-executor",
      state: "completed",
    });
  });

  it("blocks plan goals that cannot be matched to a registered executor", async () => {
    const blackboard = new InMemoryBlackboard();
    const scheduler = createScheduler({
      scenario: scenario([{ id: "unknown-goal", title: "Unknown" }]),
      registry: new FastExecutorRegistry(),
      blackboard,
      snapshot: snapshot(),
    });

    await scheduler.runOnce();

    expect(blackboard.readTodoRegion()[0]).toMatchObject({
      goalId: "unknown-goal",
      state: "blocked",
      blockedReason: "无可用执行器",
    });
  });

  it("expands multiple explicit plan goals from the runtime action catalog", async () => {
    const runtimeSnapshot = snapshot();
    runtimeSnapshot.platforms = [
      {
        agentId: "airtanker-01",
        id: "airtanker-01",
        label: "Airtanker 01",
        role: "firefighting_aircraft",
        runtimeActions: [
          {
            keyword: "setAircraftSpeedHeadingHeight",
            actionKey: "aircraft-01:setAircraftSpeedHeadingHeight",
            paramsSchema: {
              vardefs: [
                { varKeyword: "CommandSpeedMps", varType: "Number", varDefault: [60] },
                { varKeyword: "CommandHeadingDeg", varType: "Number", varDefault: [0] },
                { varKeyword: "CommandHeightM", varType: "Number", varDefault: [800] },
              ],
            },
          },
        ],
      },
      {
        agentId: "airtanker-02",
        id: "airtanker-02",
        label: "Airtanker 02",
        role: "firefighting_aircraft",
        runtimeActions: [
          {
            keyword: "setAircraftSpeedHeadingHeight",
            actionKey: "aircraft-02:setAircraftSpeedHeadingHeight",
            paramsSchema: {
              vardefs: [
                { varKeyword: "CommandSpeedMps", varType: "Number", varDefault: [60] },
                { varKeyword: "CommandHeadingDeg", varType: "Number", varDefault: [0] },
                { varKeyword: "CommandHeightM", varType: "Number", varDefault: [800] },
              ],
            },
          },
        ],
      },
      {
        agentId: "fire-bomb-01",
        id: "fire-bomb-01",
        label: "Fire Bomb 01",
        role: "fire_suppression_bomb",
        runtimeActions: [
          {
            keyword: "releaseFireSuppressionBomb",
            actionKey: "bomb-01:releaseFireSuppressionBomb",
            paramsSchema: {
              vardefs: [
                { varKeyword: "TargetFireSourceId", varType: "String", varDefault: ["fire-source-001"] },
                { varKeyword: "TargetLoc_lon", varType: "Number", varDefault: [119.95] },
                { varKeyword: "TargetLoc_lat", varType: "Number", varDefault: [30.53] },
                { varKeyword: "TargetLoc_hgt", varType: "Number", varDefault: [0] },
              ],
            },
          },
        ],
      },
      {
        agentId: "fire-bomb-02",
        id: "fire-bomb-02",
        label: "Fire Bomb 02",
        role: "fire_suppression_bomb",
        runtimeActions: [
          {
            keyword: "releaseFireSuppressionBomb",
            actionKey: "bomb-02:releaseFireSuppressionBomb",
            paramsSchema: {
              vardefs: [
                { varKeyword: "TargetFireSourceId", varType: "String", varDefault: ["fire-source-001"] },
                { varKeyword: "TargetLoc_lon", varType: "Number", varDefault: [119.95] },
                { varKeyword: "TargetLoc_lat", varType: "Number", varDefault: [30.53] },
                { varKeyword: "TargetLoc_hgt", varType: "Number", varDefault: [0] },
              ],
            },
          },
        ],
      },
    ];
    const registry = new FastExecutorRegistry();
    for (const executor of createRuntimeActionExecutors(runtimeSnapshot)) {
      registry.register(executor);
    }
    const blackboard = new InMemoryBlackboard();
    const scheduler = createScheduler({
      scenario: forestScenario([
        {
          id: "maintain-drop-profile",
          type: "maintain-flight-profile",
          action: "setAircraftSpeedHeadingHeight",
          actors: { role: "firefighting_aircraft", maxCount: 2 },
          desired: {
            CommandSpeedMps: 65,
            CommandHeadingDeg: 45,
            CommandHeightM: 900,
          },
          trigger: { type: "on_event", eventTypes: ["fire_source_detected"] },
        },
        {
          id: "extinguish-fire-source-001",
          type: "fire-suppression",
          targetId: "fire-source-001",
          requiredEffects: { fire_suppression_hit: 2 },
        },
      ]),
      registry,
      blackboard,
      snapshot: runtimeSnapshot,
    });

    await scheduler.runOnce();

    const todos = blackboard.readTodoRegion();
    const flightTodos = todos.filter((todo) =>
      todo.metadata?.expander === "flight-profile",
    );
    const suppressionTodos = todos.filter((todo) =>
      todo.metadata?.expander === "fire-suppression-effect",
    );
    expect(todos).toHaveLength(4);
    expect(flightTodos).toHaveLength(2);
    expect(suppressionTodos).toHaveLength(2);
    expect(flightTodos.map((todo) => todo.executorParams)).toEqual([
      expect.objectContaining({
        CommandSpeedMps: 65,
        CommandHeadingDeg: 45,
        CommandHeightM: 900,
      }),
      expect.objectContaining({
        CommandSpeedMps: 65,
        CommandHeadingDeg: 45,
        CommandHeightM: 900,
      }),
    ]);
    expect(suppressionTodos.map((todo) => todo.executorParams.TargetFireSourceId)).toEqual([
      "fire-source-001",
      "fire-source-001",
    ]);
    expect(suppressionTodos.map((todo) => todo.trigger)).toEqual([
      { type: "on_event", eventTypes: ["fire_source_detected", "fire-source-detected"] },
      { type: "on_event", eventTypes: ["fire_source_detected", "fire-source-detected"] },
    ]);
  });

  it("keeps flight profile TODOs pending until a fire source is observed", async () => {
    const runtimeSnapshot = snapshot();
    runtimeSnapshot.recentEvents = [];
    runtimeSnapshot.targets = [];
    runtimeSnapshot.platforms = [
      {
        agentId: "airtanker-01",
        id: "airtanker-01",
        label: "Airtanker 01",
        role: "firefighting_aircraft",
        runtimeActions: [
          {
            keyword: "setAircraftSpeedHeadingHeight",
            actionKey: "aircraft-01:setAircraftSpeedHeadingHeight",
            paramsSchema: {
              vardefs: [
                { varKeyword: "CommandSpeedMps", varType: "Number", varDefault: [60] },
                { varKeyword: "CommandHeadingDeg", varType: "Number", varDefault: [0] },
                { varKeyword: "CommandHeightM", varType: "Number", varDefault: [800] },
              ],
            },
          },
        ],
      },
    ];
    const registry = new FastExecutorRegistry();
    for (const executor of createRuntimeActionExecutors(runtimeSnapshot)) {
      registry.register(executor);
    }
    const blackboard = new InMemoryBlackboard();
    const dispatch = vi.fn(async (_todo: TodoItem, result: FastExecutorOutput) => ({
      accepted: true,
      commandIds: result.reviewDecision.approvedCommands.map((entry) => entry.commandId),
    }));
    const scheduler = createScheduler({
      scenario: forestScenario([
        {
          id: "maintain-firefighting-aircraft-drop-profile",
          type: "maintain-flight-profile",
          action: "setAircraftSpeedHeadingHeight",
          actors: { role: "firefighting_aircraft", maxCount: 1 },
          desired: {
            CommandSpeedMps: 65,
            CommandHeadingDeg: 45,
            CommandHeightM: 900,
          },
        },
      ]),
      registry,
      blackboard,
      snapshot: runtimeSnapshot,
      dispatch,
    });

    await scheduler.runOnce();

    const todo = blackboard.readTodoRegion()[0];
    expect(todo).toMatchObject({
      goalId: "maintain-firefighting-aircraft-drop-profile",
      state: "pending",
      trigger: {
        type: "on_event",
        eventTypes: ["fire_source_detected", "fire-source-detected"],
      },
    });
    expect(dispatch).not.toHaveBeenCalled();
  });

  it("does not execute unbound flight profile TODOs from a fire-source echo update", async () => {
    const runtimeSnapshot = snapshot();
    runtimeSnapshot.targets = [
      {
        targetId: "233169447719174208",
        canonicalTargetId: "fire-source-002",
        semanticId: "fire-source-002",
        type: "fire_source",
        targetType: "fire_source",
        targetName: "德清森林火源 002",
        location: { lon: 119.875, lat: 30.6928, hgt: 200 },
      },
    ];
    runtimeSnapshot.recentEvents = [
      {
        eventId: "evt-fire-002-update",
        type: "target_updated",
        targetId: "233169447719174208",
        canonicalTargetId: "fire-source-002",
        semanticId: "fire-source-002",
      },
    ];
    runtimeSnapshot.platforms = [
      {
        agentId: "airtanker-01",
        id: "airtanker-01",
        label: "Airtanker 01",
        role: "firefighting_aircraft",
        runtimeActions: [
          {
            keyword: "setAircraftSpeedHeadingHeight",
            actionKey: "aircraft-01:setAircraftSpeedHeadingHeight",
            paramsSchema: {
              vardefs: [
                { varKeyword: "CommandSpeedMps", varType: "Number", varDefault: [60] },
                { varKeyword: "CommandHeadingDeg", varType: "Number", varDefault: [0] },
                { varKeyword: "CommandHeightM", varType: "Number", varDefault: [800] },
              ],
            },
          },
        ],
      },
    ];
    const registry = new FastExecutorRegistry();
    for (const executor of createRuntimeActionExecutors(runtimeSnapshot)) {
      registry.register(executor);
    }
    const blackboard = new InMemoryBlackboard();
    const dispatch = vi.fn(async (_todo: TodoItem, result: FastExecutorOutput) => ({
      accepted: true,
      commandIds: result.reviewDecision.approvedCommands.map((entry) => entry.commandId),
    }));
    const scheduler = createScheduler({
      scenario: forestScenario([
        {
          id: "maintain-firefighting-aircraft-drop-profile",
          type: "maintain-flight-profile",
          action: "setAircraftSpeedHeadingHeight",
          actors: { role: "firefighting_aircraft", maxCount: 1 },
          desired: {
            CommandSpeedMps: 65,
            CommandHeadingDeg: 45,
            CommandHeightM: 900,
          },
        },
      ]),
      registry,
      blackboard,
      snapshot: runtimeSnapshot,
      dispatch,
    });

    await scheduler.runOnce();

    expect(dispatch).not.toHaveBeenCalled();
    expect(blackboard.readTodoRegion()[0]).toMatchObject({
      goalId: "maintain-firefighting-aircraft-drop-profile",
      state: "pending",
      executorParams: {
        CommandSpeedMps: 65,
        CommandHeadingDeg: 45,
        CommandHeightM: 900,
      },
    });
  });

  it("derives target-bound flight profile TODOs from assignment artifacts", async () => {
    const runtimeSnapshot = snapshot();
    runtimeSnapshot.targets = [
      {
        id: "fire-runtime-001",
        targetId: "fire-runtime-001",
        canonicalTargetId: "fire-source-001",
        semanticId: "fire-source-001",
        type: "fire_source",
        targetType: "fire_source",
        location: { lon: 119.992, lat: 30.789, hgt: 200 },
      },
      {
        id: "fire-runtime-002",
        targetId: "fire-runtime-002",
        canonicalTargetId: "fire-source-002",
        semanticId: "fire-source-002",
        type: "fire_source",
        targetType: "fire_source",
        location: { lon: 119.875, lat: 30.6928, hgt: 200 },
      },
    ];
    runtimeSnapshot.platforms = [
      {
        agentId: "airtanker-01",
        id: "airtanker-01",
        label: "Airtanker 01",
        role: "firefighting_aircraft",
        position: { lon: 119.93, lat: 30.74, hgt: 200 },
        runtimeActions: [
          {
            keyword: "setAircraftSpeedHeadingHeight",
            actionKey: "aircraft-01:setAircraftSpeedHeadingHeight",
            paramsSchema: {
              vardefs: [
                { varKeyword: "CommandSpeedMps", varType: "Number", varDefault: [60] },
                { varKeyword: "CommandHeadingDeg", varType: "Number", varDefault: [0] },
                { varKeyword: "CommandHeightM", varType: "Number", varDefault: [800] },
              ],
            },
          },
        ],
      },
      {
        agentId: "airtanker-02",
        id: "airtanker-02",
        label: "Airtanker 02",
        role: "firefighting_aircraft",
        position: { lon: 119.94, lat: 30.74, hgt: 200 },
        runtimeActions: [
          {
            keyword: "setAircraftSpeedHeadingHeight",
            actionKey: "aircraft-02:setAircraftSpeedHeadingHeight",
            paramsSchema: {
              vardefs: [
                { varKeyword: "CommandSpeedMps", varType: "Number", varDefault: [60] },
                { varKeyword: "CommandHeadingDeg", varType: "Number", varDefault: [0] },
                { varKeyword: "CommandHeightM", varType: "Number", varDefault: [800] },
              ],
            },
          },
        ],
      },
      {
        agentId: "airtanker-03",
        id: "airtanker-03",
        label: "Airtanker 03",
        role: "firefighting_aircraft",
        position: { lon: 119.95, lat: 30.74, hgt: 200 },
        runtimeActions: [
          {
            keyword: "setAircraftSpeedHeadingHeight",
            actionKey: "aircraft-03:setAircraftSpeedHeadingHeight",
            paramsSchema: {
              vardefs: [
                { varKeyword: "CommandSpeedMps", varType: "Number", varDefault: [60] },
                { varKeyword: "CommandHeadingDeg", varType: "Number", varDefault: [0] },
                { varKeyword: "CommandHeightM", varType: "Number", varDefault: [800] },
              ],
            },
          },
        ],
      },
    ];
    const registry = new FastExecutorRegistry();
    for (const executor of createRuntimeActionExecutors(runtimeSnapshot)) {
      registry.register(executor);
    }
    const blackboard = new InMemoryBlackboard();
    blackboard.write("slowDecision", "latest", {
      tickId: 2,
      proposals: [
        {
          proposalId: "proposal_resource_assignment",
          agentId: "air-resource-coordinator",
          artifacts: [
            {
              type: "resource_assignment",
              fireSourceId: "fire-source-001",
              aircraftId: "airtanker-01",
              dropLocation: { lon: 119.992, lat: 30.789, hgt: 200 },
              dropRadiusMeters: 100,
            },
            {
              type: "resource_assignment",
              fireSourceId: "fire-source-002",
              aircraftId: "airtanker-02",
              dropLocation: { lon: 119.875, lat: 30.6928, hgt: 200 },
              dropRadiusMeters: 100,
            },
          ],
        },
      ],
    }, { agentId: "test" });
    const dispatch = vi.fn(async (_todo: TodoItem, result: FastExecutorOutput) => ({
      accepted: true,
      commandIds: result.reviewDecision.approvedCommands.map((entry) => entry.commandId),
    }));
    const scheduler = createScheduler({
      scenario: forestScenario([
        {
          id: "maintain-firefighting-aircraft-drop-profile",
          type: "maintain-flight-profile",
          templateOnly: true,
          dispatchMode: "assignment-derived",
          title: "维持灭火飞机投放飞行剖面",
          action: "setAircraftSpeedHeadingHeight",
          desired: {
            CommandSpeedMps: 65,
            CommandHeadingDeg: "target_bearing",
            CommandHeightM: 900,
          },
        },
      ], {
        todoDerivation: {
          assignmentTodos: [
            {
              id: "position-aircraft-for-drop",
              goalId: "position-aircraft-for-drop",
              goalTemplateId: "maintain-firefighting-aircraft-drop-profile",
              sourceArtifacts: ["resource_assignment"],
              action: "setAircraftSpeedHeadingHeight",
              actorIdFields: ["aircraftId"],
              targetIdFields: ["fireSourceId"],
              locationFields: ["dropLocation"],
              deriveHeadingToTarget: true,
              trigger: { type: "immediate" },
            },
          ],
        },
      }),
      registry,
      blackboard,
      snapshot: runtimeSnapshot,
      dispatch,
    });

    await scheduler.runOnce();

    expect(dispatch).toHaveBeenCalledTimes(2);
    const todos = blackboard.readTodoRegion();
    expect(todos).toHaveLength(2);
    expect(todos.map((todo) => todo.executorParams.targetId).sort()).toEqual([
      "fire-source-001",
      "fire-source-002",
    ]);
    expect(todos.map((todo) => todo.executorId)).toEqual([
      expect.stringContaining("airtanker-01"),
      expect.stringContaining("airtanker-02"),
    ]);
    const commands = dispatch.mock.calls.map((call) =>
      (call[1] as FastExecutorOutput).reviewDecision.approvedCommands[0],
    );
    expect(commands.map((command) => command.payload.agent_id)).toEqual([
      "airtanker-01",
      "airtanker-02",
    ]);
    for (const command of commands) {
      const payload = command.payload as Record<string, unknown>;
      const params = payload.params as Record<string, unknown>;
      expect(payload.targetId).toMatch(/^fire-source-00[12]$/);
      expect(params.targetId).toBeUndefined();
      expect(params.fireSourceId).toBeUndefined();
      expect(params.CommandSpeedMps).toBe(65);
      expect(params.CommandHeightM).toBe(900);
      expect(typeof params.CommandHeadingDeg).toBe("number");
    }
  });

  it("keeps fire suppression TODOs pending when only the target location is known", async () => {
    const runtimeSnapshot = snapshot();
    runtimeSnapshot.targets = [];
    runtimeSnapshot.recentEvents = [];
    runtimeSnapshot.platforms.push({
      agentId: "fire-bomb-01",
      id: "fire-bomb-01",
      label: "Fire Bomb 01",
      role: "fire_suppression_bomb",
      runtimeActions: [
        {
          keyword: "releaseFireSuppressionBomb",
          actionKey: "bomb-01:releaseFireSuppressionBomb",
          paramsSchema: {
            vardefs: [
              { varKeyword: "TargetFireSourceId", varType: "String", varDefault: ["fire-source-001"] },
              { varKeyword: "TargetLoc_lon", varType: "Number", varDefault: [119.95] },
              { varKeyword: "TargetLoc_lat", varType: "Number", varDefault: [30.53] },
              { varKeyword: "TargetLoc_hgt", varType: "Number", varDefault: [0] },
              { varKeyword: "LaunchWpk", varType: "String", varDefault: ["bomb_route_01"] },
            ],
          },
        },
      ],
    });

    const registry = new FastExecutorRegistry();
    for (const executor of createRuntimeActionExecutors(runtimeSnapshot)) {
      registry.register(executor);
    }
    const blackboard = new InMemoryBlackboard();
    const dispatch = vi.fn(async (_todo: TodoItem, result: FastExecutorOutput) => ({
      accepted: true,
      commandIds: result.reviewDecision.approvedCommands.map((entry) => entry.commandId),
    }));
    const scheduler = createScheduler({
      scenario: forestScenario([
        {
          id: "extinguish-fire-source-001",
          type: "fire-suppression",
          targetId: "fire-source-001",
          requiredEffects: { fire_suppression_hit: 1 },
        },
      ]),
      registry,
      blackboard,
      snapshot: runtimeSnapshot,
      dispatch,
    });

    await scheduler.runOnce();

    const todo = blackboard.readTodoRegion()[0];
    expect(todo).toMatchObject({
      goalId: "extinguish-fire-source-001",
      state: "pending",
      executorParams: {
        TargetFireSourceId: "fire-source-001",
        LaunchWpk: "bomb_route_01",
      },
    });
    expect(dispatch).not.toHaveBeenCalled();
  });

  it("defers configured target-effect goals during initial TODO expansion", async () => {
    const runtimeSnapshot = snapshot();
    runtimeSnapshot.platforms.push({
      agentId: "fire-bomb-01",
      id: "fire-bomb-01",
      label: "Fire Bomb 01",
      role: "fire_suppression_bomb",
      runtimeActions: [
        {
          keyword: "releaseFireSuppressionBomb",
          actionKey: "bomb-01:releaseFireSuppressionBomb",
          paramsSchema: {
            vardefs: [
              { varKeyword: "TargetFireSourceId", varType: "String", varDefault: ["fire-source-001"] },
            ],
          },
        },
      ],
    });
    const registry = new FastExecutorRegistry();
    for (const executor of createRuntimeActionExecutors(runtimeSnapshot)) {
      registry.register(executor);
    }
    const blackboard = new InMemoryBlackboard();
    const targetEffect = ((forestFireDomainRuntime.domainRuntime as Record<string, unknown>).todo as Record<string, unknown>)
      .targetEffects as Array<Record<string, unknown>>;
    const scheduler = createScheduler({
      scenario: forestScenario([
        {
          id: "extinguish-fire-source-001",
          type: "fire-suppression",
          targetId: "fire-source-001",
          requiredEffects: { fire_suppression_hit: 1 },
        },
      ], {
        domainRuntime: {
          todo: {
            ...((forestFireDomainRuntime.domainRuntime as Record<string, unknown>).todo as Record<string, unknown>),
            targetEffects: [{ ...targetEffect[0], initialExpansion: false }],
          },
        },
      }),
      registry,
      blackboard,
      snapshot: runtimeSnapshot,
    });

    await scheduler.runOnce();

    expect(blackboard.readTodoRegion()).toEqual([]);
  });

  it("derives fire suppression release TODOs from assignment artifacts with payload binding", async () => {
    const runtimeSnapshot = snapshot();
    runtimeSnapshot.targets = [
      {
        id: "fire-source-001",
        targetId: "fire-source-001",
        type: "fire_source",
        targetType: "fire_source",
        location: { lon: 119.95, lat: 30.53, hgt: 0 },
      },
    ];
    runtimeSnapshot.recentEvents = [
      {
        eventId: "evt-fire-001",
        type: "target_detected",
        targetId: "fire-source-001",
        sourceAgentId: "uav-01",
      },
    ];
    runtimeSnapshot.platforms.push(
      {
        agentId: "uav-01",
        id: "uav-01",
        label: "UAV 01",
        role: "uav",
      },
      {
        agentId: "airtanker-01",
        id: "airtanker-01",
        label: "Airtanker 01",
        role: "firefighting_aircraft",
        position: { lon: 119.7, lat: 30.4, hgt: 900 },
      },
      {
        agentId: "fire-bomb-01",
        id: "fire-bomb-01",
        label: "Fire Bomb 01",
        role: "fire_suppression_bomb",
        parentAgentId: "airtanker-01",
        runtimeActions: [
          {
            keyword: "releaseFireSuppressionBomb",
            actionKey: "bomb-01:releaseFireSuppressionBomb",
            paramsSchema: {
              vardefs: [
                { varKeyword: "TargetFireSourceId", varType: "String", varDefault: [""] },
                { varKeyword: "TargetLoc_lon", varType: "Number", varDefault: [0] },
                { varKeyword: "TargetLoc_lat", varType: "Number", varDefault: [0] },
                { varKeyword: "TargetLoc_hgt", varType: "Number", varDefault: [0] },
                { varKeyword: "LaunchWpk", varType: "String", varDefault: [""] },
              ],
            },
          },
        ],
      },
    );
    const registry = new FastExecutorRegistry();
    for (const executor of createRuntimeActionExecutors(runtimeSnapshot)) {
      registry.register(executor);
    }
    const blackboard = new InMemoryBlackboard();
    blackboard.write("slowDecision", "latest", {
      tickId: 2,
      proposals: [
        {
          proposalId: "proposal_resource_assignment",
          agentId: "air-resource-coordinator",
          artifacts: [
            {
              type: "resource_assignment",
              fireSourceId: "fire-source-001",
              aircraftId: "airtanker-01",
              payloadId: "fire-bomb-01",
              dropLocation: { lon: 119.95, lat: 30.53, hgt: 0 },
              dropRadiusMeters: 100,
            },
          ],
        },
      ],
    }, { agentId: "test" });
    const dispatch = vi.fn(async (_todo: TodoItem, result: FastExecutorOutput) => ({
      accepted: true,
      commandIds: result.reviewDecision.approvedCommands.map((entry) => entry.commandId),
    }));
    const targetEffect = ((forestFireDomainRuntime.domainRuntime as Record<string, unknown>).todo as Record<string, unknown>)
      .targetEffects as Array<Record<string, unknown>>;
    const scheduler = createScheduler({
      scenario: forestScenario([
        {
          id: "extinguish-fire-source-001",
          type: "fire-suppression",
          targetId: "fire-source-001",
          requiredEffects: { fire_suppression_hit: 1 },
        },
      ], {
        domainRuntime: {
          todo: {
            ...((forestFireDomainRuntime.domainRuntime as Record<string, unknown>).todo as Record<string, unknown>),
            targetEffects: [{ ...targetEffect[0], initialExpansion: false }],
          },
        },
        todoDerivation: {
          assignmentTodos: [
            {
              id: "release-fire-suppression-bomb",
              goalId: "release-fire-suppression-bomb",
              sourceArtifacts: ["resource_assignment"],
              action: "releaseFireSuppressionBomb",
              actorIdFields: ["payloadId"],
              targetIdFields: ["fireSourceId"],
              locationFields: ["dropLocation"],
              targetParamKeys: ["targetId", "TargetFireSourceId"],
              locationParamKey: "Location",
              locationComponentParams: {
                lon: "TargetLoc_lon",
                lat: "TargetLoc_lat",
                hgt: "TargetLoc_hgt",
              },
              launchParamKey: "LaunchWpk",
              launchParamPrefix: "bomb_route_",
              paramFields: ["dropRadiusMeters"],
              trigger: {
                type: "on_event",
                eventTypes: ["fire_source_detected", "fire-source-detected"],
              },
            },
          ],
        },
      }),
      registry,
      blackboard,
      snapshot: runtimeSnapshot,
      dispatch,
    });

    await scheduler.runOnce();

    const todo = blackboard.readTodoRegion()[0];
    expect(todo).toMatchObject({
      goalId: "release-fire-suppression-bomb",
      state: "pending",
      executorId: expect.stringContaining("fire-bomb-01"),
      executorParams: {
        targetId: "fire-source-001",
        TargetFireSourceId: "fire-source-001",
        TargetLoc_lon: 119.95,
        TargetLoc_lat: 30.53,
        TargetLoc_hgt: 0,
        LaunchWpk: "bomb_route_fire-source-001",
        dropRadiusMeters: 100,
      },
    });
    expect(dispatch).not.toHaveBeenCalled();
  });

  it("executes fire suppression TODOs when a carrier detects the aliased runtime fire source", async () => {
    const runtimeSnapshot = snapshot();
    runtimeSnapshot.targets = [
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
    ];
    runtimeSnapshot.recentEvents = [
      {
        eventId: "evt-fire-002-detected",
        type: "target_detected",
        targetId: "233169447719174208",
        entityId: "233169447719174208",
        canonicalTargetId: "fire-source-002",
        targetAliases: ["233169447719174208", "fire-source-002"],
        sourceAgentId: "airtanker-03",
        sensorId: "airtanker-03",
      },
    ];
    runtimeSnapshot.platforms.push(
      {
        agentId: "airtanker-03",
        id: "airtanker-03",
        label: "运-5灭火飞机 03",
        role: "firefighting_aircraft",
        position: { lon: 119.80, lat: 30.65, hgt: 900 },
      },
      {
        agentId: "fire-bomb-03",
        id: "fire-bomb-03",
        label: "Fire Bomb 03",
        role: "fire_suppression_bomb",
        parentAgentId: "airtanker-03",
        asmParentPath: "airtanker-03/fire-bomb-03",
        runtimeActions: [
          {
            keyword: "releaseFireSuppressionBomb",
            actionKey: "bomb-03:releaseFireSuppressionBomb",
            paramsSchema: {
              vardefs: [
                { varKeyword: "TargetFireSourceId", varType: "String", varDefault: ["fire-source-002"] },
                { varKeyword: "TargetLoc_lon", varType: "Number", varDefault: [119.875] },
                { varKeyword: "TargetLoc_lat", varType: "Number", varDefault: [30.6928] },
                { varKeyword: "TargetLoc_hgt", varType: "Number", varDefault: [200] },
                { varKeyword: "LaunchWpk", varType: "String", varDefault: ["bomb_route_03"] },
              ],
            },
          },
        ],
      },
    );

    const registry = new FastExecutorRegistry();
    for (const executor of createRuntimeActionExecutors(runtimeSnapshot)) {
      registry.register(executor);
    }
    const blackboard = new InMemoryBlackboard();
    const dispatch = vi.fn(async (_todo: TodoItem, result: FastExecutorOutput) => ({
      accepted: true,
      commandIds: result.reviewDecision.approvedCommands.map((entry) => entry.commandId),
    }));
    const scheduler = createScheduler({
      scenario: forestScenario([
        {
          id: "extinguish-fire-source-002",
          type: "fire-suppression",
          targetId: "fire-source-002",
          requiredEffects: { fire_suppression_hit: 1 },
        },
      ]),
      registry,
      blackboard,
      snapshot: runtimeSnapshot,
      dispatch,
    });

    await scheduler.runOnce();

    expect(dispatch).toHaveBeenCalledTimes(1);
    const todo = blackboard.readTodoRegion()[0];
    expect(todo).toMatchObject({
      goalId: "extinguish-fire-source-002",
      state: "in_progress",
      executorId: expect.stringContaining("fire-bomb-03"),
      executorParams: {
        TargetFireSourceId: "fire-source-002",
        TargetLoc_lon: 119.875,
        TargetLoc_lat: 30.6928,
        TargetLoc_hgt: 200,
      },
    });
    const outputArg = dispatch.mock.calls[0]?.[1] as FastExecutorOutput;
    expect(outputArg.reviewDecision.approvedCommands[0].payload).toMatchObject({
      agent_id: "fire-bomb-03",
      action: "releaseFireSuppressionBomb",
      params: {
        TargetFireSourceId: "fire-source-002",
      },
    });
  });

  it("executes fire suppression TODOs when the carrier aircraft is within release radius", async () => {
    const runtimeSnapshot = snapshot();
    runtimeSnapshot.targets = [];
    runtimeSnapshot.recentEvents = [];
    runtimeSnapshot.platforms.push(
      {
        agentId: "airtanker-01",
        id: "airtanker-01",
        label: "Airtanker 01",
        role: "firefighting_aircraft",
        position: { lon: 119.9501, lat: 30.5301, hgt: 900 },
      },
      {
        agentId: "fire-bomb-01",
        id: "fire-bomb-01",
        label: "Fire Bomb 01",
        role: "fire_suppression_bomb",
        parentAgentId: "airtanker-01",
        asmParentPath: "airtanker-01/fire-bomb-01",
        runtimeActions: [
          {
            keyword: "releaseFireSuppressionBomb",
            actionKey: "bomb-01:releaseFireSuppressionBomb",
            paramsSchema: {
              vardefs: [
                { varKeyword: "TargetFireSourceId", varType: "String", varDefault: ["fire-source-001"] },
                { varKeyword: "TargetLoc_lon", varType: "Number", varDefault: [119.95] },
                { varKeyword: "TargetLoc_lat", varType: "Number", varDefault: [30.53] },
                { varKeyword: "TargetLoc_hgt", varType: "Number", varDefault: [0] },
                { varKeyword: "LaunchWpk", varType: "String", varDefault: ["bomb_route_01"] },
              ],
            },
          },
        ],
      },
    );

    const registry = new FastExecutorRegistry();
    for (const executor of createRuntimeActionExecutors(runtimeSnapshot)) {
      registry.register(executor);
    }
    const blackboard = new InMemoryBlackboard();
    const dispatch = vi.fn(async (_todo: TodoItem, result: FastExecutorOutput) => ({
      accepted: true,
      commandIds: result.reviewDecision.approvedCommands.map((entry) => entry.commandId),
    }));
    const scheduler = createScheduler({
      scenario: forestScenario([
        {
          id: "extinguish-fire-source-001",
          type: "fire-suppression",
          targetId: "fire-source-001",
          requiredEffects: { fire_suppression_hit: 1 },
          dropRadiusMeters: 100,
        },
      ]),
      registry,
      blackboard,
      snapshot: runtimeSnapshot,
      dispatch,
    });

    await scheduler.runOnce();

    const todo = blackboard.readTodoRegion()[0];
    expect(todo).toMatchObject({
      goalId: "extinguish-fire-source-001",
      state: "in_progress",
      executorParams: {
        TargetFireSourceId: "fire-source-001",
        LaunchWpk: "bomb_route_01",
        dropRadiusMeters: 100,
      },
    });
    expect(dispatch).toHaveBeenCalledTimes(1);
    const outputArg = dispatch.mock.calls[0]?.[1] as FastExecutorOutput;
    expect(outputArg.reviewDecision.approvedCommands[0]).toMatchObject({
      payload: {
        agent_id: "fire-bomb-01",
        action: "releaseFireSuppressionBomb",
        params: {
          TargetFireSourceId: "fire-source-001",
          TargetLoc_lon: 119.95,
          TargetLoc_lat: 30.53,
          TargetLoc_hgt: 0,
        },
      },
    });

    acknowledgeTodoCommands(runtimeSnapshot, todo);
    await scheduler.runOnce();

    expect(dispatch).toHaveBeenCalledTimes(1);
    expect(blackboard.readTodoRegion()[0]).toMatchObject({
      goalId: "extinguish-fire-source-001",
      state: "in_progress",
    });

    const bomb = runtimeSnapshot.platforms.find((platform) => platform.agentId === "fire-bomb-01") as Record<string, unknown>;
    delete bomb.parentAgentId;
    delete bomb.asmParentPath;
    await scheduler.runOnce();

    expect(blackboard.readTodoRegion()[0]).toMatchObject({
      goalId: "extinguish-fire-source-001",
      state: "completed",
    });
  });

  it("skips generic strike planning for fire suppression scenarios", async () => {
    const blackboard = new InMemoryBlackboard();
    const scheduler = createScheduler({
      scenario: forestScenario([
        {
          id: "extinguish-fire-source-001",
          type: "fire-suppression",
          targetId: "fire-source-001",
          requiredEffects: { fire_suppression_hit: 1 },
        },
      ]),
      registry: new FastExecutorRegistry(),
      blackboard,
      snapshot: snapshot({ targetDetected: true }),
    });

    await scheduler.runOnce();

    expect(blackboard.read<Record<string, unknown>>("decisionTrace", "latest")).toBeUndefined();
  });

  it("does not expand fire-suppression goals without a forest-fire domain profile", async () => {
    const runtimeSnapshot = snapshot();
    runtimeSnapshot.platforms.push({
      agentId: "fire-bomb-01",
      id: "fire-bomb-01",
      label: "Fire Bomb 01",
      role: "fire_suppression_bomb",
      runtimeActions: [
        {
          keyword: "releaseFireSuppressionBomb",
          actionKey: "bomb-01:releaseFireSuppressionBomb",
          paramsSchema: {
            vardefs: [
              { varKeyword: "TargetFireSourceId", varType: "String", varDefault: ["fire-source-001"] },
            ],
          },
        },
      ],
    });
    const registry = new FastExecutorRegistry();
    for (const executor of createRuntimeActionExecutors(runtimeSnapshot)) {
      registry.register(executor);
    }
    const blackboard = new InMemoryBlackboard();
    const scheduler = createScheduler({
      scenario: scenario([
        {
          id: "extinguish-fire-source-001",
          type: "fire-suppression",
          targetId: "fire-source-001",
          requiredEffects: { fire_suppression_hit: 1 },
        },
      ]),
      registry,
      blackboard,
      snapshot: runtimeSnapshot,
    });

    await scheduler.runOnce();

    const todo = blackboard.readTodoRegion()[0];
    expect(todo).toMatchObject({
      goalId: "extinguish-fire-source-001",
      state: "blocked",
      blockedReason: "无可用执行器",
    });
    expect(todo.metadata?.expander).not.toBe("fire-suppression-effect");
  });

  it("keeps TODOs pending when an executor is waiting for world state", async () => {
    const registry = new FastExecutorRegistry();
    const executeTodo = vi.fn((ctx: FastExecutorInput): FastExecutorOutput => ({
      proposals: [],
      reviewDecision: {
        tickId: ctx.tickId,
        approvedActions: [],
        approvedCommands: [],
        rejectedActions: [],
        notes: ["waiting for platform matching label:SWE"],
      },
    }));
    registry.register({
      executorId: "flight-profile-executor",
      handlesGoalTypes: ["maintain-flight-profile"],
      handlesTodoTypes: ["maintain-flight-profile"],
      execute: executeTodo,
      executeTodo,
    });
    const blackboard = new InMemoryBlackboard();
    const scheduler = createScheduler({
      scenario: scenario([{ id: "maintain-flight-profile", title: "Maintain SWE flight profile" }]),
      registry,
      blackboard,
      snapshot: { ...snapshot(), platforms: [] },
    });

    await scheduler.runOnce();

    expect(executeTodo).toHaveBeenCalledTimes(1);
    expect(blackboard.readTodoRegion()[0]).toMatchObject({
      goalId: "maintain-flight-profile",
      state: "pending",
      blockedReason: "waiting for platform matching label:SWE",
      lastCommandIds: [],
    });
  });

  it("keeps TODOs pending when an executor reports a temporarily missing target", async () => {
    const registry = new FastExecutorRegistry();
    const reason = "目标 fire-source-002 未在当前态势中出现，无法投放";
    const executeTodo = vi.fn((ctx: FastExecutorInput): FastExecutorOutput => ({
      proposals: [],
      reviewDecision: {
        tickId: ctx.tickId,
        approvedActions: [],
        approvedCommands: [],
        rejectedActions: [],
        notes: [reason],
      },
    }));
    registry.register({
      executorId: "fire-suppression-executor",
      handlesGoalTypes: ["sample-goal"],
      handlesTodoTypes: ["sample-goal"],
      execute: executeTodo,
      executeTodo,
    });
    const blackboard = new InMemoryBlackboard();
    const scheduler = createScheduler({
      scenario: scenario([{ id: "sample-goal", title: "Extinguish fire" }]),
      registry,
      blackboard,
      snapshot: snapshot(),
    });

    await scheduler.runOnce();

    expect(executeTodo).toHaveBeenCalledTimes(1);
    expect(blackboard.readTodoRegion()[0]).toMatchObject({
      goalId: "sample-goal",
      state: "pending",
      blockedReason: reason,
      lastCommandIds: [],
    });
  });

  it("blocks TODOs when an executor produces no dispatchable commands", async () => {
    const registry = new FastExecutorRegistry();
    registry.register({
      executorId: "empty-executor",
      handlesGoalTypes: ["sample-goal"],
      handlesTodoTypes: ["sample-goal"],
      execute: (ctx) => ({
        proposals: [],
        reviewDecision: {
          tickId: ctx.tickId,
          approvedActions: [],
          approvedCommands: [],
          rejectedActions: [],
          notes: ["no dispatchable commands generated"],
        },
      }),
    });
    const blackboard = new InMemoryBlackboard();
    const scheduler = createScheduler({
      scenario: scenario([{ id: "sample-goal", title: "Sample goal" }]),
      registry,
      blackboard,
      snapshot: snapshot(),
    });

    await scheduler.runOnce();

    expect(blackboard.readTodoRegion()[0]).toMatchObject({
      goalId: "sample-goal",
      executorId: "empty-executor",
      state: "blocked",
      blockedReason: expect.stringContaining("no dispatchable commands generated"),
    });
  });

  it("accepts initial TODOs produced by the injected LLM runner", async () => {
    const registry = new FastExecutorRegistry();
    const executeTodo = vi.fn((ctx: FastExecutorInput) => output(ctx, "cmd_llm_todo"));
    registry.register({
      executorId: "todo-test-executor",
      handlesGoalTypes: ["sample-goal"],
      handlesTodoTypes: ["sample-goal"],
      execute: (ctx) => output(ctx),
      executeTodo,
    });
    const blackboard = new InMemoryBlackboard();
    const runtimeSnapshot = snapshot();
    const llmRunner = vi.fn(async () =>
      JSON.stringify({
        todos: [
          {
            todoId: "todo_from_llm",
            title: "LLM generated todo",
            description: "Generated from plan and tool context",
            goalId: "sample-goal",
            executorId: "todo-test-executor",
            executorParams: { source: "llm" },
            priority: 10,
            dependsOn: [],
            trigger: { type: "immediate" },
          },
        ],
      }),
    );
    const scheduler = new TodoScheduler({
      intervalMs: 10000,
      maxPerCycle: 3,
      llmAnalysisInterval: 5,
      logger: pino({ enabled: false }),
      llmRunner,
      cycleInput: () => ({
        recordSig: "sr_todo_test",
        scenario: scenario([{ id: "sample-goal", title: "Sample goal" }]),
        tickId: 1,
        snapshot: runtimeSnapshot,
        blackboard,
        executorRegistry: registry,
        executionMemory: [],
        previousTicks: [],
      }),
      dispatchTodoOutput: async (_todo, result) => ({
        accepted: true,
        commandIds: result.reviewDecision.approvedCommands.map((entry) => entry.commandId),
      }),
    });

    await scheduler.runOnce();

    expect(llmRunner).toHaveBeenCalledWith(
      expect.objectContaining({
        system: expect.stringContaining("任务规划Agent"),
        user: expect.stringContaining("toolMd"),
      }),
      expect.objectContaining({ phase: "init" }),
    );
    expect(executeTodo).toHaveBeenCalledTimes(1);
    expect(blackboard.readTodoRegion()[0]).toMatchObject({
      todoId: "todo_from_llm",
      executorId: "todo-test-executor",
      executorParams: { source: "llm" },
      state: "in_progress",
    });

    acknowledgeTodoCommands(runtimeSnapshot, blackboard.readTodoRegion()[0]);
    await scheduler.runOnce();

    expect(executeTodo).toHaveBeenCalledTimes(1);
    expect(blackboard.readTodoRegion()[0]).toMatchObject({
      todoId: "todo_from_llm",
      state: "completed",
    });
  });

  it("enriches initial LLM TODOs with plan selectors and event triggers", async () => {
    const registry = new FastExecutorRegistry();
    const flightExecuteTodo = vi.fn((ctx: FastExecutorInput) => output(ctx, "cmd_flight"));
    const targetExecuteTodo = vi.fn((ctx: FastExecutorInput) => output(ctx, "cmd_target"));
    registry.register({
      executorId: "flight-profile-executor",
      handlesGoalTypes: ["maintain-flight-profile"],
      handlesTodoTypes: ["maintain-flight-profile"],
      execute: (ctx) => output(ctx),
      executeTodo: flightExecuteTodo,
    });
    registry.register({
      executorId: "target-binding-executor",
      handlesGoalTypes: ["strike-detected-target"],
      handlesTodoTypes: ["strike-detected-target"],
      execute: (ctx) => output(ctx),
      executeTodo: targetExecuteTodo,
    });
    const blackboard = new InMemoryBlackboard();
    const runtimeSnapshot = snapshot();
    const llmRunner = vi.fn(async () =>
      JSON.stringify({
        todos: [
          {
            todoId: "todo_flight",
            goalId: "maintain-flight-profile",
            executorId: "flight-profile-executor",
            executorParams: {},
            priority: 20,
            trigger: { type: "immediate" },
          },
          {
            todoId: "todo_strike",
            goalId: "strike-detected-target",
            executorId: "target-binding-executor",
            executorParams: {},
            priority: 10,
            trigger: { type: "immediate" },
          },
        ],
      }),
    );
    const scheduler = new TodoScheduler({
      intervalMs: 10000,
      maxPerCycle: 3,
      llmAnalysisInterval: 5,
      logger: pino({ enabled: false }),
      llmRunner,
      cycleInput: () => ({
        recordSig: "sr_todo_test",
        scenario: scenario([
          {
            id: "maintain-flight-profile",
            title: "Maintain SWE flight profile",
            platformSelector: { label: "SWE" },
            desired: { heading: 110, speed: 300, height: 3000 },
          },
          {
            id: "strike-detected-target",
            trigger: {
              targetDetectedBy: "label:SWE",
              targetTypes: ["bunker"],
            },
            policy: { launchWpk: "route0" },
          },
        ]),
        tickId: 1,
        snapshot: runtimeSnapshot,
        blackboard,
        executorRegistry: registry,
        executionMemory: [],
        previousTicks: [],
      }),
      dispatchTodoOutput: async (_todo, result) => ({
        accepted: true,
        commandIds: result.reviewDecision.approvedCommands.map((entry) => entry.commandId),
      }),
    });

    await scheduler.runOnce();

    const todos = blackboard.readTodoRegion();
    expect(flightExecuteTodo).toHaveBeenCalledTimes(1);
    expect(targetExecuteTodo).not.toHaveBeenCalled();
    expect(todos.find((todo) => todo.todoId === "todo_flight")).toMatchObject({
      state: "in_progress",
      executorParams: {
        heading: 110,
        speed: 300,
        height: 3000,
        platformSelector: { label: "SWE" },
      },
    });
    expect(todos.find((todo) => todo.todoId === "todo_strike")).toMatchObject({
      state: "pending",
      executorParams: {
        launchWpk: "route0",
        targetTypes: ["bunker"],
      },
      trigger: {
        type: "on_event",
        eventTypes: ["target_detected", "TargetDetected", "GAEACTOR_DETECTION_EVENT"],
      },
    });
  });

  it("keeps runtime executor summaries compact in LLM prompts", async () => {
    const registry = new FastExecutorRegistry();
    registry.register({
      executorId: "runtime-action:asset-1:strike",
      handlesGoalTypes: ["runtime-action:wTWpSCUl"],
      handlesTodoTypes: ["runtime-action:wTWpSCUl", "strike-detected-target"],
      runtimeBinding: {
        instanceId: "asset-1",
        instanceLabel: "UYK 1",
        actionKey: "agent-action:script-1:wTWpSCUl",
        actionKeyword: "wTWpSCUl",
        actionName: "发射",
        dynamicKind: "agent-action",
        source: "AgentLoadedInfos.agentData.axns",
        poiCmd: true,
        paramsSchema: {
          vardefs: [
            { varKeyword: "Location", varType: "Location", varDefault: [] },
            { varKeyword: "LaunchWpk", varType: "String", varDefault: ["route0"] },
          ],
        },
        rawAction: {
          axnKeyword: "wTWpSCUl",
          axnScript: ["Agent.dyn_set_mode(\"MissionDynamicsDefault\", 0, num);"],
        },
      },
      execute: (ctx) => output(ctx),
    });
    const blackboard = new InMemoryBlackboard();
    let promptUser = "";
    const llmRunner = vi.fn(async (prompt) => {
      promptUser = prompt.user;
      return JSON.stringify({ todos: [] });
    });
    const scheduler = new TodoScheduler({
      intervalMs: 10000,
      maxPerCycle: 3,
      llmAnalysisInterval: 5,
      logger: pino({ enabled: false }),
      llmRunner,
      cycleInput: () => ({
        recordSig: "sr_todo_test",
        scenario: scenario([]),
        tickId: 1,
        snapshot: snapshot(),
        blackboard,
        executorRegistry: registry,
        executionMemory: [],
        previousTicks: [],
      }),
      dispatchTodoOutput: async (_todo, result) => ({
        accepted: true,
        commandIds: result.reviewDecision.approvedCommands.map((entry) => entry.commandId),
      }),
    });

    await scheduler.runOnce();

    expect(promptUser).toContain("runtime-action:asset-1:strike");
    expect(promptUser).toContain("wTWpSCUl");
    expect(promptUser).toContain("Location");
    expect(promptUser).not.toContain("rawAction");
    expect(promptUser).not.toContain("Agent.dyn_set_mode");
  });

  it("does not create static target TODOs when no LaViC runtime strike action exists", async () => {
    const registry = new FastExecutorRegistry();
    const executeTodo = vi.fn((ctx: FastExecutorInput) => output(ctx));
    registry.register({
      executorId: "target-binding-executor",
      handlesGoalTypes: ["strike", "target-binding"],
      handlesTodoTypes: ["strike-detected-target", "target-binding"],
      execute: (ctx) => output(ctx),
      executeTodo,
    });
    const blackboard = new InMemoryBlackboard();
    const scheduler = createScheduler({
      scenario: scenario([]),
      registry,
      blackboard,
      snapshot: snapshot({ targetDetected: true }),
    });

    await scheduler.runOnce();

    expect(blackboard.readTodoRegion()).toEqual([]);
    const trace = blackboard.read<Record<string, unknown>>("decisionTrace", "latest")?.value;
    expect(trace).toMatchObject({
      status: "blocked_no_runtime_action_executor",
    });
    expect(JSON.stringify(trace?.steps)).toContain("不回退到静态执行器");

    await scheduler.runOnce();

    expect(executeTodo).not.toHaveBeenCalled();
    expect(blackboard.readTodoRegion()).toEqual([]);
  });

  it("plans detected targets into runtime-bound strike TODOs without waiting for LLM interval", async () => {
    const strikeSnapshot = snapshot({ targetDetected: true });
    (strikeSnapshot.targets[0] as Record<string, unknown>).location = {
      lon: 120.1,
      lat: 23.2,
      hgt: 0,
    };
    strikeSnapshot.platforms.push({
      agentId: "asset-1",
      id: "asset-1",
      label: "UYK",
      runtimeActions: [
        {
          keyword: "wTWpSCUl",
          name: "Strike",
          dynamicKind: "missionable",
          source: "missionableDynamics",
        },
      ],
    });
    const registry = new FastExecutorRegistry();
    for (const executor of createRuntimeActionExecutors(strikeSnapshot)) {
      registry.register(executor);
    }
    const blackboard = new InMemoryBlackboard();
    const dispatch = vi.fn(async (_todo: TodoItem, result: FastExecutorOutput) => ({
      accepted: true,
      commandIds: result.reviewDecision.approvedCommands.map((entry) => entry.commandId),
    }));
    const scheduler = createScheduler({
      scenario: scenario([]),
      registry,
      blackboard,
      snapshot: strikeSnapshot,
      llmAnalysisInterval: 99,
      dispatch,
    });
    const expectedExecutorId = runtimeActionExecutorId(
      "asset-1",
      "wTWpSCUl",
      "missionable:wTWpSCUl",
    );

    await scheduler.runOnce();

    const runtimeTodo = blackboard.readTodoRegion()[0];
    expect(runtimeTodo).toMatchObject({
      goalId: "strike-detected-target",
      executorId: expectedExecutorId,
      state: "in_progress",
      executorParams: {
        targetId: "target-1",
        LaunchWpk: "route0",
      },
    });
    const trace = blackboard.read<Record<string, unknown>>("decisionTrace", "latest")?.value;
    expect(trace).toMatchObject({
      status: "created_runtime_strike_todos",
      plannerActions: [
        expect.objectContaining({
          todoId: runtimeTodo.todoId,
          executorId: expectedExecutorId,
        }),
      ],
    });
    expect(JSON.stringify(trace?.steps)).toContain("当前发现目标");

    expect(dispatch).toHaveBeenCalledTimes(1);
    const outputArg = dispatch.mock.calls[0]?.[1] as FastExecutorOutput;
    expect(outputArg.reviewDecision.approvedCommands[0]).toMatchObject({
      payload: {
        agent_id: "asset-1",
        action: "wTWpSCUl",
        params: {
          targetId: "target-1",
          LaunchWpk: "route0",
        },
      },
    });
    acknowledgeTodoCommands(strikeSnapshot, runtimeTodo);
    await scheduler.runOnce();

    expect(dispatch).toHaveBeenCalledTimes(1);
    expect(blackboard.readTodoRegion()[0].state).toBe("completed");
  });

  it("does not create runtime strike TODOs when the detected location is invalid", async () => {
    const strikeSnapshot = snapshot({ targetDetected: true });
    (strikeSnapshot.targets[0] as Record<string, unknown>).location = {
      lon: 0.0000065,
      lat: 0,
      hgt: -1.4536774485912138e132,
    };
    strikeSnapshot.platforms.push({
      agentId: "asset-1",
      id: "asset-1",
      label: "UYK",
      runtimeActions: [{ keyword: "wTWpSCUl", name: "Strike" }],
    });
    const registry = new FastExecutorRegistry();
    for (const executor of createRuntimeActionExecutors(strikeSnapshot)) {
      registry.register(executor);
    }
    const blackboard = new InMemoryBlackboard();
    const dispatch = vi.fn(async (_todo: TodoItem, result: FastExecutorOutput) => ({
      accepted: true,
      commandIds: result.reviewDecision.approvedCommands.map((entry) => entry.commandId),
    }));
    const scheduler = createScheduler({
      scenario: scenario([]),
      registry,
      blackboard,
      snapshot: strikeSnapshot,
      llmAnalysisInterval: 99,
      dispatch,
    });

    await scheduler.runOnce();

    expect(blackboard.readTodoRegion()).toHaveLength(0);
    expect(dispatch).not.toHaveBeenCalled();
    const trace = blackboard.read<Record<string, unknown>>("decisionTrace", "latest")?.value;
    expect(trace).toMatchObject({ status: "no_new_todo" });
  });

  it("uses each runtime executor only once across competing detected targets", async () => {
    const strikeSnapshot = snapshot({ targetDetected: true });
    (strikeSnapshot.targets[0] as Record<string, unknown>).location = {
      lon: 120.1,
      lat: 23.2,
      hgt: 0,
    };
    strikeSnapshot.targets.push({
      targetId: "target-2",
      sourceAgentId: "red-1",
      targetType: "bunker",
      handleAgentIds: ["asset-1"],
      location: { lon: 121.1, lat: 24.2, hgt: 0 },
    });
    strikeSnapshot.recentEvents.push({
      eventId: "evt-target-2",
      eventType: "target_detected",
      targetId: "target-2",
    });
    strikeSnapshot.platforms.push({
      agentId: "asset-1",
      id: "asset-1",
      label: "UYK",
      runtimeActions: [{ keyword: "wTWpSCUl", name: "Strike" }],
    });
    const registry = new FastExecutorRegistry();
    for (const executor of createRuntimeActionExecutors(strikeSnapshot)) {
      registry.register(executor);
    }
    const blackboard = new InMemoryBlackboard();
    const dispatch = vi.fn(async (_todo: TodoItem, result: FastExecutorOutput) => ({
      accepted: true,
      commandIds: result.reviewDecision.approvedCommands.map((entry) => entry.commandId),
    }));
    const scheduler = createScheduler({
      scenario: scenario([]),
      registry,
      blackboard,
      snapshot: strikeSnapshot,
      llmAnalysisInterval: 99,
      dispatch,
    });

    await scheduler.runOnce();

    const strikeTodos = blackboard.readTodoRegion().filter((todo) =>
      todo.goalId === "strike-detected-target",
    );
    expect(strikeTodos).toHaveLength(1);
    expect(dispatch).toHaveBeenCalledTimes(1);
  });

  it("does not let LLM mark blocked unavailable-executor TODOs as completed", async () => {
    const blackboard = new InMemoryBlackboard();
    const scheduler = createScheduler({
      scenario: scenario([{ id: "unknown-goal", title: "Unknown" }]),
      registry: new FastExecutorRegistry(),
      blackboard,
      snapshot: snapshot(),
      llmRunner: vi.fn(async (_prompt, context) =>
        context.phase === "cycle"
          ? JSON.stringify({ ops: [{ action: "complete", todoId: "todo_unknown-goal" }] })
          : JSON.stringify({ todos: [] }),
      ),
    });

    await scheduler.runOnce();

    const [todo] = blackboard.readTodoRegion();
    expect(todo).toMatchObject({
      todoId: "todo_unknown-goal",
      state: "blocked",
      blockedReason: "无可用执行器",
    });
    expect(todo.completedAtTick).toBeUndefined();
  });

  it("does not turn every known target into a strike when only one target was newly detected", async () => {
    const strikeSnapshot = snapshot({ targetDetected: true });
    (strikeSnapshot.targets[0] as Record<string, unknown>).location = {
      lon: 120.1,
      lat: 23.2,
      hgt: 0,
    };
    strikeSnapshot.targets.push({
      targetId: "target-2",
      sourceAgentId: "red-1",
      targetType: "bunker",
      handleAgentIds: ["asset-2"],
      location: { lon: 121.1, lat: 24.2, hgt: 0 },
    });
    strikeSnapshot.platforms.push(
      {
        agentId: "asset-1",
        id: "asset-1",
        label: "UYK-1",
        runtimeActions: [{ keyword: "wTWpSCUl", name: "Strike" }],
      },
      {
        agentId: "asset-2",
        id: "asset-2",
        label: "UYK-2",
        runtimeActions: [{ keyword: "wTWpSCUl", name: "Strike" }],
      },
    );
    const registry = new FastExecutorRegistry();
    for (const executor of createRuntimeActionExecutors(strikeSnapshot)) {
      registry.register(executor);
    }
    const blackboard = new InMemoryBlackboard();
    const scheduler = createScheduler({
      scenario: scenario([]),
      registry,
      blackboard,
      snapshot: strikeSnapshot,
    });

    await scheduler.runOnce();

    const todos = blackboard.readTodoRegion();
    expect(todos).toHaveLength(1);
    expect(todos[0]).toMatchObject({
      goalId: "strike-detected-target",
      executorParams: { targetId: "target-1" },
    });
  });

  it("does not auto-create strike TODOs from stale target snapshots without detection events", async () => {
    const staleSnapshot = snapshot({ targetDetected: true });
    staleSnapshot.recentEvents = [];
    staleSnapshot.platforms.push({
      agentId: "asset-1",
      id: "asset-1",
      label: "UYK",
      runtimeActions: [{ keyword: "wTWpSCUl", name: "Strike" }],
    });
    const registry = new FastExecutorRegistry();
    for (const executor of createRuntimeActionExecutors(staleSnapshot)) {
      registry.register(executor);
    }
    const blackboard = new InMemoryBlackboard();
    const scheduler = createScheduler({
      scenario: scenario([]),
      registry,
      blackboard,
      snapshot: staleSnapshot,
    });

    await scheduler.runOnce();

    expect(blackboard.readTodoRegion()).toHaveLength(0);
  });

  it("plans current detected targets when target events are missing but the plan has a strike goal", async () => {
    const currentTargetSnapshot = snapshot({ targetDetected: true });
    currentTargetSnapshot.recentEvents = [];
    (currentTargetSnapshot.targets[0] as Record<string, unknown>).location = {
      lon: 120.1,
      lat: 23.2,
      hgt: 0,
    };
    currentTargetSnapshot.platforms.push({
      agentId: "asset-1",
      id: "asset-1",
      label: "UYK",
      runtimeActions: [{ keyword: "wTWpSCUl", name: "Strike" }],
    });
    const registry = new FastExecutorRegistry();
    for (const executor of createRuntimeActionExecutors(currentTargetSnapshot)) {
      registry.register(executor);
    }
    const blackboard = new InMemoryBlackboard();
    const scheduler = createScheduler({
      scenario: scenario([
        {
          id: "strike-detected-target",
          trigger: {
            targetDetectedBy: "label:SWE",
            targetTypes: ["bunker"],
          },
        },
      ]),
      registry,
      blackboard,
      snapshot: currentTargetSnapshot,
    });

    await scheduler.runOnce();

    const runtimeTodo = blackboard.readTodoRegion().find((todo) =>
      String(todo.executorParams.targetId ?? "") === "target-1",
    );
    expect(runtimeTodo).toMatchObject({
      goalId: "strike-detected-target",
      executorParams: { targetId: "target-1" },
    });
    const trace = blackboard.read<Record<string, unknown>>("decisionTrace", "latest")?.value;
    expect(JSON.stringify(trace?.steps)).toContain("当前目标快照");
  });

  it("keeps target-bound flight TODOs in progress until the aircraft reaches the target radius", async () => {
    const runtimeSnapshot = snapshot();
    runtimeSnapshot.platforms = [
      {
        agentId: "airtanker-01",
        id: "airtanker-01",
        label: "Airtanker 01",
        role: "firefighting_aircraft",
        position: { lon: 119.93, lat: 30.74, hgt: 900 },
      },
    ];
    runtimeSnapshot.targets = [
      {
        targetId: "fire-source-002",
        canonicalTargetId: "fire-source-002",
        semanticId: "fire-source-002",
        type: "fire_source",
        targetType: "fire_source",
        location: { lon: 119.875, lat: 30.6928, hgt: 200 },
      },
    ];
    const blackboard = new InMemoryBlackboard();
    const todo: TodoItem = {
      todoId: "position-aircraft-airtanker-01-for-fire-source-002",
      title: "Position aircraft",
      description: "Position aircraft",
      state: "in_progress",
      goalId: "position-aircraft-for-drop",
      executorId: "runtime-action:airtanker-01:setAircraftSpeedHeadingHeight",
      executorParams: {
        action: "setAircraftSpeedHeadingHeight",
        targetId: "fire-source-002",
        aircraftId: "airtanker-01",
        targetLocation: { lon: 119.875, lat: 30.6928, hgt: 200 },
        dropRadiusMeters: 100,
        CommandSpeedMps: 65,
        CommandHeightM: 900,
      },
      priority: 80,
      dependsOn: [],
      trigger: { type: "immediate" },
      createdAtTick: 1,
      updatedAtTick: 1,
      lastCommandIds: ["rt_airtanker-01_setAircraftSpeedHeadingHeight_fire-source-002_1"],
      metadata: {
        actionKeyword: "setAircraftSpeedHeadingHeight",
        runtimeBinding: {
          instanceId: "airtanker-01",
          actionKeyword: "setAircraftSpeedHeadingHeight",
        },
      },
    };
    blackboard.writeFact("todo", todo.todoId, todo, { agentId: "test" });
    const scheduler = createScheduler({
      scenario: forestScenario([]),
      registry: new FastExecutorRegistry(),
      blackboard,
      snapshot: runtimeSnapshot,
      llmAnalysisInterval: 99,
    });

    await scheduler.runOnce();

    expect(blackboard.readTodoRegion()[0]).toMatchObject({
      todoId: todo.todoId,
      state: "in_progress",
    });

    acknowledgeTodoCommands(runtimeSnapshot, todo);
    runtimeSnapshot.platforms[0].position = { lon: 119.8752, lat: 30.6929, hgt: 900 };
    await scheduler.runOnce();

    expect(blackboard.readTodoRegion()[0]).toMatchObject({
      todoId: todo.todoId,
      state: "completed",
    });
  });

  it("uses approach completion radius for flight TODOs instead of drop radius", async () => {
    const runtimeSnapshot = snapshot();
    const targetLocation = { lon: 119.875, lat: 30.6928, hgt: 200 };
    runtimeSnapshot.platforms = [
      {
        agentId: "airtanker-01",
        id: "airtanker-01",
        label: "Airtanker 01",
        role: "firefighting_aircraft",
        position: { lon: 119.877, lat: 30.6946, hgt: 900 },
      },
    ];
    runtimeSnapshot.targets = [
      {
        targetId: "fire-source-001",
        canonicalTargetId: "fire-source-001",
        semanticId: "fire-source-001",
        type: "fire_source",
        targetType: "fire_source",
        location: targetLocation,
      },
    ];
    const blackboard = new InMemoryBlackboard();
    const todo: TodoItem = {
      todoId: "position-aircraft-airtanker-01-for-fire-source-001",
      title: "Position aircraft",
      description: "Position aircraft near fire source",
      state: "in_progress",
      goalId: "position-aircraft-for-drop",
      executorId: "runtime-action:airtanker-01:setAircraftSpeedHeadingHeight",
      executorParams: {
        action: "setAircraftSpeedHeadingHeight",
        targetId: "fire-source-001",
        aircraftId: "airtanker-01",
        targetLocation,
        dropRadiusMeters: 50,
        CommandSpeedMps: 65,
        CommandHeightM: 900,
      },
      priority: 80,
      dependsOn: [],
      trigger: { type: "immediate" },
      createdAtTick: 1,
      updatedAtTick: 1,
      lastCommandIds: ["rt_airtanker-01_setAircraftSpeedHeadingHeight_fire-source-001_1"],
      metadata: {
        actionKeyword: "setAircraftSpeedHeadingHeight",
        runtimeBinding: {
          instanceId: "airtanker-01",
          actionKeyword: "setAircraftSpeedHeadingHeight",
        },
      },
    };
    blackboard.writeFact("todo", todo.todoId, todo, { agentId: "test" });
    acknowledgeTodoCommands(runtimeSnapshot, todo);
    const scheduler = createScheduler({
      scenario: forestScenario([]),
      registry: new FastExecutorRegistry(),
      blackboard,
      snapshot: runtimeSnapshot,
      llmAnalysisInterval: 99,
    });

    await scheduler.runOnce();

    expect(blackboard.readTodoRegion()[0]).toMatchObject({
      todoId: todo.todoId,
      state: "completed",
    });
  });

  it("keeps waypoint observation TODOs in progress until the observer reaches the target radius", async () => {
    const runtimeSnapshot = snapshot();
    const targetLocation = { lon: 119.875, lat: 30.6928, hgt: 200 };
    runtimeSnapshot.platforms = [
      {
        agentId: "uav-01",
        id: "uav-01",
        label: "UAV 01",
        role: "uav",
        position: { lon: 119.93, lat: 30.74, hgt: 200 },
      },
    ];
    runtimeSnapshot.targets = [
      {
        targetId: "fire-source-002",
        canonicalTargetId: "fire-source-002",
        semanticId: "fire-source-002",
        type: "fire_source",
        targetType: "fire_source",
        location: targetLocation,
      },
    ];
    runtimeSnapshot.recentEvents = [
      {
        eventId: "evt-fire-source-002-update",
        eventType: "target_updated",
        targetId: "fire-source-002",
        sourceAgentId: "uav-01",
        location: targetLocation,
      },
    ];
    const blackboard = new InMemoryBlackboard();
    const todo: TodoItem = {
      todoId: "observe-fire-uav-01-fire-source-002",
      title: "Observe fire source",
      description: "Keep UAV observing fire source",
      state: "in_progress",
      goalId: "observe-fire-source",
      executorId: "runtime-action:uav-01:NewHeading",
      executorParams: {
        action: "NewHeading",
        targetId: "fire-source-002",
        fireSourceId: "fire-source-002",
        observedBy: "uav-01",
        observationRadiusMeters: 500,
        params: [targetLocation],
        targetLocation,
      },
      priority: 100,
      dependsOn: [],
      trigger: { type: "immediate" },
      createdAtTick: 1,
      updatedAtTick: 1,
      lastCommandIds: ["rt_uav-01_NewHeading_fire-source-002_1"],
      metadata: {
        actionKeyword: "NewHeading",
        runtimeBinding: {
          instanceId: "uav-01",
          actionKeyword: "NewHeading",
        },
      },
    };
    blackboard.writeFact("todo", todo.todoId, todo, { agentId: "test" });
    const scheduler = createScheduler({
      scenario: forestScenario([]),
      registry: new FastExecutorRegistry(),
      blackboard,
      snapshot: runtimeSnapshot,
      llmAnalysisInterval: 99,
    });

    await scheduler.runOnce();

    expect(blackboard.readTodoRegion()[0]).toMatchObject({
      todoId: todo.todoId,
      state: "in_progress",
    });

    acknowledgeTodoCommands(runtimeSnapshot, todo);
    runtimeSnapshot.platforms[0].position = { lon: 119.8752, lat: 30.6929, hgt: 200 };
    await scheduler.runOnce();

    expect(blackboard.readTodoRegion()[0]).toMatchObject({
      todoId: todo.todoId,
      state: "completed",
    });
  });

  it("persists accepted command evidence until waypoint observation evidence arrives", async () => {
    const runtimeSnapshot = snapshot();
    const targetLocation = { lon: 119.875, lat: 30.6928, hgt: 200 };
    runtimeSnapshot.platforms = [
      {
        agentId: "uav-01",
        id: "uav-01",
        label: "UAV 01",
        role: "uav",
        position: { lon: 119.93, lat: 30.74, hgt: 200 },
      },
    ];
    runtimeSnapshot.targets = [
      {
        targetId: "fire-source-002",
        canonicalTargetId: "fire-source-002",
        semanticId: "fire-source-002",
        type: "fire_source",
        targetType: "fire_source",
        location: targetLocation,
      },
    ];
    runtimeSnapshot.recentEvents = [
      {
        eventId: "evt-fire-source-002-update",
        eventType: "target_updated",
        targetId: "fire-source-002",
        sourceAgentId: "uav-01",
        location: targetLocation,
      },
    ];
    const blackboard = new InMemoryBlackboard();
    const todo: TodoItem = {
      todoId: "observe-fire-uav-01-fire-source-002",
      title: "Observe fire source",
      description: "Keep UAV observing fire source",
      state: "in_progress",
      goalId: "observe-fire-source",
      executorId: "runtime-action:uav-01:NewHeading",
      executorParams: {
        action: "NewHeading",
        targetId: "fire-source-002",
        fireSourceId: "fire-source-002",
        observedBy: "uav-01",
        observationRadiusMeters: 500,
        params: [targetLocation],
        targetLocation,
      },
      priority: 100,
      dependsOn: [],
      trigger: { type: "immediate" },
      createdAtTick: 1,
      updatedAtTick: 1,
      lastCommandIds: ["rt_uav-01_NewHeading_fire-source-002_1"],
      metadata: {
        actionKeyword: "NewHeading",
        runtimeBinding: {
          instanceId: "uav-01",
          actionKeyword: "NewHeading",
        },
      },
    };
    blackboard.writeFact("todo", todo.todoId, todo, { agentId: "test" });
    acknowledgeTodoCommands(runtimeSnapshot, todo);
    const scheduler = createScheduler({
      scenario: forestScenario([]),
      registry: new FastExecutorRegistry(),
      blackboard,
      snapshot: runtimeSnapshot,
      llmAnalysisInterval: 99,
    });

    await scheduler.runOnce();

    expect(blackboard.readTodoRegion()[0]).toMatchObject({
      todoId: todo.todoId,
      state: "in_progress",
      metadata: {
        acceptedCommandEvidence: {
          commandIds: ["rt_uav-01_NewHeading_fire-source-002_1"],
        },
      },
    });

    runtimeSnapshot.commandAcks = [];
    runtimeSnapshot.platforms[0].position = { lon: 119.8752, lat: 30.6929, hgt: 200 };
    await scheduler.runOnce();

    expect(blackboard.readTodoRegion()[0]).toMatchObject({
      todoId: todo.todoId,
      state: "completed",
    });
  });
});
