# runtime-agent 事件驱动 Agent 调度与 TaskGoal 生成设计文档

适用范围：runtime-agent TaskGoal v2 / 多 Agent 决策调度 / 世界状态事件流
版本：v0.1
日期：2026-07-31

## 1. 背景

当前森林防火 LaViC 想定中，世界状态能够接收到火源回波事件，例如 `target_detected` / `target_updated`，并且 OODA trace 中也能看到 `fireDetectionCount`。但 UAV 绕飞或指点观测 TaskGoal 没有稳定生成，反而出现灭火飞机飞行目标先被生成的情况。

这暴露出当前 TaskGoal v2 调度链路的问题：

- 世界事件只被同步到 `worldState` / `recentEvents` / OODA trace。
- 世界事件不会直接触发订阅该事件的 Agent 运行。
- TaskGoalRuntime 当前主要按 `global_goal` 定时触发规划。
- AgentOrchestrator 当前只启动 `supervisor` / `coordinator` agent，`frontline` / `state` observer agent 不会因为事件自动运行。
- 部分灭火飞机目标可能来自 global goal planning 或 runtime-action/todo lane，而不是来自“发现 -> 观察 -> 分配”的标准链路。
- global goal 可能因为已有 child TaskGoal 全部 succeeded 而过早完成，导致后续事件不再触发规划。

本设计文档给出通用的事件订阅调度机制，使链路变为：

```text
worldEvent
  -> EventRouter
  -> subscribed AgentRun
  -> TaskGoalPatch
  -> PermissionArbiter / TaskGoalValidator
  -> TaskGoalGraph
  -> TodoScheduler / Executor
```

## 2. 设计目标

### 2.1 必须达成

1. `worldEvent` 可以触发订阅该事件的 agent 运行。
2. Agent 只产出 `TaskGoalPatch`，不直接下发 control-plane command。
3. 事件触发逻辑是通用 runtime 能力，不写死 LaViC 实例 ID、火源 ID、无人机 ID 或灭火飞机 ID。
4. 想定业务语义由 `Agent.md`、plan、policy 和 domain profile 声明。
5. 同一事件或同一语义事实不会无限重复触发 agent。
6. 同一业务目标不会重复创建等价 TaskGoal。
7. TaskGoal 生成、拒绝、执行、完成必须能通过 session journal 追溯。
8. TodoScheduler 仍是执行入口，agent 群只负责生成和更新任务目标。
9. global goal 完成不能只看当前 child TaskGoal 全部 succeeded，必须支持事件驱动任务持续产生。

### 2.2 非目标

1. 不把 runtime-agent 改成场景专用规则引擎。
2. 不在 runtime-agent 中硬编码森林防火业务流程。
3. 不要求本设计立即替换所有 legacy OODA / todo-scheduler 路径。
4. 不改变 LaViC gaeactor 的事件语义。
5. 不引入长期有状态服务；runtime-agent 保持容器化、可重启、运行态状态可由快照和 journal 重建。

## 3. 当前链路问题定位

### 3.1 当前世界事件链路

现状：

```text
control-plane event stream
  -> RuntimeManager session.recentEvents
  -> world snapshot recentEvents
  -> blackboard / OODA trace
```

该链路只完成“事实同步”和“展示/审计”，没有进入 agent 调度。

### 3.2 当前 TaskGoal 规划入口

当前 TaskGoalRuntime 在 tick 中执行：

```text
TaskGoalRuntime.onTick()
  -> refresh executor catalog
  -> append world.tick.synced
  -> promote validating goals
  -> refresh global goal states
  -> maybeStartPlanningRuns()
```

`maybeStartPlanningRuns()` 只遍历 active global goals，并调用：

```text
AgentOrchestrator.onGlobalGoalPlanningTick(globalGoalId)
```

当前 `onGlobalGoalPlanningTick()` 只选择：

- `authorityLevel === "supervisor"`
- `authorityLevel === "coordinator"`

因此 `kind: state` / `frontline` 的 `uav-fire-scene-observer` 不会因世界事件运行。

### 3.3 当前森林防火表现

期望流程：

