import type { FastExecutor, FastExecutorInput, FastExecutorOutput, ToolMdConfig } from "../fast-executor.js";
import type { ControlPlaneCommand, Proposal } from "../../schemas/runtime.js";
import type { TodoItem } from "../todo-types.js";

/**
 * TargetBindingExecutor — selects targets based on tool.md entity actions
 * and emits binding/assignment commands.
 *
 * Goal type: "target-binding" or any goal with a 'targetTypes' param.
 * Generic: reads tool.md to find which entity can handle which trigger,
 * then matches snapshot targets/tracks to eligible entities.
 */
export class TargetBindingExecutor implements FastExecutor {
  readonly executorId = "target-binding-executor";
  readonly handlesGoalTypes = ["strike", "target-binding", "target"];
  readonly handlesTodoTypes = ["target-binding", "strike-detected-target"];

  execute(ctx: FastExecutorInput): FastExecutorOutput {
    const goalData = (ctx.planGoal.data ?? {}) as Record<string, unknown>;
    const goals = Array.isArray(goalData.goals) ? goalData.goals as Record<string, unknown>[] : [];
    // Find any goal with targetTypes or a target/strike type
    const goal = goals.find(
      (g: Record<string, unknown>) =>
        this.handlesGoalTypes.some((t) => g.type === t || String(g.id ?? "").includes(t)),
    );
    if (!goal) return this.#empty(ctx.tickId);

    const params = (goal.params ?? {}) as Record<string, unknown>;
    const targetTypes = Array.isArray(params.targetTypes) ? params.targetTypes as string[] : [];
    const assignBeforeStrike = params.assignBeforeStrike !== false;
    const assetLabels = Array.isArray(params.strikeAssetLabels ?? params.assetLabels)
      ? (params.strikeAssetLabels ?? params.assetLabels) as string[]
      : [];

    // Find detectable targets from snapshot
    const targets = (ctx.snapshot.targets ?? []) as Array<Record<string, unknown>>;
    const tracks = (ctx.snapshot.tracks ?? []) as Array<Record<string, unknown>>;

    const allCandidates = [...targets, ...tracks].filter((t: Record<string, unknown>) => {
      if (targetTypes.length === 0) return true;
      const ttype = String(t.targetType ?? t.type ?? t.typeName ?? "").toLowerCase();
      return targetTypes.some((tt: string) => ttype.includes(tt.toLowerCase()));
    });

    if (allCandidates.length === 0) return this.#empty(ctx.tickId, "no matching targets found");

    // Find source (observer) platform from tool.md
    const sourcePlatformId = String(
      allCandidates[0]?.sourceAgentId ?? allCandidates[0]?.detectedBy ?? "",
    );
    const sourceEntity = ctx.toolConfig.findEntityByInstanceId(sourcePlatformId);

    if (!sourceEntity && !assetLabels.length) {
      return this.#empty(ctx.tickId, "no source entity for target binding");
    }

    const commands: ControlPlaneCommand[] = [];
    let alreadyBoundCount = 0;

    for (const target of allCandidates) {
      const targetId = String(target.targetId ?? target.id ?? "");
      if (!targetId) continue;

      // Check if already bound/struck
      const alreadyBound = ctx.executionMemory.some(
        (e) => e.action === "ASSIGN_HANDLE_AGENTS" && e.targetId === targetId && e.status === "accepted",
      );
      if (alreadyBound) {
        alreadyBoundCount += 1;
        continue;
      }

      // Find handle agent IDs from target
      const handleAgentIds = (
        (target.handleAgentIds ?? target.handleagentsId ?? target.weaponIds ?? target.missileIds) as string[] | undefined
      ) ?? [];

      if (assignBeforeStrike && handleAgentIds.length > 0) {
        for (const haId of handleAgentIds) {
          commands.push(this.#makeCommand(ctx.tickId, sourcePlatformId, "ASSIGN_HANDLE_AGENTS", {
            targetId,
            handleAgentIds: [haId],
          }));
        }
      }
    }

    if (commands.length === 0) {
      return this.#empty(
        ctx.tickId,
        alreadyBoundCount >= allCandidates.length
          ? "all targets already bound"
          : "no handle agents available",
      );
    }

    const proposals: Proposal[] = [
      {
        proposalId: `tb_${this.executorId}_${ctx.tickId}`,
        agentId: this.executorId,
        tickId: ctx.tickId,
        type: "command",
        confidence: 0.95,
        rationale: `binding ${commands.length} handle assignments for ${allCandidates.length} targets`,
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
        notes: ["target binding auto-approved"],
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
              type: "target-binding",
              params: todo.executorParams,
            },
          ],
        },
      },
    });
  }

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

  #makeCommand(tickId: number, agentId: string, action: string, params: Record<string, unknown>): ControlPlaneCommand {
    const cid = `tb_${this.executorId}_${agentId}_${action}_${tickId}`;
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
