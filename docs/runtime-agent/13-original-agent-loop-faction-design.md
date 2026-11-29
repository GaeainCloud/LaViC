# 原版 Agent 循环的阵营隔离设计（V1）

日期：2026-09-22
状态：设计稿；本文描述目标实现，不代表所列改动已经落地。
范围：`runtime-agent` 的原版 `RuntimeManager`、TaskGoal/Agent 循环、V1 引擎接入及原版指挥室。

## 1. 设计目标与边界

本设计以**恢复原版 Agent 决策主链**为首要约束：世界时钟驱动 `RuntimeManager`，由 `TaskGoalRuntime` 触发全局和事件规划，`AgentOrchestrator` 调用各职责 Agent 的 `AgentLoopRunner` 生成 `TaskGoalPatch`，经权限与校验进入 TaskGoal 图，再由现有 Todo/主动执行链路下发、接收反馈和重规划。最终任务目标仍是整个态势的方向，Agent 依据可见证据逐步拆解为里程碑和可执行 TaskGoal。阵营是这条链的输入、状态和执行边界，不另起一条“最终目标解析器 → 单一主管 Agent → 命令”的并行主链。

| 编号 | 设计目标 | 验收口径 |
| --- | --- | --- |
| G1 | 保持原版循环与决策产物 | 原有定时/事件触发、各职责 Agent 运行、`TaskGoalPatch`、目标图、Todo/主动执行、反馈和重规划调用顺序不变；决策记录能追溯到产生的 Patch 和 TaskGoal。 |
| G2 | 保留上下文优化 | `PreTaskTrackFusion`、世界摘要、事件归并、职责裁剪、会话记忆、TaskGoal 压缩、prompt 静态/动态拆分、缓存/token 遥测继续生效；阵营投影在这些步骤**之前**执行。 |
| G3 | Agent 归属阵营 | workspace 中的 Agent 合同绑定一个阵营；启动时校验，不允许 Agent、LLM 输出或工作流在运行中改写归属。 |
| G4 | 有限信息决策 | Agent 仅收到本阵营自有实体状态、本方探测/观测事件、本方资源与命令反馈；未经探测的敌方真实状态、对方目标/决策/命令不进入任何 Agent 上下文。 |
| G5 | 双方独立运行 | 同一引擎想定的红蓝会话可并存；启动、停止、重启一方不覆盖另一方的黑板、记忆、目标图、事件游标或调度器。 |
| G6 | 执行强隔离 | 本方 TaskGoal 只能选择并控制本方实例；在生成候选、校验、派发及 V1 引擎准入处均验证阵营。 |
| G7 | 原版指挥室为主入口 | 原来的会话/世界/TaskGoal/执行/Agent 决策布局和交互继续使用，在会话和数据请求中增加阵营；页面明确展示有限观测与决策依据。 |
| G8 | 可审计且不串线 | API、日志、持久状态、缓存和异步回调都带运行/阵营作用域；同场对抗测试能证明隐藏信息不会泄漏。 |

本轮只接 V1 Hub、Hub Manager 与 WS。`TaskGoalRuntime` 在旧文档中偶称“TaskGoal v2”，它是内部任务模块的版本称谓，**不是**控制面 V2；保留该模块。workspace 是可复用的决策模板，不以 `recordSig` 命名或绑定；同一 workspace 可用于不同规模想定，但每次运行都要重新校验阵营映射和可执行实例。

## 2. 当前源码与设计修正

### 2.1 应保留的主链

现有 [RuntimeManager](../../runtime-agent/src/runtime/runtime-manager.ts) 负责会话、世界 tick、黑板、决策策略和执行反馈；[TaskGoalRuntime](../../runtime-agent/src/runtime/runtime-manager-taskgoal.ts) 管理目标图、全局/事件规划、执行目录与 Todo 同步；[AgentOrchestrator](../../runtime-agent/src/runtime/agent-orchestrator.ts) 负责职责 Agent 的调用和 Patch 应用；[AgentLoopRunner](../../runtime-agent/src/agents/agent-loop-runner.ts) 的结构化输出是 `patches` 与 `notes`，不是直接下发命令。

