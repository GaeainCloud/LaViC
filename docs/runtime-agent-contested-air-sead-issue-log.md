# Runtime Agent S01 对抗防空问题记录

## 2026-08-19：原始感知正常但无法生成 Todo

### 现象

- 当前运行记录可持续看到 `target_detected` / `target_updated`。
- 蓝方 UCAV 已发现红方预警雷达、SAM 雷达和截击机。
- TaskGoal 规划多轮运行，但 Todo 始终为空。

### 日志证据

- 最新世界状态为 `platforms=35`、`targets=7`、`tracks=0`。
- 四个参与全局规划的 Agent 共返回约 144 次合法响应，全部为 `patches: []`。
- 蓝方指挥 Agent 明确返回“当前无 confirmed 敌方航迹，不创建攻击任务”。
- 最新运行没有 `task_goal.patch.proposed`，因此故障发生在 Todo 投影之前。

### 根因

1. Legacy V1 snapshot 固定输出 `tracks: []`。
2. `airspace-track-fusion` 是 frontline/state Agent，而全局规划只调度 supervisor/coordinator。
3. workspace 未启用 event-driven 调度，所以该 frontline Agent 没有运行。
4. 即使运行该 Agent，现有输出协议也是 TaskGoalPatch，不适合作为航迹事实存储。
5. 现有 `TemporalEvidenceLedger` 只评估已存在 TaskGoal 的后置证据，不能形成任务前确认航迹。

### 结论

新作战流程规则已正确阻止无证据攻击，但系统缺少前置确认航迹生产者，形成：

```text
raw detection -> tracks=[] -> patches=[] -> no TaskGoal -> no Todo
```

### 修复决定

- 新增通用、可配置的前置航迹融合账本。
- 在 snapshot 摄取阶段合并 confirmed tracks，再进入 Blackboard 与 TaskGoal 规划。
- confirmed 航迹至少需要两个不同事件 tick，并强制校验双方 IFF。
- REMOVE 和超时撤销航迹。
- 在任务摘要和 prompt 中保留确认门控字段。
- AWACS 启动任务与 confirmed 目标门控解耦。

详细设计见 `docs/runtime-agent-pre-task-track-fusion-development-design.md`。

### 待回填验证结果

- [x] 单元测试结果：2026-08-19 执行 runtime-agent 全量测试，54 个测试文件、393 项测试全部通过；
  `npm run build` 通过。
- [x] runtime-agent 启动状态与端口：已通过 daemon 脚本恢复，`127.0.0.1:8096` 健康，V1
  控制面连接到 `127.0.0.1:19088/19089`。
- [x] workspace 加载：`workspace-contested-air-sead` 从仓库 examples 路径加载成功，5 个 Agent、
  1 个 workflow；不依赖 `/data/runtime-agent/workspaces` 中的旧副本。
- [x] 全栈健康检查：gateway、user、core、web、Mongo、Nacos、MinIO、Neo4j 和静态引擎 smoke
  全部通过。
- [ ] 首条 confirmed track 日志
- [ ] 首条 TaskGoal/Todo 日志
- [x] finish-check 已执行：本次新增/修改文件均已纳入 Git 跟踪；检查仍返回失败，唯一未跟踪项为
  任务开始前已存在的 `LaViCServiceRemix/lavic_core/src/test/java/com/`，未擅自暂存或清理该目录。

### 现场验证暂缓原因

代码完成后检查控制面，当前引擎 `running=false`、`platformCount=0`、`targetCount=0`，
`AgentRuntimeState.agents=[]`。因此没有原始回波可用于产生真实 confirmed track，也无法验证后续
TaskGoal/Todo。该状态不是本次代码故障；需要在 LaViC 中启动 S01 实例后继续观察。

本次没有修改 `lavic-scenario` 包内容，正常情况下无需重新导入想定。启动现有 S01 后，应使用实际
运行产生的 recordSig 加载同一仓库 workspace 并启动 decision session，然后依次检查：

1. `/api/runtime/sessions/<recordSig>/state` 中 `tracks > 0`；
2. `/tmp/runtime-agent.audit.ndjson` 出现 `track_fusion.confirmed`；
3. `/api/runtime/sessions/<recordSig>/task-goals` 出现 AWACS 支援或首架攻击机出动目标；
4. `/api/runtime/sessions/<recordSig>/todos` 出现对应 Todo。

## 2026-08-19：Todo 语义错误、虚假成功与飞行执行异常

### 运行样本

- `recordSig=sr_234018184718249985`，运行区间 14:37:10--14:46:07，共 132 个 runtime tick。
- 108 次 LLM 调用均返回合法输出；只生成 3 个 TaskGoal，最终全部被标记为 `succeeded`。
- 生成目标为 `awacs-support-route-01`、`intercept-blue-strike-01` 和
  `intercept-blue-strike-02`。

