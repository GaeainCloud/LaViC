# runtime-agent 执行器可读化设计文档

对应 Issue：GAEA-686
适用范围：LaViC runtime-agent 命令中心 / 执行器获取与展示流程
版本：v0.1
日期：2026-07-23

## 1. 背景

当前命令中心在展示执行器时，直接暴露了较多 LaViC 原始字段，例如：

- `airtanker;y5;deqing 4196`
- `setAircraftSpeedHeadingHeight`
- `AgentLoadedInfos.agentData.axns...`
- `runtime-action...`
- `LifeSpanInvalidStopStepClearRes`
- `Recycle`

这些字段对开发调试有价值，但对指挥决策用户不可读。用户需要快速判断的是：

- 这个执行器是谁；
- 属于什么实体或平台；
- 能执行什么能力；
- 当前是否可用；
- 正在执行什么任务；
- 目标是谁；
- 最近反馈是什么。

因此，执行器展示不能继续以 raw executor/action 字段作为主展示内容，需要在获取执行器流程中完成语义归一化，输出稳定、可读、可校验的展示模型。

## 2. 设计目标

1. 执行器列表以业务语义展示，而不是以原始 action key 展示。
2. 前端只消费稳定的 `display` 字段，不在 UI 层猜测语义。
3. 新执行器接入后，即使缺少领域字典，也必须有完整可显示字段。
4. 缺失业务语义时，不阻塞接入，但必须显式暴露数据质量问题。
5. 对森林防火正式想定，核心执行器和核心动作不得以 fallback 形态出现在主流程。

## 3. 非目标

1. 不改变 LaViC 引擎的真实执行语义。
2. 不把前端改成动作语义推断中心。
3. 不要求所有新执行器一开始都有完美中文业务名。
4. 不隐藏 raw 数据；raw 数据保留在调试详情中，但不作为主展示字段。

## 4. 责任边界

| 层级 | 责任 | 不负责 |
|---|---|---|
| LaViC 想定 / 引擎 | 提供执行器原始事实数据：实例、动作、状态、参数、反馈、位置等 | 不负责命令中心 UI 展示编排 |
| runtime-agent | 聚合 raw executor、world snapshot、action catalog、任务反馈，并生成 `ExecutorDisplayModel` | 不应把 raw 字段直接透传给 UI 作为主展示 |
| 领域显示字典 | 提供森林防火等想定的中文命名、能力分类、分组、默认可见性 | 不负责执行逻辑 |
| Command Center UI | 只展示 `display` 模型，支持 raw 详情展开 | 不负责补齐业务语义 |
| 测试 / 校验 | 保证 display 必填字段完整，核心场景不 fallback | 不负责替代真实业务建模 |

## 5. 数据来源

| 字段类别 | 主要来源 | 兜底来源 |
|---|---|---|
| executorId / actionKey | runtime-agent 执行器注册表、LaViC action raw record | raw record 中的稳定 ID |
| entityId / entityName | LaViC agent instance、platform instance、world snapshot | 从 raw executorId 解析 |
| entityType | LaViC 实体类型、想定实例类型 | display catalog 规则或 ID 前缀推断 |
| actionLabel | LaViC action catalog | 领域显示字典、camelCase 拆词 |
| capabilityCategory | action catalog 的动作类型 / OODA 类型 | 领域显示字典、规则分类 |
| statusLabel | runtime-agent executor status、engine feedback | 统一状态映射表 |
| currentTaskLabel | command/todo 映射、runtime action progress | 默认为“空闲”或“未知任务” |
| targetLabel | 命令参数、任务目标、world entity lookup | raw target id |
| locationText | world snapshot 坐标、高度、区域 | 空值时显示“位置未知” |
| raw | 原始 executor/action 数据 | 必须保留 |

## 6. 核心数据模型

建议在 executor 获取/汇总阶段生成统一模型：

```ts
type ExecutorDisplayQuality = "exact" | "derived" | "fallback";

type ExecutorDisplayModel = {
  executorId: string;
  rawExecutorId: string;

  entityId?: string;
  entityName: string;
  entityType: string;
  entityTypeLabel: string;

  actionKey: string;
  actionLabel: string;
  actionDescription?: string;
  capabilityCategory: string;

  sideLabel?: string;
  locationText?: string;
  statusLabel: string;
  currentTaskLabel: string;
  targetLabel?: string;

  groupLabel: string;
  isUserFacing: boolean;
  quality: ExecutorDisplayQuality;
  missingFields: string[];

  raw: unknown;
};
```

前端卡片只使用 `display`：

```ts
display: {
  title: "运-5灭火机 01",
  subtitle: "飞行控制 · 速度/航向/高度控制",
  groupLabel: "灭火飞机",
  statusLabel: "可用",
  quality: "exact",
  missingFields: []
}
```

