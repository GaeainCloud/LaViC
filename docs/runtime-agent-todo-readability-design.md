# runtime-agent Todo 可读性与执行诊断展示设计

适用范围：runtime-agent Todo / TaskGoal 投影 / Command Center 任务目标面板
版本：v0.1
日期：2026-08-01

## 1. 背景

当前 Command Center 的“任务目标 Todo”面板已经能够展示 Todo、TaskGoal、执行器和最终执行指令，但展示层仍大量直接读取原始字段：

- 标题直接使用 `title`、`objective`、`goalId` 或 `todoId`，容易出现长 ID 或技术语义。
- `pending`、`busy`、`warning`、`error` 混合了生命周期状态、视觉严重度和调度原因。
- 目标、执行器、动作、依赖、最终下发指令、执行反馈都存在，但缺少统一摘要。
- 详情抽屉包含原始 JSON，但缺少用于排障的结构化解释。

这导致用户在分析“为什么某个 Todo 是 warning”“为什么绑定到这个执行器”“到底发给控制面的参数是什么”时，需要直接读原始 JSON 和日志。

## 2. 设计目标

1. Todo 面板默认显示人可读的任务、目标、执行器、动作和执行进展。
2. 保留原始 `TodoItem`、`TaskGoal`、mapping、command ledger 字段，兼容现有 API 与调试能力。
3. 展示归一化逻辑放在 runtime 层，前端只负责渲染展示模型。
4. 不在通用 runtime 代码中硬编码 LaViC 火源、无人机、灭火飞机或实例 ID。
5. 业务显示增强只能来自 scenario/domain profile、executor display catalog 或通用字段提取。
6. warning 必须显示明确原因，例如执行器占用、依赖未完成、参数缺失或控制面拒绝。
7. 最终发送给控制面的执行指令必须继续能在 Todo 详情中看到。

## 3. 非目标

1. 不改变 TodoScheduler 的执行策略。
2. 不改变 TaskGoal 状态机。
3. 不引入新的持久化服务。
4. 不为了展示可读性修改 agent 决策策略。
5. 不把森林防火流程写成 runtime-agent 通用代码分支。

## 4. 总体方案

新增 runtime 层展示模型：

```text
TodoItem / TaskGoal / ExecutorMapping / ExecutorDisplay / RuntimeSnapshot / CommandLedger
  -> normalizeTodoDisplay()
  -> TodoDisplayModel[]
  -> API todoOutput.displayItems / slowDecisionOutput.todoDisplay
  -> Command Center 渲染
```

旧数据保持不变：

- `todoOutput.items`
- `todoOutput.activeItems`
- `todoMappings`
- `taskGoalRuntime.taskGoals`
- `taskGoalRuntime.commandLedger`

新增数据只作为展示投影，不作为执行事实来源。

## 5. 数据契约

### 5.1 TodoDisplayModel

```ts
type TodoDisplayStatus =
  | "pending"
  | "waiting"
  | "running"
  | "completed"
  | "blocked"
  | "cancelled"
  | "failed";

type TodoDisplayModel = {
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
```

### 5.2 API 输出

`GET /api/runtime/sessions/:recordSig/todos`：

```ts
{
  ...TodoSummary,
  displayItems: TodoDisplayModel[]
}
```

`GET /api/runtime/sessions/:recordSig/slow-decision`：

```ts
{
  ...
  todoOutput: {
    ...TodoSummary,
    displayItems: TodoDisplayModel[]
  },
  todoDisplay: {
    items: TodoDisplayModel[],
    counts: Record<TodoDisplayStatus, number>
  }
}
```

## 6. 通用字段提取规则

### 6.1 目标对象

目标 ID 按以下顺序提取：

1. scenario/domain 配置中的 `todo.targetIdParamKeys`。
2. 通用字段：`targetId`、`target_id`、`target`、`objectId`、`entityId`。
3. TaskGoal dispatch/command ledger 的 `targetRefs`。
4. 无法识别时显示“目标待定”。

目标名称按以下顺序提取：

1. snapshot 中匹配目标的 `targetName`、`label`、`agentName`、`name`。
2. domain/executor display 提供的 label。
3. 短 ID fallback。

### 6.2 执行器

执行器标签按以下顺序提取：

1. `ExecutorDisplayModel.title`。
2. `runtimeBinding.instanceLabel + actionName/actionKeyword`。
3. executor ID 短 ID。
4. 无执行器时显示“未绑定执行器”。

### 6.3 动作