```text
UAV 发现火源
  -> uav-fire-scene-observer 生成 UAV NewHeading 观察 TaskGoal
  -> TodoScheduler 执行 NewHeading
  -> 形成持续观测
  -> planner/coordinator 分配灭火飞机
  -> 灭火飞机接近火源
  -> 投弹 TaskGoal
  -> 火源处置完成
```

实际可能出现：

```text
发现火源事件进入 worldState
  -> observer 未被事件触发
  -> global goal planning 调到 coordinator
  -> coordinator 或 runtime-action lane 生成灭火飞机飞行目标
```

这导致流程倒置。

## 4. 目标架构

### 4.1 总体流程

```text
RuntimeManager.runWorldTick()
  -> getSnapshot()
  -> ingestWorldSnapshot()
  -> TaskGoalRuntime.onTick()
      -> refresh ExecutorCatalog
      -> append world.tick.synced
      -> EventRouter.ingest(recentEvents)
      -> EventRouter.planTriggers()
      -> AgentOrchestrator.onEventPlanningTrigger()
      -> AgentLoopRunner.run()
      -> submitPatches()
      -> TaskGoalGraph.applyPatch()
  -> TaskGoalRuntime.syncTaskGoalsToTodos()
  -> TodoScheduler dispatches ready TaskGoals
```

### 4.2 新增模块

建议新增：

```text
runtime-agent/src/runtime/event-router.ts
runtime-agent/src/runtime/event-subscription.ts
```

扩展：

```text
runtime-agent/src/agents/agent-contract.ts
runtime-agent/src/agents/agent-md-loader.ts
runtime-agent/src/runtime/agent-orchestrator.ts
runtime-agent/src/runtime/runtime-manager-taskgoal.ts
runtime-agent/src/runtime/session-journal.ts
```

### 4.3 责任边界

| 模块 | 负责 | 不负责 |
|---|---|---|
| RuntimeManager | 同步 snapshot、recentEvents、executor registry，调用 TaskGoalRuntime | 不按业务规则决定哪个 agent 响应火源 |
| EventRouter | 匹配事件订阅、去重、合并、背压，生成 planning trigger | 不生成 TaskGoal，不解释具体业务策略 |
| AgentOrchestrator | 根据 trigger 启动 agent run，提交 patch | 不绕过 arbiter/validator |
| AgentLoopRunner | 构造 prompt，要求 agent 输出 TaskGoalPatch | 不执行命令 |
| PermissionArbiter | 检查 agent 是否有权创建/更新目标 | 不解释 LaViC 业务流程 |
| TaskGoalValidator | 检查 TaskGoal patch、executor、依赖、参数 schema | 不下发命令 |
| TaskGoalGraph | TaskGoal 状态唯一写入口 | 不直接读取 control-plane |
| TodoScheduler | 执行已准备好的 TaskGoal/TODO | 不做新目标规划 |
| Agent.md / plan / policy | 声明订阅、业务策略、目标生成规则 | 不持久化运行态 |

## 5. 数据契约

### 5.1 Agent 事件订阅契约

扩展 `AgentContract.inputPolicy`：

```ts
type AgentEventSubscription = {
  eventTypes: string[];
  entityTypes?: string[];
  sourceEntityTypes?: string[];
  targetEntityTypes?: string[];
  phases?: Array<"observe" | "orient" | "decide" | "act" | "feedback">;
  priority?: number;
  debounceTicks?: number;
  dedupeKey?: string;
  maxBatchSize?: number;
};
```

扩展后的 `AgentContract`：

```ts
type AgentContract = {
  inputPolicy: {
    worldState: string[];
    events: string[];
    eventSubscriptions?: AgentEventSubscription[];
    taskGoals: "own" | "assigned" | "group" | "all";
    executorCatalog: string[];
    memory: "none" | "session";
  };
};
```

### 5.2 Agent.md frontmatter 写法

推荐写法：

