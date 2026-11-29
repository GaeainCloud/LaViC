# PX4 CTBR 六自由度简化模型架构开发说明

面向 issue：MIR-100 `px4版本ctbr动力学构建`

本文档目标是把“PX4 手动 CTBR 输入 + 重力/阻力 + gaeactor-dynamics 插件集成”细化到开发 Agent 可直接落地实现的粒度。建议第一版实现为一个独立动力学插件：`iagnt_dynamics_px4_ctbr`。

## 1. 语义边界

### 1.1 PX4 CTBR 输入语义

CTBR 在本模型中定义为：

- `C`: control input，由外部模式/脚本写入插件；
- `T`: thrust，归一化推力；
- `B`: body；
- `R`: rates，机体系角速度。

PX4 官方 `VehicleRatesSetpoint` 定义：

- `roll/pitch/yaw` 是 FRD 机体系角速度设定，单位 `rad/s`。
- `thrust_body` 是 body NED/FRD 机体系归一化推力，范围 `[-1, 1]`。
- 多旋翼通常使用 `thrust_body = [0, 0, -throttle]`。
- 固定翼通常使用 `thrust_body = [throttle, 0, 0]`。

参考：

- PX4 VehicleRatesSetpoint: https://docs.px4.io/main/en/msg_docs/VehicleRatesSetpoint
- PX4 Multicopter Acro: https://docs.px4.io/main/en/flight_modes_mc/acro
- PX4 Fixed-wing Acro: https://docs.px4.io/main/en/flight_modes_fw/acro
- PX4 Offboard: https://docs.px4.io/main/en/flight_modes/offboard

关键结论：

- `roll/pitch/yaw` 不是目标欧拉角，而是角速度。
- 摇杆回中只表示角速度设定回到 0，不表示姿态自动回正。
- 姿态应由 body rates 积分得到；平动由当前姿态下推力方向、重力、阻力决定。

### 1.2 第一版目标

第一版只解决“控制语义正确、稳定、可测试”的简化六自由度，不追求完整气动：

- 支持 6 个状态自由度：位置 3 轴、速度 3 轴、姿态 3 轴。
- 姿态内部使用四元数，输出时转换为 `roll/pitch/azimuth`。
- 内部坐标统一使用局部 NED + 机体 FRD。
- 平动包含重力、推力、线性/二次阻力。
- 多旋翼作为主验收模式。
- 固定翼可在同一框架内支持 thrust-x；如果需要平飞，必须启用简化升力，否则会表现为“有前向推力的弹道体”。

## 2. 当前代码约束

### 2.1 插件接口

`DynamicsBase::step()` 是动力学单步更新接口：

- 证据：`LaViC-Mono/GaeactorEngineDynaModex/dyniel/instagent/DynamicsBase.h:199`
- 输出字段：`lon/lat/hgt/ref/roll/pitch/azimuth`

`DynamicsInterface::create_plugin()` 是 Qt 插件创建入口：

- 证据：`LaViC-Mono/GaeactorEngineDynaModex/dyniel/instagent/DynamicsInterface.h:13`

已有插件模板 `iagnt_dynamics_foo` 使用：

- `Q_PLUGIN_METADATA(... FILE "iagnt_dynamics_foo.json")`
- `Q_INTERFACES(iagnt::DynamicsInterface)`
- 证据：`LaViC-Mono/GaeactorEngineDynaModex/dyniel/instagent-plugins-dynamics/iagnt_dynamics_foo/iagnt_dynamics_foo.h:11`

### 2.2 调用路径

每个 tick 中，框架先调用当前动力学 `step()`，随后调用 `prestep()`：

- 证据：`LaViC-Mono/GaeactorEngineDynaModex/dyniel/instagent/Instagent.cpp:1596`
- 证据：`LaViC-Mono/GaeactorEngineDynaModex/dyniel/instagent/Instagent.cpp:1604`

`DynamicsBase::prestep()` 默认空实现：

- 证据：`LaViC-Mono/GaeactorEngineDynaModex/dyniel/instagent/DynamicsBase.cpp:825`

