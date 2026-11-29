# runtime-agent 与平台 CLI 的目标架构说明

> 状态：实施基线，2026-10-27。适用范围：任务级实时决策与多仿真平台接入。本文描述当前分支已经采用的边界以及仍需验收的目标；逐项证据和未闭环项见《[SimulationGateway v1 实施记录](./simulation-gateway-v1-progress.md)》。

## 1. 决策与目标

将 `runtime-agent` 制成只依赖 `SimulationGateway v1` 契约的独立决策进程。每个平台交付自己的独立 CLI 服务；CLI 内含该平台 Provider，向 runtime 暴露同一契约，并通过原生接口连接引擎。增加符合 v1 语义的平台时，只开发、部署和配置对应 CLI，不修改 runtime 的平台接入代码。

这里的“独立运行”有两个边界：

- **进程与发布独立**：runtime、平台 CLI、引擎可分别启动、升级和部署在不同主机或操作系统；无共享文件系统依赖。CLI 也可在没有 runtime 时独立提供健康、能力和诊断接口。
- **执行依赖明确**：runtime 在 CLI 离线时仍可启动并保留会话、意图和锁，但不能凭缓存继续 active 派发。读写就绪状态与进程存活状态分开报告。

“固定发版”只覆盖 v1 已定义的观测、动作和命令语义。新平台若需要 v1 无法表示的决策输入、控制模式或任务效果语义，应设计 v2 或独立的可配置决策扩展，不能宣称任意平台永远不需要修改 runtime。

## 2. 当前实现与迁移目标

当前分支的默认 V1 active 主链路已经调整为 `runtime-agent → SimulationGateway v1 → gaeactor-cli → 引擎`；`LegacyV1ControlPlane` 仅由显式 `legacy-v1` 模式启用。runtime 的命令意图、任务锁和恢复状态仍由 SQLite 持久化，CLI 不以本地内存状态宣称权威完成；Bearer、完整 `runtimeContext`、原始 `commandId` 和稳定 `traceId` 会传到引擎。引擎侧新增能力声明、阵营观测投影、持久命令事件补读以及 `retire_if_absent`/`settle` 守卫。

以上是代码实施状态，不等同于发布验收完成。C++ 编译、真实三进程 active 链路、跨主机 TLS/身份部署和第二平台一致性套件仍按实施记录中的门禁执行。

目标主链路：

```mermaid
flowchart LR
  subgraph A[节点 A：runtime-agent，固定发行包]
    D[通用决策内核：目标、阵营视图、效果判断]
    X[执行协调器：持久意图、资源锁、对账]
    G[内置 SimulationGateway v1 客户端：契约、端点绑定、连接与游标]
    S[(runtime 持久数据：会话、意图、锁、游标)]
    D --> X --> G
    X --> S
  end
  subgraph B[节点 B：gaeactor-cli，独立服务]
    BG[Gateway v1 服务端]
    BP[GaeactorProvider：原生字段、动作与协议映射]
    BT[薄终端命令]
    BG --> BP
    BT --> BG
  end
  subgraph C[节点 C：Gaeactor 引擎]
    GE[世界状态、仿真时间、执行与最终守卫]
    GL[(权威命令/控制权记录)]
    GE --> GL
  end
  subgraph E[节点 D：另一平台 CLI，独立服务]
    EG[相同 Gateway v1 服务端]
    EP[该平台 Provider]
    EG --> EP
  end
  subgraph F[节点 E：另一平台引擎]
    FE[原生状态与命令能力]
  end
  G <-->|HTTPS JSON + 事件流，按 run 绑定其一| BG
  G <-->|同一 v1 契约，按 run 绑定其一| EG
  BP <-->|平台原生接口| GE
  EP <-->|平台原生接口| FE
```

`SimulationGateway` 在 runtime 内是**客户端接口和连接管理模块**，不是另一个集中部署的服务。`gaeactor-cli` 的名称保留为现有代码标识；“CLI 层”在本方案中是可独立运行的协议服务端加 Provider，供人使用的终端命令只是其薄客户端。持续决策不得每个 tick 启动 CLI 子进程。

## 3. 权责边界

| 事项 | runtime-agent | 平台 CLI / Provider | 引擎 |
| --- | --- | --- | --- |
| 目标、TaskGoal、战术计划、重规划 | 决策与持久化 | 只提供能力和执行证据 | 不承担任务级智能决策 |
| 阵营可见视图 | 对已获授权的观测做最终投影与 `snapshotHash` | 在传输前执行平台侧权限边界，提供拥有权/传感器来源等投影依据 | 提供原始权威状态和权限依据 |
| 仿真时间、实体与目标 | 消费规范化值，不制造真值 | 映射 ID、单位、坐标、来源；保留原生引用与版本 | 维护权威真值 |
| 动作目录与参数 | 按动态契约选择动作，提交前再次检查 | 从引擎发现并映射 Schema、`runtimeSafe`、风险、实体引用、`contractDigest`；无安全回退目录 | 声明并最终执行实际能力 |
| 控制权 | 按 run/阵营决定是否请求、续接或释放；保存租约引用 | 转发管理员与阵营操作，隔离凭据 | 最终裁决租约、代次与阵营归属 |
| 命令 | **先**持久化意图/锁；用原 `commandId` 派发和对账 | 校验契约，保留原始参数与运行上下文，映射原生请求，传回原始错误与权威状态 | 原子校验、幂等预占、持久命令和执行 |
| 完成与效果 | 区分受理、执行终态、目标效果；决定 settle/重规划/释放锁 | 传递阶段事件和效果证据，不代替 runtime 宣布任务达成 | 产生执行事件与最终命令状态 |
| 审计 | 记录决策依据与意图状态 | 记录请求到原生调用的关联和投递结果 | 保存平台权威执行记录 |

