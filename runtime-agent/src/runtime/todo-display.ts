import type { LoadedScenario, RuntimeSnapshot } from "../schemas/runtime.js";
import type { CommandLedgerEntry } from "./command-ledger.js";
import { domainProfile, domainStringArray } from "./domain-config.js";
import { forestFireActionDisplay } from "./domain-catalogs/forest-fire-executor-display.js";
import type { ExecutorDisplayModel } from "./executor-display.js";
import type { RuntimeActionBinding } from "./fast-executor.js";
import type { TaskGoal, TaskGoalState } from "./task-goal-types.js";
import type { TodoItem, TodoState } from "./todo-types.js";

export type TodoDisplayStatus =
  | "pending"
  | "waiting"
  | "running"
  | "completed"
  | "blocked"
  | "cancelled"
  | "failed";

export type TodoDisplayModel = {
  id: string;
  source: "todo" | "task_goal" | "command";
  title: string;
  status: TodoDisplayStatus;
  statusLabel: string;
  statusReason?: string;
  action: {
    key?: string;
    label: string;
  };
  target: {
    id?: string;
    label: string;
    locationText?: string;
  };
  executor: {
    id?: string;
    label: string;
    entityId?: string;
    capabilityLabel?: string;
  };
  dependencies: {
    total: number;
    completed: number;
    waiting: string[];
  };
  execution: {
    lastCommandIds: string[];
    dispatchStatus?: string;
    finalCommandPreview?: string;
    feedback?: string;
  };
  diagnostics: string[];
  tick: number | string;
  priority: number | string;
  raw: unknown;
};

export type TodoDisplayProjection = {
  items: TodoDisplayModel[];
  counts: Record<TodoDisplayStatus, number>;
};

export type TodoDisplayExecutorMapping = {
  todoId: string;
  title?: string;
  state?: TodoState;
  goalId?: string;
  executorId: string;
  executorAvailable?: boolean;
  supportsExecuteTodo?: boolean;
  handlesTodoTypes?: string[];
  runtimeBinding?: RuntimeActionBinding;
  dependsOn?: string[];
  trigger?: unknown;
  lastCommandIds?: string[];
  blockedReason?: string | null;
  pendingReason?: string | null;
  waitingDependencyIds?: string[];
};

export type TodoDisplayExecutorSummary = {
  executorId: string;
  runtimeBinding?: RuntimeActionBinding;
  display?: ExecutorDisplayModel;
};

export type BuildTodoDisplayProjectionInput = {
  todos: TodoItem[];
  taskGoals?: TaskGoal[];
  commandLedger?: CommandLedgerEntry[];
  executorMappings?: TodoDisplayExecutorMapping[];
  executors?: TodoDisplayExecutorSummary[];
  snapshot?: RuntimeSnapshot;
  scenario?: LoadedScenario;
};

const DISPLAY_STATUSES: TodoDisplayStatus[] = [
  "pending",
  "waiting",
  "running",
  "completed",
  "blocked",
  "cancelled",
  "failed",
];

const GENERIC_TARGET_PARAM_KEYS = [
  "targetId",
  "target_id",
  "target",
  "objectId",
  "object_id",
  "entityId",
  "entity_id",
];

export function buildTodoDisplayProjection(
  input: BuildTodoDisplayProjectionInput,
): TodoDisplayProjection {
  const taskGoalById = new Map((input.taskGoals ?? []).map((goal) => [goal.taskGoalId, goal]));
  const todoById = new Map(input.todos.map((todo) => [todo.todoId, todo]));
  const todoByGoalId = new Map(input.todos.map((todo) => [todo.goalId, todo]));
  const items = input.todos.map((todo) =>
    displayFromTodo(todo, {
      ...input,
      taskGoal: taskGoalById.get(todo.goalId) ??
        taskGoalById.get(stringValue(recordValue(todo.metadata)?.taskGoalId) ?? ""),
      todoById,
      todoByGoalId,
      taskGoalById,
    }),
  );

  for (const taskGoal of input.taskGoals ?? []) {
    if (todoByGoalId.has(taskGoal.taskGoalId)) continue;
    items.push(displayFromTaskGoal(taskGoal, {
      ...input,
      todoById,
      todoByGoalId,
      taskGoalById,
    }));
  }

  return {
    items,
    counts: countTodoDisplayItems(items),
  };
}