### 已确认问题

1. `intercept-blue-strike-01` 名称声称截击攻击机，但绑定航点实际对应 `blue-ucav-01`；生成时没有
   携带 track/source/target 证据，模型根据不完整的实例 ID 上下文猜测了目标语义。
2. `intercept-blue-strike-02` 的执行器实例 `234011177936941264` 属于蓝方，却通过权限校验并被红方
   Todo 调度，说明当前校验没有强制核对任务方、实例 IFF 和实例语义角色。
3. 三个 TaskGoal 的 `preconditions`、`successCriteria` 和 `dependsOn` 均为空；两个截击任务同时创建，
   没有依次派出、资源占用或目标唯一分配约束。
4. 三个任务都在创建后约两个 runtime tick 内成功。当前飞行动作的默认 contract 使用
   `action_completed:flyWaypoints`，把命令/动作完成错误等同于任务目标完成。
5. AWACS 在航点任务下发后从 `121.65,29.92,8500` 跳到接近 `0,0,0`；第一架红方截击机在任务成功
   同一 tick 位置变为空值。日志没有保存足够的原始下发载荷、command ID、ACK 和引擎反馈，无法仅凭
   现有审计记录判定错误发生在参数编译、控制面转换还是引擎解析阶段。
6. 没有发现 AAM 发射或目标毁伤证据，但后续规划上下文把两个平台机动任务解释成“截击成功”，导致
   蓝方攻击、SAM 升级和最终 C2 打击链停止推进。

### 本轮修复范围

1. 为 TaskGoal 规划上下文提供确定性的实例 ID、名称、semantic ID、类型和 IFF 映射，并在 compact
   track 中保留来源/目标名称，避免 LLM 猜测。
2. 在 patch 接纳或调度前校验执行实例与任务证据：至少拒绝跨阵营控制、未知实例、目标 ID/IFF 不一致
   和缺少 confirmed track 的截击任务。
3. 为飞行参数增加经纬高数值、范围和序列化校验；记录调度前的规范化参数、command ID、控制面响应及
   后续反馈，能够端到端追踪一次失败执行。
4. 将平台机动成功改为基于运行态位置/速度/到达容差的持续证据；`action_completed` 只作为命令执行
   证据，不再单独证明支援、截击或打击任务完成。
5. reviewer 必须能看到待提交 patch 的实体映射和证据引用；错误实例绑定不能进入执行队列。

### 验收标准

1. 单元测试覆盖跨阵营执行器拒绝、目标语义/track 不一致拒绝、空成功条件飞行动作不提前成功、异常
   航点拒绝以及完整命令审计。
2. 合法 AWACS 航线下发后，经纬高保持有效且连续；没有到达航线条件前 TaskGoal 不得成功。
3. 红方只能使用真实 `red-interceptor-01/02` 执行器，且必须绑定由 `red-ewr-01` confirmed 的蓝方攻击机。
4. 截击平台到达航点不等同于击毁目标；只有目标侧毁伤证据才能形成“截击成功”。
5. 真实复测能从审计日志关联 `taskGoalId -> commandId -> 规范化载荷 -> 控制面 ACK -> 结果证据`。

### 真实执行复测与追加根因（15:49 后）

- 使用现有 `S01 争夺制空与防空压制_副本（7）` 启动新记录
  `sr_234018792983556097`，新构建的静态引擎已加载 35 个平台。
- 修复前引擎将 Waypoints 数组元素统一执行 `QJsonValue::toString()`；对象航点因此变成空字符串，
  后续按空对象读取出全零航点。这与上一轮 AWACS 跳至 `0,0,0` 完全一致。
- 新引擎 contract 已能拒绝缺少 `speed` 的航点，并保留正确的
  `{lon:121.70,lat:29.92,hgt:8500,speed:180}` 规范化载荷。
- 但 `AgentCommand` 返回 `dynamics_accepted` 后，动作约 46 秒才被 Agent 周期取走；随后仅凭
  `bExcute()==false` 返回 `action_completed`。这段时间控制面没有报告排队状态，形成“手动执行无响应”。
- 动作脚本完成后继续采样，AWACS 的位置和速度仍为 `121.65,29.92,8500 / 0m/s`；手动
  `setAircraftSpeedHeadingHeight` 也同样不生效。因此剩余故障不在前端，而在“异步 action 脚本 ->
  `Agent.dyn_set_mode`”桥接：命令成功只证明脚本生命周期结束，没有证明动力学模式切换成功。
- `refinedAircraftDynamics` 自身还有初始状态问题：没有初始航路包时内部状态未从平台实时位置同步，
  自动航点模式反而用首个目标航点重新初始化状态，无法提供从当前位置连续飞行的动力学语义。

