# PX4 CTBR 制导插件核心逻辑文档

## 1. 总体架构

制导插件的核心逻辑由三个模块组成：

- **状态机**（AgentManager）：管理每个 agent 的阶段切换
- **制导控制器**（GuidanceController）：将航点信息转换为 CTBR 四维指令
- **速率限制器**（applyRateLimiter）：平滑指令变化，防止阶跃

```
遥测数据 → 状态机判断阶段 → 制导控制器计算指令 → 速率限制器平滑 → CTBR 输出
```

---

## 2. 状态机

### 2.1 阶段定义

| 阶段 | 含义 | 触发条件 | 出口 |
|------|------|---------|------|
| Idle | 初始状态 | 程序启动 | → TakingOff |
| TakingOff | 爬升至初始高度 | 高度 >= takeoff_alt_m | → EnRoute |
| EnRoute | 航点巡航 | 到达当前航点（含 fly-through） | → Holding / Landing / Orbiting |
| Holding | 航点停留 | hold_s 秒到期 | → EnRoute（下一航点） |
| Landing | 进近降落 | 高度 <= 2m | → Complete |
| Orbiting | 终点盘旋 | 永不退出（需 Ctrl+C 或外部终止） | 无 |
| Complete | 任务结束 | - | 停止发送指令 |

### 2.2 阶段切换规则

```
Idle ────────► TakingOff ──(高度达到)──► EnRoute ──(到达航点)──┬─ hold_s>0 ──► Holding ──(计时到)──┐
                                                              │                              │
                                                              └─ wp++ ────────────────────────┘
                                                                      │
                                                           ┌──────────┴──────────┐
                                                           │                     │
                                                      loop=true           land_at_end
                                                           │                     │
                                                      wp=0, EnRoute         Landing ──(h<=2m)──► Complete
                                                                                  land=false
                                                                                     │
                                                                                 Orbiting
```

### 2.3 Idle → TakingOff

agent 加载后处于 Idle。首次 computeAllCommands 时自动推进到 TakingOff，无额外条件。

### 2.4 TakingOff → EnRoute

为固定翼设计的起飞阶段：以当前位置为水平基准，将 takeoff_alt_m 设为虚拟航点高度。制导控制器正常输出 CTBR 指令（爬升或下降）。

**特别注意**：推进条件是高度 >= takeoff_alt_m - acceptance_alt_m，是大于等于判断而非等值判断。飞机初始高度高于目标时自动跳过此阶段。

### 2.5 EnRoute 航点到达判断

采用双重判定机制：

**条件 A（精准到达）**：水平距离 < acceptance_radius_m 且 高度差 < acceptance_altitude_m。

**条件 B（fly-through，仅固定翼）**：当飞机飞过航点最近点后自动接受。判断逻辑如下：

```
curDist = 当前位置到航点的距离

if curDist < closestWpDistM:
    closestWpDistM = curDist        // 记录最近距离

if closestWpDistM < acceptanceRadius × 3.0
   and curDist > closestWpDistM × 1.1 + 5.0:
    触发到达                          // 已经飞过最近点，正在远离
```

最近距离 closestWpDistM 在切换到新航点时重置为极大值。

### 2.6 EnRoute → Landing / Orbiting 分流

最后一个航点到达后：

- `loop_waypoints = true`：索引回零，继续 EnRoute
- `land_at_end = true`：进入 Landing
- 其余情况：进入 Orbiting

### 2.7 Landing 阶段

在飞机当前航向前方投影一个虚拟降落点：

```
d_north = cos(yaw) × approach_dist
d_east  = sin(yaw) × approach_dist
landWp.lon = current_lon + d_east / (R_earth × cos(lat))
landWp.lat = current_lat + d_north / R_earth
landWp.alt = 0.5
```

制导控制器正常输出指令引导飞机向该点飞行。当高度 <= 2m 时判定着陆完成，进入 Complete。

### 2.8 Orbiting 盘旋阶段

以最后一个航点为圆心持续盘旋。逻辑在 4.3 节详述。

---

## 3. 制导控制器

### 3.1 统一接口

```cpp
CtbrCommand compute(AgentState state, Waypoint target, string vehicleType);
bool waypointReached(AgentState state, Waypoint target, double radius, double altMargin);
```

`compute` 根据 vehicleType 分发到固定翼或多旋翼的实现。

`waypointReached` 使用 haversine 距离公式判断航点水平到达，加上绝对高度差判断。

