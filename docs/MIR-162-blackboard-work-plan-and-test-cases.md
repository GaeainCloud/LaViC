# MIR-162 runtime-agent Blackboard 改造工作计划与测试用例

Issue: MIR-162
Repo: `LaViC-Mono`
Branch: `agent/gaeactor/82c56422` tracking `origin/runtime-agent`
Scope: `runtime-agent` / `gaeactor-cli` / gaeactor 控制面交互
Goal: 将当前 runtime-agent 从“snapshot cache + hybrid 快路径”演进为可审计、可回放、可扩展的 blackboard 决策闭环。

## 1. 背景与现状证据

当前已有 blackboard 雏形，但它还不是体系仿真意义上的黑板事实源。

| 现状 | 代码证据 | 影响 |
| --- | --- | --- |
| `InMemoryBlackboard.populateFromSnapshot()` 只把 snapshot 数组覆盖写入 Map，不会对消失实体写 tombstone。 | `runtime-agent/src/runtime/blackboard.ts:169-206`; `prune()` 只清 `expiresAtTick`，见 `runtime-agent/src/runtime/blackboard.ts:208-221` | 会产生 blackboard 僵尸实体，无法可靠表达“实体消失”。 |
| hybrid tick 先写 snapshot 到 blackboard，但快决策仍直接调用 `buildHybridFastDecision(snapshot)`。 | `runtime-agent/src/runtime/runtime-manager.ts:576-703` | blackboard 不是 planner/executor 的统一输入源。 |
| 慢决策后台执行后只更新 `session.slowDecision` 和事件，不会形成 active plan patch。 | `runtime-agent/src/runtime/runtime-manager.ts:706-888` | 总体目标、阶段目标不能进入下一 tick 快执行闭环。 |
| dispatch 后只更新 command ledger 和 tickHistory，没有将 proposal/review/dispatch/ack 作为 fact 回写 blackboard。 | `runtime-agent/src/runtime/tick-finalizer.ts:214-367` | 决策链路无法由 blackboard 单独回放。 |
| `CommandGate` 默认 strike TTL 为 1 小时，strike key 有 targetId 时不纳入位置/版本。 | `runtime-agent/src/runtime/command-gate.ts:60-67`, `:116-153`, `:275-287` | 目标移动或版本变化时可能被错误去重压制。 |
| `TickScheduler` 是 handler 完成后再 `setTimeout(tickMs)`，没有 overdue/catch-up 统计。 | `runtime-agent/src/runtime/tick-scheduler.ts:44-63` | 慢 tick 拉长真实周期，不利于实时仿真解释。 |
| gaeactor-cli command timing 只支持 `apply_mode: immediate`。 | `gaeactor-cli/src/schemas/command.ts:24-29` | 当前控制面不能声明 tick-boundary apply 语义。 |

## 2. 目标架构

```mermaid
flowchart LR
  CP[gaeactor-cli / control plane<br/>snapshot, event, ack] --> Ingest[Blackboard Ingest Reducer<br/>normalize + mark-sweep + provenance]
  Ingest --> BB[(Blackboard<br/>Journal + Hot View + Revision)]
  BB --> Freeze[Frozen View per Tick]
  Freeze --> Slow[Slow Planner Agents<br/>mission / stage / resource]
  Slow --> Patch[MissionPlanPatch<br/>baseRevision + baseTick]
  Patch --> Guard[Reviewer + Policy + Staleness Guard]
  Guard --> Plan[PlanReducer<br/>activePlanRevision+1]
  Plan --> BB
  Freeze --> Fast[Deterministic Fast Executors<br/>read active plan only]
  Fast --> Intent[CommandIntentFact]
  Intent --> Gate[Policy + ResourceLock + CommandGate]
  Gate --> Dispatch[Dispatch Compiler]
  Dispatch --> CP
  CP --> Ack[CommandAck / EngineEvent]
  Ack --> Ingest
```

核心约束：

1. Blackboard 是带 revision 的事实源，不是共享大对象。
2. Agent 可以提出 fact 或 `MissionPlanPatch`，不能直接改世界状态。
3. 慢通道只改 active plan，不直接下发 engine command。
4. 快通道只读取 frozen blackboard view 和 active plan revision，生成 command intent。
5. command accepted/applied/failed/rejected 必须回流 blackboard。
6. 所有 reducer 必须可单元测试、可重放、无隐式全局时间依赖。

## 3. 建议目录与模块边界

