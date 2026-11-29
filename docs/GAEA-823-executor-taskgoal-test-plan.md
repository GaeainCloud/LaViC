# GAEA-823 执行器与 TaskGoal 新通路测试设计文档

版本：v1
日期：2026-08-10
范围：`runtime-agent`、`gaeactor-cli`、`gaeactor engine`、LaViC 参数转换与 legacy bridge

> 2026-08-17 测试语义补充：仅断言请求进入 `/AgentCommand` 不能证明动作绕过了脚本。真正的 native effect 必须同时证明 `/PoiCmd`、`do_action_ex`、`reevaluate` 和 ChaiScript 调用次数为零。专项用例和通过条件见《[原生 Effect Executor 测试设计文档](native-effect-executor-test-design.md)》。

## 1. 测试目标

本测试文档用于验证执行器与 TaskGoal 新通路是否满足以下目标：

- `runtime-agent` 只生成 canonical executor params，不再拼接 `/PoiCmd.axnVars`。
- Executor Catalog 和 Executor Contract 能稳定描述可用执行器、调用语义、参数 schema、资源约束和成功判定。
- `gaeactor-cli` 能作为协议隔离层，正确执行 schema 校验、adapter 路由、legacy bridge、审计和 trace。
- `gaeactor engine` 能作为执行权威，提供 catalog/contract、validate、execute、ledger、events。
- command accepted 不等于 TaskGoal succeeded，TaskGoal 必须等待 command status/event。
- `one_shot`、`repeatable`、`continuous`、`stateful`、`script_only` 调用语义可被测试验证。
- LaViC 参数类型 `Number / Interger / String / Strings / Bytes / Position / Location / Waypoints` 的 canonical 映射与 legacy 转换可通过 golden tests 固化。

## 2. 测试范围

### 2.1 范围内

- `runtime-agent` client、binder、param builder、outcome adapter。
- `gaeactor-cli` schema、mock server、adapter routing、legacy bridge、audit、trace。
- `gaeactor engine` contract registry、catalog service、validator、normalizer、direct executor、ledger、events。
- direct command 通路。
- script_only legacy bridge 通路。
- LaViC 参数类型转换。
- command 幂等、资源冲突、状态映射、超时和回滚。

### 2.2 范围外

- 不验证真实物理仿真正确性，例如飞行动力学模型是否真实。
- 不验证 Agent LLM 规划质量，只验证 Agent 输出被协议和 validator 正确约束。
- 不验证旧 `/PoiCmd` 本身已有行为，只验证 CLI bridge 生成的 `/PoiCmd` body 是否符合 golden case。
- 不要求第一阶段覆盖所有 action；第一阶段至少覆盖一个 directCapable 动作和一个 script_only 动作。

## 3. 测试环境

建议环境：

```text
Node.js / TypeScript
  runtime-agent 与 gaeactor-cli 单元测试、mock server、schema tests

C++ test framework
  gaeactor engine registry、validator、normalizer、ledger、direct executor tests

HTTP integration test runner
  CLI mock/engine mock/runtime-agent active loop 集成测试

Golden test runner
  canonical command -> normalizedParams -> orderedParams -> legacy body 对比
```

建议命令形态：

```bash
npm test
npm run test:runtime-agent
npm run test:gaeactor-cli
npm run test:integration
npm run test:golden
ctest --output-on-failure
```

具体命令以仓库实际脚本为准。

## 4. 测试数据

### 4.1 Executor Catalog 样例

```json
{
  "catalogVersion": "test-catalog-v1",
  "etag": "etag-test-001",
  "view": "flat",
  "executors": [
    {
      "executorId": "exec.uavctbr.point_flight",
      "name": "定点飞行",
      "agentId": "10001",
      "agentType": "UAVCTBR",
      "actionKeyword": "uavctbr_point_flight",
      "availability": { "available": true, "reason": null },
      "invocationKind": "repeatable",
      "riskLevel": "medium",
      "contractRef": "contract.uavctbr.point_flight.v1"
    },
    {
      "executorId": "exec.uav.missile_launch",
      "name": "导弹发射",
      "agentId": "10001",
      "agentType": "UAV",
      "actionKeyword": "missile_launch",
      "availability": { "available": true, "reason": null },
      "invocationKind": "one_shot",
      "riskLevel": "high",
      "contractRef": "contract.uav.missile_launch.v1"
    },
    {
      "executorId": "exec.legacy.mixed_params",
      "name": "旧脚本多参数动作",
      "agentId": "plane-1",
      "agentType": "LEGACY",
      "actionKeyword": "SET_MIXED_PARAMS",
      "availability": { "available": true, "reason": null },
      "invocationKind": "script_only",
      "riskLevel": "medium",
      "contractRef": "contract.legacy.mixed_params.v1"
    }
  ]
}
```

