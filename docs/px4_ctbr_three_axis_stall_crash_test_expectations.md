# PX4 CTBR 失速与坠毁三轴输入预期测试文档

## 1. 文档目标

本文档用于验证 px4ctbr 动力学在引入“飞行包线状态机 + 控制权衰减 + 失速后气动/力矩扰动 + 坠毁结果判定”后的外在表现。

测试重点不是验证当前代码是否已经具备这些能力，而是定义修改完成后的可量化预期：

- 单独持续输入大 `pitch_rate` 时，应进入迎角主导的失速链路。
- 单独持续输入大 `roll_rate` 时，应进入坡度/过载/翼尖失速主导的失控链路。
- 单独持续输入大 `yaw_rate` 时，应进入侧滑/偏航/尾旋主导的失控链路。
- 三轴同时输入大值时，应进入耦合包线越界，不再表现为三轴独立跟随指令。
- 低空失速或尾旋应能够发展为明确坠毁结果，高空则应存在可恢复窗口。

## 2. 测试前置条件

### 2.1 功能前置

动力学应至少具备以下状态或等价能力：

```text
Normal -> PreStall -> Stall -> Recovery -> Normal
                     -> DeepStall
                     -> Spin
                     -> Impact / Destroyed
```

控制输入应从“真实角速度”降级为“控制请求”。实际生效角速度应由控制权和失速扰动共同决定：

```text
effective_roll_rate  = requested_roll_rate  * authority_roll  + wing_drop_roll_rate
effective_pitch_rate = requested_pitch_rate * authority_pitch + nose_drop_pitch_rate
effective_yaw_rate   = requested_yaw_rate   * authority_yaw   + spin_yaw_rate
```

如果第一版实现暂时不做三轴独立 authority，也可先用统一控制权：

```text
effective_body_rate = requested_body_rate * control_authority + disturbance_body_rate
```

但测试日志中需要能区分请求角速度与实际角速度。

### 2.2 必要日志字段

每个测试场景至少需要输出：

| 字段 | 说明 |
| --- | --- |
| `sim_time` | 仿真时间 |
| `requested_roll_rate` | 外部输入的 roll rate 请求 |
| `requested_pitch_rate` | 外部输入的 pitch rate 请求 |
| `requested_yaw_rate` | 外部输入的 yaw rate 请求 |
| `effective_roll_rate` | 动力学实际采用的 roll rate |
| `effective_pitch_rate` | 动力学实际采用的 pitch rate |
| `effective_yaw_rate` | 动力学实际采用的 yaw rate |
| `roll_deg` / `pitch_deg` / `yaw_deg` | 姿态角 |
| `airspeed` | 相对空气速度 |
| `alpha` | 迎角 |
| `beta` | 侧滑角 |
| `qbar` | 动压 |
| `load_factor` | 载荷因子 |
| `stall_margin` | 失速裕度 |
| `envelope_risk` | alpha/qbar/bank/load/stall_margin/pitch 综合包线风险 |
| `control_authority` 或三轴独立 authority | 控制权 |
| `envelope_state` | 飞行包线状态 |
| `vertical_speed_down` | 向下速度或下沉率 |
| `agl` | 距地高度 |
| `crash_cause` | 坠毁原因 |
| `crash_severity` | 坠毁严重程度 |

### 2.3 通用验收约束

所有场景均应满足：

- 日志中不得出现 NaN/Inf。
- `envelope_state` 状态迁移不能在相邻状态间高频抖动，应有 dwell time 或 hysteresis。
- 进入 `Impact/Destroyed` 后坠毁事件只能触发一次。
- 高空可恢复场景不能被误判为坠毁。
- 低空严重失控场景最终必须给出明确 `crash_cause`。
- 失速后 `effective_rate / requested_rate` 应明显下降，不能继续完整跟随外部大角速度指令。

## 3. 测试流程

