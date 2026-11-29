import { describe, expect, it } from "vitest";
import { PermissionArbiter } from "../../src/runtime/permission-arbiter.js";
import type { PermissionContext } from "../../src/runtime/permission-arbiter.js";
import type { AgentContract } from "../../src/agents/agent-contract.js";
import type { TaskGoal, TaskGoalPatch } from "../../src/runtime/task-goal-types.js";
import type { ExecutorCatalogEntry } from "../../src/runtime/executor-catalog.js";

// ---------------------------------------------------------------------------
// Helpers
// ---------------------------------------------------------------------------

function makeContract(overrides: Partial<AgentContract> = {}): AgentContract {
  return {
    agentId: overrides.agentId ?? "agent-001",
    authorityLevel: overrides.authorityLevel ?? "frontline",
    group: overrides.group ?? "group-alpha",
    missionScope: overrides.missionScope ?? ["air_strike", "target_engagement"],
    inputPolicy: overrides.inputPolicy ?? {
      worldState: [],
      events: [],
      taskGoals: "own",
      executorCatalog: [],
      memory: "session",
    },
    outputPolicy: overrides.outputPolicy ?? ["task_goal.create", "task_goal.update", "task_goal.cancel"],
    canUpdate: overrides.canUpdate ?? { ownTaskGoals: true, groupTaskGoals: false, allTaskGoals: false },
    requiresReviewFor: overrides.requiresReviewFor ?? [],
    failureStrategy: overrides.failureStrategy ?? ["replan", "escalate"],
    memoryScope: overrides.memoryScope ?? "session",
    sourceFile: overrides.sourceFile ?? "/fake/agent.md",
    sourceHash: overrides.sourceHash ?? "abc123",
    promptBody: overrides.promptBody ?? "Test agent body.",
  } as AgentContract;
}

function makeContext(overrides: Partial<PermissionContext> = {}): PermissionContext {
  return {
    agentRunId: overrides.agentRunId ?? "run-001",
    worldSnapshotHash: overrides.worldSnapshotHash ?? "snap-hash-001",
    taskGoalGraphRevision: overrides.taskGoalGraphRevision ?? 0,
    executorCatalogVersion: overrides.executorCatalogVersion ?? "cat-v1",
    catalogExecutor: overrides.catalogExecutor,
  };
}

function makeGoal(overrides: Partial<TaskGoal> = {}): TaskGoal {
  return {
    taskGoalId: overrides.taskGoalId ?? "tg-001",
    parentGlobalGoalId: overrides.parentGlobalGoalId ?? "global-001",
    ownerAgentId: overrides.ownerAgentId ?? "agent-001",
    group: overrides.group ?? "group-alpha",
    authorityLevel: overrides.authorityLevel ?? "frontline",
    state: overrides.state ?? "validating",
    objective: overrides.objective ?? "Test objective",
    executorId: overrides.executorId ?? "exec-001",
    executorParams: overrides.executorParams ?? {},
    preconditions: overrides.preconditions ?? {},
    successCriteria: overrides.successCriteria ?? {},
    dependsOn: overrides.dependsOn ?? [],
    priority: overrides.priority ?? 50,
    trigger: overrides.trigger ?? { type: "immediate" },
    createdAtTick: overrides.createdAtTick ?? 1,
    updatedAtTick: overrides.updatedAtTick ?? 1,
    sourceAgentRunId: overrides.sourceAgentRunId ?? "run-001",
    revision: overrides.revision ?? 0,
  };
}

