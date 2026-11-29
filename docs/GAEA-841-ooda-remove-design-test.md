# GAEA-841 OODA Remove 响应迟缓治理设计与测试文档

## 1. 文档目的

本文档针对 GAEA-841「OODA 的 remove 响应迟缓」问题，给出 gaeactor C++ 事件生产侧的详细修改设计与测试方案。

目标分支：`runtime-agent`

问题概述：

- 循环航线反复扫描目标时，`ADD` 和 `UPDATE` 正常。
- 目标离开覆盖区或 sensor 覆盖清空后，`REMOVE` 迟缓，甚至长期残留。
- 当前 10s hysteresis 保护把所有 invalid event 都延迟删除，既影响确定性删除，又在高倍速增量模式下缺少最终清理兜底。

本文档不修改外部事件协议，不修改 protobuf，只调整 gaeactor 内部事件生命周期管理。

## 2. 现状分析

### 2.1 关键代码位置

当前问题集中在以下路径：

- `GaeactorEngine/gaeactor-environment/gaeactor_processor.cpp`
- `GaeactorEngine/gaeactor-environment/gaeactor_processor_normal.cpp`
- `GaeactorEngine/gaeactor-environment-ex/gaeactor_processor.cpp`
- `GaeactorEngine/gaeactor-environment-ex/gaeactor_processor_normal.cpp`
- `GaeactorEngineDynaModex/dyniel/gaeactor-hub/datadriver/driverpool.cpp`

重点现有逻辑：

- `EVENT_ALIVE_THRESHOLD_US = 10'000'000`：所有 invalid event 统一 10s 后才允许 remove。
- `event_remove_hysteresis_elapsed()`：只按当前时间与 `EVENT_INFO::m_timestamp` 判断是否 remove。
- `event_info_needs_update()`：使用同一个 `EVENT_INFO::m_timestamp` 控制 250ms update 节流。
- `update_hexindex_sensor()`：已经计算 `bNeedClear = (_hexidxs.empty() && _polygon.empty())`。
- `trigger_refresh_event_by_sensor(..., bNeedClear, ...)`：接收了 `bNeedClear`，但当前函数体未使用它改变 remove 行为。
- `DriverPool::deal_step_refresh_event()`：增量事件模式开启时跳过 step-end 全量 `refresh_event()`。

### 2.2 当前问题

当前实现将「边界短暂漏扫」与「确定性失效」混为同一种 invalid：

1. 边界短暂漏扫确实需要 grace，避免前端出现 `REMOVE -> ADD -> REMOVE -> ADD` 闪烁。
2. sensor 覆盖为空、sensingmedia 停止输出、entity h3=0 或实体删除属于确定性失效，不应该等待 10s。
3. `EVENT_INFO::m_timestamp` 同时表示「最近发事件时间」与「最近确认存活时间」，导致 update 刷新会影响 remove 判定。
4. 高倍速增量模式下跳过全量 refresh，已经进入 missing 的 event 缺少后续 sweep，只能等待下一次相关 sensor/entity 更新路径碰巧触发。

## 3. 设计目标

1. 确定性失效立即 remove。

   `SensorCleared`、`EntityCleared`、`ForceClear` 不走 10s hysteresis。

2. 边界抖动继续防闪烁。

   `CoverageMiss` 在 grace 内不发 `REMOVE`，重新命中时不发重复 `ADD`。

3. 高倍速增量模式仍保证 remove 最终性。

   step-end 跳过全量 H3 扫描时，增加轻量 stale sweep。

4. 保持外部协议稳定。

   不修改 protobuf，不改变 runtime-agent 接收的 `ADD/UPDATE/REMOVE` 语义。

5. active / normal / ex 行为一致。

   避免不同运行模式下 remove 行为分裂。

## 4. 非目标

- 不重写 H3 intersection 计算。
- 不取消边界 hysteresis。
- 不恢复高倍速模式下的全量 step-end H3 扫描。
- 不调整 runtime-agent 消费端逻辑。
- 不增加对外事件字段。

