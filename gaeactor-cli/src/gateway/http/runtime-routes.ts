import type { FastifyInstance } from "fastify";

import {
  createRuntimeAuditTickHandler,
  createRuntimeBatchDispatchHandler,
  createRuntimeCapabilitiesHandler,
  createRuntimeSchemaHandler,
  createRuntimeSnapshotHandler,
} from "./runtime-handlers.js";
import type { AppConfig } from "../../config/env.js";
import type { Dispatcher } from "../../routing/dispatcher.js";
import type { RuntimeEventBus } from "../../runtime/event-bus.js";
import type { RuntimeSnapshotService } from "../../runtime/snapshot.js";
import type { RuntimeStateStore } from "../../runtime/store.js";

type RuntimeRouteDependencies = {
  config: AppConfig;
  dispatcher: Dispatcher;
  eventBus: RuntimeEventBus;
  snapshotService: RuntimeSnapshotService;
  stateStore: RuntimeStateStore;
};

export function registerRuntimeHttpRoutes(
  app: FastifyInstance,
  dependencies: RuntimeRouteDependencies,
): void {
  app.get(
    "/runtime/snapshot",
    createRuntimeSnapshotHandler(dependencies.snapshotService),
  );
  app.post(
    "/runtime/dispatch/batch",
    createRuntimeBatchDispatchHandler(dependencies),
  );
  app.post(
    "/runtime/audit/tick",
    createRuntimeAuditTickHandler(dependencies.stateStore),
  );
  app.get(
    "/runtime/capabilities",
    createRuntimeCapabilitiesHandler(
      dependencies.config,
      dependencies.dispatcher,
    ),
  );
  app.get(
    "/runtime/schema/commands/:name",
    createRuntimeSchemaHandler(dependencies.dispatcher),
  );
}
