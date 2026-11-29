# Runtime-Agent 启动态/感知态/决策态拆分设计文档

## 1. 背景

在森林防火想定启动后，用户观察到 runtime-agent 页面已经显示“任务目标 Todo”，并出现“已感知目标，等待规划打击任务 / pending / 未绑定执行器”等任务卡片。但此时用户尚未点击开始决策，且截图中 `Executors=0`。

该现象不符合平台语义：

- 启动想定只应表示仿真会话启动、世界状态同步、目标被感知。
- 感知目标不等于任务目标。
- 没有开始决策时，不应生成 TaskGoal/TODO。
- 没有可用执行器时，不应显示“待执行任务”。

本设计文档给出针对该问题的代码修改方案。

## 2. 当前问题定位

### 2.1 前端把感知目标包装成伪任务

位置：

```text
runtime-agent/src/api/http/command-center-page.ts:1764-1784
```

当前逻辑中，`formatTaskGoals()` 在没有 TODO 时，会读取 `world.targets`，并生成 `detected:*` 任务卡：

```text
已感知目标，等待规划打击任务
status=pending
executor=未绑定执行器
action=待 planner 生成 TODO
```

这不是后端真实任务，只是前端兜底展示，但它被放进“任务目标 Todo”区域，导致用户认为系统已经自动生成任务目标。

### 2.2 启动 session 时没有显式区分“观察”和“决策”

位置：

```text
runtime-agent/src/api/http/command-center-page.ts:3477-3482
```

当前启动按钮发送：

```js
body: JSON.stringify({ recordSig: S.sig, workflow: "default" })
```

该请求没有说明是“仅启动想定观察”还是“启动自动决策”。

### 2.3 路由 schema 不接收调度控制字段

位置：

```text
runtime-agent/src/api/http/routes.ts:18
```

当前 `sessionStartSchema` 只接收：

```ts
const sessionStartSchema = z.object({
  recordSig: z.string().min(1),
  workflow: z.string().min(1),
});
```

即使前端传入 `autoSchedule:false`，Zod 默认也会丢弃未知字段，无法传递到 `RuntimeManager.startSession()`。

### 2.4 RuntimeManager 中 world tick 与 todo scheduler 被同一开关控制

位置：

```text
runtime-agent/src/runtime/runtime-manager.ts:333-369
```

当前 `input.autoSchedule !== false` 同时控制：

- `todoSchedulerActive = true`
- 初始 `todoScheduler.runOnce()`
- world tick scheduler 启动
- todo scheduler 启动

这会导致“启动想定”和“开始决策”耦合在一起。

### 2.5 Executors=0 时 UI 仍进入“待执行”语义

截图显示 `Executors=0`，但任务卡仍显示：

```text
pending / 待执行 / 未绑定执行器
```

这说明 UI 当前没有把“无可用执行器”作为任务生成和任务展示的阻断条件。

## 3. 设计目标

### 3.1 必须达成

1. 启动想定后只同步世界状态，不生成 TaskGoal/TODO。
2. 世界状态中的目标只能进入“感知目标/候选目标”区域，不能进入“任务目标 Todo”区域。
3. 只有用户点击“开始决策”后，才允许启动 TodoScheduler 或慢决策。
4. `Executors=0` 时，不生成待执行任务，不显示“待执行”统计。
5. UI 状态命名必须区分：
   - 想定已启动
   - 世界状态已同步
   - 已感知目标
   - 尚未开始决策
   - 正在决策
   - 命令已下发
   - 引擎执行中
   - 平台收到反馈
   - 任务完成/失败

### 3.2 非目标

本次不修改森林防火 LaViC 想定 JSON。

本次不重构整个 command center 页面视觉样式。

本次不改变 TaskGoal/TODO 的业务含义，只修正生成时机和展示归属。

## 4. 目标状态机

### 4.1 状态定义

| 状态 | 含义 | 是否允许显示任务目标 |
|---|---|---|
| `idle` | 未启动想定 | 否 |
| `scenario_started` | 想定会话已启动 | 否 |
| `world_synced` | 已完成至少一次世界状态同步 | 否 |
| `targets_detected` | 感知到候选目标 | 否，只显示在候选目标区 |
| `decision_not_started` | 尚未点击开始决策 | 否 |
| `decision_running` | TodoScheduler/Planner 正在运行 | 是 |
| `task_goals_ready` | 已生成正式 TaskGoal/TODO | 是 |
| `commands_dispatched` | 命令已下发到引擎 | 是 |
| `engine_executing` | 引擎执行中 | 是 |
| `feedback_received` | 收到引擎反馈 | 是 |
| `task_completed` | 平台判定任务完成 | 是 |
| `task_failed` | 平台判定任务失败 | 是 |

### 4.2 状态流转

```text
idle
  -> startSession(mode=observe)
scenario_started
  -> runWorldTick()
world_synced
  -> world.targets 非空
targets_detected
  -> 用户点击“开始决策”
decision_running
  -> planner/todo scheduler 产出正式 TODO
task_goals_ready
  -> 下发命令
commands_dispatched
  -> 引擎接受/执行
engine_executing
  -> 引擎反馈
feedback_received
  -> 平台判定
task_completed / task_failed
```

关键约束：

```text
targets_detected != task_goals_ready
commands_dispatched != engine_executing
feedback_received != task_completed
```

## 5. 后端接口设计

### 5.1 修改 session start schema

文件：

```text
runtime-agent/src/api/http/routes.ts
```

建议将 `sessionStartSchema` 改为：

