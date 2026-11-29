# PX4 CTBR 失控后坠毁速度建模补充说明

## 1. 背景

当前 px4ctbr 中，固定翼在零推力/失控滑翔路径下容易表现为速度稳定在 10m/s 左右。代码和配置中的直接来源是：

- `iagnt_dynamics_px4_ctbr.json` 中的 `zero_thrust_stall_glide_speed_mps = 10.0`
- `iagnt_dynamics_px4_ctbr.cpp` 中对 `zero_thrust_stall_glide_speed_mps` 的默认值回退
- `Px4CtbrSixDofModel::integrateFixedWingStallGlide()` 中对滑翔速度和下沉率的直接赋值

这个 10m/s 更适合作为“可控滑翔/温和迫降”的演示参数，不适合作为所有失控坠毁场景的最高速度或撞击速度。

本补充文档用于明确：失控后的坠毁速度应根据动力学状态演化和撞击前速度计算，不能长期固定在 10m/s。

## 2. 当前问题

### 2.1 失控滑翔速度与坠毁速度混用

当前简化逻辑可概括为：

```text
glide_speed = max(configured_glide_speed, current_horizontal_speed)
v_ned = {
  glide_speed * cos(yaw),
  glide_speed * sin(yaw),
  sink_rate
}
```

其中 `configured_glide_speed` 默认约为 10m/s。

这会导致两类现象混在一起：

1. **可恢复滑翔**：零推力后飞机仍有升力，以较低速度滑翔下降。
2. **不可控失速/尾旋/深失速坠毁**：飞机已经失去有效控制，速度应由重力、姿态、阻力和高度决定。

如果所有失控都进入同一个固定滑翔速度路径，外部看到的结果就是：失控后速度被压在 10m/s 左右，坠毁也像温和迫降。

### 2.2 10m/s 不是真实坠毁最高速度

真实失控坠毁速度至少应受以下因素影响：

- 进入失控时的初始空速；
- 失控开始高度；
- 失控持续时间；
- 机体姿态；
- 迎角 `alpha`；
- 侧滑角 `beta`；
- 升力下降程度；
- 失速阻力；
- 机体姿态带来的投影阻力；
- 是否处于 `Spin` / `DeepStall`；
- 是否还有推力；
- 风场和下洗/阵风；
- 地面/海面高度。

因此，坠毁速度应是状态积分的结果，不应是一个固定配置值。

## 3. 建模目标

### 3.1 区分可恢复滑翔和不可控坠毁

建议将失速后速度模型拆成两类：

```text
Recoverable Glide / Controlled Glide
Loss Of Control / Stall / Spin / DeepStall
```

#### Recoverable Glide

适用场景：

- 零推力；
- 姿态仍基本稳定；
- `alpha` 未严重超限；
- `qbar` 仍能提供部分控制；
- 高度足够；
- 存在恢复可能。

可接受表现：

- 使用 `glide_speed_mps = 8-15m/s` 一类的标称滑翔速度；
- 下沉率较小；
- 可以通过恢复推力或姿态进入 `Recovery`；
- 低空接地时可能是硬着陆或轻度坠毁。

#### Loss Of Control

适用场景：

- `Stall` 已持续；
- `Spin` 已触发；
- `DeepStall` 已触发；
- 控制权显著下降；
- 下沉率快速增加；
- 姿态严重异常；
- 低空无法恢复。

要求：

- 不应重置为固定 10m/s；
- 不应强制使用固定下沉率；
- 应继续进行动力学积分；
- 撞击速度应从撞地前一帧速度计算。

## 4. 状态机补充

推荐状态：

```text
Normal
  -> PreStall
  -> Stall
  -> RecoveryGlide
  -> DeepStall
  -> Spin
  -> Impact
  -> Destroyed
```

其中：

- `RecoveryGlide` 可以使用标称滑翔速度。
- `Stall` 可短暂保留部分升力，但不能固定速度。
- `Spin` 必须允许速度、角速度和下沉率继续变化。
- `DeepStall` 必须允许低前向速度 + 高下沉率。
- `Impact` 必须按撞击前速度和姿态判定。

状态含义不要混淆：

```text
Glide 是飞行状态
Impact 是撞击事件
Destroyed 是结果状态
```

## 5. 速度模型要求

### 5.1 Glide 状态速度

对于可恢复滑翔，可以保留类似参数：

