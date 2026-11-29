# 森林防火 LaViC 想定制作文档

## 1. 文档目的

本文档描述制作“森林防火”LaViC 想定时需要包含的实例、实例内部动作、动力学、OODA 响应、感知配置、关键状态变量、父子级关系和基础校验规则。

本文档面向 LaViC 想定制作与导入，不描述 runtime-agent 的 AgentLoop 推理链路。runtime-agent 只消费该想定暴露出的世界状态、动作目录、事件和反馈。

## 2. 参考来源

- `runtime-agent/examples/workspace-forest-fire/scenario.md`
- `runtime-agent/examples/workspace-forest-fire/plans/forest-fire-suppression.md`
- `runtime-agent/examples/workspace-forest-fire/lavic-scenario/README.md`
- `runtime-agent/examples/workspace-forest-fire/lavic-scenario/forest-fire-lavic-scenario.json`
- `runtime-agent/tests/runtime/forest-fire-timeline-demo.test.ts`

## 3. 想定总体边界

森林防火想定应导入为 LaViC 装备智能体实例集合，核心目标是表达：

- 三处森林火源由巡查无人机发现，其中第三组用于感知回波回收稳定性验证。
- 五架灭火飞机从起降点附近待命。
- 每架灭火飞机挂载一枚灭火弹。
- 每处火源需要两枚不同灭火弹在 100m 半径内有效命中。
- 火源状态由 LaViC 想定内 OODA 判定推进，外部 Agent 不直接修改火源状态。

本想定推荐包含 17 个 `Instagent`：

| 类别 | 实例 | 数量 | 阵营/角色 |
|---|---|---:|---|
| 起降点 | `forest-airport-001` | 1 | NPC/中立支撑 |
| 灭火飞机 | `airtanker-01` ~ `airtanker-05` | 5 | 蓝方 |
| 巡查无人机 | `uav-observer-01` ~ `uav-observer-03` | 3 | 蓝方 |
| 火源 | `fire-source-001` ~ `fire-source-003` | 3 | 红方/目标 |
| 灭火弹 | `fire-bomb-01` ~ `fire-bomb-05` | 5 | 蓝方，挂载在对应飞机下 |

## 4. 父子级关系

灭火弹必须作为飞机子实例表达，不能作为根级自由资源。父子级关系通过 `asmParentPath` 表示：

```text
forest-airport-001
airtanker-01
  fire-bomb-01
airtanker-02
  fire-bomb-02
airtanker-03
  fire-bomb-03
airtanker-04
  fire-bomb-04
airtanker-05
  fire-bomb-05
uav-observer-01
uav-observer-02
uav-observer-03
fire-source-001
fire-source-002
fire-source-003
```

资源绑定关系：

| 父实例 | 子实例 | 默认目标 | 用途 |
|---|---|---|---|
| `airtanker-01` | `fire-bomb-01` | `fire-source-001` | 首轮打击 |
| `airtanker-02` | `fire-bomb-02` | `fire-source-001` | 首轮打击 |
| `airtanker-03` | `fire-bomb-03` | `fire-source-002` | 首轮打击 |
| `airtanker-04` | `fire-bomb-04` | `fire-source-002` | 首轮打击 |
| `airtanker-05` | `fire-bomb-05` | 预备 | 预备机/预备弹 |

起降点、无人机、火源为根级实例。

## 5. 实例定义

### 5.1 起降点 `forest-airport-001`

**定位**

德清森林防火起降点，用于表达灭火飞机归属和起降支撑，不作为外部可指挥作战单元。

**关键变量**

| 变量 | 含义 |
|---|---|
| `runtime_agent_id` | 运行时稳定标识 |
| `based_aircraft` | 所属飞机列表，包含 `airtanker-01` ~ `airtanker-05` |

**动作**

无作战动作。

**动力学**

无任务动力学。

**OODA 响应**

不承担灭火 OODA，不修改火源状态。

**感知**

不承担探测。

### 5.2 灭火飞机 `airtanker-01` ~ `airtanker-05`

**定位**

蓝方灭火平台，携带一枚灭火弹飞向火源附近，提供投弹平台。

**动力学**