用户此前做的上下文优化有明确接入点：`#runTaskGoalRuntimeTick` 构造 `buildTaskGoalWorldStateSummary`、`compactTaskGoalRecentEvents` 和 `#taskGoalSessionMemory`；Orchestrator 再使用 `scopeTaskGoalWorldStateForAgent`、`scopeTaskGoalRecentEventsForAgent`；LLM 请求通过 `splitTaskGoalPromptForCache` 等路径做缓存友好的提示词组织，并记录 token/缓存命中。实现时必须有回归测试证明这些路径在阵营会话中仍被调用，不得仅把相关代码保留在仓库却由新主链绕开。

### 2.2 当前不符合目标的地方

| 位置 | 现状/风险 | 设计决定 |
| --- | --- | --- |
| `RuntimeManager.#sessions` | 按 `recordSig` 唯一存储；同一 `recordSig` 启动新会话会停止旧会话 | 使用 `recordSig + battleRunId + factionId` 的结构化键；每阵营独立 SessionState。 |
| 世界 tick | 取得原始快照后即融合、填黑板、生成摘要 | 先投影为阵营视图，再运行原有融合与后续主链。 |
| V1 事件订阅 | 可能拿到共享 WS 事件并写入会话 | 先识别事件观测来源及归属，再写入对应阵营事件流；未知来源隔离。 |
| `ExecutorCatalog`/派发 | 仅靠 Agent 角色或候选白名单无法保证实例归属 | 目录先按阵营过滤，目标校验和最终派发再次查当前权威归属。 |
| 原版 HTTP API 与指挥室 | 多数路径和前端选择只用 `recordSig` | 增加显式运行/阵营作用域；多阵营场景拒绝无阵营读写。 |
| `app.ts` | 同时装配旧 `RuntimeManager` 和较新的 `BattleRuntimeManager`，主页面指向新决策页 | 原版指挥室和主链成为唯一可执行入口；并行链路不能同时持有同一引擎的执行权。迁移前保留历史只读能力。 |
| 既有阵营投影 | [FactionViewProjector](../../runtime-agent/src/runtime/faction-view-projector.ts) 已有原型，但只处理部分字段 | 复用其方向，补足事件归属、观测语义、来源证明、字段白名单与测试。 |

本文取代 [09 号设计](09-v1-faction-goal-driven-design.md) 中“另建 `BattleRuntime/FactionRuntime` 作为主决策流程”的决定。其 V1 连接、阵营身份、视图隔离和引擎守卫的有效约束仍可复用；[10](10-v1-faction-runtime-implementation.md)–[12](12-v1-engine-rollout.md) 描述已做过的并行实现，不应被误读为本设计的验收完成状态。保留原版决策主体，也不代表回退已完成的 V1 底层安全校验。

## 3. 目标架构

```mermaid
flowchart LR
  V1[V1 引擎快照/WS/ACK] --> I[共享采集与运行绑定]
  I --> P[按阵营投影与事件分发]
  P --> R[红方 SessionState]
  P --> B[蓝方 SessionState]
  R --> RC[旧版融合/摘要/记忆/黑板]
  B --> BC[旧版融合/摘要/记忆/黑板]
  RC --> RL[旧版 TaskGoalRuntime → AgentOrchestrator → AgentLoopRunner]
  BC --> BL[旧版 TaskGoalRuntime → AgentOrchestrator → AgentLoopRunner]
  RL --> RG[红方 TaskGoal 图 / Todo / 执行反馈]
  BL --> BG[蓝方 TaskGoal 图 / Todo / 执行反馈]
  RG --> D[V1 派发守卫]
  BG --> D
  D --> V1
```

共享层只负责一次引擎采集、运行身份确认、实例归属索引和按阵营分发，不代替旧版 Agent 调度。原始全量快照只能存在于这层短暂内存里；任何传给 Agent、LLM、黑板、会话日志、调试接口的对象均应由不可变投影产生。不要把全量对象引用传到 Session 后再用提示词要求“忽略敌方信息”。

### 3.1 标识和绑定

| 标识 | 用途 | 约束 |
| --- | --- | --- |
| `recordSig` | LaViC 想定/运行记录的现有标识 | 不代表 workspace，不单独标识阵营会话。 |
| `battleRunId` | 一次仿真执行 | 重启或引擎绑定变化时更换；旧异步结果不能写新运行。 |
| `factionId` | LaViC 的 `campSig` 规范值 | 与 engine `iffcode`/实例 ID 建立可信映射，运行中固定。 |
| `runtimeSessionId` | 一方一次 Agent 会话 | 红蓝分别生成；会话重启更换。 |
| `controllerEpoch` | 同一阵营控制权代次 | 命令下发前验证；旧代次 ACK 只做历史记录。 |
| `agentId` | workspace 中的决策角色 | 不是引擎实例 ID；合同在会话初始化时绑定 `factionId`。 |
| `engineAgentId` | 引擎控制实例 | 必须由当前运行的阵营归属索引确认。 |

