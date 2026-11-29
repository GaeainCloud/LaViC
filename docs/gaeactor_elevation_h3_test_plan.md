# Gaeactor 高程接入测试文档

## 1. 测试目标

验证 HGT + H3 高程模块满足以下目标：

- 能正确读取 `N29E104.hgt` 这类 1201 * 1201 HGT 文件；
- 能按经纬度返回正确高程；
- 能将无数据、越界、格式错误与真实海拔 0m 区分开；
- 能通过 H3 res=10 对 100+ 实例 30Hz 查询做批量去重和缓存；
- 能以 `ElevationSnapshot` 方式稳定接入 PX4 CTBR 接地判断；
- 查询延迟满足实时仿真要求。

## 2. 测试数据

### 2.1 标准 HGT 文件

使用用户上传的：

```text
N29E104.hgt
size: 2,884,802 bytes
samples: 1201 * 1201
format: big-endian int16
void: -32768
coverage: lat [29, 30], lon [104, 105]
observed valid min/max: 263m / 893m
```

### 2.2 构造测试文件

需要构造以下小型或临时 HGT 文件用于单元测试：

- `N00E000.hgt`：规则递增数据，便于校验插值；
- `N00E001.hgt`：包含 `-32768` void 样本；
- `bad_size.hgt`：文件大小不是 `1201*1201*2` 或 `3601*3601*2`；
- `S01W001.hgt`：验证南纬、西经文件名解析。

## 3. 单元测试

### 3.1 HGT 文件名解析

目标：

验证 `HgtTileCatalog` 正确解析 tile 坐标。

用例：

| 文件名 | south_lat | west_lon | 预期 |
|---|---:|---:|---|
| `N29E104.hgt` | 29 | 104 | 成功 |
| `S01W001.hgt` | -1 | -1 | 成功 |
| `N00E000.hgt` | 0 | 0 | 成功 |
| `bad.hgt` | - | - | 失败 |
| `N91E000.hgt` | - | - | 失败 |
| `N29E181.hgt` | - | - | 失败 |

验收：

- 合法文件名返回正确 tile bbox；
- 非法文件名不会进入 catalog。

### 3.2 HGT 文件大小识别

目标：

识别 1201 和 3601 两类 HGT。

用例：

| 文件大小 | 预期 samples |
|---:|---:|
| `1201*1201*2` | 1201 |
| `3601*3601*2` | 3601 |
| 其他 | invalid_size |

验收：

- `N29E104.hgt` 被识别为 1201；
- `bad_size.hgt` 返回 `invalid_tile`。

### 3.3 Big-endian int16 读取

目标：

验证 HGT 按 big-endian signed int16 解析。

用例：

- 构造前几个样本为 `1, 256, -1, -32768`；
- 读取后必须保持相同数值。

验收：

- 不允许按 little-endian 误读；
- `-32768` 标记为 void。

### 3.4 经纬度到 row/col 映射

目标：

验证坐标映射方向。

以 `N29E104.hgt` 为例：

| 点 | 预期 |
|---|---|
| lat=30, lon=104 | row=0, col=0 |
| lat=29, lon=104 | row=1200, col=0 |
| lat=30, lon=105 | row=0, col=1200 |
| lat=29, lon=105 | row=1200, col=1200 |
| lat=29.5, lon=104.5 | row=600, col=600 |

验收：

- 北边界是 row 0；
- 南边界是最后一行；
- 西边界是 col 0；
- 东边界是最后一列。

### 3.5 双线性插值

目标：

验证 `ElevationSampler` 插值正确。

构造 2x2 邻域：

```text
h00 = 100
h01 = 200
h10 = 300
h11 = 500
```

测试：

- 落在 h00 点，返回 100；
- 落在 h11 点，返回 500；
- 落在四点中心，返回 `(100+200+300+500)/4 = 275`。

验收：

- 插值误差小于 1e-6 或指定浮点误差；
- 任一邻域为 void 时按策略返回 `void_sample` 或最近有效点。

### 3.6 Void 与缺 tile 语义

目标：

禁止缺数据静默返回 0。

用例：

| 场景 | 预期 |
|---|---|
| 点不在任何 tile 中 | `ok=false,error=no_tile` |
| 四邻域含 `-32768` | `ok=false,error=void_sample` 或 configured fallback |
| 文件大小错误 | `ok=false,error=invalid_tile` |
| 真实样本为 0 | `ok=true,elev_m=0` |

验收：

- `ok=false` 不得被误用为真实地面高程；
- 真实 0 与错误 0 可区分。

## 4. H3 缓存测试

### 4.1 经纬度到 H3 cell

目标：

验证使用 `query_res=10` 生成稳定 H3 cell。

