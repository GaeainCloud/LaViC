# 原生 Effect Executor 测试设计文档

版本：v1
日期：2026-08-17
状态：方案阶段，测试尚未实施
对应开发文档：`docs/native-effect-executor-development-design.md`

## 1. 测试目标

本测试设计用于证明原生 effect executor 不只是换了 API 名称，而是真正绕过 action script，并能可靠完成、观察和报告物理效果。

核心证明目标：

- `native_effect` 命令不进入 `/PoiCmd`。
- `native_effect` 命令不调用 `Instagent::do_action_ex`。
- `native_effect` 命令不调用 `InstagentAxnScript::reevaluate` 或 ChaiScript。
- detach 成功后，子实体父关系、`asmParentPath`、dynamics 和 waypoint 状态符合 contract。
- command accepted 不会提前映射为 TaskGoal succeeded。
- 所有失败返回稳定错误码，且不会留下部分 mutation。
- legacy fallback 不会造成 one-shot effect 双执行。
- 同一个原生 effect 能被第二套非森林火灾想定复用。

## 2. 测试范围

### 2.1 范围内

- engine native effect registry、contract、validator、dispatcher、ledger 和 observer。
- `DetachEffectExecutor` 的前置条件、执行、错误和关系变更。
- gaeactor-cli execution mode 路由和审计。
- runtime-agent contract 消费、参数绑定和完成证据判断。
- native/legacy 灰度、幂等、互斥、超时和 fallback。
- 森林火灾投放实例和一套领域无关的替代实例。

### 2.2 范围外

- 不验证灭火效果、命中精度或动力学模型真实性。
- 不评价 LLM 是否选择了最佳载荷。
- 不要求第一阶段迁移 attach、destroy 等其他 effect。
- 不以 stdout 文本作为唯一通过证据。

## 3. 测试分层

```text
engine unit
  registry / schema / detach / locks / idempotency / result

engine protocol
  catalog / validate / command / ledger / events

CLI integration
  executionMode routing / audit / no implicit fallback

runtime integration
  contract binding / TaskGoal state / platform evidence

full e2e
  mounted resource -> native detach -> snapshot confirms detached
```

## 4. 必需测试探针

为了证明“没有执行脚本”，测试环境必须提供可断言的探针，不能只根据日志推测。

建议提供以下计数器或测试 spy：

```text
poiCmdDispatchCount
doActionExCallCount
actionReevaluateCount
chaiScriptEvaluateCount
nativeEffectValidateCount
nativeEffectExecuteCount
nativeEffectAppliedCount
detachRelationCallbackCount
```

每个测试开始前清零，并将 commandId、resourceId 作为维度关联。生产指标可以聚合，测试 spy 必须能按 command 查询。

### 4.1 强制脚本哨兵

为 native e2e 准备一个仍包含 legacy action script 的实体，该脚本一旦执行就：

- 增加 `script_sentinel_count`；或
- 抛出测试异常；或
- 写入专用测试事件。

执行 native detach 后必须满足：

```text
script_sentinel_count == 0
doActionExCallCount == 0
actionReevaluateCount == 0
chaiScriptEvaluateCount == 0
nativeEffectExecuteCount == 1
```

这是“真正绕过脚本”的 P0 判定条件。

## 5. 测试数据

### 5.1 通用挂载关系

```json
{
  "parent": {
    "id": "carrier-01",
    "position": { "lon": 119.8, "lat": 30.6, "hgt": 800, "ref": 1 }
  },
  "child": {
    "id": "payload-01",
    "parentId": "carrier-01",
    "asmParentPath": "carrier-01/payload-01",
    "dynamics": ["MissionDynamicsDefault"],
    "waypointPacks": ["payload_route_01"]
  }
}
```

### 5.2 Native detach command

```json
{
  "commandId": "cmd-native-detach-001",
  "executorId": "exec.effect.detach.agent.payload-01",
  "contractId": "contract.effect.detach.agent.payload-01.v1",
  "params": {
    "resourceId": "payload-01",
    "expectedParentId": "carrier-01",
    "dynamicsKeyword": "MissionDynamicsDefault",
    "waypointPackKeyword": "payload_route_01",
    "targetLocation": {
      "lon": 119.9,
      "lat": 30.7,
      "hgt": 200,
      "ref": 1,
      "simTime": 0
    },
    "appendTargetToWaypoint": false
  }
}
```

### 5.3 第二领域数据

