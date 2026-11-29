import { timingSafeEqual } from "node:crypto";
import { missionIntentDraftInputSchema } from "../../llm/mission-intent-draft.js";
import { factionConsole } from "./faction-console.js";
import type { FastifyInstance, FastifyRequest } from "fastify";
import { z } from "zod";
import { BattleRuntimeManager, battleStartSchema } from "../../runtime/battle-runtime.js";
import { FactionError } from "../../runtime/faction-registry.js";
import { missionInputSchema, missionReviewSchema } from "../../runtime/mission-goal.js";
import { readDecisionCenterSetup, type DecisionCenterSetupOptions } from "./decision-center-setup.js";
import { discoverAllV1ControlPlanesFromProc } from "../../control-plane/v1-discovery.js";
import { inspectV1Binding, v1ConnectionSchema } from "../../control-plane/v1-binding-discovery.js";
import { isLocalEngineRead } from "./local-engine-read.js";
import { localEngineGroups, readFixedEngine } from "../../control-plane/fixed-engine-read.js";

/** Operator bearer identity is independent from engine controller credentials. */
export async function registerFactionRoutes(app: FastifyInstance<any, any, any, any, any>, manager: BattleRuntimeManager, operatorToken = process.env.RUNTIME_AGENT_API_TOKEN, setup: DecisionCenterSetupOptions = {}) {
  app.get("/runtime/factions", async (_request, reply) => reply.type("text/html; charset=utf-8").send(factionConsole));
  await app.register(async (routes) => {
    routes.addHook("onRequest", async (request, reply) => {
      if (!operatorToken || isLocalEngineRead(request)) return;
      const provided = request.headers.authorization?.replace(/^Bearer /, "") ?? "";
      if (Buffer.byteLength(provided) !== Buffer.byteLength(operatorToken) || !timingSafeEqual(Buffer.from(provided), Buffer.from(operatorToken))) {
        return reply.code(401).send({ code: "OPERATOR_AUTH_REQUIRED" });
      }
    });
    routes.setErrorHandler((error, _request, reply) => {
      if (error instanceof z.ZodError) return reply.code(400).send({ code: "INVALID_REQUEST", issues: error.issues });
      if (error instanceof FactionError) return reply.code(error.code.endsWith("NOT_FOUND") ? 404 : 409).send({ code: error.code, message: error.message });
      routes.log.error({ err: error }, "faction runtime request failed");
      return reply.code(503).send({ code: "V1_RUNTIME_UNAVAILABLE" });
    });
    const params = (request: FastifyRequest) => z.object({ battleRunId: z.string().min(1), factionId: z.string().min(1), missionGoalId: z.string().optional() }).parse(request.params);
    const faction = (request: FastifyRequest) => {
      const p = params(request);
      const battle = manager.get(p.battleRunId);
      if (battle.state().status !== "running" && request.method !== "GET") throw new FactionError("BATTLE_STOPPED", p.battleRunId);
      return battle.faction(p.factionId);
    };
    routes.get("/battles", async () => ({ battles: manager.list(), recoveryErrors: manager.recoveryErrors() }));
    routes.get("/agent-workspaces", async () => ({ workspaces: manager.workspaces.list() }));
    routes.post("/agent-workspaces", async (request, reply) => {
      const input = z.object({ path: z.string().trim().min(1) }).strict().parse(request.body);
      return reply.code(201).send(await manager.workspaces.load(input.path));
    });
    routes.get("/battles/setup", async () => readDecisionCenterSetup(setup));
    const modelSettings = () => {
      if (!setup.modelSettings) throw new FactionError("LLM_CONFIG_UNAVAILABLE", "当前服务未提供阵营模型配置");
      return setup.modelSettings;
    };
    routes.get("/battles/setup/model", async () => modelSettings().read());
    routes.put("/battles/setup/model", async request => modelSettings().update(request.body));
    routes.post("/battles/setup/model/test", async () => modelSettings().test());
    routes.post("/battles/setup/mission-intent-draft", async (request, reply) => {
      const input = missionIntentDraftInputSchema.parse(request.body), controller = new AbortController();
      const cancel = () => { if (!reply.raw.writableEnded) controller.abort(); };
      reply.raw.on("close", cancel);
      try { return await modelSettings().draftIntent(input, controller.signal); }
      finally { reply.raw.removeListener("close", cancel); }
    });
    const discover = () => (setup.discover ?? discoverAllV1ControlPlanesFromProc)();
    routes.get("/fixed-engine", async (request, reply) => {
      if (!isLocalEngineRead(request)) return reply.code(403).send({ code: "LOCAL_READ_ONLY_ONLY" });
      const groups = localEngineGroups(discover());
      const selection = z.object({ group: z.string().max(128).optional() }).strict().parse(request.query);
      const dynamic = groups.filter(group => group.groupName !== "static");
      const selected = selection.group ? groups.find(group => group.groupName === selection.group) :
        dynamic.length === 1 ? dynamic[0] : dynamic.length === 0 && groups.length === 1 ? groups[0] : undefined;
      const summaries = groups.map(group => ({ groupName: group.groupName, hubUrl: group.hubUrl }));
      if (selection.group && !selected) return reply.code(404).send({ code: "ENGINE_GROUP_NOT_FOUND", groups: summaries });
      return { source: "local_processes", checkedAt: Date.now(), groups: summaries,
        selectedGroup: selected ? { groupName: selected.groupName, hubUrl: selected.hubUrl } : null,
        requiresSelection: dynamic.length > 1 && !selected,
        live: selected ? await readFixedEngine(selected) : null };
    });
    routes.get("/battles/setup/detect", async () => ({ groups: discover(), source: "local_processes" }));
    routes.post("/battles/setup/inspect", async (request) => {
      const connection = v1ConnectionSchema.parse(request.body);
      const normalize = (s: string) => new URL(s).toString().replace(/\/+$/, "");
      const group = !connection.providerEndpoint
        ? discover().find(g => normalize(g.hubUrl) === normalize(connection.hubUrl) && normalize(g.hubManagerUrl) === normalize(connection.hubManagerUrl))
        : undefined;
      return (setup.inspect ?? inspectV1Binding)(connection, group);
    });
    routes.post("/battles/setup/connection", async (request) => {
      const connection = v1ConnectionSchema.parse(request.body);
      if (!setup.probeConnection) return { ok: false, error: "未配置所选连接检查", checkedAt: Date.now() };
      return { ...await setup.probeConnection(connection), checkedAt: Date.now() };
    });
    routes.get("/battles/setup/connection", async () => {
      if (!setup.probe) return { ok: false, error: "未配置连接检查", checkedAt: Date.now() };
      try { return { ...await setup.probe(), checkedAt: Date.now() }; }
      catch { return { ok: false, error: "引擎连接检查失败，请检查服务日志", checkedAt: Date.now() }; }
    });
    routes.post("/recovery", async () => { await manager.recover(); return { battles: manager.list(), recoveryErrors: manager.recoveryErrors() }; });
    routes.post<{ Params: { battleRunId: string } }>("/battles/:battleRunId/abandon", async (request) => {
      z.object({ confirmation: z.literal("ENGINE_RUN_TERMINATED") }).strict().parse(request.body);
      const battle = manager.get(request.params.battleRunId); await battle.abandonInvalidatedRun(); return battle.state();
    });
    routes.post("/battles", async (request, reply) => {
      const input = battleStartSchema.parse(request.body);
      if (input.mode === "active" && (!operatorToken || operatorToken.length < 32)) throw new FactionError("OPERATOR_AUTH_REQUIRED", "active mode requires RUNTIME_AGENT_API_TOKEN (32+ characters)");
      const battle = await manager.start(input);
      return reply.code(201).send(battle.state());
    });
    routes.get<{ Params: { battleRunId: string } }>("/battles/:battleRunId", async (request) => manager.get(request.params.battleRunId).state());
    routes.post<{ Params: { battleRunId: string } }>("/battles/:battleRunId/tick", async (request) => {
      const battle = manager.get(request.params.battleRunId); await battle.tick(); return battle.state();
    });
    routes.post<{ Params: { battleRunId: string } }>("/battles/:battleRunId/stop", async (request) => {
      const battle = manager.get(request.params.battleRunId); await battle.stop(); return battle.state();
    });
    routes.post<{ Params: { battleRunId: string } }>("/battles/:battleRunId/release", async (request) => {
      const battle = manager.get(request.params.battleRunId); await battle.release(); return battle.state();
    });
    const base = "/battles/:battleRunId/factions/:factionId";
    routes.post(`${base}/stop`, async (request) => { const p = params(request); const b = manager.get(p.battleRunId); await b.stopFaction(p.factionId); return b.faction(p.factionId).state(); });
    routes.post(`${base}/start`, async (request) => { const p = params(request); const b = manager.get(p.battleRunId); await b.startFaction(p.factionId); return b.faction(p.factionId).state(); });
    routes.get(base, async (request) => faction(request).state());
    routes.get(`${base}/activity`, async (request) => {
      const query = z.object({ agentId: z.string().optional(), agentRunId: z.string().optional(), since: z.coerce.number().finite().nonnegative().optional() }).parse(request.query);
      return faction(request).observability.view(query);
    });
    routes.get(`${base}/history`, async (request) => {
      const query = z.object({ before: z.coerce.number().int().positive().optional(), limit: z.coerce.number().int().min(1).max(100).default(50) }).parse(request.query);
      return faction(request).observability.history(query.before, query.limit);
    });
    routes.post(`${base}/missions`, async (request, reply) => reply.code(201).send(faction(request).createMission(missionInputSchema.parse(request.body))));
    routes.post(`${base}/missions/:missionGoalId/activate`, async (request) => faction(request).activateMission(params(request).missionGoalId!));
    routes.post(`${base}/missions/:missionGoalId/cancel`, async (request) => faction(request).cancelMission(params(request).missionGoalId!));
    routes.post(`${base}/missions/:missionGoalId/reviews`, async request => faction(request).reviewMission(params(request).missionGoalId!, missionReviewSchema.parse(request.body)));
    routes.patch(`${base}/missions/:missionGoalId`, async (request) => {
      const body = z.object({ expectedRevision: z.number().int().positive(), mission: missionInputSchema }).strict().parse(request.body);
      return faction(request).reviseMission(params(request).missionGoalId!, body.expectedRevision, body.mission);
    });
  }, { prefix: "/api/runtime" });
}
