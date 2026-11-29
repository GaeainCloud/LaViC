import { describe, expect, it, vi } from "vitest";
import { FactionRegistry } from "../../src/runtime/faction-registry.js";
import { projectFactionView } from "../../src/runtime/faction-view-projector.js";
import { PreTaskTrackFusionLedger } from "../../src/runtime/pre-task-track-fusion.js";
import { MissionGoalStore, MissionEvaluator } from "../../src/runtime/mission-goal.js";
import { TaskGoalGraph } from "../../src/runtime/task-goal-graph.js";
import { BattleRuntimeManager } from "../../src/runtime/battle-runtime.js";
import { guardFactionCommand } from "../../src/control-plane/v1-dispatch-guard.js";
import { FakeAgentLoopLlmProvider } from "../helpers/taskgoal-fakes.js";
import { definitions, scope, criterion, mission, snapshot, patch, contract, battleInput, gateway } from "../helpers/faction-fakes.js";

function registry() { const r = new FactionRegistry(definitions); r.refresh(snapshot().platforms); return r; }
function graphBatch(graph: TaskGoalGraph, patches: ReturnType<typeof patch>[], overrides = {}) {
  graph.applyBatch({ patches, scope, missionGoalId: "mission", expectedRevision: graph.revision(), tickId: 1, maxDepth: 6, maxActiveGoals: 10, validate() {}, ...overrides });
}

