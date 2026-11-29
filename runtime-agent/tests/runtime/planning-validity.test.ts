import { describe, expect, it } from "vitest";

import {
  buildPlanningCandidateSet,
  compilePlanProposal,
} from "../../src/runtime/planning-validity.js";
import {
  createAgentContract,
  createExecutorCatalogEntry,
  createTaskGoal,
} from "../helpers/taskgoal-fakes.js";

function strikeExecutor(instanceId: string) {
  return createExecutorCatalogEntry({
    executorId: `exec.agent.${instanceId}.wTWpSCUl`,
    engineAction: "wTWpSCUl",
    agentInstanceId: instanceId,
    instanceSelector: { instanceId },
    resourceBindingPolicy: "executor_instance",
    paramSchema: {
      type: "object",
      required: ["targetId"],
      properties: { targetId: { type: "string" } },
    },
  });
}

function semanticStrikeExecutor(instanceId: string, instanceLabel: string, agentType: string) {
  const executor = strikeExecutor(instanceId);
  executor.agentType = agentType;
  executor.description = instanceLabel;
  executor.instanceSelector = { instanceId, instanceLabel };
  return executor;
}

describe("planning validity boundary", () => {
  it("ranks anti-radiation weapons first for radar targets and exposes assignment semantics", () => {
    const candidates = buildPlanningCandidateSet({
      worldStateSummary: {
        platforms: [
          { agentId: "weapon-lt2", position: { lon: 120.1, lat: 25.1 } },
          { agentId: "weapon-ft7", position: { lon: 120.1, lat: 25.1 } },
          { agentId: "weapon-yj91", position: { lon: 120.2, lat: 25.2 } },
        ],
        tracks: [{
          trackId: "track-radar",
          targetId: "radar-01",
          targetRole: "fire_control_radar",
          location: { lon: 121, lat: 25 },
          identityStatus: "resolved",
          affiliation: "opposing",
          discoveryStatus: "stable",
          confirmed: true,
        }],
      },
      visibleTaskGoals: [],
      availableExecutors: [
        semanticStrikeExecutor("weapon-lt2", "RED;WEAPON;PRECISION_BOMB;LT2", "LT2"),
        semanticStrikeExecutor("weapon-ft7", "RED;WEAPON;FT7B;AUTONOMOUS_ATTACK", "FT7B"),
        semanticStrikeExecutor("weapon-yj91", "RED;WEAPON;ANTI_RADIATION;YJ91", "YJ91"),
      ],
      worldSnapshotHash: "snapshot-radar-assignment",
      graphRevision: 0,
      executorCatalogVersion: "catalog-radar-assignment",
    });

    expect(candidates.executors.map((option) => option.executorInstanceId)).toEqual([
      "weapon-yj91",
      "weapon-lt2",
      "weapon-ft7",
    ]);
    expect(candidates.executors[0]).toMatchObject({
      executorLabel: "RED;WEAPON;ANTI_RADIATION;YJ91",
      agentType: "YJ91",
      executorRole: "anti_radiation",
      compatibilityScore: 100,
    });
  });

  it("does not offer a pure anti-radiation executor for an airfield fixed target", () => {
    const candidates = buildPlanningCandidateSet({
      worldStateSummary: { tracks: [{
        trackId: "track-airfield",
        targetId: "airfield-01",
        targetRole: "airfield_fixed_target",
        identityStatus: "resolved",
        affiliation: "opposing",
        discoveryStatus: "stable",
        confirmed: true,
      }] },
      visibleTaskGoals: [],
      availableExecutors: [
        semanticStrikeExecutor("weapon-yj91", "ANTI_RADIATION YJ91", "YJ91"),
        semanticStrikeExecutor("weapon-lt2", "PRECISION_BOMB LT2", "LT2"),
      ],
      worldSnapshotHash: "snapshot-airfield-assignment",
      graphRevision: 0,
      executorCatalogVersion: "catalog-airfield-assignment",
    });

    expect(candidates.executors.map((option) => option.executorInstanceId)).toEqual(["weapon-lt2"]);
  });

  it("lets terminal evidence dominate a stale confirmed track", () => {
    const candidates = buildPlanningCandidateSet({
      worldStateSummary: {
        tracks: [{
          trackId: "track-798",
          targetId: "798",
          targetAliases: ["blue-radar-798"],
          targetRole: "fire_control_radar",
          identityStatus: "resolved",
          affiliation: "opposing",
          discoveryStatus: "stable",
          confirmed: true,
        }, {
          trackId: "track-744",
          targetId: "744",
          targetRole: "long_range_launcher",
          identityStatus: "resolved",
          affiliation: "opposing",
          discoveryStatus: "stable",
          confirmed: true,
        }],
        terminalTargets: [{
          targetId: "blue-radar-798",
          canonicalTargetId: "798",
          effectState: "destroyed",
        }],
      },
      visibleTaskGoals: [],
      availableExecutors: [strikeExecutor("weapon-1")],
      worldSnapshotHash: "snapshot-1",
      graphRevision: 7,
      executorCatalogVersion: "catalog-1",
    });

    expect(candidates.targets.find((target) => target.targetId === "798")?.planningState)
      .toBe("already_satisfied");
    expect(candidates.targets.find((target) => target.targetId === "744")?.planningState)
      .toBe("eligible");
    expect(candidates.executors.every((option) => option.targetCandidateId === "target:744"))
      .toBe(true);
  });

  it("does not let stale terminal rows override an explicit current target", () => {
    const candidates = buildPlanningCandidateSet({
      worldStateSummary: {
        currentTargets: [{
          targetId: "target-returned", targetRole: "long_range_launcher",
          identityStatus: "resolved", affiliation: "opposing",
          discoveryStatus: "stable", confirmed: true, lastUpdateTick: 20,
        }],
        terminalTargets: [{
          targetId: "target-returned", effectState: "destroyed", lastUpdateTick: 10,
        }],
      },
      visibleTaskGoals: [],
      availableExecutors: [strikeExecutor("weapon-current")],
      worldSnapshotHash: "snapshot-current-authoritative",
      graphRevision: 0,
      executorCatalogVersion: "catalog-current-authoritative",
    });

    expect(candidates.targets).toHaveLength(1);
    expect(candidates.targets[0]).toMatchObject({
      targetId: "target-returned",
      planningState: "eligible",
    });
    expect(candidates.executors).toHaveLength(1);
  });

  it("merges target and track records that share an authoritative canonical id", () => {
    const candidates = buildPlanningCandidateSet({
      worldStateSummary: {
        targets: [{
          targetId: "engine-target-21",
          canonicalTargetId: "semantic-target-21",
          targetRole: "short_range_air_defense",
          identityStatus: "resolved",
          affiliation: "opposing",
          discoveryStatus: "stable",
          confirmed: true,
          lastUpdateTick: 20,
        }],
        tracks: [{
          targetId: "semantic-target-21",
          canonicalTargetId: "semantic-target-21",
          trackId: "track-21",
          sourceAgentId: "tower-1",
          identityStatus: "resolved",
          affiliation: "opposing",
          discoveryStatus: "stable",
          confirmed: true,
          lastUpdateTick: 21,
        }],
      },
      visibleTaskGoals: [],
      availableExecutors: [strikeExecutor("weapon-21")],
      worldSnapshotHash: "snapshot-alias",
      graphRevision: 0,
      executorCatalogVersion: "catalog-alias",
    });

    expect(candidates.targets).toHaveLength(1);
    expect(candidates.targets[0]).toMatchObject({
      targetId: "engine-target-21",
      planningState: "eligible",
      trackId: "track-21",
      sourceAgentId: "tower-1",
      targetRole: "short_range_air_defense",
    });
  });

  it("does not share retry lineage across same-type targets with polluted aliases", () => {
    const failed = createTaskGoal({
      taskGoalId: "strike-m167-844-a3",
      state: "replan_required",
      attemptNo: 3,
      executorId: "exec.agent.weapon-used.wTWpSCUl",
      executorParams: { targetId: "844" },
      preconditions: { targetId: "844" },
      successCriteria: { targetId: "844" },
    });
    const sharedAliases = ["scenario2_blue_m167_vulcan", "AGENTKEY_SHARED_M167"];
    const candidates = buildPlanningCandidateSet({
      worldStateSummary: { tracks: [{
        targetId: "844", canonicalTargetId: "844", targetAliases: sharedAliases,
        targetRole: "short_range_air_defense", identityStatus: "resolved",
        affiliation: "opposing", discoveryStatus: "stable", confirmed: true,
      }, {
        targetId: "829", canonicalTargetId: "829", targetAliases: sharedAliases,
        targetRole: "short_range_air_defense", identityStatus: "resolved",
        affiliation: "opposing", discoveryStatus: "stable", confirmed: true,
      }] },
      visibleTaskGoals: [failed],
      availableExecutors: [strikeExecutor("weapon-fresh")],
      worldSnapshotHash: "snapshot-same-type",
      graphRevision: 3,
      executorCatalogVersion: "catalog-same-type",
      maxAttempts: 3,
    });

    expect(candidates.targets).toHaveLength(2);
    expect(candidates.targets.find((target) => target.targetId === "844")).toMatchObject({
      planningState: "recovery_required",
      recoveryFromTaskGoalId: failed.taskGoalId,
      previousAttemptCount: 3,
    });
    expect(candidates.targets.find((target) => target.targetId === "829")).toMatchObject({
      planningState: "eligible",
      previousAttemptCount: 0,
    });

    const freshTarget = candidates.targets.find((target) => target.targetId === "829")!;
    const freshExecutor = candidates.executors.find((option) =>
      option.targetCandidateId === freshTarget.candidateId
    )!;
    const freshPlan = compilePlanProposal({
      proposal: {
        decision: "create_batch", executionMode: "parallel", maxConcurrency: 1,
        completionPolicy: "all", deferredTargets: [],
        assignments: [{
          targetCandidateId: freshTarget.candidateId,
          executorCandidateId: freshExecutor.candidateId,
          priority: 70,
          reason: "independent same-type target",
        }],
      },
      candidates,
      agent: createAgentContract(),
      agentRunId: "run-independent-same-type",
      globalGoalId: "mission-red",
    });
    expect(freshPlan.patches[1]).not.toHaveProperty("supersedesTaskGoalId");
  });

  it("compiles semantic assignments into a sealed complete batch owned by runtime", () => {
    const executor = strikeExecutor("weapon-2");
    const candidates = buildPlanningCandidateSet({
      worldStateSummary: { tracks: [{
        trackId: "track-744",
        targetId: "744",
        targetRole: "long_range_launcher",
        sourceAgentId: "red-tower",
        identityStatus: "resolved",
        affiliation: "opposing",
        discoveryStatus: "stable",
        confirmed: true,
      }] },
      visibleTaskGoals: [],
      availableExecutors: [executor],
      worldSnapshotHash: "snapshot-2",
      graphRevision: 3,
      executorCatalogVersion: "catalog-2",
    });
    const compiled = compilePlanProposal({
      proposal: {
        decision: "create_batch",
        objective: "清除剩余远程防空目标",
        executionMode: "parallel",
        maxConcurrency: 2,
        completionPolicy: "all",
        assignments: [{
          targetCandidateId: "target:744",
          executorCandidateId: candidates.executors[0].candidateId,
          priority: 80,
          reason: "当前最近且有独占执行器",
        }],
        deferredTargets: [],
      },
      candidates,
      agent: createAgentContract({ agentId: "red-execution-operator" }),
      agentRunId: "run-plan-1",
      globalGoalId: "mission-red",
    });

    expect(compiled.patches).toHaveLength(2);
    expect(compiled.patches[0]).toMatchObject({
      op: "create",
      kind: "milestone",
      decompositionStatus: "sealed",
      completionPolicy: "all",
    });
    expect(compiled.patches[1]).toMatchObject({
      op: "create",
      kind: "action",
      executorId: executor.executorId,
      executorParams: { targetId: "744" },
      preconditions: { targetId: "744", confirmedTrackId: "track-744" },
    });
    if (compiled.patches[0].op !== "create" || compiled.patches[1].op !== "create") return;
    expect(compiled.patches[1].parentTaskGoalId).toBe(compiled.patches[0].taskGoalId);
    expect(compiled.patches[0].successCriteria.targetManifest).toEqual([
      expect.objectContaining({ targetId: "744", actionTaskGoalId: compiled.patches[1].taskGoalId }),
    ]);
  });

  it("preserves executor outcome criteria and refuses premature goal completion", () => {
    const executor = strikeExecutor("weapon-contract");
    executor.contract = {
      successCriteria: {
        acceptedTargetEffects: ["mission_kill"],
        timeoutMs: 45_000,
      },
    } as unknown as NonNullable<typeof executor.contract>;
    const candidates = buildPlanningCandidateSet({
      worldStateSummary: { tracks: [{
        trackId: "track-generic",
        targetId: "target-generic",
        targetRole: "mobile_command_post",
        identityStatus: "resolved",
        affiliation: "opposing",
        discoveryStatus: "stable",
        confirmed: true,
      }] },
      visibleTaskGoals: [],
      availableExecutors: [executor],
      worldSnapshotHash: "snapshot-contract",
      graphRevision: 0,
      executorCatalogVersion: "catalog-contract",
    });

    expect(() => compilePlanProposal({
      proposal: {
        decision: "goal_satisfied", executionMode: "parallel", maxConcurrency: 1,
        completionPolicy: "all", assignments: [], deferredTargets: [], reason: "误判已完成",
      },
      candidates,
      agent: createAgentContract(),
      agentRunId: "run-premature-completion",
      globalGoalId: "mission-red",
    })).toThrow("planning_goal_satisfied_conflicts_with_unresolved_targets");

    const compiled = compilePlanProposal({
      proposal: {
        decision: "create_batch", executionMode: "parallel", maxConcurrency: 1,
        completionPolicy: "all", deferredTargets: [],
        assignments: [{
          targetCandidateId: candidates.targets[0].candidateId,
          executorCandidateId: candidates.executors[0].candidateId,
          priority: 70,
          reason: "合同允许对该已确认目标执行",
        }],
      },
      candidates,
      agent: createAgentContract(),
      agentRunId: "run-contract",
      globalGoalId: "mission-red",
    });
    expect(compiled.patches[1]).toMatchObject({
      successCriteria: {
        targetId: "target-generic",
        targetRole: "mobile_command_post",
        acceptedTargetEffects: ["mission_kill"],
        timeoutMs: 45_000,
      },
    });
  });

  it("starts a materially revised recovery branch at attempt one", () => {
    const failed = createTaskGoal({
      taskGoalId: "strike-744-attempt-3",
      state: "replan_required",
      attemptNo: 3,
      executorId: "exec.agent.weapon-1.wTWpSCUl",
      executorParams: { targetId: "744" },
      preconditions: { targetId: "744" },
      successCriteria: { targetId: "744" },
    });
    const candidates = buildPlanningCandidateSet({
      worldStateSummary: { tracks: [{
        trackId: "track-744", targetId: "744", targetRole: "long_range_launcher",
        identityStatus: "resolved", affiliation: "opposing", discoveryStatus: "stable", confirmed: true,
      }] },
      visibleTaskGoals: [failed],
      availableExecutors: [strikeExecutor("weapon-1"), strikeExecutor("weapon-2")],
      worldSnapshotHash: "snapshot-3",
      graphRevision: 9,
      executorCatalogVersion: "catalog-3",
    });
    expect(candidates.targets[0].planningState).toBe("recovery_required");
    expect(candidates.executors.map((option) => option.executorInstanceId)).toEqual(["weapon-2"]);
    const compiled = compilePlanProposal({
      proposal: {
        decision: "create_batch", executionMode: "parallel", maxConcurrency: 1,
        completionPolicy: "all", deferredTargets: [],
        assignments: [{ targetCandidateId: "target:744", executorCandidateId: candidates.executors[0].candidateId, priority: 90, reason: "切换执行器" }],
      },
      candidates,
      agent: createAgentContract(),
      agentRunId: "run-recovery",
      globalGoalId: "mission-red",
    });
    expect(compiled.patches[1]).toMatchObject({
      supersedesTaskGoalId: failed.taskGoalId,
      attemptNo: 1,
      executorId: "exec.agent.weapon-2.wTWpSCUl",
    });
  });

  it("rejects a recovery plan that creates unrelated work but omits the failed branch", () => {
    const failed = createTaskGoal({
      taskGoalId: "strike-required-a3",
      state: "replan_required",
      attemptNo: 3,
      executorId: "exec.agent.weapon-used.wTWpSCUl",
      executorParams: { targetId: "target-required" },
      preconditions: { targetId: "target-required" },
      successCriteria: { targetId: "target-required" },
    });
    const candidates = buildPlanningCandidateSet({
      worldStateSummary: { tracks: [{
        targetId: "target-required", targetRole: "long_range_launcher",
        identityStatus: "resolved", affiliation: "opposing", discoveryStatus: "stable", confirmed: true,
      }, {
        targetId: "target-unrelated", targetRole: "short_range_air_defense",
        identityStatus: "resolved", affiliation: "opposing", discoveryStatus: "stable", confirmed: true,
      }] },
      visibleTaskGoals: [failed],
      availableExecutors: [strikeExecutor("weapon-fresh")],
      worldSnapshotHash: "snapshot-required-recovery",
      graphRevision: 5,
      executorCatalogVersion: "catalog-required-recovery",
      maxAttempts: 3,
      requiredRecoveryTaskGoalIds: [failed.taskGoalId],
    });
    const unrelatedTarget = candidates.targets.find((target) => target.targetId === "target-unrelated")!;
    const unrelatedExecutor = candidates.executors.find((executor) =>
      executor.targetCandidateId === unrelatedTarget.candidateId
    )!;

    expect(() => compilePlanProposal({
      proposal: {
        decision: "create_batch", executionMode: "parallel", maxConcurrency: 1,
        completionPolicy: "all", deferredTargets: [],
        assignments: [{
          targetCandidateId: unrelatedTarget.candidateId,
          executorCandidateId: unrelatedExecutor.candidateId,
          priority: 80,
          reason: "unrelated target only",
        }],
      },
      candidates,
      agent: createAgentContract(),
      agentRunId: "run-omitted-recovery",
      globalGoalId: "mission-red",
    })).toThrow(`planning_required_recovery_target_omitted:${failed.taskGoalId}`);
  });

  it("rejects wait_for_event when a failed branch already has a compatible executor", () => {
    const failed = createTaskGoal({
      taskGoalId: "strike-executable-a3",
      state: "replan_required",
      attemptNo: 3,
      executorId: "exec.agent.weapon-used.wTWpSCUl",
      executorParams: { targetId: "target-executable" },
      preconditions: { targetId: "target-executable" },
      successCriteria: { targetId: "target-executable" },
    });
    const candidates = buildPlanningCandidateSet({
      worldStateSummary: { tracks: [{
        targetId: "target-executable", targetRole: "long_range_launcher",
        identityStatus: "resolved", affiliation: "opposing", discoveryStatus: "stable", confirmed: true,
      }] },
      visibleTaskGoals: [failed],
      availableExecutors: [strikeExecutor("weapon-fresh")],
      worldSnapshotHash: "snapshot-executable-recovery",
      graphRevision: 6,
      executorCatalogVersion: "catalog-executable-recovery",
      maxAttempts: 3,
      requiredRecoveryTaskGoalIds: [failed.taskGoalId],
    });

    expect(() => compilePlanProposal({
      proposal: {
        decision: "wait_for_event", executionMode: "parallel", maxConcurrency: 1,
        completionPolicy: "all", assignments: [], deferredTargets: [],
        waitFor: "executor_available", reason: "wait",
      },
      candidates,
      agent: createAgentContract(),
      agentRunId: "run-invalid-wait",
      globalGoalId: "mission-red",
    })).toThrow(`planning_recovery_wait_with_available_executor:${failed.taskGoalId}`);
  });

  it("rejects wait_for_event when an ordinary current target has a compatible executor", () => {
    const candidates = buildPlanningCandidateSet({
      worldStateSummary: { currentTargets: [{
        targetId: "target-ready", targetRole: "short_range_air_defense",
        identityStatus: "resolved", affiliation: "opposing",
        discoveryStatus: "stable", confirmed: true,
      }] },
      visibleTaskGoals: [],
      availableExecutors: [strikeExecutor("weapon-ready")],
      worldSnapshotHash: "snapshot-ready",
      graphRevision: 0,
      executorCatalogVersion: "catalog-ready",
    });

    expect(candidates.diagnostics).toMatchObject({
      executorOptionCount: 1,
      uniqueExecutorResourceCount: 1,
    });
    expect(() => compilePlanProposal({
      proposal: {
        decision: "wait_for_event", executionMode: "parallel", maxConcurrency: 1,
        completionPolicy: "all", assignments: [], deferredTargets: [],
        waitFor: "world_state_change", reason: "wait",
      },
      candidates,
      agent: createAgentContract(),
      agentRunId: "run-invalid-ordinary-wait",
      globalGoalId: "mission-red",
    })).toThrow("planning_wait_with_available_executor:target-ready");
  });

  it("keeps a required recovery branch addressable after a newer branch supersedes it", () => {
    const required = createTaskGoal({
      taskGoalId: "strike-required-old",
      state: "replan_required",
      attemptNo: 3,
      executorId: "exec.agent.weapon-old.wTWpSCUl",
      executorParams: { targetId: "target-lineage" },
    });
    const newer = createTaskGoal({
      taskGoalId: "strike-required-newer",
      state: "replan_required",
      attemptNo: 4,
      supersedesTaskGoalId: required.taskGoalId,
      executorId: "exec.agent.weapon-newer.wTWpSCUl",
      executorParams: { targetId: "target-lineage" },
    });
    const candidates = buildPlanningCandidateSet({
      worldStateSummary: { currentTargets: [{
        targetId: "target-lineage", targetRole: "long_range_launcher",
        identityStatus: "resolved", affiliation: "opposing",
        discoveryStatus: "stable", confirmed: true,
      }] },
      visibleTaskGoals: [required, newer],
      availableExecutors: [strikeExecutor("weapon-fresh-lineage")],
      worldSnapshotHash: "snapshot-lineage",
      graphRevision: 8,
      executorCatalogVersion: "catalog-lineage",
      maxAttempts: 3,
      requiredRecoveryTaskGoalIds: [required.taskGoalId],
    });
    const target = candidates.targets[0]!;
    const executor = candidates.executors[0]!;
    expect(target).toMatchObject({
      planningState: "recovery_required",
      recoveryFromTaskGoalId: required.taskGoalId,
    });

    const compiled = compilePlanProposal({
      proposal: {
        decision: "create_batch", objective: "recover lineage", executionMode: "parallel",
        maxConcurrency: 1, completionPolicy: "all", deferredTargets: [],
        assignments: [{
          targetCandidateId: target.candidateId,
          executorCandidateId: executor.candidateId,
          priority: 80,
          reason: "retry with a fresh physical resource",
        }],
      },
      candidates,
      agent: createAgentContract(),
      agentRunId: "run-lineage-recovery",
      globalGoalId: "mission-red",
    });
    expect(compiled.patches.find((entry) => entry.op === "create" && entry.kind === "action"))
      .toMatchObject({ supersedesTaskGoalId: required.taskGoalId });
  });

  it("hides a deferred recovery branch from unrelated planning candidate sets", () => {
    const failed = createTaskGoal({
      taskGoalId: "strike-deferred-a3",
      state: "replan_required",
      attemptNo: 3,
      executorId: "exec.agent.weapon-used.wTWpSCUl",
      executorParams: { targetId: "target-deferred" },
    });
    const candidates = buildPlanningCandidateSet({
      worldStateSummary: { tracks: [{
        targetId: "target-deferred", targetRole: "long_range_launcher",
        identityStatus: "resolved", affiliation: "opposing", discoveryStatus: "stable", confirmed: true,
      }] },
      visibleTaskGoals: [failed],
      availableExecutors: [strikeExecutor("weapon-fresh")],
      worldSnapshotHash: "snapshot-deferred",
      graphRevision: 7,
      executorCatalogVersion: "catalog-deferred",
      maxAttempts: 3,
      deferredRecoveryTaskGoalIds: [failed.taskGoalId],
    });

    expect(candidates.targets[0]).toMatchObject({
      planningState: "ineligible",
      reasonCode: "recovery_waiting_event",
    });
    expect(candidates.executors).toEqual([]);
  });

  it("withholds strike candidates until the suppression stage gate succeeds", () => {
    const candidates = buildPlanningCandidateSet({
      worldStateSummary: { tracks: [{
        targetId: "radar-9", targetRole: "fire_control_radar", identityStatus: "resolved",
        affiliation: "opposing", discoveryStatus: "stable", confirmed: true,
      }] },
      visibleTaskGoals: [createTaskGoal({
        taskGoalId: "suppression-window",
        kind: "milestone",
        contribution: "suppression_window",
        state: "validating",
        executorId: "",
        successCriteria: {
          stageGate: { type: "target_effect", targetId: "radar-9", acceptedEffects: ["scan_inactive"] },
        },
      })],
      availableExecutors: [strikeExecutor("weapon-9")],
      worldSnapshotHash: "snapshot-gated",
      graphRevision: 2,
      executorCatalogVersion: "catalog-gated",
    });
    expect(candidates.targets[0]).toMatchObject({
      planningState: "ineligible",
      reasonCode: "stage_gate_pending",
    });
    expect(candidates.executors).toEqual([]);
    expect(candidates.diagnostics.stageGateBlockedCount).toBe(1);
  });

  it("does not expose an executor whose required parameters cannot be bound", () => {
    const incomplete = strikeExecutor("weapon-10");
    incomplete.paramSchema = {
      type: "object",
      required: ["targetId", "weaponPackage"],
      properties: { targetId: { type: "string" }, weaponPackage: { type: "string" } },
    };
    const candidates = buildPlanningCandidateSet({
      worldStateSummary: { tracks: [{
        targetId: "target-10", targetRole: "short_range_air_defense", identityStatus: "resolved",
        affiliation: "opposing", discoveryStatus: "stable", confirmed: true,
      }] },
      visibleTaskGoals: [],
      availableExecutors: [incomplete],
      worldSnapshotHash: "snapshot-params",
      graphRevision: 0,
      executorCatalogVersion: "catalog-params",
    });
    expect(candidates.targets[0].planningState).toBe("eligible");
    expect(candidates.executors).toEqual([]);
  });

  it("does not offer an already consumed one-shot executor to a later batch", () => {
    const spent = strikeExecutor("weapon-spent");
    spent.invocationKind = "one_shot";
    const fresh = strikeExecutor("weapon-fresh");
    fresh.invocationKind = "one_shot";
    const candidates = buildPlanningCandidateSet({
      worldStateSummary: { tracks: [{
        targetId: "target-next", targetRole: "short_range_air_defense",
        identityStatus: "resolved", affiliation: "opposing",
        discoveryStatus: "stable", confirmed: true,
      }] },
      visibleTaskGoals: [createTaskGoal({
        taskGoalId: "strike-previous",
        kind: "action",
        state: "succeeded",
        executorId: spent.executorId,
        executorParams: { targetId: "target-previous" },
      })],
      availableExecutors: [spent, fresh],
      worldSnapshotHash: "snapshot-one-shot-consumed",
      graphRevision: 4,
      executorCatalogVersion: "catalog-one-shot-consumed",
    });

    expect(candidates.executors.map((candidate) => candidate.executorId)).toEqual([
      fresh.executorId,
    ]);
  });

  it("keeps deterministic retries out of model planning and applies identity checks before recovery", () => {
    const failed = createTaskGoal({
      taskGoalId: "strike-11-attempt-2",
      state: "replan_required",
      attemptNo: 2,
      executorId: "exec.agent.weapon-11.wTWpSCUl",
      executorParams: { targetId: "target-11" },
    });
    const base = {
      visibleTaskGoals: [failed],
      availableExecutors: [strikeExecutor("weapon-12")],
      worldSnapshotHash: "snapshot-retry-limit",
      graphRevision: 2,
      executorCatalogVersion: "catalog-retry-limit",
    };
    const pending = buildPlanningCandidateSet({
      ...base,
      maxAttempts: 3,
      worldStateSummary: { tracks: [{
        targetId: "target-11", identityStatus: "resolved", affiliation: "opposing",
        discoveryStatus: "stable", confirmed: true,
      }] },
    });
    expect(pending.targets[0]).toMatchObject({
      planningState: "ineligible",
      reasonCode: "deterministic_replan_pending",
    });
    expect(pending.executors).toEqual([]);

    const exhausted = buildPlanningCandidateSet({
      ...base,
      maxAttempts: 2,
      worldStateSummary: { tracks: [{
        targetId: "target-11", identityStatus: "resolved", affiliation: "opposing",
        discoveryStatus: "stable", confirmed: true,
      }] },
    });
    expect(exhausted.targets[0].planningState).toBe("recovery_required");

    const friendly = buildPlanningCandidateSet({
      ...base,
      maxAttempts: 2,
      worldStateSummary: { tracks: [{
        targetId: "target-11", identityStatus: "resolved", affiliation: "friendly",
        discoveryStatus: "stable", confirmed: true,
      }] },
    });
    expect(friendly.targets[0]).toMatchObject({
      planningState: "ineligible",
      reasonCode: "friendly_target",
    });
  });
});
