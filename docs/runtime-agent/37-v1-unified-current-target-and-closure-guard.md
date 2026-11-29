# V1 当前目标统一投影与最终收束守卫设计

## 1. 背景与问题总结

本轮运行暴露的不是引擎目标真的消失，而是 runtime-agent 内部同时存在三套“剩余目标”口径：

- 指挥室“当前阵营发现目标”合并 `snapshot.targets` 与 `snapshot.tracks`，因此能够显示仍在稳定跟踪的目标。
- TaskGoal 规划候选也合并 `targets` 与 `tracks`，因此在正常规划路径中仍可识别这些目标。
- 最终目标收束守卫只用 `targets` 判断当前发现是否为空。`targets` 连续 3 tick 为空后，它设置 `currentDiscoveryEmptyStable=true`，并在剩余目标计算中主动排除全部 `tracks`。

在本轮 tick 1063，实际输入为 `visibleTargets=0`、`visibleTracks=6`。页面和模型都能看到剩余稳定航迹，收束守卫却将剩余目标数计算为 0，抢在下一批规划之前触发 `global_goal_closure`。随后又发生两个问题：

1. 收束指挥员的 `availableExecutors=0` 来自指挥员自身的执行器输入策略过滤，不代表运行时真实资源耗尽。
2. 最终结论接收只检查既有 TaskGoal 是否均为 `succeeded/cancelled`，没有重新验证仍可行动的目标。指挥员虽然在 `remainingWork` 中列出 6 条剩余航迹，`partial` 结论仍被接收，全局目标被置为 `failed`，orchestrator 停止。

最终结果是：最后一批命中后没有启动下一批规划，剩余目标没有生成 TaskGoal，也没有新的引擎命令。

## 2. 设计目标

本次修改只处理 V1 接入模式，目标如下：

1. 页面、规划候选、最终目标收束和最终结果汇总使用同一份“当前有效目标”投影。
2. OODA `add/update` 形成的稳定发现持续有效，直到收到明确的 `remove` 或目标 `destroyed/disabled/invalid` 等终态证据。
3. 不再以 `targets` 短时为空、固定 tick 数或超时推断目标已经消失。
4. 只要存在当前有效目标，就不能进入“全部目标已清空”的最终收束。
5. 最终结论落库前再次执行确定性校验，避免模型输出与运行时事实矛盾时停止决策循环。
6. 收束评估区分“指挥员可见的执行器目录”和“运行时真实可规划资源”，禁止用前者推断资源耗尽。
7. 保持原有 agent 循环、TaskGoal 树、阶段门控、毁伤证据和执行反馈主体不变。

## 3. 非目标

- 不修改 LaViC 的探测、回波或毁伤脚本。
- 不增加基于时间的航迹过期规则。
- 不引入新的目标数据库或第二套融合状态机。
- 不改变阵营隔离规则。
- 不把最终目标的语义完成条件硬编码为特定想定目标 ID。

## 4. 统一目标语义

### 4.1 输入集合

统一投影函数接收以下可选集合：

- `targets`：当前 OODA 观测及目标效果记录。
- `tracks`：runtime-agent 已确认或稳定融合的目标航迹。
- `terminalTargets`：已确认终态目标。
- `recentEvents`：包含明确 remove/destroy/disable 语义的近期事件。

### 4.2 当前有效目标

一条记录满足以下条件时进入当前有效目标集合：

- 能解析出稳定目标标识，例如 `targetId`、`canonicalTargetId`、`semanticId` 或 `entityId`。
- 阵营关系为 `opposing`。
- 身份已经 `resolved`，或者发现状态为 `confirmed/stable`。
- 没有同目标的明确终态证据。

`targets` 和 `tracks` 对同一目标合并为一条记录，保留可执行 `targetId`，并选择身份更完整、状态更稳定、更新时间更新的字段。终态证据拥有最高优先级。

### 4.3 终态与移除

以下状态视为目标不再可规划：

- `removed`
- `destroyed`
- `disabled`
- `invalid`
- `dead`
- `terminal`
- 明确的 `target_removed`、`target_destroyed`、`target_disabled` 事件

目标从当前集合移除必须依赖上述明确证据。`targets=[]` 本身不构成 remove 证据；只要对应 stable track 仍存在，目标仍属于当前有效目标。

## 5. 数据流设计

新增单一纯函数投影：

```text
targets + tracks + terminalTargets + recentEvents
                    |
                    v
          projectCurrentTargets()
                    |
       +------------+-------------+
       |            |             |
       v            v             v
  指挥室列表     规划候选      closure/report
```

