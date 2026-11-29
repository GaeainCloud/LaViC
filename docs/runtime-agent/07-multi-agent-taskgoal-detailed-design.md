# Runtime-Agent Multi-Agent TaskGoal 详细设计

更新时间：2026-06-16

## 1. 设计目标

本设计把当前 `runtime-agent` 从“固定 Agent 流水线产生命令”演进为“动态 Agent 根据世界状态、执行器目录和全局目标持续生成 TaskGoal”。后续 Codex 开发必须以本文作为实现边界。

核心目标：

- Agent 数量和类型由任务动态决定，不写死在 `RuntimeManager` 中。
- `Agent.md` 同时是 LLM prompt 和机器可读契约，YAML frontmatter 编译为 `AgentContract`。
- Agent 输出只能是 `TaskGoalPatch`，不能直接 dispatch control-plane command。
- CLI/control-plane 提供 executor catalog 和参数 JSON Schema，runtime-agent 只做消费、缓存、校验和审计。
- tick 只同步世界状态、事件、执行器可用性和状态推进，不等待 LLM 决策。
- 权限不足、高风险、越界、冲突无法自动裁决时创建任务系统审批项。
- session journal 支持确定性 replay，能解释 TaskGoal、审批和 command 的因果链。

## 2. 当前代码接入点

现有实现中可以复用的部分：

| 现有文件 | 当前职责 | 本设计中的处理 |
| --- | --- | --- |
| `src/workspace/loader.ts` | 使用 `gray-matter` 解析 `.agents/*/agent.md`，组装 shared prompt | 扩展或旁路新增 `agent-md-loader.ts`，保留旧 `AgentSpec` 兼容 |
| `src/schemas/agent-spec.ts` | 旧 Agent 配置 schema | 新增 `AgentContract` schema，不直接破坏旧 schema |
| `src/runtime/todo-types.ts` | 已有 `TodoItem`、`TodoTrigger` | 作为迁移参考，新增 `task-goal-types.ts`，第一阶段可提供 Todo 兼容转换 |
| `src/runtime/fast-executor.ts` | `FastExecutorRegistry`、runtime action binding | `ExecutorCatalog` 可从 registry + CLI runtime actions 生成 |
| `src/runtime/runtime-manager.ts` | session、tick、slow decision、todo scheduler 汇总入口 | 分阶段接入 orchestrator、catalog refresh、TaskGoalGraph，避免一次性重写 |
| `src/blackboard/journal.ts` | NDJSON append/replay | 复用 append-only 思路，扩展为 session journal event |
| `tests/runtime/workspace-loader.test.ts` | workspace loader 基线测试 | 增加 AgentContract frontmatter 测试 |
| `tests/runtime/todo-scheduler.test.ts` | TODO 生成与执行测试 | 增加 TaskGoalGraph/TaskGoalPatch 迁移测试 |

## 3. 目标运行流程

```mermaid
flowchart TD
  S[session.start] --> L[load Agent.md contracts]
  L --> C[refresh executor catalog from CLI]
  C --> W[observe world snapshot and events]
  W --> J[append session journal events]
  J --> O[AgentOrchestrator selects AgentRuns]
  O --> R[AgentLoopRunner creates TaskGoalPatch]
  R --> P[PermissionArbiter]
  P -->|allowed| V[TaskGoalValidator]
  P -->|redirect| O
  P -->|human_required| A[ApprovalTaskClient]
  V --> G[TaskGoalGraph apply]
  G --> D[ExecutorDispatchPlanner]
  D --> CLI[control-plane / CLI dispatch]
  CLI --> W
```

硬约束：

- `runWorldTick()` 不得等待 `AgentLoopRunner` 完成。
- `AgentLoopRunner` 输出 apply 前必须检查 `worldSnapshotHash`、`taskGoalGraphRevision`、`executorCatalogVersion`。
- `TaskGoalGraph` 是 TaskGoal 状态唯一写入口。
- command 下发只能来自已验证、依赖满足、状态为 `queued` 的 TaskGoal。

