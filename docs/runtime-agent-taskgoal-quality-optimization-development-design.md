# runtime-agent TaskGoal 质量优化开发记录

## 1. 背景与目标

2026-08-17 对 `sr_forest_fire_example` 的真实运行日志复核发现，输出 Token 优化已经生效，但 TaskGoal 业务质量没有同步达标：

```text
LLM successful responses:              107
JSON parse success:                     107 / 107
plan-suppression patches proposed:       22
position-aircraft patches proposed:      17
position-aircraft patches applied:        0
position-aircraft validation failures:   17
```

17 个飞机接近目标全部失败，其中 5 个缺少 `CommandHeadingDeg`，12 个使用了不存在的 executor。最终用户只能看到 `plan-suppression-*` 中间目标，看不到任何实际飞机指派。

本轮目标：

- 删除没有实际执行价值的 `plan_suppression` 中间 TaskGoal 阶段。
- 让资源协调器直接根据有效 UAV 观测生成飞机接近目标。
- 把飞机、载荷、executor 和航向计算收回到确定性代码，LLM 不再拼接资源 ID。
- 同一火源采用逐架闭环，同时最多一个活跃飞机接近目标。
- 自动取消历史 `plan-suppression-*` 活跃目标及对应 TODO。
- 保留完整审计信息，并用真实运行验证 patch 有效率。

## 2. 根因

### 2.1 中间规划被建模为可见 TODO

`fire-suppression-planner` 的契约明确要求创建 `plan-suppression-for-<fireSourceId>`，并绑定没有实际飞行或投弹动作的 `target-binding-executor`。该目标随后长期停留在 `waiting_engine_ack`，并被重复事件持续更新。

### 2.2 资源上下文被触发范围裁掉

`assign_resources` 的事件以火源为触发实体。原作用域算法只要找到一个匹配平台，就丢弃所有不匹配平台，因此 prompt 中只剩火源，没有灭火飞机、载荷及其位置关系。

### 2.3 输出示例与 executor 契约冲突

飞机接近目标示例缺少 executor 必填的 `CommandHeadingDeg`，也遗漏了文字契约声明必须携带的 `dropRadiusMeters`。模型优先复制附近示例，导致合法飞机 executor 也无法通过校验。

### 2.4 LLM 承担了不适合生成式决策的资源绑定

Available Executors 只提供动作实例，不提供完整载机关系。模型在动态上下文缺失时根据相邻编号猜测飞机和载荷，甚至把火源或 UAV ID 拼成不存在的飞机 executor。

## 3. 实施方案

### 3.1 删除规划阶段

- 从森林火灾 workspace 的 agent 注册和工作流中删除 `fire-suppression-planner`。
- `air-resource-coordinator` 直接读取观测 TaskGoal、稳定回波、火源状态和资源状态。
- 不再创建或依赖 `air_attack_plan` 与 `plan-suppression-*`。
- 通用 legacy artifact 兼容代码暂时保留，避免影响其他 workspace。

### 3.2 确定性资源候选

在 prompt 裁剪前根据完整世界摘要、TaskGoal 图和 executor catalog 生成候选：

1. 确认同一 `fireSourceId + observedBy` 已有有效观测目标，且之后至少有两个有效更新。
2. 排除已被非取消 TaskGoal 使用的飞机与载荷。
3. 只接受状态可用且存在对应 runtime executor 的实体。
4. 载荷优先使用显式绑定；缺失时选择 50 米内最近的灭火载荷，同距按 ID 排序。
5. 飞机按到火源距离排序，同距按 ID 排序。
6. 由代码计算 `CommandHeadingDeg`，并补齐速度、高度和投放半径。

没有完整候选时直接 NOOP。有候选时，LLM 只能接受候选或返回空 patch；提交前由代码生成规范 TaskGoalPatch，不信任模型提供的资源字段。

### 3.3 历史目标清理

