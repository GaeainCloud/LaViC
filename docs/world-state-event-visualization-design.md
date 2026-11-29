# runtime-agent 世界状态事件列表可视化设计文档

对应 Issue：GAEA-686
适用范围：runtime-agent 命令中心左侧“世界状态”分页中的事件列表
版本：v0.1
日期：2026-07-24

## 1. 背景

当前左侧“世界状态”分页中的事件列表已经能展示实时事件，但主要呈现形式仍接近仿真底层日志。截图中可以看到：

- 事件标题直接使用 `airtanker;y5;deqing 4196`、`munition;fire-suppression-bomb...` 这类 raw id。
- 多条“目标回波更新”连续出现，但没有聚合和重点提炼。
- `80%` 直接裸露，缺少“置信度 / 火势强度 / 健康度 / 完成度”等语义说明。
- `OODA-感知` 只作为标签出现，没有说明它在决策链路中的位置。
- 经纬度、tick、实体 id 都存在，但没有和地图、任务、执行器形成明显联动。

这导致用户虽然能看到事件，但很难快速回答：

- 世界发生了什么；
- 哪些事件最重要；
- 哪个实体或目标受影响；
- 这个事件属于 OODA 的哪个阶段；
- 这个事件是否触发了后续决策或执行；
- 用户应该看哪里、关注谁、做什么判断。

因此，事件列表需要从“底层事件日志”升级为“态势事件流”。

## 2. 设计目标

1. 事件主视图使用业务语言，而不是 raw event key / raw entity id。
2. 事件卡片能表达“谁、对谁、发生了什么、影响是什么、发生在何时何地”。
3. OODA 阶段作为事件的可选维度显示，不强行把所有世界事件都归入 OODA。
4. 重复低价值事件默认聚合，关键事件置顶。
5. 事件能够联动地图、目标、执行器和任务。
6. raw 数据保留在调试详情中，但不作为主阅读面。
7. 新事件进入系统时，必须有完整可显示字段；语义缺失时使用 fallback 并显式标记。

## 3. 非目标

1. 不改变 LaViC 引擎事件语义。
2. 不把前端做成 raw event 解析中心。
3. 不要求所有事件一开始都有完美业务文案。
4. 不删除 raw payload，raw 数据仍用于调试。
5. 不把世界状态事件等同于 OODA 事件；OODA 是事件的一个视角，不是唯一分类。

## 4. 当前问题拆解

| 问题 | 截图表现 | 影响 |
|---|---|---|
| raw id 作为标题 | `airtanker;y5;deqing 4196` | 用户不知道实体是谁 |
| 百分比无语义 | `80%` | 不知道表示置信度还是状态值 |
| 事件重复 | 多条“目标回波更新” | 重点被低价值刷新淹没 |
| OODA 标签弱 | `OODA-感知` | 不知道是否进入判断、决策、行动 |
| 位置不可操作 | 只展示坐标 | 用户不能快速定位地图实体 |
| 状态变化不可见 | 只写“更新” | 不知道更新前后差异 |
| raw 调试信息过早暴露 | raw id、tick、event key 直接在主视图 | 阅读成本高 |

## 5. 信息架构

建议把世界状态事件区分为 5 个层次：

```text
世界状态概览
  -> 关键事件摘要
  -> 事件分组 / 筛选
  -> 事件卡片列表
  -> OODA / trace 链路
  -> raw 调试详情
```

### 5.1 世界状态概览

保留当前顶部概览，但需要让数值更有业务含义：

```text
世界状态：LIVE
阶段：发现
平台：15
目标：7
执行器：58
告警：20
关键事件：3
```

建议新增“关键事件”或“高优先级事件”计数，避免用户只看到总量。

### 5.2 事件分组

默认分组建议：

- 关键告警
- 火情变化
- 目标/回波更新
- 执行器状态
- 命令与反馈
- 系统/维护事件

OODA 阶段作为筛选维度：

- 观察
- 判断
- 决策
- 行动
- 反馈

### 5.3 事件卡片

事件卡片主结构：

```text
[严重度图标] 事件标题                         [OODA阶段] [时间]
事件摘要
来源：xxx    目标：xxx    位置：xxx
关键指标：置信度 80% / 火势 62% -> 80%
操作：定位 / 查看链路 / 展开详情
```

示例：

```text
发现：运-5灭火机 4196 被巡查无人机探测到    [观察] [T+174202]
巡查无人机 4202 在德清区域更新目标回波
来源：巡查无人机 4202    目标：运-5灭火机 4196
置信度：80%    位置：119.9379, 30.7409 H=200
```

### 5.4 事件聚合

对同类、同来源、同 tick 窗口内的事件默认聚合。

聚合前：

```text
目标回波更新：运-5灭火机 4196
目标回波更新：运-5灭火机 4197
目标回波更新：运-5灭火机 4201
目标回波更新：灭火弹 174209
```

聚合后：

```text
目标回波更新 4 条
巡查无人机 4202 更新了 3 架灭火机、1 枚灭火弹的位置
```

展开后再显示明细。

### 5.5 OODA / trace 链路

事件详情中展示该事件所在的 OODA 链路：

```text
观察：发现火源 001 强度上升
  -> 判断：火势向东北扩散，威胁居民区
  -> 决策：派运-5灭火机 4196 投弹
  -> 行动：命令已下发
  -> 反馈：火源 hp 100 -> 70
```

这要求事件具备 `cycleId`、`traceId`、`parentEventId` 或 `commandId` 中至少一个链路字段。

### 5.6 raw 调试详情

