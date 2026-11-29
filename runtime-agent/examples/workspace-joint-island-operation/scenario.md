# S04 岛岸登陆与纵深协同

## 仿真目标

本 workspace 驱动 41 个 Instagent，验证 C2、海上火力、CAS/SEAD、UAV ISR、登陆舰、
AAV 和区域占领 OODA 之间的多阶段依赖。行动从海上等待、岸防塑造、开门、子车辆部署，
推进到滩头、ALPHA、BRAVO 连续控制，任一前提失效均可触发回退。

启动时仅 `blue-uav-01/02` 自动起飞；舰艇、CAS、AAV、红方装甲和全部武器初速为 0。
runtime-agent 必须按阶段门控显式下发航行、飞行、父子卸载、地面机动和武器释放动作。

## 单位、资源与航线

- 蓝方海上编组：`blue-c2-ship-01`、`blue-lst-01/02`、`blue-escort-01/02`。
- 航空兵力：`blue-uav-01/02`、`blue-cas-01/02`；CAS 共挂 2 ARM 和 4 PGM，
  护航舰各挂 1 NSM。
- 地面兵力：`blue-aav-01..06`，前三辆属于 LST-01，后三辆属于 LST-02。
- 红方：岸防雷达、2 个岸舰导弹阵地、2 个火炮阵地、4 个装甲单位、3 个据点和 1 个 C2。
- 登陆舰路线：`(121.50,29.28)` → `(121.65,29.29)` → 等待线
  `(121.78,29.30)` → `(121.88,29.31)` → 滩头 `(121.91,29.315)`。
- CAS 航线从 `(121.60,29.50,5km)` 经 `(121.78,29.42,4.5km)`、
  `(121.90,29.35,3.5km)` 到 `(122.00,29.30,2.5km)` 后脱离。
- AAV 北/南两路由滩头向 `obj-alpha`、`obj-bravo` 推进；红方装甲具有相向反击路线。

## 动力学、感知和动作

| 对象 | 动力学/感知 | 可用动作 |
|---|---|---|
| C2/LST/护航舰 | simple ship；海面雷达与编队态势 | `SailOut`、`NewHeadings`、`Anchor`、`Resume` |
| CAS | refined aircraft；目标区末段感知 | `setAircraftSpeedHeadingHeight`、`flyWaypoints` |
| UAV | EVTOL；岸线/纵深 ISR | `takeoff`、`Hover`、`Resume`、`NewHeading(s)`、`ReturnPlatform` |
| AAV/红方装甲 | simple vehicle；道路航路 | `deployChildVehicle`、`shiftVehicleRoute` 或生命周期动作 |
| ARM/PGM/NSM/岸舰导弹 | missile targeting | `launchWeapon`、`changeWeaponTarget`、`selfDestroyWeapon` |
| 区域实例 | immobility；进入/离开/REMOVE 事件 | 无人工动作，运行 `occupationAssessment` |

地面目标和平台通过 `multiTargetHitAssessment` 按白名单武器去重。区域 OODA 独立维护
友军存在、敌军存在、连续保持 tick 和 `zone_status`，不能由外部命令直接置为 secured。

## Runtime OODA

1. 区域评估员汇总 UAV/平台回波、目标毁伤和区域进入/离开事件，生成门控证据。
2. 联合指挥员确定塑造、登陆和纵深阶段，不直接操作单枚武器或占领变量。
3. 火力协调员唯一分配 ARM/PGM/NSM，并在友军进入 no-fire zone 前完成合法塑造。
4. 登陆指挥员在门控开放后推进 LST、执行父子部署并组织 AAV 两路机动。
5. reviewer 审查阶段前提、父子关系、禁火区、动作目录、武器状态和回退条件。

## 完成判据

- 岸防雷达和至少一个岸舰导弹阵地经目标 OODA 判定失能后才越过等待线。
- 六辆 AAV 均从正确母舰部署，至少四辆存活进入后续目标区。
- `zone-beach` 连续保持 10 tick，`obj-alpha/bravo` 各连续保持 60 tick 并进入 secured。
- 不出现 no-fire zone 内武器释放、跨母舰部署、直接写占领状态或重复武器分配。
