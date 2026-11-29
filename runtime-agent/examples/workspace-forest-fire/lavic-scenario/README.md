# LaViC Forest Fire Scenario

本目录提供对应 `workspace-forest-fire` 的 LaViC 想定导入包。当前包参考本地已有
`想定_森林灭火（德清）_副本（2）` 生成，并尽量复用了该想定里的运-5灭火飞机、
森林火源、大疆无人机模型和图标素材。灭火弹没有德清专用素材，当前复用库内弹体模型，
并在变量中保留 `fire_suppression_bomb` 语义。

- `forest-fire-lavic-scenario.json`: LaViC `ExportSimulation[]` 源数据。
- `forest-fire-lavic-scenario.zip`: 前端“导入想定”可上传的 ZIP，包含上述 JSON 和
  `assets/` 下的德清参考素材。

上传 ZIP 时请保留文件名 `forest-fire-lavic-scenario.zip`。LaViC 后端导入模型文件时
会按 ZIP 文件名解析相对素材路径，重命名 ZIP 可能导致模型文件找不到。

想定内容：

- 1 个德清森林防火起降点：`forest-airport-001`
- 5 架运-5灭火飞机：`airtanker-01` 到 `airtanker-05`
- 3 架大疆巡查无人机：`uav-observer-01`、`uav-observer-02`、`uav-observer-03`
- 3 处德清森林火源：`fire-source-001`、`fire-source-002`、`fire-source-003`
- 5 枚灭火弹：`fire-bomb-01` 到 `fire-bomb-05`
- 每架防火飞机携带 1 枚 `fire_suppression_bomb`
- 每处火源需要 2 枚灭火弹
- 投放半径约束为 100 米
- 阵营设置：灭火飞机、巡查无人机和灭火弹属于蓝方，火源属于红方
- 起降点、火源、灭火弹、无人机和灭火飞机均按装备智能体 `Instagent` 导入，
  不使用场景智能体 `Scene`

动力学和动作：

- 运-5灭火飞机使用 `iagnt_dynamics_refined_aircraft` 精细化飞行器控制，
  动力学关键字为 `refinedAircraftDynamics`
- 运-5灭火飞机动作仅保留 `setAircraftSpeedHeadingHeight`
- `setAircraftSpeedHeadingHeight` 是速度、航向、高度的统一控制动作；
  该动作及其参数已打开界面访问标志，想定包内不再暴露其他灭火飞机动作，
  也不再暴露拆分的单独速度、航向或高度控制动作
- 运-5灭火飞机配置 2000 米肉眼感知域，使用可见光探测类型和
  `sensorcluster_direct` 传感核心；只有对应飞机自身产生同一火源回波后才允许投弹
- runtime-agent 流程为：UAV 首次发现后创建指点飞行任务；同一 UAV 跨 tick 持续回波后分配灭火飞机；已分配飞机自身感知到火源后才释放其挂载灭火弹
- 巡查无人机探测域半径为 1200 米，用于避免启动后直接获得大范围火源态势
- 三架巡查无人机分别以对应编号火源为中心执行 16 航点椭圆闭环巡逻；长半轴约
  2400 米、短半轴约 900 米，起点距火源约 2400 米，每圈四次跨越 1200 米感知边界
- 三架巡查无人机均使用 `45-65m/s` 巡逻速度，以保证动力学实际轨迹闭合
- `fire-source-003` 不占用前两处火源的灭火弹分配，避免回收验证干扰既有灭火流程
- 巡查无人机模板中的旧火情处理 doctrine 已清空，避免自动触发已移除的灭火飞机动作
- 灭火弹使用 `iagnt_dynamics_missile_targeting`，动力学关键字为
  `MissionDynamicsDefault`
- 灭火弹动作包括 `releaseFireSuppressionBomb`、
  `changeFireSuppressionTarget`、`markFireSuppressionHit`、
  `selfDestroyFireSuppressionBomb`、`LifeSpanInvalidStopStepClearRes`
- 火源作为装备智能体 `Instagent` 导入，并使用 `iagnt_dynamics_immobility`
  不动点动力学锁定坐标，避免启动后被默认动力学或路径循环带到零点
- 三处火源模板均配置 `huoyuanhuibo` 回波场域（`frqusage=1`），生成回波 OODA
  使用 `smd_create` 返回的动态回波 ID 完成定向，并在探测 REMOVE 时回收同一回波
- 火源通过 OODA `灭火弹命中判定` 自动记录有效命中。指定灭火弹进入
  `suppression_radius_m=100` 米半径后按弹 ID 去重计数：第一次命中后
  `received_hits=1`、`fire_status=suppressing`；第二次命中达到
  `required_hits=2` 后 `fire_status=extinguished`，并延迟触发火源回收
- 火源不再暴露手动命中记录动作，避免和 OODA 自动判定形成干扰

LaViC 后端导入会重新生成 `agentId`、`agentKey`、`patternSig`、`simulationSig` 等数据库主键。为了和 runtime-agent 工作区保持可追踪，本包在 `agentInstId`、`entitySignature` 和 `runtime_agent_id` 变量中保留了稳定 ID。

当前导入格式只在 `agents` 模板中保存 `fldmds` 感知配置；`agentInstances` 通过
`agentKey` 引用模板，不重复携带旧版 `fldmds`/`agentNote` 字段，以兼容当前
`AgentInstance` DTO。该约束同时适用于无人机探测域和火源 `huoyuanhuibo` 回波域，
清理实例冗余字段时不能删除 `agents[].fldmds`。