## 4. 数据契约

### 4.1 AgentContract

新增文件：`src/agents/agent-contract.ts`

```ts
import { z } from "zod";

export const authorityLevelSchema = z.enum([
  "frontline",
  "coordinator",
  "supervisor",
  "human_required",
]);

export const taskGoalOperationSchema = z.enum([
  "task_goal.create",
  "task_goal.update",
  "task_goal.cancel",
]);

export const agentContractSchema = z.object({
  agentId: z.string().min(1),
  displayName: z.string().min(1).optional(),
  authorityLevel: authorityLevelSchema,
  group: z.string().min(1).optional(),
  missionScope: z.array(z.string().min(1)).min(1),
  inputPolicy: z.object({
    worldState: z.array(z.string().min(1)).default([]),
    events: z.array(z.string().min(1)).default([]),
    taskGoals: z.enum(["own", "assigned", "group", "all"]).default("own"),
    executorCatalog: z.array(z.string().min(1)).default([]),
    memory: z.enum(["none", "session"]).default("session"),
  }),
  outputPolicy: z.array(taskGoalOperationSchema).min(1),
  canUpdate: z.object({
    ownTaskGoals: z.boolean().default(true),
    groupTaskGoals: z.boolean().default(false),
    allTaskGoals: z.boolean().default(false),
  }),
  requiresReviewFor: z.array(z.string().min(1)).default([]),
  failureStrategy: z.array(z.enum([
    "replan",
    "switch_executor",
    "split_goal",
    "escalate",
  ])).default(["replan", "escalate"]),
  memoryScope: z.enum(["none", "session"]).default("session"),
  sourceFile: z.string().min(1),
  sourceHash: z.string().min(1),
  promptBody: z.string().min(1),
});

export type AgentContract = z.infer<typeof agentContractSchema>;
export type AuthorityLevel = z.infer<typeof authorityLevelSchema>;
export type TaskGoalOperation = z.infer<typeof taskGoalOperationSchema>;
```

Frontmatter 字段使用 snake_case，loader 负责映射到 camelCase：

| Frontmatter | Contract 字段 |
| --- | --- |
| `agent_id` | `agentId` |
| `display_name` | `displayName` |
| `authority_level` | `authorityLevel` |
| `mission_scope` | `missionScope` |
| `inputs.world_state.include` | `inputPolicy.worldState` |
| `inputs.events.include` | `inputPolicy.events` |
| `inputs.task_goals.include` | `inputPolicy.taskGoals` |
| `inputs.executor_catalog.include` | `inputPolicy.executorCatalog` |
| `outputs` | `outputPolicy` |
| `can_update.own_task_goals` | `canUpdate.ownTaskGoals` |
| `can_update.group_task_goals` | `canUpdate.groupTaskGoals` |
| `can_update.all_task_goals` | `canUpdate.allTaskGoals` |
| `requires_review_for` | `requiresReviewFor` |
| `failure_strategy` | `failureStrategy` |
| `memory.scope` | `memoryScope` |

失败策略：

- frontmatter 缺必填字段：session load fail，错误信息必须包含 agent 文件路径和缺失字段。
- frontmatter schema 不合法：session load fail，不进入 `AgentRegistry`。
- prompt 正文为空：session load fail，因为 LLM 无行为说明。

### 4.2 ExecutorCatalog

新增文件：`src/runtime/executor-catalog.ts`