在存储和 API 中以结构化元组或其无歧义序列化作为键。Agent Run、TaskGoal、Todo、黑板、消息、事件游标、模型请求统计、命令账本、资源锁及 UI 选择都必须携带作用域。一个阵营内的 Agent 可共享本方黑板，两个阵营不得共享可变黑板或记忆。引擎级物理资源锁仍按 `battleRunId + engineAgentId + channel` 全局互斥，不能仅按阵营分片。

### 3.2 workspace 与 Agent 归属

- workspace 定义角色、职责、目标模板和权限；部署绑定提供 `workspacePath → factionId`，同一套 workspace 内容可在不同 `recordSig`、不同规模实例上重复加载。
- 每份 Agent 合同的最终阵营由**可信运行绑定**确定。合同中显式的 `factionId` 若存在，必须与绑定一致；缺失时可在加载阶段补齐，不能由模型生成或以 Agent 名称猜测。
- `group` 继续表示本方协作小组，`supervisor` 只代表本方权限。`executorCatalog=["*"]` 与“可见所有目标”只能展开为本阵营范围。
- 如果同一 workspace 需要同时服务红蓝，应分别实例化两套 Agent 合同和 SessionState；角色名称可复用，完整 Agent Run ID 必须有阵营作用域。
- 前端选择 workspace 时不以 `recordSig` 推断阵营；绑定页面应展示 workspace、引擎想定、阵营、可控实例数以及映射来源。实例数为零、冲突或未知时只允许观察/诊断，不能开始决策执行。

## 4. 有限信息视图

### 4.1 投影顺序

每次世界帧依次执行：确认 `battleRunId` 和实例归属 → 将原始数据按阵营投影为独立快照和事件流 → 执行本方 `PreTaskTrackFusion` → 原版 `populateFromSnapshot`、TaskGoal tick、决策循环及反馈处理。观测事件触发的规划也只能消费本方事件流。投影后的 `snapshotHash`、事件游标和去重键只由本方可见数据计算，敌方隐藏状态变化不应单独触发本方重规划。

### 4.2 字段可见性

| 数据 | 本方可见内容 | 禁止内容/处理规则 |
| --- | --- | --- |
| 平台/实例 | 本方运行状态、位置、资源、能力及执行状态 | 未经观测的敌方平台真实状态、位置、能力、资源不进入本方平台列表。 |
| 探测目标/航迹 | 来源可验证为本方传感器、执行器或本方平台的观测值，保留时间、置信度、来源 | 不能用敌方实例真值补齐空白位置、类型、毁伤或存活状态；敌方 ID 只能作为观测关联标识。 |
| 世界事件 | 本方自身事件，或由本方可见观测/交战产生的事件 | 仅凭事件类型或事件中的目标阵营推断可见性无效；来源不明的事件隔离并记诊断。 |
| 编队/关系 | 仅含本方成员且不携带未观测敌方字段 | 共享的全量编队表不可直接复制。 |
| 资源 | 本方平台与本方控制资源 | 对方弹药、锁定、部署、链路等不可见。 |
| ACK/反馈 | 本方命令 ID 的状态、效果证据 | 对方命令及内部执行轨迹不可见。 |
| 目标与计划 | 本方最终目标、TaskGoal、Agent Run 和会话记忆 | 对方提示词、目标图、评估条件、决策日志不可见。 |

这里的“世界状态事件”包括快照字段、WS 事件、由快照派生的 OODA/融合事件、手工注入的事件和历史日志。只过滤平台列表是不够的；必须逐条审计这几条入口。对于缺少可靠来源的观测记录，默认不送入 Agent 上下文，另在诊断面板显示数量与原因，以便修复 V1 数据映射。阵营判断以实例 ID 关联和引擎实时归属校验为准，不依赖红/蓝的固定 iffcode 数值；重复或冲突映射禁止执行。

