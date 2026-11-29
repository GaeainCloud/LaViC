# Runtime-Agent V1 阵营隔离与最终任务目标驱动设计

日期：2026-09-20

状态：设计提案，待按阶段实施；本文不表示所述能力已经实现。

适用范围：`runtime-agent`、V1 Hub / Hub Manager / WS 接口，以及必要的 LaViC 阵营数据接入。

交付边界：本次交付设计文档；屏蔽 V2、协议扩展和业务代码改动列入后续实施。

## 1. 设计目标

### 1.1 用户目标

由使用者为每个阵营给出最终任务目标，runtime-agent 根据本阵营可见世界状态持续生成、修改和分解子目标，通过本阵营实例执行，利用实际反馈验证进度，直至最终目标满足，或形成有证据的失败、阻塞、人工介入结论。

红方与蓝方在同一次 LaViC 仿真中独立决策、共同影响世界。阵营是任务、知识、资源和执行权限的强制边界，不是提示词中的角色描述。

### 1.2 必须达成的设计目标

| 编号 | 目标 | 完成标准 |
| --- | --- | --- |
| G1 | 仅启用 V1 接入 | 启动、重连、后台脚本及手动操作均不能创建 V2 控制面客户端；显式配置 V2 返回明确错误 |
| G2 | 最终目标驱动 | 每个可执行 TaskGoal 均能追溯到本阵营的最终目标；无目标来源的自动命令不能执行 |
| G3 | 动态层级分解 | 运行中能够按证据新增、更新、替换和取消子目标；支持中间里程碑与可执行叶子节点 |
| G4 | 正确判定最终完成 | 最终目标按预先确认的成功条件和世界证据判定；已有子任务全部成功不自动等于总目标成功 |
| G5 | 阵营执行隔离 | 决策 agent、目标、执行器及所有被控制实例的阵营一致；越权在产生引擎副作用前被拒绝 |
| G6 | 同场景双边并行 | 同一 `recordSig` 下同时存在红、蓝两个独立决策运行；启动或停止一方不覆盖另一方 |
| G7 | 阵营知识隔离 | agent 只获得本阵营状态、获准公开信息及本阵营有效观测；对方隐藏状态和计划不进入 prompt |
| G8 | 反馈与持续重规划 | ACK、执行完成、效果满足分别记录；失败和环境变化能触发重规划，且具有预算与防重复机制 |
| G9 | 运行边界可靠 | 断线、停止、重启和异步结果晚到时，不把旧运行结果应用到新运行，不盲目重复下发 |
| G10 | 可解释、可验证 | 能追溯“最终目标 → 子目标 → agent run → command → 引擎反馈 → 完成证据”，并通过双阵营验收 |

“目标驱动”不承诺所有输入目标一定可达。目标缺少可评估条件、资源不足或世界状态不满足前提时，系统应明确说明未完成原因，不能通过改写成功条件或停止生成子任务来制造完成结果。

### 1.3 本轮范围与后续范围

本轮实现计划必须覆盖：V1-only、阵营身份与视图、最终目标与层级 TaskGoal、唯一执行入口、引擎侧阵营校验、最小在途命令恢复、观测与验收。它们共同构成双阵营模式的发布条件。

后续再扩展：跨进程 agent 集群、联盟共享控制、运行中阵营归属转移、通用市场式任务分配、大规模历史记忆、V2 重新接入。内部数据模型预留扩展点，但不能让这些工作阻塞本轮闭环。

## 2. 当前源码基础与缺口

本文以当前工作区源码为准。历史文档中的 “TaskGoal v2” 指任务系统演进版本，不等于控制面接入模式 `controlPlane.mode=v2`。**屏蔽后者不能删除现有 TaskGoal / AgentOrchestrator 能力。**

| 源码位置 | 当前实现 | 本设计要求 |
| --- | --- | --- |
| [app.ts](../../runtime-agent/src/app.ts)、[index.ts](../../runtime-agent/src/index.ts) | 按配置选择 V1 或 V2，未提供 mode 时存在推断分支 | 统一 V1-only 配置解析，禁止静默回退 |
| [start-daemon.sh](../../runtime-agent/scripts/start-daemon.sh) | 默认 mode 仍为 V2，含 CLI 启动逻辑 | 默认 V1；runtime 启动健康不依赖 gaeactor-cli |
| [legacy-v1.ts](../../runtime-agent/src/control-plane/legacy-v1.ts) | 直连 Hub / Manager，接收 WS；`iffcode` 只过滤平台列表 | 拆出运行绑定、阵营视图和统一命令守卫 |
| 同上 `#iffcodeToRole()` | 将 red 固定映射 hostile、blue 固定映射 friendly | 敌我关系必须相对于当前阵营计算 |
| 同上 `#buildWsTargets()` | 在全量平台上构建目标；有基于实体真值补充位置等路径 | 按观测来源阵营隔离；对方缺失观测字段不可用全量真值补齐 |
| [runtime-manager.ts](../../runtime-agent/src/runtime/runtime-manager.ts) | 场景、会话主要按 `recordSig` 管理；同 recordSig 启动时会停止旧 session | 一次仿真之下显式管理多个阵营运行 |
| [agent-contract.ts](../../runtime-agent/src/agents/agent-contract.ts) | 有 authority、group、scope，无不可变阵营身份 | 阵营由运行绑定，不能由 LLM 修改 |
| [task-goal-types.ts](../../runtime-agent/src/runtime/task-goal-types.ts) | TaskGoal 必须绑定 executor，仅有 `parentGlobalGoalId` | 区分里程碑和动作节点，加入父子关系和作用域 |
| [runtime-manager-taskgoal.ts](../../runtime-agent/src/runtime/runtime-manager-taskgoal.ts) | GlobalGoal 主要是 objective/state；可由已有子节点全部成功触发完成 | 增加明确验收条件，独立评估最终目标 |
| [executor-catalog.ts](../../runtime-agent/src/runtime/executor-catalog.ts) | 主要按 executorId 白名单筛选，`*` 可选全部 available | 先按阵营和控制权过滤，再做角色权限过滤 |
| [permission-arbiter.ts](../../runtime-agent/src/runtime/permission-arbiter.ts) | 有角色权限，世界上下文过期校验尚为占位 | 阵营硬校验、相关事实版本检查和生命周期检查 |
| [AgentDto.hpp](../../GaeactorEngineDynaModex/dyniel/gaeactor-hub/httpserver/dto/AgentDto.hpp) | 运行态实体已有 `iffcode`；AgentCommand 未携带本方案的完整上下文 | 增加可验证的运行上下文和原子阵营检查 |
| [driverpool.cpp](../../GaeactorEngineDynaModex/dyniel/gaeactor-hub/datadriver/driverpool.cpp) | 有命令账本及 direct/legacy 执行；去重与执行不在同一个预占事务中 | 执行前原子预占、阵营检查、运行代次校验 |

复用现有 `AgentLoopRunner`、`TaskGoalGraph`、`ExecutorCatalogStore`、`EventRouter`、`TemporalEvidenceLedger` 和 outcome evaluator。避免并行维护第二套相同职责的任务系统。

## 3. 总体架构与状态所有权

### 3.1 推荐部署

