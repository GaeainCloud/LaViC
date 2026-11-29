import type { DecisionStrategy, DecisionContext, DecisionResult } from "../decision-strategy.js";
import type { AgentExecutor } from "../../agents/executor.js";

/**
 * StagedPipelineStrategy — equivalent to legacy decision architecture.
 *
 * Runs all agents through the hardcoded 4-stage pipeline
 * (state → tactic/custom → coordinator → dispatcher) then reviewer agents.
 * Produces proposals and raw review decision. Command gate is applied by
 * the RuntimeManager AFTER strategy returns.
 */
export class StagedPipelineStrategy implements DecisionStrategy {
  readonly name = "staged-pipeline";

  #executor: AgentExecutor;

  constructor(executor: AgentExecutor) {
    this.#executor = executor;
  }

  async execute(ctx: DecisionContext): Promise<DecisionResult> {
    const proposals = await this.#executor.runProposalAgents({
      scenario: ctx.scenario,
      snapshot: ctx.snapshot,
      tickId: ctx.tickId,
      previousTicks: ctx.previousTicks,
      shouldContinue: ctx.shouldContinue,
    });

    if (!ctx.shouldContinue()) {
      return {
        proposals,
        reviewDecision: {
          tickId: ctx.tickId,
          approvedActions: [],
          approvedCommands: [],
          rejectedActions: [],
          notes: ["Staged pipeline stopped before review."],
        },
      };
    }

    const reviewDecision = await this.#executor.runReviewerAgents({
      scenario: ctx.scenario,
      snapshot: ctx.snapshot,
      tickId: ctx.tickId,
      proposals,
      shouldContinue: ctx.shouldContinue,
    });

    return { proposals, reviewDecision };
  }
}
