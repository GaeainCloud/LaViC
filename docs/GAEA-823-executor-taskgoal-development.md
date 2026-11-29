# GAEA-823 执行器与 TaskGoal 新通路开发文档

版本：v1
日期：2026-08-10
范围：LaViC-Mono `runtime-agent` 分支、`gaeactor-cli`、`gaeactor engine`

> 2026-08-17 实现语义补充：当前部分 `AgentDirectAdapter` 动作虽然绕过 `/PoiCmd`，仍会通过 `Instagent::do_action_ex` 执行 `axnScript`，不能称为“绕过脚本”。真正无脚本的物理效果执行方案见《[原生 Effect Executor 开发设计文档](native-effect-executor-development-design.md)》。在该方案实施前，应将这类动作理解为 `direct_action_script` 过渡态。

## 1. 背景

当前 TaskGoal 与执行器链路的问题集中在参数契约、执行通路和状态闭环三处：

- 执行器参数没有统一、稳定、机器可读的 gaeactor 参数契约。
- 参数从 TaskGoal 到 TODO、runtime executor、control plane、`/PoiCmd.axnVars` 的过程中多次转换，容易出现字段名、类型、层级、顺序不一致。
- 动态 action 虽然常被标记为 `poiCmd`，但实际下发路径仍可能由“是否有参数”决定，接口选择不够显式。
- command accepted、running、succeeded、busy 等状态来源不同，TaskGoal 容易把“被接收”误认为“执行成功”。
- 单个 TaskGoal 当前只绑定一个 `executorId`；多执行器需要通过多个 TaskGoal 和 `dependsOn` 表达。

因此建议新增一条 Agent 专用执行通路，并通过 `gaeactor-cli` 隔离 `runtime-agent` 和 gaeactor C++/dynamics 细节。

## 2. 设计目标

本次开发目标：

- `runtime-agent` 只负责 Agent 规划、TaskGoal 编排、依赖、优先级、状态推进和重规划。
- `gaeactor-cli` 作为 Agent-facing control plane，负责协议隔离、schema 校验、contract tooling、legacy bridge、审计、trace 和 dry-run。
- `gaeactor engine` 作为仿真执行权威，负责执行器真实可用性、contract 权威来源、dynamics 调用、command ledger 和 events。
- 保留旧通路 `/PoiCmd -> axnVars -> axnScript -> dynamics`，新通路先并行灰度。
- 把执行器从“可调用 action”升级为“Agent 可规划、可校验、可观测、可安全调用的能力单元”。

不在第一阶段处理：

- 不把单个 TaskGoal 改成内置多个 executor。多执行器仍通过多个 TaskGoal 加 `dependsOn` 表达。
- 不一次性直连所有旧脚本动作。复杂脚本先标记为 `script_only`。
- 不让 `gaeactor-cli` 成为仿真状态权威。CLI 只做缓存、校验、转发、审计和观察。

## 3. 总体架构

推荐拆成三层：

```text
runtime-agent
  负责 TaskGoal 生成、编排、依赖、优先级、重规划、状态推进

gaeactor-cli
  负责 Agent-facing API、schema、contract tooling、legacy bridge、audit、trace、dry-run

gaeactor engine
  负责 executor 真实可用性、contract 来源、dynamics 执行、command ledger、events
```

新 Agent 通路：

```text
runtime-agent
  -> gaeactor-cli /executors
  -> gaeactor-cli /executors/{executorId}/contract
  -> gaeactor-cli /commands/validate
  -> gaeactor-cli /commands
  -> gaeactor-cli /commands/{commandId}
  -> gaeactor-cli /commands/{commandId}/events

gaeactor-cli
  -> gaeactor engine /AgentExecutors
  -> gaeactor engine /AgentExecutors/{executorId}/contract
  -> gaeactor engine /AgentCommand/validate
  -> gaeactor engine /AgentCommand
  -> gaeactor engine /AgentCommand/{commandId}
  -> gaeactor engine /AgentCommand/{commandId}/events
```

兼容旧通路：

```text
runtime-agent
  -> gaeactor-cli canonical command
  -> LegacyPoiCmdAdapter
  -> gaeactor engine /PoiCmd
```

这样 `runtime-agent` 永远只面对统一的 canonical command 协议；direct 动作和 legacy script 动作由 contract 与 CLI adapter 隔离。

## 4. 核心协议

### 4.1 Executor Catalog