第一版采用一个 runtime-agent 服务管理一次仿真的两个阵营运行。每个阵营可有多个决策 agent，但只保留一个目标图写入口和一个执行协调器。

```mermaid
flowchart TD
    U[使用者定义红蓝最终任务目标] --> B[BattleRuntime: recordSig + battleRunId]
    H[V1 Hub / Hub Manager / WS] --> W[WorldIngestor: 权威世界与观测事件]
    W --> R[红方 FactionView]
    W --> L[蓝方 FactionView]
    B --> RG[红方 MissionGoal / TaskGoalGraph]
    B --> BG[蓝方 MissionGoal / TaskGoalGraph]
    R --> RA[红方 AgentOrchestrator]
    L --> BA[蓝方 AgentOrchestrator]
    RA --> RG
    BA --> BG
    RG --> RE[红方 ExecutionCoordinator]
    BG --> BE[蓝方 ExecutionCoordinator]
    RE --> G[V1DispatchGuard]
    BE --> G
    G --> HG[Hub 命令准入: 身份 / 阵营 / 代次 / 资源]
    HG --> E[本阵营实例执行]
    E --> H
    W --> J[MissionOutcomeEvaluator / 受控裁判]
    J --> RG
    J --> BG
```

WorldIngestor 可以持有全量世界，但不属于 agent 可调用工具。FactionView 是不可变投影，不能将带全量状态引用的对象传给 agent 后仅依靠提示词限制读取。

### 3.2 身份层级

| 字段 | 语义 | 生命周期 |
| --- | --- | --- |
| `recordSig` | LaViC 想定/记录标识，保留现有含义 | 同一想定可能执行多次 |
| `battleRunId` | 一次真实仿真执行的标识 | 仿真重新开始必须更换 |
| `factionId` | LaViC 阵营标识，规范值采用 `campSig` | 在一次运行中不可修改 |
| `runtimeSessionId` | 阵营决策会话标识 | 红蓝分别分配；一方重启不影响另一方 |
| `controllerEpoch` | 阵营控制者代次，单调递增 | 阵营控制者替换或重新授权时递增 |
| `agentId` | 阵营内部决策角色 | 与引擎实例 ID 分开 |
| `engineAgentId` | 引擎可执行实体 ID | 必须在当前 battle 中解析 |

内存键建议使用结构化作用域或无歧义序列化，不能简单依赖可能含分隔符的字符串拼接：

- Battle：`[recordSig, battleRunId]`。
- 阵营运行：`[recordSig, battleRunId, factionId]`。
- Agent / 目标 / 消息 / 缓存：上述作用域加对象 ID。
- 引擎资源锁：`[battleRunId, engineAgentId, resourceChannel]`，另存持有者阵营与 controllerEpoch。

资源锁不能仅以 `factionId` 分区，否则错误映射时可能为同一物理资源生成两把互不冲突的锁。

### 3.3 状态所有权

- 引擎拥有实例阵营、真实状态和动作执行事实。
- BattleRuntime 拥有运行代次、阵营映射和底层连接生命周期。
- FactionRuntime 拥有本方视图、消息、记忆、agent runs 和任务图。
- TaskGoalGraph 是目标状态的唯一写入口；异步回调通过串行事件应用器提交结果。
- ExecutionCoordinator 拥有执行意图、资源预留、命令账本和在途恢复。
- MissionOutcomeEvaluator 拥有目标验收结果；LLM 不能直接写 `succeeded`。
- MatchEvaluator 可按想定规则评定比赛结果，但不能把一方目标成功自动等同于另一方失败。

## 4. V1-only 接入设计

### 4.1 配置与入口

1. `controlPlane.mode` 缺省为 `v1`；显式 `v2` 在创建连接前返回 `CONTROL_PLANE_MODE_DISABLED`。
2. `app.ts` 与 `index.ts` 使用同一配置解析函数，不再分别推断 mode。
3. 保留 `ControlPlaneGateway` 接口用于测试与隔离实现；运行装配只创建 V1 实现。
4. 启动脚本、示例、诊断页、重连 API 和 UI 均只提供 V1 路径。
5. `gaeactor-cli` 源码暂时保留，取消它作为 runtime 的启动和健康依赖。不可因为本轮屏蔽 V2 而停止其他使用者已经启动的 CLI 服务。
6. Hub / Manager 地址显式配置或从同一 battle 绑定中发现；运行中不能自动切换到“扫描到的第一个可用仿真”。
7. `CONTROL_PLANE_BASE_URL` 兼容期只作为 Hub URL 别名，冲突时报错；文档与脚本不再默认指向 CLI 3013。

### 4.2 V1 不等于只使用旧 PoiCmd

保留当前 V1 直连引擎能力：

- `/AgentRuntimeState`、实例元数据、引擎 WS：世界和观测输入。
- `/AgentExecutors`、executor contract：发现本轮执行能力。
- `/AgentCommand/validate`、`/AgentCommand`、状态及事件查询：优先执行协议。
- `/PoiCmd`、`/AgentAction`、Manager 操作：仅在明确的兼容适配器内使用。

这些都是 V1 引擎接入能力，不要求经过 gaeactor-cli。能力不足时禁用对应 executor 并说明原因，不能静默切到 V2，也不能绕过阵营守卫直发旧接口。

### 4.3 同一 battle 的连接共享

将现有 `LegacyV1ControlPlane` 中连接级缓存、当前 recordSig、事件订阅和 WS 状态收敛到 battle 级传输对象；阵营由独立投影处理，不在共享对象上切换可变 `iffcode`。

一次采集生成带 `worldRevision` 的原始帧，再分别生成红蓝视图。双方不会因为各自调用 `getSnapshot()` 而推进同一个伪仿真时钟。启动第二个阵营也不能改写第一个阵营的事件作用域。

## 5. 阵营模型与权威映射

### 5.1 阵营与角色是两个维度

```ts
interface FactionDefinition {
  factionId: string;              // 规范值 = LaViC campSig
  displayName: string;            // 红方、蓝方等展示名称
  engineIffCodes: string[];       // 精确映射；不得假设某个数字或颜色是固定阵营
  relations: Record<string, "hostile" | "neutral" | "allied">;
}

interface FactionRunScope {
  recordSig: string;
  battleRunId: string;
  factionId: string;
  runtimeSessionId: string;
  controllerEpoch: number;
}
```

`group` 继续表示本方内部的协作分组；`authorityLevel=supervisor` 只在本阵营有效。`allTaskGoals`、`executorCatalog=["*"]` 均表示本阵营范围内的全部，不得越过阵营边界。

### 5.2 LaViC 字段映射

LaViC 前端使用 `campSig` 管理阵营，实例存在 `agentCamp`，运行态实体提供 `iffcode`。这几个字段不能无条件互换。[Camp.java](../../LaViCServiceRemix/lavic_common/src/main/java/com/gaea/camp/pojo/Camp.java) 中 `iffCode` 默认是生成的字符串标识，不能假设它包含 red/blue，也不能依赖数字 1/2 的约定。

启动流程：