```ts
import { z } from "zod";

export const executorCatalogEntrySchema = z.object({
  executorId: z.string().min(1),
  engineAction: z.string().min(1),
  description: z.string().optional(),
  instanceSelector: z.record(z.string(), z.unknown()).default({}),
  paramSchema: z.record(z.string(), z.unknown()),
  availability: z.enum(["available", "temporarily_unavailable", "disabled"]),
  riskLevel: z.enum(["low", "medium", "high"]),
  cliSchemaVersion: z.string().min(1),
  catalogVersion: z.string().min(1),
  updatedAtTick: z.number().int().nonnegative(),
});

export const executorCatalogResponseSchema = z.object({
  catalogVersion: z.string().min(1),
  generatedAt: z.string().min(1),
  recordSig: z.string().min(1),
  executors: z.array(executorCatalogEntrySchema),
});

export type ExecutorCatalogEntry = z.infer<typeof executorCatalogEntrySchema>;
export type ExecutorCatalogResponse = z.infer<typeof executorCatalogResponseSchema>;
```

第一版实现要求：

- 支持从 CLI/control-plane response 解析 catalog。
- 支持从现有 `FastExecutorRegistry.all()` 生成兼容 catalog，用于本地测试和未接入 CLI 的阶段。
- `catalogVersion` 应稳定：同一 executor 列表、schema 和可用性输入生成同一版本 hash。
- refresh 后必须写入 journal：`executor.catalog.refreshed`。

### 4.3 TaskGoal

新增文件：`src/runtime/task-goal-types.ts`

```ts
import { z } from "zod";
import { authorityLevelSchema } from "../agents/agent-contract.js";

export const taskGoalStateSchema = z.enum([
  "proposed",
  "validating",
  "queued",
  "assigned",
  "executing",
  "succeeded",
  "blocked",
  "failed",
  "replanning",
  "cancelled",
  "escalated",
]);

export const taskGoalTriggerSchema = z.discriminatedUnion("type", [
  z.object({ type: z.literal("immediate") }),
  z.object({
    type: z.literal("on_event"),
    eventTypes: z.array(z.string().min(1)).min(1),
  }),
  z.object({
    type: z.literal("on_tick"),
    everyTicks: z.number().int().positive(),
  }),
  z.object({
    type: z.literal("on_blackboard_change"),
    blackboardRegion: z.string().min(1),
    blackboardKey: z.string().min(1).optional(),
    minRevision: z.number().int().nonnegative().optional(),
  }),
]);

export const taskGoalSchema = z.object({
  taskGoalId: z.string().min(1),
  parentGlobalGoalId: z.string().min(1),
  ownerAgentId: z.string().min(1),
  group: z.string().min(1).optional(),
  authorityLevel: authorityLevelSchema,
  state: taskGoalStateSchema,
  objective: z.string().min(1),
  executorId: z.string().min(1),
  executorParams: z.record(z.string(), z.unknown()).default({}),
  preconditions: z.record(z.string(), z.unknown()).default({}),
  successCriteria: z.record(z.string(), z.unknown()).default({}),
  dependsOn: z.array(z.string().min(1)).default([]),
  priority: z.number().int().default(50),
  trigger: taskGoalTriggerSchema,
  createdAtTick: z.number().int().nonnegative(),
  updatedAtTick: z.number().int().nonnegative(),
  lastAttemptTick: z.number().int().nonnegative().optional(),
  failureReason: z.string().optional(),
  escalationTaskId: z.string().optional(),
  sourceAgentRunId: z.string().min(1),
  revision: z.number().int().nonnegative(),
});

export type TaskGoal = z.infer<typeof taskGoalSchema>;
export type TaskGoalState = z.infer<typeof taskGoalStateSchema>;
export type TaskGoalTrigger = z.infer<typeof taskGoalTriggerSchema>;
```

状态转移允许表：

| From | To | 触发者 |
| --- | --- | --- |
| `proposed` | `validating` | `TaskGoalGraph.applyPatch(create)` |
| `validating` | `queued` | `TaskGoalValidator` 通过 |
| `validating` | `blocked` | precondition 或 dependency 不满足 |
| `validating` | `escalated` | `PermissionArbiter` 返回 human_required |
| `queued` | `assigned` | dispatch planner 选中 |
| `assigned` | `executing` | command 已下发 |
| `executing` | `succeeded` | engine event 或 snapshot diff 满足 successCriteria |
| `executing` | `failed` | command rejected、timeout、engine failure |
| `blocked` | `replanning` | owner/coordinator 触发 replan |
| `failed` | `replanning` | owner/coordinator 触发 replan |
| `replanning` | `queued` | 更新后重新验证通过 |
| 任意非终态 | `cancelled` | owner/coordinator/supervisor cancel |

