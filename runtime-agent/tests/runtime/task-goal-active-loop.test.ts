import { describe, expect, it } from "vitest";

import {
  aggregateTaskGoalOutcome,
  CommandLedger,
  feedbackMatchesLedgerEntry,
  summarizeTaskGoalAttempts,
  type EngineFeedback,
  type PlatformOutcome,
} from "../../src/runtime/command-ledger.js";
import { PlatformOutcomeEvaluator } from "../../src/runtime/platform-outcome-evaluator.js";
import { ResourceLockManager } from "../../src/runtime/resource-lock-manager.js";
import {
  ExecutorCatalogStore,
  type ExecutorCatalogEntry,
} from "../../src/runtime/executor-catalog.js";
import { TaskGoalRuntime } from "../../src/runtime/runtime-manager-taskgoal.js";
import {
  agentCommandFromDispatchPlan,
  commandFromDispatchPlan,
  compileTaskGoalDispatchPlan,
  executorContractReadiness,
  platformOutcomeFromAgentCommandState,
  resourceLockIdsForDispatchPlan,
  taskGoalWithEffectiveSuccessCriteria,
} from "../../src/runtime/task-goal-dispatch.js";
import { taskGoalCoordinationAdmission } from "../../src/runtime/task-goal-coordination.js";
import { TaskGoalGraph } from "../../src/runtime/task-goal-graph.js";
import {
  createExecutorCatalogEntry,
  createRuntimeSnapshot,
  createTaskGoal,
  createTaskGoalPatch,
} from "../helpers/taskgoal-fakes.js";

