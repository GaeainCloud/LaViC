import type { FastExecutor, FastExecutorInput, FastExecutorOutput } from "../fast-executor.js";
import type { ControlPlaneCommand, Proposal } from "../../schemas/runtime.js";
import type { TodoItem } from "../todo-types.js";

/**
 * FlightProfileExecutor — maintains heading/speed/height from plan goal params.
 * Goal type: "flight-profile"
 * Generic: reads desired heading/speed/height from goal.params, emits
 * Heading/Height/Speed commands if not already satisfied.
 */
export class FlightProfileExecutor implements FastExecutor {
  readonly executorId = "flight-profile-executor";
  readonly handlesGoalTypes = ["flight-profile", "maintain-flight-profile"];
  readonly handlesTodoTypes = ["flight-profile", "maintain-flight-profile"];

  execute(ctx: FastExecutorInput): FastExecutorOutput {
    const goalData = (ctx.planGoal.data ?? {}) as Record<string, unknown>;
    const goals = Array.isArray(goalData.goals) ? goalData.goals : [];
    const goal = goals.find(
      (g: Record<string, unknown>) => g.type === "flight-profile" || g.id === "maintain-flight-profile",
    ) as Record<string, unknown> | undefined;
    if (!goal) return this.#empty(ctx.tickId);

    const params = (goal.params ?? goal.desired ?? {}) as Record<string, unknown>;
    const desiredHeading = typeof params.heading === "number" ? params.heading : undefined;
    const desiredSpeed = typeof params.speed === "number" ? params.speed : undefined;
    const desiredHeight = typeof params.height === "number" ? params.height : undefined;
    if (!desiredHeading && !desiredSpeed && !desiredHeight) {
      return this.#empty(ctx.tickId, "flight-profile has no desired heading/speed/height");
    }

    // Find the platform to control
    const platformSelector = (goal.platformSelector ?? goal.subject) as Record<string, unknown> | undefined;
    const label = typeof platformSelector?.label === "string" ? platformSelector.label : undefined;
    const platforms = ctx.snapshot.platforms ?? [];

    const platform = label
      ? platforms.find((p: Record<string, unknown>) => {
          const l = String(p.label ?? p.displayName ?? p.instanceName ?? "");
          return l.toLowerCase().includes(label.toLowerCase());
        })
      : platforms[0];

    if (!platform) {
      const selector = label ? `label:${label}` : "first available platform";
      return this.#empty(ctx.tickId, `waiting for platform matching ${selector}`);
    }
    const platformId = String((platform as Record<string, unknown>).agentId ?? (platform as Record<string, unknown>).id ?? "unknown");

    const commands: ControlPlaneCommand[] = [];
    const heading = Number((platform as Record<string, unknown>).heading ?? (platform as Record<string, unknown>).azimuth ?? 0);
    const speed = Number((platform as Record<string, unknown>).speed ?? 0);
    const height = Number((platform as Record<string, unknown>).height ?? (platform as Record<string, unknown>).hgt ?? (platform as Record<string, unknown>).alt ?? 0);

    // Check execution records to avoid duplicates
    const alreadyDone = (action: string) =>
      ctx.executionMemory.some(
        (e) =>
          e.agentId === platformId &&
          e.action === action &&
          ["accepted", "applied", "success", "completed", "ok", "pending"].includes(
            String(e.status ?? "").toLowerCase(),
          ),
      );

    if (desiredHeading !== undefined && !alreadyDone("Heading")) {
      const tolerance = (typeof params.headingTolerance === "number" ? params.headingTolerance : 5) as number;
      if (Math.abs(heading - desiredHeading) > tolerance) {
        commands.push(this.#makeCommand(ctx.tickId, platformId, "Heading", { heading: desiredHeading }));
      }
    }
    if (commands.length === 0 && desiredSpeed !== undefined && !alreadyDone("Speed")) {
      const tolerance = (typeof params.speedTolerance === "number" ? params.speedTolerance : 5) as number;
      if (Math.abs(speed - desiredSpeed) > tolerance) {
        commands.push(this.#makeCommand(ctx.tickId, platformId, "Speed", { speed: desiredSpeed }));
      }
    }
    if (commands.length === 0 && desiredHeight !== undefined && !alreadyDone("Height")) {
      const tolerance = (typeof params.heightTolerance === "number" ? params.heightTolerance : 25) as number;
      if (Math.abs(height - desiredHeight) > tolerance) {
        commands.push(this.#makeCommand(ctx.tickId, platformId, "Height", { height: desiredHeight }));
      }
    }

    if (commands.length === 0) {
      return this.#empty(ctx.tickId, "flight-profile already satisfied");
    }

    const proposals: Proposal[] = [
      {
        proposalId: `fp_${this.executorId}_${ctx.tickId}`,
        agentId: this.executorId,
        tickId: ctx.tickId,
        type: "command",
        confidence: 0.99,
        rationale: `maintaining flight profile: heading=${desiredHeading ?? "-"} speed=${desiredSpeed ?? "-"} height=${desiredHeight ?? "-"}`,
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
        notes: ["flight profile auto-approved"],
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
              type: "flight-profile",
              params: todo.executorParams,
              desired: todo.executorParams.desired ?? todo.executorParams,
              platformSelector: todo.executorParams.platformSelector,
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
    const cid = `fp_${this.executorId}_${agentId}_${action}_${tickId}`;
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