1. 通过 LaViC 阵营数据或受控的场景 manifest 获取 `campSig ↔ iffCode` 映射。
2. 从当前 V1 引擎读取实例 ID、`iffcode` 和可用实例元数据。
3. 通过场景内验证过的 ID 关联建立 `engineAgentId → factionId`；不能按显示名称、颜色或 ID 前缀猜测。
4. 有多来源时要求一致。未知 iffcode、重复映射或元数据冲突使相关实体进入 `unresolved`，不可作为执行实例。
5. 生成 `ownershipRevision`；执行时校验当前归属，不只检查启动时缓存。

第一版阵营归属在 battle 内冻结。检测到归属变化时暂停相关实例的新指令并对账，不把旧任务直接转移到新阵营。动态子实例必须由引擎提供明确归属，或提供经验证的创建者继承关系；不能仅依靠 UI 父子树猜测。

### 5.3 阵营绑定规则

- 使用者加载 workspace 时选择 faction；runtime 为其中的 agent 契约绑定该阵营。
- Agent.md 可以声明期望 `faction_id` 用于一致性校验，不能覆盖运行绑定。
- 未声明时只允许继承当前明确的 FactionRunScope；不能默认蓝方。
- 同一模板可分别装配到红蓝，但内存、任务 ID 和运行记录必须分域。
- TaskGoalPatch 中的 owner 必须是本方合法决策 agent；不能冒充更高 authority。
- LLM 不得提交或修改 `factionId`、`battleRunId`、`controllerEpoch`；这些字段由可信运行层填充。
- 中立或未知归属实例默认不可被双方控制。联盟关系不自动授予控制权。

## 6. 阵营可见世界与公平对抗

### 6.1 可见性矩阵

| 信息 | 本方 agent | 对方 agent | 管理员/裁判 |
| --- | --- | --- | --- |
| 本方可共享实例状态 | 按角色授权 | 仅经有效观测获得的字段 | 可查看 |
| 本方 executor、资源余额、命令回执 | 按角色授权 | 不可查看 | 可查看 |
| 本方目标图、计划、记忆、消息 | 按角色授权 | 不可查看 | 可查看 |
| 对方实体精确状态 | 仅来自本方有效观测或公开规则 | 对方自己的授权状态 | 可查看 |
| 公共地图、想定公开规则 | 可查看 | 可查看 | 可查看 |
| 未知来源事件/观测 | 隔离诊断，不进入规划 | 同左 | 可诊断 |

`friendly/hostile/neutral/unknown` 是 `relation(viewerFaction, observedFaction)` 的计算结果。任何颜色都不能被固定定义为“友方”。如果阵营身份本身未被观测确认，给 agent 的关系应为 unknown，而不能泄露内部归属注册表。

### 6.2 观测投影要求

1. 原始事件先解析观测者实例，再通过注册表确定观测阵营。传感器子实例需要显式映射到其归属。
2. 按观测阵营分流后，再执行融合、去重、摘要和 prompt 裁剪。
3. Track 索引至少包含 `[battleRunId, viewerFactionId, observationIdentity]`，不能把双方同一实体的观测先合并再分流。
4. 对方的精确位置、名称、存活与资源信息不能从原始平台表补到观测缺失字段中。
5. `remove` 只更新相应观测关系。失去观测不等于实体销毁，也不等于目标已完成。
6. 数据必须带 `observedAt`、来源、质量和有效期；过期观测保留为“最后已知”，不能作为新鲜事实。
7. 公开事件由受控白名单声明；不能把所有全局事件作为“公共态势”广播。
8. 策略判定、任务评估、executor 筛选、消息、日志查询 API 和 prompt 缓存均包含阵营作用域，防止从旁路泄露。

当前 `task-goal-context-view.ts` 中基于角色和文本特征的裁剪，可保留为阵营过滤之后的上下文压缩，不能承担阵营授权。

### 6.3 目标评估的信息边界

每个最终目标指定 `evaluationAuthority`：

- `faction_evidence`：仅用本方可见证据判定。
- `referee`：受信裁判读取全量世界，向本方只返回规则允许的结果、进度或证据摘要。

裁判真值不得作为规划 prompt 的输入。裁判是否发布中间进度必须在想定规则中明确，避免通过高频进度查询侧漏对方隐藏状态。

## 7. 最终目标与层级 TaskGoal 数据模型

### 7.1 MissionGoal：最终任务目标

保留已有 API 中 `GlobalGoal` 的兼容映射，内部统一称 `MissionGoal`，新增如下核心字段：

```ts
interface MissionGoal {
  missionGoalId: string;
  scope: FactionRunScope;
  objective: string;
  successCriteria: Predicate;       // 使用受限、可校验的结构化规则
  failureCriteria?: Predicate;
  constraints: Constraint[];
  deadline?: { clock: "simulation" | "wall"; at: number };
  evaluationAuthority: "faction_evidence" | "referee";
  criterionRevision: number;
  state: "draft" | "active" | "blocked" | "finalizing"
    | "succeeded" | "failed" | "cancelled";
  pendingOutcome?: "succeeded" | "failed" | "cancelled";
  progress: GoalProgress;
  planningBudget: PlanningBudget;
  completionEvidenceRefs: string[];
  revision: number;
}
```

`Predicate`、`Constraint`、`GoalProgress`、`PlanningBudget` 为拟新增领域类型，须在实现时分别建立 schema，不能以任意 JSON 或可执行表达式替代。规则最小集支持 `all/any`、数量/比例、区域到达、状态匹配、持续时间、可信事件发生及约束满足。

规则评估输出 `satisfied / not_satisfied / unknown`。字段缺失、数据过期、时间基准不可用时返回 unknown，不能当作 false 后无限重试，更不能当作成功。

自然语言目标先转换为结构化草案并展示；缺少可评估条件时保持 draft。使用者确认后激活。已提供合法结构化目标时可直接激活，不增加无意义的重复确认。

规划 agent 只能提出分解方案，不能放宽最终成功条件、期限或限制。使用者修订条件时增加 `criterionRevision`，失效旧规划及尚未提交的执行意图，并记录变更原因。

规则采用受限 AST；首版建议定义以下最小结构，并由服务端注册的 evaluator 实现业务指标：

```ts
type Predicate =
  | { op: "all" | "any"; items: Predicate[] }
  | {
      op: "metric";
      metricId: string;
      args: Record<string, unknown>;
      compare: "eq" | "gte" | "lte";
      value: number | string | boolean;
      maxEvidenceAgeMs: number;
    }
  | {
      op: "maintain";
      condition: Predicate;
      duration: { clock: "simulation" | "wall"; seconds: number };
    };
```

`metricId` 是带版本的受信注册项，其参数、输出类型、证据来源和阵营访问范围均有 schema；数量、比例、到达、事件发生作为注册指标实现。禁止任意 JS、任意数据库查询或 LLM 自行声明的指标。聚合条件必须非空；比例分母和量化实体集合必须明确，缺失实体或过滤后空集合不能产生“全满足”的假成功。maintain 遇到 false 重置窗口，遇到 unknown 中断连续证据，不能累计断线期间时长。

例如虚拟物流目标的成功条件可定义为：

