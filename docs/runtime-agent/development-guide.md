# SimulationGateway v1 与 gaeactor-cli 开发文档

> 状态：实施指南，2026-10-27。接口与路径已经落入当前分支；规范来源是 `contracts/simulation-gateway/v1/`，实现状态与验证证据见《[SimulationGateway v1 实施记录](./simulation-gateway-v1-progress.md)》。配套阅读《runtime-agent 与平台 CLI 的目标架构说明》；本文件中的完成定义仍是发布门禁，不因代码存在而自动满足。

## 1. 交付目标与完成定义

在 `runtime-agent` 内实现平台无关的 `SimulationGateway` 客户端，并将 Gaeactor 原生接入收敛进可独立运行的 `gaeactor-cli` 服务端/Provider。runtime 只消费版本化观测、动作和命令契约；同一发布包选择不同 CLI 端点即可启动新 run。Gaeactor active 行为与当前直连路径等价，断线、重启与不支持能力均安全失败。

完成定义：

1. v1 Schema、错误码、状态机、版本兼容规则和适配一致性测试均已冻结并由 runtime 与 CLI 共用。
2. `gaeactor-cli` 可独立启动、连接引擎，完整提供控制权、实时观测、动作目录、校验、提交、权威状态、事件和安全对账。
3. `runtime-agent` 在无 CLI 时可启动和恢复自身持久状态，但 active 不就绪且不发新命令；连接恢复后按原 ID 对账。runtime 包中没有 Gaeactor 原生路径、字段或动作关键词的必需分支。
4. 同场景直连与 CLI 双路径契约/故障测试通过，分布式部署下仍满足现有新鲜度和命令过期窗口。
5. 第二平台 CLI 可以只依 v1 契约和测试套件开发；无法满足 active 必需能力时只读注册并返回明确原因。

## 2. 交付物与代码边界

| 交付物 | 内容 | 所有者 |
| --- | --- | --- |
| `contracts/simulation-gateway/v1/` | OpenAPI/JSON Schema、错误码、能力定义、状态机、兼容性规则；后续补独立黑盒一致性测试 | 双方共享；发布前冻结 |
| `runtime-agent` | `SimulationGatewayClient`、run 到 CLI 端点绑定、版本协商、超时/游标/恢复；保留规划、阵营投影、意图/锁和效果判断 | runtime 开发 |
| `gaeactor-cli` | v1 服务端、GaeactorProvider、原生 Hub/Manager/WS/Env IPC 接入、鉴权与审计、薄终端命令 | CLI 开发 |
| 引擎 | 权威状态、最终权限守卫、原子命令预占、持久命令/墓碑、事件来源 | 引擎维护；按缺口补接口 |

不要把共享契约实现成只在 runtime 源码里的类型定义。CLI 必须能在自己的发布/测试流程中独立校验 v1；可以发布独立契约包，也可以固定版本的 Schema 文件和黑盒测试套件。Provider 是 **CLI 内部模块**，不另起中央 Gateway 进程。

## 3. v1 协议草案

### 3.1 传输和通用约束

HTTP JSON 用于请求/响应；按游标补读的 HTTP 接口是权威事件来源，推送仅作加速，不能只依赖不断开的连接。跨主机部署必须增加 TLS 和双向身份鉴别，HTTP/事件均带 `traceId`、协议主次版本、run、阵营与操作者上下文。日志输出不得包含 Bearer、租约密钥或完整敏感观测。

通用标识：`runId` 是 runtime 会话绑定；`engineInstanceId` 标识引擎启动代次；`runFingerprint` 标识已加载对战；`observationVersion` 和 `eventCursor` 标识权威观测/事件位置；`commandId` 是调用方生成且跨重试不变的幂等 ID；`controllerEpoch` 是控制权代次。所有字段由 CLI 验证后映射原生值，不能让模型任意填写权限身份。Gaeactor 专属 `recordSig/campSig/iffcode` 等留在 Provider 内，通过 CLI 生成的不透明 `contextRef` 或显式映射承载；runtime 不解析它们。

响应统一含 `traceId`、`engineInstanceId`、`source=engine|adapter`、`observedAtSimTime`（适用时）。命令状态只有来源于引擎的结果可标记 `authoritative=true`。CLI 本地投递日志仅作诊断，不能生成权威成功状态。

### 3.2 v1 操作清单