### 4.2 Direct Contract 样例

```json
{
  "contractId": "contract.uavctbr.point_flight.v1",
  "contractVersion": 1,
  "executorId": "exec.uavctbr.point_flight",
  "dispatch": { "kind": "direct", "directCapable": true },
  "invocation": {
    "kind": "repeatable",
    "idempotency": "replace_latest",
    "concurrency": "exclusive_per_agent",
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
    "orderedParams": ["point_lon", "point_lat", "point_hgt"]
  },
  "successCriteria": {
    "type": "state_or_event",
    "events": ["mode_changed"],
    "timeoutMs": 5000
  }
}
```

### 4.3 Legacy Mixed Params 样例

```json
{
  "executorId": "exec.legacy.mixed_params",
  "contractId": "contract.legacy.mixed_params.v1",
  "agentId": "plane-1",
  "params": {
    "speed": 220.5,
    "count": 3,
    "mode": "attack",
    "tags": ["red", "urgent"],
    "blob": "AQIDBA==",
    "pos": { "x": 10, "y": 20, "z": 3000 },
    "loc": { "lon": 119.92, "lat": 30.73, "hgt": 200 },
    "wps": [
      { "lon": 119.9, "lat": 30.7, "hgt": 1000 },
      { "lon": 119.95, "lat": 30.75, "hgt": 1200 }
    ]
  }
}
```

## 5. 单元测试用例

### 5.1 runtime-agent

| 用例ID | 场景 | 输入 | 预期结果 | 优先级 |
| --- | --- | --- | --- | --- |
| RA-01 | catalog 正常加载 | CLI 返回 available executor | catalog client 缓存 etag 与 executors | P0 |
| RA-02 | catalog 刷新失败 | CLI 连接失败，存在旧缓存 | 使用旧缓存并记录 degraded 状态 | P0 |
| RA-03 | 空 catalog | CLI 返回空列表 | Agent prompt 不出现可选 executor，TaskGoal 不执行 | P0 |
| RA-04 | executor 不存在 | TaskGoal.executorId 不在 catalog | binder 返回 executor_not_found | P0 |
| RA-05 | contractId 不匹配 | TaskGoal contractId 与 catalog ref 不一致 | binder 返回 contract_mismatch | P0 |
| RA-06 | script_only 绑定 | executor invocationKind=script_only | binder 允许绑定，dispatchAdapter=LegacyPoiCmdAdapter | P0 |
| RA-07 | 参数额外字段 | params 含 contract 未声明字段 | param builder 或 validate 阻断 | P0 |
| RA-08 | accepted 状态映射 | command state=dynamics_accepted | TaskGoal 进入 waiting_engine_feedback | P0 |
| RA-09 | succeeded 状态映射 | command state=succeeded | TaskGoal 进入 succeeded | P0 |
| RA-10 | failed/rejected 状态映射 | command state=failed/rejected | TaskGoal failed 或 replan_required | P0 |
| RA-11 | one_shot timeout | invocation=one_shot, state=timeout | TaskGoal manual_required，不自动重发 | P0 |
| RA-12 | repeatable timeout | invocation=repeatable, state=timeout | 可按 retryPolicy 生成 replacement command | P1 |

### 5.2 gaeactor-cli