运行时幂等扫描 owner 为 `fire-suppression-planner` 或 ID 为 `plan-suppression-*` 的非终态目标，将其取消并记录原因 `legacy plan_suppression removed`。对应 TODO 同步转为 `cancelled`，历史记录保留。

## 4. 验收标准

- planner 不再加载或产生 LLM 请求。
- `plan-suppression-*` 新建数和活跃 TODO 数均为 0。
- 有效观测且资源充足时，生成一个可通过 validator 的 `position-aircraft-*`。
- 同一火源同时最多一个活跃飞机接近目标。
- executor 必须存在，飞机和载荷必须来自当前世界状态。
- `CommandSpeedMps`、`CommandHeadingDeg`、`CommandHeightM` 完整且为有限数值。
- 无资源、资源占用、观测不足、目标移除或坐标无效时返回空 patch。
- 原有 JSON parse、reasoning token 和 prompt cache 指标不退化。

## 5. 修改记录

### 2026-08-17 方案确认

- 决定彻底移除森林火灾 workspace 的 planner 阶段。
- 决定由代码确定性绑定飞机、载荷、executor 和飞行参数。
- 决定自动取消历史规划目标。
- 决定同一火源采用逐架闭环，不并发分配多架飞机。

实现和测试结果将在本节继续追加，不覆盖上述基线。

### 2026-08-17 初版实现（已由后续通用化修订替换）

- 森林火灾 workspace 的 agent 数从 5 个调整为 4 个，删除 `fire-suppression-planner` 目录、注册项、phase、契约及文档引用。
- 新增 `forest-fire-assignment` 确定性决策模块；资源协调器调用 LLM 前先验证观测门槛、火源状态、资源占用与 executor 可用性。
- prompt 只暴露一个完整候选；LLM 输出仅作为接受/拒绝信号，最终 patch 的飞机、载荷、executor、航向、速度、高度和投放半径均由代码规范化。
- `assign_resources` 上下文不再因火源触发范围而裁掉飞机和载荷，并保留显式载机关系 `carrierAircraftId`。
- 运行时自动取消历史 `fire-suppression-planner` / `plan-suppression-*` 非终态 TaskGoal，并同步取消对应 TODO。
- 同一火源存在活跃接近或投放目标时不再分配；前一目标失败后保留资源占用历史，并切换到下一组未使用飞机/载荷。
- mock provider 改为在没有 legacy `air_attack_plan` 时直接从稳定火源观测生成资源协调结果，保留旧 artifact 的读取兼容，不再要求新建该 artifact。

验证结果：

```text
npm test
Test Files  52 passed (52)
Tests       344 passed (344)

npm run build
TypeScript compilation passed
```

### 2026-08-17 近零坐标过滤与 UAV 观测航点收敛

本轮真实日志中，灭火飞机向西北飞行和 UAV 到点后无法持续触发回波来自同一类输入质量问题：LLM 同时看到真实火源位置和 WS 初始回波中的异常位置，旧链路没有在消费坐标前统一判无效，也没有在动作下发前强制检查模型生成的观测距离。

日志中的代表性数据：

```text
真实 fire-source-001:       lon=119.992000, lat=30.789000
异常 target 初始位置:       lon=0.0000321, lat=0
飞机错误航向:                286.403 deg（西北偏西）

UAV 观测航点:               lon=119.989299, lat=30.776578
航点距真实火源中心:          约 1.4 km
提示词原建议:                300-450 m
```

第一项说明确定性分配器优先消费了近似 `(0, 0)` 的目标字段，计算出了错误方位；第二项说明提示词距离只是软约束，模型仍可能输出远超建议范围的航点。因此本轮同时修复数据入口和执行出口。

#### 通用实现