动作标签按以下顺序提取：

1. `ExecutorDisplayModel.actionLabel`。
2. `runtimeBinding.actionName`。
3. `runtimeBinding.actionKeyword`。
4. `executorParams.action` / `executorParams.actionKeyword`。
5. `goalId` / `taskGoalId` prettify fallback。

### 6.4 状态与原因

状态展示分为生命周期状态和视觉严重度。展示模型使用生命周期状态，前端再映射颜色。

| 原始状态 | 展示状态 | 展示含义 |
| --- | --- | --- |
| `pending` | `pending` | 已生成，尚未满足触发条件或尚未调度 |
| `assigned` / `in_progress` | `running` | 已分配或正在执行 |
| `completed` / `succeeded` | `completed` | 执行完成 |
| `blocked` / `replan_required` / `escalated` | `blocked` | 被调度或规则阻塞，需要查看原因 |
| `cancelled` | `cancelled` | 上层目标取消 |
| `failed` | `failed` | 执行失败或平台拒绝 |
| `waiting_engine_ack` / `waiting_engine_feedback` | `waiting` | 命令已进入平台链路，等待反馈 |

`statusReason` 优先级：

1. `blockedReason`
2. `failureReason`
3. command ledger outcome reason
4. command ack errors
5. 未完成依赖摘要
6. last command / dispatch status
7. 状态默认说明

## 7. 前端展示

### 7.1 Todo 卡片

默认卡片分为三行：

```text
[状态] 可读任务标题
目标 <targetLabel> · 执行器 <executorLabel> · 动作 <actionLabel> · T<tick>
当前进展或阻塞原因
```

标题不再直接显示长 ID。长 ID 放入详情抽屉。

### 7.2 详情抽屉

详情抽屉固定展示：

- 状态与原因
- Todo ID / TaskGoal ID
- 目标 ID / 目标位置
- 执行器 ID / 执行器实体
- 动作 key / 动作标签
- 依赖完成情况
- 最近命令 ID
- 最终执行指令预览
- 原始 JSON

### 7.3 状态颜色

前端视觉映射：

| 展示状态 | 视觉状态 |
| --- | --- |
| `pending` | pending |
| `waiting` | warning 或 pending，视具体原因 |
| `running` | busy |
| `completed` | success |
| `blocked` | warning |
| `cancelled` | error |
| `failed` | error |

## 8. 测试策略

新增或扩展测试：

1. `todo-display.test.ts`
   - pending Todo 生成可读目标、执行器、动作。
   - blocked Todo 展示具体 `blockedReason`。
   - TaskGoal waiting 状态展示 last command 和 waiting feedback。
   - 无 domain profile 时使用通用 fallback。
2. `http-routes-todos.test.ts`
   - `/todos` 输出 `displayItems`，并保留旧 `items`。
3. `command-center-page.test.ts`
   - 页面脚本仍可解析。
   - 页面使用 `displayItems` 作为优先展示数据。
   - 详情包含“状态原因”“最终执行指令”。

## 9. 风险与边界

- 展示模型不是事实来源，不能被 TodoScheduler 或 agent 决策消费。
- `displayItems` 生成失败时不能影响旧 API，应 fallback 到旧前端格式化逻辑。
- domain catalog 只能增强 label，不能决定 Todo 是否可执行。
- 对于未知业务域，展示必须退化为通用 ID + action key + 参数摘要，而不是空白。

## 10. 2026-08-06 两轮运行诊断结论

本节记录 2026-08-06 两轮 `runtime-agent` 实际运行中的 TODO/TaskGoal 生成与执行问题。范围仅为诊断与后续优化设计，不在本节直接改变实现。

### 10.1 日志范围

分析来源：

- `/tmp/runtime-agent.audit.ndjson`
- `/tmp/runtime-agent.llm-debug.ndjson`

运行窗口：

- 第一轮：`2026-08-06T07:54:00Z` - `2026-08-06T08:00:00Z`
- 第二轮：`2026-08-06T08:14:00Z` - `2026-08-06T08:20:00Z`

第二轮关键事实：

- OODA dispatch 只出现 3 次：
  - tick 7：`setAircraftSpeedHeadingHeight`，`233169447719174196 -> fire-source-001`，dispatch `accepted`
  - tick 13：`setAircraftSpeedHeadingHeight`，`233169447719174198 -> fire-source-002`，dispatch `accepted`
  - tick 20：`NewHeading`，`233169447719174205 -> fire-source-001`，dispatch `accepted`