```json
{
  "op": "all",
  "items": [
    {
      "op": "metric",
      "metricId": "logistics.completed_deliveries.v1",
      "args": { "manifestId": "manifest-own-001" },
      "compare": "gte",
      "value": 3,
      "maxEvidenceAgeMs": 5000
    }
  ]
}
```

示例指标属于待实现的验收 fixture；必须从可信交付记录计算，不能从 TaskGoal 成功数量推导。阵营作用域由 evaluator 注入，`args` 不允许指定别的阵营。事件证据可长期保存，但指标必须给出当前已同步至何时的证明；`maxEvidenceAgeMs` 检查的是证据投影新鲜度，不是强迫历史交付事件在五秒内发生。

`GoalProgress` 保存各条件的三值结果、已知数值、未知原因、证据引用和更新时间；不能默认用“完成子任务数/当前子任务数”代表最终进度。`PlanningBudget` 至少包括 maxDepth、maxActiveGoals、maxNewGoalsPerRun、maxReplansPerGoal、maxConcurrentRuns、LLM 调用额度和无进展期限；运行配置设上限，agent 不能自行提高。

### 7.2 TaskGoal：里程碑与动作叶子

```ts
interface TaskGoalBase {
  taskGoalId: string;
  scope: FactionRunScope;
  rootMissionGoalId: string;
  parentTaskGoalId?: string;
  ownerAgentId: string;
  objective: string;
  contribution: string;            // 对父/最终目标的贡献说明
  dependsOn: string[];
  priority: number;
  successCriteria: Predicate;
  sourceAgentRunId: string;
  revision: number;
  planRevision: number;
  attempt: number;
  supersedesTaskGoalId?: string;
}

type TaskGoal = TaskGoalBase & (
  | { kind: "milestone"; decompositionStatus: "open" | "sealed" }
  | { kind: "action"; executorId: string; executorParams: Record<string, unknown> }
);
```

父子边表达“目标分解”，`dependsOn` 表达“执行先后依赖”，二者不能混用。只有 action 节点进入执行器，milestone 不需要伪造 executor。

第一版采用单父节点目标树，加同一最终目标内的依赖 DAG。限制最大深度、活动节点数和每轮新增数，防止无限分解。跨阵营父节点、跨最终目标依赖和环形依赖均拒绝。

milestone 的 `open` 表示子计划仍可扩展，`sealed` 表示该版本分解已经闭合；sealed 由规划 batch 显式声明，经协调器校验后写入。里程碑自身验收条件始终有效；不能只靠 sealed 或子节点全成功来判定。动作的成功条件不得弱于 executor contract 的必需执行证据，LLM 只能在授权范围增加业务条件。

### 7.3 Patch 与原子计划应用

延续 create/update/cancel 操作，新增 `kind`、父节点、贡献及计划版本；阵营字段由服务端填入。建议增加 `TaskGoalPatchBatch`，包含：

- `expectedGraphRevision`、`rootMissionGoalId`、`expectedCriterionRevision`。
- 来源 agent run、输入视图版本、executor catalog 版本。
- 本轮 patches、被替换节点及替代关系。

先在候选图上统一验证，再整体提交，避免“子节点已创建、依赖节点失败”的半个计划。无关目标的变更可使用被读取节点的 revision 集合减少不必要冲突；首版允许保守的整图 CAS。

执行中的 action 参数不可原地改写。需要更换方案时，先处理取消或等待旧 invocation 的确定结果，再创建新 invocation。历史节点只标记 superseded/cancelled，保留因果链。

### 7.4 最终目标完成原则

最终完成必须同时满足：

1. 当前有效 `criterionRevision` 的最终成功条件得到符合时效要求的证据。
2. 未命中确定的失败条件；同时命中时，按预先声明的规则处理，默认失败约束优先。
3. 没有尚未解决、可能破坏目标条件的在途副作用；满足条件后先进入 finalizing。
4. 最终化屏障关闭新规划与新下发，取消未执行任务，并等待或对账已提交命令。
5. 最终化结束时重新验证条件，保存结果和证据，再提交 succeeded。

子节点全部成功只能触发“重新评估最终目标”。空子节点集合不能判成功。被替换失败任务不永久阻止新方案成功；必需子节点未完成时，也不能通过删除该节点绕开父目标的独立验收条件。

对于持续保持型目标，必须定义持续窗口或终止时刻；没有结束条件时保持 active monitoring，而非首次满足即成功。若目标在开始时已满足，也可通过同样的证据和最终化流程完成，无需生成多余子任务。

最终目标状态转换如下；实现必须通过显式转换表，不能任意赋值：

| 原状态 | 新状态 | 条件 |
| --- | --- | --- |
| draft | active | 目标条件合法，阵营和时间/证据能力校验通过，已被激活 |
| active | blocked | 缺少证据、资源或预算，记录明确唤醒条件 |
| blocked | active | 阻塞解除；不能仅因定时器触发就清除原因 |
| active / blocked | finalizing | 成功候选、确定失败或取消请求；记录 `pendingOutcome` |
| finalizing | succeeded / failed / cancelled | 在途工作对账满足屏障，按 pendingOutcome 与最新证据提交结果 |
| finalizing | active / blocked | 成功候选条件失效或证据变成 unknown；重新评估后恢复推进或阻塞 |

因此 MissionGoal 实现还需 `pendingOutcome?: "succeeded" | "failed" | "cancelled"` 与最终化原因。若在途操作长期无法确认，保持 finalizing 并显示人工处理原因，不能提前宣告取消已完成。终态保留历史；需要重新尝试时创建新目标版本或新目标实例，不静默复活旧终态。

## 8. 目标驱动决策闭环

### 8.1 每轮流程

```text
V1 输入 → 阵营视图更新 → 任务与命令反馈对账
        → 最终目标/里程碑条件评估
        → 查找目标差距、阻塞与失效方案
        → 调度相关 agent 进行异步分解或重规划
        → PatchBatch 的身份/阵营/版本/语义校验
        → 原子更新目标图
        → 选择依赖满足的 action
        → 执行准入、资源预留、命令提交
        → 等待观测与执行证据，进入下一轮
```

规划输入至少包括最终目标与限制、未满足条件、本方可见世界、现有目标树、本方可用 executor、失败原因及计划预算。最终目标不能只在首轮 prompt 出现。

### 8.2 规划触发与调度

触发来源：最终目标激活、相关观测变化、子目标完成/失败、资源不可用、无进展 watchdog、使用者变更任务。

- 同一个 agent 同时最多一个规划 run；新事件合并到有界待处理槽。
- 同一目标的等价触发按事实内容去重；不同阵营不得共用语义去重键。
- 每个阵营具有独立调用额度与活动 agent 上限；共享服务容量按明确权重公平分配。
- 仅相关事实变化触发重规划。不能因为另一个阵营不可见的状态变化触发本方规划。
- 无新证据、无可用资源、预算耗尽时进入明确 blocked 状态，并记录唤醒条件。
- 重规划超过上限时升级或失败；不能通过不断改名创建任务来逃避次数限制。

### 8.3 晚到结果处理

每个 run 固定记录 scope、controllerEpoch、criterionRevision、graphRevision、viewRevision、catalogVersion、读取事实集和有效期限。结果应用前：

