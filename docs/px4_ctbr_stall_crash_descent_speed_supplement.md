# PX4 CTBR 失速坠毁下坠速度补充说明

## 1. 文档目的

本文件作为独立补充文档，专门说明“失速坠毁理论下坠速度有多少”以及在 px4ctbr 动力学优化中应如何建模、记录和验证。

本文不替代既有失速/坠毁设计文档，只补充一件事：

```text
失速坠毁时，不能把 10m/s 当作统一坠毁速度上限。
应区分水平速度、下坠速度和撞击总速度，并按失控状态给出可量化验收范围。
```

## 2. 速度定义

测试和日志中至少应区分三个速度：

```text
horizontal_speed_mps = sqrt(v_north^2 + v_east^2)
vertical_speed_down_mps = max(0, v_down)
impact_speed_mps = sqrt(horizontal_speed_mps^2 + vertical_speed_down_mps^2)
```

字段含义：

| 字段 | 含义 | 用途 |
| --- | --- | --- |
| `horizontal_speed_mps` | 水平速度 | 判断滑翔、平动、水平撞击分量 |
| `vertical_speed_down_mps` | 向下速度/下坠速度 | 判断失速坠毁严重程度的核心指标 |
| `impact_speed_mps` | 撞击总速度 | 判断撞击严重等级和能量 |

注意：

- `horizontal_speed_mps` 不是坠毁速度；
- `vertical_speed_down_mps` 才是“下坠有多快”的直接指标；
- `impact_speed_mps` 才是撞地前总速度；
- `glide_speed_mps = 10m/s` 只适合解释可恢复滑翔或温和迫降，不应解释所有失速坠毁。

## 3. 理论下坠速度没有固定常数

真实失速坠毁没有统一固定的“理论下坠速度”。它取决于：

- 进入失控时的空速；
- 高度；
- 姿态；
- 迎角 `alpha`；
- 侧滑角 `beta`；
- 是否进入 `Stall` / `DeepStall` / `Spin`；
- 机体阻力；
- 推力是否仍存在；
- 失控持续时间；
- 地形/海面接触前的最后一帧速度。

更物理的终端速度可以用近似式理解：

```text
v_terminal = sqrt(2 * mass_kg * g / (rho * Cd * A))
```

其中：

- `mass_kg`：机体质量；
- `g`：重力加速度；
- `rho`：空气密度；
- `Cd`：失控姿态下的等效阻力系数；
- `A`：迎风面积。

由于 `Cd` 和 `A` 会随姿态、迎角、侧滑、尾旋状态变化，不能用一个固定数值覆盖全部失控坠毁场景。

## 4. 建议工程范围

第一版 px4ctbr 建模可使用以下区间作为观测与验收口径。

| 状态 | 建议 `vertical_speed_down_mps` | 外在表现 | 说明 |
| --- | --- | --- | --- |
| `RecoveryGlide` / 可恢复滑翔 | 1-5 m/s | 温和下降、仍有升力、可恢复 | 10m/s 水平滑翔速度可以保留 |
| `Stall` / 普通失速 | 5-15 m/s | 升力下降、机头掉落、明显掉高 | 不应长期保持温和滑翔下沉率 |
| `DeepStall` / 深失速 | 10-25 m/s | 前向速度低、持续大下沉、控制权弱 | 下沉速度应显著高于普通滑翔 |
| `Spin` / 尾旋 | 15-35 m/s | 偏航/滚转耦合、螺旋下坠 | 下坠速度和角速度同时增大 |
| `SevereLossOfControl` / 严重俯冲撞地 | 30-60+ m/s | 机头下坠、翻滚俯冲、高能撞击 | `impact_speed_mps` 可明显高于 35m/s |

这些区间不是要硬编码为速度常数，而是用于判断动力学结果是否合理：

- 如果状态是 `RecoveryGlide`，10m/s 左右的水平速度可以接受；
- 如果状态是 `Stall`、`DeepStall`、`Spin`，速度长期卡在 10m/s 或下沉率只有 1m/s 左右就不合理；
- 如果状态是严重俯冲撞地，`impact_speed_mps` 不应被 10m/s 限制。