终态：`succeeded`、`cancelled`。`failed` 不是终态，必须可触发 replan 或 cancel。

### 4.4 TaskGoalPatch

```ts
export const taskGoalPatchSchema = z.discriminatedUnion("op", [
  z.object({
    op: z.literal("create"),
    taskGoal: taskGoalSchema.omit({
      state: true,
      revision: true,
      createdAtTick: true,
      updatedAtTick: true,
    }),
    reason: z.string().min(1),
  }),
  z.object({
    op: z.literal("update"),
    taskGoalId: z.string().min(1),
    expectedRevision: z.number().int().nonnegative(),
    changes: taskGoalSchema.pick({
      objective: true,
      executorId: true,
      executorParams: true,
      preconditions: true,
      successCriteria: true,
      dependsOn: true,
      priority: true,
      trigger: true,
    }).partial().refine((value) => Object.keys(value).length > 0),
    reason: z.string().min(1),
  }),
  z.object({
    op: z.literal("cancel"),
    taskGoalId: z.string().min(1),
    expectedRevision: z.number().int().nonnegative(),
    reason: z.string().min(1),
  }),
]);
```

Patch 规则：

- `create` 不能指定 `state/revision/createdAtTick/updatedAtTick`，由 graph 填充。
- `update/cancel` 必须带 `expectedRevision`，不匹配时拒绝。
- `update` 不允许直接修改 `ownerAgentId`、`sourceAgentRunId`、`authorityLevel`。
- 同一个 `AgentRunRecord` 中不能对同一 `taskGoalId` 同时 update 和 cancel。

### 4.5 AgentRunRecord

新增文件：`src/agents/agent-run-record.ts`

```ts
export interface AgentRunRecord {
  agentRunId: string;
  parentRunId?: string;
  agentId: string;
  authorityLevel: AuthorityLevel;
  trigger: {
    type:
      | "global_goal"
      | "event"
      | "task_goal_failed"
      | "task_goal_blocked"
      | "approval_returned"
      | "executor_catalog_changed";
    id: string;
  };
  input: {
    worldSnapshotHash: string;
    eventCursor?: string;
    taskGoalGraphRevision: number;
    executorCatalogVersion: string;
    agentContractHash: string;
  };
  output: {
    patches: TaskGoalPatch[];
    notes: string[];
  };
  status: "running" | "completed" | "failed" | "cancelled";
  startedAt: string;
  completedAt?: string;
  error?: string;
}
```

### 4.6 PermissionDecision 与 ApprovalTaskPayload

新增文件：`src/runtime/permission-arbiter.ts`、`src/runtime/approval-task-client.ts`

```ts
export type PermissionDecision =
  | { status: "allowed" }
  | { status: "redirect"; requiredAuthority: AuthorityLevel; reason: string }
  | { status: "human_required"; reason: string; taskPayload: ApprovalTaskPayload }
  | { status: "rejected"; reason: string };

export interface ApprovalTaskPayload {
  approvalType:
    | "task_goal_out_of_scope"
    | "insufficient_authority"
    | "high_risk_executor"
    | "conflict_unresolved"
    | "stale_context";
  agentRunId: string;
  requestingAgentId: string;
  requiredAuthority: AuthorityLevel;
  taskGoalPatch: TaskGoalPatch;
  worldSnapshotHash: string;
  taskGoalGraphRevision: number;
  executorCatalogVersion: string;
  agentContractHash: string;
  reason: string;
  options: Array<"approve" | "reject" | "redirect_to_supervisor" | "request_replan">;
}
```

