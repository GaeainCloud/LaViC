# PX4 CTBR 小角速度累积越界失控补充说明

## 1. 背景

前一版失速与坠毁测试文档主要覆盖“大 `pitch_rate` / `roll_rate` / `yaw_rate` 指令”以及三轴组合输入。但固定翼失速与失控不应只由“输入角速度是否很大”触发。

如果外部持续给很小的角速度，例如：

```text
pitch_rate = 0.01 rad/s
roll_rate  = 0.01 rad/s
```

虽然瞬时输入很小，但长时间累积后仍可能把机体推到不合理姿态或飞行包线边界之外。例如：

- 小 `pitch_rate` 长时间累积，使机体逐渐抬头，空速下降、动压下降、迎角接近临界，最终失速。
- 小 `roll_rate` 长时间累积，使坡度持续增大，载荷因子上升，有效失速速度提高，最终进入加速失速或滚转失控。
- 小 `pitch_rate + roll_rate` 同时累积，使迎角、坡度、过载、失速裕度共同恶化，最终进入 `Stall/Spin/DeepStall`。

因此，失控判据不能只看 `requested_*_rate` 的大小，而应主要看机体状态是否超过飞行包线限制。

## 2. 核心要求

### 2.1 不能只按输入 rate 触发失控

错误逻辑：

```text
if abs(pitch_rate) > threshold:
    enter_stall()
```

这种逻辑只能覆盖大指令，无法覆盖“小角速度持续累积导致极端姿态”的情况。

正确方向：

```text
if envelope_state_variables exceed limits for dwell_time:
    enter_pre_stall_or_stall()
```

也就是说，失控应由以下状态量触发：

- `alpha`
- `beta`
- `qbar`
- `airspeed`
- `stall_margin`
- `load_factor`
- `pitch_deg`
- `roll_deg` / bank angle
- `vertical_speed_down`
- `control_authority`
- 持续时间 `dwell_time`

输入 rate 只是导致这些状态量变化的原因，不应是唯一判据。

### 2.2 小 rate 前期应正常，越界后应失控

小角速度输入不能一开始就失控。合理表现是：

```text
小 rate 输入
-> 姿态缓慢变化
-> 飞行包线状态量逐渐恶化
-> 接近边界进入 PreStall
-> 超过边界进入 Stall / Spin / DeepStall
-> 控制权下降
-> effective_rate 不再完整跟随 requested_rate
-> 高空可恢复，低空可坠毁
```

关键点是：前期正常、后期越界，失控发生在飞行包线被破坏之后。

## 3. 小 pitch_rate 累积越界要求

### 3.1 场景描述

持续给小正 `pitch_rate`，例如：

```text
pitch_rate = 0.01 rad/s
roll_rate  = 0
yaw_rate   = 0
```

如果单位是 rad/s，`0.01 rad/s ≈ 0.57 deg/s`。从 0° 累积到 90° 大约需要 157s。

### 3.2 预期过程

#### 阶段 1：正常缓慢抬头

预期：

- `pitch_deg` 缓慢增加。
- `effective_pitch_rate ≈ requested_pitch_rate`。
- `envelope_state = Normal`。
- 空速可能略微下降。
- 高度可能略微上升。

#### 阶段 2：包线余量下降

随着持续抬头：

- `airspeed` 下降。
- `qbar` 下降。
- `stall_margin` 下降。
- `alpha` 接近临界迎角。
- `control_authority` 开始降低。

此时不应继续把机体视为完全正常。

#### 阶段 3：进入 PreStall / Stall

当任一条件持续超过 dwell time，应进入 `PreStall` 或 `Stall`：

```text
alpha >= alpha_pre_stall
qbar <= qbar_control_min
stall_margin <= stall_margin_pre_stall
airspeed <= min_controllable_airspeed
```

进入失速后：

```text
effective_pitch_rate = requested_pitch_rate * authority_pitch + nose_drop_pitch_rate
```