为防止测试本身固化森林火灾词汇，至少增加一套不同领域数据：

```text
parent: orbital-platform-01
child: probe-capsule-01
effect: detach
dynamics: CapsuleDescentDynamics
waypoint pack: capsule_reentry_route_01
```

测试代码不得出现 `fire`、`bomb`、`airtanker`、`suppression` 等选择逻辑。

## 6. Engine 单元测试

### 6.1 Registry 和 contract

| ID | 优先级 | 场景 | 预期 |
|---|---|---|---|
| NE-REG-01 | P0 | 注册 detach v1 | 可按 kind/version 查询唯一 executor |
| NE-REG-02 | P0 | 重复注册同版本 | 明确拒绝，不静默覆盖 |
| NE-REG-03 | P0 | 未知 effect kind | `effect_not_supported` |
| NE-REG-04 | P0 | 实例化 contract | `executionMode=native_effect`，不依赖 `axnScript` |
| NE-REG-05 | P0 | 实例本地 waypoint | schema 输出单值 enum 或实例能力引用 |
| NE-REG-06 | P1 | contract 版本升级 | 旧 command 固定旧版本，新 command 使用新版本 |

### 6.2 参数校验

| ID | 优先级 | 场景 | 预期 |
|---|---|---|---|
| NE-VAL-01 | P0 | 完整合法参数 | validate 通过且不改变状态 |
| NE-VAL-02 | P0 | 缺少 resourceId | schema error，路径精确 |
| NE-VAL-03 | P0 | 虚构 waypoint pack | `waypoint_pack_not_found` |
| NE-VAL-04 | P0 | dynamics 不存在 | `dynamics_not_found` |
| NE-VAL-05 | P0 | parent 不匹配 | `parent_mismatch` |
| NE-VAL-06 | P0 | child 已脱离 | 明确返回已完成或前置条件失败，不重复 mutation |
| NE-VAL-07 | P1 | 非有限坐标 | schema error |
| NE-VAL-08 | P1 | 多余字段 | additionalProperties error |

所有 validate-only 用例必须断言实体状态、脚本计数器和 native execute 计数器均未变化。

### 6.3 Detach 执行

| ID | 优先级 | 场景 | 预期 |
|---|---|---|---|
| NE-DET-01 | P0 | 标准 child self-detach | parent 清空，`asmParentPath` 为自身 ID |
| NE-DET-02 | P0 | 指定 expectedParentId | 只从指定父实体脱离 |
| NE-DET-03 | P0 | 合法 dynamics/waypoint | 新动力学和航路被准备并应用 |
| NE-DET-04 | P0 | dynamics prepare 失败 | `dynamics_prepare_failed`，挂载关系不变 |
| NE-DET-05 | P0 | waypoint prepare 失败 | 关系不变，无 released 等部分状态 |
| NE-DET-06 | P0 | resource 未 prepared | `resource_not_prepared` |
| NE-DET-07 | P0 | child 没有 parent | `parent_not_found` 或幂等完成结果 |
| NE-DET-08 | P0 | native 路径带脚本哨兵 | effect 成功且脚本哨兵保持 0 |
| NE-DET-09 | P1 | append target | 目标点只追加一次 |
| NE-DET-10 | P1 | callback | 只触发一次正确 parent/child detach event |

### 6.4 错误原子性

每个失败用例执行前后比较以下快照：

```text
mounting_parent
asmParentPath
current dynamics/mode
runtime waypoints
resource status variables
effect ledger
relation callbacks
```

除失败 ledger/event 外，其他状态必须保持不变。若某类底层错误不可回滚，必须返回 `effect_state_unknown`，测试不得接受普通 failed。

## 7. 无脚本路径证明

### 7.1 静态路由测试

| ID | 优先级 | 场景 | 预期 |
|---|---|---|---|
| NE-BYP-01 | P0 | native_effect contract | dispatcher 选择 NativeEffectRegistry |
| NE-BYP-02 | P0 | direct_action_script contract | dispatcher 选择 `do_action_ex` |
| NE-BYP-03 | P0 | native_dynamics contract | dispatcher 选择 dynamics API |
| NE-BYP-04 | P0 | legacy_script contract | dispatcher 选择 `/PoiCmd` adapter |
| NE-BYP-05 | P0 | 缺 executionMode | 不允许根据 dynKeyword 猜测 native effect |

### 7.2 动态哨兵测试