| 文件/目录 | 职责 | 开发备注 |
| --- | --- | --- |
| `runtime-agent/src/blackboard/facts.ts` | 定义 `BlackboardFact`、`WorldFact`、`PlanRevisionFact`、`MissionPlanPatchFact`、`CommandIntentFact`、`CommandAckFact`、`ResourceLockFact`、`TombstoneFact` 等 typed schema。 | 可先用 zod，和现有 `src/schemas/blackboard.ts` 兼容。 |
| `runtime-agent/src/blackboard/store.ts` | 内存 hot view，提供 `appendFact()`、`readRegion()`、`freeze()`、`currentRevision()`。 | 不直接暴露内部 Map；freeze 后对象不可变。 |
| `runtime-agent/src/blackboard/journal.ts` | append-only journal。第一版用 NDJSON；接口预留 SQLite 实现。 | 写入失败应让 tick 标记 degraded，而不是静默丢事实。 |
| `runtime-agent/src/blackboard/ingest-reducer.ts` | 将 snapshot/event/ack 归一化为 facts，负责 `lastSeenTick` 和 tombstone。 | 替代当前 `populateFromSnapshot()` 的主要逻辑。 |
| `runtime-agent/src/blackboard/plan-reducer.ts` | 校验并应用 `MissionPlanPatch`，生成新 `activePlanRevision`。 | 必须检查 `basePlanRevision` 和 `baseSnapshotTick`。 |
| `runtime-agent/src/blackboard/query.ts` | 给 slow planner / fast executor 提供 frozen view 查询函数。 | 禁止 executor 自己遍历内部结构。 |
| `runtime-agent/src/blackboard/resource-lock.ts` | 管理目标、平台、武器、攻击波次等资源锁和幂等键。 | 与 `CommandGate` 分离，避免 executor 内重复做锁。 |
| `runtime-agent/src/runtime/runtime-manager.ts` | 编排 tick，注入 frozen view / active plan 到 strategy；接收 slow patch 结果。 | 删除 hybrid 对 `buildHybridFastDecision()` 的直接依赖。 |
| `runtime-agent/src/runtime/tick-finalizer.ts` | dispatch 前后写入 proposal/review/intent/ack facts。 | 接口增加 blackboard writer 或 callback。 |
| `runtime-agent/src/runtime/command-gate.ts` | policy-driven dedup，不再把 strike TTL 固定在默认逻辑里。 | 默认 key: `targetId + targetRevision/locationHash + action + asset/wave`。 |
| `gaeactor-cli/src/schemas/command.ts` | 扩展 `apply_mode` 与 dispatch result timing 字段。 | v1 adapter 可标注 best-effort，不宣称真实 tick-applied。 |

## 4. 数据契约草案

### 4.1 Fact envelope

```ts
type BlackboardFact<T = unknown> = {
  factId: string;
  factType:
    | "world.entity"
    | "world.tombstone"
    | "plan.revision"
    | "plan.patch"
    | "review.decision"
    | "command.intent"
    | "command.ack"
    | "resource.lock"
    | "runtime.event";
  region: string;
  key: string;
  revision: number;
  tickId: number;
  simTime: number;
  observedTick?: number;
  lastSeenTick?: number;
  source: "snapshot" | "event" | "slow-agent" | "fast-executor" | "control-plane" | "runtime";
  provenance: {
    agentId?: string;
    commandId?: string;
    snapshotRef?: string;
    baseRevision?: number;
  };
  value: T;
  tombstone?: boolean;
};
```

### 4.2 Store interface

```ts
interface BlackboardStore {
  appendFact<T>(fact: Omit<BlackboardFact<T>, "revision">): BlackboardFact<T>;
  appendFacts<T>(facts: Array<Omit<BlackboardFact<T>, "revision">>): BlackboardFact<T>[];
  read<T>(region: string, key: string): BlackboardFact<T> | undefined;
  readRegion<T>(region: string): Map<string, BlackboardFact<T>>;
  freeze(tickId: number): FrozenBlackboardView;
  currentRevision(): number;
}
```

### 4.3 Plan patch

```ts
type MissionPlanPatch = {
  patchId: string;
  basePlanRevision: number;
  baseSnapshotTick: number;
  authorAgentId: string;
  reason: string;
  ops: Array<
    | { op: "set"; path: string; value: unknown }
    | { op: "add"; path: string; value: unknown }
    | { op: "remove"; path: string }
  >;
};
```

规则：

1. `basePlanRevision !== activePlanRevision` 时，第一版直接拒绝并写 `plan.patch.rejected` fact。
2. `baseSnapshotTick < currentTick - slowDecision.maxStaleTicks` 时拒绝。
3. patch 通过 reviewer/policy 后才调用 `PlanReducer.applyPatch()`。
4. fast executor 只读 `activePlanRevision`，不读 slow agent 原始输出。

## 5. 分阶段工作计划

### Phase 0: 基线冻结与测试环境