export function countTodoDisplayItems(
  items: TodoDisplayModel[],
): Record<TodoDisplayStatus, number> {
  const counts = Object.fromEntries(DISPLAY_STATUSES.map((status) => [status, 0])) as Record<TodoDisplayStatus, number>;
  for (const item of items) {
    counts[item.status] += 1;
  }
  return counts;
}

function displayFromTodo(
  todo: TodoItem,
  input: BuildTodoDisplayProjectionInput & {
    taskGoal?: TaskGoal;
    todoById: Map<string, TodoItem>;
    todoByGoalId: Map<string, TodoItem>;
    taskGoalById: Map<string, TaskGoal>;
  },
): TodoDisplayModel {
  const mapping = mappingForTodo(todo, input.executorMappings);
  const executor = executorForId(todo.executorId || mapping?.executorId, input.executors);
  const binding = mapping?.runtimeBinding ?? executor?.runtimeBinding;
  const taskGoal = input.taskGoal;
  const command = latestCommandForTaskGoal(taskGoal?.taskGoalId ?? todo.goalId, input.commandLedger, todo.lastCommandIds);
  const params = todo.executorParams ?? {};
  const target = targetDisplay({
    params,
    targetRefs: command?.targetRefs,
    snapshot: input.snapshot,
    scenario: input.scenario,
  });
  const action = actionDisplay({
    params,
    goalId: todo.goalId,
    taskGoalId: taskGoal?.taskGoalId,
    binding,
    executor,
    scenario: input.scenario,
  });
  const dependencies = dependencyDisplay({
    dependencyIds: todo.dependsOn,
    todoById: input.todoById,
    todoByGoalId: input.todoByGoalId,
    taskGoalById: input.taskGoalById,
  });
  const status = todo.state === "blocked"
    ? "blocked"
    : taskGoal
      ? displayStatusFromTaskGoalState(taskGoal.state)
      : displayStatusFromTodoState(todo.state);
  const execution = executionDisplay(todo, command);
  const diagnostics = diagnosticsFor({
    todo,
    taskGoal,
    mapping,
    executor,
    targetId: target.id,
    dependencies,
    command,
  });
  const statusReason = statusReasonFor({
    status,
    todo,
    taskGoal,
    dependencies,
    command,
    execution,
  });

  return {
    id: todo.todoId,
    source: "todo",
    title: readableTitle({
      rawTitle: todo.title || taskGoal?.objective || todo.goalId,
      actionLabel: action.label,
      targetLabel: target.label,
    }),
    status,
    statusLabel: statusLabel(status),
    statusReason,
    action,
    target,
    executor: executorDisplay(todo.executorId, executor, binding),
    dependencies,
    execution,
    diagnostics,
    tick: todo.updatedAtTick ?? todo.completedAtTick ?? taskGoal?.updatedAtTick ?? "—",
    priority: todo.priority ?? taskGoal?.priority ?? "normal",
    raw: {
      todo,
      taskGoal: taskGoal ?? null,
      mapping: mapping ?? null,
      executor: executor ?? null,
      command: command ?? null,
    },
  };
}

function displayFromTaskGoal(
  taskGoal: TaskGoal,
  input: BuildTodoDisplayProjectionInput & {
    todoById: Map<string, TodoItem>;
    todoByGoalId: Map<string, TodoItem>;
    taskGoalById: Map<string, TaskGoal>;
  },
): TodoDisplayModel {
  const executor = executorForId(taskGoal.executorId, input.executors);
  const binding = executor?.runtimeBinding;
  const command = latestCommandForTaskGoal(taskGoal.taskGoalId, input.commandLedger);
  const target = targetDisplay({
    params: taskGoal.executorParams ?? {},
    targetRefs: command?.targetRefs,
    snapshot: input.snapshot,
    scenario: input.scenario,
  });
  const action = actionDisplay({
    params: taskGoal.executorParams ?? {},
    goalId: taskGoal.taskGoalId,
    taskGoalId: taskGoal.taskGoalId,
    binding,
    executor,
    scenario: input.scenario,
  });
  const dependencies = dependencyDisplay({
    dependencyIds: taskGoal.dependsOn,
    todoById: input.todoById,
    todoByGoalId: input.todoByGoalId,
    taskGoalById: input.taskGoalById,
  });
  const status = displayStatusFromTaskGoalState(taskGoal.state);
  const execution = executionDisplay(undefined, command);
  const diagnostics = diagnosticsFor({
    taskGoal,
    executor,
    targetId: target.id,
    dependencies,
    command,
  });
  const statusReason = statusReasonFor({
    status,
    taskGoal,
    dependencies,
    command,
    execution,
  });

  return {
    id: taskGoal.taskGoalId,
    source: "task_goal",
    title: readableTitle({
      rawTitle: taskGoal.objective || taskGoal.taskGoalId,
      actionLabel: action.label,
      targetLabel: target.label,
    }),
    status,
    statusLabel: statusLabel(status),
    statusReason,
    action,
    target,
    executor: executorDisplay(taskGoal.executorId, executor, binding),
    dependencies,
    execution,
    diagnostics,
    tick: taskGoal.updatedAtTick ?? "—",
    priority: taskGoal.priority ?? "normal",
    raw: {
      taskGoal,
      executor: executor ?? null,
      command: command ?? null,
    },
  };
}