所以新插件必须实现 `prestep()`，否则传感器预测路径、碰撞预测、显示预测会缺失。

### 2.3 配置加载

想定中的 `dynSettings` 会覆盖插件默认设置，然后再调用 `initialize()`：

- 证据：`LaViC-Mono/GaeactorEngineDynaModex/dyniel/instagent/Instagent.cpp:3414`
- 证据：`LaViC-Mono/GaeactorEngineDynaModex/dyniel/instagent/Instagent.cpp:3447`

新插件应在 `initialize()` 中读取 `plugin_default_settings()["dynSettings"]`，不要在构造函数中读取业务参数。

### 2.4 高倍速风险

`runtime_delta_t()` 只做绝对值和最小值保护，不做最大步长限制：

- 证据：`LaViC-Mono/GaeactorEngineDynaModex/dyniel/instagent/Instagent.cpp:3615`

新模型必须自己拆分物理子步：

```cpp
const double dt = agent()->runtime_delta_t();
const int n = std::max(1, static_cast<int>(std::ceil(dt / cfg_.physics_substep_dt_max)));
const double h = dt / n;
for (int i = 0; i < n; ++i) {
    model_.integrate(h, current_input_);
}
```

## 3. 插件架构

### 3.1 模块图

```mermaid
flowchart TD
    A[Instagent tick] --> B[iagnt_dynamics_px4_ctbr::step]
    B --> C[读取 runtime_delta_t]
    C --> D[Px4CtbrSixDofModel::integrate 子步循环]
    D --> E[姿态四元数积分]
    D --> F[推力/重力/阻力/升力合力]
    D --> G[速度/位置积分]
    G --> H[LLA/NED 转换]
    H --> I[回写 lon/lat/hgt/roll/pitch/azimuth]
    A --> J[iagnt_dynamics_px4_ctbr::prestep]
    J --> K[复制模型快照并前推]
    K --> L[agent()->update_prestep_waypoint]
```

### 3.2 文件落点

新增目录：

```text
LaViC-Mono/GaeactorEngineDynaModex/dyniel/instagent-plugins-dynamics/iagnt_dynamics_px4_ctbr/
```

新增文件：

```text
CMakeLists.txt
iagnt_dynamics_px4_ctbr.h
iagnt_dynamics_px4_ctbr.cpp
iagnt_dynamics_px4_ctbr.json
Px4CtbrSixDofModel.h
Px4CtbrSixDofModel.cpp
Px4CtbrMath.h
```

修改：

```text
LaViC-Mono/GaeactorEngineDynaModex/dyniel/instagent-plugins-dynamics/CMakeLists.txt
```

在末尾加入：

```cmake
add_subdirectory(iagnt_dynamics_px4_ctbr)
```

## 4. 数据模型

### 4.1 坐标约定

内部统一：

- 世界局部系：NED，`x=north, y=east, z=down`，单位 m。
- 机体系：FRD，`x=front, y=right, z=down`，单位 m。
- 姿态：`q_nb` 表示 body 到 NED 的旋转，即 `v_ned = R_nb * v_body`。
- Gaeactor 输出：`hgt` 是高度向上为正；因此 `p_ned.z = -hgt_delta`。

坐标转换建议使用已有 `InstagentUtilities`：

- `lonlat2xy()` 返回 `x` 对应纬度方向，`y` 对应经度方向；实现见 `InstagentUtilities.cpp:32`。
- 对 NED 可映射为：`north = x`，`east = y`。
- `xy2lonlat(north, east, origin_lon, origin_lat, lon, lat)` 可把 NED 平面位置转回经纬度。

### 4.2 配置结构

