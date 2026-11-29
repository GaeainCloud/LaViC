# 原生 Effect Executor 开发设计文档

版本：v1
日期：2026-08-17
状态：方案阶段，尚未实施代码改造
关联：GAEA-823 执行器与 TaskGoal 新通路

## 1. 背景与结论

当前 `runtime-agent -> AgentCommand` 通路已经避免由 LLM 生成 `/PoiCmd.axnVars`，但部分被标记为 `AgentDirectAdapter` 的动作仍通过 `Instagent::do_action_ex -> axnScript -> ChaiScript` 执行。

森林火灾投放动作就是该情况：`AgentCommand` 绕过了 `/PoiCmd`，却没有绕过想定 JSON 中的 `axnScript`。脚本再调用 `Agent._detach(...)`，最终才进入 C++ `Instagent::detach(...)`。

因此当前的 `direct` 同时表达了两种不同语义：

- 直达 engine 的 AgentCommand 接口，但仍执行 action script。
- 直接调用 dynamics 或原生 C++ 能力，不执行 action script。

这会误导 contract、状态机、测试和故障诊断。本方案引入独立的 `native_effect` 执行类型，将可复用的物理效果提升为类型化、可校验、可观测的 engine executor。

## 2. 当前实现基线

### 2.1 当前投放链路

```text
runtime-agent canonical TaskGoal params
  -> gaeactor-cli /commands
  -> engine /AgentCommand
  -> AgentDirectAdapter
  -> Instagent::do_action_ex(actionKeyword, params)
  -> InstagentAxnScript::reevaluate()
  -> ChaiScript axnScript
  -> Agent._detach(dynamicsKeyword, waypointPackKeyword)
  -> AgentHandle::detach(...)
  -> Instagent::detach(...)
```

### 2.2 现有脚本位置

脚本存放在想定 JSON 各实体的 `axns[].axnScript` 中。森林火灾灭火弹实体目前各自包含一份投放脚本，例如：

```javascript
Agent.variables["munition_status"].set("released");
Agent._set_speed(420.0);
Agent._detach("MissionDynamicsDefault", LaunchWpk);
Agent.dyn_set_mode("MissionDynamicsDefault", 0, num);
```

`Agent._detach` 是 ChaiScript 名称，底层由 C++ `AgentHandle::detach` 实现。

### 2.3 当前语义缺口

1. `AgentDirectAdapter` 只保证不走 `/PoiCmd`，不能证明没有运行脚本。
2. action script 可以忽略 `_detach` 返回值，继续更新状态变量或执行后续语句。
3. `DriverPool` 的 action dispatch 成功只表示找到了 action 并调用 `reevaluate()`。
4. `AgentHandle::detach` 返回 `bool`，但调用的 `Instagent::detach` 返回 `void`，内部失败无法完整向上传播。
5. 相同物理能力被复制进多个实体脚本，容易产生参数、顺序和错误处理差异。
6. 通过扫描 `axnScript` 推断 effect 只能作为 legacy 兼容手段，不能作为长期权威契约来源。

## 3. 术语和执行模式

后续 contract 和日志必须区分以下执行模式：

| 模式 | engine 入口 | 执行 action script | 说明 |
|---|---|---:|---|
| `legacy_script` | `/PoiCmd` | 是 | 旧参数桥和旧脚本链路 |
| `direct_action_script` | `/AgentCommand` | 是 | 绕过 `/PoiCmd`，仍调用 `do_action_ex` |
| `native_dynamics` | `/AgentCommand` | 否 | 直接调用 dynamics mode API |
| `native_effect` | `/AgentCommand` | 否 | 直接调用注册的原生物理效果 executor |

禁止继续用一个无细分的 `direct` 同时表示后三种模式。兼容期可以保留旧字段，但必须增加机器可读的 `executionMode`。

## 4. 设计目标