function displayStatusFromTodoState(state: TodoState): TodoDisplayStatus {
  switch (state) {
    case "assigned":
    case "in_progress":
      return "running";
    case "completed":
      return "completed";
    case "blocked":
      return "blocked";
    case "cancelled":
      return "cancelled";
    case "pending":
    default:
      return "pending";
  }
}

function displayStatusFromTaskGoalState(state: TaskGoalState): TodoDisplayStatus {
  switch (state) {
    case "succeeded":
      return "completed";
    case "failed":
      return "failed";
    case "cancelled":
      return "cancelled";
    case "blocked":
    case "replan_required":
    case "manual_required":
    case "escalated":
      return "blocked";
    case "waiting_engine_ack":
    case "waiting_launch_confirmation":
    case "waiting_projectile_outcome":
    case "waiting_engine_feedback":
    case "feedback_received":
    case "outcome_evaluated":
      return "waiting";
    case "queued":
    case "assigned":
    case "executing":
    case "dispatch_planned":
    case "ready_to_dispatch":
      return "running";
    case "proposed":
    case "validating":
    case "validated":
    case "waiting_approval":
    case "replanning":
    default:
      return "pending";
  }
}

function statusLabel(status: TodoDisplayStatus): string {
  switch (status) {
    case "waiting":
      return "等待反馈";
    case "running":
      return "执行中";
    case "completed":
      return "执行完成";
    case "blocked":
      return "阻塞/等待处理";
    case "cancelled":
      return "已取消";
    case "failed":
      return "执行失败";
    case "pending":
    default:
      return "待执行";
  }
}

function targetDisplay(input: {
  params: Record<string, unknown>;
  targetRefs?: string[];
  snapshot?: RuntimeSnapshot;
  scenario?: LoadedScenario;
}): TodoDisplayModel["target"] {
  const configuredKeys = input.scenario
    ? domainStringArray(input.scenario, "todo", "targetIdParamKeys")
    : [];
  const targetId = firstIdFromRecord(input.params, [
    ...configuredKeys,
    ...GENERIC_TARGET_PARAM_KEYS,
  ]) ?? input.targetRefs?.find((entry) => entry.length > 0);
  const entity = targetId ? snapshotEntityById(targetId, input.snapshot) : undefined;
  const label = entity && targetId
    ? entityLabel(entity, targetId)
    : targetId
      ? shortOrFullId(targetId)
      : "目标待定";
  return {
    id: targetId,
    label,
    locationText: locationText(entity ?? input.params),
  };
}

function executorDisplay(
  executorId: string | undefined,
  executor: TodoDisplayExecutorSummary | undefined,
  binding: RuntimeActionBinding | undefined,
): TodoDisplayModel["executor"] {
  const display = executor?.display;
  const bindingLabel = [binding?.instanceLabel, binding?.actionName ?? binding?.actionKeyword]
    .filter(Boolean)
    .join(" / ");
  const label = firstNonEmpty([display?.title, bindingLabel, executorId]);
  return {
    id: executorId,
    label: label && label.length > 0 ? label : "未绑定执行器",
    entityId: display?.entityId ?? binding?.instanceId,
    capabilityLabel: display?.capabilityCategory,
  };
}

