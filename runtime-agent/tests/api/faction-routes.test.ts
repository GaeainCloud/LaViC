import Fastify from "fastify";
import { describe, expect, it } from "vitest";
import { registerFactionRoutes } from "../../src/api/http/faction-routes.js";
import { BattleRuntimeManager } from "../../src/runtime/battle-runtime.js";
import { battleInput, gateway, mission } from "../helpers/faction-fakes.js";
import { createApp } from "../../src/app.js";
import { runtimeAgentConfigSchema } from "../../src/schemas/runtime.js";
import { resolveV1Config } from "../../src/control-plane/v1-config.js";
import { assertOperatorAuthForServerBinding, isLocalEngineRead } from "../../src/api/http/local-engine-read.js";

describe("faction operator API", () => {
  it("limits the unauthenticated fixed connection to exact local GET requests", () => {
    const request = (method: string, url: string, host = "localhost:8096", address = "127.0.0.1") => ({ method, url, headers: { host }, raw: { socket: { remoteAddress: address } }, ip: address });
    expect(isLocalEngineRead(request("GET", "/api/runtime/fixed-engine") as never)).toBe(true);
    expect(isLocalEngineRead(request("POST", "/api/runtime/fixed-engine") as never)).toBe(false);
    expect(isLocalEngineRead(request("GET", "/api/runtime/battles") as never)).toBe(false);
    expect(isLocalEngineRead(request("GET", "/api/runtime/fixed-engine", "remote.example") as never)).toBe(false);
    expect(isLocalEngineRead(request("GET", "/api/runtime/fixed-engine", "localhost", "192.0.2.1") as never)).toBe(false);
  });
  it("requires operator authentication before binding the management API to the network", () => {
    expect(() => assertOperatorAuthForServerBinding("127.0.0.1")).not.toThrow();
    expect(() => assertOperatorAuthForServerBinding("::1")).not.toThrow();
    expect(() => assertOperatorAuthForServerBinding("0.0.0.0")).toThrow("RUNTIME_AGENT_API_TOKEN");
    expect(() => assertOperatorAuthForServerBinding("0.0.0.0", "short")).toThrow("RUNTIME_AGENT_API_TOKEN");
    expect(() => assertOperatorAuthForServerBinding("0.0.0.0", "a".repeat(32))).not.toThrow();
  });
  it("serves local read-only engine telemetry without exposing protected routes", async () => {
    const oldFetch = globalThis.fetch;
    globalThis.fetch = (async () => ({ ok: true, json: async () => ({ agents: [{ agentId: "live-1", iffcode: "red" }] }) })) as unknown as typeof fetch;
    const manager = new BattleRuntimeManager(() => gateway(), { async generate() { return { raw: '{"patches":[]}' }; } });
    const app = Fastify();
    await registerFactionRoutes(app, manager, "operator-secret", { discover: () => [
      { groupName: "sr_live", pid: 1, hubUrl: "http://127.0.0.1:30001", hubManagerUrl: "http://127.0.0.1:30005", wsUrl: "ws://127.0.0.1:30002" },
    ] });
    try {
      const preview = await app.inject({ url: "/api/runtime/fixed-engine", headers: { host: "localhost:8096" } });
      expect(preview.statusCode).toBe(200);
      expect(preview.json().live).toMatchObject({ ok: true, instanceCount: 1, instances: [{ agentId: "live-1" }] });
      expect((await app.inject({ url: "/api/runtime/battles" })).statusCode).toBe(401);
      expect((await app.inject({ method: "POST", url: "/api/runtime/fixed-engine" })).statusCode).toBe(404);
    } finally { await app.close(); await manager.close(); globalThis.fetch = oldFetch; }
  });
  it("creates isolated missions and requires active-mode authentication and rejects forged scope and stopped writes", async () => {
    const cp = gateway(); const manager = new BattleRuntimeManager(() => cp, { async generate() { return { raw: '{"patches":[]}' }; } });
    const app = Fastify(); await registerFactionRoutes(app, manager);
    try {
      const post = (url: string, payload?: unknown) => app.inject({ method: "POST", url, payload: payload as never });
      expect((await post("/api/runtime/battles", { ...battleInput(), mode: "active" })).statusCode).toBe(409);
      expect(cp.getSnapshot).not.toHaveBeenCalled();
      const start = await post("/api/runtime/battles", battleInput()); expect(start.statusCode).toBe(201);
      const id = start.json().battleRunId; const base = `/api/runtime/battles/${id}/factions/camp-r`;
      expect((await post(`${base}/missions`, { ...mission, scope: { factionId: "camp-b" } })).statusCode).toBe(400);
      expect((await post(`${base}/missions`, mission)).statusCode).toBe(201);
      expect((await post(`${base}/missions/mission/activate`)).statusCode).toBe(200);
      expect((await post(`${base}/missions`, { missionGoalId: "review-check", objective: "仅评估现状", planningMode: "review_only" })).statusCode).toBe(201);
      expect((await post(`${base}/missions/review-check/activate`)).statusCode).toBe(200);
      const wrongFaction = await post(`/api/runtime/battles/${id}/factions/camp-b/missions/mission/activate`);
      expect(wrongFaction.statusCode).toBe(404);
      const state = await app.inject({ url: base }); expect(state.json().missions[0].scope.factionId).toBe("camp-r");
      expect(state.json().planningReadiness.find((entry: { missionGoalId: string }) => entry.missionGoalId === "review-check")).toMatchObject({ ready: false, blockers: ["REVIEW_ONLY"], planningRuns: 0 });
      expect(state.json().snapshot.platforms).toHaveLength(1);
      expect((await post(`/api/runtime/battles/${id}/release`)).statusCode).toBe(409);
      await post(`/api/runtime/battles/${id}/stop`);
      expect((await post(`/api/runtime/battles/${id}/release`)).json().status).toBe("released");
      expect((await post(`${base}/missions`, { ...mission, missionGoalId: "second" })).statusCode).toBe(409);
      expect(cp.dispatchBatch).not.toHaveBeenCalled(); expect(cp.submitAgentCommand).not.toHaveBeenCalled();
    } finally { await manager.close(); await app.close(); }
  });
  it("rejects V2 even with dependency injection and requires explicit V1 manager configuration", () => {
    const config = runtimeAgentConfigSchema.parse({ server: {}, runtime: {}, logging: {}, workspaces: { root: "examples" }, controlPlane: { mode: "v2" } });
    expect(() => createApp(config, { controlPlane: gateway() })).toThrow("CONTROL_PLANE_MODE_DISABLED");
    expect(() => resolveV1Config({ mode: "v1", baseUrl: "http://localhost:19088", requestTimeoutMs: 1000, reconnectDelayMs: 1000 })).toThrow("V1_HUB_MANAGER_REQUIRED");
  });
});

