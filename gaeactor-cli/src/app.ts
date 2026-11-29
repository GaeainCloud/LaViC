import path from "node:path";

import Fastify from "fastify";

import { createAuditLoggers } from "./audit/logger.js";
import { buildCapabilitySnapshot, type CapabilitySnapshot } from "./capabilities/registry.js";
import type { AppConfig } from "./config/env.js";
import { EnvIpcAdapter } from "./env-ipc-adapter.js";
import { HubHttpAdapter } from "./adapters/hub-http/client.js";
import { registerHttpRoutes } from "./gateway/http/routes.js";
import { registerRuntimeHttpRoutes } from "./gateway/http/runtime-routes.js";
import { Dispatcher } from "./routing/dispatcher.js";
import type { AdapterKey } from "./command/registry.js";
import type { CommandAdapter } from "./routing/router.js";
import { RuntimeEventBus } from "./runtime/event-bus.js";
import { RuntimeSnapshotService } from "./runtime/snapshot.js";
import { RuntimeStateStore } from "./runtime/store.js";
import { RuntimeWsServer } from "./runtime/ws-server.js";
import { AgentCommandService } from "./agent-command/service.js";
import { HubEndpointResolver } from "./hub/endpoint-resolver.js";
import { GaeactorProvider } from "./simulation-gateway/provider.js";
import { registerSimulationGatewayRoutes } from "./simulation-gateway/routes.js";

export type AppContext = {
  app: ReturnType<typeof Fastify>;
  dispatcher: Dispatcher;
  capabilities: CapabilitySnapshot;
};

export function buildApp(config: AppConfig): AppContext {
  const hubEndpointResolver = new HubEndpointResolver({
    configuredBaseUrl: config.hubBaseUrl,
    autoDiscover: config.hubAutoDiscover ?? false,
  });
  const { auditLogger } = createAuditLoggers(
    config.logLevel,
    config.auditFilePath,
  );

  const adapters = new Map<AdapterKey, CommandAdapter>([
    [
      "env-ipc",
      new EnvIpcAdapter({
        socketPath: config.envSocketPath,
        timeoutMs: config.envRequestTimeoutMs,
      }),
    ],
    [
      "hub-http",
      new HubHttpAdapter({
        baseUrl: config.hubBaseUrl,
        baseUrlResolver: hubEndpointResolver,
        timeoutMs: config.hubTimeoutMs,
        coreBaseUrl: config.coreBaseUrl,
        coreTimeoutMs: config.coreTimeoutMs,
      }),
    ],
  ]);

  const dispatcher = new Dispatcher({
    adapters,
    auditLogger,
  });
  const capabilities = buildCapabilitySnapshot(adapters);
  const agentCommands = new AgentCommandService({
    engineBaseUrl: config.hubBaseUrl,
    engineBaseUrlResolver: hubEndpointResolver,
    timeoutMs: config.hubTimeoutMs,
  });
  const stateStore = new RuntimeStateStore({
    runtimeAuditFilePath: path.join(
      path.dirname(config.auditFilePath),
      "runtime-ticks.ndjson",
    ),
  });
  const eventBus = new RuntimeEventBus();
  const snapshotService = new RuntimeSnapshotService({
    config,
    hubBaseUrlResolver: hubEndpointResolver,
    stateStore,
  });

  const app = Fastify({
    logger: {
      level: config.logLevel,
    },
  });

  registerHttpRoutes(app, dispatcher, capabilities, agentCommands);
  registerRuntimeHttpRoutes(app, {
    config,
    dispatcher,
    eventBus,
    snapshotService,
    stateStore,
  });
  registerSimulationGatewayRoutes(app, new GaeactorProvider({
    config,
    snapshots: snapshotService,
    commands: agentCommands,
  }));

  const runtimeWsServer = new RuntimeWsServer({
    eventBus,
    stateStore,
  });
  runtimeWsServer.attach(app.server);

  app.addHook("onClose", async () => {
    await runtimeWsServer.close();
  });

  app.setErrorHandler((error, _request, reply) => {
    app.log.error({ err: error }, "Unhandled HTTP error");
    reply.code(500).send({
      status: "failed",
      error: "internal_server_error",
      message: error instanceof Error ? error.message : String(error),
    });
  });

  return {
    app,
    dispatcher,
    capabilities,
  };
}
