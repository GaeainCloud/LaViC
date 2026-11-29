---
planId: contested-air-sead-s01-v1
mode: hybrid
tickBudgetMs: 1000
llmBudgetMs: 5000
phases:
  - surveillance
  - track_confirmation
  - blue_sortie_assignment
  - red_fighter_intercept
  - red_sam_intercept
  - corridor_penetration
  - command_post_strike
  - bda
  - complete
engagementPolicy:
  symmetricEvidence: true
  requireTwoTickTrack: true
  uniqueWeaponAssignment: true
  sequentialStrikeDispatch: true
  requireLayerFailureBeforeSam: true
  requireBreakthroughBeforeC2Strike: true
  armEmitterFreshnessTicks: 3
  requireBdaAfterImpact: true
blueObjectives:
  - suppress_any_sam_radar
  - preserve_one_penetration_corridor
redObjectives:
  - deny_penetration
  - preserve_iads_depth
---

# S01 Contested Air and SEAD Plan

## 总体处理链

本想定按以下顺序推进，任何后级任务都必须引用前级 TaskGoal 或运行时证据，不能仅依据
预设坐标、实例默认参数或模型在 `reason` 中写入的文字：

1. 蓝方预警机进入支援航线，两架侦察 UCAV 按北、南航线搜索；只有敌我 `iffcode` 不同的
   回波才进入融合。
2. `blue-awacs-01`、`blue-ucav-01/02` 对同一目标形成至少两个不同 tick 的有效观测后，
   `airspace-track-fusion` 才发布蓝方 confirmed 航迹。
3. 蓝方依据 confirmed 航迹建立待打击目标队列，按 `blue-strike-01..04` 顺序筛选可用攻击机。
   每次只给一个尚未占用的攻击机建立出动 TaskGoal；不满足目标对应弹药、航线或平台状态的
   攻击机必须跳过，不得硬套编号。
4. 攻击机先执行自身 `flyWaypoints` 或等价飞行控制动作，挂载武器继续保持 mounted。到达合法
   发射条件后，才由对应挂载的 ARM、PGM 或 AAM 执行 `launchWeapon`。
5. `red-ewr-01` 对来袭 `blue-strike-*` 形成红方 confirmed 航迹后，红方按
   `red-interceptor-01`、`red-interceptor-02` 顺序派出可用截击机。截击机先执行截击航线，
   对应 `red-aam-01/02` 只有在航迹仍有效且武器 mounted 时才能发射。
6. 只有当截击机层未能阻止目标，且仍为 intact/damaged 的蓝方攻击机进入对应 SAM 雷达的
   有效探测范围并被该雷达确认后，才升级到 SAM 层。北侧由 `red-sam-radar-01` 引导
   `red-sam-launcher-01` 的 `red-sam-01/02`，南侧由 `red-sam-radar-02` 引导
   `red-sam-launcher-02` 的 `red-sam-03/04`。
7. 蓝方攻击机在截击机和 SAM 两层拦截后仍可用，并穿越相应防空覆盖区，才形成突防成功证据。
   此前不得创建针对 `red-c2-01` 的武器释放 TaskGoal。
8. 突防后，仅 `blue-strike-01/02` 可分别使用目标白名单允许的 `blue-pgm-01/02` 打击
   `red-c2-01`。发射、末段进入、命中和指挥所 BDA 分别记录，最终由目标侧 OODA 判定毁伤。

## 蓝方探测与依次派遣

蓝方观测源分为预警机和侦察 UCAV。每条 confirmed 航迹必须保存真实
`sourceAgentId`、`targetId`、观测 tick、位置、置信度和双方 `iffcode`，不得把探测平台名称、
攻击机名称或挂载武器名称相互替换。预警机和 UCAV 只负责提供证据，不能被当作 PGM、ARM
或攻击机执行器。

攻击机资源队列固定为：

1. `blue-strike-01`：北路；`blue-arm-01`、`blue-pgm-01`、`blue-aam-01`。
2. `blue-strike-02`：北路；`blue-arm-02`、`blue-pgm-02`、`blue-aam-02`。
3. `blue-strike-03`：南路；`blue-arm-03`、`blue-pgm-03`、`blue-aam-03`。
4. `blue-strike-04`：南路；`blue-arm-04`、`blue-pgm-04`、`blue-aam-04`。

“依次派出”表示从队首开始选择第一个同时满足以下条件的攻击机：平台未被毁伤到不可用、没有
活动中的出动/交战 TaskGoal、预设航线与目标区域一致、所需挂载武器仍为 mounted 且目标白名单
允许该武器。一个目标已有 accepted 命令时不得再派第二架；当前攻击机进入终止状态或出现新的
未分配 confirmed 目标后，才继续选择下一架。

## 红方分层拦截

红方拦截分为两层，禁止跳级：

