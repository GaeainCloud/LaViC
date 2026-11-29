# Gaeactor 高程接入设计文档

## 1. 背景与目标

本设计面向 LaViC-Mono `px4ctbr` 分支的高程接入。当前 PX4 CTBR 动力学和环境服务已有高程查询入口，但实际仿真中高程常退化为 `0`，无法支撑接地、碰撞、起降和贴地飞行判断。

用户约束如下：

- 支持 100+ 实例、30Hz 实时仿真；
- 查询延迟控制在 50ms 以内；
- 不占用过多内存；
- 高程数据可分批加载；
- 希望将高程数据与 H3 索引绑定以节约内存并加快查询；
- 目标仿真区域约 40km * 40km；
- 当前可用数据形态为 `N29E104.hgt` 这类 HGT 文件。

本方案的核心结论：

> 第一版应以 HGT tile 内存加载为原始高程数据源，以 H3 `res=10` 作为查询去重和缓存索引，以每 tick 批量生成 `ElevationSnapshot` 的方式接入实时仿真。H3 不替代 HGT 原始数据，只作为空间索引和缓存键。

## 2. 当前代码证据

### 2.1 环境服务已有高程入口

环境服务构造时创建高程 provider：

- `GaeactorEngineDynaModex/dyniel/gaeactor-environment-service/src/EnvironmentService.cpp:62`
- `m_elev.reset(new ElevationProvider());`

环境服务已有 `getElevationAt` 路由：

- `GaeactorEngineDynaModex/dyniel/gaeactor-environment-service/src/EnvironmentService.cpp:151-154`
- 读取 `lat/lon` 后调用 `m_elev->query(lat, lon)`。

### 2.2 当前 ElevationProvider 使用固定 HGT 挂载目录

当前 provider 逻辑：

- `GaeactorEngineDynaModex/dyniel/gaeactor-environment-service/src/providers/ElevationProvider.cpp`
- 默认从容器内固定挂载目录 `/home/lavic/core/serviceData/hgt` 建立 HGT catalog；
- env 服务启动后只扫描目录并建立元数据索引，不全量加载 HGT 内容；
- env 初始化时 HGT 文件未就位时不会永久失败，后续会按节流间隔重扫固定目录；
- 动力学收到想定航点后通过 `prepareElevationArea` 按运动 bbox 预热相关 tile；
- 运行时查询仍通过 `getElevationBatch` 按 H3 去重和缓存。

### 2.3 当前 DEM 异常值可能被静默转成 0

`DemserviceStandalone` 中 `getElevation(double lo, double la)` 会把绝对值过大的异常值改为 0：

- `GaeactorEngineDynaModex/dyniel/demservice-standalone/DemserviceStandalone.cpp:43-56`

这会把“真实海拔 0m”和“无数据/异常数据”混在一起，是当前架构最需要先修的风险点。

### 2.4 PX4 CTBR 当前是每实例标量高程缓存

PX4 CTBR 插件当前有：

- `ground_contact_default_elevation_m = 0.0`
- `ground_contact_elevation_timeout_ms = 80`
- `ground_contact_elevation_query_interval_s = 1.0`

证据：

- `GaeactorEngineDynaModex/dyniel/instagent-plugins-dynamics/iagnt_dynamics_px4_ctbr/iagnt_dynamics_px4_ctbr.h:249-256`
- `ground_elevation_m_` 与异步查询状态见同文件 `:468-473`
- 查询逻辑在 `iagnt_dynamics_px4_ctbr.cpp:3776-3841`

这意味着当前实现更像“单实例地面高程兜底”，不适合 100+ 实例 30Hz 的统一高程管线。

### 2.5 仓库已有 C++ H3 能力

现有 H3 工具可复用：

- `CppSharedArtifacts/gaeactor-utils-location/LocationHelper.cpp:423-430`
- `LocationHelper::doCoords()` 可将 `lat/lon/res` 转成 H3 cell。

路径覆盖和 polygon 覆盖已有基础：

- `LocationHelper::getPolygonResolutionCells()` 使用 `polygonToCells`；
- `LocationHelper::getPathIndex()` 可把路径段转为 H3 cell 集。

## 3. HGT 数据规格

用户上传的 `N29E104.hgt` 检查结果：

```text
file size: 2,884,802 bytes
sample count: 1,442,401 = 1201 * 1201
format: big-endian signed int16
void value: -32768
observed void count: 0
observed valid min/max: 263m / 893m
```