### 3.2 固定翼制导（Bank-to-Turn + Pitch-for-Altitude + Thrust-for-Speed）

三个通道解耦计算，各自独立。

#### 通道 1：滚转（Heading Control）

**步骤**：

1. 计算当前点到目标航点的 NED 位置差 (dx_north, dy_east)，得出方位角 bearing_deg
2. 计算航向误差：`bearing_err_deg = angleDiffDeg(bearing_deg, state.yaw_deg)`
3. 目标滚转角：`roll_cmd = clamp(bearing_err × roll_heading_gain, -max_bank_deg, +max_bank_deg)`
4. 距离 < 20m 时线性衰减滚转角以避免在航点上方振荡
5. 滚转角速率：`roll_rate = clamp((roll_cmd - state.roll) × deg2rad × attitude_gain, -max_roll_rate, +max_roll_rate)`

#### 通道 2：俯仰（Altitude Control）

**步骤**：

1. 高度误差：`alt_err = target.alt - state.alt`
2. 目标俯仰角：`pitch_cmd = clamp(alt_err × pitch_altitude_gain, -max_pitch_deg, +max_pitch_deg)`
3. 转弯升力补偿：当飞机处于滚转状态时，升力的垂直分量 = cos(roll) × L。为了维持高度，需要额外抬头。补偿量 = (1/cos(roll) - 1) × 5.0 度
4. 俯仰角速率：`pitch_rate = clamp((pitch_cmd - state.pitch) × deg2rad × attitude_gain, -max_pitch_rate, +max_pitch_rate)`

#### 通道 3：推力（Speed Control）

**步骤**：

1. 空速误差：`speed_err = cruise_airspeed - state.speed`
2. 基础推力：`thrust = cruise_thrust + speed_err × speed_thrust_gain`
3. 下限保护：`thrust >= 0.3`（避免失速）
4. 下降优化：当 alt_err < -10m 时额外减推力 0.05
5. 最终限幅：`thrust ∈ [0.15, max_thrust_norm]`

#### 偏航通道

仅作为小增益阻尼辅助，增益为主航向通道的 0.4 倍。固定翼主要依赖 bank-to-turn，偏航仅辅助飞机自然对准。

### 3.3 多旋翼制导（Position → Velocity → Attitude → Rate 级联）

保留作为兼容，核心设计：

**航向控制**：yaw_rate = bearing_err × yaw_gain，靠近时降增益。

**前向速度控制**：
- 目标速度 = min(max_speed, distance × position_gain)，靠近时自动减速
- 速度误差投影到机体前向和侧向
- 前向加速度需求 → pitch_cmd = atan(accel / g)
- 侧向加速度需求 → roll_cmd = -atan(accel / g) + 协调转弯补偿

**高度控制**：
- thrust = hover_thrust + kp × alt_err - kd × vert_speed
- 倾斜补偿：thrust /= cos(pitch) × cos(roll)

---

## 4. 速率限制器

### 4.1 设计目的

防止 CTBR 指令在相邻周期之间发生阶跃变化，模拟真实飞控的指令平滑特性。

### 4.2 核心公式

```cpp
slew_thrust = 0.5 / s    // 推力最多每秒变化 0.5
slew_rate   = 4.0 rad/s² // 角速率最多每秒变化 4 rad/s

dt_effective = dt × simSpeed

out.thrust = clamp(target.thrust,
                   prev.thrust - slew_thrust × dt_clamped,
                   prev.thrust + slew_thrust × dt_clamped)
```

四个通道独立限速。dt_clamped 上限 0.5s，防止长时间暂停后恢复时的阶跃。

### 4.3 倍速自适应

通过 getRunningSpeed 接口获取仿真倍速 multiplier。在 computeAllCommands 入口处计算有效 dt：

```cpp
dt = (cycle - lastCycleWithCmd) × 0.1 × simSpeed
```

仿真 10x 时，dt 放大 10 倍，速率限制器相应放大放行阈值，确保制导指令能跟上加速后的飞机状态变化。

---

## 5. 盘旋逻辑（Orbiting）

### 5.1 盘旋圆心

以 waypoints 数组的最后一个航点作为圆心。

### 5.2 盘旋策略

