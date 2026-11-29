# V1 引擎目标毁伤反馈设计与实现

## 1. 问题

V1 引擎原有 OODA `REMOVE` 只表示某个传感器不再保持该目标回波。离开探测范围、遮蔽、传感器关闭和目标生命周期结束都会产生相同信号，因此 runtime-agent 不能把 `target_removed` 直接判定为目标被毁。

本轮实测中，YJ-91 发射动作已经完成，雷达最终也进入 `status=removed`，但 `/AgentRuntimeState` 的 `effectState` 为空。打击 TaskGoal 要求明确的 `destroyed / disabled`，因而无法完成，并在固定 300 tick 后过早进入重规划。

## 2. 设计目标

1. 毁伤结论必须来自引擎状态，不根据距离、回波消失或 runtime-agent 侧规则推测。
2. 区分“失去回波”和“目标终态”。普通 OODA `REMOVE` 不代表毁伤。
3. 输出目标实例、效果、原因和毁伤来源，使 TaskGoal 能绑定到具体目标及执行实例。
4. 终态证据必须持久存在，不能依赖易被事件洪峰淘汰的一次性事件。
5. 遵守阵营信息隔离。只有曾经通过本方传感器观测到该目标的阵营可以收到目标终态。
6. 打击动作完成后等待异步毁伤结果；没有显式配置时，不使用固定 tick 自动判定失败。

## 3. 引擎反馈契约

物理命中 OODA 调用引擎原生接口，将命中来源和销毁终态写入目标实例，再由同一接口把实例切换到可回收状态：

```text
Agent._destroy_by_physical_hit(<weapon instance id>)
```

采用原生接口是因为脚本变量保存在 `AgentHandle` 的变量映射中，而 `/AgentRuntimeState` 读取实例变量池；实例进入回收流程时，两者之间的同步没有时序保证。旧版 v7 OODA 先写 `hitLifecycle / hitSourceAgentId` 再 `_recycle()`，实测目标只返回 `invalid + lifespan_invalid`，命中变量没有稳定进入状态接口。v8 OODA 因此将标记和生命周期变更合并为一次引擎操作。

`hitLifecycle / hitSourceAgentId` 仍作为旧场景兼容回退，但新场景不得依赖它们生成毁伤结论。

`/AgentRuntimeState` 将生命周期与命中标记转换为以下权威字段：

```json
{
  "agentId": "234267188224286757",
  "status": "removed",
  "effectState": "destroyed",
  "effectReason": "physical_hit",
  "effectSourceAgentId": "234267188224286775",
  "entityRevision": "..."
}
```

没有物理命中标记但生命周期已失效时，返回以下生命周期状态。该状态只供诊断，不作为打击成功证据：

```json
{
  "status": "removed",
  "effectState": "invalid",
  "effectReason": "lifespan_invalid"
}
```

电子压制继续使用 `effectState=scan_inactive` 和 `effectReason=electronic_suppression`，不会覆盖已经形成的生命周期终态。

## 4. runtime-agent 投影

Legacy V1 适配器维护每个目标最后一次由各传感器产生的有效 ADD/UPDATE 观测。当 `/AgentRuntimeState` 首次出现终态效果时：

1. 按 `recordSig + observer + targetId + entityRevision + effectState` 去重。
2. 生成 `target_destroyed`、`target_disabled` 或 `target_effect_changed` 事件。
3. `sourceAgentId` 使用原观测传感器，`effectSourceAgentId` 使用引擎回传的毁伤来源。
4. 目标位置沿用该传感器最后一次观测值，不读取并泄露对方平台的实时真值位置。
5. 保存 terminal target 记录，即使 OODA 回波已经 REMOVE，后续快照仍能读取终态证据。

阵营投影以历史归属判断终态目标的敌我关系，但历史归属只用于只读分类，不恢复已销毁实例的控制权。

## 5. TaskGoal 收敛

打击 TaskGoal 仍需同时满足：

- 发射动作完成，如 `action_completed:wTWpSCUl`；
- 对应 `targetId` 的效果属于 `destroyed / disabled`。

`target_removed` 和 `effectState=invalid` 不参与上述效果判断。没有设置 `RUNTIME_AGENT_TASKGOAL_EFFECT_TIMEOUT_TICKS` 时，运行时持续等待异步目标效果，由目标终态或异常世界事件唤醒决策循环。部署方需要硬截止时间时可以显式设置该环境变量。

## 6. 验证点

- 物理命中返回 `destroyed + physical_hit + weaponId`。
- 新建引擎组加载物理命中 OODA v8；已经运行的引擎组不会热替换已加载的 v7 脚本。
- 普通回波 REMOVE 不会完成打击 TaskGoal。
- REMOVE 后到达的引擎终态仍生成毁伤事件和 terminal target。
- 未观测该目标的阵营不会收到终态。
- 已从活动实例表移除的目标仍保持原敌我关系。
- 无显式效果超时时，长航时武器不会因固定 300 tick 被提前重规划。