- `native_effect` 的执行过程不进入 `/PoiCmd`、`Instagent::do_action_ex` 或 ChaiScript。
- effect 使用稳定、类型化的 contract，不暴露想定脚本实现。
- engine 是 effect 前置条件、执行结果和物理状态的权威来源。
- command accepted、effect applied、platform observed 三种状态严格分离。
- runtime、CLI 和 LLM 不需要识别森林火灾、灭火弹等领域名称。
- 新想定通过声明 effect 和参数绑定接入，不修改 runtime TypeScript。
- legacy 脚本可以灰度保留，但不能在一次 one-shot command 中与原生 effect 双执行。

## 5. 非目标

- 本阶段不移除 ChaiScript 引擎，也不迁移所有历史 action。
- 本阶段不把复杂业务编排全部下沉为单个原生 effect。
- 本阶段不改变多步骤任务仍由多个 TaskGoal 和 `dependsOn` 表达的原则。
- 本阶段不让 runtime-agent 直接调用 `Instagent` 内部 API。

## 6. 目标架构

```text
runtime-agent
  TaskGoal / dependency / retry / platform evidence
          |
          v
gaeactor-cli
  canonical schema / auth / audit / forwarding
          |
          v
engine AgentCommand
  contract validation / idempotency / resource lock
          |
          v
NativeEffectRegistry
  effectKind -> NativeEffectExecutor
          |
          v
DetachEffectExecutor / future native effects
          |
          v
Instagent physical state + structured EffectResult
```

### 6.1 NativeEffectRegistry

engine 新增 effect registry，按稳定的 `effectKind` 解析 executor：

```text
detach
attach
destroy
activate_sensor
deactivate_sensor
transfer_resource
```

第一阶段只实现 `detach`，其他名称仅表示扩展方向，不作为本轮交付范围。

registry 职责：

- 注册 effect kind、版本和实现。
- 返回输入 schema、风险级别和可观测效果。
- 校验 effect 是否对指定实体可用。
- 创建执行上下文并调用 executor。
- 不包含想定名称、实体类型名称或 LLM 逻辑。

### 6.2 NativeEffectExecutor 接口

建议的抽象返回结构：

```text
validate(context, params) -> ValidationResult
execute(context, params)  -> EffectResult
observe(context, result)  -> EffectObservation
```

`execute` 不直接返回简单 `bool`，而返回结构化结果：

```json
{
  "applied": true,
  "effectKind": "detach",
  "effectVersion": 1,
  "resourceId": "203",
  "previousParentId": "101",
  "currentParentId": null,
  "dynamicsKeyword": "MissionDynamicsDefault",
  "waypointPackKeyword": "bomb_route_03",
  "error": null
}
```

失败时至少包含稳定错误码、可读消息、失败阶段以及是否发生状态变更。

## 7. Contract 设计

### 7.1 Native effect contract 示例

```json
{
  "contractId": "contract.effect.detach.agent.203.v1",
  "contractVersion": 1,
  "executorId": "exec.effect.detach.agent.203",
  "executionMode": "native_effect",
  "dispatch": {
    "kind": "native_effect",
    "directCapable": true,
    "legacyFallback": true
  },
  "effect": {
    "kind": "detach",
    "version": 1,
    "resourceBinding": "self"
  },
  "invocation": {
    "kind": "one_shot",
    "idempotency": "non_idempotent",
    "concurrency": "exclusive_per_resource",
    "requiresCompletionBeforeNext": true
  },
  "paramSchema": {
    "type": "object",
    "additionalProperties": false,
    "required": [
      "resourceId",
      "dynamicsKeyword",
      "waypointPackKeyword",
      "targetLocation"
    ],
    "properties": {
      "resourceId": { "type": "string", "const": "203" },
      "expectedParentId": { "type": "string" },
      "dynamicsKeyword": { "type": "string" },
      "waypointPackKeyword": {
        "type": "string",
        "enum": ["bomb_route_03"],
        "x-lavic-binding": "entity_local_waypoint_pack"
      },
      "targetLocation": {
        "type": "object",
        "required": ["lon", "lat", "hgt", "ref", "simTime"]
      },
      "appendTargetToWaypoint": { "type": "boolean", "default": false }
    }
  },
  "successCriteria": {
    "commandEvents": ["effect_applied:detach"],
    "requiredPlatformEffects": ["detached"],
    "effectResourceId": "203",
    "timeoutMs": 30000
  }
}
```

