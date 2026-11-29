# PX4 CTBR 失速与坠毁动力学开发设计文档

## 1. 背景与目标

当前 `px4ctbr` 分支已经具备 `iagnt_dynamics_px4_ctbr` 插件和简化 6DOF 积分模型，但失速和坠毁仍偏“局部分支 + 阈值处理”。典型问题是持续输入大角度 roll/pitch 后，模型仍继续执行角速度请求，机体持续乱动，而不是进入可解释的失控包线。

本设计目标是把 PX4 CTBR 固定翼动力学升级为可观测、可调参、可测试的飞行包线模型：

- 继续兼容现有 CTBR 输入格式 `[thrust, roll_rate, pitch_rate, yaw_rate]`。
- 将 CTBR 输入解释为控制请求，而不是实际角速度真值。
- 在动力学模型内部维护 `airspeed / alpha / beta / qbar / stall_margin / control_authority`。
- 引入飞行包线状态机：`Normal / PreStall / Stall / DeepStall / Spin / Recovery / Impact`。
- 失速后通过升力下降、阻力增加、控制权衰减、机头下俯、翼尖掉落和滚转/偏航耦合体现动力学。
- 将坠毁从 bool 扩展为 `CrashOutcome`，区分安全接地、硬着陆、损伤和摧毁。
- 所有扰动必须 deterministic，保证同一输入和同一 seed 下可回放。

非目标：

- 第一版不做 CFD。
- 第一版不强依赖 JSBSim 或 PX4 SITL 在线联调。
- 不破坏现有模式和 JSON 平铺字段。
- 不把姿态超限直接等价为坠毁。失速是空中包线状态，坠毁是接地或碰撞后的结果。

## 2. 当前代码边界

现有核心文件：

- `GaeactorEngineDynaModex/dyniel/instagent-plugins-dynamics/iagnt_dynamics_px4_ctbr/Px4CtbrSixDofModel.h`
- `GaeactorEngineDynaModex/dyniel/instagent-plugins-dynamics/iagnt_dynamics_px4_ctbr/Px4CtbrSixDofModel.cpp`
- `GaeactorEngineDynaModex/dyniel/instagent-plugins-dynamics/iagnt_dynamics_px4_ctbr/iagnt_dynamics_px4_ctbr.h`
- `GaeactorEngineDynaModex/dyniel/instagent-plugins-dynamics/iagnt_dynamics_px4_ctbr/iagnt_dynamics_px4_ctbr.cpp`
- `GaeactorEngineDynaModex/dyniel/instagent-plugins-dynamics/iagnt_dynamics_px4_ctbr/iagnt_dynamics_px4_ctbr.json`

当前实现中已经具备一部分气动基础：

- `Px4CtbrSixDofModel.cpp:285` 的 `integrateSingleStep()` 是主积分入口。
- `Px4CtbrSixDofModel.cpp:324-358` 已经根据前向空速、迎角和失速迎角计算固定翼升力系数。
- `Px4CtbrSixDofModel.cpp:377-408` 已经计算固定翼阻力、诱导阻力和失速阻力。
- `iagnt_dynamics_px4_ctbr.cpp:1508` 的 `applyGroundContact()` 负责接地和坠毁判定。
- `iagnt_dynamics_px4_ctbr.json:45-84` 已有固定翼升力、失速 AoA、阻力和 wind stall 配置。

主要架构缺口：

1. `air_velocity_body / qbar / alpha / lift_coeff / stalled` 等气动量是局部变量，不能输出、不能驱动状态机、不能做测试断言。
2. 姿态积分直接使用 `input_.roll_rate_radps / pitch_rate_radps / yaw_rate_radps`，持续大 roll/pitch 输入会持续生效。
3. 零推力、强风失速等逻辑在插件 `step()` 层走特殊滑翔脚本，不是统一气动包线结果。
4. 坠毁只有阈值结果，缺少 `severity / cause / impact_energy / vertical_speed / horizontal_speed`。
5. 缺少包线滞回和 dwell time，临界状态容易抖动或被单帧噪声触发。

## 3. 目标架构