- 第二轮没有出现任何 `releaseFireSuppressionBomb` dispatch。
- `release-payload-233169447719174203-for-fire-source-001` 在 `08:17:41Z` 被创建，在 `08:18:15Z` 被更新，但后续 prompt 中仍停留在 TaskGoal `assigned` / TODO `pending`。
- `233169447719174203` 灭火弹在末帧仍与 `233169447719174196` 灭火飞机同位置移动，符合“投弹未实际发生”的表现。

### 10.2 TODO 何时能标记 success

当前链路中，用户看到的成功不是“控制面接口返回了 accepted”本身，而是 TODO/TaskGoal 状态被推进到完成态：

- `TodoScheduler.#executeTodo()` 下发命令成功后只把 TODO 保持为 `in_progress`，并记录 `lastCommandIds`。
- `TodoScheduler.#refreshInProgressTodos()` 后续读取 snapshot 中的 `commandAcks`：
  - 如果所有 `lastCommandIds` 都能匹配到 accepted 类状态，则普通 TODO 可标记为 `completed`。
  - accepted 类状态包括 `accepted`、`applied`、`ok`、`success`、`succeeded`、`completed`。
  - 如果任一 ack 是 `rejected`、`failed`、`error`，TODO 会变成 `blocked`。
- 对 `NewHeading` / `NewHeadings` / `PolygonHeadings`，仅有 accepted ack 不够，还必须满足世界态势完成条件：
  - TODO 能解析出 `targetId` 和目标位置。
  - 执行平台/观测者位置进入完成半径，默认来自 `observationRadiusMeters` / `completionRadiusMeters` / 场景默认值，否则 500 米。
  - `recentEvents` 中出现匹配该目标、匹配该观测者、且事件位置在半径内的 `target_updated` / `target_detected` / `fire_source_updated` / `fire_source_detected` 等观测事件。
- 对 `setAircraftSpeedHeadingHeight`，也不是 ack 即完成，而是要求飞机当前位置进入目标位置完成半径。
- TaskGoal 层把 TODO `completed` 映射为 TaskGoal `succeeded`；把 TODO `blocked` 映射为 TaskGoal `failed`。
- 前端当前把 TaskGoal `cancelled` / `failed` 映射为 error，把 TODO `cancelled` 也映射为 error。

因此，控制面接受动作只能证明“命令已被接收”，不能单独证明 TODO success。TODO success 需要 ack 证据加上动作类型对应的世界态势证据。

### 10.3 现象一：执行航点 TODO 显示 error，但引擎已响应

结论：这不是 `NewHeading` 动作下发失败，而是 TaskGoal 被取消后在展示层呈现为 error。

证据：

- 第二轮 tick 20 下发 `rt_233169447719174205_NewHeading_fire-source-001_20`，dispatch result 为 `accepted`。
- 后续 agent prompt 中已经能看到该 command ack：
  - `commandId=rt_233169447719174205_NewHeading_fire-source-001_20`
  - `status=accepted`
  - `action=NewHeading`
  - `agentId=233169447719174205`
  - `targetId=fire-source-001`
- 同一时间段 `observe-fire-233169447719174205-fire-source-001` 被 agent 多次基于 `target_removed` 理由取消，最终 TaskGoal state 为 `cancelled`。
- Command Center 当前把 `cancelled` 归入 error 视觉状态，所以用户看到“执行航点 error”。

问题本质：

- 事件流中同时存在稳定的 `target_updated` 和短暂/噪声式 `target_removed` 或无效位置事件。
- agent 当前对 `target_removed` 的取消动作过于激进，可能在 `NewHeading` 已 accepted 且后续仍有稳定观测更新时，把观测 TaskGoal 取消。
- 展示层没有区分“上层取消”与“平台执行失败”，导致 `cancelled` 被用户理解为动作失败。

后续优化方向：

- 对火源移除事件增加稳定性判定：单次 `target_removed` 不应直接取消已经 accepted 或 executing 的观测 TaskGoal。
- 取消观测任务应要求连续 N 帧目标不存在，或 `target_removed` 后没有新的有效 `target_updated`。
- 对已经 accepted 的 `NewHeading`，如果 UAV 在观测半径内且持续产生 `target_updated`，应优先推进为完成/持续观测成立，而不是被后续噪声移除事件取消。
- 展示层应把 `cancelled` 明确显示为“已取消”，并在摘要里给出取消原因，避免与执行失败混淆。