raw event key、payload、原始坐标、原始实体 id 默认折叠，点击“调试详情”再展开。

## 6. 数据模型

建议新增 `WorldEventDisplayModel`，由 runtime-agent 在事件聚合阶段生成，前端只消费 `display`。

```ts
type OodaPhase = "observe" | "orient" | "decide" | "act" | "feedback";
type EventSeverity = "info" | "warning" | "critical";
type DisplayQuality = "exact" | "derived" | "fallback";

type WorldEventMetric = {
  label: string;
  value: string;
  previousValue?: string;
  trend?: "up" | "down" | "flat";
};

type WorldEventDisplayModel = {
  eventId: string;
  rawEventType: string;
  eventTypeLabel: string;

  title: string;
  summary: string;

  oodaPhase?: OodaPhase;
  oodaPhaseLabel?: string;

  sourceId?: string;
  sourceLabel?: string;
  targetId?: string;
  targetLabel?: string;
  executorId?: string;
  executorLabel?: string;

  severity: EventSeverity;
  severityLabel: string;

  confidenceLabel?: string;
  timeLabel: string;
  tick?: number;
  locationLabel?: string;

  metrics: WorldEventMetric[];

  cycleId?: string;
  traceId?: string;
  parentEventId?: string;
  commandId?: string;
  relatedEntityIds: string[];

  isAggregated: boolean;
  aggregateCount?: number;
  children?: WorldEventDisplayModel[];

  quality: DisplayQuality;
  missingFields: string[];
  raw: unknown;
};
```

## 7. 数据来源与责任边界

| 数据 | 主要来源 | 责任方 |
|---|---|---|
| raw event type | LaViC / runtime-agent event stream | 引擎 / runtime-agent |
| tick / time | 仿真 tick、runtime time | runtime-agent |
| source / target / executor id | event payload、world snapshot、command state | runtime-agent |
| sourceLabel / targetLabel | entity display catalog、executor display model | runtime-agent |
| OODA 阶段 | OODA loop、event catalog 映射 | runtime-agent |
| 事件中文名 | forest-fire event display catalog | runtime-agent / 想定维护者 |
| severity | event catalog、规则分类、业务阈值 | runtime-agent |
| metrics | world diff、payload、engine feedback | runtime-agent |
| trace 链路 | cycleId、traceId、commandId、parentEventId | runtime-agent |
| raw | 原始事件 | runtime-agent 保留 |

前端职责：渲染 `display`，不负责推断事件语义。

## 8. 森林防火事件分类

### 8.1 事件分类表

| 分类 | 示例事件 | 默认严重度 | 展示方式 |
|---|---|---|---|
| 火情发现 | 发现新火源 | critical | 置顶 |
| 火势变化 | 火势增强、hp 变化 | warning / critical | 显示 before / after |
| 目标回波 | 目标位置刷新 | info | 默认聚合 |
| 执行器状态 | 飞机可用、失联、到达投弹区 | info / warning | 关联执行器 |
| 命令下发 | 命令已下发、执行器接受 | info | 关联任务和执行器 |
| 执行反馈 | 投弹命中、未命中、任务失败 | warning / critical | 置顶 |
| 系统事件 | 心跳、生命周期、资源回收 | info | 默认折叠 |

### 8.2 事件字典示例

| raw event | 中文标题 | OODA 阶段 | 严重度 |
|---|---|---|---|
| `target.echo.updated` | 目标回波更新 | observe | info |
| `fire.detected` | 发现火源 | observe | critical |
| `fire.intensity.changed` | 火势强度变化 | observe | warning |
| `fire.hp.changed` | 火源生命值变化 | feedback | warning |
| `aircraft.position.updated` | 灭火飞机位置更新 | observe | info |
| `command.dispatched` | 命令已下发 | act | info |
| `executor.accepted` | 执行器已接受命令 | act | info |
| `bomb.released` | 灭火弹已投放 | act | warning |
| `bomb.hit` | 灭火弹命中目标 | feedback | warning |
| `task.failed` | 任务失败 | feedback | critical |

## 9. 归一化流程

```text
raw world event
  + world snapshot
  + entity display catalog
  + executor display model
  + command/task state
  + forest-fire event catalog
        |
        v
normalizeWorldEventDisplay()
        |
        v
aggregateWorldEvents()
        |
        v
validateWorldEventDisplay()
        |
        v
WorldEventDisplayModel[]
        |
        v
world state UI
```

### 9.1 normalizeWorldEventDisplay

职责：

- 把 raw event type 映射为中文事件类型；
- 从 payload 中抽取 source、target、executor；
- 关联世界快照补齐实体名、位置、状态；
- 判断 OODA 阶段；
- 生成 title / summary；
- 提取 metrics 和 world diff；
- 设置 severity 和 quality。

### 9.2 aggregateWorldEvents

默认聚合规则：

- raw event type 相同；
- source 相同或 target 类型相同；
- tick 距离在配置窗口内；
- severity 为 info；
- 没有独立决策价值。

不能聚合的事件：

- critical 事件；
- 任务失败；
- 新火源发现；
- 投弹命中 / 未命中；
- 执行器失联；
- command 状态变化。

### 9.3 validateWorldEventDisplay

必填字段：

- `eventId`
- `rawEventType`
- `eventTypeLabel`
- `title`
- `summary`
- `severity`
- `severityLabel`
- `timeLabel`
- `metrics`
- `relatedEntityIds`
- `quality`
- `missingFields`
- `raw`

如果无法补齐业务语义，也必须 fallback。

## 10. 字段兜底策略

优先级：

1. event display catalog 显式