import pino from "pino";

import {
  buildTodoCyclePrompt,
  buildTodoInitPrompt,
  writeLlmDebugEntry,
  type TodoPromptMessage,
} from "../llm/provider.js";
import type { LoadedScenario, RuntimeSnapshot } from "../schemas/runtime.js";
import { domainSection, domainStringArray } from "./domain-config.js";
import type { InMemoryBlackboard } from "./blackboard.js";
import type {
  ExecutionRecord,
  FastExecutor,
  FastExecutorInput,
  FastExecutorOutput,
  FastExecutorRegistry,
  MemoryMdConfig,
  ToolMdConfig,
} from "./fast-executor.js";
import type { TickRecord } from "./tick-finalizer.js";
import {
  activeTodoStates,
  isTodoItem,
  type TodoItem,
  type TodoState,
  type TodoTrigger,
} from "./todo-types.js";

export interface TodoCycleInput {
  recordSig: string;
  scenario: LoadedScenario;
  tickId: number;
  snapshot: RuntimeSnapshot | undefined;
  blackboard: InMemoryBlackboard;
  executorRegistry: FastExecutorRegistry;
  executionMemory: ExecutionRecord[];
  previousTicks: TickRecord[];
}

export interface TodoSchedulerOptions {
  intervalMs: number;
  maxPerCycle: number;
  llmAnalysisInterval: number;
  sourceMode?: TodoSchedulerSourceMode;
  cycleInput: () => TodoCycleInput;
  dispatchTodoOutput: (
    todo: TodoItem,
    output: FastExecutorOutput,
    input: TodoCycleInput,
  ) => Promise<TodoDispatchOutcome>;
  afterCycle?: (input: TodoCycleInput) => void | Promise<void>;
  llmRunner?: (
    prompt: TodoPromptMessage,
    context: { phase: "init" | "cycle"; recordSig: string; tickId: number },
  ) => Promise<string>;
  logger: pino.Logger;
}

export type TodoSchedulerSourceMode = "legacy_planner" | "task_goal_executor";

export type TodoDispatchOutcome = {
  accepted: boolean;
  commandIds: string[];
  error?: string;
  executionCommands?: Array<Record<string, unknown>>;
};

type PlannerTargetCandidate = {
  targetId: string;
  label: string;
  type: string;
  confidence: number;
  location?: Record<string, number>;
  raw: Record<string, unknown>;
};

type AssignmentTodoRule = {
  ruleId: string;
  sourceArtifacts: string[];
  action: string;
  goalId: string;
  goalTemplateId?: string;
  actorIdFields: string[];
  targetIdFields: string[];
  locationFields: string[];
  targetParamKeys: string[];
  paramFields: string[];
  trigger: TodoTrigger;
  priority?: number;
  params: Record<string, unknown>;
  locationParamKey?: string;
  locationComponentParamKeys: {
    lon?: string;
    lat?: string;
    hgt?: string;
  };
  launchParamKey?: string;
  launchParamPrefix?: string;
  deriveHeadingToTarget: boolean;
};

type AssignmentArtifactRecord = {
  artifact: Record<string, unknown>;
  proposalId?: string;
  agentId?: string;
  tickId?: number;
};

type TargetEffectRule = {
  id: string;
  titleTemplate?: string;
  descriptionTemplate?: string;
  blockedReason?: string;
  goalTypeIncludes: string[];
  actionKeywords: string[];
  requiredEffectKey?: string;
  defaultTriggerEventTypes: string[];
  detectionEventTypes: string[];
  detectionEventTypeIncludes: string[];
  targetTextIncludes: string[];
  releaseTodoMarkers: string[];
  initialExpansion: boolean;
  targetParamKeys: string[];
  targetMatchParamKeys: string[];
  goalParamFields: string[];
  locationFields: string[];
  radiusParamKeys: string[];
  defaultRadiusMeters?: number;
  locationParamKey?: string;
  locationComponentParamKeys: {
    lon?: string;
    lat?: string;
    hgt?: string;
  };
  launchParamKey?: string;
  launchParamPrefix?: string;
};

type TodoDependencyResolution = {
  complete: boolean;
  waitingDependencyIds: string[];
  missingDependencyIds: string[];
  resolved: Array<{
    requestedId: string;
    todoId?: string;
    goalId?: string;
    state?: TodoState;
  }>;
};

export class TodoScheduler {
  #intervalMs: number;
  #maxPerCycle: number;
  #llmAnalysisInterval: number;
  #cycleInput: () => TodoCycleInput;
  #dispatchTodoOutput: TodoSchedulerOptions["dispatchTodoOutput"];
  #afterCycle: TodoSchedulerOptions["afterCycle"];
  #llmRunner: TodoSchedulerOptions["llmRunner"];
  #logger: pino.Logger;
  #sourceMode: TodoSchedulerSourceMode;
  #timer: ReturnType<typeof setInterval> | null = null;
  #running: Promise<void> | null = null;
  #cycleCount = 0;

  constructor(options: TodoSchedulerOptions) {
    this.#intervalMs = options.intervalMs;
    this.#maxPerCycle = options.maxPerCycle;
    this.#llmAnalysisInterval = options.llmAnalysisInterval;
    this.#cycleInput = options.cycleInput;
    this.#dispatchTodoOutput = options.dispatchTodoOutput;
    this.#afterCycle = options.afterCycle;
    this.#llmRunner = options.llmRunner;
    this.#logger = options.logger;
    this.#sourceMode = options.sourceMode ?? "legacy_planner";
  }

  start(): void {
    if (this.#timer) return;
    this.#timer = setInterval(() => {
      void this.runOnce().catch((error) => {
        this.#logger.warn({ err: error }, "todo scheduler cycle failed");
      });
    }, this.#intervalMs);
  }

  stop(): void {
    if (this.#timer) {
      clearInterval(this.#timer);
      this.#timer = null;
    }
  }

  async runOnce(): Promise<void> {
    if (this.#running) return this.#running;
    const running = this.#runCycle().finally(() => {
      if (this.#running === running) {
        this.#running = null;
      }
    });
    this.#running = running;
    return running;
  }

  async #runCycle(): Promise<void> {
    this.#cycleCount += 1;
    const input = this.#cycleInput();
    if (this.#planningEnabled()) {
      await this.#ensureInitialTodos(input);
    }
    this.#refreshInProgressTodos(input);
    if (this.#planningEnabled()) {
      this.#planRuntimeStrikeFromDetectedTargets(input);
      this.#planTodosFromAssignmentArtifacts(input);
    }

    const activeTodos = input.blackboard
      .readTodoRegion()
      .filter((todo) => this.#canExecuteTodo(todo))
      .filter((todo) => activeTodoStates().has(todo.state))
      .sort((left, right) => {
        if (right.priority !== left.priority) return right.priority - left.priority;
        return left.createdAtTick - right.createdAtTick;
      });

    let executed = 0;
    for (const todo of activeTodos) {
      if (executed >= this.#maxPerCycle) break;
      if (todo.state === "blocked") continue;
      if (todo.state === "in_progress") continue;
      const dependencyResolution = this.#dependencyResolution(
        todo,
        input.blackboard.readTodoRegion(),
      );
      if (!dependencyResolution.complete) {
        this.#writePendingDependencyDiagnostics(
          input.blackboard,
          todo,
          input.tickId,
          dependencyResolution,
        );
        continue;
      }
      if (!this.#triggerSatisfied(todo, input)) {
        continue;
      }
      await this.#executeTodo(todo, input);
      executed += 1;
    }

