# V1 剩余目标清理与最终目标收敛设计

## 背景

本轮运行中，红方已经完成火控雷达等主要目标打击，但最后的 M901 远程防空发射车没有进入执行人员的任务范围；M167 的后续重规划又因 `targetId` 与 `Location` 参数不一致而被拒绝。即使所有行动结束，原有系统也只有 TaskGoal 数量状态，没有“为何结束、最终目标完成到什么程度、还有哪些剩余目标”的正式产物，Agent 因此会继续周期性思考。

## 设计目标

1. 让本方已稳定识别的 `long_range_launcher` 与交战控制、近程防空一样进入阵地清除规划。
2. 确保重规划始终沿用同一精确目标：模型只要在执行参数、前提或成功判据任一位置提供 `targetId`，运行时都能形成一致绑定。
3. 对 `wTWpSCUl` 统一采用引擎实时目标解析。runtime-agent 不派发模型生成的 `Location`，避免旧坐标或不完整五元组改变导弹方向。
4. 由指挥员 Agent 在证据充分且所有 TaskGoal 收敛后提交结构化最终结论；运行时负责权限和状态守卫，不能以模型文字越过在途或待重规划任务。
5. 结论被接受后停止 Agent 与 Todo 决策调度，并在 legacy 指挥室展示最终目标执行汇总。

## 目标覆盖与执行参数

阵地清除目标角色扩展为：

- `fire_control_radar`
- `engagement_control`
- `long_range_launcher`
- `short_range_air_defense`
- `airfield_fixed_target`

M901、Patriot launcher 或明确的远程防空发射车映射到 `long_range_launcher`。目标仍须满足 `confirmed=true`、`identityStatus=resolved`、`affiliation=opposing`。

创建 Action 时，运行时按以下顺序恢复精确目标 ID：

1. `executorParams.targetId`
2. `successCriteria.targetId`
3. `preconditions.targetId`

重规划 lineage 比较执行参数、前提和成功判据三处目标引用的并集。这样不会因为模型把同一目标 ID 放在不同结构位置而错误拒绝同一分支，但目标不同仍会被拒绝。

`wTWpSCUl` 只向引擎传递 `targetId` 和合同所需的非位置参数。只要存在 `targetId`，运行时移除模型输出的 `Location`；目录即使把 `Location` 标为必填，校验也将其视为引擎解析字段。引擎在派发时按当前目标状态生成位置。

## 最终目标结论协议

Agent 输出增加可选字段：

```json
{
  "patches": [],
  "notes": ["全部物理尝试已结束，提交最终评估"],
  "conclusion": {
    "outcome": "succeeded",
    "reason": "最终目标的可见完成条件均已满足",
    "summary": "压制窗口建立，防空节点完成受控打击，红方关键平台仍可用。",
    "assessment": ["火控链已退化", "命令与毁伤证据已闭合"],
    "remainingWork": [],
    "evidenceRefs": ["task-goal:strike-radar:succeeded"]
  }
}
```

`outcome` 支持 `succeeded`、`partial`、`failed`。只有 `authority_level=supervisor` 的指挥员可以输出结论，而且结论不能与 patches 同轮提交。

运行时仅在以下条件同时满足时接受结论：

1. 最终目标仍为 active；
2. 至少执行过一个物理 Action，避免初始空图被误判完成；
3. 该最终目标下所有 TaskGoal 均为 `succeeded` 或 `cancelled`；
4. 不存在等待 ACK、等待反馈、执行中、阻塞、失败或 `replan_required` 的目标。

不满足时记录 `global_goal.conclusion.rejected`，保持决策循环继续运行。满足时记录 accepted、状态变化和 report generated 三类审计事件，关闭 Agent orchestrator，并在下一运行 tick 将会话决策阶段切换为 `completed`。

## 最终执行汇总

`GlobalGoal.executionReport` 是最终目标的持久化结果，包含：

- 最终目标原文、完成结果、结束原因和摘要；
- 评估 Agent、运行 ID、tick、快照引用和证据引用；
- TaskGoal 总数、Action/里程碑数、成功数、取消数和未收敛数；
- 唯一命令数、成功数、重规划数、偏离目标数和失败数；
- 结论时仍由本方稳定可见且未失效的敌方目标；
- 分项评估与未完成事项。

legacy 指挥室在决策记录区优先显示该汇总，并把顶部状态改为“决策完成”。最终目标输入和开始决策按钮随即锁定；新一轮仿真需通过重置创建新的运行上下文。

## 边界

- 最终语义是否满足由指挥员依据本方有限信息评估；运行时只验证权限、任务收敛和报告完整性。
- 剩余目标列表是结论时的本方可见态势，不等同于蓝方真实全量资产。
- `partial` 和 `failed` 同样结束本次决策，但必须在 `remainingWork` 中说明未完成事项。
- V2 接入不在本轮范围内。

## 验证要求

1. 单元测试覆盖 supervisor 合法结论、非 supervisor 拒绝、结论与 patch 互斥。
2. TaskGoalRuntime 测试覆盖有未收敛目标时拒绝、全部收敛时生成报告并停止 orchestrator。
3. 参数测试覆盖从判据恢复 `targetId`、移除完整/不完整 `Location`、重规划目标一致性。
4. 页面测试覆盖最终执行汇总和 `completed` 状态。
5. 运行 `npm run build`、runtime-agent 完整测试及仓库 finish-check。
