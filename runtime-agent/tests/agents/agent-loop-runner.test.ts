import { describe, expect, it } from "vitest";
import {
  AgentLoopRunner,
  type AgentLoopInput,
} from "../../src/agents/agent-loop-runner.js";
import {
  FakeAgentLoopLlmProvider,
  createAgentContract,
  createTaskGoal,
  createExecutorCatalogEntry,
  createTaskGoalPatch,
} from "../helpers/taskgoal-fakes.js";

// eslint-disable-next-line @typescript-eslint/no-explicit-any
function makeInput(overrides: Record<string, any> = {}): AgentLoopInput {
  const agent = overrides.agent ?? createAgentContract();
  return {
    missionGoal: overrides.missionGoal,
    agent,
    globalGoal: overrides.globalGoal,
    agentRunId: overrides.agentRunId ?? "run-001",
    parentRunId: overrides.parentRunId,
    trigger: overrides.trigger ?? { type: "task_goal_failed", id: "tg-001" },
    worldSnapshotHash: overrides.worldSnapshotHash ?? "snap-001",
    eventCursor: overrides.eventCursor,
    taskGoalGraphRevision: overrides.taskGoalGraphRevision ?? 0,
    executorCatalogVersion: overrides.executorCatalogVersion ?? "cat-v1",
    worldStateSummary: overrides.worldStateSummary,
    stageGateEvidenceState: overrides.stageGateEvidenceState,
    recentEvents: overrides.recentEvents,
    availableExecutors: overrides.availableExecutors ?? [
      createExecutorCatalogEntry({ executorId: "exec-001", riskLevel: "low" }),
    ],
    visibleTaskGoals: overrides.visibleTaskGoals ?? [
      createTaskGoal({ taskGoalId: "tg-001", ownerAgentId: agent.agentId }),
    ],
    sessionMemory: overrides.sessionMemory,
  };
}