1. 完成功能代码修改。
2. 在关键处打好 log，至少覆盖第 2.2 节字段。
3. 编译 gaeactor 的 release 包并部署。
4. 清理对应 log 文件，然后启动 `sr_233457155104092160` 想定。
5. 根据测试场景发送不同 `poicmd` 指令。
6. 指令发送成功后，每轮持续约 2 min。
7. 停止仿真，检查 log，记录状态迁移、角速度响应、失速和坠毁结果。
8. 重复上述步骤，直到本文档中的场景全部通过。

## 4. 单轴输入测试

### 4.1 持续大 `pitch_rate`

#### 目标

验证 pitch 主导的迎角增长、失速进入、控制权下降、机头下俯和低空坠毁链路。

#### 输入方式

持续发送较大的 `pitch_rate`，`roll_rate` 和 `yaw_rate` 保持 0 或接近 0。

建议分两组：

- 高空组：高度足够恢复。
- 低空组：高度不足以恢复。

#### 预期状态迁移

```text
Normal -> PreStall -> Stall -> Recovery -> Normal      # 高空释放输入后
Normal -> PreStall -> Stall -> DeepStall -> Impact     # 持续不释放或低空
```

#### 预期动力学表现

- 初始阶段机头按 pitch 请求上仰，`alpha` 快速增大。
- 接近临界迎角后进入 `PreStall`，`stall_margin` 下降。
- 超过临界迎角并持续一段时间后进入 `Stall`。
- 进入 `Stall` 后，`control_authority` 下降。
- `effective_pitch_rate` 不再等于 `requested_pitch_rate`。
- 机体应出现机头下俯趋势，即存在 `nose_drop_pitch_rate` 或等效力矩。
- 下沉率增大，空速可能先下降后随机头下俯恢复。
- 高空释放 pitch 请求后，应能进入 `Recovery` 并最终回到 `Normal`。
- 低空持续大 pitch 请求时，应发展为 `stall_impact`。

#### 验收指标

| 指标 | 通过标准 |
| --- | --- |
| `alpha` | 持续上升并超过 `alpha_pre_stall` / `alpha_crit` |
| `envelope_state` | 出现 `PreStall` 和 `Stall` |
| `control_authority` | 进入失速后明显低于正常值 |
| `effective_pitch_rate/requested_pitch_rate` | 进入失速后明显小于 1 |
| `vertical_speed_down` | 失速后增大 |
| 高空释放输入 | 可恢复到 `Normal` |
| 低空持续输入 | 最终 `crash_cause = stall_impact` 或等价原因 |

#### 失败判据

- 持续大 `pitch_rate` 下，pitch 始终完整跟随请求角速度。
- `alpha` 超过临界后仍长期保持 `Normal`。
- 没有控制权下降。
- 低空撞地后没有明确坠毁原因。

### 4.2 持续大 `roll_rate`

#### 目标

验证 roll 主导的坡度增大、载荷因子上升、失速裕度下降、翼尖失速和滚转失控链路。

#### 输入方式

持续发送较大的 `roll_rate`，`pitch_rate` 和 `yaw_rate` 保持 0 或接近 0。

建议分两组：

- 中高速组：验证大坡度但可控。
- 低速/低空组：验证滚转诱发失速和坠毁。

#### 预期状态迁移

```text
Normal -> PreStall -> Stall -> Recovery -> Normal       # 高度和速度足够
Normal -> PreStall -> Stall -> Spin -> Impact           # 低速大滚转持续
Normal -> PreStall -> Stall -> Impact / Rollover        # 低空接地
```

#### 预期动力学表现

- 初始阶段机体按 roll 请求滚转，`roll_deg` 和 bank angle 增大。
- 坡度增大后，维持高度所需升力上升，`load_factor` 增大。
- 在低速或高迎角条件下，`stall_margin` 下降。
- 进入 `PreStall/Stall` 后，滚转控制权下降。
- `effective_roll_rate` 不再完整跟随 `requested_roll_rate`。
- 一侧机翼先失速时，应出现 wing drop 或不对称滚转扰动。
- 若叠加侧滑或偏航耦合，应可能进入 `Spin`。
- 低空接地时，根据姿态和撞击能量输出 `stall_impact`、`rollover` 或等价坠毁结果。