```yaml
inputs:
  world_state:
    include:
      - targets
      - platforms
      - commandAcks
  events:
    include:
      - target_detected
      - target_updated
    subscriptions:
      - event_types:
          - target_detected
          - target_updated
        entity_types:
          - fire_source
        source_entity_types:
          - uav
          - observer
        debounce_ticks: 3
        dedupe_key: "fireSourceId+sourceAgentId"
        max_batch_size: 8
  task_goals:
    include: all
  executor_catalog:
    include:
      - "*"
outputs:
  - task_goal.create
  - task_goal.update
```

兼容规则：

- 旧 `inputs: ["world.events"]` 继续有效，但只表示 agent 可以在 prompt 中读取 recentEvents。
- 只有声明了 `events.subscriptions` 的 agent 才会被 world event 直接触发。
- 如果为了兼容旧 agent，可提供迁移开关 `RUNTIME_AGENT_LEGACY_EVENT_INPUT_AS_SUBSCRIPTION`，默认关闭。

### 5.3 EventTrigger

新增运行时 trigger：

```ts
type EventPlanningTrigger = {
  triggerId: string;
  type: "world_event";
  recordSig: string;
  tickId: number;
  eventCursor?: string;
  subscriptionId: string;
  agentId: string;
  eventTypes: string[];
  entityIds: string[];
  semanticKeys: string[];
  dedupeKey: string;
  batch: Array<Record<string, unknown>>;
  worldSnapshotHash: string;
  reason: string;
};
```

`AgentRunRecord["trigger"]` 需要增加：

```ts
| { type: "world_event"; id: string }
```

### 5.4 SessionJournal 新事件

扩展 journal：

```ts
type SessionJournalEvent =
  | { type: "world.event.received"; tickId: number; eventId: string; eventType: string; event: Record<string, unknown> }
  | { type: "world.event.subscription.matched"; tickId: number; trigger: EventPlanningTrigger }
  | { type: "world.event.subscription.skipped"; tickId: number; subscriptionId: string; reason: string; details?: Record<string, unknown> }
  | { type: "agent.run.started"; record: AgentRunRecord }
  | { type: "agent.run.completed"; record: AgentRunRecord }
  | { type: "task_goal.patch.proposed"; agentRunId: string; patch: TaskGoalPatch }
  | { type: "task_goal.patch.permission_decided"; agentRunId: string; decision: PermissionDecision }
  | { type: "task_goal.state.changed"; before?: TaskGoal; after: TaskGoal; reason: string };
```

## 6. 事件匹配与调度规则

### 6.1 事件归一化

EventRouter 不直接依赖某个引擎字段。先从 raw event 中提取标准字段：

```ts
type NormalizedWorldEvent = {
  eventId: string;
  eventType: string;
  tickId?: number;
  simTime?: number;
  sourceAgentId?: string;
  sourceEntityType?: string;
  targetId?: string;
  entityId?: string;
  entityType?: string;
  semanticId?: string;
  canonicalTargetId?: string;
  fireSourceId?: string;
  location?: { lon: number; lat: number; hgt?: number };
  raw: Record<string, unknown>;
};
```

归一化只做通用字段提取：

- `eventId` / `id` / `commandId`
- `type` / `eventType`
- `sourceAgentId` / `source.agentId` / `sensorId`
- `targetId` / `entityId` / `canonicalTargetId` / `semanticId`
- `location` / `position`
- 从 world snapshot 的 platform/target catalog 反查 entity type

森林防火中的 `fireSourceId` 可以作为 domain alias，但 runtime 不以它为唯一字段。

### 6.2 订阅匹配

匹配条件：

```text
event.eventType in subscription.eventTypes
AND optional entity type predicates match
AND optional source/target predicates match
AND agent outputPolicy allows at least one TaskGoal operation
AND agent has available input view
```

事件类型支持精确匹配和通配：

```text
target_detected
target_updated
target_*
*.detected
```

第一版建议只实现精确匹配和后缀星号，例如 `target_*`。

### 6.3 批处理

同一 tick 内多个事件可合并为一个 AgentRun：

```text
batchKey = recordSig + agentId + subscriptionId + dedupeKey
```

示例：

```text
fire-source-002 + uav-02
```

合并后 prompt 中传入：

- `recentEvents`: 当前 batch 的事件
- `worldStateSummary`: 当前 snapshot 摘要
- `sessionMemory`: 当前 TaskGoal / commandAck / 已知目标状态摘要