```mermaid
flowchart TD
    Input[PX4 CTBR Input] --> Sanitizer[Input Sanitizer]
    Sanitizer --> AirData[Air Data Computation]
    AirData --> Envelope[Envelope State Machine]
    Envelope --> Authority[Control Authority]
    Authority --> Aero[Aero Force and Moment Model]
    Aero --> Integrator[6DOF Integrator]
    Integrator --> Ground[Ground and Obstacle Contact]
    Ground --> Crash[Crash Outcome]
    Integrator --> Output[Runtime Diagnostics]
    Crash --> Output
```

职责划分：

- `iagnt_dynamics_px4_ctbr`：插件适配层，只负责模式、输入、环境、输出、生命周期和兼容 UI 合同。
- `Px4CtbrSixDofModel`：纯动力学模型，负责气动状态、飞行包线、控制权、力/力矩、积分和诊断。
- `Px4CtbrAeroState`：每步可观测气动量。
- `FlightEnvelopeState`：飞行包线状态机。
- `CrashOutcome`：接地或碰撞后的结果分级。

## 4. 数据结构设计

### 4.1 飞行包线状态

```cpp
enum class FlightEnvelopeState
{
    Normal,
    PreStall,
    Stall,
    DeepStall,
    Spin,
    Recovery,
    Impact
};
```

状态语义：

- `Normal`：空速、迎角、动压和控制权正常。
- `PreStall`：接近临界迎角或最小可控动压，仍有恢复空间。
- `Stall`：超过临界迎角或控制权显著不足，升力下降、阻力增加。
- `DeepStall`：高迎角、低空速、大下沉率持续存在，常规输入恢复困难。
- `Spin`：高迎角叠加高侧滑或强滚转/偏航耦合，姿态和航向快速失控。
- `Recovery`：迎角回落、空速和控制权恢复，但仍需 dwell time 才回到 Normal。
- `Impact`：接地、撞地或撞障碍物后进入接触/坠毁流程。

### 4.2 气动观测状态

```cpp
struct Px4CtbrAeroState
{
    px4_ctbr::Vec3 air_velocity_ned {0.0, 0.0, 0.0};
    px4_ctbr::Vec3 air_velocity_body {0.0, 0.0, 0.0};

    double airspeed_mps = 0.0;
    double forward_speed_mps = 0.0;
    double alpha_rad = 0.0;
    double beta_rad = 0.0;
    double qbar = 0.0;

    double cl = 0.0;
    double cd = 0.0;
    double cm = 0.0;
    double stall_margin = 1.0;
    double control_authority = 1.0;

    double sink_rate_mps = 0.0;
    double load_factor = 1.0;

    FlightEnvelopeState envelope_state = FlightEnvelopeState::Normal;
};
```

`stall_margin` 建议定义为：

```text
stall_margin = (alpha_crit - abs(alpha)) / alpha_crit
```

也可以综合空速和动压：

```text
stall_margin = min(alpha_margin, qbar_margin, airspeed_margin)
```

### 4.3 状态机计时器

```cpp
struct Px4CtbrEnvelopeTimers
{
    double pre_stall_s = 0.0;
    double stall_s = 0.0;
    double deep_stall_s = 0.0;
    double spin_s = 0.0;
    double recovery_s = 0.0;
};
```

所有状态迁移必须使用计时器，避免单帧进入或离开失速。

### 4.4 坠毁结果

```cpp
enum class CrashSeverity
{
    None,
    SafeLanding,
    HardLanding,
    Damaged,
    Destroyed
};

struct CrashOutcome
{
    CrashSeverity severity = CrashSeverity::None;
    QString cause;
    double ground_elevation_m = 0.0;
    double vertical_speed_mps = 0.0;
    double horizontal_speed_mps = 0.0;
    double impact_energy_j = 0.0;
    double roll_deg = 0.0;
    double pitch_deg = 0.0;
};
```

## 5. 配置设计

建议新增分组配置，同时兼容现有平铺字段。

