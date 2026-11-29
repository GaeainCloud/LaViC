import { describe, expect, it } from "vitest";

import type { LoadedScenario } from "../../src/schemas/runtime.js";
import type { CommandLedgerEntry } from "../../src/runtime/command-ledger.js";
import { buildTodoDisplayProjection } from "../../src/runtime/todo-display.js";
import type { TodoItem } from "../../src/runtime/todo-types.js";
import { createRuntimeSnapshot, createTaskGoal } from "../helpers/taskgoal-fakes.js";

describe("todo display projection", () => {
  it("uses domain-configured target keys without domain-specific hardcoding", () => {
    const todo = createTodo({
      todoId: "todo_custom_target",
      title: "taskgoal_very_long_technical_identifier_001",
      executorId: "exec-alpha",
      executorParams: {
        customTargetRef: "target-alpha",
        action: "inspectCustomTarget",
      },
    });
    const projection = buildTodoDisplayProjection({
      todos: [todo],
      scenario: scenarioWithTargetKeys(["customTargetRef"]),
      snapshot: createRuntimeSnapshot({
        targets: [
          {
            targetId: "target-alpha",
            targetName: "Target Alpha",
            location: { lon: 120.1234567, lat: 30.7654321, hgt: 88 },
          },
        ],
      }),
      executors: [
        {
          executorId: "exec-alpha",
          display: {
            executorId: "exec-alpha",
            rawExecutorId: "exec-alpha",
            entityId: "asset-alpha",
            entityName: "Asset Alpha",
            entityType: "generic_asset",
            entityTypeLabel: "Generic Asset",
            actionKey: "inspectCustomTarget",
            actionLabel: "Inspect custom target",
            capabilityCategory: "Inspection",
            statusLabel: "可用",
            currentTaskLabel: "空闲",
            groupLabel: "Generic",
            isUserFacing: true,
            quality: "exact",
            missingFields: [],
            title: "Asset Alpha",
            subtitle: "Inspection · Inspect custom target",
            raw: {},
          },
        },
      ],
    });

    expect(projection.items).toHaveLength(1);
    expect(projection.items[0]).toMatchObject({
      title: "Inspect custom target -> Target Alpha",
      status: "pending",
      target: {
        id: "target-alpha",
        label: "Target Alpha",
        locationText: "120.123457, 30.765432, 88.0m",
      },
      executor: {
        id: "exec-alpha",
        label: "Asset Alpha",
      },
      action: {
        key: "inspectCustomTarget",
        label: "Inspect custom target",
      },
    });
  });

  it("surfaces blocked reasons as status reasons and diagnostics", () => {
    const todo = createTodo({
      state: "blocked",
      blockedReason: "执行器已被占用或已使用: exec-alpha",
      executorId: "exec-alpha",
      executorParams: {
        targetId: "target-alpha",
      },
    });

    const projection = buildTodoDisplayProjection({
      todos: [todo],
      snapshot: createRuntimeSnapshot({
        targets: [{ targetId: "target-alpha", targetName: "Target Alpha" }],
      }),
    });

    expect(projection.items[0]).toMatchObject({
      status: "blocked",
      statusLabel: "阻塞/等待处理",
      statusReason: "执行器已被占用或已使用: exec-alpha",
      executor: {
        id: "exec-alpha",
        label: "exec-alpha",
      },
    });
    expect(projection.items[0].diagnostics).toContain("执行器已被占用或已使用: exec-alpha");
  });

  it("uses executorParams action for system executors carrying concrete work", () => {
    const todo = createTodo({
      title: "Plan suppression resource need for target-alpha",
      executorId: "action-dispatcher",
      executorParams: {
        action: "planSuppression",
        targetId: "target-alpha",
      },
    });

    const projection = buildTodoDisplayProjection({
      todos: [todo],
      snapshot: createRuntimeSnapshot({
        targets: [{ targetId: "target-alpha", targetName: "Target Alpha" }],
      }),
      executors: [
        {
          executorId: "action-dispatcher",
          display: {
            executorId: "action-dispatcher",
            rawExecutorId: "action-dispatcher",
            entityName: "System Dispatcher",
            entityType: "system_executor",
            entityTypeLabel: "System Executor",
            actionKey: "action-dispatcher",
            actionLabel: "System command dispatcher",
            capabilityCategory: "Dispatch",
            statusLabel: "可用",
            currentTaskLabel: "空闲",
            groupLabel: "System",
            isUserFacing: true,
            quality: "exact",
            missingFields: [],
            title: "System Dispatcher",
            subtitle: "Dispatch · System command dispatcher",
            raw: {},
          },
        },
      ],
    });

    expect(projection.items[0]).toMatchObject({
      title: "plan Suppression -> Target Alpha",
      action: {
        key: "planSuppression",
        label: "plan Suppression",
      },
    });
  });

  it("uses the localized runtime action name as the primary concrete todo title", () => {
    const todo = createTodo({
      todoId: "observe-fire-uav-1-fire-source-002",
      title: "Keep UAV uav-1 observing fire source fire-source-002",
      executorId: "runtime-action:uav-1:agent-action:NewHeading",
      executorParams: {
        action: "NewHeading",
        targetId: "fire-source-002",
      },
    });

    const projection = buildTodoDisplayProjection({
      todos: [todo],
      scenario: scenarioWithTargetKeys([]),
      snapshot: createRuntimeSnapshot({
        targets: [{ targetId: "fire-source-002", targetName: "火源 002" }],
      }),
      executors: [
        {
          executorId: "runtime-action:uav-1:agent-action:NewHeading",
          runtimeBinding: {
            instanceId: "uav-1",
            instanceLabel: "无人机 1",
            actionKey: "agent-action:NewHeading",
            actionKeyword: "NewHeading",
            actionName: "NewHeading",
            poiCmd: true,
          },
        },
      ],
    });

    expect(projection.items[0]).toMatchObject({
      title: "执行航点 -> 火源 002",
      action: {
        key: "NewHeading",
        label: "执行航点",
      },
    });
  });

  it("projects task-goal feedback waiting state and command ledger details", () => {
    const taskGoal = createTaskGoal({
      taskGoalId: "tg-wait-feedback",
      state: "waiting_engine_feedback",
      objective: "Observe target until feedback arrives",
      executorId: "exec-alpha",
      executorParams: {
        targetId: "target-alpha",
      },
      updatedAtTick: 12,
    });
    const command: CommandLedgerEntry = {
      commandId: "cmd-001",
      taskGoalId: "tg-wait-feedback",
      dispatchPlanId: "plan-001",
      semanticKey: "observe:target-alpha",
      targetRefs: ["target-alpha"],
      resourceIds: ["asset-alpha"],
      status: "waiting_feedback",
      dispatchAttempt: 1,
      ack: {
        status: "accepted",
        rawStatus: "accepted",
        receivedAtTick: 11,
      },
      feedbackRefs: [],
      createdAtTick: 10,
      updatedAtTick: 12,
    };

    const projection = buildTodoDisplayProjection({
      todos: [],
      taskGoals: [taskGoal],
      commandLedger: [command],
      snapshot: createRuntimeSnapshot({
        targets: [{ targetId: "target-alpha", targetName: "Target Alpha" }],
      }),
    });

    expect(projection.items).toHaveLength(1);
    expect(projection.items[0]).toMatchObject({
      id: "tg-wait-feedback",
      source: "task_goal",
      status: "waiting",
      statusReason: "已下发命令 cmd-001",
      execution: {
        lastCommandIds: ["cmd-001"],
        dispatchStatus: "waiting_feedback",
      },
    });
  });
});

function createTodo(overrides: Partial<TodoItem> = {}): TodoItem {
  return {
    todoId: "todo-001",
    title: "Test todo",
    description: "Test todo",
    state: "pending",
    goalId: "goal-001",
    executorId: "exec-001",
    executorParams: {},
    priority: 50,
    dependsOn: [],
    trigger: { type: "immediate" },
    createdAtTick: 1,
    updatedAtTick: 1,
    ...overrides,
  };
}

function scenarioWithTargetKeys(targetIdParamKeys: string[]): LoadedScenario {
  return {
    recordSig: "sig-001",
    workspacePath: "/tmp/runtime-agent-test",
    runtime: {
      recordSig: "sig-001",
      tickHz: 1,
      phases: [],
      agents: [],
      workflows: [],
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
    workflows: [],
    plans: [
      {
        name: "test-plan",
        sourcePath: "/tmp/test-plan.md",
        body: "",
        data: {
          domainRuntime: {
            profile: "forest-fire",
            todo: {
              targetIdParamKeys,
            },
          },
        },
      },
    ],
  } as LoadedScenario;
}
