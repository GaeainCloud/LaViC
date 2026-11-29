# GAEA-285 指挥室页面优化：Codex 开发指导文档 v2

## 1. 文档目的

本文用于指导 Codex 按最新评审意见开发“指挥室页面以及流程优化”。本版以用户最新页面规划和已产出的静态前端预览为准，目标是把当前信息过载的指挥室改造成更适合任务编排、实时决策观察和执行状态监控的工作台。

开发时优先参考以下最新版结构：

- 左侧：`世界状态` 与 `可用执行器` 分页/Tab 切换。
- 中间上部：任务目标 Todo 区，每个任务目标必须携带绑定执行器，完成后显示勾选状态。
- 中间下部：全部执行器执行情况。
- 右侧：模型思考过程，最终结果以常规 LLM 对话形式展示，并预留后续实时决策输入框。
- 底部：保持 Tick 时间线。

已有静态预览附件 `index.html` 和 `preview.png` 可作为视觉结构参考，但最终实现应接入项目真实数据源，不应停留在静态假数据。

## 2. 开发目标

本次开发的核心目标不是重做产品风格，而是在现有深色专业控制台气质基础上重建信息层级。

必须达成：

- 默认视图能快速看清世界摘要、可用执行器、任务目标完成情况、全部执行器当前状态、模型决策过程和 Tick 时间线。
- 任务目标成为页面主叙事：每个目标像 Todo 项一样显示状态、绑定执行器、目标对象和执行反馈。
- 模型思考过程独立在右侧，展示方式接近常规 LLM 对话，并为后续人工输入或实时决策交互预留输入框。
- 执行器状态从长日志/原始字段中抽离，统一变成可扫描的列表或表格。
- 长 ID、原始 JSON、trace、debug 字段默认收纳到详情抽屉或折叠区。

非目标：

- 不做营销式页面、说明页或与指挥室无关的视觉重做。
- 不优先改后端协议，除非现有数据确实无法表达任务目标、执行器、模型消息或 Tick 时间线。
- 不把所有历史日志塞进默认视图。
- 不为每种对象单独做一套弹窗，详情交互应统一。

## 3. 目标页面结构

推荐页面组件树：

```text
CommandRoomPage
├── CommandHeader
├── CommandRoomShell
│   ├── LeftStatusPanel
│   │   ├── WorldStateTab
│   │   └── ExecutorCatalogTab
│   ├── MainWorkArea
│   │   ├── TaskGoalBoard
│   │   └── ExecutorExecutionPanel
│   └── ModelThinkingPanel
│       ├── ModelMessageStream
│       ├── FinalResultMessage
│       └── DecisionInputPlaceholder
├── TickTimeline
└── EntityDetailDrawer
```

推荐布局：

```text
┌────────────────────────────────────────────────────────────────────────────┐
│ 顶部：场景 / 策略 / 模型 / 当前 Tick / 运行状态 / 主操作                   │
├─────────────────┬──────────────────────────────────────┬───────────────────┤
│ 左侧             │ 中间                                 │ 右侧              │
│ World/Executors │ 上：任务目标 Todo                     │ 模型思考消息流     │
│ Tab + 分页       │ 下：全部执行器执行情况                │ 最终结果 + 输入框  │
├─────────────────┴──────────────────────────────────────┴───────────────────┤
│ 底部：Tick 时间线                                                           │
└────────────────────────────────────────────────────────────────────────────┘
```

桌面宽屏建议比例：

| 区域 | 建议尺寸 |
| --- | --- |
| 左侧栏 | 300-340px |
| 中间主区 | 自适应，占最大宽度 |
| 右侧栏 | 360-420px |
| 底部 Tick 时间线 | 56-72px 高 |
| 中间上部任务目标 | 中间高度的 38%-45% |
| 中间下部执行器状态 | 中间高度的 55%-62% |

## 4. 模块开发说明

### 4.1 CommandHeader

顶部只保留全局状态和主操作，不承载长字段。

默认展示：

- 当前场景或任务名称。
- 当前策略。
- 当前模型/智能体。
- 当前 Tick 或仿真时间。
- 运行状态。
- 主操作按钮，例如开始、暂停、重置、导出。