describe("faction registry and views", () => {
  it("uses explicit campSig/iff mapping and rejects ambiguous ownership", () => {
    expect(() => new FactionRegistry([{ ...definitions[0], engineIffCodes: ["B"] }, definitions[1]])).toThrow("FACTION_MAPPING_UNRESOLVED");
    const r = registry(); expect(r.owner("r1")).toBe("camp-r");
    expect(() => r.assertOwned("camp-r", ["b1"])).toThrow("CROSS_FACTION_CONTROL_DENIED");
    r.refresh([{ agentId: "r1", iffcode: "B" }]); expect(r.owner("r1")).toBeUndefined();
    r.refresh(snapshot().platforms); expect(r.owner("r1")).toBeUndefined();
  });
  it("quarantines duplicate IDs and conflicting camp fields", () => {
    const r = registry(); r.refresh([...snapshot().platforms, { agentId: "r1", iffcode: "R" }]);
    expect(r.owner("r1")).toBeUndefined();
    r.refresh([{ agentId: "b1", iffcode: "B", campSig: "camp-r" }]); expect(r.owner("b1")).toBeUndefined();
  });
  it("treats two automatically discovered V1 camps as opposing when relations are omitted", () => {
    const r = new FactionRegistry(definitions.map(definition => ({ ...definition, relations: {} })));
    expect(r.relation("camp-r", "camp-b")).toBe("hostile");
    expect(r.relation("camp-r", "camp-r")).toBe("friendly");
  });
  it("filters before prompting and hides opponent changes from the view hash", () => {
    const r = registry(); const raw = snapshot(); raw.platforms[0].hiddenNestedTruth = raw.platforms[1];
    raw.targets.push({
      targetId: "r1", sourceAgentId: "r1", identityStatus: "resolved",
      targetName: "Friendly FT-7", position: { lon: 2, lat: 2 },
    });
    raw.tracks.push({ trackId: "friendly-track", targetId: "r1", sourceAgentId: "r1" });
    raw.recentEvents.push({
      eventId: "friendly-update", type: "target_updated", targetId: "r1",
      sourceAgentId: "r1", identityStatus: "resolved",
    });
    Object.assign(raw.targets[0], {
      ewSuppressed: true,
      radarScanState: "sleep",
      suppressionSourceAgentId: "r1",
      effectState: "scan_inactive",
      effectSourceAgentId: "r1",
      effect: "scan_inactive",
    });
    const view = projectFactionView({ snapshot: raw, registry: r, factionId: "camp-r", battleRunId: "battle" });
    expect(view.platforms.map((p) => p.agentId)).toEqual(["r1"]);
    expect(view.targets.map((p) => p.targetId)).toEqual(["seen"]);
    expect(view.tracks).toEqual([]);
    expect(view.recentEvents).toEqual([]);
    expect(view.targets[0]).toMatchObject({
      ewSuppressed: true,
      radarScanState: "sleep",
      suppressionSourceAgentId: "r1",
      effectState: "scan_inactive",
      effectSourceAgentId: "r1",
      effect: "scan_inactive",
    });
    expect(JSON.stringify(view)).not.toMatch(/blue-secret|secretTruth|hiddenNestedTruth/);
    raw.platforms[1].status = "changed"; raw.tickTime++;
    expect(projectFactionView({ snapshot: raw, registry: r, factionId: "camp-r", battleRunId: "battle" }).snapshotHash).toBe(view.snapshotHash);
  });
  it("recovers an own-weapon terminal effect after both weapon and target leave active ownership", () => {
    const raw = snapshot();
    raw.platforms.push({
      agentId: "red-weapon-1",
      iffcode: "R",
      status: "removed",
      effectState: "destroyed",
    });
    raw.platforms[1].status = "removed";
    raw.platforms[1].effectState = "destroyed";
    raw.targets = [{
      targetId: "b1",
      sourceAgentId: "red-weapon-1",
      detectedBy: "red-weapon-1",
      targetRole: "fire_control_radar",
      identityStatus: "resolved",
      discoveryStatus: "terminal",
      effectState: "destroyed",
      effectSourceAgentId: "red-weapon-1",
      engineStatus: "removed",
    }];
    raw.tracks = [];
    raw.recentEvents = [];
    const r = new FactionRegistry(definitions);
    r.refresh(raw.platforms);

    expect(r.owner("red-weapon-1")).toBeUndefined();
    expect(r.observedOwner("red-weapon-1")).toBe("camp-r");
    expect(r.observedOwner("b1")).toBe("camp-b");
    const redView = projectFactionView({ snapshot: raw, registry: r, factionId: "camp-r", battleRunId: "battle" });
    const blueView = projectFactionView({ snapshot: raw, registry: r, factionId: "camp-b", battleRunId: "battle" });
    expect(redView.targets).toEqual([expect.objectContaining({
      targetId: "b1",
      targetRole: "fire_control_radar",
      affiliation: "opposing",
      effectState: "destroyed",
    })]);
    expect(blueView.targets).toEqual([]);
  });
  it("confirms and removes own OODA discoveries after faction projection", () => {
    const r = registry();
    const raw = snapshot();
    const ledger = new PreTaskTrackFusionLedger({
      enabled: true, confirmationMode: "ooda_update", requireOpposingIff: false,
    });
    raw.recentEvents = [{
      eventId: "u1", type: "target_updated", sourceAgentId: "r1", targetId: "b1",
      simTime: 10, observedAt: 1000, eventSequence: 1, lastUpdateTick: 9,
      location: { lon: 120, lat: 30 }, targetIffcode: "B",
      targetName: "Blue M167", targetType: "scenario2_blue_m167_vulcan",
      targetRole: "short_range_air_defense", semanticTags: ["BLUE", "AAA"],
      identityStatus: "resolved", identitySource: "observed_instance_metadata",
    }];
    const view = projectFactionView({ snapshot: raw, registry: r, factionId: "camp-r", battleRunId: "battle" });
    expect(view.recentEvents[0]).not.toHaveProperty("targetIffcode");
    expect(view.recentEvents[0]).toHaveProperty("eventSequence", 1);
    expect(view.recentEvents[0]).toMatchObject({
      targetId: "b1", targetRole: "short_range_air_defense",
      identityStatus: "resolved", affiliation: "opposing", lastUpdateTick: 9,
    });
    expect(ledger.fuse(view, 1).tracks).toEqual([
      expect.objectContaining({ targetId: "b1", targetRole: "short_range_air_defense", affiliation: "opposing" }),
    ]);

    raw.recentEvents.push({
      eventId: "r1", type: "target_removed", sourceAgentId: "r1", targetId: "b1",
      simTime: 10, observedAt: 1000, eventSequence: 2,
    });
    const removedView = projectFactionView({ snapshot: raw, registry: r, factionId: "camp-r", battleRunId: "battle" });
    expect(ledger.fuse(removedView, 2).tracks).toEqual([]);
  });
});

