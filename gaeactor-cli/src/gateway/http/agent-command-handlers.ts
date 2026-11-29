import type { FastifyReply, FastifyRequest } from "fastify";

import type { Dispatcher } from "../../routing/dispatcher.js";
import type { AgentCommandService } from "../../agent-command/service.js";

function isAgentCommandBody(body: unknown): boolean {
  return Boolean(
    body &&
      typeof body === "object" &&
      "commandId" in body &&
      "executorId" in body,
  );
}

export function createExecutorListHandler(agentCommands: AgentCommandService) {
  return async function executorListHandler(request: FastifyRequest) {
    const query = request.query as Record<string, unknown>;
    const scope = query.scope === "all" ? "all" : "available";
    const view = query.view === "tree" ? "tree" : "flat";
    const agentId = typeof query.agentId === "string" ? query.agentId : undefined;
    return agentCommands.listExecutors({ agentId, scope, view });
  };
}

export function createExecutorContractHandler(agentCommands: AgentCommandService) {
  return async function executorContractHandler(
    request: FastifyRequest,
    reply: FastifyReply,
  ) {
    const params = request.params as Record<string, unknown>;
    const executorId = typeof params.executorId === "string" ? params.executorId : "";
    const contract = await agentCommands.getContract(executorId);
    if (!contract) {
      reply.code(404);
      return {
        error: "executor_not_found",
        message: `Executor "${executorId}" was not found`,
      };
    }
    return contract;
  };
}

export function createAgentCommandValidateHandler(agentCommands: AgentCommandService) {
  return async function agentCommandValidateHandler(request: FastifyRequest) {
    return agentCommands.validateCommand(request.body);
  };
}

export function createUnifiedCommandHandler(
  dispatcher: Dispatcher,
  agentCommands: AgentCommandService,
) {
  return async function unifiedCommandHandler(
    request: FastifyRequest,
    reply: FastifyReply,
  ) {
    if (!isAgentCommandBody(request.body)) {
      const result = await dispatcher.dispatch(request.body);
      reply.code(mapLegacyCommandResultStatusToHttpCode(result.status));
      return result;
    }

    const status = await agentCommands.submitCommand(request.body);
    // AgentCommand failures are protocol states, not transport failures. Keep
    // the structured status readable by runtime-agent for failed/rejected flows.
    reply.code(200);
    return status;
  };
}

export function createAgentCommandStatusHandler(agentCommands: AgentCommandService) {
  return async function agentCommandStatusHandler(
    request: FastifyRequest,
    reply: FastifyReply,
  ) {
    const params = request.params as Record<string, unknown>;
    const commandId = typeof params.commandId === "string" ? params.commandId : "";
    const status = await agentCommands.getStatus(commandId);
    if (!status) {
      reply.code(404);
      return {
        error: "command_not_found",
        message: `Command "${commandId}" was not found`,
      };
    }
    return status;
  };
}

export function createAgentCommandEventsHandler(agentCommands: AgentCommandService) {
  return async function agentCommandEventsHandler(
    request: FastifyRequest,
    reply: FastifyReply,
  ) {
    const params = request.params as Record<string, unknown>;
    const commandId = typeof params.commandId === "string" ? params.commandId : "";
    const events = await agentCommands.getEvents(commandId);
    if (!events) {
      reply.code(404);
      return {
        error: "command_not_found",
        message: `Command "${commandId}" was not found`,
      };
    }
    return {
      commandId,
      events,
    };
  };
}

function mapLegacyCommandResultStatusToHttpCode(status: string): number {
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
