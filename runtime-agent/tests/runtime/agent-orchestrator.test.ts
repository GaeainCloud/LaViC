import { describe, expect, it } from "vitest";
import {
  AgentOrchestrator,
  type AgentOrchestratorConfig,
} from "../../src/runtime/agent-orchestrator.js";
import { AgentLoopRunner } from "../../src/agents/agent-loop-runner.js";
import type { AgentLoopLlmProvider } from "../../src/agents/agent-loop-runner.js";
import { TaskGoalGraph } from "../../src/runtime/task-goal-graph.js";
import { ExecutorCatalogStore } from "../../src/runtime/executor-catalog.js";
import { PermissionArbiter } from "../../src/runtime/permission-arbiter.js";
import { TaskGoalValidator } from "../../src/runtime/task-goal-validator.js";
import { SessionJournal } from "../../src/runtime/session-journal.js";
import { InMemoryApprovalTaskClient } from "../../src/runtime/approval-task-client.js";
import {
  FakeAgentLoopLlmProvider,
  createAgentContract,
  createTaskGoal,
  createTaskGoalPatch,
  createExecutorCatalogEntry,
} from "../helpers/taskgoal-fakes.js";
import type { EventPlanningTrigger } from "../../src/runtime/event-router.js";

// ---------------------------------------------------------------------------
// Helpers
// ---------------------------------------------------------------------------

function makeOrchestrator(overrides: Partial<AgentOrchestratorConfig> = {}): AgentOrchestrator {
  const catalog = new ExecutorCatalogStore();
  // Pre-populate with test executors
  catalog.loadFromResponse({
    catalogVersion: "test-v1",
    generatedAt: "2026-01-01T00:00:00Z",
    recordSig: "sig-test",
    executors: [
      createExecutorCatalogEntry({ executorId: "exec-001", riskLevel: "low" }),
      createExecutorCatalogEntry({ executorId: "exec-high-risk", riskLevel: "high" }),
    ],
  }, 0);

  return new AgentOrchestrator({
    contracts: [],
    catalog,
    graph: new TaskGoalGraph(),
    journal: new SessionJournal(),
    arbiter: new PermissionArbiter(),
    validator: new TaskGoalValidator(catalog),
    approvalClient: new InMemoryApprovalTaskClient(),
    loopRunner: new AgentLoopRunner(new FakeAgentLoopLlmProvider()),
    mode: "shadow",
    ...overrides,
  });
}

class DeferredAgentLoopLlmProvider implements AgentLoopLlmProvider {
  calls = 0;
  #resolve?: (value: { raw: string }) => void;
  #response = new Promise<{ raw: string }>((resolve) => {
    this.#resolve = resolve;
  });

  async generate(): Promise<{ raw: string }> {
    this.calls += 1;
    return this.#response;
  }

  resolve(raw = FakeAgentLoopLlmProvider.emptyPatchesResponse): void {
    this.#resolve?.({ raw });
  }
}