- 新增统一地理坐标校验：经纬度必须有限、位于合法范围，且经纬同时落在 `(0, 0)` 周围 `0.001°` 内时视为 Null Island 哨兵值。经度或纬度单独为零仍然合法。
- legacy WS 位置流遇到近零坐标时保留平台原位置（航向和速度仍可更新）；目标事件在写入 OODA 时不再传播近零 `location/position/detectionLocation`，构造目标快照时异常事件位置回退到目标平台的当前有效位置。
- HTTP/历史事件 fallback 改为按最新事件优先解析；最新事件为 REMOVE 时，不再由更老的 ADD 复活目标。
- 确定性 assignment 优先使用最新有效事件位置，再回退到目标快照位置；所有候选位置共用同一近零校验，因此异常点不会再进入距离和航向计算。
- waypoint TaskGoal 使用声明式观测几何参数：`observationCenter`、`minimumObservationDistanceMeters`、`preferredObservationDistanceMeters`、`observationRadiusMeters`。模型航点越界时，通用归一器沿“中心到原候选”的方向投影到首选距离；若候选恰好等于中心，则使用声明的 `observationBearingDegrees`，未声明时稳定回退到北向。runtime 不判断森林火灾、UAV 或 `NewHeading` 想定名称。
- 近零五维 Location 同样不会进入 executor params；若同一 patch 还提供有效 waypoint 别名，归一器会使用后者。

森林火灾只是声明了一组更保守的数值：

```json
{
  "observationCenter": "<copy of valid fireLocation>",
  "minimumObservationDistanceMeters": 150,
  "preferredObservationDistanceMeters": 200,
  "observationRadiusMeters": 250
}
```

因此 UAV 实际下发航点保证位于火源中心 `150-250 m` 范围，正常选择 `200 m`。后续想定可使用不同中心和距离参数复用同一归一器，不需要增加领域 TypeScript 分支。

#### 回归覆盖

- WS 回波位置为 `0.0000321, 0` 时，目标快照回退到平台有效位置，事件不携带异常 location。
- world target 为近零坐标时，assignment 使用最近一条有效事件坐标，并选择正确目标方位。
- 五维 Location 为近零坐标且存在有效 waypoint 时，executor params 使用有效 waypoint。
- 模型生成约 `1.4 km` 的观测航点时，下发位置保持原方位并投影到 `200 m`。
- 模型把 waypoint 设为目标中心时，下发位置按通用 fallback 投影到 `200 m`，避免中心点任务。
- 原有未声明观测中心/距离的 waypoint 动作保持兼容，不进行距离改写。

验证结果：

```text
Test Files  4 passed (4)
Tests       41 passed (41)

Full suite:
Test Files  52 passed (52)
Tests       363 passed (363)

npm run build
TypeScript compilation passed
```

新增测试覆盖完整参数生成、幻觉资源字段替换、观测门槛、观测前事件排除、单火源单活跃分配、失败后切换下一资源组、旧规划目标/TODO 清理，以及资源上下文保留。

真实 provider 场景复跑留作下一次运行验收：重点对比 `plan-suppression-*` 新建数、`position-aircraft-*` applied/failed 数、灭火飞机实际 dispatch 数和输出 Token 指标。

### 2026-08-17 通用化修订

初版 `forest-fire-assignment.ts` 虽然修复了当前日志中的资源幻觉，但把火源、飞机、灭火载荷及动作名写入 runtime 核心，不符合后续多想定接入要求。该实现只作为问题定位原型，不作为最终架构保留。

修订后的边界如下：

- runtime 提供与领域无关的 `deterministic-assignment` 约束求解器。
- 想定在 `domainRuntime.taskGoal.assignmentPolicies` 中声明目标选择、证据门槛、资源角色、配对方式、占用规则和 TaskGoal 参数映射。
- 参数映射使用有限的引用表达式，例如 `$target.id`、`$primary.id`、`$secondary.id`、`$target.location` 和 `$compute.bearingPrimaryToTarget`；不执行任意脚本。
- AgentOrchestrator 只识别统一的 `deterministicAssignmentCandidate`，不感知森林火灾字段。
- 没有配置 assignment policy 的想定保持原 LLM 决策流程；新增想定不需要修改 runtime TypeScript。
- legacy 目标清理同样由 `cleanupRules` 声明，不在 runtime 中硬编码 planner ID 或目标前缀。