```ts
const sessionStartSchema = z.object({
  recordSig: z.string().min(1),
  workflow: z.string().min(1).default("default"),
  mode: z.enum(["observe", "decide"]).default("observe"),
  autoWorldTick: z.boolean().default(true),
  autoDecision: z.boolean().default(false),
  autoSchedule: z.boolean().optional(),
});
```

兼容规则：

```ts
function normalizeSessionStart(input: SessionStartInput): NormalizedSessionStart {
  if (input.autoSchedule !== undefined) {
    return {
      ...input,
      autoWorldTick: input.autoSchedule,
      autoDecision: input.autoSchedule,
    };
  }

  if (input.mode === "decide") {
    return {
      ...input,
      autoWorldTick: true,
      autoDecision: true,
    };
  }

  return {
    ...input,
    autoWorldTick: input.autoWorldTick ?? true,
    autoDecision: input.autoDecision ?? false,
  };
}
```

说明：

- 保留旧 `autoSchedule`，避免破坏 demo、benchmark 或已有外部调用。
- 默认启动为 `observe`，不自动生成任务。
- `mode=decide` 明确表示启动后立即进入决策。

### 5.2 新增开始决策接口

新增接口：

```text
POST /api/runtime/sessions/start-decision
```

请求体：

```json
{
  "recordSig": "...",
  "runOnce": true
}
```

返回：

```json
{
  "recordSig": "...",
  "status": "decision_started",
  "todoSchedulerActive": true
}
```

错误或 warning：

```json
{
  "error": "no available executors; decision cannot start"
}
```

触发条件：

- session 已存在。
- 世界状态至少同步一次。
- 可用执行器已同步。
- 如果当前想定需要执行器绑定，`executors.length > 0`。

## 6. RuntimeManager 修改设计

文件：

```text
runtime-agent/src/runtime/runtime-manager.ts
```

### 6.1 输入类型调整

当前：

```ts
autoSchedule?: boolean;
```

建议扩展为：

```ts
mode?: "observe" | "decide";
autoWorldTick?: boolean;
autoDecision?: boolean;
autoSchedule?: boolean;
```

### 6.2 startSession 行为拆分

修改 `startSession()`：

```text
1. 建立 session
2. 建立 control-plane event subscription
3. applyScenarioRuntimeTuning
4. runWorldTick(recordSig)
5. 如果 autoWorldTick=true，启动 world tick scheduler
6. 如果 autoDecision=true，调用 startDecision(recordSig, { runOnce: true })
7. 否则保持 todoSchedulerActive=false
```

禁止在 observe-only 模式执行：

```ts
session.todoSchedulerActive = true;
await session.todoScheduler?.runOnce();
session.todoScheduler?.start();
```

### 6.3 新增 startDecision 方法

新增：

```ts
async startDecision(input: { recordSig: string; runOnce?: boolean }) {
  const session = this.#sessions.get(input.recordSig);
  if (!session) throw new Error(`session not found: ${input.recordSig}`);

  const executorState = this.#buildExecutorState(input.recordSig, session);
  if (executorState.executors.length === 0) {
    throw new Error("no available executors; decision cannot start");
  }

  session.decisionMode = "deciding";
  session.todoSchedulerActive = true;

  if (input.runOnce !== false) {
    await session.todoScheduler?.runOnce();
  }

  session.todoScheduler?.start();

  return {
    recordSig: input.recordSig,
    status: "decision_started" as const,
    todoSchedulerActive: true,
  };
}
```

如果部分想定允许先规划、后绑定执行器，则可以将 `executors=0` 从 hard error 调整为 warning。但森林防火当前 UI 问题中，`Executors=0` 不应进入“待执行”语义。

### 6.4 慢决策保护

当前 `#maybeStartSlowDecision()` 已有：

```ts
if (slowConfig.todoEnabled && input.session.todoSchedulerActive) {
  return;
}
```

还需要补充原则：

- observe-only 模式下不启动慢决策。
- 慢决策只在 `decisionMode=deciding` 或显式触发时运行。

建议条件：

```ts
if (input.session.decisionMode !== "deciding") {
  return;
}
```

## 7. 前端修改设计

文件：

```text
runtime-agent/src/api/http/command-center-page.ts
```

### 7.1 启动按钮只启动观察模式

当前：

```js
body: JSON.stringify({ recordSig: S.sig, workflow: "default" })
```

修改为：

```js
body: JSON.stringify({
  recordSig: S.sig,
  workflow: "default",
  mode: "observe",
  autoWorldTick: true,
  autoDecision: false
})
```

按钮文案建议：

```text
启动想定
```

状态提示：

```text
想定已启动，正在同步世界状态，尚未开始决策
```

### 7.2 增加“开始决策”按钮

新增按钮或复用现有决策按钮，调用：

```text
POST /api/runtime/sessions/start-decision
```

请求：

```js
body: JSON.stringify({
  recordSig: S.sig,
  runOnce: true
})
```

按钮可用条件：

- session 已启动。
- world tick 已同步。
- 非 `decision_running`。
- 如果 `executors=0`，按钮禁用或点击后给出明确提示。

### 7.3 删除任务目标 fallback

位置：

```text
runtime-agent/src/api/http/command-center-page.ts:1764-1784
```

删除逻辑：

```js
if (goals.length === 0) {
  formatWorldStateSummary(td).targets
    .sort(...)
    .slice(...)
    .forEach(function(t){
      goals.push({
        id: "detected:" + ...
        title: "