# GaeactorEngineV2 Development Roadmap

## Progress Update (2026-04-28)

- Completed: Task A1, Task A2, Task A3
- Completed: Task B1.1, Task B1.2, Task B1.3, Task B1.4
- Completed: Task B2, Task B3
- Remaining before Phase 1-B/1-A closeout: Task A4

> 生成日期：2026-04-27
> 目标读者：AI coding agent (Codex/Claude Code)
> 当前分支：`gaeactor-rust`

---

## 总体状态

```
主链连通度：  ████████░░  80%  (管线通了，HTTP 端点 ~85%)
实际功能度：  ███░░░░░░░  35%  (每条链都是"通了但浅")
动力学精度：  ██░░░░░░░░  20%  (16/20 插件用 generic 求解器)
Agent 子系统：█░░░░░░░░░  10%  (20+ 子系统仅覆盖 5-6 个)
```

---

## Phase 1-A：补齐缺口（让主链真正可用）

**目标**：Rust 引擎以最小精度替代 C++ 引擎，Java 后端 100% 端点可连通。

---

### Task A1：补齐缺失的 5 个 HTTP 端点

**目标文件**：
| 操作 | 文件路径 |
|------|----------|
| 修改 | `crates/gaeactor-compat-java/src/http/ingest.rs` |
| 修改 | `crates/gaeactor-compat-java/src/http/control.rs` |
| 修改 | `crates/gaeactor-compat-java/src/http/query.rs` |
| 修改 | `crates/gaeactor-compat-java/src/http/mod.rs` |
| 修改 | `crates/gaeactor-compat-java/src/dto/ingest.rs` |
| 修改 | `crates/gaeactor-compat-java/src/dto/control.rs` |
| 修改 | `crates/gaeactor-compat-java/src/dto/query.rs` |
| 修改 | `crates/gaeactor-compat-java/src/adapters/ingest.rs` |
| 修改 | `crates/gaeactor-compat-java/src/adapters/control.rs` |
| 修改 | `crates/gaeactor-compat-java/src/adapters/query.rs` |
| 修改 | `crates/gaeactor-runtime/src/state.rs` |
| 修改 | `crates/gaeactor-core/src/commands.rs` |

**A1.1 `/ExperimentData` — POST 端点**

与 `/ExperimentConfig` 类似，接收 JSON 实验数据存入 runtime。

```
1. dto/ingest.rs — 加 ExperimentDataDto { data: Value }
2. adapters/ingest.rs — 加 map_experiment_data(dto) -> ExperimentDataCommand
3. core/src/commands.rs — 加 ExperimentDataCommand { data: Value }
4. runtime/state.rs — SimulationRuntimeState 加 experiment_data: Option<Value>
5. http/ingest.rs — 加路由 handler: axum handler 接收 JSON -> adapter -> runtime
6. http/mod.rs — .route("/ExperimentData", post(...))
```

验收：`curl -X POST http://localhost:18080/ExperimentData -H "Content-Type: application/json" -d '{"data":{"key":"value"}}'` 返回 200。

**A1.2 `/updateScriptContent` — POST 端点**

接收 agentId + scriptType + content，更新 entity 的脚本存储。

```
1. dto/control.rs — 加 ScriptContentDto { agent_id, script_type, content }
2. core/src/commands.rs — 加 ScriptUpdateCommand { agent_id, script_type, content }
3. runtime/state.rs — SimulationRuntimeState 加 script_store: BTreeMap<String, BTreeMap<String, String>>
   键为 agent_id -> script_type -> content
4. runtime/commands.rs — 加 update_script_content(cmd)
5. http/control.rs — handler: 解析 dto -> adapter -> runtime.update_script_content()
6. http/mod.rs — 加路由
```

验收：`curl -X POST http://localhost:18080/updateScriptContent -H "Content-Type: application/json" -d '{"agent_id":"uav_001","script_type":"axn","content":"dyn_set_mode(3)"}'` 返回 200。

**A1.3 `/setScriptDebugMode` — POST 端点**

