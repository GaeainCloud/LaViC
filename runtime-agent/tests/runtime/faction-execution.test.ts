import { describe, it, expect, vi } from "vitest";
import { spawnSync } from "node:child_process";
import { mkdtempSync, rmSync, statSync } from "node:fs";
import { tmpdir } from "node:os";
import { join } from "node:path";
import { BattleRuntimeManager } from "../../src/runtime/battle-runtime.js";
import { RuntimeStateStore } from "../../src/runtime/runtime-state-store.js";
import { agentCommandStatusSchema, type AgentCommand } from "../../src/control-plane/agent-command.js";
import { FakeAgentLoopLlmProvider } from "../helpers/taskgoal-fakes.js";
import { battleInput, gateway, contract, mission, patch, snapshot } from "../helpers/faction-fakes.js";

function guardedGateway() {
  const cp = gateway(); let battleRunId = "", boot = "boot-1"; const world = snapshot();
  const epochs: Record<string, number> = {}; const records = new Map<string, AgentCommand>();
  let loseResponse = false, completed = false, completionReason = "done";
  const capabilities = () => ({ protocolVersion: 1 as const, factionGuard: true, atomicCommandReservation: true, persistentCommands: true,
    engineBootId: boot, battleRunId, recordSig: "record", battleValid: Boolean(battleRunId), simulationTime: 5, cancelSupported: false });
  const control = vi.fn(async (r: Record<string, unknown>): Promise<Record<string, unknown>> => {
    if (r.op === "bind") { battleRunId = String(r.battleRunId); return capabilities(); }
    if (r.op === "inspect") return { bindings: Object.fromEntries(["camp-r", "camp-b"].map(id => [id, { controllerEpoch: epochs[id] ?? 0 }])) };
    if (r.op === "retire_if_absent") return { retired: true };
    if (r.op === "settle") return { resolved: true };
    if (r.op === "release") { battleRunId = ""; return { released: true }; }
    const id = String(r.factionId); if (r.expectedEpoch !== (epochs[id] ?? 0)) throw Error("CONTROLLER_EPOCH_CONFLICT");
    epochs[id] = (epochs[id] ?? 0) + 1;
    return { controllerEpoch: epochs[id], runtimeSessionId: String(r.runtimeSessionId), credential: `test-controller-secret-${id}-${epochs[id]}`, battleRunId };
  });
  cp.getSnapshot.mockImplementation(async () => structuredClone(world));
  cp.getExecutorContract.mockImplementation(async id => ({ ...contract(id.replace("move-", "")), runtimeSafe: true, successCriteria: { events: ["done"] } }));
  const status = (id: string) => agentCommandStatusSchema.parse({ commandId: id, accepted: records.has(id), state: records.has(id) ? completed ? "succeeded" : "running" : "rejected", errors: records.has(id) ? [] : [{ code: "command_not_found" }] });
  cp.submitAgentCommand.mockImplementation(async (cmd: AgentCommand) => { records.set(cmd.commandId, cmd); if (loseResponse) throw Error("connection reset after delivery"); return status(cmd.commandId); });
  return { ...cp, getRuntimeCapabilities: vi.fn(async () => capabilities()), runtimeControl: control,
    getAgentCommandStatus: vi.fn(async (id: string) => status(id)),
    getAgentCommandEvents: vi.fn(async (id: string) => [{ commandId: id, state: completed ? "succeeded" as const : "running" as const,
      reason: completed ? completionReason : "moving", timestamp: new Date().toISOString() }]),
    records, epochs, finish() { completed = true; world.platforms[0].status = "arrived"; },
    finishWithoutEffect() { completed = true; completionReason = "wrong-effect"; },
    lose() { loseResponse = true; }, reboot() { boot = "boot-2"; } };
}
async function prepare(cp = guardedGateway(), store = new RuntimeStateStore(":memory:")) {
  const provider = new FakeAgentLoopLlmProvider();
  provider.setResponse(JSON.stringify({ patches: [patch("action", { kind: "action", executorId: "move-r1", executorParams: { speed: 2 } })], notes: [] }));
  const manager = new BattleRuntimeManager(() => cp, provider, { store, adminToken: "a".repeat(32) });
  const battle = await manager.start({ ...battleInput(), mode: "active" });
  const red = battle.faction("camp-r"); red.createMission(mission); red.activateMission("mission");
  await battle.tick(); await red.waitForPlanning(); await battle.tick(); await red.execution!.idle();
  return { cp, manager, battle, red, store, provider };
}
async function reconcile(battle: Awaited<ReturnType<typeof prepare>>["battle"]) {
  await new Promise(resolve => setTimeout(resolve, 260)); await battle.tick();
  await Promise.all([...battle.factions.values()].map(f => f.execution?.idle()));
}