未知执行器也必须返回完整 display：

```ts
display: {
  title: "未知执行器 8F3A",
  subtitle: "未分类动作 · setAircraftSpeedHeadingHeight",
  groupLabel: "未分类/需补充元数据",
  statusLabel: "可用",
  quality: "fallback",
  missingFields: ["entityName", "actionLabel", "capabilityCategory"]
}
```

## 7. 归一化流程

执行器获取流程建议调整为：

```text
LaViC raw executor/action
  + world snapshot
  + action catalog
  + domain display catalog
  + command/todo/feedback state
        |
        v
normalizeExecutorDisplay()
        |
        v
validateExecutorDisplay()
        |
        v
ExecutorDisplayModel[]
        |
        v
Command Center UI
```

归一化优先级：

1. 使用执行器注册元数据或 LaViC action catalog 中的显式显示字段。
2. 关联 LaViC agent instance / platform instance / world snapshot，补齐实体名称、类型、阵营、位置。
3. 使用森林防火领域显示字典补齐中文动作名、能力分类、分组、默认可见性。
4. 使用规则推断，例如 ID 前缀、action key、camelCase 拆词。
5. 最终兜底为“未知执行器”“未分类动作”，并记录 `quality=fallback` 和 `missingFields`。

## 8. 森林防火领域显示字典

建议维护轻量字典，不把这些规则散落在 UI 组件中。

### 8.1 动作字典

| 原始动作 | 展示名 | 能力分类 | 默认展示 |
|---|---|---|---|
| `setAircraftSpeedHeadingHeight` | 调整飞行速度/航向/高度 | 飞行控制 | 是 |
| `releaseFireSuppressionBomb` | 投放灭火弹 | 投弹灭火 | 是 |
| `changeFireSuppressionTarget` | 调整灭火弹目标 | 目标制导 | 是 |
| `markFireSuppressionHit` | 灭火弹命中判定 | 命中反馈 | 低优先 |
| `selfDestroyFireSuppressionBomb` | 灭火弹自毁 | 安全处置 | 低优先 |
| `LifeSpanInvalidStopStepClearRes` | 结束生命周期 | 维护动作 | 默认折叠 |
| `Recycle` | 回收资源 | 维护动作 | 默认折叠 |
| `action-dispatcher` | 系统命令分发器 | 系统分发 | 是 |

### 8.2 实体字典

| 原始 ID / 类型 | 展示名示例 | 分组 |
|---|---|---|
| `airtanker;y5;...` | 运-5灭火机 01 | 灭火飞机 |
| `fire-bomb-...` | 灭火弹 01 | 灭火弹 |
| `fire-source-...` | 火源 001 | 火情目标 |
| `uav-observer-...` | 巡查无人机 01 | 感知平台 |
| `action-dispatcher` | 系统命令分发器 | 系统执行器 |

## 9. 新执行器字段保障机制

这里要区分两个保证：

1. **保证有字段**：runtime-agent 必须保证所有执行器都有完整 `display` 字段。
2. **保证业务语义准确**：需要 LaViC 想定、action catalog 或领域字典提供高质量元数据。

设计上不能假设每个新执行器都天然带齐中文业务信息，因此采用以下机制：

### 9.1 强制 display 合约

`validateExecutorDisplay(display)` 必须保证以下字段非空：

- `title`
- `subtitle`
- `groupLabel`
- `statusLabel`
- `quality`
- `missingFields`
- `raw`

如果输入 raw 数据缺失，normalizer 也必须生成兜底展示字段。

### 9.2 质量标记

| quality | 含义 | UI 处理 |
|---|---|---|
| `exact` | 来自明确元数据或领域字典 | 正常展示 |
| `derived` | 通过规则推断得到 | 正常展示，可在详情中提示 |
| `fallback` | 语义不足，仅保证可显示 | 放入“未分类/需补充元数据”，可提示补字典 |

### 9.3 缺失字段记录

每个 fallback/derived 结果都记录 `missingFields`，例如：

```json
["entityName", "actionLabel", "capabilityCategory"]
```

这些信息用于：

- 调试面板提示；
- 日志告警；
- CI fixture 检查；
- 后续补充 action catalog 或 display catalog。

### 9.4 正式想定验收规则

对森林防火正式想定，核心动作不允许 fallback：

- 灭火飞机飞行控制；
- 灭火飞机投弹；
- 灭火弹目标调整；
- 火源目标识别；
- 命令分发器。

如果这些核心动作出现 `quality=fallback`，验收应失败。

## 10. UI 展示结构

当前截图中 60 多个 available action 被平铺为执行器，阅读成本高。建议改为：

