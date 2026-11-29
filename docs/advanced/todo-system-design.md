# 慢决策 TODO 系统设计文档

## 1. 概述

慢决策从"定期触发LLM管线出proposal"改造为"读取任务目标+可用执行器→形成TODO→定时分析tick→驱动TODO执行→勾除完成项"的闭环系统。

## 2. 核心架构

```
初始化阶段（一次性）:
  Plan md + tool.md → 慢决策LLM分析 → 匹配执行器 → 写入Blackboard todo区域

运行阶段（定时循环）:
  ┌─────────────────────────────────────────────────────┐
  │ 慢决策定时器 (独立于主tick)                          │
  │   │                                                  │
  │   ├─ 1. 抓取当前活跃tick数据                         │
  │   ├─ 2. 从Blackboard读取pending状态的TODO            │
  │   ├─ 3. LLM分析: 当前态势是否满足TODO执行条件         │
  │   ├─ 4. 满足 → 调用对应FastExecutor执行              │
  │   │      → 更新Blackboard TODO状态                   │
  │   ├─ 5. 新态势 → 生成新的TODO → 写入Blackboard       │
  │   └─ 6. 完成项 → 写tombstone勾除                     │
  └─────────────────────────────────────────────────────┘
```

## 3. 数据模型

### 3.1 TODO条目（Blackboard region: `todo`）

```typescript
interface TodoItem {
  todoId: string;           // 唯一ID，如 "todo_001"
  title: string;             // 可读标题，如 "维持SWE飞行剖面"
  description: string;       // 详细描述
  state: TodoState;          // 生命周期状态
  goalId: string;            // 关联的plan goal ID
  executorId: string;        // 对应执行器的executorId
  executorParams: Record<string, unknown>;  // 传入执行器的参数
  priority: number;          // 优先级 (0=最低)
  dependsOn: string[];       // 前序TODO ID列表
  trigger: {                 // 触发条件
    type: "immediate" | "on_event" | "on_tick" | "on_blackboard_change";
    eventTypes?: string[];
    blackboardRegion?: string;
    blackboardKey?: string;
  };
  createdAtTick: number;
  updatedAtTick: number;
  completedAtTick?: number;
}

type TodoState = "pending" | "assigned" | "in_progress" | "completed" | "blocked" | "cancelled";
```

### 3.2 Blackboard fact类型

新增fact类型：`"todo.entry"`、`"todo.completed"`、`"todo.blocked"`

```typescript
// 写入到 Blackboard region="todo", key=<todoId>
store.appendFact({
  factType: "todo.entry",
  region: "todo",
  key: todoId,
  value: { todoId, title, state, goalId, executorId, executorParams, ... },
  provenance: { agentId: "slow-decision" },
});
```

## 4. TODO生命周期

```
  ┌──────────┐
  │ pending   │ ← 慢决策从plan goal + tool.md生成
  └────┬─────┘
       │ LLM确认可执行
  ┌────▼─────┐
  │ assigned  │ ← 已匹配执行器，等待触发条件
  └────┬─────┘
       │ 触发条件满足
  ┌────▼────────┐
  │ in_progress  │ ← 执行器正在执行
  └────┬────────┘
       │ 执行成功            │ 执行失败
  ┌────▼─────┐          ┌────▼─────┐
  │ completed │ (勾除)  │ blocked   │ → 生成新的分析TODO
  └──────────┘          └────┬─────┘
                              │ 条件恢复
                         ┌────▼─────┐
                         │  cancelled │ (不再需要)
                         └──────────┘
```

## 5. 执行器绑定规则

**每个TODO必须对应一个FastExecutor**。绑定由LLM动态完成，不应硬编码：

### 5.1 LLM匹配流程

1. LLM读取以下输入：
   - `tool.md`：已注册的执行器列表（每个entity type可用的action）
   - Plan goal：从plan md解析的任务目标
   - 当前TODO列表：已有的待办项（避免重复）
2. LLM分析每个goal需要什么类型的行为，匹配到tool.md中声明的执行器
3. 匹配结果输出为TODO的 `executorId` + `executorParams`

### 5.2 匹配失败的fallback

- 如果LLM找不到匹配的执行器 → 生成一个 `state=blocked` 的TODO，`reason="无可用执行器"`
- 这将触发LLM重新评估或等待新增执行器

### 5.3 已有的执行器ID参考