| 操作（规范 HTTP 路径） | 输入关键项 | 输出/语义 | 权限 |
| --- | --- | --- | --- |
| `GET /v1/handshake` | 客户端支持的版本 | 兼容版本、CLI/Provider 版本、能力摘要、引擎可达性 | 已认证调用方 |
| `POST /v1/runs/{runId}/bind` | 阵营、预期引擎/对战标识 | 绑定引用、`engineInstanceId`、`runFingerprint`、能力、`contextRef`；不等于取得控制权 | 阵营调用方 |
| `GET/POST /v1/runs/{runId}/control/*` | `inspect/acquire/revoke/release`、控制代次 | 引擎权威控制状态；管理员和阵营操作分权 | 分级授权 |
| `GET /v1/runs/{runId}/observation` | 阵营、焦点、严格实时模式、最大年龄 | 仿真时间、观测版本、来源、规范化实体与权限/可见依据 | 阵营调用方 |
| `GET /v1/runs/{runId}/events?after=...` | 阵营、引擎代次、游标、页大小 | 保序的引擎事件、下一游标；缺口显式报错 | 阵营调用方 |
| `GET /v1/runs/{runId}/actions` | 主体、阵营、观测版本 | 当前引擎动作目录与版本、`runtimeSafe`、风险/可用性 | 阵营调用方 |
| `GET /v1/runs/{runId}/actions/{actionId}` | 动作 ID | 参数 Schema、单位/坐标、实体引用、前置条件、`contractDigest` | 阵营调用方 |
| `POST /v1/runs/{runId}/actions/check` | 主体、目标、参数、契约与观测版本 | 无副作用校验及规范化参数；**不是**提交授权 | 阵营调用方 |
| `POST /v1/runs/{runId}/commands` | `commandId`、原始语义参数、`contextRef`、控制代次、过期时间 | 引擎受理或明确拒绝；超时返回/记录送达未知 | 有控制权的阵营 |
| `GET /v1/runs/{runId}/commands/{commandId}` | 原 ID | 引擎权威状态、原错误码和阶段证据；未找到明确区分 | 同阵营 |
| `POST /v1/runs/{runId}/commands/{commandId}/retire-if-absent` | 原 ID、预期代次 | 引擎原子拒绝墓碑或等价结果；仅未见命令时成功 | 有控制权的阵营 |
| `POST /v1/runs/{runId}/commands/{commandId}/settle` | 原 ID、效果证据引用 | 引擎结算/释放执行资源；任务是否达成由 runtime 判断 | 有控制权的阵营 |

以上路径是可评审的**草案**。最终可用别的传输实现，但操作与失败语义必须一致。`cancel` 只有在平台能证明其实际语义时才作为可选能力暴露，不能把未支持取消伪装为成功。

### 3.3 能力与错误契约

`active` 所需能力为 `strictLiveObservation`、`factionGuard`、`controllerEpoch`、`atomicReservation`、`durableCommands`、`authoritativeStatus`、`retireIfAbsent`、`eventReplay` 和 `settleOrEquivalent`。每项包含 `supported`、`source`、`version`、`reasonIfUnavailable`。CLI 不可用内置回退契约或本地内存账本将任一项报为支持。

统一错误体：`{code, message, field?, retryable, nextStep, traceId, commandId?}`。至少定义 `INCOMPATIBLE_PROTOCOL`、`ACTIVE_UNSUPPORTED`、`AUTH_DENIED`、`CONTROL_LOST`、`ENGINE_EPOCH_CHANGED`、`STALE_OBSERVATION`、`SCHEMA_MISMATCH`、`COMMAND_CONFLICT`、`COMMAND_NOT_FOUND`、`DELIVERY_UNKNOWN`、`EVENT_GAP`、`UPSTREAM_UNAVAILABLE`。`retryable=true` 不意味着自动用新 ID 重发；`DELIVERY_UNKNOWN` 的下一步固定为用原 ID 查状态。

### 3.4 示例（拟议格式）

CLI 的动作目录给出参数 Schema 和可读说明；runtime 选择动作后传送结构化命令，不拼接 shell 文本：

```json
{
  "protocolVersion": "1.0",
  "runId": "run-example",
  "sideId": "side-example",
  "commandId": "stable-command-id",
  "engineInstanceId": "engine-boot-example",
  "observationVersion": "observation-42",
  "controllerEpoch": 7,
  "contextRef": "opaque-provider-context",
  "actorId": "entity-17",
  "actionId": "catalog-action-id",
  "contractDigest": "sha256:example",
  "params": {},
  "deadlineSimTime": 315.0
}
```