用途：给 Agent 和 `runtime-agent` 做“可用执行器选择”。它描述当前能选什么、如何分类、适合哪个 agent、是否可用、contract 在哪里。

CLI 对外接口：

```text
GET /executors?agentId=xxx&scope=available&view=tree
GET /executors?scope=all&view=flat
```

engine 内部接口：

```text
GET /AgentExecutors
```

返回示例：

```json
{
  "catalogVersion": "2026-08-10T12:00:00Z",
  "etag": "executor-catalog-001",
  "view": "tree",
  "nodes": [
    {
      "categoryId": "uav.flight_control",
      "name": "飞行控制",
      "children": [
        {
          "executorId": "exec.uavctbr.point_flight",
          "name": "定点飞行",
          "agentId": "10001",
          "agentInstanceId": "uav-observer-01",
          "agentName": "Observer 01",
          "agentNameI18n": "巡查无人机 01",
          "agentType": "UAVCTBR",
          "actionKeyword": "uavctbr_point_flight",
          "availability": {
            "available": true,
            "reason": null
          },
          "invocationKind": "repeatable",
          "riskLevel": "medium",
          "contractRef": "contract.uavctbr.point_flight.v1"
        }
      ]
    }
  ]
}
```

设计要求：

- `scope=available` 只返回当前可调用 executor。
- `scope=all` 返回不可用 executor，并带 `availability.reason`，用于诊断。
- `view=tree` 面向 Agent 和 UI；`view=flat` 面向程序缓存、diff 和测试。
- catalog 必须有 `catalogVersion` 或 `etag`，方便 `runtime-agent` 判断是否刷新 prompt 中的 executor 摘要。

### 4.2 Executor Contract

用途：描述某个 executor 如何调用、参数如何校验、参数如何转换、调用语义是什么、资源如何占用、如何判断成功。

CLI 对外接口：

```text
GET /executors/{executorId}/contract
```

engine 内部接口：

```text
GET /AgentExecutors/{executorId}/contract
```

示例：

```json
{
  "contractId": "contract.uavctbr.point_flight.v1",
  "contractVersion": 1,
  "executorId": "exec.uavctbr.point_flight",
  "name": "定点飞行",
  "agentId": "10001",
  "agentInstanceId": "uav-observer-01",
  "agentName": "Observer 01",
  "agentNameI18n": "巡查无人机 01",
  "agentType": "UAVCTBR",
  "actionKeyword": "uavctbr_point_flight",
  "dynKeyword": "UAVCTBR",
  "dynMode": 20,
  "dispatch": {
    "kind": "direct",
    "directCapable": true,
    "legacyFallback": false
  },
  "invocation": {
    "kind": "repeatable",
    "idempotency": "replace_latest",
    "concurrency": "exclusive_per_agent",
    "cooldownMs": 0,
    "maxInvocations": null,
    "requiresCompletionBeforeNext": false,
    "retryPolicy": {
      "agentMayRetry": true,
      "retryRequiresNewCommandId": false
    }
  },
  "paramSchema": {
    "type": "object",
    "additionalProperties": false,
    "required": ["point_lon", "point_lat", "point_hgt"],
    "properties": {
      "point_lon": { "type": "number", "minimum": -180, "maximum": 180 },
      "point_lat": { "type": "number", "minimum": -90, "maximum": 90 },
      "point_hgt": { "type": "number", "minimum": 0 }
    }
  },
  "paramMapping": {
    "normalizedFields": ["point_lon", "point_lat", "point_hgt"],
    "orderedParams": ["point_lon", "point_lat", "point_hgt"]
  },
  "resourceBinding": {
    "scope": "agent",
    "resourceIds": ["agent:10001"],
    "lockPolicy": "exclusive"
  },
  "preconditions": [
    "agent.alive == true"
  ],
  "effects": [
    { "type": "mode_change", "target": "UAVCTBR", "mode": 20 }
  ],
  "successCriteria": {
    "type": "state_or_event",
    "events": ["mode_changed"],
    "timeoutMs": 5000
  },
  "riskLevel": "medium",
  "requiresApproval": false,
  "source": {
    "type": "generated_from_agent_config",
    "agentConfig": "UAVCTBR.json"
  }
}
```

### 4.3 调用类型

`invocation.kind` 建议固定为：

