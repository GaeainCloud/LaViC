# V1 并发重规划唤醒与剩余目标推进修复

## 1. 问题记录

运行记录 `sr_234587596394098688` 在 tick 806 附近同时出现三个打击失败：目标 `802`、`778` 和 `819` 先后进入 `replan_required`。`red-execution-operator` 当时已经在处理 `802`，因此后两个失败进入等待。

旧实现为每个 Agent 只保留一个 pending run：

- `778` 先写入 pending 槽；
- `819` 随后覆盖 `778`；
- 活动 run 结束后只启动了 `819` 的重规划；
- `778` 保持 `replan_required`，但其当前 revision 已被标记为唤醒过，因此没有再次触发失败重规划。

`819` 的模型输出还明确认为 `778` 会由失败事件单独触发，实际事件已经在 pending 槽中丢失。此后没有新的 LLM 调用，仿真继续运行至 tick 1045。

最后未清理的四个敌方目标均有稳定身份和确认航迹：

| targetId | 角色 |
| --- | --- |
| `234267188224286778` | 近程防空 |
| `234267188224286744` | 远程发射架 |
| `234267188224286805` | 机场固定目标分类下的 Mirage 2000 |
| `234267188224286789` | 机场固定目标分类下的 Mirage 2000 |

红方仍有多枚 LT2、LS500C 和 YJ91 可用，因此本次停止推进不是目标不可见或执行资源耗尽。

## 2. 设计目标

1. 同一 Agent 在一个模型调用期间收到多个不同 TaskGoal 的失败时，每个失败都必须获得独立的重规划机会。
2. 高频世界观测仍只保留最新待处理项，避免恢复连续唤醒后重新造成上下文堆积。
3. 运行时不只依赖瞬时状态事件；失败叶节点的当前 revision 没有唤醒记录时，应从 TaskGoal 图恢复唤醒。
4. 历史失败尝试已经有后继尝试时，不得重复唤醒历史节点。
5. `failed`、`replan_required` 节点不得永久阻止全局规划。全局 Agent 应能继续规划其他已发现目标。
6. 正在校验、派发、执行、等待引擎反馈或等待人工处理的行动仍保持规划休眠，防止重复派发。
7. 模型生成的依赖 ID 仅有连接符差异且能唯一对应真实 TaskGoal 时，运行时应使用真实图 ID，避免有效批次因格式差异被拒绝。

## 3. Pending 调度模型

每个 Agent 继续只运行一个 AgentRun，但等待结构从单槽改为有序队列。

以下触发按 `type + TaskGoalId` 独立保存：

- `task_goal_failed`
- `task_goal_blocked`
- `global_goal_closure`

相同 TaskGoal 的重复失败会刷新原队列项，不会无限累积。不同 TaskGoal 的失败按到达顺序依次执行，即使相隔不足 4 tick 也不会被去抖。

普通 `world_event` 等触发继续复用一个可替换队列项。新观测替换旧观测，语义缓存和最小 tick 间隔仍然生效。

当某个等待项因去抖被跳过时，调度器会继续检查队列中的下一项，不会让后续的关键失败触发滞留在无活动 Agent 的队列中。

## 4. 失败叶节点恢复

每个启用事件驱动规划的 tick 都会检查 TaskGoal 图：

1. 只选择 `failed` 或 `replan_required` 的 Action。
2. 如果另一个 Action 已通过 `supersedesTaskGoalId` 指向该节点，说明它是历史尝试，不再唤醒。
3. 对仍处于重试谱系末端的失败节点，比较当前 `revision` 与最后唤醒 revision。
4. 当前 revision 尚未唤醒时，生成 `task_goal_replan_recovered` 证据并调用原有 `onTaskGoalFailed` 链路。

恢复扫描不使用固定超时，也不重复推测执行结果。TaskGoal 状态仍由命令反馈和目标效果证据决定。

## 5. 全局规划休眠条件

全局规划只在最新行动仍处于下列实际处理中状态时休眠：

- 创建与校验：`proposed`、`validating`、`validated`
- 派发与执行：`dispatch_planned`、`ready_to_dispatch`、`queued`、`assigned`、`executing`
- 引擎闭环：`waiting_engine_ack`、`waiting_engine_feedback`、`feedback_received`、`outcome_evaluated`
- 重规划正在执行：`replanning`
- 操作员流程：`waiting_approval`、`manual_required`

`failed` 和 `replan_required` 不再作为全局休眠条件。专属失败重规划仍优先进入同一 Agent 的队列；其后排队的全局规划会看到更新后的图，并可为其他剩余目标创建新的批次。

全局休眠判断只检查重试谱系中的最新 Action，已被替代的历史失败节点不再影响后续规划。

## 6. 依赖引用恢复

提交 patch 前会建立当前图和本批新建 TaskGoal 的真实 ID 集合。若 `dependsOn` 引用不存在，则比较忽略大小写和非字母数字分隔符后的形式。例如：

```text
模型引用：tg-sr_234587596394098688-suppression-b1
真实 ID： tg-sr-234587596394098688-suppression-b1
```

只有恰好一个真实 ID 匹配时才自动替换。零匹配或多匹配仍交给校验器拒绝，不放宽含糊依赖。

## 7. 修改位置

- `runtime-agent/src/runtime/agent-orchestrator.ts`
  - pending 单槽改为按 Agent 保存的队列。
  - 关键触发按目标独立排队，普通事件保持合并。
  - pending 去抖后继续消费队列。
  - 增加唯一依赖 ID 归一化。
- `runtime-agent/src/runtime/runtime-manager-taskgoal.ts`
  - 增加失败叶节点 current-revision 恢复扫描。
  - 全局规划仅由最新的处理中 Action 阻塞。
- `runtime-agent/tests/runtime/agent-orchestrator.test.ts`
  - 覆盖 802、778、819 三个近同时失败不丢失。
  - 覆盖分隔符不同的依赖 ID 唯一恢复。
- `runtime-agent/tests/runtime/runtime-manager-taskgoal-shadow.test.ts`
  - 覆盖无状态事件时的失败叶节点恢复。
  - 覆盖只剩 `replan_required` 时全局规划继续运行。

## 8. 验收标准

1. 三个不同 TaskGoal 在同一 AgentRun 期间失败，最终产生三次 AgentRun，两个 pending 均出现 `agent.run.pending_started`。
2. 三个失败触发不产生 `agent.run.pending_debounced`。
3. 没有对应 `task_goal_state_changed` 事件的失败叶节点，在下一 tick 能恢复一次失败重规划。
4. 已存在替代 Action 的历史失败节点不会被恢复扫描重新唤醒。
5. 只有失败叶节点时，全局规划可以继续；存在实际执行中 Action 时仍保持休眠。
6. 唯一可匹配的依赖 ID 能归一化并通过校验，含糊引用仍失败。
7. 构建、定向测试、全量测试与仓库 finish-check 全部通过。