`contextRef` 只作短期不透明引用，须绑定 run、阵营、引擎代次、观测与过期时间；它不是免鉴权凭据。CLI 服务端仍按调用方身份和控制权重新校验，GaeactorProvider 将其映射为完整的原生 `runtimeContext`，再由引擎最终守卫。参数仍必须按动作 Schema 校验；对不识别字段报错，避免无意丢弃关键上下文。

## 4. 命令状态机与恢复规则

```text
intent_recorded + lock_held
  ├─ submit → engine_accepted → engine_running → engine_terminal
  │                                  └→ runtime 检查效果 → settle / replan
  └─ 请求或响应超时 → delivery_unknown + lock_held
                            └→ status(同一 commandId)
                                  ├→ 引擎有记录：恢复跟踪
                                  └→ command_not_found：retire_if_absent 成功后释放锁
```

`accepted` 是命令受理，`engine_terminal` 是执行终态，`effect_confirmed` 是 runtime 基于任务条件确认的结果，三者不能合并。`command_not_found` 单独不足以释放锁，因为迟到请求仍可能执行；只有引擎原子拒绝墓碑或经证明等价的机制允许安全释放。CLI/网络故障期间禁止自动换 ID 重试。引擎代次变化时旧控制权和观测失效，先重绑定并对账。

## 5. 分组件开发任务

### 5.1 契约与一致性套件

- 固定 Schema 和操作语义、版本协商规则：同一主版本内只加可选字段，语义破坏必须升主版本；未知必需能力使 active 握手失败。
- 准备只读、active、越权、过期、响应丢失、引擎重启和事件缺口的黑盒 fixtures；用同一套测试验证 runtime 客户端与每个 CLI 服务端。
- 定义不透明原生上下文的签名/过期/阵营绑定；定义实体稳定 ID、坐标参考系、单位和观测来源字段，避免误当作平台间等价语义。

### 5.2 runtime-agent

- 将 `ControlPlaneGateway` 改为真正的平台无关接口，客户端只持有 CLI endpoint、版本、能力和连接/游标状态。run 绑定需持久化并在重启后重协商。
- 将当前 `LegacyV1ControlPlane` 的 Hub/Manager/WS 原生请求、`recordSig/campSig` 转换、动作关键词与位置补全迁出通用路径；保留阵营视图投影、意图/锁、重规划和效果证据状态机。
- `runtime-agent/src/app.ts` 的 active 装配切换为 v1 客户端；过渡期可保留直连路径为受控对照开关，只有等价测试通过后再移除。CLI 离线时 liveness 可以通过，但 active readiness 失败，且不得读静态快照继续决策。
- 提交前再次做阵营/可见目标/实体引用校验；读到能力目录失败时停止新动作准入。恢复时先查原 ID、引擎代次和事件游标。

### 5.3 gaeactor-cli

- 在 `src/simulation-gateway/routes.ts` 和 `schema.ts` 实现 v1 服务端及严密 Schema；Provider 位于 `src/simulation-gateway/provider.ts`。原生动作与状态适配继续复用 `agent-command/` 和 `runtime/snapshot.ts`，但 active 不允许内置契约或旧 `/PoiCmd` 回退冒充引擎能力。
- GaeactorProvider 负责读取 `/RuntimeCapabilities`、`/RuntimeControl`、`/AgentRuntimeState`、`/AgentExecutors`、原生命令状态和事件；以严格实时模式返回观测与引擎 `simulationTime`，不得使用 `Date.now()`、空平台或加载时静态数据冒充 active 快照。
- 动作目录必须反映引擎最新契约，保留 `runtimeSafe`、风险/审批、`entityReferences`、`contractDigest` 和可用性。目录失败就拒绝新 active 动作，不回退内置目录。
- 提交路径显式保留和映射 `runtimeContext`、原始 `params`、`commandId`、阵营凭据、控制代次与过期时间，只送引擎持久命令协议；active 不能落到 `/PoiCmd`、`/AgentAction` 或 Manager 兼容派发。
- 状态/事件接口只将引擎记录标为权威；本地投递日志用于追踪但不能替代。保留 `command_not_found`、`retire_if_absent`、`settle` 的原始语义；WS 断线后用游标补读并去重。
- 旧会话兼容路径可保留但必须与 active 路由隔离，并有独立回归测试。终端 CLI 调用同一个 v1 服务端，不维护另一套执行逻辑。