目标：让后续开发 Agent 知道当前接口边界和可运行测试入口。

任务：

1. 在 `runtime-agent`、`gaeactor-cli` 分别执行 `npm ci`，确保本地有 `vitest`。
2. 运行 `npm run build` 和 `npm test`，记录任何现存失败。
3. 给当前 `/runtime/*` API、`RuntimeSnapshot`、`BatchDispatchRequest/Response` 标注“不保证 tick-boundary apply”的限制。
4. 禁止在本阶段改业务行为，只补测试基线和必要文档。

验收：

```bash
cd LaViC-Mono/runtime-agent && npm ci && npm run build && npm test
cd ../gaeactor-cli && npm ci && npm run build && npm test
```

### Phase 1: Blackboard core 与 snapshot ingest

目标：消除僵尸实体，让 blackboard 从 cache 升级为 revisioned fact store。

任务：

1. 新增 `src/blackboard/facts.ts`、`store.ts`、`journal.ts`、`ingest-reducer.ts`。
2. 将当前 `InMemoryBlackboard.populateFromSnapshot()` 的 region mapping 迁入 `IngestReducer.applySnapshot()`。
3. 每次 ingest snapshot 时：
   - 对出现的实体写 `world.entity` fact，带 `observedTick/lastSeenTick/sourceRevision`。
   - 对上一个 tick 存在、本 tick 缺失的实体写 `world.tombstone` fact。
   - metadata 写 `runtime.snapshot` fact。
4. `InMemoryBlackboard` 保留兼容外观，但内部委托给新 store。
5. `journal.ts` 将每个 fact append 到 NDJSON 文件，测试中用临时目录。

验收：

1. 连续两个 snapshot，第二个 snapshot 缺失目标 `T-1`，blackboard 当前视图不再返回活跃 `T-1`，journal 中存在 tombstone。
2. `freeze(tickId)` 返回不可变视图，后续 append fact 不影响已冻结视图。
3. `globalVersion/currentRevision` 单调递增，重启后可从 journal 重建 hot view。

### Phase 2: Plan revision 与 slow patch 闭环

目标：慢通道输出总体目标/阶段目标 patch，并进入 active plan。

任务：

1. 新增 `MissionPlanPatch` schema 和 `PlanReducer.applyPatch()`。
2. 在 blackboard 初始化时写入 `plan.revision` fact，revision 从 1 开始。
3. 修改 slow decision：proposal/reviewer 通过后，读取 proposal artifact 中的 `mission_plan_patch`，而不是直接看 approved commands。
4. `PlanReducer` 应用 patch 成功后写新的 `plan.revision` fact；失败写 `plan.patch.rejected` fact。
5. 在 session state 中暴露 `activePlanRevision` 和最近 patch 状态。

验收：

1. slow patch 修改 `engagement.salvoSizePerTarget` 后，下一个 tick 的 fast executor 读取到新值。
2. `basePlanRevision` 过期的 patch 不会覆盖 active plan。
3. slow decision 超时或失败时，不改变 active plan。

### Phase 3: Hybrid fast path 统一走 strategy + frozen view

目标：让 hybrid 也走 `HybridAccelerationStrategy` / executor registry，避免 `runtime-manager.ts` 硬编码空袭快路径。

任务：

1. 修改 `DecisionContext`，增加 `blackboardView`、`activePlanRevision`、`resourceLocks`。
2. `RuntimeManager.#runHybridTickInternal()` 不再直接调用 `buildHybridFastDecision()`；改为 `session.decisionStrategy.execute(ctx)`。
3. `HybridAccelerationStrategy` 从 frozen view 查询目标、平台、资源和 active plan。
4. `buildHybridFastDecision()` 作为 legacy `AirStrikeExecutor` 内部兼容函数保留，最终由 executor 调用。
5. 给 executor registry 增加按 goal type、domain、capability 的选择规则。

验收：

1. 新增一个 executor 只需注册，不需要修改 `runtime-manager.ts`。
2. 空袭现有测试仍通过，且可以证明 fast path 的输入来自 frozen blackboard view。
3. 同一 tick 内，后续 fact append 不影响已开始执行的 fast decision。

### Phase 4: Command intent / ack / resource lock 回流

目标：命令意图、审查、派发和回执都成为 blackboard fact。

任务：

1. `TickFinalizer` 在 command gate 前写 `command.intent` fact。
2. command gate 抑制、policy 通过/拒绝写 `review.decision` 或 `command.suppressed` fact。
3. dispatch result 写 `command.ack` fact，字段至少包含 `acceptedAt`、`status`、`handledBy`、`policy`、`errors`。
4. `ResourceLockManager` 基于 intent 建锁，基于 ack 释放或转入 pending/applied。
5. `CommandGate` dedup key 支持 workspace/plan 配置，strike 默认纳入 `targetRevision/locationHash`。