describe("evidence-driven mission outcomes", () => {
  it("requires structured registered criteria and a real simulation clock", () => {
    const store = new MissionGoalStore(scope);
    expect(() => store.create({ ...mission, successCriteria: { ...criterion, metricId: "model.says.done" } as never })).toThrow("MISSION_CRITERIA_INCOMPLETE");
    store.create({ ...mission, successCriteria: { op: "maintain", condition: criterion, duration: { clock: "simulation", seconds: 5 } } });
    expect(() => store.activate("mission", false)).toThrow("EVIDENCE_UNAVAILABLE");
  });
  it("does not equate child completion or unknown facts with success; rechecks finalizing", () => {
    const store = new MissionGoalStore(scope); store.create(mission); store.activate("mission", false);
    const raw = snapshot(); const evidence = { snapshot: raw, nowMs: 1000, observedAtMs: 1000 };
    expect(store.evaluate("mission", evidence, false).state).toBe("active");
    raw.platforms = []; expect(store.evaluate("mission", evidence, false).state).toBe("blocked");
    raw.platforms = [{ agentId: "r1", status: "arrived" }];
    expect(store.evaluate("mission", evidence, false).state).toBe("finalizing");
    raw.platforms[0].status = "moving";
    expect(store.evaluate("mission", evidence, false).state).toBe("active");
    raw.platforms[0].status = "arrived";
    store.evaluate("mission", evidence, true); expect(store.evaluate("mission", evidence, true).state).toBe("finalizing");
    expect(store.evaluate("mission", evidence, false).state).toBe("succeeded");
  });
  it("prioritizes constraint failure and makes stale evidence unknown", () => {
    const evaluator = new MissionEvaluator(); const raw = snapshot(); raw.platforms[0].status = "arrived";
    expect(evaluator.evaluate(criterion, { snapshot: raw, nowMs: 6001, observedAtMs: 0 }, "x").result).toBe("unknown");
    const store = new MissionGoalStore(scope); store.create({ ...mission, constraints: [{ ...criterion, value: "moving" } as never] }); store.activate("mission", false);
    expect(store.evaluate("mission", { snapshot: raw, nowMs: 100, observedAtMs: 100 }, false).pendingOutcome).toBe("failed");
  });
  it("resets continuous evidence after an observation gap", () => {
    const evaluator = new MissionEvaluator(); const raw = snapshot(); raw.platforms[0].status = "arrived";
    const continuous = { op: "maintain" as const, condition: criterion, duration: { clock: "wall" as const, seconds: 10 } };
    const evaluate = (time: number) => evaluator.evaluate(continuous, { snapshot: raw, nowMs: time, observedAtMs: time }, "window").result;
    expect(evaluate(0)).toBe("not_satisfied");
    expect(evaluate(4000)).toBe("not_satisfied");
    expect(evaluate(12000)).toBe("not_satisfied");
    expect(evaluate(16000)).toBe("not_satisfied");
    expect(evaluate(20000)).toBe("not_satisfied");
    expect(evaluate(23000)).toBe("satisfied");
  });
  it("preserves continuous windows across recovery and never counts a paused simulation as progress", () => {
    const evaluator = new MissionEvaluator(); const raw = snapshot(); raw.platforms[0].status = "arrived";
    const continuous = { op: "maintain" as const, condition: criterion, duration: { clock: "simulation" as const, seconds: 5 } };
    const evidence = (wall: number, simulationTime: number) => ({ snapshot: raw, observedAtMs: wall, nowMs: wall, simulationTime });
    expect(evaluator.evaluate(continuous, evidence(0, 10), "sim").result).toBe("not_satisfied");
    expect(evaluator.evaluate(continuous, evidence(4000, 10), "sim").result).toBe("not_satisfied");
    const recovered = new MissionEvaluator(); recovered.restore(evaluator.exportState());
    expect(recovered.evaluate(continuous, evidence(4500, 14), "sim").result).toBe("not_satisfied");
    expect(recovered.evaluate(continuous, evidence(5000, 15), "sim").result).toBe("satisfied");
    expect(recovered.evaluate(continuous, evidence(5500, 2), "sim").result).toBe("not_satisfied");
  });
  it("enforces planning budgets and criterion revision CAS", () => {
    const store = new MissionGoalStore(scope); store.create({ ...mission, planningBudget: { maxPlanningRuns: 1 } }); store.activate("mission", false);
    store.reservePlanningRun("mission"); expect(() => store.reservePlanningRun("mission")).toThrow("PLANNING_BUDGET_EXHAUSTED");
    expect(() => store.revise("mission", 1, mission)).toThrow("MISSION_REVISION_CONFLICT");
    const current = store.get("mission"); expect(store.revise("mission", current.revision, mission)).toMatchObject({ state: "draft", criterionRevision: 2 });
  });
});

