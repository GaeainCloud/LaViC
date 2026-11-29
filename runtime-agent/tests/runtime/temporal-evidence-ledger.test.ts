import { describe, expect, it } from "vitest";

import { CommandLedger, type EngineFeedback } from "../../src/runtime/command-ledger.js";
import {
  TemporalEvidenceLedger,
  type TemporalEvidenceLedgerState,
} from "../../src/runtime/temporal-evidence-ledger.js";
import { createTaskGoal } from "../helpers/taskgoal-fakes.js";

function acceptedCommand(taskGoalId = "tg-observe") {
  const ledger = new CommandLedger();
  const created = ledger.createPlanned({
    commandId: "cmd-observe",
    tickId: 1,
    plan: {
      dispatchPlanId: "plan-observe",
      taskGoalId,
      executorId: "exec-observer",
      actionKeyword: "observe",
      targetRefs: ["target-001"],
      resourceSelectors: ["observer-001"],
      params: {},
      riskLevel: "low",
      approvalRequired: false,
      semanticKey: `${taskGoalId}:observe`,
    },
  });
  return ledger.recordAck(
    created.entry.commandId,
    { status: "accepted", rawStatus: "APPLIED" },
    2,
  )!;
}

function taskGoal(overrides: Record<string, unknown> = {}) {
  return createTaskGoal({
    taskGoalId: "tg-observe",
    createdAtTick: 1,
    executorParams: {
      observer: { id: "observer-001" },
      targetId: "target-001",
    },
    preconditions: { eventIds: ["trigger-001"] },
    successCriteria: {
      temporalEvidence: {
        ruleId: "sustained-observation",
        eventTypes: ["target_updated"],
        sourceParam: "observer.id",
        targetParam: "targetId",
        sourceFields: ["sourceAgentId"],
        targetFields: ["targetId"],
        after: "command_accepted",
        excludePreconditionEventIds: true,
        locationRequired: true,
        minValidEvents: 2,
        minDistinctTicks: 2,
        maxGapTicks: 3,
        maxLocationJumpMeters: 300,
      },
    },
    ...overrides,
  });
}

function feedback(input: {
  id: string;
  evidenceTick: number;
  receivedAtTick?: number;
  sourceId?: string;
  targetId?: string;
  lon?: number;
  lat?: number;
}): EngineFeedback {
  return {
    feedbackId: input.id,
    type: "target_updated",
    receivedAtTick: input.receivedAtTick ?? input.evidenceTick,
    payload: {
      eventId: input.id,
      type: "target_updated",
      tickId: input.evidenceTick,
      sourceAgentId: input.sourceId ?? "observer-001",
      targetId: input.targetId ?? "target-001",
      location: {
        lon: input.lon ?? 119.9,
        lat: input.lat ?? 30.7,
      },
    },
  };
}

