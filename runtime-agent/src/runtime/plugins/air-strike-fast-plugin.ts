import { hasDomainProfile } from "../domain-config.js";
import type {
  DecisionPlugin,
  DecisionPluginInput,
  DecisionPluginResult,
} from "../decision-plugin.js";
import { DecisionPluginRegistry } from "../decision-plugin.js";
import { buildHybridFastDecision } from "../hybrid-decision.js";

export class AirStrikeFastPlugin implements DecisionPlugin {
  readonly id = "air-strike-fast";

  supports(input: DecisionPluginInput): boolean {
    return hasDomainProfile(input.scenario, "air-strike") ||
      input.scenario.workspacePath.toLowerCase().includes("air-strike");
  }

  decide(input: DecisionPluginInput): DecisionPluginResult {
    const result = buildHybridFastDecision({
      scenario: input.scenario,
      snapshot: input.snapshot,
      tickId: input.tickId,
      previousTicks: input.previousTicks as Parameters<typeof buildHybridFastDecision>[0]["previousTicks"],
      executionMemory: input.executionMemory as Parameters<typeof buildHybridFastDecision>[0]["executionMemory"],
    });
    return {
      proposals: result.proposals,
      reviewDecision: result.reviewDecision,
      metadata: {
        pluginId: this.id,
        planId: result.plan.planId,
      },
    };
  }
}

export function createDefaultDecisionPluginRegistry() {
  const registry = new DecisionPluginRegistry();
  registry.register(new AirStrikeFastPlugin());
  return registry;
}
