# V1 事件驱动规划与重规划收敛修复

## 1. 问题背景

本轮运行暴露了两类相互放大的问题：

1. `wTWpSCUl` 打击目标由模型填入二维 `Location=[lon,lat]`。LaViC 的 `Location` 实际为五元值 `[lon,lat,hgt,ref,simTime]`，运行时校验没有阻止不完整位置进入调度链路。
2. 打击命令下发后，TaskGoal 在等待引擎目标效果期间仍会被状态事件或固定 tick 唤醒。超时又被转成 `manual_required`，批准后进入 `replan_required`。全局规划把 `replan_required` 当成空闲状态，导致指挥员、参谋和执行人员周期性重复思考，但既不创建新目标，也不重新下发有效方案。

## 2. 设计目标

- 模型只负责选择明确的目标实例和执行器，不负责拼装 LaViC 内部位置结构。
- 已下发行动等待 ACK、目标效果或阶段结果时，Agent 休眠，由运行时做确定性检查。
- 当前行动成功或阶段里程碑完成后，立即唤醒全局规划以生成下一项 TaskGoal。
- 当前行动明确失败或原计划失效时，只唤醒该 TaskGoal 的 owner 做一次重规划。
- 普通航迹位置刷新、TaskGoal 中间状态变化和命令成功 ACK 不触发模型。
- 固定 tick 仅作为无任务时的保活机制，并按无进展次数动态退避。
- 未配置人工审核的任务不得因效果等待超时自动进入人工审批。
- 重规划必须改变执行器、目标或执行参数；同语义更新不得形成循环。

## 3. 状态语义

### 3.1 正常行动

```text
validating
  -> validated
  -> dispatch_planned
  -> ready_to_dispatch
  -> waiting_engine_ack
  -> waiting_engine_feedback
  -> feedback_received
  -> outcome_evaluated
  -> succeeded
```

`waiting_engine_ack` 到 `outcome_evaluated` 都属于运行时等待区间。该区间只执行引擎反馈收集、效果判定、资源锁维护和超时监控，不调用 LLM。

### 3.2 重规划

只有命令拒绝、执行器失效、目标失效、参数无法解析、动力模式切换失败或一次性资源已经消耗但任务未完成时，才能进入 `replan_required`。

```text
replan_required
  -> 唤醒 owner 一次
  -> replanning
  -> validating
  -> 新调度周期
```

owner 提交的补丁必须改变 TaskGoal 的行动语义。行动语义由 `executorId + action + actorId + targetId` 以及执行参数共同确定。补丁没有实质变化时记录 `replan_no_material_change`，TaskGoal 保持休眠，等待新事实。

### 3.3 规划唤醒

全局规划只由以下条件唤醒：

- 最终目标首次激活；
- 行动 TaskGoal 成功；
- 阶段里程碑成功；
- 当前没有未完成行动，且出现新目标稳定发现、目标移除、目标效果变化、执行器/资源变化等有意义事件；
- 保活间隔到期。

行动失败和 `replan_required` 只唤醒 owner，不唤醒指挥员和参谋。

## 4. 固定 tick 与退避

固定 tick 不再代表“每 N tick 调用所有 Agent”。当目标图没有正在执行、等待反馈、等待审核、重规划或阻塞的行动时，才允许保活规划。

保活间隔从基础值开始，在没有目标图进展时按倍数增长：

```text
base -> base*2 -> base*4 -> ... -> max
```

TaskGoal 图发生变化、里程碑完成、行动成功或有意义世界事件到达时，间隔恢复为基础值并立即唤醒。存在未完成行动时直接休眠，不计算周期模型调用。

## 5. 打击位置参数

对于带 `targetId` 的 `wTWpSCUl`：

- 模型生成的二维/三维 `Location` 不作为可下发参数；
- 不完整 `Location` 在 TaskGoal 规范化、dispatch 编译和 V1 控制面三个位置被删除；
- `targetId` 保留，由 gaeactor-hub 在 `/AgentCommand/validate` 的 schema 校验前，根据目标实例的实时权威位置生成五元 `Location`；
- 即使调用方携带了完整 `Location`，只要同时存在 `targetId`，gaeactor-hub 仍以目标实例实时位置覆盖它，防止旧坐标或模型坐标决定弹体初始航向；
- executor schema 中 `Location` 虽为必填，但在 `wTWpSCUl + targetId` 组合下视为引擎解析字段；
- 命令语义键不再包含模型臆造的二维坐标。