通用数据流：

```text
scenario domainRuntime.taskGoal.assignmentPolicies
                         +
world state / events / TaskGoal graph / executor catalog
                         |
                         v
generic deterministic assignment solver
                         |
                         v
deterministicAssignmentCandidate -> LLM accept/noop -> canonical patch
```

森林火灾只是第一个策略实例：它声明“稳定 UAV 观测”是前置证据、“airtanker”是 primary resource、“fire-suppression-bomb”是 secondary resource，以及飞行参数如何绑定；这些名词不进入通用求解器。

新想定接入时只需在 plan 中增加一条 policy：

1. `match.agentIds` 指定使用该策略的 agent。
2. `target` 声明目标集合、标识字段、位置字段和类型选择器。
3. 可选 `prerequisite.evidence` 声明前置 TaskGoal 与后续事件证据门槛。
4. `resources.primary/secondary` 声明资源选择器、动作 executor 和资源占用字段；不需要 secondary 的任务可以省略。
5. `concurrency` 声明同目标互斥目标、动作和状态。
6. `taskGoal` 使用受限绑定表达式生成规范 patch。
7. 若要下线历史阶段，在 `cleanupRules` 声明 owner/ID 前缀和取消原因。

最终验证结果：

```text
npm test
Test Files  52 passed (52)
Tests       346 passed (346)

npm run build
TypeScript compilation passed
```

### 2026-08-17 时序证据账本

本轮将“持续观测累计器”正式命名为 **时序证据账本（Temporal Evidence Ledger）**，并从 LLM 提示词判断迁移到 Runtime 的确定性 outcome 链路。

实现边界：

- 新增通用 `TemporalEvidenceLedger`，按 TaskGoal、规则、来源和目标建立证据账本；
- 支持反馈去重、事件类型/来源/目标绑定、命令接受后的证据边界、触发事件排除、有效坐标过滤、不同仿真 tick、最大断档和最大空间跳变；
- 新增 `successCriteria.temporalEvidence` 声明，不在 runtime TypeScript 中写入火源、UAV、灭火飞机或动作名；
- 新增 `temporal_evidence.updated` journal 事件、账本恢复接口和 TaskGoal runtime 状态投影；
- command terminal 不再让尚未满足的时序证据或异步平台效果错误进入 `replan_required`；
- 森林火灾 UAV 观测配置为至少两条、两个不同 tick 的同源同目标有效回波；灭火飞机接近任务配置为必须取得该飞机自身的一条火源回波；
- LLM 不再通过更新 `confirmedForSuppression=true` 宣布持续观测成功。

专项方案与用例见：

- `docs/runtime-agent-temporal-evidence-ledger-development-design.md`
- `docs/runtime-agent-temporal-evidence-ledger-test-plan.md`

本轮验证结果：

```text
npm test
Test Files  53 passed (53)
Tests       373 passed (373)

npm run build
TypeScript compilation passed
```

通用性测试使用“事故区域、救援车辆、物资包、routeVehicle、deliverPackage”构造第二套领域词汇，覆盖策略加载、资源选择、参数绑定、LLM 输出规范化、证据门槛、目标互斥、失败后资源切换和无策略回退；测试中不使用森林火灾实体或动作名。

### 2026-08-17 真实运行复核：资源状态语义修复

通用化后的首次真实运行只生成了 UAV `NewHeading` 观测 TODO，没有生成灭火飞机接近目标。审计日志确认两个火源都已经达到 `confirmedForSuppression=true`，但资源协调器在进入 LLM 前连续返回确定性 NOOP：

```text
configured prerequisite intent is not established                 3
configured post-prerequisite evidence threshold is not met         4
no primary resource satisfies selector and executor constraint    21
```