| 用例ID | 场景 | 输入 | 预期结果 | 优先级 |
| --- | --- | --- | --- | --- |
| CLI-01 | schema 缺字段 | command 缺 executorId | validate 失败，返回结构化 error | P0 |
| CLI-02 | schema 类型错误 | number 字段传 string | validate 失败 | P0 |
| CLI-03 | 额外字段 | `additionalProperties=false` 但存在额外字段 | validate 失败 | P0 |
| CLI-04 | direct route | contract dispatch.kind=direct | 走 AgentDirectAdapter | P0 |
| CLI-05 | legacy route | contract dispatch.kind=legacy_poi_cmd | 走 LegacyPoiCmdAdapter | P0 |
| CLI-06 | script_only route | invocation.kind=script_only | 走 LegacyPoiCmdAdapter | P0 |
| CLI-07 | commandId 幂等 | 同 commandId 重复提交 one_shot | 返回已有结果，不重复转发 | P0 |
| CLI-08 | audit success | command accepted | 写 commandId/taskGoalId/traceId/result | P1 |
| CLI-09 | audit failure | validate failed | 写失败原因和 traceId | P1 |
| CLI-10 | engine 不可用 | engine client 超时 | 返回 upstream_unavailable | P0 |

### 5.3 gaeactor engine

| 用例ID | 场景 | 输入 | 预期结果 | 优先级 |
| --- | --- | --- | --- | --- |
| ENG-01 | contract 加载成功 | 有效 contract 配置 | registry 可查询 contract | P0 |
| ENG-02 | contract 缺字段 | 缺 paramSchema | registry 拒绝加载 | P0 |
| ENG-03 | agent alive | agent 存在且 alive | catalog availability.available=true | P0 |
| ENG-04 | agent dead | agent 不可用 | availability.available=false，reason 非空 | P0 |
| ENG-05 | 参数校验成功 | params 满足 schema | validate 返回 normalizedParams/orderedParams | P0 |
| ENG-06 | 参数校验失败 | 缺 required 字段 | validate 返回 parameter_invalid | P0 |
| ENG-07 | 前置条件失败 | munition.count=0 | validate 返回 precondition_failed | P0 |
| ENG-08 | 资源冲突 | 同 agent exclusive resource 已占用 | execute 返回 resource_conflict | P0 |
| ENG-09 | direct accepted | dynamics 接收 | ledger 写 dynamics_accepted | P0 |
| ENG-10 | direct rejected | dynamics 拒绝 | ledger 写 rejected/failed 和 error | P0 |
| ENG-11 | ledger 状态顺序 | 正常执行 | events 顺序不倒退 | P0 |
| ENG-12 | 重复 one_shot commandId | 同 commandId 重复请求 | 返回已有 ledger，不重复执行 | P0 |

## 6. 集成测试用例

| 用例ID | 场景 | 步骤 | 预期结果 | 优先级 |
| --- | --- | --- | --- | --- |
| IT-01 | runtime-agent 接 CLI mock | 启动 CLI mock，runtime-agent 拉 catalog，生成 TaskGoal | TaskGoal 绑定 executorId/contractId | P0 |
| IT-02 | validate failed 阻断执行 | TaskGoal params 缺 required 字段 | 不调用 execute，TaskGoal replan_required | P0 |
| IT-03 | accepted 不等于 success | CLI 返回 dynamics_accepted | TaskGoal waiting_engine_feedback | P0 |
| IT-04 | direct 完整闭环 | command accepted -> running -> succeeded | TaskGoal succeeded | P0 |
| IT-05 | direct rejected | engine 返回 rejected | TaskGoal failed 或 replan_required | P0 |
| IT-06 | script_only legacy bridge | canonical command 走 CLI bridge | `/PoiCmd` body 与 golden match | P0 |
| IT-07 | one_shot timeout | command timeout | TaskGoal manual_required，不自动重发 | P0 |
| IT-08 | repeatable replacement | repeatable command timeout | 按 retryPolicy 允许新 command | P1 |
| IT-09 | resource conflict | 两个 TaskGoal 竞争同一 agent | 一个执行，一个 conflict/replan | P0 |
| IT-10 | catalog 刷新 | engine catalog etag 变化 | runtime-agent prompt executor 摘要刷新 | P1 |

## 7. Golden Tests

Golden tests 用于固化“canonical command -> normalizedParams -> orderedParams -> engine body 或 legacy `/PoiCmd` body”的转换。

### 7.1 必测参数类型