P0 用例必须同时断言：

```text
request endpoint == /AgentCommand
selected executionMode == native_effect
poiCmdDispatchCount == 0
doActionExCallCount == 0
actionReevaluateCount == 0
chaiScriptEvaluateCount == 0
nativeEffectExecuteCount == 1
```

如果任何脚本计数器非零，即使最终资源已脱离，该用例仍判失败。

## 8. AgentCommand 协议测试

| ID | 优先级 | 场景 | 预期事件/状态 |
|---|---|---|---|
| NE-CMD-01 | P0 | validate 合法命令 | valid=true，零 mutation |
| NE-CMD-02 | P0 | 提交合法命令 | received -> validated -> effect_applying |
| NE-CMD-03 | P0 | effect applied | `effect_applied:detach` 带结构化 result |
| NE-CMD-04 | P0 | 平台确认脱离 | `platform_effect_observed:detached` -> completed |
| NE-CMD-05 | P0 | effect 返回失败 | failed 带稳定错误码，不能 completed |
| NE-CMD-06 | P0 | effect applied 但未观察到 | timeout 后 `effect_state_unknown`/replan |
| NE-CMD-07 | P0 | 重复 commandId | 返回同一 ledger，不二次执行 |
| NE-CMD-08 | P1 | 查询 events | 顺序稳定，包含 effect version/resourceId |

## 9. CLI 测试

| ID | 优先级 | 场景 | 预期 |
|---|---|---|---|
| NE-CLI-01 | P0 | native_effect contract | 转发 `/AgentCommand`，保留 executionMode |
| NE-CLI-02 | P0 | direct_action_script | 不错误标记为 native_effect |
| NE-CLI-03 | P0 | legacy_script | 仅该模式生成 `/PoiCmd.axnVars` |
| NE-CLI-04 | P0 | native effect audit | 记录 effect kind/version 和实际 adapter |
| NE-CLI-05 | P0 | engine 返回结构化错误 | CLI 不丢失 errorCode/stage/stateChanged |
| NE-CLI-06 | P1 | contract cache 更新 | executionMode 变化时刷新缓存/etag |

## 10. runtime-agent 测试

| ID | 优先级 | 场景 | 预期 |
|---|---|---|---|
| NE-RA-01 | P0 | native contract 参数构建 | 只输出 schema properties |
| NE-RA-02 | P0 | 实例固定 waypoint | 使用 const/enum/default，不接受 LLM 虚构值 |
| NE-RA-03 | P0 | command accepted | TaskGoal 保持 waiting，不 succeeded |
| NE-RA-04 | P0 | effect event 无平台证据 | TaskGoal 不 succeeded |
| NE-RA-05 | P0 | effect + detached snapshot | TaskGoal succeeded |
| NE-RA-06 | P0 | effect failed | TaskGoal replan_required/failed，保留 errorCode |
| NE-RA-07 | P0 | executor health | 任务失败不污染 executor availability |
| NE-RA-08 | P1 | legacy script inference | 仅 legacy contract 使用，不覆盖 native registry metadata |

## 11. 幂等、并发和 fallback 测试

### 11.1 幂等

| ID | 优先级 | 场景 | 预期 |
|---|---|---|---|
| NE-IDM-01 | P0 | 同 commandId 重放 | execute count 仍为 1 |
| NE-IDM-02 | P0 | 新 commandId、同业务键、已脱离 | 不重复 detach，返回幂等结果或冲突 |
| NE-IDM-03 | P1 | ledger 重启恢复 | 不因进程重启重复 one-shot effect |

### 11.2 并发

| ID | 优先级 | 场景 | 预期 |
|---|---|---|---|
| NE-CON-01 | P0 | 同资源两个 detach | 一个执行，另一个 `resource_busy`/conflict |
| NE-CON-02 | P1 | 不同资源并发 detach | 可并行且状态互不污染 |
| NE-CON-03 | P0 | 锁后 parent 改变 | 二次校验失败，不从错误 parent 脱离 |

### 11.3 Fallback

| ID | 优先级 | 场景 | 预期 |
|---|---|---|---|
| NE-FBK-01 | P0 | validate 明确 unsupported、零 mutation | 仅显式配置时允许 legacy fallback |
| NE-FBK-02 | P0 | native 已 accepted | 禁止自动 fallback |
| NE-FBK-03 | P0 | native timeout/unknown | 禁止自动 fallback，转人工/重规划 |
| NE-FBK-04 | P0 | native succeeded | legacy script execute count 为 0 |
| NE-FBK-05 | P1 | fallback 审计 | ledger 记录原因、attempt ID 和模式 |