| 字段 | 值 |
|---|---|
| 动力学插件 | `iagnt_dynamics_refined_aircraft` |
| 动力学关键字 | `refinedAircraftDynamics` |
| 主要模式 | `Idle`, `ManualControl`, `AutomaticNavigation` |
| 控制含义 | 精细化飞行器控制，支持速度、航向、高度统一控制 |

**动作**

| 动作 | OODA 类型 | 含义 |
|---|---|---|
| `setAircraftSpeedHeadingHeight` | `Control` | 设置速度、航向、高度 |

不再拆分为单独速度、航向、高度动作。

**关键变量**

| 变量 | 含义 |
|---|---|
| `runtime_agent_id` | 运行时稳定标识 |
| `payload_type` | 固定为 `fire_suppression_bomb` |
| `payload_count` | 初始为 `1` |
| `payload_agent_id` | 挂载灭火弹 ID |
| `home_airport_id` | 起降点 ID |
| `home_airbase_location` | 起降点位置 |
| `current_target_fire_source_id` | 当前默认目标火源 |
| `payload_status` | 弹药状态，如 `mounted` |
| `mission_phase` | 任务阶段，如 `standby` |
| `commanded_heading_deg` | 指令航向 |
| `commanded_altitude_m` | 指令高度 |
| `commanded_speed_mps` | 指令速度 |

**感知**

灭火飞机配置一条 2000 米肉眼感知域，用于接近火源后的目视发现和投弹前确认。该感知域不替代巡查无人机的大范围搜索职责；只有被分配的灭火飞机自身产生对应火源回波，才允许释放其挂载载荷。

| 字段 | 值 |
|---|---|
| 感知域名称 | `肉眼感知` |
| 范围 | `2000m` |
| 电磁类型 | 可见光，`WAVE_PTY_EMW_VISIBLELIGHT = 64` |
| 用途 | 探测，`WAVE_PTY_USAGE_DETECTION = 8` |
| 传感核心 | `sensorcluster_direct` |
| 融合单元 | `sensorfusionunit_simple_target_id_fusion` |
| 工作方式 | 被动感知，随飞机位置刷新 |

### 5.3 灭火弹 `fire-bomb-01` ~ `fire-bomb-05`

**定位**

蓝方可见子实体，挂载在对应灭火飞机下。释放后跟踪目标火源，在有效半径内触发命中效果。

**父子关系**

| 灭火弹 | 父级路径 |
|---|---|
| `fire-bomb-01` | `airtanker-01/fire-bomb-01` |
| `fire-bomb-02` | `airtanker-02/fire-bomb-02` |
| `fire-bomb-03` | `airtanker-03/fire-bomb-03` |
| `fire-bomb-04` | `airtanker-04/fire-bomb-04` |
| `fire-bomb-05` | `airtanker-05/fire-bomb-05` |

**动力学**

| 字段 | 值 |
|---|---|
| 动力学插件 | `iagnt_dynamics_missile_targeting` |
| 动力学关键字 | `MissionDynamicsDefault` |
| 动力学类型 | 弹体跟踪目标 |
| 主要模式 | `Launch`, `SelfDestroy`, `Impact`, `ChangeTargetLocation`, `MagazineTarget` |

**动作**

| 动作 | OODA 类型 | 含义 |
|---|---|---|
| `releaseFireSuppressionBomb` | `Launch` | 从载机释放灭火弹 |
| `changeFireSuppressionTarget` | `Guidance` | 调整灭火弹目标位置 |
| `markFireSuppressionHit` | `Explode` | 标记命中 |
| `selfDestroyFireSuppressionBomb` | `SelfDestroy` | 自毁 |
| `LifeSpanInvalidStopStepClearRes` | `Recycle` | 生命周期结束并回收资源 |

**关键变量**

| 变量 | 含义 |
|---|---|
| `runtime_agent_id` | 运行时稳定标识 |
| `munition_type` | 固定为 `fire_suppression_bomb` |
| `carrier_agent_id` | 载机 ID |
| `target_fire_source_id` | 指定目标火源 ID |
| `suppression_radius_m` | 有效压制半径，默认 `100` |
| `munition_status` | 弹体状态，如 `mounted` |
| `targetlocation` | 目标位置 |
| `launch_waypoint_pack` | 发射航路包 |
| `last_guidance_mode` | 最近一次制导模式 |

**OODA 响应**

