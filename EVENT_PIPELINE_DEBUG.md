# Gaeactor ADD/UPDATE/REMOVE 事件管道全链路文档

## 0. 2026-05-15 修复结论

本次修复已经覆盖事件生产侧的 active 编译路径和 `-ex`/`normal` 等价实现，并已重新构建、重部署本地 `static` gaeactor 运行态。

核心结论：

1. `UPDATE` 不再只依赖 H3 index 变化。事件已存在且仍然有效时，只要 sensor/entity 位置物理字段、sensor property、高度约束发生变化，或距离上次事件已超过 250ms，就会发 `UPDATE`。
2. `REMOVE` 统一受 10s hysteresis 保护。entity 侧、sensor 侧、周期全量刷新、normal 变体和 `gaeactor-environment-ex` 不再在一次边界抖动或全量刷新竞态中立即删除事件。
3. `update_hexindex_sensor()` 已把 `reserve_hexidxslist` 纳入事件刷新判断。sensor 覆盖 H3 集合没有 append/remove、但已有覆盖 cell 需要刷新时，不再静默跳过事件更新。
4. runtime-agent 的消费侧逻辑保持不变：`ADD`/`UPDATE` upsert 到 `#detectedTargets`，`REMOVE` 删除；按现有消费逻辑推断，生产侧稳定输出后，消费侧可以稳定呈现 add/update/remove 过程。

已完成验证：

- `env BUILD_PACKAGE_TARGETS=Release ./scripts/dev/build-engine.sh` 通过，生成 `gaeactor_release_develop_linux_amd64.tar.gz`。
- `./scripts/dev/redeploy-static-engine.sh` 已解压最新 Release 包并重启 `static` gaeactor。
- `./scripts/dev/smoke.sh` 通过：Mongo/Nacos/MinIO/Neo4j、backend `7980/7981/7982`、static gaeactor `19088/19089` 均可达。
- 2026-05-15 追加引擎级 smoke：临时程序 `/tmp/lavic_event_pipeline_smoke` 直接链接 `libgaeactor-environment.so`，构造同一个 sensor/entity cell，验证 `ADD add=1 remove=0 update=0`、同 H3 cell 内速度/姿态变化 `UPDATE add=0 remove=0 update=1`、移除后 10s 内 `REMOVE_BEFORE_10S add=0 remove=0 update=0`、10s 后 `REMOVE_AFTER_10S add=0 remove=1 update=0`，最终 `event pipeline smoke passed`。
- 2026-05-15 追加正式想定验证：通过正式 `getAgentPatternById`/`updateAgentPattern` 设置红方战机 `232728568816693254` (3254) 为 `speed0=300`、`azimuth=110`，航点 `speed/yaw/yawEx/useExt=300/110/110/1`；通过正式 `startSimulation` 启动想定 `sostep_232728568997834753`，recordSig 为 `sr_232930433406545921`。record 专属 `AgentLoadedInstances` 包含 11 个 agent，`AgentRuntimeState` 中 3254 为 `speed=300`、`yaw=110`。
- 同一正式想定中，runtime-agent 观察 3254->3261 日志稳定出现 `UPDATE`：第一段日志 132 条目标事件为 `ADD=4, UPDATE=128, REMOVE=0`，且进入 `UPDATE` 后不再出现 `ADD/REMOVE`；第二段 65s 前台采样为 `ADD=0, UPDATE=320, REMOVE=0`。`SensingAgentQueryRunning` 返回 3261，`gaeactor_data.db` 中 3254->3261 有 `sensingconnection=222`、`targetinfomation=106`、`targethanding=213` 条记录。
- 已通过正式 `stopSimulation` 停止 record `sr_232930433406545921`，`SimulationRecord.recordStatus=Finished`，`DoeInstanceConnect=0`，动态端口回收为 `false`，后续 smoke/finish-check 通过。
- `./LaViCDeploy/scripts/dev/finish-check.sh --scope changed` 通过。

历史场景级正式接口限制：

- 已通过正式后端接口启动想定 `sostep_232728568997834753`，recordSig 为 `sr_232929782832840705`。后端完成 record 专属 gaeactor 启动，`AgentLoadedInstances` 包含 11 个 agent，sensor `232728568816693254` 和 entity `232728568816693261` 均为 `running`。
- 正式运行约 1475s 仿真时间后，`SensingAgentQueryRunning` 仍为空，`gaeactor_data.db` 中 `sensingconnection`、`targetinfomation`、`targethanding`、`edgeinfomation` 均为 0；因此该想定没有天然产生可观测的业务侧感知事件。ADD/UPDATE/REMOVE 的本轮结论以引擎级确定性 smoke 为准。
- 已通过正式 `stopSimulation` 停止 record，`SimulationRecord` 进入 `Finished`，`DoeInstanceConnect` 已清除，后续 smoke/finish-check 通过。