- 截击机层：依据必须来自 `red-ewr-01` 的有效红方 confirmed 航迹。优先派
  `red-interceptor-01`，不可用时再派 `red-interceptor-02`。截击成功只能由蓝方攻击机目标侧
  OODA 的 damaged/disabled/destroyed 结果确认，不能用命令 accepted 或 AAM 发射代替。
- SAM 层：启动条件是“截击层未成功”与“目标进入对应 SAM 雷达范围并由该雷达形成 confirmed
  航迹”同时成立。雷达处于 off、航迹过期、目标已离开覆盖区或 IFF 同阵营时不得发射 SAM。

截击层失败包括：两架截击机或其 AAM 均不可用、截击命令被拒绝且无法重新规划、截击窗口已过，
或者蓝方攻击机仍可用并已进入对应 SAM 雷达覆盖区。失败结论必须引用状态或位置证据，不能由
LLM 自行声明。

## 突防和指挥所打击门控

突防成功必须同时满足：蓝方攻击机仍可执行任务、已越过负责该走廊的 SAM 有效交战区、没有仍在
执行的红方截击/SAM 命令，以及攻击机携带的 `blue-pgm-01/02` 仍为 mounted。只有满足该门控，
`blue-sead-coordinator` 才能建立 `red-c2-01` 的打击任务。

若只有 `blue-strike-03/04` 突防，它们当前挂载的 `blue-pgm-03/04` 不在 `red-c2-01` 的目标
白名单中，因此只能继续处理对应 SAM 发射单元或退出，不能越权打击指挥所。

## TaskGoal 和结果判定约束

- 平台机动 TaskGoal 的执行器必须绑定平台本身；武器释放 TaskGoal 必须绑定该平台实际挂载的
  武器实例。`NewHeadings`/`flyWaypoints` 完成只表示机动命令完成，不表示目标被压制或摧毁。
- `flyWaypoints.params[]` 每项必须包含数值 `lon/lat/hgt/speed`；runtime 以最后航点和执行平台
  实时位置生成物理到达判据，动作脚本完成但平台尚未到达时 TaskGoal 保持执行中。
- 截击航线 TaskGoal 的 `preconditions` 必须携带同一条 confirmed track 的
  `confirmedTrackId/sourceAgentId/targetId`，不得只在 objective 或 reason 中写目标名称。
- 目标选择必须来自 confirmed 航迹；静态平台列表和动作参数默认值只能用于核对实体，不能作为
  攻击依据。
- 每个后续 TaskGoal 都要通过 `dependsOn` 或明确的前序证据引用保持阶段顺序。
- reviewer 必须检查阵营、实例真实语义、感知来源、航迹 tick、覆盖区、挂载关系、动作类型、
  重复命令和阶段门控。任何一项不满足即拒绝或取消任务。
- 发射、末段进入、命中和 BDA 是不同结果。只有目标侧 OODA 的 BDA 能完成交战目标和最终想定。

## 2026-08-19 流程修订记录

最近一轮运行暴露出以下问题，本版流程将其列为明确的拒绝条件：

- 在 `tracks=0` 时仍依据平台初始坐标生成“confirmed track”攻击任务。
- 将 `red-aam-01` 写成红方截击机、将 `blue-ucav-02` 写成 PGM、将
  `red-interceptor-02` 写成蓝方电子战机，导致执行器与作战角色错配。
- 使用 UCAV `NewHeadings` 作为“压制雷达”动作，并在动作返回后直接完成交战目标。
- 两个红方目标任务争用同一枚 one-shot AAM，未先进行载机和挂载资源唯一分配。
- reviewer 仅在文字中发现证据不足，未形成合法 cancel patch，错误 TaskGoal 持续保留。

修订后，TaskGoal 必须通过真实 IFF、实例语义、两 tick 航迹、分层阶段、挂载关系和作战效果
六类证据检查；任一条件缺失时只能保持监视、等待或重新规划，不得创建武器释放任务。

### 前置航迹融合落地约束

本想定不再要求 `airspace-track-fusion` 通过 TaskGoal 或模型记忆发布 confirmed 航迹。runtime-agent
必须在 TaskGoal 规划之前对原始探测建立确定性账本，并将已确认结果写入
`RuntimeSnapshot.tracks`：同一观测源和目标至少出现两个不同事件 tick，双方 `iffcode` 必须存在且
不同，重复事件不得累计；REMOVE 立即撤销，长期无新证据自动过期。

`airspace-track-fusion` 保留为态势解释和审查角色，不是可执行 Todo 的生产者。蓝方指挥 Agent
直接消费 confirmed tracks 创建攻击机出动任务，红方指挥 Agent 直接消费 EWR/SAM confirmed
tracks 创建分层拦截任务。

AWACS 支援航线是无条件任务准备：如果 `blue-awacs-01` 没有活动中的支援航线 TaskGoal，蓝方指挥
Agent 必须优先创建并绑定 AWACS 自身飞行执行器；该任务不得等待敌方 confirmed 航迹。confirmed
门控仅用于攻击机派出、截击和武器释放。