```
1. dto/control.rs — 加 ScriptDebugModeDto { enabled: bool, agent_id: Option<String> }
2. runtime/state.rs — SimulationRuntimeState 加 script_debug_enabled: bool, script_debug_agent_id: Option<String>
3. runtime/commands.rs — 加 set_script_debug_mode(enabled, agent_id)
4. http/control.rs — handler + 路由
```

验收：curl POST 后，后续查询 `/getRuntimeSnapshot` 能反映 debug 状态。

**A1.4 `/getScriptContent` — GET 端点**

```
1. dto/query.rs — 加 ScriptContentResponse { agent_id, scripts: BTreeMap<String, String> }
2. adapters/query.rs — 加 map_script_content() 从 runtime script_store 读取
3. http/query.rs — handler + 路由
```

验收：先 updateScriptContent → 再 getScriptContent → 返回内容一致。

**A1.5 `/PoiCmdRSA` — 补充 RSA 解密**

当前仅处理明文 JSON 和 base64-JSON。需恢复 RSA 私钥解密语义。

```
1. Cargo.toml (gaeactor-compat-java) — 加依赖: rsa = "0.9", base64 = "0.22"
2. adapters/control.rs — 加 map_poi_command_rsa(payload_base64, key_path_pem):
   a. 从 key_path_pem 读私钥文件
   b. base64 解码 payload
   c. RSA 私钥解密 (PKCS1v15)
   d. 将解密后的 JSON 反序列化为 PoiCmdDto
   e. 调用现有的 map_poi_command()
3. http/control.rs — PoiCmdRSA handler 调用新 adapter
```

注意：如果 Phase 1 不要求 RSA，可暂时维持现有 base64 方案，标记为 `// TODO: RSA decrypt`。

---

### Task A2：DynamicsHost tick loop + waypoint 更新

**目标文件**：
| 操作 | 文件路径 |
|------|----------|
| 修改 | `crates/gaeactor-runtime/src/state.rs` |
| 修改 | `crates/gaeactor-runtime/src/lifecycle.rs` |
| 修改 | `crates/gaeactor-dynamics/src/lib.rs` |

**A2.1 内部 tick loop**

在 runtime 中加一个可选的定时 tick 循环。

```rust
// crates/gaeactor-runtime/src/state.rs

pub struct SimulationRuntimeState {
    // ... existing fields ...
    pub tick_interval_ms: u64,        // 0 = disabled
    pub tick_handle: Option<tokio::task::JoinHandle<()>>,
}

// 方法:
fn start_tick_loop(&mut self) {
    let runtime = self.inner.clone();
    let interval = self.tick_interval_ms;
    if interval == 0 { return; }
    let handle = tokio::spawn(async move {
        let mut ticker = tokio::time::interval(Duration::from_millis(interval));
        loop {
            ticker.tick().await;
            let mut state = runtime.write().await;
            state.cycle_count += 1;
            // 对每个 runtime_plugin_agent 执行 DynamicsHost::execute_default_cycle
            // 发布 moves 事件到 event_batch + transmission_bus
            // 如果启用了 spatial index，触发 event detection
        }
    });
    self.tick_handle = Some(handle);
}
```

关键要求：
- tick 只对已调用 `experimentStart` 且有 agent 的情况生效
- 每次 tick 后 `cycle_count += 1`
- 执行 dynamics → 发布 `agent.movement` 事件
- progressCtrl 发送 "stop" 时停止 tick loop
- `/RunningSpeed` 修改 tick_interval_ms 后重启 tick loop

**A2.2 waypoints 更新**

```
// crates/gaeactor-dynamics/src/lib.rs

impl DynamicsHost {
    pub fn update_waypoints(
        &self,
        bindings: &AgentPluginSet,
        states: &mut BTreeMap<String, Value>,
        entity_id: &str,
        waypoints: &[Waypoint],
    ) {
        // 在 entity_id 对应的 plugin state metadata 中存储 waypoints
        // 找到 RouteFollowingPlannerPlugin 的 state key
        // 更新 waypoints 列表
    }
}
```