CLI 不能选择目标、替 runtime 保存任务锁、用本地 ACK 或缓存快照代替引擎结果；runtime 不能含 `/PoiCmd`、`recordSig`、`campSig` 等平台分支；引擎的最终权限校验不能只由 runtime 或 CLI 前置校验替代。

## 4. 运行绑定与契约

每个 run 保存 `providerEndpoint`、`protocolMajor`、`engineInstanceId`、`runFingerprint`、阵营范围和能力摘要。启动 active 前，runtime 与所选 CLI 协商协议版本，并核验严格实时观测、控制权、原子预占、持久幂等命令、权威状态回查及安全对账能力。缺项则拒绝 active；允许只读接入，但不能静默退回旧派发。

v1 的最小操作族：`inspect/bind`、`control.inspect/acquire/revoke/release`、`observation.get`、`event.since`、`action.list/describe/check`、`command.submit/status/retireIfAbsent/settle`。CLI 的能力响应声明不支持项、协议版本、动作契约摘要和引擎实例代次。动作命名可以包含平台扩展，但核心流程只依赖稳定操作语义。确切 HTTP 路径、请求 Schema 与错误码以 `contracts/simulation-gateway/v1/` 为规范来源。

平台字段需要在 CLI 内转换。若原生命令需要 Gaeactor 专用上下文，可由 CLI 在绑定/观测时生成不透明 `contextRef`，runtime 原样带回；CLI 负责将其与原生运行、阵营、实体版本和授权凭据组合成引擎所需请求。runtime 仍核对通用的 `engineInstanceId`、`runFingerprint`、观测版本和控制代次。不得把敏感凭据放入观测或工具文本结果。

## 5. 关键时序与故障语义

```mermaid
sequenceDiagram
  participant R as runtime-agent
  participant C as 平台 CLI / Provider
  participant E as 引擎
  R->>C: inspect + bind(runId, side)
  C->>E: 查询实时能力、代次、控制权
  E-->>C: 权威能力与状态
  C-->>R: v1 能力、观测/契约版本
  R->>C: observation.get + action.list
  C->>E: 查询实时状态与动作目录
  E-->>C: 快照、simTime、目录
  C-->>R: 授权观测与动作 Schema
  R->>R: 投影视图、规划、持久化意图和资源锁
  R->>C: command.submit(原 commandId、contextRef、控制代次)
  C->>E: 原生命令，完整 runtimeContext 与授权
  E->>E: 最终校验、原子预占、持久化
  E-->>C: accepted / 引擎命令 ID
  C-->>R: accepted 仅表示受理
  R->>C: command.status + event.since
  C->>E: 按原 ID 和游标读取权威证据
  E-->>C: 执行阶段与效果事件
  C-->>R: 保留来源、顺序、代次的证据
  R->>R: 判断任务效果，决定 settle 或重规划
```

发送超时＝`delivery_unknown`，不是“失败”；runtime 保留锁和原 ID，先查引擎权威状态。引擎明确 `command_not_found` 时仍须执行引擎提供的原子 `retire_if_absent` 或经证明等价的墓碑机制，之后才安全释放锁。CLI 离线、事件游标缺口、引擎重启/`engineInstanceId` 改变或租约代次不符时暂停新命令并要求重新绑定/对账。缓存只能用于诊断，不能作为 active 决策证据。任务效果只由 runtime 根据可见快照、事件和任务成功条件判断。

## 6. 部署、安全与扩展

- **单机**：runtime、CLI、引擎各自独立进程，走相同 v1 网络协议。**分布式**：runtime 与 CLI 可跨主机/OS，CLI 靠近原生引擎。配置端点和证书，不共享数据库或文件目录。
- 跨主机链路使用双向身份鉴别与加密；CLI 将调用者、阵营、run 和授权范围绑定，分离管理员与阵营凭据，记录关联 ID，但不记录令牌。引擎做最终守卫。平台引擎若不能做等效守卫，CLI 不声明 active 能力。
- runtime 负责 run 到一个 CLI 端点的绑定。可为同一平台部署多个 CLI，但一个 run/阵营在一个控制代次内只允许一个活跃写入者；靠引擎代次和幂等命令约束防双发。CLI 自身重启后应能通过引擎权威状态恢复；仅有 CLI 内存账本不满足 active。
- 新 run 可选择另一平台 CLI。运行中切换需显式迁移实体 ID、仿真时钟、未结命令和控制权；v1 不提供“改 URL 即热切换”的承诺。

## 7. 需要坚持的验收边界

发布固定 runtime 版本之前，需通过同场景直连/CLI 对照：阵营可见集合和哈希、引擎动作目录与契约、命令请求体与凭据、权威状态、断线后事件顺序和任务效果一致。写入对照使用隔离的引擎实例，不能向同一对战双发。还需验证两个阵营隔离、过期观测、重复 ID、送达未知、引擎重启、CLI 重启和协议不兼容。此前审计记录 Gaeactor 路径有 5 秒观测新鲜度与 15 秒命令上下文窗口；增加网络跳点后需测量并保持这些现有约束。

## 8. 仍需发布验收

1. 使用真实 Gaeactor 引擎完成 runtime、CLI、引擎三进程 active 场景，覆盖断线、CLI 重启、引擎重启和送达未知。
2. 完成跨主机 TLS/双向身份部署方案；当前 Bearer 是应用层授权，不替代传输加密。
3. 将阵营事件游标纳入 runtime 持久状态，避免长时间离线后只能依赖命令状态对账。
4. 第二平台须用相同黑盒一致性套件证明授权、时钟、坐标、幂等和事件补读；能力不足时只注册 readonly。
