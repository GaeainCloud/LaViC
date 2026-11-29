import { randomUUID } from "node:crypto";

import type { CommandError, CommandResultEnvelope } from "../schemas/result.js";
import type {
  PrimitiveAction,
  RuntimeBatchCommand,
  RuntimeBatchDispatchRequest,
  RuntimeBatchDispatchResponse,
} from "../schemas/runtime.js";
import type { Dispatcher } from "../routing/dispatcher.js";
import type { RuntimeEventBus, RuntimeStreamEvent } from "./event-bus.js";
import type { RuntimeStateStore } from "./store.js";

function injectRuntimePayloadContext(
  request: RuntimeBatchDispatchRequest,
  payload: Record<string, unknown>,
): Record<string, unknown> {
  return {
    ...payload,
    recordSig: typeof payload.recordSig === "string" ? payload.recordSig : request.recordSig,
  };
}

type BatchDispatchDependencies = {
  dispatcher: Dispatcher;
  eventBus: RuntimeEventBus;
  stateStore: RuntimeStateStore;
};

type CommandAckContext = {
  commandName?: string;
  agentId?: string;
  action?: string;
  params?: Record<string, unknown>;
};

function mapPrimitiveActionToEnvelope(
  request: RuntimeBatchDispatchRequest,
  action: PrimitiveAction,
): unknown {
  if (action.type === "SET_SPEED") {
    return {
      command_id: action.commandId,
      session_id: request.sessionId ?? request.recordSig,
      actor: {
        actor_id: action.agentId,
        actor_type: "agent",
        roles: ["tactic"],
        scopes: ["simulation.write"],
        source_adapter: "runtime-agent",
      },
      name: "simulation.runtime.speed.set",
      version: "v1",
      timing: {
        submitted_at: new Date().toISOString(),
        apply_mode: "immediate",
      },
      execution: {
        dry_run: false,
        idempotency_key: action.idempotencyKey,
        priority: "normal",
      },
      payload: {
        speed: Number(action.params.speed ?? action.params.value ?? 1),
      },
    };
  }

  return {
    command_id: action.commandId,
    session_id: request.sessionId ?? request.recordSig,
    actor: {
      actor_id: action.agentId,
      actor_type: "agent",
      roles: ["tactic"],
      scopes: ["world.write"],
      source_adapter: "runtime-agent",
    },
    name: "world.entity.command.action",
    version: "v1",
    timing: {
      submitted_at: new Date().toISOString(),
      apply_mode: "immediate",
    },
    execution: {
      dry_run: false,
      idempotency_key: action.idempotencyKey,
      priority: "normal",
    },
    payload: {
      agent_id: action.agentId,
      action: action.type,
      recordSig: request.recordSig,
      params: {
        targetId: action.targetId,
        ...action.params,
      },
    },
  };
}

function mapRuntimeCommandToEnvelope(
  request: RuntimeBatchDispatchRequest,
  command: RuntimeBatchCommand,
): unknown {
  const payload =
    command.name === "world.entity.command.action"
      ? injectRuntimePayloadContext(request, command.payload)
      : command.payload;

  return {
    command_id: command.commandId,
    session_id: request.sessionId ?? request.recordSig,
    actor: {
      actor_id: command.actor.actorId,
      actor_type: command.actor.actorType,
      roles: command.actor.roles,
      scopes: command.actor.scopes,
      source_adapter: command.actor.sourceAdapter,
    },
    name: command.name,
    version: command.version,
    timing: {
      submitted_at: new Date().toISOString(),
      apply_mode: "immediate",
    },
    execution: {
      dry_run: command.execution.dryRun,
      idempotency_key: command.execution.idempotencyKey,
      priority: command.execution.priority,
    },
    payload,
  };
}

function buildCommandAckContexts(
  request: RuntimeBatchDispatchRequest,
): CommandAckContext[] {
  const commandContexts = request.commands.map((command) => {
    if (command.name !== "world.entity.command.action") {
      return {
        commandName: command.name,
      };
    }

    const agentId =
      typeof command.payload.agent_id === "string"
        ? command.payload.agent_id
        : Array.isArray(command.payload.entity_ids) &&
            typeof command.payload.entity_ids[0] === "string"
          ? command.payload.entity_ids[0]
          : undefined;

    return {
      commandName: command.name,
      agentId,
      action:
        typeof command.payload.action === "string"
          ? command.payload.action
          : undefined,
      params:
        command.payload.params &&
        typeof command.payload.params === "object" &&
        !Array.isArray(command.payload.params)
          ? (command.payload.params as Record<string, unknown>)
          : undefined,
    };
  });

  const actionContexts = request.actions.map((action) => ({
    commandName:
      action.type === "SET_SPEED"
        ? "simulation.runtime.speed.set"
        : "world.entity.command.action",
    agentId: action.agentId,
    action: action.type,
    params: {
      ...(action.targetId ? { targetId: action.targetId } : {}),
      ...action.params,
    },
  }));

  return [...commandContexts, ...actionContexts];
}

function mapResultStatus(status: CommandResultEnvelope["status"]): string {
  return status.toUpperCase();
}

function mapErrors(errors: CommandError[]): Record<string, unknown>[] {
  return errors.map((error) => ({
    code: error.code,
    message: error.message,
    details: error.details,
  }));
}

function buildCommandAckEvent(
  request: RuntimeBatchDispatchRequest,
  result: CommandResultEnvelope,
): RuntimeStreamEvent {
  return {
    eventId: randomUUID(),
    sessionId: request.sessionId ?? request.recordSig,
    type: "command_ack",
    recordSig: request.recordSig,
    tickId: request.tickId,
    simTime: Date.now() / 1000,
    source: {
      subsystem: "gaeactor-cli",
    },
    payload: {
      commandId: result.command_id,
      status: mapResultStatus(result.status),
      handledBy: result.handled_by,
      policy: result.policy,
      errors: mapErrors(result.errors),
    },
  };
}

export async function handleBatchDispatch(
  request: RuntimeBatchDispatchRequest,
  dependencies: BatchDispatchDependencies,
): Promise<RuntimeBatchDispatchResponse> {
  const envelopes = [
    ...request.commands.map((command) => mapRuntimeCommandToEnvelope(request, command)),
    ...request.actions.map((action) => mapPrimitiveActionToEnvelope(request, action)),
  ];
  const ackContexts = buildCommandAckContexts(request);

  const results: RuntimeBatchDispatchResponse["results"] = [];
  for (const [index, envelope] of envelopes.entries()) {
    const result = await dependencies.dispatcher.dispatch(envelope);
    const ackContext = ackContexts[index] ?? {};
    results.push({
      commandId: result.command_id,
      status: mapResultStatus(result.status),
      handledBy: result.handled_by,
      policy: {
        allowed: result.policy.allowed,
        ruleId: result.policy.rule_id,
      },
      errors: mapErrors(result.errors),
    });

    dependencies.stateStore.appendCommandAck(request.recordSig, {
      commandId: result.command_id,
      status: mapResultStatus(result.status),
      handledBy: result.handled_by,
      policy: {
        allowed: result.policy.allowed,
        ruleId: result.policy.rule_id,
      },
      commandName: ackContext.commandName,
      agentId: ackContext.agentId,
      action: ackContext.action,
      params: ackContext.params,
      errors: result.errors,
      timestamp: new Date().toISOString(),
    });

    const event = buildCommandAckEvent(request, result);
    dependencies.stateStore.appendEvent(event);
    dependencies.eventBus.publish(event);
  }

  return {
    recordSig: request.recordSig,
    tickId: request.tickId,
    results,
  };
}