## 场景

- **Sensor**: `232728568816693254` (红方飞机 3254，携带 sensing media 感知域)
- **Entity**: `232728568816693261` (固定点 3261)
- **距离**: ~76km，在 sensor 覆盖边界附近
- **问题**: 只有 ADD/REMOVE 反复振荡，永远没有 UPDATE 事件

---

## 1. 事件生产链路

### 1.1 Entity 位置到达 (Agent Cores)

```
入口: GaeactorAgentCoresProcessor::appenddata()
文件: GaeactorEngine/gaeactor-agent-cores/gaeactor_agent_cores_processor.cpp:106-152

  ↓
GaeactorProcessorInterface::update_hexindex_entity(entityulid, h3, hgt, eninfo, eventinfo)
文件: GaeactorEngine/gaeactor-environment/gaeactor_processor.cpp:968-1041

  内部逻辑:
  1. 从 m_entityInfosMap 取 oldh3 (line 985)
  2. 更新 m_pEntitySensorInfoElement->update() 写入新位置 (line 991)
  3. bDeal = (oldh3 != newh3) (line 994)
  4. 如果 bDeal=true:
     → deal_hexindex_entity_remove_old_append_new() 更新 H3 cell buffer + IntersectInfoMap (line 1016)
  5. 如果 bUpdateEvent=true (当前 fix: 只有 bDeal=true 时才为 true):
     → trigger_refresh_event_by_entity_update() 生成 entity 侧事件 (line 1029)
```

### 1.2 Sensor 覆盖数据到达 (Agent Sensors)

```
入口: GaeactorAgentSensorsProcessor::dealWaveData()
文件: GaeactorEngine/gaeactor-agent-sensors/gaeactor_agent_sensors_processor.cpp:64-197

  ↓ (threaded 路径 line 296)
gaeactorenvironment::GaeactorProcessor::update_hexindex_sensor(sensorulid, sensingmediaid, hexidxslist, sensorinfo, polygon)
文件: GaeactorEngine/gaeactor-environment/gaeactor_processor.cpp:1061-1230

  内部逻辑:
  1. 在 m_sensorInfosMap 中查找 sensorulid
  2. 调用 tagHexindexSensorInfo::update_hexindex_sensor() 做 remove/reserve/append diff
  3. 对 remove_hexidxslist: deal_hexindex_sensor(remove=true) 从 H3 cell 移除 sensor
  4. 对 append_hexidxslist: deal_hexindex_sensor(remove=false) 添加 sensor 到 H3 cell
  5. 对 reserve_hexidxslist: deal_hexindex_sensor(remove=false) 保留更新
  6. 调用 trigger_refresh_event_by_sensor() 生成 sensor 侧事件 (line 1206/1219)
```

### 1.3 周期全量刷新 (EventEngine)

```
入口: GaeactorEventEngineProcessor::data_deal_thread_func()
文件: GaeactorEngine/gaeactor-event-engine/gaeactor_event_engine_processor.cpp:140-161

  每 ~16ms 一次:
  → refreshEvents() (line 156)
    → GaeactorProcessor::refresh_event(IDENTIFI_EVENT_INFO&)
      文件: gaeactor-environment/gaeactor_processor.cpp:1339
        → refresh_event_type(eventinfo, 0, 0, 0, 0) // itype=0 = 全局重置
          文件: gaeactor-environment/gaeactor_processor.cpp:2436
          1. 遍历 m_exist_events_map，标记全部事件 second.second = false
          2. lockIntersectForRead() → 拷贝整个 m_IntersectInfoMap 到本地 intersectInfos
          3. 遍历 intersectInfos 中所有 sensor-entity 对
          4. 如果 event 已存在 → re-validate → UPDATE 或保留
          5. 如果 event 不存在 → 新建 → ADD
          6. 清理仍 invalid 的 event → REMOVE (现在有 10s hysteresis)
```

### 1.4 事件生成核心: trigger_refresh_event_by_entity_update