原版上下文裁剪仍在投影之后进行：摘要的数量、截取、排序都基于**本方可见数据**；职责裁剪只缩小本方视图；会话记忆只引用本方历史。这一顺序也是 prompt 缓存与费用优化的前提：静态角色与规则可缓存，动态阵营视图与本方事件位于动态段；缓存键不能跨阵营复用动态内容。token、缓存命中面板按阵营会话统计。

### 4.3 信息不完整时的决策语义

Agent 看到的是“未发现”“最后一次观测时间/置信度”“不确定”的有限信息，不能把缺省字段解释成敌方不存在或已被摧毁。TaskGoal 的前提和成功条件可引用本方可观察证据；需要裁判真值判定的最终态势验收应由独立受控评估器完成，只把允许公开的结果及证据摘要返回该阵营，不能通过评估结果反向泄露对方全量状态。

## 5. 保持原版目标与决策闭环

一个阵营启动后，沿用原版触发：世界 tick、事件路由、全局规划间隔、目标/执行反馈变化触发 Agent Run。主管、参谋、执行等角色依既有 Agent 合同和 Orchestrator 分工协作；`AgentLoopRunner` 输出 `TaskGoalPatch[] + notes[]`。Patch 进入原版 validator、arbiter 与图状态机，产生或更新里程碑和动作 TaskGoal。动作节点绑定本阵营 executor，执行反馈进入命令账本、Todo/目标状态，再按原版机制触发后续规划。不要让单次“最终目标解析”取代持续规划，也不要把 Agent Run 的自然语言笔记当作 TaskGoal 产物。

为保证目标收敛，每次决策记录至少关联：触发原因、本方视图版本、本方 Agent、可见目标图版本、输出 Patch、Patch 接受/拒绝原因以及由此新增/更新的 TaskGoal ID。连续 `no_changes` 时由原版调度策略记录“不生成的理由”，包括缺少证据、已有在途目标、冷却、预算限制或模型未给出可用 Patch；不应在 UI 中仅显示“进行中”。最终任务目标的评估条件不得由模型自行放宽。旧链路既有的命令 ACK、实际平台效果、目标完成状态需要继续区分，不能把 ACK 当作任务成功。

本设计对最终目标的输入、意图拆分和已有 `MissionGoal` 字段只做**旧主链的输入兼容**：可作为 Agent 循环的目标上下文，不额外引入第二套规划器或第二个目标图。任何现存新链路的会话数据迁移到旧链路时，应显式导入成只读目标上下文或重建为旧 TaskGoal 图，不能把两套图同时设为可写。

## 6. 执行与权限边界

1. **目录阶段**：按本方可控实例筛选 executor 和运行时动作，随后再应用 Agent 角色权限及能力约束。没有本方 executor 时可做观察与规划诊断，但不可产生可派发动作。
2. **Patch 阶段**：校验 Agent 合同、目标父子关系、目标与 executor 归属、可见证据引用；跨阵营目标或实例引用以明确错误拒绝，不依赖模型自觉。
3. **派发阶段**：在命令编译和真正发往 V1 前重新校验 `battleRunId`、`runtimeSessionId`、`controllerEpoch`、当前实例归属、资源锁与去重键。归属失效时停止该目标并要求重规划。
4. **引擎阶段**：保留并对齐现有 V1 命令守卫及引擎侧校验。旧版 `PoiCmd`/兼容路径也不能绕开同等阵营检查。引擎 ACK、状态查询和重连恢复按本方命令 ID 归属分发。
5. **生命周期**：停止一方时取消其定时器和未提交 Agent Run，保留可审计历史；晚到的模型输出、事件或 ACK 用完整运行作用域核对。另一方不受影响。引擎连接变更或想定重开时先解除旧绑定，不能自动切到扫描到的另一组仿真继续下发。

## 7. 原版指挥室和 API

`/runtime/command-center` 恢复由 [原版页面](../../runtime-agent/src/api/http/command-center-page.ts) 提供。保留其会话、世界、TaskGoal/执行和 Agent 决策主布局；增加“引擎运行 → 阵营 → 会话”的选择层，页头持续展示绑定来源、阵营、可控实例数与有限视图状态。TaskGoal 卡片显示来自哪个 Agent Run、Patch、父目标、当前执行/效果证据；决策区显示该次运行看到的世界/事件摘要数量、输出 Patch 与拒绝原因；缓存命中和 token 面板按所选阵营会话统计。未选择阵营或阵营映射不可靠时，页面显示诊断状态而不是混入全量世界数据。