```text
one_shot
  一次性动作，例如导弹发射、释放载荷、自毁。

repeatable
  可重复更新动作，例如定点飞行、设置航向、设置速度。

continuous
  连续控制动作，例如持续跟踪、巡航保持。

stateful
  有开始/暂停/恢复/停止生命周期的动作，例如巡逻任务。

script_only
  暂时不能直连 dynamics，只能走 legacy bridge 到 /PoiCmd。
```

一次性动作示例：

```json
{
  "invocation": {
    "kind": "one_shot",
    "idempotency": "non_idempotent",
    "concurrency": "exclusive_per_agent",
    "maxInvocations": 1,
    "requiresCompletionBeforeNext": true,
    "resourceEffects": [
      { "resource": "munition", "effect": "consume", "amount": 1 }
    ],
    "retryPolicy": {
      "agentMayRetry": false,
      "retryRequiresNewCommandId": true
    }
  },
  "riskLevel": "high",
  "requiresApproval": true
}
```

语义要求：

- `one_shot + non_idempotent` 不能因为没等到反馈就自动重发。
- `repeatable + replace_latest` 可以用新 command 替代旧控制目标。
- `script_only` 仍然允许 Agent 选择，但执行时由 CLI legacy bridge 适配。

### 4.4 Agent Command

用途：把 TaskGoal 选中的 executor 与结构化参数提交给执行层。

校验接口：

```text
POST /commands/validate
```

请求：

```json
{
  "commandId": "cmd-001",
  "taskGoalId": "tg-001",
  "executorId": "exec.uavctbr.point_flight",
  "contractId": "contract.uavctbr.point_flight.v1",
  "agentId": "10001",
  "params": {
    "point_lon": 120.1,
    "point_lat": 30.2,
    "point_hgt": 80
  },
  "dryRun": true
}
```

响应：

```json
{
  "valid": true,
  "commandId": "cmd-001",
  "contractId": "contract.uavctbr.point_flight.v1",
  "normalizedParams": {
    "point_lon": 120.1,
    "point_lat": 30.2,
    "point_hgt": 80
  },
  "orderedParams": [120.1, 30.2, 80],
  "dispatchPlan": {
    "adapter": "AgentDirectAdapter",
    "engineEndpoint": "/AgentCommand"
  },
  "errors": []
}
```

执行接口：

```text
POST /commands
```

响应必须区分 accepted 和最终结果：

```json
{
  "accepted": true,
  "commandId": "cmd-001",
  "state": "dynamics_accepted",
  "message": "command accepted by dynamics"
}
```

状态接口：

```text
GET /commands/{commandId}
GET /commands/{commandId}/events
```

command 状态建议：

```text
received
validated
normalized
dispatching
dynamics_accepted
running
succeeded
failed
rejected
timeout
cancelled
```

## 5. runtime-agent 开发设计

### 5.1 新增模块

```text
ExecutorCatalogClient
  从 gaeactor-cli 获取 /executors，支持 etag/version 缓存、失败降级、只读本地快照。

ExecutorContractStore
  按 executorId/contractId 缓存 contract，处理 version 变更、过期、schema 兼容。

TaskGoalExecutorBinder
  校验 TaskGoal.executorId 是否来自 catalog，并绑定 contractId。

TaskGoalParamBuilder
  只生成 contract paramSchema 允许的语义参数，不生成 /PoiCmd.axnVars。

AgentCommandClient
  调用 /commands/validate、/commands、/commands/{id}、/events。

TaskGoalOutcomeAdapter
  把 command state/event 映射成 TaskGoal state、journal、replan reason。
```

### 5.2 TaskGoal 数据扩展

建议在 TaskGoal 内部增加：

```json
{
  "executorId": "exec.uavctbr.point_flight",
  "contractId": "contract.uavctbr.point_flight.v1",
  "executorParams": {},
  "commandId": "cmd-001",
  "dispatchState": "waiting_engine_feedback",
  "lastCommandState": "running",
  "dispatchAdapter": "AgentDirectAdapter"
}
```

兼容要求：

- `contractId` 可选，旧 TaskGoal 没有时由 binder 补齐。
- `commandId` 只在已提交 command 后存在。
- active loop 不再根据 dispatch accepted 直接 `succeeded`，而是进入 `waiting_engine_feedback`。

### 5.3 Agent prompt 输入变化

旧输入偏向“动作描述 + 宽松参数”，新输入应改成：

```text
可用执行器摘要：
- executorId
- name/category
- invocationKind
- riskLevel
- availability
- contractRef
- 参数摘要
- 前置条件摘要
- 成功判定摘要
```