### 10.4 现象二：投放灭火弹 busy 后仍挂载在飞机上

结论：第二轮没有实际下发 `releaseFireSuppressionBomb`，所以灭火弹仍挂载在飞机上是预期结果。当前卡点在 TaskGoal 派生 TODO 的依赖 ID 映射。

证据：

- 第二轮日志没有任何 `releaseFireSuppressionBomb` dispatch。
- `release-payload-233169447719174203-for-fire-source-001` 被创建和更新，但后续一直是：
  - TaskGoal state：`assigned`
  - Session Memory active TODO state：`pending`
- 末帧世界状态中：
  - `233169447719174196` 灭火飞机位置约为 `120.022866,30.819664,900`
  - `233169447719174203` 灭火弹位置相同
  - 说明 payload 仍跟随飞机移动，没有释放轨迹。

根因：

- TaskGoal Runtime 判断 TaskGoal 依赖时使用 TaskGoal id：`position-aircraft-233169447719174196-for-fire-source-001`。
- TaskGoal 派生 TODO 时，TODO id 被生成为 `taskgoal_<sanitized taskGoalId>`。
- `#todoFromTaskGoal()` 目前保留原始 `goal.dependsOn`，没有转换成对应派生 TODO id。
- `TodoScheduler.#dependenciesComplete()` 再次检查 TODO 依赖时，用 `todo.dependsOn` 里的 id 去 TODO region 中按 `todoId` 查找，要求依赖 TODO state 为 `completed`。
- 因为 release TODO 的 `dependsOn` 是原始 TaskGoal id，而前序 TODO id 是 `taskgoal_position-aircraft-...`，二者不匹配，release TODO 一直 pending，无法进入执行。

后续优化方向：

- TaskGoal 派生 TODO 时，将 `dependsOn` 从 TaskGoal id 规范化为派生 TODO id；或让 `#dependenciesComplete()` 同时支持按 `todoId` 和 `goalId` 匹配。
- 在 Session Memory / displayItems 中增加 pending 原因，例如 `waiting_dependency:<id>`，避免用户只看到 busy。
- release TODO 下发后还需要补充成功判定：不能只依赖 accepted ack，应验证灭火弹与载机分离、命中/投放事件、或火源状态变化。
- 对 `releaseFireSuppressionBomb` 增加专门的完成条件和超时诊断：accepted 但 payload 仍与 carrier 同位置超过 N tick，应显示“投放未生效/仍挂载”，而不是泛化 busy。

### 10.5 开发顺序建议

后续开发建议按以下顺序推进，每步完成后重新跑 `runtime-agent` 并记录日志结论：

1. 修复 TaskGoal -> TODO 依赖 ID 映射，确保 release TODO 能从 `pending` 进入执行。
2. 给 TODO 展示模型补充 `pendingReason` / `waitingDependencyIds`，把 busy 拆成“等待依赖”“等待触发”“已下发等待反馈”。
3. 对 `target_removed` 增加防抖和稳定性规则，避免取消已 accepted 且仍有稳定 `target_updated` 的观测任务。
4. 为 `releaseFireSuppressionBomb` 增加平台效果验证：payload 分离、目标事件、火源状态变化三者至少满足一种，才标记 success。
5. 在日志中追加 TODO 状态转换审计，包含 `todoId`、`goalId`、`from/to`、`reason`、`lastCommandIds`、`dependencyResolution`，便于后续持续观测。

## 11. 2026-08-06 基础稳定性修复记录

本轮先修执行稳定性问题，不继续调整 cache。目标是让“该执行的 TODO 能执行”“未执行的 TODO 能说清楚原因”“执行中的 TODO 不被单个噪声事件误取消”“投弹不能只靠 ack 假完成”。

### 11.1 本轮开发范围

必须修复：

1. TaskGoal 派生 TODO 时规范化依赖 ID。
   - TaskGoal 图内部继续使用原始 `taskGoalId`。
   - 派生 TODO 的 `todoId` 仍保持 `taskgoal_<sanitized taskGoalId>`。
   - 派生 TODO 的 `dependsOn` 写入对应的派生 TODO id。
   - 原始 TaskGoal 依赖保留到 `metadata.taskGoalDependsOn`，便于日志排查。
2. TODO scheduler 的依赖检查同时支持 `todoId` 和 `goalId`。
   - 这样历史/手工 TODO 即使仍携带原始 TaskGoal id，也不会被永久卡住。
   - 如果依赖未完成，写入 `pendingReason` 和 `waitingDependencyIds`。