文件名规则：

```text
N29E104.hgt
south_lat = 29
west_lon  = 104
north_lat = 30
east_lon  = 105
```

栅格规则：

```text
samples = 1201
step_deg = 1 / (samples - 1) = 1/1200 degree
row = 0           -> north edge, lat = 30
row = samples - 1 -> south edge, lat = 29
col = 0           -> west edge, lon = 104
col = samples - 1 -> east edge, lon = 105
```

给定 `lat/lon` 的栅格浮点坐标：

```text
row_f = (north_lat - lat) / step_deg
col_f = (lon - west_lon) / step_deg
```

采样策略：

- 默认双线性插值；
- 四邻域任何样本为 `-32768` 时，返回结构化错误或降级到最近有效点；
- 禁止把 void/missing 静默转为 0。

## 4. 设计决策

### ADR-001: H3 作为索引和缓存键，不作为原始高程数据源

决策：

- HGT/DEM 栅格是原始事实数据；
- H3 负责空间去重、缓存索引、覆盖集、预取范围；
- 查询仍按实际 `lat/lon` 从 HGT tile 插值。

原因：

- H3 cell 内仍可能存在高度起伏；
- 如果每个 H3 cell 只保存一个高程值，会引入离散误差；
- 未来接入 3601 * 3601 HGT 或更高精度局部 DEM 时，DEM 栅格模型更容易扩展。

### ADR-002: 1201 * 1201 HGT 第一版默认使用 H3 res=10

决策：

- `query_res = 10` 作为第一版默认查询层；
- `res=11` 只在未来接入 3601 * 3601 或 30m 级 DEM 时启用；
- `res=12` 仅用于更高精度局部区域。

原因：

- 1201 * 1201 HGT 是 3 arc-second，约 90m 级；
- H3 res=11 明显细于数据源，会增加缓存数量但不增加真实精度；
- H3 res=10 与当前数据粒度更匹配。

### ADR-003: 每 tick 批量生成 ElevationSnapshot

决策：

- 不允许每个 PX4 CTBR 实例各自直接查询环境服务；
- 引入 `ElevationCoordinator`，每 tick 收集所有活动实例位置，批量查询高程；
- 动力学、碰撞、脚本读取同一帧的 `ElevationSnapshot`。

原因：

- 100 实例 * 30Hz = 3000 点/秒；
- 每 tick 批量去重可减少重复查询；
- 同一 tick 使用同一环境快照，更利于实时性、回放和确定性分析。

### ADR-004: AOI tile 预热保留，非 AOI tile LRU 淘汰

决策：

- env 服务启动时只索引 `/home/lavic/core/serviceData/hgt` 下的 HGT 文件；
- 目录或 HGT 文件延迟就位时，env 服务按 `GAEA_ELEVATION_RESCAN_INTERVAL_MS` 低频重扫，默认 5000ms；
- 收到想定运动范围后加载目标区域涉及的 HGT tile；
- AOI 内 tile 保留，AOI 外临时查询 tile 按 LRU 淘汰；
- 单个 HGT tile 约 2.75MB，4 个 tile 也仅约 11MB；
- 对 40km * 40km 区域，内存主要随实际相交 HGT tile 数增长。

原因：

- Docker 生产环境可以通过固定挂载路径稳定提供数据；
- env 服务不必随系统长期运行，启动后可从固定目录重新索引；
- 网络挂载、对象存储同步或运维脚本延迟导致 HGT 晚到时，不需要重启 env；
- 按想定范围预热可减少动力学高频迭代期间的文件 IO；
- LRU 限制可避免大范围临时查询导致 tile 常驻无限增长。

## 5. 模块架构

```mermaid
flowchart TD
    Scene[Scenario / AOI 40km x 40km] --> Catalog[HgtTileCatalog]
    Catalog --> Store[HgtTileStore]
    Store --> Sampler[ElevationSampler]
    Sampler --> Cache[H3ElevationCache res=10]
    Cache --> Batch[ElevationBatchService]
    Batch --> Coord[ElevationCoordinator]
    Coord --> Snap[ElevationSnapshot per tick]
    Snap --> PX4[PX4 CTBR Ground Contact]
    Snap --> Collision[Collision / Terrain]
    Snap --> Script[Script / VarPool]
```

### 5.1 HgtTileCatalog

职责：