验收：

1. 同一目标同一位置重复 strike 被抑制；目标位置 hash 或 target revision 变化后允许重新评估。
2. dispatch 返回 rejected 时，资源锁释放，下一 tick 可重新生成 intent。
3. command ack 出现在 blackboard query 中，并能被下一 tick executor 读取。

### Phase 5: Runtime cadence、history 与 replay

目标：减少实时仿真不可解释性，保留完整回放证据。

任务：

1. `TickScheduler` 增加 `scheduledAt/startedAt/finishedAt/overdueMs/skippedCatchup` 统计。
2. `tickHistory` 200 条限制改为配置项；完整 tick record 写入 journal。
3. adaptive tick 增加 `holdDownTicks/cooldownTicks/debounceTicks`。
4. replay 工具从 journal 重建指定 tick 的 frozen view、active plan、command intent、ack。

验收：

1. handler 耗时超过 tick interval 时，session event 或 health 中可看到 overdue 指标。
2. 1Hz 运行超过 200 tick 后，热缓存可以裁剪，但 journal 可查询早期 tick。
3. 激活事件消失后不会立即降频，必须满足 hold-down/cooldown。

### Phase 6: gaeactor-cli tick-boundary 契约与 v1 标注

目标：控制面能力表达清楚，避免 runtime-agent 假设 v1 已支持严格确定性。

任务：

1. `commandTimingSchema.apply_mode` 扩展为 `immediate | next_tick | scheduled_tick`。
2. command result 增加 `acceptedAt`、`appliedAt?`、`engineTick?`、`engineSequence?`、`idempotencyOutcome?`。
3. v1 adapter 对 `next_tick/scheduled_tick` 返回明确 capability 或降级字段，例如 `timingGuarantee: "best_effort"`.
4. `/runtime/capabilities` 暴露 `supportsScheduledTickApply`。

验收：

1. CLI schema 接受新 timing 字段。
2. v1 不支持 scheduled tick 时，返回可审计的降级说明，而不是静默 immediate。
3. runtime-agent 能把该降级说明写入 `command.ack` fact。

### Phase 7: 去想定硬编码与多场景回归

目标：空袭与森林灭火复用同一 blackboard 管线。

任务：

1. 将固定 sensor/source/watch IDs 迁入 workspace runtime/plan 配置。
2. 增加 `observationSources`、`targetSelectors`、`platformSelectors`、`resourceSelectors`。
3. 空袭、森林灭火各提供至少一个 plan patch fixture 和 replay fixture。
4. 旧 hard-coded 逻辑保留在 legacy adapter 兼容层，不进入 runtime-manager。

验收：

1. 空袭想定仍能生成 `ASSIGN_HANDLE_AGENTS` / strike 相关命令。
2. 森林灭火想定仍能生成 `EXECUTE_FIRE_SUPPRESSION`。
3. 新增想定不需要修改 runtime-manager，只新增 workspace 配置和 executor。

### Phase 8: 指挥室页面信息架构与 blackboard 可视化优化

目标：让指挥室页面从“世界状态 + 决策流”的日志视图，升级为能直接观察 blackboard 闭环的作战工作台。

截图现状问题：

| 问题 | 影响 | 优化方向 |
| --- | --- | --- |
| Blackboard 没有成为第一视觉层级；截图中主区域仍主要是左侧世界状态和右侧决策流。 | 用户无法确认实时 fact、active plan、command ack 是否已经进入闭环。 | 主体改成三栏：`态势摘要` / `实时 Blackboard` / `决策与命令流`。Blackboard 居中，默认展示最新变化而不是藏在日志里。 |
| 右侧决策流在宽屏下横向过长、纵向内容很少，空白过大。 | 宽屏空间没有转化为可读信息，关键命令链路被稀释。 | 决策流按 `LLM I/O -> executor -> review -> dispatch -> ack` 做纵向流水线卡片，每阶段固定宽度和高度，空状态收敛为一行。 |
| 顶部工具栏把想定选择、tick、刷新、模式切换、运行控制混在一起。 | 控制优先级不清，开始/暂停/自动/LLM 切换容易被噪声淹没。 | 顶部拆成三组：左侧 session/tick 选择，中部运行状态与健康指标，右侧 primary actions；高级开关折叠到设置。 |
| 世界状态卡片信息密度不均，坐标、状态、油量、武器和目标关系混排。 | 扫描平台与目标的关系成本高，新增实体时容易撑爆侧栏。 | 左栏只保留实体摘要、威胁/资源计数、最近变化；详细字段进入 hover/展开或 blackboard entry。 |
| 底部 tick 时间线太小，和主决策内容割裂。 | 用户难以回看某个 tick 的 fact diff、proposal、dispatch 和 ack。 | Tick strip 增加关键事件标记：plan patch、command intent、ack failed、stale patch；选中 tick 后三栏一起切换到该 tick frozen view。 |
| 状态颜色和中英混排缺少语义边界。 | 长时间监控时容易把装饰色误读成告警色。 | 颜色只表达状态：cyan=信息、green=accepted/applied、amber=pending/degraded、red=failed/stale、purple=agent/LLM；业务文本统一中文，技术 ID 用 monospace。 |
| 右下角悬浮头像/翻译按钮占用作战画布。 | 容易遮挡低频但关键的 tick / ack / 黑板条目。 | 指挥室全屏模式隐藏非业务浮层，或移动到应用外壳区域。 |

