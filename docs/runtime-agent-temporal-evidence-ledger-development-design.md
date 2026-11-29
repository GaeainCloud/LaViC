# Runtime Agent 时序证据账本开发方案

## 1. 名称与定位

本能力正式命名为 **时序证据账本（Temporal Evidence Ledger）**。

“累计器”只表达计数，不足以覆盖来源绑定、目标绑定、时间窗口、重复证据去重、窗口失效和会话恢复。账本是 Runtime 的通用基础设施：它把离散世界事件登记为可审计的任务证据，并回答某条 TaskGoal 成功条件当前是“尚未成立”还是“已经成立”。

LLM 负责提出 TaskGoal 和声明证据规则，不负责根据提示词自行宣布持续观测成功。命令 ACK、执行器终态和业务任务成功是三个独立状态。

## 2. 当前问题

现有 outcome 判定主要检查单条反馈或终态反馈：

- 航点命令完成后，接近任务会提前成功，导致同一目标继续分配飞机；
- 首次探测、重复投递的同一事件或同一仿真帧可能被误认为持续观测；
- 事件只存在于滚动的 `recentEvents`，离开窗口后无法解释任务为什么成功；
- 执行器已经返回 terminal、但异步平台效果尚未出现在 snapshot 时，会被错误判为 `replan_required`；
- 规则如果写入森林火灾专用代码，后续想定无法复用。

## 3. 设计目标

1. 按 `taskGoalId + ruleId + sourceId + targetId` 建立独立证据账本。
2. 对事件类型、来源、目标、坐标、仿真 tick 和空间跳变进行确定性校验。
3. 支持最小有效事件数、最小不同 tick 数、最大断档 tick 数和最大位置跳变距离。
4. 只接纳任务生效边界之后的证据；默认边界为命令 ACK accepted。
5. 对反馈 ID 去重，防止滚动快照重复累计。
6. 将账本快照写入 Session Journal，并能从 journal 事件恢复。
7. 通过通用 `successCriteria.temporalEvidence` 声明规则，不引入场景名称或动作名称判断。
8. 让异步成功条件保持 `waiting`，不能因 transport terminal 提前进入 `replan_required`。

## 4. 声明式规则

TaskGoal 使用以下通用结构：

```yaml
successCriteria:
  temporalEvidence:
    ruleId: sustained-observation
    eventTypes: [target_detected, target_updated]
    sourceParam: observedBy
    targetParam: fireSourceId
    sourceFields: [sourceAgentId, detectedBy, sensorId]
    targetFields: [fireSourceId, canonicalTargetId, semanticId, targetId, entityId]
    after: command_accepted
    excludePreconditionEventIds: true
    locationRequired: true
    minValidEvents: 2
    minDistinctTicks: 2
    maxGapTicks: 3
    maxLocationJumpMeters: 300
```

字段语义：

- `sourceParam`、`targetParam`：从 `executorParams` 读取期望绑定，可使用点路径；
- `sourceFields`、`targetFields`：从事件中收集候选标识，任一候选与绑定值相等即匹配；
- `after`：`command_accepted` 或 `goal_created`；
- `excludePreconditionEventIds`：排除 TaskGoal 前置条件中的触发事件，默认开启；
- `minValidEvents`：去重后的最小有效事件数；
- `minDistinctTicks`：最小不同仿真 tick 数，避免同帧多事件冒充持续观测；
- `maxGapTicks`：连续窗口允许的最大 Runtime tick 断档；
- `locationRequired`：要求事件携带非 Null Island 的合法经纬度；
- `maxLocationJumpMeters`：超过合理空间跳变时重置当前窗口。

解析器可兼容早期草案字段 `eventEvidence`，但新配置统一写 `temporalEvidence`。

## 5. 数据模型

账本状态至少记录：

- 账本键、TaskGoal、规则、来源和目标；
- `collecting` / `satisfied` 状态；
- 有效事件数、不同证据 tick；
- 首次/末次证据 tick 和末次 Runtime 接收 tick；
- 证据引用列表和已处理反馈 ID；
- 最后有效位置、窗口重置次数、最近重置原因；
- 更新时间和版本。

账本只保留有界证据引用和去重集合，防止长会话无界增长。

## 6. 判定流程

每个 active TaskGoal outcome 周期执行：

1. 解析 `temporalEvidence`，解析失败时保持 pending 并给出可审计原因；
2. 解析来源/目标绑定和生效边界；
3. 若已超过连续性断档，先重置当前窗口；
4. 按接收顺序检查尚未处理的反馈；
5. 校验事件类型、来源、目标和位置；
6. 检测时间倒退、断档与位置异常跳变，必要时重置窗口；
7. 登记反馈 ID、证据 tick、位置和证据引用；
8. 同时满足事件数与不同 tick 数后置为 `satisfied`；
9. 状态有变化时追加 `temporal_evidence.updated` journal 事件；
10. outcome evaluator 只有看到 `satisfied` 才允许 TaskGoal 成功。

明确不采用以下信号替代业务证据：TaskGoal create、command accepted、动作 completed、平台距离接近、其他来源对同一目标的观测。

## 7. Outcome 与异步效果

`temporalEvidence` 和 `requiredPlatformEffects` 都属于异步成功条件。执行器 terminal 只代表命令生命周期结束：

- 条件已成立：`succeeded`；
- 条件尚未成立且未超时：`waiting`；
- 明确失败反馈：`failed`；
- 等待超时：`manual_required`。

普通的同步事件条件仍保留 terminal mismatch -> `replan_required` 行为，避免扩大兼容性变化。

## 8. 森林火灾接入

- UAV 观测 TaskGoal：同一 UAV、同一火源，至少两个有效事件、两个不同仿真 tick；坐标必须有效且位置连续。
- 灭火飞机接近 TaskGoal：命令完成后仍保持等待；只有该任务绑定的灭火飞机自身产生同一火源的有效回波才成功。
- 投弹 TaskGoal：继续使用动作完成 + 载荷已脱离的平台效果；终态反馈到达而平台状态尚未刷新时继续等待。

这三条都通过 YAML/TaskGoal successCriteria 表达，账本实现中不出现森林火灾实体类型或动作名称。

## 9. 交付范围

- 新增通用账本、规则解析和恢复接口；
- 接入 active TaskGoal feedback/outcome 主循环；
- 新增 journal 事件类型；
- 更新森林火灾声明式规则和 agent 输出示例；
- 增加单元、集成、反例和 journal 恢复测试；
- 更新现有 TaskGoal 质量优化修改记录。