```
文件: GaeactorEngine/gaeactor-environment/gaeactor_processor.cpp:1363-1942

参数: entityid, _hexidx_array_need_replace (分辨率→{oldH3,newH3} 映射表)

流程:
1. 获取该 entity 的所有关联 event (从 m_entity_events_map, line 1450-1460)
2. 遍历 m_exist_events_map，标记 entityid==entityid 的 event 为 invalid (line 1464-1479)
3. 遍历 _hexidx_array_need_replace 的各分辨率:
   - 对每个 old/new H3 index: getintersectInfos() 收集 IntersectInfoMap 中的相交关系
4. 遍历收集到的 intersectInfos:
   - 对每个 sensor-entity 对:
     - 如果 event 已存在 → re-validate → 检查位置变化 → UPDATE (line 1765)
     - 如果 event 不存在 → 新建 → ADD (line 1793-1838)
5. 清理仍 invalid 的 event → REMOVE (line 1856-1884, 现有 10s hysteresis)

ADD/UPDATE 条件 (line 1765):
  if(event_info.m_sensorposinfo.PARAM_pos_hexidx != new_sensorposinfo.PARAM_pos_hexidx ||
     event_info.m_entityposinfo.PARAM_pos_hexidx != new_entityposinfo.PARAM_pos_hexidx)
  → 发 UPDATE。否则不发。(时间节流 curTimestamp - m_timestamp > 250 被注释掉了)
```

### 1.5 事件生成核心: trigger_refresh_event_by_sensor

```
文件: GaeactorEngine/gaeactor-environment/gaeactor_processor.cpp:1944-2440

参数: sensorid, sensingmedia_id, _sensorinfo, bNeedClear,
       remove_hexidxslist, reserve_hexidxslist, append_hexidxslist

流程:
1. 标记 sensor=sensorid && sensingmedia=sensingmedia_id 的所有 event 为 invalid (line 2047-2063)
2. 收集 remove/append/reserve 三组 H3 cell 的 IntersectInfo (line 2068-2115)
   - 如果 MODE_USING_CLEAR_OLD_SENSOR_SENSINGMEDIA_FORCE_COVER_MODE: 也收集 remove 列表
3. 遍历收集到的 intersectInfos:
   - 对每个 sensor-entity 对 (其中 sensor 匹配当前 sensor):
     - event 已存在 → UPDATE (位置变了) 或保留
     - event 不存在 → ADD
4. 清理仍 invalid 的 event → REMOVE (line 2404-2430, 现有 10s hysteresis)
```

### 1.6 normal 变体的等价函数

```
文件: GaeactorEngine/gaeactor-environment/gaeactor_processor_normal.cpp

refresh_events_by_cores():  line 1275  (entity 侧，939 模式)
refresh_events_by_sensors(): line 1449  (sensor 侧，939 模式)
refresh_event():            line 1034  (全量刷新)

这些函数使用 std::unordered_map 代替 tbb::concurrent_hash_map，
内部逻辑相似但没有分 remove/reserve/append 三组，而是全量扫描。
3 个函数都有 cleanup，同样加了 10s hysteresis。
```

---

## 2. 事件消费 / 分发链路

### 2.1 引擎内部分发

```
所有事件通过 IDENTIFI_EVENT_INFO = std::tuple<addEvents, clearEvents, updateEvents> 传递

分发点:
  GaeactorAgentCoresProcessor::appenddata() line 136-138
    → m_event_update_callback(eventinfo)
  GaeactorAgentSensorsProcessor::dealWaveData() line 186-191
    → m_event_update_callback(eventinfo)
  GaeactorEventEngineProcessor::refreshEvents_by_cores() line 85-88
    → m_event_update_callback(eventinfo)
  GaeactorEventEngineProcessor::refreshEvents_by_sensors() line 108-111
    → m_event_update_callback(eventinfo)

所有 m_event_update_callback 注册到同一个函数:
  GaeactorTransmitManager::dealEventUpdateCallback(IDENTIFI_EVENT_INFO&)
  文件: GaeactorEngine/gaeactor/gaeactortransmitmanager.cpp:198-201

    ↓
  transmitinentifieventinfo(eventlist)  line 243-375
    ↓
  两个出口:
  1. SEND_EVENT_SINGLE 路径:
     → trans_receive_callback() 立即分发
     → m_pGaeactorTransmit->transmitData() 网络发送
  2. 循环缓冲路径:
     → m_pEventDataCircularBufferThread->pushbackData()
```

### 2.2 网络传输

```
GaeactorTransmitManager → transmitData → 共享通道 → WebSocket / binary

wire format:
  [frame_head:4=0xFFFEFDFC] [CRC:4] [datatype:4] [datalen:4] [protobuf:datalen]
  datatype = 0x10 = E_CHANNEL_TRANSMITDATA_TYPE_ENTITY_EVENT_ARRAY
```

### 2.3 runtime-agent 消费 (TypeScript)