执行器列表从 `FastExecutorRegistry` 动态读取，不作为硬编码：
```
每个注册的FastExecutor通过 executorId 标识。
LLM必须使用registry中实际存在的executorId，禁止编造。
```

## 6. 慢决策定时器

### 6.1 独立调度

```typescript
// 新建: src/runtime/todo-scheduler.ts
// 依赖注入接口，不直接耦合SessionState
interface TodoCycleInput {
  tickId: number;
  snapshot: RuntimeSnapshot;
  blackboard: InMemoryBlackboard;
  executorRegistry: FastExecutorRegistry;
  planReducer: PlanReducer;
  llmRunner: (prompt: string) => Promise<string>;
}

class TodoScheduler {
  #intervalMs: number;
  #cycleInput: () => TodoCycleInput;  // 每次周期获取最新数据
  #timer: ReturnType<typeof setInterval> | null;
  #maxPerCycle: number;

  start(): void;
  stop(): void;
  #runCycle(): Promise<void>;
}
```

### 6.2 分析周期

每个周期执行：
1. **获取tick快照**：读取 `session.blackboard.freeze(tickId)` 获取当前态势
2. **读取pending TODO**：`blackboard.readRegion("todo")` 过滤 state=pending
3. **检查触发条件**：对每个pending TODO检查触发条件是否满足
   - `on_event`: 检查 snapshot.recentEvents 是否包含指定事件类型
   - `on_tick`: 每N个tick触发一次
   - `on_blackboard_change`: 检查指定region/key是否变化
4. **执行满足条件的TODO**：调用 `executorRegistry.getByExecutorId(todo.executorId).execute(params)`
5. **更新TODO状态**：写入 `todo.completed` tombstone + 新revision `todo.entry`
6. **态势变化检测**：如果检测到新目标/新事件，调用LLM分析是否需要新TODO
7. **LLM慢决策**（每N个周期一次）：读plan md + tool.md + 当前态势 → 生成新TODO项 → 写入Blackboard

### 6.3 与主tick的关系

```
主tick (1Hz):      快执行器读取Blackboard active plan + 态势 → 下发命令
慢决策 (0.1Hz):    定时器独立运行，读取Blackboard TODO → 分析/执行
```

两者通过Blackboard交互：慢决策写入TODO+更新plan revision，快执行器读取。

## 7. 执行器重构

### 7.1 扩展现有FastExecutor接口

```typescript
interface FastExecutor {
  readonly executorId: string;
  readonly handlesGoalTypes: string[];

  /** 新增：执行器支持的TODO类型 */
  readonly handlesTodoTypes?: string[];

  execute(ctx: FastExecutorInput): FastExecutorOutput;

  /** 新增：执行特定TODO（用于慢决策驱动） */
  executeTodo?(ctx: FastExecutorInput, todo: TodoItem): FastExecutorOutput;
}
```

### 7.2 新增TODO执行器

```typescript
// 新建: src/runtime/executors/todo-executor.ts
class TodoExecutor implements FastExecutor {
  readonly executorId = "todo-executor";
  readonly handlesGoalTypes = ["todo"];
  readonly handlesTodoTypes = ["*"];

  executeTodo(ctx: FastExecutorInput, todo: TodoItem): FastExecutorOutput {
    // 1. 读TODO参数
    // 2. 查状态是否可执行
    // 3. 调用子执行器
    // 4. 聚合结果
    // 5. 更新TODO状态
  }
}
```

### 7.3 注册表扩展

```typescript
class FastExecutorRegistry {
  // 已有: 按goalType查找
  resolveForGoal(goalType: string): FastExecutor[];

  // 新增: 按executorId精确查找
  getByExecutorId(executorId: string): FastExecutor | undefined;

  // 新增: 按TODO类型查找
  resolveForTodo(todoType: string): FastExecutor[];
}
```

## 8. 慢决策改造要点

### 8.1 `#maybeStartSlowDecision` 改造

当前版本（触发LLM管线出proposal）→ 改为：

```typescript
#maybeStartSlowDecision(input) {
  // 1. Guard: 是否启用TODO模式
  // 2. 抓取当前tick的frozen blackboard view
  // 3. 读取pending TODO列表
  // 4. 检查trigger条件
  // 5. 对满足条件的TODO，调用对应executor
  // 6. 写入结果到Blackboard
  // 7. 如果发现态势变化，调用LLM出新的TODO
}
```