## 5. 模块设计

### 5.1 `agent-md-loader.ts`

职责：

- 扫描 workspace 下 `.agents/*/agent.md` 和 `.agents/*.md`。
- 使用 `gray-matter` 解析 frontmatter。
- 映射 snake_case 到 `AgentContract`。
- 计算 `sourceHash`：对原始文件内容做 SHA-256。
- 合成 `promptBody`：正文加 shared context，但 contract 字段只来自 frontmatter。
- 返回 `AgentContract[]` 和结构化错误。

实现注意：

- 不替换现有 `loadScenarioWorkspace()` 的返回类型，第一阶段可新增 `loadAgentContracts(workspacePath, sharedContext)` 并由 RuntimeManager 选择性调用。
- 旧 `.agents` 文件没有新 frontmatter 时，默认不参与 TaskGoal v2；旧流水线仍可运行。
- 错误对象建议包含 `{ filePath, code, message, details }`，方便 API 层返回。

### 5.2 `executor-catalog.ts`

职责：

- 定义 `ExecutorCatalogEntry` 与 response schema。
- 提供 `ExecutorCatalogStore`：
  - `refreshFromControlPlane(recordSig, tickId)`
  - `refreshFromFastExecutorRegistry(registry, recordSig, tickId)`
  - `getAvailable(executorId)`
  - `filterByPolicy(agentContract)`
  - `version()`
- 提供 `validateExecutorParams(entry, params)`。

参数校验：

- 如果 JSON Schema 校验库未引入，第一版只实现最小校验：`required`、`type`、`enum`、`minimum`、`maximum`、`items`。
- 若引入完整 JSON Schema validator，必须先评估依赖体积并补测试。

### 5.3 `task-goal-graph.ts`

职责：

- 维护 `Map<string, TaskGoal>` 和 graph revision。
- 应用 `TaskGoalPatch`。
- 做 revision 检查、依赖存在检查、依赖环检测。
- 做状态转移合法性检查。
- 将每次变更写入 `SessionJournal`。

核心 API：

```ts
export class TaskGoalGraph {
  revision(): number;
  list(filter?: { state?: TaskGoalState[]; ownerAgentId?: string; group?: string }): TaskGoal[];
  get(taskGoalId: string): TaskGoal | undefined;
  applyPatch(input: {
    patch: TaskGoalPatch;
    agentRun: AgentRunRecord;
    tickId: number;
    permission: PermissionDecision;
    validation: TaskGoalValidationResult;
  }): TaskGoalApplyResult;
  markState(input: {
    taskGoalId: string;
    from?: TaskGoalState;
    to: TaskGoalState;
    tickId: number;
    reason: string;
  }): TaskGoalApplyResult;
}
```

返回结果：

```ts
export type TaskGoalApplyResult =
  | { ok: true; taskGoal: TaskGoal; graphRevision: number }
  | { ok: false; code: string; reason: string; graphRevision: number };
```

### 5.4 `task-goal-validator.ts`

职责：

- 校验 patch 中引用的 executor 是否存在且可用。
- 使用 `ExecutorCatalogEntry.paramSchema` 校验 `executorParams`。
- 校验 `dependsOn` 均存在且不形成环。
- 校验 `preconditions/successCriteria` 基础结构。
- 检查 single-use executor 占用冲突。

第一版 single-use 规则：

- `ExecutorCatalogEntry.instanceSelector.instanceId` 相同且 riskLevel 为 `high` 时，同一时刻只能有一个非终态 TaskGoal 使用。
- 冲突返回 `blocked` 或 `human_required` 由 `PermissionArbiter` 决定。

### 5.5 `permission-arbiter.ts`

职责：

- 检查 `AgentContract.outputPolicy` 是否允许 patch 操作。
- 检查 owner/group/all 权限。
- 检查 `requiresReviewFor` 与 executor risk。
- 检查 stale context。
- 决定 allowed、redirect、human_required、rejected。