3. `target_removed` 取消保护。
   - 对观察类 TaskGoal，若已有对应 TODO 正在执行或已有 command ack，且最近事件中仍有同目标的有效 `target_updated/target_detected/fire_source_updated`，则拒绝将 TaskGoal 取消。
   - 该保护只拦截明显噪声式取消，不改变正常 completed/failed 流程。
4. `releaseFireSuppressionBomb` 完成判定。
   - 投弹动作 accepted 后进入世界状态验收。
   - 若 payload 仍有父载机关系，且 payload 与 carrier 位置重合，则继续等待。
   - 满足以下任一条件才完成：payload 脱离载机、出现命中/投放/抑制类事件、或目标火源消失/标记为扑灭。

暂不处理：

- 不修改 prompt cache 分段策略。
- 不重写 agent 决策 prompt。
- 不调整执行器排序/序号字段。
- 不做 UI 大改，只保证返回数据中有可展示的 pending 诊断。

### 11.2 验收标准

1. release TaskGoal 依赖已完成时，release TODO 不再因为 `taskGoalId` / `todoId` 不一致而停在 `pending`。
2. release TODO 依赖未完成时，TODO 上能看到 `pendingReason=waiting_dependency` 及具体 `waitingDependencyIds`。
3. 单次 `target_removed` 不能取消已有执行闭环证据的观察 TaskGoal。
4. 投弹命令 accepted 但弹体仍挂载时，TODO 继续保持 `in_progress`；只有观测到平台效果后才进入 `completed`。

## 12. 2026-08-06 第三轮 TaskGoal 执行稳定性诊断

本节记录第三轮日志分析结论，作为后续持续优化链路的输入。范围仍然先修执行稳定性，不调整 prompt cache 策略。

### 12.1 日志范围

分析来源：

- `/tmp/runtime-agent.audit.ndjson`
- `/tmp/runtime-agent.llm-debug.ndjson`

运行窗口：

- `2026-08-06T09:41:16Z` - `2026-08-06T09:47:07Z`
- tick 范围：`1` - `88`

关键事实：

- OODA trace 共 92 条，其中 `completed=4`、`idle=88`。
- TaskGoal agent loop 事件共 257 条，其中 `semantic_deduped=116`、`coalesced=102`、`pending_started=24`、`pending_debounced=15`。
- LLM TaskGoal 响应共 50 次，其中 26 次产生 patch，24 次为 no-op。
- 实际 dispatch 共 4 条，全部 `accepted`：
  - tick 8：`233169447719174196 setAircraftSpeedHeadingHeight -> fire-source-002`
  - tick 15：`233169447719174202 NewHeading -> fire-source-002`
  - tick 23：`233169447719174198 setAircraftSpeedHeadingHeight -> fire-source-001`
  - tick 80：`233169447719174205 NewHeading -> fire-source-001`
- 本轮没有观察到 `releaseFireSuppressionBomb` dispatch。

### 12.2 TaskGoal 推进情况

本轮进入 `Current TaskGoals` 的核心目标：

- `position-aircraft-233169447719174196-for-fire-source-002`
  - state：`executing`
  - 对应 dispatch 已 accepted。
  - 飞机最近距离 `fire-source-002` 约 900 米，未进入投放完成半径。
- `observe-fire-233169447719174202-fire-source-002`
  - state：`executing`
  - 对应 dispatch 已 accepted。
  - UAV 与火源距离约 314 米，且持续产生有效 `target_updated`，稳定观测成立。
- `position-aircraft-233169447719174198-for-fire-source-001`
  - state：`executing`
  - 对应 dispatch 已 accepted。
  - 飞机最近距离 `fire-source-001` 约 250.7 米，recentEvents 中还有该飞机自身对同一火源的近距离 `target_updated`，最新距离约 278.5 米。
- `release-payload-233169447719174207-for-fire-source-001`
  - state：`validated`
  - dependsOn：`position-aircraft-233169447719174198-for-fire-source-001`
  - 因前序接近任务未 `succeeded`，release 没有进入实际下发。

因此，本轮不是控制面拒绝命令，而是 TaskGoal/TODO 没能把“已 accepted + 世界状态满足”的证据稳定推进到成功态。

### 12.3 新增根因一：LLM update 旧格式没有落图

本轮 LLM 多次输出如下旧格式 update：

```json
{
  "op": "update",
  "taskGoalId": "position-aircraft-233169447719174198-for-fire-source-001",
  "executorId": "runtime-action:...",
  "executorParams": { "...": "..." },
  "priority": 50
}
```