1. 检查 battle、阵营会话仍有效，最终目标仍可规划。
2. 检查 controllerEpoch 与目标条件版本。
3. 检查相关事实和读节点是否发生实质变化；不是只比较一个全局哈希字符串。
4. 对过期结果丢弃或发起重新校验，禁止替换成“当前 revision”后强行应用。
5. 提交成功后，下发前再次检查当前归属、可用性和前置条件。

### 8.4 任务状态与命令状态分离

目标状态建议收敛为 `proposed → validated → ready → executing → succeeded`，辅以 `blocked / replanning / failed / cancel_requested / cancelled / superseded`。milestone 以子计划和自身条件推进，不进入 command 状态。

命令单独使用 `planned → reserved → submitting → accepted → running → completed`，包含 `delivery_unknown / rejected / failed / cancel_requested / cancelled`。

目标 `cancel_requested` 不等于引擎已取消。引擎不支持取消时，禁止继续生成冲突动作，等待结果或交由操作员处理，不提前释放资源锁。

### 8.5 中性示例：共享资源竞争

在一个虚拟物流想定中，红蓝各自拥有车辆和货物，竞争有限的公共通行时隙。双方最终目标均为“在期限前完成本方规定交付量，并满足车辆状态约束”。

本方可动态生成“完成区域 A 的交付”里程碑，再分解为本方车辆装载、移动、交付和确认动作。拥塞或车辆不可用时，替换本方子计划；不得借用对方车辆。旧子任务全部完成但交付量不足时继续规划；交付量达标且最终化条件满足时才能完成最终目标。

该示例用于验证目标分解和阵营边界，不预设任何具体对抗策略。

## 9. 阵营执行准入与实例注入

### 9.1 “注入”的确切含义

TaskGoal 保留在 runtime 中，不把整个任务对象或 LLM 文本写入实例脚本。action 叶子经 executor contract 编译为带有任务来源和阵营上下文的 V1 命令，由引擎注入指定实例的动作/动力学执行入口。

### 9.2 必须成立的不变量

```text
scope.factionId
  = proposingAgent.factionId
  = missionGoal.factionId
  = taskGoal.factionId
  = executor.boundInstance.factionId
  = 所有 controlledResourceRefs 的 factionId
```

上述对象还必须属于同一个 battleRunId。对方实体可以是合法的观测对象或动作所引用的外部对象，但不能成为被本方命令直接控制的实例。

### 9.3 参数中的实体引用必须有类型

仅校验顶层 `agentId` 不够。contract 需要声明实体引用字段的用途：

| 引用类型 | 示例含义 | 校验规则 |
| --- | --- | --- |
| `controlled_resource` | 执行主体、附属执行实例、被分配控制的实例列表 | 必须全部为本方且持有控制权 |
| `observed_entity` | 观测对象、外部交互对象 | 必须符合本方可见性、关系及动作合同；不授予控制权 |
| `entity_local_resource` | 某实例的路径包、局部资源 ID | 必须属于已授权实例 |
| `public_resource` | 公开的区域或公共设施 | 由场景规则和公共资源仲裁判断 |

`targetId` 的用途依合同声明，不能仅凭字段名认为一定合法或一定越权。无法分类的实体引用禁止用于 active 命令，要求补充 contract。嵌套数组、子实例和 Manager 批量分配均执行同样检查。

### 9.4 多层校验

1. **装配层**：校验 workspace 与 faction、agent scope。
2. **输入层**：只向 agent 暴露本方 executor 与获准观测。
3. **目标层**：TaskGoalValidator 检查父子关系、owner、executor 和实体引用。
4. **执行层**：V1DispatchGuard 在提交前检查最新 ownershipRevision、运行代次、资源锁与前置条件。
5. **引擎层**：Hub 在副作用入口再次检查绑定身份、battle、归属和代次，并原子预占命令 ID。

输入过滤用于降低错误，执行准入用于保证正确。不能只修改 prompt 或 UI 过滤后宣称完成阵营隔离。

### 9.5 V1 引擎扩展与信任边界

拟扩展 AgentCommand 的运行上下文：

```ts
interface CommandRuntimeContext {
  recordSig: string;
  battleRunId: string;
  factionId: string;
  runtimeSessionId: string;
  controllerEpoch: number;
  missionGoalId: string;
  taskGoalId: string;
  taskGoalRevision: number;
  invocationId: string;
  ownershipRevision: string;
  expectedEntityRevisions: Record<string, string>;
  validUntilWallTime: string;
}
```

这只是拟新增 DTO，当前 V1 尚未提供上述全部字段和保证。客户端填写 `factionId` 本身不构成授权：启动时由受信 battle 管理入口建立控制者绑定，Hub 根据绑定凭据恢复允许的 scope，并与请求上下文比较。LLM 不接触绑定凭据，也不能直接访问 transport。

同一 battle/faction 仅有一个有效控制者代次。接管时更新引擎中的代次，旧代次的未受理命令即使晚到也被拒绝。进程间独立连接同一引擎的模式，必须具备这项保证后才支持。

注册控制者、推进代次和全局仿真管理仅允许管理身份。命令日志不记录凭据。管理入口不能由 agent 的普通 `actor` 或 `approval.approved` 字段自行冒充。

### 9.6 旧接口与内部脚本

- runtime 的 `dispatchBatch`、直接 AgentCommand、手动 TODO 和快速插件都进入同一个 ExecutionCoordinator。
- `PoiCmd / AgentAction` 的 runtime 兼容调用必须携带可验证 scope，或由 Hub 在已验证的 AgentCommand 内部调用；不能成为匿名旁路。
- Manager 的实例分配操作校验被修改实例及被分配实例；真正的全局共享结构只由受信仲裁器修改。
- 运行调参 `configureAgentRuntime()`、初始化脚本中的实例写操作同样受阵营约束。
- 暂停整个仿真、改速度、重置世界属于 BattleAdmin，不开放给阵营 agent。停止红方决策不等于停止整个引擎。
- 实例声明 `controlOwner=runtime / engine_script / manual`。本轮同一个动作通道只允许一个所有者；内部 OODA 可以继续提供感知事件，但不能与 runtime 同时竞争该通道。
- 所有权切换经过显式撤销与对账。不得在不检查在途操作的情况下自动抢占控制。

引擎未实现最终检查的阶段仅允许 shadow 演练，不能把 runtime 内的本地校验作为“双阵营强隔离已完成”的验收依据。

## 10. 实时、命令可靠性与恢复

### 10.1 时间与调度

- V1 当前使用轮询次数作为 simTime，需要改为引擎提供的真实仿真时间；引擎运行 ID、步号和时间列为输入协议补充项。
- 拿不到仿真时间时明确标记 unavailable，涉及 simulation deadline 或持续时长的目标不能进入 active；显式使用 wall clock 的目标仍可运行。
- 调度与网络超时使用单调时钟，审计展示使用墙钟，业务持续窗口使用声明的时间域。
- 世界输入不等待 LLM、命令提交或逐条反馈查询。把命令查询和下发放入有界工作队列。
- 固定节拍按计划开始时刻推进；过载合并位置更新，保留完成、取消、归属变化等关键事件。
- 红蓝从同一原始 worldRevision 派生视图。只保证观测版本和预算规则明确，不承诺不同模型响应时间完全相同。