权限矩阵：

| 场景 | frontline | coordinator | supervisor |
| --- | --- | --- | --- |
| create own TaskGoal | allowed | allowed | allowed |
| update own TaskGoal | allowed | allowed | allowed |
| cancel own TaskGoal | allowed | allowed | allowed |
| update same group TaskGoal | redirect coordinator | allowed | allowed |
| cancel same group TaskGoal | redirect coordinator | allowed | allowed |
| update cross group TaskGoal | redirect supervisor | redirect supervisor | allowed |
| use high risk executor | human_required unless explicitly reviewed | human_required unless explicitly reviewed | allowed or human_required by policy |
| out of mission scope | human_required | human_required | human_required |
| stale context | rejected or human_required | rejected or human_required | rejected or human_required |

### 5.6 `approval-task-client.ts`

职责：

- 抽象任务系统审批创建和结果读取。
- 第一版提供 `InMemoryApprovalTaskClient` 供测试。
- 真实任务系统接入在后续 issue 中实现，但接口必须稳定。

API：

```ts
export interface ApprovalTaskClient {
  createApprovalTask(payload: ApprovalTaskPayload): Promise<{
    taskId: string;
    status: "created";
  }>;
  getApprovalResult(taskId: string): Promise<
    | { status: "pending" }
    | { status: "approved"; decidedBy: string; reason?: string }
    | { status: "rejected"; decidedBy: string; reason?: string }
    | { status: "redirect_to_supervisor"; decidedBy: string; reason?: string }
    | { status: "request_replan"; decidedBy: string; reason?: string }
  >;
}
```

### 5.7 `agent-orchestrator.ts`

职责：

- 监听 runtime events、TaskGoalGraph 变化、approval result。
- 选择应启动的 AgentRun。
- 支持并行 frontline，串行 coordinator/supervisor merge。
- 将 AgentRun 输出送入 PermissionArbiter 和 TaskGoalValidator。
- 对 redirect 创建更高权限 AgentRun。

第一版触发策略：

| 事件 | 行为 |
| --- | --- |
| `global_goal.created` | 选择 supervisor 或 coordinator 规划首批 TaskGoal |
| `executor.catalog.changed` | 选择受影响 group coordinator 检查 active TaskGoal |
| `task_goal.failed` | 启动 owner Agent replan |
| `task_goal.blocked` | 启动 owner Agent；多次 blocked 后升级 coordinator |
| `approval.returned.approved` | 重新校验上下文，未过期则 apply |
| `approval.returned.rejected` | journal 记录并 mark rejected/failed |
| `approval.returned.request_replan` | 创建 replan AgentRun |

### 5.8 `agent-loop-runner.ts`

职责：

- 组装 AgentRun 输入视图。
- 调用 LLM provider。
- 解析并校验 LLM 输出为 `TaskGoalPatch[]`。
- 写入 `AgentRunRecord`。

第一版不是通用 ReAct tool loop，只做结构化输出循环：

- `maxTurns = 1`
- 输出 JSON schema 固定为 `{ patches: TaskGoalPatch[], notes: string[] }`
- LLM 输出不合法时记录 failed AgentRun，不 apply patch。

后续可扩展为多轮 observe/retry。

### 5.9 `session-journal.ts`

职责：

- 定义 runtime-agent v2 journal event。
- 按 NDJSON append。
- replay 重建 `TaskGoalGraph`、approval 状态和 dispatch 因果链。

事件类型：

