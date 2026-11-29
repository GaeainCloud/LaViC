import { describe, expect, it } from "vitest";
import { AgentLoopRunner } from "../../src/agents/agent-loop-runner.js";
import { InMemoryApprovalTaskClient } from "../../src/runtime/approval-task-client.js";
import {
  TaskGoalRuntime,
  DEFAULT_TASKGOAL_CONFIG,
} from "../../src/runtime/runtime-manager-taskgoal.js";
import {
  FakeAgentLoopLlmProvider,
  createAgentContract,
  createExecutorCatalogEntry,
  createTaskGoal,
  createTaskGoalPatch,
} from "../helpers/taskgoal-fakes.js";
import { FastExecutorRegistry } from "../../src/runtime/fast-executor.js";
import type { LoadedScenario } from "../../src/schemas/runtime.js";
import type { TodoItem } from "../../src/runtime/todo-types.js";

describe("taskgoal-shadow-mode", () => {
  it("completes a failed action from terminal target evidence without calling the model", () => {
    const tr = new TaskGoalRuntime({
      enabled: true,
      mode: "active",
      maxDeterministicReplans: 2,
      globalPlanningEnabled: false,
      eventDriven: { enabled: true },
    });
    tr.graph.restore({ revision: 1, goals: [createTaskGoal({
      taskGoalId: "strike-radar-a1",
      parentGlobalGoalId: "mission",
      kind: "action",
      state: "replan_required",
      attemptNo: 1,
      executorId: "weapon-a",
      executorParams: { targetId: "radar-01" },
      successCriteria: { targetId: "radar-01", acceptedTargetEffects: ["destroyed", "disabled"] },
    })] });

    tr.onTick({
      recordSig: "record",
      tickId: 10,
      worldSnapshotHash: "snapshot-10",
      planningEnabled: false,
      worldStateSummary: {
        terminalTargets: [{ targetId: "radar-01", effectState: "destroyed" }],
      },
    });

    expect(tr.graph.get("strike-radar-a1")?.state).toBe("succeeded");
    expect(tr.journal.events()).toContainEqual(expect.objectContaining({
      type: "task_goal.replan.target_already_satisfied",
      taskGoalId: "strike-radar-a1",
    }));
  });

  it("reassigns a failed action to an unused compatible executor without calling the model", () => {
    const tr = new TaskGoalRuntime({
      enabled: true,
      mode: "active",
      maxDeterministicReplans: 2,
      globalPlanningEnabled: false,
      eventDriven: { enabled: true },
    });
    tr.catalog.loadFromResponse({
      catalogVersion: "catalog-1",
      generatedAt: new Date(0).toISOString(),
      recordSig: "record",
      executors: [
        createExecutorCatalogEntry({ executorId: "weapon-a", engineAction: "LAUNCH", instanceSelector: { instanceId: "aircraft-a" } }),
        createExecutorCatalogEntry({ executorId: "weapon-b", engineAction: "LAUNCH", instanceSelector: { instanceId: "aircraft-b" } }),
      ],
    }, 1);
    tr.graph.restore({ revision: 1, goals: [createTaskGoal({
      taskGoalId: "strike-radar-a1",
      parentGlobalGoalId: "mission",
      kind: "action",
      state: "replan_required",
      attemptNo: 1,
      executorId: "weapon-a",
      executorParams: { targetId: "radar-01", range: 8_000 },
      successCriteria: { targetId: "radar-01", acceptedTargetEffects: ["destroyed"] },
      dependsOn: ["suppression-window"],
    }), createTaskGoal({
      taskGoalId: "suppression-window",
      parentGlobalGoalId: "mission",
      kind: "milestone",
      state: "succeeded",
      executorId: "",
    })] });

    tr.onTick({
      recordSig: "record",
      tickId: 11,
      worldSnapshotHash: "snapshot-11",
      planningEnabled: false,
      worldStateSummary: { targets: [{ targetId: "radar-01", status: "confirmed" }] },
    });

    expect(tr.graph.get("strike-radar-a1")?.state).toBe("cancelled");
    expect(tr.graph.get("strike-radar-a2")).toEqual(expect.objectContaining({
      state: "validating",
      attemptNo: 2,
      supersedesTaskGoalId: "strike-radar-a1",
      executorId: "weapon-b",
      executorParams: expect.objectContaining({ targetId: "radar-01" }),
      successCriteria: { targetId: "radar-01", acceptedTargetEffects: ["destroyed"] },
      dependsOn: ["suppression-window"],
    }));
    expect(tr.journal.events()).toContainEqual(expect.objectContaining({
      type: "task_goal.replan.deterministic_created",
      previousExecutorId: "weapon-a",
      executorId: "weapon-b",
    }));
  });

  it("uses target-role compatibility and refreshes track evidence during deterministic reassignment", () => {
    const tr = new TaskGoalRuntime({
      enabled: true,
      mode: "active",
      maxDeterministicReplans: 2,
      globalPlanningEnabled: false,
    });
    tr.catalog.loadFromResponse({
      catalogVersion: "catalog-role-aware",
      generatedAt: new Date(0).toISOString(),
      recordSig: "record",
      executors: [
        createExecutorCatalogEntry({
          executorId: "exec.agent.weapon-old.LAUNCH", engineAction: "LAUNCH",
          agentType: "FT7B", description: "AUTONOMOUS_ATTACK FT7B",
          instanceSelector: { instanceId: "weapon-old", instanceLabel: "FT7B old" },
        }),
        createExecutorCatalogEntry({
          executorId: "exec.agent.weapon-a.LAUNCH", engineAction: "LAUNCH",
          agentType: "LT2", description: "PRECISION_BOMB LT2",
          instanceSelector: { instanceId: "weapon-a", instanceLabel: "LT2" },
        }),
        createExecutorCatalogEntry({
          executorId: "exec.agent.weapon-z.LAUNCH", engineAction: "LAUNCH",
          agentType: "YJ91", description: "ANTI_RADIATION YJ91",
          instanceSelector: { instanceId: "weapon-z", instanceLabel: "YJ91" },
        }),
      ],
    }, 1);
    tr.graph.restore({ revision: 1, goals: [createTaskGoal({
      taskGoalId: "strike-radar-a1",
      parentGlobalGoalId: "mission",
      kind: "action",
      state: "replan_required",
      attemptNo: 1,
      physicalAttemptNo: 1,
      executorId: "exec.agent.weapon-old.LAUNCH",
      executorParams: { targetId: "radar-01" },
      preconditions: {
        targetId: "radar-01",
        targetRole: "fire_control_radar",
        confirmedTrackId: "track-stale",
        sourceAgentId: "tower-stale",
      },
      successCriteria: { targetId: "radar-01", targetRole: "fire_control_radar", acceptedTargetEffects: ["destroyed"] },
    })] });

    tr.onTick({
      recordSig: "record",
      tickId: 11,
      worldSnapshotHash: "snapshot-11-role-aware",
      planningEnabled: false,
      worldStateSummary: {
        tracks: [{
          id: "runtime-track-current",
          trackId: "runtime-track-current",
          targetId: "radar-01",
          targetRole: "fire_control_radar",
          sourceAgentId: "tower-current",
          identityStatus: "resolved",
          affiliation: "opposing",
          discoveryStatus: "stable",
          confirmed: true,
          lastUpdateTick: 11,
        }],
      },
    });

    expect(tr.graph.get("strike-radar-a2")).toMatchObject({
      executorId: "exec.agent.weapon-z.LAUNCH",
      physicalAttemptNo: 2,
      preconditions: {
        targetId: "radar-01",
        targetRole: "fire_control_radar",
        confirmedTrackId: "runtime-track-current",
        sourceAgentId: "tower-current",
      },
    });
  });

  it("does not spend a physical attempt when AgentCommand rejects before dynamics acceptance", () => {
    const tr = new TaskGoalRuntime({
      enabled: true,
      mode: "active",
      maxDeterministicReplans: 2,
      globalPlanningEnabled: false,
    });
    tr.catalog.loadFromResponse({
      catalogVersion: "catalog-rejected",
      generatedAt: new Date(0).toISOString(),
      recordSig: "record",
      executors: [
        createExecutorCatalogEntry({
          executorId: "exec.agent.weapon-a.LAUNCH", engineAction: "LAUNCH",
          description: "PRECISION_BOMB LT2", instanceSelector: { instanceId: "weapon-a" },
        }),
        createExecutorCatalogEntry({
          executorId: "exec.agent.weapon-b.LAUNCH", engineAction: "LAUNCH",
          description: "PRECISION_BOMB LT2", instanceSelector: { instanceId: "weapon-b" },
        }),
      ],
    }, 1);
    tr.graph.restore({ revision: 1, goals: [createTaskGoal({
      taskGoalId: "strike-site-a3",
      parentGlobalGoalId: "mission",
      kind: "action",
      state: "replan_required",
      attemptNo: 3,
      physicalAttemptNo: 3,
      executorId: "exec.agent.weapon-a.LAUNCH",
      executorParams: { targetId: "site-01" },
      preconditions: { targetId: "site-01", targetRole: "long_range_launcher" },
      successCriteria: { targetId: "site-01", targetRole: "long_range_launcher", acceptedTargetEffects: ["destroyed"] },
    })] });
    tr.journal.append({
      type: "dispatch.command.outcome",
      taskGoalId: "strike-site-a3",
      commandId: "command-rejected",
      outcome: {
        outcomeId: "outcome-rejected",
        taskGoalId: "strike-site-a3",
        commandId: "command-rejected",
        result: "replan_required",
        reason: "command was rejected by AgentCommand status",
        attemptResult: "cancelled",
        evidenceRefs: ["command-rejected"],
        nextAction: "replan",
        evaluatedAtTick: 10,
      },
    });

    tr.onTick({
      recordSig: "record",
      tickId: 11,
      worldSnapshotHash: "snapshot-11-rejected",
      planningEnabled: false,
      worldStateSummary: { targets: [{
        targetId: "site-01", targetRole: "long_range_launcher",
        identityStatus: "resolved", affiliation: "opposing", discoveryStatus: "stable", confirmed: true,
      }] },
    });

    expect(tr.graph.get("strike-site-a4")).toMatchObject({
      attemptNo: 4,
      physicalAttemptNo: 3,
      executorId: "exec.agent.weapon-b.LAUNCH",
    });
    expect(tr.journal.events()).toContainEqual(expect.objectContaining({
      type: "task_goal.replan.deterministic_created",
      taskGoalId: "strike-site-a3",
      physicalAttemptNo: 3,
      consumedPhysicalAttempt: false,
    }));
  });

  it("reassigns a spent one-shot executor after its catalog entry disappears", () => {
    const tr = new TaskGoalRuntime({
      enabled: true,
      mode: "active",
      maxDeterministicReplans: 2,
      globalPlanningEnabled: false,
    });
    tr.ensureGlobalGoal({ globalGoalId: "mission", objective: "清理目标", source: "manual", tickId: 0 });
    tr.catalog.loadFromResponse({
      catalogVersion: "catalog-after-launch",
      generatedAt: new Date(0).toISOString(),
      recordSig: "record",
      executors: [createExecutorCatalogEntry({
        executorId: "exec.agent.weapon-b.LAUNCH",
        engineAction: "LAUNCH",
        instanceSelector: { instanceId: "weapon-b" },
      })],
    }, 1);
    tr.graph.restore({ revision: 1, goals: [createTaskGoal({
      taskGoalId: "strike-radar-a1",
      parentGlobalGoalId: "mission",
      kind: "action",
      state: "replan_required",
      attemptNo: 1,
      executorId: "exec.agent.weapon-a.LAUNCH",
      executorParams: { targetId: "radar-01" },
      successCriteria: { targetId: "radar-01", acceptedTargetEffects: ["destroyed"] },
    })] });

    tr.onTick({
      recordSig: "record",
      tickId: 13,
      worldSnapshotHash: "snapshot-13",
      planningEnabled: false,
      worldStateSummary: { targets: [{ targetId: "radar-01", status: "confirmed" }] },
    });

    expect(tr.graph.get("strike-radar-a1")?.state).toBe("cancelled");
    expect(tr.graph.get("strike-radar-a2")).toEqual(expect.objectContaining({
      executorId: "exec.agent.weapon-b.LAUNCH",
      attemptNo: 2,
      supersedesTaskGoalId: "strike-radar-a1",
    }));
    expect(tr.journal.events().some((event) => event.type === "agent.run.started")).toBe(false);
  });

  it("closes the latest cancelled retry when later area-effect evidence clears its target", () => {
    const tr = new TaskGoalRuntime({
      enabled: true,
      mode: "active",
      globalPlanningEnabled: false,
    });
    tr.ensureGlobalGoal({ globalGoalId: "mission", objective: "清理目标", source: "manual", tickId: 0 });
    tr.graph.restore({ revision: 1, goals: [createTaskGoal({
      taskGoalId: "strike-aaa-a3",
      parentGlobalGoalId: "mission",
      kind: "action",
      state: "cancelled",
      attemptNo: 3,
      executorId: "exec.agent.weapon-c.LAUNCH",
      executorParams: { targetId: "aaa-01" },
      successCriteria: { targetId: "aaa-01", acceptedTargetEffects: ["destroyed"] },
    })] });

    tr.onTick({
      recordSig: "record",
      tickId: 14,
      worldSnapshotHash: "snapshot-14",
      planningEnabled: false,
      worldStateSummary: {
        terminalTargets: [{ targetId: "aaa-01", effectState: "destroyed", effectSourceAgentId: "other-weapon" }],
      },
    });

    expect(tr.graph.get("strike-aaa-a3")?.state).toBe("succeeded");
    expect(tr.journal.events()).toContainEqual(expect.objectContaining({
      type: "task_goal.replan.target_already_satisfied",
      taskGoalId: "strike-aaa-a3",
    }));
  });

  it("escalates to the owner after deterministic retries are exhausted", async () => {
    const tr = new TaskGoalRuntime({
      enabled: true,
      mode: "active",
      maxDeterministicReplans: 2,
      globalPlanningEnabled: false,
      eventDriven: { enabled: true },
    });
    const owner = createAgentContract({ agentId: "strike-planner", authorityLevel: "frontline" });
    tr.setContracts([owner]);
    tr.ensureGlobalGoal({ globalGoalId: "mission", objective: "清理目标", source: "manual", tickId: 0 });
    tr.graph.restore({ revision: 1, goals: [createTaskGoal({
      taskGoalId: "strike-radar-a3",
      parentGlobalGoalId: "mission",
      ownerAgentId: owner.agentId,
      kind: "action",
      state: "replan_required",
      attemptNo: 3,
      executorId: "weapon-c",
      executorParams: { targetId: "radar-01" },
      successCriteria: { targetId: "radar-01", acceptedTargetEffects: ["destroyed"] },
      revision: 0,
    })] });
    const llm = new FakeAgentLoopLlmProvider();
    llm.setResponse(FakeAgentLoopLlmProvider.validPatchesResponse([
      createTaskGoalPatch("cancel", {
        taskGoalId: "strike-radar-a3",
        expectedRevision: 0,
        sourceAgentRunId: "model-escalation",
        reason: "retry budget exhausted and target is no longer feasible",
      }),
    ]));
    tr.initializeOrchestrator(new InMemoryApprovalTaskClient(), new AgentLoopRunner(llm));

    tr.onTick({
      recordSig: "record",
      tickId: 12,
      worldSnapshotHash: "snapshot-12",
      planningEnabled: true,
      worldStateSummary: { targets: [{ targetId: "radar-01", status: "confirmed" }] },
    });
    await tr.orchestrator?.waitForIdle();

    expect(llm.prompts).toHaveLength(1);
    expect(llm.prompts[0]).toContain("exhausted deterministic same-target executor reassignment");
    expect(llm.prompts[0]).toContain("deterministic_replan_exhausted");
    expect(tr.graph.get("strike-radar-a3")?.state).toBe("cancelled");
    expect(tr.graph.list().some((goal) => (goal.attemptNo ?? 1) > 3)).toBe(false);
  });

  it("coalesces exhausted siblings into one recovery model run", async () => {
    const tr = new TaskGoalRuntime({
      enabled: true,
      mode: "active",
      maxDeterministicReplans: 2,
      globalPlanningEnabled: false,
      eventDriven: { enabled: true },
    });
    const owner = createAgentContract({ agentId: "strike-planner", authorityLevel: "frontline" });
    tr.setContracts([owner]);
    tr.ensureGlobalGoal({ globalGoalId: "mission", objective: "清理目标", source: "manual", tickId: 0 });
    tr.graph.restore({ revision: 1, goals: [
      createTaskGoal({
        taskGoalId: "batch-1",
        parentGlobalGoalId: "mission",
        kind: "milestone",
        state: "validating",
        ownerAgentId: owner.agentId,
        executorId: "",
        coordinationGroupId: "group-1",
        completionPolicy: "all",
        decompositionStatus: "sealed",
      }),
      createTaskGoal({
        taskGoalId: "strike-a-a3",
        parentGlobalGoalId: "mission",
        parentTaskGoalId: "batch-1",
        coordinationGroupId: "group-1",
        ownerAgentId: owner.agentId,
        kind: "action",
        state: "replan_required",
        attemptNo: 3,
        physicalAttemptNo: 3,
        executorId: "weapon-a",
        executorParams: { targetId: "target-a" },
        successCriteria: { targetId: "target-a", acceptedTargetEffects: ["destroyed"] },
        revision: 0,
      }),
      createTaskGoal({
        taskGoalId: "strike-b-a3",
        parentGlobalGoalId: "mission",
        parentTaskGoalId: "batch-1",
        coordinationGroupId: "group-1",
        ownerAgentId: owner.agentId,
        kind: "action",
        state: "replan_required",
        attemptNo: 3,
        physicalAttemptNo: 3,
        executorId: "weapon-b",
        executorParams: { targetId: "target-b" },
        successCriteria: { targetId: "target-b", acceptedTargetEffects: ["destroyed"] },
        revision: 0,
      }),
    ] });
    const llm = new FakeAgentLoopLlmProvider();
    llm.setResponse(FakeAgentLoopLlmProvider.validPatchesResponse([
      createTaskGoalPatch("cancel", {
        taskGoalId: "strike-a-a3", expectedRevision: 0,
        sourceAgentRunId: "batch-recovery", reason: "recovery decision",
      }),
      createTaskGoalPatch("cancel", {
        taskGoalId: "strike-b-a3", expectedRevision: 0,
        sourceAgentRunId: "batch-recovery", reason: "recovery decision",
      }),
    ]));
    tr.initializeOrchestrator(new InMemoryApprovalTaskClient(), new AgentLoopRunner(llm));

    tr.onTick({
      recordSig: "record",
      tickId: 20,
      worldSnapshotHash: "snapshot-20",
      planningEnabled: true,
      worldStateSummary: { targets: [
        { targetId: "target-a", status: "confirmed" },
        { targetId: "target-b", status: "confirmed" },
      ] },
    });
    await tr.orchestrator?.waitForIdle();

    expect(llm.prompts).toHaveLength(1);
    expect(llm.prompts[0]).toContain("strike-a-a3");
    expect(llm.prompts[0]).toContain("strike-b-a3");
  });

  it("releases a failed branch after bounded recovery runs keep planning unrelated targets", async () => {
    const tr = new TaskGoalRuntime({
      enabled: true,
      mode: "active",
      maxDeterministicReplans: 2,
      globalPlanningEnabled: false,
      eventDriven: { enabled: true },
    });
    const owner = createAgentContract({
      agentId: "strike-planner",
      authorityLevel: "frontline",
      inputPolicy: {
        worldState: ["*"], events: ["*"], taskGoals: "own",
        executorCatalog: ["*"], memory: "session",
      },
    });
    tr.setContracts([owner]);
    tr.ensureGlobalGoal({ globalGoalId: "mission", objective: "清理目标", source: "manual", tickId: 0 });
    tr.catalog.loadFromResponse({
      catalogVersion: "catalog-deadlock-breaker",
      generatedAt: new Date(0).toISOString(),
      recordSig: "record",
      executors: [createExecutorCatalogEntry({
        executorId: "exec.agent.weapon-fresh.wTWpSCUl",
        engineAction: "wTWpSCUl",
        agentInstanceId: "weapon-fresh",
        instanceSelector: { instanceId: "weapon-fresh" },
        paramSchema: {
          type: "object", required: ["targetId"],
          properties: { targetId: { type: "string" } },
        },
      })],
    }, 1);
    tr.graph.restore({ revision: 1, goals: [
      createTaskGoal({
        taskGoalId: "batch-deadlock", parentGlobalGoalId: "mission", kind: "milestone",
        state: "validating", ownerAgentId: owner.agentId, executorId: "",
        coordinationGroupId: "group-deadlock", completionPolicy: "all", decompositionStatus: "sealed",
      }),
      createTaskGoal({
        taskGoalId: "strike-required-a3", parentGlobalGoalId: "mission",
        parentTaskGoalId: "batch-deadlock", coordinationGroupId: "group-deadlock",
        ownerAgentId: owner.agentId, kind: "action", state: "replan_required",
        attemptNo: 3, physicalAttemptNo: 3,
        executorId: "exec.agent.weapon-used.wTWpSCUl",
        executorParams: { targetId: "target-required" },
        preconditions: { targetId: "target-required", targetRole: "long_range_launcher" },
        successCriteria: { targetId: "target-required", targetRole: "long_range_launcher" },
      }),
    ] });
    const unrelatedPlan = JSON.stringify({
      patches: [],
      plan: {
        decision: "create_batch", executionMode: "parallel", maxConcurrency: 1,
        completionPolicy: "all", deferredTargets: [],
        assignments: [{
          targetCandidateId: "target:target-unrelated",
          executorCandidateId: "option:target-unrelated:weapon-fresh:wTWpSCUl",
          priority: 80,
          reason: "incorrectly skipped the required failed branch",
        }],
      },
      notes: [],
    });
    const llm = new FakeAgentLoopLlmProvider();
    llm.setResponses(Array.from({ length: 4 }, () => ({ raw: unrelatedPlan })));
    tr.initializeOrchestrator(new InMemoryApprovalTaskClient(), new AgentLoopRunner(llm));
    const worldStateSummary = { tickId: 30, tracks: [{
      targetId: "target-required", targetRole: "long_range_launcher",
      identityStatus: "resolved", affiliation: "opposing", discoveryStatus: "stable", confirmed: true,
    }, {
      targetId: "target-unrelated", targetRole: "short_range_air_defense",
      identityStatus: "resolved", affiliation: "opposing", discoveryStatus: "stable", confirmed: true,
    }] };

    tr.onTick({
      recordSig: "record", tickId: 30, worldSnapshotHash: "snapshot-30",
      planningEnabled: true, worldStateSummary,
    });
    await tr.orchestrator?.waitForIdle();
    expect(tr.graph.get("strike-required-a3")?.state).toBe("replan_required");
    expect(tr.journal.events()).toContainEqual(expect.objectContaining({
      type: "task_goal.replan.model_retry_scheduled",
      taskGoalId: "strike-required-a3",
    }));

    tr.onTick({
      recordSig: "record", tickId: 31, worldSnapshotHash: "snapshot-31",
      planningEnabled: true, worldStateSummary: { ...worldStateSummary, tickId: 31 },
    });
    await tr.orchestrator?.waitForIdle();
    expect(llm.prompts).toHaveLength(4);
    expect(tr.graph.get("strike-required-a3")?.state).toBe("cancelled");
    expect(tr.journal.events()).toContainEqual(expect.objectContaining({
      type: "task_goal.replan.deadlock_released",
      taskGoalId: "strike-required-a3",
    }));

    tr.onTick({
      recordSig: "record", tickId: 32, worldSnapshotHash: "snapshot-32",
      planningEnabled: false, worldStateSummary: { ...worldStateSummary, tickId: 32 },
    });
    expect(tr.graph.get("batch-deadlock")?.state).toBe("cancelled");
  });

  it("acknowledges recovery only after the successor batch is committed", async () => {
    const tr = new TaskGoalRuntime({
      enabled: true,
      mode: "active",
      maxDeterministicReplans: 2,
      globalPlanningEnabled: false,
      eventDriven: { enabled: true },
    });
    const owner = createAgentContract({
      agentId: "strike-planner",
      authorityLevel: "frontline",
      inputPolicy: {
        worldState: ["*"], events: ["*"], taskGoals: "own",
        executorCatalog: ["*"], memory: "session",
      },
    });
    tr.setContracts([owner]);
    tr.ensureGlobalGoal({ globalGoalId: "mission", objective: "清理目标", source: "manual", tickId: 0 });
    tr.catalog.loadFromResponse({
      catalogVersion: "catalog-committed-recovery",
      generatedAt: new Date(0).toISOString(),
      recordSig: "record",
      executors: [createExecutorCatalogEntry({
        executorId: "exec.agent.weapon-fresh.wTWpSCUl",
        engineAction: "wTWpSCUl",
        agentInstanceId: "weapon-fresh",
        instanceSelector: { instanceId: "weapon-fresh" },
        paramSchema: {
          type: "object", required: ["targetId"],
          properties: { targetId: { type: "string" } },
        },
      })],
    }, 1);
    tr.graph.restore({ revision: 1, goals: [createTaskGoal({
      taskGoalId: "strike-required-a3", parentGlobalGoalId: "mission",
      ownerAgentId: owner.agentId, kind: "action", state: "replan_required",
      attemptNo: 3, physicalAttemptNo: 3,
      executorId: "exec.agent.weapon-spent.wTWpSCUl",
      executorParams: { targetId: "target-required" },
      preconditions: { targetId: "target-required", targetRole: "long_range_launcher" },
      successCriteria: { targetId: "target-required", targetRole: "long_range_launcher" },
    })] });
    const llm = new FakeAgentLoopLlmProvider();
    llm.setResponse(JSON.stringify({
      patches: [],
      plan: {
        decision: "create_batch", executionMode: "parallel", maxConcurrency: 1,
        completionPolicy: "all", deferredTargets: [],
        assignments: [{
          targetCandidateId: "target:target-required",
          executorCandidateId: "option:target-required:weapon-fresh:wTWpSCUl",
          priority: 90,
          reason: "commit a materially revised recovery action",
        }],
      },
      notes: [],
    }));
    tr.initializeOrchestrator(new InMemoryApprovalTaskClient(), new AgentLoopRunner(llm));
    const worldStateSummary = { tickId: 35, tracks: [{
      targetId: "target-required", targetRole: "long_range_launcher",
      identityStatus: "resolved", affiliation: "opposing", discoveryStatus: "stable", confirmed: true,
    }] };

    tr.onTick({
      recordSig: "record", tickId: 35, worldSnapshotHash: "snapshot-35",
      planningEnabled: true, worldStateSummary,
    });
    await tr.orchestrator?.waitForIdle();

    expect(tr.graph.list()).toContainEqual(expect.objectContaining({
      kind: "action",
      supersedesTaskGoalId: "strike-required-a3",
      executorId: "exec.agent.weapon-fresh.wTWpSCUl",
      state: "validating",
    }));
    expect(tr.journal.events()).toContainEqual(expect.objectContaining({
      type: "plan.commit.succeeded",
    }));

    tr.onTick({
      recordSig: "record", tickId: 36, worldSnapshotHash: "snapshot-36",
      planningEnabled: true, worldStateSummary: { ...worldStateSummary, tickId: 36 },
    });
    await tr.orchestrator?.waitForIdle();
    expect(llm.prompts).toHaveLength(1);
    expect(tr.journal.events()).not.toContainEqual(expect.objectContaining({
      type: "task_goal.replan.model_retry_scheduled",
      taskGoalId: "strike-required-a3",
    }));
  });

  it("expires repeated wait_for_event recovery decisions instead of waiting forever", async () => {
    const tr = new TaskGoalRuntime({
      enabled: true,
      mode: "active",
      decisionIntervalTicks: 1,
      maxDecisionIntervalTicks: 2,
      maxDeterministicReplans: 2,
      globalPlanningEnabled: false,
      eventDriven: { enabled: true },
    });
    const owner = createAgentContract({
      agentId: "strike-planner",
      authorityLevel: "frontline",
      inputPolicy: {
        worldState: ["*"], events: ["*"], taskGoals: "own",
        executorCatalog: ["*"], memory: "session",
      },
    });
    tr.setContracts([owner]);
    tr.ensureGlobalGoal({ globalGoalId: "mission", objective: "清理目标", source: "manual", tickId: 0 });
    tr.graph.restore({ revision: 1, goals: [createTaskGoal({
      taskGoalId: "strike-wait-a3", parentGlobalGoalId: "mission",
      ownerAgentId: owner.agentId, kind: "action", state: "replan_required",
      attemptNo: 3, physicalAttemptNo: 3,
      executorId: "exec.agent.weapon-spent.wTWpSCUl",
      executorParams: { targetId: "target-wait" },
      preconditions: { targetId: "target-wait", targetRole: "long_range_launcher" },
      successCriteria: { targetId: "target-wait", targetRole: "long_range_launcher" },
    })] });
    const waitPlan = JSON.stringify({
      patches: [],
      plan: {
        decision: "wait_for_event", executionMode: "parallel", maxConcurrency: 1,
        completionPolicy: "all", assignments: [], deferredTargets: [],
        waitFor: "executor_available", reason: "no compatible executor is available",
      },
      notes: [],
    });
    const llm = new FakeAgentLoopLlmProvider();
    llm.setResponses([{ raw: waitPlan }, { raw: waitPlan }]);
    tr.initializeOrchestrator(new InMemoryApprovalTaskClient(), new AgentLoopRunner(llm));
    const targetEvidence = { tracks: [{
      targetId: "target-wait", targetRole: "long_range_launcher",
      identityStatus: "resolved", affiliation: "opposing", discoveryStatus: "stable", confirmed: true,
    }] };

    tr.onTick({
      recordSig: "record", tickId: 40, worldSnapshotHash: "snapshot-40",
      planningEnabled: true, worldStateSummary: { tickId: 40, ...targetEvidence },
    });
    await tr.orchestrator?.waitForIdle();
    expect(llm.prompts).toHaveLength(1);
    expect(tr.graph.get("strike-wait-a3")?.state).toBe("replan_required");

    tr.onTick({
      recordSig: "record", tickId: 41, worldSnapshotHash: "snapshot-41",
      planningEnabled: true, worldStateSummary: { tickId: 41, ...targetEvidence },
    });
    await tr.orchestrator?.waitForIdle();
    expect(llm.prompts).toHaveLength(1);

    tr.onTick({
      recordSig: "record", tickId: 42, worldSnapshotHash: "snapshot-42",
      planningEnabled: true, worldStateSummary: { tickId: 42, ...targetEvidence },
    });
    await tr.orchestrator?.waitForIdle();
    expect(llm.prompts).toHaveLength(2);
    expect(tr.graph.get("strike-wait-a3")?.state).toBe("cancelled");
    expect(tr.journal.events()).toContainEqual(expect.objectContaining({
      type: "task_goal.replan.deadlock_released",
      taskGoalId: "strike-wait-a3",
    }));
  });

  it("keeps recovery planning asleep while a peer action is in flight", async () => {
    const tr = new TaskGoalRuntime({
      enabled: true,
      mode: "active",
      maxDeterministicReplans: 2,
      globalPlanningEnabled: false,
      eventDriven: { enabled: true },
    });
    const owner = createAgentContract({ agentId: "strike-planner", authorityLevel: "frontline" });
    tr.setContracts([owner]);
    tr.ensureGlobalGoal({ globalGoalId: "mission", objective: "清理目标", source: "manual", tickId: 0 });
    tr.graph.restore({ revision: 1, goals: [
      createTaskGoal({
        taskGoalId: "strike-failed-a3", parentGlobalGoalId: "mission",
        ownerAgentId: owner.agentId, kind: "action", state: "replan_required",
        attemptNo: 3, physicalAttemptNo: 3, executorId: "weapon-a",
        executorParams: { targetId: "target-a" }, successCriteria: { targetId: "target-a" },
      }),
      createTaskGoal({
        taskGoalId: "strike-active", parentGlobalGoalId: "mission",
        ownerAgentId: owner.agentId, kind: "action", state: "waiting_engine_feedback",
        executorId: "weapon-b", executorParams: { targetId: "target-b" },
        successCriteria: { targetId: "target-b" },
      }),
    ] });
    const llm = new FakeAgentLoopLlmProvider();
    tr.initializeOrchestrator(new InMemoryApprovalTaskClient(), new AgentLoopRunner(llm));

    tr.onTick({
      recordSig: "record", tickId: 21, worldSnapshotHash: "snapshot-21", planningEnabled: true,
      worldStateSummary: { targets: [{ targetId: "target-a", status: "confirmed" }] },
    });
    await tr.orchestrator?.waitForIdle();

    expect(llm.prompts).toHaveLength(0);
  });

  it("closes an old aggregate milestone after recovery branches take over its unresolved leaves", () => {
    const tr = new TaskGoalRuntime({
      enabled: true,
      mode: "active",
      globalPlanningEnabled: false,
    });
    tr.ensureGlobalGoal({ globalGoalId: "mission", objective: "清理目标", source: "manual", tickId: 0 });
    tr.graph.restore({ revision: 1, goals: [
      createTaskGoal({
        taskGoalId: "old-batch", parentGlobalGoalId: "mission", kind: "milestone",
        state: "validating", executorId: "", coordinationGroupId: "old-group",
        completionPolicy: "all", decompositionStatus: "sealed",
      }),
      createTaskGoal({
        taskGoalId: "old-success", parentGlobalGoalId: "mission", parentTaskGoalId: "old-batch",
        coordinationGroupId: "old-group", kind: "action", state: "succeeded",
        executorParams: { targetId: "target-a" }, successCriteria: { targetId: "target-a" },
      }),
      createTaskGoal({
        taskGoalId: "old-failed-a3", parentGlobalGoalId: "mission", parentTaskGoalId: "old-batch",
        coordinationGroupId: "old-group", kind: "action", state: "replan_required",
        attemptNo: 3, physicalAttemptNo: 3, executorParams: { targetId: "target-b" },
        successCriteria: { targetId: "target-b" },
      }),
      createTaskGoal({
        taskGoalId: "recovery-batch", parentGlobalGoalId: "mission", kind: "milestone",
        state: "validating", executorId: "", coordinationGroupId: "recovery-group",
        completionPolicy: "all", decompositionStatus: "sealed",
      }),
      createTaskGoal({
        taskGoalId: "recovery-action", parentGlobalGoalId: "mission", parentTaskGoalId: "recovery-batch",
        coordinationGroupId: "recovery-group", kind: "action", state: "validating",
        attemptNo: 1, physicalAttemptNo: 1, supersedesTaskGoalId: "old-failed-a3",
        executorParams: { targetId: "target-b" }, successCriteria: { targetId: "target-b" },
      }),
    ] });

    tr.onTick({
      recordSig: "record", tickId: 22, worldSnapshotHash: "snapshot-22", planningEnabled: false,
    });

    expect(tr.graph.get("old-batch")?.state).toBe("cancelled");
    expect(tr.graph.get("recovery-batch")?.state).toBe("validating");
    expect(tr.journal.events()).toContainEqual(expect.objectContaining({
      type: "task_goal.state.changed",
      reason: "all unresolved aggregate leaves were transferred to recovery branches",
    }));
  });

  it("retries one failed global planning run instead of leaving event-driven planning asleep", async () => {
    const tr = new TaskGoalRuntime({
      enabled: true,
      mode: "active",
      decisionIntervalTicks: 1,
      eventDriven: { enabled: true },
    });
    tr.setContracts([createAgentContract({ agentId: "commander", authorityLevel: "supervisor" })]);
    tr.ensureGlobalGoal({
      globalGoalId: "mission",
      objective: "形成压制窗口",
      source: "manual",
      tickId: 0,
    });
    let calls = 0;
    tr.initializeOrchestrator(new InMemoryApprovalTaskClient(), new AgentLoopRunner({
      generate: async () => ({
        raw: calls++ === 0
          ? FakeAgentLoopLlmProvider.schemaInvalidResponse
          : FakeAgentLoopLlmProvider.emptyPatchesResponse,
      }),
    }));

    tr.onTick({ recordSig: "record", tickId: 1, worldSnapshotHash: "snapshot-1" });
    await tr.orchestrator?.waitForIdle();
    expect(calls).toBe(1);
    expect(tr.journal.events()).toContainEqual(expect.objectContaining({
      type: "global_goal.planning_retry_scheduled",
      globalGoalId: "mission",
    }));

    tr.onTick({ recordSig: "record", tickId: 2, worldSnapshotHash: "snapshot-2" });
    await tr.orchestrator?.waitForIdle();
    expect(calls).toBe(2);

    tr.onTick({ recordSig: "record", tickId: 3, worldSnapshotHash: "snapshot-3" });
    await tr.orchestrator?.waitForIdle();
    expect(calls).toBe(2);
  });

  it("rebinds an executor that disappears during planning without stealing a sibling reservation", async () => {
    const tr = new TaskGoalRuntime({
      enabled: true,
      mode: "active",
      decisionIntervalTicks: 1,
      eventDriven: { enabled: true },
    });
    const operator = createAgentContract({
      agentId: "strike-planner",
      authorityLevel: "frontline",
      inputPolicy: {
        worldState: ["*"], events: ["*"], taskGoals: "own",
        executorCatalog: ["*"], memory: "session",
      },
    });
    tr.setContracts([operator]);
    tr.ensureGlobalGoal({ globalGoalId: "mission", objective: "清除剩余阵地", source: "manual", tickId: 0 });
    const executor = (instanceId: string) => createExecutorCatalogEntry({
      executorId: `exec.agent.${instanceId}.wTWpSCUl`,
      engineAction: "wTWpSCUl",
      invocationKind: "one_shot",
      agentInstanceId: instanceId,
      instanceSelector: { instanceId },
      paramSchema: {
        type: "object", required: ["targetId"],
        properties: { targetId: { type: "string" } },
      },
    });
    const stale = executor("weapon-stale");
    const reserved = executor("weapon-reserved");
    const replacement = executor("weapon-replacement");
    tr.catalog.loadFromResponse({
      catalogVersion: "catalog-before-model",
      generatedAt: new Date(0).toISOString(),
      recordSig: "record",
      executors: [stale, reserved, replacement],
    }, 1);
    const worldStateSummary = { tracks: [
      {
        targetId: "target-a", targetRole: "short_range_air_defense",
        identityStatus: "resolved", affiliation: "opposing",
        discoveryStatus: "stable", confirmed: true,
      },
      {
        targetId: "target-b", targetRole: "long_range_launcher",
        identityStatus: "resolved", affiliation: "opposing",
        discoveryStatus: "stable", confirmed: true,
      },
    ] };
    let calls = 0;
    tr.initializeOrchestrator(new InMemoryApprovalTaskClient(), new AgentLoopRunner({
      generate: async () => {
        calls += 1;
        tr.catalog.loadFromResponse({
          catalogVersion: "catalog-after-model",
          generatedAt: new Date(1).toISOString(),
          recordSig: "record",
          executors: [reserved, replacement],
        }, 2);
        return { raw: JSON.stringify({
          patches: [],
          plan: {
            decision: "create_batch",
            executionMode: "parallel",
            maxConcurrency: 2,
            completionPolicy: "all",
            deferredTargets: [],
            assignments: [
              {
                targetCandidateId: "target:target-a",
                executorCandidateId: "option:target-a:weapon-stale:wTWpSCUl",
                priority: 80,
                reason: "先处理近防节点",
              },
              {
                targetCandidateId: "target:target-b",
                executorCandidateId: "option:target-b:weapon-reserved:wTWpSCUl",
                priority: 70,
                reason: "并行处理发射车",
              },
            ],
          },
          notes: [],
        }) };
      },
    }));

    tr.onTick({
      recordSig: "record", tickId: 1, worldSnapshotHash: "snapshot-1",
      worldStateSummary,
    });
    await tr.orchestrator?.waitForIdle();

    expect(calls).toBe(1);
    const actions = tr.graph.list().filter((goal) => (goal.kind ?? "action") === "action");
    expect(actions).toHaveLength(2);
    expect(actions.find((goal) => goal.executorParams.targetId === "target-a")?.executorId)
      .toBe(replacement.executorId);
    expect(actions.find((goal) => goal.executorParams.targetId === "target-b")?.executorId)
      .toBe(reserved.executorId);
    expect(tr.journal.events()).toContainEqual(expect.objectContaining({
      type: "plan.executor.rebound",
      previousExecutorId: stale.executorId,
      executorId: replacement.executorId,
    }));
    expect(tr.journal.events()).toContainEqual(expect.objectContaining({
      type: "plan.commit.succeeded",
    }));
  });

  it("retries a completed model run when its atomic plan is rejected at commit", async () => {
    const tr = new TaskGoalRuntime({
      enabled: true,
      mode: "active",
      decisionIntervalTicks: 1,
      eventDriven: { enabled: true },
    });
    tr.setContracts([createAgentContract({
      agentId: "strike-planner",
      authorityLevel: "frontline",
      inputPolicy: {
        worldState: ["*"], events: ["*"], taskGoals: "own",
        executorCatalog: ["*"], memory: "session",
      },
    })]);
    tr.ensureGlobalGoal({ globalGoalId: "mission", objective: "清除剩余阵地", source: "manual", tickId: 0 });
    const executor = (instanceId: string) => createExecutorCatalogEntry({
      executorId: `exec.agent.${instanceId}.wTWpSCUl`, engineAction: "wTWpSCUl",
      invocationKind: "one_shot", agentInstanceId: instanceId,
      instanceSelector: { instanceId },
      paramSchema: { type: "object", required: ["targetId"], properties: { targetId: { type: "string" } } },
    });
    const stale = executor("weapon-stale");
    const retry = executor("weapon-retry");
    const recovered = executor("weapon-recovered");
    tr.catalog.loadFromResponse({
      catalogVersion: "catalog-before-rejection",
      generatedAt: new Date(0).toISOString(),
      recordSig: "record",
      executors: [stale],
    }, 1);
    let calls = 0;
    tr.initializeOrchestrator(new InMemoryApprovalTaskClient(), new AgentLoopRunner({
      generate: async () => {
        calls += 1;
        if (calls <= 2) {
          tr.catalog.loadFromResponse({
            catalogVersion: `catalog-empty-${calls}`,
            generatedAt: new Date(calls).toISOString(),
            recordSig: "record",
            executors: [],
          }, calls + 1);
          const instanceId = calls === 1 ? "weapon-stale" : "weapon-retry";
          return { raw: JSON.stringify({
            patches: [],
            plan: {
              decision: "create_batch",
              executionMode: "parallel",
              maxConcurrency: 1,
              completionPolicy: "all",
              deferredTargets: [],
              assignments: [{
                targetCandidateId: "target:target-a",
                executorCandidateId: `option:target-a:${instanceId}:wTWpSCUl`,
                priority: 80,
                reason: "执行打击",
              }],
            },
            notes: [],
          }) };
        }
        return { raw: JSON.stringify({
          patches: [],
          plan: {
            decision: "create_batch",
            executionMode: "parallel",
            maxConcurrency: 1,
            completionPolicy: "all",
            assignments: [{
              targetCandidateId: "target:target-a",
              executorCandidateId: "option:target-a:weapon-recovered:wTWpSCUl",
              priority: 80,
              reason: "使用恢复后的执行器继续打击",
            }],
            deferredTargets: [],
          },
          notes: [],
        }) };
      },
    }));
    const worldStateSummary = { tracks: [{
      targetId: "target-a", targetRole: "short_range_air_defense",
      identityStatus: "resolved", affiliation: "opposing",
      discoveryStatus: "stable", confirmed: true,
    }] };

    tr.onTick({ recordSig: "record", tickId: 1, worldSnapshotHash: "snapshot-1", worldStateSummary });
    await tr.orchestrator?.waitForIdle();
    expect(tr.journal.events()).toContainEqual(expect.objectContaining({
      type: "plan.commit.rejected",
    }));
    expect(tr.journal.events()).toContainEqual(expect.objectContaining({
      type: "global_goal.planning_retry_scheduled",
      globalGoalId: "mission",
    }));

    tr.catalog.loadFromResponse({
      catalogVersion: "catalog-retry",
      generatedAt: new Date(2).toISOString(),
      recordSig: "record",
      executors: [retry],
    }, 2);
    tr.onTick({ recordSig: "record", tickId: 2, worldSnapshotHash: "snapshot-2", worldStateSummary });
    await tr.orchestrator?.waitForIdle();
    expect(calls).toBe(2);

    tr.onTick({ recordSig: "record", tickId: 3, worldSnapshotHash: "snapshot-3", worldStateSummary });
    await tr.orchestrator?.waitForIdle();
    expect(calls).toBe(2);

    tr.catalog.loadFromResponse({
      catalogVersion: "catalog-recovered",
      generatedAt: new Date(4).toISOString(),
      recordSig: "record",
      executors: [recovered],
    }, 4);
    tr.onTick({ recordSig: "record", tickId: 4, worldSnapshotHash: "snapshot-4", worldStateSummary });
    await tr.orchestrator?.waitForIdle();
    expect(calls).toBe(3);
  });

  it("keeps a sealed milestone without an executor pending until matching stage evidence arrives", () => {
    const tr = new TaskGoalRuntime({
      enabled: true,
      mode: "active",
      stageGates: [{
        id: "suppression-before-strike",
        prerequisiteContribution: "suppression_window",
        blockActionGoals: true,
      }],
    });
    const created = tr.graph.applyPatch({
      tickId: 1,
      patch: createTaskGoalPatch("create", {
        taskGoalId: "suppression-window",
        parentGlobalGoalId: "mission",
        kind: "milestone",
        contribution: "suppression_window",
        decompositionStatus: "sealed",
        executorId: "",
        successCriteria: {
          stageGate: {
            type: "target_effect",
            targetId: "radar-01",
            sourceAgentId: "ew-uav-01",
            targetRole: "fire_control_radar",
            eventTypes: [],
            acceptedEffects: ["scan_inactive"],
          },
        },
      }),
    });
    expect(created.ok).toBe(true);

    tr.onTick({
      recordSig: "record",
      tickId: 2,
      worldSnapshotHash: "snapshot-2",
      planningEnabled: false,
      recentEvents: [{
        eventId: "evt-update",
        type: "target_updated",
        targetId: "radar-01",
        sourceAgentId: "ew-uav-01",
        distance: 110_000,
      }],
    });
    expect(tr.graph.get("suppression-window")?.state).toBe("validating");
    const todoWrites: TodoItem[] = [];
    tr.syncTaskGoalsToTodos({
      tickId: 2,
      todos: [],
      writeTodo: (todo) => todoWrites.push(todo),
    });
    expect(todoWrites).toEqual([]);
    expect(tr.graph.get("suppression-window")?.state).toBe("validating");

    tr.onTick({
      recordSig: "record",
      tickId: 3,
      worldSnapshotHash: "snapshot-3",
      planningEnabled: false,
      worldStateSummary: {
        targets: [{
          targetId: "radar-01",
          targetRole: "fire_control_radar",
          ewSuppressed: true,
          radarScanState: "sleep",
          effectState: "scan_inactive",
          effectSourceAgentId: "ew-uav-01",
        }],
      },
    });
    expect(tr.graph.get("suppression-window")?.state).toBe("succeeded");
    expect(tr.journal.events()).toContainEqual(expect.objectContaining({
      type: "task_goal.state.changed",
      reason: expect.stringContaining("radar-01"),
    }));
  });

  it("repairs a milestone leaked into the executable TODO lifecycle", () => {
    const tr = new TaskGoalRuntime({
      enabled: true,
      mode: "active",
      stageGates: [{
        id: "suppression-before-strike",
        prerequisiteContribution: "suppression_window",
        blockActionGoals: true,
      }],
    });
    tr.graph.applyPatch({
      tickId: 1,
      patch: createTaskGoalPatch("create", {
        taskGoalId: "suppression-window",
        parentGlobalGoalId: "mission",
        kind: "milestone",
        contribution: "suppression_window",
        decompositionStatus: "sealed",
        executorId: "",
        successCriteria: {
          stageGate: {
            type: "target_effect",
            targetId: "radar-01",
            sourceAgentId: "ew-uav-01",
            targetRole: "fire_control_radar",
            eventTypes: [],
            acceptedEffects: ["scan_inactive"],
          },
        },
      }),
    });
    const legacyState = tr.graph.exportState();
    legacyState.goals[0].state = "failed";
    tr.graph.restore(legacyState);

    tr.onTick({
      recordSig: "record",
      tickId: 2,
      worldSnapshotHash: "snapshot-2",
      planningEnabled: false,
    });
    expect(tr.graph.get("suppression-window")?.state).toBe("validating");

    const leakedTodo: TodoItem = {
      todoId: "taskgoal_suppression-window",
      title: "Wait for suppression",
      description: "Wait for suppression",
      state: "blocked",
      goalId: "suppression-window",
      executorId: "",
      executorParams: {},
      priority: 50,
      dependsOn: [],
      trigger: { type: "immediate" },
      createdAtTick: 1,
      updatedAtTick: 1,
      blockedReason: "executor unavailable",
    };
    const writes: TodoItem[] = [];
    tr.syncTaskGoalsToTodos({
      tickId: 2,
      todos: [leakedTodo],
      writeTodo: (todo) => writes.push(todo),
    });
    expect(writes).toEqual([
      expect.objectContaining({
        goalId: "suppression-window",
        state: "cancelled",
        blockedReason: expect.stringContaining("not executable"),
      }),
    ]);
    expect(tr.graph.get("suppression-window")?.state).toBe("validating");
    expect(tr.journal.events()).toContainEqual(expect.objectContaining({
      reason: "recovered milestone from invalid executable lifecycle state",
    }));
  });

  it("repairs a tower-bound suppression milestone and completes it from engine-confirmed scan state", () => {
    const tr = new TaskGoalRuntime({
      enabled: true,
      mode: "active",
      stageGates: [{
        id: "suppression-before-strike",
        prerequisiteContribution: "suppression_window",
        blockActionGoals: true,
      }],
    });
    tr.graph.applyPatch({
      tickId: 1,
      patch: createTaskGoalPatch("create", {
        taskGoalId: "suppression-window",
        parentGlobalGoalId: "mission",
        kind: "milestone",
        contribution: "suppression_window",
        decompositionStatus: "sealed",
        executorId: "",
        successCriteria: {
          stageGate: {
            type: "target_effect",
            targetId: "radar-01",
            sourceAgentId: "tower-red",
            eventTypes: ["target_updated"],
            maxDistanceMeters: 100_000,
          },
        },
      }),
    });

    tr.onTick({
      recordSig: "record",
      tickId: 2,
      worldSnapshotHash: "snapshot-2",
      planningEnabled: false,
      worldStateSummary: {
        platforms: [
          { id: "tower-red", type: "scenario2_red_command_tower", position: { lon: 119.76, lat: 25.65 } },
          { id: "ew-uav-01", type: "scenario2_red_ew_uav", position: { lon: 120.12, lat: 24.32 } },
        ],
        targets: [{
          targetId: "radar-01",
          targetRole: "fire_control_radar",
          location: { lon: 120.929125, lat: 24.820175 },
          ewSuppressed: true,
          radarScanState: "sleep",
          effectState: "scan_inactive",
          effectSourceAgentId: "ew-uav-01",
        }],
      },
      recentEvents: [{
        eventId: "ew-update-without-distance",
        type: "target_updated",
        targetId: "radar-01",
        sourceAgentId: "ew-uav-01",
        location: { lon: 120.929125, lat: 24.820175 },
      }],
    });

    expect(tr.graph.get("suppression-window")).toMatchObject({
      state: "succeeded",
      successCriteria: {
        stageGate: { sourceAgentId: "ew-uav-01" },
      },
    });
  });

  it("repairs an existing ECS-bound milestone to the unique radar and completes it in the same tick", () => {
    const tr = new TaskGoalRuntime({
      enabled: true,
      mode: "active",
      stageGates: [{
        id: "suppression-before-strike",
        prerequisiteContribution: "suppression_window",
        blockActionGoals: true,
      }],
    });
    tr.graph.applyPatch({
      tickId: 1,
      patch: createTaskGoalPatch("create", {
        taskGoalId: "legacy-suppression-ecs-01",
        parentGlobalGoalId: "mission",
        kind: "milestone",
        contribution: "suppression_window",
        decompositionStatus: "sealed",
        executorId: "",
        successCriteria: {
          stageGate: {
            type: "target_effect",
            targetId: "ecs-01",
            sourceAgentId: "ew-uav-01",
            targetRole: "fire_control_radar",
            eventTypes: [],
            acceptedEffects: ["scan_inactive"],
          },
        },
      }),
    });

    tr.onTick({
      recordSig: "record",
      tickId: 2,
      worldSnapshotHash: "snapshot-2",
      planningEnabled: false,
      stageGateEvidenceState: {
        platforms: [{ id: "ew-uav-01", type: "electronic_warfare_uav" }],
        targets: [
          { targetId: "ecs-01", targetRole: "engagement_control", identityStatus: "resolved", affiliation: "opposing" },
          {
            targetId: "radar-01",
            targetRole: "fire_control_radar",
            identityStatus: "resolved",
            affiliation: "opposing",
            ewSuppressed: true,
            radarScanState: "sleep",
            effectState: "scan_inactive",
            effectSourceAgentId: "ew-uav-01",
          },
        ],
      },
    });

    expect(tr.graph.get("legacy-suppression-ecs-01")).toMatchObject({
      state: "succeeded",
      successCriteria: {
        stageGate: {
          targetId: "radar-01",
          targetRole: "fire_control_radar",
          sourceAgentId: "ew-uav-01",
        },
      },
    });
  });

  it("keeps an ambiguous stage gate validating without waking agents while evidence settles", async () => {
    const tr = new TaskGoalRuntime({
      enabled: true,
      mode: "active",
      globalPlanningEnabled: true,
      decisionIntervalTicks: 1,
      eventDriven: { enabled: false },
      stageGates: [{
        id: "suppression-before-strike",
        prerequisiteContribution: "suppression_window",
        blockActionGoals: true,
      }],
    });
    tr.setContracts([createAgentContract({ agentId: "commander", authorityLevel: "supervisor" })]);
    tr.ensureGlobalGoal({ globalGoalId: "mission", objective: "形成压制窗口", source: "manual", tickId: 0 });
    tr.graph.applyPatch({
      tickId: 1,
      patch: createTaskGoalPatch("create", {
        taskGoalId: "invalid-suppression",
        parentGlobalGoalId: "mission",
        kind: "milestone",
        contribution: "suppression_window",
        decompositionStatus: "sealed",
        executorId: "",
        successCriteria: {
          stageGate: {
            type: "target_effect",
            targetId: "ecs-01",
            sourceAgentId: "ew-uav-01",
            targetRole: "fire_control_radar",
            eventTypes: [],
            acceptedEffects: ["scan_inactive"],
          },
        },
      }),
    });
    const llm = new FakeAgentLoopLlmProvider();
    llm.setResponse(FakeAgentLoopLlmProvider.emptyPatchesResponse);
    tr.initializeOrchestrator(new InMemoryApprovalTaskClient(), new AgentLoopRunner(llm));

    tr.onTick({
      recordSig: "record",
      tickId: 2,
      worldSnapshotHash: "ambiguous-targets",
      worldStateSummary: { targets: [] },
      stageGateEvidenceState: {
        targets: [
          { targetId: "ecs-01", targetRole: "engagement_control", identityStatus: "resolved", affiliation: "opposing" },
          { targetId: "radar-01", targetRole: "fire_control_radar", identityStatus: "resolved", affiliation: "opposing" },
          { targetId: "radar-02", targetRole: "fire_control_radar", identityStatus: "resolved", affiliation: "opposing" },
        ],
      },
    });
    await tr.orchestrator?.waitForIdle();

    expect(tr.graph.get("invalid-suppression")?.state).toBe("validating");
    expect(llm.prompts).toHaveLength(0);
    expect(tr.journal.events()).toContainEqual(expect.objectContaining({
      type: "task_goal.stage_gate.binding",
      status: "waiting",
      code: "suppression_target_role_mismatch",
      reason: expect.stringContaining("classified as engagement_control"),
    }));
    expect(tr.journal.events()).not.toContainEqual(expect.objectContaining({
      type: "task_goal.state.changed",
      after: expect.objectContaining({ taskGoalId: "invalid-suppression", state: "cancelled" }),
    }));
  });

  it("completes a suppression stage gate after a temporarily missing target returns with engine evidence", async () => {
    const tr = new TaskGoalRuntime({
      enabled: true,
      mode: "active",
      globalPlanningEnabled: false,
      decisionIntervalTicks: 1,
      eventDriven: { enabled: false },
      stageGates: [{
        id: "suppression-before-strike",
        prerequisiteContribution: "suppression_window",
        blockActionGoals: true,
      }],
    });
    tr.ensureGlobalGoal({ globalGoalId: "mission", objective: "形成压制窗口", source: "manual", tickId: 0 });
    tr.graph.applyPatch({
      tickId: 1,
      patch: createTaskGoalPatch("create", {
        taskGoalId: "suppression-radar-01",
        parentGlobalGoalId: "mission",
        kind: "milestone",
        contribution: "suppression_window",
        decompositionStatus: "sealed",
        executorId: "",
        successCriteria: {
          stageGate: {
            type: "target_effect",
            targetId: "radar-01",
            sourceAgentId: "ew-uav-01",
            targetRole: "fire_control_radar",
            eventTypes: [],
            acceptedEffects: ["scan_inactive"],
          },
        },
      }),
    });

    tr.onTick({
      recordSig: "record",
      tickId: 2,
      worldSnapshotHash: "radar-temporarily-missing",
      planningEnabled: false,
      worldStateSummary: { targets: [] },
      stageGateEvidenceState: {
        platforms: [{ id: "ew-uav-01", type: "electronic_warfare_uav" }],
        targets: [
          { targetId: "radar-02", targetRole: "fire_control_radar", identityStatus: "resolved", affiliation: "opposing" },
          { targetId: "radar-03", targetRole: "fire_control_radar", identityStatus: "resolved", affiliation: "opposing" },
        ],
      },
    });

    expect(tr.graph.get("suppression-radar-01")?.state).toBe("validating");
    expect(tr.journal.events()).toContainEqual(expect.objectContaining({
      type: "task_goal.stage_gate.binding",
      taskGoalId: "suppression-radar-01",
      status: "waiting",
      code: "suppression_target_unresolved",
    }));

    tr.onTick({
      recordSig: "record",
      tickId: 3,
      worldSnapshotHash: "radar-returned-suppressed",
      planningEnabled: false,
      worldStateSummary: { targets: [] },
      stageGateEvidenceState: {
        platforms: [{ id: "ew-uav-01", type: "electronic_warfare_uav" }],
        targets: [{
          targetId: "radar-01",
          targetRole: "fire_control_radar",
          identityStatus: "resolved",
          affiliation: "opposing",
          ewSuppressed: true,
          radarScanState: "sleep",
          effectState: "scan_inactive",
          effectSourceAgentId: "ew-uav-01",
        }],
      },
    });

    expect(tr.graph.get("suppression-radar-01")?.state).toBe("succeeded");
    expect(tr.journal.events()).toContainEqual(expect.objectContaining({
      type: "task_goal.stage_gate.binding",
      taskGoalId: "suppression-radar-01",
      status: "recovered",
    }));
  });

  it("runs the original supervisor and coordinator against the operator goal even without executors", async () => {
    const tr = new TaskGoalRuntime({ enabled: true, mode: "active", globalPlanningEnabled: true, decisionIntervalTicks: 1 });
    tr.setContracts([
      createAgentContract({ agentId: "commander", authorityLevel: "supervisor" }),
      createAgentContract({ agentId: "staff", authorityLevel: "coordinator" }),
    ]);
    tr.ensureGlobalGoal({ globalGoalId: "mission", objective: "形成可用突防窗口", source: "manual", tickId: 0 });
    const llm = new FakeAgentLoopLlmProvider();
    llm.setResponse('{"patches":[],"notes":[]}');
    tr.initializeOrchestrator(new InMemoryApprovalTaskClient(), new AgentLoopRunner(llm));
    tr.onTick({ recordSig: "record", tickId: 1, worldSnapshotHash: "visible-hash", planningEnabled: true,
      worldStateSummary: { platforms: [{ agentId: "r1", status: "ready" }] }, sessionMemory: '{"tickId":1}' });
    await tr.orchestrator?.waitForIdle();
    expect(llm.prompts).toHaveLength(2);
    expect(llm.prompts.every(prompt => prompt.includes("形成可用突防窗口"))).toBe(true);
  });

  it("routes gated stage planning to command and post-gate action planning to execution", async () => {
    const tr = new TaskGoalRuntime({
      enabled: true,
      mode: "active",
      globalPlanningEnabled: true,
      decisionIntervalTicks: 1,
      eventDriven: { enabled: true },
      stageGates: [{
        id: "suppression-before-strike",
        prerequisiteContribution: "suppression_window",
        blockActionGoals: true,
      }],
    });
    tr.setContracts([
      createAgentContract({ agentId: "commander", authorityLevel: "supervisor" }),
      createAgentContract({ agentId: "staff", authorityLevel: "coordinator" }),
      createAgentContract({ agentId: "operator", authorityLevel: "frontline" }),
    ]);
    tr.ensureGlobalGoal({ globalGoalId: "mission", objective: "先压制后打击", source: "manual", tickId: 0 });
    const llm = new FakeAgentLoopLlmProvider();
    llm.setResponses([
      { raw: FakeAgentLoopLlmProvider.emptyPatchesResponse },
      { raw: FakeAgentLoopLlmProvider.emptyPatchesResponse },
    ]);
    tr.initializeOrchestrator(new InMemoryApprovalTaskClient(), new AgentLoopRunner(llm));

    tr.onTick({ recordSig: "record", tickId: 1, worldSnapshotHash: "initial", recentEvents: [] });
    await tr.orchestrator?.waitForIdle();

    tr.graph.applyPatch({
      tickId: 2,
      patch: createTaskGoalPatch("create", {
        taskGoalId: "suppression-radar-01",
        parentGlobalGoalId: "mission",
        ownerAgentId: "commander",
        kind: "milestone",
        contribution: "suppression_window",
        decompositionStatus: "sealed",
        executorId: "",
        successCriteria: {
          stageGate: {
            type: "target_effect",
            targetId: "radar-01",
            sourceAgentId: "ew-uav-01",
            targetRole: "fire_control_radar",
            eventTypes: [],
            acceptedEffects: ["scan_inactive"],
          },
        },
      }),
    });
    tr.graph.completeMilestone("suppression-radar-01", 2);
    tr.onTick({ recordSig: "record", tickId: 2, worldSnapshotHash: "gate-complete", recentEvents: [] });
    await tr.orchestrator?.waitForIdle();

    const agents = tr.journal.events().flatMap((event) =>
      event.type === "agent.run.completed" ? [event.record.agentId] : []
    );
    expect(agents).toEqual(["commander", "operator"]);
    expect(llm.prompts).toHaveLength(2);
  });

  it("rejects a supervisor conclusion while the canonical current-target view is non-empty", async () => {
    const tr = new TaskGoalRuntime({
      enabled: true,
      mode: "active",
      globalPlanningEnabled: true,
      autoCompleteGlobalGoalOnChildSuccess: false,
      decisionIntervalTicks: 1,
      eventDriven: { enabled: false },
    });
    tr.setContracts([createAgentContract({ agentId: "commander", authorityLevel: "supervisor" })]);
    tr.ensureGlobalGoal({ globalGoalId: "mission", objective: "清除已识别防空节点并完成评估", source: "manual", tickId: 0 });
    tr.graph.restore({ revision: 1, goals: [createTaskGoal({
      taskGoalId: "strike-radar",
      parentGlobalGoalId: "mission",
      kind: "action",
      state: "succeeded",
      successCriteria: { targetId: "radar-01", acceptedTargetEffects: ["destroyed"] },
    })] });
    const llm = new FakeAgentLoopLlmProvider();
    llm.setResponse(JSON.stringify({
      patches: [], notes: ["任务收束"],
      conclusion: {
        outcome: "succeeded",
        reason: "最终目标的可见效果已满足",
        summary: "雷达打击结果已确认，红方任务完成。",
        assessment: ["火控链已退化"],
        remainingWork: [],
        evidenceRefs: ["task-goal:strike-radar:succeeded"],
      },
    }));
    tr.initializeOrchestrator(new InMemoryApprovalTaskClient(), new AgentLoopRunner(llm));

    tr.onTick({
      recordSig: "record",
      tickId: 8,
      worldSnapshotHash: "snapshot-8",
      planningEnabled: true,
      worldStateSummary: {
        tickId: 8,
        snapshotRef: "snapshot-8",
        targets: [
          { targetId: "radar-01", affiliation: "opposing", targetRole: "fire_control_radar", effectState: "destroyed" },
          { targetId: "launcher-02", targetName: "M901-2", affiliation: "opposing", targetRole: "long_range_launcher", discoveryStatus: "stable", lastUpdateTick: 8 },
        ],
      },
    });
    await tr.orchestrator?.waitForIdle();

    const finalGoal = tr.state().globalGoals[0];
    expect(finalGoal.state).toBe("active");
    expect(finalGoal.executionReport).toBeUndefined();
    expect(tr.journal.events()).toContainEqual(expect.objectContaining({
      type: "global_goal.conclusion.rejected",
      reason: "current opposing targets remain: launcher-02",
    }));
  });

  it("finalizes an evidence-satisfied in-flight action before accepting the final conclusion", async () => {
    const tr = new TaskGoalRuntime({
      enabled: true,
      mode: "active",
      globalPlanningEnabled: true,
      autoCompleteGlobalGoalOnChildSuccess: false,
      decisionIntervalTicks: 1,
      eventDriven: { enabled: false },
    });
    tr.setContracts([createAgentContract({ agentId: "commander", authorityLevel: "supervisor" })]);
    tr.ensureGlobalGoal({ globalGoalId: "mission", objective: "清除最后一个阵地目标并汇总", source: "manual", tickId: 0 });
    tr.graph.restore({ revision: 1, goals: [createTaskGoal({
      taskGoalId: "strike-last-launcher",
      parentGlobalGoalId: "mission",
      kind: "action",
      state: "waiting_engine_feedback",
      executorParams: { targetId: "launcher-last" },
      successCriteria: { targetId: "launcher-last", acceptedTargetEffects: ["destroyed"] },
    })] });
    const llm = new FakeAgentLoopLlmProvider();
    llm.setResponse(JSON.stringify({
      patches: [], notes: ["任务收束"],
      conclusion: {
        outcome: "succeeded",
        reason: "最后一个目标已有权威毁伤证据",
        summary: "阵地目标清除完成。",
        assessment: ["最后目标已毁伤"],
        remainingWork: [],
        evidenceRefs: ["target:launcher-last:destroyed"],
      },
    }));
    tr.initializeOrchestrator(new InMemoryApprovalTaskClient(), new AgentLoopRunner(llm));

    tr.onTick({
      recordSig: "record",
      tickId: 12,
      worldSnapshotHash: "snapshot-12",
      planningEnabled: true,
      worldStateSummary: {
        tickId: 12,
        targets: [],
        terminalTargets: [{
          targetId: "launcher-last",
          affiliation: "opposing",
          effectState: "destroyed",
          discoveryStatus: "terminal",
        }],
        tracks: [],
      },
    });
    await tr.orchestrator?.waitForIdle();

    expect(tr.graph.get("strike-last-launcher")?.state).toBe("succeeded");
    expect(tr.state().globalGoals[0]).toMatchObject({
      state: "succeeded",
      executionReport: {
        outcome: "succeeded",
        taskGoals: { succeeded: 1, unresolved: 0 },
      },
    });
  });

  it("rejects a supervisor conclusion while any TaskGoal remains unresolved", async () => {
    const tr = new TaskGoalRuntime({
      enabled: true,
      mode: "active",
      globalPlanningEnabled: true,
      autoCompleteGlobalGoalOnChildSuccess: false,
      decisionIntervalTicks: 1,
      eventDriven: { enabled: false },
    });
    tr.setContracts([createAgentContract({ agentId: "commander", authorityLevel: "supervisor" })]);
    tr.ensureGlobalGoal({ globalGoalId: "mission", objective: "完成防空节点清理", source: "manual", tickId: 0 });
    tr.graph.restore({ revision: 1, goals: [
      createTaskGoal({ taskGoalId: "strike-radar", parentGlobalGoalId: "mission", kind: "action", state: "succeeded" }),
      createTaskGoal({ taskGoalId: "site-clearance", parentGlobalGoalId: "mission", kind: "milestone", state: "blocked", executorId: "" }),
    ] });
    const llm = new FakeAgentLoopLlmProvider();
    llm.setResponse(JSON.stringify({
      patches: [], notes: [],
      conclusion: { outcome: "partial", reason: "没有其他动作", summary: "部分完成。", assessment: [], remainingWork: ["site-clearance"], evidenceRefs: [] },
    }));
    tr.initializeOrchestrator(new InMemoryApprovalTaskClient(), new AgentLoopRunner(llm));
    tr.onTick({ recordSig: "record", tickId: 9, worldSnapshotHash: "snapshot-9", planningEnabled: true, worldStateSummary: { tickId: 9 } });
    await tr.orchestrator?.waitForIdle();

    expect(tr.state().globalGoals[0].state).toBe("active");
    expect(tr.state().globalGoals[0].executionReport).toBeUndefined();
    expect(tr.journal.events()).toContainEqual(expect.objectContaining({
      type: "global_goal.conclusion.rejected",
      reason: expect.stringContaining("site-clearance"),
    }));
  });

  it("closes an aggregate milestone when its cancelled latest attempt already has terminal target evidence", async () => {
    const tr = new TaskGoalRuntime({
      enabled: true,
      mode: "active",
      globalPlanningEnabled: true,
      autoCompleteGlobalGoalOnChildSuccess: false,
      decisionIntervalTicks: 1,
      eventDriven: { enabled: true },
    });
    tr.setContracts([createAgentContract({ agentId: "commander", authorityLevel: "supervisor" })]);
    tr.ensureGlobalGoal({ globalGoalId: "mission", objective: "清除当前已确认目标并完成评估", source: "manual", tickId: 0 });
    tr.graph.restore({ revision: 3, goals: [
      createTaskGoal({
        taskGoalId: "batch-3",
        parentGlobalGoalId: "mission",
        kind: "milestone",
        state: "validating",
        decompositionStatus: "sealed",
        completionPolicy: "all",
        executorId: "",
      }),
      createTaskGoal({
        taskGoalId: "strike-778-att3",
        parentGlobalGoalId: "mission",
        parentTaskGoalId: "batch-3",
        kind: "action",
        state: "cancelled",
        executorParams: { targetId: "target-778" },
        successCriteria: { targetId: "target-778", acceptedTargetEffects: ["destroyed", "disabled"] },
      }),
    ] });
    const llm = new FakeAgentLoopLlmProvider();
    llm.setResponse(JSON.stringify({
      patches: [], notes: ["任务收束"],
      conclusion: {
        outcome: "succeeded",
        reason: "目标终态证据已经满足最终目标",
        summary: "全部已确认目标均已失效。",
        assessment: ["范围毁伤计入目标完成结果"],
        remainingWork: [],
        evidenceRefs: ["target:target-778:destroyed"],
      },
    }));
    tr.initializeOrchestrator(new InMemoryApprovalTaskClient(), new AgentLoopRunner(llm));

    tr.onTick({
      recordSig: "record",
      tickId: 20,
      worldSnapshotHash: "snapshot-20",
      planningEnabled: true,
      worldStateSummary: {
        tickId: 20,
        targets: [],
        terminalTargets: [{
          targetId: "target-778",
          affiliation: "opposing",
          effectState: "destroyed",
          discoveryStatus: "terminal",
        }],
        tracks: [{
          trackId: "stale-778",
          targetId: "target-778",
          affiliation: "opposing",
          confirmed: true,
          discoveryStatus: "stable",
        }],
      },
    });
    await tr.orchestrator?.waitForIdle();

    expect(tr.graph.get("batch-3")?.state).toBe("succeeded");
    expect(tr.state().globalGoals[0]).toMatchObject({
      state: "succeeded",
      executionReport: { outcome: "succeeded", authority: "agent_assessment" },
    });
    expect(llm.prompts).toHaveLength(1);
    expect(llm.prompts[0]).toContain("canonical current-target projection is empty");
    expect(llm.prompts[0]).toContain("availableOperationalExecutorCount");
    expect(llm.prompts[0]).toContain("availableExecutors=0 does not prove");
    expect(llm.prompts[0]).not.toContain("# Available Executors");
  });

  it("generates a runtime evidence report when the closure supervisor returns no conclusion", async () => {
    const tr = new TaskGoalRuntime({
      enabled: true,
      mode: "active",
      globalPlanningEnabled: true,
      autoCompleteGlobalGoalOnChildSuccess: false,
      decisionIntervalTicks: 1,
      eventDriven: { enabled: true },
    });
    tr.setContracts([createAgentContract({ agentId: "commander", authorityLevel: "supervisor" })]);
    tr.ensureGlobalGoal({ globalGoalId: "mission", objective: "完成目标清除并汇总", source: "manual", tickId: 0 });
    tr.graph.restore({ revision: 1, goals: [createTaskGoal({
      taskGoalId: "strike-radar",
      parentGlobalGoalId: "mission",
      kind: "action",
      state: "replan_required",
      successCriteria: { targetId: "radar-01", acceptedTargetEffects: ["destroyed"] },
    })] });
    const llm = new FakeAgentLoopLlmProvider();
    llm.setResponse('{"patches":[],"notes":["没有新增任务"],"conclusion":null}');
    tr.initializeOrchestrator(new InMemoryApprovalTaskClient(), new AgentLoopRunner(llm));

    tr.onTick({
      recordSig: "record",
      tickId: 21,
      worldSnapshotHash: "snapshot-21",
      planningEnabled: true,
      worldStateSummary: {
        tickId: 21,
        targets: [],
        terminalTargets: [],
        tracks: [],
      },
      stageGateEvidenceState: {
        tickId: 21,
        targets: [{ targetId: "radar-01", affiliation: "opposing", effectState: "destroyed" }],
        tracks: [],
      },
    });
    await tr.orchestrator?.waitForIdle();

    expect(tr.state().globalGoals[0]).toMatchObject({
      state: "succeeded",
      executionReport: {
        outcome: "succeeded",
        authority: "runtime_evidence",
        assessedByAgentId: "runtime-evidence-evaluator",
      },
    });
    expect(tr.journal.events()).toContainEqual(expect.objectContaining({
      type: "global_goal.runtime_concluded",
      reason: "supervisor closure returned without a conclusion",
    }));
    expect(tr.journal.events()).toContainEqual(expect.objectContaining({ type: "global_goal.report.generated" }));
  });

  it("keeps a stable track actionable when the transient targets collection is empty", async () => {
    const tr = new TaskGoalRuntime({
      enabled: true,
      mode: "active",
      globalPlanningEnabled: true,
      autoCompleteGlobalGoalOnChildSuccess: false,
      decisionIntervalTicks: 1,
      eventDriven: { enabled: true },
    });
    tr.setContracts([createAgentContract({ agentId: "commander", authorityLevel: "supervisor" })]);
    tr.ensureGlobalGoal({ globalGoalId: "mission", objective: "完成阵地目标清除并汇总", source: "manual", tickId: 0 });
    tr.graph.restore({ revision: 3, goals: [
      createTaskGoal({
        taskGoalId: "strike-radar",
        parentGlobalGoalId: "mission",
        kind: "action",
        state: "succeeded",
      }),
      createTaskGoal({
        taskGoalId: "batch-final",
        parentGlobalGoalId: "mission",
        kind: "milestone",
        state: "validating",
        executorId: "",
        coordinationGroupId: "final-clearance",
        completionPolicy: "all",
        decompositionStatus: "sealed",
      }),
      createTaskGoal({
        taskGoalId: "strike-launcher-a3",
        parentGlobalGoalId: "mission",
        parentTaskGoalId: "batch-final",
        coordinationGroupId: "final-clearance",
        kind: "action",
        state: "replan_required",
        attemptNo: 3,
        executorParams: { targetId: "launcher-01" },
        successCriteria: { targetId: "launcher-01", acceptedTargetEffects: ["destroyed"] },
      }),
    ] });
    const llm = new FakeAgentLoopLlmProvider();
    llm.setResponse(JSON.stringify({
      patches: [], notes: ["完成收束"],
      conclusion: {
        outcome: "succeeded",
        reason: "当前阵营连续多个世界帧没有发现可继续分配的敌方目标",
        summary: "已停止针对旧融合航迹的重复打击规划，并完成本轮任务评估。",
        assessment: ["当前发现目标为空"],
        remainingWork: [],
        evidenceRefs: ["world:current-discovery-empty"],
      },
    }));
    tr.initializeOrchestrator(new InMemoryApprovalTaskClient(), new AgentLoopRunner(llm));

    const worldState = {
      targets: [],
      terminalTargets: [],
      tracks: [{
        trackId: "stale-launcher-track",
        targetId: "launcher-01",
        affiliation: "opposing",
        discoveryStatus: "stable",
        confirmed: true,
      }],
    };
    tr.onTick({ recordSig: "record", tickId: 30, worldSnapshotHash: "snapshot-30", planningEnabled: false, worldStateSummary: { tickId: 30, ...worldState } });
    tr.onTick({ recordSig: "record", tickId: 31, worldSnapshotHash: "snapshot-31", planningEnabled: false, worldStateSummary: { tickId: 31, ...worldState } });
    tr.onTick({ recordSig: "record", tickId: 32, worldSnapshotHash: "snapshot-32", planningEnabled: true, worldStateSummary: { tickId: 32, ...worldState } });
    await tr.orchestrator?.waitForIdle();

    expect(tr.graph.get("strike-launcher-a3")?.state).toBe("replan_required");
    expect(tr.graph.get("batch-final")?.state).toBe("validating");
    expect(tr.state().globalGoals[0]).toMatchObject({ state: "active" });
    expect(llm.prompts).toHaveLength(0);
    expect(tr.journal.events()).not.toContainEqual(expect.objectContaining({
      type: "global_goal.closure.ready",
    }));
  });

  it("does not cancel a command already in flight when the current discovery set is empty", () => {
    const tr = new TaskGoalRuntime({
      enabled: true,
      mode: "active",
      globalPlanningEnabled: true,
      autoCompleteGlobalGoalOnChildSuccess: false,
      decisionIntervalTicks: 1,
      eventDriven: { enabled: true },
    });
    tr.ensureGlobalGoal({ globalGoalId: "mission", objective: "等待在途打击反馈", source: "manual", tickId: 0 });
    tr.graph.restore({ revision: 2, goals: [
      createTaskGoal({ taskGoalId: "completed-branch", parentGlobalGoalId: "mission", kind: "action", state: "succeeded" }),
      createTaskGoal({
        taskGoalId: "in-flight-branch",
        parentGlobalGoalId: "mission",
        kind: "action",
        state: "waiting_engine_feedback",
        executorParams: { targetId: "target-02" },
      }),
    ] });
    const state = { targets: [], tracks: [] };
    for (let tickId = 1; tickId <= 3; tickId += 1) {
      tr.onTick({ recordSig: "record", tickId, worldSnapshotHash: `snapshot-${tickId}`, planningEnabled: false, worldStateSummary: { tickId, ...state } });
    }

    expect(tr.graph.get("in-flight-branch")?.state).toBe("waiting_engine_feedback");
    expect(tr.state().globalGoals[0].state).toBe("active");
  });

  it("requires an operational no-op review before running the supervisor closure", async () => {
    const tr = new TaskGoalRuntime({
      enabled: true,
      mode: "active",
      globalPlanningEnabled: true,
      autoCompleteGlobalGoalOnChildSuccess: false,
      decisionIntervalTicks: 1,
      eventDriven: { enabled: true },
    });
    tr.setContracts([
      createAgentContract({ agentId: "execution", authorityLevel: "frontline" }),
      createAgentContract({ agentId: "commander", authorityLevel: "supervisor" }),
    ]);
    tr.ensureGlobalGoal({ globalGoalId: "mission", objective: "完成打击并汇总", source: "manual", tickId: 0 });
    tr.graph.restore({ revision: 1, goals: [createTaskGoal({
      taskGoalId: "strike-radar",
      parentGlobalGoalId: "mission",
      kind: "action",
      state: "succeeded",
    })] });
    const llm = new FakeAgentLoopLlmProvider();
    llm.setResponses([
      { raw: '{"patches":[],"notes":["没有剩余行动"],"conclusion":null}' },
      { raw: JSON.stringify({
        patches: [], notes: ["完成收束"],
        conclusion: {
          outcome: "succeeded",
          reason: "无剩余目标",
          summary: "最终目标完成。",
          assessment: [], remainingWork: [], evidenceRefs: ["task-goal:strike-radar:succeeded"],
        },
      }) },
    ]);
    tr.initializeOrchestrator(new InMemoryApprovalTaskClient(), new AgentLoopRunner(llm));
    const worldStateSummary = { tickId: 30, targets: [], terminalTargets: [], tracks: [] };

    tr.onTick({ recordSig: "record", tickId: 30, worldSnapshotHash: "snapshot-30", planningEnabled: true, worldStateSummary });
    await tr.orchestrator?.waitForIdle();
    expect(tr.state().globalGoals[0].state).toBe("active");
    expect(llm.prompts).toHaveLength(1);
    expect(llm.prompts[0]).not.toContain("no actionable target or unresolved physical attempt remains");

    tr.onTick({ recordSig: "record", tickId: 31, worldSnapshotHash: "snapshot-31", planningEnabled: true,
      worldStateSummary: { ...worldStateSummary, tickId: 31 } });
    await tr.orchestrator?.waitForIdle();
    expect(llm.prompts).toHaveLength(2);
    expect(llm.prompts[1]).toContain("canonical current-target projection is empty");
    expect(tr.state().globalGoals[0].state).toBe("succeeded");
  });

  it("suspends periodic LLM planning while a configured stage gate waits and resumes when it succeeds", async () => {
    const tr = new TaskGoalRuntime({
      enabled: true,
      mode: "active",
      globalPlanningEnabled: true,
      decisionIntervalTicks: 1,
      eventDriven: { enabled: false },
      stageGates: [{
        id: "suppression-before-strike",
        prerequisiteContribution: "suppression_window",
        blockActionGoals: true,
      }],
    });
    tr.setContracts([createAgentContract({ agentId: "commander", authorityLevel: "supervisor" })]);
    tr.ensureGlobalGoal({ globalGoalId: "mission", objective: "形成压制窗口", source: "manual", tickId: 0 });
    tr.graph.applyPatch({
      tickId: 1,
      patch: createTaskGoalPatch("create", {
        taskGoalId: "suppression-window",
        parentGlobalGoalId: "mission",
        kind: "milestone",
        contribution: "suppression_window",
        decompositionStatus: "sealed",
        executorId: "",
        successCriteria: {
          stageGate: {
            type: "target_effect",
            targetId: "radar-01",
            sourceAgentId: "ew-uav-01",
            eventTypes: [],
            acceptedEffects: ["scan_inactive"],
          },
        },
      }),
    });
    const llm = new FakeAgentLoopLlmProvider();
    llm.setResponse(FakeAgentLoopLlmProvider.emptyPatchesResponse);
    tr.initializeOrchestrator(new InMemoryApprovalTaskClient(), new AgentLoopRunner(llm));

    tr.onTick({
      recordSig: "record",
      tickId: 2,
      worldSnapshotHash: "waiting",
      recentEvents: [{
        eventId: "outside-range",
        type: "target_updated",
        targetId: "radar-01",
        sourceAgentId: "ew-uav-01",
        distance: 150_000,
      }],
    });
    await tr.orchestrator?.waitForIdle();
    expect(llm.prompts).toHaveLength(0);

    tr.onTick({
      recordSig: "record",
      tickId: 3,
      worldSnapshotHash: "gate-open",
      worldStateSummary: {
        targets: Array.from({ length: 12 }, (_, index) => ({ targetId: `other-${index}` })),
      },
      stageGateEvidenceState: {
        targets: [{
          targetId: "radar-01",
          targetRole: "fire_control_radar",
          ewSuppressed: true,
          radarScanState: "sleep",
          effectState: "scan_inactive",
          effectSourceAgentId: "ew-uav-01",
        }],
      },
    });
    await tr.orchestrator?.waitForIdle();

    expect(tr.graph.get("suppression-window")?.state).toBe("succeeded");
    expect(llm.prompts).toHaveLength(1);
  });
  it("cancels legacy plan_suppression goals and their active todos", () => {
    const tr = new TaskGoalRuntime({ enabled: true, mode: "shadow" });
    tr.initializeGlobalGoalsFromScenario({
      recordSig: "sr-fire",
      workspacePath: "/tmp/workspace",
      runtime: {},
      rules: {},
      agents: [],
      workflows: [],
      plans: [{
        name: "forest-fire",
        sourcePath: "/tmp/workspace/plans/forest-fire.md",
        body: "# Forest fire",
        data: {
          domainRuntime: {
            taskGoal: {
              cleanupRules: [{
                id: "remove-obsolete-suppression-planning-stage",
                ownerAgentIds: ["fire-suppression-planner"],
                taskGoalIdPrefixes: ["plan-suppression-"],
                reason: "legacy plan_suppression removed",
              }],
            },
          },
        },
      }],
    } as unknown as LoadedScenario);
    const created = tr.graph.applyPatch({
      tickId: 1,
      patch: createTaskGoalPatch("create", {
        taskGoalId: "plan-suppression-for-fire-source-001",
        parentGlobalGoalId: "forest-fire-suppression-v1",
        ownerAgentId: "fire-suppression-planner",
        executorId: "target-binding-executor",
      }),
    });
    expect(created.ok).toBe(true);

    tr.onTick({
      recordSig: "sr-fire",
      tickId: 2,
      worldSnapshotHash: "snapshot-2",
      planningEnabled: false,
    });
    expect(tr.graph.get("plan-suppression-for-fire-source-001")?.state).toBe("cancelled");

    const todo: TodoItem = {
      todoId: "taskgoal_plan-suppression-for-fire-source-001",
      title: "Plan suppression",
      description: "legacy planning todo",
      state: "assigned",
      goalId: "plan-suppression-for-fire-source-001",
      executorId: "target-binding-executor",
      executorParams: {},
      priority: 90,
      dependsOn: [],
      trigger: { type: "immediate" },
      createdAtTick: 1,
      updatedAtTick: 1,
    };
    const writes: TodoItem[] = [];
    tr.syncTaskGoalsToTodos({ tickId: 2, todos: [todo], writeTodo: (next) => writes.push(next) });

    expect(writes).toContainEqual(expect.objectContaining({
      goalId: "plan-suppression-for-fire-source-001",
      state: "cancelled",
      blockedReason: "legacy plan_suppression removed",
    }));
    expect(tr.journal.events()).toContainEqual(expect.objectContaining({
      type: "task_goal.state.changed",
      reason: "legacy plan_suppression removed",
    }));
  });

  // RM-01: Shadow mode startup
  it("RM-01: shadow mode starts with session state accessible", () => {
    const tr = new TaskGoalRuntime({ enabled: true, mode: "shadow" });
    const state = tr.state();

    expect(state.enabled).toBe(true);
    expect(state.mode).toBe("shadow");
    expect(state.contractCount).toBe(0);
    expect(state.catalogVersion).toBeDefined();
    expect(state.graphRevision).toBe(0);
    expect(state.journalEventCount).toBe(0);
  });

  // RM-02: Disabled by default
  it("RM-02: disabled by default, state reflects it", () => {
    const tr = new TaskGoalRuntime(DEFAULT_TASKGOAL_CONFIG);
    expect(tr.config.enabled).toBe(false);
    expect(tr.config.mode).toBe("shadow");
  });

  // RM-03: Tick does not wait for LLM
  it("RM-03: onTick appends journal event synchronously", () => {
    const tr = new TaskGoalRuntime({ enabled: true, mode: "shadow" });
    tr.onTick(1);

    const events = tr.journal.events();
    const tickEvents = events.filter((e) => e.type === "world.tick.synced");
    expect(tickEvents.length).toBe(1);
    if (tickEvents[0].type === "world.tick.synced") {
      expect(tickEvents[0].tickId).toBe(1);
    }
  });

  // RM-04: Catalog refresh writes journal
  it("RM-04: catalog refresh from registry updates version", () => {
    const tr = new TaskGoalRuntime({ enabled: true, mode: "shadow" });
    const registry = new FastExecutorRegistry();
    registry.register({
      executorId: "test-exec",
      handlesGoalTypes: ["test"],
      execute: () => ({ proposals: [], reviewDecision: { tickId: 0, approvedActions: [], approvedCommands: [], rejectedActions: [], notes: [] } }),
    });

    tr.catalog.refreshFromFastExecutorRegistry(registry, "sig-001", 5);
    const v1 = tr.catalog.version();
    expect(v1).toBeDefined();
    expect(v1.length).toBeGreaterThan(0);
    expect(tr.catalog.get("test-exec")).toBeDefined();
  });

  it("does not refresh executor catalog on every tick when registry contract is unchanged", () => {
    const tr = new TaskGoalRuntime({ enabled: true, mode: "shadow" });
    const registry = new FastExecutorRegistry();
    registry.register({
      executorId: "test-exec",
      handlesGoalTypes: ["test"],
      execute: () => ({ proposals: [], reviewDecision: { tickId: 0, approvedActions: [], approvedCommands: [], rejectedActions: [], notes: [] } }),
    });

    tr.onTick({
      recordSig: "sig-001",
      tickId: 1,
      worldSnapshotHash: "snap-001",
      executorRegistry: registry,
    });
    const firstVersion = tr.catalog.version();
    tr.onTick({
      recordSig: "sig-001",
      tickId: 2,
      worldSnapshotHash: "snap-002",
      executorRegistry: registry,
    });

    const refreshEvents = tr.journal.events()
      .filter((event) => event.type === "executor.catalog.refreshed");
    expect(refreshEvents).toHaveLength(1);
    expect(tr.catalog.version()).toBe(firstVersion);
  });

  // RM-05: Shadow mode does not dispatch (state API observable)
  it("RM-05: state API exposes contract count, catalog version, graph revision", () => {
    const tr = new TaskGoalRuntime({ enabled: true, mode: "shadow" });
    tr.setContracts([
      createAgentContract({ agentId: "agent-1" }),
      createAgentContract({ agentId: "agent-2", authorityLevel: "coordinator" }),
    ]);

    const state = tr.state();
    expect(state.contractCount).toBe(2);
    expect(state.maxDeterministicReplans).toBe(2);
  });

  // RM-06: Orchestrator initialization
  it("RM-06: can initialize orchestrator with all dependencies", () => {
    const tr = new TaskGoalRuntime({ enabled: true, mode: "shadow" });
    tr.setContracts([
      createAgentContract({ agentId: "agent-1" }),
    ]);

    const approvalClient = new InMemoryApprovalTaskClient();
    const llm = new FakeAgentLoopLlmProvider();
    const loopRunner = new AgentLoopRunner(llm);

    tr.initializeOrchestrator(approvalClient, loopRunner);

    expect(tr.orchestrator).toBeDefined();
    expect(tr.orchestrator!.config.mode).toBe("shadow");
  });

  // Tick with disabled config doesn't write journal
  it("onTick with disabled config does nothing", () => {
    const tr = new TaskGoalRuntime({ enabled: false, mode: "shadow" });
    tr.onTick(1);
    expect(tr.journal.events().length).toBe(0);
  });

  // Journal events count correctly
  it("journal event count increments correctly", () => {
    const tr = new TaskGoalRuntime({ enabled: true, mode: "shadow" });
    expect(tr.state().journalEventCount).toBe(0);

    tr.onTick(1);
    expect(tr.state().journalEventCount).toBe(1);

    tr.onTick(2);
    expect(tr.state().journalEventCount).toBe(2);
  });

  it("initializes a main GlobalGoal from workspace plan metadata", () => {
    const tr = new TaskGoalRuntime({ enabled: true, mode: "shadow" });
    const scenario = {
      recordSig: "sig-001",
      workspacePath: "/tmp/workspace",
      runtime: {},
      rules: {},
      agents: [],
      workflows: [],
      plans: [
        {
          name: "plan-001",
          sourcePath: "/tmp/workspace/plans/main.md",
          body: "# Main plan",
          data: {
            planId: "global-main",
            objective: {
              type: "forest_fire_suppression",
              successSignal: "fire_source_extinguished",
            },
          },
        },
      ],
    } as unknown as LoadedScenario;

    const goals = tr.initializeGlobalGoalsFromScenario(scenario, 0);

    expect(goals).toHaveLength(1);
    expect(goals[0].globalGoalId).toBe("global-main");
    expect(goals[0].objective).toContain("forest_fire_suppression");
    expect(tr.state().globalGoalCount).toBe(1);
  });

  it("syncs TaskGoal to Todo and reflects completed Todo back to GlobalGoal", () => {
    const tr = new TaskGoalRuntime({
      enabled: true,
      mode: "shadow",
      decisionIntervalTicks: 5,
    });
    tr.ensureGlobalGoal({
      globalGoalId: "global-001",
      objective: "Suppress forest fire",
      source: "manual",
      tickId: 0,
    });
    tr.catalog.loadFromResponse({
      catalogVersion: "test-v1",
      generatedAt: "2026-01-01T00:00:00Z",
      recordSig: "sig-001",
      executors: [createExecutorCatalogEntry({ executorId: "exec-001" })],
    }, 1);
    const created = tr.graph.applyPatch({
      patch: createTaskGoalPatch("create", {
        taskGoalId: "tg-001",
        parentGlobalGoalId: "global-001",
        executorId: "exec-001",
        objective: "Dispatch aircraft",
      }),
      tickId: 1,
    });
    expect(created.ok).toBe(true);

    tr.onTick({
      recordSig: "sig-001",
      tickId: 2,
      worldSnapshotHash: "snap-002",
    });

    const todos: TodoItem[] = [];
    tr.syncTaskGoalsToTodos({
      tickId: 2,
      todos,
      writeTodo: (todo) => todos.push(todo),
    });

    expect(todos).toHaveLength(1);
    expect(todos[0].goalId).toBe("tg-001");
    expect(tr.graph.get("tg-001")?.state).toBe("assigned");

    tr.syncTaskGoalsToTodos({
      tickId: 3,
      todos: [{ ...todos[0], state: "completed", completedAtTick: 3 }],
      writeTodo: (todo) => todos.push(todo),
    });

    expect(tr.graph.get("tg-001")?.state).toBe("succeeded");
    expect(tr.state().globalGoals[0].state).toBe("succeeded");
  });

  it("normalizes TaskGoal dependencies to derived TODO ids while preserving raw dependency metadata", () => {
    const tr = new TaskGoalRuntime({
      enabled: true,
      mode: "active",
      decisionIntervalTicks: 5,
    });
    tr.ensureGlobalGoal({
      globalGoalId: "global-001",
      objective: "Suppress forest fire",
      source: "manual",
      tickId: 0,
    });
    tr.graph.applyPatch({
      patch: createTaskGoalPatch("create", {
        taskGoalId: "position-aircraft-01-for-fire-source-001",
        parentGlobalGoalId: "global-001",
        executorId: "runtime-action:aircraft-01:setAircraftSpeedHeadingHeight",
        objective: "Position aircraft",
      }),
      tickId: 1,
    });
    tr.graph.applyPatch({
      patch: createTaskGoalPatch("create", {
        taskGoalId: "release-payload-01-for-fire-source-001",
        parentGlobalGoalId: "global-001",
        executorId: "runtime-action:bomb-01:releaseFireSuppressionBomb",
        objective: "Release payload",
        dependsOn: ["position-aircraft-01-for-fire-source-001"],
      }),
      tickId: 1,
    });

    const todos: TodoItem[] = [
      {
        todoId: "taskgoal_position-aircraft-01-for-fire-source-001",
        title: "Position aircraft",
        description: "Position aircraft",
        state: "completed",
        goalId: "position-aircraft-01-for-fire-source-001",
        executorId: "runtime-action:aircraft-01:setAircraftSpeedHeadingHeight",
        executorParams: {},
        priority: 50,
        dependsOn: [],
        trigger: { type: "immediate" },
        createdAtTick: 1,
        updatedAtTick: 2,
        completedAtTick: 2,
      },
    ];

    tr.syncTaskGoalsToTodos({
      tickId: 3,
      todos,
      writeTodo: (todo) => todos.push(todo),
    });

    const releaseTodo = todos.find((todo) => todo.goalId === "release-payload-01-for-fire-source-001");
    expect(releaseTodo).toMatchObject({
      todoId: "taskgoal_release-payload-01-for-fire-source-001",
      dependsOn: ["taskgoal_position-aircraft-01-for-fire-source-001"],
      metadata: {
        taskGoalDependsOn: ["position-aircraft-01-for-fire-source-001"],
        todoDependsOn: ["taskgoal_position-aircraft-01-for-fire-source-001"],
      },
    });
  });

  it("starts planning runs on the configured decision interval", () => {
    const tr = new TaskGoalRuntime({
      enabled: true,
      mode: "shadow",
      decisionIntervalTicks: 5,
    });
    tr.setContracts([
      createAgentContract({
        agentId: "supervisor-001",
        authorityLevel: "supervisor",
        inputPolicy: {
          worldState: [],
          events: [],
          taskGoals: "all",
          executorCatalog: ["*"],
          memory: "session",
        },
      }),
    ]);
    tr.ensureGlobalGoal({
      globalGoalId: "global-001",
      objective: "Main mission",
      source: "manual",
      tickId: 0,
    });
    tr.catalog.loadFromResponse({
      catalogVersion: "test-v1",
      generatedAt: "2026-01-01T00:00:00Z",
      recordSig: "sig-001",
      executors: [createExecutorCatalogEntry({ executorId: "exec-001" })],
    }, 1);
    const llm = new FakeAgentLoopLlmProvider();
    llm.setResponse(FakeAgentLoopLlmProvider.emptyPatchesResponse);
    tr.initializeOrchestrator(new InMemoryApprovalTaskClient(), new AgentLoopRunner(llm));

    tr.onTick({
      recordSig: "sig-001",
      tickId: 1,
      worldSnapshotHash: "snap-001",
    });

    const startedEvents = tr.journal.events()
      .filter((event) => event.type === "agent.run.started");
    expect(startedEvents).toHaveLength(1);
  });

  it("retries a failed task-goal replan run on the next runtime tick", async () => {
    const tr = new TaskGoalRuntime({
      enabled: true,
      mode: "active",
      decisionIntervalTicks: 100,
      eventDriven: { enabled: true },
    });
    tr.setContracts([createAgentContract({
      agentId: "operator",
      authorityLevel: "frontline",
    })]);
    tr.ensureGlobalGoal({
      globalGoalId: "global-001",
      objective: "Clear remaining targets",
      source: "manual",
      tickId: 0,
    });
    tr.graph.applyPatch({
      tickId: 1,
      patch: createTaskGoalPatch("create", {
        taskGoalId: "tg-replan",
        parentGlobalGoalId: "global-001",
        ownerAgentId: "operator",
      }),
    });
    tr.transitionTaskGoal({
      taskGoalId: "tg-replan",
      target: "validating",
      tickId: 2,
      reason: "prepare failed action",
    });
    tr.transitionTaskGoal({
      taskGoalId: "tg-replan",
      target: "replan_required",
      tickId: 3,
      reason: "physical attempt failed",
    });

    let calls = 0;
    tr.initializeOrchestrator(new InMemoryApprovalTaskClient(), new AgentLoopRunner({
      async generate() {
        calls += 1;
        if (calls === 1) throw new Error("simulated model timeout");
        return { raw: FakeAgentLoopLlmProvider.emptyPatchesResponse };
      },
    }));

    tr.onTick({
      recordSig: "sig-001",
      tickId: 4,
      worldSnapshotHash: "snap-004",
    });
    await tr.orchestrator?.waitForIdle();
    expect(calls).toBe(1);

    tr.onTick({
      recordSig: "sig-001",
      tickId: 5,
      worldSnapshotHash: "snap-005",
    });
    await tr.orchestrator?.waitForIdle();

    expect(calls).toBe(2);
    expect(tr.journal.events().flatMap((event) =>
      event.type === "agent.run.completed" && event.record.trigger.type === "task_goal_failed"
        ? [event.record.status]
        : []
    )).toEqual([
      "failed",
      "completed",
    ]);
  });

  it("backs off idle global planning and wakes immediately for one new material event", async () => {
    const tr = new TaskGoalRuntime({
      enabled: true,
      mode: "active",
      decisionIntervalTicks: 2,
      maxDecisionIntervalTicks: 8,
      decisionBackoffMultiplier: 2,
      eventDriven: { enabled: false },
    });
    tr.setContracts([createAgentContract({ agentId: "commander", authorityLevel: "supervisor" })]);
    tr.ensureGlobalGoal({
      globalGoalId: "global-001",
      objective: "Main mission",
      source: "manual",
      tickId: 0,
    });
    const llm = new FakeAgentLoopLlmProvider();
    llm.setResponses(Array.from({ length: 3 }, () => ({
      raw: FakeAgentLoopLlmProvider.emptyPatchesResponse,
    })));
    tr.initializeOrchestrator(new InMemoryApprovalTaskClient(), new AgentLoopRunner(llm));

    tr.onTick({ recordSig: "sig-001", tickId: 1, worldSnapshotHash: "snap-001" });
    await tr.orchestrator?.waitForIdle();
    expect(llm.prompts).toHaveLength(1);
    expect(tr.state().currentDecisionIntervalTicks).toBe(4);

    tr.onTick({ recordSig: "sig-001", tickId: 4, worldSnapshotHash: "snap-004" });
    await tr.orchestrator?.waitForIdle();
    expect(llm.prompts).toHaveLength(1);

    tr.onTick({ recordSig: "sig-001", tickId: 5, worldSnapshotHash: "snap-005" });
    await tr.orchestrator?.waitForIdle();
    expect(llm.prompts).toHaveLength(2);
    expect(tr.state().currentDecisionIntervalTicks).toBe(8);

    const event = { eventId: "target-destroyed-001", type: "target_destroyed", targetId: "radar-001" };
    tr.onTick({
      recordSig: "sig-001",
      tickId: 6,
      worldSnapshotHash: "snap-006",
      recentEvents: [event],
    });
    await tr.orchestrator?.waitForIdle();
    expect(llm.prompts).toHaveLength(3);

    tr.onTick({
      recordSig: "sig-001",
      tickId: 7,
      worldSnapshotHash: "snap-007",
      recentEvents: [event],
    });
    await tr.orchestrator?.waitForIdle();
    expect(llm.prompts).toHaveLength(3);
  });

  it("wakes event-driven planning when the actionable candidate fingerprint changes", async () => {
    const tr = new TaskGoalRuntime({
      enabled: true,
      mode: "active",
      decisionIntervalTicks: 20,
      eventDriven: { enabled: true },
    });
    tr.setContracts([createAgentContract({
      agentId: "planner",
      authorityLevel: "frontline",
      inputPolicy: {
        worldState: ["currentTargets"],
        events: ["target_updated"],
        taskGoals: "all",
        executorCatalog: ["*"],
        memory: "session",
      },
    })]);
    tr.ensureGlobalGoal({
      globalGoalId: "global-candidate-wake",
      objective: "clear current opposing targets",
      source: "manual",
      tickId: 0,
    });
    tr.catalog.loadFromResponse({
      catalogVersion: "catalog-candidate-wake",
      generatedAt: new Date(0).toISOString(),
      recordSig: "record",
      executors: [createExecutorCatalogEntry({
        executorId: "exec.agent.weapon-ready.wTWpSCUl",
        engineAction: "wTWpSCUl",
        agentInstanceId: "weapon-ready",
        instanceSelector: { instanceId: "weapon-ready" },
        resourceBindingPolicy: "executor_instance",
        paramSchema: {
          type: "object",
          required: ["targetId"],
          properties: { targetId: { type: "string" } },
        },
      })],
    }, 0);
    const llm = new FakeAgentLoopLlmProvider();
    llm.setResponses([{
      raw: JSON.stringify({
        patches: [], notes: ["no target"],
        plan: {
          decision: "wait_for_event", executionMode: "parallel", maxConcurrency: 1,
          completionPolicy: "all", assignments: [], deferredTargets: [],
          waitFor: "target_discovery", reason: "no current target",
        },
      }),
    }, {
      raw: JSON.stringify({
        patches: [], notes: ["target ready"],
        plan: {
          decision: "create_batch", objective: "strike target-ready",
          executionMode: "parallel", maxConcurrency: 1, completionPolicy: "all",
          assignments: [{
            targetCandidateId: "target:target-ready",
            executorCandidateId: "option:target-ready:weapon-ready:wTWpSCUl",
            priority: 80,
            reason: "current target and physical executor are ready",
          }],
          deferredTargets: [],
        },
      }),
    }]);
    tr.initializeOrchestrator(new InMemoryApprovalTaskClient(), new AgentLoopRunner(llm));

    tr.onTick({
      recordSig: "record",
      tickId: 1,
      worldSnapshotHash: "snapshot-empty",
      worldStateSummary: { currentTargets: [] },
    });
    await tr.orchestrator?.waitForIdle();
    expect(llm.prompts).toHaveLength(1);

    const worldStateSummary = { currentTargets: [{
      targetId: "target-ready",
      targetRole: "short_range_air_defense",
      identityStatus: "resolved",
      affiliation: "opposing",
      discoveryStatus: "stable",
      confirmed: true,
    }] };
    tr.onTick({
      recordSig: "record",
      tickId: 2,
      worldSnapshotHash: "snapshot-ready",
      worldStateSummary,
      stageGateEvidenceState: worldStateSummary,
      recentEvents: [{ eventId: "update-ready", type: "target_updated", targetId: "target-ready" }],
    });
    await tr.orchestrator?.waitForIdle();

    expect(llm.prompts).toHaveLength(2);
    expect(tr.state().planningOpportunities).toContainEqual(expect.objectContaining({
      globalGoalId: "global-candidate-wake",
      targetCandidateCount: 1,
      uniqueExecutorResourceCount: 1,
      actionable: true,
    }));
    expect(tr.journal.events()).toContainEqual(expect.objectContaining({
      type: "global_goal.planning_opportunity.changed",
      globalGoalId: "global-candidate-wake",
    }));
  });

  it("sleeps global planners while an action is unresolved and wakes after action success", async () => {
    const tr = new TaskGoalRuntime({
      enabled: true,
      mode: "active",
      decisionIntervalTicks: 100,
      maxDecisionIntervalTicks: 200,
      autoCompleteGlobalGoalOnChildSuccess: false,
      eventDriven: { enabled: false },
    });
    tr.setContracts([createAgentContract({ agentId: "commander", authorityLevel: "supervisor" })]);
    tr.ensureGlobalGoal({
      globalGoalId: "global-001",
      objective: "Main mission",
      source: "manual",
      tickId: 0,
    });
    tr.catalog.loadFromResponse({
      catalogVersion: "test-v1",
      generatedAt: "2026-01-01T00:00:00Z",
      recordSig: "sig-001",
      executors: [createExecutorCatalogEntry({ executorId: "exec-001" })],
    }, 1);
    tr.graph.applyPatch({
      tickId: 1,
      patch: createTaskGoalPatch("create", {
        taskGoalId: "strike-001",
        parentGlobalGoalId: "global-001",
        kind: "action",
        executorId: "exec-001",
      }),
    });
    const llm = new FakeAgentLoopLlmProvider();
    llm.setResponse(FakeAgentLoopLlmProvider.emptyPatchesResponse);
    tr.initializeOrchestrator(new InMemoryApprovalTaskClient(), new AgentLoopRunner(llm));

    tr.onTick({
      recordSig: "sig-001",
      tickId: 2,
      worldSnapshotHash: "action-in-flight",
      recentEvents: [{ eventId: "new-target", type: "target_detected", targetId: "target-002" }],
    });
    await tr.orchestrator?.waitForIdle();
    expect(llm.prompts).toHaveLength(0);

    tr.transitionTaskGoal({
      taskGoalId: "strike-001",
      target: "succeeded",
      tickId: 3,
      reason: "engine-confirmed target effect",
    });
    tr.onTick({ recordSig: "sig-001", tickId: 3, worldSnapshotHash: "action-succeeded" });
    await tr.orchestrator?.waitForIdle();

    expect(tr.graph.get("strike-001")?.state).toBe("succeeded");
    expect(llm.prompts).toHaveLength(1);
  });

  it("recovers a failed leaf whose state-change wake event was not delivered", async () => {
    const tr = new TaskGoalRuntime({
      enabled: true,
      mode: "active",
      globalPlanningEnabled: false,
      eventDriven: { enabled: true },
    });
    const operator = createAgentContract({ agentId: "red-execution-operator", authorityLevel: "frontline" });
    tr.setContracts([operator]);
    tr.ensureGlobalGoal({
      globalGoalId: "global-001",
      objective: "Clear remaining targets",
      source: "manual",
      tickId: 0,
    });
    tr.graph.restore({ revision: 1, goals: [createTaskGoal({
      taskGoalId: "strike-target-778-a1",
      parentGlobalGoalId: "global-001",
      ownerAgentId: operator.agentId,
      kind: "action",
      state: "replan_required",
      revision: 4,
    })] });
    const llm = new FakeAgentLoopLlmProvider();
    llm.setResponse(FakeAgentLoopLlmProvider.emptyPatchesResponse);
    tr.initializeOrchestrator(new InMemoryApprovalTaskClient(), new AgentLoopRunner(llm));

    tr.onTick({
      recordSig: "sig-001",
      tickId: 807,
      worldSnapshotHash: "failure-event-missing",
      planningEnabled: true,
    });
    await tr.orchestrator?.waitForIdle();

    expect(llm.prompts).toHaveLength(1);
    expect(llm.prompts[0]).toContain("strike-target-778-a1");
    expect(tr.journal.events()).toContainEqual(expect.objectContaining({
      type: "agent.run.started",
      record: expect.objectContaining({
        trigger: { type: "task_goal_failed", id: "strike-target-778-a1" },
      }),
    }));
  });

  it("escalates a latest failed action when no deterministic executor binding exists", async () => {
    const tr = new TaskGoalRuntime({
      enabled: true,
      mode: "active",
      globalPlanningEnabled: true,
      decisionIntervalTicks: 1,
      eventDriven: { enabled: false },
    });
    tr.setContracts([createAgentContract({ agentId: "commander", authorityLevel: "supervisor" })]);
    tr.ensureGlobalGoal({
      globalGoalId: "global-001",
      objective: "Clear remaining targets",
      source: "manual",
      tickId: 0,
    });
    tr.graph.restore({ revision: 1, goals: [createTaskGoal({
      taskGoalId: "strike-target-778-a1",
      parentGlobalGoalId: "global-001",
      ownerAgentId: "commander",
      kind: "action",
      state: "replan_required",
    })] });
    const llm = new FakeAgentLoopLlmProvider();
    llm.setResponse(FakeAgentLoopLlmProvider.emptyPatchesResponse);
    tr.initializeOrchestrator(new InMemoryApprovalTaskClient(), new AgentLoopRunner(llm));

    tr.onTick({
      recordSig: "sig-001",
      tickId: 808,
      worldSnapshotHash: "failed-leaf-does-not-block-global-planning",
      planningEnabled: true,
    });
    await tr.orchestrator?.waitForIdle();

    expect(llm.prompts).toHaveLength(1);
    expect(tr.journal.events()).toContainEqual(expect.objectContaining({
      type: "agent.run.started",
      record: expect.objectContaining({
        trigger: { type: "task_goal_failed", id: "strike-target-778-a1" },
      }),
    }));
  });

  it("does not start planning runs when planning is disabled for the tick", () => {
    const tr = new TaskGoalRuntime({
      enabled: true,
      mode: "shadow",
      decisionIntervalTicks: 5,
    });
    tr.setContracts([
      createAgentContract({
        agentId: "supervisor-001",
        authorityLevel: "supervisor",
        inputPolicy: {
          worldState: [],
          events: [],
          taskGoals: "all",
          executorCatalog: ["*"],
          memory: "session",
        },
      }),
    ]);
    tr.ensureGlobalGoal({
      globalGoalId: "global-001",
      objective: "Main mission",
      source: "manual",
      tickId: 0,
    });
    tr.catalog.loadFromResponse({
      catalogVersion: "test-v1",
      generatedAt: "2026-01-01T00:00:00Z",
      recordSig: "sig-001",
      executors: [createExecutorCatalogEntry({ executorId: "exec-001" })],
    }, 1);
    const llm = new FakeAgentLoopLlmProvider();
    llm.setResponse(FakeAgentLoopLlmProvider.emptyPatchesResponse);
    tr.initializeOrchestrator(new InMemoryApprovalTaskClient(), new AgentLoopRunner(llm));

    tr.onTick({
      recordSig: "sig-001",
      tickId: 1,
      worldSnapshotHash: "snap-001",
      planningEnabled: false,
    });

    expect(tr.journal.events()
      .filter((event) => event.type === "agent.run.started")).toHaveLength(0);

    tr.onTick({
      recordSig: "sig-001",
      tickId: 2,
      worldSnapshotHash: "snap-002",
      planningEnabled: true,
    });

    expect(tr.journal.events()
      .filter((event) => event.type === "agent.run.started")).toHaveLength(1);
  });

  it("forces one manual planning run when periodic global planning is disabled", () => {
    const tr = new TaskGoalRuntime({
      enabled: true,
      mode: "active",
      globalPlanningEnabled: false,
      eventDriven: { enabled: true },
    });
    tr.setContracts([
      createAgentContract({
        agentId: "supervisor-001",
        authorityLevel: "supervisor",
        inputPolicy: {
          worldState: [],
          events: [],
          taskGoals: "all",
          executorCatalog: ["*"],
          memory: "session",
        },
      }),
    ]);
    tr.ensureGlobalGoal({
      globalGoalId: "global-001",
      objective: "Main mission",
      source: "manual",
      tickId: 0,
    });
    tr.catalog.loadFromResponse({
      catalogVersion: "test-v1",
      generatedAt: "2026-01-01T00:00:00Z",
      recordSig: "sig-001",
      executors: [createExecutorCatalogEntry({ executorId: "exec-001" })],
    }, 1);
    const llm = new FakeAgentLoopLlmProvider();
    llm.setResponse(FakeAgentLoopLlmProvider.emptyPatchesResponse);
    tr.initializeOrchestrator(new InMemoryApprovalTaskClient(), new AgentLoopRunner(llm));

    tr.onTick({
      recordSig: "sig-001",
      tickId: 1,
      worldSnapshotHash: "snap-001",
      planningEnabled: true,
    });
    expect(tr.journal.events()
      .filter((event) => event.type === "agent.run.started")).toHaveLength(0);

    tr.onTick({
      recordSig: "sig-001",
      tickId: 2,
      worldSnapshotHash: "snap-002",
      planningEnabled: true,
      forceGlobalPlanning: true,
    });
    expect(tr.journal.events()
      .filter((event) => event.type === "agent.run.started")).toHaveLength(1);
  });

  it("starts subscribed agent runs from world events when event-driven planning is enabled", () => {
    const tr = new TaskGoalRuntime({
      enabled: true,
      mode: "shadow",
      globalPlanningEnabled: false,
      eventDriven: {
        enabled: true,
        defaultDebounceTicks: 1,
      },
    });
    tr.setContracts([
      createAgentContract({
        agentId: "observer-001",
        authorityLevel: "frontline",
        inputPolicy: {
          worldState: ["targets", "platforms"],
          events: ["target_detected"],
          eventSubscriptions: [
            {
              id: "fire-detection",
              eventTypes: ["target_detected"],
              entityTypes: [],
              sourceEntityTypes: ["uav"],
              targetEntityTypes: ["fire_source"],
              phases: [],
              priority: 80,
              debounceTicks: 1,
              dedupeKey: "targetId+sourceAgentId",
              maxBatchSize: 8,
            },
          ],
          taskGoals: "all",
          executorCatalog: ["*"],
          memory: "session",
        },
      }),
    ]);
    tr.ensureGlobalGoal({
      globalGoalId: "global-001",
      objective: "Main mission",
      source: "manual",
      tickId: 0,
    });
    tr.catalog.loadFromResponse({
      catalogVersion: "test-v1",
      generatedAt: "2026-01-01T00:00:00Z",
      recordSig: "sig-001",
      executors: [createExecutorCatalogEntry({ executorId: "exec-001" })],
    }, 1);
    const llm = new FakeAgentLoopLlmProvider();
    llm.setResponse(FakeAgentLoopLlmProvider.emptyPatchesResponse);
    tr.initializeOrchestrator(new InMemoryApprovalTaskClient(), new AgentLoopRunner(llm));

    tr.onTick({
      recordSig: "sig-001",
      tickId: 1,
      worldSnapshotHash: "snap-001",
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

    const startedEvents = tr.journal.events()
      .filter((event) => event.type === "agent.run.started");
    expect(startedEvents).toHaveLength(1);
    if (startedEvents[0].type === "agent.run.started") {
      expect(startedEvents[0].record.trigger).toMatchObject({
        type: "world_event",
        globalGoalId: "global-001",
        eventIds: ["evt-001"],
        entityIds: ["fire-001"],
      });
    }
  });
});