建议布局契约：

```text
┌──────────────────────────────────────────────────────────────────────────────┐
│ Session / Tick selector      Runtime health + BB version       Run controls  │
├───────────────┬────────────────────────────┬─────────────────────────────────┤
│ 态势摘要       │ 实时 Blackboard             │ 决策与命令流                      │
│ - 平台/目标    │ - version/tick/simTime       │ - LLM I/O                         │
│ - 资源/威胁    │ - region tabs                │ - executor proposal               │
│ - 最近变化     │ - changed this tick           │ - review                          │
│ - 小型几何关系 │ - plan/command/resource facts │ - dispatch/ack                    │
├───────────────┴────────────────────────────┴─────────────────────────────────┤
│ Tick timeline: fact diff / patch / intent / ack markers                      │
└──────────────────────────────────────────────────────────────────────────────┘
```

Blackboard 面板必须优先支持：

1. 顶部显示 `globalVersion`、`tickId`、`simTime`、`entryCount`、`lastUpdatedAt`。
2. Region tab 至少覆盖 `world`、`targets`、`platforms`、`plan`、`command`、`resource`、`runtime`。
3. 默认列表显示“本 tick 变化”：新增、更新、tombstone、stale 四类 badge。
4. 每条 entry 展示 `region/key/version/writtenAtTick/writtenBy`，value 只展示摘要；点击或展开后看完整 JSON。
5. `plan.revision`、`command.intent`、`command.ack`、`resource.lock` 使用专门的业务摘要，不只显示 JSON 字符串。
6. 当 blackboard API 不可用时，页面应显示 degraded 状态和接口错误，不退回成空白。

开发任务：

1. 在 `runtime-agent/src/api/http/command-center-page.ts` 中固定三栏信息架构，避免宽屏下 blackboard 被隐藏或决策区独占主画布。
2. `/api/runtime/sessions/:recordSig/blackboard` 增加可选查询参数：`region`、`sinceRevision`、`changedOnly`、`includeTombstones`、`limit`。
3. 前端轮询优先使用 `sinceRevision` 拉增量；失败时保留上一版数据并标记 stale。
4. `buildBlackboard()` 增加 entry formatter registry，对 `plan.*`、`command.*`、`resource.*` 使用结构化摘要。
5. `buildDecision()` 改为阶段流水线，dispatch/ack 与 command intent 用同一 command id 串联。
6. 顶部工具栏做分组和溢出处理，保证 1440px 宽度下按钮不换行、不遮挡状态。
7. Tick 时间线增加事件 marker，并驱动三栏切换到同一 tick 的 frozen view。
8. 非业务悬浮组件在 command center 全屏状态下隐藏，避免遮挡作战数据。

验收：

1. 2560px 宽屏下能同时看到态势摘要、实时 blackboard、决策与命令流三栏，且主区域没有大面积无意义空白。
2. 1440px 宽度下三栏仍可读；低于该宽度时切换为 tab 或上下堆叠，不出现文字溢出。
3. Blackboard version 增长时，页面只高亮新增或变化的 entry；无变化时不刷新整个面板造成视觉跳动。
4. command intent、review、dispatch ack 能在 UI 中被同一个 command id 串起来。
5. 选择历史 tick 后，世界状态、blackboard 和决策流都显示该 tick 的 frozen view，而不是混用 live 数据。
6. blackboard API 失败时页面显示 degraded/stale 状态，保留最近一次可用数据。

## 6. 测试用例矩阵

### 6.1 runtime-agent 单元测试

