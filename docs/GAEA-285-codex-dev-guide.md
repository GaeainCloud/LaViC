# GAEA-285 指挥室页面与流程优化：Codex 开发指导文档

## 1. 背景与目标

当前指挥室页面存在默认信息过载的问题：可用执行器、决策过程、执行过程、原始字段和调试信息混在同一视图中，用户难以快速判断“有哪些执行器可用、系统如何决策、执行器正在指向哪些目标、哪里异常”。

本次开发目标不是重做视觉风格，而是在保留现有深色专业控制台气质的前提下，按“左侧对象库 + 中央执行图谱 + 右侧决策对话”的三栏结构重组页面信息层级。

核心目标：

- 可用执行器以精简对象列表展示，点击后查看完整详情。
- 决策过程独立为右侧模块，使用聊天式时间线表达。
- 执行过程使用“执行器 -> 动作/指令 -> 目标”的框图/图谱结构表达。
- 默认视图只展示结论性信息，长 ID、原始 JSON、trace、debug 字段统一收纳到详情或折叠区。

## 2. 推荐页面结构

```text
CommandRoomPage
├── CommandHeader              顶部状态与主操作区
├── ExecutorPanel              左侧可用执行器对象列表
├── ExecutionGraph             中央执行过程图谱
├── DecisionTimeline           右侧决策过程对话流
└── EntityDetailDrawer         统一详情抽屉/弹层
```

推荐布局：

```text
┌──────────────────────────────────────────────────────────────────────┐
│ 场景 / 策略 / 模型 / Tick / 运行状态 / 主操作                         │
├──────────────────┬───────────────────────────────┬───────────────────┤
│ 可用执行器        │ 执行器 -> 动作/指令 -> 目标     │ 决策过程            │
│ 对象列表          │ 框图/图谱                      │ 聊天式时间线        │
│                  │                               │                   │
└──────────────────┴───────────────────────────────┴───────────────────┘
点击执行器、目标、图谱节点或决策消息时，打开统一详情抽屉。
```

## 3. 信息展示规则

### 3.1 顶部 CommandHeader

默认只保留 6 类核心信息：

- 当前场景/任务名称
- 策略名称
- 模型/智能体名称
- 当前 Tick 或仿真时间
- 运行状态
- 主操作按钮，例如开始、暂停、重置、导出

其他运行参数放入二级展开区，避免挤占主视图。

### 3.2 左侧 ExecutorPanel

执行器卡片建议高度控制在 72-88px，一屏展示约 8-10 个对象。

默认展示字段：

| 字段 | 展示方式 | 说明 |
| --- | --- | --- |
| 名称/短 ID | 主标题 | 长 ID 只显示后 6 位，并提供复制按钮 |
| 类型/阵营 | 次级标签 | 例如 aircraft、missile、blue/red |
| 状态 | 状态点或 badge | available、busy、offline、error |
| 位置摘要 | 单行文本 | 只保留经纬度/区域/高度的摘要 |
| 能力标签 | tag 列表 | 例如 heading、speed、route、fire |
| 当前任务 | 单行文本 | 无任务时显示 idle |

完整 ID、航向、速度、原始属性、调试字段不要出现在默认卡片中，放入 EntityDetailDrawer。

交互要求：

- 点击执行器卡片：打开详情抽屉。
- 选中执行器：中央图谱高亮该执行器相关链路。
- 支持状态筛选：全部、可用、执行中、异常。
- 执行器很多时，优先增加搜索和筛选，不要扩大卡片信息密度。

### 3.3 中央 ExecutionGraph

中央区域表达执行过程，推荐结构为：

```text
Executor -> Command/Action -> Target
```

示例：

```text
flight-profile-executor -> Heading/Speed -> SWE 3254
```

图谱节点类型：

| 节点类型 | 示例 | 默认信息 |
| --- | --- | --- |
| executor | flight-profile-executor | 名称、状态、短 ID |
| action | Heading/Speed/Route | 动作类型、参数摘要、状态 |
| target | SWE 3254 | 名称、类别、状态 |

连线状态：

- pending：灰色虚线
- running：蓝色/青色实线
- success：绿色实线
- warning/error：橙红色高亮

默认只展示当前任务链路。历史链路折叠到“已完成”分组，异常链路折叠到“异常”分组但需要保留醒目标识。

交互要求：