```
1. 计算到圆心的距离 dist 和方位 bearing
2. 目标切线航向 = bearing + 85°（右盘旋，略微内收）
3. 切线航向误差 → 目标滚转角（增益为正常巡航的 0.5 倍）
4. 距离修正：
   - dist > 500m：额外右坡 3°，向圆心内收
   - dist < 200m：额外左坡 3°，向圆外扩展
   → 稳定在 200~500m 范围自动调节
5. 高度：维持圆心高度
6. 速度：维持 cruise_airspeed
```

---

## 6. CTBR 指令输出格式

制导指令通过 HTTP POST 发送到 gaeactor-hub 的 /PoiCmd 接口：

```json
{
  "patternId": "test",
  "agentId": "233234620942290997",
  "recordSig": "sr_xxx",
  "parameters": [{
    "axnKeyword": "px4ctbr_manual_ctbr",
    "axnVars": ["{\"thrust\":0.55,\"roll_rate\":0.1,\"pitch_rate\":0.05,\"yaw_rate\":0.0}"]
  }]
}
```

注意 axnVars 是单一字符串条目，内含完整的 JSON 对象，四个键值对为：
- `thrust`：归一化推力 [0, 1]
- `roll_rate`：滚转角速率 rad/s
- `pitch_rate`：俯仰角速率 rad/s
- `yaw_rate`：偏航角速率 rad/s

该格式映射到动力学插件中 mode 60 (ManualPx4Ctbr) 的 prepare_mode 调用。

---

## 7. 主循环流程

```
1. 每 2 秒查询 /getRunningSpeed，获取仿真状态和倍速
2. 每 100ms 轮询 /AgentRuntimeState，获取各 agent 位置、姿态、速度
3. 调用 AgentManager::updateTelemetry() 更新内部状态
4. 调用 AgentManager::computeAllCommands() 计算当前指令
5. 将指令通过 POST /PoiCmd 发送
6. 每 10 秒打印一轮状态日志
```

---

## 8. 数据类型

### AgentState
| 字段 | 类型 | 来源 |
|------|------|------|
| lon_deg | double | /AgentRuntimeState → position.lon |
| lat_deg | double | position.lat |
| alt_m | double | position.alt |
| roll_deg | double | attitude.roll |
| pitch_deg | double | attitude.pitch |
| yaw_deg | double | attitude.yaw |
| speed_mps | double | speed |
| prev_alt_m | double | 上一周期的 alt_m，用于估算垂直速度 |

### CtbrCommand
| 字段 | 范围 | 含义 |
|------|------|------|
| thrust_norm | [0, 1] | 归一化推力 |
| roll_rate_radps | [-max, +max] | 滚转角速率 |
| pitch_rate_radps | [-max, +max] | 俯仰角速率 |
| yaw_rate_radps | [-max, +max] | 偏航角速率 |

### Waypoint
| 字段 | 含义 |
|------|------|
| lon_deg | 经度 |
| lat_deg | 纬度 |
| alt_m | 目标高度（米） |
| hold_s | 到达后悬停时间（秒） |

### GuidanceGains
| 参数 | 默认 | 作用 |
|------|------|------|
| roll_heading_gain | 0.8 | 航向误差→滚转角系数 |
| max_bank_deg | 35 | 最大滚转角 |
| pitch_altitude_gain | 0.3 | 高度误差→俯仰角系数 |
| max_pitch_deg | 15 | 最大俯仰角 |
| attitude_gain | 3.0 | 姿态误差→角速率系数 |
| yaw_gain | 1.5 | 偏航误差→偏航角速率系数 |
| cruise_airspeed_mps | 25 | 目标巡航空速 |
| cruise_thrust_norm | 0.55 | 巡航基准推力 |
| speed_thrust_gain | 0.02 | 空速误差→推力系数 |
| max_yaw_rate_radps | 1.5 | 偏航角速率上限 |
| max_pitch_rate_radps | 1.5 | 俯仰角速率上限 |
| max_roll_rate_radps | 2.0 | 滚转角速率上限 |

---

## 9. 集成到动力学内部

将制导逻辑内嵌到动力学插件中，每步直接调用，无需经过 HTTP。

### 9.1 依赖文件

以下文件可直接移入动力学项目：

| 文件 | 作用 | 外部依赖 |
|------|------|---------|
| `guidance_types.h` | 数据类型和数学工具 | 无 |
| `guidance_controller.h/.cpp` | 制导控制器 | guidance_types.h |
| `agent_manager.h/.cpp` | 状态机和速率限制器 | guidance_controller, config |
| `config.h/.cpp` | JSON 配置加载 | third_party/nlohmann/json.hpp |