根因不是 LLM 没有选择飞机，而是资源状态词汇不一致：世界快照中的灭火飞机和载荷状态为 `running`，通用选择器默认可用值为 `active / available / ready`。旧日志又把类型、状态、位置、executor 和资源占用合并为一个失败原因，无法直接判断候选在哪一层被淘汰。

本轮修订保持 runtime 与想定解耦：

- 资源选择器新增声明式 `statusAliases`，由想定把本域状态映射为策略状态；runtime 不识别 `running`、`airtanker` 等领域词汇。
- 森林火灾策略分别为飞机和载荷声明 `running: available`，其他想定可以声明自己的状态别名，无需修改 TypeScript。
- 状态比较统一执行 trim、大小写归一化和别名链解析。
- 资源候选生成输出分阶段诊断：实体总数、类型选择器命中数、状态拒绝数、缺失 ID、缺失位置、缺少 executor、已占用数和最终可用数。
- 确定性 NOOP 审计记录携带 `resourceDiagnostics`，并将“状态不可用”和“executor 缺失”等原因分开。
- UAV 观察合同增加稳定态约束：观测目标已经 `confirmedForSuppression=true` 且火源位置未明显变化时返回空 patch，避免每批稳定回波重复刷新航点和确认字段。

配置示例：

```yaml
resources:
  primary:
    availableValues:
      - available
    statusAliases:
      running: available
```

该配置只描述“当前想定如何解释资源状态”；候选选择、executor 校验和 TaskGoal 生成仍由同一个通用求解器完成。

验证结果：

```text
npm run build
TypeScript compilation passed

npm test
Test Files  52 passed (52)
Tests       349 passed (349)
```

新增测试覆盖想定状态别名的 trim/大小写归一化、状态拒绝诊断、executor 缺失诊断，以及森林火灾 workspace 对 `running: available` 配置和观察稳定态合同的实际加载。

### 2026-08-17 真实运行复核：投放参数、完成证据与执行器状态解耦

本轮日志中已经生成并调度投放 TaskGoal，但出现了“命令投递失败/载荷仍挂载”和执行器列表同时显示三个 `error`。逐条对照 LLM 输出、executor contract、AgentCommand 回执和平台快照后，确认这里包含三个相互独立的问题，不能用一条“执行器失败”概括：

1. LLM 使用了语义化别名 `Location`，而引擎动作要求 `TargetLoc_lon / lat / hgt / ref / simtime` 等精确字段；部分轮次因此在 runtime 参数校验阶段失败。
2. LLM 自行生成了 `wpk-fire-source-001` 一类 `LaunchWpk`。该字段不是目标 ID，而是载荷实体自己的本地航路包引用。实际载荷分别配置为 `bomb_route_04`、`bomb_route_05`，错误引用即使通过字符串类型校验也无法按预期执行。
3. AgentCommand 的 `succeeded` 只表示动作命令已被引擎接收并执行到终态，不等价于载荷已经从载机关系中解除。日志中 `_detach` 返回失败后，旧链路仍把命令终态直接映射为 TaskGoal 成功，形成“TODO 成功但灭火弹还挂载”的假阳性。

界面上的三个 `error` 也不是三个 executor 本体损坏。旧实现把 executor 的可用状态和当前 TaskGoal 的执行状态复用为同一个展示字段，因此同一失败任务会污染相关 executor 行。executor health、executor availability 和 task execution result 必须分别表达。

#### 通用修订

本轮没有为森林火灾或 `releasePayload` 编写动作名分支，修订均由 executor contract 驱动：