```json
"fixed_wing_aero": {
  "enabled": true,
  "wing_area_m2": 0.5,
  "air_density_kgpm3": 1.225,
  "alpha_pre_stall_deg": 10.0,
  "alpha_crit_deg": 15.0,
  "alpha_recover_deg": 8.0,
  "beta_spin_deg": 18.0,
  "cl_alpha": 4.5,
  "cl_max": 0.8,
  "cl_deep_stall": 0.35,
  "cd0": 0.04,
  "cd_alpha2": 0.35,
  "cd_stall": 0.8,
  "cm_stall_nose_down": -0.25,
  "control_authority_min": 0.08
},
"fixed_wing_envelope": {
  "pre_stall_dwell_s": 0.2,
  "stall_dwell_s": 0.35,
  "deep_stall_dwell_s": 1.0,
  "spin_dwell_s": 0.6,
  "recovery_dwell_s": 0.8,
  "deterministic_disturbance_seed": 0
},
"crash_model": {
  "safe_landing_down_speed_mps": 2.0,
  "hard_landing_down_speed_mps": 5.0,
  "destroyed_down_speed_mps": 12.0,
  "destroyed_horizontal_speed_mps": 35.0,
  "safe_tilt_deg": 15.0,
  "rollover_tilt_deg": 55.0
}
```

兼容规则：

- 优先读取新分组字段。
- 新分组字段不存在时回退旧平铺字段。
- 旧字段至少保留一个版本周期，避免现有场景配置失效。
- 对外 UI 坠毁位继续兼容 `reserved === 5`，但内部原因和严重等级使用 `CrashOutcome`。

## 6. 核心算法设计

### 6.1 每步积分流程

`Px4CtbrSixDofModel::integrateSingleStep()` 应拆成明确阶段：

```cpp
void Px4CtbrSixDofModel::integrateSingleStep(double dt_s)
{
    Px4CtbrInput requested = sanitizedInput(input_);

    computeAirData();
    updateEnvelopeState(dt_s);
    updateControlAuthority();

    Px4CtbrInput effective = effectiveInput(requested);
    integrateAttitude(effective, dt_s);

    computeAirData();
    Px4CtbrForceMoment fm = computeForceMoment(effective);

    integrateTranslation(fm.force_ned, dt_s);
    updateDerivedOutput();
}
```

关键变化：

- 原始 CTBR 输入不再直接等于实际角速度。
- 包线状态先决定控制权，再计算有效输入。
- 气动力和气动力矩由包线状态、迎角、侧滑和动压共同决定。

### 6.2 AirData 计算

```cpp
air_velocity_ned = state_.v_ned_mps - wind_ned_mps_;
air_velocity_body = rotateNedToBody(state_.q_nb, air_velocity_ned);
airspeed = norm(air_velocity_body);
forward_speed = max(0.1, air_velocity_body.x);
alpha = atan2(air_velocity_body.z, forward_speed) - zero_lift_alpha;
beta = asin(clamp(air_velocity_body.y / max(airspeed, eps), -1.0, 1.0));
qbar = 0.5 * rho * airspeed * airspeed;
```

注意：

- 包线判断基于相对空气速度，而不是地速。
- 侧风、顺风、逆风都必须通过 `wind_ned_mps_` 影响空速和侧滑。
- `airspeed` 接近 0 时必须防 NaN。

### 6.3 包线状态机

```mermaid
stateDiagram-v2
    [*] --> Normal
    Normal --> PreStall: alpha > alpha_pre or qbar low
    PreStall --> Normal: alpha < alpha_recover and authority ok
    PreStall --> Stall: alpha > alpha_crit for dwell
    Stall --> Recovery: alpha < alpha_recover and airspeed ok
    Recovery --> Normal: recovery dwell reached
    Stall --> DeepStall: high pitch + low airspeed + high sink
    Stall --> Spin: high alpha + high beta + roll/yaw coupling
    DeepStall --> Recovery: nose down + airspeed restored
    Spin --> Recovery: alpha/beta reduced
    Normal --> Impact: ground contact
    PreStall --> Impact: ground contact
    Stall --> Impact: ground contact
    DeepStall --> Impact: ground contact
    Spin --> Impact: ground contact
    Recovery --> Impact: ground contact
```

迁移条件建议：

- `Normal -> PreStall`：`abs(alpha) > alpha_pre_stall` 或 `control_authority < 0.85` 持续 `pre_stall_dwell_s`。
- `PreStall -> Stall`：`abs(alpha) > alpha_crit` 或 `qbar < qbar_min` 持续 `stall_dwell_s`。
- `Stall -> DeepStall`：pitch 高、空速低、sink rate 持续增大，持续 `deep_stall_dwell_s`。
- `Stall -> Spin`：`abs(beta) > beta_spin` 且 roll/yaw 耦合持续 `spin_dwell_s`。
- `Stall/DeepStall/Spin -> Recovery`：`abs(alpha) < alpha_recover`、空速恢复、控制权恢复。
- `Recovery -> Normal`：恢复条件持续 `recovery_dwell_s`。

