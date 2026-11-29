import { z } from "zod";
import type { FastifyInstance } from "fastify";
import { FactionError, factionDefinitionSchema } from "../../runtime/faction-registry.js";
import { v1ConnectionSchema } from "../../control-plane/v1-binding-discovery.js";
import type { LegacyFactionSessions } from "../../runtime/legacy-faction-sessions.js";

const bindSchema = z.object({
  recordSig: z.string().min(1), workspacePath: z.string().min(1),
  factions: z.array(factionDefinitionSchema).min(1),
  factionWorkspaces: z.array(z.object({ factionId: z.string().min(1), workspacePath: z.string().min(1) })).optional(),
  connection: v1ConnectionSchema.optional(),
}).strict();
const idSchema = z.object({ factionId: z.string().min(1) });
const tickSchema = z.object({ factionId: z.string().min(1), tickId: z.coerce.number().int().nonnegative() });
const taskGoalSchema = z.object({ factionId: z.string().min(1), taskGoalId: z.string().min(1) });
const querySchema = z.object({ limit: z.coerce.number().int().positive().max(50).optional() });

export async function registerLegacyFactionRoutes(app: FastifyInstance<any, any, any, any, any>, hub: LegacyFactionSessions) {
  await app.register(async routes => {
  routes.setErrorHandler((error, _request, reply) => {
    if (error instanceof z.ZodError) return reply.code(400).send({ code: "INVALID_REQUEST", message: error.message });
    if (error instanceof FactionError) return reply.code(409).send({ code: error.code, message: error.message });
    if (error instanceof Error && error.message.startsWith("FINAL_GOAL_REQUIRED"))
      return reply.code(409).send({ code: "FINAL_GOAL_REQUIRED", message: error.message });
    if (error instanceof Error && error.message.startsWith("WORKSPACE_CHANGED_REATTACH_REQUIRED"))
      return reply.code(409).send({ code: "WORKSPACE_CHANGED_REATTACH_REQUIRED", message: error.message });
    if (error instanceof Error && error.message.startsWith("LLM_UNAVAILABLE"))
      return reply.code(409).send({ code: "LLM_UNAVAILABLE", message: error.message });
    routes.log.error({ err: error }, "legacy faction request failed");
    return reply.code(503).send({ code: "LEGACY_FACTION_RUNTIME_UNAVAILABLE", message: error instanceof Error ? error.message : "unknown error" });
  });
  routes.get("/api/runtime/legacy-factions", async () => hub.list());
  routes.get("/api/runtime/legacy-factions/connection", async () => hub.connectionStatus());
  routes.post("/api/runtime/legacy-factions/bind", async request => hub.bind(bindSchema.parse(request.body)));
  routes.post("/api/runtime/legacy-factions/add", async request => {
    const body = z.object({ factionId: z.string().min(1), workspacePath: z.string().min(1) }).strict().parse(request.body);
    return hub.addFaction(body.factionId, body.workspacePath);
  });
  routes.post("/api/runtime/legacy-factions/release", async () => { await hub.release(); return { released: true }; });

  const base = "/api/runtime/legacy-factions/:factionId";
  const manager = (request: { params: unknown }) => {
    const { factionId } = idSchema.parse(request.params);
    const scope = hub.scope(factionId);
    return { runtime: hub.manager(factionId), scope };
  };
  routes.post(`${base}/start`, async request => {
    const { factionId } = idSchema.parse(request.params);
    const body = z.object({ autoWorldTick: z.boolean().default(true), autoDecision: z.boolean().default(false),
      freshBattle: z.boolean().default(false) }).parse(request.body ?? {});
    return hub.startFaction(factionId, body);
  });
  routes.post(`${base}/start-decision`, async request => {
    const { runtime, scope } = manager(request);
    const body = z.object({ runOnce: z.boolean().default(true) }).parse(request.body ?? {});
    return { ...await runtime.startDecision({ recordSig: scope.recordSig, ...body }), scope };
  });
  routes.post(`${base}/final-goal`, async request => {
    const { runtime, scope } = manager(request);
    const body = z.object({ objective: z.string().trim().min(1).max(5000) }).strict().parse(request.body);
    return runtime.setFinalGoal(scope.recordSig, body.objective);
  });
  routes.post(`${base}/stop`, async request => {
    const { runtime, scope } = manager(request);
    return { ...await runtime.stopSession({ recordSig: scope.recordSig }), scope };
  });
  routes.get(`${base}/state`, async request => {
    const { runtime, scope } = manager(request);
    return { ...runtime.getSessionState(scope.recordSig), scope };
  });
  routes.get(`${base}/ticks`, async request => {
    const { runtime, scope } = manager(request);
    return runtime.getRecentTickSummaries(scope.recordSig, querySchema.parse(request.query).limit ?? 20);
  });
  routes.get(`${base}/ticks/:tickId`, async request => {
    const { factionId, tickId } = tickSchema.parse(request.params);
    const scope = hub.scope(factionId);
    return hub.manager(factionId).getTickDetail(scope.recordSig, tickId);
  });
  routes.get(`${base}/blackboard`, async request => {
    const { runtime, scope } = manager(request);
    return runtime.getBlackboardState(scope.recordSig);
  });
  routes.get(`${base}/task-goals`, async request => {
    const { runtime, scope } = manager(request);
    return runtime.refreshTaskGoalState(scope.recordSig);
  });
  routes.post(`${base}/task-goals/:taskGoalId/approval`, async request => {
    const { factionId, taskGoalId } = taskGoalSchema.parse(request.params);
    const scope = hub.scope(factionId);
    const body = z.object({
      decision: z.enum(["approve", "reject"]),
      reason: z.string().trim().max(1000).optional(),
    }).strict().parse(request.body ?? {});
    return hub.manager(factionId).resolveTaskGoalApproval({
      recordSig: scope.recordSig,
      taskGoalId,
      decision: body.decision,
      decidedBy: "legacy-command-center-operator",
      reason: body.reason,
    });
  });
  routes.get(`${base}/decision-flow`, async request => {
    const { runtime, scope } = manager(request);
    return runtime.getTaskGoalDecisionFlow(scope.recordSig, querySchema.parse(request.query).limit ?? 20);
  });
  routes.get(`${base}/model-usage`, async request => manager(request).runtime.getModelUsage());
  routes.get(`${base}/executors`, async request => {
    const { runtime, scope } = manager(request);
    if (runtime.listSessions().sessions.length === 0) {
      const world = await runtime.fetchWorldSnapshot(scope.recordSig);
      return world.executorState;
    }
    return runtime.refreshExecutorState(scope.recordSig);
  });
  routes.get(`${base}/slow-decision`, async request => {
    const { runtime, scope } = manager(request);
    return runtime.getSlowDecisionState(scope.recordSig);
  });
  routes.get(`${base}/world-state`, async request => {
    const { runtime, scope } = manager(request);
    return runtime.fetchWorldSnapshot(scope.recordSig);
  });
  routes.get(`${base}/events`, async request => {
    const { runtime, scope } = manager(request);
    return runtime.getSessionEvents(scope.recordSig, querySchema.parse(request.query).limit ?? 20);
  });
  });
}