`worldRevision` 表示 runtime 已应用的采集版本，不能冒充引擎原子快照版本。HTTP 与 WS 数据来自不同步号时保留每个事实的 engineStep/observedAt 和一致性质量；要求同时满足的规则只在允许的时间偏差内评估。缺少引擎步号时标注 best-effort，必要的联合条件返回 unknown。

初始性能验收建议使用双阵营、每方 4 个决策 agent、各 20 个可控实例、合计每秒 100 条输入事件的固定 fixture；1 Hz 目标推进，不等待规划完成。模型注入 10 秒延迟时，健康输入下状态摄取与确定性任务推进仍持续运行。延迟阈值在测试环境基线中固定并报告 P95/P99；这些数字是测试负载建议，不是当前实测容量。

### 10.2 唯一命令通道

沿用 TaskGoal active 的 command ledger 作为演进基础，提取 ExecutionCoordinator。TODO 成为目标图/执行状态的展示或兼容投影，不再独立决定重复下发；旧 planner 和快速插件在该模式下只能提出 TaskGoalPatch。

命令身份至少包含 `battleRunId、factionId、taskGoalId、taskGoalRevision、invocationId`。同一 invocation 的网络重传保持 commandId；新的合法动作产生新 invocation。不能仅用目标名称和参数生成跨运行重复 ID。

采用“持久化执行意图 → 原子资源预留 → 提交 → 结果对账”的协议。相同 ID 携带不同 payload 摘要时拒绝，不能返回旧成功掩盖不一致。

### 10.3 超时、取消与停止

- 请求异常进入 `delivery_unknown`；保留资源，按同一个 commandId 查询，不直接判失败或换新 ID 重试。
- 查询未知且无可信的“未执行”证据时进入人工处理或暂停该资源，禁止无限锁死而不告警。
- 取消未发送意图可以立即完成；已提交操作需要引擎取消确认或最终结果。
- 停止 FactionRuntime：先关闭准入并撤销控制代次，再取消规划；持久化在途清单并等待有界对账。
- 晚到规划、反馈可以写审计，但不得推进已失效的运行；合法的旧命令反馈用于清理旧账本，不重开新目标。
- 最终目标完成只停止其自身工作；本方其他最终目标与对方目标继续推进。

### 10.4 最小持久化边界

本轮必须将 battle/faction scope、控制代次、目标图版本、目标条件版本、命令意图和结果、资源预留、关键证据引用与事件游标写入支持原子提交的本地持久化存储。NDJSON 用于审计导出，不能把现有内存 SessionJournal 当作恢复保证。

启动恢复先恢复目标与在途意图，再与引擎对账，完成后开放新下发。关键写入失败时暂停下发。引擎侧命令去重记录需要在同一 battle 的 Hub 重启后可恢复；做不到时必须宣告该 battle 已失效，不能把空账本当作“从未执行”。

若 V1 事件源暂不支持游标补发，检测断线缺口后将有关事件型证据置 unknown，并通过快照/命令账本补证；不能推断断线期间事件不存在。补发协议完成前，无法补证的事件型目标进入 blocked。

## 11. 配置、API 和操作界面

### 11.1 拟新增场景运行配置

以下仅示意结构；`campSig` 和 iffCode 必须替换为从当前 LaViC 想定校验得到的值，不能原样作为默认映射使用。

```json5
{
  controlPlane: {
    mode: "v1",
    hubUrl: "http://127.0.0.1:19088",
    hubManagerUrl: "http://127.0.0.1:19089"
  },
  battle: {
    recordSig: "scenario-resource-competition",
    factions: [
      {
        factionId: "<lavic-red-campSig>",
        engineIffCodes: ["<verified-red-iffCode>"],
        workspacePath: "./workspaces/red",
        missionFile: "./missions/red.json"
      },
      {
        factionId: "<lavic-blue-campSig>",
        engineIffCodes: ["<verified-blue-iffCode>"],
        workspacePath: "./workspaces/blue",
        missionFile: "./missions/blue.json"
      }
    ]
  }
}
```

battleRunId 由启动仿真的受信控制流程生成/绑定，不能在每次重连时重新生成。原有 `CONTROL_PLANE_IFFCODE` 只在单阵营兼容模式下用于推导并验证阵营；双阵营配置同时设置这个全局变量时拒绝启动。

### 11.2 API 草案

以下为拟新增路径，统一前缀 `/api/runtime`，不是当前已存在的 API。

| 路径 | 职责 |
| --- | --- |
| `POST /battles` | 管理身份绑定仿真、阵营映射和运行 ID |
| `GET /battles/:battleRunId` | 返回运行健康、各阵营摘要 |
| `POST /battles/:battleRunId/factions/:factionId/start` | 启动指定阵营控制者 |
| `POST /battles/:battleRunId/factions/:factionId/stop` | 停止指定阵营决策并处理在途工作 |
| `POST /battles/:battleRunId/factions/:factionId/missions` | 创建最终目标，校验结构化验收条件 |
| `POST /battles/:battleRunId/factions/:factionId/missions/:id/activate` | 激活已确认目标 |
| `PATCH /battles/:battleRunId/factions/:factionId/missions/:id` | 按 expectedRevision 修改目标条件 |
| `POST /battles/:battleRunId/factions/:factionId/missions/:id/cancel` | 请求取消并最终化在途工作 |
| `GET /battles/:battleRunId/factions/:factionId/goals` | 查询本方目标树、依赖、进度和阻塞原因 |
| `GET /battles/:battleRunId/factions/:factionId/events` | 带序号/游标的本方事件或缺口提示 |
| `GET /battles/:battleRunId/factions/:factionId/commands/:id` | 查询本方命令及证据链 |

URL 中的 factionId 只是寻址，服务端仍校验调用者的管理或阵营绑定。管理员可查看双方，普通阵营调用者不能通过修改 URL、WS 参数、commandId 或日志路径读取对方信息。

现有只接受 recordSig 的 API，在明确只有一个阵营运行时可以兼容解析；存在多个候选时返回 `FACTION_REQUIRED`，不能任选一个。兼容创建 TODO 时转为本方合法 action TaskGoal，缺失最终目标来源则拒绝。

### 11.3 界面

- battle 总览展示红蓝独立运行状态、连接质量及各方任务进度。
- 阵营页展示“最终目标 → 里程碑 → action”的树和依赖关系。
- 实例节点标记阵营、控制者、当前任务和资源占用。
- 未完成任务展示等待证据、未知交付、观测过期、资源冲突等具体原因。
- 命令详情区分已接收、已执行、效果满足，链接对应证据。
- 管理员视图与阵营视图由 API 授权隔离，不能只隐藏前端面板。
- V2 选择入口隐藏或标记禁用，提交 V2 配置仍由后端拒绝。

## 12. 错误、审计与可观测性

### 12.1 稳定错误码