验收：

```rust
// crates/gaeactor-runtime/src/tests.rs 新增

#[tokio::test]
async fn test_tick_loop_moves_entity() {
    let runtime = SharedSimulationRuntime::new();
    // 1. start experiment
    // 2. load a ShipSimple agent at (0, 0, 0)
    // 3. set tick_interval_ms = 100
    // 4. wait 350ms
    // 5. 检查 entity position 已变化 (不是 0)
}
```

---

### Task A3：回放播放控制

**目标文件**：
| 操作 | 文件路径 |
|------|----------|
| 修改 | `crates/gaeactor-replay/src/session.rs` |
| 修改 | `crates/gaeactor-replay/src/lib.rs` |
| 修改 | `crates/gaeactor-runtime/src/state.rs` |

**A3.1 ReviewSession 扩展**

```rust
// crates/gaeactor-replay/src/session.rs

#[derive(Debug, Clone, PartialEq)]
pub enum PlaybackState {
    Stopped,
    Playing,
    Paused,
}

pub struct ReviewSession {
    pub record_sig: Option<String>,
    pub simid: Option<String>,
    pub loaded: bool,
    pub loaded_review_bytes: usize,
    pub control_count: usize,
    pub last_ctrltype: Option<String>,
    pub last_ctrlparam: Option<String>,

    // --- NEW ---
    pub playback_state: PlaybackState,
    pub current_frame_index: usize,
    pub playback_speed: f64,     // 1.0 = 正常, 2.0 = 2倍速
    pub total_frames: usize,
}

impl ReviewSession {
    pub fn seek_to_frame(&mut self, index: usize) {
        self.current_frame_index = index.min(self.total_frames.saturating_sub(1));
    }

    pub fn play(&mut self) { self.playback_state = PlaybackState::Playing; }
    pub fn pause(&mut self) { self.playback_state = PlaybackState::Paused; }
    pub fn stop(&mut self) {
        self.playback_state = PlaybackState::Stopped;
        self.current_frame_index = 0;
    }

    /// 返回当前帧数据（如果有）
    pub fn current_frame(&self, recorder: &ReplayRecorder) -> Option<DeltaFrame> {
        if self.playback_state == PlaybackState::Stopped { return None; }
        recorder.snapshot().get(self.current_frame_index).cloned()
    }

    /// 前进一帧，返回新帧
    pub fn advance(&mut self, recorder: &ReplayRecorder) -> Option<DeltaFrame> {
        if self.playback_state != PlaybackState::Playing { return None; }
        self.current_frame_index += 1;
        if self.current_frame_index >= self.total_frames {
            self.playback_state = PlaybackState::Stopped;
            return None;
        }
        self.current_frame(recorder)
    }
}
```

验收：

```rust
// crates/gaeactor-replay/src/tests.rs 新增

#[test]
fn test_review_seek_and_play() {
    let recorder = ReplayRecorder::new();
    for i in 0..10 {
        recorder.push_envelope(/* envelope with frame_index i */);
    }
    let mut session = ReviewSession::new();
    session.total_frames = recorder.frame_count();
    session.mark_loaded("sim_001".into(), 100);
    session.play();
    session.seek_to_frame(5);
    assert_eq!(session.current_frame_index, 5);
}
```

---

### Task A4：CI 流水线

**新建文件**：`.github/workflows/build-gaeactorv2.yml`

```yaml
name: GaeactorEngineV2 CI
on:
  push:
    branches: [gaeactor-rust, develop, main]
    paths: ['GaeactorEngineV2/**']
  pull_request:
    branches: [gaeactor-rust, develop, main]
    paths: ['GaeactorEngineV2/**']

jobs:
  check:
    runs-on: ubuntu-22.04
    defaults:
      run:
        working-directory: GaeactorEngineV2
    steps:
      - uses: actions/checkout@v4
      - uses: dtolnay/rust-toolchain@stable
      - uses: Swatinem/rust-cache@v2
        with:
          workspaces: GaeactorEngineV2
      - run: cargo fmt --check
      - run: cargo clippy --workspace -- -D warnings
      - run: cargo test --workspace
      - run: cargo build --release
```