```ts
type SessionJournalEvent =
  | { type: "session.started"; sessionId: string; recordSig: string; at: string }
  | { type: "world.tick.synced"; tickId: number; worldSnapshotHash: string; eventCursor?: string }
  | { type: "executor.catalog.refreshed"; tickId: number; catalogVersion: string }
  | { type: "agent.run.started"; record: AgentRunRecord }
  | { type: "agent.run.completed"; record: AgentRunRecord }
  | { type: "task_goal.patch.proposed"; agentRunId: string; patch: TaskGoalPatch }
  | { type: "task_goal.patch.permission_decided"; agentRunId: string; decision: PermissionDecision }
  | { type: "task_goal.state.changed"; before?: TaskGoal; after: TaskGoal; reason: string }
  | { type: "approval.task.created"; taskId: string; payload: ApprovalTaskPayload }
  | { type: "approval.task.resolved"; taskId: string; result: string }
  | { type: "dispatch.command.created"; taskGoalId: string; commandId: string }
  | { type: "dispatch.command.ack"; taskGoalId: string; commandId: string; status: string };
```

## 6. RuntimeManager 集成计划

### Phase 1：并行落地 schema 与 parser

新增模块和测试，不接入 session 主流程。验收：

- `npm run build` 通过。
- `npx vitest run tests/agents/agent-md-loader.test.ts tests/runtime/task-goal-graph.test.ts` 通过。
- 旧 `workspace-loader.test.ts` 不回归。

### Phase 2：ExecutorCatalog store

新增 catalog store 和参数校验。验收：

- 能从 `FastExecutorRegistry` 生成 catalog。
- 能从 mock CLI response 解析 catalog。
- 参数缺必填字段、类型错误、enum 错误会返回 rejected。

### Phase 3：TaskGoalGraph 与 PermissionArbiter

新增 graph、validator、arbiter。验收：

- create/update/cancel patch 单测覆盖。
- revision mismatch 拒绝。
- dependency cycle 拒绝。
- frontline 不能更新其他 owner 的 TaskGoal。
- high-risk executor 触发 human_required。

### Phase 4：ApprovalTaskClient

新增接口和 in-memory 实现。验收：

- human_required 会创建 approval task。
- approve 后重新走 validator。
- stale approval 不直接 apply。

### Phase 5：Orchestrator 只读接入

RuntimeManager session 启动时加载 AgentContract 和 ExecutorCatalog，但不替代旧 pipeline。验收：

- session state API 能返回 agent contract 数量、catalogVersion、taskGoalGraphRevision。
- 旧 demo/test 不变。

### Phase 6：TaskGoal dispatch shadow mode

TaskGoalGraph 运行在 shadow mode：生成、验证、journal，但不真实 dispatch。验收：

- journal 中有 TaskGoal 因果链。
- 旧 `TodoScheduler` 仍负责真实 dispatch。
- shadow mode diff 可用于比较 TODO 与 TaskGoal。

### Phase 7：TaskGoal dispatch active mode

用 TaskGoalGraph 替代 TODO dispatch。验收：

- 已验证 TaskGoal 可编译为 CLI command。
- command ack 更新 TaskGoal 状态。
- failed/blocked 触发 replan AgentRun。

## 7. Codex 开发任务卡

### DEV-01 AgentContract schema 与 Agent.md loader

目标：新增 `AgentContract` 和 loader，不影响旧 workspace loader。

改动文件：

- `src/agents/agent-contract.ts`
- `src/agents/agent-md-loader.ts`
- `tests/agents/agent-md-loader.test.ts`
- `tests/fixtures/agents/taskgoal/*.md`

验收：

- 缺 `agent_id`、`authority_level`、`outputs` 分别给出明确错误。
- snake_case frontmatter 正确映射到 camelCase contract。
- `sourceHash` 对同一文件稳定，对正文变更改变。
- prompt 正文为空时报错。

### DEV-02 ExecutorCatalog

目标：实现 executor catalog schema、store、参数校验。

改动文件：

- `src/runtime/executor-catalog.ts`
- `tests/runtime/executor-catalog.test.ts`

验收：

- mock CLI response parse 成功。
- registry fallback 生成 catalog。
- `availability !== "available"` 的 executor 不可被 validator 接受。
- param schema 最小校验覆盖 required/type/enum/number bounds。

### DEV-03 TaskGoalGraph

