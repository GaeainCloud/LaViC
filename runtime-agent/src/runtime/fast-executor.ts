import type { ControlPlaneCommand, Proposal, ReviewDecision, RuntimeSnapshot } from "../schemas/runtime.js";
import type { TodoItem } from "./todo-types.js";

// ---------------------------------------------------------------------------
// FastExecutor — pluggable fast-lane decision unit
// ---------------------------------------------------------------------------

export interface FastExecutorInput {
  scenario: import("../schemas/runtime.js").LoadedScenario;
  snapshot: RuntimeSnapshot;
  tickId: number;
  toolConfig: ToolMdConfig;
  memoryConfig: MemoryMdConfig;
  planGoal: import("../schemas/runtime.js").LoadedPlan;
  executionMemory: ExecutionRecord[];
  previousTicks: Array<{
    tickId: number;
    snapshot: RuntimeSnapshot;
    proposals: Proposal[];
    reviewDecision: ReviewDecision;
    dispatchResult: import("../schemas/runtime.js").BatchDispatchResponse;
  }>;
}

export interface FastExecutorOutput {
  proposals: Proposal[];
  reviewDecision: ReviewDecision;
}

export interface RuntimeActionBinding {
  instanceId: string;
  instanceLabel?: string;
  engineAgentId?: string;
  agentInstanceId?: string;
  agentName?: string;
  agentNameI18n?: string;
  /** Stable key derived from the LaViC instance action record. */
  actionKey?: string;
  actionKeyword: string;
  actionName?: string;
  agentType?: string;
  dynamicKind?: string;
  source?: string;
  poiCmd: boolean;
  paramsSchema?: Record<string, unknown>;
  rawAction?: Record<string, unknown>;
}

export type ExecutionRecord = {
  commandId: string;
  status?: string;
  handledBy?: string;
  action?: string;
  agentId?: string;
  targetId?: string;
  params: Record<string, unknown>;
};

// ---------------------------------------------------------------------------
// Tool.md / Memory.md data types
// ---------------------------------------------------------------------------

export interface ToolMdEntity {
  type: string;
  instanceIds: string[];
  actions: ToolMdAction[];
}

export interface ToolMdAction {
  name: string;
  params: Record<string, unknown>;
  trigger: string;
  resources?: Record<string, { min: number }>;
}

export interface ToolMdConfig {
  entities: ToolMdEntity[];
  /** Find entity by instance ID */
  findEntityByInstanceId(id: string): ToolMdEntity | undefined;
  /** Find entity actions by trigger pattern */
  findActionsByTrigger(triggerPattern: string): ToolMdAction[];
  /** Check if an action is allowed for an entity instance */
  isActionAllowed(instanceId: string, actionName: string): boolean;
}

export interface MemoryMdEntityRelation {
  parent: string | null;
  children: Array<{
    type: string;
    count: number;
    instanceIds: string[];
  }>;
}

export interface MemoryMdConfig {
  entityRelations: Record<string, MemoryMdEntityRelation>;
  phaseHistory: { current: string; transitions: string[] };
  pendingGoals: string[];
  /** Get children of an entity by type */
  getChildrenOfType(parentId: string, childType: string): MemoryMdEntityRelation["children"];
  /** Check if a goal is pending */
  isGoalPending(goalId: string): boolean;
}

// ---------------------------------------------------------------------------
// FastExecutor interface
// ---------------------------------------------------------------------------

export interface FastExecutor {
  /** Unique executor identifier */
  readonly executorId: string;
  /** Which goal type patterns this executor handles */
  readonly handlesGoalTypes: string[];
  /** Which TODO types this executor handles */
  readonly handlesTodoTypes?: string[];
  /** Runtime action binding when this executor was generated from a live entity action. */
  readonly runtimeBinding?: RuntimeActionBinding;
  /** Execute one decision unit against a plan goal */
  execute(ctx: FastExecutorInput): FastExecutorOutput;
  /** Execute a concrete TODO item. Defaults to execute(ctx) when omitted. */
  executeTodo?(ctx: FastExecutorInput, todo: TodoItem): FastExecutorOutput;
}

// ---------------------------------------------------------------------------
// FastExecutorRegistry — resolve executors for a plan
// ---------------------------------------------------------------------------

export class FastExecutorRegistry {
  #executors: FastExecutor[] = [];

  register(executor: FastExecutor): void {
    const existingIndex = this.#executors.findIndex(
      (entry) => entry.executorId === executor.executorId,
    );
    if (existingIndex >= 0) {
      this.#executors[existingIndex] = executor;
      return;
    }
    this.#executors.push(executor);
  }

  replaceRuntimeBoundExecutors(executors: FastExecutor[]): void {
    this.#executors = this.#executors.filter((executor) => !executor.runtimeBinding);
    for (const executor of executors) {
      this.register(executor);
    }
  }

  /** Find all executors that handle a specific goal type */
  resolveForGoal(goalType: string): FastExecutor[] {
    return this.#executors.filter((ex) =>
      ex.handlesGoalTypes.some((pattern) =>
        goalType === pattern || goalType.startsWith(pattern),
      ),
    );
  }

  getByExecutorId(executorId: string): FastExecutor | undefined {
    return this.#executors.find((ex) => ex.executorId === executorId);
  }

  resolveForTodo(todoType: string): FastExecutor[] {
    return this.#executors.filter((ex) => {
      const patterns = ex.handlesTodoTypes ?? ex.handlesGoalTypes;
      return patterns.some((pattern) =>
        pattern === "*" ||
        todoType === pattern ||
        todoType.startsWith(pattern),
      );
    });
  }

  /** Get all registered executors */
  all(): FastExecutor[] {
    return [...this.#executors];
  }
}
