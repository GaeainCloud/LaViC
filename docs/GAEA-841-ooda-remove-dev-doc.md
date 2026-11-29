# GAEA-841 OODA Remove 响应迟缓开发文档

## 1. 开发目标

本开发文档用于指导开发工程师在 `LaViC-Mono/runtime-agent` 分支上实现 GAEA-841 的修复。

问题目标：

- sensor 覆盖清空、sensingmedia 停止输出、entity h3=0 或实体删除时，立即输出 `REMOVE`。
- H3 边界短暂漏扫时继续保留 grace，避免回波 `REMOVE -> ADD` 闪烁。
- 高倍速增量事件模式跳过 full refresh 时，仍能通过轻量 stale sweep 发出超时 `REMOVE`。
- 不修改 protobuf，不改变 runtime-agent 对 `ADD/UPDATE/REMOVE` 的消费协议。

## 2. 当前代码切入点

### 2.1 active processor

主要文件：

- `GaeactorEngine/gaeactor-environment/gaeactor_processor.cpp`
- `GaeactorEngine/gaeactor-environment/gaeactor_processor.h`
- `GaeactorEngine/gaeactor-environment/gaeactor_environment_tbb_datahelper.h`

关键函数：

- `GaeactorProcessor::update_hexindex_sensor(...)`
- `GaeactorProcessor::update_hexindex_entity(...)`
- `GaeactorProcessor::trigger_refresh_event_by_sensor(...)`
- `GaeactorProcessor::trigger_refresh_event_by_entity_update(...)`
- `GaeactorProcessor::refresh_event_type(...)`

### 2.2 normal processor

主要文件：

- `GaeactorEngine/gaeactor-environment/gaeactor_processor_normal.cpp`
- `GaeactorEngine/gaeactor-environment/gaeactor_processor_normal.h`

需要同步 active processor 的生命周期语义。

### 2.3 ex processor

主要文件：

- `GaeactorEngine/gaeactor-environment-ex/gaeactor_processor.cpp`
- `GaeactorEngine/gaeactor-environment-ex/gaeactor_processor.h`
- `GaeactorEngine/gaeactor-environment-ex/gaeactor_environment_tbb_datahelper.h`
- `GaeactorEngine/gaeactor-environment-ex/gaeactor_processor_normal.cpp`
- `GaeactorEngine/gaeactor-environment-ex/gaeactor_processor_normal.h`

需要同步 non-ex 行为，避免运行模式切换后事件生命周期不一致。

### 2.4 step-end 增量模式

主要文件：

- `GaeactorEngineDynaModex/dyniel/gaeactor-hub/datadriver/driverpool.cpp`
- `GaeactorEngineDynaModex/dyniel/gaeactor-hub/transmittool.cpp`
- `GaeactorEngineDynaModex/dyniel/gaeactor-hub/transmittool.h`
- `GaeactorEngineDynaModex/dyniel/gaeactor-hub/transmitmanager.cpp`
- `GaeactorEngineDynaModex/dyniel/gaeactor-hub/transmitmanager.h`
- `GaeactorEngine/gaeactor/gaeactortransmitmanager.cpp`
- `GaeactorEngine/gaeactor/gaeactortransmitmanager.h`

需要在增量事件分支补 stale remove sweep。

## 3. 开发原则

1. 保持外部事件结构稳定。

   不改 `EVENT_INFO` 对外序列化协议，不改 protobuf。

2. 内部状态和对外 payload 分离。

   `EVENT_INFO::m_timestamp` 只作为输出事件时间戳；remove grace 不再依赖该字段。

3. 所有删除路径统一 helper。

   不允许 sensor、entity、full refresh、stale sweep 各自写一套 remove 判定。

4. 确定性失效立即删除。

   `SensorCleared`、`EntityCleared`、`ForceClear` 不走 grace。

5. CoverageMiss 保留 grace。

   grace 内不发 `REMOVE`，重新命中时不发重复 `ADD`。

6. 高倍速模式不恢复全量 H3 扫描。

   stale sweep 只遍历已有 event runtime state。

## 4. 数据结构改造

### 4.1 增加失效原因枚举

建议放在 `gaeactor_processor.cpp` / `gaeactor_processor_normal.cpp` 匿名 namespace；如果 header 需要暴露 runtime record，则放到对应 datahelper header。

```cpp
enum class EventInvalidReason : uint8_t {
    None = 0,
    CoverageMiss,
    SensorCleared,
    EntityCleared,
    ForceClear,
};
```

### 4.2 增加内部 runtime record

推荐最终替换：

```cpp
typedef QPair<EVENT_INFO, bool> EVENT_VALID_STATUS;
```

为：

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

然后调整：

```cpp
DECLARE_TYPEDEF_TBB_HASH_MAP(EVENT_KEY_TYPE, EventRuntimeRecord, EXIST_EVENTS_CONCURRENT_HASHMAP);
```

### 4.3 低风险过渡方案

如果直接替换 `EVENT_VALID_STATUS` 影响面过大，可以先保留：

```cpp
typedef QPair<EVENT_INFO, bool> EVENT_VALID_STATUS;
```

同时增加旁路状态表：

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

过渡方案注意事项：

