import type { FastifyInstance } from "fastify";

import {
  createCapabilitiesHandler,
  createHealthHandler,
} from "./handlers.js";
import {
  createAgentCommandEventsHandler,
  createAgentCommandStatusHandler,
  createAgentCommandValidateHandler,
  createExecutorContractHandler,
  createExecutorListHandler,
  createUnifiedCommandHandler,
} from "./agent-command-handlers.js";
import type { Dispatcher } from "../../routing/dispatcher.js";
import type { CapabilitySnapshot } from "../../capabilities/registry.js";
import type { AgentCommandService } from "../../agent-command/service.js";

export function registerHttpRoutes(
  app: FastifyInstance,
  dispatcher: Dispatcher,
  capabilities: CapabilitySnapshot,
  agentCommands: AgentCommandService,
): void {
  app.get("/health", createHealthHandler(capabilities));
  app.get("/capabilities", createCapabilitiesHandler(capabilities));
  app.get("/executors", createExecutorListHandler(agentCommands));
  app.get(
    "/executors/:executorId/contract",
    createExecutorContractHandler(agentCommands),
  );
  app.post(
    "/commands/validate",
    createAgentCommandValidateHandler(agentCommands),
  );
  app.post("/commands", createUnifiedCommandHandler(dispatcher, agentCommands));
  app.get("/commands/:commandId", createAgentCommandStatusHandler(agentCommands));
  app.get(
    "/commands/:commandId/events",
    createAgentCommandEventsHandler(agentCommands),
  );
}