contract 中不要求出现 `actionKeyword` 或 `axnScript`。为了兼容 catalog 展示，可以保留 `legacyActionRef`，但它不能参与原生执行。

### 7.2 Contract 权威来源

- native effect schema 由 engine effect registry 提供。
- 实例固定值来自实时实体能力，例如 `resourceId`、可用 dynamics、实体本地 waypoint pack。
- 想定只声明该实体允许暴露哪些 effect，以及业务显示名称和策略绑定。
- runtime 不再扫描脚本文本生成 native contract。

## 8. DetachEffectExecutor 语义

### 8.1 输入

- `resourceId`：需要脱离的子实体。
- `expectedParentId`：可选的乐观并发校验，避免从错误父实体脱离。
- `dynamicsKeyword`：脱离后启用的动力学。
- `waypointPackKeyword`：子实体本地航路包，必须来自实例能力枚举。
- `targetLocation`：脱离后的目标位置。
- `appendTargetToWaypoint`：是否将目标追加到航路。

### 8.2 前置条件

- resource 存在、存活且 prepared。
- resource 当前确实有 mounting parent。
- 若指定 `expectedParentId`，必须与实时父实体一致。
- dynamics 存在并可准备。
- waypoint pack 属于 resource 当前实例。
- 同一 resource 没有另一个执行中的互斥 effect。
- commandId 未被成功应用过。

### 8.3 原子性边界

建议按以下顺序执行：

1. 只读解析并校验全部输入。
2. 准备目标 dynamics 和 waypoint 数据，不改变挂载关系。
3. 获取 resource effect lock。
4. 再次校验父子关系和 command 幂等状态。
5. 应用 dynamics/waypoint。
6. 解除 mounting parent 并更新 `asmParentPath`。
7. 记录 effect result 和关系变更事件。
8. 释放锁。

在第 6 步之前失败不得留下 `munition_status=released` 等部分状态。若引擎无法提供事务，应在 result 中明确 `stateChanged` 和补偿结果。

### 8.4 错误码

第一阶段至少定义：

```text
resource_not_found
resource_not_prepared
parent_not_found
parent_mismatch
dynamics_not_found
dynamics_prepare_failed
waypoint_pack_not_found
resource_busy
duplicate_command
effect_apply_failed
effect_state_unknown
```

错误码必须贯通 engine status/event、CLI 和 runtime journal，不能只打印 stdout。

## 9. Command 状态和完成语义

建议的事件序列：

```text
received
validated
effect_lock_acquired
effect_applying
effect_applied:detach
platform_effect_observed:detached
completed
```

状态含义：

- `accepted`：命令通过校验并进入执行，不代表物理效果完成。
- `effect_applied`：原生 executor 返回 applied。
- `platform_effect_observed`：权威快照确认 parent 关系已解除。
- `completed`：contract 要求的命令事件和平台证据全部满足。

如果 effect 返回 applied，但观察窗口内关系仍未解除，状态进入 `effect_state_unknown` 或 `replan_required`，不能返回成功。

## 10. 各组件改造边界

### 10.1 gaeactor engine

- 增加 `NativeEffectRegistry` 和 `DetachEffectExecutor`。
- contract catalog 明确输出 `executionMode`。
- `/AgentCommand` 根据 `executionMode` 路由，不再用“是否有 dynKeyword”隐式决定路径。
- native effect 路径不得调用 `do_action_ex`、`reevaluate` 或 ChaiScript。
- ledger 保存结构化 effect result 和平台 observation。
- 原有 action script 路径显式标记为 `direct_action_script`。

### 10.2 gaeactor-cli

- schema 接受并透传 `native_effect` contract。
- adapter 选择基于 `executionMode`，不再把所有非 legacy 命令都笼统称为 direct。
- audit 中记录实际执行模式、effect kind、contract version 和 fallback 决策。
- CLI 不实现物理 effect，也不猜测脚本语义。