验收：提交 PR 后，GitHub Actions 自动运行且全绿。

---

## Phase 1-B：精度提升

**目标**：提升仿真精度到有实际评估价值，补齐事件引擎空间检测。

---

### Task B1：4 个动力学手写插件

**优先级**：P0 → P1 → P2

#### B1.1（P0）Missile Targeting — 比例导引

**新建文件**：`crates/gaeactor-dynamics/src/plugins/dynamics/missile_targeting/guidance.rs`

```rust
/// 比例导引律 (Proportional Navigation)
pub struct ProportionalNavigation {
    pub nav_gain: f64,   // N, typically 3-5
}

impl ProportionalNavigation {
    pub fn new(nav_gain: f64) -> Self { Self { nav_gain } }

    /// 计算横向加速度向量
    /// target_pos: 目标位置 [lng, lat, hgt] (米制)
    /// missile_pos: 导弹位置 [lng, lat, hgt] (米制)
    /// missile_vel: 导弹速度 [vx, vy, vz] (m/s)
    /// target_vel: 目标速度 [vx, vy, vz] (m/s)
    /// 返回: 加速度 [ax, ay, az] (m/s²)
    pub fn compute_lateral_accel(
        &self,
        target_pos: [f64; 3],
        missile_pos: [f64; 3],
        missile_vel: [f64; 3],
        target_vel: [f64; 3],
    ) -> [f64; 3] {
        // LOS (Line of Sight) vector
        let los = [
            target_pos[0] - missile_pos[0],
            target_pos[1] - missile_pos[1],
            target_pos[2] - missile_pos[2],
        ];
        let range = (los[0].powi(2) + los[1].powi(2) + los[2].powi(2)).sqrt();
        if range < 0.001 { return [0.0, 0.0, 0.0]; }

        let los_unit = [los[0] / range, los[1] / range, los[2] / range];

        // Relative velocity
        let rel_vel = [
            target_vel[0] - missile_vel[0],
            target_vel[1] - missile_vel[1],
            target_vel[2] - missile_vel[2],
        ];

        // Closing velocity Vc = dot(rel_vel, los_unit) (负值表示接近)
        let vc = rel_vel[0] * los_unit[0] + rel_vel[1] * los_unit[1] + rel_vel[2] * los_unit[2];

        // LOS rate (angular velocity of LOS)
        let los_rate = [
            (rel_vel[0] - vc * los_unit[0]) / range,
            (rel_vel[1] - vc * los_unit[1]) / range,
            (rel_vel[2] - vc * los_unit[2]) / range,
        ];

        // Lateral acceleration = N * Vc * cross(los_unit, cross(los_unit, los_rate))
        // Simplified: accel = N * Vc * los_rate
        [
            self.nav_gain * vc.abs() * los_rate[0],
            self.nav_gain * vc.abs() * los_rate[1],
            self.nav_gain * vc.abs() * los_rate[2],
        ]
    }
}
```

**修改**：`crates/gaeactor-dynamics/src/plugins/dynamics/missile_targeting/mod.rs`

替换 `define_generic_dynamics_plugin!` 为手写 `ModelPlugin`：

```rust
use crate::plugins::dynamics::shared::generic_plugin::GenericDynamicsPlugin;

pub struct MissileTargetingPlugin {
    inner: GenericDynamicsPlugin,
}

impl ModelPlugin for MissileTargetingPlugin {
    fn descriptor(&self) -> PluginDescriptor { /* 同 generic，但 kind = Dynamics */ }
    fn validate_binding(&self, b: &PluginBinding) -> Result<(), PluginError> { Ok(()) }
    fn initialize_state(&self, b: &PluginBinding) -> Result<Value, PluginError> {
        let mut state = self.inner.initialize_state(b)?;
        // 初始化 tracking 字段
        let mut map: BTreeMap<String, Value> = serde_json::from_value(state)?;
        map.insert("target_position".into(), json!(null));
        map.insert("pn_guidance_active".into(), json!(false));
        Ok(serde_json::to_value(map)?)
    }
    fn execute(
        &self, binding: &PluginBinding, ctx: &PluginExecutionContext,
        state: &Value, cmd: &PluginCommand,
    ) -> Result<PluginExecutionResult, PluginError> {
        // 模式 0: 发射 (launch)
        // 模式 30: 更新目标 (从 cmd.params 中取 target_lon/lat/hgt)
        // 默认: 比例导引
        let mut result = self.inner.execute(binding, ctx, state, cmd)?;
        // 如果有目标，用 PN 计算新加速度，替代 generic 的线性运动
        // ...
        Ok(result)
    }
}
```