describe("TaskGoal active loop primitives", () => {
  it("keeps launch commands in a distinct confirmation state until engine evidence arrives", () => {
    const ledger = new CommandLedger();
    const created = ledger.createPlanned({
      commandId: "cmd-launch-confirm",
      plan: {
        dispatchPlanId: "plan-launch-confirm",
        taskGoalId: "tg-launch-confirm",
        executorId: "exec.agent.748.wTWpSCUl",
        actionKeyword: "wTWpSCUl",
        targetRefs: ["772"],
        resourceSelectors: ["748"],
        params: { targetId: "772" },
        riskLevel: "high",
        approvalRequired: false,
        semanticKey: "launch:748:772",
      },
      tickId: 1,
    });
    expect(created.created).toBe(true);
    ledger.recordAck("cmd-launch-confirm", {
      status: "accepted",
      rawStatus: "dynamics_accepted",
    }, 2);
    expect(ledger.get("cmd-launch-confirm")?.status).toBe("waiting_launch_confirmation");

    const evidence = {
      kind: "launch_started",
      projectileAgentId: "748",
      targetId: "772",
      speed: 320,
    };
    ledger.recordLaunchConfirmation("cmd-launch-confirm", evidence, 3);
    expect(ledger.get("cmd-launch-confirm")).toMatchObject({
      status: "waiting_projectile_outcome",
      launchConfirmedAtTick: 3,
      launchEvidence: evidence,
    });
  });

  it("replans a launch that never receives authoritative launch evidence", () => {
    const ledger = new CommandLedger();
    ledger.createPlanned({
      commandId: "cmd-no-launch",
      plan: {
        dispatchPlanId: "plan-no-launch",
        taskGoalId: "tg-no-launch",
        executorId: "exec.agent.748.wTWpSCUl",
        actionKeyword: "wTWpSCUl",
        targetRefs: ["772"],
        resourceSelectors: ["748"],
        params: { targetId: "772" },
        riskLevel: "high",
        approvalRequired: false,
        semanticKey: "launch:748:772",
      },
      tickId: 1,
    });
    ledger.recordAck("cmd-no-launch", {
      status: "accepted",
      rawStatus: "dynamics_accepted",
    }, 2);
    const evaluator = new PlatformOutcomeEvaluator({
      launchConfirmationTimeoutTicks: 3,
      feedbackTimeoutTicks: 30,
    });
    const taskGoal = createTaskGoal({
      taskGoalId: "tg-no-launch",
      executorId: "exec.agent.748.wTWpSCUl",
      executorParams: { targetId: "772" },
      successCriteria: {
        targetId: "772",
        acceptedTargetEffects: ["destroyed"],
      },
    });
    const command = ledger.get("cmd-no-launch")!;

    expect(evaluator.evaluate({ taskGoal, command, feedback: [], tickId: 4 })).toMatchObject({
      result: "waiting",
      reason: "engine accepted command; waiting for authoritative launch confirmation",
    });
    expect(evaluator.evaluate({ taskGoal, command, feedback: [], tickId: 5 })).toMatchObject({
      result: "replan_required",
      attemptResult: "launch_not_established",
      nextAction: "replan",
    });
  });

  it("replans immediately when the engine reports an authoritative lost projectile", () => {
    const { ledger, taskGoal, commandId } = createLaunchedStrike();
    const terminal: EngineFeedback = {
      feedbackId: "event-projectile-lost",
      commandId,
      type: "projectile_terminal",
      payload: { evidence: {
        kind: "projectile_terminal",
        projectileAgentId: "748",
        intendedTargetId: "772",
        outcome: "lost",
        terminalReason: "lifespan_invalid",
      } },
      receivedAtTick: 5,
    };
    ledger.attachFeedback(commandId, terminal, 5);

    const outcome = new PlatformOutcomeEvaluator().evaluate({
      taskGoal,
      command: ledger.get(commandId)!,
      feedback: [terminal],
      tickId: 5,
    });

    expect(ledger.get(commandId)).toMatchObject({
      projectileTerminalAtTick: 5,
      projectileOutcome: "lost",
    });
    expect(outcome).toMatchObject({
      result: "replan_required",
      attemptResult: "lost",
      nextAction: "replan",
    });
  });

  it("uses an eight-tick reconciliation window after an intended-hit terminal", () => {
    const { ledger, taskGoal, commandId } = createLaunchedStrike();
    const terminal: EngineFeedback = {
      feedbackId: "event-projectile-hit",
      commandId,
      type: "projectile_terminal",
      payload: { evidence: {
        kind: "projectile_terminal",
        projectileAgentId: "748",
        intendedTargetId: "772",
        actualTargetId: "772",
        outcome: "hit_intended",
        terminalReason: "physical_hit",
      } },
      receivedAtTick: 5,
    };
    ledger.attachFeedback(commandId, terminal, 5);
    const evaluator = new PlatformOutcomeEvaluator();
    const input = { taskGoal, command: ledger.get(commandId)!, feedback: [terminal] };

    expect(evaluator.evaluate({ ...input, tickId: 12 })).toMatchObject({
      result: "waiting",
      attemptResult: "hit_expected",
    });
    expect(evaluator.evaluate({ ...input, tickId: 13 })).toMatchObject({
      result: "replan_required",
      attemptResult: "miss",
    });
  });

  it("completes an intended hit from the engine target-effect command event", () => {
    const { ledger, taskGoal, commandId } = createLaunchedStrike();
    const terminal: EngineFeedback = {
      feedbackId: "event-projectile-hit-with-effect",
      commandId,
      type: "projectile_terminal",
      payload: { evidence: {
        kind: "projectile_terminal",
        projectileAgentId: "748",
        intendedTargetId: "772",
        actualTargetId: "772",
        outcome: "hit_intended",
      } },
      receivedAtTick: 5,
    };
    const effect: EngineFeedback = {
      feedbackId: "event-target-effect",
      commandId,
      type: "target_effect",
      payload: { evidence: {
        kind: "target_effect",
        targetId: "772",
        effectState: "destroyed",
        effectSourceAgentId: "748",
      } },
      receivedAtTick: 5,
    };
    ledger.attachFeedback(commandId, terminal, 5);
    ledger.attachFeedback(commandId, effect, 5);

    const outcome = new PlatformOutcomeEvaluator().evaluate({
      taskGoal,
      command: ledger.get(commandId)!,
      feedback: [terminal, effect],
      tickId: 5,
    });

    expect(ledger.get(commandId)?.targetEffectAtTick).toBe(5);
    expect(outcome).toMatchObject({
      result: "succeeded",
      attemptResult: "hit_expected",
      actualTargetRefs: ["772"],
    });
  });

  it("reserves the 300-tick timeout for missing projectile terminal telemetry", () => {
    const { ledger, taskGoal, commandId } = createLaunchedStrike();
    const evaluator = new PlatformOutcomeEvaluator({ asynchronousEffectTimeoutTicks: 300 });
    const input = { taskGoal, command: ledger.get(commandId)!, feedback: [] as EngineFeedback[] };

    expect(evaluator.evaluate({ ...input, tickId: 302 })).toMatchObject({ result: "waiting" });
    expect(evaluator.evaluate({ ...input, tickId: 303 })).toMatchObject({
      result: "replan_required",
      attemptResult: "timeout",
    });
    expect(evaluator.evaluate({ ...input, tickId: 303 }).reason).toContain("terminal telemetry missing");
  });

  it("turns the engine launch_not_established error into deterministic replan", () => {
    const ledger = new CommandLedger();
    ledger.createPlanned({
      commandId: "cmd-launch-failed",
      plan: {
        dispatchPlanId: "plan-launch-failed",
        taskGoalId: "tg-launch-failed",
        executorId: "exec.agent.748.wTWpSCUl",
        actionKeyword: "wTWpSCUl",
        targetRefs: ["772"],
        resourceSelectors: ["748"],
        params: { targetId: "772" },
        riskLevel: "high",
        approvalRequired: false,
        semanticKey: "launch:748:772",
      },
      tickId: 1,
    });
    ledger.recordAck("cmd-launch-failed", {
      status: "accepted",
      rawStatus: "dynamics_accepted",
    }, 2);
    const feedback: EngineFeedback = {
      feedbackId: "event-launch-failed",
      commandId: "cmd-launch-failed",
      type: "failed",
      payload: { error: { code: "launch_not_established" } },
      receivedAtTick: 3,
    };
    const outcome = new PlatformOutcomeEvaluator().evaluate({
      taskGoal: createTaskGoal({ taskGoalId: "tg-launch-failed" }),
      command: ledger.get("cmd-launch-failed")!,
      feedback: [feedback],
      tickId: 3,
    });
    expect(outcome).toMatchObject({
      result: "replan_required",
      attemptResult: "launch_not_established",
      terminalFeedbackId: "event-launch-failed",
    });
  });

  it("does not infer V1 human approval from a missing high-risk executor contract", () => {
    const catalogEntry = createExecutorCatalogEntry({
      executorId: "exec.agent.lt2-01.launch",
      commandExecutorId: "exec.agent.lt2-01.wTWpSCUl",
      contractId: "contract.agent.lt2-01.wTWpSCUl.v1",
      contractRef: "contract.agent.lt2-01.wTWpSCUl.v1",
      engineAction: "wTWpSCUl",
      riskLevel: "high",
      catalogSource: "agent_api",
    });
    const plan = compileTaskGoalDispatchPlan({
      catalogEntry,
      taskGoal: createTaskGoal({ executorId: catalogEntry.executorId }),
      approvalPolicy: "explicit_contract_only",
    });

    expect(plan.approvalRequired).toBe(false);
    expect(compileTaskGoalDispatchPlan({
      catalogEntry,
      taskGoal: createTaskGoal({ executorId: catalogEntry.executorId }),
    }).approvalRequired).toBe(true);
    expect(executorContractReadiness(catalogEntry)).toMatchObject({
      ready: false,
      code: "executor_contract_unavailable",
    });
  });

  it("uses only the explicit executor contract approval policy", () => {
    const withoutApproval = createExecutorCatalogEntry({
      executorId: "exec.agent.lt2-01.launch",
      engineAction: "wTWpSCUl",
      riskLevel: "high",
      catalogSource: "agent_api",
      contract: createExecutorContract(false),
    });
    const withApproval = createExecutorCatalogEntry({
      ...withoutApproval,
      contract: createExecutorContract(true),
    });
    const taskGoal = createTaskGoal({ executorId: withoutApproval.executorId });

    expect(executorContractReadiness(withoutApproval)).toEqual({ ready: true });
    expect(compileTaskGoalDispatchPlan({
      catalogEntry: withoutApproval,
      taskGoal,
    }).approvalRequired).toBe(false);
    expect(compileTaskGoalDispatchPlan({
      catalogEntry: withApproval,
      taskGoal,
    }).approvalRequired).toBe(true);
  });

  it("DEV-TC-01: compiles a valid TaskGoal into a dispatch plan and command", () => {
    const taskGoal = createTaskGoal({
      taskGoalId: "tg-strike-001",
      executorId: "exec-strike",
      executorParams: {
        targetId: "target-001",
        LaunchWpk: "route0",
      },
    });
    const catalogEntry = createExecutorCatalogEntry({
      executorId: "exec-strike",
      contractId: "contract.exec-strike.v1",
      contractRef: "contract.exec-strike.v1",
      contractDigest: "sha256:exec-strike",
      invocationKind: "one_shot",
      engineAction: "releaseFireSuppressionBomb",
      instanceSelector: { instanceId: "asset-001" },
      resourceBindingPolicy: "executor_instance",
    });
    const plan = compileTaskGoalDispatchPlan({
      catalogEntry,
      taskGoal,
      snapshot: createRuntimeSnapshot({ snapshotRef: "snap-001" }),
    });
    const command = commandFromDispatchPlan(plan);

    expect(plan).toMatchObject({
      taskGoalId: "tg-strike-001",
      executorId: "exec-strike",
      actionKeyword: "releaseFireSuppressionBomb",
      targetRefs: ["target-001"],
      resourceSelectors: ["asset-001"],
      contractId: "contract.exec-strike.v1",
      contractDigest: "sha256:exec-strike",
      invocationKind: "one_shot",
      snapshotRef: "snap-001",
    });
    expect(resourceLockIdsForDispatchPlan(plan)).toEqual(["asset-001", "target:target-001"]);
    expect(command.payload).toMatchObject({
      action: "releaseFireSuppressionBomb",
      agent_id: "asset-001",
      params: expect.objectContaining({ targetId: "target-001" }),
    });
    expect(agentCommandFromDispatchPlan(plan)).toMatchObject({
      commandId: command.commandId,
      taskGoalId: "tg-strike-001",
      executorId: "exec-strike",
      contractId: "contract.exec-strike.v1",
      contractDigest: "sha256:exec-strike",
      agentId: "asset-001",
      params: expect.objectContaining({ targetId: "target-001" }),
      dryRun: false,
    });
  });

  it("bounds in-flight actions per coordination group while leaving independent targets parallel", () => {
    const graph = new TaskGoalGraph();
    const group = createTaskGoal({
      taskGoalId: "clear-site", kind: "milestone", executorId: "", state: "validating",
      executionMode: "parallel", maxConcurrency: 2, completionPolicy: "all",
      coordinationGroupId: "site-clearance", decompositionStatus: "sealed",
    });
    const active = createTaskGoal({
      taskGoalId: "strike-a", parentTaskGoalId: group.taskGoalId,
      coordinationGroupId: "site-clearance", state: "waiting_engine_feedback",
    });
    const candidate = createTaskGoal({
      taskGoalId: "strike-b", parentTaskGoalId: group.taskGoalId,
      coordinationGroupId: "site-clearance", state: "validated",
    });
    graph.restore({ revision: 1, goals: [group, active, candidate] });
    expect(taskGoalCoordinationAdmission(graph, candidate)).toEqual({
      allowed: true, groupId: "site-clearance", limit: 2, active: 1,
    });
    graph.restore({ revision: 2, goals: [{ ...group, maxConcurrency: 1 }, active, candidate] });
    expect(taskGoalCoordinationAdmission(graph, candidate)).toEqual({
      allowed: false, groupId: "site-clearance", limit: 1, active: 1,
    });
  });

  it("maps runtime NewHeading TaskGoals to the direct AgentCommand point-flight contract", () => {
    const taskGoal = createTaskGoal({
      taskGoalId: "tg-observe-001",
      executorId: "runtime-action:233169447719174205:NewHeading",
      executorParams: {
        targetId: "fire-source-001",
        params: ["119.990423", "30.785665", "200", "0", "0"],
      },
    });
    const catalogEntry = createExecutorCatalogEntry({
      executorId: taskGoal.executorId,
      commandExecutorId: "exec.uavctbr.point_flight",
      contractId: "contract.uavctbr.point_flight.v1",
      contractRef: "contract.uavctbr.point_flight.v1",
      invocationKind: "repeatable",
      engineAction: "NewHeading",
      instanceSelector: { instanceId: "233169447719174205" },
      resourceBindingPolicy: "executor_instance",
    });
    const plan = compileTaskGoalDispatchPlan({
      catalogEntry,
      taskGoal,
      snapshot: createRuntimeSnapshot({ snapshotRef: "snap-001" }),
    });

    expect(agentCommandFromDispatchPlan(plan)).toMatchObject({
      taskGoalId: "tg-observe-001",
      executorId: "exec.uavctbr.point_flight",
      contractId: "contract.uavctbr.point_flight.v1",
      agentId: "233169447719174205",
      params: {
        point_lon: 119.990423,
        point_lat: 30.785665,
        point_hgt: 200,
      },
      dryRun: false,
    });
  });

  it("preserves Location params for live Agent NewHeading contracts", () => {
    const taskGoal = createTaskGoal({
      taskGoalId: "tg-observe-live-001",
      executorId: "runtime-action:233169447719174202:runtime_NewHeading",
      executorParams: {
        targetId: "233169447719174208",
        params: ["119.878183", "30.695138", "200", "0", "0"],
      },
    });
    const catalogEntry = createExecutorCatalogEntry({
      executorId: taskGoal.executorId,
      commandExecutorId: "exec.agent.233169447719174202.NewHeading",
      contractId: "contract.agent.233169447719174202.NewHeading.v1",
      contractRef: "contract.agent.233169447719174202.NewHeading.v1",
      invocationKind: "repeatable",
      engineAction: "NewHeading",
      instanceSelector: { instanceId: "233169447719174202" },
      resourceBindingPolicy: "executor_instance",
      paramSchema: {
        type: "object",
        additionalProperties: false,
        properties: {
          params: {
            type: "array",
            items: { type: "string" },
            lavicType: "Location",
          },
        },
        required: ["params"],
      },
    });
    const plan = compileTaskGoalDispatchPlan({
      catalogEntry,
      taskGoal,
      snapshot: createRuntimeSnapshot({ snapshotRef: "snap-live-001" }),
    });

    expect(agentCommandFromDispatchPlan(plan)).toMatchObject({
      executorId: "exec.agent.233169447719174202.NewHeading",
      agentId: "233169447719174202",
      params: {
        params: ["119.878183", "30.695138", "200", "0", "0"],
      },
    });
  });

  it("lets LaViC resolve wTWpSCUl Location from targetId instead of dispatching an incomplete coordinate", () => {
    const catalogEntry = createExecutorCatalogEntry({
      executorId: "exec.agent.yj91-01.wTWpSCUl",
      engineAction: "wTWpSCUl",
      instanceSelector: { instanceId: "yj91-01" },
      paramSchema: {
        type: "object",
        additionalProperties: false,
        properties: {
          targetId: { type: "string" },
          Location: {
            type: "array",
            items: { type: "string" },
            lavicType: "Location",
          },
        },
        required: ["targetId", "Location"],
      },
    });
    const plan = compileTaskGoalDispatchPlan({
      catalogEntry,
      taskGoal: createTaskGoal({
        executorId: catalogEntry.executorId,
        executorParams: {
          targetId: "radar-001",
          Location: ["120.929125", "24.820175"],
        },
      }),
    });
    const validation = new ExecutorCatalogStore().validateExecutorParams(
      catalogEntry,
      plan.params,
    );

    expect(plan.params).toEqual({ targetId: "radar-001" });
    expect(agentCommandFromDispatchPlan(plan).params).toEqual({ targetId: "radar-001" });
    expect(validation).toEqual({ ok: true, errors: [] });
  });

  it("always lets LaViC resolve wTWpSCUl Location from the current target state", () => {
    const catalogEntry = createExecutorCatalogEntry({
      executorId: "exec.agent.yj91-01.wTWpSCUl",
      engineAction: "wTWpSCUl",
      instanceSelector: { instanceId: "yj91-01" },
      paramSchema: {
        type: "object",
        properties: {
          targetId: { type: "string" },
          Location: { type: "array", lavicType: "Location" },
        },
        required: ["targetId", "Location"],
      },
    });
    const location = ["120.929125", "24.820175", "1500", "0", "120"];
    const plan = compileTaskGoalDispatchPlan({
      catalogEntry,
      taskGoal: createTaskGoal({
        executorId: catalogEntry.executorId,
        executorParams: { targetId: "radar-001", Location: location },
      }),
    });

    expect(plan.params).toEqual({ targetId: "radar-001" });
  });

  it("DEV-TC-02: accepted ACK enters waiting_feedback and does not complete the TaskGoal", () => {
    const { ledger, entry } = createAcceptedLedgerEntry();
    const accepted = ledger.recordAck(
      entry.commandId,
      { status: "accepted", rawStatus: "APPLIED", handledBy: "test" },
      2,
    )!;
    const evaluator = new PlatformOutcomeEvaluator({ feedbackTimeoutTicks: 5 });
    const outcome = evaluator.evaluate({
      taskGoal: createTaskGoal({ state: "waiting_engine_feedback" }),
      command: accepted,
      feedback: [],
      tickId: 3,
    });

    expect(accepted.status).toBe("waiting_feedback");
    expect(outcome.result).toBe("waiting");
    expect(ledger.isTerminal(accepted.status)).toBe(false);
  });

  it("DEV-TC-03: rejects conflicting active locks for the same resource", () => {
    const locks = new ResourceLockManager();
    const first = locks.acquire({
      resourceIds: ["asset-001"],
      commandId: "cmd-001",
      taskGoalId: "tg-001",
      targetRefs: ["target-001"],
      tickId: 1,
    });
    const second = locks.acquire({
      resourceIds: ["asset-001"],
      commandId: "cmd-002",
      taskGoalId: "tg-002",
      targetRefs: ["target-002"],
      tickId: 1,
    });

    expect(first.ok).toBe(true);
    expect(second.ok).toBe(false);
    if (!second.ok) {
      expect(second.conflicts[0]).toMatchObject({
        resourceId: "asset-001",
        heldByCommandId: "cmd-001",
        heldByTaskGoalId: "tg-001",
      });
    }
  });

  it("DEV-TC-04: rejected dispatch fails the ledger path and releases locks", () => {
    const { ledger, entry } = createAcceptedLedgerEntry();
    const locks = new ResourceLockManager();
    const acquired = locks.acquire({
      resourceIds: ["asset-001"],
      commandId: entry.commandId,
      taskGoalId: entry.taskGoalId,
      tickId: 1,
    });
    expect(acquired.ok).toBe(true);

    const rejected = ledger.recordAck(
      entry.commandId,
      { status: "rejected", rawStatus: "DENIED", errors: [{ code: "policy" }] },
      2,
    )!;
    const outcome = new PlatformOutcomeEvaluator().evaluate({
      taskGoal: createTaskGoal({ taskGoalId: entry.taskGoalId }),
      command: rejected,
      feedback: [],
      tickId: 2,
    });
    ledger.recordOutcome(entry.commandId, outcome);
    const released = locks.releaseByCommand(entry.commandId, 2, "dispatch_rejected");

    expect(rejected.status).toBe("engine_rejected");
    expect(outcome.result).toBe("failed");
    expect(ledger.get(entry.commandId)?.status).toBe("failed");
    expect(released).toHaveLength(1);
    expect(locks.isLocked("asset-001")).toBe(false);
  });

  it("DEV-TC-05: successful engine feedback completes the command with evidence", () => {
    const { ledger, entry } = createAcceptedLedgerEntry();
    const accepted = ledger.recordAck(
      entry.commandId,
      { status: "accepted", rawStatus: "APPLIED" },
      2,
    )!;
    const feedback: EngineFeedback = {
      feedbackId: "evt-success-001",
      commandId: entry.commandId,
      type: "target_destroyed",
      payload: { eventType: "target_destroyed", status: "completed" },
      receivedAtTick: 4,
    };
    ledger.attachFeedback(entry.commandId, feedback, 4);
    const outcome = new PlatformOutcomeEvaluator().evaluate({
      taskGoal: createTaskGoal({
        taskGoalId: entry.taskGoalId,
        successCriteria: { eventType: "target_destroyed" },
      }),
      command: ledger.get(entry.commandId) ?? accepted,
      feedback: [feedback],
      tickId: 4,
    });
    ledger.recordOutcome(entry.commandId, outcome);

    expect(outcome.result).toBe("succeeded");
    expect(outcome.evidenceRefs).toEqual(["evt-success-001"]);
    expect(ledger.get(entry.commandId)?.status).toBe("completed");
  });

  it("DEV-TC-06: terminal feedback that misses criteria requires replanning", () => {
    const { ledger, entry } = createAcceptedLedgerEntry();
    ledger.recordAck(entry.commandId, { status: "accepted", rawStatus: "APPLIED" }, 2);
    const feedback: EngineFeedback = {
      feedbackId: "evt-mismatch-001",
      commandId: entry.commandId,
      type: "completed",
      payload: { eventType: "completed", status: "completed" },
      receivedAtTick: 3,
    };
    const outcome = new PlatformOutcomeEvaluator().evaluate({
      taskGoal: createTaskGoal({
        taskGoalId: entry.taskGoalId,
        successCriteria: { eventType: "target_destroyed" },
      }),
      command: ledger.get(entry.commandId)!,
      feedback: [feedback],
      tickId: 3,
    });

    expect(outcome.result).toBe("replan_required");
    expect(outcome.evidenceRefs).toEqual(["evt-mismatch-001"]);
  });

  it("does not complete a strike from action completion without target-effect evidence", () => {
    const { ledger, entry } = createAcceptedLedgerEntry();
    const accepted = ledger.recordAck(
      entry.commandId,
      { status: "accepted", rawStatus: "succeeded" },
      2,
    )!;
    const actionCompleted: EngineFeedback = {
      feedbackId: "evt-action-completed",
      commandId: entry.commandId,
      type: "succeeded",
      payload: {
        reason: "action_completed:wTWpSCUl",
        targetId: "radar-001",
      },
      receivedAtTick: 3,
    };
    const taskGoal = createTaskGoal({
      taskGoalId: entry.taskGoalId,
      successCriteria: {
        events: ["action_completed:wTWpSCUl"],
        targetId: "radar-001",
        acceptedTargetEffects: ["destroyed", "disabled", "invalid"],
      },
    });
    const evaluator = new PlatformOutcomeEvaluator({ feedbackTimeoutTicks: 30 });

    const waiting = evaluator.evaluate({
      taskGoal,
      command: accepted,
      feedback: [actionCompleted],
      snapshot: createRuntimeSnapshot({
        targets: [{ targetId: "radar-001", effectState: "scan_inactive" }],
      }),
      tickId: 4,
    });
    const destroyed = evaluator.evaluate({
      taskGoal,
      command: accepted,
      feedback: [actionCompleted, {
        feedbackId: "evt-target-destroyed",
        type: "target_destroyed",
        payload: { targetId: "radar-001", eventType: "target_destroyed" },
        receivedAtTick: 5,
      }],
      snapshot: createRuntimeSnapshot({ targets: [] }),
      tickId: 5,
    });

    expect(waiting.result).toBe("waiting");
    expect(destroyed.result).toBe("succeeded");
  });

  it("completes an attributed strike when the one-shot executor has disappeared after impact", () => {
    const { ledger, entry } = createAcceptedLedgerEntry();
    const accepted = ledger.recordAck(
      entry.commandId,
      { status: "accepted", rawStatus: "succeeded" },
      2,
    )!;
    const actionCompleted: EngineFeedback = {
      feedbackId: "evt-action-completed-before-impact",
      commandId: entry.commandId,
      type: "succeeded",
      payload: { reason: "action_completed:wTWpSCUl" },
      receivedAtTick: 3,
    };
    const targetDestroyed: EngineFeedback = {
      feedbackId: "evt-attributed-target-destroyed",
      type: "target_destroyed",
      payload: {
        targetId: "target-001",
        effectState: "destroyed",
        effectSourceAgentId: "asset-001",
      },
      receivedAtTick: 43,
    };

    const outcome = new PlatformOutcomeEvaluator().evaluate({
      taskGoal: createTaskGoal({
        taskGoalId: entry.taskGoalId,
        executorId: "exec.agent.asset-001.wTWpSCUl",
        successCriteria: {
          events: ["action_completed:wTWpSCUl"],
          targetId: "target-001",
          acceptedTargetEffects: ["destroyed", "disabled", "invalid"],
          effectResourceId: "asset-001",
          requiredPlatformEffects: ["detached"],
        },
      }),
      command: accepted,
      feedback: [actionCompleted, targetDestroyed],
      snapshot: createRuntimeSnapshot({ platforms: [], targets: [] }),
      tickId: 43,
    });

    expect(outcome).toMatchObject({
      result: "succeeded",
      attemptResult: "hit_expected",
      expectedTargetRefs: ["target-001"],
      actualTargetRefs: ["target-001"],
      terminalFeedbackId: "evt-attributed-target-destroyed",
    });
  });

  it("uses terminal evidence from any duplicate observation of the expected target", () => {
    const { ledger, entry } = createAcceptedLedgerEntry();
    const accepted = ledger.recordAck(
      entry.commandId,
      { status: "accepted", rawStatus: "succeeded" },
      2,
    )!;
    const actionCompleted: EngineFeedback = {
      feedbackId: "evt-action-completed-duplicate-observation",
      commandId: entry.commandId,
      type: "succeeded",
      payload: { reason: "action_completed:wTWpSCUl" },
      receivedAtTick: 3,
    };

    const outcome = new PlatformOutcomeEvaluator().evaluate({
      taskGoal: createTaskGoal({
        taskGoalId: entry.taskGoalId,
        successCriteria: {
          events: ["action_completed:wTWpSCUl"],
          targetId: "target-001",
          acceptedTargetEffects: ["destroyed"],
          requiredPlatformEffects: ["detached"],
        },
      }),
      command: accepted,
      feedback: [actionCompleted],
      snapshot: createRuntimeSnapshot({
        platforms: [],
        targets: [
          { targetId: "target-001", status: "running", sourceAgentId: "observer-a" },
          {
            targetId: "target-001",
            effectState: "destroyed",
            effectSourceAgentId: "asset-001",
            sourceAgentId: "observer-b",
          },
        ],
      }),
      tickId: 43,
    });

    expect(outcome.result).toBe("succeeded");
  });

  it("attributes an off-target terminal effect to the command by weapon instance", () => {
    const { ledger, entry } = createAcceptedLedgerEntry();
    ledger.recordAck(entry.commandId, { status: "accepted", rawStatus: "APPLIED" }, 2);
    const feedback: EngineFeedback = {
      feedbackId: "evt-off-target",
      type: "target_destroyed",
      payload: {
        eventType: "target_destroyed",
        targetId: "target-other",
        effectState: "destroyed",
        effectReason: "physical_hit",
        effectSourceAgentId: "asset-001",
      },
      receivedAtTick: 4,
    };

    expect(feedbackMatchesLedgerEntry(feedback, ledger.get(entry.commandId)!)).toBe(true);
    ledger.attachFeedback(entry.commandId, feedback, 4);
    const outcome = new PlatformOutcomeEvaluator().evaluate({
      taskGoal: createTaskGoal({
        taskGoalId: entry.taskGoalId,
        successCriteria: {
          targetId: "target-001",
          acceptedTargetEffects: ["destroyed"],
        },
      }),
      command: ledger.get(entry.commandId)!,
      feedback: [feedback],
      tickId: 4,
    });
    ledger.recordOutcome(entry.commandId, outcome);

    expect(outcome).toMatchObject({
      result: "replan_required",
      attemptResult: "off_target",
      expectedTargetRefs: ["target-001"],
      actualTargetRefs: ["target-other"],
      effectSourceAgentIds: ["asset-001"],
      terminalFeedbackId: "evt-off-target",
    });
    expect(ledger.get(entry.commandId)).toMatchObject({
      attemptResult: "off_target",
      actualTargetRefs: ["target-other"],
      effectSourceAgentIds: ["asset-001"],
    });
  });

  it("records an attributed area-effect hit on another opposing target as mission contribution", () => {
    const { ledger, entry } = createAcceptedLedgerEntry();
    ledger.recordAck(entry.commandId, { status: "accepted", rawStatus: "APPLIED" }, 2);
    const feedback: EngineFeedback = {
      feedbackId: "evt-area-contribution",
      type: "target_destroyed",
      payload: {
        eventType: "target_destroyed",
        targetId: "target-nearby",
        effectState: "destroyed",
        effectSourceAgentId: "asset-001",
      },
      receivedAtTick: 4,
    };
    const outcome = new PlatformOutcomeEvaluator().evaluate({
      taskGoal: createTaskGoal({
        taskGoalId: entry.taskGoalId,
        successCriteria: { targetId: "target-001", acceptedTargetEffects: ["destroyed"] },
      }),
      command: ledger.get(entry.commandId)!,
      feedback: [feedback],
      snapshot: createRuntimeSnapshot({
        targets: [{
          targetId: "target-nearby",
          affiliation: "opposing",
          type: "terminal_effect",
          effectState: "destroyed",
        }],
      }),
      tickId: 4,
    });
    ledger.recordOutcome(entry.commandId, outcome);

    expect(outcome).toMatchObject({
      result: "replan_required",
      attemptResult: "off_target",
      actualTargetRefs: ["target-nearby"],
      contributionTargetRefs: ["target-nearby"],
    });
    expect(outcome.reason).toContain("area effect contributed");
    expect(summarizeTaskGoalAttempts(ledger.list())).toMatchObject({
      offTargetAttemptCount: 1,
      productiveOffTargetAttemptCount: 1,
    });
  });

  it("succeeds when one impact affects both the expected target and a nearby target", () => {
    const { ledger, entry } = createAcceptedLedgerEntry();
    ledger.recordAck(entry.commandId, { status: "accepted", rawStatus: "APPLIED" }, 2);
    const nearbyEffect: EngineFeedback = {
      feedbackId: "evt-nearby-destroyed",
      type: "target_destroyed",
      payload: {
        targetId: "target-other",
        effectState: "destroyed",
        effectSourceAgentId: "asset-001",
      },
      receivedAtTick: 4,
    };
    const expectedEffect: EngineFeedback = {
      feedbackId: "evt-expected-destroyed",
      type: "target_destroyed",
      payload: {
        targetId: "target-001",
        effectState: "destroyed",
        effectSourceAgentId: "asset-001",
      },
      receivedAtTick: 4,
    };

    const outcome = new PlatformOutcomeEvaluator().evaluate({
      taskGoal: createTaskGoal({
        taskGoalId: entry.taskGoalId,
        successCriteria: {
          targetId: "target-001",
          acceptedTargetEffects: ["destroyed"],
        },
      }),
      command: ledger.get(entry.commandId)!,
      feedback: [nearbyEffect, expectedEffect],
      tickId: 4,
    });

    expect(outcome).toMatchObject({
      result: "succeeded",
      attemptResult: "hit_expected",
      expectedTargetRefs: ["target-001"],
      actualTargetRefs: ["target-001"],
      effectSourceAgentIds: ["asset-001"],
      terminalFeedbackId: "evt-expected-destroyed",
    });
  });

  it("does not attribute another weapon's off-target effect to this command", () => {
    const { ledger, entry } = createAcceptedLedgerEntry();
    const feedback: EngineFeedback = {
      feedbackId: "evt-other-weapon",
      type: "target_destroyed",
      payload: {
        targetId: "target-other",
        effectState: "destroyed",
        effectSourceAgentId: "asset-999",
      },
      receivedAtTick: 4,
    };

    expect(feedbackMatchesLedgerEntry(feedback, ledger.get(entry.commandId)!)).toBe(false);
  });

  it("closes the objective when another concurrent weapon destroys the expected target", () => {
    const { ledger, entry } = createAcceptedLedgerEntry();
    ledger.recordAck(entry.commandId, { status: "accepted", rawStatus: "APPLIED" }, 2);
    const feedback: EngineFeedback = {
      feedbackId: "evt-expected-target-external",
      type: "target_destroyed",
      payload: {
        targetId: "target-001",
        effectState: "destroyed",
        effectSourceAgentId: "asset-other",
      },
      receivedAtTick: 4,
    };

    const outcome = new PlatformOutcomeEvaluator({ feedbackTimeoutTicks: 2 }).evaluate({
      taskGoal: createTaskGoal({
        taskGoalId: entry.taskGoalId,
        successCriteria: {
          targetId: "target-001",
          acceptedTargetEffects: ["destroyed"],
        },
      }),
      command: ledger.get(entry.commandId)!,
      feedback: [feedback],
      tickId: 4,
    });

    expect(outcome).toMatchObject({
      result: "succeeded",
      attemptResult: "objective_satisfied_external",
      expectedTargetRefs: ["target-001"],
      actualTargetRefs: ["target-001"],
      effectSourceAgentIds: ["asset-other"],
    });
  });

  it("treats destruction of the assigned weapon as a lost strike attempt", () => {
    const { ledger, entry } = createAcceptedLedgerEntry();
    ledger.recordAck(entry.commandId, { status: "accepted", rawStatus: "APPLIED" }, 2);
    const feedback: EngineFeedback = {
      feedbackId: "evt-weapon-destroyed",
      type: "target_destroyed",
      payload: {
        targetId: "asset-001",
        effectState: "destroyed",
        effectSourceAgentId: "enemy-interceptor-001",
      },
      receivedAtTick: 4,
    };

    expect(feedbackMatchesLedgerEntry(feedback, ledger.get(entry.commandId)!)).toBe(true);
    const outcome = new PlatformOutcomeEvaluator().evaluate({
      taskGoal: createTaskGoal({
        taskGoalId: entry.taskGoalId,
        successCriteria: {
          targetId: "target-001",
          acceptedTargetEffects: ["destroyed"],
        },
      }),
      command: ledger.get(entry.commandId)!,
      feedback: [feedback],
      tickId: 4,
    });

    expect(outcome).toMatchObject({
      result: "replan_required",
      attemptResult: "lost",
      actualTargetRefs: ["asset-001"],
    });
  });

  it("recovers an off-target attempt from persistent snapshot effects after the event window is missed", () => {
    const { ledger, entry } = createAcceptedLedgerEntry();
    ledger.recordAck(entry.commandId, { status: "accepted", rawStatus: "dynamics_accepted" }, 2);

    const outcome = new PlatformOutcomeEvaluator().evaluate({
      taskGoal: createTaskGoal({
        taskGoalId: entry.taskGoalId,
        successCriteria: {
          targetId: "target-001",
          acceptedTargetEffects: ["destroyed", "disabled", "invalid"],
        },
      }),
      command: ledger.get(entry.commandId)!,
      feedback: [],
      snapshot: createRuntimeSnapshot({
        snapshotRef: "snap-after-impact",
        targets: [
          {
            targetId: "asset-001",
            type: "terminal_effect",
            effectState: "destroyed",
            eventType: "target_destroyed",
            effectSourceAgentId: "enemy-001",
          },
          {
            targetId: "target-other",
            type: "terminal_effect",
            effectState: "destroyed",
            eventType: "target_destroyed",
            effectSourceAgentId: "asset-001",
          },
          { targetId: "target-001", engineStatus: "running" },
        ],
      }),
      tickId: 40,
    });

    expect(outcome).toMatchObject({
      result: "replan_required",
      attemptResult: "off_target",
      expectedTargetRefs: ["target-001"],
      actualTargetRefs: ["target-other"],
      effectSourceAgentIds: ["asset-001"],
    });
    expect(outcome.evidenceRefs).toEqual([
      "snapshot:snap-after-impact:target:target-other",
    ]);
  });

  it("keeps a TaskGoal executing while another concurrent strike attempt is active", () => {
    const ledger = new CommandLedger();
    const makeEntry = (executorId: string, assetId: string) => {
      const taskGoal = createTaskGoal({
        taskGoalId: "tg-concurrent-strike",
        executorId,
        executorParams: { targetId: "ecs-001" },
      });
      const plan = compileTaskGoalDispatchPlan({
        taskGoal,
        catalogEntry: createExecutorCatalogEntry({
          executorId,
          engineAction: "strike",
          instanceSelector: { instanceId: assetId },
        }),
      });
      const command = commandFromDispatchPlan(plan);
      const created = ledger.createPlanned({ commandId: command.commandId, plan, tickId: 1 });
      if (!created.created) throw new Error("expected command creation");
      ledger.recordResourcesLocked(command.commandId, [assetId], 1);
      ledger.recordDispatchAttempt(command.commandId, 1);
      ledger.recordAck(command.commandId, { status: "accepted", rawStatus: "APPLIED" }, 2);
      return command.commandId;
    };
    const activeCommandId = makeEntry("exec-strike-a", "weapon-a");
    const offTargetCommandId = makeEntry("exec-strike-b", "weapon-b");
    const offTargetOutcome: PlatformOutcome = {
      outcomeId: "outcome-off-target",
      taskGoalId: "tg-concurrent-strike",
      commandId: offTargetCommandId,
      result: "replan_required",
      reason: "assigned weapon affected unexpected target",
      evidenceRefs: ["evt-off-target"],
      nextAction: "replan",
      attemptResult: "off_target",
      expectedTargetRefs: ["ecs-001"],
      actualTargetRefs: ["launcher-001"],
      effectSourceAgentIds: ["weapon-b"],
      terminalFeedbackId: "evt-off-target",
      evaluatedAtTick: 5,
    };
    ledger.recordOutcome(offTargetCommandId, offTargetOutcome);

    expect(aggregateTaskGoalOutcome(ledger.list())).toBeUndefined();
    expect(summarizeTaskGoalAttempts(ledger.list())).toMatchObject({
      attemptCount: 2,
      activeAttemptCount: 1,
      failedAttemptCount: 1,
      offTargetAttemptCount: 1,
    });

    ledger.recordOutcome(activeCommandId, {
      outcomeId: "outcome-miss",
      taskGoalId: "tg-concurrent-strike",
      commandId: activeCommandId,
      result: "replan_required",
      reason: "assigned weapon ended without target effect: miss",
      evidenceRefs: ["evt-miss"],
      nextAction: "replan",
      attemptResult: "miss",
      evaluatedAtTick: 6,
    });

    expect(aggregateTaskGoalOutcome(ledger.list())).toMatchObject({
      result: "replan_required",
      commandId: activeCommandId,
    });
  });

  it("requires matching effect source when concurrent weapons attack the same target", () => {
    const { ledger, entry } = createAcceptedLedgerEntry();
    const accepted = ledger.recordAck(
      entry.commandId,
      { status: "accepted", rawStatus: "APPLIED" },
      2,
    )!;
    const taskGoal = createTaskGoal({
      taskGoalId: entry.taskGoalId,
      successCriteria: {
        targetId: "target-001",
        acceptedTargetEffects: ["destroyed"],
      },
    });
    const evaluator = new PlatformOutcomeEvaluator({ feedbackTimeoutTicks: 30 });

    const otherWeapon = evaluator.evaluate({
      taskGoal,
      command: accepted,
      feedback: [],
      snapshot: createRuntimeSnapshot({
        targets: [{
          targetId: "target-001",
          effectState: "destroyed",
          effectSourceAgentId: "asset-999",
        }],
      }),
      tickId: 3,
    });
    const assignedWeapon = evaluator.evaluate({
      taskGoal,
      command: accepted,
      feedback: [],
      snapshot: createRuntimeSnapshot({
        targets: [{
          targetId: "target-001",
          effectState: "destroyed",
          effectSourceAgentId: "asset-001",
        }],
      }),
      tickId: 3,
    });

    expect(otherWeapon.result).toBe("waiting");
    expect(assignedWeapon.result).toBe("succeeded");
  });

  it("requests replanning when completion feedback never gains required target-effect evidence", () => {
    const { ledger, entry } = createAcceptedLedgerEntry();
    const accepted = ledger.recordAck(
      entry.commandId,
      { status: "accepted", rawStatus: "succeeded" },
      2,
    )!;
    const outcome = new PlatformOutcomeEvaluator({
      feedbackTimeoutTicks: 3,
      asynchronousEffectTimeoutTicks: 3,
    }).evaluate({
      taskGoal: createTaskGoal({
        taskGoalId: entry.taskGoalId,
        successCriteria: {
          events: ["action_completed:wTWpSCUl"],
          targetId: "radar-001",
          acceptedTargetEffects: ["destroyed"],
        },
      }),
      command: accepted,
      feedback: [{
        feedbackId: "evt-action-completed",
        commandId: entry.commandId,
        type: "succeeded",
        payload: { reason: "action_completed:wTWpSCUl", targetId: "radar-001" },
        receivedAtTick: 3,
      }],
      snapshot: createRuntimeSnapshot({
        targets: [{ targetId: "radar-001", effectState: "scan_inactive" }],
      }),
      tickId: 5,
    });

    expect(outcome.result).toBe("replan_required");
    expect(outcome.reason).toContain("did not satisfy TaskGoal success criteria");
  });

  it("uses a finite default timeout for asynchronous target effects", () => {
    const { ledger, entry } = createAcceptedLedgerEntry();
    const accepted = ledger.recordAck(
      entry.commandId,
      { status: "accepted", rawStatus: "succeeded" },
      2,
    )!;
    const outcome = new PlatformOutcomeEvaluator({ feedbackTimeoutTicks: 3 }).evaluate({
      taskGoal: createTaskGoal({
        taskGoalId: entry.taskGoalId,
        successCriteria: {
          events: ["action_completed:wTWpSCUl"],
          targetId: "radar-001",
          acceptedTargetEffects: ["destroyed", "disabled", "invalid"],
        },
      }),
      command: accepted,
      feedback: [{
        feedbackId: "evt-action-completed",
        commandId: entry.commandId,
        type: "succeeded",
        payload: { reason: "action_completed:wTWpSCUl", targetId: "radar-001" },
        receivedAtTick: 3,
      }],
      snapshot: createRuntimeSnapshot({ targets: [] }),
      tickId: 5_000,
    });

    expect(outcome.result).toBe("replan_required");
    expect(outcome.reason).toContain("did not satisfy TaskGoal success criteria");
  });

  it("keeps waiting within the default asynchronous target-effect window", () => {
    const { ledger, entry } = createAcceptedLedgerEntry();
    const accepted = ledger.recordAck(
      entry.commandId,
      { status: "accepted", rawStatus: "succeeded" },
      2,
    )!;
    const outcome = new PlatformOutcomeEvaluator({ feedbackTimeoutTicks: 30 }).evaluate({
      taskGoal: createTaskGoal({
        taskGoalId: entry.taskGoalId,
        successCriteria: {
          events: ["action_completed:wTWpSCUl"],
          targetId: "target-001",
          acceptedTargetEffects: ["destroyed", "disabled", "invalid"],
        },
      }),
      command: accepted,
      feedback: [{
        feedbackId: "evt-action-completed",
        commandId: entry.commandId,
        type: "succeeded",
        payload: { reason: "action_completed:wTWpSCUl", targetId: "target-001" },
        receivedAtTick: 3,
      }],
      snapshot: createRuntimeSnapshot({ targets: [] }),
      tickId: 100,
    });

    expect(outcome.result).toBe("waiting");
    expect(outcome.reason).toContain("waiting for asynchronous success criteria");
  });

  it("waits through the asynchronous effect window before classifying a disappeared executor as lost", () => {
    const { ledger, entry } = createAcceptedLedgerEntry();
    const accepted = ledger.recordAck(
      entry.commandId,
      { status: "accepted", rawStatus: "succeeded" },
      2,
    )!;
    const evaluator = new PlatformOutcomeEvaluator({
      feedbackTimeoutTicks: 30,
      asynchronousEffectTimeoutTicks: 300,
    });
    const input = {
      taskGoal: createTaskGoal({
        taskGoalId: entry.taskGoalId,
        successCriteria: {
          events: ["action_completed:wTWpSCUl"],
          targetId: "target-001",
          acceptedTargetEffects: ["destroyed", "disabled", "invalid"],
        },
      }),
      command: accepted,
      feedback: [{
        feedbackId: "evt-action-completed",
        commandId: entry.commandId,
        type: "succeeded",
        payload: { reason: "action_completed:wTWpSCUl", targetId: "target-001" },
        receivedAtTick: 3,
      }],
      snapshot: createRuntimeSnapshot({
        snapshotRef: "snap-after-weapon-exit",
        platforms: [],
        tracks: [{
          trackId: "track-target-001",
          targetId: "target-001",
          status: "confirmed",
          discoveryStatus: "stable",
        }],
      }),
      tickId: 32,
    };
    const waiting = evaluator.evaluate(input);
    const outcome = evaluator.evaluate({ ...input, tickId: 302 });

    expect(waiting.result).toBe("waiting");
    expect(outcome).toMatchObject({
      result: "replan_required",
      attemptResult: "lost",
      expectedTargetRefs: ["target-001"],
      actualTargetRefs: [],
      effectSourceAgentIds: ["asset-001"],
    });
    expect(outcome.reason).toContain("after 300 tick(s)");
  });

  it("uses an explicit engine platform terminal state without waiting for the absence timeout", () => {
    const { ledger, entry } = createAcceptedLedgerEntry();
    const accepted = ledger.recordAck(
      entry.commandId,
      { status: "accepted", rawStatus: "succeeded" },
      2,
    )!;
    const outcome = new PlatformOutcomeEvaluator({
      feedbackTimeoutTicks: 30,
      asynchronousEffectTimeoutTicks: 300,
    }).evaluate({
      taskGoal: createTaskGoal({
        taskGoalId: entry.taskGoalId,
        successCriteria: {
          events: ["action_completed:wTWpSCUl"],
          targetId: "target-001",
          acceptedTargetEffects: ["destroyed", "disabled", "invalid"],
        },
      }),
      command: accepted,
      feedback: [{
        feedbackId: "evt-action-completed-explicit-terminal",
        commandId: entry.commandId,
        type: "succeeded",
        payload: { reason: "action_completed:wTWpSCUl", targetId: "target-001" },
        receivedAtTick: 3,
      }],
      snapshot: createRuntimeSnapshot({
        snapshotRef: "snap-explicit-weapon-terminal",
        platforms: [{
          id: "asset-001",
          status: "removed",
          effectState: "invalid",
          effectReason: "lifespan_invalid",
        }],
        tracks: [{
          trackId: "track-target-001",
          targetId: "target-001",
          status: "confirmed",
          discoveryStatus: "stable",
        }],
      }),
      tickId: 32,
    });

    expect(outcome).toMatchObject({
      result: "replan_required",
      attemptResult: "lost",
      expectedTargetRefs: ["target-001"],
      actualTargetRefs: [],
      effectSourceAgentIds: ["asset-001"],
    });
    expect(outcome.reason).toContain("lifespan_invalid");
  });

  it("DEV-TC-07: duplicate semanticKey reuses the active command instead of dispatching again", () => {
    const { ledger, entry, plan } = createAcceptedLedgerEntry();
    const duplicate = ledger.createPlanned({
      commandId: "cmd-duplicate",
      plan,
      tickId: 2,
    });

    expect(duplicate.created).toBe(false);
    expect(duplicate.entry.commandId).toBe(entry.commandId);
    expect(ledger.list()).toHaveLength(1);
  });

  it("DEV-TC-08: accepted command without feedback requests automatic replanning", () => {
    const { ledger, entry } = createAcceptedLedgerEntry();
    const accepted = ledger.recordAck(
      entry.commandId,
      { status: "accepted", rawStatus: "APPLIED" },
      2,
    )!;
    const outcome = new PlatformOutcomeEvaluator({ feedbackTimeoutTicks: 3 }).evaluate({
      taskGoal: createTaskGoal({ taskGoalId: entry.taskGoalId }),
      command: accepted,
      feedback: [],
      tickId: 5,
    });
    ledger.recordOutcome(entry.commandId, outcome);

    expect(outcome.result).toBe("replan_required");
    expect(outcome.reason).toContain("no engine feedback");
    expect(ledger.get(entry.commandId)?.status).toBe("replan_required");
  });

  it("keeps an explicitly gated command in manual review when feedback times out", () => {
    const { ledger, entry } = createAcceptedLedgerEntry();
    const accepted = ledger.recordAck(
      entry.commandId,
      { status: "accepted", rawStatus: "APPLIED" },
      2,
    )!;
    const outcome = new PlatformOutcomeEvaluator({ feedbackTimeoutTicks: 3 }).evaluate({
      taskGoal: createTaskGoal({ taskGoalId: entry.taskGoalId }),
      command: accepted,
      feedback: [],
      tickId: 5,
      manualReviewRequired: true,
    });

    expect(outcome.result).toBe("manual_required");
    expect(outcome.nextAction).toBe("manual_review");
  });

  it("maps terminal AgentCommand states without confusing accepted and success", () => {
    const { plan } = createAcceptedLedgerEntry({
      invocationKind: "one_shot",
    });

    expect(platformOutcomeFromAgentCommandState({
      commandId: "cmd-succeeded",
      plan,
      state: "succeeded",
      tickId: 3,
    })).toMatchObject({
      result: "succeeded",
      nextAction: "release_resources",
    });
    expect(platformOutcomeFromAgentCommandState({
      commandId: "cmd-one-shot-timeout",
      plan,
      state: "timeout",
      tickId: 3,
    })).toMatchObject({
      result: "manual_required",
      reason: expect.stringContaining("automatic retry is not allowed"),
      nextAction: "manual_review",
    });
    expect(platformOutcomeFromAgentCommandState({
      commandId: "cmd-rejected",
      plan,
      state: "rejected",
      tickId: 3,
    })).toMatchObject({
      result: "replan_required",
      attemptResult: "cancelled",
      nextAction: "replan",
    });
  });

  it("waits for contract evidence instead of treating transport success as TaskGoal success", () => {
    const taskGoal = createTaskGoal({
      executorId: "exec.agent.payload-01.releasePayload",
      executorParams: { targetId: "target-001" },
    });
    const catalogEntry = createExecutorCatalogEntry({
      executorId: taskGoal.executorId,
      engineAction: "releasePayload",
      instanceSelector: { instanceId: "payload-01" },
      contract: {
        contractId: "contract.payload.release.v1",
        contractVersion: 1,
        executorId: taskGoal.executorId,
        name: "Release payload",
        agentId: "payload-01",
        actionKeyword: "releasePayload",
        dispatch: { kind: "direct", directCapable: true, legacyFallback: false },
        invocation: {
          kind: "one_shot",
          idempotency: "non_idempotent",
          concurrency: "exclusive_per_agent",
          cooldownMs: 0,
          maxInvocations: 1,
          requiresCompletionBeforeNext: true,
          retryPolicy: { agentMayRetry: false, retryRequiresNewCommandId: true },
        },
        paramSchema: {},
        paramMapping: { orderedParams: [] },
        resourceBinding: {},
        preconditions: [],
        effects: [],
        successCriteria: { events: ["action_completed:releasePayload"] },
        riskLevel: "high",
        requiresApproval: false,
        source: {},
      },
    });
    const plan = compileTaskGoalDispatchPlan({ catalogEntry, taskGoal });

    expect(plan.completionEvidenceRequired).toBe(true);
    expect(platformOutcomeFromAgentCommandState({
      commandId: "cmd-transport-success",
      plan,
      state: "succeeded",
      tickId: 3,
    })).toBeUndefined();
  });

  it("requires flyWaypoints action completion and physical arrival before succeeding", () => {
    const taskGoal = createTaskGoal({
      executorId: "exec.agent.awacs-01.flyWaypoints",
      executorParams: {
        params: [
          { lon: 121.65, lat: 29.92, hgt: 8500, speed: 180 },
          { lon: 121.82, lat: 29.92, hgt: 8500, speed: 180 },
        ],
      },
      successCriteria: {},
    });
    const catalogEntry = createExecutorCatalogEntry({
      executorId: taskGoal.executorId,
      engineAction: "flyWaypoints",
      instanceSelector: { instanceId: "awacs-01" },
      resourceBindingPolicy: "executor_instance",
      contract: {
        contractId: "contract.agent.awacs-01.flyWaypoints.v1",
        contractVersion: 1,
        executorId: taskGoal.executorId,
        name: "Fly waypoints",
        agentId: "awacs-01",
        actionKeyword: "flyWaypoints",
        dispatch: { kind: "direct", directCapable: true, legacyFallback: false },
        invocation: {
          kind: "repeatable",
          idempotency: "replace_latest",
          concurrency: "exclusive_per_agent",
          cooldownMs: 0,
          maxInvocations: null,
          requiresCompletionBeforeNext: false,
          retryPolicy: { agentMayRetry: true, retryRequiresNewCommandId: false },
        },
        paramSchema: {},
        paramMapping: { orderedParams: ["params"] },
        resourceBinding: {},
        preconditions: [],
        effects: [],
        successCriteria: { events: ["action_completed:flyWaypoints"] },
        riskLevel: "low",
        requiresApproval: false,
        source: {},
      },
    });
    const effective = taskGoalWithEffectiveSuccessCriteria(catalogEntry, taskGoal);
    const { ledger, entry } = createAcceptedLedgerEntry();
    ledger.recordAck(entry.commandId, { status: "accepted", rawStatus: "dynamics_accepted" }, 2);
    const feedback: EngineFeedback = {
      feedbackId: "evt-flight-action-completed",
      commandId: entry.commandId,
      type: "succeeded",
      payload: { reason: "action_completed:flyWaypoints" },
      receivedAtTick: 3,
    };
    const evaluator = new PlatformOutcomeEvaluator();

    const beforeArrival = evaluator.evaluate({
      taskGoal: effective,
      command: ledger.get(entry.commandId)!,
      feedback: [feedback],
      snapshot: createRuntimeSnapshot({
        platforms: [{
          id: "awacs-01",
          position: { lon: 121.65, lat: 29.92, hgt: 8500 },
        }],
      }),
      tickId: 3,
    });
    const afterArrival = evaluator.evaluate({
      taskGoal: effective,
      command: ledger.get(entry.commandId)!,
      feedback: [feedback],
      snapshot: createRuntimeSnapshot({
        platforms: [{
          id: "awacs-01",
          position: { lon: 121.82, lat: 29.92, hgt: 8500 },
        }],
      }),
      tickId: 4,
    });

    expect(effective.successCriteria).toMatchObject({
      requiredPlatformEffects: ["arrived"],
      effectResourceId: "awacs-01",
      arrivalLocation: { lon: 121.82, lat: 29.92, hgt: 8500 },
    });
    expect(beforeArrival.result).toBe("waiting");
    expect(afterArrival.result).toBe("succeeded");
  });

  it("does not apply the no-feedback timeout while a terminal flight waits for arrival", () => {
    const taskGoal = createTaskGoal({
      executorId: "exec.agent.awacs-01.flyWaypoints",
      executorParams: {
        params: [
          { lon: 121.65, lat: 29.92, hgt: 8500, speed: 180 },
          { lon: 121.9, lat: 29.9, hgt: 8500, speed: 180 },
        ],
      },
      successCriteria: {},
    });
    const catalogEntry = createExecutorCatalogEntry({
      executorId: taskGoal.executorId,
      engineAction: "flyWaypoints",
      instanceSelector: { instanceId: "awacs-01" },
      resourceBindingPolicy: "executor_instance",
      contract: {
        contractId: "contract.agent.awacs-01.flyWaypoints.v1",
        contractVersion: 1,
        executorId: taskGoal.executorId,
        name: "Fly waypoints",
        agentId: "awacs-01",
        actionKeyword: "flyWaypoints",
        dispatch: { kind: "direct", directCapable: true, legacyFallback: false },
        invocation: {
          kind: "repeatable",
          idempotency: "replace_latest",
          concurrency: "exclusive_per_agent",
          cooldownMs: 0,
          maxInvocations: null,
          requiresCompletionBeforeNext: false,
          retryPolicy: { agentMayRetry: true, retryRequiresNewCommandId: false },
        },
        paramSchema: {},
        paramMapping: { orderedParams: ["params"] },
        resourceBinding: {},
        preconditions: [],
        effects: [],
        successCriteria: { events: ["mode_changed"] },
        riskLevel: "low",
        requiresApproval: false,
        source: {},
      },
    });
    const effective = taskGoalWithEffectiveSuccessCriteria(catalogEntry, taskGoal);
    const { ledger, entry } = createAcceptedLedgerEntry();
    ledger.recordAck(entry.commandId, { status: "accepted", rawStatus: "dynamics_accepted" }, 2);
    const feedback: EngineFeedback = {
      feedbackId: "evt-flight-mode-changed",
      commandId: entry.commandId,
      type: "succeeded",
      payload: { source: "agent_command_event", reason: "mode_changed" },
      receivedAtTick: 3,
    };
    const evaluator = new PlatformOutcomeEvaluator({ feedbackTimeoutTicks: 30 });

    const stillFlying = evaluator.evaluate({
      taskGoal: effective,
      command: ledger.get(entry.commandId)!,
      feedback: [feedback],
      snapshot: createRuntimeSnapshot({
        platforms: [{
          id: "awacs-01",
          position: { lon: 121.75, lat: 29.92, hgt: 8500 },
        }],
      }),
      tickId: 47,
    });
    const arrived = evaluator.evaluate({
      taskGoal: effective,
      command: ledger.get(entry.commandId)!,
      feedback: [feedback],
      snapshot: createRuntimeSnapshot({
        platforms: [{
          id: "awacs-01",
          position: { lon: 121.9, lat: 29.9, hgt: 8500 },
        }],
      }),
      tickId: 48,
    });

    expect(stillFlying).toMatchObject({
      result: "waiting",
      reason: "engine reported terminal success; waiting for asynchronous success criteria",
    });
    expect(arrived.result).toBe("succeeded");
  });

  it("requires both action completion and physical detach evidence", () => {
    const { ledger, entry } = createAcceptedLedgerEntry();
    const accepted = ledger.recordAck(
      entry.commandId,
      { status: "accepted", rawStatus: "succeeded" },
      2,
    )!;
    const feedback: EngineFeedback = {
      feedbackId: "evt-action-completed",
      commandId: entry.commandId,
      type: "succeeded",
      payload: {
        source: "agent_command_event",
        reason: "action_completed:releasePayload",
      },
      receivedAtTick: 3,
    };
    const taskGoal = createTaskGoal({
      taskGoalId: entry.taskGoalId,
      executorId: "exec.agent.payload-01.releasePayload",
      successCriteria: {
        events: ["action_completed:releasePayload"],
        requiredPlatformEffects: ["detached"],
        effectResourceId: "payload-01",
      },
    });
    const evaluator = new PlatformOutcomeEvaluator();

    const mounted = evaluator.evaluate({
      taskGoal,
      command: accepted,
      feedback: [feedback],
      snapshot: createRuntimeSnapshot({
        platforms: [{
          id: "payload-01",
          agentId: "payload-01",
          parentAgentId: "carrier-01",
          asmParentPath: "carrier-01/payload-01",
        }],
      }),
      tickId: 3,
    });
    const detached = evaluator.evaluate({
      taskGoal,
      command: accepted,
      feedback: [feedback],
      snapshot: createRuntimeSnapshot({
        platforms: [{
          id: "payload-01",
          agentId: "payload-01",
          asmParentPath: "payload-01",
        }],
      }),
      tickId: 3,
    });

    expect(mounted.result).toBe("waiting");
    expect(detached.result).toBe("succeeded");
  });

  it("keeps terminal commands waiting until temporal evidence is satisfied", () => {
    const { ledger, entry } = createAcceptedLedgerEntry();
    const accepted = ledger.recordAck(
      entry.commandId,
      { status: "accepted", rawStatus: "succeeded" },
      2,
    )!;
    const terminal: EngineFeedback = {
      feedbackId: "evt-command-completed",
      commandId: entry.commandId,
      type: "completed",
      payload: { status: "completed" },
      receivedAtTick: 3,
    };
    const taskGoal = createTaskGoal({
      taskGoalId: entry.taskGoalId,
      executorParams: { observerId: "observer-001", targetId: "target-001" },
      successCriteria: {
        temporalEvidence: {
          eventTypes: ["target_updated"],
          sourceParam: "observerId",
          targetParam: "targetId",
        },
      },
    });
    const outcome = new PlatformOutcomeEvaluator().evaluate({
      taskGoal,
      command: accepted,
      feedback: [terminal],
      temporalEvidence: {
        configured: true,
        satisfied: false,
        changed: false,
        reason: "collecting temporal evidence: 0/1 event(s), 0/1 distinct tick(s)",
        evidenceRefs: [],
      },
      tickId: 3,
    });

    expect(outcome.result).toBe("waiting");
    expect(outcome.reason).toContain("collecting temporal evidence");
  });

  it("maps repeatable AgentCommand timeout to replanning instead of manual review", () => {
    const { plan } = createAcceptedLedgerEntry({
      invocationKind: "repeatable",
    });

    expect(platformOutcomeFromAgentCommandState({
      commandId: "cmd-repeatable-timeout",
      plan,
      state: "timeout",
      tickId: 4,
    })).toMatchObject({
      result: "replan_required",
      nextAction: "replan",
    });
  });

  it("active mode promotes validated TaskGoals into scheduler-owned TODOs", () => {
    const runtime = new TaskGoalRuntime({ enabled: true, mode: "active" });
    runtime.ensureGlobalGoal({
      globalGoalId: "global-001",
      objective: "Complete mission",
      source: "manual",
      tickId: 0,
    });
    runtime.catalog.loadFromResponse({
      catalogVersion: "cat-001",
      generatedAt: "2026-01-01T00:00:00Z",
      recordSig: "sig-001",
      executors: [
        createExecutorCatalogEntry({
          executorId: "exec-001",
          instanceSelector: { instanceId: "asset-001" },
        }),
      ],
    }, 1);
    const created = runtime.graph.applyPatch({
      patch: createTaskGoalPatch("create", {
        taskGoalId: "tg-001",
        parentGlobalGoalId: "global-001",
        executorId: "exec-001",
      }),
      tickId: 1,
    });
    expect(created.ok).toBe(true);

    runtime.onTick({
      recordSig: "sig-001",
      tickId: 2,
      worldSnapshotHash: "snap-002",
    });
    const todos: unknown[] = [];
    runtime.syncTaskGoalsToTodos({
      tickId: 2,
      todos: [],
      writeTodo: (todo) => todos.push(todo),
    });

    expect(runtime.graph.get("tg-001")?.state).toBe("assigned");
    expect(todos).toHaveLength(1);
    expect(todos[0]).toMatchObject({
      todoId: "taskgoal_tg-001",
      goalId: "tg-001",
      executorId: "exec-001",
      metadata: {
        source: "task-goal-runtime",
        taskGoalId: "tg-001",
      },
    });
  });
});