function actionDisplay(input: {
  params: Record<string, unknown>;
  goalId?: string;
  taskGoalId?: string;
  binding?: RuntimeActionBinding;
  executor?: TodoDisplayExecutorSummary;
  scenario?: LoadedScenario;
}): TodoDisplayModel["action"] {
  const key = firstNonEmpty([
    stringValue(input.params.actionKeyword),
    stringValue(input.params.action),
    input.binding?.actionKeyword,
    input.binding?.actionName,
    input.goalId,
    input.taskGoalId,
  ]);
  const explicitParamAction = firstNonEmpty([
    stringValue(input.params.actionKeyword),
    stringValue(input.params.action),
  ]);
  const displayLabel = input.executor?.display?.actionLabel;
  const bindingLabel = input.binding?.actionName ?? input.binding?.actionKeyword;
  const domainLabel = domainActionLabel({
    actionKey: explicitParamAction ?? input.binding?.actionKeyword ?? input.executor?.display?.actionKey,
    scenario: input.scenario,
  });
  const label = explicitParamAction && isSystemExecutorId(input.executor?.executorId)
    ? domainLabel ?? prettifyKey(explicitParamAction)
    : displayLabel ?? domainLabel ?? bindingLabel ?? (key ? prettifyKey(key) : "任务动作");
  return {
    key,
    label,
  };
}

function domainActionLabel(input: {
  actionKey?: string;
  scenario?: LoadedScenario;
}): string | undefined {
  if (domainProfile(input.scenario) !== "forest-fire") return undefined;
  return forestFireActionDisplay(input.actionKey)?.actionLabel;
}

function isSystemExecutorId(executorId: string | undefined): boolean {
  return Boolean(
    executorId &&
      [
        "action-dispatcher",
        "target-binding-executor",
        "todo-executor",
        "safety-guard",
        "flight-profile-executor",
      ].includes(executorId),
  );
}

function dependencyDisplay(input: {
  dependencyIds: string[];
  todoById: Map<string, TodoItem>;
  todoByGoalId: Map<string, TodoItem>;
  taskGoalById: Map<string, TaskGoal>;
}): TodoDisplayModel["dependencies"] {
  const waiting: string[] = [];
  let completed = 0;
  for (const depId of input.dependencyIds) {
    const todo = input.todoById.get(depId) ?? input.todoByGoalId.get(depId);
    const taskGoal = input.taskGoalById.get(depId);
    const done = todo?.state === "completed" || taskGoal?.state === "succeeded";
    if (done) {
      completed += 1;
    } else {
      waiting.push(depId);
    }
  }
  return {
    total: input.dependencyIds.length,
    completed,
    waiting,
  };
}

function executionDisplay(
  todo: TodoItem | undefined,
  command: CommandLedgerEntry | undefined,
): TodoDisplayModel["execution"] {
  const lastCommandIds = [
    ...(todo?.lastCommandIds ?? []),
    command?.commandId,
  ].filter((entry): entry is string => Boolean(entry));
  const finalCommandPreview = todo ? finalCommandPreviewFromTodo(todo) : undefined;
  const feedback = command?.outcome?.reason ??
    command?.ack?.errors?.map((error) => stringifyCompact(error)).join("; ") ??
    (lastCommandIds.length > 0 ? `已下发命令 ${lastCommandIds.join(",")}` : undefined);
  return {
    lastCommandIds: Array.from(new Set(lastCommandIds)),
    dispatchStatus: command?.status ?? command?.ack?.rawStatus,
    finalCommandPreview,
    feedback,
  };
}

function diagnosticsFor(input: {
  todo?: TodoItem;
  taskGoal?: TaskGoal;
  mapping?: TodoDisplayExecutorMapping;
  executor?: TodoDisplayExecutorSummary;
  targetId?: string;
  dependencies: TodoDisplayModel["dependencies"];
  command?: CommandLedgerEntry;
}): string[] {
  const diagnostics: string[] = [];
  if (!input.executor && (input.todo?.executorId || input.taskGoal?.executorId)) {
    diagnostics.push("未找到绑定执行器的当前注册信息");
  }
  if (!input.targetId) {
    diagnostics.push("未解析到目标对象");
  }
  if (input.dependencies.waiting.length > 0) {
    diagnostics.push(`等待依赖 ${input.dependencies.waiting.join(",")}`);
  }
  if (input.todo?.blockedReason) {
    diagnostics.push(input.todo.blockedReason);
  }
  if (input.todo?.pendingReason) {
    diagnostics.push(input.todo.pendingReason);
  }
  if (input.todo?.waitingDependencyIds?.length) {
    diagnostics.push(`等待依赖 ${input.todo.waitingDependencyIds.join(",")}`);
  }
  if (input.taskGoal?.failureReason) {
    diagnostics.push(input.taskGoal.failureReason);
  }
  if (input.command?.ack?.status === "rejected") {
    diagnostics.push("控制面拒绝命令");
  }
  if (input.mapping && input.mapping.executorAvailable === false) {
    diagnostics.push("映射执行器当前不可用");
  }
  return Array.from(new Set(diagnostics.filter((entry) => entry.length > 0)));
}

