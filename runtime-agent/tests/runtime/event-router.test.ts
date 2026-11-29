import { describe, expect, it } from "vitest";

import { EventRouter } from "../../src/runtime/event-router.js";
import { createAgentContract } from "../helpers/taskgoal-fakes.js";

describe("event-router", () => {
  it("routes fresh matching world events to subscribed task-goal agents", () => {
    const router = new EventRouter({ enabled: true });
    const agent = createAgentContract({
      agentId: "observer-001",
      inputPolicy: {
        worldState: ["targets", "platforms"],
        events: ["target_detected"],
        eventSubscriptions: [
          {
            id: "fire-detection",
            eventTypes: ["target_detected"],
            targetEntityTypes: ["fire_source"],
            sourceEntityTypes: ["uav"],
            dedupeKey: "targetId+sourceAgentId",
            debounceTicks: 3,
            maxBatchSize: 8,
            entityTypes: [],
            phases: [],
            priority: 80,
          },
        ],
        taskGoals: "all",
        executorCatalog: ["*"],
        memory: "session",
      },
    });

    const result = router.route({
      tickId: 10,
      contracts: [agent],
      activeGlobalGoalIds: ["global-001"],
      worldStateSummary: {
        platforms: [{ id: "uav-01", role: "uav" }],
        targets: [{ targetId: "fire-001", targetType: "fire_source" }],
      },
      recentEvents: [
        {
          eventId: "evt-001",
          type: "target_detected",
          targetId: "fire-001",
          sourceAgentId: "uav-01",
        },
      ],
    });

    expect(result.triggers).toHaveLength(1);
    expect(result.triggers[0]).toMatchObject({
      agentId: "observer-001",
      globalGoalId: "global-001",
      eventIds: ["evt-001"],
      entityIds: ["fire-001"],
      dedupeKey: "fire-001:uav-01",
    });
    expect(result.journalEvents.map((event) => event.type)).toContain(
      "agent.event.subscription.matched",
    );

    const duplicate = router.route({
      tickId: 11,
      contracts: [agent],
      activeGlobalGoalIds: ["global-001"],
      recentEvents: [
        {
          eventId: "evt-001",
          type: "target_detected",
          targetId: "fire-001",
          sourceAgentId: "uav-01",
          targetType: "fire_source",
          sourceEntityType: "uav",
        },
      ],
    });

    expect(duplicate.triggers).toHaveLength(0);
  });

  it("debounces repeated semantic discoveries but allows later updates", () => {
    const router = new EventRouter({ enabled: true });
    const agent = createAgentContract({
      agentId: "observer-001",
      inputPolicy: {
        worldState: [],
        events: ["target_detected"],
        eventSubscriptions: [
          {
            eventTypes: ["target_detected"],
            entityTypes: ["fire_source"],
            sourceEntityTypes: [],
            targetEntityTypes: [],
            phases: [],
            priority: 50,
            debounceTicks: 5,
            dedupeKey: "targetId+sourceAgentId",
            maxBatchSize: 8,
          },
        ],
        taskGoals: "all",
        executorCatalog: ["*"],
        memory: "session",
      },
    });
    const common = {
      type: "target_detected",
      targetId: "fire-001",
      sourceAgentId: "uav-01",
      targetType: "fire_source",
    };

    expect(router.route({
      tickId: 1,
      contracts: [agent],
      activeGlobalGoalIds: ["global-001"],
      recentEvents: [{ ...common, eventId: "evt-001" }],
    }).triggers).toHaveLength(1);

    const debounced = router.route({
      tickId: 3,
      contracts: [agent],
      activeGlobalGoalIds: ["global-001"],
      recentEvents: [{ ...common, eventId: "evt-002" }],
    });
    expect(debounced.triggers).toHaveLength(0);
    expect(debounced.journalEvents).toContainEqual(expect.objectContaining({
      type: "agent.event.subscription.skipped",
      reason: "debounced",
    }));

    expect(router.route({
      tickId: 6,
      contracts: [agent],
      activeGlobalGoalIds: ["global-001"],
      recentEvents: [{ ...common, eventId: "evt-003" }],
    }).triggers).toHaveLength(1);
  });

  it("does not trigger agent runs when no active global goal exists", () => {
    const router = new EventRouter({ enabled: true });
    const agent = createAgentContract({
      inputPolicy: {
        worldState: [],
        events: ["target_detected"],
        eventSubscriptions: [
          {
            eventTypes: ["target_detected"],
            entityTypes: [],
            sourceEntityTypes: [],
            targetEntityTypes: [],
            phases: [],
            priority: 50,
            debounceTicks: 0,
            maxBatchSize: 8,
          },
        ],
        taskGoals: "all",
        executorCatalog: ["*"],
        memory: "session",
      },
    });

    const result = router.route({
      tickId: 1,
      contracts: [agent],
      activeGlobalGoalIds: [],
      recentEvents: [{ eventId: "evt-001", type: "target_detected" }],
    });

    expect(result.triggers).toHaveLength(0);
    expect(result.journalEvents).toContainEqual(expect.objectContaining({
      type: "agent.event.subscription.skipped",
      reason: "no_active_global_goal",
    }));
  });

  it("uses executorParams as target references for task-goal state events", () => {
    const router = new EventRouter({ enabled: true });
    const agent = createAgentContract({
      agentId: "coordinator-001",
      inputPolicy: {
        worldState: [],
        events: ["task_goal_state_changed"],
        eventSubscriptions: [
          {
            eventTypes: ["task_goal_state_changed"],
            entityTypes: [],
            sourceEntityTypes: [],
            targetEntityTypes: [],
            phases: [],
            priority: 50,
            debounceTicks: 0,
            dedupeKey: "targetId+taskGoalId",
            maxBatchSize: 8,
          },
        ],
        taskGoals: "all",
        executorCatalog: ["*"],
        memory: "session",
      },
    });

    const result = router.route({
      tickId: 5,
      contracts: [agent],
      activeGlobalGoalIds: ["global-001"],
      recentEvents: [
        {
          eventId: "taskgoal-state-001",
          type: "task_goal_state_changed",
          taskGoalId: "observe-fire-uav-01-fire-001",
          executorParams: {
            targetId: "fire-001",
            observedBy: "uav-01",
          },
        },
      ],
    });

    expect(result.triggers).toHaveLength(1);
    expect(result.triggers[0]).toMatchObject({
      dedupeKey: "fire-001:observe-fire-uav-01-fire-001",
      entityIds: ["observe-fire-uav-01-fire-001", "fire-001"],
    });
  });
});
