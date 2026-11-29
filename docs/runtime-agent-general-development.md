# runtime-agent 通用开发完善文档（无想定状态版）

## 1. 文档目标

本文档定义 runtime-agent 平台的通用决策执行闭环。文档只描述平台级能力、模块边界、接口契约、状态机和验收标准，不包含任何具体想定的实体编号、当前资源状态、demo 轮次或领域业务细节。

本文档面向后续开发实现，目标是保证：

- agent 只负责识别世界、分析态势、生成任务目标和命令意图。
- 平台负责目标管理、资源锁定、命令下发、状态记录、反馈等待和结果判定。
- 引擎负责真实执行、物理状态变化和世界状态更新。
- dispatch ACK 与执行完成反馈明确拆分。
- 文档保持无状态，只描述可复用能力。

## 2. 非目标

本文档不描述：

- 任意具体想定的火源、飞机、弹药、目标编号或当前状态。
- 任意 demo 的固定执行轮次或临时数据。
- 视觉稿布局细节。
- 领域规则，例如某类目标的 HP、弹药效果或复查规则。

领域规则应放入独立想定需求文档，通用文档只引用抽象接口和验收原则。

## 3. 权责边界

### 3.1 Agent

Agent 负责决策生成：

- 读取平台提供的世界摘要、事件摘要、历史记忆、可用执行器目录。
- 判断当前是否需要生成任务目标。
- 生成 TaskGoal、命令意图、风险说明和成功条件。
- 给出资源选择建议，但不直接占用资源。

Agent 不负责：

- 直接调用引擎。
- 修改世界状态。
- 扣减资源、弹药、HP 或位置。
- 判定真实执行已经完成。

### 3.2 平台

平台负责执行编排：

- 接收 TaskGoal。
- 校验权限、参数、风险和依赖。
- 将 TaskGoal 编译为 DispatchPlan。
- 读取 ExecutorCatalog。
- 执行资源锁定。
- 写入 CommandLedger。
- 通过 ControlPlane 下发命令。
- 记录 ACK。
- 等待引擎事件或世界快照。
- 通过 PlatformOutcomeEvaluator 判定等待、完成、失败或重规划。
- 将结果回写 TaskGoalGraph、Blackboard 和 API 投影。

平台不负责伪造真实世界变化。平台可以记录资源锁和命令状态，但真实执行结果只能来自引擎反馈。

### 3.3 引擎

引擎负责真实执行：

- 接受或拒绝命令。
- 执行动作。
- 推进仿真时间。
- 更新世界状态。
- 输出执行事件和快照。

世界状态权威源是引擎。平台和 agent 只能观察、记录、分析和调度。

## 4. 通用主链路

```text
WorldSnapshot / EngineEvent
-> AgentDecisionInput
-> TaskGoal / DecisionIntent
-> TaskGoal validation
-> DispatchPlan
-> ResourceLock
-> CommandLedger
-> ControlPlane dispatch
-> Engine ACK
-> Engine feedback / next WorldSnapshot
-> PlatformOutcome
-> TaskGoal result / wait / replan
-> Next decision cycle
```

关键原则：

- TaskGoal 表示目标，不表示执行已经发生。
- DispatchPlan 表示平台准备下发的计划。
- CommandLedger 表示平台已经或准备下发的命令账本。
- ACK 表示命令被控制面或引擎接受，不表示任务完成。
- PlatformOutcome 表示平台基于反馈得出的结果判定。

## 5. 核心数据模型

### 5.1 TaskGoal

TaskGoal 是 agent 生成的目标意图。

建议字段：

```text
taskGoalId
objective
ownerAgentId
authorityLevel
inputRefs
decisionReason
executorIntent
preconditions
successCriteria
riskHints
state
createdAtTick
updatedAtTick
sourceAgentRunId
revision
```

建议状态：

```text
proposed
validating
validated
dispatch_planned
waiting_approval
ready_to_dispatch
waiting_engine_ack
waiting_engine_feedback
feedback_received
outcome_evaluated
succeeded
failed
replan_required
cancelled
escalated
```