```text
recoverable_glide_speed_mps = 10.0
recoverable_glide_sink_rate_mps = 1.0
```

但建议重命名或语义化：

```text
zero_thrust_recovery_glide_speed_mps
zero_thrust_recovery_glide_sink_rate_mps
```

这样可以避免误解为“失控坠毁速度”。

### 5.2 Stall / Spin / DeepStall 速度

对于不可控失速，应由力积分更新速度：

```text
velocity_next = velocity_current + acceleration * dt
acceleration = gravity + thrust + aerodynamic_force / mass
```

其中气动力至少应考虑：

- 升力下降；
- 后失速阻力增大；
- 侧滑阻力；
- 机体投影阻力；
- 尾旋下的等效阻尼。

如果第一阶段无法做完整气动，也应使用“半物理”的速度演化，而不是固定 10m/s：

```text
vertical_speed_down += gravity_effect * dt
vertical_speed_down -= drag_damping * vertical_speed_down * dt
horizontal_speed    -= stall_drag * horizontal_speed * dt
```

并允许：

- 下沉率逐渐增大；
- 水平速度可能下降，也可能因俯冲重新增大；
- 总速度随高度和姿态变化。

### 5.3 Impact 速度

撞击前应计算：

```text
horizontal_speed_mps = sqrt(v_north^2 + v_east^2)
vertical_speed_down_mps = max(0, v_down)
impact_speed_mps = sqrt(horizontal_speed_mps^2 + vertical_speed_down_mps^2)
impact_energy_j = 0.5 * mass_kg * impact_speed_mps^2
```

坠毁严重程度应基于：

- `impact_speed_mps`
- `vertical_speed_down_mps`
- `horizontal_speed_mps`
- 姿态角；
- 角速度；
- 撞击能量；
- 地形/水面/建筑物类型。

## 6. 配置建议

### 6.1 保留可控滑翔参数

```json
{
  "fixed_wing_default_initial_speed_mps": 24.0,
  "zero_thrust_recovery_glide_speed_mps": 10.0,
  "zero_thrust_recovery_glide_sink_rate_mps": 1.0
}
```

用途：可恢复滑翔，不表示坠毁速度。

### 6.2 新增失控速度参数

```json
{
  "loss_control_dynamic_speed_enabled": true,
  "loss_control_min_drag_factor": 0.02,
  "loss_control_stall_drag_factor": 0.25,
  "loss_control_spin_drag_factor": 0.12,
  "loss_control_deep_stall_drag_factor": 0.18,
  "loss_control_gravity_factor": 1.6
}
```

`loss_control_*_drag_factor` 表示进入对应失控状态后主气动阻力和失速附加阻力的保留比例。
如果继续用完整 `wing_area * cd_stall` 计算阻力，小型固定翼会被限制在 6-8m/s 量级的终端速度，不符合严重失控/尾旋/俯冲撞地预期。
动态失控状态还应给目标下坠速度设置状态强度下限，避免刚进入 `Stall` 时仍以接近 `5m/s` 的下限慢速下沉。

用途：控制失控状态下速度如何由动力学演化。

### 6.3 新增撞击判定参数

```json
{
  "impact_hard_landing_speed_mps": 8.0,
  "impact_damage_speed_mps": 16.0,
  "impact_destroyed_speed_mps": 32.0,
  "impact_vertical_destroyed_speed_mps": 18.0,
  "impact_attitude_destroyed_tilt_deg": 45.0
}
```

这些数值只是初始建议，最终应通过测试和机型标定调整。

## 7. 结果分级建议

建议将接地结果分为：

```text
SafeLanding
HardLanding
Damaged
Destroyed
```

示例规则：

```text
if impact_speed < hard_landing_speed and tilt safe:
    SafeLanding
elif impact_speed < damage_speed:
    HardLanding
elif impact_speed < destroyed_speed:
    Damaged
else:
    Destroyed
```

如果姿态严重异常，应提升严重等级：

```text
if abs(roll) > impact_attitude_destroyed_tilt_deg
   or abs(pitch) > impact_attitude_destroyed_tilt_deg:
    severity = max(severity, Destroyed)
```

## 8. 日志要求

建议输出以下字段：