describe("TemporalEvidenceLedger", () => {
  it("TEL-01/TEL-02: requires valid evidence from two distinct simulation ticks", () => {
    const ledger = new TemporalEvidenceLedger();
    const command = acceptedCommand();
    const first = feedback({ id: "evt-10", evidenceTick: 10, receivedAtTick: 3 });
    const collecting = ledger.observe({
      taskGoal: taskGoal(),
      command,
      feedback: [first],
      tickId: 3,
    });
    const satisfied = ledger.observe({
      taskGoal: taskGoal(),
      command,
      feedback: [first, feedback({ id: "evt-11", evidenceTick: 11, receivedAtTick: 4 })],
      tickId: 4,
    });

    expect(collecting.satisfied).toBe(false);
    expect(collecting.state).toMatchObject({ validEventCount: 1, distinctEvidenceTicks: [10] });
    expect(satisfied.satisfied).toBe(true);
    expect(satisfied.evidenceRefs).toEqual(["evt-10", "evt-11"]);
  });

  it("TEL-03/TEL-04: same-tick and repeated feedback cannot fake sustained evidence", () => {
    const ledger = new TemporalEvidenceLedger();
    const command = acceptedCommand();
    const first = feedback({ id: "evt-a", evidenceTick: 10, receivedAtTick: 3 });
    const second = feedback({ id: "evt-b", evidenceTick: 10, receivedAtTick: 3 });
    const initial = ledger.observe({ taskGoal: taskGoal(), command, feedback: [first, second], tickId: 3 });
    const repeated = ledger.observe({ taskGoal: taskGoal(), command, feedback: [first, second], tickId: 4 });

    expect(initial.satisfied).toBe(false);
    expect(initial.state).toMatchObject({ validEventCount: 2, distinctEvidenceTicks: [10] });
    expect(repeated.state?.validEventCount).toBe(2);
    expect(repeated.changed).toBe(false);
  });

  it("TEL-05/TEL-06/TEL-08: rejects wrong bindings and Null Island coordinates", () => {
    const ledger = new TemporalEvidenceLedger();
    const observation = ledger.observe({
      taskGoal: taskGoal(),
      command: acceptedCommand(),
      feedback: [
        feedback({ id: "wrong-source", evidenceTick: 10, receivedAtTick: 3, sourceId: "observer-002" }),
        feedback({ id: "wrong-target", evidenceTick: 11, receivedAtTick: 3, targetId: "target-002" }),
        feedback({ id: "null-island", evidenceTick: 12, receivedAtTick: 3, lon: 0.00003, lat: 0 }),
      ],
      tickId: 3,
    });

    expect(observation.satisfied).toBe(false);
    expect(observation.state?.validEventCount).toBe(0);
  });

  it("TEL-07: excludes the TaskGoal trigger event after command acceptance", () => {
    const ledger = new TemporalEvidenceLedger();
    const observation = ledger.observe({
      taskGoal: taskGoal(),
      command: acceptedCommand(),
      feedback: [feedback({ id: "trigger-001", evidenceTick: 10, receivedAtTick: 3 })],
      tickId: 3,
    });

    expect(observation.state?.validEventCount).toBe(0);
  });

  it("TEL-09: resets the active window after an implausible location jump", () => {
    const ledger = new TemporalEvidenceLedger();
    const command = acceptedCommand();
    const first = feedback({ id: "evt-near", evidenceTick: 10, receivedAtTick: 3 });
    ledger.observe({ taskGoal: taskGoal(), command, feedback: [first], tickId: 3 });
    const jumped = ledger.observe({
      taskGoal: taskGoal(),
      command,
      feedback: [first, feedback({
        id: "evt-far",
        evidenceTick: 11,
        receivedAtTick: 4,
        lon: 120.9,
        lat: 31.7,
      })],
      tickId: 4,
    });

    expect(jumped.satisfied).toBe(false);
    expect(jumped.state).toMatchObject({
      validEventCount: 1,
      distinctEvidenceTicks: [11],
      resetCount: 1,
      lastResetReason: expect.stringContaining("location jump"),
    });
  });

  it("TEL-10: resets a collecting window after the runtime tick gap expires", () => {
    const ledger = new TemporalEvidenceLedger();
    const command = acceptedCommand();
    const first = feedback({ id: "evt-first", evidenceTick: 10, receivedAtTick: 3 });
    ledger.observe({ taskGoal: taskGoal(), command, feedback: [first], tickId: 3 });
    const expired = ledger.observe({ taskGoal: taskGoal(), command, feedback: [first], tickId: 7 });

    expect(expired.state).toMatchObject({ validEventCount: 0, resetCount: 1 });
    expect(expired.state?.lastResetReason).toContain("runtime tick");
  });

  it("TEL-11: missing source binding remains pending with an explicit reason", () => {
    const observation = new TemporalEvidenceLedger().observe({
      taskGoal: taskGoal({ executorParams: { targetId: "target-001" } }),
      command: acceptedCommand(),
      feedback: [],
      tickId: 3,
    });

    expect(observation.configured).toBe(true);
    expect(observation.satisfied).toBe(false);
    expect(observation.reason).toContain("observer.id");
  });

  it("TEL-23/TEL-24/TEL-25: restores the latest journal state and continues without duplication", () => {
    const firstLedger = new TemporalEvidenceLedger();
    const command = acceptedCommand();
    const firstEvent = feedback({ id: "evt-restored", evidenceTick: 10, receivedAtTick: 3 });
    const first = firstLedger.observe({ taskGoal: taskGoal(), command, feedback: [firstEvent], tickId: 3 });
    const older = { ...first.state!, version: 0, validEventCount: 0 } satisfies TemporalEvidenceLedgerState;

    const restored = new TemporalEvidenceLedger();
    restored.restoreFromJournal([
      { type: "temporal_evidence.updated", state: older },
      { type: "temporal_evidence.updated", state: first.state! },
    ]);
    const continued = restored.observe({
      taskGoal: taskGoal(),
      command,
      feedback: [firstEvent, feedback({ id: "evt-next", evidenceTick: 11, receivedAtTick: 4 })],
      tickId: 4,
    });

    expect(continued.satisfied).toBe(true);
    expect(continued.state?.validEventCount).toBe(2);
    expect(continued.evidenceRefs).toEqual(["evt-restored", "evt-next"]);
  });
});