```cpp
enum class VehicleType {
    Multicopter,
    FixedWing
};

struct Px4CtbrConfig {
    VehicleType vehicle_type = VehicleType::Multicopter;

    double mass_kg = 1.5;
    double gravity_mps2 = 9.80665;
    double max_thrust_n = 30.0;
    double hover_thrust_norm = 0.5;

    double max_roll_rate_radps = 3.141592653589793;
    double max_pitch_rate_radps = 3.141592653589793;
    double max_yaw_rate_radps = 3.141592653589793;

    double linear_drag_n_per_mps = 0.05;
    double quadratic_drag_n_per_mps2 = 0.02;

    bool fixed_wing_lift_enabled = false;
    double lift_coefficient = 0.0;
    double fixed_wing_lift_slope_per_rad = 4.5;
    double fixed_wing_zero_lift_aoa_deg = 0.0;
    double fixed_wing_stall_aoa_deg = 15.0;
    double fixed_wing_min_lift_coefficient = -0.4;
    double fixed_wing_post_stall_cl_drop_rate = 0.5;
    double fixed_wing_deep_stall_min_cl = 0.4;
    double fixed_wing_min_lift_speed_mps = 3.0;
    double fixed_wing_display_azimuth_offset_deg = 0.0;
    double wing_area_m2 = 0.0;
    double air_density_kgpm3 = 1.225;

    double fixed_wing_induced_drag_factor = 0.06;
    double fixed_wing_body_drag_coefficient = 0.0;
    double fixed_wing_stall_drag_linear_n_per_mps = 0.0;
    double fixed_wing_stall_drag_quadratic_n_per_mps2 = 0.0;

    double physics_substep_dt_max = 0.02;
    double max_runtime_dt = 60.0;

    bool clamp_input = true;
};
```

### 4.3 输入结构

```cpp
struct Px4CtbrInput {
    // Gaeactor 用户接口使用正油门；插件内部转换为 PX4 body thrust。
    double thrust_norm = 0.0;        // [0, 1]
    double roll_rate_radps = 0.0;    // body x, FRD
    double pitch_rate_radps = 0.0;   // body y, FRD
    double yaw_rate_radps = 0.0;     // body z, FRD
};
```

输入来源：

- `prepare_mode(mode=60, pjo)`：主要控制入口。
- `pjo["params"]` 支持 DoubleVector：`[thrust]`、`[thrust, roll_rate]`、`[thrust, roll_rate, pitch_rate]`、`[thrust, roll_rate, pitch_rate, yaw_rate]`；省略的角速度通道按 `0` 处理。
- `pjo["paramsObject"]` 支持 JSON object：`{"thrust":0.5,"rollRate":0.0,"pitchRate":0.0,"yawRate":0.0}`。

### 4.4 状态结构

```cpp
struct Px4CtbrState {
    double origin_lon_deg = 0.0;
    double origin_lat_deg = 0.0;
    double origin_hgt_m = 0.0;
    int ref = 0;

    Vec3 p_ned_m {0.0, 0.0, 0.0};
    Vec3 v_ned_mps {0.0, 0.0, 0.0};
    Quat q_nb {1.0, 0.0, 0.0, 0.0};

    double current_lon_deg = 0.0;
    double current_lat_deg = 0.0;
    double current_hgt_m = 0.0;
};
```

`origin_*` 在 `initialize()` 或第一次 `step()` 时设置为初始输入位置。后续内部只积分 `p_ned_m`，输出时再转换为经纬高，减少高倍速下经纬度重复转换误差。

## 5. 数学模型

### 5.1 姿态积分

输入角速度：

```text
omega_body = [p, q, r] = [roll_rate, pitch_rate, yaw_rate]
```

固定翼运行态下，前端可见机头/机翼模型的横滚正方向与内部 FRD 右手系 `p` 轴相反。为了让 `roll_rate > 0` 的可见左倾与升力侧向保持一致，固定翼在进入四元数积分前使用 `p = -roll_rate`，输出 `roll` 时再翻回界面约定；多旋翼保持 `p = roll_rate`。

四元数微分：

```text
q_dot = 0.5 * q_nb ⊗ [0, p, q, r]
q_next = normalize(q_nb + q_dot * dt)
```

每个子步必须 normalize。不得直接累加欧拉角再构造旋转矩阵。

### 5.2 推力

多旋翼：

```text
T = thrust_norm * max_thrust_n
F_body = [0, 0, -T]
```

说明：FRD 的 z 轴向下，向上推力为 body `-Z`。PX4 原始 `thrust_body.z` 通常为负油门；Gaeactor 用户接口保留正油门，插件内部转负 z。