| 字段 | 说明 |
| --- | --- |
| `envelope_state` | `Glide/Stall/Spin/DeepStall/Impact` |
| `loss_control_mode` | `recovery_glide`、`dynamic_stall`、`dynamic_deep_stall`、`dynamic_spin` 或 `impact` |
| `configured_glide_speed_mps` | 当前配置滑翔速度 |
| `airspeed_mps` | 空速 |
| `ground_speed_mps` | 地速 |
| `horizontal_speed_mps` | 水平速度 |
| `vertical_speed_down_mps` | 向下速度 |
| `impact_speed_mps` | 撞击总速度 |
| `impact_energy_j` | 撞击能量 |
| `roll_deg/pitch_deg/yaw_deg` | 撞击姿态 |
| `angular_rate_norm` | 撞击角速度 |
| `crash_cause` | 坠毁原因 |
| `crash_severity` | 坠毁等级 |

关键日志语义：

- `configured_glide_speed_mps` 只能解释 Glide，不应解释 Impact。
- `impact_speed_mps` 才是坠毁速度。
- `vertical_speed_down_mps` 是判断坠毁严重程度的关键指标之一。

## 9. 测试场景

### IS-01：零推力可恢复滑翔

输入：

```text
thrust_norm = 0
姿态基本稳定
高度充足
```

预期：

- 进入 `RecoveryGlide` 或等价状态；
- 速度可接近 8-15m/s；
- 下沉率较小；
- 恢复推力后可进入 `Recovery -> Normal`；
- 不应直接判定严重坠毁。

### IS-02：高空失速后动态下坠

输入：

```text
持续大 pitch_rate 或小 pitch_rate 长时间累积
进入 Stall
高度充足
```

预期：

- 不应长期固定 10m/s；
- `vertical_speed_down_mps` 随时间变化；
- `impact_speed_mps` 不应由 `glide_speed_mps` 决定；
- 释放输入后可能恢复。

### IS-03：Spin 低空坠毁

输入：

```text
高 alpha + 大 yaw/beta
低空
```

预期：

- 进入 `Spin`；
- 速度和下沉率继续演化；
- 撞地时输出 `spin_impact`；
- `impact_speed_mps`、`vertical_speed_down_mps` 明确；
- 不应固定为 10m/s。

### IS-04：DeepStall 低空坠毁

输入：

```text
高 alpha
低 qbar
控制权长期不足
低空
```

预期：

- 进入 `DeepStall`；
- 前向速度可能较低，但下沉率应继续发展；
- 撞地速度由水平速度和垂直速度合成；
- 输出 `stall_impact` 或 `deep_stall_impact`。

### IS-05：高初速进入失控

输入：

```text
较高初始速度
突然进入 Stall/Spin
```

预期：

- 失控后不应被降到 10m/s；
- 高初速应在一段时间内保留影响；
- 后续由阻力和姿态决定速度衰减或变化；
- 撞击速度应随高度和失控持续时间变化。

## 10. 验收标准

功能通过需满足：

1. `Glide` 和 `LossOfControl` 在状态上可区分。
2. `Glide` 可使用 10m/s 左右标称速度。
3. `Stall/Spin/DeepStall` 不再固定为 10m/s。
4. 低空坠毁输出真实撞击前速度。
5. `impact_speed_mps` 与 `configured_glide_speed_mps` 分离。
6. 高初速进入失控时，速度不会被瞬间重置到 10m/s。
7. 高空失控时速度随时间演化，不是常数。
8. 坠毁严重程度由撞击速度、姿态和能量共同决定。

## 11. 失败判据

以下情况应判定为不通过：

- 所有失控状态下速度都稳定在 10m/s。
- `Spin` 状态速度仍由 `glide_speed_mps` 决定。
- `DeepStall` 状态下下沉率固定且过小。
- 低空严重失控撞地没有 `impact_speed_mps`。
- 高初速失控被瞬间改写为 10m/s。
- 坠毁结果只看是否触地，不看撞击速度和姿态。

## 12. 结论

10m/s 可以保留，但它应只代表“可恢复滑翔”的标称速度，不应代表“失控坠毁”的最高速度。

推荐最终语义：

```text
RecoveryGlide:
    可以使用 glide_speed_mps ~= 10m/s

Stall / Spin / DeepStall:
    继续进行动力学积分
    速度由重力、阻力、姿态和高度决定

Impact:
    使用撞击前速度计算 impact_speed_mps 和 impact_energy_j
```

这样既保留了温和滑翔场景的稳定表现，也能让严重失控坠毁更接近真实动力学。