多余运行参数放入二级展开、详情抽屉或调试折叠区。

### 4.2 LeftStatusPanel

左侧固定为两类信息的分页/Tab：

```text
[ 世界状态 ] [ 可用执行器 ]
```

#### WorldStateTab

只展示全局摘要，避免堆叠原始日志。

建议字段：

| 字段 | 展示方式 |
| --- | --- |
| 当前 Tick | 数字或短文本 |
| 运行阶段 | badge |
| 平台数 | 指标卡 |
| 目标数 | 指标卡 |
| 可用执行器数 | 指标卡 |
| 事件数 | 指标卡 |
| 告警数 | 高亮指标 |
| 关键异常 | 最多 3 条摘要 |

交互：

- 点击异常摘要打开 `EntityDetailDrawer`。
- 世界状态页不显示完整 JSON，完整原始状态放入详情抽屉或折叠区。

#### ExecutorCatalogTab

展示所有可用执行器，支持搜索、状态筛选和分页。

执行器卡片默认字段：

| 字段 | 展示方式 | 说明 |
| --- | --- | --- |
| 名称/短 ID | 主标题 | 长 ID 只显示后 6 位或可读短名 |
| 状态 | badge | idle、pending、running、success、error 等 |
| 能力标签 | tag | 如 heading、speed、route、fire |
| 当前绑定目标 | 单行摘要 | 无任务时显示 idle |
| 当前动作 | 单行摘要 | 没有则省略 |

不要在卡片中直接展示完整坐标、长 ID、原始属性、trace 或 debug 字段。

分页建议：

- 每页 8-12 个执行器，视现有密度调整。
- 筛选项至少包含：全部、空闲、执行中、异常。
- 如果现有组件已有分页或虚拟滚动能力，优先复用。

### 4.3 TaskGoalBoard

中间上部是页面核心，表达“任务目标是否完成”。

每个任务目标按 Todo 项展示：

| 字段 | 必需性 | 说明 |
| --- | --- | --- |
| 完成状态 | 必须 | 未开始、执行中、完成、失败 |
| 任务目标名称 | 必须 | 主标题 |
| 目标对象 | 必须 | 目标名称或短 ID |
| 绑定执行器 | 必须 | 每个任务目标需要携带执行器 |
| 优先级 | 建议 | 可用 badge |
| 当前 Tick | 建议 | 展示最近更新时间 |
| 执行反馈 | 必须 | pending、running、success、error |

状态视觉：

- 未开始：空心圆或灰色状态点。
- 执行中：进度态或青色状态点。
- 完成：显示勾选状态。
- 失败：红色状态点和失败摘要。

交互：

- 点击任务目标：打开详情抽屉，展示任务目标、绑定执行器、目标对象、最近模型决策和原始数据。
- 点击绑定执行器标签：打开执行器详情。
- 如果任务目标超过 6 个，使用滚动或分页，不要继续压缩字号。

### 4.4 ExecutorExecutionPanel

中间下部展示全部执行器执行情况，目标是回答“每个执行器现在在干什么”。

推荐使用紧凑表格或分组列表：

```text
执行器 | 当前动作 | 关联任务 | 目标 | 状态 | 最近反馈 | Tick
```

状态语义：

| 状态 | 建议色彩语义 |
| --- | --- |
| idle | 灰色 |
| pending | 橙色 |
| running | 青色或蓝色 |
| success | 绿色 |
| error | 红色 |

交互：

- 点击行：打开执行器详情。
- 点击任务或目标字段：打开对应详情。
- 异常状态必须在默认视图可见，不能只藏在详情里。
- 列宽要稳定，长文本使用省略号和 tooltip，不允许挤压其他列。

### 4.5 ModelThinkingPanel

右侧模块展示模型思考过程、最终结果和输入框预留。整体要像常规 LLM 对话，而不是日志列表。

消息流类型建议：

| 类型 | 用途 |
| --- | --- |
| observation | 态势观察 |
| reasoning | 模型推理摘要 |
| assignment | 执行器分配 |
| command | 指令生成 |
| feedback | 执行反馈 |
| error | 异常 |

消息默认字段：