| 错误码 | 含义及处理 |
| --- | --- |
| `CONTROL_PLANE_MODE_DISABLED` | 配置 V2，启动前拒绝 |
| `FACTION_REQUIRED` | 多阵营场景缺少明确作用域 |
| `FACTION_MAPPING_UNRESOLVED` | 无法确定实例归属，禁用其 executor |
| `CROSS_FACTION_CONTROL_DENIED` | 控制其他阵营实例，拒绝并审计 |
| `CROSS_FACTION_GOAL_LINK_DENIED` | 目标父子/依赖跨阵营，拒绝整个 patch batch |
| `ENTITY_REFERENCE_UNCLASSIFIED` | 参数实体引用用途未知，禁止 active 执行 |
| `STALE_CONTROLLER_EPOCH` | 旧控制者请求，Hub 拒绝 |
| `OWNERSHIP_REVISION_CONFLICT` | 归属版本变化，暂停后重新校验 |
| `STALE_PLANNING_CONTEXT` | 决策输入失效，丢弃或重新规划 |
| `MISSION_CRITERIA_INCOMPLETE` | 最终目标不可评估，保持 draft |
| `EVIDENCE_UNAVAILABLE` | 证据、时钟或事件连续性不足，保持 unknown/blocked |
| `COMMAND_DELIVERY_UNKNOWN` | 提交结果未知，进入对账 |
| `PLANNING_BUDGET_EXHAUSTED` | 重规划预算耗尽，阻塞或升级 |

### 12.2 审计链

事件带 `recordSig、battleRunId、factionId、runtimeSessionId、controllerEpoch、missionGoalId、taskGoalId、agentRunId、commandId` 中适用的字段，以及输入版本、原因和证据引用。

最少记录：阵营绑定/拒绝、目标激活/分解/重规划/完成、patch 拒绝、executor 准入、command 提交/未知/恢复、控制者撤销、观测缺口、最终评估与最终化。

不得将红蓝 session memory 或完整 prompt 写到任一方可读的公共日志 API；管理员诊断数据与阵营审计分开授权。

指标包括：越权拒绝次数及实际越权副作用数、目标达成率、无进展持续时间、重规划次数、证据年龄、状态更新延迟、决策/提交延迟、未知交付数量、恢复时间、双方获得的调度额度。实际越权副作用数必须为 0。

## 13. 按文件实施计划

以下新增文件名为建议拆分，实施时可调整，但职责和单一写入/下发边界不变。

| 模块 | 文件/目录 | 主要改动 |
| --- | --- | --- |
| V1 装配 | `src/app.ts`、`src/index.ts`、`src/schemas/runtime.ts`、`scripts/start-daemon.sh` | V1-only 配置，统一启动/诊断/重连，取消 CLI 依赖 |
| battle 生命周期 | 新增 `src/runtime/battle-runtime.ts`、`faction-runtime.ts` | battle/阵营会话与控制代次，拆分 recordSig 单键状态 |
| 阵营注册 | 新增 `src/runtime/faction-registry.ts` | campSig/iffcode/实例映射、归属版本、继承关系 |
| V1 输入 | `src/control-plane/legacy-v1.ts`，提取 `v1-world-ingestor.ts` | battle 级连接、正确时钟、事件 provenance、缺口处理 |
| 视图隔离 | 新增 `src/runtime/faction-view-projector.ts`；修改 track fusion、event router、context view | 先按阵营投影，再融合和摘要；消除真值补漏 |
| agent 契约 | `src/agents/agent-contract.ts`、`agent-md-loader.ts`、`agent-loop-runner.ts` | 不可变 faction scope、最终目标上下文、结构化分解 |
| 目标模型 | `task-goal-types.ts`、`task-goal-graph.ts`、新增 `mission-goal.ts` | milestone/action、父子与依赖、原子 patch batch |
| 最终评估 | 新增 `mission-outcome-evaluator.ts`，复用 `temporal-evidence-ledger.ts` | 结构化条件、unknown、裁判边界、最终化屏障 |
| 协调 | `agent-orchestrator.ts`、`permission-arbiter.ts`、`task-goal-validator.ts` | 作用域、版本、预算、停止与过期结果检查 |
| executor | `executor-catalog.ts`、`task-goal-dispatch.ts`、`control-plane/agent-command.ts` | 实例阵营、typed refs、运行上下文 |
| 唯一执行 | 新增 `execution-coordinator.ts`、`control-plane/v1-dispatch-guard.ts` | 统一所有下发路径、资源预留、未知交付对账 |
| 旧路径迁移 | `runtime-manager.ts`、`todo-scheduler.ts`、`tick-finalizer.ts` | 新模式下禁止独立命令生成，TODO 降为兼容投影 |
| 恢复 | `session-journal.ts`、command ledger、新增运行存储模块 | 原子意图记录、checkpoint、恢复并与引擎对账 |
| 引擎准入 | Hub `AgentDto.hpp`、`AgentController.hpp`、`AgentService.cpp`、`driverpool.cpp` | 控制者绑定、scope、原子去重、归属检查、取消/状态支持 |
| Manager/脚本 | V1 Manager 写入口、实例动作/内部脚本执行入口 | 控制实例引用检查、controlOwner 约束、杜绝旁路 |
| API/界面 | `src/api/http/routes.ts`、command-center/trace 页面，必要的 LaViC 展示适配 | 阵营路由授权、目标树、证据、错误展示 |

### 13.1 分阶段交付

**阶段 A：接入与身份。** 屏蔽 V2；绑定 battle、campSig、iffcode；双阵营 session 独立；建立严格视图；只能 observe/shadow。

**阶段 B：目标闭环。** 扩展 MissionGoal、milestone/action、PatchBatch；实现确定性最终评估和重规划；使用模拟 V1 executor 验证完整闭环。

**阶段 C：可靠执行与引擎守卫。** 统一执行通道，补齐引擎身份/归属/代次准入、原子去重、持久化意图和结果未知恢复。通过旁路与并发测试后才开放双阵营 active。

**阶段 D：集成验收。** 在 V1 实机验证双方同时运行、停止单方、重规划、动态子实例、断线/重启和最终化；交付 API 与界面。

阶段 A 或 B 完成不能标记“完整阵营对抗支持已完成”。发布以 G1–G10 和下面的验收矩阵为准。

## 14. 验收与测试方案

### 14.1 功能与权限

