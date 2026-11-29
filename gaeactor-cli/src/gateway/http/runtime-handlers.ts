import type { FastifyReply, FastifyRequest } from "fastify";

import { buildRuntimeCapabilitySnapshot } from "../../capabilities/registry.js";
import type { AppConfig } from "../../config/env.js";
import type { Dispatcher } from "../../routing/dispatcher.js";
import {
  runtimeAuditTickRequestSchema,
  runtimeBatchDispatchRequestSchema,
  runtimeSnapshotQuerySchema,
} from "../../schemas/runtime.js";
import type { RuntimeEventBus } from "../../runtime/event-bus.js";
import { handleBatchDispatch } from "../../runtime/dispatch.js";
import { getCommandSchemaDescriptor } from "../../runtime/schema.js";
import type { RuntimeSnapshotService } from "../../runtime/snapshot.js";
import type { RuntimeStateStore } from "../../runtime/store.js";

type RuntimeHandlerDependencies = {
  config: AppConfig;
  dispatcher: Dispatcher;
  eventBus: RuntimeEventBus;
  snapshotService: RuntimeSnapshotService;
  stateStore: RuntimeStateStore;
};

export function createRuntimeSnapshotHandler(
  snapshotService: RuntimeSnapshotService,
) {
  return async function runtimeSnapshotHandler(
    request: FastifyRequest,
    reply: FastifyReply,
  ) {
    const query = runtimeSnapshotQuerySchema.safeParse(request.query);
    if (!query.success) {
      reply.code(400);
      return {
        error: "invalid_query",
        details: query.error.issues,
      };
    }

    return snapshotService.getSnapshot(query.data.recordSig, query.data.view);
  };
}

export function createRuntimeBatchDispatchHandler(
  dependencies: Pick<
    RuntimeHandlerDependencies,
    "dispatcher" | "eventBus" | "stateStore"
  >,
) {
  return async function runtimeBatchDispatchHandler(
    request: FastifyRequest,
    reply: FastifyReply,
  ) {
    const body = runtimeBatchDispatchRequestSchema.safeParse(request.body);
    if (!body.success) {
      reply.code(400);
      return {
        error: "invalid_batch_dispatch",
        details: body.error.issues,
      };
    }

    return handleBatchDispatch(body.data, dependencies);
  };
}

export function createRuntimeAuditTickHandler(stateStore: RuntimeStateStore) {
  return async function runtimeAuditTickHandler(
    request: FastifyRequest,
    reply: FastifyReply,
  ) {
    const body = runtimeAuditTickRequestSchema.safeParse(request.body);
    if (!body.success) {
      reply.code(400);
      return {
        error: "invalid_tick_audit",
        details: body.error.issues,
      };
    }

    stateStore.storeTickAudit(body.data);
    return {
      recordSig: body.data.recordSig,
      tickId: body.data.tickId,
      status: "stored",
    };
  };
}

export function createRuntimeCapabilitiesHandler(
  config: AppConfig,
  dispatcher: Dispatcher,
) {
  return async function runtimeCapabilitiesHandler() {
    return buildRuntimeCapabilitySnapshot(config, dispatcher);
  };
}

export function createRuntimeSchemaHandler(dispatcher: Dispatcher) {
  return async function runtimeSchemaHandler(
    request: FastifyRequest<{ Params: { name: string } }>,
    reply: FastifyReply,
  ) {
    const descriptor = getCommandSchemaDescriptor(request.params.name);
    if (!descriptor) {
      reply.code(404);
      return {
        error: "schema_not_found",
        name: request.params.name,
      };
    }

    const capabilitySnapshot = dispatcher.getCapabilitySnapshot();
    return {
      ...descriptor,
      supported: capabilitySnapshot.capabilities[descriptor.name] ?? false,
    };
  };
}