投影函数不维护跨 tick 定时器，也不自行产生 remove。它只归一化当前快照内已有的权威状态。

### 5.1 指挥室

`/world-state` 增加 `currentTargets`。页面优先直接渲染该字段，旧响应仍可回退到原有 `targets + tracks` 逻辑，保证兼容性。

### 5.2 规划候选

候选构造优先使用 `currentTargets`，同时继续读取终态记录用于 `already_satisfied` 判断。这样页面中可见的当前目标与模型可分配目标保持一致。

### 5.3 最终收束

删除 `CURRENT_DISCOVERY_EMPTY_STABILITY_TICKS`、`currentDiscoveryEmptyStable` 及基于空列表取消重规划分支的逻辑。

最终收束必须满足：

1. 最终目标仍为 `active`。
2. 至少存在一个物理 Action 历史。
3. 所有已有 TaskGoal 已获得终态。
4. `projectCurrentTargets()` 返回空集合。
5. 存在执行规划 agent 时，已经完成一次同图版本的 operational no-op review。

closure 仍先于普通规划调用，但由于第 4 条使用统一投影，只要存在 stable track 就不会进入 closure，后续会继续正常规划。

### 5.4 最终结论二次守卫

指挥员返回结论时重新计算当前有效目标：

- 当前有效目标非空：拒绝结论，记录 `global_goal.conclusion.rejected`，保持全局目标 `active`，并唤醒下一轮规划。
- 当前有效目标为空但已有 TaskGoal 未收敛：沿用现有拒绝逻辑。
- 两项均为空：允许生成最终执行汇总并停止 orchestrator。

这项校验不信任模型在 `remainingWork` 中的自然语言描述，完全使用结构化世界状态。

## 6. 执行器口径

`availableExecutors` 是按照当前 agent 的 `inputPolicy.executorCatalog` 过滤后的输入，只能表示该 agent 可读取的目录，不能用于证明运行时资源耗尽。

收束提示中明确说明：

- 收束角色不得根据自己的 `availableExecutors=0` 推断全局资源耗尽。
- 资源是否可执行由 operational planner 的候选构造与运行时目录负责。
- closure 只负责在“当前目标为空且任务分支已收敛”后生成汇总。

本次不新增资源耗尽终止协议。若后续需要在“目标仍存在但确实无资源”时以 partial 结束，应增加独立的 `goal_unachievable` 结构化流程，而不是复用“目标清空”closure。

## 7. 最终结果汇总

执行报告中的 `remainingTargets` 改用统一投影，不再只读取 `worldStateSummary.targets`。因此：

- 页面当前发现不为空时，报告不能显示 `remainingTargets=[]`。
- `tracks` 中仍有效的目标会进入汇总。
- 已有 terminal/remove 证据的目标不会重复列为剩余目标。

## 8. 兼容性与迁移

- `targets`、`tracks` 和 `terminalTargets` 字段继续保留。
- `currentTargets` 为新增派生字段，不改变引擎协议。
- 页面支持不存在 `currentTargets` 的旧数据。
- 旧的 `currentDiscoveryEmptyStable` 仅为 runtime-agent 内部瞬时标记，直接删除，不需要持久化迁移。

## 9. 测试设计

至少覆盖以下场景：

1. `targets=[]`、`tracks` 含 stable opposing 目标：当前目标非空，不触发 closure。
2. stable track 收到 `target_removed` 或 terminal target 后：从当前集合移除。
3. 页面投影、规划候选和执行报告对同一输入返回相同目标 ID 集合。
4. 指挥员返回 `succeeded/partial`，但结构化世界状态仍有当前目标：结论被拒绝，全局目标保持 active。
5. 目标集合确实为空，全部 TaskGoal 收敛且 operational review no-op：正常生成最终汇总。
6. 收束提示不再暗示“无可用执行器”，并明确禁止通过指挥员的策略过滤目录推断资源耗尽。
7. 原有终态覆盖 stale track、在途命令等待反馈、并行批次和 TaskGoal 树测试继续通过。

## 10. 验收标准

- 同一 tick 下，指挥室当前目标数、规划候选有效目标数、closure 剩余目标数和执行报告 `remainingTargets` 一致。
- stable/confirmed opposing track 存在时不会触发 `global_goal_closure`。
- `targets` 短暂为空不会取消重规划 TaskGoal。
- 明确 remove/毁伤事件能够从所有视图同步移除目标。
- 模型无法通过矛盾的 partial 结论提前停止仍可继续的任务。
- runtime-agent 构建、相关测试、完整测试和仓库 finish-check 通过；已有未提交功能不被覆盖。
