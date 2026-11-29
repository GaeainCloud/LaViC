# V1 弹体终态驱动的批次闭环与快速重规划设计

## 1. 问题与结论

最近一轮运行中，相邻两批打击之间出现了一次约 333 tick 的停顿。前一批命令已经得到发射确认，但没有收到能够结束该次物理尝试的命中、偏离或弹体失效证据。runtime-agent 因而走到 `RUNTIME_AGENT_TASKGOAL_EFFECT_TIMEOUT_TICKS` 的默认 300 tick 兼容超时，超时后才释放资源、重规划并下发下一批。

300 tick 适合防止旧引擎或遥测链路永久悬挂，不适合作为正常弹道任务的结束条件。正常闭环必须由 gaeactor 引擎发布弹体终态，并由该权威事件立即驱动结果核对和下一批规划。

## 2. 设计目标

本次仅完善 V1 接入链路，目标如下：

1. gaeactor 为每条已确认发射的命令提供可关联的弹体终态，runtime-agent 不再通过固定时间、距离或实例消失猜测弹体结果。
2. 明确区分“等待发射确认”“弹体在途”“终态已到、等待效果对账”三个阶段。
3. 命中预期目标、命中其他目标、未形成毁伤和弹体失效均可在事件到达的当前 tick 结束本次尝试或进入短对账窗口。
4. 一批 TaskGoal 全部结束后，使用最新世界状态在同一调度轮次唤醒确定性重规划；确定性重分配仍失败或超过预算时才调用模型。
5. 批次、命令和 TaskGoal 记录关键阶段 tick，使“上一批结束到下一批发射”的耗时可以直接计算。
6. 保留 300 tick 作为缺失弹体终态的遥测异常兜底，并明确标记为 telemetry timeout。

## 3. 非目标

- 不启用 V2 接入。
- 不改变“每批次实际结束后再基于最新态势规划下一批”的策略。
- 不把 action 返回、HTTP 成功、弹目距离或 OODA echo REMOVE 当成弹体终态。
- 不要求精准点杀；引擎确认的范围毁伤仍可作为有效贡献，但未完成的原目标仍需后续规划。
- 不用缩短 300 tick 配置来掩盖终态证据缺失。

## 4. V1 引擎协议

### 4.1 命令状态

发射型命令按以下顺序产生事件：

```text
dynamics_accepted
  -> launch_started
  -> running
  -> projectile_terminal
  -> target_effect（存在权威毁伤时）
  -> succeeded
```

`succeeded` 表示该命令的物理尝试已闭合，不等于预期目标一定被摧毁。TaskGoal 是否成功仍由 runtime-agent 根据 `projectile_terminal`、`target_effect` 和最新世界状态判断。

### 4.2 projectile_terminal

引擎在弹体退出有效生命周期，或发现由该弹体造成的权威物理毁伤时发布一次终态事件：

```json
{
  "kind": "projectile_terminal",
  "evidenceSource": "engine_runtime",
  "projectileAgentId": "234267188224286901",
  "intendedTargetId": "234267188224286778",
  "outcome": "hit_intended",
  "actualTargetId": "234267188224286778",
  "terminalReason": "physical_hit",
  "terminalSimTime": 5695.97,
  "impactLocation": { "lon": 120.1, "lat": 30.2, "alt": 8.0, "ref": 0 }
}
```

V1 outcome 取值：

| outcome | 含义 | runtime-agent 行为 |
| --- | --- | --- |
| `hit_intended` | 弹体权威毁伤来源与预期目标匹配 | 核对目标效果，成功则完成；效果帧未到则短暂对账 |
| `hit_other` | 弹体毁伤了其他实例 | 记录范围贡献；预期目标仍有效则立即重规划 |
| `area_effect` | 引擎明确确认范围效果 | 记录所有实际目标；预期目标满足则完成，否则重规划 |
| `miss` | 引擎明确确认未命中 | 立即重规划 |
| `intercepted` | 弹体被拦截 | 立即重规划 |
| `self_destruct` | 弹体自毁 | 立即重规划 |
| `lost` | 弹体生命周期结束且没有权威命中归因 | 立即重规划 |

引擎当前可权威读取 `was_destroyed_by_physical_hit()` 和 `physical_hit_source_agent_id()`。它遍历已回收实例，若其毁伤来源等于本命令的弹体实例，就能得到实际命中目标；若没有这种归因而弹体已经进入 invalid 生命周期，只能报告 `lost`，不能猜测命中。

命令接收时还要记录该弹体 ID 已经归因过的历史毁伤目标集合。后续终态扫描忽略这组基线，避免弹体实例 ID 被重新挂载使用后，把上一轮命中错误关联到新命令。