### 6.4 去重与幂等

去重分两层：

1. EventRouter 层避免重复 AgentRun。
2. TaskGoalGraph / validator 层避免重复 TaskGoal。

EventRouter dedupe state：

```ts
type EventTriggerLedgerEntry = {
  dedupeKey: string;
  lastEventId?: string;
  lastEventCursor?: string;
  lastTriggeredTick: number;
  lastWorldSnapshotHash: string;
  lastResult?: "started" | "skipped" | "failed";
};
```

触发规则：

- 同一 `dedupeKey` 在 `debounceTicks` 内不重复触发。
- 如果事件位置、状态或语义版本未变化，不重复触发。
- 如果对应 TaskGoal 已 active，不重复触发 create，只允许 update。
- 如果对应 TaskGoal succeeded，默认不重复触发，除非订阅声明 `allow_retrigger_after_success: true` 或目标位置变化超过阈值。

### 6.5 背压

必须避免高频回波导致 LLM/agent loop 被打爆。

配置建议：

```ts
type EventRouterConfig = {
  maxTriggersPerTick: number;        // default 8
  maxRunsPerAgentPerTick: number;    // default 1
  maxBatchSize: number;              // default 20
  defaultDebounceTicks: number;      // default 3
  maxPendingRuns: number;            // default 32
};
```

超限处理：

- 优先保留 severity 更高事件。
- 同类 `target_updated` 合并为最新状态。
- 被跳过的事件写入 `world.event.subscription.skipped`，reason 为 `backpressure`。

## 7. TaskGoal 生成约束

### 7.1 Agent 输出边界

事件触发 agent 只能输出：

```json
{
  "patches": [
    {
      "op": "create",
      "taskGoalId": "...",
      "title": "...",
      "goalType": "...",
      "executorId": "...",
      "executorParams": {},
      "trigger": { "type": "event", "eventId": "..." }
    }
  ],
  "notes": []
}
```

禁止直接输出：

- `dispatch_order` 作为 patch
- `resource_assignment` 作为 patch
- raw command
- JSON Patch path/value
- upsert object

如需兼容旧 artifact，可由 `AgentLoopRunner` 做受控 coercion，但第一优先级是修改 Agent.md，让它直接输出标准 `TaskGoalPatch`。

### 7.2 观察类 TaskGoal

观察类目标是事件驱动链路的典型用例，但设计应保持通用：

```text
observe-target-<observerId>-for-<targetId>
```

最小字段：

```json
{
  "op": "create",
  "taskGoalId": "observe-target-<observerId>-for-<targetId>",
  "parentGlobalGoalId": "<globalGoalId>",
  "ownerAgentId": "<observer-agent-id>",
  "goalType": "runtime-action:NewHeading",
  "executorId": "runtime-action:<observerId>:<NewHeading-action-key>",
  "executorParams": {
    "action": "NewHeading",
    "targetId": "<targetId>",
    "params": [
      { "lon": 119.0, "lat": 30.0, "hgt": 150 }
    ]
  },
  "trigger": {
    "type": "event",
    "eventId": "<worldEventId>"
  }
}
```

该形状不写死无人机，只要求：

- observer entity 有对应 runtime action executor。
- executor 支持目标动作。
- params 满足 executor schema。

### 7.3 依赖关系

后续处置类目标必须能声明依赖：

```text
suppression-position-task dependsOn observe-target-task
payload-release-task dependsOn suppression-position-task
```

验证规则：

- 如果处置 TaskGoal 依赖观察门槛，则必须有同一 target 的观察 TaskGoal。
- 依赖目标不存在时，patch rejected 或进入 blocked。
- dependency cycle 必须拒绝。

### 7.4 全局目标完成条件

当前“所有 child TaskGoal succeeded -> global goal succeeded”过于简单。

建议改为：

```ts
type GlobalGoalCompletionPolicy = {
  mode: "manual" | "task_graph" | "domain_policy";
  requireQuietTicks?: number;
  requiredGoalTypes?: string[];
  targetScope?: "known_targets" | "active_targets" | "domain_targets";
};
```