it("protects every faction API with operator identity and serves valid console JavaScript", async () => {
  const { Script } = await import("node:vm");
  const app = Fastify({ logger: false }); const cp = gateway();
  const manager = new BattleRuntimeManager(() => cp, { async generate() { return { raw: '{"patches":[]}' }; } });
  await registerFactionRoutes(app, manager, "operator-token-long-enough-for-active-123");
  try {
    expect((await app.inject({ method: "GET", url: "/api/runtime/battles" })).statusCode).toBe(401);
    expect((await app.inject({ method: "GET", url: "/api/runtime/battles", headers: { authorization: "Bearer wrong" } })).statusCode).toBe(401);
    expect((await app.inject({ method: "GET", url: "/api/runtime/battles", headers: { authorization: "Bearer operator-token-long-enough-for-active-123" } })).statusCode).toBe(200);
    expect((await app.inject({ method: "GET", url: "/api/runtime/battles/setup/delivery", headers: { authorization: "Bearer operator-token-long-enough-for-active-123" } })).statusCode).toBe(404);
    const page = await app.inject({ method: "GET", url: "/runtime/factions" });
    expect(page.statusCode).toBe(200); expect(() => new Script(page.body.match(/<script>([\s\S]*)<\/script>/)![1])).not.toThrow();
    expect(page.body).not.toContain("operator-token-long-enough");
  } finally { await manager.close(); await app.close(); }
});