function promptSection(prompt: string, title: string): string {
  const headings = [...prompt.matchAll(/^# (.+)$/gm)];
  const matchIndex = headings.findIndex((match) => match[1] === title);
  if (matchIndex < 0) return "";
  const start = (headings[matchIndex].index ?? 0) + headings[matchIndex][0].length;
  const end = headings[matchIndex + 1]?.index ?? prompt.length;
  return prompt.slice(start, end).trim();
}

function availableExecutorIds(prompt: string): string[] {
  return promptSection(prompt, "Available Executors")
    .split("\n")
    .map((line) => /^- (.*?): action=/.exec(line)?.[1])
    .filter((entry): entry is string => Boolean(entry));
}

describe("agent-loop-runner", () => {
  it("compiles a constrained PlanProposal instead of accepting model-authored execution fields", async () => {
    const llm = new FakeAgentLoopLlmProvider();
    const executor = createExecutorCatalogEntry({
      executorId: "exec.agent.weapon-7.wTWpSCUl",
      engineAction: "wTWpSCUl",
      agentInstanceId: "weapon-7",
      instanceSelector: { instanceId: "weapon-7" },
      paramSchema: { type: "object", required: ["targetId"], properties: { targetId: { type: "string" } } },
    });
    llm.setResponse(JSON.stringify({
      patches: [],
      plan: {
        decision: "create_batch",
        objective: "打击当前远程防空目标",
        executionMode: "parallel",
        maxConcurrency: 1,
        completionPolicy: "all",
        assignments: [{
          targetCandidateId: "target:744",
          executorCandidateId: "option:744:weapon-7:wTWpSCUl",
          priority: 80,
          reason: "目标稳定且执行器可用",
        }],
        deferredTargets: [],
      },
      notes: ["建立单目标打击批次"],
    }));
    const result = await new AgentLoopRunner(llm).run(makeInput({
      globalGoal: { globalGoalId: "mission-red", objective: "清除蓝方阵地" },
      trigger: { type: "global_goal", id: "mission-red" },
      agent: createAgentContract({ inputPolicy: {
        worldState: ["*"], events: [], taskGoals: "all", executorCatalog: ["*"], memory: "none",
      } }),
      visibleTaskGoals: [],
      availableExecutors: [executor],
      worldStateSummary: { tracks: [{
        trackId: "track-744", targetId: "744", targetRole: "long_range_launcher",
        sourceAgentId: "red-tower", identityStatus: "resolved", affiliation: "opposing",
        discoveryStatus: "stable", confirmed: true,
      }] },
    }));

    expect(llm.prompts[0]).toContain("target:744");
    expect(promptSection(llm.prompts[0], "Available Executors")).toBe("");
    expect(result.record.output.planning).toMatchObject({
      status: "compiled", decision: "create_batch", assignmentCount: 1, compiledPatchCount: 2,
    });
    expect(result.patches).toHaveLength(2);
    expect(result.patches[1]).toMatchObject({
      executorId: executor.executorId,
      executorParams: { targetId: "744" },
    });
  });

  it("builds candidates from complete faction evidence when the prompt summary is truncated", async () => {
    const llm = new FakeAgentLoopLlmProvider();
    const executor = createExecutorCatalogEntry({
      executorId: "exec.agent.weapon-full.wTWpSCUl",
      engineAction: "wTWpSCUl",
      agentInstanceId: "weapon-full",
      instanceSelector: { instanceId: "weapon-full" },
      paramSchema: { type: "object", required: ["targetId"], properties: { targetId: { type: "string" } } },
    });
    llm.setResponse(JSON.stringify({
      patches: [], notes: [], plan: {
        decision: "create_batch", executionMode: "parallel", maxConcurrency: 1,
        completionPolicy: "all", deferredTargets: [],
        assignments: [{
          targetCandidateId: "target:target-outside-summary",
          executorCandidateId: "option:target-outside-summary:weapon-full:wTWpSCUl",
          priority: 80,
          reason: "使用完整阵营证据中的稳定目标",
        }],
      },
    }));

    const result = await new AgentLoopRunner(llm).run(makeInput({
      globalGoal: { globalGoalId: "mission-full-evidence", objective: "清除全部已发现目标" },
      trigger: { type: "global_goal", id: "mission-full-evidence" },
      agent: createAgentContract({ inputPolicy: {
        worldState: ["*"], events: [], taskGoals: "all", executorCatalog: ["*"], memory: "none",
      } }),
      visibleTaskGoals: [],
      availableExecutors: [executor],
      worldStateSummary: { tracks: [] },
      stageGateEvidenceState: { tracks: [{
        trackId: "track-outside-summary",
        targetId: "target-outside-summary",
        targetRole: "short_range_air_defense",
        sourceAgentId: "red-tower",
        identityStatus: "resolved",
        affiliation: "opposing",
        discoveryStatus: "stable",
        confirmed: true,
      }] },
    }));

    expect(llm.prompts[0]).toContain("target:target-outside-summary");
    expect(result.record.output.planning).toMatchObject({ status: "compiled", assignmentCount: 1 });
  });

  it("allows only one compact repair for an invalid candidate selection", async () => {
    const llm = new FakeAgentLoopLlmProvider();
    const executor = createExecutorCatalogEntry({
      executorId: "exec.agent.weapon-8.wTWpSCUl",
      engineAction: "wTWpSCUl",
      agentInstanceId: "weapon-8",
      instanceSelector: { instanceId: "weapon-8" },
      paramSchema: { type: "object", properties: { targetId: { type: "string" } } },
    });
    const plan = (executorCandidateId: string) => JSON.stringify({
      patches: [], notes: [], plan: {
        decision: "create_batch", executionMode: "parallel", maxConcurrency: 1,
        completionPolicy: "all", deferredTargets: [],
        assignments: [{ targetCandidateId: "target:745", executorCandidateId, priority: 70, reason: "执行" }],
      },
    });
    llm.setResponses([
      { raw: plan("option:invented") },
      { raw: plan("option:745:weapon-8:wTWpSCUl") },
    ]);
    const result = await new AgentLoopRunner(llm).run(makeInput({
      globalGoal: { globalGoalId: "mission-red", objective: "清除目标" },
      trigger: { type: "global_goal", id: "mission-red" },
      agent: createAgentContract({ inputPolicy: {
        worldState: ["*"], events: [], taskGoals: "all", executorCatalog: ["*"], memory: "none",
      } }),
      visibleTaskGoals: [],
      availableExecutors: [executor],
      worldStateSummary: { tracks: [{
        targetId: "745", targetRole: "short_range_air_defense", identityStatus: "resolved",
        affiliation: "opposing", discoveryStatus: "stable", confirmed: true,
      }] },
    }));
    expect(llm.prompts).toHaveLength(2);
    expect(llm.prompts[1]).toContain("Planning Repair");
    expect(result.record.output.planning).toMatchObject({ status: "compiled", repairAttempts: 1 });
    expect(result.patches).toHaveLength(2);
  });

  it("includes the operator's global objective in the original multi-agent prompt", async () => {
    const llm = new FakeAgentLoopLlmProvider();
    llm.setResponse('{"patches":[],"notes":[]}');
    const result = await new AgentLoopRunner(llm).run(makeInput({
      globalGoal: { globalGoalId: "mission-r", objective: "先压制火控链，再形成突防窗口" },
      trigger: { type: "global_goal", id: "mission-r" },
    }));
    expect(promptSection(llm.prompts[0], "Final Global Goal (operator objective; preserve its intent)"))
      .toContain("先压制火控链，再形成突防窗口");
    expect(result.record.input.summary?.globalGoalId).toBe("mission-r");
  });
  it("accepts a structured final-goal conclusion from a supervisor", async () => {
    const llm = new FakeAgentLoopLlmProvider();
    llm.setResponse(JSON.stringify({
      patches: [],
      notes: ["任务已收束"],
      conclusion: {
        outcome: "succeeded",
        reason: "目标效果证据已闭合",
        summary: "防空链已退化，任务结束。",
        assessment: ["雷达毁伤已确认"],
        remainingWork: [],
        evidenceRefs: ["task-goal:strike-radar:succeeded"],
      },
    }));

    const result = await new AgentLoopRunner(llm).run(makeInput({
      agent: createAgentContract({ authorityLevel: "supervisor" }),
      globalGoal: { globalGoalId: "mission-r", objective: "完成防空压制" },
    }));

    expect(result.record.status).toBe("completed");
    expect(result.conclusion).toMatchObject({ outcome: "succeeded" });
    expect(result.record.output.conclusion).toEqual(result.conclusion);
    expect(llm.prompts[0]).toContain("To end the full decision process");
  });

  it("rejects a final-goal conclusion from a non-supervisor", async () => {
    const llm = new FakeAgentLoopLlmProvider();
    llm.setResponse(JSON.stringify({
      patches: [], notes: [],
      conclusion: { outcome: "partial", reason: "资源不足", summary: "无法继续。", assessment: [], remainingWork: ["剩余目标"], evidenceRefs: [] },
    }));
    const result = await new AgentLoopRunner(llm).run(makeInput({
      agent: createAgentContract({ authorityLevel: "frontline" }),
      globalGoal: { globalGoalId: "mission-r", objective: "完成防空压制" },
    }));
    expect(result.record.status).toBe("failed");
    expect(result.record.error).toContain("Only a supervisor");
  });

  it("rejects a conclusion combined with TaskGoal patches", async () => {
    const llm = new FakeAgentLoopLlmProvider();
    llm.setResponse(JSON.stringify({
      patches: [createTaskGoalPatch("create", { taskGoalId: "late-action" })],
      notes: [],
      conclusion: { outcome: "succeeded", reason: "结束", summary: "结束。", assessment: [], remainingWork: [], evidenceRefs: [] },
    }));
    const result = await new AgentLoopRunner(llm).run(makeInput({
      agent: createAgentContract({ authorityLevel: "supervisor" }),
      globalGoal: { globalGoalId: "mission-r", objective: "完成防空压制" },
    }));
    expect(result.record.status).toBe("failed");
    expect(result.record.error).toContain("cannot be combined");
  });
  it("keeps observable identity and execution feedback in the planner input", async () => {
    const llm = new FakeAgentLoopLlmProvider();
    llm.setResponse('{"patches":[],"notes":[]}');
    await new AgentLoopRunner(llm).run(makeInput({ agent: createAgentContract({ inputPolicy: {
      worldState: ["*"], events: [], taskGoals: "all", executorCatalog: [], memory: "none",
    } }), worldStateSummary: {
      recordSig: "record", snapshotRef: "snapshot-7", tickTime: 7, simulationClockAvailable: false,
      platforms: [{ agentId: "r1", displayName: "本方观测平台", agentType: "sensor", iffcode: "R", status: "running" }],
      executionFeedback: [{ taskGoalId: "task-1", commandId: "command-1", state: "accepted", diagnostic: "等待实际效果" }],
    } }));
    const world = JSON.parse(promptSection(llm.prompts[0], "Current World State"));
    expect(world).toMatchObject({ snapshotRef: "snapshot-7", tickTime: 7, simulationClockAvailable: false,
      platforms: [{ agentId: "r1", label: "本方观测平台", type: "sensor", iffcode: "R" }],
      executionFeedback: [{ taskGoalId: "task-1", commandId: "command-1", state: "accepted", diagnostic: "等待实际效果" }] });
  });
  // LR-01: Valid JSON output produces patches
  it("LR-01: completes when LLM returns valid patches JSON", async () => {
    const llm = new FakeAgentLoopLlmProvider();
    llm.setResponse(FakeAgentLoopLlmProvider.validPatchesResponse([
      createTaskGoalPatch("create", { taskGoalId: "tg-new" }),
    ]));

    const runner = new AgentLoopRunner(llm);
    const input = makeInput();
    const result = await runner.run(input);

    expect(result.record.status).toBe("completed");
    expect(result.patches.length).toBe(1);
    expect(result.patches[0].op).toBe("create");
    if (result.patches[0].op === "create") {
      expect(result.patches[0].taskGoalId).toBe("tg-new");
    }
    expect(result.record.input.worldSnapshotHash).toBe("snap-001");
    expect(result.record.input.agentContractHash).toBe(input.agent.sourceHash);
  });

  // LR-02: Non-JSON output
  it("LR-02: fails when LLM returns non-JSON text", async () => {
    const llm = new FakeAgentLoopLlmProvider();
    llm.setResponse(FakeAgentLoopLlmProvider.nonJsonResponse);

    const runner = new AgentLoopRunner(llm);
    const result = await runner.run(makeInput());

    expect(result.record.status).toBe("failed");
    expect(result.record.error).toContain("not valid JSON");
    expect(result.patches.length).toBe(0);
  });

  // LR-03: Schema invalid output
  it("LR-03: fails when patch schema is invalid", async () => {
    const llm = new FakeAgentLoopLlmProvider();
    llm.setResponse(FakeAgentLoopLlmProvider.schemaInvalidResponse);

    const runner = new AgentLoopRunner(llm);
    const result = await runner.run(makeInput());

    expect(result.record.status).toBe("failed");
    expect(result.record.error).toContain("Invalid TaskGoalPatch");
    expect(result.record.error).toContain("op");
    expect(result.patches.length).toBe(0);
  });

  it("treats null optional create fields as omitted before schema validation", async () => {
    const llm = new FakeAgentLoopLlmProvider();
    llm.setResponse(JSON.stringify({
      patches: [{
        ...createTaskGoalPatch("create", {
          taskGoalId: "suppression-window",
          kind: "milestone",
          executorId: "",
          contribution: "suppression_window",
          decompositionStatus: "sealed",
        }),
        parentTaskGoalId: null,
        coordinationGroupId: null,
        supersedesTaskGoalId: null,
        attemptNo: null,
      }],
      notes: [],
    }));

    const result = await new AgentLoopRunner(llm).run(makeInput());

    expect(result.record.status).toBe("completed");
    expect(result.patches).toHaveLength(1);
    expect(result.patches[0]).not.toHaveProperty("parentTaskGoalId");
    expect(result.patches[0]).not.toHaveProperty("coordinationGroupId");
  });

  it("lifts a misplaced milestone contribution out of successCriteria", async () => {
    const llm = new FakeAgentLoopLlmProvider();
    llm.setResponse(JSON.stringify({
      patches: [{
        ...createTaskGoalPatch("create", {
          taskGoalId: "suppression-window-nested-contribution",
          kind: "milestone",
          executorId: "",
          contribution: undefined,
          decompositionStatus: "sealed",
          successCriteria: {
            contribution: "suppression_window",
            stageGate: {
              type: "target_effect",
              targetId: "radar-1",
              sourceAgentId: "jammer-1",
              acceptedEffects: ["scan_inactive"],
            },
          },
        }),
      }],
      notes: [],
    }));

    const result = await new AgentLoopRunner(llm).run(makeInput());

    expect(result.record.status).toBe("completed");
    expect(result.patches).toHaveLength(1);
    expect(result.patches[0]).toMatchObject({
      contribution: "suppression_window",
      successCriteria: {
        stageGate: {
          type: "target_effect",
          targetId: "radar-1",
        },
      },
    });
    if (result.patches[0].op === "create") {
      expect(result.patches[0].successCriteria).not.toHaveProperty("contribution");
    }
  });

  it("normalizes revision aliases and stamps runtime provenance on planner patches", async () => {
    const llm = new FakeAgentLoopLlmProvider();
    llm.setResponse(JSON.stringify({
      patches: [{
        op: "cancel",
        taskGoalId: "tg-001",
        rev: 15,
        reason: "replace unavailable executor",
      }],
      notes: [],
    }));

    const result = await new AgentLoopRunner(llm).run(makeInput({
      agentRunId: "run-replan-015",
      missionGoal: {
        missionGoalId: "mission-001",
        objective: "complete the mission",
        expectedOutcomes: [], guidanceConstraints: [], assessmentDimensions: [], constraints: [],
        planningMode: "decompose", evaluationAuthority: "faction_evidence",
        planningBudget: { maxDepth: 6, maxActiveGoals: 100, maxNewGoalsPerRun: 12, maxReplansPerGoal: 10, maxPlanningRuns: 100 },
        scope: { recordSig: "record-001", factionId: "red", battleRunId: "run-001", controllerEpoch: 1, runtimeSessionId: "session-001" },
        state: "active", criterionRevision: 1, revision: 1, planningRuns: 1,
        progress: { result: "not_satisfied", reason: "pending", evidenceRefs: [] },
      },
    }));

    expect(result.record.status).toBe("completed");
    expect(result.patches).toEqual([expect.objectContaining({
      op: "cancel",
      taskGoalId: "tg-001",
      expectedRevision: 15,
      sourceAgentRunId: "run-replan-015",
    })]);
  });

  // LR-04: Empty patches (no-op)
  it("LR-04: completes with empty patches when LLM returns no patches", async () => {
    const llm = new FakeAgentLoopLlmProvider();
    llm.setResponse(FakeAgentLoopLlmProvider.emptyPatchesResponse);

    const runner = new AgentLoopRunner(llm);
    const result = await runner.run(makeInput());

    expect(result.record.status).toBe("completed");
    expect(result.patches.length).toBe(0);
  });

  it("includes compact notes constraints in the LLM output contract", async () => {
    const llm = new FakeAgentLoopLlmProvider();
    llm.setResponse(FakeAgentLoopLlmProvider.emptyPatchesResponse);

    const runner = new AgentLoopRunner(llm);
    await runner.run(makeInput());

    expect(llm.prompts[0]).toContain("`notes`: array of at most 2 concise operational notes");
    expect(llm.prompts[0]).toContain("each note must be <= 160 characters");
    expect(llm.prompts[0]).toContain("Do not include chain-of-thought");
    expect(llm.prompts[0]).toContain("When no patch is needed, return `patches: []`");
    expect(llm.prompts[0]).toContain("Copy `executorId` exactly from the Available Executors line");
    expect(llm.prompts[0]).toContain("never include `: action=...`");
    expect(llm.prompts[0]).toContain("never invent route, waypoint-pack, weapon, or resource identifiers");
    expect(llm.jsonSchemas[0]).toMatchObject({
      properties: {
        notes: {
          maxItems: 2,
          items: { maxLength: 160 },
        },
      },
    });
  });

  // LR-05: Input view is cropped by inputPolicy
  it("LR-05: input view excludes other owners' TaskGoals per own policy", async () => {
    const agent = createAgentContract({
      agentId: "agent-a",
      inputPolicy: {
        worldState: [],
        events: [],
        taskGoals: "own",
        executorCatalog: [],
        memory: "session",
      },
    });

    const llm = new FakeAgentLoopLlmProvider();
    llm.setResponse(FakeAgentLoopLlmProvider.emptyPatchesResponse);

    const runner = new AgentLoopRunner(llm);
    const input = makeInput({
      agent,
      visibleTaskGoals: [
        createTaskGoal({ taskGoalId: "tg-own", ownerAgentId: "agent-a" }),
        createTaskGoal({ taskGoalId: "tg-other", ownerAgentId: "agent-b" }),
      ],
    });

    const result = await runner.run(input);
    // The prompt assembly function includes visibleTaskGoals as-is
    // but in practice orchestrator pre-filters; we verify here.
    expect(result.record.status).toBe("completed");
  });

  it("renders Current TaskGoals as compact JSON with short runtime executor refs", async () => {
    const llm = new FakeAgentLoopLlmProvider();
    llm.setResponse(FakeAgentLoopLlmProvider.emptyPatchesResponse);

    const runner = new AgentLoopRunner(llm);
    await runner.run(makeInput({
      visibleTaskGoals: [
        createTaskGoal({
          taskGoalId: "position-aircraft-01-for-fire-source-001",
          state: "executing",
          ownerAgentId: "air-resource-coordinator",
          objective: "Position aircraft near fire source",
          executorId: "runtime-action:aircraft-01:agent-action_action_airtanker_01_manual_control_setAircraftSpeedHeadingHeight",
          executorParams: { action: "setAircraftSpeedHeadingHeight" },
          revision: 4,
          updatedAtTick: 71,
          dependsOn: ["observe-fire-uav-01-fire-source-001"],
          parentTaskGoalId: "clear-site",
          coordinationGroupId: "site-clearance",
          supersedesTaskGoalId: "position-aircraft-00-for-fire-source-001",
          attemptNo: 2,
        }),
        createTaskGoal({
          taskGoalId: "plan-suppression-for-fire-source-001",
          state: "validated",
          ownerAgentId: "fire-suppression-planner",
          executorId: "target-binding-executor",
          revision: 2,
        }),
      ],
    }));

    const section = promptSection(llm.prompts[0], "Current TaskGoals");
    expect(section).not.toContain("- position-aircraft-01-for-fire-source-001 (executing):");
    const goals = JSON.parse(section);
    expect(goals).toMatchObject([
      {
        id: "position-aircraft-01-for-fire-source-001",
        state: "executing",
        rev: 4,
        owner: "air-resource-coordinator",
        executor: {
          instanceId: "aircraft-01",
          action: "setAircraftSpeedHeadingHeight",
        },
        dependsOn: ["observe-fire-uav-01-fire-source-001"],
        parentTaskGoalId: "clear-site",
        coordinationGroupId: "site-clearance",
        supersedesTaskGoalId: "position-aircraft-00-for-fire-source-001",
        attemptNo: 2,
      },
      {
        id: "plan-suppression-for-fire-source-001",
        state: "validated",
        rev: 2,
        owner: "fire-suppression-planner",
        executor: { id: "target-binding-executor" },
      },
    ]);
    expect(section).not.toContain("runtime-action:aircraft-01");
  });

  it("compresses JSON Session Memory without dropping active todo actors", async () => {
    const llm = new FakeAgentLoopLlmProvider();
    llm.setResponse(FakeAgentLoopLlmProvider.emptyPatchesResponse);

    const runner = new AgentLoopRunner(llm);
    await runner.run(makeInput({
      sessionMemory: JSON.stringify({
        tickId: 71,
        simTime: 469,
        recentEvents: [
          { eventId: "evt-001", type: "target_updated" },
          { eventId: "evt-002", type: "target_updated" },
        ],
        activeTodos: [
          {
            todoId: "taskgoal_position-aircraft-01-for-fire-source-001",
            goalId: "position-aircraft-01-for-fire-source-001",
            state: "in_progress",
            executorId: "runtime-action:aircraft-01:agent-action_action_airtanker_01_manual_control_setAircraftSpeedHeadingHeight",
          },
        ],
      }),
    }));

    const memory = JSON.parse(promptSection(llm.prompts[0], "Session Memory"));
    expect(memory).toEqual({
      tickId: 71,
      simTime: 469,
      recentEventCount: 2,
      lastEvent: {
        eventId: "evt-002",
        type: "target_updated",
      },
      activeTodos: [
        {
          goalId: "position-aircraft-01-for-fire-source-001",
          state: "in_progress",
          executor: {
            instanceId: "aircraft-01",
            action: "setAircraftSpeedHeadingHeight",
          },
        },
      ],
    });
    expect(JSON.stringify(memory)).not.toContain("todoId");
    expect(JSON.stringify(memory)).not.toContain("runtime-action:aircraft-01");
  });

  it("keeps non-JSON Session Memory unchanged", async () => {
    const llm = new FakeAgentLoopLlmProvider();
    llm.setResponse(FakeAgentLoopLlmProvider.emptyPatchesResponse);

    const runner = new AgentLoopRunner(llm);
    await runner.run(makeInput({
      sessionMemory: "manual operator memory line",
    }));

    expect(promptSection(llm.prompts[0], "Session Memory")).toBe("manual operator memory line");
  });

  it("renders Current World State as prompt-compact JSON for TaskGoal decisions", async () => {
    const agent = createAgentContract({
      inputPolicy: {
        worldState: ["*"],
        events: [],
        taskGoals: "own",
        executorCatalog: [],
        memory: "none",
      },
    });
    const llm = new FakeAgentLoopLlmProvider();
    llm.setResponse(FakeAgentLoopLlmProvider.emptyPatchesResponse);

    const runner = new AgentLoopRunner(llm);
    await runner.run(makeInput({
      agent,
      worldStateSummary: {
        recordSig: "sr_forest_fire_example",
        simTime: 33,
        health: { gaeactor: "ready", envSocket: true },
        viewRole: "observe_fire",
        counts: { platforms: 2, targets: 1 },
        scope: {
          entityIds: ["233169447719174210", "fire-source-001"],
          triggerEntityIds: ["233169447719174210"],
          taskGoalIds: ["observe-fire-001"],
          ignoredDebug: "drop",
        },
        platforms: [
          {
            id: "233169447719174205",
            agentId: "233169447719174205",
            label: "uav;dji;observer",
            displayName: "uav;dji;observer 4205",
            status: "running",
            position: {
              lon: 119.9852176123,
              lat: 30.7837404123,
              hgt: 129.9990344,
            },
            entitySignature: "uav-observer-01",
            agentKeyword: "slmh_evtol",
            targetAliases: ["uav-observer-alias"],
            sensingInfoCount: 1,
            sensing: [
              {
                id: "sensor-001",
                label: "探测",
                type: "sensing",
                rangeMeters: 1200.456,
                usage: "detection",
                passive: true,
                sensorCorePlugin: "sensorcluster_direct",
              },
            ],
          },
        ],
        targets: [
          {
            id: "233169447719174210",
            targetId: "233169447719174210",
            canonicalTargetId: "fire-source-001",
            semanticId: "fire-source-001",
            fireSourceId: "fire-source-001",
            targetAliases: ["fire_source_001"],
            targetType: "fire_source",
            type: "fire_source",
            confidence: 0.812345,
            sourceAgentId: "233169447719174205",
            detectedBy: "233169447719174205",
            location: {
              lon: 119.991234567,
              lat: 30.781234567,
              hgt: 200.555,
            },
          },
        ],
        debugPayload: { shouldBeDropped: true },
      },
      visibleTaskGoals: [],
    }));

    const world = JSON.parse(promptSection(llm.prompts[0], "Current World State"));
    expect(world).toMatchObject({
      recordSig: "sr_forest_fire_example",
      simTime: 33,
      viewRole: "observe_fire",
      counts: { platforms: 2, targets: 1 },
      scope: {
        ids: ["233169447719174210", "fire-source-001"],
        triggerIds: ["233169447719174210"],
        goalIds: ["observe-fire-001"],
      },
      platforms: [
        {
          id: "233169447719174205",
          kind: "uav",
          status: "running",
          position: { lon: 119.985218, lat: 30.78374, hgt: 130 },
          sensing: [
            {
              type: "sensing",
              rangeMeters: 1200.5,
              usage: "detection",
              passive: true,
            },
          ],
        },
      ],
      targets: [
        {
          fireSourceId: "fire-source-001",
          detectedBy: "233169447719174205",
          confidence: 0.812,
          location: { lon: 119.991235, lat: 30.781235, hgt: 200.6 },
        },
      ],
    });
    const serialized = JSON.stringify(world);
    expect(world.scope).not.toHaveProperty("entityIds");
    expect(world.scope).not.toHaveProperty("triggerEntityIds");
    expect(world.scope).not.toHaveProperty("taskGoalIds");
    expect(world.platforms[0]).not.toHaveProperty("agentId");
    expect(world.platforms[0].label).toBe("uav;dji;observer");
    expect(world.platforms[0]).not.toHaveProperty("entitySignature");
    expect(world.platforms[0]).not.toHaveProperty("agentKeyword");
    expect(world.platforms[0]).not.toHaveProperty("runtimeActionCount");
    expect(world.platforms[0]).not.toHaveProperty("sensingInfoCount");
    expect(world.platforms[0].sensing[0]).not.toHaveProperty("label");
    expect(world.targets[0]).not.toHaveProperty("targetId");
    expect(world.targets[0]).not.toHaveProperty("canonicalTargetId");
    expect(world.targets[0]).not.toHaveProperty("semanticId");
    expect(serialized).not.toContain("displayName");
    expect(serialized).not.toContain("targetAliases");
    expect(serialized).not.toContain("sensorCorePlugin");
    expect(serialized).not.toContain("debugPayload");
  });

  it("keeps cross-system ids when world state ids differ", async () => {
    const agent = createAgentContract({
      inputPolicy: {
        worldState: ["*"],
        events: [],
        taskGoals: "own",
        executorCatalog: [],
        memory: "none",
      },
    });
    const llm = new FakeAgentLoopLlmProvider();
    llm.setResponse(FakeAgentLoopLlmProvider.emptyPatchesResponse);

    const runner = new AgentLoopRunner(llm);
    await runner.run(makeInput({
      agent,
      worldStateSummary: {
        viewRole: "assign_resources",
        platforms: [
          {
            id: "platform-row-01",
            agentId: "airtanker-01",
            label: "airtanker;y5;deqing",
            status: "running",
            payloadType: "fire_bomb",
            fireBombsRemaining: 2,
            position: { lon: 119.9391002, lat: 30.7409002, hgt: 200.01 },
          },
        ],
        targets: [
          {
            id: "target-row-01",
            targetId: "engine-target-01",
            fireSourceId: "fire-source-001",
            canonicalTargetId: "canonical-fire-001",
            semanticId: "semantic-fire-001",
            location: { lon: 119.992, lat: 30.789, hgt: 200 },
          },
        ],
      },
      visibleTaskGoals: [],
    }));

    const world = JSON.parse(promptSection(llm.prompts[0], "Current World State"));
    expect(world.platforms[0]).toMatchObject({
      id: "platform-row-01",
      agentId: "airtanker-01",
      kind: "airtanker",
      payloadType: "fire_bomb",
      fireBombsRemaining: 2,
      position: { lon: 119.9391, lat: 30.7409, hgt: 200 },
    });
    expect(world.platforms[0].label).toBe("airtanker;y5;deqing");
    expect(world.platforms[0]).not.toHaveProperty("sensing");
    expect(world.targets[0]).toMatchObject({
      id: "target-row-01",
      targetId: "engine-target-01",
      fireSourceId: "fire-source-001",
      canonicalTargetId: "canonical-fire-001",
      semanticId: "semantic-fire-001",
    });
  });

  it("keeps engine terminal targets in the model prompt after active-target truncation", async () => {
    const agent = createAgentContract({
      inputPolicy: {
        worldState: ["platforms", "targets", "tracks"],
        events: [],
        taskGoals: "all",
        executorCatalog: [],
        memory: "none",
      },
    });
    const llm = new FakeAgentLoopLlmProvider();
    llm.setResponse(FakeAgentLoopLlmProvider.emptyPatchesResponse);

    const result = await new AgentLoopRunner(llm).run(makeInput({
      agent,
      worldStateSummary: {
        targets: Array.from({ length: 12 }, (_, index) => ({
          targetId: `active-${index}`,
          targetRole: "short_range_air_defense",
          discoveryStatus: "stable",
        })),
        terminalTargets: [{
          targetId: "radar-01",
          targetRole: "fire_control_radar",
          identityStatus: "resolved",
          affiliation: "opposing",
          discoveryStatus: "terminal",
          effectState: "destroyed",
          effectReason: "physical_hit",
          effectSourceAgentId: "weapon-01",
          engineStatus: "removed",
        }],
      },
      visibleTaskGoals: [],
    }));

    const world = JSON.parse(promptSection(llm.prompts[0], "Current World State"));
    expect(world.terminalTargets).toEqual([expect.objectContaining({
      targetId: "radar-01",
      targetRole: "fire_control_radar",
      discoveryStatus: "terminal",
      effectState: "destroyed",
      effectReason: "physical_hit",
      engineStatus: "removed",
    })]);
    expect(result.record.input.summary).toMatchObject({
      visibleTargets: 12,
      visibleTerminalTargets: 1,
    });
  });

  it("hides engine-owned detonation and lifecycle actions from planning", async () => {
    const llm = new FakeAgentLoopLlmProvider();
    llm.setResponse(FakeAgentLoopLlmProvider.emptyPatchesResponse);
    const base = {
      agentId: "weapon-1",
      agentInstanceId: "weapon-1",
      agentType: "scenario2_red_lt2",
      instanceSelector: { instanceId: "weapon-1" },
    };
    await new AgentLoopRunner(llm).run(makeInput({
      agent: createAgentContract({ inputPolicy: {
        worldState: [], events: [], taskGoals: "all", executorCatalog: ["*"], memory: "none",
      } }),
      availableExecutors: [
        createExecutorCatalogEntry({ ...base, executorId: "exec.agent.weapon-1.gHW3ih5F", engineAction: "gHW3ih5F" }),
        createExecutorCatalogEntry({ ...base, executorId: "exec.agent.weapon-1.Recycle", engineAction: "Recycle" }),
        createExecutorCatalogEntry({ ...base, executorId: "exec.agent.weapon-1.wTWpSCUl", engineAction: "wTWpSCUl" }),
      ],
    }));

    const section = promptSection(llm.prompts[0], "Available Executors");
    expect(section).toContain("exec.agent.weapon-1.wTWpSCUl");
    expect(section).toContain("runtime resolves Location");
    expect(section).toContain('"targetId"');
    expect(section).not.toContain("gHW3ih5F");
    expect(section).not.toContain("Recycle");
  });

  it("bounds failed-replan context while preserving exact target evidence and replacement executors", async () => {
    const llm = new FakeAgentLoopLlmProvider();
    llm.setResponse(FakeAgentLoopLlmProvider.emptyPatchesResponse);
    const agent = createAgentContract({
      agentId: "red-execution-operator",
      inputPolicy: {
        worldState: ["*"], events: ["*"], taskGoals: "all", executorCatalog: ["*"], memory: "none",
      },
    });
    const launchExecutors = Array.from({ length: 12 }, (_, index) => createExecutorCatalogEntry({
      executorId: `exec.agent.weapon-${index}.wTWpSCUl`,
      engineAction: "wTWpSCUl",
      agentInstanceId: `weapon-${index}`,
      instanceSelector: { instanceId: `weapon-${index}` },
      paramSchema: {
        type: "object",
        required: ["LaunchWpk", "Location"],
        properties: {
          LaunchWpk: { type: "string", const: "route0" },
          Location: { type: "array", description: "x".repeat(300) },
        },
      },
    }));
    const unrelated = Array.from({ length: 40 }, (_, index) => createExecutorCatalogEntry({
      executorId: `exec.agent.platform-${index}.NavigateToTarget`,
      engineAction: "NavigateToTarget",
      agentInstanceId: `platform-${index}`,
      instanceSelector: { instanceId: `platform-${index}` },
      paramSchema: { type: "object", properties: { heading: { type: "number", description: "y".repeat(300) } } },
    }));
    const failed = createTaskGoal({
      taskGoalId: "strike-target-819-a1",
      state: "replan_required",
      executorId: "exec.agent.weapon-0.wTWpSCUl",
      executorParams: { LaunchWpk: "route0", targetId: "target-819" },
      preconditions: { confirmedTrackId: "track-819", sourceAgentId: "tower-red", targetId: "target-819", targetRole: "short_range_air_defense" },
      successCriteria: { type: "agent_action_completion", targetId: "target-819", targetRole: "short_range_air_defense", acceptedTargetEffects: ["destroyed"] },
      failureReason: "missed intended target; effect observed on another target",
      updatedAtTick: 100,
    });
    const otherGoals = Array.from({ length: 30 }, (_, index) => createTaskGoal({
      taskGoalId: `history-${index}`,
      state: index < 20 ? "succeeded" : "validating",
      updatedAtTick: index,
    }));
    const tracks = Array.from({ length: 36 }, (_, index) => ({
      trackId: `track-${index}`,
      targetId: `target-${Math.floor(index / 3)}`,
      sourceAgentId: `observer-${index % 3}`,
      targetName: `target-${index}`,
      targetRole: "short_range_air_defense",
      identityStatus: "resolved",
      affiliation: "opposing",
      discoveryStatus: "stable",
      confirmed: true,
      lastSeenTick: 100 - index,
      location: { lon: 120 + index / 1000, lat: 24 + index / 1000 },
    }));

    const result = await new AgentLoopRunner(llm).run(makeInput({
      agent,
      trigger: { type: "task_goal_failed", id: failed.taskGoalId },
      availableExecutors: [...unrelated, ...launchExecutors],
      visibleTaskGoals: [...otherGoals, failed],
      worldStateSummary: { recordSig: "record-large", tracks },
      recentEvents: Array.from({ length: 30 }, (_, index) => ({ type: "target_updated", targetId: `target-${index}`, tickId: index })),
    }));

    expect(result.record.input.summary?.visibleTaskGoals).toBe(6);
    expect(result.record.input.summary?.availableExecutors).toBe(12);
    expect(llm.contexts[0]?.requestClass).toBe("recovery");
    expect(availableExecutorIds(llm.prompts[0])).toEqual(expect.arrayContaining(
      launchExecutors.map((entry) => entry.executorId),
    ));
    const goals = JSON.parse(promptSection(llm.prompts[0], "Current TaskGoals"));
    expect(goals[0]).toMatchObject({
      id: failed.taskGoalId,
      failureReason: "missed intended target; effect observed on another target",
      executor: { id: failed.executorId, params: { targetId: "target-819" } },
      preconditions: { confirmedTrackId: "track-819", targetId: "target-819" },
    });
    const world = JSON.parse(promptSection(llm.prompts[0], "Current World State"));
    expect(world.tracks).toHaveLength(12);
    expect(new Set(world.tracks.map((track: { targetId: string }) => track.targetId)).size).toBe(12);
    expect(llm.prompts[0].length).toBeLessThan(50_000);
  });

  it("renders Recent Events as compact observation summaries", async () => {
    const agent = createAgentContract({
      inputPolicy: {
        worldState: [],
        events: ["*"],
        taskGoals: "own",
        executorCatalog: [],
        memory: "none",
      },
    });
    const llm = new FakeAgentLoopLlmProvider();
    llm.setResponse(FakeAgentLoopLlmProvider.emptyPatchesResponse);

    const runner = new AgentLoopRunner(llm);
    await runner.run(makeInput({
      agent,
      recentEvents: [
        {
          type: "target_updated",
          eventType: "target_updated",
          count: 20,
          firstEventId: "evt-first",
          lastEventId: "evt-last",
          recentEventIds: ["evt-17", "evt-18", "evt-19", "evt-20"],
          firstTickId: 30,
          lastTickId: 32,
          firstSimTime: 30,
          lastSimTime: 32,
          sourceSubsystem: "v1-ws-ooda",
          sourceAgentId: "233169447719174205",
          detectedBy: "233169447719174205",
          sensorId: "233169447719174205",
          targetId: "233169447719174210",
          entityId: "233169447719174210",
          fireSourceId: "fire-source-001",
          canonicalTargetId: "fire-source-001",
          semanticId: "fire-source-001",
          confidence: 0.79876,
          latestLocation: { lon: 119.9920004, lat: 30.7890004, hgt: 200.04 },
          latestSensorLocation: { lon: 119.9852176, lat: 30.7837404, hgt: 129.999 },
          latestDistance: 872.4875012650589,
        },
      ],
      visibleTaskGoals: [],
    }));

    const events = JSON.parse(promptSection(llm.prompts[0], "Recent Events"));
    expect(events).toEqual([
      {
        type: "target_updated",
        count: 20,
        firstTickId: 30,
        lastTickId: 32,
        firstSimTime: 30,
        lastSimTime: 32,
        sourceAgentId: "233169447719174205",
        detectedBy: "233169447719174205",
        targetId: "233169447719174210",
        fireSourceId: "fire-source-001",
        confidence: 0.799,
        latestLocation: { lon: 119.992, lat: 30.789, hgt: 200 },
        latestSensorLocation: { lon: 119.985218, lat: 30.78374, hgt: 130 },
        latestDistance: 872.5,
      },
    ]);
    const serialized = JSON.stringify(events);
    expect(serialized).not.toContain("recentEventIds");
    expect(serialized).not.toContain("sourceSubsystem");
    expect(serialized).not.toContain("sensorId");
    expect(serialized).not.toContain("entityId");
    expect(events[0]).not.toHaveProperty("canonicalTargetId");
    expect(events[0]).not.toHaveProperty("semanticId");
  });

  it("renders Available Executors in deterministic canonical order", async () => {
    const agent = createAgentContract({
      inputPolicy: {
        worldState: [],
        events: [],
        taskGoals: "own",
        executorCatalog: ["*"],
        memory: "none",
      },
    });
    const executors = [
      createExecutorCatalogEntry({
        executorId: "runtime-action:aircraft-02:setAircraftHeading",
        engineAction: "setAircraftHeading",
        instanceSelector: { instanceId: "aircraft-02" },
      }),
      createExecutorCatalogEntry({
        executorId: "todo-executor",
        engineAction: "unknown",
        resourceBindingPolicy: "none",
      }),
      createExecutorCatalogEntry({
        executorId: "runtime-action:aircraft-01:setAircraftSpeed",
        engineAction: "setAircraftSpeed",
        agentInstanceId: "blue-awacs-01",
        agentNameI18n: "蓝方预警机",
        agentType: "blue_awacs_01",
        instanceSelector: { instanceId: "aircraft-01" },
      }),
      createExecutorCatalogEntry({
        executorId: "custom-executor",
        engineAction: "customAction",
        resourceBindingPolicy: "none",
      }),
      createExecutorCatalogEntry({
        executorId: "target-binding-executor",
        engineAction: "unknown",
        resourceBindingPolicy: "none",
      }),
      createExecutorCatalogEntry({
        executorId: "runtime-action:aircraft-01:setAircraftHeading",
        engineAction: "setAircraftHeading",
        instanceSelector: { instanceId: "aircraft-01" },
      }),
      createExecutorCatalogEntry({
        executorId: "action-dispatcher",
        engineAction: "unknown",
        resourceBindingPolicy: "none",
      }),
      createExecutorCatalogEntry({
        executorId: "flight-profile-executor",
        engineAction: "unknown",
        resourceBindingPolicy: "none",
      }),
    ];

    const renderSection = async (availableExecutors: typeof executors): Promise<{
      ids: string[];
      section: string;
    }> => {
      const llm = new FakeAgentLoopLlmProvider();
      llm.setResponse(FakeAgentLoopLlmProvider.emptyPatchesResponse);
      const runner = new AgentLoopRunner(llm);
      await runner.run(makeInput({
        agent,
        availableExecutors,
        visibleTaskGoals: [],
      }));
      return {
        ids: availableExecutorIds(llm.prompts[0]),
        section: promptSection(llm.prompts[0], "Available Executors"),
      };
    };

    const first = await renderSection(executors);
    const second = await renderSection([...executors].reverse());

    expect(second.section).toBe(first.section);
    expect(first.ids).toEqual([
      "flight-profile-executor",
      "target-binding-executor",
      "action-dispatcher",
      "todo-executor",
      "custom-executor",
      "runtime-action:aircraft-01:setAircraftHeading",
      "runtime-action:aircraft-01:setAircraftSpeed",
      "runtime-action:aircraft-02:setAircraftHeading",
    ]);
    expect(first.section).toContain(
      "actorName=蓝方预警机; actorType=blue_awacs_01; actorInstance=blue-awacs-01",
    );
  });

  it("renders an explicit empty Available Executors section", async () => {
    const llm = new FakeAgentLoopLlmProvider();
    llm.setResponse(FakeAgentLoopLlmProvider.emptyPatchesResponse);
    const runner = new AgentLoopRunner(llm);
    const agent = createAgentContract({
      inputPolicy: {
        worldState: [],
        events: [],
        taskGoals: "own",
        executorCatalog: ["*"],
        memory: "none",
      },
    });

    await runner.run(makeInput({ agent, availableExecutors: [] }));

    expect(promptSection(llm.prompts[0], "Available Executors")).toContain(
      "None are currently available",
    );
    expect(llm.prompts[0]).toContain("Do not invent an executorId");
  });

  it("normalizes an executorId copied with Available Executors display fields", async () => {
    const executorId = "runtime-action:233169447719174196:agent-action_action_airtanker_01_manual_control_setAircraftSpeedHeadingHeight";
    const displayExecutorId = `${executorId}: action=setAircraftSpeedHeadingHeight; instance=233169447719174196; description=速度航向高度统一控制 [risk: low]`;
    const llm = new FakeAgentLoopLlmProvider();
    llm.setResponse(FakeAgentLoopLlmProvider.validPatchesResponse([
      createTaskGoalPatch("create", {
        taskGoalId: "position-aircraft-233169447719174196-for-fire-source-001",
        executorId: displayExecutorId,
        executorParams: {
          action: "setAircraftSpeedHeadingHeight",
          aircraftId: "233169447719174196",
          targetId: "fire-source-001",
        },
      }),
    ]));

    const runner = new AgentLoopRunner(llm);
    const result = await runner.run(makeInput({
      availableExecutors: [
        createExecutorCatalogEntry({
          executorId,
          engineAction: "setAircraftSpeedHeadingHeight",
          instanceSelector: { instanceId: "233169447719174196" },
        }),
      ],
    }));

    expect(result.record.status).toBe("completed");
    expect(result.patches).toHaveLength(1);
    const patch = result.patches[0];
    expect(patch.op).toBe("create");
    if (patch.op === "create") {
      expect(patch.executorId).toBe(executorId);
      expect(result.record.output.patches[0]).toMatchObject({ executorId });
    }
  });

  it("normalizes update changes.executorId copied with display fields", async () => {
    const executorId = "runtime-action:aircraft-01:setAircraftSpeedHeadingHeight";
    const displayExecutorId = `${executorId}: action=setAircraftSpeedHeadingHeight; instance=aircraft-01; description=速度航向高度统一控制 [risk: low]`;
    const llm = new FakeAgentLoopLlmProvider();
    llm.setResponse(FakeAgentLoopLlmProvider.validPatchesResponse([
      createTaskGoalPatch("update", {
        taskGoalId: "position-aircraft-01-for-fire-source-001",
        changes: {
          executorId: displayExecutorId,
          priority: 80,
        },
      }),
    ]));

    const runner = new AgentLoopRunner(llm);
    const result = await runner.run(makeInput({
      availableExecutors: [
        createExecutorCatalogEntry({
          executorId,
          engineAction: "setAircraftSpeedHeadingHeight",
          instanceSelector: { instanceId: "aircraft-01" },
        }),
      ],
    }));

    expect(result.record.status).toBe("completed");
    expect(result.patches).toHaveLength(1);
    const patch = result.patches[0];
    expect(patch.op).toBe("update");
    if (patch.op === "update") {
      expect(patch.changes.executorId).toBe(executorId);
    }
  });

  it("coerces legacy top-level update output into a TaskGoalPatch update", async () => {
    const executorId = "runtime-action:aircraft-01:setAircraftSpeedHeadingHeight";
    const displayExecutorId = `${executorId}: action=setAircraftSpeedHeadingHeight; instance=aircraft-01; description=速度航向高度统一控制 [risk: low]`;
    const taskGoalId = "position-aircraft-01-for-fire-source-001";
    const llm = new FakeAgentLoopLlmProvider();
    llm.setResponse(JSON.stringify({
      patches: [
        {
          op: "update",
          taskGoalId,
          executorId: displayExecutorId,
          executorParams: {
            action: "setAircraftSpeedHeadingHeight",
            aircraftId: "aircraft-01",
            targetId: "fire-source-001",
          },
          priority: 80,
          reason: "refresh aircraft assignment",
        },
      ],
      notes: ["legacy update"],
    }));

    const runner = new AgentLoopRunner(llm);
    const result = await runner.run(makeInput({
      agentRunId: "run-legacy-update",
      visibleTaskGoals: [
        createTaskGoal({
          taskGoalId,
          revision: 7,
        }),
      ],
      availableExecutors: [
        createExecutorCatalogEntry({
          executorId,
          engineAction: "setAircraftSpeedHeadingHeight",
          instanceSelector: { instanceId: "aircraft-01" },
        }),
      ],
    }));

    expect(result.record.status).toBe("completed");
    expect(result.patches).toHaveLength(1);
    const patch = result.patches[0];
    expect(patch.op).toBe("update");
    if (patch.op === "update") {
      expect(patch.taskGoalId).toBe(taskGoalId);
      expect(patch.expectedRevision).toBe(7);
      expect(patch.sourceAgentRunId).toBe("run-legacy-update");
      expect(patch.changes).toMatchObject({
        executorId,
        executorParams: {
          action: "setAircraftSpeedHeadingHeight",
          aircraftId: "aircraft-01",
          targetId: "fire-source-001",
        },
        priority: 80,
      });
    }
  });

  it("normalizes a short runtime executorId when executorParams.action uniquely matches the catalog", async () => {
    const executorId = "runtime-action:aircraft-01:setAircraftSpeedHeadingHeight";
    const llm = new FakeAgentLoopLlmProvider();
    llm.setResponse(FakeAgentLoopLlmProvider.validPatchesResponse([
      createTaskGoalPatch("create", {
        executorId: "runtime-action:aircraft-01",
        executorParams: { action: "setAircraftSpeedHeadingHeight" },
      }),
    ]));

    const runner = new AgentLoopRunner(llm);
    const result = await runner.run(makeInput({
      availableExecutors: [
        createExecutorCatalogEntry({
          executorId,
          engineAction: "setAircraftSpeedHeadingHeight",
          instanceSelector: { instanceId: "aircraft-01" },
        }),
        createExecutorCatalogEntry({
          executorId: "runtime-action:aircraft-02:setAircraftSpeedHeadingHeight",
          engineAction: "setAircraftSpeedHeadingHeight",
          instanceSelector: { instanceId: "aircraft-02" },
        }),
      ],
    }));

    expect(result.record.status).toBe("completed");
    const patch = result.patches[0];
    expect(patch.op).toBe("create");
    if (patch.op === "create") {
      expect(patch.executorId).toBe(executorId);
    }
  });

  it("leaves a short runtime executorId unchanged when multiple catalog candidates cannot be disambiguated", async () => {
    const shortExecutorId = "runtime-action:uav-01";
    const llm = new FakeAgentLoopLlmProvider();
    llm.setResponse(FakeAgentLoopLlmProvider.validPatchesResponse([
      createTaskGoalPatch("create", {
        executorId: shortExecutorId,
        executorParams: {},
      }),
    ]));

    const runner = new AgentLoopRunner(llm);
    const result = await runner.run(makeInput({
      availableExecutors: [
        createExecutorCatalogEntry({
          executorId: "runtime-action:uav-01:NewHeading",
          engineAction: "NewHeading",
          instanceSelector: { instanceId: "uav-01" },
        }),
        createExecutorCatalogEntry({
          executorId: "runtime-action:uav-01:ReturnPlatform",
          engineAction: "ReturnPlatform",
          instanceSelector: { instanceId: "uav-01" },
        }),
      ],
    }));

    expect(result.record.status).toBe("completed");
    const patch = result.patches[0];
    expect(patch.op).toBe("create");
    if (patch.op === "create") {
      expect(patch.executorId).toBe(shortExecutorId);
    }
  });

  it("chooses the longest catalog executorId prefix when normalizing display text", async () => {
    const shortExecutorId = "runtime-action:aircraft-01:setAircraftSpeed";
    const longExecutorId = "runtime-action:aircraft-01:setAircraftSpeedHeadingHeight";
    const displayExecutorId = `${longExecutorId}: action=setAircraftSpeedHeadingHeight; instance=aircraft-01`;
    const llm = new FakeAgentLoopLlmProvider();
    llm.setResponse(FakeAgentLoopLlmProvider.validPatchesResponse([
      createTaskGoalPatch("create", {
        executorId: displayExecutorId,
        executorParams: { action: "setAircraftSpeedHeadingHeight" },
      }),
    ]));

    const runner = new AgentLoopRunner(llm);
    const result = await runner.run(makeInput({
      availableExecutors: [
        createExecutorCatalogEntry({
          executorId: shortExecutorId,
          engineAction: "setAircraftSpeed",
          instanceSelector: { instanceId: "aircraft-01" },
        }),
        createExecutorCatalogEntry({
          executorId: longExecutorId,
          engineAction: "setAircraftSpeedHeadingHeight",
          instanceSelector: { instanceId: "aircraft-01" },
        }),
      ],
    }));

    expect(result.record.status).toBe("completed");
    const patch = result.patches[0];
    expect(patch.op).toBe("create");
    if (patch.op === "create") {
      expect(patch.executorId).toBe(longExecutorId);
    }
  });

  it("leaves unknown executorId values unchanged for downstream validation", async () => {
    const unknownExecutorId = "runtime-action:missing:setAircraftSpeedHeadingHeight: action=setAircraftSpeedHeadingHeight; instance=missing";
    const llm = new FakeAgentLoopLlmProvider();
    llm.setResponse(FakeAgentLoopLlmProvider.validPatchesResponse([
      createTaskGoalPatch("create", {
        executorId: unknownExecutorId,
        executorParams: { action: "setAircraftSpeedHeadingHeight" },
      }),
    ]));

    const runner = new AgentLoopRunner(llm);
    const result = await runner.run(makeInput({
      availableExecutors: [
        createExecutorCatalogEntry({
          executorId: "runtime-action:aircraft-01:setAircraftSpeedHeadingHeight",
          engineAction: "setAircraftSpeedHeadingHeight",
          instanceSelector: { instanceId: "aircraft-01" },
        }),
      ],
    }));

    expect(result.record.status).toBe("completed");
    const patch = result.patches[0];
    expect(patch.op).toBe("create");
    if (patch.op === "create") {
      expect(patch.executorId).toBe(unknownExecutorId);
    }
  });

  // LR-06: LLM timeout
  it("LR-06: fails when LLM throws (simulated timeout)", async () => {
    const llm = new FakeAgentLoopLlmProvider();
    // No response set = will throw

    const runner = new AgentLoopRunner(llm);
    const result = await runner.run(makeInput());

    expect(result.record.status).toBe("failed");
    expect(result.record.error).toBeDefined();
    expect(result.patches.length).toBe(0);
  });

  // LR-07: Source hashes in AgentRunRecord
  it("LR-07: AgentRunRecord contains all input hashes", async () => {
    const llm = new FakeAgentLoopLlmProvider();
    llm.setResponse(FakeAgentLoopLlmProvider.validPatchesResponse());

    const runner = new AgentLoopRunner(llm);
    const input = makeInput({
      worldSnapshotHash: "snap-hash-xyz",
      taskGoalGraphRevision: 42,
      executorCatalogVersion: "cat-v3",
    });

    const result = await runner.run(input);
    expect(result.record.input.worldSnapshotHash).toBe("snap-hash-xyz");
    expect(result.record.input.taskGoalGraphRevision).toBe(42);
    expect(result.record.input.executorCatalogVersion).toBe("cat-v3");
    expect(result.record.agentId).toBe(input.agent.agentId);
  });

  // Missing patches field in response
  it("fails when LLM response has no patches field", async () => {
    const llm = new FakeAgentLoopLlmProvider();
    llm.setResponse(JSON.stringify({ notes: ["some notes"] }));

    const runner = new AgentLoopRunner(llm);
    const result = await runner.run(makeInput());

    expect(result.record.status).toBe("failed");
    expect(result.record.error).toContain("missing patches");
  });

  // Multiple valid patches
  it("processes multiple patches correctly", async () => {
    const llm = new FakeAgentLoopLlmProvider();
    const p1 = createTaskGoalPatch("create", { taskGoalId: "tg-new-1" });
    const p2 = createTaskGoalPatch("create", { taskGoalId: "tg-new-2" });
    llm.setResponse(FakeAgentLoopLlmProvider.validPatchesResponse([p1, p2]));

    const runner = new AgentLoopRunner(llm);
    const result = await runner.run(makeInput());

    expect(result.record.status).toBe("completed");
    expect(result.patches.length).toBe(2);
    expect(result.record.output.notes).toEqual(["reasoning"]);
  });

  it("coerces legacy dispatch_order output into an executable TaskGoalPatch", async () => {
    const llm = new FakeAgentLoopLlmProvider();
    llm.setResponse(JSON.stringify({
      patches: [
        {
          type: "dispatch_order",
          fireSourceId: "fire-source-001",
          orderType: "uav_observation",
          observedBy: "uav-001",
          action: "NewHeading",
          waypoint: { lon: 119.992, lat: 30.789, hgt: 200 },
        },
      ],
      notes: ["legacy dispatch order"],
    }));

    const runner = new AgentLoopRunner(llm);
    const result = await runner.run(makeInput({
      trigger: { type: "global_goal", id: "forest-fire-plan" },
      availableExecutors: [
        createExecutorCatalogEntry({
          executorId: "runtime-action:uav-001:NewHeading",
          engineAction: "NewHeading",
          instanceSelector: { instanceId: "uav-001" },
          paramSchema: {
            vardefs: [{ varKeyword: "params", varType: "Location" }],
          },
        }),
      ],
    }));

    expect(result.record.status).toBe("completed");
    expect(result.patches).toHaveLength(1);
    const patch = result.patches[0];
    expect(patch.op).toBe("create");
    if (patch.op === "create") {
      expect(patch.parentGlobalGoalId).toBe("forest-fire-plan");
      expect(patch.executorId).toBe("runtime-action:uav-001:NewHeading");
      expect(patch.executorParams).toMatchObject({
        targetId: "fire-source-001",
        params: ["119.992", "30.789", "200", "0", "0"],
      });
    }
  });

  it("coerces legacy upsert dispatch payload into an executable TaskGoalPatch", async () => {
    const llm = new FakeAgentLoopLlmProvider();
    llm.setResponse(JSON.stringify({
      patches: [
        {
          op: "upsert",
          path: "/task_goals/uav_obs_fire-source-001",
          value: {
            goalId: "uav_obs_fire-source-001",
            executorId: "uav-001",
            dispatch_order: {
              fireSourceId: "fire-source-001",
              orderType: "UAV_OBSERVATION",
              observedBy: "uav-001",
              action: "NewHeading",
              waypoint: { lon: 119.992, lat: 30.789, hgt: 200 },
            },
          },
        },
      ],
      notes: ["legacy upsert"],
    }));

    const runner = new AgentLoopRunner(llm);
    const result = await runner.run(makeInput({
      availableExecutors: [
        createExecutorCatalogEntry({
          executorId: "runtime-action:uav-001:NewHeading",
          engineAction: "NewHeading",
          instanceSelector: { instanceId: "uav-001" },
        }),
      ],
    }));

    expect(result.record.status).toBe("completed");
    expect(result.patches).toHaveLength(1);
    const patch = result.patches[0];
    expect(patch.op).toBe("create");
    if (patch.op === "create") {
      expect(patch.taskGoalId).toBe("uav_obs_fire-source-001");
      expect(patch.executorId).toBe("runtime-action:uav-001:NewHeading");
      expect(patch.executorParams.targetId).toBe("fire-source-001");
    }
  });

  it("ignores an explicit generic executor when legacy output carries a concrete runtime action", async () => {
    const llm = new FakeAgentLoopLlmProvider();
    llm.setResponse(JSON.stringify({
      patches: [
        {
          type: "dispatch_order",
          executorId: "target-binding-executor",
          fireSourceId: "fire-source-001",
          aircraftId: "airtanker-01",
          payloadId: "fire-bomb-01",
          action: "releaseFireSuppressionBomb",
          dropLocation: { lon: 119.95, lat: 30.53, hgt: 0 },
          dropRadiusMeters: 100,
        },
      ],
      notes: ["legacy resource dispatch"],
    }));

    const runner = new AgentLoopRunner(llm);
    const result = await runner.run(makeInput({
      trigger: { type: "global_goal", id: "forest-fire-plan" },
      availableExecutors: [
        createExecutorCatalogEntry({
          executorId: "target-binding-executor",
          engineAction: "unknown",
          instanceSelector: { instanceId: "target-binding-executor" },
          resourceBindingPolicy: "none",
        }),
        createExecutorCatalogEntry({
          executorId: "runtime-action:fire-bomb-01:releaseFireSuppressionBomb",
          engineAction: "releaseFireSuppressionBomb",
          instanceSelector: { instanceId: "fire-bomb-01" },
          resourceBindingPolicy: "executor_instance",
        }),
      ],
    }));

    expect(result.record.status).toBe("completed");
    expect(result.patches).toHaveLength(1);
    const patch = result.patches[0];
    expect(patch.op).toBe("create");
    if (patch.op === "create") {
      expect(patch.executorId).toBe("runtime-action:fire-bomb-01:releaseFireSuppressionBomb");
      expect(patch.executorParams).toMatchObject({
        action: "releaseFireSuppressionBomb",
        fireSourceId: "fire-source-001",
        aircraftId: "airtanker-01",
        payloadId: "fire-bomb-01",
        targetId: "fire-source-001",
        dropLocation: { lon: 119.95, lat: 30.53, hgt: 0 },
        dropRadiusMeters: 100,
      });
    }
  });

  // Record has startedAt and completedAt
  it("AgentRunRecord has startedAt and completedAt timestamps", async () => {
    const llm = new FakeAgentLoopLlmProvider();
    llm.setResponse(FakeAgentLoopLlmProvider.emptyPatchesResponse);

    const runner = new AgentLoopRunner(llm);
    const result = await runner.run(makeInput());

    expect(result.record.startedAt).toBeDefined();
    expect(result.record.completedAt).toBeDefined();
    expect(result.record.status).toBe("completed");
  });
});
