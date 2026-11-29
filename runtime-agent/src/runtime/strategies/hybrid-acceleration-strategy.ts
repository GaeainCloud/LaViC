import type { DecisionStrategy, DecisionContext, DecisionResult } from "../decision-strategy.js";
import { FastExecutorRegistry } from "../fast-executor.js";
import type { FastExecutorOutput } from "../fast-executor.js";
import { FlightProfileExecutor } from "../executors/flight-profile-executor.js";
import { ActionDispatcher } from "../executors/action-dispatcher.js";
import { TargetBindingExecutor } from "../executors/target-binding-executor.js";
import { TodoExecutor } from "../executors/todo-executor.js";

export function createDefaultFastExecutorRegistry(): FastExecutorRegistry {
  const registry = new FastExecutorRegistry();
  registry.register(new FlightProfileExecutor());
  registry.register(new TargetBindingExecutor());
  registry.register(new ActionDispatcher());
  registry.register(new TodoExecutor(registry));
  return registry;
}

/**
 * HybridAccelerationStrategy — fast lane dispatches to FastExecutor plugins.
 *
 * The fast lane must not emit strike commands by scanning the whole snapshot.
 * Runtime strikes are planned by TodoScheduler and executed through
 * RuntimeActionExecutor instances that are generated from live entity actions.
 */
export class HybridAccelerationStrategy implements DecisionStrategy {
  readonly name = "hybrid-acceleration";

  #registry: FastExecutorRegistry;

  constructor(registry = createDefaultFastExecutorRegistry()) {
    this.#registry = registry;
  }

  async execute(ctx: DecisionContext): Promise<DecisionResult> {
    const toolConfigRaw = (ctx as unknown as Record<string, unknown>).toolConfig;
    const memoryConfigRaw = (ctx as unknown as Record<string, unknown>).memoryConfig;
    const plan = resolveFirstPlan(ctx);
    const goals = extractGoals(plan);
    const allProposals: FastExecutorOutput["proposals"] = [];
    const allCommands: FastExecutorOutput["reviewDecision"]["approvedCommands"] = [];
    const allActions: FastExecutorOutput["reviewDecision"]["approvedActions"] = [];
    const allNotes: string[] = [];
    const usedExecutorIds = new Set<string>();

    for (const goal of goals) {
      const g = goal as Record<string, unknown>;
      const goalType = (g.type ?? g.id ?? "") as string;
      const executors = this.#registry.resolveForGoal(goalType);
      for (const ex of executors) {
        if (usedExecutorIds.has(ex.executorId) || executorUsedInPreviousTicks(ex.executorId, ctx)) {
          allNotes.push(`executor ${ex.executorId} already used; single-use policy skipped it.`);
          continue;
        }
        const output = ex.execute({
          scenario: ctx.scenario,
          snapshot: ctx.snapshot,
          tickId: ctx.tickId,
          toolConfig: wrapToolConfig(toolConfigRaw),
          memoryConfig: wrapMemoryConfig(memoryConfigRaw),
          planGoal: { name: "", sourcePath: "", body: "", data: { goals: [goal] } },
          executionMemory: ctx.executionMemory,
          previousTicks: ctx.previousTicks,
        });
        allProposals.push(...output.proposals);
        allCommands.push(...output.reviewDecision.approvedCommands);
        allActions.push(...output.reviewDecision.approvedActions);
        allNotes.push(...output.reviewDecision.notes);
        if (
          output.reviewDecision.approvedCommands.length > 0 ||
          output.reviewDecision.approvedActions.length > 0
        ) {
          usedExecutorIds.add(ex.executorId);
        }
      }
    }

    return {
      proposals: allProposals,
      reviewDecision: {
        tickId: ctx.tickId,
        approvedCommands: allCommands,
        approvedActions: allActions,
        rejectedActions: [],
        notes: allNotes.length > 0 ? allNotes : ["no executors matched any goals"],
      },
    };
  }
}

// --- helpers ---

function resolveFirstPlan(ctx: DecisionContext) {
  return (ctx.scenario.plans ?? [])[0] ?? { name: "", sourcePath: "", body: "", data: {} };
}

function extractGoals(plan: { data?: Record<string, unknown> }) {
  const goals = plan.data?.goals;
  return Array.isArray(goals) ? goals : [];
}

function executorUsedInPreviousTicks(executorId: string, ctx: DecisionContext): boolean {
  for (const tick of ctx.previousTicks) {
    const successfulCommandIds = new Set(
      tick.dispatchResult.results
        .filter((result) =>
          ["accepted", "applied", "ok", "success", "succeeded"].includes(
            String(result.status ?? "").toLowerCase(),
          ),
        )
        .map((result) => String(result.commandId)),
    );
    if (successfulCommandIds.size === 0) continue;
    if (
      tick.proposals.some((proposal) =>
        proposal.agentId === executorId &&
        proposal.commands.some((command) => successfulCommandIds.has(command.commandId)),
      )
    ) {
      return true;
    }
  }
  return false;
}

// Use Function type to bypass strict structural typing
// eslint-disable-next-line @typescript-eslint/no-explicit-any
function wrapToolConfig(raw: any) {
  const config = (raw ?? {}) as Record<string, unknown>;
  const entities = (Array.isArray(config.entities) ? config.entities : []) as Record<string, unknown>[];
  const mapped = entities.map((e) => ({
    type: String(e.type ?? ""),
    instanceIds: (Array.isArray(e.instanceIds) ? e.instanceIds : []) as string[],
    actions: (Array.isArray(e.actions) ? e.actions : []) as Array<{
      name: string; params: Record<string, unknown>; trigger: string;
      resources?: Record<string, { min: number }>;
    }>,
  }));
  return {
    entities: mapped,
    findEntityByInstanceId(id: string): typeof mapped[0] | undefined {
      return mapped.find((e) => e.instanceIds.includes(id));
    },
    findActionsByTrigger(pattern: string): Array<typeof mapped[0]["actions"][0]> {
      const r: Array<typeof mapped[0]["actions"][0]> = [];
      for (const e of mapped) {
        for (const a of e.actions) {
          if (a.trigger.includes(pattern)) r.push(a);
        }
      }
      return r;
    },
    isActionAllowed(): boolean { return true; },
  };
}

// eslint-disable-next-line @typescript-eslint/no-explicit-any
function wrapMemoryConfig(raw: any) {
  const config = (raw ?? {}) as Record<string, unknown>;
  return {
    entityRelations: (config.entityRelations ?? {}) as Record<string, unknown> as Record<
      // eslint-disable-next-line @typescript-eslint/no-explicit-any
      string, any
    >,
    phaseHistory: (config.phaseHistory as { current: string; transitions: string[] }) ?? { current: "idle", transitions: [] },
    pendingGoals: (Array.isArray(config.pendingGoals) ? config.pendingGoals : []) as string[],
    // eslint-disable-next-line @typescript-eslint/no-explicit-any
    getChildrenOfType(parentId: string, childType: string): any[] {
      const rel = this.entityRelations[parentId] as Record<string, unknown> | undefined;
      const children = Array.isArray(rel?.children) ? rel.children as Array<{ type: string }> : [];
      return children.filter((c) => c.type === childType);
    },
    isGoalPending(goalId: string): boolean {
      return this.pendingGoals.includes(goalId);
    },
  };
}