- 点击节点或连线：打开详情抽屉。
- 鼠标悬停：展示精简 tooltip，例如状态、耗时、关键参数。
- 异常链路：必须可从默认视图直接发现，不需要用户打开详情才能看到。
- 当链路过多时，优先按任务或目标分组，不要把所有节点平铺到同一画布。

### 3.4 右侧 DecisionTimeline

右侧决策过程使用聊天式时间线表达，固定展示最近 6-8 条。

消息类型建议：

| 类型 | 用途 |
| --- | --- |
| observation | 观察到的态势/输入 |
| reasoning | 模型判断或规则推理 |
| assignment | 执行器分配 |
| command | 指令生成 |
| feedback | 执行反馈 |
| error | 异常或失败原因 |

消息默认展示：

- 消息类型
- 时间/Tick
- 结论摘要
- 关联执行器/目标短名称
- 状态

原始 prompt、原始 JSON、完整 trace 默认折叠。

筛选要求：

- 全部
- 模型/智能体
- 系统
- 执行反馈
- 异常

点击消息时，详情抽屉展示完整上下文，包括原始输入、输出、trace、关联节点。

### 3.5 EntityDetailDrawer

所有对象的完整信息统一进入详情抽屉，避免每个模块各自实现详情弹层。

详情抽屉至少支持：

- 基础信息
- 状态与关键指标
- 关联链路/关联消息
- 原始 JSON 折叠面板
- 长 ID 复制

详情抽屉由以下来源触发：

- 执行器卡片
- 图谱节点
- 图谱连线
- 目标节点
- 决策消息

## 4. 数据与 ViewModel 建议

Codex 开发时应优先检查现有数据结构，不要先改后端协议。若现有字段足够，先在前端新增 view model mapper 收敛展示信息。

建议新增或整理以下前端 view model：

```ts
type ExecutorSummary = {
  id: string;
  shortId: string;
  name: string;
  type?: string;
  side?: string;
  status: "available" | "busy" | "offline" | "error" | string;
  locationText?: string;
  capabilityTags: string[];
  currentTask?: string;
  raw: unknown;
};

type ExecutionGraphNode = {
  id: string;
  kind: "executor" | "action" | "target";
  title: string;
  subtitle?: string;
  status?: "pending" | "running" | "success" | "warning" | "error" | string;
  raw: unknown;
};

type ExecutionGraphEdge = {
  id: string;
  source: string;
  target: string;
  status?: "pending" | "running" | "success" | "warning" | "error" | string;
  label?: string;
  raw: unknown;
};

type DecisionMessage = {
  id: string;
  tick?: number | string;
  type: "observation" | "reasoning" | "assignment" | "command" | "feedback" | "error" | string;
  summary: string;
  actor?: string;
  relatedExecutorIds?: string[];
  relatedTargetIds?: string[];
  status?: string;
  raw: unknown;
};
```

辅助函数建议：

- `toShortId(id)`：长 ID 统一显示后 6 位。
- `formatExecutorSummary(raw)`：将后端执行器对象转为卡片数据。
- `formatExecutionGraph(raw)`：将执行过程转为 nodes/edges。
- `formatDecisionMessages(raw)`：将决策日志转为聊天消息。
- `getStatusTone(status)`：统一状态到颜色/图标语义。

## 5. Codex 实施步骤

### Step 1：定位现有页面与数据来源

使用 `rg` 定位指挥室页面、执行器列表、决策日志、执行过程相关组件和 API 数据来源。先记录当前字段结构，再开始改造。

重点查找关键词：

```text
CommandRoom
command room
executor
decision
timeline
trace
simulation
tick
```

### Step 2：先抽 view model，不直接散落在 JSX/模板中

在靠近页面的模块中新增 mapper，把原始数据压缩成展示模型。这样可以降低后续 UI 调整成本，也避免每个组件重复处理长 ID、状态、位置摘要、原始 JSON。

### Step 3：拆分三栏组件

按以下顺序实现：

1. `CommandHeader`
2. `ExecutorPanel`
3. `DecisionTimeline`
4. `EntityDetailDrawer`
5. `ExecutionGraph`

如果图谱组件落地成本较高，可以先实现静态框图/分组链路，再逐步替换为可交互画布或成熟图谱库。

### Step 4：统一详情交互

不要让执行器、目标、决策消息分别维护弹窗状态。推荐在页面级维护：

```ts
type DetailSelection =
  | { kind: "executor"; id: string }
  | { kind: "graphNode"; id: string }
  | { kind: "graphEdge"; id: string }
  | { kind: "decisionMessage"; id: string }
  | null;
```