Agent 输出仍然是 TaskGoal patch，但需要约束：

- `executorId` 必须来自 catalog。
- `executorParams` 只能包含 contract 允许字段。
- 高风险 `requiresApproval=true` 的 executor 不能自动执行，需进入人工确认或策略审批。
- `script_only` 可以生成 TaskGoal，但执行时走 CLI legacy bridge。

### 5.4 状态映射

```text
validate failed
  -> TaskGoal replan_required 或 blocked，reason=parameter_invalid/precondition_failed

command accepted / dynamics_accepted / running
  -> TaskGoal waiting_engine_feedback

command succeeded
  -> TaskGoal succeeded

command failed / rejected
  -> TaskGoal failed 或 replan_required，按 retryPolicy 决定

command timeout
  -> TaskGoal manual_required 或 replan_required，按 invocation.kind 决定

one_shot timeout
  -> 默认 manual_required，不自动重发

repeatable timeout
  -> 可按 retryPolicy 重试或生成 replacement command
```

## 6. gaeactor-cli 开发设计

### 6.1 服务模块

```text
ApiServer
  暴露 /executors、/commands、/events。

ProtocolSchemas
  定义 ExecutorCatalog、ExecutorContract、AgentCommand、CommandStatus、CommandEvent。

EngineClient
  访问 gaeactor engine 新接口。

CatalogCache
  缓存 engine catalog，支持 etag、ttl、force refresh。

ContractTooling
  contract generate/lint/diff/validate/test。

AgentDirectAdapter
  转发 directCapable command 到 engine /AgentCommand。

LegacyPoiCmdAdapter
  将 canonical command 转换成旧 /PoiCmd 或 /AgentAction。

AuditLogger
  记录 commandId、taskGoalId、actor、params hash、result、traceId。

TraceService
  聚合 command events，支持 query/subscribe。
```

### 6.2 CLI 命令

建议新增：

```text
gaeactor serve --engine-url http://127.0.0.1:xxxx
gaeactor executors list --view tree
gaeactor executors get <executorId>
gaeactor contracts get <executorId>
gaeactor contracts validate <contract-file>
gaeactor contracts lint
gaeactor contracts diff <old> <new>
gaeactor contracts test --golden ./contracts/golden
gaeactor command validate <command-file>
gaeactor command run <command-file>
gaeactor command status <commandId>
gaeactor trace command <commandId>
```

### 6.3 Legacy Bridge

`script_only` 或未 direct 化的动作由 CLI 转换：

```text
canonical command
  -> contract dispatch.kind=legacy_poi_cmd
  -> normalize params
  -> build /PoiCmd body
  -> stringify axnVars
  -> engine /PoiCmd
  -> normalize response to CommandStatus
```

要求：

- legacy bridge 只能作为兼容层，不能让 `runtime-agent` 重新感知 `axnVars`。
- bridge 需要 golden case 保护，确保参数字段、大小写、数组顺序、JSON stringify 形式稳定。
- 对 non-idempotent 动作，bridge 必须支持 commandId 幂等检查，避免重复发射类操作。

## 7. gaeactor engine 开发设计

### 7.1 新增模块

```text
ActionContractRegistry
  从 agent config、vardefs、axnScript metadata、dynamics adapter 加载或生成 contract。

ExecutorCatalogService
  聚合当前 agent 实例、action contract、availability、category tree。

AgentCommandValidator
  校验 executor 是否存在、agent 是否 alive、参数 schema、前置条件、调用语义、资源约束。

AgentCommandNormalizer
  将语义 params 转成 normalizedParams，再按 paramMapping 生成 orderedParams。

AgentDirectExecutor
  对 directCapable 动作调用 dynamics.prepare_and_shift_mode 或等价直接接口。

AgentCommandLedger
  按 commandId 记录 state、taskGoalId、executorId、contractId、params hash、error、events。

AgentCommandEventBus
  产生命令生命周期事件，供 status/events 接口读取。
```

### 7.2 Engine HTTP 接口

```text
GET  /AgentExecutors
GET  /AgentExecutors/{executorId}/contract
POST /AgentCommand/validate
POST /AgentCommand
GET  /AgentCommand/{commandId}
GET  /AgentCommand/{commandId}/events
```

### 7.3 Ledger 状态机

```text
received
  -> validated
  -> normalized
  -> dispatching
  -> dynamics_accepted
  -> running
  -> succeeded | failed | timeout | cancelled

received
  -> rejected
```