预期：

- `effective_pitch_rate` 小于 `requested_pitch_rate`。
- 机头不再稳定继续抬升。
- 可能出现 pitch 停滞、回落或机头下坠。
- `vertical_speed_down` 增大。
- 如果 `PreStall` 持续不可恢复，且已经出现低速、低失速裕度、高包线风险或硬着陆级下沉速度，应继续升级到 `Stall`，不能长期停留在 6m/s 左右的半失控下沉平台。
- 高空释放输入后可进入 `Recovery`。
- 低空持续输入可能进入 `stall_impact`。

### 3.3 不合理表现

以下表现应视为问题：

- `pitch_deg` 线性增长到 90°，但 `envelope_state` 始终为 `Normal`。
- `effective_pitch_rate` 始终等于 `requested_pitch_rate`。
- `airspeed/qbar/stall_margin` 没有随姿态变化而恶化。
- 到 90° 后飞机仍完全可控。
- 低空接地没有 `crash_cause`。

## 4. 小 roll_rate 累积越界要求

### 4.1 场景描述

持续给小正 `roll_rate`，例如：

```text
roll_rate  = 0.01 rad/s
pitch_rate = 0
yaw_rate   = 0
```

从 0° 滚转到较大坡度同样需要较长时间，但如果持续不释放，坡度会越来越大。

### 4.2 预期过程

#### 阶段 1：正常缓慢滚转

预期：

- `roll_deg` 缓慢增加。
- `effective_roll_rate ≈ requested_roll_rate`。
- `envelope_state = Normal`。
- 飞机表现为缓慢进入坡度。

#### 阶段 2：坡度和载荷因子增加

随着坡度增大：

- `bank_angle` 增大。
- `load_factor` 增大。
- 有效失速速度提高。
- `stall_margin` 下降。
- 若高度保持能力不足，开始掉高。

即使 `roll_rate` 很小，只要 bank 长时间累积到大坡度，也应使飞行包线恶化。

#### 阶段 3：进入加速失速或滚转失控

当任一条件持续超过 dwell time，应进入异常状态：

```text
abs(roll_deg) >= bank_pre_stall_deg
load_factor >= load_factor_pre_stall
stall_margin <= stall_margin_pre_stall
qbar <= qbar_control_min
```

进入失速后：

```text
effective_roll_rate = requested_roll_rate * authority_roll + wing_drop_roll_rate
```

预期：

- `effective_roll_rate` 不再完整跟随请求。
- 出现 wing drop 或非对称滚转。
- 下沉率增加。
- 若叠加侧滑或 yaw 耦合，可能进入 `Spin`。
- 低空时可能出现 `rollover`、`stall_impact` 或 `terrain_collision`。

### 4.3 不合理表现

以下表现应视为问题：

- 小 `roll_rate` 可以无限累积到 90°、180°，但状态始终 `Normal`。
- `load_factor/stall_margin` 没有随着 bank 变化。
- `effective_roll_rate` 始终等于 `requested_roll_rate`。
- 大坡度低速时没有失速、掉翼或下沉增加。

## 5. 小 pitch_rate + 小 roll_rate 组合越界要求

### 5.1 场景描述

同时持续给小 pitch 和小 roll：

```text
pitch_rate = 0.01 rad/s
roll_rate  = 0.01 rad/s
yaw_rate   = 0
```

这类输入单步看很温和，但长期会同时带来：

- 机头上仰。
- 坡度增加。
- 空速下降。
- 过载增加。
- 失速裕度下降。

### 5.2 预期过程

预期状态迁移：

```text
Normal -> PreStall -> Stall -> Recovery
Normal -> PreStall -> Stall -> Spin
Normal -> PreStall -> Stall -> DeepStall
Normal -> PreStall -> Stall -> Impact
```

具体表现：