- 引擎生成动作契约时保留变量默认值；对标准实体本地航路引用输出单值 `enum` 和 `x-lavic-binding: entity_local_waypoint_pack`。runtime 同时兼容旧引擎返回的 `vardefs.varDefault`，将其提升为 JSON Schema `default`。
- 参数规范化器按 contract properties 执行通用绑定：位置对象映射到合同声明的经纬高、参考系和仿真时间字段；目标标识映射到 `Target...Id` 字段；`const` 或单值 `enum` 作为不可由 LLM 改写的固定值。
- prompt 明确要求复制 contract 中的固定值和实体本地默认引用，禁止虚构 route、waypoint-pack、weapon 或 resource ID。森林火灾 agent 文档删除了不完整的手写投放 JSON 示例，改为完全依据实时 contract 组装参数。
- 引擎从动作脚本语义中识别通用的 `Agent._detach(self, ...)` 效果，并在 contract 中声明 `requiredPlatformEffects: ["detached"]` 和效果资源 ID；runtime 不识别炸弹、飞机或火源等领域类型。
- TaskGoal 同时存在命令事件和平台效果成功条件时采用“全部满足”语义。命令 transport 成功仅停止重复投递，只有平台快照确认资源父子关系已解除后才将 TaskGoal 置为成功；动作完成但仍挂载则进入 `replan_required`。
- 指挥中心 executor 行只展示 executor 自身可用性，当前任务失败继续保留在任务执行列表，不再把任务错误渲染成 executor health error。

通用数据链路如下：

```text
engine variable/action metadata
        -> executor contract (schema defaults + fixed local refs + effects)
        -> prompt / deterministic parameter binding / validation
        -> AgentCommand transport terminal state
        -> platform effect evidence
        -> TaskGoal terminal state
```

新想定若使用相同的标准位置、目标 ID、本地航路引用或 detach 效果，可直接复用这条链路；若引入新的物理效果，应在动作契约中声明效果和可观察证据，而不是向 runtime 添加想定名称或动作名称判断。

#### 修改与验证记录

- `runtime-agent` 定向回归：5 个测试文件、65 项测试通过；完整回归为 52 个测试文件、353 项测试通过。
- `runtime-agent` TypeScript 构建通过。
- 引擎选择 `TARGET_ARCH=amd64`、`BUILD_MODE=native`，Release 原生构建及打包成功；链接阶段保留已有 OpenSSL/HDF5 版本冲突 warning，但未造成构建失败。
- 新增覆盖：复合目标字段 `TargetFireSourceId`、位置字段展开、虚构本地引用纠正、命令成功不提前完成、挂载/脱离平台证据、executor/task 状态分离和 contract 自脱离效果生成。

本轮验收标准由“看见 AgentCommand succeeded”调整为：投放参数与实时 contract 完全一致，命令到达引擎，且后续平台快照中载荷父级关系已解除。只有三个条件同时满足，投放 TaskGoal 才能成功。

### 2026-08-17 后续方案：原生 Effect Executor 文档基线

复核确认当前 `AgentDirectAdapter` 对 live agent action 的含义是“绕过 `/PoiCmd`”，投放动作仍通过 `do_action_ex -> axnScript -> Agent._detach` 执行，不是真正的无脚本原生能力。此前从 `axnScript` 推断 detach effect 的实现保留为 legacy 兼容过渡方案，不作为最终 contract 权威来源。

后续代码改造以前，以以下两份专项文档为设计和验收基线：

- [原生 Effect Executor 开发设计文档](native-effect-executor-development-design.md)：定义 `direct_action_script / native_dynamics / native_effect` 边界、原生 detach contract、错误模型、迁移与 fallback 规则。
- [原生 Effect Executor 测试设计文档](native-effect-executor-test-design.md)：定义脚本哨兵、调用计数器、错误原子性、幂等并发和第二领域复用测试。

本次仅新增和修订文档，没有实施 native effect 代码，也没有修改现有投放脚本。

### 2026-08-17 三阶段火情确认与投弹感知门禁

本轮把森林火灾流程拆成三个不能互相替代的阶段：