## 5. 与当前 10m/s 配置的关系

当前 10m/s 更适合表示：

```text
Recoverable Glide / zero-thrust glide nominal horizontal speed
```

即：

- 零推力；
- 姿态仍较稳定；
- 仍有部分升力；
- 控制权未完全丧失；
- 可恢复或可迫降。

它不适合作为：

```text
Stall / Spin / DeepStall / Impact 的最高速度
```

建议语义拆分：

```text
RecoveryGlide:
    可保留 glide_speed_mps ~= 10m/s
    vertical_speed_down_mps 应较小，通常 1-5m/s

Stall / Spin / DeepStall:
    继续动力学积分
    vertical_speed_down_mps 随重力、阻力、姿态和状态演化

Impact:
    用撞击前一帧 velocity 计算 impact_speed_mps
```

## 6. 建模要求

### 6.1 可恢复滑翔

可恢复滑翔可以保留标称参数：

```text
recovery_glide_horizontal_speed_mps = 8-15
recovery_glide_vertical_speed_down_mps = 1-5
```

要求：

- 可由零推力或轻微失速进入；
- 不直接等价于坠毁；
- 释放异常输入或恢复推力后可回到 `Recovery -> Normal`；
- 低空接地可判为硬着陆或轻度损伤。

### 6.2 普通失速

进入 `Stall` 后：

```text
vertical_speed_down_mps -> 5-15m/s
control_authority < 1
effective_rate != requested_rate
```

要求：

- 不能继续完全按外部 `pitch_rate/roll_rate/yaw_rate` 积分；
- 不能强制维持 10m/s 滑翔速度；
- 应出现机头下坠或下沉率增加；
- 高空释放输入后应有恢复窗口。

### 6.3 深失速

进入 `DeepStall` 后：

```text
vertical_speed_down_mps -> 10-25m/s
horizontal_speed_mps may be low
control_authority very low
```

要求：

- 前向速度可以较低，但下沉率不能温和；
- 姿态可能接近高迎角稳定下沉；
- 高度不足时应进入 `deep_stall_impact` 或等价坠毁原因。

### 6.4 尾旋

进入 `Spin` 后：

```text
vertical_speed_down_mps -> 15-35m/s
yaw_rate / roll_rate coupled
impact_speed_mps = horizontal + vertical combined
```

要求：

- 偏航和滚转耦合；
- 下沉率快速增加；
- 实际角速度由尾旋动力学主导，而不是简单等于外部请求；
- 低空撞地应输出 `spin_impact`。

### 6.5 严重俯冲或翻滚撞地

严重失控后若机头下坠或翻滚俯冲：

```text
vertical_speed_down_mps may exceed 30m/s
impact_speed_mps may exceed 35m/s
```

要求：

- 不应被 `glide_speed_mps = 10m/s` 限速；
- 应按撞击前速度计算 `impact_speed_mps`；
- 坠毁严重程度应受速度、姿态、角速度和能量共同影响。

## 7. 日志字段要求

建议新增或确认以下日志字段：

| 字段 | 说明 |
| --- | --- |
| `envelope_state` | `Normal/PreStall/Stall/DeepStall/Spin/Impact/Destroyed` |
| `loss_control_mode` | `recovery_glide/dynamic_stall/dynamic_spin/dynamic_deep_stall` |
| `horizontal_speed_mps` | 水平速度 |
| `vertical_speed_down_mps` | 下坠速度 |
| `impact_speed_mps` | 撞击总速度 |
| `configured_glide_speed_mps` | 配置的滑翔速度，只解释 Glide |
| `alpha_deg` | 迎角 |
| `beta_deg` | 侧滑角 |
| `control_authority` | 总控制权 |
| `effective_roll_rate/pitch_rate/yaw_rate` | 实际角速度 |
| `requested_roll_rate/pitch_rate/yaw_rate` | 外部请求角速度 |
| `crash_cause` | 坠毁原因 |
| `crash_severity` | 坠毁等级 |

日志语义要求：

- `configured_glide_speed_mps` 不应被当作坠毁速度；
- `vertical_speed_down_mps` 用于判断下坠速度是否合理；
- `impact_speed_mps` 用于判断撞击总速度和严重等级；
- `Stall/DeepStall/Spin` 中应能看到速度随时间演化。