### 8.2 LLM调用时机

LLM不在每个周期调用，只在以下时机：
1. **初始化**：读取plan md + tool.md → 分析形成初始TODO
2. **态势变化**：检测到新目标/新事件/目标消失
3. **TODO阻塞**：多个TODO连续blocked
4. **周期性审视**：每N个周期做一次全面分析（N可配置，默认5）

### 8.3 慢决策提示词改造

背景：当前 USER 载荷 7 段（state + derivedContext + activePlan + executionFeedback + missionState + history + upstream）。加上 toolContext + todoContext 后变成 9 段，context window 会膨胀。初始化需要完整上下文，但周期分析只需增量变化。

**策略：拆成两种 Prompt，A 用于初始化，B 用于周期分析。**

#### Prompt A：任务规划（初始化，一次性）

| 字段 | 来源 |
|---|---|
| `plan` | plan md 完整内容（任务目标 + 约束） |
| `tools` | tool.md 完整内容（已注册的执行器清单，每个executor的handlesGoalTypes描述） |
| `snapshot` | 当前快照摘要（platforms/targets/tracks/events） |
| `existingTodos` | 空数组（首次）或已有TODO列表（重新初始化时） |

```
SYSTEM:
  你是一个任务规划Agent。根据任务目标和可用执行器，生成TODO待办项。

  要求：
  1. 每个TODO必须指定一个实际存在的executorId（从tools中选取）
  2. executorParams必须完整：该执行器需要的所有参数
  3. trigger类型从 [immediate, on_event, on_tick, on_blackboard_change] 中选择
  4. 必须声明dependsOn依赖关系（前序TODO的todoId列表）
  5. 检查existingTodos避免重复生成

  输出JSON格式：
  {
    "todos": [
      {
        "todoId": "<uuid>",
        "title": "<可读名称>",
        "goalId": "<关联的plan goal id>",
        "executorId": "<实际存在的executorId>",
        "executorParams": { ... },
        "trigger": { "type": "...", ... },
        "dependsOn": ["<前序todoId>", ...]
      }
    ]
  }

USER:
  返回JSON，包含plan、tools、snapshot、existingTodos四个字段。
```

**上下文估算**：plan(800 tokens) + tools(400 tokens) + snapshot(1K tokens) + existingTodos(200 tokens) ≈ **2.4K tokens**，在 LLM context window 内安全。

#### Prompt B：增量分析（周期性，默认每10秒）

| 字段 | 来源 |
|---|---|
| `activeTodos` | 当前活跃TODO列表（只传 id+title+state，最多10条） |
| `changes` | 最近变化摘要（新事件、消失实体、技能要求变更） |
| `feedback` | 执行反馈（最近3个完成/阻塞的TODO + 报错信息） |
| `availableExecutors` | 已注册的执行器ID列表（仅id+handlesGoalTypes, ~20条, 约200 tokens） |

```
SYSTEM:
  你是一个任务监控Agent。检查当前态势变化，决定是否需要新增、修改或勾除TODO项。
  仅返回增量变更。不变更的TODO不需要出现在输出中。

  输出JSON格式：
  {
    "ops": [
      { "action": "create", "todo": { "todoId": "...", "title": "...", ... } },
      { "action": "complete", "todoId": "<已完成的todoId>" },
      { "action": "block", "todoId": "<阻塞的todoId>", "reason": "<原因>" },
      { "action": "update", "todoId": "...", "changes": { "executorParams": {...}, "trigger": {...} } }
    ]
  }

  规则：
  1. action=create 时必须指定 executorId（从tools中存在的ID中选择，禁止编造）
  2. action=complete 用于确认已完成项（勾除）
  3. action=block 用于标记阻塞项并附阻塞原因
  4. 同一周期最多返回5个ops，避免过载

USER:
  返回JSON，包含activeTodos、changes、feedback三个字段。
```

**上下文估算**：activeTodos(300 tokens) + changes(500 tokens) + feedback(200 tokens) ≈ **1K tokens**，极轻量。

#### 两种 Prompt 的配置 (runtime.json)

```json
"slowDecision": {
  "todoEnabled": true,
  "todoIntervalMs": 10000,
  "llmAnalysisInterval": 5,
  "initPrompt": "prompt-a",
  "cyclePrompt": "prompt-b"
}
```

