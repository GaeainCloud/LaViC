# Runtime Agent 前置航迹融合开发设计

## 1. 背景与问题

S01 对抗防空想定要求攻击、截击和防空 TaskGoal 必须建立在已确认敌方航迹上。最近一轮真实运行中，
控制面持续返回 `target_detected` / `target_updated`，但 `RuntimeSnapshot.tracks` 始终为空。任务规划
Agent 因而按规则持续返回 `patches: []`，最终没有 TaskGoal，也没有可投影的 Todo。

该问题不是 TodoScheduler、前端投影或 LLM 输出解析故障，而是 TaskGoal 创建之前缺少确定性的
“原始回波 -> confirmed track”状态层。现有 `TemporalEvidenceLedger` 服务于已有 TaskGoal 的结果判定，
不能承担前置航迹融合。

## 2. 目标

1. 在 LLM 和 TaskGoal 规划之前，把跨仿真 tick 的合法探测融合为可审计 confirmed track。
2. 航迹按真实观测源、目标和双方 IFF 建账；同阵营回波不得进入账本。
3. 至少两个不同事件 tick 的有效探测才能确认，重复投递同一事件不能增加证据数。
4. `target_removed` 立即撤销对应来源与目标的航迹；长期无新证据的航迹自动过期。
5. 保留控制面原生 tracks，并把运行时合成航迹合并到同一 `RuntimeSnapshot.tracks`。
6. TaskGoal 世界摘要和 LLM 紧凑提示必须保留 confirmed、IFF、首次/末次观测 tick 和证据数。
7. 行为通过 workspace runtime 配置显式启用，避免改变不需要 IFF 航迹融合的既有想定。

## 3. 非目标

- 不用 TaskGoal 表达航迹本身。
- 不让 LLM 判断两个事件是否来自不同 tick。
- 不把静态目标坐标、平台列表或动作参数默认值当成探测证据。
- 不修改已有的任务后置 `TemporalEvidenceLedger` 语义。
- 本轮不实现概率数据关联、卡尔曼滤波或多传感器坐标估计。

## 4. 配置契约

在 `runtime.json` 的 `taskGoal` 下增加可选配置：

```json
{
  "taskGoal": {
    "trackFusion": {
      "enabled": true,
      "minDistinctTicks": 2,
      "maxAgeTicks": 30,
      "requireOpposingIff": true
    }
  }
}
```

- `enabled`：默认 `false`，只有明确声明的 workspace 启用。
- `minDistinctTicks`：确认所需不同事件 tick 数，默认 `2`。
- `maxAgeTicks`：按 runtime tick 计算的无新证据失效窗口，默认 `30`。
- `requireOpposingIff`：默认 `true`；来源或目标 IFF 缺失、或两者相同，均不形成航迹。

## 5. 数据流与职责边界

```text
ControlPlane RuntimeSnapshot
  targets + recentEvents + platforms
             |
             v
PreTaskTrackFusionLedger.observe(snapshot, runtimeTick)
  - 解析 sourceAgentId / targetId
  - 从事件、目标和平台补齐 sourceIffcode / targetIffcode
  - eventId 与 source-target-tick 双重去重
  - 跨不同事件 tick 累计
  - REMOVE / timeout 撤销
             |
             v
RuntimeSnapshot.tracks = native tracks + confirmed synthesized tracks
             |
             +--> Blackboard / Command Center
             +--> TaskGoal worldStateSummary
             +--> coordinator / reviewer LLM
             +--> TaskGoal -> Todo -> Executor
```

航迹融合位于 snapshot 摄取入口，必须先于 Blackboard 写入、TaskGoal runtime tick 和主动执行循环。
这样所有下游消费者看到的是同一份事实，避免 API 页面显示与规划输入不一致。

## 6. 账本键与状态

账本键使用：

```text
recordSig + sourceAgentId + targetId
```

每条账本记录至少包含：

- 稳定 `trackId`；
- `sourceAgentId`、`targetId`、双方 IFF；
- `collecting` / `confirmed` 状态；
- 去重后的事件 ID；
- 不同事件 tick 集合、首次/末次事件 tick；
- 首次/末次 runtime tick；
- 最新合法位置、速度、航向、距离和置信度；
- 目标名称、类型、canonical/semantic ID 与来源名称；
- 最近一次状态变化原因。

账本只把 confirmed 记录写入 `snapshot.tracks`。collecting 状态留在内部诊断中，不能被攻击规划器
误当成可交战航迹。

## 7. 事件解析与判定规则

### 7.1 接纳

接纳 `target_detected` 和 `target_updated`。字段允许来自事件顶层或 `payload`：