describe("atomic goal graph", () => {
  it("supports forward references and prevents partial writes on failure", () => {
    const graph = new TaskGoalGraph();
    graphBatch(graph, [patch("child", { parentTaskGoalId: "parent" }), patch("parent", { decompositionStatus: "open" })]);
    expect(graph.list()).toHaveLength(2); expect(graph.get("child")?.scope).toEqual(scope);
    const before = structuredClone(graph.list()); const rev = graph.revision();
    expect(() => graphBatch(graph, [patch("valid"), patch("wrong", { parentGlobalGoalId: "other" })])).toThrow();
    expect(graph.list()).toEqual(before); expect(graph.revision()).toBe(rev);
    expect(() => graphBatch(graph, [patch("rollback")], { validate() { throw new Error("contract denied"); } })).toThrow();
    expect(graph.get("rollback")).toBeUndefined();
  });
  it("rejects combined hierarchy/dependency cycles, closed parents and stale graphs", () => {
    const graph = new TaskGoalGraph();
    expect(() => graphBatch(graph, [patch("parent", { decompositionStatus: "open" }), patch("child", { parentTaskGoalId: "parent", dependsOn: ["parent"] })])).toThrow("cycle");
    expect(graph.list()).toHaveLength(0);
    graphBatch(graph, [patch("parent")]);
    expect(() => graphBatch(graph, [patch("child", { parentTaskGoalId: "parent" })])).toThrow("sealed");
    expect(() => graphBatch(graph, [patch("stale")], { expectedRevision: 0 })).toThrow("STALE_PLANNING_CONTEXT");
  });
  it("keeps parallel attempts in one branch and completes from the latest retry", () => {
    const graph = new TaskGoalGraph();
    const group = patch("clear-site", {
      completionPolicy: "all", executionMode: "parallel", maxConcurrency: 2,
      coordinationGroupId: "site-clearance", sourceAgentRunId: "run-parallel",
    });
    const first = patch("strike-a-1", {
      kind: "action", parentTaskGoalId: "clear-site", coordinationGroupId: "site-clearance",
      executorId: "weapon-1", executorParams: { targetId: "target-a" }, successCriteria: {}, decompositionStatus: undefined,
      sourceAgentRunId: "run-parallel", attemptNo: 1,
    });
    const second = patch("strike-b-1", {
      kind: "action", parentTaskGoalId: "clear-site", coordinationGroupId: "site-clearance",
      executorId: "weapon-2", executorParams: { targetId: "target-b" }, successCriteria: {}, decompositionStatus: undefined,
      sourceAgentRunId: "run-parallel", attemptNo: 1,
    });
    graphBatch(graph, [first, second, group]);
    expect(graph.get("strike-a-1")?.parentTaskGoalId).toBe("clear-site");
    expect(graph.milestoneAggregate("clear-site")).toMatchObject({ configured: true, satisfied: false });

    const cancel = graph.applyPatch({ patch: {
      op: "cancel", taskGoalId: "strike-a-1", expectedRevision: 0,
      sourceAgentRunId: "run-retry", reason: "first attempt failed",
    }, tickId: 2 });
    expect(cancel.ok).toBe(true);
    const retry = graph.applyPatch({ patch: patch("strike-a-2", {
      kind: "action", parentTaskGoalId: "clear-site", coordinationGroupId: "site-clearance",
      executorId: "weapon-3", executorParams: { targetId: "target-a" }, successCriteria: {}, decompositionStatus: undefined,
      sourceAgentRunId: "run-retry", supersedesTaskGoalId: "strike-a-1", attemptNo: 2,
    }), tickId: 3 });
    expect(retry.ok).toBe(true);
    expect(graph.applyPatch({ patch: patch("unexpected-new-target", {
      kind: "action", parentTaskGoalId: "clear-site", coordinationGroupId: "site-clearance",
      executorId: "weapon-4", successCriteria: {}, decompositionStatus: undefined,
      sourceAgentRunId: "another-run",
    }), tickId: 3 })).toMatchObject({ ok: false, code: "sealed_parent" });

    const succeed = (id: string) => {
      for (const to of ["validated", "dispatch_planned", "ready_to_dispatch", "waiting_engine_ack", "succeeded"] as const) {
        expect(graph.markState({ taskGoalId: id, to, tickId: 4, reason: "test" }).ok).toBe(true);
      }
    };
    succeed("strike-a-2");
    succeed("strike-b-1");
    expect(graph.milestoneAggregate("clear-site")).toMatchObject({
      configured: true, satisfied: true,
      latestChildIds: expect.arrayContaining(["strike-a-2", "strike-b-1"]),
    });
    graph.completeMilestone("clear-site", 5);
    expect(graph.get("clear-site")?.state).toBe("succeeded");
  });
});