function createAcceptedLedgerEntry(input: {
  invocationKind?: "one_shot" | "repeatable" | "continuous" | "stateful" | "script_only";
} = {}) {
  const taskGoal = createTaskGoal({
    taskGoalId: "tg-001",
    executorId: "exec-001",
    executorParams: { targetId: "target-001" },
  });
  const catalogEntry = createExecutorCatalogEntry({
    executorId: "exec-001",
    engineAction: "TestAction",
    invocationKind: input.invocationKind,
    instanceSelector: { instanceId: "asset-001" },
  });
  const plan = compileTaskGoalDispatchPlan({
    catalogEntry,
    taskGoal,
    snapshot: createRuntimeSnapshot({ snapshotRef: "snap-001" }),
  });
  const command = commandFromDispatchPlan(plan);
  const ledger = new CommandLedger();
  const created = ledger.createPlanned({
    commandId: command.commandId,
    plan,
    tickId: 1,
  });
  if (!created.created) {
    throw new Error("test setup expected a new ledger entry");
  }
  ledger.recordResourcesLocked(command.commandId, plan.resourceSelectors, 1);
  const entry = ledger.recordDispatchAttempt(command.commandId, 1)!;
  return { ledger, entry, plan };
}

function createLaunchedStrike() {
  const commandId = "cmd-launched-strike";
  const taskGoal = createTaskGoal({
    taskGoalId: "tg-launched-strike",
    executorId: "exec.agent.748.wTWpSCUl",
    executorParams: { targetId: "772" },
    successCriteria: { targetId: "772", acceptedTargetEffects: ["destroyed", "disabled", "invalid"] },
  });
  const ledger = new CommandLedger();
  ledger.createPlanned({
    commandId,
    plan: {
      dispatchPlanId: "plan-launched-strike",
      taskGoalId: taskGoal.taskGoalId,
      executorId: taskGoal.executorId,
      actionKeyword: "wTWpSCUl",
      targetRefs: ["772"],
      resourceSelectors: ["748"],
      params: { targetId: "772" },
      riskLevel: "high",
      approvalRequired: false,
      semanticKey: "launch:748:772",
    },
    tickId: 1,
  });
  ledger.recordResourcesLocked(commandId, ["748"], 1);
  ledger.recordAck(commandId, { status: "accepted", rawStatus: "dynamics_accepted" }, 2);
  ledger.recordLaunchConfirmation(commandId, {
    kind: "launch_started",
    projectileAgentId: "748",
    targetId: "772",
  }, 3);
  return { ledger, taskGoal, commandId };
}

function createExecutorContract(
  requiresApproval: boolean,
): NonNullable<ExecutorCatalogEntry["contract"]> {
  return {
    contractId: "contract.agent.lt2-01.wTWpSCUl.v1",
    contractVersion: 1,
    executorId: "exec.agent.lt2-01.launch",
    name: "Launch weapon",
    agentId: "lt2-01",
    actionKeyword: "wTWpSCUl",
    dispatch: { kind: "direct", directCapable: true, legacyFallback: false },
    invocation: {
      kind: "one_shot",
      idempotency: "non_idempotent",
      concurrency: "exclusive_per_agent",
      cooldownMs: 0,
      maxInvocations: 1,
      requiresCompletionBeforeNext: true,
      retryPolicy: { agentMayRetry: false, retryRequiresNewCommandId: true },
    },
    paramSchema: {},
    paramMapping: { orderedParams: [] },
    resourceBinding: {},
    preconditions: [],
    effects: [],
    successCriteria: {},
    riskLevel: "high",
    requiresApproval,
    source: {},
  };
}