- 来源：`sourceAgentId`、`detectedBy`、`sensorId`；
- 目标：`targetId`、`entityId`、`canonicalTargetId`、`semanticId`；
- tick：优先 `simTime`，其次 `tickId`；
- 位置：`location`、`position`、`detectionLocation`。

事件缺少 IFF 时，从当前 snapshot 的平台和目标记录补齐。启用 `requireOpposingIff` 后，双方 IFF
必须同时存在且不相等。

### 7.2 去重

同一 `eventId` 只处理一次。事件没有稳定 ID 时，以
`eventType + sourceAgentId + targetId + eventTick` 建立语义去重键。滚动 `recentEvents` 在后续 snapshot
中重复出现时，不刷新最后观测时间，也不增加证据。

### 7.3 确认

同一账本键达到 `minDistinctTicks` 后进入 confirmed。多个同帧 ADD/UPDATE 仍只算一个 tick。确认后
继续用新证据刷新位置和最后观测 tick，但稳定 `trackId` 不变。

### 7.4 撤销和过期

- `target_removed`：删除匹配来源与目标的账本记录；若 REMOVE 缺少来源，则删除该目标全部来源记录。
- IFF 变为相同或缺失：不接纳新证据；已经确认的记录按过期窗口自然失效。
- 当前 runtime tick 与最后一次有效新证据超过 `maxAgeTicks`：删除记录。
- 会话停止或重新创建：账本随 SessionState 释放，不跨 recordSig 污染。

## 8. 航迹输出字段

合成航迹至少输出：

```json
{
  "trackId": "runtime-track-<stable-hash>",
  "status": "confirmed",
  "confirmed": true,
  "sourceAgentId": "<sensor-instance-id>",
  "targetId": "<target-instance-id>",
  "sourceIffcode": "<iff>",
  "targetIffcode": "<iff>",
  "observationCount": 2,
  "distinctTickCount": 2,
  "firstSeenTick": 904,
  "lastSeenTick": 921,
  "location": { "lon": 0, "lat": 0, "hgt": 0 },
  "confidence": 0.8,
  "provenance": "runtime_pre_task_track_fusion"
}
```

TaskGoal 摘要和最终 LLM prompt 必须保留以上门控字段，不能只保留 targetId 与位置。

## 9. AWACS 启动与任务门控

AWACS 支援航线属于无条件任务准备，不依赖 confirmed 敌方航迹。S01 的蓝方指挥合同必须明确：

1. 若 `blue-awacs-01` 尚未执行支援航线且没有同类活动 TaskGoal，先创建 AWACS 平台机动任务；
2. 该任务只绑定 AWACS 自身的飞行执行器；
3. confirmed track 只门控攻击机派出和武器释放，不门控 AWACS 启动；
4. UCAV 继续保持想定内自动侦察，不为其重复创建启动 Todo。

本轮通过强化 Agent 合同与 confirmed track 输入解除启动死锁；若真实运行仍出现 LLM 稳定漏建
AWACS 准备任务，再单独引入声明式 bootstrap TaskGoal，不在航迹账本中硬编码实例名称。

## 10. 日志与可观测性

每次状态变化写结构化 runtime 日志：

- `track_fusion.confirmed`：trackId、source、target、IFF、distinct ticks；
- `track_fusion.removed`：REMOVE 事件引用；
- `track_fusion.expired`：最后证据 tick 和失效窗口；
- 每个 world tick 的 `nativeTrackCount`、`synthesizedTrackCount`、`confirmedTrackCount`。

日志不得包含 API key 或完整模型请求密钥。

## 11. 测试与验收

### 11.1 单元测试

1. 一个事件 tick 不确认，第二个不同 tick 后确认。
2. 同 eventId 或同 source-target-tick 重复事件不累计。
3. 同阵营、IFF 缺失事件被拒绝。
4. REMOVE 立即撤销。
5. 超过 `maxAgeTicks` 自动过期。
6. 原生 tracks 与合成 tracks 合并且不重复。
7. 摘要和 LLM prompt 保留 confirmed、IFF、证据 tick 字段。

### 11.2 S01 运行验收

1. UCAV/AWACS 连续两次合法敌方探测后 `tracks > 0`。
2. LLM 日志中的 Current World State 能看到 `confirmed=true`、双方 IFF 和两个不同 tick。
3. 蓝方生成 AWACS 支援或首架攻击机出动 TaskGoal，Todo 页面出现对应任务。
4. confirmed 之前不得出现武器释放 Todo。
5. 红方 EWR 确认蓝方攻击机后生成截击任务；SAM 仍受第二层门控约束。
6. runtime-agent、后端与前端健康检查通过，finish-check 无新增未解释运行产物。