| ID | 文件建议 | 用例 | 步骤 | 断言 |
| --- | --- | --- | --- | --- |
| RA-BB-001 | `runtime-agent/tests/blackboard/store.test.ts` | appendFact revision 单调递增 | 连续 append 3 个 fact | revision 为 1/2/3，`currentRevision()` 为 3。 |
| RA-BB-002 | `runtime-agent/tests/blackboard/store.test.ts` | freeze 视图不可变 | tick 1 freeze 后 append tick 2 fact | tick 1 frozen view 不包含 tick 2 fact。 |
| RA-BB-003 | `runtime-agent/tests/blackboard/ingest-reducer.test.ts` | snapshot 新实体写 world fact | 输入包含 `targets: [{targetId:"T-1"}]` | region `targets/T-1` 活跃，fact 带 `lastSeenTick=1`。 |
| RA-BB-004 | `runtime-agent/tests/blackboard/ingest-reducer.test.ts` | 消失实体写 tombstone | tick 1 有 `T-1`，tick 2 无 `T-1` | 当前活跃目标无 `T-1`，journal 有 `world.tombstone`。 |
| RA-BB-005 | `runtime-agent/tests/blackboard/journal.test.ts` | journal 重放 | append world fact、tombstone、plan revision 后重建 store | 重建视图与原 store 一致。 |
| RA-PLAN-001 | `runtime-agent/tests/blackboard/plan-reducer.test.ts` | apply set patch | active revision 1，patch set `/engagement/salvoSizePerTarget=2` | 产生 revision 2，字段更新。 |
| RA-PLAN-002 | `runtime-agent/tests/blackboard/plan-reducer.test.ts` | 拒绝过期 baseRevision | active revision 3，patch base 2 | 返回 rejected，不改变 active plan。 |
| RA-PLAN-003 | `runtime-agent/tests/blackboard/plan-reducer.test.ts` | 拒绝过期 snapshot tick | current tick 20，patch base tick 10，`maxStaleTicks=5` | 写 rejected fact。 |
| RA-CMD-001 | `runtime-agent/tests/runtime/command-gate.test.ts` | strike dedup 纳入位置 hash | 同 targetId 不同 locationHash 连续 strike | 第二条不因 targetId 相同被硬压制。 |
| RA-CMD-002 | `runtime-agent/tests/blackboard/resource-lock.test.ts` | pending lock 阻止同资产重复使用 | missile-1 锁定 target-A 后，再请求 target-B | target-B intent 被拒绝或等待。 |
| RA-CMD-003 | `runtime-agent/tests/blackboard/resource-lock.test.ts` | rejected ack 释放锁 | lock 后写 rejected ack | 资源重新可用。 |
| RA-SCH-001 | `runtime-agent/tests/runtime/tick-scheduler.test.ts` | 记录 overdue | handler 人为 sleep 超过 interval | scheduler stats 中 `overdueMs > 0`。 |
| RA-SCH-002 | `runtime-agent/tests/runtime/simulation-detector.test.ts` | adaptive hold-down | 事件出现后消失 | 未达到 hold-down ticks 前保持 active。 |

### 6.2 runtime-agent 集成测试

| ID | 文件建议 | 用例 | 步骤 | 断言 |
| --- | --- | --- | --- | --- |
| RA-INT-001 | `runtime-agent/tests/runtime/runtime-manager-blackboard.test.ts` | hybrid tick 通过 strategy 执行 | 注入可观测 strategy 或 executor，启动 hybrid session | strategy 被调用，`runtime-manager.ts` 不直接依赖 legacy fast builder。 |
| RA-INT-002 | 同上 | tick finalizer 写 command facts | mock dispatch 返回 APPLIED | blackboard 有 `command.intent`、`review.decision`、`command.ack`。 |
| RA-INT-003 | 同上 | slow patch 成功进入下一 tick | mock slow agent 产 patch，tick N+1 运行 | activePlanRevision 增加，fast executor 读取新 plan。 |
| RA-INT-004 | 同上 | stale slow patch 被拒绝 | slow agent 基于 tick N，快通道推进到 N+3 后完成 | patch rejected，activePlanRevision 不变。 |
| RA-INT-005 | 同上 | zombie target 回归 | tick 1 有 target，tick 2 target 消失，tick 3 运行 fast executor | tick 3 不再对消失 target 生成 intent。 |
| RA-INT-006 | `runtime-agent/tests/runtime/forest-fire-timeline-demo.test.ts` | 森林灭火兼容 | 运行现有 forest timeline 测试 | 仍产生 `EXECUTE_FIRE_SUPPRESSION`，并产生 command ack fact。 |
| RA-INT-007 | `runtime-agent/tests/runtime/hybrid-decision.test.ts` 或 executor 新测试 | 空袭兼容 | 两个目标两个 missile | 两条 strike intent 使用不同 asset，resource lock 生效。 |
| RA-INT-008 | `runtime-agent/tests/runtime/runtime-manager.test.ts` | tickHistory 热缓存 + journal | 运行 205 tick 或构造 finalize 205 次 | 热缓存按配置裁剪，journal 可读 tick 1。 |