### 5.4 引擎与其他平台 CLI

Gaeactor 引擎现有的最终守卫、原子预占和持久命令是否完整满足 v1，需要在新分支重新确认；发现缺口时补引擎接口，不能由 CLI 内存状态模拟。AFSim 等平台先实现 `handshake`、授权观测和动作目录，声明只读；拿到真实原生协议和权限语义后再逐项开放控制、提交和对账。

## 6. 分阶段实施与回退

| 阶段 | 工作 | 门槛与回退 |
| --- | --- | --- |
| A 契约 | 冻结 v1 Schema、错误码、能力清单、fixtures | 双方同意后才写 active 路由；变更需版本化 |
| B Gaeactor CLI | 补齐严格观测、控制权、目录、持久命令、事件和对账 | CLI 独立黑盒测试通过；旧 active 直连仍可用 |
| C runtime 接入 | 内置 Gateway 客户端，按 run 绑定 CLI，保留临时直连对照开关 | 录制观测对照与隔离引擎写入测试均等价；失败切回直连，不共享同一对战双发 |
| D 分布式验证 | 分主机部署，断网/重启注入，测量延迟 | 不越权、不双发、不丢权威状态；满足已有 5 秒观测新鲜度与 15 秒上下文窗口 |
| E 固定发行 | 移除平台硬编码，发布 v1 runtime 与一致性套件 | 新平台只需提供通过套件的 CLI；不支持能力显式降级为只读 |

## 7. 验收测试矩阵

| 类别 | 必测断言 |
| --- | --- |
| 行为等价 | 相同录制输入下，直连与 CLI 路径的阵营可见实体/事件、`snapshotHash`、动作准入、TaskGoal 状态和效果判定一致；隔离引擎比较命令请求体/授权上下文 |
| 权限 | 双阵营相互看不到不可见实体和对方 ACK；越权主体/目标、过期控制代次、伪造 `sideId` 均在 CLI 和引擎被拒绝 |
| 时钟与契约 | `simTime` 来源为引擎；坐标/单位/实体 ID 映射可逆或明确有损；目录更新/`contractDigest` 改变时旧动作拒绝 |
| 幂等与故障 | 相同 `commandId` 重试不双发；提交响应丢失、CLI/引擎重启、游标缺口、`command_not_found` 都保留锁并安全对账 |
| 独立性 | runtime 在无 CLI/引擎时能启动和恢复持久状态，但 active 不就绪；CLI 无 runtime 可启动并服务诊断；多主机不共享文件系统 |
| 版本 | 不兼容主版本拒绝绑定；缺少必需 active 能力只读；未知可选动作不导致 runtime 崩溃 |
| 性能 | 记录端到端观测年龄、校验/提交耗时和事件滞后；新增跳点不突破现有 5 秒与 15 秒约束 |

## 8. 部署与运维约定

runtime 配置只指定 v1 CLI endpoint、run 绑定与受保护的客户端身份；CLI 配置引擎原生 endpoint、服务证书、可用模式及凭据来源。敏感凭据通过受控配置注入，不写入文档、日志或命令行参数。单机和跨主机使用同一协议；反向代理不得改写命令 ID、上下文和事件游标。健康检查拆为 `live`（进程可服务）与 `readyForActive`（引擎、能力、权限与代次已确认）。每条请求记录 `traceId/runId/commandId/engineInstanceId`，便于按原 ID 跨三层追踪。

运行中切换 CLI 不是 v1 的常规操作。新 run 可选择另一 CLI；若必须迁移现有 run，先停止新提交，结清或保留所有未结命令，迁移实体映射、时钟、事件游标与控制权，再建立新绑定并做效果核对。

## 9. 后续验收项

1. 真实引擎三进程联调后冻结 `contextRef` 15 仿真秒窗口和 5 秒最大观测年龄的性能基线。
2. 持久化逐阵营事件游标并加入 `EVENT_GAP` 恢复测试；引擎重启继续以 `engineInstanceId` 变化强制失效，不跨代续读。
3. 补共享黑盒一致性测试并让第二平台 Provider 独立运行；本指南不承诺未知平台能支持 active。