    if (this.#planningEnabled() && this.#cycleCount % this.#llmAnalysisInterval === 0) {
      await this.#planFromSituationChanges(input);
    }
    await this.#afterCycle?.(input);
  }

  #planningEnabled(): boolean {
    return this.#sourceMode === "legacy_planner";
  }

  #canExecuteTodo(todo: TodoItem): boolean {
    if (this.#sourceMode !== "task_goal_executor") {
      return true;
    }
    return todo.metadata?.source === "task-goal-runtime" &&
      typeof todo.metadata?.taskGoalId === "string";
  }

  async #ensureInitialTodos(input: TodoCycleInput): Promise<void> {
    if (input.blackboard.readTodoRegion().length > 0) return;
    const plan = input.scenario.plans?.[0];
    const goals = this.#planGoals(input.scenario);
    const reservedExecutorIds = this.#usedExecutorIds(input.blackboard.readTodoRegion());
    const expandedTodos = this.#expandPlanGoals(input, goals, reservedExecutorIds);
    for (const todo of expandedTodos) {
      this.#writeTodo(input.blackboard, todo);
      if (this.#reservesExecutor(todo)) {
        reservedExecutorIds.add(todo.executorId);
      }
    }

    const expandedGoalIds = new Set(expandedTodos.map((todo) => todo.goalId));
    const unresolvedGoals = goals
      .map((goal, index) => ({ goal, index }))
      .filter(({ goal, index }) => {
        const goalId = this.#goalId(goal, index);
        const goalType = this.#goalType(goal, goalId);
        return !this.#isTodoTemplateGoal(goal) &&
          !this.#isInitialExpansionDeferred(input.scenario, goal, goalType) &&
          !expandedGoalIds.has(goalId);
      });
    const initPrompt = buildTodoInitPrompt({
      plan: plan
        ? {
            name: plan.name,
            sourcePath: plan.sourcePath,
            data: plan.data,
            body: plan.body,
          }
        : null,
      tools: {
        toolMd: input.scenario.rules.tools,
        executors: this.#executorSummaries(input.executorRegistry, input.scenario),
      },
      snapshot: this.#snapshotSummary(input.snapshot),
      existingTodos: [],
    });
    void writeLlmDebugEntry({
      traceId: `todo:${input.recordSig}:${input.tickId}:init`,
      stage: "todo_init_prompt",
      kind: "todo_decision",
      recordSig: input.recordSig,
      agentId: "todo-scheduler",
      model: "todo-rules",
      tickId: input.tickId,
      payload: initPrompt,
    }).catch((error) => {
      this.#logger.debug({ err: error }, "failed to write todo init prompt debug log");
    });
    const llmTodos = expandedTodos.length === 0 &&
        (goals.length === 0 || unresolvedGoals.length > 0)
      ? await this.#initialTodosFromLlm(input, initPrompt)
      : [];
    if (llmTodos.length > 0) {
      const reservedExecutorIds = this.#usedExecutorIds(input.blackboard.readTodoRegion());
      for (const todo of llmTodos) {
        const next = reservedExecutorIds.has(todo.executorId)
          ? {
              ...todo,
              state: "blocked" as const,
              blockedReason: this.#executorAlreadyUsedReason(todo.executorId),
            }
          : todo;
        this.#writeTodo(input.blackboard, next);
        if (this.#reservesExecutor(next)) {
          reservedExecutorIds.add(next.executorId);
        }
      }
      return;
    }
    for (const { goal, index } of unresolvedGoals) {
      const goalId = this.#goalId(goal, index);
      const goalType = String(goal.type ?? goalId);
      const candidates = this.#resolveGoalExecutors(input.executorRegistry, goalId, goalType);
      const executor = this.#selectExecutorForGoal(
        goalId,
        goalType,
        input.executorRegistry,
        reservedExecutorIds,
      );
      const base = this.#buildTodoFromGoal({
        goal,
        goalId,
        index,
        executorId: executor?.executorId ?? "unmatched",
        tickId: input.tickId,
      });
      const todo: TodoItem = executor
        ? base
        : {
            ...base,
            state: "blocked",
            blockedReason: candidates.length > 0
              ? this.#executorAlreadyUsedReason()
              : "无可用执行器",
          };
      this.#writeTodo(input.blackboard, todo);
      if (executor && this.#reservesExecutor(todo)) {
        reservedExecutorIds.add(executor.executorId);
      }
    }
  }

  #selectExecutorForGoal(
    goalId: string,
    goalType: string,
    registry: FastExecutorRegistry,
    usedExecutorIds = new Set<string>(),
  ) {
    const executors = this.#resolveGoalExecutors(registry, goalId, goalType)
      .filter((executor) => !usedExecutorIds.has(executor.executorId));
    return (
      executors.find((executor) => !executor.executorId.includes("legacy")) ??
      executors[0]
    );
  }

  #resolveGoalExecutors(
    registry: FastExecutorRegistry,
    goalId: string,
    goalType: string,
  ) {
    const byId = registry.resolveForGoal(goalId);
    if (byId.length > 0 || goalType === goalId) return byId;
    return registry.resolveForGoal(goalType);
  }

  #planGoals(scenario: LoadedScenario): Array<Record<string, unknown>> {
    return Array.isArray(scenario.plans?.[0]?.data?.goals)
      ? scenario.plans[0].data.goals as Array<Record<string, unknown>>
      : [];
  }

  #goalId(goal: Record<string, unknown>, index: number): string {
    const raw = goal.id ?? goal.goalId ?? goal.type;
    return typeof raw === "string" && raw.trim().length > 0
      ? raw.trim()
      : `goal_${index + 1}`;
  }

  #goalType(goal: Record<string, unknown>, goalId: string): string {
    return typeof goal.type === "string" && goal.type.trim().length > 0
      ? goal.type.trim()
      : goalId;
  }

  #isTodoTemplateGoal(goal: Record<string, unknown>): boolean {
    return goal.templateOnly === true ||
      goal.todoTemplate === true ||
      String(goal.dispatchMode ?? goal.todoMode ?? "").toLowerCase() === "assignment-derived";
  }

  #expandPlanGoals(
    input: TodoCycleInput,
    goals: Array<Record<string, unknown>>,
    usedExecutorIds: Set<string>,
  ): TodoItem[] {
    const todos: TodoItem[] = [];
    for (const [index, goal] of goals.entries()) {
      const goalId = this.#goalId(goal, index);
      const goalType = this.#goalType(goal, goalId);
      const expanded = this.#expandOneGoal(input, goal, goalId, goalType, index, usedExecutorIds);
      for (const todo of expanded) {
        todos.push(todo);
        if (this.#reservesExecutor(todo)) {
          usedExecutorIds.add(todo.executorId);
        }
      }
    }
    return todos;
  }

  #expandOneGoal(
    input: TodoCycleInput,
    goal: Record<string, unknown>,
    goalId: string,
    goalType: string,
    index: number,
    usedExecutorIds: Set<string>,
  ): TodoItem[] {
    if (this.#isTodoTemplateGoal(goal)) {
      return [];
    }
    const targetEffectRule = this.#targetEffectRuleForGoal(input.scenario, goal, goalType);
    if (targetEffectRule) {
      if (!targetEffectRule.initialExpansion) {
        return [];
      }
      return this.#expandTargetEffectGoal(input, goal, goalId, goalType, index, usedExecutorIds, targetEffectRule);
    }
    if (this.#isFlightProfileGoal(goal, goalType)) {
      return this.#expandFlightProfileGoal(input, goal, goalId, goalType, index, usedExecutorIds);
    }
    const actionKeywords = this.#explicitActionKeywords(goal);
    if (actionKeywords.length > 0) {
      return this.#expandRuntimeActionGoal({
        input,
        goal,
        goalId,
        goalType,
        index,
        usedExecutorIds,
        actionKeywords,
        expander: "runtime-action-goal",
      });
    }
    return [];
  }

  #isInitialExpansionDeferred(
    scenario: LoadedScenario,
    goal: Record<string, unknown>,
    goalType: string,
  ): boolean {
    const targetEffectRule = this.#targetEffectRuleForGoal(scenario, goal, goalType);
    return Boolean(targetEffectRule && !targetEffectRule.initialExpansion);
  }

  #targetEffectRuleForGoal(
    scenario: LoadedScenario,
    goal: Record<string, unknown>,
    goalType: string,
  ): TargetEffectRule | undefined {
    const rules = this.#targetEffectRules(scenario);
    if (rules.length === 0) return undefined;
    const normalized = `${goalType} ${goal.id ?? ""}`.toLowerCase();
    const effects = isRecord(goal.requiredEffects) ? goal.requiredEffects : undefined;
    const explicitActions = this.#explicitActionKeywords(goal);
    return rules.find((rule) =>
      rule.goalTypeIncludes.some((marker) => normalized.includes(marker.toLowerCase())) ||
      explicitActions.some((action) => rule.actionKeywords.includes(action)) ||
      Boolean(rule.requiredEffectKey && effects?.[rule.requiredEffectKey] !== undefined)
    );
  }

  #isFlightProfileGoal(goal: Record<string, unknown>, goalType: string): boolean {
    if (this.#explicitActionKeywords(goal).includes("setAircraftSpeedHeadingHeight")) {
      return true;
    }
    return false;
  }

  #expandTargetEffectGoal(
    input: TodoCycleInput,
    goal: Record<string, unknown>,
    goalId: string,
    goalType: string,
    goalIndex: number,
    usedExecutorIds: Set<string>,
    rule: TargetEffectRule,
  ): TodoItem[] {
    const targetId = this.#goalTargetId(goal, goalId, input.scenario, rule);
    const requiredEffects = rule.requiredEffectKey
      ? this.#requiredEffectCount(goal, rule.requiredEffectKey, 1)
      : this.#goalExecutorCount(goal, Number.POSITIVE_INFINITY, 1);
    const actionKeywords = this.#goalActionKeywords(goal, goalType, rule.actionKeywords);
    const releaseExecutors = this.#runtimeActionExecutorsForGoal(
      input,
      goal,
      actionKeywords,
      usedExecutorIds,
    );
    const todos: TodoItem[] = [];
    const trigger = this.#triggerFromGoalOrDefault(
      goal,
      rule.defaultTriggerEventTypes.length > 0
        ? { type: "on_event", eventTypes: rule.defaultTriggerEventTypes }
        : { type: "immediate" },
    );
    const dependsOn = this.#dependsOnFromGoal(goal);

    for (let index = 0; index < requiredEffects; index += 1) {
      const executor = this.#selectTargetEffectExecutor(
        releaseExecutors,
        targetId,
        usedExecutorIds,
        input.snapshot,
        input.scenario,
        rule,
      );
      const actionKeyword = executor?.runtimeBinding?.actionKeyword ?? actionKeywords[0];
      const templateValues = {
        index: index + 1,
        total: requiredEffects,
        targetId,
        goalId,
        action: actionKeyword,
      };
      const todo: TodoItem = {
        todoId: `todo_${this.#sanitizeId(goalId)}_effect_${index + 1}`,
        title: this.#targetEffectTitle(goal, rule, templateValues),
        description: this.#targetEffectDescription(goal, rule, templateValues),
        state: executor ? "pending" : "blocked",
        goalId,
        executorId: executor?.executorId ?? "unmatched",
        executorParams: executor?.runtimeBinding
          ? this.#targetEffectParams(goal, targetId, executor.runtimeBinding, index, rule)
          : {
              ...this.#targetEffectGoalParams(goal, rule),
              ...this.#targetParamObject(targetId, rule),
            },
        priority: Number.isFinite(Number(goal.priority))
          ? Number(goal.priority) - index
          : Math.max(0, 100 - goalIndex * 10 - index),
        dependsOn,
        trigger,
        createdAtTick: input.tickId,
        updatedAtTick: input.tickId,
        blockedReason: executor ? undefined : (rule.blockedReason ?? "无可用目标效果执行器"),
        metadata: this.#goalExpansionMetadata({
          expander: rule.id,
          goalType,
          actionKeyword,
          targetId,
          effectIndex: index + 1,
          requiredEffects,
          executor,
        }),
      };
      todos.push(todo);
      if (executor) {
        usedExecutorIds.add(executor.executorId);
      }
    }

    return todos;
  }

  #targetEffectTitle(
    goal: Record<string, unknown>,
    rule: TargetEffectRule,
    values: Record<string, unknown>,
  ): string {
    return String(goal.title ?? this.#formatTemplate(rule.titleTemplate, values) ?? `执行第 ${values.index}/${values.total} 个目标效果至 ${values.targetId}`);
  }

  #targetEffectDescription(
    goal: Record<string, unknown>,
    rule: TargetEffectRule,
    values: Record<string, unknown>,
  ): string {
    return String(goal.description ?? this.#formatTemplate(rule.descriptionTemplate, values) ?? `根据 plan goal ${values.goalId} 生成目标效果任务。`);
  }

  #expandFlightProfileGoal(
    input: TodoCycleInput,
    goal: Record<string, unknown>,
    goalId: string,
    goalType: string,
    goalIndex: number,
    usedExecutorIds: Set<string>,
  ): TodoItem[] {
    const actionKeywords = this.#goalActionKeywords(goal, goalType, [
      "setAircraftSpeedHeadingHeight",
    ]);
    const executors = this.#runtimeActionExecutorsForGoal(
      input,
      goal,
      actionKeywords,
      usedExecutorIds,
    );
    if (executors.length === 0) {
      return [
        this.#blockedGoalTodo({
          goal,
          goalId,
          goalType,
          index: goalIndex,
          tickId: input.tickId,
          reason: "无可用飞行剖面执行器",
          expander: "flight-profile",
          actionKeyword: actionKeywords[0],
        }),
      ];
    }
    const count = this.#goalExecutorCount(goal, executors.length, 1);
    const selected = executors.slice(0, count);
    return selected.map((executor, index) => {
      const binding = executor.runtimeBinding;
      const actorId = binding?.instanceId ?? executor.executorId;
      const label = binding?.instanceLabel ?? actorId;
      const trigger = this.#defaultTargetEffectTrigger(input.scenario) ?? {
        type: "immediate" as const,
      };
      return {
        todoId: `todo_${this.#sanitizeId(goalId)}_${this.#sanitizeId(actorId)}`,
        title: String(goal.title ?? `维持飞行平台 ${label} 飞行剖面`),
        description: String(
          goal.description ?? `根据 plan goal ${goalId} 生成飞机状态维持任务。`,
        ),
        state: "pending",
        goalId,
        executorId: executor.executorId,
        executorParams: binding
          ? this.#flightProfileParams(goal, binding, index)
          : this.#actionParamsFromGoal(goal),
        priority: Number.isFinite(Number(goal.priority))
          ? Number(goal.priority) - index
          : Math.max(0, 120 - goalIndex * 10 - index),
        dependsOn: this.#dependsOnFromGoal(goal),
        trigger: this.#triggerFromGoalOrDefault(goal, trigger),
        createdAtTick: input.tickId,
        updatedAtTick: input.tickId,
        metadata: this.#goalExpansionMetadata({
          expander: "flight-profile",
          goalType,
          actionKeyword: binding?.actionKeyword ?? actionKeywords[0],
          actorId,
          executor,
        }),
      } satisfies TodoItem;
    });
  }

  #expandRuntimeActionGoal(input: {
    input: TodoCycleInput;
    goal: Record<string, unknown>;
    goalId: string;
    goalType: string;
    index: number;
    usedExecutorIds: Set<string>;
    actionKeywords: string[];
    expander: string;
  }): TodoItem[] {
    const executors = this.#runtimeActionExecutorsForGoal(
      input.input,
      input.goal,
      input.actionKeywords,
      input.usedExecutorIds,
    );
    if (executors.length === 0) {
      return [
        this.#blockedGoalTodo({
          goal: input.goal,
          goalId: input.goalId,
          goalType: input.goalType,
          index: input.index,
          tickId: input.input.tickId,
          reason: "无可用运行时动作执行器",
          expander: input.expander,
          actionKeyword: input.actionKeywords[0],
        }),
      ];
    }
    const count = this.#goalExecutorCount(input.goal, executors.length, 1);
    return executors.slice(0, count).map((executor, executorIndex) => ({
      todoId: `todo_${this.#sanitizeId(input.goalId)}_${this.#sanitizeId(
        executor.runtimeBinding?.instanceId ?? executor.executorId,
      )}`,
      title: String(input.goal.title ?? input.goalId),
      description: String(input.goal.description ?? input.goalId),
      state: "pending",
      goalId: input.goalId,
      executorId: executor.executorId,
      executorParams: executor.runtimeBinding
        ? {
            ...this.#actionDefaultParams(executor.runtimeBinding),
            ...this.#actionParamsFromGoal(input.goal),
          }
        : this.#actionParamsFromGoal(input.goal),
      priority: Number.isFinite(Number(input.goal.priority))
        ? Number(input.goal.priority) - executorIndex
        : Math.max(0, 100 - input.index * 10 - executorIndex),
      dependsOn: this.#dependsOnFromGoal(input.goal),
      trigger: this.#triggerFromGoal(input.goal),
      createdAtTick: input.input.tickId,
      updatedAtTick: input.input.tickId,
      metadata: this.#goalExpansionMetadata({
        expander: input.expander,
        goalType: input.goalType,
        actionKeyword: executor.runtimeBinding?.actionKeyword ?? input.actionKeywords[0],
        actorId: executor.runtimeBinding?.instanceId,
        executor,
      }),
    }));
  }

  #blockedGoalTodo(input: {
    goal: Record<string, unknown>;
    goalId: string;
    goalType: string;
    index: number;
    tickId: number;
    reason: string;
    expander: string;
    actionKeyword?: string;
  }): TodoItem {
    return {
      todoId: `todo_${this.#sanitizeId(input.goalId)}`,
      title: String(input.goal.title ?? input.goalId),
      description: String(input.goal.description ?? input.goalId),
      state: "blocked",
      goalId: input.goalId,
      executorId: "unmatched",
      executorParams: this.#actionParamsFromGoal(input.goal),
      priority: Number(input.goal.priority ?? Math.max(0, 100 - input.index)),
      dependsOn: this.#dependsOnFromGoal(input.goal),
      trigger: this.#triggerFromGoal(input.goal),
      createdAtTick: input.tickId,
      updatedAtTick: input.tickId,
      blockedReason: input.reason,
      metadata: this.#goalExpansionMetadata({
        expander: input.expander,
        goalType: input.goalType,
        actionKeyword: input.actionKeyword,
      }),
    };
  }

  #goalTargetId(
    goal: Record<string, unknown>,
    fallback: string,
    scenario: LoadedScenario,
    rule?: TargetEffectRule,
  ): string {
    const nestedTarget = isRecord(goal.target) ? goal.target : undefined;
    const targetFields = this.#uniqueStrings([
      domainStringArray(scenario, "todo", "goalTargetIdFields"),
      rule?.targetMatchParamKeys,
      "targetId",
      "target_id",
    ]);
    const raw = this.#uniqueStrings([
      targetFields.map((field) => goal[field]),
      nestedTarget ? targetFields.map((field) => nestedTarget[field]) : [],
      nestedTarget?.id,
      fallback,
    ])[0];
    const value = typeof raw === "string" ? raw.trim() : String(raw ?? "");
    return value.length > 0 ? value : fallback;
  }

  #requiredEffectCount(
    goal: Record<string, unknown>,
    effectKey: string,
    fallback: number,
  ): number {
    const desired = isRecord(goal.desired) ? goal.desired : {};
    const effects = isRecord(goal.requiredEffects) ? goal.requiredEffects : {};
    const desiredEffects = isRecord(desired.requiredEffects) ? desired.requiredEffects : {};
    return this.#positiveInteger(
      effects[effectKey] ??
        desiredEffects[effectKey] ??
        goal.requiredBombs ??
        goal.payloadCount ??
        desired.requiredBombs,
      fallback,
    );
  }

  #explicitActionKeywords(goal: Record<string, unknown>): string[] {
    const desired = isRecord(goal.desired) ? goal.desired : {};
    const policy = isRecord(goal.policy) ? goal.policy : {};
    return this.#uniqueStrings([
      goal.action,
      goal.preferredAction,
      goal.actionKeyword,
      goal.runtimeAction,
      goal.executorAction,
      desired.action,
      desired.preferredAction,
      policy.action,
      policy.preferredAction,
    ]);
  }

  #goalActionKeywords(
    goal: Record<string, unknown>,
    goalType: string,
    defaults: string[],
  ): string[] {
    const explicit = this.#explicitActionKeywords(goal);
    if (explicit.length > 0) return explicit;
    return defaults;
  }

  #runtimeActionExecutorsForGoal(
    input: TodoCycleInput,
    goal: Record<string, unknown>,
    actionKeywords: string[],
    usedExecutorIds: Set<string>,
  ): FastExecutor[] {
    const actionSet = new Set(actionKeywords);
    return input.executorRegistry
      .all()
      .filter((executor) =>
        executor.runtimeBinding &&
        actionSet.has(executor.runtimeBinding.actionKeyword) &&
        !usedExecutorIds.has(executor.executorId) &&
        this.#matchesActorSelector(goal, executor, input.snapshot),
      );
  }

  #matchesActorSelector(
    goal: Record<string, unknown>,
    executor: FastExecutor,
    snapshot: RuntimeSnapshot | undefined,
  ): boolean {
    const selectors = [
      isRecord(goal.actorSelector) ? goal.actorSelector : undefined,
      isRecord(goal.actors) ? goal.actors : undefined,
      isRecord(goal.platformSelector) ? goal.platformSelector : undefined,
    ].filter((entry): entry is Record<string, unknown> => Boolean(entry));
    if (selectors.length === 0) return true;

    const binding = executor.runtimeBinding;
    const platform = binding ? this.#platformForExecutor(snapshot, binding.instanceId) : undefined;
    for (const selector of selectors) {
      const executorIds = this.#uniqueStrings([
        selector.executorId,
        selector.executorIds,
      ]);
      if (executorIds.length > 0 && !executorIds.includes(executor.executorId)) {
        return false;
      }

      const actorIds = this.#uniqueStrings([
        selector.id,
        selector.ids,
        selector.actorId,
        selector.actorIds,
        selector.instanceId,
        selector.instanceIds,
        selector.platformId,
        selector.platformIds,
      ]);
      if (
        actorIds.length > 0 &&
        (!binding || !actorIds.includes(binding.instanceId))
      ) {
        return false;
      }

      const roles = this.#uniqueStrings([selector.role, selector.roles]);
      if (roles.length > 0) {
        const platformRole = String(platform?.role ?? platform?.platformRole ?? "");
        if (!roles.includes(platformRole)) return false;
      }

      const labels = this.#uniqueStrings([selector.label, selector.labels]);
      if (labels.length > 0) {
        const platformLabel = String(
          platform?.label ??
            platform?.agentLabel ??
            platform?.displayName ??
            binding?.instanceLabel ??
            "",
        );
        if (!labels.includes(platformLabel)) return false;
      }

      const labelIncludes = this.#uniqueStrings([
        selector.labelIncludes,
        selector.labelContains,
        selector.keywords,
      ]);
      if (labelIncludes.length > 0) {
        const haystack = [
          platform?.label,
          platform?.agentLabel,
          platform?.displayName,
          platform?.type,
          platform?.platformType,
          platform?.category,
          binding?.instanceLabel,
        ]
          .map((value) => String(value ?? "").toLowerCase())
          .join(" ");
        if (!labelIncludes.some((value) => haystack.includes(value.toLowerCase()))) {
          return false;
        }
      }
    }
    return true;
  }

  #platformForExecutor(
    snapshot: RuntimeSnapshot | undefined,
    instanceId: string,
  ): Record<string, unknown> | undefined {
    return snapshot?.platforms.find((platform) =>
      String(platform.agentId ?? platform.id ?? "") === instanceId,
    ) as Record<string, unknown> | undefined;
  }

  #goalExecutorCount(
    goal: Record<string, unknown>,
    availableCount: number,
    fallback: number,
  ): number {
    const actorSelector = isRecord(goal.actorSelector) ? goal.actorSelector : {};
    const actors = isRecord(goal.actors) ? goal.actors : {};
    const desired = isRecord(goal.desired) ? goal.desired : {};
    const raw =
      goal.count ??
      goal.maxCount ??
      actorSelector.count ??
      actorSelector.maxCount ??
      actors.count ??
      actors.maxCount ??
      desired.count;
    if (raw === undefined) {
      return Math.max(0, Math.min(availableCount, fallback));
    }
    return Math.max(0, Math.min(availableCount, this.#positiveInteger(raw, fallback)));
  }

  #actionParamsFromGoal(goal: Record<string, unknown>): Record<string, unknown> {
    const params = isRecord(goal.params) ? goal.params : {};
    const desired = isRecord(goal.desired) ? goal.desired : {};
    const policy = isRecord(goal.policy) ? goal.policy : {};
    const result: Record<string, unknown> = {
      ...params,
      ...desired,
      ...policy,
    };
    for (const key of [
      "action",
      "preferredAction",
      "actionKeyword",
      "runtimeAction",
      "executorAction",
      "requiredEffects",
    ]) {
      delete result[key];
    }
    return Object.fromEntries(
      Object.entries(result).filter(([, value]) => value !== undefined),
    );
  }

  #flightProfileParams(
    goal: Record<string, unknown>,
    binding: NonNullable<FastExecutor["runtimeBinding"]>,
    index: number,
  ): Record<string, unknown> {
    const params: Record<string, unknown> = {
      ...this.#actionDefaultParams(binding),
      ...this.#actionParamsFromGoal(goal),
    };
    const speed = this.#firstFiniteNumber([
      params.CommandSpeedMps,
      params.speedMps,
      params.speed,
      params.CommandSpeed,
    ]);
    const heading = this.#firstFiniteNumber([
      params.CommandHeadingDeg,
      params.headingDeg,
      params.heading,
      params.CommandHeading,
    ]);
    const height = this.#firstFiniteNumber([
      params.CommandHeightM,
      params.heightM,
      params.height,
      params.alt,
      params.hgt,
      params.CommandHeight,
    ]);
    if (speed !== undefined) params.CommandSpeedMps = speed;
    if (heading !== undefined) params.CommandHeadingDeg = heading;
    if (height !== undefined) params.CommandHeightM = height;
    params.profileIndex = params.profileIndex ?? index;
    for (const key of [
      "speedMps",
      "speed",
      "CommandSpeed",
      "headingDeg",
      "heading",
      "CommandHeading",
      "heightM",
      "height",
      "alt",
      "hgt",
      "CommandHeight",
      "count",
      "maxCount",
    ]) {
      delete params[key];
    }
    return params;
  }

  #firstFiniteNumber(values: unknown[]): number | undefined {
    for (const value of values) {
      const parsed = Number(value);
      if (Number.isFinite(parsed)) return parsed;
    }
    return undefined;
  }

  #dependsOnFromGoal(goal: Record<string, unknown>): string[] {
    return Array.isArray(goal.dependsOn)
      ? goal.dependsOn.filter((value): value is string => typeof value === "string")
      : [];
  }

  #triggerFromGoalOrDefault(
    goal: Record<string, unknown>,
    fallback: TodoTrigger,
  ): TodoTrigger {
    return isRecord(goal.trigger) ? this.#triggerFromGoal(goal) : fallback;
  }

  #goalExpansionMetadata(input: {
    expander: string;
    goalType: string;
    actionKeyword?: string;
    actorId?: string;
    targetId?: string;
    effectIndex?: number;
    requiredEffects?: number;
    executor?: FastExecutor;
    assignmentKey?: string;
    sourceArtifactType?: string;
    sourceProposalId?: string;
  }): Record<string, unknown> {
    return Object.fromEntries(
      Object.entries({
        source: "plan-goal-expander",
        expander: input.expander,
        goalType: input.goalType,
        actionKeyword: input.actionKeyword,
        actorId: input.actorId,
        targetId: input.targetId,
        effectIndex: input.effectIndex,
        requiredEffects: input.requiredEffects,
        assignmentKey: input.assignmentKey,
        sourceArtifactType: input.sourceArtifactType,
        sourceProposalId: input.sourceProposalId,
        executorId: input.executor?.executorId,
        runtimeBinding: this.#compactRuntimeBinding(input.executor?.runtimeBinding),
      }).filter(([, value]) => value !== undefined),
    );
  }

  #uniqueStrings(values: unknown[]): string[] {
    const result: string[] = [];
    const seen = new Set<string>();
    const visit = (value: unknown) => {
      if (Array.isArray(value)) {
        for (const entry of value) visit(entry);
        return;
      }
      if (typeof value !== "string") return;
      const trimmed = value.trim();
      if (!trimmed || seen.has(trimmed)) return;
      seen.add(trimmed);
      result.push(trimmed);
    };
    for (const value of values) visit(value);
    return result;
  }

  #sanitizeId(value: string): string {
    const sanitized = value.replace(/[^a-zA-Z0-9_-]+/g, "_");
    return sanitized.length > 0 ? sanitized : "unknown";
  }

  #selectTargetEffectExecutor(
    executors: ReturnType<FastExecutorRegistry["all"]>,
    targetId: string,
    usedExecutorIds: Set<string>,
    snapshot?: RuntimeSnapshot,
    scenario?: LoadedScenario,
    rule?: TargetEffectRule,
  ): FastExecutor | undefined {
    return (
      executors.find((executor) =>
        !usedExecutorIds.has(executor.executorId) &&
        this.#targetMatchParamValues(this.#actionDefaultParams(executor.runtimeBinding), rule)
          .some((value) => this.#idsMatch(snapshot, value, targetId, scenario)),
      ) ??
      executors.find((executor) => !usedExecutorIds.has(executor.executorId))
    );
  }

  #targetEffectParams(
    goal: Record<string, unknown>,
    targetId: string,
    binding: NonNullable<FastExecutor["runtimeBinding"]>,
    effectIndex: number,
    rule: TargetEffectRule,
  ): Record<string, unknown> {
    const defaults = this.#actionDefaultParams(binding);
    const location = this.#targetEffectLocation(goal, defaults, rule);
    const goalParams = this.#targetEffectGoalParams(goal, rule);
    const params: Record<string, unknown> = {
      ...defaults,
      ...goalParams,
      ...this.#targetParamObject(targetId, rule),
    };
    if (rule.launchParamKey && params[rule.launchParamKey] === undefined) {
      params[rule.launchParamKey] = `${rule.launchParamPrefix ?? "route_"}${effectIndex}`;
    }
    if (location) {
      if (rule.locationParamKey) params[rule.locationParamKey] = location;
      if (rule.locationComponentParamKeys.lon) {
        params[rule.locationComponentParamKeys.lon] = location.lon;
      }
      if (rule.locationComponentParamKeys.lat) {
        params[rule.locationComponentParamKeys.lat] = location.lat;
      }
      if (rule.locationComponentParamKeys.hgt) {
        params[rule.locationComponentParamKeys.hgt] = location.hgt;
      }
    }
    return params;
  }

  #targetEffectGoalParams(
    goal: Record<string, unknown>,
    rule: TargetEffectRule,
  ): Record<string, unknown> {
    const params: Record<string, unknown> = {
      ...this.#executorParamsFromGoal(goal),
    };
    for (const key of rule.goalParamFields) {
      if (params[key] === undefined && goal[key] !== undefined) {
        params[key] = goal[key];
      }
    }
    return params;
  }

  #targetEffectLocation(
    goal: Record<string, unknown>,
    defaults: Record<string, unknown>,
    rule: TargetEffectRule,
  ): Record<string, number> | undefined {
    for (const field of rule.locationFields) {
      const location = this.#locationFromUnknown(goal[field]);
      if (location) return location;
    }
    const lonKey = rule.locationComponentParamKeys.lon;
    const latKey = rule.locationComponentParamKeys.lat;
    if (!lonKey || !latKey) return undefined;
    return this.#validLocation(
      Number(defaults[lonKey]),
      Number(defaults[latKey]),
      Number(rule.locationComponentParamKeys.hgt ? defaults[rule.locationComponentParamKeys.hgt] : 0),
    );
  }

  #actionDefaultParams(
    binding: FastExecutor["runtimeBinding"],
  ): Record<string, unknown> {
    const result: Record<string, unknown> = {};
    const vardefs = Array.isArray(binding?.paramsSchema?.vardefs)
      ? binding.paramsSchema.vardefs
      : [];
    for (const vardef of vardefs) {
      if (!isRecord(vardef)) continue;
      const key = String(vardef.varKeyword ?? vardef.varSig ?? vardef.name ?? "");
      if (!key) continue;
      const value = this.#firstDefaultValue(vardef.varDefault);
      if (value === undefined) continue;
      result[key] = String(vardef.varType ?? "").toLowerCase() === "number"
        ? Number(value)
        : value;
    }
    return result;
  }

  #firstDefaultValue(value: unknown): unknown {
    if (Array.isArray(value)) return value[0];
    return value;
  }

  #positiveInteger(value: unknown, fallback: number): number {
    const parsed = Number(value);
    return Number.isFinite(parsed) && parsed > 0
      ? Math.max(1, Math.round(parsed))
      : fallback;
  }

  #buildTodoFromGoal(input: {
    goal: Record<string, unknown>;
    goalId: string;
    index: number;
    executorId: string;
    tickId: number;
  }): TodoItem {
    const params = this.#executorParamsFromGoal(input.goal);
    const trigger = this.#triggerFromGoal(input.goal);
    return {
      todoId: `todo_${input.goalId.replace(/[^a-zA-Z0-9_-]+/g, "_") || input.index + 1}`,
      title: String(input.goal.title ?? input.goalId),
      description: String(input.goal.description ?? input.goalId),
      state: "pending",
      goalId: input.goalId,
      executorId: input.executorId,
      executorParams: params,
      priority: Number(input.goal.priority ?? Math.max(0, 100 - input.index)),
      dependsOn: Array.isArray(input.goal.dependsOn)
        ? input.goal.dependsOn.filter((value): value is string => typeof value === "string")
        : [],
      trigger,
      createdAtTick: input.tickId,
      updatedAtTick: input.tickId,
    };
  }

  async #initialTodosFromLlm(
    input: TodoCycleInput,
    prompt: TodoPromptMessage,
  ): Promise<TodoItem[]> {
    if (!this.#llmRunner) return [];
    try {
      const raw = await this.#llmRunner(prompt, {
        phase: "init",
        recordSig: input.recordSig,
        tickId: input.tickId,
      });
      const parsed = parseJsonObject(raw);
      const todos = Array.isArray(parsed.todos) ? parsed.todos : [];
      return todos.flatMap((value, index) => {
        const todo = this.#todoFromLlmRecord(value, input, index);
        return todo ? [todo] : [];
      });
    } catch (error) {
      this.#logger.warn(
        { err: error, recordSig: input.recordSig, tickId: input.tickId },
        "todo init LLM analysis failed; falling back to rule planner",
      );
      return [];
    }
  }

  async #applyCycleOpsFromLlm(
    input: TodoCycleInput,
    prompt: TodoPromptMessage,
  ): Promise<void> {
    if (!this.#llmRunner) return;
    try {
      const raw = await this.#llmRunner(prompt, {
        phase: "cycle",
        recordSig: input.recordSig,
        tickId: input.tickId,
      });
      const parsed = parseJsonObject(raw);
      const ops = Array.isArray(parsed.ops) ? parsed.ops.slice(0, 5) : [];
      const byId = new Map(input.blackboard.readTodoRegion().map((todo) => [todo.todoId, todo]));
      for (const rawOp of ops) {
        if (!isRecord(rawOp)) continue;
        const action = String(rawOp.action ?? "");
        if (action === "create") {
          const todo = this.#todoFromLlmRecord(rawOp.todo, input, byId.size + 1);
          if (todo && !byId.has(todo.todoId)) {
            const next = this.#guardSingleUseExecutor(todo, Array.from(byId.values()));
            this.#writeTodo(input.blackboard, next);
            byId.set(next.todoId, next);
          }
          continue;
        }
        const todoId = typeof rawOp.todoId === "string" ? rawOp.todoId : "";
        const current = byId.get(todoId);
        if (!current) continue;
        if (action === "complete") {
          if (current.state === "blocked") {
            this.#logger.warn(
              {
                recordSig: input.recordSig,
                tickId: input.tickId,
                todoId,
                blockedReason: current.blockedReason,
              },
              "ignored LLM todo completion for blocked todo",
            );
            continue;
          }
          if (!this.#completionEvidenceSatisfied(current, input)) {
            this.#logger.warn(
              {
                recordSig: input.recordSig,
                tickId: input.tickId,
                todoId,
                lastCommandIds: current.lastCommandIds ?? [],
              },
              "ignored LLM todo completion without command feedback evidence",
            );
            continue;
          }
          const next = this.#completed(current, input.tickId);
          this.#writeTodo(input.blackboard, next);
          byId.set(todoId, next);
        } else if (action === "block") {
          const next = this.#blocked(
            current,
            input.tickId,
            typeof rawOp.reason === "string" ? rawOp.reason : "LLM marked blocked",
          );
          this.#writeTodo(input.blackboard, next);
          byId.set(todoId, next);
        } else if (action === "update" && isRecord(rawOp.changes)) {
          const changes = rawOp.changes;
          const next: TodoItem = {
            ...current,
            executorParams: isRecord(changes.executorParams)
              ? changes.executorParams
              : current.executorParams,
            trigger: changes.trigger
              ? this.#triggerFromUnknown(changes.trigger)
              : current.trigger,
            priority: Number.isFinite(Number(changes.priority))
              ? Number(changes.priority)
              : current.priority,
            updatedAtTick: input.tickId,
          };
          this.#writeTodo(input.blackboard, next);
          byId.set(todoId, next);
        }
      }
    } catch (error) {
      this.#logger.warn(
        { err: error, recordSig: input.recordSig, tickId: input.tickId },
        "todo cycle LLM analysis failed; falling back to rule monitor",
      );
    }
  }

  #todoFromLlmRecord(
    value: unknown,
    input: TodoCycleInput,
    index: number,
  ): TodoItem | undefined {
    if (!isRecord(value)) return undefined;
    const goalId = String(value.goalId ?? value.type ?? `todo_llm_${index + 1}`);
    const planGoal = this.#findPlanGoal(input.scenario, goalId);
    const goalType = String(planGoal?.type ?? value.type ?? goalId);
    const planParams = planGoal ? this.#executorParamsFromGoal(planGoal) : {};
    const llmParams = isRecord(value.executorParams) ? value.executorParams : {};
    const requestedExecutorId = String(value.executorId ?? "");
    const usedExecutorIds = this.#usedExecutorIds(input.blackboard.readTodoRegion());
    const executor = requestedExecutorId
      ? input.executorRegistry.getByExecutorId(requestedExecutorId)
      : this.#selectExecutorForGoal(goalId, goalType, input.executorRegistry, usedExecutorIds);
    const state = isTodoState(value.state) ? value.state : "pending";
    const executorAlreadyUsed = executor ? usedExecutorIds.has(executor.executorId) : false;
    const todo: TodoItem = {
      todoId:
        typeof value.todoId === "string" && value.todoId.length > 0
          ? value.todoId
          : `todo_llm_${input.tickId}_${index + 1}`,
      title: typeof value.title === "string" && value.title.length > 0
        ? value.title
        : String(planGoal?.title ?? goalId),
      description:
        typeof value.description === "string" && value.description.length > 0
          ? value.description
          : String(planGoal?.description ?? goalId),
      state: executor && !executorAlreadyUsed ? state : "blocked",
      goalId,
      executorId: executor?.executorId ?? (requestedExecutorId || "unmatched"),
      executorParams: {
        ...planParams,
        ...llmParams,
      },
      priority: Number.isFinite(Number(value.priority)) ? Number(value.priority) : 0,
      dependsOn: Array.isArray(value.dependsOn)
        ? value.dependsOn.filter((entry): entry is string => typeof entry === "string")
        : [],
      trigger: this.#triggerFromLlmValue(value.trigger, planGoal),
      createdAtTick: input.tickId,
      updatedAtTick: input.tickId,
      blockedReason: !executor
        ? "无可用执行器"
        : executorAlreadyUsed
          ? this.#executorAlreadyUsedReason()
          : undefined,
    };
    return todo;
  }

  #executorParamsFromGoal(goal: Record<string, unknown>): Record<string, unknown> {
    const params = isRecord(goal.params) ? goal.params : {};
    const desired = isRecord(goal.desired) ? goal.desired : {};
    const policy = isRecord(goal.policy) ? goal.policy : {};
    const trigger = isRecord(goal.trigger) ? goal.trigger : {};
    const platformSelector = isRecord(goal.platformSelector) ? goal.platformSelector : undefined;
    return {
      ...params,
      ...desired,
      ...policy,
      ...(platformSelector ? { platformSelector } : {}),
      targetTypes: trigger.targetTypes ?? params.targetTypes,
    };
  }

  #triggerFromGoal(goal: Record<string, unknown>): TodoTrigger {
    const trigger = isRecord(goal.trigger) ? goal.trigger : {};
    if (
      trigger.type !== undefined ||
      trigger.eventTypes !== undefined ||
      trigger.everyTicks !== undefined ||
      trigger.blackboardRegion !== undefined
    ) {
      return this.#triggerFromUnknown(trigger);
    }
    const targetTypes = Array.isArray(trigger.targetTypes) ? trigger.targetTypes : [];
    if (targetTypes.length > 0 || trigger.targetDetectedBy) {
      return {
        type: "on_event",
        eventTypes: ["target_detected", "TargetDetected", "GAEACTOR_DETECTION_EVENT"],
      };
    }
    return { type: "immediate" };
  }

  #triggerFromUnknown(value: unknown): TodoTrigger {
    const trigger = isRecord(value) ? value : {};
    const type = String(trigger.type ?? "immediate");
    const eventTypes = Array.isArray(trigger.eventTypes)
        ? trigger.eventTypes.filter((entry): entry is string => typeof entry === "string")
        : [];
    if (type === "on_event" || eventTypes.length > 0) {
      return { type: "on_event", eventTypes };
    }
    if (type === "on_tick") {
      return {
        type: "on_tick",
        everyTicks: Math.max(1, Math.round(Number(trigger.everyTicks ?? 1))),
      };
    }
    if (type === "on_blackboard_change") {
      return {
        type: "on_blackboard_change",
        blackboardRegion:
          typeof trigger.blackboardRegion === "string"
            ? trigger.blackboardRegion
            : "todo",
        blackboardKey:
          typeof trigger.blackboardKey === "string" ? trigger.blackboardKey : undefined,
        minRevision: Number.isFinite(Number(trigger.minRevision))
          ? Number(trigger.minRevision)
          : undefined,
      };
    }
    return { type: "immediate" };
  }

  #triggerFromLlmValue(value: unknown, planGoal: Record<string, unknown> | undefined): TodoTrigger {
    const fallback = planGoal ? this.#triggerFromGoal(planGoal) : undefined;
    const trigger = value !== undefined ? this.#triggerFromUnknown(value) : fallback;
    if (
      fallback?.type === "on_event" &&
      (
        trigger === undefined ||
        trigger.type !== "on_event" ||
        trigger.eventTypes.length === 0
      )
    ) {
      return fallback;
    }
    return trigger ?? { type: "immediate" };
  }

  #findPlanGoal(
    scenario: LoadedScenario,
    goalId: string,
  ): Record<string, unknown> | undefined {
    const firstPlan = scenario.plans?.[0];
    const goals = Array.isArray(firstPlan?.data?.goals)
      ? firstPlan.data.goals as Array<Record<string, unknown>>
      : [];
    return goals.find((goal) =>
      String(goal.id ?? goal.type ?? "") === goalId,
    );
  }

  async #executeTodo(todo: TodoItem, input: TodoCycleInput): Promise<void> {
    const usedByOtherTodo = this.#usedExecutorIds(
      input.blackboard.readTodoRegion(),
      todo.todoId,
    );
    if (usedByOtherTodo.has(todo.executorId)) {
      this.#writeTodo(
        input.blackboard,
        this.#blocked(todo, input.tickId, this.#executorAlreadyUsedReason(todo.executorId)),
      );
      return;
    }

    const assigned = this.#withState(todo, "assigned", input.tickId);
    this.#writeTodo(input.blackboard, assigned);

    const executor = input.executorRegistry.getByExecutorId(todo.executorId);
    if (!executor) {
      this.#writeTodo(
        input.blackboard,
        this.#blocked(assigned, input.tickId, `executor not found: ${todo.executorId}`),
      );
      return;
    }
    const inProgress = this.#withState(assigned, "in_progress", input.tickId);
    this.#writeTodo(input.blackboard, inProgress);

    const ctx = this.#executorInput(input, inProgress);
    let output: FastExecutorOutput;
    try {
      output = executor.executeTodo?.(ctx, inProgress) ?? executor.execute(ctx);
    } catch (error) {
      this.#writeTodo(
        input.blackboard,
        this.#blocked(
          inProgress,
          input.tickId,
          error instanceof Error ? error.message : String(error),
        ),
      );
      return;
    }

    const commandIds = output.reviewDecision.approvedCommands.map((command) => command.commandId);
    if (commandIds.length === 0) {
      if (this.#isNoOpCompletion(output)) {
        this.#writeTodo(input.blackboard, this.#completed(inProgress, input.tickId));
        return;
      }
      if (this.#isNoOpWaiting(output)) {
        this.#writeTodo(
          input.blackboard,
          this.#waiting(inProgress, input.tickId, this.#noOpReason(output)),
        );
        return;
      }
      this.#writeTodo(
        input.blackboard,
        this.#blocked(
          inProgress,
          input.tickId,
          `executor produced no dispatchable commands: ${this.#noOpReason(output)}`,
        ),
      );
      return;
    }

    const dispatch = await this.#dispatchTodoOutput(inProgress, output, input);
    const nextTodo = this.#withDispatchDetails({
      todo: inProgress,
      output,
      dispatch,
      tickId: input.tickId,
    });
    if (!dispatch.accepted) {
      this.#writeTodo(
        input.blackboard,
        this.#blocked(nextTodo, input.tickId, dispatch.error ?? "dispatch rejected"),
      );
      return;
    }
    this.#writeTodo(
      input.blackboard,
      this.#withState({ ...nextTodo, blockedReason: undefined }, "in_progress", input.tickId),
    );
  }

  #isNoOpCompletion(output: FastExecutorOutput): boolean {
    const notes = output.reviewDecision.notes.map((note) => note.toLowerCase());
    return notes.some((note) =>
      note.includes("already satisfied") ||
      note === "all targets already bound",
    );
  }

  #isNoOpWaiting(output: FastExecutorOutput): boolean {
    const notes = output.reviewDecision.notes.map((note) => note.toLowerCase());
    return notes.some((note) =>
      note.includes("waiting for platform") ||
      note.includes("waiting for world state") ||
      note.includes("waiting for target") ||
      note.includes("no matching platform") ||
      note.includes("target not visible") ||
      note.includes("target unavailable") ||
      note.includes("target not in current") ||
      note.includes("not in current world state") ||
      note.includes("no matching targets found") ||
      note.includes("no targets to dispatch against") ||
      (
        (note.includes("当前态势") || note.includes("目标不可见") || note.includes("无法投放")) &&
        note.includes("目标")
      ),
    );
  }

  #noOpReason(output: FastExecutorOutput): string {
    return output.reviewDecision.notes.find((note) => note.trim().length > 0) ??
      "no executor note";
  }

  #refreshInProgressTodos(input: TodoCycleInput): void {
    const snapshot = input.snapshot;
    if (!snapshot) return;
    const todos = input.blackboard.readTodoRegion();
    for (const todo of todos) {
      if (todo.state !== "in_progress" || !todo.lastCommandIds?.length) continue;
      const acks = snapshot.commandAcks.filter((ack) =>
        todo.lastCommandIds?.includes(String(ack.commandId)),
      );
      const currentTodo = this.#withAcceptedCommandEvidence(todo, acks, input.tickId);
      const rejected = acks.find((ack) =>
        ["rejected", "failed", "error"].includes(String(ack.status ?? "").toLowerCase()),
      );
      if (rejected) {
        this.#writeTodo(
          input.blackboard,
          this.#blocked(currentTodo, input.tickId, `command rejected: ${rejected.commandId}`),
        );
        continue;
      }
      if (this.#requiresWorldStateCompletion(todo, input)) {
        if (
          this.#lastCommandsAccepted(currentTodo, snapshot) &&
          this.#worldStateCompletionSatisfied(currentTodo, input)
        ) {
          this.#writeTodo(input.blackboard, this.#completed(currentTodo, input.tickId));
        } else if (currentTodo !== todo) {
          this.#writeTodo(input.blackboard, currentTodo);
        }
        continue;
      }
      if (acks.length === 0) {
        if (currentTodo !== todo) {
          this.#writeTodo(input.blackboard, currentTodo);
        }
        continue;
      }
      if (acks.length >= todo.lastCommandIds.length) {
        const acceptedCommandIds = new Set(
          acks
            .filter((ack) => this.#commandAckAccepted(ack.status))
            .map((ack) => String(ack.commandId)),
        );
        if (todo.lastCommandIds.every((commandId) => acceptedCommandIds.has(commandId))) {
          this.#writeTodo(input.blackboard, this.#completed(currentTodo, input.tickId));
          continue;
        }
      }
      if (currentTodo !== todo) {
        this.#writeTodo(input.blackboard, currentTodo);
      }
    }
  }

  #completionEvidenceSatisfied(todo: TodoItem, input: TodoCycleInput): boolean {
    if (!todo.lastCommandIds?.length || !input.snapshot) return false;
    if (!this.#lastCommandsAccepted(todo, input.snapshot)) return false;
    if (this.#requiresWorldStateCompletion(todo, input)) {
      return this.#worldStateCompletionSatisfied(todo, input);
    }
    return true;
  }

  #lastCommandsAccepted(todo: TodoItem, snapshot: RuntimeSnapshot): boolean {
    if (!todo.lastCommandIds?.length) return false;
    const acceptedCommandIds = new Set(
      snapshot.commandAcks
        .filter((ack) =>
          todo.lastCommandIds?.includes(String(ack.commandId)) &&
          this.#commandAckAccepted(ack.status),
        )
        .map((ack) => String(ack.commandId)),
    );
    for (const commandId of this.#acceptedCommandEvidenceIds(todo)) {
      acceptedCommandIds.add(commandId);
    }
    return todo.lastCommandIds.every((commandId) => acceptedCommandIds.has(commandId));
  }

  #withAcceptedCommandEvidence(
    todo: TodoItem,
    acks: RuntimeSnapshot["commandAcks"],
    tickId: number,
  ): TodoItem {
    if (!todo.lastCommandIds?.length) return todo;
    const requiredCommandIds = new Set(todo.lastCommandIds);
    const current = this.#acceptedCommandEvidenceIds(todo)
      .filter((commandId) => requiredCommandIds.has(commandId));
    const next = this.#uniqueStrings([
      current,
      acks
        .filter((ack) =>
          requiredCommandIds.has(String(ack.commandId)) &&
          this.#commandAckAccepted(ack.status),
        )
        .map((ack) => String(ack.commandId)),
    ]);
    if (
      next.length === current.length &&
      next.every((commandId, index) => commandId === current[index])
    ) {
      return todo;
    }
    return {
      ...todo,
      updatedAtTick: tickId,
      metadata: {
        ...(todo.metadata ?? {}),
        acceptedCommandEvidence: {
          commandIds: next,
          updatedAtTick: tickId,
        },
      },
    };
  }

  #acceptedCommandEvidenceIds(todo: TodoItem): string[] {
    const evidence = isRecord(todo.metadata?.acceptedCommandEvidence)
      ? todo.metadata.acceptedCommandEvidence
      : {};
    return this.#uniqueStrings([
      evidence.commandIds,
      todo.metadata?.acceptedCommandIds,
    ]);
  }

  #commandAckAccepted(status: unknown): boolean {
    return ["accepted", "applied", "ok", "success", "succeeded", "completed"].includes(
      String(status ?? "").toLowerCase(),
    );
  }

  #requiresWorldStateCompletion(todo: TodoItem, input: TodoCycleInput): boolean {
    const action = this.#todoActionKeyword(todo);
    if (this.#isWaypointActionKeyword(action)) {
      return Boolean(this.#todoTargetLocation(todo, input));
    }
    if (action === "setAircraftSpeedHeadingHeight") {
      return Boolean(
        this.#todoRuntimeInstanceId(todo) &&
        this.#todoTargetLocation(todo, input),
      );
    }
    if (this.#isFireSuppressionReleaseAction(action)) {
      return true;
    }
    return false;
  }

  #worldStateCompletionSatisfied(todo: TodoItem, input: TodoCycleInput): boolean {
    const action = this.#todoActionKeyword(todo);
    if (this.#isWaypointActionKeyword(action)) {
      return this.#waypointObservationEstablished(todo, input);
    }
    if (action === "setAircraftSpeedHeadingHeight") {
      return this.#flightProfileTargetReached(todo, input);
    }
    if (this.#isFireSuppressionReleaseAction(action)) {
      return this.#fireSuppressionReleaseCompleted(todo, input);
    }
    return true;
  }

  #waypointObservationEstablished(todo: TodoItem, input: TodoCycleInput): boolean {
    const snapshot = input.snapshot;
    if (!snapshot) return false;
    const targetId = this.#todoTargetId(todo, input.scenario);
    const targetLocation = this.#todoTargetLocation(todo, input);
    if (!targetId || !targetLocation) return false;
    const observerIds = new Set(this.#uniqueStrings([
      todo.executorParams.observedBy,
      todo.executorParams.observerId,
      todo.executorParams.detectedBy,
      this.#todoRuntimeInstanceId(todo),
    ]));
    const radiusMeters = this.#todoCompletionRadiusMeters(todo, input);
    const observerLocation = Array.from(observerIds)
      .map((observerId) => this.#findPlatformById(snapshot, observerId, input.scenario))
      .map((observer) => this.#locationFromEntity(observer))
      .find(Boolean);
    if (
      !observerLocation ||
      this.#horizontalDistanceMeters(observerLocation, targetLocation) > radiusMeters
    ) {
      return false;
    }
    return snapshot.recentEvents.some((event) => {
      const record = isRecord(event) ? event : {};
      if (!this.#isObservationUpdateEvent(record)) return false;
      const eventTargetIds = this.#eventTargetIds(record, input.scenario);
      if (
        eventTargetIds.length > 0 &&
        !eventTargetIds.some((eventTargetId) =>
          this.#idsMatch(snapshot, eventTargetId, targetId, input.scenario),
        )
      ) {
        return false;
      }
      const sourceIds = this.#eventSourceIds(record);
      if (
        observerIds.size > 0 &&
        sourceIds.length > 0 &&
        !sourceIds.some((sourceId) => observerIds.has(sourceId))
      ) {
        return false;
      }
      const eventLocation = this.#eventLocation(record) ?? this.#locationFromEntity(
        eventTargetIds
          .map((eventTargetId) => this.#findEntityById(snapshot, eventTargetId, input.scenario))
          .find(Boolean),
      );
      return Boolean(
        eventLocation &&
        this.#horizontalDistanceMeters(eventLocation, targetLocation) <= radiusMeters,
      );
    });
  }

  #flightProfileTargetReached(todo: TodoItem, input: TodoCycleInput): boolean {
    const snapshot = input.snapshot;
    if (!snapshot) return false;
    const actorId = this.#todoRuntimeInstanceId(todo);
    if (!actorId) return false;
    const actor = this.#findPlatformById(snapshot, actorId, input.scenario);
    const actorLocation = this.#locationFromEntity(actor);
    const targetLocation = this.#todoTargetLocation(todo, input);
    if (!targetLocation) return false;
    const radiusMeters = this.#todoApproachCompletionRadiusMeters(todo, input);
    if (
      actorLocation &&
      this.#horizontalDistanceMeters(actorLocation, targetLocation) <= radiusMeters
    ) {
      return true;
    }
    return this.#flightProfileTargetObservationEstablished(
      todo,
      input,
      targetLocation,
      radiusMeters,
    );
  }

  #flightProfileTargetObservationEstablished(
    todo: TodoItem,
    input: TodoCycleInput,
    targetLocation: Record<string, number>,
    radiusMeters: number,
  ): boolean {
    const snapshot = input.snapshot;
    if (!snapshot) return false;
    const targetId = this.#todoTargetId(todo, input.scenario);
    const actorIds = this.#todoActorEvidenceIds(todo);
    if (!targetId || actorIds.size === 0) return false;
    return snapshot.recentEvents.some((event) => {
      const record = isRecord(event) ? event : {};
      if (!this.#isObservationUpdateEvent(record)) return false;
      const eventTargetIds = this.#eventTargetIds(record, input.scenario);
      if (
        eventTargetIds.length > 0 &&
        !eventTargetIds.some((eventTargetId) =>
          this.#idsMatch(snapshot, eventTargetId, targetId, input.scenario),
        )
      ) {
        return false;
      }
      const sourceIds = this.#eventSourceIds(record);
      if (
        sourceIds.length === 0 ||
        !sourceIds.some((sourceId) =>
          Array.from(actorIds).some((actorId) =>
            this.#idsMatch(snapshot, sourceId, actorId, input.scenario),
          ),
        )
      ) {
        return false;
      }
      const eventLocation = this.#eventLocation(record) ?? this.#locationFromEntity(
        eventTargetIds
          .map((eventTargetId) => this.#findEntityById(snapshot, eventTargetId, input.scenario))
          .find(Boolean),
      );
      return Boolean(
        eventLocation &&
        this.#horizontalDistanceMeters(eventLocation, targetLocation) <= radiusMeters,
      );
    });
  }

  #fireSuppressionReleaseCompleted(todo: TodoItem, input: TodoCycleInput): boolean {
    const snapshot = input.snapshot;
    if (!snapshot) return false;
    const targetId = this.#todoTargetId(todo, input.scenario);
    if (this.#fireSuppressionEffectEventSeen(todo, targetId, snapshot, input.scenario)) {
      return true;
    }
    if (targetId && this.#fireSourceExtinguished(targetId, snapshot, input.scenario)) {
      return true;
    }
    return this.#payloadSeparatedFromCarrier(todo, snapshot, input.scenario);
  }

  #payloadSeparatedFromCarrier(
    todo: TodoItem,
    snapshot: RuntimeSnapshot,
    scenario: LoadedScenario,
  ): boolean {
    const releaseActorId = this.#todoRuntimeInstanceId(todo);
    if (!releaseActorId) return false;
    const releaseActor = this.#findPlatformById(snapshot, releaseActorId, scenario);
    if (!releaseActor) return false;
    const parentId = this.#parentEntityId(releaseActor);
    const carrier = this.#carrierPlatformForReleaseActor(todo, snapshot, releaseActor, scenario);
    if (!parentId && !carrier) return true;
    const releaseLocation = this.#locationFromEntity(releaseActor);
    const carrierLocation = this.#locationFromEntity(carrier);
    if (!releaseLocation || !carrierLocation) return false;
    return this.#horizontalDistanceMeters(releaseLocation, carrierLocation) > 20;
  }

  #fireSuppressionEffectEventSeen(
    todo: TodoItem,
    targetId: string | undefined,
    snapshot: RuntimeSnapshot,
    scenario: LoadedScenario,
  ): boolean {
    const releaseActorIds = this.#targetEffectReleaseActorIds(todo, snapshot, scenario);
    return snapshot.recentEvents.some((event) => {
      const record = isRecord(event) ? event : {};
      if (!this.#isFireSuppressionEffectEvent(record)) return false;
      const eventTargetIds = this.#eventTargetIds(record, scenario);
      if (
        targetId &&
        eventTargetIds.length > 0 &&
        !eventTargetIds.some((eventTargetId) =>
          this.#idsMatch(snapshot, eventTargetId, targetId, scenario),
        )
      ) {
        return false;
      }
      const sourceIds = this.#eventSourceIds(record);
      return sourceIds.length === 0 ||
        releaseActorIds.size === 0 ||
        sourceIds.some((sourceId) => releaseActorIds.has(sourceId));
    });
  }

  #isFireSuppressionEffectEvent(event: Record<string, unknown>): boolean {
    const payload = isRecord(event.payload) ? event.payload : {};
    const text = [
      event.type,
      event.eventType,
      event.eventTypeName,
      event.action,
      event.actionKeyword,
      event.result,
      event.status,
      payload.type,
      payload.eventType,
      payload.eventTypeName,
      payload.action,
      payload.actionKeyword,
      payload.result,
      payload.status,
    ].map((value) => String(value ?? "").toLowerCase()).join(" ");
    return [
      "fire_suppression_hit",
      "fire-suppression-hit",
      "suppression_hit",
      "suppression-applied",
      "fire_source_extinguished",
      "fire-source-extinguished",
      "target_extinguished",
      "payload_released",
      "munition_released",
      "bomb_released",
      "release_completed",
      "releasefiresuppressionbomb",
    ].some((marker) => text.includes(marker));
  }

  #fireSourceExtinguished(
    targetId: string,
    snapshot: RuntimeSnapshot,
    scenario: LoadedScenario,
  ): boolean {
    const target = this.#findEntityById(snapshot, targetId, scenario);
    if (!target) return false;
    const values = [
      target.status,
      target.state,
      target.lifecycleState,
      target.fireState,
      target.effectState,
      target.suppressionState,
      target.extinguished,
      target.isExtinguished,
    ].map((value) => String(value ?? "").toLowerCase());
    return values.some((value) =>
      value === "true" ||
      value.includes("extinguish") ||
      value.includes("suppressed") ||
      value.includes("contained") ||
      value.includes("out"),
    );
  }

  #todoActionKeyword(todo: TodoItem): string {
    const metadata = todo.metadata ?? {};
    const binding = isRecord(metadata.runtimeBinding) ? metadata.runtimeBinding : {};
    return this.#uniqueStrings([
      todo.executorParams.action,
      todo.executorParams.actionKeyword,
      todo.executorParams.runtimeAction,
      metadata.actionKeyword,
      binding.actionKeyword,
    ])[0] ?? "";
  }

  #isWaypointActionKeyword(action: string): boolean {
    return [
      "NewHeading",
      "NewHeadings",
      "PolygonHeadings",
    ].includes(action);
  }

  #isFireSuppressionReleaseAction(action: string): boolean {
    return action === "releaseFireSuppressionBomb";
  }

  #todoTargetLocation(
    todo: TodoItem,
    input: TodoCycleInput,
  ): Record<string, number> | undefined {
    const params = todo.executorParams;
    const waypointParams = Array.isArray(params.params) ? params.params : [];
    const targetId = this.#todoTargetId(todo, input.scenario);
    const target = targetId && input.snapshot
      ? this.#findEntityById(input.snapshot, targetId, input.scenario)
      : undefined;
    return (
      this.#locationFromUnknown(params.targetLocation) ??
      this.#locationFromUnknown(params.dropLocation) ??
      this.#locationFromUnknown(params.location) ??
      this.#locationFromUnknown(params.Location) ??
      this.#locationFromUnknown(params.waypoint) ??
      this.#locationFromUnknown(params.params) ??
      this.#locationFromUnknown(waypointParams[0]) ??
      this.#locationFromEntity(target)
    );
  }

  #eventLocation(event: Record<string, unknown>): Record<string, number> | undefined {
    const payload = isRecord(event.payload) ? event.payload : {};
    return (
      this.#locationFromUnknown(event.location) ??
      this.#locationFromUnknown(event.position) ??
      this.#locationFromUnknown(event.entityLocation) ??
      this.#locationFromUnknown(event.detectionLocation) ??
      this.#locationFromUnknown(payload.location) ??
      this.#locationFromUnknown(payload.position) ??
      this.#locationFromUnknown(payload.entityLocation) ??
      this.#locationFromUnknown(payload.detectionLocation)
    );
  }

  #isObservationUpdateEvent(event: Record<string, unknown>): boolean {
    const type = String(event.type ?? event.eventType ?? event.eventTypeName ?? "").toLowerCase();
    if (type.includes("removed") || type.includes("remove")) return false;
    return (
      type.includes("target_updated") ||
      type.includes("target_detected") ||
      type.includes("fire_source_updated") ||
      type.includes("fire_source_detected") ||
      type.includes("gaeactor_detection_event")
    );
  }

  #todoCompletionRadiusMeters(todo: TodoItem, input: TodoCycleInput): number {
    const targetId = this.#todoTargetId(todo, input.scenario);
    const target = targetId && input.snapshot
      ? this.#findEntityById(input.snapshot, targetId, input.scenario)
      : undefined;
    const todoConfig = domainSection(input.scenario, "todo");
    const value = this.#firstFiniteNumber([
      todo.executorParams.completionRadiusMeters,
      todo.executorParams.arrivalRadiusMeters,
      todo.executorParams.approachRadiusMeters,
      todo.executorParams.observationRadiusMeters,
      todo.executorParams.dropRadiusMeters,
      todo.executorParams.releaseRadiusMeters,
      target?.completionRadiusMeters,
      target?.arrivalRadiusMeters,
      target?.approachRadiusMeters,
      target?.observationRadiusMeters,
      target?.dropRadiusMeters,
      todoConfig.defaultMotionCompletionRadiusMeters,
      todoConfig.defaultFlightCompletionRadiusMeters,
    ]);
    return value && value > 0 ? value : 500;
  }

  #todoApproachCompletionRadiusMeters(todo: TodoItem, input: TodoCycleInput): number {
    const targetId = this.#todoTargetId(todo, input.scenario);
    const target = targetId && input.snapshot
      ? this.#findEntityById(input.snapshot, targetId, input.scenario)
      : undefined;
    const todoConfig = domainSection(input.scenario, "todo");
    const value = this.#firstFiniteNumber([
      todo.executorParams.completionRadiusMeters,
      todo.executorParams.arrivalRadiusMeters,
      todo.executorParams.approachRadiusMeters,
      target?.completionRadiusMeters,
      target?.arrivalRadiusMeters,
      target?.approachRadiusMeters,
      todoConfig.defaultMotionCompletionRadiusMeters,
      todoConfig.defaultFlightCompletionRadiusMeters,
    ]);
    return value && value > 0 ? value : 500;
  }

  async #planFromSituationChanges(input: TodoCycleInput): Promise<void> {
    if (!input.snapshot) return;
    const todosBeforeLlm = input.blackboard.readTodoRegion();
    const cyclePrompt = buildTodoCyclePrompt({
      activeTodos: todosBeforeLlm
        .filter((todo) => activeTodoStates().has(todo.state))
        .slice(0, 10)
        .map((todo) => ({
          todoId: todo.todoId,
          title: todo.title,
          state: todo.state,
          goalId: todo.goalId,
          executorId: todo.executorId,
        })),
      changes: this.#snapshotSummary(input.snapshot),
      feedback: todosBeforeLlm
        .filter((todo) => todo.state === "completed" || todo.state === "blocked")
        .slice(-3)
        .map((todo) => ({
          todoId: todo.todoId,
          state: todo.state,
          blockedReason: todo.blockedReason,
          completedAtTick: todo.completedAtTick,
        })),
      availableExecutors: this.#executorSummaries(input.executorRegistry, input.scenario),
    });
    void writeLlmDebugEntry({
      traceId: `todo:${input.recordSig}:${input.tickId}:cycle:${this.#cycleCount}`,
      stage: "todo_cycle_prompt",
      kind: "todo_decision",
      recordSig: input.recordSig,
      agentId: "todo-scheduler",
      model: "todo-rules",
      tickId: input.tickId,
      payload: cyclePrompt,
    }).catch((error) => {
      this.#logger.debug({ err: error }, "failed to write todo cycle prompt debug log");
    });
    await this.#applyCycleOpsFromLlm(input, cyclePrompt);
  }

  #planRuntimeStrikeFromDetectedTargets(input: TodoCycleInput): void {
    if (!input.snapshot) return;
    const todos = input.blackboard.readTodoRegion();
    const targetCandidates = this.#newlyDetectedTargetCandidates(input.snapshot, input.scenario);
    if (targetCandidates.length === 0) return;

    const strikeExecutors = input.executorRegistry
      .all()
      .filter((executor) => executor.runtimeBinding?.actionKeyword === "wTWpSCUl");
    if (strikeExecutors.length === 0) {
      this.#logger.warn(
        {
          recordSig: input.recordSig,
          tickId: input.tickId,
          targetCount: targetCandidates.length,
          platformCount: input.snapshot.platforms.length,
          executorCount: input.executorRegistry.all().length,
          runtimeExecutorCount: input.executorRegistry
            .all()
            .filter((executor) => Boolean(executor.runtimeBinding)).length,
        },
        "todo planner skipped runtime strike: no wTWpSCUl runtime action executor",
      );
      this.#writeDecisionTrace(input, {
        status: "blocked_no_runtime_action_executor",
        inputSummary: this.#decisionInputSummary(targetCandidates),
        steps: [
          {
            title: "输入",
            text: this.#targetsText(targetCandidates),
          },
          {
            title: "判断",
            text: "发现目标需要进入打击处理，但当前快照没有 wTWpSCUl 运行时执行器。",
          },
          {
            title: "规划",
            text: "未发现绑定到 LaViC 实例动作的 wTWpSCUl 执行器，暂不生成 TODO，也不回退到静态执行器。",
          },
        ],
        plannerActions: [],
        availableExecutors: [],
      });
      return;
    }

    const usedExecutorIds = this.#usedExecutorIds(todos);
    const createdTodos: TodoItem[] = [];
    const plannerActions: Array<Record<string, unknown>> = [];

    for (const target of targetCandidates) {
      if (!target.location) {
        continue;
      }
      if (this.#targetAlreadyHandled(target.targetId, input.executionMemory)) {
        continue;
      }
      if (this.#hasConcreteStrikeTodo(todos, target.targetId)) {
        continue;
      }
      const executor = this.#selectStrikeExecutorForTarget(
        strikeExecutors,
        target,
        usedExecutorIds,
      );
      if (!executor?.runtimeBinding) {
        continue;
      }
      usedExecutorIds.add(executor.executorId);
      const todo: TodoItem = {
        todoId: `todo_strike_${target.targetId.replace(/[^a-zA-Z0-9_-]+/g, "_")}_${input.tickId}`,
        title: `打击目标 ${target.label}`,
        description: `慢决策 planner 选择 ${executor.executorId}，绑定实例 ${executor.runtimeBinding.instanceId} 执行 wTWpSCUl。`,
        state: "pending",
        goalId: "strike-detected-target",
        executorId: executor.executorId,
        executorParams: {
          targetId: target.targetId,
          targetLabel: target.label,
          confidence: target.confidence,
          LaunchWpk: "route0",
          Location: target.location,
        },
        priority: 95,
        dependsOn: [],
        trigger: { type: "immediate" },
        createdAtTick: input.tickId,
        updatedAtTick: input.tickId,
      };
      this.#writeTodo(input.blackboard, todo);
      createdTodos.push(todo);
      plannerActions.push({
        action: "create_todo",
        todoId: todo.todoId,
        goalId: todo.goalId,
        executorId: executor.executorId,
        binding: this.#compactRuntimeBinding(executor.runtimeBinding),
        params: todo.executorParams,
      });
    }

    this.#writeDecisionTrace(input, {
      status: createdTodos.length > 0 ? "created_runtime_strike_todos" : "no_new_todo",
      inputSummary: this.#decisionInputSummary(targetCandidates),
      steps: [
        {
          title: "输入",
          text: this.#targetsText(targetCandidates),
        },
        {
          title: "判断",
          text: "优先处理 target_detected 事件；若事件流缺失但当前快照已有探测目标，则按当前目标快照生成打击任务，并用执行记忆避免重复。",
        },
        {
          title: "规划",
          text:
            createdTodos.length > 0
              ? `planner 选择 ${createdTodos.length} 个运行时 wTWpSCUl 执行器，并把执行器加入 TODO 任务列表。`
              : "目标已存在任务或已有接受的打击命令，本轮不重复生成任务。",
        },
        {
          title: "参数",
          text:
            plannerActions.length > 0
              ? plannerActions
                  .map((action) =>
                    `${String(action.todoId)}: ${this.#paramsText(action.params)}`,
                  )
                  .join("; ")
              : "无新增参数分配。",
        },
      ],
      plannerActions,
      availableExecutors: strikeExecutors.map((executor) => ({
        executorId: executor.executorId,
        binding: this.#compactRuntimeBinding(executor.runtimeBinding),
      })),
    });
    if (createdTodos.length > 0) {
      this.#logger.warn(
        {
          recordSig: input.recordSig,
          tickId: input.tickId,
          createdTodoIds: createdTodos.map((todo) => todo.todoId),
          executorIds: createdTodos.map((todo) => todo.executorId),
          targetIds: createdTodos.map((todo) => String(todo.executorParams.targetId ?? "")),
        },
        "todo planner created runtime strike todos from detected targets",
      );
    }
  }

  #planTodosFromAssignmentArtifacts(input: TodoCycleInput): void {
    if (!input.snapshot) return;
    const rules = this.#assignmentTodoRules(input.scenario);
    if (rules.length === 0) return;

    const existingTodos = input.blackboard.readTodoRegion();
    const usedExecutorIds = this.#usedExecutorIds(existingTodos);
    const artifacts = this.#assignmentArtifactRecords(input);
    if (artifacts.length === 0) return;

    for (const artifactRecord of artifacts) {
      const artifactType = String(artifactRecord.artifact.type ?? "");
      if (!artifactType) continue;
      for (const rule of rules) {
        if (!rule.sourceArtifacts.includes(artifactType)) continue;
        const actorId = this.#firstStringFromFields(artifactRecord.artifact, rule.actorIdFields);
        const targetId = this.#firstStringFromFields(artifactRecord.artifact, rule.targetIdFields);
        if (!actorId || !targetId) continue;
        if (this.#hasAssignmentDerivedTodo(existingTodos, rule, actorId, targetId)) continue;

        const executor = this.#selectAssignmentExecutor(
          input,
          rule.action,
          actorId,
          usedExecutorIds,
        );
        if (!executor?.runtimeBinding) continue;

        const templateGoal = this.#findPlanGoal(
          input.scenario,
          rule.goalTemplateId ?? rule.goalId,
        );
        const actor = this.#findPlatformById(input.snapshot, executor.runtimeBinding.instanceId, input.scenario);
        const target = this.#findEntityById(input.snapshot, targetId, input.scenario);
        const targetLocation =
          this.#locationFromConfiguredFields(artifactRecord.artifact, rule.locationFields) ??
          this.#locationFromEntity(target);
        const actorLocation = this.#locationFromEntity(actor);
        if (rule.deriveHeadingToTarget && (!actorLocation || !targetLocation)) {
          continue;
        }
        const executorParams = this.#assignmentExecutorParams({
          rule,
          artifact: artifactRecord.artifact,
          targetId,
          targetLocation,
          actorLocation,
          executor,
          templateGoal,
        });
        const assignmentKey = this.#assignmentKey(rule, actorId, targetId);
        const todo: TodoItem = {
          todoId: `todo_${this.#sanitizeId(rule.goalId)}_${this.#sanitizeId(actorId)}_${this.#sanitizeId(targetId)}`,
          title: `${String(templateGoal?.title ?? rule.goalId)} → ${targetId}`,
          description: `Derived from ${artifactType} artifact ${String(artifactRecord.proposalId ?? "")}`.trim(),
          state: "pending",
          goalId: rule.goalId,
          executorId: executor.executorId,
          executorParams: {
            ...executorParams,
            targetId,
            assignmentKey,
            sourceArtifactType: artifactType,
            sourceProposalId: artifactRecord.proposalId,
          },
          priority: rule.priority ?? Number(templateGoal?.priority ?? 100),
          dependsOn: templateGoal ? this.#dependsOnFromGoal(templateGoal) : [],
          trigger: rule.trigger,
          createdAtTick: input.tickId,
          updatedAtTick: input.tickId,
          metadata: this.#goalExpansionMetadata({
            expander: "assignment-artifact",
            goalType: String(templateGoal?.type ?? rule.goalId),
            actionKeyword: rule.action,
            actorId: executor.runtimeBinding.instanceId,
            targetId,
            executor,
            assignmentKey,
            sourceArtifactType: artifactType,
            sourceProposalId: artifactRecord.proposalId,
          }),
        };
        this.#writeTodo(input.blackboard, todo);
        existingTodos.push(todo);
        usedExecutorIds.add(executor.executorId);
      }
    }
  }

  #assignmentTodoRules(scenario: LoadedScenario): AssignmentTodoRule[] {
    const planData = scenario.plans?.[0]?.data;
    const derivation = isRecord(planData?.todoDerivation) ? planData.todoDerivation : {};
    const entries = Array.isArray(derivation.assignmentTodos)
      ? derivation.assignmentTodos
      : [];
    return entries.flatMap((entry, index): AssignmentTodoRule[] => {
      if (!isRecord(entry)) return [];
      const action = this.#uniqueStrings([
        entry.action,
        entry.actionKeyword,
        entry.runtimeAction,
      ])[0];
      const sourceArtifacts = this.#uniqueStrings([
        entry.sourceArtifacts,
        entry.sourceArtifactTypes,
        entry.sourceArtifact,
      ]);
      if (!action || sourceArtifacts.length === 0) return [];
      const goalId = this.#uniqueStrings([
        entry.goalId,
        entry.todoGoalId,
        entry.id,
      ])[0] ?? `assignment-derived-${index + 1}`;
      const actorIdFields = this.#uniqueStrings([entry.actorIdFields, entry.actorField]);
      const targetIdFields = this.#uniqueStrings([entry.targetIdFields, entry.targetField]);
      const locationFields = this.#uniqueStrings([entry.locationFields, entry.locationField]);
      const targetParamKeys = this.#uniqueStrings([entry.targetParamKeys, entry.targetParamKey]);
      const paramFields = this.#uniqueStrings([
        entry.paramFields,
        entry.contextParamFields,
        entry.copyFieldsToParams,
      ]);
      const componentKeys = isRecord(entry.locationComponentParams)
        ? entry.locationComponentParams
        : {};
      const params = isRecord(entry.params) ? entry.params : {};
      return [{
        ruleId: this.#uniqueStrings([entry.ruleId, entry.id])[0] ?? goalId,
        sourceArtifacts,
        action,
        goalId,
        goalTemplateId: this.#uniqueStrings([entry.goalTemplateId, entry.paramsFromGoal])[0],
        actorIdFields: actorIdFields.length > 0 ? actorIdFields : ["actorId", "agentId", "platformId", "instanceId"],
        targetIdFields: targetIdFields.length > 0 ? targetIdFields : ["targetId", "target_id"],
        locationFields: locationFields.length > 0 ? locationFields : ["location", "targetLocation"],
        targetParamKeys: targetParamKeys.length > 0 ? targetParamKeys : ["targetId"],
        paramFields,
        trigger: entry.trigger !== undefined ? this.#triggerFromUnknown(entry.trigger) : { type: "immediate" },
        priority: Number.isFinite(Number(entry.priority)) ? Number(entry.priority) : undefined,
        params,
        locationParamKey: this.#uniqueStrings([entry.locationParamKey])[0],
        locationComponentParamKeys: {
          lon: this.#uniqueStrings([componentKeys.lon, componentKeys.longitude])[0],
          lat: this.#uniqueStrings([componentKeys.lat, componentKeys.latitude])[0],
          hgt: this.#uniqueStrings([componentKeys.hgt, componentKeys.alt, componentKeys.height])[0],
        },
        launchParamKey: this.#uniqueStrings([entry.launchParamKey])[0],
        launchParamPrefix: this.#uniqueStrings([entry.launchParamPrefix])[0],
        deriveHeadingToTarget: entry.deriveHeadingToTarget === true,
      }];
    });
  }

  #assignmentArtifactRecords(input: TodoCycleInput): AssignmentArtifactRecord[] {
    const records: AssignmentArtifactRecord[] = [];
    for (const tick of input.previousTicks) {
      for (const proposal of tick.proposals ?? []) {
        for (const artifact of proposal.artifacts ?? []) {
          if (isRecord(artifact)) {
            records.push({
              artifact,
              proposalId: proposal.proposalId,
              agentId: proposal.agentId,
              tickId: tick.tickId,
            });
          }
        }
      }
    }

    for (const entry of input.blackboard.readRegion("slowDecision").values()) {
      const value = isRecord(entry.value) ? entry.value : {};
      const proposals = Array.isArray(value.proposals) ? value.proposals : [];
      for (const proposal of proposals) {
        if (!isRecord(proposal)) continue;
        const artifacts = Array.isArray(proposal.artifacts) ? proposal.artifacts : [];
        for (const artifact of artifacts) {
          if (isRecord(artifact)) {
            records.push({
              artifact,
              proposalId: this.#uniqueStrings([proposal.proposalId])[0],
              agentId: this.#uniqueStrings([proposal.agentId])[0],
              tickId: Number.isFinite(Number(value.tickId)) ? Number(value.tickId) : entry.writtenAtTick,
            });
          }
        }
      }
    }

    const deduped: AssignmentArtifactRecord[] = [];
    const seen = new Set<string>();
    for (const record of records) {
      const key = [
        record.proposalId,
        record.agentId,
        record.tickId,
        this.#stableJson(record.artifact),
      ].map((value) => String(value ?? "")).join("|");
      if (seen.has(key)) continue;
      seen.add(key);
      deduped.push(record);
    }
    return deduped;
  }

  #selectAssignmentExecutor(
    input: TodoCycleInput,
    action: string,
    actorId: string,
    usedExecutorIds: Set<string>,
  ): FastExecutor | undefined {
    return input.executorRegistry.all().find((executor) =>
      executor.runtimeBinding?.actionKeyword === action &&
      !usedExecutorIds.has(executor.executorId) &&
      this.#idsMatch(
        input.snapshot,
        executor.runtimeBinding.instanceId,
        actorId,
        input.scenario,
      )
    );
  }

  #assignmentExecutorParams(input: {
    rule: AssignmentTodoRule;
    artifact: Record<string, unknown>;
    targetId: string;
    targetLocation?: Record<string, number>;
    actorLocation?: Record<string, number>;
    executor: FastExecutor;
    templateGoal?: Record<string, unknown>;
  }): Record<string, unknown> {
    const goal = input.templateGoal
      ? {
          ...input.templateGoal,
          params: {
            ...(isRecord(input.templateGoal.params) ? input.templateGoal.params : {}),
            ...input.rule.params,
          },
        }
      : {
          params: input.rule.params,
        };
    const params = input.executor.runtimeBinding
      ? this.#isFlightProfileActionKeyword(input.rule.action)
        ? this.#flightProfileParams(goal, input.executor.runtimeBinding, 0)
        : {
            ...this.#actionDefaultParams(input.executor.runtimeBinding),
            ...this.#actionParamsFromGoal(goal),
          }
      : this.#actionParamsFromGoal(goal);
    if (input.targetLocation) {
      params.targetLocation = input.targetLocation;
      if (input.rule.locationParamKey) {
        params[input.rule.locationParamKey] = input.targetLocation;
      }
      if (input.rule.locationComponentParamKeys.lon) {
        params[input.rule.locationComponentParamKeys.lon] = input.targetLocation.lon;
      }
      if (input.rule.locationComponentParamKeys.lat) {
        params[input.rule.locationComponentParamKeys.lat] = input.targetLocation.lat;
      }
      const targetHeight =
        input.targetLocation.hgt ??
        input.targetLocation.alt ??
        input.targetLocation.height;
      if (input.rule.locationComponentParamKeys.hgt) {
        params[input.rule.locationComponentParamKeys.hgt] = targetHeight;
      }
    }
    for (const key of input.rule.targetParamKeys) {
      params[key] = input.targetId;
    }
    if (
      input.rule.launchParamKey &&
      (
        params[input.rule.launchParamKey] === undefined ||
        String(params[input.rule.launchParamKey]).trim().length === 0
      )
    ) {
      params[input.rule.launchParamKey] = `${input.rule.launchParamPrefix ?? "route_"}${this.#sanitizeId(input.targetId)}`;
    }
    for (const field of input.rule.paramFields) {
      if (input.artifact[field] !== undefined) {
        params[field] = input.artifact[field];
      }
    }
    if (
      input.rule.deriveHeadingToTarget &&
      input.actorLocation &&
      input.targetLocation
    ) {
      params.CommandHeadingDeg = this.#bearingDegrees(input.actorLocation, input.targetLocation);
    }
    return Object.fromEntries(
      Object.entries(params).filter(([, value]) => value !== undefined),
    );
  }

  #isFlightProfileActionKeyword(action: string): boolean {
    return [
      "Heading",
      "Height",
      "Speed",
      "setAircraftSpeedHeadingHeight",
    ].includes(action);
  }

  #bearingDegrees(
    from: Record<string, number>,
    to: Record<string, number>,
  ): number {
    const lat1 = from.lat * Math.PI / 180;
    const lat2 = to.lat * Math.PI / 180;
    const deltaLon = (to.lon - from.lon) * Math.PI / 180;
    const y = Math.sin(deltaLon) * Math.cos(lat2);
    const x =
      Math.cos(lat1) * Math.sin(lat2) -
      Math.sin(lat1) * Math.cos(lat2) * Math.cos(deltaLon);
    return Math.round(((Math.atan2(y, x) * 180 / Math.PI) + 360) % 360);
  }

  #locationFromConfiguredFields(
    artifact: Record<string, unknown>,
    fields: string[],
  ): Record<string, number> | undefined {
    for (const field of fields) {
      const location = this.#locationFromUnknown(artifact[field]);
      if (location) return location;
    }
    return undefined;
  }

  #firstStringFromFields(
    record: Record<string, unknown>,
    fields: string[],
  ): string | undefined {
    return this.#uniqueStrings(fields.map((field) => record[field]))[0];
  }

  #hasAssignmentDerivedTodo(
    todos: TodoItem[],
    rule: AssignmentTodoRule,
    actorId: string,
    targetId: string,
  ): boolean {
    const assignmentKey = this.#assignmentKey(rule, actorId, targetId);
    return todos.some((todo) =>
      todo.state !== "cancelled" &&
      (
        todo.executorParams.assignmentKey === assignmentKey ||
        todo.metadata?.assignmentKey === assignmentKey
      )
    );
  }

  #assignmentKey(rule: AssignmentTodoRule, actorId: string, targetId: string): string {
    return [
      rule.ruleId,
      rule.action,
      actorId,
      targetId,
    ].map((value) => this.#sanitizeId(value)).join(":");
  }

  #targetEffectRules(scenario: LoadedScenario): TargetEffectRule[] {
    const todoConfig = domainSection(scenario, "todo");
    const entries = Array.isArray(todoConfig.targetEffects)
      ? todoConfig.targetEffects
      : [];
    return entries.flatMap((entry, index): TargetEffectRule[] => {
      if (!isRecord(entry)) return [];
      const actionKeywords = this.#uniqueStrings([
        entry.actionKeywords,
        entry.actionKeyword,
        entry.action,
      ]);
      if (actionKeywords.length === 0) return [];
      const componentKeys = isRecord(entry.locationComponentParams)
        ? entry.locationComponentParams
        : {};
      const targetParamKeys = this.#uniqueStrings([entry.targetParamKeys, entry.targetParamKey]);
      const targetMatchParamKeys = this.#uniqueStrings([
        entry.targetMatchParamKeys,
        entry.targetIdParamKeys,
        targetParamKeys,
      ]);
      const defaultRadiusMeters = this.#firstFiniteNumber([entry.defaultRadiusMeters]);
      return [{
        id: this.#uniqueStrings([entry.id, entry.ruleId])[0] ?? `target-effect-${index + 1}`,
        titleTemplate: this.#uniqueStrings([entry.titleTemplate])[0],
        descriptionTemplate: this.#uniqueStrings([entry.descriptionTemplate])[0],
        blockedReason: this.#uniqueStrings([entry.blockedReason])[0],
        goalTypeIncludes: this.#uniqueStrings([entry.goalTypeIncludes, entry.goalTypeInclude]),
        actionKeywords,
        requiredEffectKey: this.#uniqueStrings([entry.requiredEffectKey, entry.effectKey])[0],
        defaultTriggerEventTypes: this.#uniqueStrings([
          entry.defaultTriggerEventTypes,
          entry.triggerEventTypes,
        ]),
        detectionEventTypes: this.#uniqueStrings([
          entry.detectionEventTypes,
          entry.eventTypes,
        ]),
        detectionEventTypeIncludes: this.#uniqueStrings([
          entry.detectionEventTypeIncludes,
          entry.eventTypeIncludes,
        ]),
        targetTextIncludes: this.#uniqueStrings([
          entry.targetTextIncludes,
          entry.targetMarkers,
        ]),
        releaseTodoMarkers: this.#uniqueStrings([
          entry.releaseTodoMarkers,
          entry.todoMarkers,
          actionKeywords,
        ]),
        initialExpansion: this.#targetEffectInitialExpansion(entry),
        targetParamKeys: targetParamKeys.length > 0 ? targetParamKeys : ["targetId"],
        targetMatchParamKeys: targetMatchParamKeys.length > 0
          ? targetMatchParamKeys
          : ["targetId", "target_id"],
        goalParamFields: this.#uniqueStrings([entry.goalParamFields, entry.copyGoalFields]),
        locationFields: this.#uniqueStrings([entry.locationFields, entry.locationField]),
        radiusParamKeys: this.#uniqueStrings([
          entry.radiusParamKeys,
          entry.releaseRadiusParamKeys,
          entry.radiusFields,
        ]),
        defaultRadiusMeters: defaultRadiusMeters && defaultRadiusMeters > 0
          ? defaultRadiusMeters
          : undefined,
        locationParamKey: this.#uniqueStrings([entry.locationParamKey])[0],
        locationComponentParamKeys: {
          lon: this.#uniqueStrings([componentKeys.lon, componentKeys.longitude])[0],
          lat: this.#uniqueStrings([componentKeys.lat, componentKeys.latitude])[0],
          hgt: this.#uniqueStrings([componentKeys.hgt, componentKeys.alt, componentKeys.height])[0],
        },
        launchParamKey: this.#uniqueStrings([entry.launchParamKey])[0],
        launchParamPrefix: this.#uniqueStrings([entry.launchParamPrefix])[0],
      }];
    });
  }

  #targetEffectInitialExpansion(entry: Record<string, unknown>): boolean {
    if (entry.initialExpansion === false || entry.initialTodoExpansion === false) {
      return false;
    }
    const mode = this.#uniqueStrings([
      entry.initialExpansion,
      entry.initialTodoExpansion,
      entry.todoGeneration,
      entry.initialTodoGeneration,
      entry.expansionMode,
    ])[0]?.toLowerCase();
    return ![
      "false",
      "defer",
      "deferred",
      "artifact",
      "artifact-derived",
      "assignment",
      "assignment-derived",
      "none",
      "off",
      "disabled",
    ].includes(mode ?? "");
  }

  #defaultTargetEffectTrigger(scenario: LoadedScenario): TodoTrigger | undefined {
    const rule = this.#targetEffectRules(scenario).find((entry) =>
      entry.defaultTriggerEventTypes.length > 0,
    );
    return rule ? { type: "on_event", eventTypes: rule.defaultTriggerEventTypes } : undefined;
  }

  #targetEffectRuleForEventTypes(
    scenario: LoadedScenario,
    eventTypes: string[],
  ): TargetEffectRule | undefined {
    return this.#targetEffectRules(scenario).find((rule) =>
      this.#waitsForTargetEffectEvent(eventTypes, rule),
    );
  }

  #targetParamObject(targetId: string, rule: TargetEffectRule): Record<string, unknown> {
    const result: Record<string, unknown> = {};
    const keys = rule.targetParamKeys.length > 0 ? rule.targetParamKeys : ["targetId"];
    for (const key of keys) result[key] = targetId;
    return result;
  }

  #targetMatchParamValues(
    params: Record<string, unknown>,
    rule?: TargetEffectRule,
  ): string[] {
    const keys = rule?.targetMatchParamKeys.length
      ? rule.targetMatchParamKeys
      : ["targetId", "target_id"];
    return this.#uniqueStrings(keys.map((key) => params[key]));
  }

  #todoTargetId(
    todo: TodoItem,
    scenario: LoadedScenario,
    rule?: TargetEffectRule,
  ): string | undefined {
    const configuredKeys = this.#uniqueStrings([
      domainStringArray(scenario, "todo", "targetIdParamKeys"),
      rule?.targetMatchParamKeys,
      "targetId",
      "target_id",
    ]);
    const metadata = todo.metadata ?? {};
    return this.#uniqueStrings([
      configuredKeys.map((key) => todo.executorParams[key]),
      configuredKeys.map((key) => metadata[key]),
    ])[0];
  }

  #eventTypeMatchesRule(
    eventType: string,
    exactTypes: string[],
    includesTypes: string[],
  ): boolean {
    const normalized = this.#normalizeEventType(eventType);
    return exactTypes.some((expected) => normalized === this.#normalizeEventType(expected)) ||
      includesTypes.some((expected) => normalized.includes(this.#normalizeEventType(expected)));
  }

  #normalizeEventType(value: string): string {
    return value.toLowerCase().replace(/-/g, "_");
  }

  #textIncludesAny(text: string, markers: string[]): boolean {
    const normalized = text.toLowerCase();
    return markers.some((marker) => normalized.includes(marker.toLowerCase()));
  }

  #eventTargetIdFields(scenario?: LoadedScenario): string[] {
    if (!scenario) return [];
    return this.#uniqueStrings([
      domainStringArray(scenario, "identity", "eventTargetIdFields"),
      domainStringArray(scenario, "todo", "eventTargetIdFields"),
    ]);
  }

  #entityIdFields(scenario?: LoadedScenario): string[] {
    if (!scenario) return [];
    return this.#uniqueStrings([
      domainStringArray(scenario, "identity", "entityIdFields"),
      domainStringArray(scenario, "todo", "entityIdFields"),
    ]);
  }

  #semanticAliasPatterns(scenario?: LoadedScenario): Array<Record<string, unknown>> {
    if (!scenario) return [];
    const identity = domainSection(scenario, "identity");
    return Array.isArray(identity.semanticAliases)
      ? identity.semanticAliases.filter(isRecord)
      : [];
  }

  #valuesFromPaths(record: Record<string, unknown>, paths: string[]): unknown[] {
    return paths.map((path) => this.#valueFromPath(record, path));
  }

  #valueFromPath(record: Record<string, unknown>, path: string): unknown {
    const parts = path.split(".").filter(Boolean);
    let cursor: unknown = record;
    for (const part of parts) {
      if (!isRecord(cursor)) return undefined;
      cursor = cursor[part];
    }
    return cursor;
  }

  #renderAliasTemplate(template: string, match: RegExpExecArray): string {
    return template.replace(/\{(pad(\d+):)?(\d+)\}/g, (_full, _padExpr, padLength, indexText) => {
      const value = match[Number(indexText)] ?? "";
      return padLength ? value.padStart(Number(padLength), "0") : value;
    });
  }

  #formatTemplate(
    template: string | undefined,
    values: Record<string, unknown>,
  ): string | undefined {
    if (!template) return undefined;
    return template.replace(/\{([a-zA-Z0-9_]+)\}/g, (_full, key) =>
      String(values[key] ?? ""),
    );
  }

  #stableJson(value: unknown): string {
    if (Array.isArray(value)) {
      return `[${value.map((entry) => this.#stableJson(entry)).join(",")}]`;
    }
    if (!isRecord(value)) return JSON.stringify(value);
    return `{${Object.keys(value)
      .sort()
      .map((key) => `${JSON.stringify(key)}:${this.#stableJson(value[key])}`)
      .join(",")}}`;
  }

  #newlyDetectedTargetCandidates(
    snapshot: RuntimeSnapshot,
    scenario: LoadedScenario,
  ): PlannerTargetCandidate[] {
    if (
      this.#hasConfiguredTargetEffectGoal(scenario) &&
      !this.#hasStrikeDetectedTargetGoal(scenario)
    ) {
      return [];
    }

    const detectedTargetIds = this.#detectedTargetIdsFromEvents(snapshot, scenario);

    const targetIndex = new Map<string, Record<string, unknown>>();
    for (const target of [...snapshot.targets, ...snapshot.tracks]) {
      const record = isRecord(target) ? target : {};
      const targetId = String(record.targetId ?? record.id ?? record.agentId ?? "");
      for (const id of this.#entityIds(record, scenario)) {
        if (id) targetIndex.set(id, record);
      }
      if (targetId) targetIndex.set(targetId, record);
    }

    if (detectedTargetIds.size > 0) {
      return [...detectedTargetIds].flatMap((targetId) => {
        const event = this.#latestDetectionEventForTarget(snapshot, targetId, scenario);
        const record = {
          ...(event ?? {}),
          ...(targetIndex.get(targetId) ?? {}),
          targetId,
        };
        return [this.#targetCandidateFromRecord(record, targetId)];
      });
    }

    if (!this.#hasStrikeDetectedTargetGoal(scenario)) return [];
    return [...targetIndex.entries()].map(([targetId, record]) =>
      this.#targetCandidateFromRecord(record, targetId),
    );
  }

  #hasStrikeDetectedTargetGoal(scenario: LoadedScenario): boolean {
    return this.#planGoals(scenario).some((goal) => {
      const id = String(goal.id ?? goal.type ?? "");
      const trigger = isRecord(goal.trigger) ? goal.trigger : {};
      return id.includes("strike") || Boolean(trigger.targetDetectedBy);
    });
  }

  #hasConfiguredTargetEffectGoal(scenario: LoadedScenario): boolean {
    return this.#planGoals(scenario).some((goal) => {
      const goalType = String(goal.type ?? goal.goalId ?? goal.id ?? "");
      return Boolean(this.#targetEffectRuleForGoal(scenario, goal, goalType));
    });
  }

  #targetCandidateFromRecord(
    record: Record<string, unknown>,
    targetId: string,
  ): PlannerTargetCandidate {
    return {
      targetId,
      label: String(record.targetName ?? record.label ?? record.name ?? targetId),
      type: String(record.targetType ?? record.type ?? "detected"),
      confidence: this.#confidence(record.confidence),
      location:
        this.#locationFromUnknown(record.location) ??
        this.#locationFromUnknown(record.position) ??
        this.#locationFromUnknown(record.detectionLocation) ??
        this.#locationFromUnknown(record.entityLocation),
      raw: record,
    };
  }

  #detectedTargetIdsFromEvents(
    snapshot: RuntimeSnapshot,
    scenario: LoadedScenario,
  ): Set<string> {
    const ids = new Set<string>();
    for (const event of snapshot.recentEvents) {
      const record = isRecord(event) ? event : {};
      if (!this.#isTargetDetectionEvent(record)) continue;
      for (const targetId of this.#eventTargetIds(record, scenario)) {
        ids.add(targetId);
      }
    }
    return ids;
  }

  #latestDetectionEventForTarget(
    snapshot: RuntimeSnapshot,
    targetId: string,
    scenario: LoadedScenario,
  ): Record<string, unknown> | undefined {
    for (let index = snapshot.recentEvents.length - 1; index >= 0; index -= 1) {
      const record = isRecord(snapshot.recentEvents[index])
        ? snapshot.recentEvents[index] as Record<string, unknown>
        : {};
      if (!this.#isTargetDetectionEvent(record)) continue;
      if (this.#eventTargetIds(record, scenario).some((eventTargetId) =>
        this.#idsMatch(snapshot, eventTargetId, targetId, scenario),
      )) {
        return record;
      }
    }
    return undefined;
  }

  #isTargetDetectionEvent(event: Record<string, unknown>): boolean {
    const type = String(event.type ?? event.eventType ?? event.eventTypeName ?? "").toLowerCase();
    return (
      type === "target_detected" ||
      type === "targetdetected" ||
      type === "gaeactor_detection_event" ||
      type.includes("target_detect") ||
      type.includes("detection")
    );
  }

  #selectStrikeExecutorForTarget(
    executors: ReturnType<FastExecutorRegistry["all"]>,
    target: PlannerTargetCandidate,
    usedExecutorIds: Set<string>,
  ) {
    const preferredAssetIds = this.#preferredAssetIds(target.raw);
    return (
      executors.find((executor) =>
        executor.runtimeBinding &&
        preferredAssetIds.has(executor.runtimeBinding.instanceId) &&
        !usedExecutorIds.has(executor.executorId),
      ) ??
      executors.find((executor) => !usedExecutorIds.has(executor.executorId))
    );
  }

  #preferredAssetIds(target: Record<string, unknown>): Set<string> {
    const values = [
      target.handleAgentIds,
      target.handleagentsId,
      target.weaponIds,
      target.missileIds,
      target.assetIds,
      target.strikeAssetIds,
    ];
    const ids = new Set<string>();
    for (const value of values) {
      if (!Array.isArray(value)) continue;
      for (const entry of value) {
        if (typeof entry === "string" && entry.length > 0) ids.add(entry);
      }
    }
    return ids;
  }

  #targetAlreadyHandled(targetId: string, executionMemory: ExecutionRecord[]): boolean {
    return executionMemory.some((record) =>
      ["accepted", "applied", "success", "completed", "ok"].includes(
        String(record.status ?? "").toLowerCase(),
      ) &&
      record.action === "wTWpSCUl" &&
      record.targetId === targetId,
    );
  }

  #hasConcreteStrikeTodo(todos: TodoItem[], targetId: string): boolean {
    return todos.some((todo) =>
      todo.state !== "cancelled" &&
      todo.goalId.includes("strike") &&
      String(todo.executorParams.targetId ?? "") === targetId,
    );
  }

  #writeDecisionTrace(
    input: TodoCycleInput,
    trace: {
      status: string;
      inputSummary: Record<string, unknown>;
      steps: Array<{ title: string; text: string }>;
      plannerActions: Array<Record<string, unknown>>;
      availableExecutors: Array<Record<string, unknown>>;
    },
  ): void {
    const traceId = `todo_planner_${input.recordSig}_${input.tickId}_${this.#cycleCount}`;
    const value = {
      traceId,
      kind: "todo_planner",
      status: trace.status,
      tickId: input.tickId,
      cycle: this.#cycleCount,
      inputSummary: trace.inputSummary,
      steps: trace.steps,
      plannerActions: trace.plannerActions,
      availableExecutors: trace.availableExecutors,
    };
    input.blackboard.writeFact("decisionTrace", traceId, value, { agentId: "todo-scheduler" }, {
      factType: "runtime.event",
      source: "slow-agent",
    });
    input.blackboard.writeFact("decisionTrace", "latest", value, { agentId: "todo-scheduler" }, {
      factType: "runtime.event",
      source: "slow-agent",
    });
  }

  #decisionInputSummary(
    targets: PlannerTargetCandidate[],
  ): Record<string, unknown> {
    return {
      targets: targets.map((target) => ({
        targetId: target.targetId,
        label: target.label,
        type: target.type,
        confidence: target.confidence,
        location: target.location ?? null,
      })),
    };
  }

  #targetsText(targets: PlannerTargetCandidate[]): string {
    return targets
      .map((target) =>
        `当前发现目标 ${target.label}(${target.targetId})，位置 ${this.#locationText(target.location)}，置信度 ${Math.round(target.confidence * 100)}%。`,
      )
      .join(" ");
  }

  #paramsText(value: unknown): string {
    const params = isRecord(value) ? value : {};
    return [
      `targetId=${String(params.targetId ?? "")}`,
      `LaunchWpk=${String(params.LaunchWpk ?? "")}`,
      `Location=${this.#locationText(this.#locationFromUnknown(params.Location))}`,
    ].join(", ");
  }

  #confidence(value: unknown): number {
    const parsed = Number(value);
    if (!Number.isFinite(parsed)) return 0.8;
    if (parsed > 1) return Math.max(0, Math.min(1, parsed / 100));
    return Math.max(0, Math.min(1, parsed));
  }

  #locationFromUnknown(value: unknown): Record<string, number> | undefined {
    if (Array.isArray(value)) {
      const lon = Number(value[0]);
      const lat = Number(value[1]);
      const hgt = Number(value[2] ?? 0);
      return this.#validLocation(lon, lat, hgt);
    }
    if (!isRecord(value)) return undefined;
    const lon = Number(value.lon ?? value.lng ?? value.longitude);
    const lat = Number(value.lat ?? value.latitude);
    const hgt = Number(value.hgt ?? value.alt ?? value.height ?? 0);
    return this.#validLocation(lon, lat, hgt);
  }

  #validLocation(
    lon: number,
    lat: number,
    hgt: number,
  ): Record<string, number> | undefined {
    if (!Number.isFinite(lon) || !Number.isFinite(lat)) return undefined;
    if (lon < -180 || lon > 180 || lat < -90 || lat > 90) return undefined;
    const safeHgt = Number.isFinite(hgt) ? hgt : 0;
    if (safeHgt < -10_000 || safeHgt > 1_000_000) return undefined;
    return { lon, lat, hgt: safeHgt };
  }

  #locationText(location: Record<string, number> | undefined): string {
    if (!location) return "未知";
    return `x=${location.lon.toFixed(6)}, y=${location.lat.toFixed(6)}, h=${location.hgt.toFixed(1)}`;
  }

  #dependenciesComplete(todo: TodoItem, allTodos: TodoItem[]): boolean {
    return this.#dependencyResolution(todo, allTodos).complete;
  }

  #dependencyResolution(todo: TodoItem, allTodos: TodoItem[]): TodoDependencyResolution {
    if (todo.dependsOn.length === 0) {
      return {
        complete: true,
        waitingDependencyIds: [],
        missingDependencyIds: [],
        resolved: [],
      };
    }
    const byId = new Map(allTodos.map((item) => [item.todoId, item]));
    const byGoalId = new Map(allTodos.map((item) => [item.goalId, item]));
    const waitingDependencyIds: string[] = [];
    const missingDependencyIds: string[] = [];
    const resolved: TodoDependencyResolution["resolved"] = [];

    for (const requestedId of todo.dependsOn) {
      const dependency = byId.get(requestedId) ?? byGoalId.get(requestedId);
      if (!dependency) {
        missingDependencyIds.push(requestedId);
        resolved.push({ requestedId });
        continue;
      }
      resolved.push({
        requestedId,
        todoId: dependency.todoId,
        goalId: dependency.goalId,
        state: dependency.state,
      });
      if (dependency.state !== "completed") {
        waitingDependencyIds.push(dependency.todoId);
      }
    }

    return {
      complete: waitingDependencyIds.length === 0 && missingDependencyIds.length === 0,
      waitingDependencyIds,
      missingDependencyIds,
      resolved,
    };
  }

  #writePendingDependencyDiagnostics(
    blackboard: InMemoryBlackboard,
    todo: TodoItem,
    tickId: number,
    resolution: TodoDependencyResolution,
  ): void {
    const waitingIds = this.#uniqueStrings([
      resolution.waitingDependencyIds,
      resolution.missingDependencyIds,
    ]);
    const pendingReason = resolution.missingDependencyIds.length > 0
      ? "waiting_dependency_missing"
      : "waiting_dependency";
    const currentResolution = isRecord(todo.metadata?.dependencyResolution)
      ? todo.metadata.dependencyResolution
      : {};
    const nextTodo: TodoItem = {
      ...todo,
      pendingReason,
      waitingDependencyIds: waitingIds,
      updatedAtTick: tickId,
      metadata: {
        ...(todo.metadata ?? {}),
        dependencyResolution: {
          ...currentResolution,
          checkedAtTick: tickId,
          complete: false,
          waitingDependencyIds: resolution.waitingDependencyIds,
          missingDependencyIds: resolution.missingDependencyIds,
          resolved: resolution.resolved,
        },
      },
    };
    const currentFingerprint = this.#stableJson({
      waitingDependencyIds: Array.isArray(currentResolution.waitingDependencyIds)
        ? currentResolution.waitingDependencyIds
        : [],
      missingDependencyIds: Array.isArray(currentResolution.missingDependencyIds)
        ? currentResolution.missingDependencyIds
        : [],
      resolved: Array.isArray(currentResolution.resolved)
        ? currentResolution.resolved
        : [],
    });
    const nextFingerprint = this.#stableJson({
      waitingDependencyIds: resolution.waitingDependencyIds,
      missingDependencyIds: resolution.missingDependencyIds,
      resolved: resolution.resolved,
    });
    if (
      todo.pendingReason === nextTodo.pendingReason &&
      this.#sameStringArray(todo.waitingDependencyIds ?? [], nextTodo.waitingDependencyIds ?? []) &&
      currentFingerprint === nextFingerprint
    ) {
      return;
    }
    this.#writeTodo(blackboard, nextTodo);
  }

  #sameStringArray(left: string[], right: string[]): boolean {
    if (left.length !== right.length) return false;
    return left.every((value, index) => value === right[index]);
  }

  #guardSingleUseExecutor(todo: TodoItem, existingTodos: TodoItem[]): TodoItem {
    if (
      todo.state !== "blocked" &&
      this.#usedExecutorIds(existingTodos, todo.todoId).has(todo.executorId)
    ) {
      return {
        ...todo,
        state: "blocked",
        blockedReason: this.#executorAlreadyUsedReason(todo.executorId),
      };
    }
    return todo;
  }

  #usedExecutorIds(todos: TodoItem[], excludeTodoId?: string): Set<string> {
    const used = new Set<string>();
    for (const todo of todos) {
      if (todo.todoId === excludeTodoId) continue;
      if (!this.#reservesExecutor(todo)) continue;
      used.add(todo.executorId);
    }
    return used;
  }

  #reservesExecutor(todo: TodoItem): boolean {
    if (!todo.executorId || todo.executorId === "unmatched") return false;
    if (todo.state === "cancelled") return false;
    if (todo.state === "blocked") return Boolean(todo.lastCommandIds?.length);
    return true;
  }

  #executorAlreadyUsedReason(executorId?: string): string {
    return executorId
      ? `执行器已被占用或已使用: ${executorId}`
      : "执行器已被占用或已使用";
  }

  #triggerSatisfied(todo: TodoItem, input: TodoCycleInput): boolean {
    const trigger = todo.trigger;
    if (trigger.type === "immediate") return true;
    if (trigger.type === "on_tick") {
      return input.tickId > 0 && input.tickId % trigger.everyTicks === 0;
    }
    if (trigger.type === "on_event") {
      const events = input.snapshot?.recentEvents ?? [];
      const targetEffectRule = this.#targetEffectRuleForEventTypes(input.scenario, trigger.eventTypes);
      const todoTargetId = this.#todoTargetId(todo, input.scenario, targetEffectRule) ?? "";
      if (targetEffectRule) {
        const snapshot = input.snapshot;
        if (!snapshot) return false;
        if (!this.#isTargetEffectReleaseTodo(todo, targetEffectRule)) {
          if (!todoTargetId && this.#isFlightProfileTodo(todo)) {
            return false;
          }
          return events.some((event) =>
            this.#isTargetEffectDetectionEvent(
              event,
              todoTargetId,
              snapshot,
              input.scenario,
              targetEffectRule,
            )
          );
        }
        return this.#targetEffectReleaseGateSatisfied(
          todo,
          todoTargetId,
          trigger.eventTypes,
          snapshot,
          input.scenario,
          targetEffectRule,
        );
      }
      return events.some((event) => {
        const type = String(event.type ?? event.eventType ?? event.eventTypeName ?? "");
        const typeMatched = trigger.eventTypes.some((expected) =>
          type.toLowerCase().includes(expected.toLowerCase()),
        );
        if (!typeMatched) return false;
        const eventTargetId = this.#eventTargetId(event, input.scenario);
        return !eventTargetId ||
          !todoTargetId ||
          this.#idsMatch(
            input.snapshot,
            eventTargetId,
            todoTargetId,
            input.scenario,
          );
      });
    }
    const entry = trigger.blackboardKey
      ? input.blackboard.read(trigger.blackboardRegion, trigger.blackboardKey)
      : undefined;
    if (entry && trigger.minRevision !== undefined) {
      return entry.version > trigger.minRevision;
    }
    return Boolean(entry);
  }

  #targetEffectReleaseGateSatisfied(
    todo: TodoItem,
    todoTargetId: string,
    eventTypes: string[],
    snapshot: RuntimeSnapshot | undefined,
    scenario: LoadedScenario,
    rule: TargetEffectRule,
  ): boolean {
    if (!todoTargetId || !snapshot) return false;
    if (!this.#waitsForTargetEffectEvent(eventTypes, rule)) return false;
    if (this.#targetEffectDetectedByReleasePlatform(todo, todoTargetId, snapshot, scenario, rule)) {
      return true;
    }

    const targetLocation = this.#targetEffectLocationForTodo(todo, todoTargetId, snapshot, scenario, rule);
    const releaseLocation = this.#targetEffectReleasePlatformLocation(todo, snapshot, scenario);
    if (!targetLocation || !releaseLocation) return false;

    const radiusMeters = this.#targetEffectReleaseRadiusMeters(todo, todoTargetId, snapshot, scenario, rule);
    if (radiusMeters === undefined) return false;
    return this.#horizontalDistanceMeters(releaseLocation, targetLocation) <= radiusMeters;
  }

  #waitsForTargetEffectEvent(eventTypes: string[], rule: TargetEffectRule): boolean {
    return eventTypes.some((eventType) =>
      this.#eventTypeMatchesRule(eventType, rule.detectionEventTypes, rule.detectionEventTypeIncludes),
    );
  }

  #isTargetEffectReleaseTodo(todo: TodoItem, rule: TargetEffectRule): boolean {
    const metadata = todo.metadata ?? {};
    const binding = isRecord(metadata.runtimeBinding) ? metadata.runtimeBinding : {};
    const haystack = [
      metadata.actionKeyword,
      metadata.goalType,
      metadata.expander,
      binding.actionKeyword,
      todo.executorParams.actionKeyword,
      todo.executorParams.action,
      todo.goalId,
      todo.executorId,
    ]
      .map((value) => String(value ?? "").toLowerCase())
      .join(" ");
    return rule.releaseTodoMarkers.some((marker) =>
      haystack.includes(marker.toLowerCase()),
    );
  }

  #isFlightProfileTodo(todo: TodoItem): boolean {
    const metadata = todo.metadata ?? {};
    const binding = isRecord(metadata.runtimeBinding) ? metadata.runtimeBinding : {};
    return [
      metadata.actionKeyword,
      metadata.goalType,
      metadata.expander,
      binding.actionKeyword,
      todo.executorParams.actionKeyword,
      todo.executorParams.action,
      todo.goalId,
      todo.executorId,
    ]
      .map((value) => String(value ?? ""))
      .some((value) => this.#isFlightProfileActionKeyword(value));
  }

  #targetEffectDetectedByReleasePlatform(
    todo: TodoItem,
    todoTargetId: string,
    snapshot: RuntimeSnapshot,
    scenario: LoadedScenario,
    rule: TargetEffectRule,
  ): boolean {
    const releaseActorIds = this.#targetEffectReleaseActorIds(todo, snapshot, scenario);
    if (releaseActorIds.size === 0) return false;
    return (snapshot.recentEvents ?? []).some((event) => {
      const eventTargetIds = this.#eventTargetIds(event, scenario);
      if (
        eventTargetIds.length > 0 &&
        !eventTargetIds.some((eventTargetId) =>
          this.#idsMatch(snapshot, eventTargetId, todoTargetId, scenario),
        )
      ) {
        return false;
      }
      if (!this.#isTargetEffectDetectionEvent(event, todoTargetId, snapshot, scenario, rule)) return false;
      const eventSourceIds = this.#eventSourceIds(event);
      return eventSourceIds.some((sourceId) => releaseActorIds.has(sourceId));
    });
  }

  #isTargetEffectDetectionEvent(
    event: Record<string, unknown>,
    todoTargetId: string,
    snapshot: RuntimeSnapshot,
    scenario: LoadedScenario,
    rule: TargetEffectRule,
  ): boolean {
    const type = String(event.type ?? event.eventType ?? event.eventTypeName ?? "");
    const eventTargetIds = this.#eventTargetIds(event, scenario);
    const targetMatches = !todoTargetId
      ? true
      : eventTargetIds.some((eventTargetId) =>
          this.#idsMatch(snapshot, eventTargetId, todoTargetId, scenario),
        );
    if (this.#eventTypeMatchesRule(type, rule.detectionEventTypes, [])) {
      return targetMatches;
    }
    if (this.#eventTypeMatchesRule(type, [], rule.detectionEventTypeIncludes)) {
      const payload = isRecord(event.payload) ? event.payload : {};
      const eventText = [
        ...this.#valuesFromPaths(event, this.#eventTargetIdFields(scenario)),
        event.canonicalTargetId,
        event.semanticId,
        event.targetName,
        event.label,
        ...this.#valuesFromPaths(payload, this.#eventTargetIdFields(scenario)),
        payload.canonicalTargetId,
        payload.semanticId,
        payload.targetName,
        payload.label,
      ]
        .map((value) => String(value ?? "").toLowerCase())
        .join(" ");
      if (this.#textIncludesAny(eventText, rule.targetTextIncludes)) {
        return targetMatches;
      }
      const target = this.#findEntityById(snapshot, todoTargetId, scenario);
      const targetText = [
        target?.type,
        target?.targetType,
        target?.role,
        target?.label,
        target?.targetName,
      ]
        .map((value) => String(value ?? "").toLowerCase())
        .join(" ");
      if (this.#textIncludesAny(targetText, rule.targetTextIncludes)) return targetMatches;
      if (!todoTargetId) {
        return this.#eventTargetIds(event, scenario).some((targetId) => {
          const eventTarget = this.#findEntityById(snapshot, targetId, scenario);
          const eventTargetText = [
            eventTarget?.type,
            eventTarget?.targetType,
            eventTarget?.role,
            eventTarget?.label,
            eventTarget?.targetName,
          ]
            .map((value) => String(value ?? "").toLowerCase())
            .join(" ");
          return this.#textIncludesAny(eventTargetText, rule.targetTextIncludes);
        });
      }
      return false;
    }
    return false;
  }

  #eventSourceIds(event: Record<string, unknown>): string[] {
    const payload = isRecord(event.payload) ? event.payload : {};
    const nestedSource = isRecord(event.source) ? event.source : {};
    return this.#uniqueStrings([
      event.sourceAgentId,
      event.source_agent_id,
      event.detectedBy,
      event.detected_by,
      event.sensorId,
      event.sensor_id,
      event.sourceId,
      event.source_id,
      nestedSource.agentId,
      nestedSource.id,
      payload.sourceAgentId,
      payload.source_agent_id,
      payload.detectedBy,
      payload.detected_by,
      payload.sensorId,
      payload.sensor_id,
      payload.sourceId,
      payload.source_id,
    ]);
  }

  #targetEffectLocationForTodo(
    todo: TodoItem,
    todoTargetId: string,
    snapshot: RuntimeSnapshot,
    scenario: LoadedScenario,
    rule: TargetEffectRule,
  ): Record<string, number> | undefined {
    const target = this.#findEntityById(snapshot, todoTargetId, scenario);
    return this.#locationFromEntity(target) ?? this.#targetEffectLocationFromTodo(todo, rule);
  }

  #targetEffectLocationFromTodo(
    todo: TodoItem,
    rule: TargetEffectRule,
  ): Record<string, number> | undefined {
    const params = todo.executorParams;
    for (const field of rule.locationFields) {
      const location = this.#locationFromUnknown(params[field]);
      if (location) return location;
    }
    if (rule.locationParamKey) {
      const location = this.#locationFromUnknown(params[rule.locationParamKey]);
      if (location) return location;
    }
    const lonKey = rule.locationComponentParamKeys.lon;
    const latKey = rule.locationComponentParamKeys.lat;
    if (!lonKey || !latKey) return undefined;
    return this.#validLocation(
      Number(params[lonKey]),
      Number(params[latKey]),
      Number(rule.locationComponentParamKeys.hgt ? params[rule.locationComponentParamKeys.hgt] : 0),
    );
  }

  #targetEffectReleasePlatformLocation(
    todo: TodoItem,
    snapshot: RuntimeSnapshot,
    scenario: LoadedScenario,
  ): Record<string, number> | undefined {
    const releaseActorId = this.#todoRuntimeInstanceId(todo);
    const releaseActor = releaseActorId
      ? this.#findPlatformById(snapshot, releaseActorId, scenario)
      : undefined;
    const carrier = this.#carrierPlatformForReleaseActor(todo, snapshot, releaseActor, scenario);
    return this.#locationFromEntity(carrier) ?? this.#locationFromEntity(releaseActor);
  }

  #targetEffectReleaseActorIds(
    todo: TodoItem,
    snapshot: RuntimeSnapshot,
    scenario: LoadedScenario,
  ): Set<string> {
    const result = new Set<string>();
    const releaseActorId = this.#todoRuntimeInstanceId(todo);
    if (releaseActorId) result.add(releaseActorId);
    const releaseActor = releaseActorId
      ? this.#findPlatformById(snapshot, releaseActorId, scenario)
      : undefined;
    const carrier = this.#carrierPlatformForReleaseActor(todo, snapshot, releaseActor, scenario);
    const carrierId = carrier ? this.#entityId(carrier) : undefined;
    if (carrierId) result.add(carrierId);
    return result;
  }

  #carrierPlatformForReleaseActor(
    todo: TodoItem,
    snapshot: RuntimeSnapshot,
    releaseActor: Record<string, unknown> | undefined,
    scenario: LoadedScenario,
  ): Record<string, unknown> | undefined {
    const params = todo.executorParams;
    const explicitCarrierIds = this.#uniqueStrings([
      params.carrierAircraftId,
      params.carrierId,
      params.parentAgentId,
      params.parentId,
      params.mountParentId,
    ]);
    for (const carrierId of explicitCarrierIds) {
      const carrier = this.#findPlatformById(snapshot, carrierId, scenario);
      if (carrier) return carrier;
    }

    const parentId = releaseActor ? this.#parentEntityId(releaseActor) : undefined;
    return parentId ? this.#findPlatformById(snapshot, parentId, scenario) : undefined;
  }

  #targetEffectReleaseRadiusMeters(
    todo: TodoItem,
    todoTargetId: string,
    snapshot: RuntimeSnapshot,
    scenario: LoadedScenario,
    rule: TargetEffectRule,
  ): number | undefined {
    const target = this.#findEntityById(snapshot, todoTargetId, scenario);
    const todoValues = rule.radiusParamKeys.map((key) => todo.executorParams[key]);
    const targetValues = rule.radiusParamKeys.map((key) => target?.[key]);
    const value = this.#firstFiniteNumber([...todoValues, ...targetValues]);
    return value && value > 0 ? value : rule.defaultRadiusMeters;
  }

  #horizontalDistanceMeters(
    left: Record<string, number>,
    right: Record<string, number>,
  ): number {
    const averageLat = ((left.lat + right.lat) / 2) * Math.PI / 180;
    const dx = (right.lon - left.lon) * 111_320 * Math.cos(averageLat);
    const dy = (right.lat - left.lat) * 110_540;
    return Math.hypot(dx, dy);
  }

  #locationFromEntity(entity: Record<string, unknown> | undefined): Record<string, number> | undefined {
    if (!entity) return undefined;
    return (
      this.#locationFromUnknown(entity.position) ??
      this.#locationFromUnknown(entity.location) ??
      this.#locationFromUnknown(entity.entityLocation) ??
      this.#locationFromUnknown(entity.detectionLocation) ??
      this.#locationFromUnknown(entity)
    );
  }

  #findEntityById(
    snapshot: RuntimeSnapshot,
    entityId: string,
    scenario?: LoadedScenario,
  ): Record<string, unknown> | undefined {
    return [...snapshot.targets, ...snapshot.tracks, ...snapshot.platforms].find((entity) =>
      this.#entityMatchesId(snapshot, entity as Record<string, unknown>, entityId, scenario),
    ) as Record<string, unknown> | undefined;
  }

  #findPlatformById(
    snapshot: RuntimeSnapshot,
    entityId: string,
    scenario?: LoadedScenario,
  ): Record<string, unknown> | undefined {
    return snapshot.platforms.find((platform) =>
      this.#entityMatchesId(snapshot, platform as Record<string, unknown>, entityId, scenario),
    ) as Record<string, unknown> | undefined;
  }

  #entityId(entity: Record<string, unknown>): string | undefined {
    const value =
      entity.targetId ??
      entity.target_id ??
      entity.canonicalTargetId ??
      entity.semanticId ??
      entity.agentId ??
      entity.agent_id ??
      entity.id ??
      entity.agentInstId ??
      entity.runtime_agent_id;
    return typeof value === "string" && value.length > 0 ? value : undefined;
  }

  #parentEntityId(entity: Record<string, unknown>): string | undefined {
    const direct = this.#uniqueStrings([
      entity.parentAgentId,
      entity.parent_agent_id,
      entity.parentId,
      entity.parent_id,
      entity.mountParentId,
      entity.mount_parent_id,
      entity.carrierAircraftId,
      entity.carrierId,
      entity.attachedTo,
    ])[0];
    if (direct) return direct;

    const path = typeof entity.asmParentPath === "string" ? entity.asmParentPath : "";
    if (!path) return undefined;
    const parts = path.split("/").filter(Boolean);
    if (parts.length < 2) return undefined;
    const entityId = this.#entityId(entity);
    const ownIndex = entityId ? parts.lastIndexOf(entityId) : -1;
    if (ownIndex > 0) return parts[ownIndex - 1];
    return parts.at(-2);
  }

  #todoRuntimeInstanceId(todo: TodoItem): string | undefined {
    const binding = isRecord(todo.metadata?.runtimeBinding)
      ? todo.metadata.runtimeBinding
      : {};
    const value = this.#uniqueStrings([
      todo.executorParams.agentId,
      todo.executorParams.agent_id,
      todo.executorParams.instanceId,
      todo.executorParams.runtimeInstanceId,
      binding.instanceId,
    ])[0];
    if (value) return value;
    const match = /^runtime-action:([^:]+):/.exec(todo.executorId);
    return match?.[1];
  }

  #todoActorEvidenceIds(todo: TodoItem): Set<string> {
    return new Set(this.#uniqueStrings([
      this.#todoRuntimeInstanceId(todo),
      todo.executorParams.agentId,
      todo.executorParams.agent_id,
      todo.executorParams.instanceId,
      todo.executorParams.runtimeInstanceId,
      todo.executorParams.actorId,
      todo.executorParams.actor_id,
      todo.executorParams.aircraftId,
      todo.executorParams.aircraft_id,
      todo.executorParams.observedBy,
      todo.executorParams.observed_by,
      todo.executorParams.payloadId,
      todo.executorParams.payload_id,
    ]));
  }

  #eventTargetId(
    event: Record<string, unknown>,
    scenario?: LoadedScenario,
  ): string | undefined {
    return this.#eventTargetIds(event, scenario)[0];
  }

  #eventTargetIds(
    event: Record<string, unknown>,
    scenario?: LoadedScenario,
  ): string[] {
    const payload = isRecord(event.payload) ? event.payload : {};
    const nestedTarget = isRecord(event.target) ? event.target : undefined;
    const configuredFields = this.#eventTargetIdFields(scenario);
    return this.#uniqueStrings([
      event.targetId ??
      event.target_id ??
      event.entityId ??
      event.entity_id ??
      event.canonicalTargetId ??
      event.semanticId ??
      payload.targetId ??
      payload.target_id ??
      payload.entityId ??
      payload.entity_id ??
      payload.canonicalTargetId ??
      payload.semanticId ??
      nestedTarget?.targetId ??
      nestedTarget?.canonicalTargetId ??
      nestedTarget?.semanticId ??
      nestedTarget?.id,
      this.#valuesFromPaths(event, configuredFields),
      this.#valuesFromPaths(payload, configuredFields),
      nestedTarget ? this.#valuesFromPaths(nestedTarget, configuredFields) : [],
      event.targetAliases,
      payload.targetAliases,
      nestedTarget?.targetAliases,
      event.id,
    ]);
  }

  #entityMatchesId(
    snapshot: RuntimeSnapshot,
    entity: Record<string, unknown>,
    entityId: string,
    scenario?: LoadedScenario,
  ): boolean {
    return this.#entityIds(entity, scenario).some((candidate) =>
      this.#idsMatch(snapshot, candidate, entityId, scenario),
    );
  }

  #idsMatch(
    snapshot: RuntimeSnapshot | undefined,
    left: string | undefined,
    right: string | undefined,
    scenario?: LoadedScenario,
  ): boolean {
    if (!left || !right) return false;
    if (left === right) return true;
    if (!snapshot) return false;
    const leftAliases = this.#aliasesForId(snapshot, left, scenario);
    const rightAliases = this.#aliasesForId(snapshot, right, scenario);
    for (const alias of leftAliases) {
      if (rightAliases.has(alias)) return true;
    }
    return false;
  }

  #aliasesForId(
    snapshot: RuntimeSnapshot,
    id: string,
    scenario?: LoadedScenario,
  ): Set<string> {
    const aliases = new Set<string>([id]);
    for (const entity of [...snapshot.targets, ...snapshot.tracks, ...snapshot.platforms]) {
      const record = isRecord(entity) ? entity : {};
      const entityIds = this.#entityIds(record, scenario);
      if (!entityIds.includes(id)) continue;
      for (const alias of entityIds) aliases.add(alias);
    }
    return aliases;
  }

  #entityIds(entity: Record<string, unknown>, scenario?: LoadedScenario): string[] {
    const ids = this.#uniqueStrings([
      entity.targetId,
      entity.target_id,
      entity.canonicalTargetId,
      entity.semanticId,
      entity.agentId,
      entity.agent_id,
      entity.id,
      entity.agentInstId,
      entity.runtime_agent_id,
      entity.entityId,
      entity.entity_id,
      entity.entitySignature,
      entity.agentKeyword,
      entity.agentKey,
      entity.targetAliases,
      this.#valuesFromPaths(entity, this.#entityIdFields(scenario)),
    ]);
    for (const value of [
      entity.entitySignature,
      entity.agentKeyword,
      entity.agentKey,
      entity.targetName,
      entity.label,
      entity.displayName,
      entity.agentName,
      entity.instanceName,
    ]) {
      const alias = this.#semanticAliasFromText(value, scenario);
      if (alias && !ids.includes(alias)) ids.push(alias);
    }
    return ids;
  }

  #semanticAliasFromText(value: unknown, scenario?: LoadedScenario): string | undefined {
    const patterns = this.#semanticAliasPatterns(scenario);
    if (patterns.length === 0) return undefined;
    if (typeof value !== "string") return undefined;
    const text = value.trim();
    if (!text) return undefined;
    for (const entry of patterns) {
      const pattern = typeof entry.pattern === "string" ? entry.pattern : "";
      const template = typeof entry.template === "string" ? entry.template : "";
      if (!pattern || !template) continue;
      let regex: RegExp;
      try {
        regex = new RegExp(pattern, typeof entry.flags === "string" ? entry.flags : "i");
      } catch {
        continue;
      }
      const match = regex.exec(text);
      if (!match) continue;
      return this.#renderAliasTemplate(template, match);
    }
    return undefined;
  }

  #executorInput(input: TodoCycleInput, todo: TodoItem): FastExecutorInput {
    return {
      scenario: input.scenario,
      snapshot: input.snapshot ?? emptySnapshot(input.recordSig),
      tickId: input.tickId,
      toolConfig: emptyToolConfig(),
      memoryConfig: emptyMemoryConfig(),
      planGoal: {
        name: todo.goalId,
        sourcePath: "blackboard:todo",
        body: todo.description,
        data: {
          goals: [
            {
              id: todo.goalId,
              type: todo.goalId,
              params: todo.executorParams,
            },
          ],
        },
      },
      executionMemory: input.executionMemory,
      previousTicks: input.previousTicks,
    };
  }

  #writeTodo(blackboard: InMemoryBlackboard, todo: TodoItem): void {
    const factType =
      todo.state === "completed"
        ? "todo.completed"
        : todo.state === "blocked"
          ? "todo.blocked"
          : "todo.entry";
    blackboard.writeFact("todo", todo.todoId, todo, { agentId: "slow-decision" }, {
      factType,
      source: "slow-agent",
    });
  }

  #executorSummaries(registry: FastExecutorRegistry, scenario: LoadedScenario) {
    return registry
      .all()
      .filter((executor) => this.#executorRelevantForLlmPlanning(executor, scenario))
      .map((executor) => ({
        executorId: executor.executorId,
        handlesGoalTypes: executor.handlesGoalTypes,
        handlesTodoTypes: executor.handlesTodoTypes ?? executor.handlesGoalTypes,
        runtimeBinding: this.#compactRuntimeBinding(executor.runtimeBinding),
      }));
  }

  #executorRelevantForLlmPlanning(executor: FastExecutor, scenario: LoadedScenario): boolean {
    if (!executor.runtimeBinding) return true;
    const patterns = executor.handlesTodoTypes ?? executor.handlesGoalTypes;
    const allowedPatterns = new Set([
      "strike-detected-target",
      "strike-runtime-action",
      "flight-profile",
      "maintain-flight-profile",
      ...domainStringArray(scenario, "todo", "executorPromptPatterns"),
    ]);
    return patterns.some((pattern) =>
      allowedPatterns.has(pattern),
    );
  }

  #compactRuntimeBinding(binding: FastExecutor["runtimeBinding"]): Record<string, unknown> | undefined {
    if (!binding) return undefined;
    return {
      instanceId: binding.instanceId,
      instanceLabel: binding.instanceLabel,
      engineAgentId: binding.engineAgentId,
      agentInstanceId: binding.agentInstanceId,
      agentName: binding.agentName,
      agentNameI18n: binding.agentNameI18n,
      actionKey: binding.actionKey,
      actionKeyword: binding.actionKeyword,
      actionName: binding.actionName,
      dynamicKind: binding.dynamicKind,
      source: binding.source,
      poiCmd: binding.poiCmd,
      params: this.#compactParamsSchema(binding.paramsSchema),
    };
  }

  #compactParamsSchema(schema: Record<string, unknown> | undefined): Array<Record<string, unknown>> {
    if (!schema) return [];
    const vardefs = Array.isArray(schema.vardefs) ? schema.vardefs : [];
    if (vardefs.length > 0) {
      return vardefs.filter(isRecord).map((entry) => ({
        keyword: String(entry.varKeyword ?? entry.varSig ?? entry.name ?? ""),
        name: String(entry.varName ?? entry.varNameI18n ?? entry.varKeyword ?? ""),
        type: String(entry.varType ?? entry.type ?? ""),
        access: entry.access,
        default: entry.varDefault,
      }));
    }
    return Object.keys(schema).map((key) => ({ keyword: key }));
  }

  #snapshotSummary(snapshot: RuntimeSnapshot | undefined) {
    if (!snapshot) return null;
    return {
      recordSig: snapshot.recordSig,
      tickTime: snapshot.tickTime,
      simTime: snapshot.simTime,
      counts: {
        platforms: snapshot.platforms.length,
        tracks: snapshot.tracks.length,
        targets: snapshot.targets.length,
        recentEvents: snapshot.recentEvents.length,
        commandAcks: snapshot.commandAcks.length,
      },
      targets: snapshot.targets.slice(0, 10),
      recentEvents: snapshot.recentEvents.slice(0, 10),
    };
  }

  #withState(todo: TodoItem, state: TodoState, tickId: number): TodoItem {
    return {
      ...todo,
      state,
      updatedAtTick: tickId,
      pendingReason: state === "pending" ? todo.pendingReason : undefined,
      waitingDependencyIds: state === "pending" ? todo.waitingDependencyIds : undefined,
    };
  }

  #completed(todo: TodoItem, tickId: number): TodoItem {
    return {
      ...todo,
      state: "completed",
      updatedAtTick: tickId,
      completedAtTick: tickId,
      blockedReason: undefined,
      pendingReason: undefined,
      waitingDependencyIds: undefined,
    };
  }

  #blocked(todo: TodoItem, tickId: number, reason: string): TodoItem {
    return {
      ...todo,
      state: "blocked",
      updatedAtTick: tickId,
      blockedReason: reason,
      pendingReason: undefined,
      waitingDependencyIds: undefined,
    };
  }

  #waiting(todo: TodoItem, tickId: number, reason: string): TodoItem {
    return {
      ...todo,
      state: "pending",
      updatedAtTick: tickId,
      blockedReason: reason,
      pendingReason: reason,
      waitingDependencyIds: undefined,
      lastCommandIds: [],
    };
  }

  #withDispatchDetails(input: {
    todo: TodoItem;
    output: FastExecutorOutput;
    dispatch: TodoDispatchOutcome;
    tickId: number;
  }): TodoItem {
    const currentExecution = isRecord(input.todo.metadata?.execution)
      ? input.todo.metadata.execution
      : {};
    return {
      ...input.todo,
      lastCommandIds: input.dispatch.commandIds,
      metadata: {
        ...(input.todo.metadata ?? {}),
        execution: {
          ...currentExecution,
          lastDispatch: {
            tickId: input.tickId,
            accepted: input.dispatch.accepted,
            commandIds: input.dispatch.commandIds,
            error: input.dispatch.error,
            plannedCommands: input.output.reviewDecision.approvedCommands.map(compactControlCommand),
            executionCommands: input.dispatch.executionCommands ?? [],
          },
        },
      },
    };
  }
}