describe("faction command admission", () => {
  it("checks bound actor and nested controlled references, including supervisor plans", () => {
    const r = registry(); const view = projectFactionView({ snapshot: snapshot(), registry: r, factionId: "camp-r", battleRunId: "battle" });
    const c = contract(); const command = { commandId: "cmd", executorId: c.executorId, agentId: "r1", params: {}, dryRun: true };
    const check = (overrides = {}) => guardFactionCommand({ scope, registry: r, view, contract: c, command, expectedOwnershipRevision: r.revision(), ...overrides });
    expect(check).not.toThrow();
    expect(() => check({ command: { ...command, agentId: "b1" } })).toThrow("CROSS_FACTION_CONTROL_DENIED");
    expect(() => check({ command: { ...command, params: { nested: { targetId: "b1" } } } })).toThrow("ENTITY_REFERENCE_UNCLASSIFIED");
    expect(() => check({
      contract: { ...c, entityReferences: [{ path: "targetId", kind: "observed_entity" }] },
      command: { ...command, params: { targetId: "seen" } },
    })).not.toThrow();
    expect(() => check({
      contract: { ...c, entityReferences: [{ path: "targetId", kind: "observed_entity" }] },
      command: { ...command, params: { targetId: "hidden" } },
    })).toThrow("ENTITY_NOT_VISIBLE");
    expect(() => check({
      contract: { ...c, actionKeyword: "wTWpSCUl", entityReferences: [] },
      command: { ...command, params: { targetId: "seen", LaunchWpk: "route0" } },
    })).not.toThrow();
    expect(() => check({
      contract: { ...c, actionKeyword: "wTWpSCUl", entityReferences: [] },
      command: { ...command, params: { targetId: "hidden", LaunchWpk: "route0" } },
    })).toThrow("ENTITY_NOT_VISIBLE");
    expect(() => check({
      contract: { ...c, actionKeyword: "wTWpSCUl", entityReferences: [] },
      command: { ...command, params: { targetId: "r1", LaunchWpk: "route0" } },
    })).toThrow("ENTITY_NOT_VISIBLE");
    expect(() => check({
      contract: { ...c, actionKeyword: "move", entityReferences: [] },
      command: { ...command, params: { targetId: "seen" } },
    })).toThrow("ENTITY_REFERENCE_UNCLASSIFIED");
    expect(() => check({ contract: { ...c, entityReferences: [{ path: "nested.actorId", kind: "controlled_resource" }] }, command: { ...command, params: { nested: { actorId: "b1" } } } })).toThrow("CROSS_FACTION_CONTROL_DENIED");
    expect(() => check({ expectedOwnershipRevision: "old" })).toThrow("OWNERSHIP_REVISION_CONFLICT");
  });
});