这四个模块形成完整的闭环逻辑，零系统 I/O 依赖。

### 9.2 初始化

动力学插件初始化时：

```
1. 加载 JSON 配置（或从插件参数读取航点）
2. 创建 AgentManager 实例
3. 调用 agentMgr.loadAgent() 为每个受控实体注册航点
```

```cpp
auto cfg = loadConfig("waypoints.json");
AgentManager mgr(cfg.guidance_gains, cfg.acceptance_radius_m, cfg.acceptance_altitude_m);
for (auto& ac : cfg.agents)
    mgr.loadAgent(ac);
```

### 9.3 每步调用

动力学 step() 函数内，在处理完物理积分后：

```
step(dt):
    1. 对每个受控 agent：
       a. 从内部状态提取 AgentState
       b. 填充 lon, lat, alt, roll, pitch, yaw, speed
       c. 设置 prev_alt_valid 和 prev_alt_m（垂直速度估算用）

    2. mgr.updateTelemetry(states, cycle)
       mgr.setSimSpeed(speedMultiplier)
       auto cmds = mgr.computeAllCommands(cycle)

    3. 对每个返回的 AgentCmd：
       将 cmd.ctbr 写入 Px4CtbrInput 结构体
       调用 prepare_mode(60, params)
```

### 9.4 状态从动力学提取

动力学内部已有位置、姿态、速度数据，直接填充 AgentState 即可：

```cpp
AgentState st;
st.lon_deg = m_model.longitude_deg();
st.lat_deg = m_model.latitude_deg();
st.alt_m   = m_model.altitude_m();
st.roll_deg  = m_euler_deg.x;   // FRD roll
st.pitch_deg = m_euler_deg.y;   // FRD pitch
st.yaw_deg   = m_euler_deg.z;   // FRD yaw (azimuth)
st.speed_mps = m_ground_speed;  // 或 body_speed 分量

// 垂直速度估算
st.prev_alt_m = m_last_alt_m;
st.prev_alt_valid = m_last_alt_valid;
m_last_alt_m = st.alt_m;
m_last_alt_valid = true;
```

### 9.5 指令应用到动力学

制导输出的 CtbrCommand 直接映射到 Px4CtbrInput：

```cpp
Px4CtbrInput input;
input.thrust_norm      = cmd.ctbr.thrust_norm;
input.roll_rate_radps  = cmd.ctbr.roll_rate_radps;
input.pitch_rate_radps = cmd.ctbr.pitch_rate_radps;
input.yaw_rate_radps   = cmd.ctbr.yaw_rate_radps;

// 调用 mode 60 处理
m_model.prepare_mode(60, input);
```

### 9.6 倍速自适应

动力学插件通常不需要关心仿真倍速，但如果框架提供了该信息：

```cpp
agentMgr.setSimSpeed(simSpeedMultiplier);
```

速率限制器会根据倍速自动调整限制阈值，防止倍速变化时的姿态振荡。如果不提供倍速信息，默认 1.0（不退化为过慢限制）。

### 9.7 任务完成检测

`agentMgr.allMissionsComplete()` 返回 true 时，所有 agent 已完成全部航点或进入长期盘旋。调用方可停止制导指令下发，或继续保持盘旋阶段（Orbiting 永不退出）。

### 9.8 完整集成伪代码

```cpp
// 初始化
loadConfig("mission.json");
AgentManager mgr(gains, radius, altMargin);
for (auto& ac : config.agents)
    mgr.loadAgent(ac);

int cycle = 0;
// step 内
while (!mgr.allMissionsComplete()) {
    // 物理积分（动力学已有逻辑）
    integratePhysics(dt);

    // 状态提取
    std::unordered_map<string, AgentState> states;
    for (auto& agent : m_agents) {
        AgentState st;
        fillFromDynamics(agent, st);  // 见 9.4 节
        states[agent.id] = st;
    }

    // 制导计算
    mgr.updateTelemetry(states, ++cycle);
    mgr.setSimSpeed(getSimMultiplier());
    auto cmds = mgr.computeAllCommands(cycle);

    // 指令注入
    for (auto& [id, cmd] : cmds) {
        auto& agent = findAgent(id);
        agent.setCtbrInput(cmd.ctbr);  // 见 9.5 节
    }
}
```