## 8. 测试方法

### DS-01：RecoveryGlide 基线

输入：

```text
thrust_norm = 0
姿态稳定
高度充足
```

预期：

- 进入 `RecoveryGlide`；
- `horizontal_speed_mps` 可接近 8-15m/s；
- `vertical_speed_down_mps` 在 1-5m/s；
- 不应输出严重坠毁；
- 恢复推力后可回到 `Normal`。

### DS-02：普通失速下坠

输入：

```text
持续大 pitch_rate
或小 pitch_rate 长时间累积至超包线
高度充足
```

预期：

- `envelope_state: Normal -> PreStall -> Stall`；
- `vertical_speed_down_mps` 逐步进入 5-15m/s；
- `effective_pitch_rate/requested_pitch_rate < 1`；
- 释放输入后高空可恢复；
- 不应长期固定为 10m/s 滑翔。

### DS-03：DeepStall 下坠

输入：

```text
高 alpha
低 qbar
控制权长期不足
```

预期：

- 进入 `DeepStall`；
- `horizontal_speed_mps` 可较低；
- `vertical_speed_down_mps` 进入 10-25m/s；
- 低空撞击输出 `deep_stall_impact` 或等价原因。

### DS-04：Spin 下坠

输入：

```text
高 alpha + 大 yaw/beta
低空或中低空
```

预期：

- 进入 `Spin`；
- 偏航/滚转耦合增强；
- `vertical_speed_down_mps` 进入 15-35m/s；
- `impact_speed_mps` 明确输出；
- 撞地原因输出 `spin_impact`。

### DS-05：严重俯冲撞地

输入：

```text
失速后机头下坠
或三轴耦合导致翻滚俯冲
低空持续不恢复
```

预期：

- `vertical_speed_down_mps` 可超过 30m/s；
- `impact_speed_mps` 可明显高于 35m/s；
- 坠毁等级随撞击速度、姿态和角速度提升；
- 不应被 10m/s 限制。

## 9. 验收标准

功能通过应满足：

1. 日志中明确区分 `horizontal_speed_mps`、`vertical_speed_down_mps`、`impact_speed_mps`。
2. `RecoveryGlide` 可保留 10m/s 左右的水平滑翔速度。
3. `Stall` 下坠速度能进入 5-15m/s 观测区间。
4. `DeepStall` 下坠速度能进入 10-25m/s 观测区间。
5. `Spin` 下坠速度能进入 15-35m/s 观测区间。
6. 严重俯冲或翻滚撞地时，`impact_speed_mps` 不被 10m/s 限制。
7. `impact_speed_mps` 由撞击前速度合成，而不是读取 `configured_glide_speed_mps`。
8. 高初速进入失控时，速度不会瞬间被重置到 10m/s。
9. 低空失控撞地能输出明确 `crash_cause` 和 `crash_severity`。

## 10. 失败判据

以下情况应判定为不通过：

- 所有失控状态下速度都稳定在 10m/s 左右；
- `Spin/DeepStall` 仍使用固定 `glide_speed_mps`；
- `vertical_speed_down_mps` 长期只有 1m/s 左右；
- 撞地时没有 `impact_speed_mps`；
- 坠毁严重程度只看是否接地，不看速度和姿态；
- 高初速进入失控后速度被瞬间改写为 10m/s；
- 日志只能看到水平速度，无法看到下坠速度。

## 11. 结论

10m/s 可以保留为“可恢复滑翔”的标称水平速度，但不能作为“失速坠毁”的理论下坠速度或撞击速度上限。

更合理的建模方式是：

```text
RecoveryGlide:
    horizontal_speed_mps ~= 8-15
    vertical_speed_down_mps ~= 1-5

Stall:
    vertical_speed_down_mps ~= 5-15

DeepStall:
    vertical_speed_down_mps ~= 10-25

Spin:
    vertical_speed_down_mps ~= 15-35

SevereLossOfControl / Impact:
    impact_speed_mps may exceed 35
```

最终速度应随高度、姿态、阻力、失速状态和进入失控时的初始速度动态变化。