### 追加修复决定

1. 对 `flyWaypoints` 和 `setAircraftSpeedHeadingHeight` 这两类精细化飞行动作生成明确的
   `dynKeyword/dynMode` contract，由 `AgentCommand` 同步调用动力学并以真实 `mode_changed` 反馈，
   不再通过异步动作完成状态猜测动力学是否执行。
2. 航点 contract 将对象数组展平为动力学要求的 `[lon,lat,hgt,speed,...]`；手动控制固定转换为
   `[heading,height,speed]`，避免 vardef 声明顺序与动力学参数顺序不一致。
3. 精细化飞行动力学在第一次切换模式时从 Agent 当前经纬高、速度和方位初始化；自动航点只设置目标，
   不再把目标航点当作当前位置。
4. 复测必须同时看到：立即进入 `mode_changed`、速度由 0 上升、经纬度连续变化、最终位置到达容差；
   任一条件缺失都不能把任务标记为成功。

### 第二轮真实复测：引擎已运动但运行快照仍静止（16:21 后）

- 新引擎运行记录为 `sr_234019047501131778`。新版 contract 已正确返回
  `dynKeyword=refinedAircraftDynamics`、`dynMode=2`、
  `dynamicsParamTransform=flatten_waypoints_lon_lat_hgt_speed` 和
  `successCriteria=mode_changed`。
- 命令 `cmd-awacs-flight-20260819-02` 被引擎立即接受并返回 `mode_changed`。通过 3013
  `/runtime/snapshot` 连续采样 30 秒，仍只看到初始值
  `121.65,29.92,8500 / 0m/s`，表面现象仍是“无人机/预警机不动”。
- 同时直接查询场景 Hub 的 `/AgentRuntimeState`，同一 AWACS 已运动到约
  `121.66935696,29.92730243,8500 / 180m/s`，姿态也持续改变。这证明动力学和命令执行已经成功，
  静止数据来自运行快照消费链路。
- `gaeactor-cli/src/runtime/snapshot.ts` 的 `fetchPlatforms()` 只从 `/AgentLoadedInfos` 和运行样式
  `patternData` 提取首个配置航点与 `speed0`。这些字段是装载时的静态初值，不是引擎实时状态；代码虽已
  有 `/AgentRuntimeState` 引擎端点，却没有将其合并进 snapshot。
- 因为前端和 runtime-agent 都消费同一 3013 snapshot，该缺陷同时造成前端位置不刷新、物理到达条件
  永远不成立，以及 Todo 看似执行失败。此前基于 snapshot 得出的“动力学未推进”结论需要更正。

### 快照链路修复决定

1. `fetchPlatforms()` 同时读取 `/AgentRuntimeState`，以 `agentId` 合并实时 position、attitude、speed、
   status 和 ncycles；`AgentLoadedInfos` 只提供名称、类型、动作、IFF、父子关系等静态元数据。
2. 统一将引擎的 `position.alt` 映射为上层使用的 `position.hgt`，保留 `ref`，避免高度字段不一致。
3. 实时端点暂时不可用时允许降级到初始航点，但必须标记 `stateSource=loaded_initial`；成功合并时标记
   `stateSource=engine_runtime`，便于前端和审计区分数据可信度。
4. 增加快照单元测试，覆盖实时状态覆盖静态初值、缺失实时状态时降级，以及非法/部分实时条目不污染
   已加载平台元数据。

### 真实 TaskGoal 复测：同阵营角色错绑（16:36 后）

- 当前记录启动 active TaskGoal 会话后，tick 16 生成 `awacs-support-route-01`，目标文字为
  “AWACS 执行支援航线，保持态势感知”，但执行器绑定为
  `runtime-action:234011177936941285:runtime_flyWaypoints`。
- 实例 `234011177936941285` 是 `blue-ew-01` 蓝方电子战机；真正的 AWACS 是
  `234011177936941277 / blue-awacs-01`。模型同时复制了电子战机初始航线坐标
  `121.76,29.87,7000`，说明不是显示名称问题，而是实际选错执行实体。
- 现有 world binding 校验能拒绝红方任务控制蓝方实例，但两者同属蓝方，所以通过了阵营检查。
  `TaskGoalValidator` 仅对截击目标做 confirmed track 特殊校验，没有核对目标文字中明确的 actor 角色。
- TaskGoal 的 Available Executors 文本已有 `ExecutorCatalogEntry.agentName/agentType` 数据，但格式化时只输出
  数字 `instanceId` 和动作描述，模型无法从长执行器列表中可靠区分 AWACS、EW、strike 和 interceptor。

### 角色错绑修复决定