| 用例ID | 参数类型 | Canonical 输入 | 预期输出重点 | 优先级 |
| --- | --- | --- | --- | --- |
| GT-01 | Number | `{ "speed": 220.5 }` | number 保持 number | P0 |
| GT-02 | Number legacy string | `{ "speed": 220.5 }` | 指定旧接口时转 `"220.5"` | P1 |
| GT-03 | Interger | `{ "count": 3 }` | 整数通过，`3.5` 失败 | P0 |
| GT-04 | String | `{ "mode": "attack" }` | 枚举与大小写符合 contract | P0 |
| GT-05 | Strings | `{ "tags": ["red", "urgent"] }` | 数组顺序稳定 | P0 |
| GT-06 | Bytes | `{ "blob": "AQIDBA==" }` | base64 校验通过 | P0 |
| GT-07 | Position object | `{ "pos": {"x":10,"y":20,"z":3000} }` | 坐标字段完整 | P0 |
| GT-08 | Position tuple | `{ "pos": [10,20,3000] }` | 按 mapping 转换 | P1 |
| GT-09 | Location object | `{ "loc": {"lon":119.92,"lat":30.73,"hgt":200} }` | lon/lat/hgt 顺序正确 | P0 |
| GT-10 | Location legacy | Location object | object -> array -> string array -> axnVars JSON string | P0 |
| GT-11 | Waypoints | 两个航点 | 航点顺序和每点结构稳定 | P0 |
| GT-12 | nested params | `{ "params": {...} }` | flatten 规则稳定 | P0 |
| GT-13 | targetId mapping | `{ "targetId": "fire-001" }` | params 与 entity_ids 映射符合 contract | P0 |
| GT-14 | one_shot idempotency | 重复 commandId | legacy body 不重复发出 | P0 |

### 7.2 Location legacy golden 示例

Canonical 输入：

```json
{
  "executorId": "exec.legacy.launch",
  "params": {
    "targetId": "fire-001",
    "LaunchWpk": "route0",
    "Location": {
      "lon": 119.92,
      "lat": 30.73,
      "hgt": 200
    }
  }
}
```

预期 legacy body：

```json
{
  "agentId": "plane-1",
  "parameters": [
    {
      "axnKeyword": "wTWpSCUl",
      "axnVars": [
        "{\"targetId\":\"fire-001\",\"LaunchWpk\":\"route0\",\"Location\":[\"119.92\",\"30.73\",\"200\",\"0\",\"0\"]}"
      ]
    }
  ]
}
```

断言：

- `Location` 必须是 5 段字符串数组。
- lon、lat、hgt 顺序不能变化。
- `targetId`、`LaunchWpk` 字段名大小写不能变化。
- `axnVars[0]` 必须是 JSON string。

## 8. 状态机测试

### 8.1 合法状态流

```text
received
  -> validated
  -> normalized
  -> dispatching
  -> dynamics_accepted
  -> running
  -> succeeded
```

失败状态流：

```text
received -> rejected
received -> validated -> normalized -> dispatching -> failed
received -> validated -> normalized -> dispatching -> dynamics_accepted -> running -> timeout
```

### 8.2 状态测试用例

| 用例ID | 场景 | 输入状态流 | 预期结果 | 优先级 |
| --- | --- | --- | --- | --- |
| SM-01 | 正常成功 | accepted -> running -> succeeded | TaskGoal succeeded | P0 |
| SM-02 | accepted 等待 | accepted | TaskGoal waiting_engine_feedback | P0 |
| SM-03 | rejected | received -> rejected | TaskGoal failed/replan_required | P0 |
| SM-04 | failed | running -> failed | TaskGoal failed/replan_required | P0 |
| SM-05 | one_shot timeout | running -> timeout | TaskGoal manual_required | P0 |
| SM-06 | repeatable timeout | running -> timeout | 可重试或 replacement | P1 |
| SM-07 | 非法倒退 | succeeded -> running | ledger 拒绝或忽略倒退事件 | P0 |
| SM-08 | 重复事件 | running -> running | 幂等处理，不重复推进 TaskGoal | P1 |

## 9. 权限、风险与安全测试