- 类型。
- Tick 或时间。
- 摘要。
- 关联任务。
- 关联执行器/目标短名称。
- 状态。

右侧结构建议：

```text
模型思考过程
├── 最近消息流
├── 最终结果消息块
└── 输入框预留：[询问模型或输入人工干预指令...] [发送]
```

输入框当前可以置灰，但布局上必须保留，便于后续接入实时决策功能。

原始 prompt、tokens、usage、完整 trace、原始 JSON 默认折叠，不进入消息气泡主体。

### 4.6 TickTimeline

底部 Tick 时间线保持现有位置和横向结构。

建议增强但不重构：

- 当前 Tick 高亮。
- 关键事件点标记。
- 左右翻页或拖动查看。
- 点击 Tick 时联动主区域数据。

如果现有 Tick 时间线可用，优先保留其数据结构和交互，只调整与新布局的尺寸适配。

### 4.7 EntityDetailDrawer

统一详情入口，避免各模块分别做弹窗。

触发来源：

- 世界状态异常摘要。
- 执行器卡片。
- 任务目标。
- 执行器执行表格行。
- 模型消息。
- Tick 事件点。

详情抽屉至少支持：

- 基础信息。
- 状态与关键指标。
- 关联任务/执行器/目标。
- 最近模型消息或执行反馈。
- 原始 JSON 折叠面板。
- 长 ID 复制。

页面级维护统一选择状态：

```ts
type DetailSelection =
  | { kind: "world"; id?: string }
  | { kind: "executor"; id: string }
  | { kind: "taskGoal"; id: string }
  | { kind: "target"; id: string }
  | { kind: "modelMessage"; id: string }
  | { kind: "tickEvent"; id: string }
  | null;
```

## 5. 数据与 ViewModel 建议

Codex 应先定位现有页面数据源，再新增前端 ViewModel 映射层。不要把后端原始对象直接散落在 JSX/模板中。

建议类型：

```ts
type WorldStateSummary = {
  tick: number | string;
  phase?: string;
  platformCount?: number;
  targetCount?: number;
  executorCount?: number;
  eventCount?: number;
  alertCount?: number;
  keyAlerts: Array<{
    id: string;
    level: "info" | "warning" | "error" | string;
    summary: string;
    raw: unknown;
  }>;
  raw: unknown;
};

type ExecutorSummary = {
  id: string;
  shortId: string;
  name: string;
  status: "idle" | "pending" | "running" | "success" | "error" | string;
  capabilityTags: string[];
  currentTaskId?: string;
  currentTaskTitle?: string;
  targetId?: string;
  targetLabel?: string;
  currentAction?: string;
  lastFeedback?: string;
  tick?: number | string;
  raw: unknown;
};

type TaskGoalSummary = {
  id: string;
  title: string;
  targetId?: string;
  targetLabel?: string;
  executorIds: string[];
  executorLabels: string[];
  priority?: "low" | "medium" | "high" | string;
  status: "todo" | "running" | "done" | "error" | string;
  feedback?: string;
  tick?: number | string;
  raw: unknown;
};

type ModelThinkingMessage = {
  id: string;
  type: "observation" | "reasoning" | "assignment" | "command" | "feedback" | "error" | string;
  tick?: number | string;
  role?: "model" | "system" | "executor" | "user" | string;
  summary: string;
  relatedTaskIds?: string[];
  relatedExecutorIds?: string[];
  relatedTargetIds?: string[];
  status?: "pending" | "running" | "success" | "error" | string;
  raw: unknown;
};

type TickTimelineItem = {
  id: string;
  tick: number | string;
  label?: string;
  status?: "normal" | "current" | "warning" | "error" | string;
  eventCount?: number;
  raw: unknown;
};
```

建议辅助函数：

- `toShortId(id)`：统一长 ID 显示规则。
- `formatWorldState(raw)`：生成左侧世界状态摘要。
- `formatExecutors(raw)`：生成执行器列表和执行状态表数据。
- `formatTaskGoals(raw)`：生成任务目标 Todo 数据。
- `formatModelMessages(raw)`：生成右侧 LLM 消息流。
- `formatTickTimeline(raw)`：生成底部 Tick 时间线数据。
- `getStatusTone(status)`：统一状态到颜色、图标和 badge 文案。

