import { describe, expect, it } from "vitest";
import { TaskGoalGraph } from "../../src/runtime/task-goal-graph.js";
import type { TaskGoalPatch } from "../../src/runtime/task-goal-types.js";
import { createTaskGoal, createTaskGoalPatch } from "../helpers/taskgoal-fakes.js";

// ---------------------------------------------------------------------------
// Helpers
// ---------------------------------------------------------------------------

// eslint-disable-next-line @typescript-eslint/no-explicit-any
function createPatch(overrides: Record<string, any> = {}): TaskGoalPatch {
  if (overrides.op === "cancel") {
    return {
      op: "cancel",
      taskGoalId: overrides.taskGoalId ?? "tg-001",
      expectedRevision: overrides.expectedRevision ?? 0,
      sourceAgentRunId: overrides.sourceAgentRunId ?? "run-001",
      reason: overrides.reason ?? "Test cancel",
    };
  }
  if (overrides.op === "update") {
    return {
      op: "update",
      taskGoalId: overrides.taskGoalId ?? "tg-001",
      expectedRevision: overrides.expectedRevision ?? 0,
      changes: overrides.changes ?? { priority: 60 },
      sourceAgentRunId: overrides.sourceAgentRunId ?? "run-001",
      reason: overrides.reason ?? "Test update",
    } as TaskGoalPatch;
  }
  return {
    op: "create",
    taskGoalId: overrides.taskGoalId ?? "tg-001",
    parentGlobalGoalId: overrides.parentGlobalGoalId ?? "global-001",
    ownerAgentId: overrides.ownerAgentId ?? "agent-001",
    group: overrides.group ?? "group-alpha",
    authorityLevel: overrides.authorityLevel ?? "frontline",
    objective: overrides.objective ?? "Test objective",
    executorId: overrides.executorId ?? "exec-001",
    executorParams: overrides.executorParams ?? {},
    preconditions: overrides.preconditions ?? {},
    successCriteria: overrides.successCriteria ?? {},
    dependsOn: overrides.dependsOn ?? [],
    priority: overrides.priority ?? 50,
    trigger: overrides.trigger ?? { type: "immediate" },
    sourceAgentRunId: overrides.sourceAgentRunId ?? "run-001",
    reason: overrides.reason ?? "Test create",
  } as TaskGoalPatch;
}