用例：

- 同一经纬度多次计算 H3，结果一致；
- 极近点落在同一 cell 时，batch 去重；
- 不同区域点落入不同 cell。

验收：

- H3 key 可稳定用于 cache；
- H3 解析失败时返回结构化错误。

### 4.2 Batch 去重

目标：

验证 100 个输入点可以按 H3 去重。

用例：

- 100 个完全相同点；
- 100 个在同一 H3 cell 内的点；
- 100 个分散点。

验收：

| 场景 | 预期 unique_h3_count |
|---|---:|
| 完全相同点 | 1 |
| 同 cell 点 | 1 |
| 分散点 | 接近 100 |

### 4.3 Cache hit/miss

目标：

验证 H3 cache 正常回填和命中。

步骤：

1. 第一次查询 100 个点；
2. 记录 `cache_miss > 0`；
3. 第二次查询相同点；
4. 记录 `cache_hit` 增加。

验收：

- 第二次查询不应重复访问 HGT sampler；
- cache stats 正确。

### 4.4 Cache 容量上限

目标：

验证 cache 不无限增长。

配置：

```text
cache_max_cells = 1000
```

步骤：

- 输入 2000 个不同 H3 cell；
- 检查 cache size。

验收：

- cache size <= 1000；
- 淘汰策略不影响新查询正确性。

## 5. API 测试

### 5.1 getElevationAt

请求：

```json
{
  "method": "getElevationAt",
  "params": {
    "lat": 29.5,
    "lon": 104.5
  }
}
```

预期：

```json
{
  "ok": true,
  "elev": 423.0,
  "source": "N29E104.hgt"
}
```

验收：

- 返回字段兼容旧 `elev`；
- 新增字段可用于诊断；
- 不返回假 0。

### 5.2 getElevationBatch

请求：

```json
{
  "method": "getElevationBatch",
  "params": {
    "resolution": 10,
    "points": [
      {"id": "a1", "lat": 29.5, "lon": 104.5},
      {"id": "a2", "lat": 29.5001, "lon": 104.5001}
    ]
  }
}
```

预期：

```json
{
  "ok": true,
  "resolution": 10,
  "results": [
    {"id": "a1", "ok": true, "elev_m": 423.0, "stale": false},
    {"id": "a2", "ok": true, "elev_m": 423.1, "stale": false}
  ],
  "stats": {
    "input_count": 2,
    "unique_h3_count": 1
  }
}
```

验收：

- 每个输入 id 都有结果；
- 统计字段存在；
- 同 H3 cell 可去重。

## 6. 集成测试

### 6.1 环境服务固定挂载路径索引 HGT

配置：

```bash
mkdir -p /home/lavic/core/serviceData/hgt
cp N29E104.hgt /home/lavic/core/serviceData/hgt/
```

步骤：

1. 将 `N29E104.hgt` 放入容器内固定挂载目录；
2. 启动 `gaeactor-environment-service`；
3. 调用 `getOverview` 或新增诊断接口；
4. 调用 `getElevationAt`。

验收：

- 日志显示加载或索引 `N29E104.hgt`；
- 诊断字段 `hgt_dir` 为 `/home/lavic/core/serviceData/hgt`；
- `getElevationAt(29.5,104.5)` 返回 `ok=true`；
- 越界点返回 `no_tile`。

### 6.2 HGT 文件延迟就位自动重扫

目标：

验证 env 服务先启动、固定挂载目录或 HGT 文件稍后才就位时，不需要重启服务。

配置：

```bash
export GAEA_ELEVATION_RESCAN_INTERVAL_MS=1000
```

步骤：

1. 启动 `gaeactor-environment-service`，此时 `/home/lavic/core/serviceData/hgt` 为空或尚未挂载；
2. 调用 `QueryHgtData` 或 `ListHgtData`，确认 `allCount/count=0` 或 `mount_path_not_found`；
3. 将 `N29E104.hgt` 放入固定挂载目录；
4. 等待超过 `GAEA_ELEVATION_RESCAN_INTERVAL_MS`；
5. 再次调用 `QueryHgtData`、`ListHgtData` 或 `getElevationAt`。

验收：

- 新 HGT 文件被自动加入 catalog；
- `getElevationAt` 对覆盖范围内经纬度返回 `ok=true`；
- 重扫不会清空未变化且已加载的 AOI tile；
- 高频查询路径最多按节流间隔触发目录扫描，不做每次请求文件 IO。

### 6.3 PX4 CTBR 接地高程读取

目标：

验证 PX4 CTBR 不再使用默认 0 地面高程。

步骤：