describe("agent-orchestrator", () => {
  it("revalidates and commits a compiled plan after an unrelated graph revision change", () => {
    const frontline = createAgentContract({
      agentId: "red-execution-operator",
      authorityLevel: "frontline",
      missionScope: ["*"],
      outputPolicy: ["task_goal.create"],
    });
    const orchestrator = makeOrchestrator({ contracts: [frontline] });
    const milestone = createTaskGoalPatch("create", {
      taskGoalId: "compiled-batch",
      parentGlobalGoalId: "mission-red",
      kind: "milestone",
      executorId: "",
      decompositionStatus: "sealed",
      executionMode: "parallel",
      completionPolicy: "all",
      maxConcurrency: 1,
      ownerAgentId: frontline.agentId,
      successCriteria: { targetManifest: [{ targetId: "target-1", actionTaskGoalId: "compiled-action" }] },
    });
    const action = createTaskGoalPatch("create", {
      taskGoalId: "compiled-action",
      parentGlobalGoalId: "mission-red",
      kind: "action",
      parentTaskGoalId: "compiled-batch",
      ownerAgentId: frontline.agentId,
      executorId: "exec-001",
      executorParams: { targetId: "target-1" },
      successCriteria: { targetId: "target-1" },
    });
    const planningRevision = orchestrator.config.graph.revision();
    orchestrator.config.graph.applyPatch({
      patch: createTaskGoalPatch("create", { taskGoalId: "concurrent-change" }),
      tickId: 1,
    });
    const patches = [milestone, action];
    orchestrator.submitPatches(frontline, {
      agentRunId: "run-stale-plan",
      agentId: frontline.agentId,
      authorityLevel: frontline.authorityLevel,
      trigger: { type: "global_goal", id: "mission-red" },
      input: {
        worldSnapshotHash: "snapshot-before-change",
        taskGoalGraphRevision: planningRevision,
        executorCatalogVersion: "test-v1",
        agentContractHash: frontline.sourceHash,
      },
      output: {
        patches,
        notes: [],
        planning: {
          mode: "candidate_plan",
          status: "compiled",
          planningSnapshotId: "planning-1",
          planId: "plan-1",
          decision: "create_batch",
          targetCandidateCount: 1,
          executorCandidateCount: 1,
          assignmentCount: 1,
          compiledPatchCount: 2,
        },
      },
      status: "completed",
      startedAt: new Date().toISOString(),
    }, patches, {
      agentRunId: "run-stale-plan",
      globalGoalId: "mission-red",
      worldSnapshotHash: "snapshot-after-change",
      taskGoalGraphRevision: orchestrator.config.graph.revision(),
      executorCatalogVersion: "test-v1",
      tickId: 2,
    });

    expect(orchestrator.config.graph.get("compiled-batch")).toBeDefined();
    expect(orchestrator.config.graph.get("compiled-action")).toBeDefined();
    expect(orchestrator.config.journal.events()).toContainEqual(expect.objectContaining({
      type: "plan.commit.succeeded",
      agentRunId: "run-stale-plan",
      reconciled: true,
    }));
  });

  it("commits an atomic batch and exposes an explicitly required action approval", () => {
    const frontline = createAgentContract({
      agentId: "reviewed-execution-operator",
      authorityLevel: "frontline",
      missionScope: ["*"],
      outputPolicy: ["task_goal.create"],
      requiresReviewFor: ["high_risk_executor"],
    });
    const orchestrator = makeOrchestrator({ contracts: [frontline] });
    const milestone = createTaskGoalPatch("create", {
      taskGoalId: "reviewed-batch",
      parentGlobalGoalId: "mission-reviewed",
      kind: "milestone",
      executorId: "",
      decompositionStatus: "sealed",
      executionMode: "parallel",
      completionPolicy: "all",
      maxConcurrency: 1,
      ownerAgentId: frontline.agentId,
      successCriteria: {
        targetManifest: [{ targetId: "target-reviewed", actionTaskGoalId: "reviewed-action" }],
      },
    });
    const action = createTaskGoalPatch("create", {
      taskGoalId: "reviewed-action",
      parentGlobalGoalId: "mission-reviewed",
      kind: "action",
      parentTaskGoalId: "reviewed-batch",
      ownerAgentId: frontline.agentId,
      executorId: "exec-high-risk",
      executorParams: { targetId: "target-reviewed" },
      successCriteria: { targetId: "target-reviewed" },
    });
    const patches = [milestone, action];
    const run = {
      agentRunId: "run-reviewed-plan",
      agentId: frontline.agentId,
      authorityLevel: frontline.authorityLevel,
      trigger: { type: "global_goal" as const, id: "mission-reviewed" },
      input: {
        worldSnapshotHash: "snapshot-reviewed",
        taskGoalGraphRevision: 0,
        executorCatalogVersion: "test-v1",
        agentContractHash: frontline.sourceHash,
      },
      output: {
        patches,
        notes: [],
        planning: {
          mode: "candidate_plan" as const,
          status: "compiled" as const,
          planningSnapshotId: "planning-reviewed",
          planId: "plan-reviewed",
          decision: "create_batch",
          targetCandidateCount: 1,
          executorCandidateCount: 1,
          assignmentCount: 1,
          compiledPatchCount: 2,
        },
      },
      status: "completed" as const,
      startedAt: new Date().toISOString(),
    };

    orchestrator.submitPatches(frontline, run, patches, {
      agentRunId: run.agentRunId,
      globalGoalId: "mission-reviewed",
      worldSnapshotHash: "snapshot-reviewed",
      taskGoalGraphRevision: 0,
      executorCatalogVersion: "test-v1",
      tickId: 1,
    });

    expect(orchestrator.config.graph.get("reviewed-batch")?.state).toBe("validating");
    expect(orchestrator.config.graph.get("reviewed-action")?.state).toBe("waiting_approval");
    expect(orchestrator.approvalFor("reviewed-action")?.status).toBe("pending");
    expect(orchestrator.config.journal.events()).toContainEqual(expect.objectContaining({
      type: "plan.commit.succeeded",
      agentRunId: run.agentRunId,
    }));
  });

  // OR-01: Global goal triggers AgentRun
  it("OR-01: onGlobalGoalCreated triggers supervisor and coordinator runs", () => {
    const supervisor = createAgentContract({
      agentId: "super-001",
      authorityLevel: "supervisor",
      missionScope: ["air_strike"],
      inputPolicy: {
        worldState: [],
        events: [],
        taskGoals: "all",
        executorCatalog: ["*"],
        memory: "session",
      },
    });
    const coordinator = createAgentContract({
      agentId: "coord-001",
      authorityLevel: "coordinator",
      group: "group-alpha",
      missionScope: ["air_strike"],
      inputPolicy: {
        worldState: [],
        events: [],
        taskGoals: "group",
        executorCatalog: ["*"],
        memory: "session",
      },
    });

    const orchestrator = makeOrchestrator({ contracts: [supervisor, coordinator] });
    orchestrator.onGlobalGoalCreated("global-001");

    // Events should be logged: both supervisor and coordinator runs started
    const events = orchestrator.config.journal.events();
    const startedEvents = events.filter((e) => e.type === "agent.run.started");
    expect(startedEvents.length).toBeGreaterThanOrEqual(1);
  });

  it("does not warn when a milestone author intentionally has no executor scope", () => {
    const auditEntries: Array<Record<string, unknown>> = [];
    const coordinator = createAgentContract({
      agentId: "coord-empty-executors",
      authorityLevel: "coordinator",
      group: "group-alpha",
      outputPolicy: ["task_goal.create", "task_goal.update"],
      inputPolicy: {
        worldState: [],
        events: [],
        taskGoals: "group",
        executorCatalog: [],
        memory: "session",
      },
    });
    const orchestrator = makeOrchestrator({
      contracts: [coordinator],
      audit: {
        async write(entry: Record<string, unknown>) {
          auditEntries.push(entry);
        },
      },
    });

    orchestrator.onGlobalGoalCreated("global-empty-executors");

    expect(auditEntries.some(entry => entry.type === "agent.executor_catalog.empty")).toBe(false);
  });

  // OR-02: Failed task goal triggers owner replan
  it("OR-02: onTaskGoalFailed triggers owner agent run", () => {
    const frontline = createAgentContract({
      agentId: "agent-001",
      authorityLevel: "frontline",
      group: "group-alpha",
    });

    const orchestrator = makeOrchestrator({ contracts: [frontline] });
    const failedGoal = createTaskGoal({
      taskGoalId: "tg-001",
      ownerAgentId: "agent-001",
      state: "failed",
    });

    orchestrator.onTaskGoalFailed(failedGoal);

    const events = orchestrator.config.journal.events();
    const startedEvents = events.filter((e) => e.type === "agent.run.started");
    // Should have triggered a run for the owner agent
    expect(startedEvents.length).toBeGreaterThanOrEqual(1);
  });

  it("requires a material executor change before a replanned TaskGoal re-enters validation", () => {
    const frontline = createAgentContract({
      agentId: "agent-001",
      authorityLevel: "frontline",
      group: "group-alpha",
      missionScope: ["*"],
      outputPolicy: ["task_goal.create", "task_goal.update"],
    });
    const orchestrator = makeOrchestrator({ contracts: [frontline] });
    orchestrator.config.graph.applyPatch({
      tickId: 1,
      patch: createTaskGoalPatch("create", {
        taskGoalId: "tg-replan",
        ownerAgentId: "agent-001",
        executorId: "exec-001",
        executorParams: { targetId: "target-001", heading: 90 },
      }),
    });
    for (const [from, to] of [
      ["validating", "validated"],
      ["validated", "dispatch_planned"],
      ["dispatch_planned", "ready_to_dispatch"],
      ["ready_to_dispatch", "waiting_engine_ack"],
      ["waiting_engine_ack", "waiting_engine_feedback"],
      ["waiting_engine_feedback", "feedback_received"],
      ["feedback_received", "outcome_evaluated"],
      ["outcome_evaluated", "replan_required"],
    ] as const) {
      expect(orchestrator.config.graph.markState({
        taskGoalId: "tg-replan",
        from,
        to,
        tickId: 2,
        reason: "prepare replanning test",
      }).ok).toBe(true);
    }

    const submit = (patch: ReturnType<typeof createTaskGoalPatch>, runId: string) => {
      orchestrator.submitPatches(frontline, {
        agentRunId: runId,
        agentId: frontline.agentId,
        authorityLevel: frontline.authorityLevel,
        trigger: { type: "task_goal_failed", id: "tg-replan" },
        input: {
          worldSnapshotHash: "snap-replan",
          taskGoalGraphRevision: orchestrator.config.graph.revision(),
          executorCatalogVersion: "test-v1",
          agentContractHash: frontline.sourceHash,
        },
        output: { patches: [patch], notes: [] },
        status: "completed",
        startedAt: new Date().toISOString(),
      }, [patch], {
        agentRunId: runId,
        worldSnapshotHash: "snap-replan",
        taskGoalGraphRevision: orchestrator.config.graph.revision(),
        executorCatalogVersion: "test-v1",
        tickId: 3,
      });
    };

    const beforeNoop = orchestrator.config.graph.get("tg-replan")!;
    submit(createTaskGoalPatch("update", {
      taskGoalId: beforeNoop.taskGoalId,
      expectedRevision: beforeNoop.revision,
      changes: { priority: beforeNoop.priority + 1 },
    }), "run-replan-noop");

    expect(orchestrator.config.graph.get("tg-replan")?.state).toBe("replan_required");
    expect(orchestrator.config.journal.events()).toContainEqual(expect.objectContaining({
      type: "task_goal.patch.apply_failed",
      code: "replan_no_material_change",
    }));

    const beforeMaterial = orchestrator.config.graph.get("tg-replan")!;
    submit(createTaskGoalPatch("update", {
      taskGoalId: beforeMaterial.taskGoalId,
      expectedRevision: beforeMaterial.revision,
      changes: {
        executorParams: { targetId: "target-001", heading: 119 },
      },
    }), "run-replan-material");

    expect(orchestrator.config.graph.get("tg-replan")).toMatchObject({
      state: "validating",
      executorParams: { targetId: "target-001", heading: 119 },
    });
  });

  // OR-04: Redirect flow
  it("OR-04: submitPatches generates correct journal events", () => {
    const frontline = createAgentContract({
      agentId: "agent-001",
      authorityLevel: "frontline",
      group: "group-alpha",
      missionScope: ["*"],
      outputPolicy: ["task_goal.create", "task_goal.update"],
    });

    const orchestrator = makeOrchestrator({ contracts: [frontline] });

    const patches = [
      createTaskGoalPatch("create", {
        taskGoalId: "tg-new",
        executorId: "exec-001",
        ownerAgentId: "agent-001",
        objective: "air strike mission",
      }),
    ];

    orchestrator.submitPatches(
      frontline,
      {
        agentRunId: "run-001",
        agentId: "agent-001",
        authorityLevel: "frontline",
        trigger: { type: "global_goal", id: "global-001" },
        input: {
          worldSnapshotHash: "snap-001",
          taskGoalGraphRevision: 0,
          executorCatalogVersion: "test-v1",
          agentContractHash: "abc123",
        },
        output: { patches, notes: [] },
        status: "completed",
        startedAt: new Date().toISOString(),
      },
      patches,
      {
        agentRunId: "run-001",
        worldSnapshotHash: "snap-001",
        taskGoalGraphRevision: 0,
        executorCatalogVersion: "test-v1",
      },
    );

    // Check journal events
    const events = orchestrator.config.journal.events();
    const proposedEvents = events.filter((e) => e.type === "task_goal.patch.proposed");
    const permissionEvents = events.filter((e) => e.type === "task_goal.patch.permission_decided");
    const stateChangeEvents = events.filter((e) => e.type === "task_goal.state.changed");

    expect(proposedEvents.length).toBeGreaterThanOrEqual(1);
    expect(permissionEvents.length).toBeGreaterThanOrEqual(1);
    // State change may happen if permission is allowed
    if (stateChangeEvents.length > 0) {
      expect(stateChangeEvents[0].type).toBe("task_goal.state.changed");
    }
  });

  it("keeps an owner milestone active when another same-group agent cannot update it", () => {
    const staff = createAgentContract({
      agentId: "red-runtime-staff",
      authorityLevel: "coordinator",
      group: "red_decision",
      missionScope: ["*"],
      outputPolicy: ["task_goal.create", "task_goal.update"],
      canUpdate: { ownTaskGoals: true, groupTaskGoals: false, allTaskGoals: false },
      requiresReviewFor: [],
    });
    const orchestrator = makeOrchestrator({ contracts: [staff] });
    const created = orchestrator.config.graph.applyPatch({
      tickId: 18,
      patch: createTaskGoalPatch("create", {
        taskGoalId: "suppression-window",
        kind: "milestone",
        contribution: "suppression_window",
        decompositionStatus: "sealed",
        ownerAgentId: "red-simulation-commander",
        authorityLevel: "supervisor",
        group: "red_decision",
        executorId: "",
        executorParams: {},
        successCriteria: {
          stageGate: {
            type: "target_effect",
            targetId: "radar-01",
            sourceAgentId: "ew-uav-01",
            acceptedEffects: ["scan_inactive"],
          },
        },
      }),
    });
    expect(created.ok).toBe(true);
    const duplicateUpdate = createTaskGoalPatch("update", {
      taskGoalId: "suppression-window",
      expectedRevision: 0,
      changes: { objective: "参谋重复提出压制窗口" },
    });

    orchestrator.submitPatches(staff, {
      agentRunId: "run-staff-18",
      agentId: staff.agentId,
      authorityLevel: staff.authorityLevel,
      trigger: { type: "global_goal", id: "global-001" },
      input: {
        worldSnapshotHash: "snap-18",
        taskGoalGraphRevision: orchestrator.config.graph.revision(),
        executorCatalogVersion: "test-v1",
        agentContractHash: staff.sourceHash,
      },
      output: { patches: [duplicateUpdate], notes: [] },
      status: "completed",
      startedAt: new Date().toISOString(),
    }, [duplicateUpdate], {
      agentRunId: "run-staff-18",
      worldSnapshotHash: "snap-18",
      taskGoalGraphRevision: orchestrator.config.graph.revision(),
      executorCatalogVersion: "test-v1",
      tickId: 18,
    });

    expect(orchestrator.config.graph.get("suppression-window")).toMatchObject({
      state: "validating",
      ownerAgentId: "red-simulation-commander",
      objective: expect.not.stringContaining("参谋重复"),
    });
    expect(orchestrator.approvalFor("suppression-window")).toBeUndefined();
    expect(orchestrator.config.journal.events()).toContainEqual(expect.objectContaining({
      type: "task_goal.patch.permission_decided",
      decision: expect.objectContaining({ status: "rejected" }),
    }));
    expect(orchestrator.config.journal.events().some((event) =>
      event.type === "approval.task.created"
    )).toBe(false);
  });

  // OR-05: human_required flow creates approval task
  it("OR-05: human_required creates a visible approval and approve resumes the TaskGoal", async () => {
    const frontline = createAgentContract({
      agentId: "agent-001",
      authorityLevel: "frontline",
      requiresReviewFor: ["high_risk_executor"],
    });

    const orchestrator = makeOrchestrator({ contracts: [frontline] });

    const patches = [
      createTaskGoalPatch("create", {
        taskGoalId: "tg-risky",
        executorId: "exec-high-risk",
        ownerAgentId: "agent-001",
        objective: "high risk mission",
      }),
    ];

    orchestrator.submitPatches(
      frontline,
      {
        agentRunId: "run-001",
        agentId: "agent-001",
        authorityLevel: "frontline",
        trigger: { type: "global_goal", id: "global-001" },
        input: {
          worldSnapshotHash: "snap-001",
          taskGoalGraphRevision: 0,
          executorCatalogVersion: "test-v1",
          agentContractHash: "abc123",
        },
        output: { patches, notes: [] },
        status: "completed",
        startedAt: new Date().toISOString(),
      },
      patches,
      {
        agentRunId: "run-001",
        worldSnapshotHash: "snap-001",
        taskGoalGraphRevision: 0,
        executorCatalogVersion: "test-v1",
      },
    );

    expect(orchestrator.config.graph.get("tg-risky")?.state).toBe("waiting_approval");
    expect(orchestrator.approvalFor("tg-risky")).toMatchObject({
      taskGoalId: "tg-risky",
      status: "pending",
      approvalType: "high_risk_executor",
    });

    // Let async approval task creation settle.
    await new Promise((resolve) => setTimeout(resolve, 50));

    await orchestrator.resolveTaskGoalApproval({
      taskGoalId: "tg-risky",
      decision: "approve",
      decidedBy: "operator-001",
      tickId: 2,
    });

    expect(orchestrator.config.graph.get("tg-risky")?.state).toBe("validated");
    expect(orchestrator.approvalFor("tg-risky")).toMatchObject({
      status: "approved",
      decidedBy: "operator-001",
    });

    for (const [from, to] of [
      ["validated", "dispatch_planned"],
      ["dispatch_planned", "ready_to_dispatch"],
      ["ready_to_dispatch", "waiting_engine_ack"],
      ["waiting_engine_ack", "manual_required"],
    ] as const) {
      expect(orchestrator.config.graph.markState({
        taskGoalId: "tg-risky",
        from,
        to,
        tickId: 3,
        reason: "test execution lifecycle",
      }).ok).toBe(true);
    }
    orchestrator.requestTaskGoalApproval({
      taskGoal: orchestrator.config.graph.get("tg-risky")!,
      tickId: 4,
      reason: "execution feedback timed out",
      approvalType: "conflict_unresolved",
    });
    expect(orchestrator.config.graph.get("tg-risky")?.state).toBe("waiting_approval");
    expect(orchestrator.approvalFor("tg-risky")).toMatchObject({
      status: "pending",
      approvalType: "conflict_unresolved",
      reason: "execution feedback timed out",
    });
    await orchestrator.resolveTaskGoalApproval({
      taskGoalId: "tg-risky",
      decision: "approve",
      decidedBy: "operator-001",
      tickId: 5,
    });
    expect(orchestrator.config.graph.get("tg-risky")?.state).toBe("replan_required");

    const events = orchestrator.config.journal.events();
    const permissionEvents = events.filter((e) => e.type === "task_goal.patch.permission_decided");
    expect(permissionEvents[0]).toMatchObject({
      type: "task_goal.patch.permission_decided",
      decision: { status: "human_required" },
    });
    expect(events.some((event) => event.type === "approval.task.created")).toBe(true);
    expect(events.some((event) => event.type === "approval.task.resolved")).toBe(true);
  });

  it("rejects a newly proposed approval TaskGoal by cancelling it", async () => {
    const frontline = createAgentContract({
      agentId: "agent-001",
      authorityLevel: "frontline",
      requiresReviewFor: ["high_risk_executor"],
    });
    const orchestrator = makeOrchestrator({ contracts: [frontline] });
    const patch = createTaskGoalPatch("create", {
      taskGoalId: "tg-rejected",
      executorId: "exec-high-risk",
      ownerAgentId: "agent-001",
    });

    orchestrator.submitPatches(frontline, {
      agentRunId: "run-reject",
      agentId: "agent-001",
      authorityLevel: "frontline",
      trigger: { type: "global_goal", id: "global-001" },
      input: {
        worldSnapshotHash: "snap-001",
        taskGoalGraphRevision: 0,
        executorCatalogVersion: "test-v1",
        agentContractHash: "abc123",
      },
      output: { patches: [patch], notes: [] },
      status: "completed",
      startedAt: new Date().toISOString(),
    }, [patch], {
      agentRunId: "run-reject",
      worldSnapshotHash: "snap-001",
      taskGoalGraphRevision: 0,
      executorCatalogVersion: "test-v1",
    });

    await orchestrator.resolveTaskGoalApproval({
      taskGoalId: "tg-rejected",
      decision: "reject",
      decidedBy: "operator-001",
      reason: "do not execute",
      tickId: 2,
    });

    expect(orchestrator.config.graph.get("tg-rejected")?.state).toBe("cancelled");
    expect(orchestrator.approvalFor("tg-rejected")).toMatchObject({
      status: "rejected",
      decisionReason: "do not execute",
    });
  });

  it("keeps an unresolved approval pending without cancelling the TaskGoal", async () => {
    const orchestrator = makeOrchestrator();
    const created = orchestrator.config.graph.applyPatch({
      patch: createTaskGoalPatch("create", {
        taskGoalId: "tg-pending-approval",
        executorId: "exec-explicit-approval",
      }),
      tickId: 1,
    });
    expect(created.ok).toBe(true);
    expect(orchestrator.config.graph.markState({
      taskGoalId: "tg-pending-approval",
      from: "validating",
      to: "validated",
      tickId: 1,
      reason: "test setup",
    }).ok).toBe(true);

    orchestrator.requestTaskGoalApproval({
      taskGoal: orchestrator.config.graph.get("tg-pending-approval")!,
      tickId: 2,
      reason: "executor contract explicitly requires approval",
    });
    await new Promise((resolve) => setTimeout(resolve, 20));
    const approval = orchestrator.approvalFor("tg-pending-approval")!;
    expect(approval.taskId).toBeTruthy();

    await orchestrator.onApprovalReturned(approval.taskId!);

    expect(orchestrator.config.graph.get("tg-pending-approval")?.state).toBe("waiting_approval");
    expect(orchestrator.approvalFor("tg-pending-approval")?.status).toBe("pending");
  });

  it("converts duplicate create patches into TaskGoal updates", () => {
    const frontline = createAgentContract({
      agentId: "agent-001",
      authorityLevel: "frontline",
      group: "group-alpha",
      missionScope: ["*"],
      outputPolicy: ["task_goal.create", "task_goal.update"],
    });

    const orchestrator = makeOrchestrator({ contracts: [frontline] });
    const firstPatch = createTaskGoalPatch("create", {
      taskGoalId: "tg-repeat",
      executorId: "exec-001",
      ownerAgentId: "agent-001",
      group: "group-alpha",
      objective: "Observe target",
      priority: 50,
    });
    const secondPatch = createTaskGoalPatch("create", {
      taskGoalId: "tg-repeat",
      executorId: "exec-001",
      ownerAgentId: "agent-001",
      group: "group-alpha",
      objective: "Observe target at updated location",
      priority: 70,
    });
    const runRecord = {
      agentRunId: "run-001",
      agentId: "agent-001",
      authorityLevel: "frontline" as const,
      trigger: { type: "world_event" as const, id: "event-run-001", globalGoalId: "global-001" },
      input: {
        worldSnapshotHash: "snap-001",
        taskGoalGraphRevision: 0,
        executorCatalogVersion: "test-v1",
        agentContractHash: "abc123",
      },
      output: { patches: [firstPatch], notes: [] },
      status: "completed" as const,
      startedAt: new Date().toISOString(),
    };

    orchestrator.submitPatches(frontline, runRecord, [firstPatch], {
      agentRunId: "run-001",
      worldSnapshotHash: "snap-001",
      taskGoalGraphRevision: 0,
      executorCatalogVersion: "test-v1",
    });
    orchestrator.submitPatches(frontline, {
      ...runRecord,
      agentRunId: "run-002",
      output: { patches: [secondPatch], notes: [] },
    }, [secondPatch], {
      agentRunId: "run-002",
      worldSnapshotHash: "snap-002",
      taskGoalGraphRevision: orchestrator.config.graph.revision(),
      executorCatalogVersion: "test-v1",
    });

    const goal = orchestrator.config.graph.get("tg-repeat");
    expect(goal?.objective).toBe("Observe target at updated location");
    expect(goal?.priority).toBe(70);
    expect(goal?.revision).toBe(1);
    expect(orchestrator.config.journal.events()
      .filter((event) => event.type === "task_goal.patch.apply_failed")).toHaveLength(0);
  });

  it("normalizes waypoint executor params before accepting TaskGoals", () => {
    const catalog = new ExecutorCatalogStore();
    catalog.loadFromResponse({
      catalogVersion: "test-runtime-actions",
      generatedAt: "2026-01-01T00:00:00Z",
      recordSig: "sig-test",
      executors: [
        createExecutorCatalogEntry({
          executorId: "runtime-action:uav-01:NewHeading",
          engineAction: "NewHeading",
          instanceSelector: { instanceId: "uav-01" },
          resourceBindingPolicy: "executor_instance",
          paramSchema: {},
        }),
      ],
    }, 0);
    const frontline = createAgentContract({
      agentId: "uav-fire-scene-observer",
      authorityLevel: "frontline",
      group: "emergency_response",
      missionScope: ["*"],
      outputPolicy: ["task_goal.create", "task_goal.update"],
    });
    const orchestrator = makeOrchestrator({
      contracts: [frontline],
      catalog,
      validator: new TaskGoalValidator(catalog),
    });
    const patch = createTaskGoalPatch("create", {
      taskGoalId: "observe-fire-uav-01-fire-source-002",
      executorId: "runtime-action:uav-01:NewHeading",
      ownerAgentId: "uav-fire-scene-observer",
      group: "emergency_response",
      objective: "Keep UAV uav-01 observing fire source fire-source-002",
      executorParams: {
        action: "NewHeading",
        fireSourceId: "fire-source-002",
        observedBy: "uav-01",
        params: {
          params: [
            {
              longitude: "119.875",
              latitude: "30.6928",
              altitude: "200",
            },
          ],
        },
      },
    });

    orchestrator.submitPatches(frontline, {
      agentRunId: "run-params-001",
      agentId: "uav-fire-scene-observer",
      authorityLevel: "frontline",
      trigger: { type: "world_event", id: "event-fire-002", globalGoalId: "global-001" },
      input: {
        worldSnapshotHash: "snap-001",
        taskGoalGraphRevision: 0,
        executorCatalogVersion: "test-runtime-actions",
        agentContractHash: "abc123",
      },
      output: { patches: [patch], notes: [] },
      status: "completed",
      startedAt: new Date().toISOString(),
    }, [patch], {
      agentRunId: "run-params-001",
      worldSnapshotHash: "snap-001",
      taskGoalGraphRevision: 0,
      executorCatalogVersion: "test-runtime-actions",
    });

    const goal = orchestrator.config.graph.get("observe-fire-uav-01-fire-source-002");
    expect(goal?.executorParams).toMatchObject({
      action: "NewHeading",
      targetId: "fire-source-002",
      fireSourceId: "fire-source-002",
      observedBy: "uav-01",
      params: [{ lon: 119.875, lat: 30.6928, hgt: 200 }],
    });
    expect(goal?.executorParams).not.toHaveProperty("waypoints");
    expect(goal?.executorParams).not.toHaveProperty("waypoint");
    expect(goal?.executorParams).not.toHaveProperty("targetLocation");
    expect(orchestrator.config.journal.events()
      .filter((event) => event.type === "task_goal.patch.validation_failed")).toHaveLength(0);
  });

  it("coalesces same-agent triggers while an earlier run is still in flight", async () => {
    const llm = new DeferredAgentLoopLlmProvider();
    const auditEntries: Array<Record<string, unknown>> = [];
    const agent = createAgentContract({
      agentId: "uav-fire-scene-observer",
      authorityLevel: "frontline",
      group: "emergency_response",
      inputPolicy: {
        worldState: [],
        events: ["target_updated"],
        taskGoals: "all",
        executorCatalog: ["*"],
        memory: "session",
      },
    });
    const orchestrator = makeOrchestrator({
      contracts: [agent],
      loopRunner: new AgentLoopRunner(llm),
      audit: {
        async write(entry: Record<string, unknown>) {
          auditEntries.push(entry);
        },
      },
    });

    orchestrator.onEventPlanningTrigger(eventTrigger("trigger-1"), {
      tickId: 10,
      worldSnapshotHash: "snap-010",
    });
    orchestrator.onEventPlanningTrigger(eventTrigger("trigger-2"), {
      tickId: 11,
      worldSnapshotHash: "snap-011",
    });
    orchestrator.onEventPlanningTrigger(eventTrigger("trigger-3"), {
      tickId: 14,
      worldSnapshotHash: "snap-014",
    });

    expect(llm.calls).toBe(1);
    expect(orchestrator.config.journal.events()
      .filter((event) => event.type === "agent.run.started")).toHaveLength(1);
    const coalesced = orchestrator.config.journal.events()
      .filter((event) => event.type === "agent.run.coalesced");
    expect(coalesced).toHaveLength(2);
    expect(coalesced[0]).toMatchObject({
      type: "agent.run.coalesced",
      agentId: "uav-fire-scene-observer",
      reason: "agent_in_flight",
      tickId: 11,
      pendingRunKey: "uav-fire-scene-observer:world_event:trigger-2",
      coalescedCount: 1,
    });
    expect(coalesced[1]).toMatchObject({
      type: "agent.run.coalesced",
      agentId: "uav-fire-scene-observer",
      reason: "agent_in_flight",
      tickId: 14,
      pendingRunKey: "uav-fire-scene-observer:world_event:trigger-3",
      replacedRunKey: "uav-fire-scene-observer:world_event:trigger-2",
      coalescedCount: 2,
    });
    expect(auditEntries).toHaveLength(2);
    expect(auditEntries[0]).toMatchObject({
      kind: "task_goal_agent_loop",
      type: "agent.run.coalesced",
      agentId: "uav-fire-scene-observer",
      reason: "agent_in_flight",
      tickId: 11,
    });
    expect(auditEntries[1]).toMatchObject({
      kind: "task_goal_agent_loop",
      type: "agent.run.coalesced",
      agentId: "uav-fire-scene-observer",
      reason: "agent_in_flight",
      tickId: 14,
      replacedRunKey: "uav-fire-scene-observer:world_event:trigger-2",
    });

    llm.resolve();
    await new Promise((resolve) => setTimeout(resolve, 0));
    await new Promise((resolve) => setTimeout(resolve, 0));

    expect(llm.calls).toBe(2);
    const pendingStarted = orchestrator.config.journal.events()
      .filter((event) => event.type === "agent.run.pending_started");
    expect(pendingStarted).toHaveLength(1);
    expect(pendingStarted[0]).toMatchObject({
      type: "agent.run.pending_started",
      agentId: "uav-fire-scene-observer",
      tickId: 14,
      pendingRunKey: "uav-fire-scene-observer:world_event:trigger-3",
      coalescedCount: 2,
    });
    const started = orchestrator.config.journal.events()
      .filter((event) => event.type === "agent.run.started");
    expect(started).toHaveLength(2);
    expect(started[1].record.trigger).toMatchObject({
      type: "world_event",
      id: "trigger-3",
    });
    expect(started[1].record.input.worldSnapshotHash).toBe("snap-014");
  });

  it("debounces same-agent pending follow-up when the tick interval is too small", async () => {
    const llm = new DeferredAgentLoopLlmProvider();
    const auditEntries: Array<Record<string, unknown>> = [];
    const agent = createAgentContract({
      agentId: "uav-fire-scene-observer",
      authorityLevel: "frontline",
      group: "emergency_response",
      inputPolicy: {
        worldState: [],
        events: ["target_updated"],
        taskGoals: "all",
        executorCatalog: ["*"],
        memory: "session",
      },
    });
    const orchestrator = makeOrchestrator({
      contracts: [agent],
      loopRunner: new AgentLoopRunner(llm),
      audit: {
        async write(entry: Record<string, unknown>) {
          auditEntries.push(entry);
        },
      },
    });

    orchestrator.onEventPlanningTrigger(eventTrigger("trigger-1"), {
      tickId: 10,
      worldSnapshotHash: "snap-010",
    });
    orchestrator.onEventPlanningTrigger(eventTrigger("trigger-2"), {
      tickId: 12,
      worldSnapshotHash: "snap-012",
    });

    llm.resolve();
    await new Promise((resolve) => setTimeout(resolve, 0));
    await new Promise((resolve) => setTimeout(resolve, 0));

    expect(llm.calls).toBe(1);
    expect(orchestrator.config.journal.events()
      .filter((event) => event.type === "agent.run.started")).toHaveLength(1);
    const pendingDebounced = orchestrator.config.journal.events()
      .filter((event) => event.type === "agent.run.pending_debounced");
    expect(pendingDebounced).toHaveLength(1);
    expect(pendingDebounced[0]).toMatchObject({
      type: "agent.run.pending_debounced",
      agentId: "uav-fire-scene-observer",
      activeTickId: 10,
      pendingTickId: 12,
      minTickInterval: 4,
      pendingRunKey: "uav-fire-scene-observer:world_event:trigger-2",
    });
    expect(orchestrator.config.journal.events()
      .filter((event) => event.type === "agent.run.pending_started")).toHaveLength(0);
    expect(auditEntries.at(-1)).toMatchObject({
      kind: "task_goal_agent_loop",
      type: "agent.run.pending_debounced",
      activeTickId: 10,
      pendingTickId: 12,
      minTickInterval: 4,
    });
  });

  it("preserves a different failed TaskGoal queued within the pending tick interval", async () => {
    const llm = new DeferredAgentLoopLlmProvider();
    const agent = createAgentContract({
      agentId: "red-execution-operator",
      authorityLevel: "frontline",
      inputPolicy: {
        worldState: ["*"], events: ["*"], taskGoals: "all", executorCatalog: ["*"], memory: "session",
      },
    });
    const orchestrator = makeOrchestrator({
      contracts: [agent],
      loopRunner: new AgentLoopRunner(llm),
    });
    const first = createTaskGoal({
      taskGoalId: "strike-target-819-a1",
      ownerAgentId: agent.agentId,
      state: "replan_required",
      updatedAtTick: 100,
    });
    const second = createTaskGoal({
      taskGoalId: "strike-target-802-a2",
      ownerAgentId: agent.agentId,
      state: "replan_required",
      updatedAtTick: 101,
    });

    orchestrator.onTaskGoalFailed(first, { tickId: 100, worldSnapshotHash: "snap-100" });
    orchestrator.onTaskGoalFailed(second, { tickId: 101, worldSnapshotHash: "snap-101" });
    expect(llm.calls).toBe(1);

    llm.resolve();
    await new Promise((resolve) => setTimeout(resolve, 0));
    await new Promise((resolve) => setTimeout(resolve, 0));

    expect(llm.calls).toBe(2);
    expect(orchestrator.config.journal.events()
      .filter((event) => event.type === "agent.run.pending_debounced")).toHaveLength(0);
    expect(orchestrator.config.journal.events()
      .filter((event) => event.type === "agent.run.pending_started")).toContainEqual(
        expect.objectContaining({
          trigger: { type: "task_goal_failed", id: second.taskGoalId },
          tickId: 101,
        }),
      );
  });

  it("queues every distinct failed TaskGoal while the same owner is already replanning", async () => {
    const llm = new DeferredAgentLoopLlmProvider();
    const agent = createAgentContract({
      agentId: "red-execution-operator",
      authorityLevel: "frontline",
      inputPolicy: {
        worldState: ["*"], events: ["*"], taskGoals: "all", executorCatalog: ["*"], memory: "session",
      },
    });
    const orchestrator = makeOrchestrator({
      contracts: [agent],
      loopRunner: new AgentLoopRunner(llm),
    });
    const failures = ["strike-target-802-a2", "strike-target-778-a1", "strike-target-819-a1"]
      .map((taskGoalId, index) => createTaskGoal({
        taskGoalId,
        ownerAgentId: agent.agentId,
        state: "replan_required",
        updatedAtTick: 806 + index,
      }));

    failures.forEach((goal, index) => orchestrator.onTaskGoalFailed(goal, {
      tickId: 806 + index,
      worldSnapshotHash: `snap-${806 + index}`,
    }));
    expect(llm.calls).toBe(1);

    llm.resolve();
    await new Promise((resolve) => setTimeout(resolve, 0));
    await new Promise((resolve) => setTimeout(resolve, 0));
    await new Promise((resolve) => setTimeout(resolve, 0));

    expect(llm.calls).toBe(3);
    const startedFailures = orchestrator.config.journal.events()
      .filter((event) => event.type === "agent.run.pending_started")
      .map((event) => event.trigger);
    expect(startedFailures).toEqual([
      { type: "task_goal_failed", id: failures[1].taskGoalId },
      { type: "task_goal_failed", id: failures[2].taskGoalId },
    ]);
    expect(orchestrator.config.journal.events()
      .filter((event) => event.type === "agent.run.pending_debounced")).toHaveLength(0);
  });

  it("semantic-dedupes same-agent triggers before they enter the pending slot", async () => {
    const llm = new DeferredAgentLoopLlmProvider();
    const auditEntries: Array<Record<string, unknown>> = [];
    const agent = createAgentContract({
      agentId: "uav-fire-scene-observer",
      authorityLevel: "frontline",
      group: "emergency_response",
      inputPolicy: {
        worldState: [],
        events: ["target_updated"],
        taskGoals: "all",
        executorCatalog: ["*"],
        memory: "session",
      },
    });
    const orchestrator = makeOrchestrator({
      contracts: [agent],
      loopRunner: new AgentLoopRunner(llm),
      audit: {
        async write(entry: Record<string, unknown>) {
          auditEntries.push(entry);
        },
      },
    });

    orchestrator.onEventPlanningTrigger(eventTrigger("trigger-1", {
      dedupeKey: "fire-source-001:uav-001",
      semanticKeys: ["target_updated:fire-source-001:uav-001"],
      entityIds: ["fire-source-001", "uav-001"],
    }), {
      tickId: 10,
      worldSnapshotHash: "snap-010",
    });
    orchestrator.onEventPlanningTrigger(eventTrigger("trigger-2", {
      dedupeKey: "fire-source-001:uav-001",
      semanticKeys: ["target_updated:fire-source-001:uav-001"],
      entityIds: ["fire-source-001", "uav-001"],
    }), {
      tickId: 12,
      worldSnapshotHash: "snap-012",
    });

    expect(llm.calls).toBe(1);
    expect(orchestrator.config.journal.events()
      .filter((event) => event.type === "agent.run.coalesced")).toHaveLength(0);
    const semanticDeduped = orchestrator.config.journal.events()
      .filter((event) => event.type === "agent.run.semantic_deduped");
    expect(semanticDeduped).toHaveLength(1);
    expect(semanticDeduped[0]).toMatchObject({
      type: "agent.run.semantic_deduped",
      agentId: "uav-fire-scene-observer",
      reason: "semantic_in_flight_cooldown",
      referenceSource: "started",
      referenceTickId: 10,
      minTickInterval: 8,
      graphRevision: 0,
      skippedRunKey: "uav-fire-scene-observer:world_event:trigger-2",
      activeRunKey: "uav-fire-scene-observer:world_event:trigger-1",
    });
    expect(String(semanticDeduped[0].semanticKey)).toContain("target_updated:fire-source-001:uav-001");
    expect(auditEntries).toHaveLength(1);
    expect(auditEntries[0]).toMatchObject({
      kind: "task_goal_agent_loop",
      type: "agent.run.semantic_deduped",
      reason: "semantic_in_flight_cooldown",
      referenceSource: "started",
    });

    llm.resolve();
    await new Promise((resolve) => setTimeout(resolve, 0));
  });

  it("semantic-dedupes repeated triggers already represented by the pending slot", async () => {
    const llm = new DeferredAgentLoopLlmProvider();
    const auditEntries: Array<Record<string, unknown>> = [];
    const agent = createAgentContract({
      agentId: "uav-fire-scene-observer",
      authorityLevel: "frontline",
      group: "emergency_response",
      inputPolicy: {
        worldState: [],
        events: ["target_updated"],
        taskGoals: "all",
        executorCatalog: ["*"],
        memory: "session",
      },
    });
    const orchestrator = makeOrchestrator({
      contracts: [agent],
      loopRunner: new AgentLoopRunner(llm),
      audit: {
        async write(entry: Record<string, unknown>) {
          auditEntries.push(entry);
        },
      },
    });

    orchestrator.onEventPlanningTrigger(fireSourceTrigger("trigger-active", "fire-source-001"), {
      tickId: 10,
      worldSnapshotHash: "snap-010",
    });
    orchestrator.onEventPlanningTrigger(fireSourceTrigger("trigger-pending", "fire-source-002"), {
      tickId: 14,
      worldSnapshotHash: "snap-014",
    });
    orchestrator.onEventPlanningTrigger(fireSourceTrigger("trigger-same-pending", "fire-source-002"), {
      tickId: 16,
      worldSnapshotHash: "snap-016",
    });

    expect(llm.calls).toBe(1);
    const coalesced = orchestrator.config.journal.events()
      .filter((event) => event.type === "agent.run.coalesced");
    expect(coalesced).toHaveLength(1);
    expect(coalesced[0]).toMatchObject({
      pendingRunKey: "uav-fire-scene-observer:world_event:trigger-pending",
      coalescedCount: 1,
    });
    const semanticDeduped = orchestrator.config.journal.events()
      .filter((event) => event.type === "agent.run.semantic_deduped");
    expect(semanticDeduped).toHaveLength(1);
    expect(semanticDeduped[0]).toMatchObject({
      reason: "semantic_pending_cooldown",
      referenceSource: "pending",
      referenceRunKey: "uav-fire-scene-observer:world_event:trigger-pending",
      referenceTickId: 14,
      skippedRunKey: "uav-fire-scene-observer:world_event:trigger-same-pending",
      activeRunKey: "uav-fire-scene-observer:world_event:trigger-active",
    });
    expect(auditEntries.map((entry) => entry.type)).toEqual([
      "agent.run.coalesced",
      "agent.run.semantic_deduped",
    ]);

    llm.resolve();
    await new Promise((resolve) => setTimeout(resolve, 0));
  });

  it("keeps replacing pending when a different semantic key arrives", async () => {
    const llm = new DeferredAgentLoopLlmProvider();
    const agent = createAgentContract({
      agentId: "uav-fire-scene-observer",
      authorityLevel: "frontline",
      group: "emergency_response",
      inputPolicy: {
        worldState: [],
        events: ["target_updated"],
        taskGoals: "all",
        executorCatalog: ["*"],
        memory: "session",
      },
    });
    const orchestrator = makeOrchestrator({
      contracts: [agent],
      loopRunner: new AgentLoopRunner(llm),
    });

    orchestrator.onEventPlanningTrigger(fireSourceTrigger("trigger-active", "fire-source-001"), {
      tickId: 10,
      worldSnapshotHash: "snap-010",
    });
    orchestrator.onEventPlanningTrigger(fireSourceTrigger("trigger-pending-1", "fire-source-002"), {
      tickId: 14,
      worldSnapshotHash: "snap-014",
    });
    orchestrator.onEventPlanningTrigger(fireSourceTrigger("trigger-pending-2", "fire-source-003"), {
      tickId: 16,
      worldSnapshotHash: "snap-016",
    });

    expect(llm.calls).toBe(1);
    const coalesced = orchestrator.config.journal.events()
      .filter((event) => event.type === "agent.run.coalesced");
    expect(coalesced).toHaveLength(2);
    expect(coalesced[1]).toMatchObject({
      pendingRunKey: "uav-fire-scene-observer:world_event:trigger-pending-2",
      replacedRunKey: "uav-fire-scene-observer:world_event:trigger-pending-1",
      coalescedCount: 2,
    });
    expect(orchestrator.config.journal.events()
      .filter((event) => event.type === "agent.run.semantic_deduped")).toHaveLength(0);

    llm.resolve();
    await new Promise((resolve) => setTimeout(resolve, 0));
  });

  it("refreshes same-semantic pending after the semantic cooldown interval", async () => {
    const llm = new DeferredAgentLoopLlmProvider();
    const agent = createAgentContract({
      agentId: "uav-fire-scene-observer",
      authorityLevel: "frontline",
      group: "emergency_response",
      inputPolicy: {
        worldState: [],
        events: ["target_updated"],
        taskGoals: "all",
        executorCatalog: ["*"],
        memory: "session",
      },
    });
    const orchestrator = makeOrchestrator({
      contracts: [agent],
      loopRunner: new AgentLoopRunner(llm),
    });

    orchestrator.onEventPlanningTrigger(fireSourceTrigger("trigger-active", "fire-source-001"), {
      tickId: 10,
      worldSnapshotHash: "snap-010",
    });
    orchestrator.onEventPlanningTrigger(fireSourceTrigger("trigger-pending", "fire-source-002"), {
      tickId: 14,
      worldSnapshotHash: "snap-014",
    });
    orchestrator.onEventPlanningTrigger(fireSourceTrigger("trigger-pending-refresh", "fire-source-002"), {
      tickId: 22,
      worldSnapshotHash: "snap-022",
    });

    const coalesced = orchestrator.config.journal.events()
      .filter((event) => event.type === "agent.run.coalesced");
    expect(coalesced).toHaveLength(2);
    expect(coalesced[1]).toMatchObject({
      pendingRunKey: "uav-fire-scene-observer:world_event:trigger-pending-refresh",
      replacedRunKey: "uav-fire-scene-observer:world_event:trigger-pending",
    });
    expect(orchestrator.config.journal.events()
      .filter((event) => event.type === "agent.run.semantic_deduped")).toHaveLength(0);

    llm.resolve();
    await new Promise((resolve) => setTimeout(resolve, 0));
  });

  it("does not semantic-dedupe pending when the graph revision changes", async () => {
    const llm = new DeferredAgentLoopLlmProvider();
    const agent = createAgentContract({
      agentId: "uav-fire-scene-observer",
      authorityLevel: "frontline",
      group: "emergency_response",
      inputPolicy: {
        worldState: [],
        events: ["target_updated"],
        taskGoals: "all",
        executorCatalog: ["*"],
        memory: "session",
      },
    });
    const orchestrator = makeOrchestrator({
      contracts: [agent],
      loopRunner: new AgentLoopRunner(llm),
    });

    orchestrator.onEventPlanningTrigger(fireSourceTrigger("trigger-active", "fire-source-001"), {
      tickId: 10,
      worldSnapshotHash: "snap-010",
    });
    orchestrator.onEventPlanningTrigger(fireSourceTrigger("trigger-pending", "fire-source-002"), {
      tickId: 14,
      worldSnapshotHash: "snap-014",
    });
    orchestrator.config.graph.applyPatch({
      patch: createTaskGoalPatch("create", {
        taskGoalId: "graph-revision-marker",
        ownerAgentId: "uav-fire-scene-observer",
      }),
      tickId: 15,
    });
    orchestrator.onEventPlanningTrigger(fireSourceTrigger("trigger-pending-refresh", "fire-source-002"), {
      tickId: 16,
      worldSnapshotHash: "snap-016",
    });

    expect(llm.calls).toBe(1);
    const coalesced = orchestrator.config.journal.events()
      .filter((event) => event.type === "agent.run.coalesced");
    expect(coalesced).toHaveLength(2);
    expect(coalesced[1]).toMatchObject({
      pendingRunKey: "uav-fire-scene-observer:world_event:trigger-pending-refresh",
      replacedRunKey: "uav-fire-scene-observer:world_event:trigger-pending",
    });
    expect(orchestrator.config.journal.events()
      .filter((event) => event.type === "agent.run.semantic_deduped")).toHaveLength(0);

    llm.resolve();
    await new Promise((resolve) => setTimeout(resolve, 0));
  });

  it("reuses a completed empty decision before the semantic cooldown expires", async () => {
    const llm = new DeferredAgentLoopLlmProvider();
    const agent = createAgentContract({
      agentId: "uav-fire-scene-observer",
      authorityLevel: "frontline",
      group: "emergency_response",
      inputPolicy: {
        worldState: [],
        events: ["target_updated"],
        taskGoals: "all",
        executorCatalog: ["*"],
        memory: "session",
      },
    });
    const orchestrator = makeOrchestrator({
      contracts: [agent],
      loopRunner: new AgentLoopRunner(llm),
    });

    orchestrator.onEventPlanningTrigger(sameFireSourceTrigger("trigger-1"), {
      tickId: 10,
      worldSnapshotHash: "snap-010",
    });
    llm.resolve();
    await new Promise((resolve) => setTimeout(resolve, 0));
    await new Promise((resolve) => setTimeout(resolve, 0));
    orchestrator.onEventPlanningTrigger(sameFireSourceTrigger("trigger-2"), {
      tickId: 14,
      worldSnapshotHash: "snap-014",
    });

    expect(llm.calls).toBe(1);
    expect(orchestrator.config.journal.events()
      .filter((event) => event.type === "agent.run.started")).toHaveLength(1);
    expect(orchestrator.config.journal.events()
      .filter((event) => event.type === "agent.run.noop_cache_hit")).toHaveLength(1);
    expect(orchestrator.config.journal.events()
      .filter((event) => event.type === "agent.run.semantic_deduped")).toHaveLength(0);
  });

  it("reuses a completed empty decision while only volatile event fields change", async () => {
    const llm = new DeferredAgentLoopLlmProvider();
    const auditEntries: Array<Record<string, unknown>> = [];
    const agent = createAgentContract({
      agentId: "uav-fire-scene-observer",
      authorityLevel: "frontline",
      group: "emergency_response",
      inputPolicy: {
        worldState: [],
        events: ["target_updated"],
        taskGoals: "all",
        executorCatalog: ["*"],
        memory: "session",
      },
    });
    const orchestrator = makeOrchestrator({
      contracts: [agent],
      loopRunner: new AgentLoopRunner(llm),
      audit: {
        async write(entry: Record<string, unknown>) {
          auditEntries.push(entry);
        },
      },
    });
    const first = sameFireSourceTrigger("trigger-1");
    first.events[0].raw.location = { lon: 119.875, lat: 30.6928, hgt: 200 };
    first.events[0].raw.tickId = 10;
    first.events[0].raw.simTime = 100;
    orchestrator.onEventPlanningTrigger(first, {
      tickId: 10,
      worldSnapshotHash: "snap-010",
    });
    llm.resolve();
    await new Promise((resolve) => setTimeout(resolve, 0));
    await new Promise((resolve) => setTimeout(resolve, 0));

    const repeated = sameFireSourceTrigger("trigger-2");
    repeated.events[0].raw.location = { lon: 119.875, lat: 30.6928, hgt: 200 };
    repeated.events[0].raw.tickId = 40;
    repeated.events[0].raw.simTime = 400;
    orchestrator.onEventPlanningTrigger(repeated, {
      tickId: 40,
      worldSnapshotHash: "snap-040",
    });

    expect(llm.calls).toBe(1);
    expect(orchestrator.config.journal.events()
      .filter((event) => event.type === "agent.run.started")).toHaveLength(1);
    const cacheHits = orchestrator.config.journal.events()
      .filter((event) => event.type === "agent.run.noop_cache_hit");
    expect(cacheHits).toHaveLength(1);
    expect(cacheHits[0]).toMatchObject({
      agentId: "uav-fire-scene-observer",
      graphRevision: 0,
      executorCatalogVersion: "test-v1",
      referenceTickId: 10,
      skippedRunKey: "uav-fire-scene-observer:world_event:trigger-2",
    });
    expect(auditEntries.at(-1)).toMatchObject({
      kind: "task_goal_agent_loop",
      type: "agent.run.noop_cache_hit",
      referenceTickId: 10,
    });
  });

  it("invalidates an empty-decision cache entry when event material changes", async () => {
    const llm = new DeferredAgentLoopLlmProvider();
    const agent = createAgentContract({
      agentId: "uav-fire-scene-observer",
      authorityLevel: "frontline",
      group: "emergency_response",
      inputPolicy: {
        worldState: [],
        events: ["target_updated"],
        taskGoals: "all",
        executorCatalog: ["*"],
        memory: "session",
      },
    });
    const orchestrator = makeOrchestrator({
      contracts: [agent],
      loopRunner: new AgentLoopRunner(llm),
    });
    const first = sameFireSourceTrigger("trigger-1");
    first.events[0].raw.location = { lon: 119.875, lat: 30.6928, hgt: 200 };
    orchestrator.onEventPlanningTrigger(first, {
      tickId: 10,
      worldSnapshotHash: "snap-010",
    });
    llm.resolve();
    await new Promise((resolve) => setTimeout(resolve, 0));
    await new Promise((resolve) => setTimeout(resolve, 0));

    const moved = sameFireSourceTrigger("trigger-2");
    moved.events[0].raw.location = { lon: 119.885, lat: 30.7028, hgt: 200 };
    orchestrator.onEventPlanningTrigger(moved, {
      tickId: 40,
      worldSnapshotHash: "snap-040",
    });
    await new Promise((resolve) => setTimeout(resolve, 0));

    expect(llm.calls).toBe(2);
    expect(orchestrator.config.journal.events()
      .filter((event) => event.type === "agent.run.noop_cache_hit")).toHaveLength(0);
    expect(orchestrator.config.journal.events()
      .filter((event) => event.type === "agent.run.started")).toHaveLength(2);
  });

  it("does not semantic-dedupe repeated event triggers after graph revision changes", async () => {
    const llm = new DeferredAgentLoopLlmProvider();
    const agent = createAgentContract({
      agentId: "uav-fire-scene-observer",
      authorityLevel: "frontline",
      group: "emergency_response",
      inputPolicy: {
        worldState: [],
        events: ["target_updated"],
        taskGoals: "all",
        executorCatalog: ["*"],
        memory: "session",
      },
    });
    const orchestrator = makeOrchestrator({
      contracts: [agent],
      loopRunner: new AgentLoopRunner(llm),
    });

    orchestrator.onEventPlanningTrigger(sameFireSourceTrigger("trigger-1"), {
      tickId: 10,
      worldSnapshotHash: "snap-010",
    });
    llm.resolve();
    await new Promise((resolve) => setTimeout(resolve, 0));
    await new Promise((resolve) => setTimeout(resolve, 0));
    orchestrator.config.graph.applyPatch({
      patch: createTaskGoalPatch("create", {
        taskGoalId: "graph-revision-marker",
        ownerAgentId: "uav-fire-scene-observer",
      }),
      tickId: 12,
    });
    orchestrator.onEventPlanningTrigger(sameFireSourceTrigger("trigger-2"), {
      tickId: 14,
      worldSnapshotHash: "snap-014",
    });

    expect(llm.calls).toBe(2);
    expect(orchestrator.config.journal.events()
      .filter((event) => event.type === "agent.run.semantic_deduped")).toHaveLength(0);
    expect(orchestrator.config.journal.events()
      .filter((event) => event.type === "agent.run.started")).toHaveLength(2);
  });

  it("skips an exact duplicate run key while it is still in flight", () => {
    const llm = new DeferredAgentLoopLlmProvider();
    const auditEntries: Array<Record<string, unknown>> = [];
    const agent = createAgentContract({
      agentId: "uav-fire-scene-observer",
      authorityLevel: "frontline",
      group: "emergency_response",
      inputPolicy: {
        worldState: [],
        events: ["target_updated"],
        taskGoals: "all",
        executorCatalog: ["*"],
        memory: "session",
      },
    });
    const orchestrator = makeOrchestrator({
      contracts: [agent],
      loopRunner: new AgentLoopRunner(llm),
      audit: {
        async write(entry: Record<string, unknown>) {
          auditEntries.push(entry);
        },
      },
    });

    orchestrator.onEventPlanningTrigger(eventTrigger("trigger-1"), {
      tickId: 10,
      worldSnapshotHash: "snap-010",
    });
    orchestrator.onEventPlanningTrigger(eventTrigger("trigger-1"), {
      tickId: 11,
      worldSnapshotHash: "snap-011",
    });

    expect(llm.calls).toBe(1);
    const skipped = orchestrator.config.journal.events()
      .filter((event) => event.type === "agent.run.skipped");
    expect(skipped).toHaveLength(1);
    expect(skipped[0]).toMatchObject({
      type: "agent.run.skipped",
      agentId: "uav-fire-scene-observer",
      reason: "trigger_in_flight",
      tickId: 11,
      skippedRunKey: "uav-fire-scene-observer:world_event:trigger-1",
    });
    expect(auditEntries).toHaveLength(1);
    expect(auditEntries[0]).toMatchObject({
      kind: "task_goal_agent_loop",
      type: "agent.run.skipped",
      agentId: "uav-fire-scene-observer",
      reason: "trigger_in_flight",
      tickId: 11,
    });
  });

  it("preserves a newer closure assessment while the same supervisor run is in flight", async () => {
    const llm = new DeferredAgentLoopLlmProvider();
    const supervisor = createAgentContract({
      agentId: "red-simulation-commander",
      authorityLevel: "supervisor",
      inputPolicy: {
        worldState: ["*"], events: ["*"], taskGoals: "all", executorCatalog: [], memory: "session",
      },
    });
    const orchestrator = makeOrchestrator({
      contracts: [supervisor],
      loopRunner: new AgentLoopRunner(llm),
    });

    orchestrator.onGlobalGoalClosureReady("mission", {
      tickId: 20,
      worldSnapshotHash: "snapshot-20",
      globalGoal: { globalGoalId: "mission", objective: "完成任务", state: "active" },
    });
    orchestrator.onGlobalGoalClosureReady("mission", {
      tickId: 21,
      worldSnapshotHash: "snapshot-21",
      globalGoal: { globalGoalId: "mission", objective: "完成任务", state: "active" },
    });

    expect(llm.calls).toBe(1);
    expect(orchestrator.config.journal.events()).toContainEqual(expect.objectContaining({
      type: "agent.run.coalesced",
      trigger: expect.objectContaining({ type: "global_goal_closure", id: "mission" }),
      tickId: 21,
    }));

    llm.resolve();
    await new Promise((resolve) => setTimeout(resolve, 0));
    await new Promise((resolve) => setTimeout(resolve, 0));

    expect(llm.calls).toBe(2);
    expect(orchestrator.config.journal.events()).toContainEqual(expect.objectContaining({
      type: "agent.run.pending_started",
      tickId: 21,
      pendingRunKey: "red-simulation-commander:global_goal_closure:mission",
    }));
  });

  it("ignores target_removed cancellation for active observation goals when fresh target updates still exist", () => {
    const frontline = createAgentContract({
      agentId: "uav-fire-scene-observer",
      authorityLevel: "frontline",
      group: "emergency_response",
    });
    const orchestrator = makeOrchestrator({ contracts: [frontline] });
    const createResult = orchestrator.config.graph.applyPatch({
      patch: createTaskGoalPatch("create", {
        taskGoalId: "observe-fire-uav-01-fire-source-001",
        ownerAgentId: "uav-fire-scene-observer",
        group: "emergency_response",
        executorId: "runtime-action:uav-01:NewHeading",
        objective: "Observe fire-source-001",
        executorParams: {
          action: "NewHeading",
          targetId: "fire-source-001",
          observedBy: "uav-01",
        },
      }),
      tickId: 1,
    });
    expect(createResult.ok).toBe(true);
    orchestrator.config.graph.markState({
      taskGoalId: "observe-fire-uav-01-fire-source-001",
      from: "validating",
      to: "queued",
      tickId: 2,
      reason: "test queued",
    });
    orchestrator.config.graph.markState({
      taskGoalId: "observe-fire-uav-01-fire-source-001",
      from: "queued",
      to: "assigned",
      tickId: 3,
      reason: "test assigned",
    });
    const current = orchestrator.config.graph.get("observe-fire-uav-01-fire-source-001");
    expect(current?.state).toBe("assigned");

    const cancelPatch = createTaskGoalPatch("cancel", {
      taskGoalId: "observe-fire-uav-01-fire-source-001",
      expectedRevision: current?.revision,
      sourceAgentRunId: "run-cancel-001",
      reason: "target_removed for fire-source-001",
    });
    orchestrator.submitPatches(frontline, {
      agentRunId: "run-cancel-001",
      agentId: "uav-fire-scene-observer",
      authorityLevel: "frontline",
      trigger: { type: "world_event", id: "event-target-removed", globalGoalId: "global-001" },
      input: {
        worldSnapshotHash: "snap-removed",
        taskGoalGraphRevision: orchestrator.config.graph.revision(),
        executorCatalogVersion: "test-v1",
        agentContractHash: "abc123",
      },
      output: { patches: [cancelPatch], notes: [] },
      status: "completed",
      startedAt: new Date().toISOString(),
    }, [cancelPatch], {
      agentRunId: "run-cancel-001",
      worldSnapshotHash: "snap-removed",
      taskGoalGraphRevision: orchestrator.config.graph.revision(),
      executorCatalogVersion: "test-v1",
      tickId: 4,
      recentEvents: [
        {
          eventId: "evt-remove-001",
          type: "target_removed",
          targetId: "fire-source-001",
        },
        {
          eventId: "evt-update-001",
          type: "target_updated",
          targetId: "fire-source-001",
          sourceAgentId: "uav-01",
        },
      ],
    });

    expect(orchestrator.config.graph.get("observe-fire-uav-01-fire-source-001")?.state).toBe("assigned");
    expect(orchestrator.config.journal.events()).toContainEqual(
      expect.objectContaining({
        type: "task_goal.patch.apply_failed",
        code: "transient_target_removed_ignored",
      }),
    );
  });

  it("converts semantic duplicate creates with different ids into one TaskGoal update", () => {
    const catalog = new ExecutorCatalogStore();
    catalog.loadFromResponse({
      catalogVersion: "test-runtime-actions",
      generatedAt: "2026-01-01T00:00:00Z",
      recordSig: "sig-test",
      executors: [
        createExecutorCatalogEntry({
          executorId: "runtime-action:uav-01:NewHeading",
          engineAction: "NewHeading",
          instanceSelector: { instanceId: "uav-01" },
          resourceBindingPolicy: "executor_instance",
          paramSchema: {},
        }),
      ],
    }, 0);
    const frontline = createAgentContract({
      agentId: "uav-fire-scene-observer",
      authorityLevel: "frontline",
      group: "emergency_response",
      missionScope: ["*"],
      outputPolicy: ["task_goal.create", "task_goal.update"],
    });
    const orchestrator = makeOrchestrator({
      contracts: [frontline],
      catalog,
      validator: new TaskGoalValidator(catalog),
    });
    const firstPatch = createTaskGoalPatch("create", {
      taskGoalId: "observe-fire-uav-01-fire-source-002",
      executorId: "runtime-action:uav-01:NewHeading",
      ownerAgentId: "uav-fire-scene-observer",
      group: "emergency_response",
      objective: "Keep UAV uav-01 observing fire source fire-source-002",
      priority: 60,
      executorParams: {
        action: "NewHeading",
        targetId: "fire-source-002",
        fireSourceId: "fire-source-002",
        observedBy: "uav-01",
        params: [{ lon: 119.875, lat: 30.6928, hgt: 200 }],
      },
    });
    const secondPatch = createTaskGoalPatch("create", {
      taskGoalId: "observe-fire-source-002-uav-01-latest",
      executorId: "runtime-action:uav-01:NewHeading",
      ownerAgentId: "uav-fire-scene-observer",
      group: "emergency_response",
      objective: "Refresh UAV uav-01 observation for fire source fire-source-002",
      priority: 85,
      executorParams: {
        action: "NewHeading",
        targetId: "fire-source-002",
        fireSourceId: "fire-source-002",
        observedBy: "uav-01",
        targetLocation: { lon: 119.88, lat: 30.7, hgt: 220 },
      },
    });

    orchestrator.submitPatches(frontline, {
      agentRunId: "run-semantic-001",
      agentId: "uav-fire-scene-observer",
      authorityLevel: "frontline",
      trigger: { type: "world_event", id: "event-fire-002", globalGoalId: "global-001" },
      input: {
        worldSnapshotHash: "snap-001",
        taskGoalGraphRevision: 0,
        executorCatalogVersion: "test-runtime-actions",
        agentContractHash: "abc123",
      },
      output: { patches: [firstPatch], notes: [] },
      status: "completed",
      startedAt: new Date().toISOString(),
    }, [firstPatch], {
      agentRunId: "run-semantic-001",
      worldSnapshotHash: "snap-001",
      taskGoalGraphRevision: 0,
      executorCatalogVersion: "test-runtime-actions",
    });
    orchestrator.submitPatches(frontline, {
      agentRunId: "run-semantic-002",
      agentId: "uav-fire-scene-observer",
      authorityLevel: "frontline",
      trigger: { type: "world_event", id: "event-fire-002-update", globalGoalId: "global-001" },
      input: {
        worldSnapshotHash: "snap-002",
        taskGoalGraphRevision: orchestrator.config.graph.revision(),
        executorCatalogVersion: "test-runtime-actions",
        agentContractHash: "abc123",
      },
      output: { patches: [secondPatch], notes: [] },
      status: "completed",
      startedAt: new Date().toISOString(),
    }, [secondPatch], {
      agentRunId: "run-semantic-002",
      worldSnapshotHash: "snap-002",
      taskGoalGraphRevision: orchestrator.config.graph.revision(),
      executorCatalogVersion: "test-runtime-actions",
    });

    expect(orchestrator.config.graph.list()).toHaveLength(1);
    expect(orchestrator.config.graph.get("observe-fire-source-002-uav-01-latest")).toBeUndefined();
    const goal = orchestrator.config.graph.get("observe-fire-uav-01-fire-source-002");
    expect(goal?.objective).toBe("Refresh UAV uav-01 observation for fire source fire-source-002");
    expect(goal?.priority).toBe(85);
    expect(goal?.revision).toBe(1);
    expect(goal?.executorParams).toMatchObject({
      targetId: "fire-source-002",
      fireSourceId: "fire-source-002",
      observedBy: "uav-01",
      params: [{ lon: 119.88, lat: 30.7, hgt: 220 }],
    });
    expect(orchestrator.config.journal.events()
      .filter((event) => event.type === "task_goal.patch.apply_failed")).toHaveLength(0);
  });

  it("pins a generated milestone batch to the active global goal", () => {
    const frontline = createAgentContract({
      agentId: "strike-operator",
      authorityLevel: "frontline",
      group: "red_decision",
      missionScope: ["*"],
      outputPolicy: ["task_goal.create"],
    });
    const orchestrator = makeOrchestrator({ contracts: [frontline] });
    const milestone = createTaskGoalPatch("create", {
      taskGoalId: "parallel-clearance",
      parentGlobalGoalId: "sr-wrong-separator",
      kind: "milestone",
      decompositionStatus: "sealed",
      executionMode: "parallel",
      maxConcurrency: 3,
      completionPolicy: "all",
      executorId: "",
      ownerAgentId: frontline.agentId,
      group: frontline.group,
    });
    const child = createTaskGoalPatch("create", {
      taskGoalId: "parallel-strike-a",
      parentGlobalGoalId: "sr-wrong-separator",
      parentTaskGoalId: milestone.taskGoalId,
      coordinationGroupId: "parallel-clearance-group",
      executorId: "exec-001",
      ownerAgentId: frontline.agentId,
      group: frontline.group,
    });
    const runRecord = {
      agentRunId: "run-root-normalization",
      agentId: frontline.agentId,
      authorityLevel: frontline.authorityLevel,
      trigger: { type: "global_goal" as const, id: "sr_correct_root" },
      input: {
        worldSnapshotHash: "snap-root-normalization",
        taskGoalGraphRevision: 0,
        executorCatalogVersion: "test-v1",
        agentContractHash: "abc123",
      },
      output: { patches: [milestone, child], notes: [] },
      status: "completed" as const,
      startedAt: new Date().toISOString(),
    };

    orchestrator.submitPatches(frontline, runRecord, [milestone, child], {
      agentRunId: runRecord.agentRunId,
      globalGoalId: "sr_correct_root",
      worldSnapshotHash: runRecord.input.worldSnapshotHash,
      taskGoalGraphRevision: 0,
      executorCatalogVersion: "test-v1",
      tickId: 7,
    });

    expect(orchestrator.config.graph.get(milestone.taskGoalId)).toMatchObject({
      parentGlobalGoalId: "sr_correct_root",
      kind: "milestone",
    });
    expect(orchestrator.config.graph.get(child.taskGoalId)).toMatchObject({
      parentGlobalGoalId: "sr_correct_root",
      parentTaskGoalId: milestone.taskGoalId,
    });
    expect(orchestrator.config.journal.events()
      .filter((event) => event.type === "task_goal.patch.validation_failed" || event.type === "task_goal.patch.apply_failed"))
      .toHaveLength(0);
  });

  it("normalizes an unambiguous dependency id that differs only by separators", () => {
    const frontline = createAgentContract({
      agentId: "strike-operator",
      authorityLevel: "frontline",
      group: "red_decision",
      missionScope: ["*"],
      outputPolicy: ["task_goal.create"],
    });
    const orchestrator = makeOrchestrator({ contracts: [frontline] });
    const dependency = createTaskGoalPatch("create", {
      taskGoalId: "tg-sr-234587596394098688-suppression-b1",
      parentGlobalGoalId: "mission",
      kind: "milestone",
      decompositionStatus: "sealed",
      executorId: "",
      ownerAgentId: frontline.agentId,
      group: frontline.group,
    });
    expect(orchestrator.config.graph.applyPatch({ patch: dependency, tickId: 1 }).ok).toBe(true);
    const action = createTaskGoalPatch("create", {
      taskGoalId: "strike-after-suppression",
      parentGlobalGoalId: "mission",
      executorId: "exec-001",
      ownerAgentId: frontline.agentId,
      group: frontline.group,
      dependsOn: ["tg-sr_234587596394098688-suppression-b1"],
    });
    const runRecord = {
      agentRunId: "run-dependency-id-normalization",
      agentId: frontline.agentId,
      authorityLevel: frontline.authorityLevel,
      trigger: { type: "global_goal" as const, id: "mission" },
      input: {
        worldSnapshotHash: "snap-dependency-normalization",
        taskGoalGraphRevision: orchestrator.config.graph.revision(),
        executorCatalogVersion: "test-v1",
        agentContractHash: "abc123",
      },
      output: { patches: [action], notes: [] },
      status: "completed" as const,
      startedAt: new Date().toISOString(),
    };

    orchestrator.submitPatches(frontline, runRecord, [action], {
      agentRunId: runRecord.agentRunId,
      globalGoalId: "mission",
      worldSnapshotHash: runRecord.input.worldSnapshotHash,
      taskGoalGraphRevision: orchestrator.config.graph.revision(),
      executorCatalogVersion: "test-v1",
      tickId: 2,
    });

    expect(orchestrator.config.graph.get(action.taskGoalId)?.dependsOn).toEqual([
      dependency.taskGoalId,
    ]);
    expect(orchestrator.config.journal.events()
      .filter((event) => event.type === "task_goal.patch.validation_failed"))
      .toHaveLength(0);
  });

  it("attaches orphaned actions to the unique milestone created for the same batch", () => {
    const frontline = createAgentContract({
      agentId: "strike-operator",
      authorityLevel: "frontline",
      group: "red_decision",
      missionScope: ["*"],
      outputPolicy: ["task_goal.create"],
    });
    const orchestrator = makeOrchestrator({ contracts: [frontline] });
    const milestone = createTaskGoalPatch("create", {
      taskGoalId: "mission-clearance-b2-parallel",
      parentGlobalGoalId: "mission",
      kind: "milestone",
      coordinationGroupId: "mission-clearance-b2",
      decompositionStatus: "sealed",
      executionMode: "parallel",
      maxConcurrency: 3,
      completionPolicy: "all",
      executorId: "",
      ownerAgentId: frontline.agentId,
      group: frontline.group,
    });
    const orphanedAction = createTaskGoalPatch("create", {
      taskGoalId: "mission-strike-target-b2-a1",
      parentGlobalGoalId: "mission",
      kind: "action",
      executorId: "exec-001",
      executorParams: { targetId: "target-b2" },
      successCriteria: { targetId: "target-b2" },
      ownerAgentId: frontline.agentId,
      group: frontline.group,
    });
    const runRecord = {
      agentRunId: "run-batch-membership-normalization",
      agentId: frontline.agentId,
      authorityLevel: frontline.authorityLevel,
      trigger: { type: "global_goal" as const, id: "mission" },
      input: {
        worldSnapshotHash: "snap-batch-membership",
        taskGoalGraphRevision: 0,
        executorCatalogVersion: "test-v1",
        agentContractHash: "abc123",
      },
      output: { patches: [milestone, orphanedAction], notes: [] },
      status: "completed" as const,
      startedAt: new Date().toISOString(),
    };

    orchestrator.submitPatches(frontline, runRecord, [milestone, orphanedAction], {
      agentRunId: runRecord.agentRunId,
      globalGoalId: "mission",
      worldSnapshotHash: runRecord.input.worldSnapshotHash,
      taskGoalGraphRevision: 0,
      executorCatalogVersion: "test-v1",
      tickId: 10,
    });

    expect(orchestrator.config.graph.get(orphanedAction.taskGoalId)).toMatchObject({
      parentTaskGoalId: milestone.taskGoalId,
      coordinationGroupId: "mission-clearance-b2",
    });
    expect(orchestrator.config.journal.events()
      .filter((event) => event.type === "task_goal.patch.validation_failed" || event.type === "task_goal.patch.apply_failed"))
      .toHaveLength(0);
  });

  it("normalizes an over-limit model retry into a new recovery batch", () => {
    const catalog = new ExecutorCatalogStore();
    catalog.loadFromResponse({
      catalogVersion: "recovery-v1",
      generatedAt: "2026-01-01T00:00:00Z",
      recordSig: "sig-test",
      executors: [
        createExecutorCatalogEntry({ executorId: "exec-spent", riskLevel: "low" }),
        createExecutorCatalogEntry({ executorId: "exec-recovery", riskLevel: "low" }),
      ],
    }, 0);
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
          executorId: "exec-spent",
          executorParams: { targetId: "target-a" },
          successCriteria: { targetId: "target-a" },
          attemptNo: 3,
        }),
      ],
    });
    const frontline = createAgentContract({
      agentId: "strike-operator",
      authorityLevel: "frontline",
      group: "red_decision",
      missionScope: ["*"],
      outputPolicy: ["task_goal.create"],
    });
    const orchestrator = makeOrchestrator({
      contracts: [frontline],
      catalog,
      graph,
      validator: new TaskGoalValidator(catalog, { maxDeterministicReplans: 2 }),
      sameTargetRetryLimit: 3,
    });
    const milestone = createTaskGoalPatch("create", {
      taskGoalId: "clearance-b7",
      parentGlobalGoalId: "mission",
      kind: "milestone",
      executorId: "",
      coordinationGroupId: "clearance-group-b7",
      decompositionStatus: "sealed",
      executionMode: "parallel",
      maxConcurrency: 2,
      completionPolicy: "all",
      ownerAgentId: frontline.agentId,
      group: frontline.group,
    });
    const recovery = createTaskGoalPatch("create", {
      taskGoalId: "strike-target-a4",
      parentGlobalGoalId: "mission",
      kind: "action",
      parentTaskGoalId: milestone.taskGoalId,
      coordinationGroupId: "clearance-group-b7",
      supersedesTaskGoalId: "strike-target-a3",
      attemptNo: 4,
      executorId: "exec-recovery",
      executorParams: { targetId: "target-a" },
      successCriteria: { targetId: "target-a" },
      ownerAgentId: frontline.agentId,
      group: frontline.group,
    });
    const runRecord = {
      agentRunId: "run-recovery-b7",
      agentId: frontline.agentId,
      authorityLevel: frontline.authorityLevel,
      trigger: { type: "global_goal" as const, id: "mission" },
      input: {
        worldSnapshotHash: "snap-recovery",
        taskGoalGraphRevision: graph.revision(),
        executorCatalogVersion: "recovery-v1",
        agentContractHash: "abc123",
      },
      output: { patches: [milestone, recovery], notes: [] },
      status: "completed" as const,
      startedAt: new Date().toISOString(),
    };

    orchestrator.submitPatches(frontline, runRecord, [milestone, recovery], {
      agentRunId: runRecord.agentRunId,
      globalGoalId: "mission",
      worldSnapshotHash: runRecord.input.worldSnapshotHash,
      taskGoalGraphRevision: graph.revision(),
      executorCatalogVersion: "recovery-v1",
      tickId: 30,
    });

    expect(graph.get(recovery.taskGoalId)).toMatchObject({
      state: "validating",
      parentTaskGoalId: milestone.taskGoalId,
      coordinationGroupId: "clearance-group-b7",
      supersedesTaskGoalId: "strike-target-a3",
      attemptNo: 1,
      executorId: "exec-recovery",
    });
    expect(orchestrator.config.journal.events()
      .filter((event) => event.type === "task_goal.patch.validation_failed" || event.type === "task_goal.patch.apply_failed"))
      .toHaveLength(0);
  });

  // Config is readonly
  it("exposes config as readonly", () => {
    const orchestrator = makeOrchestrator();
    expect(orchestrator.config.mode).toBe("shadow");
    expect(orchestrator.config.journal).toBeDefined();
  });
});