function compactControlCommand(
  command: FastExecutorOutput["reviewDecision"]["approvedCommands"][number],
): Record<string, unknown> {
  const payload = isRecord(command.payload) ? command.payload : {};
  const params = isRecord(payload.params) ? payload.params : {};
  const actorId = isRecord(command.actor) ? command.actor["actorId"] : undefined;
  return {
    commandId: command.commandId,
    name: command.name,
    action: payload.action ?? command.name,
    agentId: payload.agent_id ?? payload.agentId ?? actorId,
    targetId: params.targetId ?? payload.targetId,
    payload,
    execution: command.execution,
  };
}

function emptyToolConfig(): ToolMdConfig {
  return {
    entities: [],
    findEntityByInstanceId() {
      return undefined;
    },
    findActionsByTrigger() {
      return [];
    },
    isActionAllowed() {
      return true;
    },
  };
}

function emptyMemoryConfig(): MemoryMdConfig {
  return {
    entityRelations: {},
    phaseHistory: { current: "idle", transitions: [] },
    pendingGoals: [],
    getChildrenOfType() {
      return [];
    },
    isGoalPending() {
      return false;
    },
  };
}

function emptySnapshot(recordSig: string): RuntimeSnapshot {
  return {
    recordSig,
    sessionId: "todo-scheduler",
    schemaVersion: "v1",
    snapshotRef: "todo-empty",
    tickTime: Date.now() / 1000,
    simTime: 0,
    stepFreq: 1,
    platforms: [],
    tracks: [],
    targets: [],
    formations: [],
    resourceState: [],
    recentEvents: [],
    commandAcks: [],
    health: {
      gaeactor: "unknown",
      envSocket: false,
      hubHttp: false,
    },
  };
}

function isRecord(value: unknown): value is Record<string, unknown> {
  return Boolean(value) && typeof value === "object" && !Array.isArray(value);
}

function isTodoState(value: unknown): value is TodoState {
  return (
    value === "pending" ||
    value === "assigned" ||
    value === "in_progress" ||
    value === "completed" ||
    value === "blocked" ||
    value === "cancelled"
  );
}

function parseJsonObject(content: string): Record<string, unknown> {
  const trimmed = content.replace(/```(?:json)?/gi, "").replace(/```/g, "").trim();
  const direct = tryParseJsonObject(trimmed);
  if (direct) return direct;
  const first = trimmed.indexOf("{");
  const last = trimmed.lastIndexOf("}");
  if (first >= 0 && last > first) {
    const extracted = tryParseJsonObject(trimmed.slice(first, last + 1));
    if (extracted) return extracted;
  }
  throw new Error("todo LLM response did not contain a JSON object");
}

function tryParseJsonObject(content: string): Record<string, unknown> | null {
  try {
    const parsed = JSON.parse(content) as unknown;
    return isRecord(parsed) ? parsed : null;
  } catch {
    return null;
  }
}