describe("task-goal-graph", () => {
  it("commits a complete sealed planning batch atomically", () => {
    const graph = new TaskGoalGraph();
    const milestone = createTaskGoalPatch("create", {
      taskGoalId: "batch-1",
      kind: "milestone",
      executorId: "",
      decompositionStatus: "sealed",
      executionMode: "parallel",
      completionPolicy: "all",
      maxConcurrency: 1,
      successCriteria: { targetManifest: [{ targetId: "target-1", actionTaskGoalId: "action-1" }] },
    });
    const action = createTaskGoalPatch("create", {
      taskGoalId: "action-1",
      kind: "action",
      parentTaskGoalId: "batch-1",
      executorParams: { targetId: "target-1" },
      successCriteria: { targetId: "target-1" },
    });
    const result = graph.applyPatchSetAtomically({
      patches: [action, milestone],
      expectedRevision: 0,
      tickId: 1,
      validate: () => undefined,
    });
    expect(result.ok).toBe(true);
    expect(graph.list().map((goal) => goal.taskGoalId).sort()).toEqual(["action-1", "batch-1"]);
  });

  it("rolls back the entire planning batch when its target manifest is incomplete", () => {
    const graph = new TaskGoalGraph();
    const milestone = createTaskGoalPatch("create", {
      taskGoalId: "batch-incomplete",
      kind: "milestone",
      executorId: "",
      decompositionStatus: "sealed",
      executionMode: "parallel",
      completionPolicy: "all",
      maxConcurrency: 1,
      successCriteria: { targetManifest: [{ targetId: "target-1", actionTaskGoalId: "missing-action" }] },
    });
    const result = graph.applyPatchSetAtomically({
      patches: [milestone],
      expectedRevision: 0,
      tickId: 1,
      validate: () => undefined,
    });
    expect(result).toMatchObject({ ok: false, code: "atomic_plan_manifest_incomplete" });
    expect(graph.list()).toEqual([]);
    expect(graph.revision()).toBe(0);
  });

  it("evaluates a manifest entry through its latest same-batch retry leaf", () => {
    const graph = new TaskGoalGraph();
    graph.restore({
      revision: 3,
      goals: [
        createTaskGoal({
          taskGoalId: "batch-with-retry",
          kind: "milestone",
          state: "validating",
          executorId: "",
          completionPolicy: "all",
          decompositionStatus: "sealed",
          successCriteria: {
            targetManifest: [{ targetId: "target-r", actionTaskGoalId: "action-r-a1" }],
          },
        }),
        createTaskGoal({
          taskGoalId: "action-r-a1",
          kind: "action",
          parentTaskGoalId: "batch-with-retry",
          coordinationGroupId: "batch-with-retry",
          attemptNo: 1,
          state: "failed",
          executorParams: { targetId: "target-r" },
        }),
        createTaskGoal({
          taskGoalId: "action-r-a2",
          kind: "action",
          parentTaskGoalId: "batch-with-retry",
          coordinationGroupId: "batch-with-retry",
          supersedesTaskGoalId: "action-r-a1",
          attemptNo: 2,
          state: "succeeded",
          executorParams: { targetId: "target-r" },
        }),
      ],
    });
    expect(graph.milestoneAggregate("batch-with-retry")).toMatchObject({
      configured: true,
      satisfied: true,
      latestChildIds: ["action-r-a2"],
      succeededChildIds: ["action-r-a2"],
    });
  });
  // TG-01: Create patch
  it("TG-01: creates a TaskGoal with state validating and revision 0", () => {
    const graph = new TaskGoalGraph();
    const result = graph.applyPatch({
      patch: createPatch(),
      tickId: 1,
    });

    expect(result.ok).toBe(true);
    if (!result.ok) return;
    expect(result.taskGoal.state).toBe("validating");
    expect(result.taskGoal.revision).toBe(0);
    expect(result.taskGoal.taskGoalId).toBe("tg-001");
    expect(result.taskGoal.createdAtTick).toBe(1);
    expect(result.taskGoal.updatedAtTick).toBe(1);
    expect(result.graphRevision).toBe(1);
  });

  // TG-02: Update patch with matching revision
  it("TG-02: updates a TaskGoal when expectedRevision matches", () => {
    const graph = new TaskGoalGraph();
    graph.applyPatch({ patch: createPatch(), tickId: 1 });

    const updateResult = graph.applyPatch({
      patch: createPatch({
        op: "update",
        taskGoalId: "tg-001",
        expectedRevision: 0,
        changes: { priority: 75, objective: "Updated objective" },
      }),
      tickId: 2,
    });

    expect(updateResult.ok).toBe(true);
    if (!updateResult.ok) return;
    expect(updateResult.taskGoal.priority).toBe(75);
    expect(updateResult.taskGoal.objective).toBe("Updated objective");
    expect(updateResult.taskGoal.revision).toBe(1);
    expect(updateResult.graphRevision).toBe(2);
  });

  // TG-03: Update with revision mismatch
  it("TG-03: rejects update when expectedRevision mismatches", () => {
    const graph = new TaskGoalGraph();
    graph.applyPatch({ patch: createPatch(), tickId: 1 });

    // Revision is now 0, but we claim expectedRevision = 5
    const result = graph.applyPatch({
      patch: createPatch({
        op: "update",
        taskGoalId: "tg-001",
        expectedRevision: 5,
        changes: { priority: 60 },
      }),
      tickId: 2,
    });

    expect(result.ok).toBe(false);
    if (result.ok) return;
    expect(result.code).toBe("revision_mismatch");
  });

  // TG-04: Cancel patch
  it("TG-04: cancels a non-terminal TaskGoal", () => {
    const graph = new TaskGoalGraph();
    graph.applyPatch({ patch: createPatch(), tickId: 1 });

    // First advance to queued via markState
    graph.markState({ taskGoalId: "tg-001", from: "validating", to: "queued", tickId: 2, reason: "validated" });

    const cancelResult = graph.applyPatch({
      patch: createPatch({
        op: "cancel",
        taskGoalId: "tg-001",
        expectedRevision: 1, // After markState, revision is 1
      }),
      tickId: 3,
    });

    expect(cancelResult.ok).toBe(true);
    if (!cancelResult.ok) return;
    expect(cancelResult.taskGoal.state).toBe("cancelled");
  });

  // TG-05: Cancel a succeeded task goal
  it("TG-05: rejects cancel on succeeded TaskGoal", () => {
    const graph = new TaskGoalGraph();
    graph.applyPatch({ patch: createPatch(), tickId: 1 });
    graph.markState({ taskGoalId: "tg-001", from: "validating", to: "queued", tickId: 2, reason: "validated" });
    graph.markState({ taskGoalId: "tg-001", from: "queued", to: "assigned", tickId: 3, reason: "assigned" });
    graph.markState({ taskGoalId: "tg-001", from: "assigned", to: "executing", tickId: 4, reason: "dispatched" });
    graph.markState({ taskGoalId: "tg-001", from: "executing", to: "succeeded", tickId: 5, reason: "completed" });

    // Revision is now 4, try to cancel
    const cancelResult = graph.applyPatch({
      patch: createPatch({
        op: "cancel",
        taskGoalId: "tg-001",
        expectedRevision: 4,
      }),
      tickId: 6,
    });

    expect(cancelResult.ok).toBe(false);
    if (cancelResult.ok) return;
    expect(cancelResult.code).toBe("terminal_state");
  });

  // TG-06: Dependency missing
  it("TG-06: rejects create when dependsOn points to non-existent goal", () => {
    const graph = new TaskGoalGraph();
    const result = graph.applyPatch({
      patch: createPatch({ dependsOn: ["non-existent-tg"] }),
      tickId: 1,
    });

    expect(result.ok).toBe(false);
    if (result.ok) return;
    expect(result.code).toBe("dependency_missing");
  });

  // TG-07: Dependency cycle
  it("TG-07: rejects patch that would create a dependency cycle", () => {
    const graph = new TaskGoalGraph();

    // Create B first (needs to exist before A can depend on it)
    graph.applyPatch({
      patch: createPatch({ taskGoalId: "tg-b" }),
      tickId: 1,
    });
    // Create A depends on B
    graph.applyPatch({
      patch: createPatch({ taskGoalId: "tg-a", dependsOn: ["tg-b"] }),
      tickId: 2,
    });

    // Now update B to depend on A — this creates a cycle A->B, B->A
    const result = graph.applyPatch({
      patch: createPatch({
        op: "update",
        taskGoalId: "tg-b",
        expectedRevision: 0,
        changes: { dependsOn: ["tg-a"] },
      }),
      tickId: 3,
    });

    expect(result.ok).toBe(false);
    if (result.ok) return;
    expect(result.code).toBe("dependency_cycle");
  });

  // TG-08: Invalid state transition
  it("TG-08: rejects invalid state transition (queued -> succeeded without executing)", () => {
    const graph = new TaskGoalGraph();
    graph.applyPatch({ patch: createPatch(), tickId: 1 });
    graph.markState({ taskGoalId: "tg-001", from: "validating", to: "queued", tickId: 2, reason: "validated" });

    const result = graph.markState({
      taskGoalId: "tg-001",
      from: "queued",
      to: "succeeded",
      tickId: 3,
      reason: "skip executing",
    });

    expect(result.ok).toBe(false);
    if (result.ok) return;
    expect(result.code).toBe("invalid_state_transition");
  });

  it("allows a replacement to repair missing batch membership on a legacy orphan action", () => {
    const graph = new TaskGoalGraph();
    expect(graph.applyPatch({
      patch: {
        ...createPatch({
        taskGoalId: "clearance-b2-parallel",
        executorId: "",
        }),
        kind: "milestone",
        coordinationGroupId: "clearance-b2",
        decompositionStatus: "sealed",
        executionMode: "parallel",
        maxConcurrency: 3,
        completionPolicy: "all",
      } as TaskGoalPatch,
      tickId: 1,
    }).ok).toBe(true);
    expect(graph.applyPatch({
      patch: {
        ...createPatch({
        taskGoalId: "strike-target-b2-a1",
        executorParams: { targetId: "target-b2" },
        successCriteria: { targetId: "target-b2" },
        }),
        kind: "action",
        attemptNo: 1,
      } as TaskGoalPatch,
      tickId: 2,
    }).ok).toBe(true);

    const replacement = graph.applyPatch({
      patch: {
        ...createPatch({
        taskGoalId: "strike-target-b2-a2",
        executorParams: { targetId: "target-b2" },
        successCriteria: { targetId: "target-b2" },
        }),
        kind: "action",
        parentTaskGoalId: "clearance-b2-parallel",
        coordinationGroupId: "clearance-b2",
        supersedesTaskGoalId: "strike-target-b2-a1",
        attemptNo: 2,
      } as TaskGoalPatch,
      tickId: 3,
      allowSealedParentExpansion: true,
    });

    expect(replacement.ok).toBe(true);
    if (!replacement.ok) return;
    expect(replacement.taskGoal).toMatchObject({
      parentTaskGoalId: "clearance-b2-parallel",
      coordinationGroupId: "clearance-b2",
      supersedesTaskGoalId: "strike-target-b2-a1",
    });
  });

  it("keeps lineage when an exhausted action starts a new recovery batch", () => {
    const graph = new TaskGoalGraph();
    graph.restore({
      revision: 1,
      goals: [
        createTaskGoal({
          taskGoalId: "clearance-b4",
          parentGlobalGoalId: "mission",
          kind: "milestone",
          state: "cancelled",
          executorId: "",
          coordinationGroupId: "clearance-group-b4",
          decompositionStatus: "sealed",
          executionMode: "parallel",
          completionPolicy: "all",
        }),
        createTaskGoal({
          taskGoalId: "strike-target-a3",
          parentGlobalGoalId: "mission",
          kind: "action",
          state: "cancelled",
          parentTaskGoalId: "clearance-b4",
          coordinationGroupId: "clearance-group-b4",
          executorParams: { targetId: "target-a" },
          successCriteria: { targetId: "target-a" },
          attemptNo: 3,
        }),
      ],
    });
    expect(graph.applyPatch({
      patch: createTaskGoalPatch("create", {
        taskGoalId: "clearance-b7",
        parentGlobalGoalId: "mission",
        kind: "milestone",
        executorId: "",
        coordinationGroupId: "clearance-group-b7",
        decompositionStatus: "sealed",
        executionMode: "parallel",
        completionPolicy: "all",
      }),
      tickId: 20,
    }).ok).toBe(true);

    const recovery = graph.applyPatch({
      patch: createTaskGoalPatch("create", {
        taskGoalId: "strike-target-recovery-b7-a1",
        parentGlobalGoalId: "mission",
        kind: "action",
        parentTaskGoalId: "clearance-b7",
        coordinationGroupId: "clearance-group-b7",
        supersedesTaskGoalId: "strike-target-a3",
        attemptNo: 1,
        executorParams: { targetId: "target-a" },
        successCriteria: { targetId: "target-a" },
      }),
      tickId: 21,
      allowSealedParentExpansion: true,
    });

    expect(recovery.ok).toBe(true);
    if (!recovery.ok) return;
    expect(recovery.taskGoal).toMatchObject({
      parentTaskGoalId: "clearance-b7",
      coordinationGroupId: "clearance-group-b7",
      supersedesTaskGoalId: "strike-target-a3",
      attemptNo: 1,
    });
  });

  // TG-09: List filter
  it("TG-09: list() filters by state, ownerAgentId, and group", () => {
    const graph = new TaskGoalGraph();
    graph.applyPatch({
      patch: createPatch({ taskGoalId: "tg-001", ownerAgentId: "agent-a", group: "group-alpha" }),
      tickId: 1,
    });
    graph.applyPatch({
      patch: createPatch({ taskGoalId: "tg-002", ownerAgentId: "agent-b", group: "group-alpha" }),
      tickId: 2,
    });
    graph.applyPatch({
      patch: createPatch({ taskGoalId: "tg-003", ownerAgentId: "agent-a", group: "group-beta" }),
      tickId: 3,
    });

    // Filter by owner
    const byOwner = graph.list({ ownerAgentId: "agent-a" });
    expect(byOwner.length).toBe(2);
    expect(byOwner.map((g) => g.taskGoalId).sort()).toEqual(["tg-001", "tg-003"]);

    // Filter by group
    const byGroup = graph.list({ group: "group-alpha" });
    expect(byGroup.length).toBe(2);
    expect(byGroup.map((g) => g.taskGoalId).sort()).toEqual(["tg-001", "tg-002"]);

    // Filter by state
    const byState = graph.list({ state: ["validating"] });
    expect(byState.length).toBe(3);
  });

  // TG-10: Revision increments on successful changes only
  it("TG-10: graph revision only increments on successful changes", () => {
    const graph = new TaskGoalGraph();
    expect(graph.revision()).toBe(0);

    // Successful create
    const r1 = graph.applyPatch({ patch: createPatch(), tickId: 1 });
    expect(r1.ok && r1.graphRevision).toBe(1);

    // Failed create (duplicate)
    const r2 = graph.applyPatch({ patch: createPatch(), tickId: 2 });
    expect(!r2.ok && r2.graphRevision).toBe(1); // unchanged

    // Failed update (revision mismatch)
    const r3 = graph.applyPatch({
      patch: createPatch({ op: "update", taskGoalId: "tg-001", expectedRevision: 99, changes: { priority: 60 } }),
      tickId: 3,
    });
    expect(!r3.ok && r3.graphRevision).toBe(1); // unchanged
  });

  // Duplicate TaskGoal
  it("rejects creating a duplicate TaskGoal", () => {
    const graph = new TaskGoalGraph();
    graph.applyPatch({ patch: createPatch(), tickId: 1 });

    const result = graph.applyPatch({ patch: createPatch(), tickId: 2 });
    expect(result.ok).toBe(false);
    if (result.ok) return;
    expect(result.code).toBe("duplicate_task_goal");
  });

  // get() nonexistent
  it("get() returns undefined for nonexistent goal", () => {
    const graph = new TaskGoalGraph();
    expect(graph.get("nonexistent")).toBeUndefined();
  });

  // markState with wrong from state
  it("markState rejects when from state mismatches", () => {
    const graph = new TaskGoalGraph();
    graph.applyPatch({ patch: createPatch(), tickId: 1 }); // state: validating

    const result = graph.markState({
      taskGoalId: "tg-001",
      from: "queued",
      to: "assigned",
      tickId: 2,
      reason: "wrong",
    });

    expect(result.ok).toBe(false);
    if (result.ok) return;
    expect(result.code).toBe("state_mismatch");
  });

  it("does not allow a milestone to enter the executable state machine", () => {
    const graph = new TaskGoalGraph();
    const milestone = {
      ...createPatch(),
      kind: "milestone" as const,
      contribution: "suppression_window",
      decompositionStatus: "sealed" as const,
      executorId: "",
    } as TaskGoalPatch;
    expect(graph.applyPatch({ patch: milestone, tickId: 1 }).ok).toBe(true);

    const result = graph.markState({
      taskGoalId: "tg-001",
      from: "validating",
      to: "queued",
      tickId: 2,
      reason: "generic TODO synchronization",
    });

    expect(result).toMatchObject({ ok: false, code: "milestone_runtime_owned" });
    expect(graph.get("tg-001")?.state).toBe("validating");
  });

  // Full happy path: create -> validate -> queue -> assign -> execute -> succeed
  it("full lifecycle from create to succeeded", () => {
    const graph = new TaskGoalGraph();

    // Create
    const r1 = graph.applyPatch({ patch: createPatch(), tickId: 1 });
    expect(r1.ok).toBe(true);
    if (!r1.ok) throw new Error("unexpected failure");
    expect(r1.taskGoal.state).toBe("validating");

    // Validate -> queued
    const r2 = graph.markState({ taskGoalId: "tg-001", from: "validating", to: "queued", tickId: 2, reason: "validated" });
    expect(r2.ok).toBe(true);
    if (!r2.ok) throw new Error("unexpected failure");

    // Queue -> assigned
    const r3 = graph.markState({ taskGoalId: "tg-001", from: "queued", to: "assigned", tickId: 3, reason: "assigned" });
    expect(r3.ok).toBe(true);

    // Assigned -> executing
    const r4 = graph.markState({ taskGoalId: "tg-001", from: "assigned", to: "executing", tickId: 4, reason: "dispatched" });
    expect(r4.ok).toBe(true);

    // Executing -> succeeded
    const r5 = graph.markState({ taskGoalId: "tg-001", from: "executing", to: "succeeded", tickId: 5, reason: "done" });
    expect(r5.ok).toBe(true);
    if (!r5.ok) throw new Error("unexpected failure");
    expect(r5.taskGoal.state).toBe("succeeded");

    // Can still get it (terminal)
    const tg = graph.get("tg-001");
    expect(tg).toBeDefined();
    expect(tg!.state).toBe("succeeded");

    // Cannot update terminal
    const r6 = graph.applyPatch({
      patch: createPatch({ op: "update", taskGoalId: "tg-001", expectedRevision: 4, changes: { priority: 99 } }),
      tickId: 6,
    });
    expect(r6.ok).toBe(false);
  });

  // failed -> replanning -> queued lifecycle
  it("failed -> replanning -> queued lifecycle works", () => {
    const graph = new TaskGoalGraph();
    graph.applyPatch({ patch: createPatch(), tickId: 1 });
    graph.markState({ taskGoalId: "tg-001", from: "validating", to: "queued", tickId: 2, reason: "ok" });
    graph.markState({ taskGoalId: "tg-001", from: "queued", to: "assigned", tickId: 3, reason: "ok" });
    graph.markState({ taskGoalId: "tg-001", from: "assigned", to: "executing", tickId: 4, reason: "ok" });
    graph.markState({ taskGoalId: "tg-001", from: "executing", to: "failed", tickId: 5, reason: "command rejected" });

    const tg = graph.get("tg-001");
    expect(tg!.state).toBe("failed");

    // Failed -> replanning
    const r1 = graph.markState({ taskGoalId: "tg-001", from: "failed", to: "replanning", tickId: 6, reason: "replan" });
    expect(r1.ok).toBe(true);

    // Replanning -> queued
    const r2 = graph.markState({ taskGoalId: "tg-001", from: "replanning", to: "queued", tickId: 7, reason: "re-validated" });
    expect(r2.ok).toBe(true);
    if (!r2.ok) throw new Error("unexpected failure");
    expect(r2.taskGoal.state).toBe("queued");
  });

  // Cancel from failed state
  it("can cancel from failed state", () => {
    const graph = new TaskGoalGraph();
    graph.applyPatch({ patch: createPatch(), tickId: 1 });
    graph.markState({ taskGoalId: "tg-001", from: "validating", to: "queued", tickId: 2, reason: "ok" });
    graph.markState({ taskGoalId: "tg-001", from: "queued", to: "assigned", tickId: 3, reason: "ok" });
    graph.markState({ taskGoalId: "tg-001", from: "assigned", to: "executing", tickId: 4, reason: "ok" });
    graph.markState({ taskGoalId: "tg-001", from: "executing", to: "failed", tickId: 5, reason: "timeout" });

    // Failed is NOT terminal, so cancel should work
    // But need correct expectedRevision after all markStates: created(0) -> validating(1) -> queued(2) -> assigned(3) -> executing(4) -> failed(5)
    const result = graph.applyPatch({
      patch: createPatch({ op: "cancel", taskGoalId: "tg-001", expectedRevision: 4 }),
      tickId: 6,
    });
    expect(result.ok).toBe(true);
    if (!result.ok) return;
    expect(result.taskGoal.state).toBe("cancelled");
  });
});
