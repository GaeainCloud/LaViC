import type { FastifyReply, FastifyRequest } from "fastify";

import type { Dispatcher } from "../../routing/dispatcher.js";
import type { CapabilitySnapshot } from "../../capabilities/registry.js";

export function createHealthHandler(capabilities: CapabilitySnapshot) {
  return async function healthHandler() {
    return {
      status: "ok",
      backend: capabilities.backend,
      version: capabilities.version,
      timestamp: new Date().toISOString(),
    };
  };
}

export function createCapabilitiesHandler(capabilities: CapabilitySnapshot) {
  return async function capabilitiesHandler() {
    return capabilities;
  };
}

function mapCommandResultStatusToHttpCode(status: string): number {
  switch (status) {
    case "applied":
    case "accepted":
      return 200;
    case "rejected":
      return 400;
    case "unsupported":
      return 501;
    default:
      return 500;
  }
}

export function createCommandHandler(dispatcher: Dispatcher) {
  return async function commandHandler(
    request: FastifyRequest,
    reply: FastifyReply,
  ) {
    const result = await dispatcher.dispatch(request.body);
    reply.code(mapCommandResultStatusToHttpCode(result.status));
    return result;
  };
}