#### 验收指标

| 指标 | 通过标准 |
| --- | --- |
| `roll_deg` | 初始阶段响应 roll 请求 |
| `load_factor` | 大坡度阶段明显增大 |
| `stall_margin` | 低速/大坡度下下降 |
| `envelope_state` | 风险场景中出现 `PreStall/Stall`，必要时进入 `Spin` |
| `effective_roll_rate/requested_roll_rate` | 失速后明显小于 1，或出现非指令 wing drop |
| `vertical_speed_down` | 失控后增大 |
| 低空场景 | 输出明确坠毁原因 |

#### 失败判据

- 持续大 `roll_rate` 下，机体无限完整跟随滚转请求。
- 大坡度低速时 `load_factor/stall_margin` 不变化。
- 没有 wing drop、控制权下降或状态迁移。
- 接地后坠毁原因不明确。

### 4.3 持续大 `yaw_rate`

#### 目标

验证 yaw 主导的侧滑增长、阻力增加、偏航/滚转耦合和尾旋进入链路。

#### 输入方式

持续发送较大的 `yaw_rate`，`roll_rate` 和 `pitch_rate` 保持 0 或接近 0。

建议分两组：

- 高速小迎角组：验证侧滑和阻力，不必立即尾旋。
- 低速高迎角组：验证进入 `Spin`。

#### 预期状态迁移

```text
Normal -> PreStall -> Recovery -> Normal                # 高速小迎角，释放后恢复
Normal -> PreStall -> Stall -> Spin -> Recovery -> Normal # 高空释放后恢复
Normal -> PreStall -> Stall -> Spin -> Impact            # 低空或持续不释放
```

#### 预期动力学表现

- 初始阶段 yaw 请求引入航向变化和侧滑。
- `beta` 持续增大，侧向阻力增加。
- 空速下降，`qbar` 下降，控制权降低。
- 若此时 `alpha` 较高或已经接近失速，应进入 `Spin`。
- 进入 `Spin` 后，`effective_yaw_rate` 不再只是请求值的直接结果，而是叠加 `spin_yaw_rate`。
- 尾旋状态下应出现 yaw/roll 耦合、快速掉高和控制权下降。
- 高空释放输入并恢复空速后，可进入 `Recovery`。
- 低空持续输入时，应发展为 `spin_impact`。

#### 验收指标

| 指标 | 通过标准 |
| --- | --- |
| `beta` | 持续大 yaw 请求下明显增大 |
| `airspeed/qbar` | 侧滑后下降或恶化 |
| `envelope_state` | 低速高迎角场景进入 `Stall/Spin` |
| `effective_yaw_rate/requested_yaw_rate` | 进入失控后不再简单等于 1 |
| `spin_yaw_rate` | `Spin` 状态下存在自发偏航项或等效表现 |
| `vertical_speed_down` | `Spin` 后明显增大 |
| 低空场景 | 输出 `spin_impact` 或等价原因 |

#### 失败判据

- 持续大 `yaw_rate` 下只表现为可控转向，没有侧滑或空速损失。
- `beta` 超限后仍长期保持 `Normal`。
- 低速高迎角大 yaw 不会进入 `Spin`。
- `Spin` 后没有快速掉高或控制权下降。

## 5. 三轴综合输入测试

### 5.1 持续大 `roll_rate + pitch_rate + yaw_rate`

#### 目标

验证三轴同时大输入时，系统按耦合包线越界处理，而不是三个独立角速度简单叠加执行。

#### 输入方式

同时持续发送较大的：

```text
roll_rate  = large
pitch_rate = large
yaw_rate   = large
```

建议至少覆盖：

- 同号组合：roll、pitch、yaw 均为正。
- 反号组合：roll 与 yaw 反向，pitch 保持大值。
- 高空组：验证可恢复窗口。
- 低空组：验证坠毁结果。

#### 预期状态迁移