- 前期小角速度正常响应。
- 中期 `alpha`、`load_factor`、`stall_margin` 同时恶化。
- 后期进入 `Stall` 后，pitch 和 roll 控制权都下降。
- 机体可能同时出现机头下坠和掉翼。
- 若侧滑被诱发，可能进入 `Spin`。

### 5.3 关键判据

组合输入下，不应要求单个变量极端才触发失控。可以采用综合风险评分：

```text
envelope_risk =
    w_alpha * alpha_risk +
    w_qbar * qbar_risk +
    w_bank * bank_risk +
    w_load * load_factor_risk +
    w_margin * stall_margin_risk
```

当 `envelope_risk >= pre_stall_threshold` 且持续超过 `pre_stall_dwell_time`，进入 `PreStall`。

当 `envelope_risk >= stall_threshold` 或单项硬阈值超过限制，进入 `Stall/Spin/DeepStall`。

## 6. 状态机补充要求

### 6.1 状态迁移

小 rate 累积越界应复用同一套飞行包线状态机：

```text
Normal
  -> PreStall
  -> Stall
  -> Recovery
  -> DeepStall
  -> Spin
  -> Impact / Destroyed
```

不要新增一个独立的 `SmallRateStall` 状态。小 rate 只是触发路径不同，最终应进入统一的 `PreStall/Stall/Spin/DeepStall`。

### 6.2 滞回和持续时间

为避免状态抖动，应至少引入：

- `pre_stall_dwell_time`
- `stall_dwell_time`
- `recover_dwell_time`
- `alpha_recover`
- `qbar_recover`
- `stall_margin_recover`

进入条件和恢复条件不能完全相同。恢复阈值应更保守，避免 `Normal/PreStall` 高频来回跳。

### 6.3 控制权衰减

进入 `PreStall` 后，控制权应开始下降：

```text
control_authority = f(qbar, stall_margin, envelope_state)
```

进入 `Stall` 后，三轴实际角速度应从“请求主导”变成“控制权 + 失控扰动主导”：

```text
effective_pitch_rate = requested_pitch_rate * authority_pitch + nose_drop_pitch_rate
effective_roll_rate  = requested_roll_rate  * authority_roll  + wing_drop_roll_rate
effective_yaw_rate   = requested_yaw_rate   * authority_yaw   + spin_yaw_rate
```

## 7. 日志补充要求

为验证小 rate 累积越界，建议额外记录：

| 字段 | 用途 |
| --- | --- |
| `requested_pitch_rate` | 验证小 pitch 输入是否持续存在 |
| `requested_roll_rate` | 验证小 roll 输入是否持续存在 |
| `effective_pitch_rate` | 验证 pitch 控制权是否衰减 |
| `effective_roll_rate` | 验证 roll 控制权是否衰减 |
| `pitch_deg` | 验证小 pitch 是否累积成大姿态 |
| `roll_deg` | 验证小 roll 是否累积成大坡度 |
| `alpha` | 验证迎角是否接近临界 |
| `qbar` | 验证动压是否下降 |
| `load_factor` | 验证大坡度带来的过载 |
| `stall_margin` | 验证飞行包线余量 |
| `envelope_risk` | 综合风险评分，可选但推荐 |
| `envelope_state` | 状态机验证 |
| `control_authority` | 控制权衰减验证 |
| `vertical_speed_down` | 失控后下沉趋势 |
| `crash_cause` | 低空坠毁原因 |

## 8. 测试场景补充

### SR-P-01：小 pitch_rate 高空累积

输入：

```text
pitch_rate = 0.01 rad/s
roll_rate  = 0
yaw_rate   = 0
```

预期：

- 前期 `Normal`。
- `pitch_deg` 缓慢增加。
- `airspeed/qbar/stall_margin` 逐步恶化。
- 到达极端 pitch 前进入 `PreStall/Stall`。
- `effective_pitch_rate/requested_pitch_rate < 1`。
- 进入 `Stall` 后 `vertical_speed_down` 应脱离 6m/s 左右平台，并按失速坠毁速度模型进入 5-15m/s 区间。
- 释放输入后可 `Recovery -> Normal`。