但正式 TaskGoalPatch schema 要求：

```json
{
  "op": "update",
  "taskGoalId": "...",
  "expectedRevision": 3,
  "changes": {
    "executorParams": { "...": "..." }
  }
}
```

当前 `AgentLoopRunner` 只会对 create 类 legacy 输出做兜底转换，对 `op=update` / `op=cancel` 直接返回 invalid。因此这些 update 很可能没有提交到 TaskGoal graph。日志表现也吻合：LLM 多次输出 update，但后续 `Current TaskGoals` 中对应 goal 的 `rev` / `updatedAtTick` 没有变化。

修复要求：

- 对旧格式 update 做兼容转换。
- `expectedRevision` 优先取 LLM 显式字段；没有时从 `visibleTaskGoals` 中读取当前 revision。
- 顶层 `objective`、`executorId`、`executorParams`、`preconditions`、`successCriteria`、`dependsOn`、`priority`、`trigger` 转入 `changes`。
- 不支持的顶层 `state` 暂不进入 `changes`，避免绕过 TaskGoal 状态机。

### 12.4 新增根因二：规划型 TaskGoal 被 executor action 校验挡住

`fire-suppression-planner` 反复创建：

```text
plan-suppression-for-fire-source-002
executorId=target-binding-executor
executorParams.action=planSuppression
```

但该 goal 没有出现在后续 `Current TaskGoals` 中。结合代码规则，最可能原因是 `target-binding-executor` / `action-dispatcher` 这类规划/协调 executor 的 `engineAction` 为 `unknown`，validator 仍按具体 runtime action 校验 `executorParams.action`，从而触发 action mismatch。

修复要求：

- 保留对具体 runtime action executor 的严格校验。
- 对 `resourceBindingPolicy=none` 且 `engineAction=unknown` 的规划/协调 executor，允许 `planSuppression` 这类非 runtime action 作为逻辑动作。
- 仍禁止把带 `aircraftId` / `payloadId` 等具体 actor 参数的投弹或飞行动作挂到 generic executor 上。

### 12.5 新增根因三：ack 证据与世界状态证据生命周期不一致

`TodoScheduler` 当前对需要世界状态完成的动作要求：

- `lastCommandIds` 在当前 snapshot 的 `commandAcks` 中仍可匹配 accepted；
- 同一轮再满足动作对应的世界状态条件。

实际运行中，`commandAcks` 在 prompt 和 trace 中只保留有限窗口。后续世界状态满足时，旧 ack 可能已经不在当前 snapshot 中，导致 TODO 永远无法完成。

修复要求：

- TODO 一旦观察到 `lastCommandIds` 全部 accepted，应把该证据写入 TODO metadata。
- 后续完成判定使用“当前 snapshot ack 或已持久化 accepted evidence”。
- rejected / failed / error 仍必须优先阻塞，不能被历史 accepted 覆盖。

### 12.6 新增根因四：接近完成语义过窄

`position-aircraft-233169447719174198-for-fire-source-001` 在世界状态里已经出现：

- aircraft / payload 距火源约 278.5 米；
- recentEvents sourceAgentId 为该 aircraft；
- targetId / fireSourceId 指向同一火源；
- command ack 仍为 accepted。

LLM 据此创建了 release TaskGoal。但 scheduler 仍仅按 `dropRadiusMeters` 计算飞机当前位置是否进入半径。由于该接近任务的 `dropRadiusMeters` 多次为 50 米，前序接近任务没有成功，release 因依赖未满足而停在 `validated`。

修复要求：

- `setAircraftSpeedHeadingHeight` 的完成证据仍以距离为主。
- 同时允许“同一 actor / payload 对同一 target 的近距离有效观测事件”作为接近完成证据。
- 该事件距离必须落在 `approachRadiusMeters` / `completionRadiusMeters` / 场景默认半径内；不应直接复用更严格的 `dropRadiusMeters` 作为接近完成唯一半径。

### 12.7 本轮开发顺序

1. 补齐 legacy update 兼容，确保 LLM 后续 update 能落图。
2. 放宽规划型 generic executor 的逻辑动作校验，同时保留具体 actor 保护。
3. 持久化 accepted command evidence，避免 ack 窗口过期导致 TODO 永远无法 success。
4. 扩展接近任务完成判定，纳入同一 actor / payload 的近距离观测事件。
5. 补充目标单测，覆盖上述四类基础问题。