describe("durable faction execution", { timeout: 20000 }, () => {
  it("requires engine guard capability before active execution", async () => {
    const store = new RuntimeStateStore(":memory:"); const manager = new BattleRuntimeManager(() => gateway(), new FakeAgentLoopLlmProvider(), { store, adminToken: "a".repeat(32) });
    try { await expect(manager.start({ ...battleInput(), mode: "active" })).rejects.toThrow("ENGINE_FACTION_GUARD_UNAVAILABLE"); } finally { await manager.close(); store.close(); }
  });
  it("does not complete on ACK and settles only after observed evidence", async () => {
    const { cp, manager, battle, red, store } = await prepare();
    try {
      expect(cp.submitAgentCommand).toHaveBeenCalledTimes(1); expect(red.state().goals[0].state).toBe("waiting_engine_feedback"); expect(battle.locks.active()).toHaveLength(1);
      cp.finish(); await reconcile(battle); await battle.tick(); await battle.tick();
      expect(red.state().missions[0].state).toBe("succeeded"); expect(battle.locks.active()).toHaveLength(0);
      expect(cp.runtimeControl.mock.calls.some(([r]) => r.op === "settle")).toBe(true);
    } finally { await manager.close(); store.close(); }
  });
  it("settles an engine-successful command before releasing a failed TaskGoal lock", async () => {
    const { cp, manager, battle, red, store } = await prepare();
    try {
      cp.finishWithoutEffect(); await reconcile(battle);
      expect(red.state().goals[0].state).toBe("replan_required");
      expect(cp.runtimeControl.mock.calls.some(([r]) => r.op === "settle")).toBe(true);
      expect(battle.locks.active()).toHaveLength(0);
    } finally { await manager.close(); store.close(); }
  });
  it("persists intent before transport and reconciles lost responses without replay", async () => {
    const cp = guardedGateway(); cp.lose(); const store = new RuntimeStateStore(":memory:"); const original = cp.submitAgentCommand.getMockImplementation()!;
    cp.submitAgentCommand.mockImplementation(async cmd => { expect(JSON.stringify(store.all())).toContain(cmd.commandId); expect(JSON.stringify(store.all())).toContain('"state":"submitting"'); return original(cmd); });
    const { manager, battle, red } = await prepare(cp, store);
    try { expect(red.execution!.list()[0].state).toBe("delivery_unknown"); await reconcile(battle); expect(red.execution!.list()[0].state).toBe("accepted"); expect(cp.submitAgentCommand).toHaveBeenCalledTimes(1); expect(battle.locks.active()).toHaveLength(1); }
    finally { await manager.close(); store.close(); }
  });
  it("does not release an absent delivery until an engine rejection tombstone is durable", async () => {
    const cp = guardedGateway(); cp.submitAgentCommand.mockImplementation(async () => { throw Error("request lost before acceptance"); });
    const { manager, battle, red, store } = await prepare(cp);
    try {
      expect(red.execution!.list()[0].state).toBe("delivery_unknown"); expect(battle.locks.active()).toHaveLength(1);
      await reconcile(battle);
      expect(cp.runtimeControl.mock.calls.some(([r]) => r.op === "retire_if_absent")).toBe(true);
      expect(red.state().goals[0].state).toBe("replan_required"); expect(battle.locks.active()).toHaveLength(0);
      expect(cp.submitAgentCommand).toHaveBeenCalledTimes(1);
    } finally { await manager.close(); store.close(); }
  });
  it("admits a revised failed plan with a new invocation and preserved goal identity", async () => {
    const cp = guardedGateway(); cp.submitAgentCommand.mockImplementationOnce(async () => agentCommandStatusSchema.parse({ commandId: "mismatch", accepted: false, state: "rejected" }));
    const { manager, battle, red, store, provider } = await prepare(cp);
    try {
      await reconcile(battle); const goal = red.graph.get("action")!; expect(goal.state).toBe("replan_required");
      provider.setResponse(JSON.stringify({ patches: [{ op: "update", taskGoalId: goal.taskGoalId, expectedRevision: goal.revision,
        sourceAgentRunId: "retry", reason: "revise after rejection", changes: { executorParams: { speed: 3 } } }], notes: [] }));
      red.plan(Date.now() + 1500); await red.waitForPlanning(); expect(red.graph.get("action")!.state, JSON.stringify(red.state().diagnostics)).toBe("validating");
      await battle.tick(); await red.execution!.idle(); expect(cp.submitAgentCommand).toHaveBeenCalledTimes(2);
      const commands = cp.submitAgentCommand.mock.calls.map(([c]) => c as AgentCommand);
      expect(commands[0].taskGoalId).toBe(commands[1].taskGoalId); expect(commands[0].commandId).not.toBe(commands[1].commandId);
    } finally { await manager.close(); store.close(); }
  });
  it("recovers controller epochs, goals and locks from a reopened SQLite file", async () => {
    const dir = mkdtempSync(join(tmpdir(), "faction-recovery-")); const path = join(dir, "state.sqlite"); const store = new RuntimeStateStore(path); const cp = guardedGateway(); cp.lose();
    const first = await prepare(cp, store); const id = first.battle.battleRunId; await first.manager.close(); store.close();
    const reopened = new RuntimeStateStore(path); const next = new BattleRuntimeManager(() => cp, new FakeAgentLoopLlmProvider(), { store: reopened, adminToken: "a".repeat(32) });
    try {
      await next.recover(); expect(next.recoveryErrors()).toEqual([]); const recovered = next.get(id);
      expect(recovered.faction("camp-r").scope.controllerEpoch).toBe(2); expect(recovered.locks.active()).toHaveLength(1);
      await reconcile(recovered); expect(cp.submitAgentCommand).toHaveBeenCalledTimes(1); cp.finish(); await reconcile(recovered); await recovered.tick(); expect(recovered.locks.active()).toHaveLength(0);
    } finally { await next.close(); reopened.close(); rmSync(dir, { recursive: true }); }
  });
  it("stops one faction while the other keeps its controller and reconciles outstanding work", async () => {
    const { manager, battle, red, cp, store } = await prepare();
    try {
      const blue = battle.faction("camp-b"); const blueScope = { ...blue.scope }; await battle.stopFaction("camp-r");
      expect(red.running).toBe(false); expect(blue.running).toBe(true); expect(blue.scope).toEqual(blueScope); expect(battle.locks.active()).toHaveLength(1);
      cp.finish(); await reconcile(battle); await battle.startFaction("camp-r"); expect(battle.faction("camp-r").scope.controllerEpoch).toBe(3); expect(blue.scope).toEqual(blueScope); expect(cp.submitAgentCommand).toHaveBeenCalledTimes(1);
    } finally { await manager.close(); store.close(); }
  });
  it("invalidates a restarted engine without freeing unresolved resources", async () => {
    const { manager, battle, cp, store } = await prepare();
    try { cp.reboot(); await battle.tick(); expect(battle.state().status).toBe("invalidated"); expect(battle.locks.active()).toHaveLength(1); expect(cp.submitAgentCommand).toHaveBeenCalledTimes(1); }
    finally { await manager.close(); store.close(); }
  });
  it("keeps executing goal criteria immutable while allowing later replanning", async () => {
    const { manager, red, store, provider } = await prepare();
    try {
      const goal = red.graph.get("action")!;
      provider.setResponse(JSON.stringify({ patches: [{ op: "update", taskGoalId: goal.taskGoalId, expectedRevision: goal.revision,
        sourceAgentRunId: "change", reason: "change criteria", changes: { executorParams: { speed: 3 } } }], notes: [] }));
      red.plan(Date.now() + 1500); await red.waitForPlanning();
      expect(red.graph.get("action")!.executorParams).toEqual({ speed: 2 });
      expect(JSON.stringify(red.state().diagnostics)).toContain("COMMAND_IN_FLIGHT");
    } finally { await manager.close(); store.close(); }
  });
  it("recovers a stopped binding for explicit release and refuses release with outstanding work", async () => {
    const { manager, battle, cp, store } = await prepare();
    const next = new BattleRuntimeManager(() => cp, new FakeAgentLoopLlmProvider(), { store, adminToken: "a".repeat(32) });
    try {
      await battle.stop(); await expect(battle.release()).rejects.toThrow("COMMAND_IN_FLIGHT");
      cp.finish(); await reconcile(battle); expect(battle.locks.active()).toHaveLength(0);
      await manager.close(); await next.recover(); expect(next.recoveryErrors()).toEqual([]);
      const restored = next.get(battle.battleRunId); expect(restored.state().status).toBe("stopped");
      expect(next.protected()).toBe(true); await restored.release(); expect(next.protected()).toBe(false);
      expect(restored.state().status).toBe("released");
    } finally { await next.close(); store.close(); }
  });
  it("releases the OS writer lock after abrupt process exit and preserves private committed state", () => {
    const dir = mkdtempSync(join(tmpdir(), "faction-crash-")); const path = join(dir, "state.sqlite");
    const moduleUrl = new URL("../../src/runtime/runtime-state-store.ts", import.meta.url).href;
    try {
      const child = spawnSync(process.execPath, ["--import", "tsx", "--input-type=module", "-e",
        `import { RuntimeStateStore } from ${JSON.stringify(moduleUrl)}; const store = new RuntimeStateStore(${JSON.stringify(path)}); store.save("crash", { committed: true }); process.exit(0);`], { encoding: "utf8" });
      expect(child.status, child.stderr).toBe(0);
      const reopened = new RuntimeStateStore(path);
      try {
        expect(reopened.load("crash")).toEqual({ committed: true });
        for (const file of [path, path + "-wal", path + ".owner.sqlite"]) expect(statSync(file).mode & 0o077).toBe(0);
      } finally { reopened.close(); }
    } finally { rmSync(dir, { recursive: true }); }
  });
  it("rejects a second writer for the same state database", () => {
    const dir = mkdtempSync(join(tmpdir(), "faction-owner-")); const path = join(dir, "state.sqlite"); const store = new RuntimeStateStore(path);
    try { expect(() => new RuntimeStateStore(path)).toThrow("RUNTIME_STORE_LOCKED"); } finally { store.close(); rmSync(dir, { recursive: true }); }
  });
});