### 6.3 gaeactor-cli 单元与契约测试

| ID | 文件建议 | 用例 | 步骤 | 断言 |
| --- | --- | --- | --- | --- |
| CLI-SCHEMA-001 | `gaeactor-cli/tests/contract/command-schema.test.ts` | 接受 `apply_mode=next_tick` | parse command envelope | schema 通过。 |
| CLI-SCHEMA-002 | 同上 | 接受 `scheduled_tick` 参数 | parse timing `{apply_mode:"scheduled_tick", scheduled_tick: 42}` | schema 通过，并要求 scheduled tick 合法。 |
| CLI-SCHEMA-003 | 同上 | 拒绝非法 apply_mode | parse `{apply_mode:"later"}` | schema fail。 |
| CLI-CAP-001 | `gaeactor-cli/tests/e2e/runtime-agent-interfaces.test.ts` | capability 暴露 scheduled tick 支持状态 | GET `/runtime/capabilities` | 返回 `supportsScheduledTickApply`。 |
| CLI-DISPATCH-001 | 同上 | v1 scheduled tick 降级可审计 | POST scheduled command 到 v1 adapter | result 包含 `timingGuarantee:"best_effort"` 或 rejected reason。 |
| CLI-DISPATCH-002 | 同上 | result timing 字段 | dispatch immediate command | result 有 `acceptedAt`，没有真实 applied tick 时 `engineTick` 为空或 best-effort。 |

### 6.4 端到端与回放测试

| ID | 场景 | 步骤 | 断言 |
| --- | --- | --- | --- |
| E2E-001 | 空袭 hybrid demo | 运行 air-strike demo 或 timeline fixture 3 tick | target -> plan -> intent -> ack 全链路可从 journal 查询。 |
| E2E-002 | 森林灭火 demo | 运行 forest-fire timeline 3 tick | fire detected 后写 goal/intent/ack facts，命令结果与现有测试一致。 |
| E2E-003 | 慢决策计划变更 | mock slow agent 在 tick 1 产 patch，tick 2 观察执行 | tick 2 fast executor 使用 plan revision 2。 |
| E2E-004 | Replay 一致性 | 用 journal 重放同一输入 | 输出 command intent 序列与原运行一致。 |

### 6.5 指挥室前端验收测试

| ID | 文件建议 | 用例 | 步骤 | 断言 |
| --- | --- | --- | --- | --- |
| UI-CC-001 | `runtime-agent/tests/api/http-routes.test.ts` | command center 包含三栏骨架 | GET 指挥室页面 HTML | HTML 包含 `zone-situation`、`zone-blackboard`、`zone-decision`，blackboard 不隐藏在 decision tab 内。 |
| UI-CC-002 | `runtime-agent/tests/api/http-routes.test.ts` | blackboard API 支持 region/filter | GET `/api/runtime/sessions/:recordSig/blackboard?region=platforms&limit=20` | 返回指定 region entries，包含 `globalVersion`、`entryCount`、`regions`。 |
| UI-CC-003 | `runtime-agent/tests/api/http-routes.test.ts` | blackboard 增量查询 | 连续写入 fact 后请求 `sinceRevision` | 只返回 revision 大于游标的条目，并返回当前 `globalVersion`。 |
| UI-CC-004 | `runtime-agent/tests/ui/command-center-page.test.ts` | entry formatter | 输入 `plan.revision`、`command.intent`、`command.ack` fixture | 页面摘要显示 plan revision、command id、ack status，不只输出原始 JSON。 |
| UI-CC-005 | `runtime-agent/tests/ui/command-center-page.test.ts` | API 失败降级 | mock blackboard fetch 抛错 | 面板显示 stale/degraded，并保留上一版 entries。 |
| UI-CC-006 | Playwright 或 Browser 手工验收 | 宽屏三栏可读 | 以 2560x1440 打开指挥室 | 三栏同时可见，无大面积空白，无浮层遮挡 tick/ack。 |
| UI-CC-007 | Playwright 或 Browser 手工验收 | 1440px 响应式 | 以 1440x900 打开指挥室 | 顶部工具栏不换行遮挡；三栏或 tab 布局无文字溢出。 |

## 7. 开发 Agent 执行顺序

推荐按串行主线推进，避免多个 Agent 同时改 `runtime-manager.ts` 和 schema 造成冲突。

