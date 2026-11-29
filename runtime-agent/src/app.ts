import { timingSafeEqual } from "node:crypto";
import { resolve } from "node:path";
import { RuntimeStateStore } from "./runtime/runtime-state-store.js";
import Fastify from "fastify";
import pino from "pino";

import { AgentExecutor } from "./agents/executor.js";
import { registerHttpRoutes } from "./api/http/routes.js";
import { RuntimeAuditLogger } from "./audit/runtime-audit.js";
import type { ControlPlaneGateway } from "./control-plane/client.js";
import { assertV1Mode, resolveV1Config } from "./control-plane/v1-config.js";
import { LegacyV1ControlPlane } from "./control-plane/legacy-v1.js";
import { SimulationGatewayClient } from "./control-plane/simulation-gateway.js";
import { createLlmProvider } from "./llm/provider.js";
import {
  runtimeAgentConfigSchema,
  type RuntimeAgentConfig,
} from "./schemas/runtime.js";
import { registerFactionRoutes } from "./api/http/faction-routes.js";
import { BattleRuntimeManager } from "./runtime/battle-runtime.js";
import { RuntimeManager } from "./runtime/runtime-manager.js";
import { FactionModelSettings } from "./runtime/faction-model-settings.js";
import { assertOperatorAuthForServerBinding, isLocalEngineRead } from "./api/http/local-engine-read.js";
import { LegacyFactionSessions } from "./runtime/legacy-faction-sessions.js";
import { registerLegacyFactionRoutes } from "./api/http/legacy-faction-routes.js";

type CreateAppOptions = {
  configPath?: string;
  /** Trusted dependency injection for protocol tests; never exposed through HTTP. */
  controlPlane?: ControlPlaneGateway;
};