- 新增 event 时必须同时插入 runtime state。
- update event 时必须同步更新 runtime state。
- remove event 时必须同步删除 runtime state。
- stale sweep 必须以 runtime state 为准，不再扫描全部 H3。

推荐分两步提交：

1. 先用旁路状态表完成行为修复。
2. 后续重构为 `EventRuntimeRecord`，减少双 map 状态同步成本。

## 5. Helper 函数开发

### 5.1 时间 helper

保留 update 节流：

```cpp
constexpr UINT64 EVENT_UPDATE_INTERVAL_US = 250'000;
constexpr UINT64 EVENT_COVERAGE_MISS_GRACE_US = 3'000'000;

bool event_update_interval_elapsed(UINT64 curTimestamp, UINT64 lastEmitTimestamp)
{
    return lastEmitTimestamp == 0 ||
           curTimestamp < lastEmitTimestamp ||
           curTimestamp - lastEmitTimestamp >= EVENT_UPDATE_INTERVAL_US;
}
```

说明：

- `EVENT_COVERAGE_MISS_GRACE_US` 建议先用 3s。
- 后续可以改为配置项，默认 3s。

### 5.2 remove 判定 helper

如果使用 `EventRuntimeRecord`：

```cpp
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

如果使用旁路 state：

```cpp
bool should_remove_event(const EventRuntimeState& state, UINT64 curTimestamp)
{
    switch (state.invalid_reason) {
    case EventInvalidReason::CoverageMiss:
        return state.first_missing_timestamp > 0 &&
               curTimestamp >= state.first_missing_timestamp &&
               curTimestamp - state.first_missing_timestamp >= EVENT_COVERAGE_MISS_GRACE_US;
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

### 5.3 更新判定 helper

调整 `event_info_needs_update()`，新增 `lastEmitTimestamp` 参数。

```cpp
bool event_info_needs_update(const EVENT_INFO& eventInfo,
                             const transdata_entityposinfo& newSensorPosInfo,
                             const transdata_entityposinfo& newEntityPosInfo,
                             const transdata_sensorposinfo* newSensorProperty,
                             const transdata_param_seq_hexidx_hgt* newSensorHgtRange,
                             const FLOAT64* newEntityHgt,
                             UINT64 curTimestamp,
                             UINT64 lastEmitTimestamp)
{
    return entity_pos_changed(eventInfo.m_sensorposinfo, newSensorPosInfo) ||
           entity_pos_changed(eventInfo.m_entityposinfo, newEntityPosInfo) ||
           (newSensorProperty && sensor_property_changed(eventInfo.m_sensorproprety, *newSensorProperty)) ||
           (newSensorHgtRange && sensor_hgt_range_changed(eventInfo.m_sensor_hgt_range, *newSensorHgtRange)) ||
           (newEntityHgt && eventInfo.m_entity_hgt != *newEntityHgt) ||
           event_update_interval_elapsed(curTimestamp, lastEmitTimestamp);
}
```

### 5.4 通用删除 helper

新增统一删除函数，避免多个路径重复写索引清理。

```cpp
void GaeactorProcessor::emit_remove_and_erase_event(const EVENT_KEY_TYPE& key,
                                                    UINT64 curTimestamp,
                                                    EVENTS_CONCURRENT_HASHMAP& concurrent_clearEventlist)
{
    EXIST_EVENTS_CONCURRENT_HASHMAP_Accessor event_accessor;
    if (!m_exist_events_map.find(event_accessor, key)) {
        return;
    }

    EVENT_INFO event_info = get_event_info_from_record(event_accessor->second);
    event_info.m_timestamp = curTimestamp;

    EVENTS_CONCURRENT_HASHMAP_Accessor clear_accessor;
    concurrent_clearEventlist.insert(clear_accessor, key);
    clear_accessor->second = std::move(event_info);

    m_exist_events_map.erase(event_accessor);
    erase_event_indexes(key);
    erase_event_runtime_state(key);
}
```

其中：

- `get_event_info_from_record()` 兼容 `EventRuntimeRecord` 或 `QPair<EVENT_INFO, bool>`。
- `erase_event_runtime_state()` 若使用旁路 state map 才需要；直接 record 方案为空实现。

### 5.5 索引删除 helper

从现有 lambda `clearEventRecord` 抽成成员函数：

```cpp
void GaeactorProcessor::erase_event_indexes(const EVENT_KEY_TYPE& key)
{
    {
        ENTITY_EVENTS_CONCURRENT_HASHMAP_Accessor accessor;
        if (m_entity_events_map.find(accessor, key.entityid)) {
            EVENTS_VALID_CONCURRENT_HASHMAP_Accessor event_accessor;
            if (accessor->second.find(event_accessor, key)) {
                accessor->second.erase(event_accessor);
            }
        }
    }

    {
        SENSOR_KEY sensor_key{key.sensorid, key.sensingmediaid, 0};
        SENSOR_EVENTS_CONCURRENT_HASHMAP_Accessor accessor;
        if (m_sensor_events_map.find(accessor, sensor_key)) {
            EVENTS_VALID_CONCURRENT_HASHMAP_Accessor event_accessor;
            if (accessor->second.find(event_accessor, key)) {
                accessor->second.erase(event_accessor);
            }
        }
    }
}
```

后续 `trigger_refresh_event_by_sensor()`、`trigger_r