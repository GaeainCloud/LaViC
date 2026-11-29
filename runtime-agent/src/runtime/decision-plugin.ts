import type {
  LoadedScenario,
  Proposal,
  ReviewDecision,
  RuntimeSnapshot,
} from "../schemas/runtime.js";

export interface DecisionPluginInput {
  scenario: LoadedScenario;
  snapshot: RuntimeSnapshot;
  tickId: number;
  previousTicks: unknown[];
  executionMemory?: unknown[];
}

export interface DecisionPluginResult {
  proposals: Proposal[];
  reviewDecision: ReviewDecision;
  metadata?: Record<string, unknown>;
}

export interface DecisionPlugin {
  id: string;
  supports(input: DecisionPluginInput): boolean;
  decide(input: DecisionPluginInput): DecisionPluginResult;
}

export class DecisionPluginRegistry {
  #plugins: DecisionPlugin[] = [];

  register(plugin: DecisionPlugin): void {
    this.#plugins = [
      ...this.#plugins.filter((entry) => entry.id !== plugin.id),
      plugin,
    ];
  }

  get plugins(): readonly DecisionPlugin[] {
    return this.#plugins;
  }

  select(input: DecisionPluginInput, allowedPluginIds?: string[]): DecisionPlugin | undefined {
    const allowed = allowedPluginIds && allowedPluginIds.length > 0
      ? new Set(allowedPluginIds)
      : undefined;
    return this.#plugins.find((plugin) =>
      (!allowed || allowed.has(plugin.id)) && plugin.supports(input),
    );
  }
}
