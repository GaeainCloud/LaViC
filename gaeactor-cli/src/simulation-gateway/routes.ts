import { randomUUID } from "node:crypto";
import type { FastifyInstance, FastifyReply, FastifyRequest } from "fastify";

import type { GaeactorProvider } from "./provider.js";
import {
  actionCheckSchema,
  bindRequestSchema,
  commandOperationSchema,
  commandRequestSchema,
  controlRequestSchema,
  GatewayError,
  PROTOCOL_VERSION,
} from "./schema.js";

function traceId(request: FastifyRequest): string {
  const header = request.headers["x-trace-id"];
  return typeof header === "string" && header.length > 0 ? header : randomUUID();
}

function credential(request: FastifyRequest): string | undefined {
  return request.headers.authorization?.replace(/^Bearer\s+/i, "");
}

function params(request: FastifyRequest): Record<string, string> {
  return request.params as Record<string, string>;
}

function query(request: FastifyRequest): Record<string, unknown> {
  return request.query as Record<string, unknown>;
}

function sendError(reply: FastifyReply, error: unknown, requestTraceId: string) {
  if (error instanceof GatewayError) {
    return reply.code(error.status).send({ code: error.code, message: error.message, field: error.field,
      retryable: error.retryable, nextStep: error.nextStep, traceId: requestTraceId, commandId: error.commandId });
  }
  const message = error instanceof Error ? error.message : String(error);
  const schema = message.includes("validation") || message.includes("parse");
  return reply.code(schema ? 400 : 503).send({ code: schema ? "SCHEMA_MISMATCH" : "UPSTREAM_UNAVAILABLE",
    message, retryable: !schema, nextStep: schema ? "correct the request" : "retry the same operation", traceId: requestTraceId });
}

