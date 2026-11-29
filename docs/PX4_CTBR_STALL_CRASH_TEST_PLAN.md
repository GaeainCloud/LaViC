# PX4 CTBR 失速与坠毁动力学测试文档

## 1. 测试目标

本测试文档用于验证 `px4ctbr` 固定翼失速与坠毁动力学升级后的行为是否符合设计目标。测试重点不是只看最终位置，而是验证气动观测量、包线状态迁移、控制权衰减和坠毁结果是否可解释、可回放。

测试目标分为四类：

1. 气动诊断正确：`airspeed / alpha / beta / qbar / stall_margin` 计算可验证。
2. 包线状态机正确：`Normal / PreStall / Stall / DeepStall / Spin / Recovery / Impact` 迁移稳定。
3. 动力学表现正确：失速后控制权下降、升力下降、阻力上升、下沉增加，实际姿态响应不再完全服从输入。
4. 坠毁结果正确：`SafeLanding / HardLanding / Damaged / Destroyed` 分类合理，并输出明确 `cause`。

## 2. 单元测试

### 2.1 AirData 计算

输入：

- 已知姿态四元数。
- 已知 NED 速度。
- 已知 NED 风速。
- 已知空气密度。

断言：

```text
air_velocity_ned = v_ned - wind_ned
air_velocity_body = rotateNedToBody(q_nb, air_velocity_ned)
airspeed = norm(air_velocity_body)
alpha = atan2(v_body.z, max(v_body.x, eps)) - zero_lift_alpha
beta = asin(clamp(v_body.y / max(airspeed, eps), -1, 1))
qbar = 0.5 * rho * airspeed^2
```

边界用例：

| 用例 | 输入 | 期望 |
| --- | --- | --- |
| 无风平飞 | `v_ned=(20,0,0), wind=(0,0,0)` | `airspeed=20`，`beta=0` |
| 逆风 | `wind=(-5,0,0)` | 空速大于地速 |
| 顺风 | `wind=(5,0,0)` | 空速小于地速 |
| 侧风 | `wind=(0,5,0)` | `beta` 非零 |
| 极小空速 | `v_ned ~= wind` | 不出现 NaN/Inf |

### 2.2 气动曲线

测试 `liftCoefficient()`、`dragCoefficient()`、`pitchMomentCoefficient()`。

| 测试点 | 期望 |
| --- | --- |
| `alpha = 0` | `CL` 接近零升力偏移设定，`CD` 接近基础阻力 |
| `0 < alpha < alpha_pre_stall` | `CL` 近似线性增长 |
| `alpha_pre_stall < alpha < alpha_crit` | `stall_margin` 下降，`CD` 增大 |
| `alpha > alpha_crit` | `CL` 不继续增长，`CD` 显著增大 |
| `alpha` 极大 | `CL/CD/Cm` 有界，无 NaN/Inf |
| `alpha < 0` | 支持负迎角，符号和阻力合理 |

### 2.3 包线状态机

状态迁移测试：

| 初始状态 | 输入条件 | 期望状态 |
| --- | --- | --- |
| Normal | alpha 低、qbar 正常 | Normal |
| Normal | alpha 接近临界并持续 | PreStall |
| PreStall | alpha 超临界超过 dwell | Stall |
| Stall | alpha 回落但未持续 | Stall |
| Stall | alpha 回落、空速恢复超过 recovery dwell | Recovery |
| Recovery | 恢复条件持续满足 | Normal |
| Stall | 高 pitch、低空速、高下沉持续 | DeepStall |
| Stall | 高 alpha + 高 beta + roll/yaw 耦合 | Spin |
| 任意空中状态 | 接地 | Impact |

滞回测试：

- alpha 在 `alpha_crit` 附近抖动时不能频繁 `PreStall <-> Stall`。
- alpha 在 `alpha_recover` 附近抖动时不能频繁 `Recovery <-> Stall`。
- `dt_s` 不同但总持续时间相同时，状态迁移时间应近似一致。

### 2.4 Control Authority

断言：

| 条件 | 期望 |
| --- | --- |
| qbar 正常、alpha 正常 | `control_authority` 接近 1 |
| qbar 下降 | `control_authority` 单调下降 |
| alpha 接近临界 | `control_authority` 下降 |
| Stall | `control_authority` 显著低于 Normal |
| DeepStall/Spin | `control_authority` 接近配置下限 |
| 任意状态 | `control_authority` 在 `[min, 1]` 内 |

### 2.5 Effective Input

输入：

- 固定 `requested.roll_rate / pitch_rate / yaw_rate`。
- 人为设置不同 `control_authority` 和包线状态。

断言：

- Normal 下 `effective` 接近 `requested`。
- Stall 下 `effective` 明显小于 `requested`。
- DeepStall/Spin 下指令基本失效，只保留确定性扰动。
- 同一 seed 下 wing drop、nose drop、spin yaw 结果一致。

### 2.6 CrashOutcome

输入组合：

| 条件 | 期望 |
| --- | --- |
| 小下沉、小水平速度、小姿态角 | SafeLanding |
| 中等下沉、姿态正常 | HardLanding |
| 大下沉速度 | Destroyed |
| 大水平速度 | Damaged 或 Destroyed |
| 大 roll/pitch 接地 | rollover 或 Destroyed |
| Stall 状态接地 | `cause=stall_impact` |
| Spin 状态接地 | `cause=spin_impact` |
| 撞建筑 | `cause=building_collision` 优先 |

## 3. 集成场景测试

所有集成场景必须固定：

- 初始位置和高度。
- 初始姿态和速度。
- 输入序列。
- 风场。
- deterministic seed。
- 仿真步长或固定输出采样。

