import http from "node:http";

import pino from "pino";
import { describe, expect, it } from "vitest";

import { LegacyV1ControlPlane } from "../../src/control-plane/legacy-v1.js";
import type { FastExecutorOutput } from "../../src/runtime/fast-executor.js";
import { FastExecutorRegistry } from "../../src/runtime/fast-executor.js";
import { InMemoryBlackboard } from "../../src/runtime/blackboard.js";
import { createRuntimeActionExecutors } from "../../src/runtime/executors/runtime-action-executor.js";
import { TodoScheduler } from "../../src/runtime/todo-scheduler.js";
import type { TodoItem } from "../../src/runtime/todo-types.js";
import type { LoadedScenario, RuntimeSnapshot } from "../../src/schemas/runtime.js";

const OBSERVER_ID = "233169447719174202";
const FIRE_SOURCE_ID = "fire-source-002";
const OBSERVE_TASK_GOAL_ID = `observe-fire-${OBSERVER_ID}-${FIRE_SOURCE_ID}`;
const OBSERVE_TODO_ID = `taskgoal_${OBSERVE_TASK_GOAL_ID}`;

describe("runtime action executor pipeline", () => {
  it("executes a simulated UAV observe TODO through the runtime executor without LLM", async () => {
    const requests: Array<{ url: string; body: Record<string, unknown> }> = [];
    const server = http.createServer((request, response) => {
      response.setHeader("content-type", "application/json");
      if (request.method === "POST" && request.url === "/PoiCmd") {
        let body = "";
        request.on("data", (chunk) => {
          body += chunk.toString();
        });
        request.on("end", () => {
          requests.push({ url: request.url ?? "", body: JSON.parse(body) as Record<string, unknown> });
          response.end(JSON.stringify({ axnStatus: "ok" }));
        });
        return;
      }
      if (request.url === "/getRunningSpeed") {
        response.end(JSON.stringify({ speed: 1, ctrltype: "" }));
        return;
      }
      if (request.url === "/getGroupStatus") {
        response.end(JSON.stringify({ status: "ready" }));
        return;
      }
      if (request.url === "/AgentLoadedInfos") {
        response.end(JSON.stringify({ loadedagents: [] }));
        return;
      }
      if (request.method === "POST" && request.url === "/EventsPageQuery") {
        response.end(JSON.stringify({ timelines: [] }));
        return;
      }
      response.statusCode = 404;
      response.end(JSON.stringify({ error: "not found" }));
    });

    await new Promise<void>((resolve) => {
      server.listen(0, "127.0.0.1", () => resolve());
    });

    const baseUrl = `http://127.0.0.1:${addressPort(server)}`;
    const gateway = new LegacyV1ControlPlane({
      hubUrl: baseUrl,
      hubManagerUrl: baseUrl,
      recordSig: "sr_executor_pipeline",
      requestTimeoutMs: 1000,
    });

    try {
      const targetLocation = { lon: 119.875, lat: 30.6928, hgt: 200 };
      const registry = new FastExecutorRegistry();
      const initialSnapshot = snapshot({
        observerLocation: { lon: 119.93, lat: 30.74, hgt: 120 },
        targetLocation,
      });
      for (const executor of createRuntimeActionExecutors(initialSnapshot)) {
        registry.register(executor);
      }
      const executor = registry.all()[0];
      expect(executor?.executorId).toContain(`runtime-action:${OBSERVER_ID}:`);

      const blackboard = new InMemoryBlackboard();
      const todo: TodoItem = {
        todoId: OBSERVE_TODO_ID,
        title: "Observe fire source",
        description: `Keep UAV observing ${FIRE_SOURCE_ID}`,
        state: "pending",
        goalId: OBSERVE_TASK_GOAL_ID,
        executorId: executor!.executorId,
        executorParams: {
          action: "NewHeading",
          targetId: FIRE_SOURCE_ID,
          fireSourceId: FIRE_SOURCE_ID,
          observedBy: OBSERVER_ID,
          observationRadiusMeters: 500,
          params: ["119.875", "30.6928", "200", "0", "0"],
        },
        priority: 100,
        dependsOn: [],
        trigger: { type: "immediate" },
        createdAtTick: 1,
        updatedAtTick: 1,
        metadata: {
          source: "task-goal-runtime",
          taskGoalId: OBSERVE_TASK_GOAL_ID,
          actionKeyword: "NewHeading",
          runtimeBinding: {
            instanceId: OBSERVER_ID,
            actionKeyword: "NewHeading",
          },
        },
      };
      blackboard.writeFact("todo", todo.todoId, todo, { agentId: "test" });

      let tickId = 1;
      let currentSnapshot = initialSnapshot;
      const scheduler = new TodoScheduler({
        intervalMs: 10_000,
        maxPerCycle: 3,
        llmAnalysisInterval: 99,
        sourceMode: "task_goal_executor",
        logger: pino({ enabled: false }),
        cycleInput: () => ({
          recordSig: "sr_executor_pipeline",
          scenario: scenario(),
          tickId,
          snapshot: currentSnapshot,
          blackboard,
          executorRegistry: registry,
          executionMemory: [],
          previousTicks: [],
        }),
        dispatchTodoOutput: async (_todo, output, input) =>
          dispatchThroughGateway(gateway, output, input.recordSig, input.tickId),
      });

      await scheduler.runOnce();

      expect(requests).toHaveLength(1);
      expect(requests[0]).toEqual({
        url: "/PoiCmd",
        body: {
          recordSig: "sr_executor_pipeline",
          patternId: "test",
          agentId: OBSERVER_ID,
          parameters: [
            {
              axnKeyword: "NewHeading",
              axnVars: ['{"params":["119.875","30.6928","200","0","0"]}'],
            },
          ],
        },
      });
      const inProgressTodo = blackboard.read<TodoItem>("todo", todo.todoId)?.value;
      expect(inProgressTodo).toMatchObject({
        state: "in_progress",
        lastCommandIds: [`rt_${OBSERVER_ID}_NewHeading_${FIRE_SOURCE_ID}_1`],
      });
      expect(inProgressTodo?.metadata?.execution).toMatchObject({
        lastDispatch: {
          tickId: 1,
          accepted: true,
          commandIds: [`rt_${OBSERVER_ID}_NewHeading_${FIRE_SOURCE_ID}_1`],
          executionCommands: [
            expect.objectContaining({
              commandId: `rt_${OBSERVER_ID}_NewHeading_${FIRE_SOURCE_ID}_1`,
              endpoint: "/PoiCmd",
              requestBody: requests[0].body,
            }),
          ],
        },
      });

      tickId = 2;
      currentSnapshot = snapshot({
        observerLocation: { lon: 119.8751, lat: 30.6929, hgt: 200 },
        targetLocation,
        commandIds: inProgressTodo?.lastCommandIds ?? [],
        observed: true,
      });

      await scheduler.runOnce();

      expect(requests).toHaveLength(1);
      expect(blackboard.read<TodoItem>("todo", todo.todoId)?.value).toMatchObject({
        state: "completed",
        completedAtTick: 2,
      });
    } finally {
      gateway.close();
      await new Promise<void>((resolve, reject) => {
        server.close((error) => {
          if (error) reject(error);
          else resolve();
        });
      });
    }
  });
});