```
文件: runtime-agent/src/control-plane/legacy-v1.ts

WebSocket 连接: #ensureWsConnected() line 569
原始数据: #handleBinaryMessage() line 700
  → magic check (0xFCFDFEFF) at offset 0
  → datatype 0x10 → #parseTargetEventProto() line 771
    → protobuf 解码: msg_transeventlistdatasimple_array
    → entries → #applyEventEntries() line 875
      → 只处理 sensorId === "232728568816693254" 的事件 (isFrom3254 guard, line 866)
      → ADD/UPDATE: 存入 #detectedTargets map (key=entityId) line 904-908
      → REMOVE:  从 #detectedTargets 删除 line 876

getSnapshot() line 226
  → 获取 platforms 列表 (AgentRuntimeState / AgentLoadedInstances)
  → #buildWsTargets(platforms) line 875-928
    → 遍历 #detectedTargets
    → 查 sideMap (platform iffcode)
    → 同阵过滤: sSide && eSide && sSide===eSide → DROPPED(sameSide)
    → 不同阵 → INCLUDED
```

### 2.4 Protobuf 消息结构

```protobuf
message msg_transeventlistdatasimple_array {
    repeated msg_transeventlistdatasimple transeventlistdatasimple = 1;
}
message msg_transeventlistdatasimple {
    E_EVENT_MODE eventType = 1;  // 1=ADD, 2=REMOVE, 3=UPDATE
    msg_transeventdata event = 2;
}
message msg_transdata_eventInfo {
    string m_sensorid = 1;
    string m_entityid = 2;
    string m_sensingmediaid = 3;
    msg_transdata_entityposinfo m_sensorposinfo = 4;
    msg_transdata_entityposinfo m_entityposinfo = 5;
    // ... 其他属性
    double m_distance = 9;
}
```

---

## 3. 当前已应用的 Fix 汇总

| 文件 | 行 | 改动 | 目的 |
|------|-----|------|------|
| `gaeactor_processor.cpp` | 1018-1021 | `bDeal=false` → `bUpdateEvent=false` | 固定实体不触发 entity 侧事件刷新 |
| `gaeactor_processor.cpp` (ex) | 1504-1507 | 同上 | |
| `gaeactor_agent_cores_processor.cpp` | 131 | `has_event_updates` 守卫 | 固定实体不触发全量刷新 |
| `gaeactor_processor.cpp` | 2420-2430 | 10s hysteresis (不立即 erase) | 事件跨覆盖周期存活，支持 UPDATE 过渡 |
| `gaeactor_processor.cpp` | 1900-1910 | 同上 | entity 侧 |
| `gaeactor_processor_normal.cpp` | 1261, 1433, 1608 | 同上 | normal 变体 |
| `agentdatadriver.cpp` | 1314-1333 | `transmitSensorData` 同步发送 | DynaModex hub: entity 位置更新时同步发 sensor 覆盖 |
| `gaeactor_event_engine_processor.cpp` | 156 | `refreshEvents()` 已恢复 | 周期全量刷新重新启用 |

---

## 4. 历史问题现象

### 现象: 只有 ADD/REMOVE，永远没有 UPDATE

```
[v1-WS] ADD    sensorId=254, entityId=261, distance=76184, sensorLon=119.487, sensorLat=23.658
[v1-WS] ADD    同上 (多次重复，不同 H3 分辨率)
[v1-WS] REMOVE sensorId=254, entityId=261
[v1-WS] ADD    同上
[v1-WS] REMOVE 同上
... 循环 ...
```

### 根因分析

1. **Sensor 位置不更新**: event 中 `sensorLon/sensorLat` 冻结在 `119.487, 23.658`——需要确认 DynaModex hub 是否已编译

2. **覆盖边界振荡**: 3261 在 3254 感知域 76km 外。H3 离散 cell 在边界反复包含/不包含 3261 的 cell

3. **ADD/UPDATE 条件过严** (line 1765): UPDATE 只在 `PARAM_pos_hexidx` 变化时触发。如果 3261 是固定点（H3 不变），即使 sensor 位置变了也不发 UPDATE。需要解除注释 `curTimestamp - event_info.m_timestamp > 250` 或加时间节流

4. **周期全量刷新与 sensor 覆盖更新的竞态**: `refreshEvents()` 每 16ms 全量重置事件，`update_hexindex_sensor` 在 sensor 覆盖数据到达时更新——两者在同一个 `m_exist_events_map` 上操作，存在竞态窗口

5. **DynaModex sensor 覆盖数据采用旧位置**: `agentdatadriver.cpp` 中 `smd->h3indexlist()` 返回的是 sense() 在 entity step 后计算的覆盖 H3 阵列，但 DynaModex hub 需要重新编译才能生效