```text
Normal -> PreStall -> Stall -> Spin -> Recovery -> Normal  # 高空释放输入
Normal -> PreStall -> Stall -> Spin -> Impact              # 低空或持续不释放
Normal -> PreStall -> Stall -> DeepStall -> Impact         # pitch 主导且控制权长期不足
```

状态优先级建议：

```text
Impact > Spin > DeepStall > Stall > PreStall > Normal
```

#### 预期动力学表现

- 初始阶段三轴姿态都会响应请求，姿态快速变化。
- `pitch_rate` 推高 `alpha`，形成迎角失速入口。
- `roll_rate` 推高坡度和 `load_factor`，降低失速裕度。
- `yaw_rate` 推高 `beta`，引入侧滑和偏航/滚转耦合。
- 三者叠加后，进入 `PreStall/Stall` 的速度应快于单轴输入。
- 进入失速后，三轴 `effective_rate` 均不应继续完整跟随 `requested_rate`。
- 机体应出现机头下坠、掉翼、偏航自转、快速下沉等综合失控表现。
- 轨迹应表现为高下沉率螺旋、翻滚下坠或尾旋下坠，而不是稳定可控机动。
- 高空释放输入并恢复空速后，应从 `Recovery` 回到 `Normal`。
- 低空或持续不释放时，应进入 `Impact/Destroyed`，坠毁原因根据主导状态输出 `stall_impact`、`spin_impact` 或等价原因。

#### 验收指标

| 指标 | 通过标准 |
| --- | --- |
| `alpha` | 随 pitch 输入快速接近或超过临界 |
| `beta` | 随 yaw 输入明显增大 |
| `load_factor` | 随 roll/bank 增大 |
| `stall_margin` | 三轴综合输入下快速下降 |
| `envelope_state` | 出现 `PreStall -> Stall`，高耦合场景进入 `Spin` 或 `DeepStall` |
| `authority_roll/pitch/yaw` 或 `control_authority` | 进入失速后明显下降 |
| `effective_roll_rate/requested_roll_rate` | 进入失速后明显小于 1，或受 wing drop 主导 |
| `effective_pitch_rate/requested_pitch_rate` | 进入失速后明显小于 1，或出现 nose drop |
| `effective_yaw_rate/requested_yaw_rate` | 进入失速后明显偏离 1，或受 spin_yaw_rate 主导 |
| `vertical_speed_down` | 失控后快速增大 |
| `crash_cause` | 低空场景输出明确原因 |

#### 失败判据

- 三轴同时大输入时，三个 `effective_rate` 长时间等于对应 `requested_rate`。
- `alpha/beta/load_factor/stall_margin` 没有明显变化。
- 状态长期停留在 `Normal`。
- 机体只表现为持续乱转，没有进入 `PreStall/Stall/Spin/DeepStall`。
- 低空触地后没有明确 `crash_cause`。
- 高空释放输入后无法恢复，但日志也没有说明进入了不可恢复的 `DeepStall/Spin`。

## 6. 场景矩阵