## 5. 核心设计

### 5.1 引入内部失效原因

新增内部枚举，不进入 protobuf：

```cpp
enum class EventInvalidReason : uint8_t {
    None = 0,
    CoverageMiss,
    SensorCleared,
    EntityCleared,
    ForceClear,
};
```

语义：

| 原因 | 触发条件 | remove 策略 |
|---|---|---|
| `None` | 当前 event 有效 | 不 remove |
| `CoverageMiss` | H3 边界或覆盖计算短暂未命中 | grace 到期后 remove |
| `SensorCleared` | sensor/sensingmedia 覆盖明确为空 | 立即 remove |
| `EntityCleared` | entity h3=0 或实体删除 | 立即 remove |
| `ForceClear` | reset、仿真停止、强制清理 | 立即 remove |

### 5.2 拆分内部事件状态

建议将当前 `QPair<EVENT_INFO, bool>` 显式化为内部 runtime record。

```cpp
struct EventRuntimeRecord {
    EVENT_INFO event_info;
    bool valid_in_current_refresh = false;
    EventInvalidReason invalid_reason = EventInvalidReason::None;
    UINT64 last_seen_timestamp = 0;
    UINT64 first_missing_timestamp = 0;
    UINT64 last_emit_timestamp = 0;
};
```

字段说明：

- `event_info`：对外输出 payload，字段保持现有语义。
- `valid_in_current_refresh`：当前刷新作用域内是否被 intersection 命中。
- `invalid_reason`：当前失效原因。
- `last_seen_timestamp`：上一次被 intersection 明确确认存在的仿真时间。
- `first_missing_timestamp`：第一次进入 missing/grace 的仿真时间。
- `last_emit_timestamp`：最近一次对外发 `ADD/UPDATE/REMOVE` 的仿真时间。

如果一次性替换 `EVENT_VALID_STATUS` 影响过大，可先采用旁路状态表：

```cpp
struct EventRuntimeState {
    EventInvalidReason invalid_reason = EventInvalidReason::None;
    UINT64 last_seen_timestamp = 0;
    UINT64 first_missing_timestamp = 0;
    UINT64 last_emit_timestamp = 0;
};

DECLARE_TYPEDEF_TBB_HASH_MAP(EVENT_KEY_TYPE, EventRuntimeState, EVENT_RUNTIME_STATE_MAP)
EVENT_RUNTIME_STATE_MAP m_event_runtime_state_map;
```

长期推荐使用 `EventRuntimeRecord` 替换 `QPair<EVENT_INFO, bool>`，避免 payload 与生命周期状态分别由不同 map 管理带来的并发一致性风险。

### 5.3 时间语义调整

现有 `EVENT_INFO::m_timestamp` 不应继续同时承担 update 节流与 remove grace。

新语义：

- `EVENT_INFO::m_timestamp`：只作为本次输出事件的 payload 时间戳。
- `last_emit_timestamp`：用于判断 250ms update 节流。
- `last_seen_timestamp` / `first_missing_timestamp`：用于判断 coverage miss grace。

update 判定 helper 调整为：

```cpp
bool event_info_needs_update(const EVENT_INFO& eventInfo,
                             const transdata_entityposinfo& newSensorPosInfo,
                             const transdata_entityposinfo& newEntityPosInfo,
                             const transdata_sensorposinfo* newSensorProperty,
                             const transdata_param_seq_hexidx_hgt* newSensorHgtRange,
                             const FLOAT64* newEntityHgt,
                             UINT64 curTimestamp,
                             UINT64 lastEmitTimestamp);
```

其中周期判断使用 `lastEmitTimestamp`：

```cpp
event_update_interval_elapsed(curTimestamp, lastEmitTimestamp)
```

### 5.4 remove 判定 helper

统一所有 cleanup 路径的 remove 判定：