写入要求：

- 每次状态变化都写 event。
- event 包含 `commandId`、`taskGoalId`、`state`、`timestamp`、`reason/error`。
- params 建议只存 hash 或脱敏摘要，避免日志过大或泄露。
- 对 `one_shot + non_idempotent`，重复 commandId 必须返回已有 ledger 结果，不能重复执行。

### 7.4 Direct 与 Legacy 边界

direct 动作：

```text
contract.directCapable=true
  -> validate params
  -> normalize params
  -> build orderedParams
  -> call dynamics directly
  -> ledger/events
```

legacy 动作：

```text
contract.dispatch.kind=legacy_poi_cmd 或 script_only
  -> engine 保持旧 /PoiCmd
  -> CLI bridge 负责 canonical command 到 /PoiCmd 的转换
```

engine 保留权威职责：

- agent 是否存在；
- agent 是否 alive；
- dynamics/mode 是否支持；
- 参数最终能否被 dynamics 接收；
- 弹药、资源、仿真状态是否真实变化；
- command 是否最终 succeeded/failed。

## 8. LaViC 参数类型处理

LaViC 当前涉及参数类型：

```text
Number
Interger
String
Strings
Bytes
Position
Location
Waypoints
```

建议 contract 层统一映射为 canonical params：

| LaViC 类型 | Canonical 表达 | 校验重点 | Legacy bridge 重点 |
| --- | --- | --- | --- |
| Number | JSON number | 范围、精度、单位 | 某些旧接口是否要求 string |
| Interger | JSON integer | 拼写兼容、整数性、范围 | 旧接口字段名和类型 |
| String | JSON string | 枚举、非空、大小写 | 字段名大小写 |
| Strings | string[] | 数组长度、元素类型 | 是否需要拼接或嵌套 |
| Bytes | base64 string 或 byte array | 编码格式、长度 | 是否需要 base64/stringify |
| Position | object 或 fixed tuple | 坐标系、x/y/z 顺序 | 是否转数组 |
| Location | object 或 fixed tuple | lon/lat/hgt 顺序、单位 | object -> array -> string array -> axnVars |
| Waypoints | Location[] | 点数量、每点结构 | 是否转二维数组或 JSON string |

关键要求：

- Agent 只能生成 canonical params，不直接生成 `/PoiCmd.axnVars`。
- `paramMapping` 必须声明最终 orderedParams 或 legacy body 的映射规则。
- `Location`、`Waypoints`、`Bytes` 必须有 golden cases。
- `Interger` 需要兼容当前拼写，但新 schema 内部建议归一为 `integer`。

## 9. 分阶段开发计划

### 阶段 1：协议与 CLI mock 闭环

交付：

- 定义 `ExecutorCatalog`、`ExecutorContract`、`AgentCommand`、`CommandStatus`、`CommandEvent` schema。
- `gaeactor-cli` 提供 mock `/executors`、`/contracts`、`/commands/validate`、`/commands`、`/commands/{id}`。
- `runtime-agent` 新增 `ExecutorCatalogClient`、`ExecutorContractStore`、`AgentCommandClient`，先接 mock。

通过条件：

- TaskGoal 能从 catalog 选择 executor。
- validate 失败能进入 replan/blocked。
- command accepted 后 TaskGoal 进入 `waiting_engine_feedback`，不直接 success。

### 阶段 2：engine 只读 catalog/contract

交付：

- engine 实现 `/AgentExecutors` 与 `/AgentExecutors/{executorId}/contract`。
- contract 先覆盖 1 到 2 个典型 direct 动作，例如定点飞行。
- 复杂动作标记 `script_only`。
- CLI 从 engine 拉真实 catalog，并保留 mock fallback。

通过条件：

- catalog 能反映当前 agent availability。
- contract 包含 `invocation`、`paramSchema`、`paramMapping`、`resourceBinding`、`successCriteria`。
- `runtime-agent` prompt 中可见执行器摘要，不再暴露 `/PoiCmd.axnVars`。

### 阶段 3：validate-only

交付：

- engine 实现 `/AgentCommand/validate`。
- CLI 转发 validate，并统一 error shape。
- runtime-agent 在执行前必须 validate。

通过条件：

- 缺字段、类型错误、枚举错误、额外字段、前置条件失败都能返回结构化错误。
- `one_shot` 高风险动作在无审批时不能进入 execute。
- validate 不改变仿真状态。