async function dispatchThroughGateway(
  gateway: LegacyV1ControlPlane,
  output: FastExecutorOutput,
  recordSig: string,
  tickId: number,
): Promise<{
  accepted: boolean;
  commandIds: string[];
  error?: string;
  executionCommands?: Array<Record<string, unknown>>;
}> {
  const commands = output.reviewDecision.approvedCommands;
  const response = await gateway.dispatchBatch({
    recordSig,
    tickId,
    commands,
  });
  const rejected = response.results.find((result) =>
    !["accepted", "applied", "ok", "success", "succeeded"].includes(
      String(result.status ?? "").toLowerCase(),
    ),
  );
  return {
    accepted: !rejected,
    commandIds: response.results.map((result) => String(result.commandId)),
    error: rejected ? String(rejected.status ?? "rejected") : undefined,
    executionCommands: response.results.flatMap((result) => {
      const executionCommand = result.executionCommand;
      if (!executionCommand || typeof executionCommand !== "object" || Array.isArray(executionCommand)) {
        return [];
      }
      return [
        {
          commandId: result.commandId,
          status: result.status,
          handledBy: result.handledBy,
          ...executionCommand,
        },
      ];
    }),
  };
}

function scenario(): LoadedScenario {
  return {
    recordSig: "sr_executor_pipeline",
    workspacePath: "/tmp/runtime-agent-executor-pipeline-test",
    runtime: {
      recordSig: "sr_executor_pipeline",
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
        enabled: false,
        maxRuntimeMs: 120000,
        minIntervalMs: 60000,
        timeoutBackoffMs: 120000,
        todoEnabled: true,
        todoIntervalMs: 10000,
        todoMaxPerCycle: 3,
        llmAnalysisInterval: 99,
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
        name: "executor-pipeline-plan.md",
        sourcePath: "/tmp/executor-pipeline-plan.md",
        body: "",
        data: {
          planId: "executor-pipeline-plan",
          goals: [],
        },
      },
    ],
  };
}

function snapshot(input: {
  observerLocation: Record<string, number>;
  targetLocation: Record<string, number>;
  commandIds?: string[];
  observed?: boolean;
}): RuntimeSnapshot {
  return {
    recordSig: "sr_executor_pipeline",
    sessionId: "executor-pipeline-session",
    schemaVersion: "v1",
    snapshotRef: "executor-pipeline-snapshot",
    tickTime: Date.now() / 1000,
    simTime: input.observed ? 20 : 10,
    stepFreq: 1,
    platforms: [
      {
        agentId: OBSERVER_ID,
        id: OBSERVER_ID,
        label: "UAV 1",
        position: input.observerLocation,
        heading: 90,
        speed: 30,
        runtimeActions: [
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
        ],
      },
    ],
    tracks: [],
    targets: [
      {
        targetId: FIRE_SOURCE_ID,
        canonicalTargetId: FIRE_SOURCE_ID,
        semanticId: FIRE_SOURCE_ID,
        targetType: "fire_source",
        type: "fire_source",
        location: input.targetLocation,
      },
    ],
    formations: [],
    resourceState: [],
    recentEvents: input.observed
      ? [
          {
            eventId: `evt-${FIRE_SOURCE_ID}-update`,
            eventType: "target_updated",
            targetId: FIRE_SOURCE_ID,
            sourceAgentId: OBSERVER_ID,
            location: input.targetLocation,
          },
        ]
      : [],
    commandAcks: (input.commandIds ?? []).map((commandId) => ({
      commandId,
      status: "accepted",
      handledBy: "v1-hub-poi",
    })),
    health: {
      gaeactor: "ready",
      envSocket: true,
      hubHttp: true,
    },
  };
}

function addressPort(server: http.Server): number {
  const address = server.address();
  if (!address || typeof address === "string") throw new Error("server address unavailable");
  return address.port;
}