// eslint-disable-next-line @typescript-eslint/no-explicit-any
function createPatch(overrides: Record<string, any> = {}): TaskGoalPatch {
  if (overrides.op === "update") {
    return {
      op: "update",
      taskGoalId: overrides.taskGoalId ?? "tg-001",
      expectedRevision: overrides.expectedRevision ?? 0,
      changes: overrides.changes ?? { priority: 60, objective: "Updated" },
      sourceAgentRunId: overrides.sourceAgentRunId ?? "run-001",
      reason: overrides.reason ?? "Test update",
    } as TaskGoalPatch;
  }
  if (overrides.op === "cancel") {
    return {
      op: "cancel",
      taskGoalId: overrides.taskGoalId ?? "tg-001",
      expectedRevision: overrides.expectedRevision ?? 0,
      sourceAgentRunId: overrides.sourceAgentRunId ?? "run-001",
      reason: overrides.reason ?? "Test cancel",
    };
  }
  return {
    op: "create",
    taskGoalId: overrides.taskGoalId ?? "tg-001",
    parentGlobalGoalId: overrides.parentGlobalGoalId ?? "global-001",
    kind: overrides.kind,
    coordinationGroupId: overrides.coordinationGroupId,
    executionMode: overrides.executionMode,
    maxConcurrency: overrides.maxConcurrency,
    completionPolicy: overrides.completionPolicy,
    contribution: overrides.contribution,
    decompositionStatus: overrides.decompositionStatus,
    ownerAgentId: overrides.ownerAgentId ?? "agent-001",
    group: overrides.group ?? "group-alpha",
    authorityLevel: overrides.authorityLevel ?? "frontline",
    objective: overrides.objective ?? "Execute air strike",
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

describe("permission-arbiter", () => {
  const arbiter = new PermissionArbiter();

  // PA-01: outputPolicy doesn't include create
  it("PA-01: rejects when outputPolicy lacks the operation", () => {
    const agent = makeContract({ outputPolicy: ["task_goal.update"] }); // no create
    const patch = createPatch(); // create operation
    const ctx = makeContext();

    const decision = arbiter.evaluate(agent, patch, undefined, ctx);
    expect(decision.status).toBe("rejected");
  });

  // PA-02: Frontline create own
  it("PA-02: allows frontline to create their own TaskGoal", () => {
    const agent = makeContract({
      agentId: "agent-001",
      authorityLevel: "frontline",
    });
    const patch = createPatch({ ownerAgentId: "agent-001", objective: "air strike on target" });
    const ctx = makeContext();

    const decision = arbiter.evaluate(agent, patch, undefined, ctx);
    expect(decision.status).toBe("allowed");
  });

  // PA-03: Frontline update other owner's goal
  it("PA-03: redirects frontline updating another owner's TaskGoal", () => {
    const agent = makeContract({
      agentId: "agent-002",
      authorityLevel: "frontline",
      group: "group-alpha",
    });
    const goal = makeGoal({ ownerAgentId: "agent-001", group: "group-alpha" });
    const patch = createPatch({ op: "update", taskGoalId: "tg-001" });

    const decision = arbiter.evaluate(agent, patch, goal, makeContext());
    // frontline can't update other owner's goal, should redirect to coordinator
    expect(decision.status === "redirect" || decision.status === "rejected").toBe(true);
  });

  // PA-04: Coordinator update same group
  it("PA-04: allows coordinator to update same group TaskGoal", () => {
    const agent = makeContract({
      agentId: "coord-001",
      authorityLevel: "coordinator",
      group: "group-alpha",
      canUpdate: { ownTaskGoals: true, groupTaskGoals: true, allTaskGoals: false },
    });
    const goal = makeGoal({ ownerAgentId: "agent-001", group: "group-alpha" });
    const patch = createPatch({ op: "update", taskGoalId: "tg-001" });

    const decision = arbiter.evaluate(agent, patch, goal, makeContext());
    expect(decision.status).toBe("allowed");
  });

  it("rejects a coordinator cross-owner update when group updates are disabled without requesting human approval", () => {
    const agent = makeContract({
      agentId: "red-runtime-staff",
      authorityLevel: "coordinator",
      group: "red_decision",
      canUpdate: { ownTaskGoals: true, groupTaskGoals: false, allTaskGoals: false },
      requiresReviewFor: [],
    });
    const goal = makeGoal({
      taskGoalId: "suppression-window",
      ownerAgentId: "red-simulation-commander",
      group: "red_decision",
      kind: "milestone",
      executorId: "",
    });
    const patch = createPatch({
      op: "update",
      taskGoalId: "suppression-window",
      changes: {
        objective: "重复的压制窗口提案",
        successCriteria: {
          stageGate: {
            type: "target_effect",
            targetId: "radar-01",
            sourceAgentId: "ew-uav-01",
            acceptedEffects: ["scan_inactive"],
          },
        },
      },
    });

    const decision = arbiter.evaluate(agent, patch, goal, makeContext());
    expect(decision.status).toBe("rejected");
    expect(decision.status).not.toBe("human_required");
  });

  // PA-05: Coordinator update cross group
  it("PA-05: redirects coordinator updating cross-group TaskGoal", () => {
    const agent = makeContract({
      agentId: "coord-001",
      authorityLevel: "coordinator",
      group: "group-alpha",
      canUpdate: { ownTaskGoals: true, groupTaskGoals: true, allTaskGoals: false },
    });
    const goal = makeGoal({ ownerAgentId: "agent-003", group: "group-beta" });
    const patch = createPatch({ op: "update", taskGoalId: "tg-001" });

    const decision = arbiter.evaluate(agent, patch, goal, makeContext());
    expect(decision.status).toBe("redirect");
    if (decision.status !== "redirect") return;
    expect(decision.requiredAuthority).toBe("supervisor");
  });

  // PA-06: Supervisor update cross group
  it("PA-06: allows supervisor to update cross-group TaskGoal", () => {
    const agent = makeContract({
      agentId: "super-001",
      authorityLevel: "supervisor",
      canUpdate: { ownTaskGoals: true, groupTaskGoals: true, allTaskGoals: true },
    });
    const goal = makeGoal({ ownerAgentId: "agent-003", group: "group-beta" });
    const patch = createPatch({ op: "update", taskGoalId: "tg-001" });

    const decision = arbiter.evaluate(agent, patch, goal, makeContext());
    expect(decision.status).toBe("allowed");
  });

  // PA-07: High-risk executor triggers human_required
  it("PA-07: high-risk executor triggers human_required", () => {
    const agent = makeContract({
      agentId: "agent-001",
      authorityLevel: "frontline",
      requiresReviewFor: ["high_risk_executor"],
    });
    const patch = createPatch({ executorId: "fire-weapon-exec" });
    const highRiskCatalog: ExecutorCatalogEntry = {
      executorId: "fire-weapon-exec",
      engineAction: "FIRE",
      instanceSelector: {},
      paramSchema: {},
      availability: "available",
      riskLevel: "high",
      resourceBindingPolicy: "none",
      cliSchemaVersion: "1.0.0",
      catalogVersion: "v1",
      updatedAtTick: 0,
    };
    const ctx = makeContext({ catalogExecutor: highRiskCatalog });

    const decision = arbiter.evaluate(agent, patch, undefined, ctx);
    expect(decision.status).toBe("human_required");
    if (decision.status !== "human_required") return;
    expect(decision.taskPayload).toBeDefined();
    expect(decision.taskPayload.approvalType).toBe("high_risk_executor");
  });

  // PA-08: Out of scope objective
  it("PA-08: out of scope objective triggers human_required", () => {
    const agent = makeContract({
      agentId: "agent-001",
      missionScope: ["reconnaissance"],
    });
    const patch = createPatch({ objective: "launch nuclear strike" });
    const ctx = makeContext();

    const decision = arbiter.evaluate(agent, patch, undefined, ctx);
    expect(decision.status).toBe("human_required");
  });

  it("allows an owned concrete action without natural-language scope matching", () => {
    const agent = makeContract({
      agentId: "red-execution-operator",
      group: "red_decision",
      missionScope: ["火控节点", "协同打击"],
    });
    const patch = createPatch({
      ownerAgentId: agent.agentId,
      group: agent.group,
      kind: "action",
      objective: "使用反辐射导弹摧毁已确认火控雷达",
      executorId: "exec.agent.yj91.launch",
    });
    const executor: ExecutorCatalogEntry = {
      executorId: "exec.agent.yj91.launch",
      engineAction: "launch",
      instanceSelector: { instanceId: "yj91" },
      paramSchema: {},
      availability: "available",
      riskLevel: "low",
      resourceBindingPolicy: "executor_instance",
      cliSchemaVersion: "1.0.0",
      catalogVersion: "v1",
      updatedAtTick: 0,
    };

    expect(arbiter.evaluate(agent, patch, undefined, makeContext({ catalogExecutor: executor })))
      .toEqual({ status: "allowed" });
  });

  it("allows an owned structured milestone without literal mission-scope wording", () => {
    const agent = makeContract({
      agentId: "red-commander",
      authorityLevel: "supervisor",
      group: "red_decision",
      missionScope: ["电子对抗"],
    });
    const patch = createPatch({
      kind: "milestone",
      contribution: "suppression_window",
      ownerAgentId: "red-commander",
      group: "red_decision",
      objective: "判定压制窗口",
      executorId: "",
      successCriteria: {
        stageGate: {
          type: "target_effect",
          targetId: "radar-01",
          sourceAgentId: "ew-uav-01",
          eventTypes: ["target_updated"],
        },
      },
    });

    expect(arbiter.evaluate(agent, patch, undefined, makeContext())).toEqual({ status: "allowed" });
  });

  it("allows an owned sealed coordination milestone without human scope review", () => {
    const agent = makeContract({
      agentId: "red-execution-operator",
      authorityLevel: "frontline",
      group: "red_decision",
      missionScope: ["具体实例打击"],
    });
    const patch = createPatch({
      kind: "milestone",
      ownerAgentId: agent.agentId,
      group: agent.group,
      objective: "并行清除批次6",
      executorId: "",
      coordinationGroupId: "clearance-b6",
      executionMode: "parallel",
      maxConcurrency: 3,
      completionPolicy: "all",
      decompositionStatus: "sealed",
      successCriteria: {},
    });

    expect(arbiter.evaluate(agent, patch, undefined, makeContext())).toEqual({ status: "allowed" });
  });

  it("does not structurally authorize an open or unbounded coordination milestone", () => {
    const agent = makeContract({
      agentId: "red-execution-operator",
      group: "red_decision",
      missionScope: ["具体实例打击"],
    });
    const patch = createPatch({
      kind: "milestone",
      ownerAgentId: agent.agentId,
      group: agent.group,
      objective: "unrelated aggregate",
      executorId: "",
      coordinationGroupId: "open-clearance",
      executionMode: "parallel",
      completionPolicy: "all",
      decompositionStatus: "open",
      successCriteria: {},
    });

    expect(arbiter.evaluate(agent, patch, undefined, makeContext()).status).toBe("human_required");
  });

  it("allows same-group create when missionScope includes the group", () => {
    const agent = makeContract({
      agentId: "coordinator-001",
      authorityLevel: "coordinator",
      group: "emergency_response",
      missionScope: ["emergency_response", "resource_coordinator"],
    });
    const patch = createPatch({
      ownerAgentId: "coordinator-001",
      group: "emergency_response",
      objective: "Assign airtanker-04 and fire-bomb-05 to suppress fire-source-001",
    });
    const ctx = makeContext();

    const decision = arbiter.evaluate(agent, patch, undefined, ctx);
    expect(decision.status).toBe("allowed");
  });

  // PA-09: Stale context (placeholder)
  it("PA-09: allows operations with non-stale context", () => {
    const agent = makeContract({ authorityLevel: "frontline" });
    const patch = createPatch();
    const ctx = makeContext();

    const decision = arbiter.evaluate(agent, patch, undefined, ctx);
    expect(decision.status).toBe("allowed");
  });

  // PA-10: Payload completeness
  it("PA-10: human_required payload contains all required replay fields", () => {
    const agent = makeContract({
      agentId: "test-agent",
      authorityLevel: "frontline",
      requiresReviewFor: ["high_risk_executor"],
    });
    const patch = createPatch({ executorId: "risky-exec" });
    const highRiskCatalog: ExecutorCatalogEntry = {
      executorId: "risky-exec",
      engineAction: "FIRE",
      instanceSelector: {},
      paramSchema: {},
      availability: "available",
      riskLevel: "high",
      resourceBindingPolicy: "none",
      cliSchemaVersion: "1.0.0",
      catalogVersion: "v1",
      updatedAtTick: 0,
    };
    const ctx = makeContext({
      agentRunId: "run-abc",
      worldSnapshotHash: "snap-xyz",
      taskGoalGraphRevision: 42,
      executorCatalogVersion: "cat-v2",
      catalogExecutor: highRiskCatalog,
    });

    const decision = arbiter.evaluate(agent, patch, undefined, ctx);
    expect(decision.status).toBe("human_required");
    if (decision.status !== "human_required") return;

    const payload = decision.taskPayload;
    expect(payload.agentRunId).toBe("run-abc");
    expect(payload.requestingAgentId).toBe("test-agent");
    expect(payload.worldSnapshotHash).toBe("snap-xyz");
    expect(payload.taskGoalGraphRevision).toBe(42);
    expect(payload.executorCatalogVersion).toBe("cat-v2");
    expect(payload.agentContractHash).toBe("abc123");
    expect(payload.options).toContain("approve");
    expect(payload.options).toContain("reject");
    expect(payload.options).toContain("redirect_to_supervisor");
    expect(payload.options).toContain("request_replan");
  });

  // Additional: Frontline cancel own
  it("allows frontline to cancel own TaskGoal", () => {
    const agent = makeContract({ agentId: "agent-001", authorityLevel: "frontline" });
    const goal = makeGoal({ ownerAgentId: "agent-001" });
    const patch = createPatch({ op: "cancel", taskGoalId: "tg-001" });

    const decision = arbiter.evaluate(agent, patch, goal, makeContext());
    expect(decision.status).toBe("allowed");
  });

  // Coordinator can cancel other owner's group goal
  it("allows coordinator to cancel group member's TaskGoal", () => {
    const agent = makeContract({
      agentId: "coord-001",
      authorityLevel: "coordinator",
      group: "group-alpha",
      canUpdate: { ownTaskGoals: true, groupTaskGoals: true, allTaskGoals: false },
    });
    const goal = makeGoal({ ownerAgentId: "agent-001", group: "group-alpha" });
    const patch = createPatch({ op: "cancel", taskGoalId: "tg-001" });

    const decision = arbiter.evaluate(agent, patch, goal, makeContext());
    expect(decision.status).toBe("allowed");
  });

  // Wildcard mission scope
  it("allows create when missionScope includes wildcard *", () => {
    const agent = makeContract({ missionScope: ["*"] });
    const patch = createPatch({ objective: "anything goes" });
    const ctx = makeContext();

    const decision = arbiter.evaluate(agent, patch, undefined, ctx);
    expect(decision.status).toBe("allowed");
  });
});