状态机必须有滞回：

- 进入失速使用 `alpha_crit`。
- 恢复使用更低的 `alpha_recover`。
- 进入和退出都需要持续时间。

### 6.4 控制权衰减

```cpp
double qbar_factor = smoothstep(qbar_min, qbar_nominal, aero_.qbar);
double alpha_factor = 1.0 - smoothstep(alpha_pre, alpha_deep, std::abs(aero_.alpha_rad));
double state_factor = factorFor(aero_.envelope_state);

aero_.control_authority = clamp(qbar_factor * alpha_factor * state_factor,
                                cfg_.control_authority_min,
                                1.0);
```

推荐状态系数：

| 状态 | state factor |
| --- | ---: |
| Normal | 1.00 |
| PreStall | 0.60-0.90 |
| Stall | 0.20-0.50 |
| DeepStall | 0.05-0.20 |
| Spin | 0.05-0.15 |
| Recovery | 0.40-0.80 |

### 6.5 CTBR 输入有效化

```cpp
effective.roll_rate_radps =
    requested.roll_rate_radps * aero_.control_authority + wing_drop_roll_rate;

effective.pitch_rate_radps =
    requested.pitch_rate_radps * aero_.control_authority + nose_drop_pitch_rate;

effective.yaw_rate_radps =
    requested.yaw_rate_radps * aero_.control_authority + spin_yaw_rate;
```

扰动要求：

- 由 entity id、初始位置或配置 seed 派生。
- 同一场景多次运行结果一致。
- 不使用不可控随机数。
- wing drop、nose drop、spin yaw 只在对应包线状态下叠加。

### 6.6 气动力和力矩

第一版使用分段气动曲线：

```cpp
cl = liftCoefficient(alpha);
cd = dragCoefficient(alpha, beta);
cm = pitchMomentCoefficient(alpha);
```

建议曲线：

- `CL(alpha)`：线性段上升，超过 `alpha_crit` 后下降到 `cl_deep_stall`。
- `CD(alpha, beta)`：基础阻力 + alpha 平方项 + 失速阻力 + 侧滑阻力。
- `Cm(alpha)`：失速后给 nose-down moment；deep stall 下可减弱 nose-down，表现恢复困难。
- `Cl(beta, p)` / `Cn(beta, r)`：第一版可简化为 deterministic 的 wing drop 和 spin yaw rate，后续再引入完整角动力学。

如果当前不引入完整转动惯量，`Cm` 可先转为额外 pitch rate。最终版本建议扩展 `Px4CtbrState`：

```cpp
px4_ctbr::Vec3 omega_body_radps {0.0, 0.0, 0.0};
```

再通过惯量矩阵积分真实角速度。

### 6.7 坠毁结果

`applyGroundContact()` 不再只返回 crash bool，而是调用模型评估：

```cpp
CrashOutcome outcome = model_.evaluateCrashContact(ground_elevation_m,
                                                   roll_deg,
                                                   pitch_deg);
```

结果处理：

```cpp
switch (outcome.severity) {
case CrashSeverity::SafeLanding:
    constrainToAltitudeFloor();
    stopMotion();
    break;
case CrashSeverity::HardLanding:
case CrashSeverity::Damaged:
    constrainToAltitudeFloor();
    stopMotion();
    emitDamageEvent(outcome);
    break;
case CrashSeverity::Destroyed:
    markCrashed(outcome);
    break;
default:
    break;
}
```

撞击能量：

```cpp
impact_energy_j =
    0.5 * mass_kg * (vertical_speed_mps * vertical_speed_mps
    + horizontal_weight * horizontal_speed_mps * horizontal_speed_mps);
```

坠毁原因优先级：

1. `building_collision`
2. `terrain_collision`
3. `stall_impact`
4. `spin_impact`
5. `hard_landing`
6. `rollover`

## 7. 文件修改清单

### 7.1 `Px4CtbrSixDofModel.h`

新增：

