# V1 Agent 重规划上下文预算与连续唤醒修复

## 1. 背景

本轮运行在两个并行打击 TaskGoal 先后进入 `replan_required` 后停止产生有效规划。日志中的关键时间点如下：

- tick 672：目标 `234267188224286819` 的打击 TaskGoal 进入 `replan_required`。
- tick 673：`red-execution-operator` 启动失败重规划。
- 同一时段：目标 `234267188224286802` 的后续尝试也失败，并被合并为该 Agent 的 pending run。
- 运行停止前，首个重规划请求仍未返回；用户随后手动停止 runtime-agent 与 LaViC。

停止前最后一次模型请求包含 46 个执行器、16 个 TaskGoal 和 24 条航迹。请求统计为：

| 项目 | 字符数 |
| --- | ---: |
| 稳定前缀 | 46,476 |
| 动态上下文 | 54,104 |
| HTTP 请求体 | 108,702 |

该请求在 37.392 秒后随 runtime-agent 停止而被取消。此前相同 Agent 的有效调用通常耗时 31 至 52 秒，输入约 34,000 至 39,000 tokens，输出还包含大量模型推理 token。因此，“动态引擎停止”是人工停止产生的结果，不是本轮规划停滞的起因；直接起因是失败重规划上下文过大，调用长期占用 Agent 的单运行槽。

原实现还存在一个连续唤醒缺陷：当首个 AgentRun 结束时，pending run 与首个 run 的 tick 间隔小于 4，会被统一去抖。两个不同 TaskGoal 在相邻 tick 失败时，第二个失败会因此永久丢失。

## 2. 设计目标

本修复只覆盖 V1 AgentLoop 和 legacy command center 使用的任务规划链路，目标如下：

1. 失败重规划输入以触发失败的 TaskGoal 为中心，不再携带无关的全量执行器、重复航迹和长历史。
2. 压缩不能丢失执行闭环所需的精确信息：TaskGoal ID、父子/替代关系、executorId、targetId、targetRole、confirmedTrackId、sourceAgentId、失败原因和效果判据。
3. 替代执行器必须来自当前可用目录，并优先保留与失败动作相同的执行器实例。
4. 同一 Agent 的不同 TaskGoal 失败必须依次获得规划机会；普通高频状态事件仍按原规则去抖。
5. 压缩规则确定、可测试，不依赖模型自行从截断文本中猜测缺失字段。
6. 阶段门控与最终效果核验继续使用完整确定性证据，提示词预算不得影响运行时的里程碑判定。

## 3. 上下文分层

### 3.1 TaskGoal 局部图

单次 AgentLoop 最多输入 12 个 TaskGoal。失败或阻塞触发时，按以下顺序选择：

1. 当前触发的 TaskGoal。
2. 父 TaskGoal。
3. 被当前尝试替代的上一尝试。
4. 当前 TaskGoal 的依赖。
5. 同一父节点的兄弟行动、当前 TaskGoal 的子节点和替代当前尝试的新尝试。
6. 按状态紧迫度、更新时间补足剩余名额。

触发 TaskGoal 额外保留 `failureReason`、关键前置证据和关键成功判据。普通历史目标只保留状态、层级、执行器引用、依赖和版本等规划字段。

### 3.2 世界状态

世界状态在送入模型前使用固定上限：

| 数据 | 全局规划上限 | 失败重规划上限 | 规则 |
| --- | ---: | ---: | --- |
| 本方平台 | 10 | 8 | 触发目标和执行实例优先 |
| 当前目标 | 12 | 6 | 触发目标优先 |
| 航迹 | 12 | 6 | 按 `targetId` 聚合，每个目标只保留最佳一条 |
| 终态目标 | 8 | 4 | 用于排除已毁伤对象 |
| 资源状态 | 8 | 6 | 与目标或执行实例有关的记录优先 |
| 命令 ACK | 6 | 4 | 与当前目标有关的记录优先 |
| 执行反馈 | 8 | 4 | 与当前 TaskGoal 有关的记录优先 |
| 最近事件 | 6 | 4 | 有关联事件时只保留关联事件 |

最佳航迹的确定顺序为：与触发范围相关、`confirmed=true`、身份已解析、敌对归属、更新时间较新。提示词中的航迹省略身份修订哈希、重复 IFF、累计观测统计和 provenance 等调试字段，保留 `trackId`、`targetId`、观测源、名称/类型/角色、确认状态、阵营、最后更新时间、置信度和位置。

完整 `stageGateEvidenceState` 不走该提示词压缩路径，里程碑判断仍能读取阵营可见的全部确定性证据。