默认策略：

- 不因第一个 child TaskGoal 成功立刻关闭 global goal。
- 如果世界事件仍有 active target 或 unresolved target，不关闭。
- 如果最近 `N` tick 没有新事件，且所有 required goal type 完成，才可 succeeded。

森林防火策略由 plan/domain 声明：

```text
每处已发现火源必须完成：
  1. 观察 TaskGoal accepted/succeeded
  2. 灭火飞机接近 TaskGoal succeeded
  3. 投弹/灭火结果 succeeded 或火源状态 removed/resolved
```

runtime-agent 只执行 policy，不硬编码火源业务。

## 8. Agent 调度顺序

### 8.1 事件驱动顺序

事件触发时推荐顺序：

```text
frontline/state observer
  -> tactic planner
  -> coordinator
  -> supervisor/dispatcher
  -> reviewer
```

但第一版不需要一次跑完整 pipeline。第一版只要求：

```text
event -> subscribed agent -> TaskGoalPatch
```

如果 observer 的输出需要下游 agent 继续加工，有两种选择：

1. observer 直接创建观察 TaskGoal。
2. observer 创建中间 TaskGoal 或 proposal event，再触发 commander。

推荐第一版使用方案 1，减少中间 artifact 丢失。

### 8.2 与 global goal planning 的关系

global goal planning 仍保留，但语义调整为：

- 周期性巡检任务图。
- 处理 blocked/failed/replan。
- 检查是否存在未覆盖目标。
- 生成需要全局资源裁决的任务。

事件驱动 planning 用于：

- 新目标发现。
- 目标状态显著变化。
- 执行反馈。
- 命令 ACK / failed。
- 需要快速响应的态势变化。

## 9. 审计与可解释性

每次事件触发必须能解释：

```text
哪个 worldEvent 到达
匹配了哪个 subscription
为什么触发/为什么跳过
启动了哪个 agent run
agent 看到的 event batch 是什么
agent 输出了哪些 patch
patch 为什么被接受/拒绝
TaskGoal 当前状态是什么
TodoScheduler 是否执行
执行器反馈是什么
```

建议调试 API 扩展：

```text
GET /api/runtime/sessions/:recordSig/event-triggers
GET /api/runtime/sessions/:recordSig/task-goal-journal
GET /api/runtime/sessions/:recordSig/agent-runs
```

Command Center 展示建议：

```text
世界事件卡片
  -> 触发链路
      matched agent: uav-fire-scene-observer
      trigger: target_detected/fire-source-002/uav-02
      generated TaskGoal: observe-target-uav-02-for-fire-source-002
      status: queued/executing/succeeded
```

## 10. 容器化与无状态要求

runtime-agent 可以在内存中保留当前 session 状态，但设计必须支持重启恢复。

必须写入 journal 的内容：

- event trigger ledger
- agent run started/completed
- task_goal patch proposed
- permission/validation decision
- task_goal state changed
- dispatch command created/ack

可从 control-plane 重新获取的内容不需要长期持久化：

- 当前 platform snapshot
- 当前 target snapshot
- executor catalog raw state

恢复原则：

```text
control-plane snapshot + session journal -> TaskGoalGraph / trigger ledger / command ledger
```

第一版可先实现内存 ledger，但接口和事件模型必须按可 replay 设计，避免后续重构。

## 11. 配置

建议新增 runtime 配置：

```json
{
  "taskGoal": {
    "decisionLoop": "task_goal",
    "todoSourceMode": "task_goal_executor",
    "eventDriven": {
      "enabled": true,
      "maxTriggersPerTick": 8,
      "defaultDebounceTicks": 3,
      "maxRunsPerAgentPerTick": 1,
      "maxPendingRuns": 32
    }
  }
}
```

环境变量覆盖：

```text
RUNTIME_AGENT_TASKGOAL_EVENT_DRIVEN=1
RUNTIME_AGENT_TASKGOAL_EVENT_MAX_TRIGGERS_PER_TICK=8
RUNTIME_AGENT_TASKGOAL_EVENT_DEBOUNCE_TICKS=3
```

默认策略：