1. 巡逻无人机首次发现疑似火源后，只创建该无人机的 `NewHeading` 指点飞行 TaskGoal；首次发现不直接分配灭火飞机。
2. 指点飞行意图建立后，同一 UAV 必须在至少两个不同 tick 持续产生同一火源的有效更新回波，资源协调器才可创建灭火飞机接近 TaskGoal。
3. 已分配灭火飞机必须在接近任务创建之后，自身产生同一火源的探测或更新回波，指挥官才可创建挂载载荷的投放 TaskGoal。接近任务状态、飞机与火源距离、UAV 回波、其他飞机回波和载荷回波均不是投弹充分条件。

实现继续采用声明式通用策略，没有在 runtime 中判断 `airtanker`、火源或灭火弹动作名：

- `prerequisite.evidence.distinctTicks` 控制证据按不同 tick 计数，避免单 tick 聚合事件的 `count=2` 被误判为持续观测。
- `prerequisite.evidence.sourceBinding` 支持 `observer` 和 `primary`。前者把证据绑定到发现/观测平台，后者对每个候选主资源分别校验前置 TaskGoal 和事件来源。
- `sourceBinding: primary` 时，只有同时出现在前置 TaskGoal 和后续事件来源字段中的候选资源才能被选择；TaskGoal 的资源、executor、参数和 `dependsOn` 仍由同一确定性候选生成器规范化。
- 森林火灾配置用第一条策略表达“UAV 持续回波后分配飞机”，用第二条策略表达“已分配飞机自身感知后投放载荷”。其他想定可替换目标选择器、资源选择器、动作契约和证据字段，无需新增 TypeScript 领域分支。
- 五架灭火飞机的肉眼感知范围从 500 米调整为 2000 米，想定 JSON、打包场景、timeline demo 和设计文档保持一致。

回归覆盖以下关键反例：

- 同一 tick 聚合两次 UAV 回波不能解锁资源分配。
- 不同 tick 的同一 UAV 回波可以解锁资源分配。
- 未被接近 TaskGoal 分配的平台产生回波时不能解锁载荷投放。
- 已分配主资源自身产生回波时，投放候选必须选择与其配对的载荷，并依赖对应接近 TaskGoal。

通用性测试继续使用“事故区域、救援车辆、物资包、routeVehicle、deliverPackage”词汇验证 `sourceBinding: primary`，避免测试通过依赖森林火灾名称。

验证结果：

```text
npm test
Test Files  52 passed (52)
Tests       359 passed (359)

npm run build
TypeScript compilation passed
```

### 2026-08-17 EventsPageQuery 事件展开修复

最新真实运行中，snapshot 连续出现 15 条 `event_summary`，但所有事件都缺少来源、目标、位置和真实类型，`targets` 同时保持为 0。根因位于 `gaeactor-cli` 的 `/runtime/snapshot` 适配层：旧实现把 `/EventsPageQuery` 的每个 timeline 整体序列化成摘要，没有展开 timeline 内部的 `timeEvents` 与 `timeEventPayloads`。因此事件路由、确定性策略和时序证据账本拿到的都不是业务事件。

修订内容：

- 按 timeline 展开每条 `timeEvents`，保留 `baseEventType`、`timeEventId`、tick 和 simTime；
- 从 payload 提取并规范化 source、target、fireSource、canonical target 和 location；
- compact snapshot 仅保留路由和证据判定需要的字段，full snapshot 保留原始 timeline event；
- 过滤无 payload、无动作、无依赖的空 `AbsoluteTimeOutEvent`，不再用 `event_summary` 占满最近事件窗口；
- 新增真实 timeline 结构回归，验证火源事件可以还原且空 timeout 不进入 snapshot。

该修复位于通用控制面事件适配层，不包含森林火灾动作分支；其他想定通过 EventsPageQuery 提供的事件同样会被展开。

验证结果：`gaeactor-cli` 7 个测试文件、15 项测试通过，TypeScript 构建通过；`runtime-agent` 53 个测试文件、373 项测试通过，TypeScript 构建通过。