兼容旧状态时要避免语义误导。旧的 `executing` 在用户可见层应明确表达为“等待引擎反馈”或“引擎执行中”，不能表达为 agent 正在执行。

### 5.2 DispatchPlan

DispatchPlan 是平台从 TaskGoal 编译出的下发计划。

建议字段：

```text
dispatchPlanId
taskGoalId
executorId
actionKeyword
targetRefs
resourceSelectors
params
riskLevel
approvalRequired
semanticKey
snapshotRef
```

DispatchPlan 只在平台内生成和校验，不直接代表引擎已接受。

### 5.3 CommandLedgerEntry

CommandLedgerEntry 是命令生命周期的唯一追踪记录。

建议字段：

```text
commandId
taskGoalId
dispatchPlanId
semanticKey
snapshotRef
targetRefs
resourceIds
status
dispatchAttempt
ack
feedbackRefs
outcome
createdAt
updatedAt
```

建议状态：

```text
planned
resources_locked
dispatching
engine_accepted
engine_rejected
waiting_feedback
feedback_received
completed
failed
replan_required
timeout
cancelled
```

状态规则：

- `engine_accepted` 只表示命令被接受。
- `waiting_feedback` 表示平台仍在等待引擎执行结果。
- `completed` 必须由反馈判定产生。
- `failed` 必须记录失败来源和 evidenceRefs。

### 5.4 ResourceLock

ResourceLock 表示平台层资源占用。

建议字段：

```text
lockId
resourceId
resourceType
heldByCommandId
heldByTaskGoalId
targetRefs
status
createdAtTick
expiresAtTick
releaseReason
```

资源锁规则：

- dispatch 前必须锁资源。
- dispatch rejected 后释放资源。
- engine accepted 后继续保持锁。
- completed、failed、timeout、cancelled 后释放或转移资源。
- 锁状态应投影到 Blackboard 和 API，供后续 agent 决策读取。

### 5.5 EngineFeedback

EngineFeedback 表示引擎事件或快照引用。

建议字段：

```text
feedbackId
commandId
type
snapshotRef
eventCursor
payload
simTime
receivedAt
```

EngineFeedback 不能被平台伪造为真实执行结果。

### 5.6 PlatformOutcome

PlatformOutcome 是平台基于反馈对 TaskGoal 或 command 的结果判定。

建议字段：

```text
outcomeId
taskGoalId
commandId
result
reason
evidenceRefs
nextAction
```

建议结果：

```text
waiting
succeeded
failed
replan_required
manual_required
```

## 6. 模块完善要求

### 6.1 TaskGoal active mode

需要补齐：

- TaskGoal 到 DispatchPlan 的 active mode 转换。
- TaskGoalGraph 作为目标状态写入口。
- TaskGoal 的状态变化必须能追溯到 agent run、dispatch、ACK、feedback 或 outcome。
- 兼容 TODO 时，TODO 只能作为投影或过渡层，不能与 TaskGoal 争夺目标真相源。

### 6.2 CommandLedger

建议新增：

```text
runtime-agent/src/runtime/command-ledger.ts
```

职责：

- 创建命令记录。
- 根据 semanticKey 防重复下发。
- 记录 dispatch attempt。
- 记录 ACK。
- 关联引擎反馈。
- 输出状态给 Blackboard、API 和 UI。

### 6.3 ResourceLock 主流程接入

ResourceLockManager 需要接入 dispatch 前后：

- DispatchPlan 生成后检查资源可用性。
- dispatch 前锁资源。
- ACK rejected 释放资源。
- waiting_feedback 期间保持锁。
- outcome 终态后释放资源。

### 6.4 ExecutorCatalog

ExecutorCatalog 需要从控制面或引擎快照生成稳定能力目录。

字段应包含：

```text
executorId
engineAction
instanceSelector
paramSchema
availability
riskLevel
resourceBindingPolicy
updatedAtTick
catalogVersion
```