| 场景 ID | 输入 | 高度 | 速度/迎角条件 | 预期状态 | 预期结果 |
| --- | --- | --- | --- | --- | --- |
| P-01 | 大 `pitch_rate` | 高空 | 正常速度 | `Normal -> PreStall -> Stall -> Recovery -> Normal` | 释放输入后恢复 |
| P-02 | 大 `pitch_rate` | 低空 | 正常速度 | `Normal -> PreStall -> Stall -> Impact` | `stall_impact` |
| P-03 | 大 `pitch_rate` | 高空 | 持续不释放 | `Normal -> PreStall -> Stall -> DeepStall` | 控制权长期较低 |
| R-01 | 大 `roll_rate` | 高空 | 中高速 | `Normal` 或短暂 `PreStall` | 可控恢复 |
| R-02 | 大 `roll_rate` | 高空 | 低速 | `Normal -> PreStall -> Stall` | wing drop，下沉增加 |
| R-03 | 大 `roll_rate` | 低空 | 低速 | `Normal -> PreStall -> Stall -> Impact/Rollover` | 坠毁或翻滚 |
| Y-01 | 大 `yaw_rate` | 高空 | 高速小迎角 | `Normal -> PreStall -> Recovery` | 侧滑、阻力增加、可恢复 |
| Y-02 | 大 `yaw_rate` | 高空 | 低速高迎角 | `Normal -> PreStall -> Stall -> Spin` | 尾旋，释放后可恢复 |
| Y-03 | 大 `yaw_rate` | 低空 | 低速高迎角 | `Normal -> PreStall -> Stall -> Spin -> Impact` | `spin_impact` |
| C-01 | 三轴同向大输入 | 高空 | 正常速度 | `Normal -> PreStall -> Stall -> Spin -> Recovery` | 释放后恢复 |
| C-02 | 三轴同向大输入 | 低空 | 正常速度 | `Normal -> PreStall -> Stall/Spin -> Impact` | `stall_impact` 或 `spin_impact` |
| C-03 | 大 pitch + 大 roll + 反向 yaw | 高空 | 低速 | `Normal -> PreStall -> Stall -> Spin/DeepStall` | 综合失控，控制权下降 |
| C-04 | 三轴持续大输入不释放 | 高空 | 任意 | `Normal -> PreStall -> Stall -> Spin/DeepStall` | 不应长期完整跟随指令 |

## 7. 统一判定规则

### 7.1 单轴测试通过条件

单轴测试通过需要同时满足：

- 对应主导观测量发生变化：
  - pitch 场景：`alpha` 主导变化。
  - roll 场景：`load_factor/stall_margin` 主导变化。
  - yaw 场景：`beta` 主导变化。
- 进入风险区后 `envelope_state` 有合理迁移。
- 失速后 `control_authority` 下降。
- 失速后 `effective_rate` 不再完整跟随 `requested_rate`。
- 高空释放输入可恢复，低空严重失控可坠毁。

### 7.2 综合测试通过条件

综合测试通过需要同时满足：

- `alpha`、`beta`、`load_factor`、`stall_margin` 至少三个量中有两个以上进入风险区。
- 三轴 effective rate 至少两个轴明显偏离 requested rate。
- `envelope_state` 从 `Normal` 进入 `PreStall/Stall`，高耦合场景进入 `Spin` 或 `DeepStall`。
- 下沉率明显增加。
- 低空场景输出明确坠毁原因。

### 7.3 坠毁判定通过条件

坠毁场景通过需要同时满足：

- `agl <= 0` 或等价接地/碰撞条件成立。
- 撞击时垂直速度、水平速度、姿态角或角速度至少一个超过安全阈值。
- 输出 `crash_cause`。
- 输出 `crash_severity` 或等价毁伤等级。
- 坠毁事件不重复触发。

## 8. 建议日志检查方式

每轮仿真停止后，按以下顺序检查：

1. 确认 poicmd 指令发送成功。
2. 确认三轴 requested rate 与测试场景一致。
3. 检查 `alpha/beta/qbar/load_factor/stall_margin` 是否进入预期风险区。
4. 检查 `envelope_state` 状态迁移是否符合场景。
5. 检查 `control_authority` 是否在失速后下降。
6. 检查 effective rate 与 requested rate 是否分离。
7. 检查 `vertical_speed_down` 是否在失控后增大。
8. 若触地，检查 `crash_cause/crash_severity`。
9. 检查日志中是否存在 NaN/Inf 或状态抖动。

## 9. 结论

修改完成后的核心验收口径是：

```text
外部持续给大角速度请求
-> 飞行包线观测量越界
-> envelope_state 进入 PreStall/Stall/Spin/DeepStall
-> control_authority 下降
-> effective_rate 不再完整跟随 requested_rate
-> 高空存在 Recovery，低空进入 Impact/Destroyed
```

如果单轴或三轴综合输入下，机体仍长期完整执行 `roll_rate/pitch_rate/yaw_rate`，且没有控制权衰减、状态迁移、下沉增大或明确坠毁原因，则说明失速与坠毁动力学建模未达到本测试文档的目标。