- 对已有场景默认关闭或 shadow，以避免改变 legacy 行为。
- 对 `decisionLoop=task_goal` 的新场景可以默认开启 shadow。
- active 模式需要通过 runtime.json 或 env 明确启用。

## 12. 森林防火适配要求

森林防火只是第一个验证场景，不应变成 runtime 硬编码。

### 12.1 uav-fire-scene-observer

需要在 Agent.md 中声明订阅：

```yaml
inputs:
  events:
    subscriptions:
      - event_types:
          - target_detected
          - target_updated
        entity_types:
          - fire_source
        source_entity_types:
          - uav
          - observer
        dedupe_key: "fireSourceId+sourceAgentId"
        debounce_ticks: 3
```

TaskGoal 模式下直接输出观察 TaskGoal patch：

```text
目标：让发现火源的观察平台切换到指点观测动作。
约束：executorId 必须绑定 observedBy 平台的 NewHeading runtime action。
```

### 12.2 fire-suppression-planner

不再依赖“看到了火源就规划灭火”，必须读取 TaskGoal 图：

```text
同一 fireSourceId 已存在观察 TaskGoal accepted/succeeded
且后续仍有有效 target_updated
才允许生成 air_attack_plan 或处置 TaskGoal。
```

### 12.3 air-resource-coordinator

不能绕过观察门槛直接创建灭火飞机飞行 TaskGoal。

要求：

```text
创建 setAircraftSpeedHeadingHeight TaskGoal 前，必须存在同一 target 的观察 TaskGoal。
```

### 12.4 forest-fire-incident-commander

主要职责调整为：

- 渲染投弹 TaskGoal。
- 处理需要 supervisor 权限的高风险 patch。
- 不替 observer 生成基础观察目标，除非 observer failed/blocked 需要接管。

## 13. 分阶段实施计划

### Phase 0：文档和测试用例先行

输出：

- 本设计文档。
- 新增测试设计或补充 `08-multi-agent-taskgoal-test-design.md` 中事件驱动章节。

验收：

- 文档覆盖目标链路、数据模型、调度规则、幂等和测试计划。

### Phase 1：AgentContract 支持事件订阅

修改：

- `agent-contract.ts`
- `agent-md-loader.ts`

测试：

- 解析 `inputs.events.subscriptions`。
- 旧 `inputs: ["world.events"]` 不被误认为自动订阅。
- invalid subscription 给出明确 loader error。

### Phase 2：EventRouter shadow mode

新增：

- `event-router.ts`
- event normalization
- subscription match
- dedupe ledger
- journal skipped/matched event

shadow mode 只写 journal，不启动 agent。

测试：

- `target_detected` 匹配 observer。
- 高频 `target_updated` 被合并。
- 同一 dedupe key debounce 生效。
- 背压超限写 skipped。

### Phase 3：AgentOrchestrator 支持 world_event trigger

修改：

- `AgentRunRecord` trigger schema。
- `AgentOrchestrator.onEventPlanningTrigger()`。
- `TaskGoalRuntime.onTick()` 调用 EventRouter 并启动匹配 agent。

测试：

- event trigger 能启动 frontline agent。
- 同 agent 同 dedupe key 不重复并发启动。
- agent run 完成后 patch 进入 submitPatches。

### Phase 4：观察 TaskGoal 生成闭环

修改森林防火 Agent.md：

- `uav-fire-scene-observer` 直接输出 `task_goal.create`。
- `air-resource-coordinator` 增加观察前置门槛。

测试：

- 火源事件触发 `NewHeading` TaskGoal。
- `NewHeading` executorId 绑定发现者平台。
- 缺 executor 时 patch rejected/blocked。
- 已存在 active 观察目标时不重复创建。

### Phase 5：global goal 完成策略

修改：

- `runtime-manager-taskgoal.ts`
- domain/global completion policy

测试：

- 单个 child goal succeeded 不会提前关闭 global goal。
- active target 仍存在时 global goal 保持 active。
- 所有 required goal complete 且 quiet ticks 满足后 succeeded。

### Phase 6：可视化和调试

扩展 API/UI：

