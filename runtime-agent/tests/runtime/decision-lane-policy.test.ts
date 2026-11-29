import { describe, expect, it } from "vitest";

import { decideLane } from "../../src/runtime/decision-lane-policy.js";

describe("DecisionLanePolicy", () => {
  it("keeps idle ticks on deterministic fast lane only", () => {
    const decision = decideLane({
      tickId: 1,
      simTime: 1,
      snapshotChanged: false,
      hasNewEvents: false,
      hasFailedAcks: false,
      activePlanChanged: false,
      humanRequested: false,
      elapsedSinceLastSlowMs: 60_000,
      budgetState: emptyBudget(),
      scenarioPolicy: {
        idleSlowDecision: false,
      },
    });

    expect(decision).toMatchObject({
      runFast: true,
      runSlow: false,
      runTodo: false,
      runTaskGoal: false,
      reason: "idle",
    });
  });

  it("triggers slow lane on new events and failed acks", () => {
    expect(decideLane({
      tickId: 2,
      simTime: 2,
      snapshotChanged: true,
      hasNewEvents: true,
      hasFailedAcks: false,
      activePlanChanged: false,
      humanRequested: false,
      elapsedSinceLastSlowMs: 60_000,
      budgetState: emptyBudget(),
    }).runSlow).toBe(true);

    const failed = decideLane({
      tickId: 3,
      simTime: 3,
      snapshotChanged: true,
      hasNewEvents: false,
      hasFailedAcks: true,
      activePlanChanged: false,
      humanRequested: false,
      elapsedSinceLastSlowMs: 60_000,
      budgetState: emptyBudget(),
    });
    expect(failed.runSlow).toBe(true);
    expect(failed.reason).toContain("failed_ack");
  });

  it("blocks slow/todo/task-goal when budget is exhausted", () => {
    const decision = decideLane({
      tickId: 4,
      simTime: 4,
      snapshotChanged: true,
      hasNewEvents: true,
      hasFailedAcks: false,
      activePlanChanged: false,
      humanRequested: false,
      elapsedSinceLastSlowMs: 60_000,
      budgetState: {
        ...emptyBudget(),
        llmCallsThisTick: 1,
      },
      scenarioPolicy: {
        maxLlmCallsPerTick: 1,
      },
    });

    expect(decision.runSlow).toBe(false);
    expect(decision.runTodo).toBe(false);
    expect(decision.runTaskGoal).toBe(false);
    expect(decision.reason).toContain("budget:calls_per_tick");
  });
});

function emptyBudget() {
  return {
    promptTokensThisTick: 0,
    completionTokensThisTick: 0,
    llmCallsThisTick: 0,
    promptTokensThisMinute: 0,
    llmCallsThisMinute: 0,
  };
}