## 12. 集成与 E2E 场景

### 12.1 E2E-01 标准原生脱离

前置：child 挂载于 parent，native detach contract 可用，legacy 脚本哨兵已安装。

步骤：

1. runtime-agent 提交 canonical native effect command。
2. engine validate 并执行 detach。
3. 查询 command events。
4. 刷新平台 snapshot。
5. runtime 推进 TaskGoal。

通过条件：

- 参数与 contract 一致。
- native execute 计数为 1，所有脚本计数为 0。
- child parent 为空，`asmParentPath` 为自身 ID。
- dynamics/waypoint 符合请求。
- TaskGoal 只在平台证据出现后 succeeded。

### 12.2 E2E-02 错误 waypoint

提交一个不存在的 waypoint pack。

通过条件：

- validate 或 execute 返回 `waypoint_pack_not_found`。
- parent、dynamics、waypoint 和业务状态变量均不变化。
- native applied、detach callback 和脚本计数均为 0。
- TaskGoal 进入可诊断的失败/重规划状态。

### 12.3 E2E-03 第二领域复用

使用 orbital platform/probe capsule 数据执行同一个 detach effect。

通过条件：

- 不修改 registry、runtime 或 CLI 代码即可加载实例 contract。
- 完整通过 E2E-01 的无脚本和平台证据条件。
- 证明实现没有森林火灾领域硬编码。

## 13. 性能与稳定性

| ID | 优先级 | 场景 | 预期 |
|---|---|---|---|
| NE-PERF-01 | P1 | 1000 次 validate-only | 无状态泄漏、无脚本执行 |
| NE-PERF-02 | P1 | 多资源并发 effect | 锁粒度为 resource，不产生全局串行瓶颈 |
| NE-PERF-03 | P1 | ledger/events 长时间查询 | command 顺序和幂等结果稳定 |
| NE-PERF-04 | P2 | snapshot 延迟 | applied 与 observed 等待不阻塞 dispatcher |

性能阈值在实现前根据现有 engine 基线补充，本版不预设无依据的毫秒指标。

## 14. 回归范围

- 原有 `/PoiCmd` 和 `script_only` golden tests。
- `direct_action_script` 现有动作执行。
- `native_dynamics` 现有模式切换。
- Executor Catalog/Contract 缓存与 schema。
- AgentCommand validate/status/events。
- runtime TaskGoal active loop、command ledger 和平台 outcome evaluator。
- executor health 与 task execution UI 状态分离。

## 15. 测试执行顺序

```text
1. engine unit: registry + validator + detach
2. engine protocol: AgentCommand + ledger/events
3. no-script sentinel tests
4. CLI routing/audit
5. runtime contract/outcome
6. integration with mounted resource
7. second-domain genericity
8. regression and finish check
```

不得在 P0 单元测试未通过时进行想定级 native 灰度。

## 16. 通过条件

必须全部满足：

- 所有 P0 用例通过。
- native e2e 中 `/PoiCmd`、`do_action_ex`、`reevaluate`、ChaiScript 计数均为 0。
- 成功路径的平台关系、dynamics 和 waypoint 结果正确。
- 每个失败阶段有稳定错误码且不存在未声明的部分 mutation。
- command accepted 不会提前完成 TaskGoal。
- one-shot 重放、并发和 fallback 不造成双执行。
- 第二领域复用测试通过。
- legacy、direct action script 和 native dynamics 回归通过。
- 测试报告附带 contract、command events、前后 snapshot 和脚本旁路计数证据。

## 17. 交付物

- engine/CLI/runtime 自动化测试代码。
- native detach contract golden fixture。
- 无脚本哨兵 fixture。
- 两套领域实例 fixture。
- P0/P1 测试报告。
- 失败注入和前后状态 diff。
- 灰度前验收记录与回滚验证记录。

## 18. 修改记录

### 2026-08-17 v1

- 建立证明 native effect 真正绕过脚本的测试标准。
- 增加脚本哨兵、执行计数器、错误原子性、幂等、并发和 fallback 用例。
- 增加第二领域复用测试，防止把灭火想定逻辑写入通用 executor。
- 本版本仅落测试方案，没有新增或运行 native effect 测试代码。
