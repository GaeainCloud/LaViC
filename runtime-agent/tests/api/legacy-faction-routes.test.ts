import path from "node:path";
import { tmpdir } from "node:os";
import { appendFile, cp, mkdtemp, rm } from "node:fs/promises";
import { afterEach, describe, expect, it } from "vitest";
import { createApp } from "../../src/app.js";
import { runtimeAgentConfigSchema } from "../../src/schemas/runtime.js";
import type { LegacyFactionSessions } from "../../src/runtime/legacy-faction-sessions.js";
import { LegacyFactionSessions as FactionSessions } from "../../src/runtime/legacy-faction-sessions.js";
import { definitions, gateway } from "../helpers/faction-fakes.js";

describe("original command center faction API", () => {
  const apps: Array<ReturnType<typeof createApp>> = [];
  afterEach(async () => { await Promise.all(apps.map(app => app.close())); apps.length = 0; });

  it("does not silently attach one workspace to every detected faction", async () => {
    const sessions = new FactionSessions(gateway(), () => { throw new Error("no manager should be created"); });
    await expect(sessions.bind({ recordSig: "record", workspacePath: "unused", factions: definitions }))
      .rejects.toThrow("FACTION_REQUIRED");
    expect(sessions.active).toBe(false);
  });

  it("requires an explicit V1 connection in the production binding path", async () => {
    const app = createApp(runtimeAgentConfigSchema.parse({
      server: { host: "127.0.0.1", port: 8096 },
      controlPlane: { mode: "v1", baseUrl: "http://127.0.0.1:18087", hubManagerUrl: "http://127.0.0.1:18089" },
      runtime: { defaultTickHz: 1, snapshotCacheMs: 300, proposalTimeoutMs: 300, reviewTimeoutMs: 150 },
      llm: { provider: "mock", baseUrl: "https://api.openai.com/v1", apiKeyEnv: "OPENAI_API_KEY" },
      models: { defaults: { planner: "mock-planner", reviewer: "mock-reviewer", extractor: "mock-extractor" } },
      logging: { level: "error", auditFilePath: path.join(tmpdir(), "legacy-faction-connection-test.audit") },
      workspaces: { root: path.join(process.cwd(), "examples") },
    }));
    apps.push(app);
    const response = await app.inject({ method: "POST", url: "/api/runtime/legacy-factions/bind", payload: {
      recordSig: "record", workspacePath: path.join(process.cwd(), "examples", "workspace-red-timeline-observer"),
      factions: definitions,
    } });
    expect(response.statusCode).toBe(409);
    expect(response.json().code).toBe("V1_CONNECTION_UNAVAILABLE");
  });

  it("binds the agent workspace, scopes the old session, and requires an explicit final goal", async () => {
    const upstream = gateway();
    const app = createApp(runtimeAgentConfigSchema.parse({
      server: { host: "127.0.0.1", port: 8096 },
      controlPlane: { mode: "v1", baseUrl: "http://127.0.0.1:18087", hubManagerUrl: "http://127.0.0.1:18089" },
      runtime: { defaultTickHz: 1, snapshotCacheMs: 300, proposalTimeoutMs: 300, reviewTimeoutMs: 150 },
      llm: { provider: "mock", baseUrl: "https://api.openai.com/v1", apiKeyEnv: "OPENAI_API_KEY" },
      models: { defaults: { planner: "mock-planner", reviewer: "mock-reviewer", extractor: "mock-extractor" } },
      logging: { level: "error", auditFilePath: path.join(tmpdir(), "legacy-faction-route-test.audit") },
      workspaces: { root: path.join(process.cwd(), "examples") },
    }), { controlPlane: upstream });
    apps.push(app);

    const page = await app.inject({ method: "GET", url: "/runtime/command-center/legacy" });
    expect(page.statusCode).toBe(200);
    expect(page.body).toContain('id="selFaction"');
    expect(page.body).toContain("选择 Agent workspace");
    expect(page.body).toContain('id="txtFinalGoal"');

    const workspaceList = await app.inject({ method: "GET", url: "/api/runtime/workspaces" });
    expect(workspaceList.statusCode).toBe(200);
    expect(workspaceList.json()).toEqual(expect.arrayContaining([expect.objectContaining({
      name: "workspace-red-timeline-observer",
      workspacePath: path.join(process.cwd(), "examples", "workspace-red-timeline-observer"),
    })]));
    expect(workspaceList.json().find((workspace: { name: string }) => workspace.name === "workspace-red-timeline-observer")).not.toHaveProperty("displayName");

    const workspacePath = path.join(process.cwd(), "examples", "workspace-red-timeline-observer");
    const bind = await app.inject({ method: "POST", url: "/api/runtime/legacy-factions/bind", payload: {
      recordSig: "record", workspacePath, factions: definitions,
      factionWorkspaces: [{ factionId: "camp-r", workspacePath }],
    } });
    expect(bind.statusCode).toBe(200);
    expect(bind.json().factions.find((f: { factionId: string }) => f.factionId === "camp-r").scope.factionId).toBe("camp-r");
    expect(bind.json().factions.find((f: { factionId: string }) => f.factionId === "camp-r").workspacePath).toBe(workspacePath);
    const hub = (app as unknown as { legacyFactionSessions: LegacyFactionSessions }).legacyFactionSessions;
    const boundManager = hub.manager("camp-r");
    const observingExecutors = await app.inject({ method: "GET", url: "/api/runtime/legacy-factions/camp-r/executors" });
    expect(observingExecutors.statusCode).toBe(200);

    const start = await app.inject({ method: "POST", url: "/api/runtime/legacy-factions/camp-r/start", payload: { autoWorldTick: false } });
    expect(start.statusCode).toBe(200);
    expect(hub.manager("camp-r")).not.toBe(boundManager);
    const state = await app.inject({ method: "GET", url: "/api/runtime/legacy-factions/camp-r/state" });
    expect(state.statusCode).toBe(200);
    expect(state.json().taskGoalRuntime.contractCount).toBe(3);
    expect(state.json().workspaceVersion).toMatch(/^[a-f0-9]{64}$/);
    const world = await app.inject({ method: "GET", url: "/api/runtime/legacy-factions/camp-r/world-state" });
    expect(world.statusCode).toBe(200);
    expect(JSON.stringify(world.json())).not.toContain("blue-secret");
    expect((await app.inject({ method: "GET", url: "/api/runtime/world-state?recordSig=record" })).statusCode).toBe(409);

    const missing = await app.inject({ method: "POST", url: "/api/runtime/legacy-factions/camp-r/start-decision", payload: {} });
    expect(missing.statusCode).toBe(409);
    expect(missing.json().message).toContain("FINAL_GOAL_REQUIRED");
    const goal = await app.inject({ method: "POST", url: "/api/runtime/legacy-factions/camp-r/final-goal", payload: { objective: "依据本方探测事实推进最终态势" } });
    expect(goal.statusCode).toBe(200);
    expect(goal.json().source).toBe("manual");
    const decide = await app.inject({ method: "POST", url: "/api/runtime/legacy-factions/camp-r/start-decision", payload: { runOnce: true } });
    expect(decide.statusCode).toBe(200);
    const flow = await app.inject({ method: "GET", url: "/api/runtime/legacy-factions/camp-r/decision-flow" });
    expect(flow.statusCode).toBe(200);
    expect(flow.json().runs.length).toBeGreaterThan(0);
    expect(flow.json().runs.every((run: { input: { summary: { globalGoalId: string } } }) => run.input.summary.globalGoalId === "record")).toBe(true);

    const added = await app.inject({ method: "POST", url: "/api/runtime/legacy-factions/add", payload: { factionId: "camp-b", workspacePath } });
    expect(added.statusCode).toBe(200);
    expect(added.json().factions.filter((f: { scope: unknown }) => f.scope).length).toBe(2);
    const blueStart = await app.inject({ method: "POST", url: "/api/runtime/legacy-factions/camp-b/start", payload: { autoWorldTick: false } });
    expect(blueStart.statusCode).toBe(200);
    const blueWorld = await app.inject({ method: "GET", url: "/api/runtime/legacy-factions/camp-b/world-state" });
    expect(blueWorld.json().platforms.map((platform: { agentId: string }) => platform.agentId)).toEqual(["b1"]);
    const restarted = await app.inject({ method: "POST", url: "/api/runtime/legacy-factions/camp-r/start", payload: { autoWorldTick: false } });
    expect(restarted.statusCode).toBe(200);
    expect(restarted.json().scope.runtimeSessionId).not.toBe(start.json().scope.runtimeSessionId);
    const blueState = await app.inject({ method: "GET", url: "/api/runtime/legacy-factions/camp-b/state" });
    expect(blueState.json().status).toBe("running");
    const oldBattleRunId = hub.battleRunId;
    const fresh = await app.inject({ method: "POST", url: "/api/runtime/legacy-factions/camp-r/start", payload: { autoWorldTick: false, freshBattle: true } });
    expect(fresh.statusCode).toBe(200);
    expect(hub.battleRunId).not.toBe(oldBattleRunId);
    expect(fresh.json().scope.battleRunId).toBe(hub.battleRunId);
    expect(hub.list().factions.find(faction => faction.factionId === "camp-r")?.workspaceVersion).toMatch(/^[a-f0-9]{64}$/);
    expect(hub.manager("camp-b").listSessions().sessions).toEqual([]);

    const reset = await app.inject({ method: "POST", url: "/api/runtime/legacy-factions/release" });
    expect(reset.statusCode).toBe(200);
    expect(reset.json()).toEqual({ released: true });
    expect(hub.active).toBe(false);
    expect(hub.list()).toEqual({ battleRunId: null, recordSig: null, factions: [] });
  });

  it("refuses to decide with workspace files changed after attach", async () => {
    const root = await mkdtemp(path.join(tmpdir(), "legacy-workspace-freshness-"));
    const workspacePath = path.join(root, "workspace-red-timeline-observer");
    await cp(path.join(process.cwd(), "examples", "workspace-red-timeline-observer"), workspacePath, { recursive: true });
    const app = createApp(runtimeAgentConfigSchema.parse({
      server: { host: "127.0.0.1", port: 8096 },
      controlPlane: { mode: "v1", baseUrl: "http://127.0.0.1:18087", hubManagerUrl: "http://127.0.0.1:18089" },
      runtime: { defaultTickHz: 1, snapshotCacheMs: 300, proposalTimeoutMs: 300, reviewTimeoutMs: 150 },
      llm: { provider: "mock", baseUrl: "https://api.openai.com/v1", apiKeyEnv: "OPENAI_API_KEY" },
      models: { defaults: { planner: "mock-planner", reviewer: "mock-reviewer", extractor: "mock-extractor" } },
      logging: { level: "error", auditFilePath: path.join(root, "audit.ndjson") },
      workspaces: { root },
    }), { controlPlane: gateway() });
    apps.push(app);
    try {
      expect((await app.inject({ method: "POST", url: "/api/runtime/legacy-factions/bind", payload: {
        recordSig: "record", workspacePath, factions: definitions,
        factionWorkspaces: [{ factionId: "camp-r", workspacePath }],
      } })).statusCode).toBe(200);
      expect((await app.inject({ method: "POST", url: "/api/runtime/legacy-factions/camp-r/start", payload: { autoWorldTick: false } })).statusCode).toBe(200);
      expect((await app.inject({ method: "POST", url: "/api/runtime/legacy-factions/camp-r/final-goal", payload: { objective: "验证 workspace 新鲜度" } })).statusCode).toBe(200);
      await appendFile(path.join(workspacePath, "user.md"), "\n接入后的变更。\n");
      const decision = await app.inject({ method: "POST", url: "/api/runtime/legacy-factions/camp-r/start-decision", payload: { runOnce: true } });
      expect(decision.statusCode).toBe(409);
      expect(decision.json().code).toBe("WORKSPACE_CHANGED_REATTACH_REQUIRED");
    } finally {
      await app.close();
      apps.splice(apps.indexOf(app), 1);
      await rm(root, { recursive: true, force: true });
    }
  });
});
