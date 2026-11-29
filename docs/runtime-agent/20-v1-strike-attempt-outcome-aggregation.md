# V1 打击尝试归因与 TaskGoal 状态聚合修复设计

## 1. 问题背景

V1 主链路中，TaskGoal 表达任务意图，例如“毁伤 ECS 节点”；下发到 LaViC 的 Command 表达一次具体执行，例如“由 FT-7 747 打击 ECS 762”。两者原先近似一对一处理，运行时只按事件目标 ID 与 TaskGoal 预期目标 ID 关联反馈。

这会产生三个问题：

1. 武器命中其他目标时，实际目标 ID 与预期目标 ID 不同，毁伤事件无法挂回原命令。
2. 发射动作完成后没有命中目标时，缺少“本次尝试已经结束但任务仍未完成”的独立结果。
3. 同一 TaskGoal 存在多条并发打击命令时，任意一条命令失败都可能过早把整个 TaskGoal 改为失败或重新规划。

本修复只覆盖 V1 接入模式，不引入 V2 路径。

## 2. 设计目标

1. TaskGoal 始终表达目标效果，不等同于单次命令。
2. 每条 Command 形成独立 StrikeAttempt，并保留预期目标、执行武器、实际受效目标和终止证据。
3. 使用引擎明确回传的 `effectSourceAgentId` 进行因果归属，不根据距离或轨迹推测命中。
4. 命中其他目标不能满足原 TaskGoal，但必须立即形成偏靶结果并触发重新规划条件。
5. 并发攻击中，只要仍有一条有效 Attempt 在执行，TaskGoal 就保持执行状态。
6. 只有预期目标达到结构化成功判据，TaskGoal 才能成功。
7. 所有状态计算必须幂等，重复事件不能重复改变 Attempt 或 TaskGoal。

## 3. 事件契约

物理毁伤事件应至少包含：

```json
{
  "type": "target_destroyed",
  "targetId": "actual-target-id",
  "effectState": "destroyed",
  "effectReason": "physical_hit",
  "effectSourceAgentId": "weapon-instance-id"
}
```

字段语义：

- `targetId`：实际受效目标，不得填写任务原定目标来掩盖偏靶。
- `sourceAgentId`：观测到该事件的本方传感器，只决定事件对哪个阵营可见。
- `effectSourceAgentId`：造成效果的武器或平台，是 Command 归因的主要关联键。
- `effectCommandId`：推荐的增强字段。引擎能够保留命令关联时，应直接回传该字段。

物理命中事件缺少 `effectSourceAgentId` 时，只能作为世界状态变化，不能归因成某条命令的偏靶。

## 4. StrikeAttempt 数据模型

CommandLedgerEntry 在原有 `targetRefs` 和 `resourceIds` 基础上增加：

```text
actualTargetRefs       实际受效目标
effectSourceAgentIds   引擎回传的效果来源
attemptResult          本次尝试结果
terminalFeedbackId     终止事件
terminalAtTick         终止时刻
```

`attemptResult` 取值：

| 值 | 含义 |
|---|---|
| `pending` | 已规划或仍在执行，尚无终止证据 |
| `hit_expected` | 本命令执行资源命中预期目标 |
| `objective_satisfied_external` | 预期目标已达到效果，但来源不是本命令资源 |
| `off_target` | 本命令执行资源影响了其他目标 |
| `miss` | 引擎明确报告未命中 |
| `lost` | 武器失效、被毁、回收或耗尽 |
| `timeout` | 等待执行效果超时 |
| `failed` | 命令执行失败 |
| `cancelled` | 尝试被取消 |

## 5. 反馈关联顺序

反馈与 Command 的关联按以下顺序进行：

1. `commandId` 或 `effectCommandId` 精确匹配。
2. `effectSourceAgentId` 与 `CommandLedgerEntry.resourceIds` 匹配。
3. 没有因果来源时，才使用事件目标与 `targetRefs` 匹配预期目标效果。

一旦事件带有明确 `effectSourceAgentId`，不得再用相同目标 ID 把它同时归到其他并发武器命令。

资源 ID 比较时统一处理 `agent:<id>`、`exec.agent.<id>.<action>`、`runtime-action:<id>:<action>` 与裸实例 ID。