### 场景 A：正常平飞

初始条件：

- 固定翼。
- 空速高于最小可控速度。
- 高度充足。
- 小 roll/pitch/yaw rate。

期望：

- `envelope_state = Normal`。
- `stall_margin > 0`。
- `control_authority > 0.9`。
- 无 crash。

### 场景 B：持续大 pitch up，高空

输入：

- 高度充足。
- 持续 pitch up 请求。
- thrust 正常或略低。

期望：

- 状态按 `Normal -> PreStall -> Stall` 迁移。
- airspeed 下降。
- alpha 上升并超过临界。
- control authority 下降。
- 实际 pitch rate 低于 requested pitch rate。
- 出现 nose-down 趋势和下沉。
- 放松 pitch 或恢复推力后可进入 Recovery。

### 场景 C：持续大 pitch up，低空

输入：

- 初始高度低。
- 持续 pitch up 请求。

期望：

- 先进入 PreStall/Stall。
- AGL 不足导致 Impact。
- `crash_cause = stall_impact`。
- severity 至少 Damaged，参数较严时 Destroyed。
- 坠毁事件只触发一次。

### 场景 D：持续大 roll，低速

输入：

- 初始速度接近 stall speed。
- 持续 roll rate 请求。

期望：

- bank 增大导致 load factor 上升。
- stall margin 下降。
- 进入 PreStall 或 Stall。
- effective roll rate 低于 requested roll rate。
- 出现 wing drop 或 spin tendency。

### 场景 E：侧风/侧滑诱发尾旋

输入：

- 侧风或 yaw 指令导致 beta 增大。
- alpha 已经处于高值。

期望：

- `beta > beta_spin` 持续超过 dwell。
- `Stall -> Spin`。
- yaw/roll 出现耦合。
- 高度快速下降。
- 高空可通过降低 alpha/beta 恢复，低空会 Impact。

### 场景 F：零推力滑翔

输入：

- `thrust = 0`。
- 初始空速正常。

期望：

- 不立即 crash。
- 根据 airspeed、alpha、qbar 进入 glide、PreStall 或 Stall。
- 高度逐步下降。
- 高度不足时才触发 Impact。
- 结果不再依赖插件层固定滑翔脚本。

### 场景 G：安全降落

输入：

- 小下沉率。
- 小水平速度。
- 小 roll/pitch。

期望：

- 接地后 `SafeLanding`。
- 不设置 destroyed。
- 不误报 `reserved === 5`。
- 位置被约束在地面高度，速度清零或进入接地静止状态。

### 场景 H：硬着陆

输入：

- 中等下沉率。
- 姿态基本正常。

期望：

- `HardLanding` 或 `Damaged`。
- 不一定 Destroyed。
- 输出 vertical speed、horizontal speed、impact energy。

### 场景 I：高速撞地

输入：

- 大下沉率或大水平速度。
- 姿态可正常或异常。

期望：

- `Destroyed`。
- 设置 crash flag。
- `reserved === 5` 兼容显示。
- crash event 包含 `impactEnergyJ`。

## 4. 回归测试

必须保证：

- 多旋翼模式不受固定翼包线状态影响。
- Idle 模式不产生失速状态。
- 现有 mode 0/1/2/20/30/60 仍能解析。
- 旧 JSON 平铺字段仍可读取。
- 新分组字段优先级高于旧字段。
- `PARAMSensorProperty reserved === 5` 坠毁显示兼容。
- 同一 deterministic seed 下重复运行轨迹一致。
- 不同 seed 下扰动方向可不同，但仍可回放。

## 5. 数值稳定性测试

覆盖：

| 用例 | 期望 |
| --- | --- |
| `dt_s = 0` | 状态不变，无 NaN |
| 极小 airspeed | alpha/beta 有界，无 NaN |
| 极大 pitch/roll | 四元数归一化，状态机稳定 |
| 风速大于地速 | airspeed 仍按相对空气速度计算 |
| 高度接近地面 | 接地只触发一次 |
| qbar 极小 | authority 降到下限，不为负 |
| 连续 Impact 后继续 step | 不重复发 crash event |

## 6. 验收数据记录

每个集成场景记录以下时间序列：

- `time_s`
- `lon / lat / hgt`
- `roll / pitch / yaw`
- `airspeed_mps`
- `alpha_deg / beta_deg`
- `qbar`
- `stall_margin`
- `control_authority`
- `envelope_state`
- `vertical_speed_mps`
- `horizontal_speed_mps`
- `crash_severity`
- `crash_cause`
- `impact_energy_j`

验收时必须检查状态迁移时间线，不能只检查最终是否 crash。

## 7. 验收门槛

代码合入前必须满足：

- AirData、气动曲线、状态机、控制权、坠毁结果单元测试通过。
- 9 个集成场景通过。
- `git diff --check` 无空白错误。
- 无 NaN/Inf。
- 同一 seed 的 deterministic replay 结果一致。
- 安全降落不误判 destroyed。
- 持续大 roll/pitch 不再被模型无限服从。

## 8. 建议测试组织

建议后续实现时按下列测试文件组织：

```text
tests/px4_ctbr/test_air_data.cpp
tests/px4_ctbr/test_aero_curve.cpp
tests/px4_ctbr/test_envelope_state.cpp
tests/px4_ctbr/test_control_authority.cpp
tests/px4_ctbr/test_crash_outcome.cpp
tests/px4_ctbr/test_stall_crash_scenarios.cpp
```

如果当前工程暂时没有统一 C++ 单测框架，可以先提供 deterministic scenario runner，通过固定输入序列输出 CSV/JSON，再用脚本断言关键时间点和最终状态。