- `FlightEnvelopeState`
- `CrashSeverity`
- `Px4CtbrAeroState`
- `Px4CtbrEnvelopeTimers`
- `CrashOutcome`
- `aeroState() const`
- `crashOutcome() const`
- `evaluateCrashContact(...)`

可选扩展：

- `Px4CtbrState::omega_body_radps`

### 7.2 `Px4CtbrSixDofModel.cpp`

重构：

- `integrateSingleStep()`

新增：

- `computeAirData()`
- `updateEnvelopeState(double dt_s)`
- `updateControlAuthority()`
- `effectiveInput(const Px4CtbrInput&)`
- `computeForceMoment(const Px4CtbrInput&)`
- `liftCoefficient(double alpha)`
- `dragCoefficient(double alpha, double beta)`
- `pitchMomentCoefficient(double alpha)`
- `deterministicDisturbance(...)`
- `evaluateCrashContact(...)`

降级：

- `integrateFixedWingStallGlide()` 不再作为主失速路径，仅保留为兼容和过渡。

### 7.3 `iagnt_dynamics_px4_ctbr.h/.cpp`

调整：

- `step()` 中删除独立主导的 wind stall/zero thrust stall 脚本式分支。
- 风、零推力、大姿态请求只作为模型输入条件，不直接决定滑翔脚本。
- 接地后读取 `CrashOutcome`。
- `markCrashed()` 接收 `CrashOutcome`，输出 `cause / severity / impact_energy`。

### 7.4 `iagnt_dynamics_px4_ctbr.json`

新增：

- `fixed_wing_aero`
- `fixed_wing_envelope`
- `crash_model`

保留：

- 现有 `fixed_wing_*` 平铺字段。
- 现有 crash reserved 位和前端显示合同。

## 8. 对外输出契约

建议每帧或调试事件至少能输出：

```json
{
  "envelopeState": "Stall",
  "airspeedMps": 9.2,
  "alphaDeg": 17.5,
  "betaDeg": 4.1,
  "stallMargin": -0.18,
  "controlAuthority": 0.31,
  "sinkRateMps": 6.4,
  "crashSeverity": "None",
  "crashCause": ""
}
```

坠毁事件输出：

```json
{
  "event": "ground_contact_crash",
  "cause": "stall_impact",
  "severity": "Destroyed",
  "impactEnergyJ": 320.5,
  "verticalSpeedMps": 11.2,
  "horizontalSpeedMps": 18.0,
  "attitude": {
    "rollDeg": 62.0,
    "pitchDeg": -18.0,
    "azimuthDeg": 91.0
  }
}
```

## 9. 分阶段实施计划

### 阶段 1：可观测气动状态

- 抽出 `computeAirData()`。
- 保存并输出 `Px4CtbrAeroState`。
- 加入最小单元测试和调试日志。

### 阶段 2：包线状态机和控制权衰减

- 引入 `FlightEnvelopeState`。
- 实现 dwell time 和 hysteresis。
- 将 CTBR 输入转为 effective input。
- 让持续大 pitch/roll 不再被完全执行。

### 阶段 3：失速后气动力和扰动

- 分段实现 `CL/CD/Cm`。
- 增加 deterministic wing drop、nose drop、spin yaw。
- 将 wind stall、zero thrust stall 迁入统一包线模型。

### 阶段 4：坠毁结果分级

- 引入 `CrashOutcome`。
- 扩展 `applyGroundContact()`。
- 保持 `reserved === 5` 兼容，同时输出原因和严重等级。

### 阶段 5：验收矩阵和调参

- 增加单元测试和集成场景。
- 固化 deterministic replay。
- 后续再与 PX4 SITL、JSBSim 或飞参日志对照校准。

## 10. 验收标准

- 持续大 pitch 输入会进入 `PreStall -> Stall`，控制权下降，下沉增加，不再无限抬头乱动。
- 持续大 roll 在低速或高载荷下会进入 `Stall` 或 `Spin` 倾向，实际 roll rate 低于请求值。
- 高空失速有机会恢复。
- 低空失速会接地并输出 `stall_impact`。
- 安全降落不会被误判为 destroyed。
- 硬着陆、损伤、摧毁能按速度、姿态和能量分级。
- 同一输入和同一 seed 的回放结果一致。