| ID | 场景 | 必须观察到的结果 |
| --- | --- | --- |
| V1-01 | 缺省 mode 启动 | 只创建 V1，未发出任何 CLI 请求 |
| V1-02 | 显式 V2，含环境变量/重连/UI 入口 | 初始化副作用前拒绝；无自动回退 |
| F-01 | 同 recordSig 启动红蓝 | 两个独立目标图和会话同时存在 |
| F-02 | 停止红方 | 红方新下发停止；蓝方与仿真继续 |
| F-03 | 红方 TaskGoal 选择红方实例 | 合同满足时执行，命令与证据保留红方来源 |
| F-04 | 红方选择蓝方实例或伪造 owner | runtime 拒绝；直接构造请求时 Hub 也拒绝；蓝方实例状态不变 |
| F-05 | 顶层主体合法，嵌套资源列表含对方实例 | 整条命令拒绝，不产生部分副作用 |
| F-06 | 参数引用对方观测实体 | 按 typed ref 与合同判断，不误当作本方可控制实例 |
| F-07 | 本方 supervisor 使用 all/* | 仍只能访问和控制本方 |
| F-08 | iffcode 未知/映射冲突/动态子实例未注册 | 不生成可执行绑定，不按颜色或父节点名称猜测 |
| F-09 | 输入蓝方私有事件、计划、缓存内容 | 红方 prompt、视图、API 与日志中均不可见 |
| F-10 | 对方位置只存在全量平台状态 | 不补入本方未观测或过期 track |
| F-11 | 交换红蓝名称和 iffcode 映射 | 行为对称，不出现固定蓝友红敌 |
| F-12 | 内部脚本、手动 TODO、Manager、旧 PoiCmd | 所有 runtime 控制旁路受同一规则约束 |

### 14.2 目标闭环

| ID | 场景 | 必须观察到的结果 |
| --- | --- | --- |
| G-01 | 最终目标初始没有子任务 | 进入规划；不能判成功 |
| G-02 | 生成里程碑、动作、依赖 | 全部追溯到同一阵营最终目标，只有动作下发 |
| G-03 | patch batch 含循环或跨阵营父节点 | 整批拒绝，目标图不部分改变 |
| G-04 | 当前全部子任务成功，但最终条件未满足 | 继续 active，生成差距说明并允许下一轮规划 |
| G-05 | 单个子任务失败，替代方案成功 | 保留失败历史；独立评估最终条件，不被旧方案永久阻塞 |
| G-06 | ACK 成功，实际效果未满足 | 继续等待/重规划，不能完成最终目标 |
| G-07 | LLM 输出总目标成功或放宽条件 | 拒绝越权字段，完成只能由 evaluator 提交 |
| G-08 | 目标已经满足，仍有在途副作用 | 进入 finalizing，完成对账并重新评估后结束 |
| G-09 | 持续目标尚未到结束时刻 | 保持监测，不提前完成 |
| G-10 | 对方达成某目标 | 本方按自己的条件与想定裁判规则处理，不默认失败 |
| G-11 | 时钟/关键证据缺失、失去观测 | 返回 unknown/blocked，不把缺失当成功或实体销毁 |
| G-12 | 新条件版本发布时旧规划返回 | 旧结果丢弃，不修改新版本目标图 |

### 14.3 故障与时序

| ID | 场景 | 必须观察到的结果 |
| --- | --- | --- |
| R-01 | 引擎执行后 HTTP 响应丢失 | delivery_unknown → 对账；同一 invocation 无重复副作用 |
| R-02 | 同 commandId 并发提交 | Hub 只执行一次；不同 payload 摘要拒绝 |
| R-03 | 同场景重新运行 | battleRunId 与命令身份不同，旧反馈不能进入新目标 |
| R-04 | 一方控制者接管 | 新代次可执行，旧代次晚到命令被引擎拒绝 |
| R-05 | 在持久化、提交、ACK 任意切点崩溃 | 恢复先对账，在不确定资源上不盲目执行 |
| R-06 | WS 缺口或乱序重复 | 检测/去重；缺失证据明确降级，不伪造完整回放 |
| R-07 | 两方规划都延迟 10 秒 | 世界摄取和已就绪确定性动作持续推进，队列有界 |
| R-08 | 仿真暂停/加速 | simulation 条件遵循引擎时间，网络超时不随之暂停 |
| R-09 | 归属变化或控制权被人工收回 | 旧绑定失效，在副作用前拒绝旧请求 |
| R-10 | 规划预算耗尽/无进展 | 明确 blocked 或升级，不无限新增等价子目标 |
| R-11 | 最终目标完成后晚到 patch | 只记录丢弃原因，不新增任务或继续下发 |
| R-12 | 同一资源被两条本方命令竞争 | 全局资源键正确仲裁，不靠 250ms 延迟猜测串行 |

### 14.4 测试层次与发布条件

1. 单元层：映射、视图、typed refs、目标图、三值谓词、epoch、状态转移。
2. 协议层：fake V1 Hub/Manager 验证上下文、重传、拒绝码和反馈；不将 fake 测试称为实机证明。
3. 引擎层：真实 command 入口验证并发预占、控制代次、归属与旧接口旁路。
4. 集成层：中性双阵营资源竞争想定，验证持续子目标生成及最终目标结果。
5. 故障层：断线、响应丢失、进程终止、事件缺口、在途停止和重启恢复。

发布门槛：G1–G10 全部具备可追溯证据；所有跨阵营控制测试的实际副作用数为 0；最终目标没有仅凭 ACK、LLM 声明或当前子任务数量而成功的路径；真实 V1 至少跑通一次双阵营完整任务及一次故障恢复。

## 15. 兼容迁移与实施前置

### 15.1 历史配置迁移

- 单阵营 workspace 保留兼容加载，但必须由明确的 campSig/iffcode 映射绑定，不能根据角色名称推导阵营。
- 旧 GlobalGoal 的纯文本 objective 迁为 draft，补齐验收条件后再 active。
- 旧 TaskGoal 迁为 action，并补充 scope、根目标和版本；无法确认来源的旧任务只展示，不自动恢复下发。
- 新目标模式禁止 `autoCompleteGlobalGoalOnChildSuccess`；显式启用旧选项时返回配置冲突。
- 旧 TODO 不与 TaskGoal active 双重执行。迁移后的所有动作经过唯一执行通道。
- 历史日志不补写虚构的阵营/运行 ID；缺少身份的记录显示为 legacy-unscoped，只作诊断。
- 回滚到旧版本前必须停止并对账 active battle；不允许在途账本跨不兼容版本直接继续执行。

### 15.2 实施时必须核验的外部事实

这些属于接入前置检查，不是要求使用者重新作架构选择：

1. 当前想定实际 campSig、iffcode 及实例 ID 映射来源是否一致。
2. Hub 是否可以输出可信 battle 标识、仿真步号和仿真时间；缺失时按第 10 节补接口。
3. 哪些动态子实例与旧动作包含隐含被控制实体；为这些 executor 补 typed refs。
4. 引擎现有取消、状态反馈、命令去重存储的支持范围，明确 unsupported 能力。
5. 哪些实例动作通道仍由内部 OODA 或人工操作控制，运行前完成控制权划分。

### 15.3 与已有设计文档的关系

- [Multi-Agent TaskGoal 详细设计](07-multi-agent-taskgoal-detailed-design.md)：复用 AgentContract、Patch、Graph；本轮以本文的 V1-only、阵营和最终目标条件补足边界。
- [Multi-Agent TaskGoal 测试设计](08-multi-agent-taskgoal-test-design.md)：保留原用例，本轮增加本文的双阵营、最终条件和故障矩阵。
- [事件驱动 TaskGoal 设计](../runtime-agent-event-driven-taskgoal-design.md)：复用事件触发与去重；事件必须先做阵营投影，TODO 不再独立下发。
- [时间证据账本设计](../runtime-agent-temporal-evidence-ledger-development-design.md)：复用证据持续性思想，增加阵营、运行和目标条件版本。

发生设计冲突时，本轮明确采用：V1 唯一接入、每阵营独立运行、受证据约束的最终目标、分层 TaskGoal、统一执行入口、引擎侧阵营与代次守卫。文档中的所有新增能力均须通过实现与验收，不能以配置字段存在作为完成依据。