验收：

```rust
#[tokio::test]
async fn test_missile_hits_target() {
    let host = DynamicsHost::new();
    // 设置导弹在 (0,0,0) 以 300m/s 向东，目标在 (5000,0,0)
    // tick 50 次，delta=0.1s
    // 验证最终距离 < 10m
}
```

#### B1.2（P0）SGP4 — 卫星轨道传播

**新建文件**：`crates/gaeactor-dynamics/src/plugins/dynamics/sgp4/propagation.rs`

加 `sgp4` crate 依赖，实现 TLE 解析 + 传播。

```
Cargo.toml (gaeactor-dynamics):
  sgp4 = "0.4"

mod.rs (sgp4):
  替换 define_generic_dynamics_plugin! 为手写 ModelPlugin
  initialize_state: 从 settings 读 TLE line1/line2 -> sgp4::Elements::from_tle()
  execute: sgp4::Constants::from_elements(&elements)?.propagate(timestamp) -> 位置
```

验收：给定 ISS TLE，24h 传播后位置距参考值 < 10km。

#### B1.3（P1）Carrier-Based Aircraft — 弹射/阻拦

**新建文件**：`crates/gaeactor-dynamics/src/plugins/dynamics/carrier_based_aircraft/takeoff.rs` + `landing.rs`

弹射阶段：固定加速度 a = 30 m/s² 持续 3s（90m 甲板）直到离舰速度。
阻拦阶段：固定减速度 a = -20 m/s² 直到停稳。

验收：弹射 3s 后速度 >= 90 m/s，阻拦 5s 后速度为 0。

#### B1.4（P1）UUV Flocking — Boids 集群

**新建文件**：`crates/gaeactor-dynamics/src/plugins/dynamics/uuv_flocking/flocking.rs`

实现 Boids 三规则：分离（separation）、对齐（alignment）、凝聚（cohesion）。

验收：3 个 agent 从分散位置出发，100 tick 后两两距离 < 50m。

---

### Task B2：H3 空间事件检测

**新建文件**：`crates/gaeactor-runtime/src/spatial.rs`

```rust
use h3o::{LatLng, CellIndex, Resolution};
use std::collections::{BTreeMap, BTreeSet};

pub struct SpatialIndex {
    /// cell -> [ entity_id ... ]
    cell_entities: BTreeMap<u64, Vec<String>>,
    /// entity_id -> current cell
    entity_cell: BTreeMap<String, u64>,
    /// cell -> [ sensor_id ... ]
    cell_sensors: BTreeMap<u64, Vec<String>>,
    /// sensor_id -> [ cell ... ]
    sensor_cells: BTreeMap<String, Vec<u64>>,

    /// 空间事件类型
    current_overlaps: BTreeSet<(String, String)>, // (entity_id, sensor_id)
    resolution: Resolution,
}

impl SpatialIndex {
    pub fn new() -> Self { /* Resolution::Nine (约 0.1km²) */ }

    /// 更新实体位置
    pub fn update_entity(&mut self, id: &str, lng: f64, lat: f64) {
        let cell = LatLng::new(lat, lng).unwrap().to_cell(self.resolution).into();
        // 从旧 cell 移除
        if let Some(old) = self.entity_cell.get(id) {
            self.cell_entities.get_mut(old).unwrap().retain(|e| e != id);
        }
        // 加入新 cell
        self.entity_cell.insert(id.to_string(), cell);
        self.cell_entities.entry(cell).or_default().push(id.to_string());
    }

    /// 注册传感覆盖区域
    pub fn register_sensor(&mut self, id: &str, center_lng: f64, center_lat: f64, radius_km: f64) {
        let cells = compute_cells_in_radius(center_lng, center_lat, radius_km, self.resolution);
        for cell in &cells {
            self.cell_sensors.entry(*cell).or_default().push(id.to_string());
        }
        self.sensor_cells.insert(id.to_string(), cells);
    }

    /// 检测当前重叠 (entity 进了哪个 sensor 的范围)
    pub fn detect_events(&self) -> Vec<SpatialEvent> {
        // entity_cell ∩ sensor 覆盖的 cell → 重叠
        // 对比上一次的 current_overlaps → 生成 ADD / REMOVE / UPDATE 事件
        todo!()
    }
}
```