### 阶段 4：direct execute

交付：

- engine 实现 `/AgentCommand`。
- directCapable 动作绕过 `/PoiCmd` 直连 dynamics。
- ledger 写入 command 状态。
- runtime-agent 使用 commandId 跟踪 TaskGoal。

通过条件：

- direct 动作 accepted 后只进入 `waiting_engine_feedback`。
- engine 最终事件能推动 TaskGoal succeeded/failed。
- 重复 commandId 不重复执行。

### 阶段 5：events 与 trace

交付：

- engine 实现 `/AgentCommand/{commandId}` 与 `/events`。
- CLI 提供 `trace command` 与事件订阅。
- runtime-agent 支持轮询或订阅更新 TaskGoal。

通过条件：

- 可以看到完整 command 生命周期。
- timeout、failed、rejected 均能映射为 TaskGoal 合理状态。
- 诊断信息足够定位参数校验、adapter、engine 执行失败点。

### 阶段 6：legacy bridge 收口

交付：

- CLI 实现 canonical command 到 `/PoiCmd` 的 bridge。
- `runtime-agent` 不再直接调用 `/PoiCmd`。
- golden cases 覆盖 legacy 参数转换。

通过条件：

- 旧 action 仍可执行。
- 新 direct action 与 legacy action 对 `runtime-agent` 呈现同一种 command 协议。
- 可通过 feature flag 回退到旧 runtime-agent 直连控制面。

## 10. 风险与回滚

主要风险：

- contract 与 engine 真实 dynamics 参数不一致。
- `script_only` legacy bridge 参数转换不完整。
- accepted 被误当作 succeeded，导致 TaskGoal 过早完成。
- `one_shot` 动作重试造成重复执行。
- CLI cache 返回过期 availability。

控制措施：

- 所有 directCapable contract 必须有 validate、execute、golden case。
- `one_shot` 默认禁止自动重试。
- runtime-agent 状态机强制 accepted -> waiting feedback。
- CLI cache 带 etag/ttl，execute 前以 engine validate 为准。
- 新通路通过 feature flag 灰度。

建议 feature flags：

```text
RUNTIME_AGENT_EXECUTOR_CONTROL_PLANE=legacy|cli
GAEACTOR_CLI_LEGACY_BRIDGE=off|on
GAEACTOR_DIRECT_COMMANDS=off|on
```

回滚策略：

- runtime-agent 可切回 legacy control plane。
- CLI 可关闭 direct adapter，仅保留 legacy bridge。
- engine 保留 `/PoiCmd` 不变，不影响旧 LaViC 调用。

## 11. 建议任务拆分

1. 协议包：定义 `ExecutorCatalog`、`ExecutorContract`、`AgentCommand`、`CommandStatus`、`CommandEvent` schema。
2. gaeactor-cli mock server：实现 mock catalog、contract、validate、execute、status、events。
3. runtime-agent client 接入：新增 catalog、contract、command client 与 TaskGoal 状态映射。
4. engine catalog/contract：实现只读 `/AgentExecutors` 与 contract registry。
5. engine validate：实现参数、前置条件、调用类型、资源约束校验。
6. engine direct execute：实现 directCapable 动作的 `/AgentCommand`。
7. command ledger/events：实现状态持久与事件查询。
8. CLI legacy bridge：实现 script_only 到 `/PoiCmd` 的兼容转换。
9. golden tests：补齐 LaViC 参数转换和 command envelope 测试。
10. 灰度开关与回滚：加 feature flag、日志、诊断命令。

## 12. 开发交付标准

第一版可认为开发完成的标准：

- `runtime-agent` 只通过 `gaeactor-cli` 调用 executor catalog、contract、validate、command、status。
- `gaeactor-cli` 能同时处理 direct 和 legacy 两类 executor，但对外暴露统一 command 协议。
- `gaeactor engine` 提供 executor/contract 权威来源，并至少支持一个 directCapable 动作完整闭环。
- TaskGoal 不再把 command accepted 视为 success，而是等待 command status/event。
- `one_shot`、`repeatable`、`script_only` 三类调用语义在 contract 中可机器读取。
- `Number / Interger / String / Strings / Bytes / Position / Location / Waypoints` 参数有明确 canonical 表达和 mapping 规则。
- legacy `/PoiCmd.axnVars` 不再散落在 `runtime-agent` 内部。
