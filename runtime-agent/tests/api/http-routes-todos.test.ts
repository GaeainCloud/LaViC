import Fastify from "fastify";
import { afterEach, describe, expect, it } from "vitest";

import { registerHttpRoutes } from "../../src/api/http/routes.js";
import type { RuntimeManager } from "../../src/runtime/runtime-manager.js";
import type { TodoItem } from "../../src/runtime/todo-types.js";

describe("runtime TODO HTTP routes", () => {
  const apps: ReturnType<typeof Fastify>[] = [];

  afterEach(async () => {
    await Promise.all(apps.map((app) => app.close()));
    apps.length = 0;
  });

  it("exposes GET/POST/PUT todo endpoints", async () => {
    let todo: TodoItem = {
      todoId: "todo_1",
      title: "Initial",
      description: "Initial",
      state: "pending",
      goalId: "manual",
      executorId: "flight-profile-executor",
      executorParams: {},
      priority: 0,
      dependsOn: [],
      trigger: { type: "immediate" },
      createdAtTick: 1,
      updatedAtTick: 1,
    };
    const buildTodoState = (recordSig: string) => ({
      recordSig,
      total: 1,
      pending: todo.state === "pending" ? 1 : 0,
      assigned: 0,
      inProgress: todo.state === "in_progress" ? 1 : 0,
      completed: todo.state === "completed" ? 1 : 0,
      blocked: todo.state === "blocked" ? 1 : 0,
      cancelled: 0,
      items: [todo],
      activeItems: todo.state === "completed" ? [] : [todo],
      displayItems: [
        {
          id: todo.todoId,
          source: "todo",
          title: todo.title,
          status: todo.state === "completed" ? "completed" : "pending",
          statusLabel: todo.state === "completed" ? "执行完成" : "待执行",
          action: { label: "Maintain profile" },
          target: { label: "目标待定" },
          executor: { id: todo.executorId, label: "flight-profile-executor" },
          dependencies: { total: 0, completed: 0, waiting: [] },
          execution: { lastCommandIds: [] },
          diagnostics: [],
          tick: todo.updatedAtTick,
          priority: todo.priority,
          raw: { todo },
        },
      ],
    });
    const buildExecutorState = (recordSig: string) => ({
      recordSig,
      enabled: true,
      executorCount: 1,
      executors: [
        {
          executorId: "flight-profile-executor",
          handlesGoalTypes: ["flight-profile", "maintain-flight-profile"],
          handlesTodoTypes: ["flight-profile", "maintain-flight-profile"],
          supportsExecuteTodo: true,
        },
      ],
      goalMappings: [
        {
          goalId: "maintain-flight-profile",
          goalType: "flight-profile",
          title: "Maintain profile",
          matchKey: "maintain-flight-profile",
          selectedExecutorId: "flight-profile-executor",
          candidateExecutorIds: ["flight-profile-executor"],
          available: true,
        },
      ],
      todoMappings: [
        {
          todoId: todo.todoId,
          title: todo.title,
          state: todo.state,
          goalId: todo.goalId,
          executorId: todo.executorId,
          executorAvailable: true,
          supportsExecuteTodo: true,
          handlesTodoTypes: ["flight-profile", "maintain-flight-profile"],
          dependsOn: todo.dependsOn,
          trigger: todo.trigger,
          lastCommandIds: todo.lastCommandIds ?? [],
          blockedReason: todo.blockedReason ?? null,
        },
      ],
    });
    let lastStartInput: Record<string, unknown> | null = null;
    let lastDecisionInput: Record<string, unknown> | null = null;
    let executorRefreshCount = 0;
    const runtimeManager = {
      startSession(input: Record<string, unknown>) {
        lastStartInput = input;
        return {
          recordSig: input.recordSig,
          status: "started",
          tickHz: 1,
          mode: input.mode,
          autoWorldTick: input.autoWorldTick,
          autoDecision: input.autoDecision,
        };
      },
      startDecision(input: Record<string, unknown>) {
        lastDecisionInput = input;
        return {
          recordSig: input.recordSig,
          status: "decision_started",
          todoSchedulerActive: true,
        };
      },
      getTodoState(recordSig: string) {
        return buildTodoState(recordSig);
      },
      getExecutorState(recordSig: string) {
        return buildExecutorState(recordSig);
      },
      async refreshExecutorState(recordSig: string) {
        executorRefreshCount += 1;
        return buildExecutorState(recordSig);
      },
      getSlowDecisionState(recordSig: string) {
        const executorState = buildExecutorState(recordSig);
        return {
          recordSig,
          mode: "todo",
          status: "todo_running",
          tickId: 2,
          todoEnabled: true,
          todoSchedulerActive: true,
          legacyStatus: { status: "idle" },
          legacyOutput: null,
          todoOutput: buildTodoState(recordSig),
          todoDisplay: {
            items: buildTodoState(recordSig).displayItems,
            counts: {
              pending: todo.state === "completed" ? 0 : 1,
              waiting: 0,
              running: 0,
              completed: todo.state === "completed" ? 1 : 0,
              blocked: 0,
              cancelled: 0,
              failed: 0,
            },
          },
          executors: executorState.executors,
          goalMappings: executorState.goalMappings,
          todoMappings: executorState.todoMappings,
        };
      },
      createTodo(_recordSig: string, input: Partial<TodoItem>) {
        todo = {
          ...todo,
          ...input,
          todoId: input.todoId ?? "todo_created",
          title: input.title ?? "Created",
          description: input.description ?? input.title ?? "Created",
          goalId: input.goalId ?? "manual",
          executorId: input.executorId ?? "flight-profile-executor",
          executorParams: input.executorParams ?? {},
          priority: input.priority ?? 0,
          dependsOn: input.dependsOn ?? [],
          trigger: input.trigger ?? { type: "immediate" },
          createdAtTick: 1,
          updatedAtTick: 1,
        };
        return todo;
      },
      updateTodo(_recordSig: string, _todoId: string, patch: Partial<TodoItem>) {
        todo = {
          ...todo,
          ...patch,
          updatedAtTick: 2,
        };
        return todo;
      },
    } as unknown as RuntimeManager;

    const app = Fastify();
    apps.push(app);
    await registerHttpRoutes(app, runtimeManager);
    await app.ready();

    const started = await app.inject({
      method: "POST",
      url: "/api/runtime/sessions/start",
      payload: {
        recordSig: "sr_test",
      },
    });
    expect(started.statusCode).toBe(200);
    expect(started.json()).toMatchObject({
      recordSig: "sr_test",
      status: "started",
      mode: "observe",
      autoWorldTick: true,
      autoDecision: false,
    });
    expect(lastStartInput).toMatchObject({
      recordSig: "sr_test",
      workflow: "default",
      mode: "observe",
      autoWorldTick: true,
      autoDecision: false,
    });

    const decisionStarted = await app.inject({
      method: "POST",
      url: "/api/runtime/sessions/start-decision",
      payload: {
        recordSig: "sr_test",
      },
    });
    expect(decisionStarted.statusCode).toBe(200);
    expect(decisionStarted.json()).toMatchObject({
      recordSig: "sr_test",
      status: "decision_started",
      todoSchedulerActive: true,
    });
    expect(lastDecisionInput).toMatchObject({
      recordSig: "sr_test",
      runOnce: true,
    });

    const created = await app.inject({
      method: "POST",
      url: "/api/runtime/sessions/sr_test/todos",
      payload: {
        title: "Maintain profile",
        executorId: "flight-profile-executor",
        executorParams: { heading: 110 },
      },
    });
    expect(created.statusCode).toBe(200);
    expect(created.json()).toMatchObject({
      todoId: "todo_created",
      title: "Maintain profile",
      executorId: "flight-profile-executor",
      state: "pending",
    });

    const updated = await app.inject({
      method: "PUT",
      url: "/api/runtime/sessions/sr_test/todos/todo_created",
      payload: {
        state: "completed",
      },
    });
    expect(updated.statusCode).toBe(200);
    expect(updated.json()).toMatchObject({
      todoId: "todo_created",
      state: "completed",
    });

    const listed = await app.inject({
      method: "GET",
      url: "/api/runtime/sessions/sr_test/todos",
    });
    expect(listed.statusCode).toBe(200);
    expect(listed.json()).toMatchObject({
      total: 1,
      completed: 1,
      activeItems: [],
      displayItems: [
        {
          id: "todo_created",
          status: "completed",
          executor: {
            id: "flight-profile-executor",
          },
        },
      ],
    });

    const executors = await app.inject({
      method: "GET",
      url: "/api/runtime/sessions/sr_test/executors",
    });
    expect(executors.statusCode).toBe(200);
    expect(executorRefreshCount).toBe(1);
    expect(executors.json()).toMatchObject({
      executorCount: 1,
      executors: [{ executorId: "flight-profile-executor" }],
      goalMappings: [
        {
          goalId: "maintain-flight-profile",
          selectedExecutorId: "flight-profile-executor",
        },
      ],
      todoMappings: [
        {
          todoId: "todo_created",
          executorId: "flight-profile-executor",
          executorAvailable: true,
        },
      ],
    });

    const slowDecision = await app.inject({
      method: "GET",
      url: "/api/runtime/sessions/sr_test/slow-decision",
    });
    expect(slowDecision.statusCode).toBe(200);
    expect(slowDecision.json()).toMatchObject({
      mode: "todo",
      status: "todo_running",
      todoOutput: {
        total: 1,
        completed: 1,
        displayItems: [
          {
            id: "todo_created",
            status: "completed",
          },
        ],
      },
      todoDisplay: {
        counts: {
          completed: 1,
        },
      },
      executors: [{ executorId: "flight-profile-executor" }],
    });
  });
});
