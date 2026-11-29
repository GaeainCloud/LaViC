import type { FastExecutor, FastExecutorInput, FastExecutorOutput } from "../fast-executor.js";
import { buildHybridFastDecision } from "../hybrid-decision.js";
import type { TodoItem } from "../todo-types.js";

/**
 * AirStrikeExecutor — wraps the existing buildHybridFastDecision()
 * as a FastExecutor for backward compatibility.
 *
 * Handles legacy air strike plan goals by delegating to the
 * unchanged 700-line deterministic algorithm.
 */
export class AirStrikeExecutor implements FastExecutor {
  readonly executorId = "air-strike-legacy";
  readonly handlesGoalTypes = ["strike", "flight", "maintain-flight-profile", "strike-detected-target"];
  readonly handlesTodoTypes = ["strike-detected-target", "maintain-flight-profile"];

  execute(ctx: FastExecutorInput): FastExecutorOutput {
    const result = buildHybridFastDecision({
      scenario: ctx.scenario,
      snapshot: ctx.snapshot,
      tickId: ctx.tickId,
      previousTicks: ctx.previousTicks as Array<{
        tickId?: number;
        proposals?: unknown;
        dispatchResult?: unknown;
      }>,
      executionMemory: ctx.executionMemory,
    });

    return {
      proposals: result.proposals,
      reviewDecision: result.reviewDecision,
    };
  }

  executeTodo(ctx: FastExecutorInput, _todo: TodoItem): FastExecutorOutput {
    return this.execute(ctx);
  }
}