## 6. Attempt 判定

### 6.1 命中预期目标

```text
effectSourceAgentId 属于 command.resourceIds
且 actualTargetId 属于 command.targetRefs
且 effectState 满足 TaskGoal.acceptedTargetEffects
```

结果为 `hit_expected`，该 Command 成功。

### 6.2 命中其他目标

```text
effectSourceAgentId 属于 command.resourceIds
且 actualTargetId 不属于 command.targetRefs
且事件是明确的终止目标效果
```

结果为 `off_target`。Command 进入 `replan_required`；实际目标毁伤仍保留在世界状态中，原预期目标保持未完成。

### 6.3 没有命中

只在存在明确终止证据时判定：

- `weapon_missed` / `strike_missed`；
- `weapon_lost` / `weapon_destroyed` / `weapon_recycled`；
- 武器终态且目标效果等待超时。

发射 ACK、发射动作完成或暂时没有毁伤事件，都不等于未命中。武器仍可能继续飞行时 Attempt 保持 `pending`。

## 7. TaskGoal 聚合规则

同一 TaskGoal 下可以有多个 Attempt。聚合优先级如下：

1. 任一 Attempt 以有效证据满足目标效果：TaskGoal `succeeded`。
2. 没有成功，但仍有非终态 Attempt：TaskGoal 保持 `waiting_engine_feedback` 或执行中。
3. 全部 Attempt 终止，至少一个要求重新规划：TaskGoal `replan_required`。
4. 全部 Attempt 终止且没有可重新规划结果：TaskGoal `failed`。
5. 明确配置人工处理时，全部 Attempt 终止后才进入 `manual_required`。

单条偏靶、未命中或命令失败不能覆盖仍在执行的并发 Attempt。

TaskGoal 成功后仍在飞行的武器继续保留在命令台账中接收终态事件。若引擎支持撤销，可另行下发终止命令；不能撤销时，不得删除其后续偏靶或附带毁伤记录。

## 8. 页面展示

原指挥室 TaskGoal 卡片增加：

- 总尝试数；
- 当前在途/活动尝试数；
- 偏靶尝试数；
- 最近实际受效目标；
- 最近 Attempt 结果。

偏靶时明确显示“预期目标”和“实际受效目标”，避免只显示笼统的执行失败。

## 9. 本轮实现范围

1. CommandLedger 保存 Attempt 归因和终止字段。
2. RuntimeManager 支持按 `effectSourceAgentId` 和 `effectCommandId` 关联反馈。
3. PlatformOutcomeEvaluator 将偏靶、明确未命中和武器丢失转换为重新规划结果。
4. TaskGoal 使用全部 Command 聚合状态，不再由单个失败命令直接覆盖。
5. 阵营投影保留命令与效果来源字段。
6. legacy 指挥室展示 Attempt 汇总和实际目标。
7. 增加单元测试覆盖偏靶归因、并发聚合和来源隔离。
8. 世界快照保留的 `terminal_effect` 作为事件窗口之外的确定性回退证据：当分配武器已终止，且快照中存在由该武器造成的其他目标毁伤时，恢复为 `off_target`；没有其他受效目标时恢复为 `lost`。该回退仍要求明确的 `effectSourceAgentId`，不根据距离推测。

## 10. 验收条件

1. FT-7 指向 ECS、实际命中发射单元时，FT-7 Command 为 `off_target`，ECS TaskGoal 不成功。
2. 同一 ECS TaskGoal 下另一枚武器仍在飞行时，TaskGoal 不进入 `replan_required`。
3. 所有武器终止且 ECS 未受效时，TaskGoal 进入 `replan_required`。
4. 任一正确归因武器毁伤 ECS 后，TaskGoal 成功。
5. 其他命令的武器命中 ECS 时，不得错误标记当前武器为 `hit_expected`。
6. 没有 `effectSourceAgentId` 的其他目标毁伤事件不能被归为本命令偏靶。
7. 重复毁伤事件不增加 Attempt 数量，也不重复改变终态。
8. 即使瞬时毁伤事件已经退出 `recentEvents`，只要当前世界快照仍保留武器终态和效果来源，TaskGoal 也必须离开 `waiting_engine_feedback` 并进入可重规划状态。