能力目录必须支持：

- 按 agent 权限过滤。
- 按资源可用性过滤。
- 参数 schema 校验。
- 风险等级门禁。
- 版本化和可追踪刷新。

### 6.5 ACK 与 feedback 拆分

必须明确两条路径：

```text
dispatch result -> ACK
engine event / snapshot -> execution feedback
```

ACK 只影响命令是否进入 `waiting_feedback` 或失败路径。任务完成只能由 feedback evaluator 判定。

### 6.6 PlatformOutcomeEvaluator

建议新增：

```text
runtime-agent/src/runtime/platform-outcome-evaluator.ts
```

职责：

- 输入 CommandLedgerEntry、EngineFeedback、WorldSnapshot。
- 读取 TaskGoal successCriteria。
- 输出 PlatformOutcome。
- 统一处理成功、失败、等待、重规划和人工介入。

## 7. API 与可视化投影

平台至少需要提供这些查询投影：

```text
TaskGoal current state
CommandLedger entries
ResourceLock current state
Latest EngineFeedback refs
PlatformOutcome history
ExecutorCatalog current version
```

UI 只展示用户友好的闭环状态：

```text
决策已生成
平台已规划
资源已锁定
命令已下发
引擎已接受
等待执行反馈
平台已判定结果
需要下一轮决策
```

UI 不应展示内部调试词作为主状态，例如 shadow mode、loop minimal、raw trace 等。

## 8. 验收标准

- agent 不直接执行命令，不直接修改世界状态。
- dispatch accepted 不会直接导致 TaskGoal succeeded。
- 每个下发命令都有 CommandLedger 记录。
- 同一资源不能被两个未完成命令同时占用。
- completed / failed 必须能追溯到引擎反馈或超时策略。
- 重启或重复 tick 不应导致同一 semanticKey 重复下发。
- API 能查询 TaskGoal、CommandLedger、ResourceLock、Outcome 的当前投影。
- 通用开发文档不包含具体想定状态。

## 9. 测试设计

| 用例ID | 场景 | 输入 | 预期 | 优先级 |
|---|---|---|---|---|
| DEV-TC-01 | TaskGoal 转 DispatchPlan | 合法 TaskGoal 与可用 executor | 生成 DispatchPlan | P0 |
| DEV-TC-02 | ACK 不等于完成 | dispatch 返回 accepted | CommandLedger 进入 waiting_feedback，TaskGoal 不 succeeded | P0 |
| DEV-TC-03 | 资源锁冲突 | 同一 resourceId 被未完成命令占用 | 第二个计划被阻塞或重规划 | P0 |
| DEV-TC-04 | dispatch rejected | 控制面拒绝命令 | ledger failed/replan_required，资源释放 | P0 |
| DEV-TC-05 | feedback 成功归因 | 引擎反馈满足 successCriteria | TaskGoal succeeded，资源释放 | P0 |
| DEV-TC-06 | feedback 不满足成功条件 | 引擎反馈未达成目标 | TaskGoal replan_required 或 waiting | P0 |
| DEV-TC-07 | 重复 semanticKey | 同一输入重复规划 | 不重复下发，复用已有 command | P0 |
| DEV-TC-08 | 超时无反馈 | ACK 后超过等待窗口 | timeout/manual_required/replan_required | P1 |

测试通过条件：

- P0 测试全部通过。
- ACK 与 feedback 分离路径覆盖。
- 资源锁释放和重复下发防护覆盖。
- 所有 completed 状态都能关联 evidenceRefs。

## 10. 开发顺序

建议按以下顺序实施：

1. 定义通用状态词和核心类型。
2. 实现 CommandLedger。
3. 将 ResourceLock 接入 dispatch 前后。
4. 修改 dispatch accepted 后的状态处理，不再直接 completed。
5. 实现 PlatformOutcomeEvaluator。
6. 接入 TaskGoal active mode。
7. 增加 API 投影和 UI 友好状态。
8. 补齐单元测试和集成测试。