```text
灭火飞机
  运-5灭火机 01  [可用]
    位置：119.9379, 30.7409 H=200
    能力：飞行控制、投弹灭火
    当前任务：空闲
    可用动作：
      - 调整飞行速度/航向/高度
      - 投放灭火弹

系统执行器
  系统命令分发器 [可用]
    能力：命令分发

维护动作
  默认折叠：
    - 回收资源
    - 结束生命周期
```

执行情况表建议列为：

```text
执行实体 | 能力 | 当前动作 | 当前任务 | 目标 | 状态 | 位置 | 最近反馈 | 原始ID
```

`原始ID` 默认弱化显示，仅用于调试。

## 11. 推荐实现位置

### 11.1 runtime-agent

建议新增或调整：

- `runtime-agent/src/runtime/executor-display.ts`
  - `normalizeExecutorDisplay()`
  - `validateExecutorDisplay()`
  - `classifyExecutorCapability()`
  - `formatActionDisplayLabel()`
  - `formatEntityDisplayName()`

- `runtime-agent/src/runtime/runtime-manager.ts`
  - 在 executor 输出时补充 `display` 字段。
  - 关联 action catalog、world snapshot、任务反馈。

- `runtime-agent/src/api/http/command-center-page.ts`
  - `formatExecutorSummaries()` 改为消费 `display`。
  - `renderExecutorPanel()` 按实体/分组展示。
  - `renderExecutorExecutionPanel()` 表格列改为业务字段。

### 11.2 领域字典

建议新增森林防火 display catalog：

- `runtime-agent/src/runtime/domain-catalogs/forest-fire-executor-display.ts`

该文件只维护显示语义，不写执行逻辑。

## 12. 测试设计

### 12.1 测试范围

- 执行器 raw 数据归一化。
- display 必填字段校验。
- 森林防火核心执行器中文显示。
- 未知执行器兜底显示。
- UI 表格/卡片不再使用 raw 字段作为主标题。

### 12.2 测试用例

| 用例ID | 场景 | 输入 | 预期 | 优先级 |
|---|---|---|---|---|
| TC-01 | 标准运-5灭火机飞行控制动作 | `airtanker;y5` + `setAircraftSpeedHeadingHeight` | 展示“运-5灭火机”“调整飞行速度/航向/高度”，`quality=exact` | P0 |
| TC-02 | 标准投弹动作 | `releaseFireSuppressionBomb` | 展示“投放灭火弹”，分组为“投弹灭火” | P0 |
| TC-03 | 系统命令分发器 | `action-dispatcher` | 展示“系统命令分发器”，分组为“系统执行器” | P0 |
| TC-04 | 维护动作 | `Recycle` / `LifeSpanInvalidStopStepClearRes` | 默认折叠到“维护动作” | P0 |
| TC-05 | 未知新执行器 | 未在字典中的 action key | 不崩溃，不空白，进入“未分类/需补充元数据”，`quality=fallback` | P0 |
| TC-06 | 缺少实体名称 | raw 只有 executorId/actionKey | 自动生成“未知执行器 xxx”，记录 `missingFields` | P0 |
| TC-07 | UI 主标题检查 | 渲染执行器卡片 | 主标题不出现 `AgentLoadedInfos`、`runtime-action` 等 raw 路径 | P1 |

### 12.3 测试通过条件

- 所有 P0 用例 100% 通过。
- `validateExecutorDisplay()` 对所有 fixture 不返回空主字段。
- 森林防火核心动作不得出现 `quality=fallback`。
- 未知执行器必须可显示，并记录 `missingFields`。
- UI 主展示区域不得把 raw executor/action path 作为主标题。

## 13. 验收标准

1. 左侧执行器列表不再以 `AgentLoadedInfos.agentData.axns...` 作为主要内容。
2. 飞机执行器显示为“运-5灭火机 01/02/03...”。
3. 动作显示为“调整飞行速度/航向/高度”“投放灭火弹”等业务语言。
4. 系统执行器、作战执行器、维护动作分组展示。
5. `Recycle`、`LifeSpanInvalidStopStepClearRes` 默认折叠。
6. 用户不展开 raw 详情，也能判断执行器是谁、能做什么、是否可用、任务和目标是什么。
7. 新执行器缺少领域字典时，仍能显示完整字段，并显式标记为 `fallback`。

## 14. 结论

执行器可读化的核心不是把前端文案改得更友好，而是建立一条稳定的数据链路：

```text
LaViC / 想定 / 引擎提供原始事实
runtime-agent 归一化为 ExecutorDisplayModel
领域字典补齐业务语义
校验器保证字段完整
UI 只展示 display
```

这样既能保证新执行器进来时不会出现空白或不可读字段，也能让缺失语义被准确暴露出来，推动想定元数据和领域字典持续补齐。