| 顺序 | Agent 类型 | 任务包 | 交付物 |
| --- | --- | --- | --- |
| 1 | 开发 Agent A | Phase 0 + Phase 1 | blackboard core、ingest reducer、journal、对应单测。 |
| 2 | 开发 Agent B | Phase 2 | plan patch schema、plan reducer、slow patch 接入、单测/集成测试。 |
| 3 | 开发 Agent C | Phase 3 + Phase 4 | hybrid strategy 接入、executor frozen view、command fact、resource lock、command gate 策略化。 |
| 4 | 开发 Agent D | Phase 5 + Phase 6 | scheduler/history/replay、gaeactor-cli timing/capability contract。 |
| 5 | 前端 Agent | Phase 8 | 指挥室三栏信息架构、实时 blackboard 面板、tick marker 与页面验收测试。 |
| 6 | 测试 Agent | 全量回归 | runtime-agent/gaeactor-cli build/test，空袭与森林灭火 demo、指挥室页面回归，失败清单。 |
| 7 | 架构评审 Agent | 最终审查 | 验证 blackboard 是否成为事实闭环；检查硬编码、回放、确定性声明和页面是否真实呈现闭环。 |

## 8. Definition of Done

功能完成条件：

1. 当前活跃目标、阶段目标、active plan、resource lock、command intent、dispatch ack 都能从 blackboard frozen view 或 journal 查询。
2. 慢通道 patch 能改变 active plan，过期 patch 被拒绝。
3. 快通道不再直接依赖 snapshot 和 `buildHybridFastDecision()`；它依赖 frozen blackboard view + active plan。
4. 同一输入 journal 可重放出相同 command intent 序列。
5. 空袭和森林灭火现有行为不回退。
6. 控制面明确标注 v1 timing guarantee，不能把 HTTP accepted 当成严格 engine tick applied。
7. 指挥室页面能实时显示 blackboard version、region 汇总、关键 fact、plan revision、command intent 和 ack，且历史 tick 视图不混入 live 数据。

测试完成条件：

```bash
cd LaViC-Mono/runtime-agent
npm run build
npm test

cd ../gaeactor-cli
npm run build
npm test
```

若依赖未安装，先执行：

```bash
cd LaViC-Mono/runtime-agent && npm ci
cd ../gaeactor-cli && npm ci
```

回归重点：

1. `runtime-agent/tests/runtime/runtime-manager.test.ts`
2. `runtime-agent/tests/runtime/hybrid-decision.test.ts`
3. `runtime-agent/tests/runtime/forest-fire-timeline-demo.test.ts`
4. `gaeactor-cli/tests/e2e/runtime-agent-interfaces.test.ts`
5. `gaeactor-cli/tests/contract/command-schema.test.ts`
6. `runtime-agent/tests/api/http-routes.test.ts`
7. `runtime-agent/tests/ui/command-center-page.test.ts`

## 9. 风险与处理原则

| 风险 | 处理原则 |
| --- | --- |
| 一次性重构范围过大 | 先实现兼容外观，让旧测试继续通过；新 blackboard store 逐步替换旧 Map。 |
| slow patch 与现有 LLM proposal schema 冲突 | 第一版把 patch 放在 proposal artifact 中，待稳定后再提升为正式 proposal type。 |
| v1 引擎不能返回真实 applied tick | 不阻塞 blackboard 改造；在 capability 和 ack fact 中显式标注 best-effort。 |
| journal 写入影响 tick 延迟 | 第一版同步写临时可接受；后续可批量 flush，但不能牺牲事实完整性。 |
| 多场景 selector 设计过度 | 先覆盖空袭和森林灭火两个场景，避免提前设计泛化过深。 |
| 指挥室页面重新变成日志堆叠 | 以 blackboard fact 和 command lifecycle 为信息骨架；日志只能作为详情展开，不作为主视图。 |
| 宽屏看起来空、窄屏信息挤压 | 明确 2560/1440 两个验收视口；使用固定三栏比例、内容截断和响应式 tab，不依赖自然流式撑开。 |

## 10. 给开发 Agent 的硬性约束

1. 不要按 8 个缺陷分别打补丁；所有改动必须落到 blackboard fact、plan revision、frozen view、command feedback 这条主线。
2. 不要让 LLM slow agent 直接输出 engine command 作为最终执行依据；它只能输出 patch/proposal fact。
3. 不要在 executor 中维护长期资源占用状态；资源锁必须集中在 blackboard/resource-lock。
4. 不要把 v1 `APPLIED` 包装成严格确定性；没有 engine tick ack 就标注 best-effort。
5. 每个阶段必须先补最小测试，再改实现；测试名使用本文档中的 ID，便于审查追踪。
6. 指挥室页面不要把 blackboard 做成附属 tab；它必须是默认可见的一等面板，直接服务“事实源闭环”的可观察性。
