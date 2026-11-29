# Decision Trace 页面与 Mock 流程说明

## 整体架构

```
AirStrikeDemoControlPlane (模拟外部世界)
    ↓ snapshot + events + dispatch
RuntimeManager (编排引擎)
    ↓ propose → review → dispatch → audit
AgentExecutor + MockLLM (决策引擎)
    ↓
Decision Trace Page (可视化前端)
```

---

## Mock 流程详解

### 数据来源：AirStrikeDemoControlPlane

这是一个实现了 `ControlPlaneGateway` 接口的纯内存模拟类，不需要任何外部系统。它预定义了 8 个帧（frame），每个 tick 推进一帧：

| Tick | simTime | Phase | 关键事件 |
|------|---------|-------|---------|
| 1 | 1s | searching | 平台状态（SWE 速度 290，航向 107） |
| 2 | 3s | transit | 平台状态更新 |
| 3 | 6s | **detected** | 目标发现！蓝方碉堡-Alpha，分配处理 Agent UYK |
| 4 | 8s | assigned | 命令分发 `ASSIGN_HANDLE_AGENTS` |
| 5 | 10s | striking | 命令分发 `wTWpSCUl`（打击） |
| 6 | 13s | struck | 战损评估（BDA）确认目标被摧毁 |
| 7 | 15s | struck | 任务完成，平台巡航 |
| 8 | 18s | struck | 空闲 |

### Tick 闭环决策流程

每个 tick 经历 4 个阶段：

```
Snapshot → Propose → Review → Dispatch → Audit
   ↑                                          │
   └──────────── 下一个 tick ──────────────────┘
```

1. **Snapshot（环境感知）**
   `getSnapshot()` 返回当前帧的完整战场状态：平台位置、目标列表、资源情况、命令确认（commandAcks）。这是 Agent 感知外部世界的唯一入口。

2. **Propose（Agent 提案）**
   `AgentExecutor` 读取 workspace 目录中的 Agent 配置文件（`red-strike-observer`、`red-strike-commander`、`strike-reviewer`），MockLLM 根据 agent prompt 和当前 snapshot 生成提案命令。Observer 负责目标探测，Commander 负责打击决策和飞行剖面规划。

3. **Review（审查）**
   `strike-reviewer` agent 审查所有提案，根据任务规则批准或拒绝每条命令。审批结果包括批准命令列表、拒绝命令列表（含拒绝理由）和备注。

4. **Dispatch（分发）**
   批准的提案通过 `dispatchBatch()` 发送给控制平面执行。控制平面返回每条命令的执行状态（accepted / rejected），这些状态会在下一个 tick 的 snapshot 中作为 commandAcks 反馈给 Agent，形成闭环。

5. **Audit（审计）**
   记录本次 tick 的完整决策过程，包括提案、审查结果和分发结果，用于后续分析和调试。

### 关键 Tick 说明

- **Tick 1-2**：环境无目标，只有 `red-strike-commander` 发出飞行剖面命令（Heading / Height / Speed），模拟平台向目标区域机动。

- **Tick 3（关键转折点）**：控制平面 emit `target_detected` 事件。RuntimeManager 检测到事件后自动将决策频率（cadence）从 idle 切换为 active（1Hz）。同时触发 `red-strike-observer` 生成目标探测 artifact（`strike_target_detection`），`red-strike-commander` 根据探测结果生成打击计划（`strike_plan`）。

- **Tick 4-5**：控制平面模拟执行命令 — `ASSIGN_HANDLE_AGENTS` 将目标分配给打击单元 UYK，随后 `wTWpSCUl` 执行精确打击。返回 accepted 状态。

- **Tick 6**：战损评估事件 `battle_damage_assessment` 确认目标 "destroyed"，置信度 0.92。Agent 收到反馈后确认任务完成。

- **Tick 7-8**：任务完成后 cadence 切回 idle（0.25Hz），节省计算资源。

---

## Decision Trace 页面布局

```
┌──────────────────────────────┬─────────────────────────────────────────┐
│  LEFT PANEL (380px)         │  RIGHT PANEL (flex)                      │
│                              │                                          │
│  ┌─ Agent 流水线 ─────────┐ │  ┌─ 统计概览 ───┬───┬───┬───┬───┬───┐  │
│  │ 👁 SWE (observer)      │ │  │ Tick │提案│命令│批准│拒绝│执行│  │
│  │   ↓ strike_detection   │ │  └──────────────────────────────────┘  │
│  │ 🔗 red-strike-cmd      │ │                                          │
│  │   ↓ strike_plan        │ │  ┌─ 决策详情 ─────────────────────────┐  │
│  │ ✓ 控制平面 (执行引擎)   │ │  │ 每个 Proposal 一张卡片:           │  │
│  └────────────────────────┘ │  │  Agent + 置信度 + 理由             │  │
│                              │  │  命令: action chip                 │  │
│  ┌─ 任务时间线 ───────────┐ │  │  产物: artifact chip               │  │
│  │ 搜索 → 飞抵 → 发现     │ │  └───────────────────────────────────┘  │
│  │ → 装订 → 打击 → 完成   │ │                                          │
│  └────────────────────────┘ │  ┌─ 审批决策 ─────────────────────────┐  │
│                              │  │ ✓ 批准 xxx                        │  │
│  ┌─ 命令执行 ─────────────┐ │  │ ✗ 拒绝 xxx : 理由                 │  │
│  │ ✓ Heading    accepted   │ │  └───────────────────────────────────┘  │
│  │ ✓ Speed      accepted   │ │                                          │
│  │ ○ wTWpSCUl   proposed   │ │  ┌─ LLM I/O 调试 ───────────────────┐  │
│  └────────────────────────┘ │  │ [▸] agent · request · tick 3      │  │
│                              │  │   └─ 系统提示词 + 用户输入 (pre)  │  │
│  ┌─ Tick 列表 ────────────┐ │  │ [▸] agent · response · tick 3     │  │
│  │ #1 ██ 3cmd  searching  │ │  │   └─ LLM 响应 (pre)              │  │
│  │ #2    0cmd  transit    │ │  └───────────────────────────────────┘  │
│  │ #3 ██ 2cmd  detected   │ │                                          │
│  │ ...                      │ │  ┌─ 原始数据 ───────────────────────┐  │
│  └────────────────────────┘ │  │ 完整的 Tick JSON (可展开/收起)     │  │
└──────────────────────────────┴─────────────────────────────────────────┘
```