### 4.3 target_effect

当实际目标存在引擎毁伤状态时，命令事件追加独立 `target_effect` 证据：

```json
{
  "kind": "target_effect",
  "effectState": "destroyed",
  "effectReason": "physical_hit",
  "targetId": "234267188224286778",
  "effectSourceAgentId": "234267188224286901",
  "simTime": 5695.97
}
```

该事件和 `/AgentRuntimeState` 中的持久化效果字段使用相同权威来源。命令事件负责低延迟关联，运行状态负责断线恢复和补偿核对。

## 5. runtime-agent 状态机

发射型 TaskGoal 主路径改为：

```text
waiting_engine_ack
  -> waiting_launch_confirmation
  -> waiting_projectile_outcome
  -> feedback_received
  -> outcome_evaluated
  -> succeeded | replan_required
```

规则如下：

1. 收到 `launch_started` 后，CommandLedger 记录 `launchConfirmedAtTick`，进入 `waiting_projectile_outcome`。
2. 收到 `projectile_terminal` 后，记录 `projectileTerminalAtTick`、outcome、实际目标和终态证据。
3. `miss/intercepted/self_destruct/lost` 以及预期目标仍有效的 `hit_other` 在当前 tick 进入 `replan_required`。
4. `hit_intended/area_effect` 优先使用同批事件或当前快照完成目标；若目标效果帧尚未到，最多等待 8 tick 的对账窗口。窗口结束而目标仍有效时重规划。
5. 已确认发射后若长期没有 `projectile_terminal`，才使用 300 tick 遥测 watchdog。结果标记为 `telemetry_timeout`，与物理 `lost` 区分。
6. 非发射 action 继续使用原有 `waiting_engine_feedback` 路径。

## 6. 批次推进与模型边界

弹体终态到达时，runtime-agent 在同一 tick 完成以下操作：

1. 归档命令结果并释放执行器、目标资源锁；
2. 更新父子 TaskGoal 树和批次完成状态；
3. 用最新 `currentTargets` 判断目标是否已经由范围效果或并发命令清理；
4. 对仍有效目标执行确定性执行器重分配；
5. 成功生成替代 goal 后立即进入校验和下发链；
6. 只有候选耗尽、同一 goal 超过确定性重规划上限或目标意图需要修改时才唤醒模型。

这保持了“批次完成后重新规划”的要求，同时去掉等待 300 tick 才知道批次结束的空窗。

## 7. 可观测性

CommandLedger 增加：

- `acceptedAtTick`
- `launchConfirmedAtTick`
- `projectileTerminalAtTick`
- `projectileOutcome`
- `targetEffectAtTick`
- `replanRequestedAtTick`
- `projectileTerminalEvidence`

legacy 指挥室增加状态文案：

- `已确认发射 · 弹体在途`
- `弹体终态已到 · 核对目标效果`
- `终态遥测缺失 · 正在重规划`

详情面板显示发射确认、弹体终态、目标效果和重规划 tick，并计算各阶段间隔。这样可以直接区分弹道飞行耗时、效果对账耗时与规划/下发耗时。

## 8. 兼容性与降级

- gaeactor-cli 和 runtime-agent schema 同时接受新增状态；旧的非发射命令不受影响。
- 新 runtime 连接旧引擎时仍可通过 300 tick watchdog 收敛，但日志和页面显示“终态遥测缺失”，不再把它描述成普通打击失败。
- 新引擎命中归因只使用引擎持有的 physical-hit source，不根据 OODA echo、位置或距离补推。
- 命令事件是低延迟路径，`AgentRuntimeState` 是恢复路径；两者结论冲突时以持久化引擎状态核对，不由模型裁决物理事实。

## 9. 验证标准

1. 正常命中预期目标：出现 `launch_started -> projectile_terminal(hit_intended) -> target_effect`，TaskGoal 完成。
2. 命中其他目标：实际目标被记录；预期目标仍有效时当 tick 触发确定性重规划。
3. 弹体回收但无物理命中归因：出现 `projectile_terminal(lost)`，不等待 300 tick。
4. 终态后效果事件延迟：最多等待配置的 8 tick；期间目标被清理则完成，否则重规划。
5. 完全缺失终态遥测：仅此时等待 300 tick，并以 `telemetry_timeout` 收敛。
6. 一批全部结束后，下一批规划不经过模型即可推进；阶段 tick 能量化结束到再下发间隔。
7. CLI、runtime-agent 测试通过，引擎使用 amd64/native Release 构建通过，finish-check 无新增未解释产物。