export function registerSimulationGatewayRoutes(app: FastifyInstance, provider: GaeactorProvider): void {
  app.get("/v1/health/live", async () => ({ live: true, protocolVersion: PROTOCOL_VERSION }));
  app.get("/v1/health/ready", async (request, reply) => {
    const trace = traceId(request);
    const handshake = await provider.handshake(trace);
    reply.code(handshake.readyForActive ? 200 : 503);
    return { readyForActive: handshake.readyForActive, engineReachable: handshake.engineReachable,
      protocolVersion: PROTOCOL_VERSION, traceId: trace, capabilities: handshake.capabilities };
  });
  app.get("/v1/handshake", async (request, reply) => {
    const trace = traceId(request);
    const versions = typeof query(request).versions === "string" ? String(query(request).versions).split(",") : [PROTOCOL_VERSION];
    if (!versions.includes(PROTOCOL_VERSION)) return reply.code(426).send({ code: "INCOMPATIBLE_PROTOCOL",
      message: "SimulationGateway major version 1 is required", retryable: false, nextStep: "use protocol 1.0", traceId: trace });
    return provider.handshake(trace);
  });
  app.post("/v1/runs/:runId/bind", async (request, reply) => {
    const trace = traceId(request);
    const parsed = bindRequestSchema.safeParse({ ...(request.body as object), traceId: (request.body as Record<string, unknown>)?.traceId ?? trace });
    if (!parsed.success) return reply.code(400).send({ code: "SCHEMA_MISMATCH", message: parsed.error.message,
      retryable: false, nextStep: "correct the bind request", traceId: trace });
    try { return await provider.bind(params(request).runId!, parsed.data, credential(request)); } catch (error) { return sendError(reply, error, trace); }
  });
  for (const operation of ["inspect", "acquire", "revoke", "release"] as const) {
    app.post(`/v1/runs/:runId/control/${operation}`, async (request, reply) => {
      const trace = traceId(request);
      const parsed = controlRequestSchema.safeParse({ ...(request.body as object), traceId: (request.body as Record<string, unknown>)?.traceId ?? trace });
      if (!parsed.success) return reply.code(400).send({ code: "SCHEMA_MISMATCH", message: parsed.error.message,
        retryable: false, nextStep: "correct the control request", traceId: trace });
      try { return await provider.control(params(request).runId!, operation, parsed.data, credential(request)); }
      catch (error) { return sendError(reply, error, trace); }
    });
  }
  app.get("/v1/runs/:runId/observation", async (request, reply) => {
    const trace = traceId(request); const q = query(request);
    const sideId = typeof q.sideId === "string" ? q.sideId : "readonly";
    const runFingerprint = typeof q.runFingerprint === "string" ? q.runFingerprint : params(request).runId!;
    const maxAgeMs = Math.max(1, Math.min(60_000, Number(q.maxAgeMs ?? 5000)));
    try { return await provider.observation(params(request).runId!, sideId, runFingerprint, trace, maxAgeMs, credential(request)); }
    catch (error) { return sendError(reply, error, trace); }
  });
  app.get("/v1/runs/:runId/events", async (request, reply) => {
    const trace = traceId(request); const q = query(request);
    if (typeof q.sideId !== "string") return reply.code(400).send({ code: "SCHEMA_MISMATCH", message: "sideId is required",
      field: "sideId", retryable: false, nextStep: "provide sideId", traceId: trace });
    try { return await provider.events(params(request).runId!, q.sideId, typeof q.after === "string" ? q.after : undefined,
      Math.max(1, Math.min(1000, Number(q.pageSize ?? 100))), trace, credential(request)); }
    catch (error) { return sendError(reply, error, trace); }
  });
  app.get("/v1/runs/:runId/actions", async (request, reply) => {
    const trace = traceId(request); const q = query(request);
    try { const catalog = await provider.listActions({ actorId: typeof q.actorId === "string" ? q.actorId : undefined, traceId: trace });
      return { ...catalog, protocolVersion: PROTOCOL_VERSION, traceId: trace, runId: params(request).runId, source: "engine" }; }
    catch (error) { return sendError(reply, error, trace); }
  });
  app.get("/v1/runs/:runId/actions/:actionId", async (request, reply) => {
    const trace = traceId(request);
    try { const contract = await provider.describeAction(params(request).actionId!);
      if (!contract) throw new GatewayError("UPSTREAM_UNAVAILABLE", "engine action contract unavailable", 503, true, "refresh the action catalog");
      return { ...contract, protocolVersion: PROTOCOL_VERSION, traceId: trace, runId: params(request).runId, source: "engine" }; }
    catch (error) { return sendError(reply, error, trace); }
  });
  app.post("/v1/runs/:runId/actions/check", async (request, reply) => {
    const trace = traceId(request);
    const parsed = actionCheckSchema.safeParse({ ...(request.body as object), traceId: (request.body as Record<string, unknown>)?.traceId ?? trace });
    if (!parsed.success) return reply.code(400).send({ code: "SCHEMA_MISMATCH", message: parsed.error.message,
      retryable: false, nextStep: "correct the action request", traceId: trace });
    try { return { protocolVersion: PROTOCOL_VERSION, traceId: trace, runId: params(request).runId, source: "engine",
      ...await provider.checkAction(params(request).runId!, parsed.data, credential(request)) }; }
    catch (error) { return sendError(reply, error, trace); }
  });
  app.post("/v1/runs/:runId/commands", async (request, reply) => {
    const trace = traceId(request);
    const parsed = commandRequestSchema.safeParse({ ...(request.body as object), traceId: (request.body as Record<string, unknown>)?.traceId ?? trace });
    if (!parsed.success) return reply.code(400).send({ code: "SCHEMA_MISMATCH", message: parsed.error.message,
      retryable: false, nextStep: "correct the command request", traceId: trace,
      commandId: (request.body as Record<string, unknown>)?.commandId });
    try { return await provider.submit(params(request).runId!, parsed.data, credential(request)); }
    catch (error) { return sendError(reply, error, trace); }
  });
  app.get("/v1/runs/:runId/commands/:commandId", async (request, reply) => {
    const trace = traceId(request);
    try { return await provider.commandStatus(params(request).runId!, params(request).commandId!, trace, credential(request)); }
    catch (error) { return sendError(reply, error, trace); }
  });
  app.get("/v1/runs/:runId/commands/:commandId/events", async (request, reply) => {
    const trace = traceId(request);
    try { return await provider.commandEvents(params(request).runId!, params(request).commandId!, trace, credential(request)); }
    catch (error) { return sendError(reply, error, trace); }
  });
  for (const operation of ["retire-if-absent", "settle"] as const) {
    app.post(`/v1/runs/:runId/commands/:commandId/${operation}`, async (request, reply) => {
      const trace = traceId(request);
      const parsed = commandOperationSchema.safeParse({ ...(request.body as object), traceId: (request.body as Record<string, unknown>)?.traceId ?? trace });
      if (!parsed.success) return reply.code(400).send({ code: "SCHEMA_MISMATCH", message: parsed.error.message,
        retryable: false, nextStep: "correct the command operation", traceId: trace, commandId: params(request).commandId });
      try { return await provider.commandOperation(params(request).runId!, params(request).commandId!, operation, parsed.data, credential(request)); }
      catch (error) { return sendError(reply, error, trace); }
    });
  }
}