固定翼：

```text
T = thrust_norm * max_thrust_n
F_body = [T, 0, 0]
```

固定翼升力使用分段失速模型：

```text
alpha = atan2(v_body_z, max(v_body_x, 0)) - fixed_wing_zero_lift_aoa

if |alpha| <= stall_aoa:
    CL = fixed_wing_lift_slope_per_rad * alpha       // 线性段
else:
    sign = sign(alpha)
    CL_stall = fixed_wing_lift_slope_per_rad * stall_aoa
    overshoot = |alpha| - stall_aoa
    CL_dropped = CL_stall - fixed_wing_post_stall_cl_drop_rate * overshoot
    CL = sign * max(CL_dropped, fixed_wing_deep_stall_min_cl)

CL = clamp(CL, fixed_wing_min_lift_coefficient, lift_coefficient)
qbar = 0.5 * rho * |v_body_x|^2
L = qbar * wing_area * CL
F_body += [0, 0, -L]
```

失速后 CL 从峰值线性下降到 deep_stall_min_cl，模拟真实翼型在失速后的升力下降。

固定翼失速状态机不只看外部 `requested_*_rate` 是否很大。小 `pitch_rate` 或小 `roll_rate`
持续累积后，也会通过实际飞行状态量进入同一套 `Normal -> PreStall -> Stall -> Recovery/DeepStall/Spin/Impact`
状态机。模型每步计算综合包线风险：

```text
envelope_risk = f(alpha, qbar, bank_angle, load_factor, stall_margin, pitch_deg)
```

其中 `pitch_pre_stall_deg`/`pitch_stall_deg` 约束长期抬头越界，
`bank_pre_stall_deg`/`bank_stall_deg` 约束长期滚转越界，
`envelope_risk_pre_stall`/`envelope_risk_stall` 约束综合风险进入 `PreStall` 和 `Stall` 的阈值。
进入 `PreStall` 后，`control_authority` 开始下降；进入 `Stall` 后，
`effective_roll_rate/effective_pitch_rate/effective_yaw_rate` 由“请求角速度 * 控制权 + 失控扰动”共同决定，
不再完整跟随外部输入。

阻力模型包含四部分：

```text
// 1. NED 粘性阻力（原有）
D_base_ned = -(v_ned * linear_drag + v_ned * quadratic_drag * |v_ned|)

// 2. 机体寄生阻力（沿 body -X）
D_parasite_body = [-qbar * wing_area * Cd0, 0, 0]

// 3. 诱导阻力（与 CL^2 成正比，沿 body -X）
D_induced_body = [-qbar * wing_area * induced_drag_factor * CL^2, 0, 0]

// 4. 失速阻力惩罚（失速时生效，线性+二次项 on body velocity）
D_stall_body = -(v_body * stall_drag_linear + v_body * stall_drag_quadratic * |v_body|)
```

固定翼不另设起飞、着陆、巡航或转弯动作模式。测试固定翼时仍使用 mode `60` 的 CTBR 输入通道，只通过 `vehicle_type=fixed_wing` 切换推力映射；升力大小由 `fixed_wing_lift_enabled`、`lift_coefficient`、`fixed_wing_lift_slope_per_rad`、`fixed_wing_zero_lift_aoa_deg`、`fixed_wing_stall_aoa_deg`、`wing_area_m2` 配置。固定翼输出方位必须直接等于内部动力学 yaw；如果想让测试实体初始机头朝 180°，应设置实体/样式的真实初始 `azimuth0`/`patternAgentAzimuth` 为 `180`，不能再靠显示偏移伪装。

mode `60` 支持部分 CTBR 数组：`[thrust]`、`[thrust, roll_rate]`、`[thrust, roll_rate, pitch_rate]` 与完整四通道都合法；数组中未传通道按 `0` 处理。

mode `999` 是 Idle 保持，不参与重力积分；多旋翼进入 Idle 时清零速度并保持当前位置。固定翼 Idle 只冻结控制输入，不清空已初始化的巡航速度，避免从想定初始速度切到首个 PoICmd 前被错误置零。若需要模拟无推力坠落，应使用 mode `60` 并显式发送低/零推力，而不是切到 Idle。固定翼无推力滑行还要求 `zero_thrust_glide_enabled=true` 且 `zero_thrust_glide_disabled=false`，默认阻断该路径。