**修改**：`crates/gaeactor-runtime/src/lifecycle.rs`

在 `cycle()` 或 tick loop 中调用 `spatial.detect_events()` 并发布事件。

验收：

```rust
#[test]
fn test_sensor_detection_add_remove() {
    let mut spatial = SpatialIndex::new();
    spatial.register_sensor("radar_1", 121.5, 31.2, 5.0);
    spatial.update_entity("uav_1", 121.51, 31.21);
    let events = spatial.detect_events();
    assert!(events.iter().any(|e| e.event_type == "sensor.add" && e.entity_id == "uav_1"));

    spatial.update_entity("uav_1", 122.0, 31.2);
    let events = spatial.detect_events();
    assert!(events.iter().any(|e| e.event_type == "sensor.remove" && e.entity_id == "uav_1"));
}
```

---

### Task B3：回放文件持久化

**目标文件**：
| 操作 | 文件路径 |
|------|----------|
| 修改 | `crates/gaeactor-replay/Cargo.toml` |
| 修改 | `crates/gaeactor-replay/src/recorder.rs` |
| 新建 | `crates/gaeactor-replay/src/format.rs` |

```
1. Cargo.toml — 加 flate2, chrono
2. recorder.rs — ReplayRecorder 加文件输出:
   a. with_file_output(path: &Path) -> Self
   b. push_envelope() 写 ndjson 行到文件
   c. 文件格式: .ndjson.gz (ndjson + gzip)
   d. load_from_file(path: &Path) -> ReplayRecorder
3. format.rs — 定义文件格式规范
```

验收：

```rust
#[test]
fn test_recorder_file_roundtrip() {
    let dir = tempfile::tempdir().unwrap();
    let file = dir.path().join("test.ndjson.gz");
    let mut recorder = ReplayRecorder::with_file_output(&file);
    for i in 0..100 {
        recorder.push_envelope(/* ... */);
    }
    drop(recorder); // flush

    let loaded = ReplayRecorder::load_from_file(&file).unwrap();
    assert_eq!(loaded.frame_count(), 100);
}
```

---

## Phase 1-C：工程化

---

### Task C1：性能基准

**新建 crate**：`crates/gaeactor-bench/`

```toml
# crates/gaeactor-bench/Cargo.toml
[package]
name = "gaeactor-bench"
edition.workspace = true
version.workspace = true
license.workspace = true

[[bin]]
name = "bench"
path = "src/main.rs"

[dependencies]
gaeactor-runtime = { workspace = true }
gaeactor-dynamics = { workspace = true }
tokio = { workspace = true }
```

场景：1000 实体各绑一个 dynamics plugin，tick 1000 次，测量 avg/p99 tick time 和 peak memory。

```rust
// crates/gaeactor-bench/src/main.rs
fn main() {
    let runtime = SharedSimulationRuntime::new();
    // 加载 1000 ShipSimple agents
    // 设 tick_interval = 0 (最大速度)
    let start = Instant::now();
    for _ in 0..1000 {
        runtime.cycle();
    }
    let elapsed = start.elapsed();
    println!("1000 ticks: {:?} avg: {:?}/tick", elapsed, elapsed / 1000);
}
```