function statusReasonFor(input: {
  status: TodoDisplayStatus;
  todo?: TodoItem;
  taskGoal?: TaskGoal;
  dependencies: TodoDisplayModel["dependencies"];
  command?: CommandLedgerEntry;
  execution: TodoDisplayModel["execution"];
}): string {
  if (input.todo?.blockedReason) return input.todo.blockedReason;
  if (input.todo?.pendingReason) return input.todo.pendingReason;
  if (input.taskGoal?.failureReason) return input.taskGoal.failureReason;
  if (input.command?.outcome?.reason) return input.command.outcome.reason;
  if (input.command?.ack?.errors?.length) {
    return input.command.ack.errors.map((error) => stringifyCompact(error)).join("; ");
  }
  if (input.dependencies.waiting.length > 0) {
    return `等待依赖完成: ${input.dependencies.waiting.join(",")}`;
  }
  if (input.execution.feedback) return input.execution.feedback;
  switch (input.status) {
    case "waiting":
      return "等待平台执行反馈";
    case "running":
      return "执行器正在处理任务";
    case "completed":
      return "任务目标已完成";
    case "blocked":
      return "任务目标被阻塞，需要检查调度或执行条件";
    case "cancelled":
      return "任务目标已取消";
    case "failed":
      return "任务目标执行失败";
    case "pending":
    default:
      return "等待触发或调度";
  }
}

function mappingForTodo(
  todo: TodoItem,
  mappings: TodoDisplayExecutorMapping[] | undefined,
): TodoDisplayExecutorMapping | undefined {
  return mappings?.find((mapping) => mapping.todoId === todo.todoId) ??
    mappings?.find((mapping) => mapping.executorId === todo.executorId);
}

function executorForId(
  executorId: string | undefined,
  executors: TodoDisplayExecutorSummary[] | undefined,
): TodoDisplayExecutorSummary | undefined {
  if (!executorId) return undefined;
  return executors?.find((executor) => executor.executorId === executorId);
}

function latestCommandForTaskGoal(
  taskGoalId: string | undefined,
  commands: CommandLedgerEntry[] | undefined,
  lastCommandIds: string[] = [],
): CommandLedgerEntry | undefined {
  if (!commands?.length) return undefined;
  const candidates = commands.filter((command) =>
    (taskGoalId && command.taskGoalId === taskGoalId) ||
    lastCommandIds.includes(command.commandId),
  );
  return candidates.sort((left, right) =>
    Number(right.updatedAtTick ?? 0) - Number(left.updatedAtTick ?? 0),
  )[0];
}

function firstIdFromRecord(
  record: Record<string, unknown>,
  keys: string[],
): string | undefined {
  for (const key of keys) {
    const value = valueAtPath(record, key);
    const id = idFromUnknown(value);
    if (id) return id;
  }
  return undefined;
}

function valueAtPath(record: Record<string, unknown>, key: string): unknown {
  if (!key.includes(".")) return record[key];
  return key.split(".").reduce<unknown>((current, part) => {
    const object = recordValue(current);
    return object ? object[part] : undefined;
  }, record);
}

function idFromUnknown(value: unknown): string | undefined {
  if (typeof value === "string" && value.length > 0) return value;
  if (typeof value === "number" && Number.isFinite(value)) return String(value);
  const record = recordValue(value);
  if (!record) return undefined;
  return firstIdFromRecord(record, GENERIC_TARGET_PARAM_KEYS);
}

function snapshotEntityById(
  id: string,
  snapshot: RuntimeSnapshot | undefined,
): Record<string, unknown> | undefined {
  if (!snapshot) return undefined;
  const records = [
    ...snapshot.targets,
    ...snapshot.tracks,
    ...snapshot.platforms,
    ...snapshot.resourceState,
  ];
  return records.find((record) =>
    [
      record.targetId,
      record.id,
      record.agentId,
      record.trackId,
      record.entityId,
      record.resourceId,
      record.canonicalTargetId,
      record.semanticId,
      record.agentKey,
      record.agentKeyword,
      ...(Array.isArray(record.targetAliases) ? record.targetAliases : []),
    ].some((candidate) => String(candidate ?? "") === id),
  );
}

