# V1 决策上下文与最终目标收束修复

## 问题

最近一次红方决策已经将当前可见目标全部置为终态，但最终目标仍保持 `active`，且没有生成执行汇总。日志显示两个直接原因：

1. 决策上下文重复携带终态目标、指向终态目标的稳定 Track、完整重规划历史和过大的执行器目录，导致单轮 prompt 过大、缓存不稳定。
2. 普通全局规划中的指挥员调用仍在运行时，后续同一 `global_goal` 请求被 `trigger_in_flight` 丢弃；指挥员调用中止后没有专门的收束重试。与此同时，最新行动已经取消但目标已被范围毁伤的并行批次仍可能停在 `validating`。

范围毁伤属于当前仿真允许的任务结果。本轮不收紧命中归因规则，也不要求每个目标必须由分配给它的武器精准命中。原始命令的 `off_target` 等结果继续保留，用于执行质量评估；目标终态证据可以用于判断任务目标完成。

## 设计目标

- 多轮规划上下文不随历史尝试持续增长。
- 终态目标只在终态摘要中出现，指向终态目标的陈旧 Track 不再进入 LLM prompt。
- 普通规划只保留每条 `supersedesTaskGoalId` 重试链的最新尝试；失败触发仍保留局部历史以支持重规划。
- 最终收束不再启动完整三角色规划，只调用 supervisor。
- 收束请求在已有同类调用运行时进入 pending，不能被直接丢弃。
- supervisor 返回结论时生成 Agent 评估报告；调用失败或未返回结论时，使用相同的确定性证据生成运行时兜底报告。
- 最终报告写入状态和 journal 后再停止 orchestrator。

## 上下文修复

世界状态 prompt 按以下规则构造：

1. `targets` 只包含非终态目标。
2. `terminalTargets` 单独保存最多 8 个终态目标。
3. Track 的 `targetId/canonicalTargetId/semanticId/fireSourceId` 如果已经存在终态证据，则该 Track 不进入 prompt。
4. 普通全局规划只保留重试链的最新 Action；由失败 TaskGoal 唤醒时仍显式保留触发节点、父节点、前一次尝试和同批兄弟节点。
5. 执行人员的执行器目录最多保留 12 个相关执行器。
6. 最终收束 prompt 不携带执行器目录，且明确要求 `patches=[]` 和结构化 `conclusion`。

确定性阶段门控仍使用未截断的 `stageGateEvidenceState`，prompt 压缩不能影响引擎证据判断。
最终目标收束也使用该完整证据旁路；它只在运行时内部传递，不写入 LLM prompt，因此终态目标超过摘要上限时仍可闭合，同时不增加 token。

## 最终目标收束

运行时在每个 tick 完成 TaskGoal 状态推进后检查收束条件：

1. 最终目标仍为 `active`。
2. 至少存在一个物理 Action。
3. 所有 TaskGoal 已经 `succeeded/cancelled`，或者其精确 `targetId` 已有允许的终态效果证据。
4. 聚合里程碑的每个最新目标分支均已成功，或目标已有终态效果证据。
5. 当前阵营不存在非终态、已确认且归属为 `opposing` 的可行动目标；指向终态目标的陈旧 Track 不计入剩余目标。
6. 当前 TaskGoal 图版本已经至少经过一次非 supervisor 角色的无新增目标判断，避免某一阶段刚完成就提前结束整个最终目标。

满足条件后写入 `global_goal.closure.ready`，并使用独立触发类型 `global_goal_closure` 唤醒 supervisor。该触发具有以下行为：

- 只运行 supervisor，不运行参谋和执行人员。
- 相同收束调用仍在运行时，保存最新上下文为 pending。
- pending 不受普通最小 tick 间隔去抖影响。
- supervisor 返回有效 conclusion 时，沿用 Agent 评估报告流程。
- supervisor 调用失败、输出无 conclusion 或系统未配置 supervisor 时，生成 `authority=runtime_evidence` 的兜底报告。

兜底报告不会篡改原始命令结果。范围毁伤可以满足目标完成，但 `off_target`、重规划、执行器丢失和拒绝仍保留在执行统计中。

## 主要修改位置

- `runtime-agent/src/runtime/task-goal-context-view.ts`
- `runtime-agent/src/agents/agent-loop-runner.ts`
- `runtime-agent/src/runtime/task-goal-graph.ts`
- `runtime-agent/src/runtime/runtime-manager-taskgoal.ts`
- `runtime-agent/src/runtime/agent-orchestrator.ts`
- `runtime-agent/src/runtime/session-journal.ts`

## 验收条件

- 被取消的最新尝试对应目标已有 `destroyed` 证据时，`completionPolicy=all` 的父里程碑可以成功。
- 普通 prompt 不包含已被 supersede 的旧尝试，不包含指向终态目标的 Track。
- 收束 prompt 不包含 Available Executors。
- 普通规划的 supervisor 仍在运行时，新收束请求进入 pending 并在前一调用结束后启动。
- supervisor 返回 conclusion 时生成 `agent_assessment` 报告。
- supervisor 未返回 conclusion 时生成 `runtime_evidence` 报告。
- 报告生成后最终目标离开 `active`，orchestrator 停止继续决策。