- 扫描 HGT 目录；
- 解析 `N29E104.hgt` 文件名；
- 建立 tile 覆盖范围；
- 根据 AOI 计算需要加载的 tile 列表。

建议接口：

```cpp
struct HgtTileId {
    int south_lat;
    int west_lon;
};

struct HgtTileMeta {
    HgtTileId id;
    QString path;
    double south_lat;
    double west_lon;
    double north_lat;
    double east_lon;
    int samples;
    qint64 size_bytes;
};

class HgtTileCatalog {
public:
    bool scanDirectory(const QString& hgt_dir);
    std::optional<HgtTileMeta> findTile(double lat, double lon) const;
    QVector<HgtTileMeta> tilesForBbox(double south, double west, double north, double east) const;
};
```

### 5.2 HgtTileStore

职责：

- 按需或按 AOI 预热加载 HGT tile；
- 校验文件大小；
- 按 big-endian int16 读取；
- 保存内存数组；
- 保留 AOI 内 tile，淘汰非 AOI LRU tile；
- 返回 tile 状态。

建议接口：

```cpp
enum class TileStatus {
    NotLoaded,
    Ready,
    Missing,
    InvalidSize,
    ReadError
};

class HgtTile {
public:
    HgtTileMeta meta;
    QVector<int16_t> heights;
    TileStatus status;
};

class HgtTileStore {
public:
    bool preload(const QVector<HgtTileMeta>& metas);
    const HgtTile* tileFor(double lat, double lon) const;
};
```

### 5.3 ElevationSampler

职责：

- 将 `lat/lon` 映射为 HGT `row/col`；
- 执行双线性插值；
- 返回结构化结果；
- 不把缺失或异常值改为 0。

建议结果结构：

```cpp
struct ElevationSample {
    bool ok = false;
    bool stale = false;
    double elev_m = 0.0;
    QString source_tile;
    QString error; // no_tile / void_sample / out_of_range / invalid_tile
};
```

### 5.4 H3ElevationCache

职责：

- 使用 H3 cell 作为缓存键；
- 缓存最近使用的高程样本；
- 支持 lazy fill；
- 为批量查询提供去重能力。

建议 key：

```text
(query_res, h3_index, tile_generation)
```

建议缓存值：

```cpp
struct H3CachedElevation {
    uint64_t h3 = 0;
    int resolution = 10;
    ElevationSample sample;
    uint64_t updated_tick = 0;
};
```

第一版可用 `QHash<uint64_t, H3CachedElevation>`；后续如需全覆盖，可换成 compact array 或分块数组，避免 unordered map 存大量对象。

### 5.5 ElevationBatchService

职责：

- 接收一批点；
- 计算或校验 H3；
- 按 H3 去重；
- 查 cache；
- cache miss 时从 HGT tile 插值并回填；
- 返回每个输入点的结果。

建议 IPC 方法：

```json
{
  "method": "getElevationBatch",
  "params": {
    "resolution": 10,
    "points": [
      { "id": "agent-1", "lat": 29.55, "lon": 104.42 },
      { "id": "agent-2", "lat": 29.56, "lon": 104.43 }
    ],
    "allow_stale": true
  }
}
```

建议响应：

```json
{
  "ok": true,
  "resolution": 10,
  "results": [
    {
      "id": "agent-1",
      "h3": "8a...",
      "ok": true,
      "elev_m": 423.4,
      "source": "N29E104.hgt",
      "stale": false
    }
  ],
  "stats": {
    "input_count": 100,
    "unique_h3_count": 92,
    "cache_hit": 80,
    "cache_miss": 12,
    "latency_ms": 2.1
  }
}
```

### 5.6 ElevationCoordinator

职责：

- 在仿真 tick 内收集所有 active agent 的位置；
- 调用 `getElevationBatch`；
- 生成只读 `ElevationSnapshot`；
- 提供给 PX4 CTBR、碰撞、脚本层读取。

建议快照结构：

```cpp
struct ElevationSnapshotEntry {
    QString agent_id;
    double lat;
    double lon;
    double ground_elevation_m;
    bool ok;
    bool stale;
    QString source;
    QString error;
};

struct ElevationSnapshot {
    uint64_t tick;
    QHash<QString, ElevationSnapshotEntry> entries;
};
```

## 6. 数据流

### 6.1 启动阶段

```mermaid
sequenceDiagram
    participant App as EnvironmentService
    participant Catalog as HgtTileCatalog
    participant Store as HgtTileSto