### 7 个面板说明

**左侧（流程监控）**

1. **Agent 流水线**
   从 observer → commander → control plane 的完整决策链路。每个节点显示：
   - Agent 图标和名称
   - Agent 类型（observer / coordinator / dispatcher / reviewer）
   - 输出数量（命令数 + 产物数）
   - 节点间箭头显示流转的 artifact 类型（如 `strike_detection → proposal → dispatch`）

2. **任务时间线**
   6 阶段进度条，直观展示任务推进状态：
   - 搜索 → 飞抵 → 发现 → 装订 → 打击 → 完成
   - 高亮当前阶段，已完成阶段半透明显示
   - 阶段判断逻辑：从 tick 数据中的 proposal 命令类型自动推断

3. **命令执行**
   每条命令的实时执行状态，每行包含：
   - 状态图标（✓ accepted / ✗ rejected / … proposed / ○ pending）
   - 动作名称（如 Heading、ASSIGN_HANDLE_AGENTS）
   - 目标 agent 标识
   - 目标 target（如有）
   - 状态标签（accepted / rejected / proposed）

4. **Tick 列表**
   可滚动的 tick 历史列表：
   - 每行显示 tick 编号、命令数量柱状图（紫=提案，绿=批准）
   - 阶段标签（如 searching）
   - 点击任意 tick 可切换到对应 tick 的详细决策信息

**右侧（详情分析）**

5. **统计概览**
   6 个数字面板，一目了然：
   - Tick 编号、提案数、命令数、批准数、拒绝数、已执行数

6. **决策详情**
   每个 Proposal 渲染为独立卡片，包含：
   - 提案 Agent 名称和类型
   - 置信度百分比（颜色：绿 >80%，黄 50-80%，红 <50%）
   - 推理理由（rationale）
   - 命令列表（action chip + agent chip + target chip）
   - 产物列表（artifact chip：类型 + 目标 ID）

7. **审批决策**
   展示 reviewer 的批准/拒绝结果：
   - ✓ 批准列表（绿色）
   - ✗ 拒绝列表（红色 + 删除线，含拒绝理由）
   - 备注列表（📝 标记）

8. **LLM I/O 调试**
   - 按当前 tick 筛选的 LLM 请求/响应条目
   - 可折叠展开（展开状态在自动刷新间保持）
   - 请求视图显示：系统提示词 + 用户输入
   - 响应视图显示：LLM 返回的原始 JSON

9. **原始数据**
   完整 tick JSON dump，默认折叠，点击"展开/收起"切换。

### 页面交互

- **Header 控制栏**
  - Session 下拉选择器（自动检测可用 session）
  - recordSig 输入框（支持 Enter 键触发）
  - 刷新频率控制：1 秒 / 2 秒 / 5 秒 / 手动刷新
  - 手动刷新按钮

- **状态徽章**
  - 运行状态：运行中（绿）/ 空闲（黄）/ 错误（红）/ 无会话（黄）
  - 模型模式：mock / llm

- **自动刷新机制**
  默认每 1 秒从后端 API 拉取最新数据并重绘所有面板。手动选择的 tick 在刷新间保持选中，LLM I/O 展开状态也保持。

- **Tick 详情切换**
  点击左侧 tick 列表中的任意项，右侧面板立即切换到该 tick 的决策详情、审批结果和 LLM 调试信息。

---

## 关键代码路径

| 组件 | 文件 |
|------|------|
| Mock 控制平面 | `src/demo/air-strike-timeline-demo.ts` |
| 运行时编排 | `src/runtime/runtime-manager.ts` |
| Agent 提案引擎 | `src/agents/executor.ts` |
| Mock LLM 提供者 | `src/llm/provider.ts` |
| Agent 配置文件 | `examples/workspace-air-strike/.agents/**/agent.md` |
| 系统灵魂提示 | `examples/workspace-air-strike/soul.md` |
| 可视化页面 | `src/api/http/decision-trace-page.ts` |
| HTTP 路由注册 | `src/api/http/routes.ts` |

所有数据通过 HTTP API 拉取（`/api/runtime/sessions`、`/state`、`/ticks`、`/ticks/:id`、`/debug/llm`），前端是纯 JavaScript 无框架的单页应用，通过定时轮询保持数据实时更新。