1. 设置 agent 初始位置在 N29E104 范围内；
2. 高度设置为地面高程上方；
3. 运行若干 tick；
4. 检查接地判断使用 `ground_elevation_m`；
5. 设置高度低于地面；
6. 检查触发地面约束或坠毁逻辑。

验收：

- 日志或状态中可看到非 0 地面高程；
- 接地阈值以真实高程为基准；
- 无高程数据时进入 fallback 诊断，不静默为 0。

### 6.4 Snapshot 一致性

目标：

同一 tick 所有模型读取同一版高程结果。

步骤：

1. 构造 100 个 agent；
2. 在同一 tick 生成 `ElevationSnapshot(tick=N)`；
3. PX4 CTBR、碰撞模块、脚本层分别读取；
4. 对同一 agent 的地面高程做一致性比较。

验收：

- 同一 tick、同一 agent 的高程一致；
- tick N+1 允许更新，但必须有 tick 标识。

## 7. 性能测试

### 7.1 单 tick 100 点 batch

目标：

验证实时 tick 内查询延迟。

输入：

```text
100 points/tick
30Hz
持续 10 分钟
```

指标：

| 指标 | 目标 |
|---|---:|
| p50 latency | < 1ms |
| p95 latency | < 3ms |
| p99 latency | < 5ms |
| hard limit | < 50ms |

### 7.2 3000 points/s 压测

目标：

验证总吞吐。

输入：

```text
100 agents
30Hz
3000 points/s
```

验收：

- 无请求堆积；
- 无明显内存泄漏；
- cache hit ratio 随稳定区域运行上升。

### 7.3 Cache 压力测试

目标：

验证大范围机动时 cache 行为。

输入：

- agent 在 40km * 40km AOI 内随机移动；
- 每秒生成大量不同 H3 cell。

验收：

- cache size 不超过配置；
- active tile 数随想定 AOI 变化；
- LRU 淘汰后再次查询可重新采样；
- p99 不超过 50ms。

### 7.4 Tile 边界性能测试

目标：

验证跨 HGT tile 边界查询。

准备：

- 放入相邻 tile，如 `N29E104.hgt`、`N29E105.hgt`。

步骤：

- 在 lon=104.9999 和 lon=105.0001 附近查询；
- 高频跨边界移动。

验收：

- 正确选择 tile；
- 边界无崩溃；
- 延迟无异常尖峰。

## 8. 回归测试

### 8.1 高程为 0 回归

目标：

防止系统重新退回默认 0。

步骤：

- 配置有效 HGT；
- 查询多个已知点；
- 检查返回值不是默认 0；
- 删除 HGT 后再查询；
- 检查返回 `no_tile` 而不是 0。

验收：

- 有数据不为 0；
- 无数据不伪装为 0。

### 8.2 旧接口兼容

目标：

确保旧调用方仍可使用 `getElevationAt`。

验收：

- `getElevationAt` 返回 `elev` 字段；
- 新调用方可以读取 `ok/source/error`；
- 旧调用方不崩溃。

### 8.3 PX4 CTBR 原有坠毁逻辑不退化

目标：

确保接入真实地面高程后，不破坏已有坠毁状态机。

场景：

- 地面待机；
- 正常起飞；
- 正常降落；
- 高速撞地；
- 大姿态角撞地；
- 失速后撞地。

验收：

- 安全场景不误判坠毁；
- 撞地场景能稳定触发；
- crash outcome 中记录真实 `ground_elevation_m`。

## 9. 诊断与日志测试

必须有以下诊断字段：

```text
elevation.enabled
elevation.hgt_dir
elevation.loaded_tiles
elevation.query_resolution
elevation.cache_size
elevation.cache_hit
elevation.cache_miss
elevation.no_tile_count
elevation.void_sample_count
elevation.batch_latency_ms
```

验收：

- 启动日志显示加载哪些 HGT；
- batch 响应可选返回 stats；
- PX4 CTBR 诊断可看到地面高程来源。

## 10. 测试优先级

### P0 必须通过

- HGT 文件名解析；
- big-endian int16 读取；
- `lat/lon -> row/col`；
- void/missing 不返回假 0；
- `getElevationAt` 返回真实值；
- PX4 CTBR 使用真实地面高程。

### P1 应该通过

- `getElevationBatch`；
- H3 res=10 cache；
- 100 agents * 30Hz 压测；
- snapshot 一致性；
- cache 上限。

### P2 后续增强

- 多 tile 边界平滑；
- slope/normal；
- res=11/12 局部精细区；
- mmap 加载；
- offline region pack 生成工具。

## 11. 退出标准

满足以下条件才建议合入：

- P0 全部通过；
- P1 中 AOI 预热、batch、H3 cache、100 agents * 30Hz 压测通过；
-