`llmAnalysisInterval: 5` 表示每 5 个周期执行一次 Prompt B 的 LLM 增量分析（即每 50 秒一次全面审视）。中间 4 个周期只做规则驱动（检查 trigger 条件、调用执行器），不调 LLM。

## 9. ExecutionResult回写机制

### 9.1 快执行器如何感知TODO变化

TODO状态变更 -> Blackboard `todo.entry` fact revision更新 -> 快通道下一个tick读取Blackboard发现新policy/新目标 -> 做出响应

**不在FastExecutor中直接修改TODO**。理由：
- FastExecutor是无状态的，每个tick从零执行
- TODO状态变更由TodoScheduler集中管理
- 避免两个异步线程（快tick + 慢周期）竞争TODO状态

### 9.2 TODO执行结果反馈

```
慢决定周期:
  1. 读取TODO，state=pending, executorId="target-binding-executor"
  2. 调用 executor.execute(ctx, { goalType: "target-binding", params })
  3. executor返回 { proposals: [...], reviewDecision: {...} }
  4. 如果proposals.length > 0 → TODO state = in_progress
  5. 等待下个tick dispatch完成 → blackboard.command.ack到达
  6. 如果ack.result=accepted → TODO state = completed (勾除)
  7. 如果ack.result=rejected → TODO state = blocked
```

### 9.3 错误处理

- 执行器抛出异常 → TODO state=blocked, reason=异常信息
- LLM调用超时 → 不改变TODO状态，记录超时事件
- 连续N次blocked的同类型TODO → 触发LLM重新规划
- journal记录所有 TODO状态变更fact

## 10. Blackboard API扩展

### 10.1 新增查询

```typescript
// runtime-manager.ts
getTodoState(recordSig: string): {
  total: number;
  pending: number;
  inProgress: number;
  completed: number;
  blocked: number;
  items: TodoItem[];
}
```

### 10.2 API路由

```typescript
// routes.ts
GET  /api/runtime/sessions/:recordSig/todos     → 所有TODO
POST /api/runtime/sessions/:recordSig/todos     → 手动创建TODO
PUT  /api/runtime/sessions/:recordSig/todos/:id → 更新TODO状态
```

## 11. 配置扩展 (runtime.json)

```json
{
  "slowDecision": {
    "enabled": true,
    "maxRuntimeMs": 5000,
    "minIntervalMs": 15000,
    "todoEnabled": true,
    "todoIntervalMs": 10000,
    "todoMaxPerCycle": 3,
    "llmAnalysisInterval": 5
  }
}
```

## 12. 修改文件清单

| 文件 | 操作 | 说明 |
|---|---|---|
| `src/runtime/todo-scheduler.ts` | 新增 | 慢决策独立定时器 |
| `src/runtime/executors/todo-executor.ts` | 新增 | TODO→执行器桥接 |
| `src/blackboard/facts.ts` | 修改 | 新增 `todo.entry`/`todo.completed`/`todo.blocked` 类型 |
| `src/runtime/blackboard.ts` | 修改 | `readVisible`硬编码区域列表加 `todo`; 新增 `readTodoRegion()` |
| `src/runtime/fast-executor.ts` | 修改 | `FastExecutor`接口加 `executeTodo`; `Registry`加 `getByExecutorId` |
| `src/runtime/runtime-manager.ts` | 修改 | `#maybeStartSlowDecision`改为TODO驱动; 新增 `getTodoState()` |
| `src/runtime/tick-finalizer.ts` | 修改 | dispatch后更新关联TODO状态 |
| `src/api/http/routes.ts` | 修改 | 新增 `/sessions/:sig/todos` 路由 |
| `src/llm/provider.ts` | 修改 | 新增慢决策TODO分析提示词 |

## 13. 验收标准

1. **TODO生成**: 初始化时从plan md + tool.md自动生成TODO项
2. **执行绑定**: 每个TODO都有executorId，确保能执行
3. **状态流转**: pending → assigned → in_progress → completed 正常流转
4. **定时分析**: 慢决策每10秒独立触发，不阻塞主tick
5. **态势响应**: 检测到新目标/事件时生成新TODO
6. **勾除机制**: 完成的TODO自动标记 `state=completed` 并从活跃列表移除
7. **阻塞处理**: 执行失败的TODO标记为blocked，慢决策分析原因
8. **向后兼容**: 关闭 `todoEnabled` 时行为不变
9. **编译+测试**: `npm run build && npm test` 全部通过