**主 workspace Cargo.toml 加**：`"crates/gaeactor-bench",`

---

### Task C2：Docker 化

**新建文件**：`GaeactorEngineV2/Dockerfile`

```dockerfile
FROM rust:1.85-slim-bookworm AS builder
WORKDIR /app
COPY Cargo.toml Cargo.lock ./
COPY crates/ crates/
RUN cargo build --release -p gaeactor-app

FROM debian:bookworm-slim
RUN apt-get update && apt-get install -y ca-certificates && rm -rf /var/lib/apt/lists/*
COPY --from=builder /app/target/release/gaeactor-app /usr/local/bin/
EXPOSE 18080
ENV GAEACTOR_HTTP_HOST=0.0.0.0
ENV GAEACTOR_HTTP_PORT=18080
ENTRYPOINT ["gaeactor-app"]
```

---

### Task C3：Health + Metrics

**修改**：`crates/gaeactor-app/src/http_app.rs`

加两个端点：

```rust
// /health
async fn health() -> Json<Value> {
    Json(json!({ "status": "ok", "version": env!("CARGO_PKG_VERSION") }))
}

// /metrics
async fn metrics(State(runtime): State<ClonedSharedSimulationRuntime>) -> Json<Value> {
    let snap = runtime.snapshot().await;
    Json(json!({
        "entity_count": snap.entity_count,
        "event_count": snap.event_count,
        "transmission_count": snap.transmission_count,
        "active_plugins": snap.available_plugin_count,
        "replay_frame_count": snap.replay_frame_count,
    }))
}
```

在 router 中注册：
```rust
.route("/health", get(health))
.route("/metrics", get(metrics))
```

---

## Phase 2：环境层（概述，不做详细拆分）

Phase 2 启动条件：Phase 1-A/B/C 全部完成，主链稳定运行。

| 子任务 | Crate | 核心能力 |
|--------|-------|----------|
| 环境场引擎 | `gaeactor-field` | 多层栅格 + 插值查询 |
| 火灾传播 | `gaeactor-propagation` | Rothermel 模型 |
| 光学/射频感知 | `gaeactor-sensing` | 视线 + 衰减计算 |
| FSPP 传播 | 同上 | 自由空间路径损耗 |
| RCS 建模 | 同上 | Swerling 模型 |

---

## 不做的事项

| 旧 C++ 能力 | 排除原因 |
|---|---|
| Qt GUI / Viewer / 桌面展示 | 前端由 LaViC3DWEB 替代 |
| OSG/osgEarth 3D 渲染 | 同上 |
| eCAL/iceoryx IPC | 当前单进程足够，需要时再补 |
| Simulink .dll 动态加载 | 复杂度极高，需单独立项 |
| OODA 脚本引擎完整移植 | 需脚本解析器 + BT 运行时，先不做 |
| Behavior Tree 运行时 | 同上 |
| Behavior Tree 测试迁移 | 同上 |
| Deconflictor | 独立子项目 |
| SAR / MPAR | 独立子项目 |
| Benchmark 独立工程 | 合入 gaeactor-bench bin |

---

## 开发规范

### 提交信息格式

```
<type>(<scope>): <描述>
```

类型：`feat`, `fix`, `refactor`, `test`, `ci`, `docs`
范围：对应 crate 名或 `roadmap`

示例：`feat(runtime): add spatial index based on H3 hex grid`

### 测试要求

- 所有新功能必须有至少一条测试
- `cargo test --workspace` 必须在 CI 通过
- `cargo fmt --check` + `cargo clippy -- -D warnings` 必须在 CI 通过

### 文件组织

- 动力学插件：一个插件一个目录，保持 `mod.rs` + `motion.rs` + 新建文件的模式
- HTTP 兼容层：按 ingest/control/query 三分法，新端点归属对应模块
- Runtime：按职责分模块（state/lifecycle/commands/catalogs/events/support/snapshot/spatial）