这样既不向红方 Agent 暴露其未探测到的敌方高度，也不会用 `hgt=0/ref=0/simTime=0` 伪造完整位置。

## 6. 效果等待与人工审核

引擎报告动作脚本完成后，如果 TaskGoal 还要求目标 `destroyed/disabled/invalid`，运行时继续等待异步效果。异步效果采用独立的较长硬超时，普通 30 tick ACK 超时不再结束打击任务。

硬超时后的处理：

- owner 或 executor 合同明确要求人工审核：进入 `manual_required`；
- 未要求人工审核：进入 `replan_required` 并只唤醒 owner。

## 7. 验收条件

1. runtime-agent 提交的 V1 发射意图只需携带准确 `targetId`；引擎校验结果和实际动作参数包含由实时目标实例生成的五元 `Location`。
2. 打击任务进入 `validated`、`waiting_engine_ack`、`waiting_engine_feedback` 时不产生 AgentRun。
3. 行动成功或 suppression milestone 成功后，下一 tick 立即进行一次全局规划。
4. `replan_required` 只启动 owner；指挥员和参谋不运行。
5. 同语义重规划补丁被拒绝，不增加 TaskGoal revision，不重复调用模型。
6. 有效重规划补丁使状态进入 `replanning -> validating`，随后生成新的 command semantic key。
7. 无人工审核配置的效果超时不创建 approval task。
8. 空闲保活规划间隔能够增长到配置上限，并在新证据到达时恢复。

## 8. 实施记录

本轮实现保留原版 Agent 循环、角色合同、TaskGoalPatch 和 V1 控制面，只调整调用时机与确定性状态处理：

- `TaskGoalRuntime` 将所有未终态 Action 视为在途任务；在途期间暂停全局规划。里程碑或 Action 成功后登记一次全局唤醒，`failed/replan_required` 只登记 owner 唤醒。
- 有意义世界事件按 `eventId` 消费一次，历史事件留在 `recentEvents` 时不会反复唤醒模型。
- 新增 `maxDecisionIntervalTicks` 和 `decisionBackoffMultiplier`。红方 workspace 使用上限 `160`、倍数 `2`；环境变量分别为 `RUNTIME_AGENT_TASKGOAL_MAX_DECISION_INTERVAL_TICKS` 与 `RUNTIME_AGENT_TASKGOAL_DECISION_BACKOFF_MULTIPLIER`。
- 目标效果独立超时默认 `300` tick，可由 `RUNTIME_AGENT_TASKGOAL_EFFECT_TIMEOUT_TICKS` 修改。
- `PlatformOutcomeEvaluator` 只在角色规则或执行器合同明确要求人工审核时返回 `manual_required`；其余超时返回 `replan_required`。
- `AgentOrchestrator` 拒绝没有改变 executor 或有效参数的重规划补丁；有效补丁进入 `replanning -> validating`，重新走校验和调度。
- `wTWpSCUl` 参数在 TaskGoal 规范化、dispatch 和 V1 控制面统一处理。存在 `targetId` 时删除不完整 `Location`；gaeactor-hub 在 AgentCommand schema 校验前补齐权威五元位置，并覆盖可能存在的旧位置。
- `gaeactor-cli` 在连接引擎时将 `wTWpSCUl + targetId` 的单项 `Location` 缺失交由引擎校验，最终仍以引擎返回的 `normalizedParams` 为准；其他参数错误继续在本地拒绝。
- 红方执行人员规则明确禁止从 Track 二维位置构造 `Location`。

### 8.1 2026-09-28 发射拒绝补充

实跑命令 `tgcmd_f5c11cde8c58c382` 在 tick 460 被 `AgentDirectAdapter` 拒绝，错误为 `parameter_required: Required parameter "Location" is missing`。原因是第一次实现只放宽了 runtime-agent 的目录校验并删除不完整位置，gaeactor-hub 的 AgentCommand 校验仍在目标位置解析前执行必填检查。

修复后顺序固定为：阵营/目标可见性鉴权 → 按 `targetId` 读取引擎实时目标位置 → 写入五元 `Location` → contract schema 校验 → 动作脚本执行。目标实例不存在、已失效或位置非法时不生成替代坐标，命令保持拒绝。