- event trigger 列表。
- event -> agent run -> TaskGoal trace。
- skipped reason 展示。

测试：

- Command Center 能解释事件为何触发或未触发 agent。

## 14. 测试矩阵

### 14.1 单元测试

| 测试 | 覆盖 |
|---|---|
| `agent-md-loader-event-subscription.test.ts` | frontmatter 解析、兼容、错误提示 |
| `event-router-normalize.test.ts` | raw world event 归一化 |
| `event-router-match.test.ts` | event type/entity/source 匹配 |
| `event-router-dedupe.test.ts` | dedupe、debounce、batch |
| `event-router-backpressure.test.ts` | max trigger、max batch、skipped reason |
| `agent-orchestrator-event-trigger.test.ts` | world_event trigger 启动 agent |
| `runtime-manager-taskgoal-event-driven.test.ts` | onTick 触发 event-driven planning |
| `task-goal-global-completion-policy.test.ts` | global goal 不提前完成 |

### 14.2 集成测试

森林防火 fixture：

```text
tick 1: no target
tick 2: target_detected fire-source-001 by uav-01
tick 3: target_updated fire-source-001 by uav-01
```

期望：

```text
tick 2:
  EventRouter matched uav-fire-scene-observer
  agent.run.started
  task_goal.patch.proposed observe-target-uav-01-for-fire-source-001
  task_goal.state.changed proposed -> validating/queued

tick 3:
  no duplicate observe TaskGoal create
  optional update only if location significantly changed
```

### 14.3 回归测试

- 未开启 eventDriven 时现有场景行为不变。
- legacy planner 路径不受影响。
- task_goal shadow mode 不实际 dispatch command。
- task_goal active mode 仍由 TodoScheduler/active loop 执行。

## 15. 验收标准

### 15.1 功能验收

1. 火源事件进入后，能看到 `world.event.subscription.matched`。
2. `uav-fire-scene-observer` 被 `world_event` trigger 启动。
3. observer 生成 UAV `NewHeading` TaskGoal，而不是 raw command。
4. TodoScheduler 执行该 TaskGoal。
5. 后续灭火飞机 TaskGoal 必须依赖观察 TaskGoal。
6. 重复回波不会重复生成相同观察 TaskGoal。
7. global goal 不会因单个飞机目标 succeeded 提前结束。

### 15.2 可解释性验收

对任意 TaskGoal，能回答：

- 是哪个 world event 触发的？
- 哪个 subscription 匹配了？
- 哪个 agent run 生成了 patch？
- patch 是否通过权限和校验？
- 使用了哪个 executor？
- 当前状态和执行反馈是什么？

### 15.3 性能验收

- 高频 `target_updated` 不应导致每条事件一个 LLM run。
- 单 tick 触发 agent 数量受配置限制。
- event router 同步部分不等待 LLM 完成。
- world tick 不因 agent run 阻塞。

## 16. 风险与处理

| 风险 | 处理 |
|---|---|
| 高频事件触发过多 agent run | batch、debounce、maxTriggersPerTick |
| agent 重复创建等价 TaskGoal | dedupe key、TaskGoal idempotency、validator |
| global goal 过早完成 | completion policy 引入 active target 和 required goals |
| 不同想定事件字段不一致 | event normalization + domain alias |
| agent 订阅过宽导致误触发 | subscription schema、loader warning、skipped reason |
| 重启后重复触发 | journal replay 恢复 trigger ledger |
| 业务逻辑下沉 runtime | runtime 只做匹配/调度，业务规则放 Agent.md/plan/policy |

## 17. 推荐修改顺序

第一轮开发建议只做闭环最小集：

1. AgentContract 支持 `events.subscriptions`。
2. EventRouter shadow mode，能在 journal 中看到匹配/跳过。
3. AgentOrchestrator 支持 `world_event` trigger。
4. 森林防火 observer 直接生成 `NewHeading` TaskGoal patch。
5. 防重复生成观察 TaskGoal。
6. 修正 global goal 过早 succeeded。

不要第一轮就做复杂 UI 和完整 domain completion policy。先让调用链正确、可审计、可测试，再扩展展示和细粒度策略。
