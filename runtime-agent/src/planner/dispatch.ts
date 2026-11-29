import type { AgentSpec } from "../schemas/agent-spec.js";
import {
  batchDispatchRequestSchema,
  type BatchDispatchRequest,
  type ControlPlaneCommand,
  type PrimitiveAction,
  type ReviewDecision,
  type RuntimeSnapshot,
} from "../schemas/runtime.js";

function compileAction(agent: AgentSpec, action: PrimitiveAction): ControlPlaneCommand {
  return {
    commandId: action.commandId,
    actor: {
      actorId: agent.agentId,
      actorType: "agent",
      roles: [agent.role],
      scopes: agent.requiredScopes,
      sourceAdapter: "runtime-agent",
    },
    name: "world.entity.command.action",
    version: "v1",
    execution: {
      dryRun: false,
      idempotencyKey: action.idempotencyKey,
      priority: action.type === "FIRE" ? "high" : "normal",
    },
    payload: {
      action: action.type,
      agent_id: action.agentId,
      entity_ids: action.targetId ? [action.targetId] : undefined,
      params: action.params,
    },
  };
}

export function compileDispatchRequest(input: {
  agents: AgentSpec[];
  recordSig: string;
  reviewDecision: ReviewDecision;
  snapshot: RuntimeSnapshot;
}): BatchDispatchRequest {
  const commands = [...input.reviewDecision.approvedCommands];

  for (const action of input.reviewDecision.approvedActions) {
    const agent = input.agents.find((entry) => entry.agentId === action.agentId);
    if (!agent) {
      continue;
    }
    commands.push(compileAction(agent, action));
  }

  return batchDispatchRequestSchema.parse({
    recordSig: input.recordSig,
    sessionId: input.snapshot.sessionId,
    tickId: input.reviewDecision.tickId,
    planId: `plan_${input.reviewDecision.tickId}`,
    commands,
  });
}
