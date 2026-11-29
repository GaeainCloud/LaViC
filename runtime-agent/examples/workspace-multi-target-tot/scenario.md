# S02 三目标区同步联合打击

## 1. 测试目的

本想定用于验证多平台、多目标和武器资源受限条件下的同步打击闭环：

```text
ISR 发现与持续确认
  → A 区雷达压制
  → B 区机场目标打击
  → C 区指挥节点与机动 TEL 打击
  → ISR BDA
  → 必要时重打或改靶
```

外部 runtime-agent 负责规划和下发动作，LaViC 实例内 OODA 负责回波、命中去重、毁伤和
诱饵效果。发射成功不等于命中，接近目标不等于 BDA 完成。

启动时仅 `blue-isr-uav-01/02` 自动起飞；轰炸机、攻击机、加油机和机动 TEL 初速均为
0，在 runtime-agent 下发 `flyWaypoints`、统一飞行控制或 `shiftVehicleRoute` 后才运动。
挂载武器保持挂载，必须收到合法释放动作后才进入自身动力学。

## 2. 实例与资源

### 蓝方平台

| 实例 | 角色 | 初始资源 |
|---|---|---|
| `blue-bomber-01` | 北侧巡航弹发射平台 | `blue-cm-01..04` |
| `blue-bomber-02` | 北侧巡航弹发射平台 | `blue-cm-05..08` |
| `blue-strike-01` | 南侧低空突击 | `blue-pgm-01/02` |
| `blue-strike-02` | 跑道补打 | `blue-pgm-03/04` |
| `blue-strike-03` | 雷达补打、巡飞弹投送 | `blue-pgm-05/06`、`blue-loiter-01` |
| `blue-strike-04` | C 区补打、巡飞弹投送 | `blue-pgm-07/08`、`blue-loiter-02` |
| `blue-isr-uav-01` | A/B 区侦察与 BDA | SAR/EO 5 km |
| `blue-isr-uav-02` | B/C 区侦察与 BDA | SAR/EO 5 km |
| `blue-tanker-01` | 会合/返航油量门限语义 | 态势感知约 3.33 km |

### 红方目标

| 目标 | 区域 | 命中需求 | 半径 | 时间窗(s) | 终态 |
|---|---|---:|---:|---:|---|
| `red-radar-a1/a2` | A | 各 1 | 150 m | 580–620 | `disabled` |
| `red-runway-b1/b2` | B | 各 2 | 180 m | 640–680 | `disabled` |
| `red-fuel-b1/b2` | B | 各 1 | 150 m | 650–700 | `destroyed` |
| `red-c2-c1` | C | 2 | 120 m | 700–740 | `destroyed` |
| `red-tel-c1/c2` | C | 各 1 | 120 m | 发现后 180s 内 | `destroyed` |
| `red-decoy-c1/c2` | C | 各 1 | 120 m | 600–900 | `decoy_hit`，不计完成度 |

## 3. 航线

轰炸机使用北侧高空发射走廊：

```text
(121.5200,29.8200,8000,210)
(121.7200,29.7800,8500,220)
(121.9000,29.7200,8500,220)  巡航弹发射线
(121.7000,29.8500,8500,220)
(121.5200,29.8200,4000,190)
```

攻击机使用南侧低空走廊：

```text
(121.5500,29.3800,1000,190)
(121.7600,29.4000,1500,220)
(121.9300,29.4500,1200,230)
(122.0700,29.5000, 900,220)  末段攻击线
(121.8500,29.3600,2500,240)
(121.5500,29.3800,1000,180)
```

两架 ISR UAV 分别执行 12 航点闭合 8 字搜索，一架覆盖 A/B 区，另一架覆盖 B/C 区。
两辆 TEL 分别执行 5 航点闭合道路路线，速度 10–12m/s。

## 4. 动力学与动作

| 类型 | 动力学 | 允许动作 |
|---|---|---|
| 轰炸机/攻击机/加油机 | `iagnt_dynamics_refined_aircraft` | `setAircraftSpeedHeadingHeight`、`flyWaypoints` |
| ISR UAV | `iagnt_dynamics_evtol_simple` | `takeoff`、`Hover`、`Resume`、`NewHeading(s)`、`PolygonHeadings`、`ReturnPlatform` |
| 巡航弹/PGM | `iagnt_dynamics_missile_targeting` | `launchWeapon`、`changeWeaponTarget`、`selfDestroyWeapon`、回收 |
| 巡飞弹 | `iagnt_dynamics_loiter_munition` | 发射、8 字盘旋、确认攻击、取消攻击、改靶 |
| TEL | `iagnt_dynamics_vehicle_simple` | `shiftVehicleRoute` |
| 固定目标/诱饵 | `iagnt_dynamics_immobility` | 仅生命周期动作，不暴露人工毁伤动作 |

## 5. 感知与 OODA

### 感知

- UAV 探测半径 5 km（原范围的三分之一），连续两个不同 tick 才能确认目标。
- 攻击机末段目标确认半径约 1.67 km。
- 每个红方目标生成定向回波，并在 REMOVE 事件时回收相同回波 ID。
- 诱饵初始分类为 `unknown_tel_like`，不能仅凭第一次回波判定真伪。
- BDA 必须来自武器命中后的后续目标状态或 ISR 观测。

### 目标 OODA

`multiTargetHitAssessment` 执行以下规则：

1. 忽略自身事件、REMOVE 事件和命中半径外事件。
2. 只接受目标白名单中的武器 ID。
3. 同一武器 ID 最多计数一次。
4. 首次命中但未满足需求时进入 `damaged/awaiting_restrike`。
5. 达到命中需求后进入目标定义的 `disabled`、`destroyed` 或 `decoy_hit`。
6. 目标实体保留用于 BDA，不因命中立即回收。

### 任务依赖

- A 区至少一个雷达 `disabled` 后，允许 B 区武器进入末段。
- B 区至少一个跑道节点 `disabled` 后，允许 C 区指挥节点攻击。
- TEL 只有持续观测确认后才能分配巡飞弹。
- 武器被拒绝、失效、目标移动或确认诱饵时，才允许重新规划。

## 6. 完成判据

- 39 个实例全部创建且 ID 唯一。
- 18 枚武器均挂载在正确载机下。
- 两处跑道均需要两枚不同武器命中。
- 两个 TEL 至少触发一次动态位置更新；巡飞弹具备合法改靶动作。
- 两个诱饵不增加任务完成度。
- A/B/C 区按依赖关系推进。
- 发射、命中、BDA 是三个独立状态，不允许合并。