```cpp
constexpr UINT64 EVENT_UPDATE_INTERVAL_US = 250'000;
constexpr UINT64 EVENT_COVERAGE_MISS_GRACE_US = 3'000'000;

bool should_remove_event(const EventRuntimeRecord& record, UINT64 curTimestamp)
{
    switch (record.invalid_reason) {
    case EventInvalidReason::CoverageMiss:
        return record.first_missing_timestamp > 0 &&
               curTimestamp >= record.first_missing_timestamp &&
               curTimestamp - record.first_missing_timestamp >= EVENT_COVERAGE_MISS_GRACE_US;
    case EventInvalidReason::SensorCleared:
    case EventInvalidReason::EntityCleared:
    case EventInvalidReason::ForceClear:
        return true;
    case EventInvalidReason::None:
        return false;
    }
    return false;
}
```

阈值建议：

- `CoverageMiss` 默认 3s 仿真时间。
- 后续可配置化为 `max(3s, 2 * sensor_scan_period)`。
- 确定性失效固定 0s。
- 不建议继续使用 10s 作为默认边界 grace。

## 6. 关键路径设计

### 6.1 sensor clear 立即 remove

入口：

```cpp
GaeactorProcessor::update_hexindex_sensor(...)
```

现有 `bNeedClear` 计算应保留：

```cpp
bool bNeedClear = (_hexidxs.empty() && _polygon.empty()) ? true : false;
```

修改策略：

1. 当 `bNeedClear == true` 时，视为 `EventInvalidReason::SensorCleared`。
2. 在 `trigger_refresh_event_by_sensor()` 内优先处理 clear。
3. 直接读取 `m_sensor_events_map[SENSOR_KEY{sensorid, sensingmedia_id, 0}]` 下既有 event keys。
4. 对所有既有 event 生成 `REMOVE` 并删除索引。
5. 之后再执行 `clearSensorInfo(sensorulid, sensingmediaid)`。

伪代码：

```cpp
void GaeactorProcessor::trigger_refresh_event_by_sensor(..., const bool& bNeedClear, ...)
{
    const UINT64 curTimestamp = SettingsConfig::getInstance().m_simparams.m_sim_timestamp * 1000;

    if (bNeedClear) {
        remove_events_by_sensor(sensorid,
                                sensingmedia_id,
                                curTimestamp,
                                EventInvalidReason::SensorCleared,
                                concurrent_clearEventlist);
        merge_event_lists(eventinfo,
                          concurrent_addEventlist,
                          concurrent_updateEventlist,
                          concurrent_clearEventlist);
        return;
    }

    // existing CoverageMiss refresh path
}
```

注意点：

- 该路径不能依赖 `remove_hexidxslist/reserve_hexidxslist/append_hexidxslist`，因为 sensor clear 时这些列表可能全为空。
- 删除时必须同步清理 `m_exist_events_map`、`m_entity_events_map`、`m_sensor_events_map`。
- 输出的 `REMOVE` 中 `EVENT_INFO::m_timestamp` 写当前仿真时间。

### 6.2 entity clear 立即 remove

入口：

```cpp
GaeactorProcessor::update_hexindex_entity(...)
```

现有逻辑：

```cpp
bool bNeedClear = (new_h3Index == 0) ? true : false;
```

修改策略：

1. `new_h3Index == 0` 时视为 `EventInvalidReason::EntityCleared`。
2. 从 `m_entity_events_map[entityid]` 查找该 entity 作为被感知目标关联的全部 event。
3. 立即生成 `REMOVE` 并删除索引。
4. 再执行 `clearEntityInfo(entityid)`。

补充判断：

- 如果该 entity 也可能作为 sensor 存在，需要评估业务语义。
- 若实体删除应同时删除其 sensor 身份产生的事件，则还应扫描 `m_sensor_events_map` 中 `sensorid == entityid` 的记录，用 `ForceClear` 或 `SensorCleared` 清理。

### 6.3 CoverageMiss 防闪烁

对非确定性漏扫，继续保留 event，不立即 remove。

刷新开始：

```cpp
record.valid_in_current_ref