1. Available Executors 每行增加 `actorName`、`actorType` 和 `actorInstance`，让模型直接看到执行实体语义。
2. 在 world binding 校验中，对目标文字里明确出现的 AWACS/预警机、电子战机、攻击机、截击机、
   侦察无人机等 actor 角色做确定性匹配；明确角色与执行实例语义不一致时拒绝 patch。
3. 增加单元测试：蓝方 AWACS 目标绑定蓝方 EW 飞机必须拒绝；绑定真实 AWACS 必须通过；没有明确 actor
   角色的普通同阵营机动任务继续按原规则处理，避免过度拦截。

### 执行终态误判：已有反馈仍按“无反馈”超时（16:37 后）

- 错绑任务的命令 `tgcmd_78cfef716dd168f4` 在 16:37:53 被引擎接受；16:37:58 的下一个 runtime tick
  已轮询到 `succeeded/mode_changed`，同时收到 `received`、`validated`、`normalized`、`dispatching`、
  `dynamics_accepted`、`running`、`succeeded` 共 7 条事件。控制面终态查询与事件消费本身正常。
- 飞行动作要求“动作终态 + 最终航点物理到达”。收到 `succeeded` 时平台仍在航路中，因此
  `platformOutcomeFromAgentCommandState()` 正确地不把传输/模式切换成功直接等同于 TaskGoal 成功，后续应
  持续等待运行快照满足到达容差。
- `PlatformOutcomeEvaluator` 的 30 tick 超时却只根据 ACK tick 计算，不检查是否已经收到反馈。该航线约
  24 km、速度 180 m/s，预计飞行时长已接近 30 tick（约 132 秒）；tick 47 仍未进入到达容差时，系统把
  已有完整终态反馈的任务错误标记为 `manual_required`，理由还写成
  `no engine feedback after 30 tick(s)`。
- 因而本次“执行失败”不是引擎拒绝或命令未执行，而是 runtime-agent 把“等待异步物理效果”错误套用了
  “等待首次引擎反馈”的超时规则。审计中从 tick 18 到 tick 47 每 tick 都有 `status_polled=succeeded`，
  但没有 `dispatch.command.outcome`，直到误超时才落账。

### 终态/物理效果等待修复决定

1. `feedbackTimeoutTicks` 只用于“ACK 后从未收到任何引擎反馈”的情况；一旦存在相关反馈，不得再生成
   `no engine feedback` 超时。
2. 对带 `requiredPlatformEffects` 或时序证据的异步成功条件，终态成功后保持 `waiting`，由实时 snapshot
   的物理效果完成 TaskGoal；不能因固定的首次反馈超时把长航线误判为人工介入。
3. 等待理由应区分“等待引擎执行反馈”和“已收到终态、等待异步成功条件”，避免日志继续误导定位。
4. 增加回归测试：超过 30 tick 但已有 `succeeded/mode_changed`、尚未到达时仍保持等待；进入航点容差后
   必须成功；真正没有任何反馈时仍按既有规则进入 `manual_required`。

### 修复后验证（16:49 后）

- `PlatformOutcomeEvaluator` 已将终态且带异步成功条件的命令保持为 `waiting`，理由明确为等待异步成功
  条件；`feedbackTimeoutTicks` 仅在反馈数组为空时触发。保留了时序证据原有的采集进度理由。
- 回归测试使用 ACK tick 2、终态反馈 tick 3、评估 tick 47（已超过 30 tick）模拟长航线：平台未到达时
  仍为 `waiting`，tick 48 进入最终航点容差后为 `succeeded`；真正无反馈的既有用例仍为
  `manual_required`。
- runtime-agent 重启后启动干净记录 `sr_234019282842611714`。快照中 35/35 个平台均标记
  `stateSource=engine_runtime`；模型在缺少满足门控的 confirmed 敌方航迹时返回空 patch，没有再次凭空生成
  错绑交战任务。
- 为排除模型输出随机性，对真实 AWACS `234011177936941277 / blue-awacs-01` 下发短航线命令
  `cmd-awacs-short-route-20260819-01`，目标为 `121.68,29.92,8500`、速度 180 m/s。控制面先返回
  `dynamics_accepted`，随后稳定返回 `succeeded/mode_changed`，事件链完整包含 7 个阶段。
- 3013 snapshot 连续采样时，经纬度、方位和速度逐秒更新，且全部来自 `engine_runtime`；采样点距目标最近
  约 321.7 m，小于 TaskGoal 默认 1000 m 水平容差，高度误差为 0。由此确认命令实际执行、实时状态消费
  和物理到达判据三条链路均已恢复。
- 精细化飞行动力学到达单航点后当前会继续转弯飞行，而不是自动悬停/停止；它在本次复测中已进入到达
  容差，因此不影响 TaskGoal 完成判定，但“航线完成后保持/停止”的动力学策略仍应作为独立行为需求定义，
  不能与本次执行失败混为一谈。
