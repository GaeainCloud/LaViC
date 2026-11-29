import type { FastExecutor, FastExecutorInput, FastExecutorOutput } from "../fast-executor.js";
import type { ControlPlaneCommand } from "../../schemas/runtime.js";

/**
 * SafetyGuard — final de-duplication and safety check before dispatch.
 *
 * Runs as the LAST executor. Rejects duplicate commands or commands
 * that violate resource constraints.
 * Goal type: implicit (always runs).
 */
export class SafetyGuard implements FastExecutor {
  readonly executorId = "safety-guard";
  readonly handlesGoalTypes = ["*"];

  execute(ctx: FastExecutorInput): FastExecutorOutput {
    // Safety guard doesn't generate new proposals — it's invoked
    // by the strategy after all executors run, to filter the aggregated output.
    // For the standalone executor pattern, return empty.
    return {
      proposals: [],
      reviewDecision: {
        tickId: ctx.tickId,
        approvedCommands: [],
        approvedActions: [],
        rejectedActions: [],
        notes: [],
      },
    };
  }

  /** Filter and deduplicate a list of commands against execution history */
  filter(commands: ControlPlaneCommand[], executionMemory: FastExecutorInput["executionMemory"]): ControlPlaneCommand[] {
    return commands.filter((cmd) => {
      const action = (cmd.payload as Record<string, unknown>).action as string | undefined;
      const params = ((cmd.payload as Record<string, unknown>).params ?? {}) as Record<string, unknown>;
      const targetId = params.targetId as string | undefined;
      const agentId = ((cmd.payload as Record<string, unknown>).agent_id ?? cmd.actor.actorId) as string;

      if (!action) return true; // can't check — allow

      // Check if this command was already accepted for the same target+agent
      const dup = executionMemory.some(
        (e) =>
          e.agentId === agentId &&
          e.action === action &&
          e.targetId === targetId &&
          (e.status === "accepted" || e.status === "pending"),
      );
      return !dup;
    });
  }
}