describe("battle planning lifecycle", () => {
  it("leaves an unbound opponent without agents or planning and keeps its view isolated", async () => {
    const cp = gateway(), provider = new FakeAgentLoopLlmProvider();
    provider.setResponse(JSON.stringify({ patches: [], notes: [] }));
    const manager = new BattleRuntimeManager(() => cp, provider);
    try {
      const battle = await manager.start({ ...battleInput(), agents: [battleInput().agents[0]] });
      const red = battle.faction("camp-r"), blue = battle.faction("camp-b");
      expect(blue.contracts).toEqual([]);
      expect(() => blue.createMission({ ...mission, missionGoalId: "blue-mission" })).toThrow("NO_PLANNING_AGENT");
      red.createMission(mission); red.activateMission("mission");
      await battle.tick(); await red.waitForPlanning();
      expect(provider.prompts).toHaveLength(1);
      expect(JSON.stringify(blue.state().snapshot)).not.toContain("r1");
      expect(JSON.stringify(red.state().snapshot)).not.toContain("blue-secret");
    } finally { await manager.close(); }
  });
  it("runs two faction planners with isolated graphs/catalogs and never dispatches in shadow", async () => {
    const cp = gateway(); const provider = new FakeAgentLoopLlmProvider();
    provider.setResponses([{ raw: JSON.stringify({ patches: [patch()], notes: [] }) }, { raw: JSON.stringify({ patches: [], notes: [] }) }]);
    const manager = new BattleRuntimeManager(() => cp, provider);
    try {
      const battle = await manager.start(battleInput());
      const red = battle.faction("camp-r"), blue = battle.faction("camp-b");
      red.createMission(mission); red.activateMission("mission");
      blue.createMission({ ...mission, successCriteria: { ...criterion, args: { instanceId: "b1", field: "status" } } as never }); blue.activateMission("mission");
      await battle.tick(); await Promise.all([red.waitForPlanning(), blue.waitForPlanning()]);
      expect(red.state().goals).toHaveLength(1); expect(blue.state().goals).toHaveLength(0);
      expect(red.state().executors.map((e) => e.executorId)).toEqual(["move-r1"]);
      expect(blue.state().executors.map((e) => e.executorId)).toEqual(["move-b1"]);
      expect(provider.prompts[0]).not.toContain("blue-secret"); expect(provider.prompts[0]).not.toContain("move-b1");
      expect(red.state().missions[0].state).toBe("active");
      expect(cp.dispatchBatch).not.toHaveBeenCalled(); expect(cp.submitAgentCommand).not.toHaveBeenCalled();
      await expect(manager.start(battleInput())).rejects.toThrow("ENGINE_BINDING_BUSY");
      cp.getSnapshot.mockImplementation(async () => { const s = snapshot(); s.platforms[0].status = "arrived"; return s; });
      await battle.tick(); await battle.tick();
      expect(red.state().missions[0].state).toBe("succeeded");
      expect(red.state().goals[0].state).toBe("succeeded");
    } finally { await manager.close(); }
  });
  it.each([
    ["owned action", { kind: "action", executorId: "move-r1", executorParams: { speed: 2 } }, true],
    ["opponent executor", { kind: "action", executorId: "move-b1", executorParams: { speed: 2 } }, false],
    ["forged scope", { scope: { factionId: "camp-b" } }, false],
    ["hidden control parameter", { kind: "action", executorId: "move-r1", executorParams: { speed: 2, targetId: "b1" } }, false],
  ])("admits or rejects %s atomically", async (_label, changes, admitted) => {
    const cp = gateway(); const provider = new FakeAgentLoopLlmProvider();
    provider.setResponse(JSON.stringify({ patches: [{ ...patch(), ...changes }], notes: [] }));
    const manager = new BattleRuntimeManager(() => cp, provider);
    try {
      const battle = await manager.start(battleInput()); const red = battle.faction("camp-r");
      red.createMission(mission); red.activateMission("mission"); await battle.tick(); await red.waitForPlanning();
      expect(red.state().goals).toHaveLength(admitted ? 1 : 0);
      expect(cp.submitAgentCommand).not.toHaveBeenCalled();
    } finally { await manager.close(); }
  });
  it("discards late plans after stop and gives restart a fresh battle ID", async () => {
    const cp = gateway(); let resolve!: (value: { raw: string }) => void;
    const provider = { generate: vi.fn(() => new Promise<{ raw: string }>((done) => { resolve = done; })) };
    const manager = new BattleRuntimeManager(() => cp, provider);
    const battle = await manager.start(battleInput()); const red = battle.faction("camp-r");
    red.createMission(mission); red.activateMission("mission"); await battle.tick();
    await battle.stop(); resolve({ raw: JSON.stringify({ patches: [patch()], notes: [] }) }); await red.waitForPlanning();
    expect(red.state().goals).toHaveLength(0); expect(cp.close).toHaveBeenCalled();
    const next = await manager.start(battleInput()); expect(next.battleRunId).not.toBe(battle.battleRunId);
    await manager.close();
  });
});
