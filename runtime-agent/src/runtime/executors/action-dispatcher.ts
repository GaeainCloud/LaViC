import type { FastExecutor, FastExecutorInput, FastExecutorOutput, ToolMdConfig } from "../fast-executor.js";
import type { ControlPlaneCommand, Proposal } from "../../schemas/runtime.js";
import type { TodoItem } from "../todo-types.js";

/**
 * ActionDispatcher — dispatches actions from tool.md for matched entities.
 *
 * Goal type: any action goal with a tool.md trigger.
 * Generic: reads tool.md to find entities with matching actions,
 * checks resource constraints, emits commands.
 */
export class ActionDispatcher implements FastExecutor {
  readonly executorId = "action-dispatcher";
  readonly handlesGoalTypes = ["strike", "action"];
  readonly handlesTodoTypes = ["action", "strike"];

  execute(ctx: FastExecutorInput): FastExecutorOutput {
    const goalData = (ctx.planGoal.data ?? {}) as Record<string, unknown>;
    const goals = Array.isArray(goalData.goals) ? goalData.goals as Record<string, unknown>[] : [];
    const goal = goals.find(
      (g: Record<string, unknown>) =>
        this.handlesGoalTypes.some((t) => String(g.type ?? g.id ?? "").includes(t)),
    );
    if (!goal) return this.#empty(ctx.tickId);

    const params = (goal.params ?? {}) as Record<string, unknown>;
    const trigger = String(params.trigger ?? "target-detected");

    // Find actions from tool.md that match this trigger
    const matchingActions = ctx.toolConfig.findActionsByTrigger(trigger);
    if (matchingActions.length === 0) return this.#empty(ctx.tickId, `no actions for trigger: ${trigger}`);

    // Get target candidates from snapshot
    const targets = (ctx.snapshot.targets ?? []) as Array<Record<string, unknown>>;
    const tracks = (ctx.snapshot.tracks ?? []) as Array<Record<string, unknown>>;
    const allCandidates = [...targets, ...tracks];

    if (allCandidates.length === 0) return this.#empty(ctx.tickId, "no targets to dispatch against");

    const commands: ControlPlaneCommand[] = [];

    for (const target of allCandidates) {
      const targetId = String(target.targetId ?? target.id ?? "");
      const targetType = String(target.targetType ?? target.type ?? target.typeName ?? "");
      if (!targetId) continue;

      // Has this target already been struck?
      const alreadyStruck = ctx.executionMemory.some(
        (e) => e.targetId === targetId && e.status === "accepted" && e.action !== "ASSIGN_HANDLE_AGENTS",
      );
      if (alreadyStruck) continue;

      // Find entity from tool.md that can handle this target type
      const entity = this.#findEntityForTarget(ctx.toolConfig, targetType, trigger);
      if (!entity) continue;

      // Check resource constraints
      const hasResources = this.#checkResources(entity, ctx.snapshot, allCandidates, ctx.executionMemory);
      if (!hasResources) continue;

      // Find a concrete action for this entity->target mapping
      const action = entity.actions.find((a) => a.trigger.includes(trigger));
      if (!action) continue;

      // Determine asset to launch from
      const assetId = this.#findStrikeAsset(ctx, entity, targetId);
      if (!assetId) continue;

      const actionParams = {
        targetId,
        LaunchWpk: (params.launchWpk ?? "route0") as string,
        Location: (target.location ?? target.position ?? target.Location) as Record<string, unknown> | undefined,
        ...action.params,
      };

      commands.push(this.#makeCommand(ctx.tickId, assetId, action.name, actionParams));
    }

    if (commands.length === 0) return this.#empty(ctx.tickId, "no dispatchable commands generated");

    const proposals: Proposal[] = [
      {
        proposalId: `ad_${this.executorId}_${ctx.tickId}`,
        agentId: this.executorId,
        tickId: ctx.tickId,
        type: "command",
        confidence: 0.97,
        rationale: `dispatching ${commands.length} actions (trigger: ${trigger})`,
        actions: [],
        commands,
        artifacts: [],
        consumes: [],
      },
    ];

    return {
      proposals,
      reviewDecision: {
        tickId: ctx.tickId,
        approvedCommands: commands,
        approvedActions: [],
        rejectedActions: [],
        notes: ["action dispatch auto-approved"],
      },
    };
  }

  executeTodo(ctx: FastExecutorInput, todo: TodoItem): FastExecutorOutput {
    return this.execute({
      ...ctx,
      planGoal: {
        name: todo.goalId,
        sourcePath: "blackboard:todo",
        body: todo.description,
        data: {
          goals: [
            {
              id: todo.goalId,
              type: "action",
              params: todo.executorParams,
            },
          ],
        },
      },
    });
  }

  // --- private ---

  #empty(tickId: number, note?: string): FastExecutorOutput {
    return {
      proposals: [],
      reviewDecision: {
        tickId,
        approvedCommands: [],
        approvedActions: [],
        rejectedActions: [],
        notes: note ? [note] : [],
      },
    };
  }

  #findEntityForTarget(toolConfig: ToolMdConfig, _targetType: string, trigger: string) {
    // Find any entity that has an action matching the trigger
    for (const entity of toolConfig.entities) {
      const hasMatchingAction = entity.actions.some((a) => a.trigger.includes(trigger));
      if (hasMatchingAction) return entity;
    }
    return undefined;
  }

  #checkResources(
    _entity: import("../fast-executor.js").ToolMdEntity,
    _snapshot: import("../../schemas/runtime.js").RuntimeSnapshot,
    _targets: Array<Record<string, unknown>>,
    _executionMemory: import("../fast-executor.js").ExecutionRecord[],
  ): boolean {
    // Phase 1: always return true — resource checking comes in Phase 2
    return true;
  }

  #findStrikeAsset(
    ctx: FastExecutorInput,
    entity: import("../fast-executor.js").ToolMdEntity,
    _targetId: string,
  ): string | undefined {
    // Try to find a child entity that carries the strike capability
    const platforms = (ctx.snapshot.platforms ?? []) as Array<Record<string, unknown>>;
    for (const p of platforms) {
      const parentId = String(p.parentAgentId ?? p.parentId ?? p.mountParentId ?? "");
      if (entity.instanceIds.includes(parentId) || parentId === entity.instanceIds[0]) {
        return String(p.agentId ?? p.id ?? "");
      }
    }
    // Fallback: return the entity itself
    return entity.instanceIds[0];
  }

  #makeCommand(tickId: number, agentId: string, action: string, params: Record<string, unknown>): ControlPlaneCommand {
    const cid = `ad_${this.executorId}_${agentId}_${action}_${tickId}`;
    return {
      commandId: cid,
      actor: {
        actorId: agentId,
        actorType: "agent",
        roles: ["runtime_fast_executor"],
        scopes: ["environment.read", "world.write"],
        sourceAdapter: "runtime-agent",
      },
      name: "world.entity.command.action",
      version: "v1",
      execution: { dryRun: false, priority: "high", idempotencyKey: cid },
      payload: { agent_id: agentId, action, params },
    };
  }
}