灭火弹自身负责释放、导引、命中、自毁、回收。是否对火源形成有效灭火，不由外部 Agent 直接判定，而由火源 OODA 在灭火弹进入 100m 半径后计数。

### 5.4 火源 `fire-source-001` ~ `fire-source-003`

**定位**

红方固定目标，被无人机探测，被灭火弹压制。

**动力学**

| 字段 | 值 |
|---|---|
| 动力学插件 | `iagnt_dynamics_immobility` |
| 动力学关键字 | `immobilityDynamics` |
| 含义 | 固定点目标 |

**动作**

| 动作 | 含义 |
|---|---|
| `LifeSpanInvalidStopStepClearRes` | 生命周期结束 |
| `Recycle` | 回收资源 |

火源不暴露人工命中记录动作，避免外部命令直接将火源写为已熄灭。

**关键变量**

| 变量 | 含义 |
|---|---|
| `runtime_agent_id` | 运行时稳定标识 |
| `required_hits` | 需要有效命中数，默认 `2` |
| `received_hits` | 已收到有效命中数 |
| `suppression_radius_m` | 有效命中半径，默认 `100` |
| `assigned_bomb_ids` | 分配给该火源的灭火弹列表 |
| `assigned_bomb_1_id` | 第一枚指定灭火弹 |
| `assigned_bomb_2_id` | 第二枚指定灭火弹 |
| `fire_status` | 火源状态，如 `burning`, `suppressing`, `extinguished` |
| `last_hit_bomb_id` | 最近命中的灭火弹 ID |
| `hit_bomb_1_id` | 第一枚已命中灭火弹 |
| `hit_bomb_2_id` | 第二枚已命中灭火弹 |
| `hit_bomb_ids` | 已命中灭火弹列表 |

**OODA 响应**

火源执行“灭火弹命中判定”：

1. 监听/感知指定灭火弹是否进入 `suppression_radius_m=100` 的有效范围。
2. 命中必须按不同灭火弹 ID 计数，重复命中不能重复累加。
3. 第一枚有效命中后，`received_hits=1`，`fire_status=suppressing`。
4. 第二枚有效命中后，`received_hits=2`，达到 `required_hits=2`，`fire_status=extinguished`。
5. 火源熄灭后触发生命周期结束或延迟回收。

**感知**

火源不接受外部 Agent 直接指挥修改状态，只通过想定内部 OODA 感知/响应进入半径的指定灭火弹。

`fire-source-003` 保留相同的火源状态和 OODA 结构，但不预分配灭火弹，仅用于感知回波回收验证。

### 5.5 巡查无人机 `uav-observer-01` ~ `uav-observer-03`

**定位**

蓝方巡查侦察平台，负责发现火源。火源不应作为全局已知目标直接暴露给后续流程。

**动力学**

| 字段 | 值 |
|---|---|
| 动力学插件 | `iagnt_dynamics_evtol_simple` |
| 动力学关键字 | `ae200_dynamics` |
| 主要模式 | 垂直起飞、返航垂降平台、悬停、继续任务、执行航点、执行航点列、执行多边形航点、改变平台参数 |

**动作**

| 动作 | 含义 |
|---|---|
| `takeoff` | 起飞 |
| `Hover` | 悬停 |
| `Resume` | 继续任务 |
| `ReturnPlatform` | 返航 |
| `NewHeading` | 执行单航点 |
| `NewHeadings` | 执行航点列 |
| `PolygonHeadings` | 执行多边形航点 |
| `ChangePlatformParams` | 改变平台参数 |
| `AutoFlyTo` | 自动飞向指定点 |
| `AutoTakeOff` | 自动起飞 |
| `LifeSpanInvalidStopStepClearRes` | 生命周期结束 |
| `Recycle` | 回收资源 |

**感知**

| 配置 | 值 |
|---|---|
| 感知域名称 | `探测` |
| 探测半径 | `1200m` |
| 传感核心 | `sensorcluster_direct` |
| 融合单元 | `sensorfusionunit_simple_target_id_fusion` |
| 观测角色变量 | `observation_role=fire_detection` |