### 3.3 执行器目录

单次模型调用最多输入 16 个可用执行器。选择分数依次考虑：

1. 触发失败 TaskGoal 的原执行器。
2. 与原执行器具有相同 `engineAction` 的替代实例。
3. 当前非终态 TaskGoal 已引用的执行器。
4. 支持运行时按 `targetId` 解析目标的执行器。
5. 参数 schema 中显式声明 `targetId` 的执行器。
6. 绑定具体实例的执行器。

`unknown` 动作降权。引擎内部的引爆和生命周期动作继续排除。执行器描述删除重复的 command executor、长描述、合同引用和合同前置说明，保留动作、实例、可用性、调用类型、风险、审核属性、参数 schema 和成功判据。模型输出仍只能使用本轮列出的精确 executorId。

## 4. 连续失败唤醒

Agent 仍保持单个活动 AgentRun，后续触发进入 pending 槽。活动 run 完成后：

- 普通高频世界事件在 4 tick 内继续去抖。
- pending 触发若为另一个 `task_goal_failed` 或 `task_goal_blocked`，即使只相隔 1 tick，也必须启动下一次 AgentRun。
- 相同 TaskGoal、相同语义的重复触发仍由现有语义去重处理。

该规则解决“819 的重规划占用期间 802 也失败，但 802 的重规划随后被去抖丢弃”的问题。

## 5. 提示词协议调整

所有非全局目标触发都会加入动态的 `TaskGoal Trigger` 段，至少包含触发类型和精确 ID。该段由 prompt splitter 归入动态上下文，不改变可缓存的 Agent 合同。

当前 TaskGoal 的执行器引用现在保留紧凑参数。对于打击任务，至少能看到：

```json
{
  "id": "exec.agent.<instance>.wTWpSCUl",
  "params": {
    "targetId": "<exact-target-id>",
    "LaunchWpk": "route0"
  }
}
```

这修复了旧提示词只显示 executorId、却丢失原目标绑定参数的问题。

## 6. 修改位置

- `runtime-agent/src/runtime/task-goal-context-view.ts`
  - 增加触发感知的 TaskGoal 局部图选择。
  - 修复失败触发未进入世界状态 scope 的问题。
  - 增加默认角色的世界状态上限和按目标航迹聚合。
  - 限制并关联最近事件。
- `runtime-agent/src/agents/agent-loop-runner.ts`
  - 增加执行器相关性排序和 16 项上限。
  - 增加防御性 TaskGoal、世界状态和事件上限。
  - 保留失败原因、目标绑定参数和关键证据。
  - 精简执行器目录文本。
- `runtime-agent/src/prompt/task-goal-prompt-splitter.ts`
  - 将 `TaskGoal Trigger` 作为动态段处理。
- `runtime-agent/src/runtime/agent-orchestrator.ts`
  - 使用触发感知的 TaskGoal 选择。
  - 不再去抖不同 TaskGoal 的失败/阻塞 pending run。

## 7. 验收标准

1. 旧规模压力用例包含 52 个执行器、31 个 TaskGoal、36 条重复航迹和 30 个事件，最终模型提示词小于 50,000 字符。
2. 压缩后必须保留 12 个打击替代执行器、触发 TaskGoal、失败原因、精确 targetId、confirmedTrackId 和 sourceAgentId。
3. 36 条航迹按 12 个目标收敛为 12 条，不能因多观测源重复占用预算。
4. 相邻 tick 的两个不同失败 TaskGoal 必须产生两次 AgentRun，第二次不能出现 `agent.run.pending_debounced`。
5. 原有 AgentLoop、上下文视图、prompt cache 分段和 orchestrator 测试必须全部通过。

## 8. 运行观察项

下一次实景运行重点检查 `/tmp/runtime-agent.llm-debug.ndjson`：

- `promptStats.systemChars` 应随执行器目录缩小，且同一可用执行器集合的 `stablePrefixHash` 保持稳定。
- `promptStats.userChars` 应随航迹聚合和局部 TaskGoal 视图明显下降。
- 失败触发的动态内容应出现 `# TaskGoal Trigger`，并包含实际失败 TaskGoal ID。
- 两个并行行动相继失败时，应先后出现 `agent.run.started`；第二个失败不得只停留在 `agent.run.coalesced`。
- 新建替代 Action 的 `targetId`、`supersedesTaskGoalId`、`attemptNo` 和 executor 实例应与输入证据一致。

若模型服务本身仍有长尾延迟，应在以上输入预算验证通过后单独调整模型超时或 completion token 上限，不能再通过删除 target/track/失败证据来换取速度。