目标：实现 TaskGoal 状态机和 patch apply。

改动文件：

- `src/runtime/task-goal-types.ts`
- `src/runtime/task-goal-graph.ts`
- `tests/runtime/task-goal-graph.test.ts`

验收：

- create patch 生成 `queued` 或 `blocked` TaskGoal。
- update patch revision mismatch 拒绝。
- cancel patch 将非终态 TaskGoal 置为 `cancelled`。
- dependency cycle 拒绝。
- graph revision 每次成功变更递增。

### DEV-04 PermissionArbiter

目标：实现权限裁决。

改动文件：

- `src/runtime/permission-arbiter.ts`
- `tests/runtime/permission-arbiter.test.ts`

验收：

- outputPolicy 不含操作时 rejected。
- frontline 更新其他 owner 时 redirect 或 rejected。
- coordinator 只能更新同 group。
- supervisor 可更新跨 group。
- high-risk executor 返回 human_required 并生成 payload。

### DEV-05 ApprovalTaskClient

目标：实现审批接口和 in-memory 测试实现。

改动文件：

- `src/runtime/approval-task-client.ts`
- `tests/runtime/approval-task-client.test.ts`

验收：

- create 返回稳定 taskId。
- pending/approved/rejected/request_replan 分支可测试。
- payload 包含 snapshot hash、catalog version、agent contract hash。

### DEV-06 AgentLoopRunner

目标：实现第一版结构化 LLM 输出 runner。

改动文件：

- `src/agents/agent-loop-runner.ts`
- `src/agents/agent-run-record.ts`
- `tests/agents/agent-loop-runner.test.ts`

验收：

- Fake LLM 返回合法 JSON 时输出 patches。
- 非 JSON、schema 不合法、patch 为空时 AgentRun failed。
- 输入视图只包含 `AgentContract.inputPolicy` 允许区域。
- AgentRunRecord 写入 started/completed/failed 状态。

### DEV-07 AgentOrchestrator shadow mode

目标：事件触发 AgentRun，patch 只进入 graph/journal，不影响旧 dispatch。

改动文件：

- `src/runtime/agent-orchestrator.ts`
- `src/runtime/session-journal.ts`
- `src/runtime/runtime-manager.ts`
- `tests/runtime/agent-orchestrator.test.ts`
- `tests/runtime/runtime-manager-taskgoal-shadow.test.ts`

验收：

- `global_goal.created` 触发对应 AgentRun。
- `task_goal.failed` 触发 owner replan。
- redirect 会创建高权限 AgentRun。
- human_required 会创建 approval task 并写 journal。
- 旧 runtime-manager 测试不回归。

### DEV-08 Replay

目标：从 journal 重建 TaskGoalGraph。

改动文件：

- `src/runtime/session-journal.ts`
- `tests/runtime/session-journal-replay.test.ts`

验收：

- replay 后 TaskGoalGraph 与原 graph 等价。
- 能查出 TaskGoal 来源 AgentRun。
- 能查出 command ack 来源 TaskGoal。
- corrupted journal line 被跳过但 replay 标记 degraded。

## 8. 兼容性与迁移策略

- 不删除 `TodoScheduler`，直到 TaskGoal active mode 通过集成测试。
- 新模块默认不影响旧 `decisionArchitecture`。
- Runtime config 增加 feature flag 时使用默认关闭：

```json
{
  "taskGoalRuntime": {
    "enabled": false,
    "mode": "shadow"
  }
}
```

- shadow mode 只写 journal 和 state API，不 dispatch。
- active mode 需要明确配置开启。

## 9. 开发完成定义

一个阶段完成必须满足：

- 新增或修改模块有定向 Vitest。
- `npm run build` 通过。
- 受影响旧测试不回归。
- 新旧契约差异写入本文或 `08-multi-agent-taskgoal-test-design.md`。
- 如果没有接入真实 CLI/任务系统，必须有 fake client 和明确未覆盖风险。