### 10.3 runtime-agent

- 继续只消费 canonical contract 和 params。
- executor 选择不依赖 effect 的领域名称。
- TaskGoal success 同时等待 command event 和 platform evidence。
- legacy contract 可以继续由脚本元数据补充效果，但必须标注 `effectSource=script_inference`。
- native contract 使用 `effectSource=engine_registry`，优先级高于脚本推断。

## 11. 兼容与迁移策略

### 阶段 0：语义澄清

- 文档和 UI 区分 `direct_action_script`、`native_dynamics`、`native_effect`。
- 当前行为不变。

### 阶段 1：registry 与 validate-only

- 注册 detach effect 和 contract，但只执行 validate/shadow compare。
- shadow 只比较参数和前置条件，不执行第二次物理 mutation。
- 对比旧脚本所需参数和 native effect 参数。

### 阶段 2：单实例灰度

- 通过配置对指定实例启用 `native_effect`。
- 同一 command 只能选择一种执行模式。
- legacy 脚本保留为回滚路径，但不得在 native 已 accepted 或结果未知后自动 fallback。

### 阶段 3：想定级切换

- 同一类实体全部使用 native detach contract。
- 想定中的 release 脚本不再作为 executor catalog 权威来源。
- 可保留脚本文本供旧版本引擎加载，但新通路不可调用。

### 阶段 4：清理过渡逻辑

- 删除 native effect 对 `axnScript` 文本扫描的依赖。
- `script_inference` 只服务明确标记的 legacy executor。
- 评估是否从新想定中移除重复 release 脚本。

## 12. Fallback 安全规则

- 只有 native validate 阶段明确返回“不支持且未改变状态”时，才允许人工配置的 legacy fallback。
- native command 已 accepted、正在执行、超时或结果未知时，禁止自动转脚本重试。
- one-shot effect fallback 必须沿用同一幂等业务键，并产生新的 command attempt ID。
- fallback 决策必须写入 ledger 和审计日志。

## 13. 可观测性

每次命令至少记录：

```text
commandId
executorId / contractId / contractVersion
executionMode
effectKind / effectVersion
resourceId / expectedParentId / observedParentId
dynamicsKeyword / waypointPackKeyword
validationResult
effectResult
platformObservation
fallbackDecision
durationMs
```

必须提供指标证明 native 路径没有调用脚本：

```text
native_effect_execute_total
native_effect_failed_total{errorCode}
native_effect_duration_ms
action_script_evaluate_total
native_effect_script_bypass_violation_total
```

## 14. 风险

- detach 当前实现同时处理 dynamics、waypoint 和关系变化，直接抽取时容易遗漏隐式行为。
- one-shot effect 如果重试和 fallback 设计不严谨，可能重复释放或产生未知状态。
- 旧想定实体的 dynamics/waypoint 命名不统一，需要 contract 实例化时验证。
- platform snapshot 可能延迟，effect applied 与 observed 之间必须允许等待窗口。
- 直接删除旧脚本会影响老版本引擎，因此迁移必须先切 catalog，再清理想定。

## 15. 开发交付标准

- contract 能准确区分四种 execution mode。
- native detach 不调用 `/PoiCmd`、`do_action_ex`、`reevaluate` 或 ChaiScript。
- native detach 返回结构化成功或稳定错误码。
- 参数、锁、幂等、错误传播和平台观察形成完整闭环。
- 没有想定名称和实体类型硬编码进入通用 registry/runtime。
- legacy 脚本路径保持可回滚且不会与 native one-shot 双执行。
- 通过《原生 Effect Executor 测试设计文档》的全部 P0 用例后才允许想定级切换。

## 16. 修改记录

### 2026-08-17 v1

- 明确当前 `AgentDirectAdapter` 只绕过 `/PoiCmd`，并不必然绕过 `axnScript`。
- 将 `direct_action_script` 定义为兼容过渡态。
- 给出 `native_effect`、detach contract、错误模型、迁移阶段和 fallback 安全规则。
- 本版本仅落开发方案，没有修改代码或想定文件。