接地坠毁由 `crash_on_ground_contact` 控制。启用后，动力学每步按当前位置查询环境高程服务；服务未接入或未返回有效高程时，使用 `ground_contact_default_elevation_m`，默认值为 `0`。高度小于等于 `ground + ground_contact_margin_m` 时先进入接地判定：地面待机、起飞、正常着陆和姿态稳定的手动控制不会进入坠毁，而是把高度钳到地面并保留后续指令输入；只有下沉速度超过 `ground_contact_crash_down_speed_mps`、水平速度超过 `ground_contact_crash_horizontal_speed_mps`，或横滚/俯仰超过 `ground_contact_safe_tilt_deg` 时，实体才清零 CTBR 输入、速度置零并进入停止步进的坠毁状态。内置 PX4 CTBR 测试想定从相对地面高度 `0` 开始，默认运行 120 秒，便于人工或接口测试 `manual_ctbr` 地面起飞。

### 5.3 重力

NED 系 z 向下：

```text
F_gravity_ned = [0, 0, mass * gravity]
```

### 5.4 水平风与阻力

当前实现支持环境服务水平风场。`iagnt_dynamics_px4_ctbr` 每步通过 `getWeather({lat,lon,alt})` 查询当前位置天气，兼容 `windSpeed`/`windDirection`、`wind_speed`/`wind_dir`，以及前端 `weatherModelVars` 中 `value` 为风速、`range` 为风向的格式。风向采用现有前端风场约定：`0°` 表示向北吹，`90°` 表示向东吹，并转换为 NED 水平风速：

```text
wind_ned = [wind_speed * cos(wind_dir), wind_speed * sin(wind_dir), 0]
v_rel_ned = v_ned - wind_ned
D_ned = -(linear_drag * v_rel_ned + quadratic_drag * |v_rel_ned| * v_rel_ned)
drift_scale = wind_drift_gain
p_ned += (v_ned + wind_ned * drift_scale) * dt
```

线性/二次阻力使用 `v_rel_ned`，因此顺风/逆风会改变阻力大小。地面轨迹额外叠加水平漂移，默认 `wind_drift_gain=1.0`，所以任意有效风速都会影响轨迹。`wind_speed=5 m/s`、`wind_dir=66°` 时，约等于北向 `2.0 m/s`、东向 `4.6 m/s`。

固定翼升力、诱导阻力、失速阻力同样使用该水平风修正后的空速。`wind_enabled=false` 时退回无风；环境服务无风字段时使用 `wind_default_speed_mps`/`wind_default_direction_deg`，默认风速为 `0`。`wind_loss_of_control_enabled=true` 且风速超过 `wind_resistance_mps` 时，动力学清零 CTBR 输入、速度置零，并发出 `wind_loss_of_control` 退出事件。

如果需要各向异性阻力，后续再把速度转到 body 系，对 x/y/z 分轴阻尼。

### 5.5 平动积分

```text
F_ned = R_nb * F_body + F_gravity_ned + D_ned
a_ned = F_ned / mass
v_ned += a_ned * dt
p_ned += v_ned * dt
```

第一版可使用半隐式欧拉：先更新速度，再更新位置。原因是实现简单，高倍速通过子步控制误差。

## 6. 类接口设计

### 6.1 `Px4CtbrSixDofModel`

```cpp
class Px4CtbrSixDofModel {
public:
    void configure(const Px4CtbrConfig& cfg);
    void resetFromLla(double lon_deg,
                      double lat_deg,
                      double hgt_m,
                      int ref,
                      double roll_deg,
                      double pitch_deg,
                      double azimuth_deg);

    void setInput(const Px4CtbrInput& input);
    void integrate(double dt_s);

    Px4CtbrState state() const;
    double speedMps() const;

    void toOutput(double& lon,
                  double& lat,
                  double& hgt,
                  int& ref,
                  double& roll,
