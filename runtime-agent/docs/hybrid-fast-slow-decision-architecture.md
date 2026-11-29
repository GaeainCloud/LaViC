# Runtime-Agent 快/慢决策与多 Agent 架构

更新时间：2026-05-18

## 目标

runtime-agent 的目标是做引擎外决策系统：

- gaeactor 负责物理仿真、感知求交和 primitive action 执行。
- control plane 负责快照、事件、命令下发和回执。
- runtime-agent 负责态势理解、多 agent 协同、任务计划和命令审查。

在实时仿真中，tick 不应被 LLM 阻塞。每 tick 的热路径应控制在 1s 以内，LLM 决策单次最多 5s，并且超时不能拖停仿真。

## 当前实现

当前 air-strike workspace 使用 `hybrid` 决策架构。

相关文件：

- `runtime-agent/src/runtime/runtime-manager.ts`
- `runtime-agent/src/runtime/hybrid-decision.ts`
- `runtime-agent/examples/workspace-air-strike/runtime.json`
- `runtime-agent/examples/workspace-air-strike/plans/red-air-strike.md`
- `runtime-agent/examples/workspace-air-strike/.agents/red-strike-commander/agent.md`
- `runtime-agent/examples/workspace-air-strike/.agents/strike-reviewer/agent.md`

### Tick 热路径

每个 tick 的主流程是：

1. 从 control plane 获取 compact snapshot。
2. 如果 workspace 配置为 `decisionArchitecture: "hybrid"`，进入 hybrid tick。
3. 尝试启动慢决策，但不等待慢决策完成。
4. 快执行器读取当前 snapshot、plan、历史回执和命令 ledger。
5. 生成飞行、目标绑定、打击等命令。
6. 命令闸门去重。
7. 批量下发到 control plane。
8. 写入 audit 和 tick history。

这意味着 LLM 慢决策不会阻塞 tick。慢决策运行中，后续 tick 仍会继续走快执行器。

### 快决策

快决策由 `buildHybridFastDecision()` 实现。它是确定性执行器，输入是：

- 当前 snapshot。
- Markdown plan frontmatter 解析后的结构化数据。
- 最近 tick 的 dispatch 结果。
- runtime command ledger。

当前快执行能力包括：

- 维持平台航向、速度、高度。
- 基于已探测目标选择可接战目标。
- 必要时先执行 `ASSIGN_HANDLE_AGENTS`。
- 选择可用导弹/挂载资源。
- 发送 `wTWpSCUl` 打击命令。
- 通过 ledger 抑制重复打击、重复目标绑定和重复飞行指令。

这里不是纯 LLM，也不是完全硬代码。任务参数来自 Markdown plan，例如平台选择、目标类型、飞行剖面、是否先绑定 handle agent、导弹标签和发射航路点。但“哪些 goal 被支持、如何解释 goal、如何生成命令”目前仍由 TypeScript 快执行器实现。

### 慢决策

慢决策由 `#maybeStartSlowDecision()` 在后台启动，当前只在以下条件满足时运行：

- workspace 开启 `slowDecision.enabled`。
- LLM provider 不是 `mock`。
- 当前没有仍在运行的慢决策。
- 未处于 timeout backoff。
- 距离上次慢决策超过 `minIntervalMs`。

慢决策会运行 proposal agents 和 reviewer agents，默认最大运行时间 5s。超时后记录 `slow_decision_timeout`，并进入退避；完成后记录 `slow_decision_completed`。

当前限制：慢决策的输出还没有写回 active plan，也不会直接下发引擎命令。它目前主要提供态势分析、日志、trace 和未来 plan patch 的接入点。

## 多 Agent 目标架构

建议把 runtime-agent 拆成两条明确通道。

### 慢通道：任务规划

慢通道可以由多个 LLM agent 组成：

- `situation-analyst`：总结战场态势、目标集合、威胁和资源。
- `mission-commander`：生成或修改 mission plan。
- `resource-coordinator`：分配平台、导弹和攻击波次。
- `strike-reviewer`：审查计划是否违反规则、是否重复接战、是否资源冲突。

慢通道输出不应是直接命令，而应是结构化 plan patch，例如：

```json
{
  "type": "mission_plan_patch",
  "planId": "red-air-strike-v1",
  "revision": 3,
  "changes": [
    {
      "op": "set",
      "path": "/goals/strike-detected-target/policy/engagementMode",
      "value": "saturation"
    },
    {
      "op": "set",
      "path": "/goals/strike-detected-target/policy/salvoSizePerTarget",
      "value": 2
    }
  ],
  "rationale": "multiple detected targets are within coverage and enough missiles are available"
}
```

plan patch 通过 reviewer 后才更新 active plan。这样慢决策能改变任务逻辑，但不会卡住实时 tick。

### 快通道：确定性执行

快通道不做复杂推理，只解释 active plan：

- 判断当前目标是否满足触发条件。
- 判断平台和武器资源是否可用。
- 判断是否已经绑定、已发射、正在冷却或需要重打。
- 在 1s 内生成 bounded command set。
- 对所有命令做幂等和审计。

快通道可以继续拆成多个确定性 executor：

- `flight-profile-executor`：航向、速度、高度、航线保持。
- `target-binding-executor`：目标到 handle agent/武器的绑定。
- `strike-executor`：发射和打击命令。
- `safety-guard`：重复打击、资源冲突、禁射条件。

这些 executor 可以共享 command ledger 和 active plan，但不能直接调用 LLM。

## 如何支持饱和打击

当前如果要真正把执行逻辑改为“饱和打击”，仍需要补齐一轮代码能力，因为现有快执行器只稳定支持单目标一次打击去重。

建议的扩展点：

1. 扩展 plan schema：

```yaml
policy:
  engagementMode: saturation
  salvoSizePerTarget: 2
  maxConcurrentLaunches: 6
  launchSpacingTicks: 1
  targetPriority:
    - AWC
    - CCA
    - air_platform
    - ground_target
  reengagePolicy:
    mode: after-miss
    minDelayTicks: 10
```

2. 扩展 `HybridPlan`：

- 增加 `engagementMode`、`salvoSizePerTarget`、`maxConcurrentLaunches`、`launchSpacingTicks`、`targetPriority`、`reengagePolicy`。
- 将 `selectStrikeAssetId()` 改为 `selectStrikeAssetIds()`。
- 让目标选择返回目标队列，而不是只面向一个目标生成一发。

3. 调整 command ledger：

- 当前 `strike:${targetId}` 会压制同一目标后续发射。
- 饱和打击需要改成 `strike:${targetId}:${assetId}:${salvoId}`。
- 同时保留目标级冷却，避免每 tick 无限加波次。

4. 实现 plan patch 应用链路：

- 慢 agent 输出 `mission_plan_patch`。
- reviewer 校验 patch。
- RuntimeManager 更新 session active plan revision。
- 快 executor 从新 revision 读取 `engagementMode: saturation`。

完成这些扩展后，用户要把想定执行逻辑改成饱和打击时，优先修改 Markdown plan 或让慢 planner 产出 plan patch，不需要再改 TypeScript 快执行代码。

## 当前边界

- 运行时航向、速度、高度由 runtime-agent 通过控制面命令闭环执行，不应写进 LaViC3DWEB 或 LaViCServiceRemix 的想定启动流程。
- 快执行器可以有代码约束，但任务意图应来自 plan。
- 慢决策可以复杂推理，但只能影响 active plan 或提出待审查建议，不能阻塞 tick，也不能绕过 reviewer 直接下发引擎命令。
- 所有下发命令必须进入 command ledger，用于幂等、回执关联和调试复盘。