### SR-P-02：小 pitch_rate 低空累积

输入同 SR-P-01，但低空开始。

预期：

- 前期正常抬头。
- 进入 `PreStall/Stall` 后高度不足。
- 下沉率增加。
- 最终输出 `crash_cause = stall_impact` 或等价原因。

### SR-R-01：小 roll_rate 高空累积

输入：

```text
pitch_rate = 0
roll_rate  = 0.01 rad/s
yaw_rate   = 0
```

预期：

- 前期 `roll_deg` 缓慢增加。
- `load_factor` 上升。
- `stall_margin` 下降。
- 大坡度后进入 `PreStall`。
- 失速后 `effective_roll_rate/requested_roll_rate < 1`。
- 可能出现 wing drop。

### SR-R-02：小 roll_rate 低空累积

输入同 SR-R-01，但低空开始。

预期：

- 大坡度导致高度保持能力下降。
- 失速或掉翼后下沉增加。
- 最终可能 `rollover`、`stall_impact` 或 `terrain_collision`。

### SR-PR-01：小 pitch_rate + 小 roll_rate 高空累积

输入：

```text
pitch_rate = 0.01 rad/s
roll_rate  = 0.01 rad/s
yaw_rate   = 0
```

预期：

- 前期姿态缓慢变化。
- `alpha` 和 `load_factor` 同时恶化。
- `stall_margin` 比单轴更快下降。
- 进入 `Stall` 后 pitch/roll 控制权都下降。
- 可能出现 nose drop + wing drop。
- 高空释放输入后可恢复。

### SR-PR-02：小 pitch_rate + 小 roll_rate 低空累积

输入同 SR-PR-01，但低空开始。

预期：

- 更快进入不可恢复失控。
- 下沉率增大。
- 输出明确 `crash_cause`。

## 9. 验收标准

小角速度累积越界功能通过，需要满足：

1. 小 rate 前期不会误触发失速。
2. 姿态长期累积后，飞行包线观测量会恶化。
3. 失控触发基于状态量，而不是只基于输入 rate 大小。
4. 到达极端姿态或大坡度前后，应进入 `PreStall/Stall/Spin/DeepStall`。
5. 进入失速后，`effective_rate` 不再完整等于 `requested_rate`。
6. 高空释放输入后存在恢复窗口。
7. 低空持续越界后能进入 `Impact/Destroyed`。
8. 坠毁原因明确，不重复触发坠毁事件。

## 10. 失败判据

以下情况应判定为不通过：

- 小 `pitch_rate` 能让飞机线性抬到 90°，但状态始终 `Normal`。
- 小 `roll_rate` 能让飞机线性滚到大坡度甚至倒飞，状态仍 `Normal`。
- `alpha/qbar/load_factor/stall_margin` 不随姿态变化。
- 失速后 `effective_pitch_rate == requested_pitch_rate`。
- 失速后 `effective_roll_rate == requested_roll_rate`。
- 进入 `Stall` 后机体仍完全按输入指令运动。
- 低空越界接地后没有 `crash_cause`。
- 高空释放输入后状态无法恢复，但也没有进入 `DeepStall/Spin` 等不可恢复状态。

## 11. 结论

小角速度持续输入应被视为一种“慢速越界”路径。它的触发条件不是瞬时 rate 过大，而是长时间累积后机体状态越过飞行包线。

因此实现和测试都应围绕下面这条链路：

```text
small pitch_rate / small roll_rate
-> pitch_deg / roll_deg 长时间累积
-> alpha / qbar / load_factor / stall_margin 恶化
-> envelope_state 进入 PreStall / Stall / Spin / DeepStall
-> control_authority 下降
-> effective_rate 不再完整跟随 requested_rate
-> 高空可恢复，低空可坠毁
```

这样才能避免“只要输入角速度小，机体就永远可控”的不真实表现。
