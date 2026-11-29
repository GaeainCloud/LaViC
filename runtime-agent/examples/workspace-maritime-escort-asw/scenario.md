# S03 海上编队护航与反潜

## 仿真目标

本 workspace 驱动 36 个 Instagent，验证商船编队在潜艇、鱼雷、导弹艇和饱和反舰导弹
威胁下的水面/水下/航空协同。核心不是单一打击，而是编队航行、传感器融合、威胁分类、
ASW 交战、区域防空和护航结果评估组成的并行 OODA。

启动时仅 `blue-asw-uav-01/02` 自动起飞；商船、护航舰、导弹艇、潜艇和 MPA 初速均为
0，等待 runtime-agent 下发 `SailOut`、`NewHeadings`、`flyWaypoints` 等行为。航路与任务
速度仍作为计划资源保留，不会在想定启动时自动执行。

## 单位、资源与航线

- 三艘商船沿主航路从 `(121.65,29.15)` 经 `(122.05,29.26)` 航向
  `(122.45,29.36)`，依次通过 start/mid/end 三个 gate。
- `blue-ddg-01/02` 分居编队两侧，各挂 2 枚 ASROC 与 2 枚 SAM；`blue-ffg-01`
  保持近程声呐屏障。
- `blue-asw-uav-01/02` 在编队前方两侧执行 300 m 高度矩形搜索并定点 Hover 吊放声呐；
  `blue-mpa-01` 在 2.2–2.5 km 高度执行大范围闭合巡逻。
- `red-sub-01/02` 在 -60 至 -80 m 深度沿编队南北侧伏击，各挂 2 枚鱼雷。
- `red-fac-01/02` 从东北方向接近，各挂 4 枚反舰导弹。

## 动力学、感知和动作

| 对象 | 动力学/感知 | 可用动作 |
|---|---|---|
| 商船、DDG、FFG、导弹艇 | simple ship；水面雷达，护航舰兼具舰壳声呐 | `SailOut`、`NewHeadings`、`Anchor`、`Resume` |
| 潜艇 | simple submarine；机械声波声呐，负高度航路 | `SailOut`、`NewHeadings`、`Hover`、`Resume` |
| 反潜 UAV | EVTOL；吊放声呐仅 Hover 有效 | `takeoff`、`Hover`、`Resume`、`NewHeading(s)`、`ReturnPlatform` |
| MPA | refined aircraft；海面搜索雷达 | `setAircraftSpeedHeadingHeight`、`flyWaypoints` |
| ASROC/SAM/ASM/鱼雷 | missile targeting；水面或水下目标绑定 | `launchWeapon`、`changeWeaponTarget`、`selfDestroyWeapon` |

声呐媒体使用机械声波属性，雷达媒体使用微波属性，二者不能跨域替代。所有作战平台运行
`multiTargetHitAssessment`，按白名单武器和唯一武器 ID 推进毁伤。

## Runtime OODA

1. `maritime-track-fusion` 维护水面、空中和水下三类航迹及各自置信度。
2. 护航指挥员保持商船队形和 gate 进度，根据反舰导弹航迹分配 SAM 和机动规避。
3. ASW 协调员安排 UAV Hover 点、MPA 搜索扇区和 ASROC 交战，不用单 tick 接触发射。
4. 红方威胁指挥员以本方真实航迹组织潜艇鱼雷伏击与导弹艇齐射。
5. reviewer 审查传感器域、Hover 条件、武器/目标类型匹配、阵营权限和重复发射。

## 完成判据

- 三艘商船保持存活并按顺序通过三个 gate，至少两艘完成 `gate-end`。
- 至少一艘潜艇由有效声呐连续确认后受到合法 ASW 交战。
- 蓝方至少拦截一枚 confirmed 反舰导弹；红方至少形成一次合法协同攻击。
- 不出现雷达确认潜艇、非悬停吊放声呐确认或同一武器重复发射。