### Step 5：做可视化状态和异常优先级

异常链路、异常执行器、异常决策消息必须在默认视图中直接可见。不要把异常只放在详情里。

### Step 6：响应式与密度检查

主要面向桌面/大屏，但普通笔记本也应可用：

- 宽屏：三栏展示。
- 中等屏：左栏可折叠，右侧决策栏保留。
- 窄屏：三栏可上下堆叠或切换 tab。

不要通过继续缩小字体解决拥挤问题，优先减少默认字段和增加详情抽屉。

## 6. 验收标准

开发完成后，应满足以下验收项：

- 默认视图能一眼看出可用执行器、当前执行链路、最近决策过程。
- 执行器以对象卡片列表显示，不再在主视图堆叠完整原始字段。
- 右侧存在独立决策过程模块，表达方式接近聊天/时间线。
- 执行过程以“执行器 -> 动作/指令 -> 目标”的框图或图谱表达。
- 点击执行器、目标、图谱节点、决策消息都能查看完整详情。
- 长 ID 默认缩短展示，并提供复制完整 ID 的入口。
- 原始 JSON、trace、debug 信息默认折叠。
- 异常状态在默认视图可见。
- 页面没有明显文本溢出、元素重叠、卡片套卡片或大面积无信息装饰。
- 不引入与本需求无关的登录、路由、后端协议或全局状态重构。

## 7. 非目标

本次不建议做以下事项：

- 不重做整体产品视觉品牌。
- 不新增营销式首页或说明页。
- 不强行改后端协议，除非现有数据无法表达执行器、目标、决策和链路关系。
- 不把所有历史日志都塞进默认视图。
- 不为每一种对象单独做一套详情弹窗。

## 8. 风险与处理建议

| 风险 | 影响 | 建议 |
| --- | --- | --- |
| 执行链路数量过多 | 中央图谱再次变拥挤 | 按任务/目标/状态分组，默认只展开当前链路 |
| 原始数据字段不稳定 | UI 组件反复适配 | 通过 view model mapper 隔离后端字段变化 |
| 决策日志过长 | 右侧信息噪声高 | 默认显示最近 6-8 条，增加筛选与折叠 |
| 图谱库引入成本高 | 实施周期变长 | 先做轻量静态框图，再迭代为交互图谱 |
| 详情入口分散 | 交互不一致 | 页面级统一 `DetailSelection` 和 `EntityDetailDrawer` |

## 9. 可直接交给 Codex 的开发提示词

```text
请实现 GAEA-285 指挥室页面与流程优化。

目标：
1. 将页面重构为“左侧可用执行器对象列表 + 中央执行过程图谱 + 右侧决策过程聊天式时间线”的三栏指挥台。
2. 默认视图只展示关键信息；长 ID、原始 JSON、trace、debug 字段进入统一详情抽屉或折叠区。
3. 执行器卡片展示名称/短 ID、类型或阵营、状态、位置摘要、能力标签、当前任务。
4. 中央执行过程展示为“执行器 -> 动作/指令 -> 目标”的框图或图谱，异常链路需要在默认视图中高亮。
5. 右侧决策过程展示最近 6-8 条消息，支持按全部、模型/智能体、系统、执行反馈、异常筛选。
6. 点击执行器、目标、图谱节点/连线、决策消息时，打开统一详情抽屉查看完整信息。

开发要求：
- 先用 rg 定位当前指挥室页面、数据来源和现有组件。
- 优先新增 view model mapper，将原始数据转为 ExecutorSummary、ExecutionGraphNode/Edge、DecisionMessage。
- 保持现有深色专业控制台风格，不做无关视觉重做。
- 不改后端协议，除非现有数据无法表达执行链路。
- 保持变更集中在指挥室页面相关模块。
- 完成后运行项目现有 lint/test/build，并用浏览器检查桌面与普通笔记本宽度下是否有文本溢出或组件重叠。

验收：
- 默认视图可快速看清执行器、决策、执行链路和异常。
- 详情信息完整但默认收纳。
- 页面交互一致，点击对象均进入统一详情抽屉。
```

## 10. 待确认问题

开发前建议确认：

- 页面是否只面向大屏/桌面端，还是必须兼容普通笔记本。
- 执行器、目标、决策日志的完整字段清单。
- 决策过程是否需要人工确认、回放或按 Agent/模型筛选。
- 中央执行图谱是否需要真实空间/地图关系，还是仅表达流程链路即可。