function sameFireSourceTrigger(triggerId: string): EventPlanningTrigger {
  return fireSourceTrigger(triggerId, "fire-source-001");
}

function fireSourceTrigger(
  triggerId: string,
  fireSourceId: string,
  sensorId = "uav-001",
): EventPlanningTrigger {
  return eventTrigger(triggerId, {
    dedupeKey: `${fireSourceId}:${sensorId}`,
    semanticKeys: [`target_updated:${fireSourceId}:${sensorId}`],
    entityIds: [fireSourceId, sensorId],
  });
}

function eventTrigger(
  triggerId: string,
  overrides: Partial<Pick<EventPlanningTrigger, "dedupeKey" | "semanticKeys" | "entityIds">> = {},
): EventPlanningTrigger {
  const entityIds = overrides.entityIds ?? ["fire-source-001"];
  const semanticKeys = overrides.semanticKeys ?? [`target_updated:fire-source-001:${triggerId}`];
  const dedupeKey = overrides.dedupeKey ?? triggerId;
  return {
    triggerId,
    agentId: "uav-fire-scene-observer",
    subscriptionId: "fire-source-updated",
    globalGoalId: "global-001",
    eventTypes: ["target_updated"],
    eventIds: [`event-${triggerId}`],
    entityIds,
    semanticKeys,
    dedupeKey,
    priority: 50,
    events: [
      {
        raw: {
          eventId: `event-${triggerId}`,
          type: "target_updated",
          fireSourceId: entityIds.find((entityId) => entityId.startsWith("fire-source-")) ?? "fire-source-001",
        },
        eventId: `event-${triggerId}`,
        eventType: "target_updated",
        sourceIds: semanticKeys.flatMap((key) => key.split(":").slice(2, 3)),
        entityIds,
        sourceEntityTypes: [],
        targetEntityTypes: [],
        entityTypes: [],
      },
    ],
  };
}