无人机接近火源后产生火源发现事件或目标观测，供后续任务规划/调度使用。无人机不直接发灭火命令。
三架巡查无人机分别以对应编号火源为中心执行 16 航点椭圆闭环巡逻。各椭圆长半轴约 2400 米、短半轴约 900 米，起点位于西侧长轴端点、距对应火源约 2400 米；在不修改 1200 米感知半径的前提下，每圈四次跨越感知边界。三架实例的 EVTOL 巡逻速度均配置为 `V_min=45m/s`、`V_max=65m/s`，用于保证实际转弯轨迹能够闭合。

## 6. 灭火规则

| 规则 | 要求 |
|---|---|
| 单机载弹 | 每架灭火飞机初始只携带 1 枚 `fire_suppression_bomb` |
| 单火源需求 | 每个火源需要 2 枚不同灭火弹有效命中 |
| 有效半径 | 灭火弹进入火源 100m 半径内才算有效 |
| 首轮分配 | `airtanker-01/02` 对 `fire-source-001`，`airtanker-03/04` 对 `fire-source-002` |
| 预备资源 | `airtanker-05` 和 `fire-bomb-05` 作为预备 |
| 状态推进 | 火源状态只由 LaViC 想定 OODA 根据命中结果推进 |
| 禁止路径 | 外部 Agent 不直接写火源为 `extinguished` |

## 7. Runtime-Agent 对接边界

runtime-agent 侧只应消费和生成以下语义，不应绕过想定 OODA：

- 消费无人机首次探测结果，为发现者创建 `NewHeading` 指点飞行 TaskGoal。
- 在指点飞行意图之后，只有同一 UAV 跨不同 tick 持续产生同一火源回波，才分配灭火飞机及其挂载载荷并创建接近 TaskGoal。
- 在接近 TaskGoal 之后，只有已分配灭火飞机自身产生同一火源回波，才创建投弹 TaskGoal。
- 读取火源状态、命中需求、剩余需求、目标位置。
- 读取飞机和灭火弹资源状态。
- 生成对飞机/灭火弹的动作命令。
- 等待 LaViC 引擎返回执行反馈和世界状态变化。

runtime-agent 不应直接完成以下动作：

- 直接修改 `fire_status`。
- 直接增加 `received_hits`。
- 绕过灭火弹实例，直接将火源设置为熄灭。
- 在火源不满足命中条件时伪造任务完成。
- 用接近 TaskGoal 状态、距离、UAV/其他平台回波替代已分配灭火飞机自身的投弹前感知证据。

## 8. 导入校验项

制作完成后至少检查以下项目：

| 校验项 | 通过条件 |
|---|---|
| 实例数量 | 共 17 个核心 Instagent |
| 父子级 | 5 枚灭火弹分别位于对应 `airtanker-N/fire-bomb-N` 下 |
| 阵营 | 飞机、无人机、灭火弹为蓝方；火源为红方；起降点为 NPC/中立支撑 |
| 飞机动作 | 每架飞机暴露 `setAircraftSpeedHeadingHeight` |
| 飞机动力学 | 每架飞机使用 `iagnt_dynamics_refined_aircraft` |
| 灭火弹动作 | 每枚灭火弹暴露释放、改靶、命中、自毁、回收动作 |
| 灭火弹动力学 | 每枚灭火弹使用 `iagnt_dynamics_missile_targeting` |
| 火源动力学 | 火源使用 `iagnt_dynamics_immobility` |
| 火源命中规则 | `required_hits=2`，`suppression_radius_m=100` |
| 火源动作边界 | 不暴露人工命中记录动作 |
| 灭火飞机感知 | 五架灭火飞机均配置 2000m 肉眼感知域；投弹必须等待对应飞机自身火源回波 |
| UAV 感知 | 三架 UAV 均配置 1200m 探测域 |
| UAV 动力学 | 三架 UAV 使用 `iagnt_dynamics_evtol_simple` |
| 预备资源 | 第五架飞机和第五枚灭火弹不参与首轮必选任务 |

## 9. 建议交付物

最终交付的 LaViC 想定包建议包含：

- `forest-fire-lavic-scenario.json`：LaViC 导入 JSON。
- `forest-fire-lavic-scenario.zip`：前端导入包。
- 本文档：想定制作需求与校验说明。
- 可选截图：导入后的实例树、动作面板、火源变量、UAV 感知域、灭火弹父子挂载关系。