| 用例ID | 场景 | 输入 | 预期结果 | 优先级 |
| --- | --- | --- | --- | --- |
| SEC-01 | 高风险无审批 | missile launch, requiresApproval=true | validate 失败或进入 awaiting_approval | P0 |
| SEC-02 | one_shot 自动重试 | one_shot timeout | 不自动重发 | P0 |
| SEC-03 | non-idempotent 重复 commandId | 两次相同 commandId | 返回已有结果，不重复执行 | P0 |
| SEC-04 | params 日志脱敏 | Bytes/大 payload | audit 只记录 hash 或摘要 | P1 |
| SEC-05 | engine truth | CLI cache 可用但 engine validate 失败 | 以 engine validate 为准 | P0 |

## 10. 压力与稳定性测试

| 用例ID | 场景 | 方法 | 通过条件 | 优先级 |
| --- | --- | --- | --- | --- |
| ST-01 | validate 并发 | 1000 个 commandId 并发 validate | 无状态写入、无崩溃、错误可解释 | P1 |
| ST-02 | execute 并发 | 1000 个 commandId 并发 execute | ledger 无丢事件、无重复状态倒退 | P1 |
| ST-03 | resource conflict | 同一 agent exclusive resource 并发 | 只有一个获取执行权，其余 conflict | P0 |
| ST-04 | catalog 刷新抖动 | 刷新期间 engine 短暂不可用 | runtime-agent 使用旧 etag，不出现空 catalog 抖动 | P1 |
| ST-05 | CLI 重启恢复 | command running 时重启 CLI | 可从 engine status/events 恢复 trace | P1 |

## 11. 回归测试

每次修改以下模块必须跑回归：

- `ExecutorCatalogClient`
- `ExecutorContractStore`
- `TaskGoalExecutorBinder`
- `TaskGoalParamBuilder`
- `AgentCommandClient`
- `TaskGoalOutcomeAdapter`
- `LegacyPoiCmdAdapter`
- `AgentCommandValidator`
- `AgentCommandNormalizer`
- `AgentCommandLedger`

最低回归集合：

```text
RA-01, RA-04, RA-07, RA-08, RA-09
CLI-01, CLI-04, CLI-05, CLI-07
ENG-05, ENG-08, ENG-09, ENG-12
IT-02, IT-03, IT-04, IT-06
GT-01, GT-03, GT-06, GT-10, GT-11, GT-14
SM-01, SM-02, SM-05, SM-07
SEC-01, SEC-03, SEC-05
```

## 12. 测试通过条件

第一版验收条件：

- 所有 P0 单元测试 100% 通过。
- 所有 P0 集成测试 100% 通过。
- 所有 golden tests 100% 通过。
- direct command 状态无非法跳转。
- non-idempotent command 无重复执行。
- `accepted` 不会被映射为 TaskGoal `succeeded`。
- `one_shot timeout` 不自动重发。
- `script_only` 只通过 CLI legacy bridge 生成 `/PoiCmd` body。
- `runtime-agent` 不再生成或拼接 `/PoiCmd.axnVars`。

建议覆盖率目标：

- `runtime-agent` 新增模块行覆盖率不低于 85%。
- `gaeactor-cli` adapter/schema/bridge 行覆盖率不低于 90%。
- `gaeactor engine` validator/normalizer/ledger 行覆盖率不低于 85%。

## 13. 测试工程师执行说明

建议测试工程师按以下顺序开发测试：

1. 先实现 schema 和 golden tests，因为它们能最快锁定协议形态。
2. 再实现 `runtime-agent` outcome adapter 和 CLI adapter route 单测，防止 accepted/succeeded 混淆。
3. 然后接 engine validate/ledger 单测，锁定执行权威和状态机。
4. 最后做 direct、legacy、resource conflict、timeout 的集成测试。

执行时重点关注：

- 每个失败都必须返回结构化 error code，不能只返回字符串。
- golden JSON 需要严格比较字段名、字段顺序、数组顺序和 stringify 结果。
- 对 `one_shot` 动作，任何自动重发都应视为 P0 缺陷。
- 对 `Location`、`Waypoints`、`Bytes`，缺少 golden case 不允许进入验收。