API 应采用显式路径（示例）：`/api/runtime/battles/:battleRunId/factions/:factionId/sessions/:runtimeSessionId/...`。列表也按引擎运行和阵营分层返回。保留旧的 `/:recordSig/...` 兼容读取只限唯一、无歧义的单阵营会话；若存在多个阵营则返回 `FACTION_SCOPE_REQUIRED`，写操作要求完整作用域。调试、`world-state`、`blackboard`、`ticks`、`events`、`task-goals`、`executors`、`slow-decision`、模型请求统计等端点全部采用服务端作用域查找，不能只在浏览器隐藏对方内容。管理身份认证与阵营读权限是不同边界：持管理凭据不意味着 Agent 可读取对方知识。若管理诊断确需全量真值，应使用单独、明确标注的受控端点，不进入 Agent 上下文或普通阵营页面。

当前新页面和 `BattleRuntimeManager` 已存在。切换主入口时先保证同一引擎仅有一个执行所有者：迁移期间新链路只能只读展示历史，或与旧链路运行在不同引擎绑定；不能让两个调度器同时写同一 V1 实例。历史数据保留供诊断，不把两套决策记录混成一条时间线。

## 8. 落地顺序与验收

实现应作为一个可 review 的完整变更集提交，内部按以下依赖顺序开发，避免页面先声称完成而后端仍泄漏数据：

1. 固化旧链路基线测试：旧版 Agent Run → `TaskGoalPatch` → TaskGoal → Todo/执行 → 反馈；验证多角色触发、会话记忆、事件归并、职责裁剪、prompt 拆分和 token 统计。
2. 增加可信运行绑定与阵营归属索引；明确实例 ID、实时 iffcode、LaViC `campSig` 冲突的失败行为，建立一次采集、按阵营分发的边界。
3. 将 `RuntimeManager` 的会话和异步任务改为完整作用域；在所有旧版输入路径进入黑板前投影视图；按阵营分离事件、缓存、日志和目标状态。
4. 在目录、Patch、派发与 V1 引擎准入各层接入阵营校验；保证旧兼容动作路径也受守卫约束。
5. 切回原版指挥室，扩充作用域 API 与阵营选择；移除并行链路对相同引擎的执行权，保留必要的历史兼容读取。
6. 完成单阵营回归、同场红蓝隔离、断线/重启、数据缺失与端到端验收；最后运行 `runtime-agent` 测试、构建和仓库 `finish-check.sh --scope changed`。

必须通过的情形：

- 红蓝同一 `recordSig` 并行启动、各自产生职责 Agent Run 和可追溯 TaskGoal；停止红方后蓝方继续决策和执行。
- 向原始快照和 WS 注入只对蓝方可见的秘密值，红方黑板、Agent prompt、事件、摘要、日志、调试 API、缓存动态段均找不到该值；蓝方对等验证亦然。改变隐藏值不改变另一方视图哈希。
- 红方探测到蓝方目标时，可获得有来源、时间和置信度的观测；蓝方真实平台属性或后续未观测变化仍不可见。
- 来源缺失、iffcode 重复、实例归属变化、旧会话异步回调和跨阵营 executor 参数均不能下发命令，并有可诊断的拒绝原因。
- 旧版上下文优化在双阵营运行中确实执行；比较 Agent Run 输入摘要、prompt 静态/动态段和遥测，不能仅证明代码存在。
- 从最终目标经过多次 tick/事件生成和调整若干 TaskGoal，记录执行反馈并有证据地推进或阻塞最终目标；不能只跑一次主管 Agent 或生成抽象里程碑后停住。

## 9. 实施风险和明确取舍

旧 `RuntimeManager` 的 `recordSig` 假设分布在 API、定时器、日志和会话查找中，不能只改 `#sessions` 键；需要系统性替换并防止异步闭包拿旧作用域。现有投影的观测字段白名单可能丢掉旧摘要需要的战术字段，补字段时须逐项证明它来自本方观测而非敌方真值。共享 V1 连接的 WS 事件也可能缺来源，此时宁可诊断并暂不送入 Agent，也不能按目标阵营猜测来源。对最终目标是否完成，只有本方可见证据时应报告“未证实”，需要裁判事实时由受控评估器返回有限结论。

这轮改造的核心完成标志不是页面出现红/蓝标签，而是**原版多 Agent 循环在两套互不串线的有限世界视图上持续生成、执行和修正 TaskGoal**。