## 6. Codex 实施步骤

### Step 1：定位现有页面和数据来源

使用 `rg` 查找指挥室页面、执行器、决策日志、任务目标、Tick 时间线相关代码。

建议关键词：

```text
CommandRoom
command room
executor
decision
thinking
timeline
tick
task
goal
simulation
trace
```

记录现有字段结构后再改 UI，不要先猜数据模型。

### Step 2：抽 ViewModel mapper

在指挥室页面附近新增 mapper，将原始数据统一收敛成 `WorldStateSummary`、`ExecutorSummary`、`TaskGoalSummary`、`ModelThinkingMessage`、`TickTimelineItem`。

这样后续真实接口字段变化时，只需要改 mapper，不需要到处改组件。

### Step 3：重组页面骨架

先搭出稳定布局：

1. `CommandHeader`
2. `CommandRoomShell`
3. `LeftStatusPanel`
4. `MainWorkArea`
5. `ModelThinkingPanel`
6. `TickTimeline`
7. `EntityDetailDrawer`

布局稳定后再补视觉细节和交互，不要一开始就在单个大组件里堆逻辑。

### Step 4：实现左侧分页

先完成 `世界状态` 和 `可用执行器` 两个 Tab。

验收重点：

- Tab 切换流畅。
- 可用执行器支持分页或滚动。
- 默认字段精简。
- 点击对象能打开统一详情抽屉。

### Step 5：实现中间任务与执行器状态

优先实现 `TaskGoalBoard`，再实现 `ExecutorExecutionPanel`。

验收重点：

- 任务目标必须携带执行器。
- 完成态显示勾选。
- 异常态默认可见。
- 执行器状态表能回答“谁在执行什么、关联哪个任务、目标是谁、最近反馈是什么”。

### Step 6：实现右侧 LLM 对话式决策区

实现消息流、最终结果消息块和输入框占位。

验收重点：

- 右侧不是普通日志表，而是对话/消息流。
- 最终结果视觉上像 LLM 回复。
- 输入框占位存在，当前可置灰。
- 原始 JSON 和 trace 默认折叠。

### Step 7：保留并适配底部 Tick 时间线

保留现有 Tick 时间线主结构，适配新布局高度。

验收重点：

- 当前 Tick 高亮。
- 不与三栏内容重叠。
- 普通笔记本宽度下仍可用。

### Step 8：联动详情抽屉

所有主要对象共用一个详情抽屉。

验收重点：

- 世界异常、执行器、任务目标、执行器状态行、模型消息、Tick 事件都能进入详情。
- 详情中能看到完整原始数据，但默认折叠。
- 长 ID 有复制入口。

### Step 9：验证

完成后运行项目已有检查命令，例如 lint、test、build。若项目没有对应命令，在结果中明确说明。

前端需要人工或浏览器验证：

- 桌面宽屏。
- 普通笔记本宽度。
- 数据量较多时的执行器分页、任务滚动、消息滚动。
- 文本不溢出，控件不重叠，底部 Tick 不遮挡主内容。

## 7. 视觉与交互约束

- 保持深色、专业、工程化控制台风格。
- 页面应服务指挥/演示/调试，不做装饰性大图或营销式 hero。
- 不使用大面积无信息装饰。
- 不把卡片套在卡片里；模块应使用清晰边界和紧凑信息层级。
- 按钮优先使用图标加 tooltip，常见操作不要用冗长文字按钮。
- 长文本必须省略并提供 tooltip 或详情，不允许撑破布局。
- 状态颜色必须一致，不同模块不能各自定义一套状态语义。
- 字号不要靠视口宽度动态缩放；拥挤时应减少默认字段或分页。

## 8. 验收标准

开发完成后必须满足：

