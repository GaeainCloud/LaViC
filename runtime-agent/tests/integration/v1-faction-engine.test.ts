import { readFileSync } from "node:fs";
import { describe, expect, it } from "vitest";
import { LegacyV1ControlPlane } from "../../src/control-plane/legacy-v1.js";
import type { ControlPlaneGateway } from "../../src/control-plane/client.js";
import type { AgentCommand } from "../../src/control-plane/agent-command.js";
import { BattleRuntimeManager, type BattleSavedState } from "../../src/runtime/battle-runtime.js";
import { RuntimeStateStore } from "../../src/runtime/runtime-state-store.js";
import { battleInput, planner } from "../helpers/faction-fakes.js";
import type { Predicate } from "../../src/runtime/mission-goal.js";

const hub = process.env.FACTION_E2E_HUB_URL;
const managerUrl = process.env.FACTION_E2E_MANAGER_URL;
const admin = process.env.GAEACTOR_RUNTIME_ADMIN_TOKEN;
const pause = (ms: number) => new Promise(resolve => setTimeout(resolve, ms));

describe.skipIf(!hub || !managerUrl || !admin)("real V1 neutral two-faction engine", () => {
  it("isolates controllers and executes goal-driven decisions with lost-response reconciliation", async () => {
    const request = async (path: string, body?: unknown, credential?: string, base = hub!) => fetch(base + path, {
      method: body === undefined ? "GET" : "POST", headers: { "Content-Type": "application/json", ...(credential ? { Authorization: `Bearer ${credential}` } : {}) },
      body: body === undefined ? undefined : JSON.stringify(body), signal: AbortSignal.timeout(8000),
    });
    const fixture = JSON.parse(readFileSync(new URL("../fixtures/faction-neutral-engine.json", import.meta.url), "utf8"));
    const initial = await (await request("/AgentRuntimeState")).json() as { agents: Array<{ agentId: string }> };
    // Never load fixtures into a user's non-fixture simulation.
    expect(initial.agents.every(a => ["900001", "900002"].includes(a.agentId))).toBe(true);
    if (!initial.agents.length) {
      for (const [endpoint, key] of [["AgentData", "agentData"], ["RuntimeData", "runtimeData"], ["ExperimentConfig", "experimentConfig"]]) {
        const response = await request(`/${endpoint}`, fixture[key]); expect(response.ok, await response.text()).toBe(true);
      }
      for (let count = 0; count < 40; count++) {
        const loaded = await (await request("/AgentRuntimeState")).json() as { agents: unknown[] }; if (loaded.agents.length === 2) break; await pause(100);
      }
    }
    // Instance registration precedes the engine's working lifecycle. Wait for a real cycle.
    for (let count = 0; count < 80; count++) {
      const ready = await (await request("/AgentRuntimeState")).json() as { agents: Array<{ ncycles: number }> };
      if (ready.agents.length === 2 && ready.agents.every(a => a.ncycles > 0)) break;
      await pause(100);
    }
    const cp = new LegacyV1ControlPlane({ hubUrl: hub!, hubManagerUrl: managerUrl!, wsUrl: process.env.FACTION_E2E_WS_URL, recordSig: "record", strictObservations: true });
    const store = new RuntimeStateStore(":memory:"); let lost = false; const delivered: AgentCommand[] = [];
    const gateway: ControlPlaneGateway & { close(): void } = {
      getSnapshot: cp.getSnapshot.bind(cp), getCapabilities: cp.getCapabilities.bind(cp), getCommandSchema: cp.getCommandSchema.bind(cp),
      dispatchBatch: cp.dispatchBatch.bind(cp), auditTick: cp.auditTick.bind(cp), healthCheck: cp.healthCheck.bind(cp), subscribeEvents: cp.subscribeEvents.bind(cp),
      getRuntimeCapabilities: cp.getRuntimeCapabilities.bind(cp), runtimeControl: cp.runtimeControl.bind(cp), getExecutorCatalog: cp.getExecutorCatalog.bind(cp),
      getExecutorContract: cp.getExecutorContract.bind(cp), getAgentCommandStatus: cp.getAgentCommandStatus.bind(cp), getAgentCommandEvents: cp.getAgentCommandEvents.bind(cp), close: cp.close.bind(cp),
      submitAgentCommand: async (command, credential) => {
        const response = await cp.submitAgentCommand(command, credential); delivered.push(command);
        if (!lost && command.agentId === "900001") { lost = true; throw new Error("fixture drops accepted HTTP response"); } return response;
      },
    };
    const criterion = (id: string): Predicate => ({ op: "metric", metricId: "entity.state.v1", args: { instanceId: id, field: "speed" }, compare: "gte", value: 2, maxEvidenceAgeMs: 5000 });
    const generated = new Set<string>();
    const provider = { async generate(_schema: unknown, prompt: string) {
      const id = prompt.includes("900001") ? "900001" : "900002";
      if (generated.has(id)) return { raw: '{"patches":[],"notes":[]}' }; generated.add(id);
      return { raw: JSON.stringify({ patches: [{ op: "create", kind: "action", taskGoalId: `move-${id}`, parentGlobalGoalId: "move", ownerAgentId: "planner", authorityLevel: "supervisor",
        objective: "Move the neutral test vehicle", executorId: `exec.agent.${id}.setAircraftSpeedHeadingHeight`,
        executorParams: { CommandHeadingDeg: 90, CommandHeightM: 100, CommandSpeedMps: id === "900001" ? 6 : 8 },
        successCriteria: criterion(id), trigger: { type: "immediate" }, sourceAgentRunId: "fixture", reason: "verify motion using observed speed" }], notes: [] }) };
    } };
    const manager = new BattleRuntimeManager(() => gateway, provider, { store, adminToken: admin });
    try {
      const battle = await manager.start({ ...battleInput(), mode: "active", agents: [planner(), planner("camp-b")] });
      const red = battle.faction("camp-r"), blue = battle.faction("camp-b");
      expect(red.state().executors).toHaveLength(1); expect(blue.state().executors).toHaveLength(1);
      expect(JSON.stringify(red.state().snapshot)).not.toContain("900002");
      for (const [faction, id] of [[red, "900001"], [blue, "900002"]] as const) {
        faction.createMission({ missionGoalId: "move", objective: "Move the neutral test vehicle", successCriteria: criterion(id) }); faction.activateMission("move");
      }
      await battle.tick(); await Promise.all([red.waitForPlanning(), blue.waitForPlanning()]);
      expect(red.state().goals, JSON.stringify(red.state().diagnostics)).toHaveLength(1);
      expect(blue.state().goals, JSON.stringify(blue.state().diagnostics)).toHaveLength(1);
      await battle.tick(); await Promise.all([red.execution!.idle(), blue.execution!.idle()]);
      expect(delivered, JSON.stringify([red.state().commands, blue.state().commands])).toHaveLength(2); expect(lost).toBe(true);
      const saved = store.load<BattleSavedState>(battle.battleRunId)!;
      const redCredential = saved.bindings["camp-r"].credential;
      const blueCredential = saved.bindings["camp-b"].credential;
      const redCommand = delivered.find(c => c.agentId === "900001")!;
      const copies = await Promise.all(Array.from({ length: 8 }, () => request("/AgentCommand", redCommand, redCredential)));
      expect(copies.every(r => r.ok)).toBe(true);
      const forged = { ...redCommand, commandId: "forged-blue-control", agentId: "900002", executorId: "exec.agent.900002.setAircraftSpeedHeadingHeight" };
      expect((await request("/AgentCommand", forged, redCredential)).status).toBeGreaterThanOrEqual(400);
      expect((await request("/AgentCommand/" + redCommand.commandId, undefined, blueCredential)).status).toBeGreaterThanOrEqual(400);
      expect((await request("/PoiCmd", { agentId: "900001", parameters: [] })).status).toBe(409);
      expect((await request("/setProcessCtrl", {}, undefined, managerUrl!)).status).toBe(409);
      const blueSession = blue.scope.runtimeSessionId;
      await battle.stopFaction("camp-r"); expect(blue.running).toBe(true); expect(blue.scope.runtimeSessionId).toBe(blueSession);
      expect((await request("/AgentCommand", { ...redCommand, commandId: "stale-controller" }, redCredential)).status).toBeGreaterThanOrEqual(400);
      for (let n = 0; n < 80; n++) {
        await pause(150); await battle.tick(); await Promise.all([red.execution!.idle(), blue.execution!.idle()]);
        if ([red, blue].every(f => f.missions.get("move").state === "succeeded")) break;
      }
      expect(red.missions.get("move").state, JSON.stringify(red.state().commands)).toBe("succeeded");
      expect(blue.missions.get("move").state, JSON.stringify(blue.state().commands)).toBe("succeeded");
      expect(delivered).toHaveLength(2); expect(battle.locks.active()).toHaveLength(0);
      await battle.stop(); await battle.release();
    } finally { await manager.close(); store.close(); }
  }, 45000);
});