function entityLabel(entity: Record<string, unknown>, fallbackId: string): string {
  return firstNonEmpty([
    stringValue(entity.targetName),
    stringValue(entity.label),
    stringValue(entity.agentName),
    stringValue(entity.displayName),
    stringValue(entity.name),
    fallbackId,
  ]) ?? fallbackId;
}

function locationText(raw: Record<string, unknown> | undefined): string | undefined {
  if (!raw) return undefined;
  const location = recordValue(raw.position) ??
    recordValue(raw.location) ??
    recordValue(raw.detectionLocation) ??
    recordValue(raw.entityLocation) ??
    recordValue(raw.dropLocation) ??
    raw;
  const lon = numberValue(location.lon) ??
    numberValue(location.lng) ??
    numberValue(location.longitude) ??
    numberValue(location.x);
  const lat = numberValue(location.lat) ??
    numberValue(location.latitude) ??
    numberValue(location.y);
  const alt = numberValue(location.hgt) ??
    numberValue(location.height) ??
    numberValue(location.alt) ??
    numberValue(location.altitude) ??
    numberValue(location.z);
  if (lon == null || lat == null) return undefined;
  const base = `${lon.toFixed(6)}, ${lat.toFixed(6)}`;
  return alt == null ? base : `${base}, ${alt.toFixed(1)}m`;
}

function finalCommandPreviewFromTodo(todo: TodoItem): string | undefined {
  const metadata = recordValue(todo.metadata);
  const execution = recordValue(metadata?.execution);
  const dispatch = recordValue(execution?.lastDispatch);
  const commands = Array.isArray(dispatch?.executionCommands)
    ? dispatch.executionCommands
    : [];
  if (commands.length === 0) return undefined;
  return commands.map((rawCommand, index) => {
    const command = recordValue(rawCommand) ?? {};
    const head = [
      `#${index + 1}`,
      stringValue(command.commandId) ? `commandId=${String(command.commandId)}` : "",
      `${stringValue(command.method) ?? "POST"} ${stringValue(command.endpoint) ?? "unknown-endpoint"}`,
      stringValue(command.action) ? `action=${String(command.action)}` : "",
      stringValue(command.agentId) ? `agentId=${String(command.agentId)}` : "",
      stringValue(command.targetId) ? `targetId=${String(command.targetId)}` : "",
      stringValue(command.status) ? `status=${String(command.status)}` : "",
    ].filter(Boolean).join(" · ");
    return command.requestBody ? `${head}\n${stringifyCompact(command.requestBody)}` : head;
  }).join("\n\n");
}

function readableTitle(input: {
  rawTitle: string;
  actionLabel: string;
  targetLabel: string;
}): string {
  const { rawTitle, actionLabel, targetLabel } = input;
  const title = rawTitle.trim();
  if (actionLabel && actionLabel !== "任务动作") {
    if (targetLabel && targetLabel !== "目标待定") {
      return `${actionLabel} -> ${targetLabel}`;
    }
    return actionLabel;
  }
  return title && !looksLikeTechnicalId(title) ? title : "任务目标";
}

function looksLikeTechnicalId(value: string): boolean {
  return /^[a-z0-9_-]{18,}$/i.test(value) ||
    value.startsWith("taskgoal_") ||
    value.startsWith("todo_");
}

function prettifyKey(value: string): string {
  return value
    .replace(/[_:-]+/g, " ")
    .replace(/([a-z])([A-Z])/g, "$1 $2")
    .trim() ||
    value;
}

function shortOrFullId(value: string): string {
  return value.length > 18 ? value.slice(-8) : value;
}

function firstNonEmpty(values: Array<string | undefined>): string | undefined {
  return values.find((value) => Boolean(value && value.trim().length > 0));
}

function recordValue(value: unknown): Record<string, unknown> | undefined {
  return value && typeof value === "object" && !Array.isArray(value)
    ? value as Record<string, unknown>
    : undefined;
}

function stringValue(value: unknown): string | undefined {
  return typeof value === "string" && value.trim().length > 0 ? value.trim() : undefined;
}

function numberValue(value: unknown): number | undefined {
  return typeof value === "number" && Number.isFinite(value) ? value : undefined;
}

function stringifyCompact(value: unknown): string {
  try {
    return JSON.stringify(value);
  } catch {
    return String(value);
  }
}