- 左侧有 `世界状态 / 可用执行器` 分页或 Tab，且可用执行器支持分页或滚动。
- 中间上部是任务目标 Todo，每个任务目标能看到绑定执行器，完成后有勾选态。
- 中间下部是全部执行器执行情况，能看出执行器、动作、关联任务、目标、状态、最近反馈和 Tick。
- 右侧是模型思考过程，展示方式接近 LLM 对话，包含最终结果消息块。
- 右侧底部预留对话输入框，后续可接实时决策能力。
- 底部 Tick 时间线保持存在，并适配新布局。
- 原始 JSON、trace、debug 字段不在默认主视图中堆叠。
- 点击核心对象可打开统一详情抽屉。
- 异常状态在默认视图中可直接发现。
- 页面在桌面和普通笔记本宽度下没有明显文本溢出、重叠或底部遮挡。
- 变更范围集中在指挥室页面及其必要的局部组件/mapper，不做无关全局重构。

## 9. 风险与处理建议

| 风险 | 影响 | 建议 |
| --- | --- | --- |
| 现有数据没有显式任务目标 | 中间 Todo 无法直接渲染 | 先从决策结果或执行链路推导 `TaskGoalSummary`，必要时再提出后端字段补充 |
| 执行器数量过多 | 左侧和下方表格拥挤 | 左侧分页，下方表格固定行高并滚动 |
| 模型思考日志过长 | 右侧重新变成日志墙 | 默认显示最近消息，原始内容折叠，支持按类型筛选 |
| Tick 时间线占用高度不稳定 | 主布局被挤压 | 固定底部高度，主区域用 `calc()` 或布局容器扣除 |
| 详情入口分散 | 交互不一致且难维护 | 页面级统一 `DetailSelection` 和 `EntityDetailDrawer` |
| 旧组件耦合严重 | 改动范围失控 | 先包一层 ViewModel mapper 和新布局 shell，逐步迁移内部模块 |

## 10. 可直接交给 Codex 的开发提示词

```text
请实现 GAEA-285 指挥室页面优化，按最新评审意见改造页面。

目标布局：
1. 顶部保留场景、策略、模型、当前 Tick、运行状态和主操作。
2. 左侧做“世界状态 / 可用执行器”分页或 Tab。世界状态只展示摘要；可用执行器以对象列表展示并支持分页/筛选。
3. 中间上部做任务目标 Todo，每个任务目标必须展示绑定执行器，完成后显示勾选态。
4. 中间下部展示全部执行器执行情况，字段至少包括执行器、当前动作、关联任务、目标、状态、最近反馈、Tick。
5. 右侧展示模型思考过程，风格接近常规 LLM 对话；包含最终结果消息块，并在底部预留一个后续实时决策输入框。
6. 底部保持 Tick 时间线。

开发要求：
- 先用 rg 定位当前指挥室页面、执行器、任务/目标、模型决策日志和 Tick 时间线的数据来源。
- 优先新增前端 ViewModel mapper，不要把原始后端对象直接写进 JSX/模板。
- 建议 ViewModel 包含 WorldStateSummary、ExecutorSummary、TaskGoalSummary、ModelThinkingMessage、TickTimelineItem。
- 所有核心对象点击后进入统一 EntityDetailDrawer，完整 JSON、trace、debug 字段默认折叠。
- 保持现有深色专业控制台风格，不做无关全局重构，不改登录、路由或后端协议。
- 异常状态必须在默认视图可见。
- 完成后运行现有 lint/test/build，并用浏览器检查桌面和普通笔记本宽度下是否有文本溢出、组件重叠或底部 Tick 遮挡。

验收：
- 默认视图能快速看清世界状态、可用执行器、任务目标完成情况、全部执行器执行状态、模型思考过程和 Tick 时间线。
- 任务目标携带执行器，完成态有勾选。
- 右侧最终结果像 LLM 回复，输入框占位保留。
- 原始细节完整但默认收纳。
```

## 11. 开发前待确认

若 Codex 在实现时无法从现有代码中确定以下信息，应在结果中列出阻塞点或最小假设：

- 任务目标是否已有明确数据结构，还是需要从决策结果/执行链路推导。
- 执行器与任务目标的绑定关系字段在哪里。
- 模型思考过程是否已有消息类型，还是只有原始日志。
- Tick 时间线是否支持点击联动当前页面数据。
- 页面是否必须兼容移动端；若没有明确要求，本次按桌面/普通笔记本优先。