export function createApp(config: RuntimeAgentConfig, options: CreateAppOptions = {}) {
  const parsedConfig = runtimeAgentConfigSchema.parse(config);
  assertOperatorAuthForServerBinding(parsedConfig.server.host, process.env.RUNTIME_AGENT_API_TOKEN);
  const controlPlaneMode = assertV1Mode(parsedConfig.controlPlane.mode);
  const logger = pino({
    level: parsedConfig.logging.level,
  });
  const app = Fastify({
    loggerInstance: logger,
  });

  const controlPlane = options.controlPlane ?? (controlPlaneMode === "legacy-v1"
    ? new LegacyV1ControlPlane({
      ...resolveV1Config(parsedConfig.controlPlane),
      recordSig: process.env.CONTROL_PLANE_RECORD_SIG ?? "v1-startup",
      requestTimeoutMs: parsedConfig.controlPlane.requestTimeoutMs,
      logger,
    })
    : new SimulationGatewayClient(parsedConfig.controlPlane));
  const llmProvider = createLlmProvider(parsedConfig);
  const agentExecutor = new AgentExecutor({ provider: llmProvider, logger });
  const audit = new RuntimeAuditLogger(parsedConfig.logging.auditFilePath);
  const runtimeManager = new RuntimeManager({
    controlPlane,
    agentExecutor,
    llmProvider,
    audit,
    logger,
    config: parsedConfig,
    configPath: options.configPath,
  });
  const legacyFactions = new LegacyFactionSessions(controlPlane, (gateway, scope) => new RuntimeManager({
    controlPlane: gateway, agentExecutor, llmProvider, audit, logger, config: parsedConfig,
    configPath: options.configPath, factionScope: scope,
  }), () => {
    if (runtimeManager.listSessions().sessions.some(session => session.status === "running"))
      throw new Error("UNSCOPED_RUNTIME_RUNNING: stop the unscoped session before binding factions");
  }, (connection, recordSig) => {
    if (!("hubUrl" in connection) || !connection.hubUrl || !connection.hubManagerUrl) throw new Error("LEGACY_V1_ENDPOINTS_REQUIRED");
    return new LegacyV1ControlPlane({ hubUrl: connection.hubUrl, hubManagerUrl: connection.hubManagerUrl,
      wsUrl: connection.wsUrl, recordSig, strictObservations: true,
      requestTimeoutMs: parsedConfig.controlPlane.requestTimeoutMs, logger });
  }, !options.controlPlane);

  const stateStore = new RuntimeStateStore(process.env.RUNTIME_AGENT_STATE_DB ?? (process.env.NODE_ENV === "test" ? ":memory:" : resolve(".runtime/faction-state.sqlite")));
  const factionModel = new FactionModelSettings(parsedConfig, logger,
    process.env.RUNTIME_AGENT_FACTION_LLM_CONFIG ?? (process.env.NODE_ENV === "test" ? undefined : resolve(".runtime/faction-llm.json")));
  const battleManager = new BattleRuntimeManager((recordSig, connection, providerEndpoint) => {
    if (controlPlaneMode !== "legacy-v1" || providerEndpoint || connection?.providerEndpoint) {
      return new SimulationGatewayClient({ ...parsedConfig.controlPlane,
        baseUrl: providerEndpoint ?? connection?.providerEndpoint ?? parsedConfig.controlPlane.baseUrl, mode: "v1" });
    }
    return new LegacyV1ControlPlane({
      ...(connection ? { hubUrl: connection.hubUrl, hubManagerUrl: connection.hubManagerUrl, wsUrl: connection.wsUrl } : resolveV1Config(parsedConfig.controlPlane)),
      iffcode: undefined, recordSig, strictObservations: true, logger,
      requestTimeoutMs: parsedConfig.controlPlane.requestTimeoutMs,
    });
  }, factionModel, { store: stateStore, adminToken: process.env.GAEACTOR_RUNTIME_ADMIN_TOKEN, workspaceRoot: parsedConfig.workspaces.root });
  app.addHook("onReady", async () => { await factionModel.initialize(); await battleManager.recover(); });
  app.addHook("onRequest", async (request, reply) => {
    const token = process.env.RUNTIME_AGENT_API_TOKEN;
    if (token && request.url.startsWith("/api/") && !isLocalEngineRead(request)) {
      const provided = request.headers.authorization?.replace(/^Bearer /, "") ?? "";
      if (Buffer.byteLength(provided) !== Buffer.byteLength(token) || !timingSafeEqual(Buffer.from(provided), Buffer.from(token))) return reply.code(401).send({ code: "OPERATOR_AUTH_REQUIRED" });
    }
    const workspaceLoad = request.method === "POST" && request.url.split("?")[0] === "/api/runtime/agent-workspaces";
    const factionRoute = request.url.startsWith("/api/runtime/legacy-factions");
    if (legacyFactions.active && !factionRoute) {
      const path = request.url.split("?")[0];
      if (path === "/api/runtime/battles" && request.method === "POST")
        return reply.code(409).send({ code: "RUNTIME_CONTROL_OWNED" });
      if (path.startsWith("/api/runtime/sessions") || path === "/api/runtime/world-state" || path === "/api/runtime/status")
        return reply.code(409).send({ code: "FACTION_SCOPE_REQUIRED" });
      if (path === "/api/runtime/debug/llm") {
        const query = new URL(request.url, "http://localhost").searchParams;
        const factionId = query.get("factionId") ?? "";
        let scope;
        try { scope = legacyFactions.scope(factionId); } catch { return reply.code(403).send({ code: "FACTION_SCOPE_REQUIRED" }); }
        if (query.get("recordSig") !== JSON.stringify([scope.recordSig, scope.battleRunId, scope.factionId]))
          return reply.code(403).send({ code: "FACTION_SCOPE_REQUIRED" });
      }
    }
    if (battleManager.protected() && !workspaceLoad && !request.url.startsWith("/api/runtime/battles") && !["GET", "HEAD", "OPTIONS"].includes(request.method)) {
      return reply.code(409).send({ code: "RUNTIME_CONTROL_OWNED" });
    }
  });
  app.decorate("battleRuntimeManager", battleManager);
  app.decorate("runtimeManager", runtimeManager);
  app.decorate("legacyFactionSessions", legacyFactions);
  app.addHook("onClose", async () => {
    await battleManager.close();
    await legacyFactions.release();
    await runtimeManager.close();
    stateStore.close();
  });

  void registerHttpRoutes(app, runtimeManager);
  void registerLegacyFactionRoutes(app, legacyFactions);
  void registerFactionRoutes(app, battleManager, undefined, {
    workspaceRoot: parsedConfig.workspaces.root, connection: controlPlaneMode === "legacy-v1" ? {
      ...resolveV1Config(parsedConfig.controlPlane), lavicBaseUrl: parsedConfig.controlPlane.lavicBaseUrl,
    } : { providerEndpoint: parsedConfig.controlPlane.baseUrl },
    modelSettings: factionModel,
    probe: async () => controlPlane.healthCheck(),
    probeConnection: async connection => {
      if (connection.providerEndpoint) return new SimulationGatewayClient({ ...parsedConfig.controlPlane, baseUrl: connection.providerEndpoint, mode: "v1" }).healthCheck();
      const gateway = new LegacyV1ControlPlane({ hubUrl: connection.hubUrl, hubManagerUrl: connection.hubManagerUrl, wsUrl: connection.wsUrl,
        recordSig: "v1-connection-check", requestTimeoutMs: 5000 });
      try { return await gateway.healthCheck(); } finally { gateway.close(); }
    },
  });

  return app;
}
