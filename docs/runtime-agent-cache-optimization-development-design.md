# runtime-agent 缓存与决策架构优化开发文档

对应 Issue: `GAEA-787 runtime-agent缓存命中率极低`

参考文档: `runtime-agent-architecture-validation-summary.md`

## 1. 开发目标

当前统计显示：

```text
输入（命中缓存）: 1,010,944
输入（未命中缓存）: 25,239,812
输出: 3,938,344
缓存命中占比: 3.85%
```

本次开发目标是把 `runtime-agent` 从“多条 LLM 通路重复拼大 prompt”的实现，改造成“稳定上下文可缓存、动态上下文可裁剪、LLM 调用可治理、指标可归因”的运行时。

核心目标：

- 稳定运行场景下，稳定 prefix 的 cache hit ratio 阶段性达到 30%，完整改造后目标 60%+。
- `soul/user/tools/memory/AGENTS` 等共享上下文不再复制进每个 `AgentSpec.prompt`。
- 所有 LLM 调用统一记录 `cachedPromptTokens`、`uncachedPromptTokens`、`cacheKey`、`stablePrefixHash`、`dynamicPayloadHash`。
- 1Hz 高频 tick 默认走本地 deterministic fast lane，LLM 只处理计划变化、异常、失败回执、人工请求或低频规划。
- 改造必须 feature flag 化，可逐层关闭并回退到当前行为。

## 2. 当前代码定位

### 2.1 共享上下文复制

文件: `runtime-agent/src/workspace/loader.ts`

现状：

- `loadScenarioWorkspace` 读取 `AGENTS.md/soul.md/tools.md/scenario.md/user.md/memory.md`。
- `loadAgentSpec` 把 `soul/user/tools/memory` 与 agent markdown 正文拼成 `prompt`。
- `AgentSpec` 仍保存 `soul/user/tools/memory/prompt`。

问题：

- agent 数量增加时，共享上下文按 agent 数重复进入 prompt。
- 稳定上下文无法独立 hash，也无法独立作为 cache prefix 管理。

### 2.2 Provider 临时拼 prompt

文件: `runtime-agent/src/llm/provider.ts`

现状：

- `OpenAiCompatibleLlmProvider.runTask` 内部调用 `buildRoleGuidance`、`buildOutputContract`、`buildDerivedContext`、`buildUserPayload`。
- system message 内包含 schema、角色指引、输出契约、`task.agent.prompt`、`task.scenario.rules.agents`。
- user message 内包含 tick、snapshot summary、derived context、active plan、history、proposals 等动态载荷。
- usage 只透传 `prompt_tokens/completion_tokens/total_tokens`。

问题：

- 没有一等结构描述 stable prefix 和 dynamic payload。
- 没有 `prompt_tokens_details.cached_tokens` 观测。
- todo LLM 路径在 `runtime-manager.ts` 内单独 fetch，没有进入统一 provider/gateway。

### 2.3 动态上下文过大

文件: `runtime-agent/src/llm/provider.ts`

现状：

- `summarizeSnapshot` 已经做部分裁剪，但仍随 tick 携带 `simTime/snapshotRef/recentEvents/commandAcks`。
- `summarizeActivePlan` 每次最多携带 2 个 plan，并带 `body` 截断 2000 字符。
- proposal 历史、upstream proposals、review proposals 每次随 user payload 注入。

问题：

- 动态字段合理，但必须和 stable prefix 硬隔离。
- active plan 正文不应作为每 tick 动态 payload 反复发送。

### 2.4 LLM 通路分散

文件:

- `runtime-agent/src/runtime/runtime-manager.ts`
- `runtime-agent/src/runtime/todo-scheduler.ts`
- `runtime-agent/src/agents/agent-loop-runner.ts`

现状：

- proposal/review 走 `AgentExecutor -> LlmProvider.runTask`。
- todo prompt 走 `RuntimeManager.#runTodoPrompt` 直接 fetch。
- TaskGoal loop 有独立 prompt 组装。
- slow decision 启动条件分散在 `#maybeStartSlowDecision`。

问题：

- 无法统一预算、cache key、hash、usage、debug trace。
- token 成本会被 slow/todo/task-goal 多条链路叠加。

## 3. 总体方案

新增运行时层次：

```text
ScenarioContextIndex
  管理 workspace 级稳定上下文、文档 hash、plan hash

ContextSelector
  从 snapshot/events/acks/history/plan 中选择当前 agent/stage 需要的动态视图

PromptEnvelopeBuilder
  生成 stablePrefix + dynamicPayload + cacheKey + hash

LlmGateway
  统一 proposal/review/todo/task-goal 的 LLM 请求、provider 适配、usage telemetry

DecisionLanePolicy
  统一 fast/slow/todo/task-goal 触发条件和 token budget

DecisionPlugin
  承载可确定执行的高频想定规则，RuntimeManager 不写死场景逻辑
```

## 4. 数据结构设计

### 4.1 PromptEnvelope

新增文件:

- `runtime-agent/src/prompt/prompt-envelope.ts`
- `runtime-agent/src/prompt/prompt-fingerprint.ts`
- `runtime-agent/src/prompt/prompt-renderer.ts`
- `runtime-agent/src/prompt/prompt-envelope-builder.ts`

建议类型：

```ts
export type PromptStage = "proposal" | "review" | "todo" | "task_goal";

export interface PromptMessage {
  role: "system" | "user";
  content: string;
  cacheControl?: {
    type: "ephemeral" | "persistent";
    breakpoint?: boolean;
  };
}

export interface PromptEnvelope {
  workspaceId: string;
  recordSig: string;
  agentId: string;
  stage: PromptStage;
  model: string;
  schemaVersion: string;
  cacheKey: string;
  stablePrefixHash: string;
  dynamicPayloadHash: string;
  requestBodyChars: number;
  stablePrefix: PromptMessage[];
  dynamicPayload: unknown;
  outputSchemaHint: string;
}
```

实现要求：

- `stablePrefix` 只包含系统规则、输出 schema、角色指引、agent contract、scenario stable rules、工具目录摘要。
- `dynamicPayload` 只包含 tick、snapshot slice、events、acks、execution feedback、selected history、selected plan slice。
- `cacheKey` 由 `(workspaceId/recordSig, agentId, stage, model, schemaVersion, stablePrefixHash)` 生成。
- hash 必须使用确定性序列化，禁止依赖对象插入顺序。

### 4.2 ScenarioContextIndex

新增文件:

- `runtime-agent/src/workspace/context-index.ts`

建议类型：

```ts
export interface ContextDocRef {
  id: string;
  sourcePath: string;
  content: string;
  contentHash: string;
  chars: number;
}

export interface ScenarioContextIndex {
  workspacePath: string;
  recordSig: string;
  stableRules: {
    agents?: ContextDocRef;
    soul?: ContextDocRef;
    user?: ContextDocRef;
    scenario?: ContextDocRef;
    tools?: ContextDocRef;
    memory?: ContextDocRef;
  };
  plans: Record<string, ContextDocRef>;
  versionHash: string;
}
```

`loader.ts` 改动：

- 新增 `buildScenarioContextIndex(input)`。
- `loadAgentSpec` 默认只把 agent markdown 正文写入 `prompt`。
- `LoadedScenario` 增加 `contextIndex?: ScenarioContextIndex`。
- 兼容期保留旧字段 `rules`、`agent.soul/user/tools/memory`，但 provider 新路径不再从 `agent.prompt` 获取共享上下文。

### 4.3 ContextSelector

新增文件:

- `runtime-agent/src/context/context-selector.ts`
- `runtime-agent/src/context/snapshot-reducer.ts`
- `runtime-agent/src/context/event-reducer.ts`
- `runtime-agent/src/context/history-compactor.ts`
- `runtime-agent/src/context/plan-slice-selector.ts`

建议类型：

```ts
export interface ContextSelectionInput {
  scenario: LoadedScenario;
  agent: AgentSpec;
  stage: PromptStage;
  snapshot: RuntimeSnapshot;
  tickId: number;
  previousTicks?: unknown[];
  upstreamProposals?: Proposal[];
  proposals?: Proposal[];
  derivedContext?: unknown;
  policy?: RuntimeContextPolicy;
}

export interface SelectedRuntimeContext {
  tickId: number;
  agent: {
    agentId: string;
    role: string;
    kind: string;
  };
  state: unknown;
  activePlan?: unknown;
  executionFeedback?: unknown;
  missionState?: unknown;
  history?: unknown;
  upstream?: unknown;
  proposals?: unknown;
}
```

实现要求：

- snapshot reducer 输出 deterministic 排序，避免同样语义因数组顺序导致 hash 抖动。
- plan selector 默认只传 `planId/name/sourcePath/contentHash/selectedGoals/policyIds`，不传完整 `body`。
- history compactor 只保留未完成事项、最近失败、上次 accepted/rejected command、资源锁状态。
- failed/rejected command ack 必须保留，不允许被普通裁剪丢掉。

### 4.4 LlmUsageTelemetry

修改文件:

- `runtime-agent/src/llm/provider.ts`
- `runtime-agent/src/demo/benchmark/token-tracker.ts`
- `runtime-agent/src/demo/benchmark/report.ts`

建议类型：

```ts
export interface LlmUsageRecord {
  roundId: string;
  agentId: string;
  stage: PromptStage;
  model: string;
  tickId: number;
  promptTokens: number;
  cachedPromptTokens: number;
  uncachedPromptTokens: number;
  completionTokens: number;
  totalTokens: number;
  latencyMs: number;
  timestamp: number;
  provider: string;
  cacheKey?: string;
  stablePrefixHash?: string;
  dynamicPayloadHash?: string;
  requestBodyChars?: number;
  decisionReason?: string;
}
```

Provider usage 解析要求：

- OpenAI-compatible response 中读取 `usage.prompt_tokens_details.cached_tokens`。
- `uncachedPromptTokens = max(promptTokens - cachedPromptTokens, 0)`。
- debug log 的 request 阶段写入 envelope hash 和 cacheKey。
- benchmark 输出按 scenario/agent/stage/cacheKey 聚合的 hit ratio。

### 4.5 LlmGateway

新增文件:

- `runtime-agent/src/llm/gateway.ts`

职责：

- 接收 `PromptEnvelope`。
- 根据 provider 能力渲染 request body。
- 统一发送 chat completion。
- 统一记录 usage 和 debug trace。
- 支持 proposal/review/todo/task_goal 四类 stage。

迁移顺序：

1. `OpenAiCompatibleLlmProvider.runTask` 内部先构造 envelope，但仍在 provider 内发请求。
2. 把请求发送和 usage 解析抽到 `LlmGateway`。
3. `RuntimeManager.#runTodoPrompt` 改为调用 `LlmGateway.runPromptEnvelope`。
4. `AgentLoopRunner` 的 LLM 请求也迁移到 gateway。

### 4.6 DecisionLanePolicy

新增文件:

- `runtime-agent/src/runtime/decision-lane-policy.ts`

建议类型：

```ts
export interface TokenBudgetState {
  promptTokensThisTick: number;
  completionTokensThisTick: number;
  llmCallsThisTick: number;
  promptTokensThisMinute: number;
  llmCallsThisMinute: number;
}

export interface DecisionLanePolicyInput {
  tickId: number;
  simTime: number;
  snapshotChanged: boolean;
  hasNewEvents: boolean;
  hasFailedAcks: boolean;
  activePlanChanged: boolean;
  humanRequested: boolean;
  elapsedSinceLastSlowMs: number;
  budgetState: TokenBudgetState;
  scenarioPolicy: RuntimeLlmPolicy;
}

export interface DecisionLaneDecision {
  runFast: boolean;
  runSlow: boolean;
  runTodo: boolean;
  runTaskGoal: boolean;
  reason: string;
  budgetLimit?: {
    maxPromptTokens?: number;
    maxCompletionTokens?: number;
  };
}
```

规则：

- hybrid 模式下 `runFast` 默认 true。
- idle tick 不触发 slow/todo/task-goal。
- new events、failed acks、plan changed、human requested 可触发 slow。
- token/call budget 超限时禁止新的 slow/todo/task-goal，并记录 `decisionReason`。

### 4.7 DecisionPlugin

新增文件:

- `runtime-agent/src/runtime/decision-plugin.ts`
- `runtime-agent/src/runtime/plugins/air-strike-fast-plugin.ts`
- `runtime-agent/src/runtime/plugins/forest-fire-fast-plugin.ts` 或保持后续扩展

建议类型：

```ts
export interface DecisionPluginInput {
  scenario: LoadedScenario;
  snapshot: RuntimeSnapshot;
  tickId: number;
  previousTicks: unknown[];
  executionMemory?: unknown[];
}

export interface DecisionPluginResult {
  proposals: Proposal[];
  reviewDecision: ReviewDecision;
  metadata?: Record<string, unknown>;
}

export interface DecisionPlugin {
  id: string;
  supports(input: DecisionPluginInput): boolean;
  decide(input: DecisionPluginInput): DecisionPluginResult;
}
```

迁移要求：

- 现有 `hybrid-decision.ts` 先作为 `air-strike-fast-plugin` 包装，不直接改动业务行为。
- `RuntimeManager` 只根据 policy 选择 plugin，不写具体目标/武器/灭火规则。
- 没有 plugin 的想定必须继续可运行。

## 5. 配置设计

修改文件:

- `runtime-agent/src/schemas/runtime.ts`
- 示例配置: `runtime-agent/examples/workspace-air-strike/runtime.json`、`runtime-agent/examples/workspace-forest-fire/runtime.json`

建议新增字段：

```json
{
  "promptEnvelope": {
    "enabled": false,
    "cacheKeyMode": "stable-prefix-hash",
    "debug": true
  },
  "scenarioContextIndex": {
    "enabled": false,
    "legacyAgentPromptCompat": true
  },
  "contextPolicy": {
    "enabled": false,
    "maxPlatforms": 6,
    "maxTracks": 4,
    "maxTargets": 4,
    "maxEvents": 4,
    "maxCommandAcks": 8,
    "includeFailedAcksAlways": true,
    "activePlanMode": "hash-and-goals"
  },
  "llmPolicy": {
    "maxLlmCallsPerTick": 1,
    "maxLlmCallsPerMinute": 4,
    "maxUncachedPromptTokensPerMinute": 20000,
    "idleSlowDecision": false
  },
  "decisionPlugins": {
    "enabled": false,
    "plugins": ["air-strike-fast"]
  }
}
```

兼容原则：

- 所有新增功能默认关闭，第一阶段只启用 telemetry。
- `legacyAgentPromptCompat=true` 时仍能生成旧 prompt，便于 A/B。
- 任一层出问题可单独关闭。

## 6. 分阶段开发计划

### Phase 0: Telemetry 补齐

改动：

- 扩展 `LlmUsageRecord` 和 `TokenUsageRecord`。
- 解析 `prompt_tokens_details.cached_tokens`。
- benchmark JSON 增加 cached/uncached/hitRatio/cacheKey/hash 字段。

验收：

- `npm run build` 通过。
- `npm test -- tests/llm/provider.test.ts` 通过。
- mock provider 行为不变。

### Phase 1: PromptEnvelope 最小接入

改动：

- 新增 prompt 模块。
- `OpenAiCompatibleLlmProvider.runTask` 先构造 envelope，再渲染成当前等价 messages。
- debug log 写入 envelope metadata。

验收：

- 同一 agent/stage/model/schemaVersion 下，stable hash 跨 tick 不变。
- 旧 provider test 中请求语义仍等价。

### Phase 2: ScenarioContextIndex

改动：

- loader 构造 `ScenarioContextIndex`。
- agent prompt 改为 agent 自身 markdown 正文。
- PromptEnvelopeBuilder 从 contextIndex 注入 shared stable block。

验收：

- `workspace-loader.test.ts` 补充断言 shared context hash 存在。
- `agent.prompt` 不再包含 `# Soul/# User/# Tools/# Memory`。
- legacy compat 开关打开时旧行为可恢复。

### Phase 3: ContextSelector

改动：

- 从 provider 中抽出 `summarizeSnapshot/buildUserPayload/summarizeActivePlan` 相关逻辑。
- active plan 改为 hash + selected goals。
- history 改为 compact summary。

验收：

- dynamic payload chars 明显下降。
- golden snapshot 决策无退化。
- failed/rejected acks 始终保留。

### Phase 4: LlmGateway 与多通路统一

改动：

- proposal/review/todo/task-goal 统一进入 gateway。
- `RuntimeManager.#runTodoPrompt` 不再直接 fetch。
- gateway 统一 usage/debug/error 处理。

验收：

- todo LLM 请求也产生 `LlmUsageRecord`。
- 所有 stage 可按 `stage/cacheKey` 聚合。

### Phase 5: DecisionLanePolicy

改动：

- `#maybeStartSlowDecision` 改为读取 policy 决策。
- todo/task-goal cadence 纳入统一 budget。
- idle tick 禁止 LLM。

验收：

- idle fixture 中 `LLM calls/tick = 0`。
- new event / failed ack fixture 能触发 slow。
- budget 超限会降级并记录 reason。

### Phase 6: Fast Plugin

改动：

- 将 `buildHybridFastDecision` 包装为 `DecisionPlugin`。
- plugin registry 根据 scenario runtime 配置选择 plugin。
- RuntimeManager 只调用通用接口。

验收：

- air-strike golden replay 输出 deterministic。
- 无 plugin 的 forest-fire 或新增 fixture 仍走 slow/generic 路径。

## 7. 代码落点清单

建议新增：

- `src/prompt/prompt-envelope.ts`
- `src/prompt/prompt-envelope-builder.ts`
- `src/prompt/prompt-fingerprint.ts`
- `src/prompt/prompt-renderer.ts`
- `src/workspace/context-index.ts`
- `src/context/context-selector.ts`
- `src/context/snapshot-reducer.ts`
- `src/context/event-reducer.ts`
- `src/context/history-compactor.ts`
- `src/context/plan-slice-selector.ts`
- `src/llm/gateway.ts`
- `src/llm/usage-telemetry.ts`
- `src/runtime/decision-lane-policy.ts`
- `src/runtime/decision-plugin.ts`
- `src/runtime/plugins/air-strike-fast-plugin.ts`

建议修改：

- `src/workspace/loader.ts`
- `src/schemas/runtime.ts`
- `src/schemas/agent-spec.ts`
- `src/llm/provider.ts`
- `src/runtime/runtime-manager.ts`
- `src/agents/agent-loop-runner.ts`
- `src/demo/benchmark/token-tracker.ts`
- `src/demo/benchmark/report.ts`
- `src/demo/benchmark.ts`

建议新增测试：

- `tests/prompt/prompt-envelope.test.ts`
- `tests/prompt/prompt-fingerprint.test.ts`
- `tests/workspace/context-index.test.ts`
- `tests/context/context-selector.test.ts`
- `tests/runtime/decision-lane-policy.test.ts`
- `tests/runtime/decision-plugin.test.ts`
- `tests/llm/gateway.test.ts`
- `tests/demo/cache-report.test.ts`

## 8. Provider 适配细节

OpenAI-compatible request 初期仍使用 chat completions:

```ts
const requestBody = {
  model,
  temperature,
  response_format: { type: "json_object" },
  messages: [
    { role: "system", content: renderStablePrefix(envelope) },
    { role: "user", content: JSON.stringify(envelope.dynamicPayload, null, 2) },
  ],
};
```

如果 provider 支持显式 cache key 或 breakpoint：

- cache key 使用 `envelope.cacheKey`。
- breakpoint 放在 stable prefix 末尾。
- 不支持时保持 stable prefix 字节级稳定，也能使用 provider 的隐式 prompt cache。

注意：

- 不要把 `tickId/simTime/snapshotRef/recentEvents` 放进 stable prefix。
- 不要在 stable prefix 中写入当前时间、随机 trace id、非确定性排序的 JSON。
- prompt section 顺序必须固定。

## 9. 回滚策略

每层都需要独立开关：

- `promptEnvelope.enabled`
- `scenarioContextIndex.enabled`
- `contextPolicy.enabled`
- `llmGateway.enabled`
- `decisionLanePolicy.enabled`
- `decisionPlugins.enabled`

回滚路径：

- cache 观测异常：关闭 envelope/gateway 的 cache 参数，只保留基础 usage。
- 上下文裁剪导致决策退化：关闭 `contextPolicy.enabled`。
- loader 兼容问题：打开 `legacyAgentPromptCompat`。
- fast lane 业务错误：关闭对应 plugin，回到 slow/generic。
- budget 过严：放宽 `llmPolicy` 或关闭 `decisionLanePolicy.enabled`。

## 10. 开发完成定义

本开发任务完成需要满足：

- 所有新增 TypeScript 类型通过 `npm run build`。
- 所有新增/既有 Vitest 单测通过。
- benchmark 报表能展示 cached/uncached/hitRatio。
- A/B fixture 输出 baseline 与 optimized 对比。
- feature flag 关闭时行为回到当前兼容路径。
- 文档同步更新到 `runtime-agent/docs/` 或作为 issue 附件交付。

## 11. 持续优化链路记录

本节作为后续 cache 优化的链路台账。每轮优化必须先补充记录，再改代码。记录应至少包含：

- 观测时间窗口与日志来源。
- 运行模式、provider、model、主要 recordSig/agentId。
- `promptTokens/cachedPromptTokens/uncachedPromptTokens/completionTokens/cacheHitRatio`。
- `cacheKey/stablePrefixHash/dynamicPayloadHash` 数量。
- 请求体结构摘要：stable chars、dynamic chars、request body chars。
- 错误或 timeout 数量。
- 本轮根因判断。
- 本轮开发动作与验收命令。

### 11.1 2026-08-04 TaskGoal AgentLoop cache 二阶段优化

观测来源：

- 日志文件：`/tmp/runtime-agent.llm-debug.ndjson`
- 时间窗口：`2026-08-04T08:39` 到 `2026-08-04T08:45`，本地时间约 `2026-08-04 16:39-16:45`
- stage：`http_body`
- recordSig/agentId：`task-goal-agent-loop`
- provider model：`deepseek-v4-flash`

实测结果：

```text
successful LLM responses: 92
prompt tokens:            2,873,500
cached prompt tokens:       124,032
uncached prompt tokens:   2,749,468
completion tokens:          328,273
cache hit ratio:              4.32%
cacheKey count:                  1
stablePrefixHash count:          1
dynamicPayloadHash count:       92
http_body_error timeout:        25
```

请求体结构：

```text
request entries:              161
avg stable/system chars:      286
avg dynamic/user chars:    94,148
avg request body chars:   105,773
min dynamic/user chars:    87,026
max dynamic/user chars:    97,707
```

判断：

- `cacheKey` 与 `stablePrefixHash` 已稳定，provider 返回了非零 `cached_tokens`，说明 cache 观测链路有效。
- 命中率长期稳定在 4% 左右，不是 warm-up 拉低，而是可缓存 prefix 过小。
- TaskGoal AgentLoop 当前只把 4 行系统说明与 JSON schema 放入 stable prefix，真正重复的大段 agent 指令、输出约束、执行器说明、TaskGoal 输出模板仍在 dynamic payload 中。
- dynamic payload 达到 9 万字符级，导致未命中 token 高、并出现 60s `http_body_error: The operation was aborted due to timeout`。

本轮开发目标：

- 先把 TaskGoal AgentLoop prompt 拆为 `stableSections + dynamicPayload`，不改变 LLM 语义顺序。
- stable sections 应包含：
  - agent 固定职责说明。
  - 输出约束。
  - TaskGoalPatch JSON shape 与授权说明。
  - Available Executors 的稳定目录摘要（只包含 executor id/action/instance/description/risk）。
- dynamic payload 应保留：
  - Event Trigger。
  - Current TaskGoals。
  - Current World State。
  - Recent Events。
  - Session Memory。
  - 其他 tick 级上下文。
- 本轮先做字节级拆分和日志可观测，不在同一轮引入业务语义裁剪，避免决策质量退化。

验收口径：

- `stablePrefixHash` 在同一 TaskGoal agent/model/schema 下保持稳定。
- `dynamicPayloadHash` 随 tick/事件变化。
- debug log 中 TaskGoal request 的 `promptStats.systemChars` 明显高于 286。
- debug log 中 TaskGoal request 的 `promptStats.userChars` 低于优化前平均 94,148。
- 真实 provider 运行后 `cachedPromptTokens > 0` 且 cache hit ratio 高于 4.32%。
- `npm run build` 与相关单测通过。

下一轮候选优化：

- 把 `Current World State` 改成 ContextSelector 结构化裁剪输出。
- 对 Available Executors 做稳定目录 hash + 动态可用状态拆分。
- 对 Current TaskGoals 做 active/failed/replan_required 优先裁剪。
- 对相同 `fireSourceId + observedBy` 的重复 `target_updated` 做 event compaction。

### 11.2 2026-08-05 TaskGoal AgentLoop cache 三阶段优化

观测来源：

- 日志文件：`/tmp/runtime-agent.llm-debug.ndjson`
- 时间窗口：`2026-08-05T05:57:29` 到 `2026-08-05T06:02:18`，本地时间约 `2026-08-05 13:57:29-14:02:18`
- stage：`http_body`
- recordSig/agentId：`task-goal-agent-loop`
- provider model：`deepseek-v4-flash`

二阶段后实测结果：

```text
successful LLM responses: 81
prompt tokens:            2,626,798
cached prompt tokens:       384,768
uncached prompt tokens:   2,242,030
completion tokens:          223,385
cache hit ratio:             14.65%
cacheKey count:                  4
stablePrefixHash count:          4
dynamicPayloadHash count:       81
http_body_error timeout:        14
http_body_error terminated:      1
```

请求体结构：

```text
request entries:              140
avg stable/system chars:   16,951
avg dynamic/user chars:    81,124
avg request body chars:   109,916
min dynamic/user chars:    73,557
max dynamic/user chars:    83,942
```

进一步判断：

- 二阶段拆分已经生效：`cached_tokens` 命中率从 `4.32%` 提升到 `14.65%`，`systemChars` 从 `286` 提升到约 `16,951`。
- 4 个 `stablePrefixHash` 对应 `observe_fire`、`plan_suppression`、`assign_resources`、`build_commands` 4 个 TaskGoal agent；每个 agent 内 stable hash 固定，不属于 cache 失效。
- `dynamicPayloadHash` 每次变化，说明事件、当前 TaskGoals、世界状态和 session memory 仍主导输入。
- dynamic payload 仍有 7.3-8.4 万字符，未命中 token 仍占 85% 以上，cache 命中率距离目标仍明显不足。
- 运行窗口内 14 次 60s timeout，且有 44 个 request 没有对应 `http_body/http_body_error`，说明 tick 继续推进时 AgentLoop LLM 请求在并发堆积。
- 成功响应平均 completion tokens 约 2,758，其中 reasoning tokens 约 2,503，占 90% 以上，输出侧耗时也需要继续压缩。

本轮开发目标：

- 在进入 AgentLoopRunner 前裁剪动态上下文，不再把完整世界状态和近 12 条大事件原样传入每个 agent。
- Current World State 改为 TaskGoal 专用 compact summary：
  - 平台只保留 `agentId/label/status/position/runtimeActionCount/sensingInfoCount`。
  - 火源目标只保留 `targetId/canonicalTargetId/fireSourceId/type/confidence/location/sourceAgentId/detectedBy`。
  - command ack 只保留最近少量关键字段。
  - resource state 只保留可用于资源选择的摘要字段。
- Recent Events 做事件 compaction：
  - 对 `type + fireSourceId/targetId + sourceAgentId/detectedBy` 聚合重复 target update。
  - 每组保留 first/last/count/latestLocation/latestConfidence，而不是完整重复事件。
  - 事件列表上限降到 6-8 条摘要。
- Current TaskGoals 做 active 优先裁剪：
  - 非终态优先，保留失败/待重规划/执行中/等待反馈。
  - succeeded/cancelled 只保留最近少量证据项。
  - 每条只输出决策必要字段。
- 增加 TaskGoal active loop 并发保护：
  - 同一 agent 的上一轮 AgentLoop 未完成时，不再启动新的同 agent LLM 请求。
  - 记录 skipped reason，避免 request 无界堆积。

验收口径：

- `npm run build` 与相关单测通过。
- 单测覆盖 world summary 裁剪、recent event compaction、in-flight skip。
- 新运行的 debug log 中 `promptStats.userChars` 明显低于二阶段平均 `81,124`。
- 新运行的 uncached prompt tokens 低于二阶段 `2,242,030/81` 的单次均值。
- timeout 数和未闭合 request 数下降。
- cache hit ratio 高于二阶段 `14.65%`，目标先提升到 25% 以上。

### 11.3 2026-08-05 TaskGoal AgentLoop cache 四阶段优化

观测来源：

- 日志文件：`/tmp/runtime-agent.llm-debug.ndjson`
- 审计窗口：`2026-08-05T07:01:14` 到 `2026-08-05T07:10:10`，本地时间约 `2026-08-05 15:01:14-15:10:10`
- LLM 窗口：`2026-08-05T07:02:07` 到 `2026-08-05T07:10:10`
- stage：去重后的唯一 `traceId`，成功响应取 `http_body`
- recordSig/agentId：`task-goal-agent-loop`
- provider model：`deepseek-v4-flash`

三阶段后实测结果：

```text
request entries:             72
unique request traces:       70
successful LLM responses:    58
http_body_error timeout:      8
requests without terminal:    4

prompt tokens:          606,359
cached prompt tokens:   276,992
uncached prompt tokens: 329,367
completion tokens:      119,777
reasoning tokens:       107,820
cache hit ratio:          45.68%

avg prompt tokens:       10,454
avg stable/system chars: 17,028
avg dynamic/user chars:  16,155
avg request body chars:  35,689

cacheKey count:              4
stablePrefixHash count:      4
dynamicPayloadHash count:   72
```

三阶段判断：

- dynamic payload 压缩已经生效：`avgUserChars` 从 `81,124` 降到 `16,155`，prompt token 单次均值从 `32,430` 降到 `10,454`。
- `sensingDomains/rawSensingMedia/pluginDescription` 在最新 TaskGoal `request_full` 中均未出现，说明 raw sensing/plugin payload 已退出 prompt。
- cache 链路稳定生效：58 个成功 trace 中 56 个有非零 cached tokens，p50 cached tokens 约 `4,992`。
- `dynamicPayloadHash` 仍每次变化，短期内不以 dynamic 复用为主要目标；真正可复用空间在 stable prefix 的共享前缀排列。
- 当前 4 个 TaskGoal role 各有一个 stable hash。每个 stable prefix 中：
  - header 约 `288` chars。
  - role-specific contract 约 `2,789-4,134` chars。
  - `TaskGoal Available Executors` 约 `11,531` chars。
  - `TaskGoal Output Contract` 约 `1,776-1,785` chars。
- `Available Executors` 是最大稳定块，但当前排在 role-specific contract 之后，导致 4 个 role 之间无法共享这 11.5k chars 的前缀缓存。
- timeout 仍有 8 次，completion tokens 中 reasoning tokens 占约 `90.02%`，输出侧仍是耗时风险点。
- 运行审计文件中没有 `agent.run.skipped/agent_in_flight`，因为 skip 只写入 `SessionJournal`，不写入 runtime audit；后续无法仅凭日志验证并发保护。

四阶段开发目标：

1. **stable prefix 共享前缀重排**
   - TaskGoal stable sections 改为 shared-first 顺序：
     1. `TaskGoal Available Executors`
     2. `TaskGoal Output Contract`
     3. `TaskGoal Agent Contract`
   - 不改变最终语义内容，只改变稳定段拼接顺序，让 4 个 role 共享更长的前缀缓存。
   - 预期：跨 role cache hit 从约 `4.8k-5.5k` tokens 继续抬升。

2. **role-aware world state 裁剪**
   - `observe_fire` 只保留火源目标、UAV 平台、NewHeading 相关 ack、必要观测/移除事件。
   - `plan_suppression` 只保留火源目标、观测证据、规划相关 TaskGoal 状态。
   - `assign_resources` 只保留火源目标、灭火飞机、灭火弹、资源/ack。
   - `build_commands` 只保留待执行 TaskGoal 涉及的 executor actor、目标、command ack。
   - 保留默认 compact summary 作为未知 role fallback。

3. **in-flight skip 审计可观测**
   - `agent.run.skipped` 除写入 `SessionJournal` 外，还写入 runtime audit ndjson。
   - audit entry 至少包含 `ts/kind/type/agentId/tickId/reason/activeRunKey/skippedRunKey/trigger`。
   - 后续可通过 `/tmp/runtime-agent.audit.ndjson` 直接验证同 agent 并发是否被拦截。

4. **reasoning/completion 后续控制入口**
   - 本轮先记录 completion/reasoning 比例，不强行改 provider 参数。
   - 下一轮再根据 provider 能力引入 response token/reasoning budget 或更严格输出提示，避免同时改变 prompt cache 与模型输出行为。

四阶段验收口径：

- `npm run build` 与相关单测通过。
- `TaskGoal Available Executors` 在 `TaskGoal Agent Contract` 前面。
- `request_full` 的 stable prefix 共享段顺序固定且 deterministic。
- `avgUserChars` 继续低于三阶段 `16,155`，目标低于 `12,000`。
- cache hit ratio 高于三阶段 `45.68%`，目标先超过 `60%`。
- timeout 数低于三阶段 `8`。
- runtime audit 能查询到 `agent.run.skipped`，或在无并发时明确为 0。

### 11.4 2026-08-05 TaskGoal AgentLoop cache 五阶段优化

观测来源：

- 日志文件：`/tmp/runtime-agent.llm-debug.ndjson`
- 审计文件：`/tmp/runtime-agent.audit.ndjson`
- 启动窗口：`WINDOW_START=2026-08-05T08:45:00.000Z`，本地时间约 `2026-08-05 16:45:00`
- LLM 窗口：`2026-08-05T08:46:15.520Z` 到 `2026-08-05T08:50:37.375Z`
- stage：以 `http_body` 原始响应事件统计 token，避免 traceId 并发碰撞导致去重误差
- recordSig/agentId：`task-goal-agent-loop`
- provider model：`deepseek-v4-flash`

四阶段后实测结果：

```text
request entries:             39
unique request traces:       37
successful LLM responses:    31
http_body_error timeout:      3

prompt tokens:          252,765
cached prompt tokens:   119,680
uncached prompt tokens: 133,085
completion tokens:       84,670
reasoning tokens:        74,699
cache hit ratio:          47.35%

warm-only calls:             23
warm-only prompt tokens: 189,393
warm-only cached tokens: 119,680
warm-only hit ratio:      63.19%

avg prompt tokens:        8,154
avg stable/system chars: 16,973
avg dynamic/user chars:   8,889
avg request body chars:  27,455

cacheKey count:              4
stablePrefixHash count:      4
dynamicPayloadHash count:   39
agent.run.skipped audit:   166
```

四阶段判断：

- shared-first 稳定前缀重排已经生效：4 个 stable prefix 中 `TaskGoal Available Executors` 均排在 `TaskGoal Output Contract` 和 `TaskGoal Agent Contract` 前。
- role-aware world/recent event 裁剪继续降低 dynamic payload：`avgUserChars` 从三阶段 `16,155` 降到 `8,889`。
- cache warm 后命中率达到 `63.19%`，但整体只有 `47.35%`；短窗口内 4 个 role 的冷启动请求会显著拉低整体 hit ratio。
- 最新日志出现 traceId 碰撞：39 条 request 只有 37 个唯一 traceId，碰撞 trace 为 `agent-loop:1785919692194` 与 `agent-loop:1785919788875`。根因是 `RuntimeAgentLoopLlmProvider` 使用 `Date.now()` 直接生成 traceId，并发毫秒内多请求会复用同一个 traceId。
- `agent.run.skipped` audit 可观测已经生效，166 条 skip 全部为 `agent_in_flight`。这证明并发保护拦截了重复请求，但当前策略是丢弃后续 trigger，可能丢掉最新世界状态。
- completion tokens 仍偏高：31 次成功响应共 `84,670` completion tokens，其中 `74,699` 为 reasoning tokens，占 `88.22%`。输出契约需要继续收紧，减少无效 notes 和长推理。

五阶段开发目标：

1. **AgentLoop traceId 唯一化**
   - 新增运行期 traceId 生成 helper，格式包含毫秒时间戳和递增序号。
   - `RuntimeAgentLoopLlmProvider` 的 request/response debug 事件使用同一个唯一 traceId。
   - 后续 token 统计可以重新按 traceId 去重，不再被同毫秒并发污染。

2. **同 agent in-flight trigger 合并续跑**
   - 同一 agent 已有运行中请求时，不再直接丢弃新的不同 trigger。
   - 保留每个 agent 最新的一条 pending trigger/context；后续同 agent trigger 继续覆盖 pending，形成 latest-wins 合并。
   - 当前运行完成后，如果存在 pending，则立即启动一次 follow-up AgentLoop。
   - runtime audit 新增 `agent.run.coalesced` 与 `agent.run.pending_started`，用于区分“被合并等待续跑”和“完全跳过”。
   - 同一个 `runKey` 已在运行时仍记录 `agent.run.skipped`，避免完全重复触发造成无限循环。

3. **输出契约压缩**
   - `notes` 限制为最多 2 条短文本，每条不超过 160 字符。
   - 明确禁止输出 chain-of-thought、隐藏推理、逐步分析和提示复述。
   - 无需 patch 时优先返回空 `patches` 和一条简短 note。
   - 本阶段先通过稳定 prompt contract 约束模型输出，不改 provider runtime 参数。

五阶段验收口径：

- `npm run build` 与相关单测通过。
- 单测覆盖 traceId 同毫秒唯一性、同 agent latest-wins coalescing、pending follow-up 启动、输出契约压缩提示。
- 新运行窗口内 `agent_loop/request` 的 traceId 无重复：
  - request 数等于 unique traceId 数。
- runtime audit 可查到 `agent.run.coalesced`，并能看到被覆盖的 `replacedRunKey`。
- 当主动运行完成后，audit 可查到 `agent.run.pending_started`，且后续只启动一次 latest pending trigger。
- completion 平均 token 低于四阶段均值 `2,731`，目标先低于 `1,500`；reasoning/completion 占比低于四阶段 `88.22%`，目标先低于 `75%`。

### 11.5 2026-08-05 TaskGoal AgentLoop cache 六阶段优化

观测来源：

- 日志文件：`/tmp/runtime-agent.llm-debug.ndjson`
- 审计文件：`/tmp/runtime-agent.audit.ndjson`
- LLM 窗口：`2026-08-05T09:35:16.233Z` 到 `2026-08-05T09:38:58.601Z`，本地时间约 `2026-08-05 17:35:16-17:38:58`
- stage：以最新五阶段唯一 traceId 下的 `http_body` 统计 token
- recordSig/agentId：`task-goal-agent-loop`
- provider model：`deepseek-v4-flash`

五阶段后实测结果：

```text
request entries:             39
unique request traces:       39
successful LLM responses:    31
http_body_error timeout:      4
requests without terminal:    4

prompt tokens:          252,187
cached prompt tokens:   126,208
uncached prompt tokens: 125,979
completion tokens:       70,524
reasoning tokens:        66,316
cache hit ratio:          50.05%

warm-only calls:             24
warm-only prompt tokens: 194,979
warm-only cached tokens: 126,208
warm-only hit ratio:      64.73%

avg prompt tokens:        8,135
avg stable/system chars: 17,186
avg dynamic/user chars:   8,873
avg request body chars:  27,662

cacheKey count:              4
stablePrefixHash count:      4
dynamicPayloadHash count:   39
agent.run.coalesced audit: 199
agent.run.pending_started:  35
agent.run.skipped audit:     0
```

五阶段判断：

- traceId 碰撞已经修复：最新窗口 39 个 request 对应 39 个唯一 traceId。
- coalescing 已经可观测且生效：`agent.run.coalesced=199`，`agent.run.pending_started=35`，不同 trigger 不再被直接丢弃。
- coalescing 仍没有降低 AgentLoop request 总数：事件压力持续存在，active run 完成后几乎总能立刻消费 pending follow-up。
- dynamic payload 已经进入平台期：`avgUserChars=8,873`，其中 `Current World State` 平均约 `4,988` chars，仍是最大的未命中来源。
- `build_commands` 的 world view 仍会携带 15 个 platform。对投弹/指点观测场景，实际只需要 trigger/entity 相关目标、触发传感器、执行中 TaskGoal 涉及的飞机/载荷，以及相关 command ack。
- completion 平均 token 从四阶段约 `2,731` 降到 `2,275`，但 reasoning/completion 占比升至 `94.03%`。prompt 层 notes 限制有收益，但不能充分约束 provider 内部 reasoning。

六阶段开发目标：

1. **trigger/entity 精准 world state 裁剪**
   - 从 `AgentRunRecord["trigger"]` 提取 `entityIds/semanticKeys/eventIds/dedupeKey/globalGoalId`，形成 prompt-scope hints。
   - world state 裁剪从只看 role，升级为 `role + trigger scope`：
     - 所有 role 优先保留 trigger 命中的 `targetId/fireSourceId/canonicalTargetId/entityId/sourceAgentId/detectedBy`。
     - `build_commands` 只保留当前 trigger 相关火源、触发传感器、执行中 TaskGoal 涉及 executor actor、相关 command ack。
     - `observe_fire` 只保留触发火源和对应 UAV；没有 trigger 命中时保留少量 role fallback。
     - `assign_resources` 只保留触发火源、可用/相关灭火飞机和载荷，降低全量平台输出。
   - 输出 `scope` 摘要字段，便于日志回看知道裁剪依据。

2. **pending follow-up tick debounce**
   - coalescing 的 pending 不再在 active run 完成后无条件立即启动。
   - 每个 agent 增加最小 tick 间隔，只有 pending tick 相对 active tick 达到阈值时才续跑。
   - 阈值先取 `4` tick；最新日志中很多 follow-up 正好间隔 2 tick，`2` tick 对 request 数下降有限。
   - 不满足间隔时记录 `agent.run.pending_debounced`，保留可观测性。
   - 完全相同 `runKey` 仍保持 `agent.run.skipped`。

3. **输出/推理后续入口**
   - 本阶段继续观察 prompt 层输出约束效果。
   - 若六阶段后 reasoning 占比仍高于 85%，下一阶段再改 provider 参数或引入 deterministic no-op gate，避免本轮同时改变过多变量。

六阶段验收口径：

- `npm run build` 与相关单测通过。
- 单测覆盖 trigger scope 提取、world state 按 trigger/entity 裁剪、pending debounce、`agent.run.pending_debounced` audit。
- 新运行 `avgUserChars` 低于五阶段 `8,873`，目标低于 `7,000`。
- `Current World State` 平均字符数低于五阶段 `4,988`，目标低于 `3,500`。
- 新运行 request 数低于五阶段 `39`，或 `pending_started / coalesced` 比例明显下降。
- cache hit ratio 高于五阶段 `50.05%`，warm-only hit ratio 高于五阶段 `64.73%`。

### 11.6 2026-08-05 TaskGoal AgentLoop cache 七阶段优化

观测来源：

- 日志文件：`/tmp/runtime-agent.llm-debug.ndjson`
- 审计文件：`/tmp/runtime-agent.audit.ndjson`
- LLM 窗口：`2026-08-05T13:37:20.767Z` 到 `2026-08-05T13:41:25.035Z`，本地时间约 `2026-08-05 21:37:20-21:41:25`
- stage：以第六阶段运行后的唯一 traceId 下 `http_body` 统计 token
- recordSig/agentId：`task-goal-agent-loop`
- provider model：`deepseek-v4-flash`

六阶段后实测结果：

```text
request entries:             39
unique request traces:       39
successful LLM responses:    32
http_body_error timeout:      3
requests without terminal:    4

prompt tokens:          236,936
cached prompt tokens:   128,512
uncached prompt tokens: 108,424
completion tokens:       64,591
reasoning tokens:        59,885
cache hit ratio:          54.24%

warm-only calls:             28
warm-only prompt tokens: 206,856
warm-only cached tokens: 128,512
warm-only hit ratio:      62.13%

avg prompt tokens:        7,404
avg stable/system chars: 17,203
avg dynamic/user chars:   6,527
avg request body chars:  25,014

Current World State avg chars: 2,564
Recent Events avg chars:       1,660
Session Memory avg chars:      1,130

cacheKey count:              4
stablePrefixHash count:      4
dynamicPayloadHash count:   39
agent.run.coalesced audit: 175
agent.run.pending_started:  22
agent.run.pending_debounced:13
agent.run.skipped audit:     0
```

六阶段判断：

- trigger/entity 精准裁剪生效明显：`avgUserChars` 从 `8,873` 降到 `6,527`，`Current World State` 从约 `4,988` chars 降到 `2,564` chars，已达到六阶段目标。
- prompt miss tokens 从 `125,979` 降到 `108,424`，下降约 `13.9%`。
- request 数仍为 `39`，说明当前瓶颈已从单次 prompt 体积转向高频事件触发频率。
- coalescing/debounce 有效但不够：`pending_started=22`，`pending_debounced=13`，active run 结束后仍经常有同一语义 target update 足够跨过 4 tick 阈值并触发新 LLM。
- stable prefix 仍是 4 个 role hash，dynamic payload 每次变化；要继续提升总体 cache 命中和成本，需要减少不必要 request，而不是继续追求 dynamic hash 复用。
- reasoning/completion 仍为 `92.71%`，模型内部推理占比仍高。若 request 数下降，timeout 和 reasoning 总量会同步下降。

七阶段开发目标：

1. **事件级 semantic no-op gate**
   - 仅对 `event/world_event` trigger 启用，不影响 `global_goal/task_goal_failed/task_goal_blocked/approval_returned/executor_catalog_changed`。
   - 构建稳定语义键：`agentId + subscriptionId + semanticKeys/dedupeKey/eventTypes/entityIds`。
   - 每个 agent/语义键记录最近一次已启动 AgentLoop 的 tick、graph revision、runKey。
   - 如果新 trigger 的语义键相同、距离最近启动小于 `8` tick、且 TaskGoal graph revision 未变化，则不启动/coalesce LLM，记录 `agent.run.semantic_deduped`。
   - 如果 graph revision 已变化，允许新 trigger 进入后续流程，避免丢失已产生的 TaskGoal/执行状态变化。

2. **active in-flight 前置去重**
   - 同 agent active run 存在时，先执行 semantic no-op gate。
   - 命中 semantic cooldown 时直接 `agent.run.semantic_deduped`，不写 pending，不产生 `pending_started`。
   - 未命中时保留六阶段 latest-wins coalescing 和 pending debounce。

3. **可观测性**
   - `agent.run.semantic_deduped` 写入 `SessionJournal` 和 runtime audit。
   - audit 至少包含 `agentId/tickId/reason/semanticKey/referenceRunKey/referenceTickId/minTickInterval/graphRevision/skippedRunKey`。
   - 后续日志能直接区分：
     - `coalesced`：有价值的新语义，被合并等待。
     - `pending_debounced`：pending 距离 active tick 太近。
     - `semantic_deduped`：语义重复且 graph 未变，无需再次调用 LLM。

七阶段验收口径：

- `npm run build` 与相关单测通过。
- 单测覆盖 active in-flight 前置 semantic dedupe、active 完成后的 semantic cooldown dedupe、graph revision 变化时不 dedupe。
- 新运行 request 数低于六阶段 `39`，目标低于 `30`。
- `agent.run.semantic_deduped` 可通过 audit 查询，且 `pending_started / coalesced` 比例低于六阶段 `22 / 175`。
- cache hit ratio 高于六阶段 `54.24%`；即使 warm-only hit 不升，总 miss tokens 也应低于六阶段 `108,424`。
- timeout 数低于六阶段 `3`。

### 11.7 2026-08-05 TaskGoal AgentLoop cache 八阶段优化

观测来源：

- 日志文件：`/tmp/runtime-agent.llm-debug.ndjson`
- 审计文件：`/tmp/runtime-agent.audit.ndjson`
- LLM 窗口：`2026-08-05T14:51:45.899Z` 到 `2026-08-05T14:55:53.943Z`，本地时间约 `2026-08-05 22:51:45-22:55:53`
- stage：以唯一 traceId 下 `request_full/http_body/http_body_error` 统计请求与 token
- recordSig/agentId：`task-goal-agent-loop`
- provider model：`deepseek-v4-flash`

七阶段后实测结果：

```text
request entries:             40
unique request traces:       40
successful LLM responses:    35
http_body_error timeout:      1
requests without terminal:    4

prompt tokens:          261,851
cached prompt tokens:   144,384
uncached prompt tokens: 117,467
completion tokens:       80,595
reasoning tokens:        74,096
cache hit ratio:          55.14%

avg prompt tokens:        7,481
avg stable/system chars: 17,175
avg dynamic/user chars:   6,783
avg request body chars:  25,260

Current World State avg chars: 2,718
Recent Events avg chars:       1,700
Session Memory avg chars:      1,146

cacheKey count:              4
stablePrefixHash count:      4
dynamicPayloadHash count:   40
agent.run.coalesced audit: 139
agent.run.pending_started:  18
agent.run.pending_debounced:10
agent.run.semantic_deduped:40
agent.run.skipped audit:     0
```

七阶段判断：

- `agent.run.semantic_deduped=40` 证明 semantic no-op gate 已经生效，其中 `semantic_in_flight_cooldown=27`、`semantic_cooldown=13`。
- `coalesced` 从六阶段 `175` 降到 `139`，`pending_started` 从 `22` 降到 `18`，timeout 从 `3` 降到 `1`，方向正确。
- request 数从 `39` 增加到 `40`，未达到七阶段目标；成本瓶颈仍是 active run 期间的 pending replacement，最终仍产生 follow-up LLM。
- 剩余 `coalesced` 大头仍是同语义 target update：
  - `target_updated:233169447719174210:233169447719174205`：`66`
  - `target_updated:233169447719174208:233169447719174202`：`23`
- 当前实现只记录最近一次已启动 AgentLoop 的 semantic key；若 active run 期间已经存在同 semantic pending，后续同语义 trigger 仍会反复替换 pending 并增加 `coalescedCount`。
- reasoning/completion 仍为 `91.94%`，但本阶段不同时调整 provider 参数，避免与请求调度优化混在同一实验变量中。

八阶段开发目标：

1. **pending semantic no-op gate**
   - 仅对 `event/world_event` trigger 启用，沿用七阶段 `semanticTriggerKey`。
   - active run 存在时，除了最近已启动 run 外，还记录当前 pending run 的 semantic key、tick、graph revision、runKey。
   - 如果新 trigger 与当前 pending semantic key 相同、距离当前 pending 小于 `8` tick、且 TaskGoal graph revision 未变化，则不再替换 pending，直接记录 `agent.run.semantic_deduped`。
   - 该场景的 reason 使用 `semantic_pending_cooldown`，用于和七阶段的 `semantic_in_flight_cooldown/semantic_cooldown` 区分。

2. **pending 索引生命周期**
   - 创建或替换 pending 时写入 `pendingSemanticRunByKey`。
   - pending 被新 semantic key 替换时，删除旧 pending semantic key。
   - pending 被启动、debounce 或 agent 完成清空时，删除对应 pending semantic key。
   - graph revision 变化时不做 pending semantic dedupe，允许新 trigger 进入 coalescing，避免丢失 TaskGoal 状态变化。
   - 当前 pending semantic key 相同但距离已达到 `8` tick 时，允许刷新 pending context，避免长时间 active run 下 pending 过旧。

3. **可观测性**
   - 复用 `agent.run.semantic_deduped`，增加 `referenceSource` 字段：
     - `started`：命中最近已启动 run 的 semantic cooldown。
     - `pending`：命中当前 pending run 的 semantic cooldown。
   - audit 至少能查询 `reason/referenceSource/referenceRunKey/referenceTickId/semanticKey/skippedRunKey/activeRunKey`。
   - 后续日志能够明确区分：
     - pending 首次进入：`agent.run.coalesced`
     - pending 太近被丢弃：`agent.run.pending_debounced`
     - pending 同语义重复替换被丢弃：`agent.run.semantic_deduped` + `referenceSource=pending`

八阶段验收口径：

- `npm run build` 与相关单测通过。
- 单测覆盖 pending semantic dedupe、不影响不同 semantic key 替换 pending、graph revision 变化时允许替换 pending。
- 新运行 request 数低于七阶段 `40`，目标低于 `30`。
- `agent.run.semantic_deduped` 中出现 `reason=semantic_pending_cooldown` 或 `referenceSource=pending`。
- `agent.run.coalesced` 低于七阶段 `139`，目标低于 `90`。
- `agent.run.pending_started` 低于七阶段 `18`，目标低于 `12`。
- cache hit ratio 高于七阶段 `55.14%`；总 miss tokens 低于七阶段 `117,467`。
- timeout 数不高于七阶段 `1`。

### 11.8 2026-08-06 TaskGoal AgentLoop cache 九阶段优化

观测来源：

- 日志文件：`/tmp/runtime-agent.llm-debug.ndjson`
- 审计文件：`/tmp/runtime-agent.audit.ndjson`
- LLM 窗口：`2026-08-05T17:06:17.873Z` 到 `2026-08-05T17:10:40.000Z`，本地时间约 `2026-08-06 01:06:17-01:10:40`
- stage：以 `request_full/response_full/http_body_error` 统计请求、usage 与 timeout
- recordSig/agentId：`task-goal-agent-loop`
- provider model：`deepseek-v4-flash`

八阶段后实测结果：

```text
request_full:                    35
successful usage responses:      27
http_body_error timeout:          5
requests without usage/error:     3

prompt tokens:              201,304
cached prompt tokens:       117,888
uncached prompt tokens:      83,416
cache hit ratio:              58.56%

warm-only calls:                 21
warm-only cache hit ratio:    73.78%
role max cached estimate:     74.39%
best seen dynamic estimate:   76.78%

avg prompt tokens:            7,456
avg stable/system chars:     17,812
avg dynamic/user chars:       5,753

Current World State avg chars: 2,431
Recent Events avg chars:       1,517
Session Memory avg chars:        869

cacheKey count:                  4
stablePrefixHash count:          4
dynamicPayloadHash count:       35

agent.run.coalesced audit:      86
agent.run.pending_started:      13
agent.run.pending_debounced:    11
agent.run.semantic_deduped:     98
```

九阶段判断：

- cache 已生效：27 个成功响应均有非零 cached tokens。
- cache hit ratio 从前一轮约 `63.39%` 降到 `58.56%`，主要原因是第八阶段后调整了 agent markdown，导致 4 个 stable prefix hash/cache key 全部换新；这是 prompt 变更后的预热成本，不代表 cache 失效。
- 当前平台在不继续压动态区的情况下，稳定上限约 `74%-77%`。要稳定超过 `80%`，必须继续减少 `Current World State/Recent Events/Session Memory` 动态 payload。
- TaskGoal 生成质量已明显改善：non-empty patches 从前一轮 `7/34` 提升到 `13/27`，`air-resource-coordinator` 从 `0/10` 提升到 `3/3`。
- 仍存在 TODO/TaskGoal 应用不稳定风险：部分 `air-resource-coordinator` 输出的 `executorId` 把 Available Executors 展示行的说明文本一并带入，例如在真实 executor id 后追加 `: action=...; instance=...; description=...`。该值满足字符串 schema，但不在 executor catalog 中，后续校验或调度会失败。
- `build_commands` 仍为 `0/10` non-empty patches，原因是投弹释放前置条件仍未满足；这不属于 cache 命中问题，但会放大 reasoning token 和空 patch 成本。
- reasoning tokens 占 completion tokens `90.29%`，说明空 patch 和前置条件判断仍在消耗大量推理预算。

九阶段开发目标：

1. **先约束 prompt/agent markdown 的 executorId 输出**
   - Available Executors 行格式为 `- <executorId>: action=...; instance=...; description=...`。
   - TaskGoalPatch 中的 `executorId` 必须逐字复制 `<executorId>` 本体。
   - 禁止把 `: action=...`、`; instance=...`、`; description=...` 或 `[risk: ...]` 写入 `executorId`。
   - 当无法确定精确 catalog id 时，返回空 `patches`，不要用展示文本或 generic executor 兜底。

2. **代码侧增加 catalog executorId 归一化防线**
   - AgentLoopRunner 在 schema parse 成功后、写入 record/output 前，对 `create.executorId` 和 `update.changes.executorId` 做 catalog 前缀归一化。
   - 仅当 LLM 输出以某个可用 executorId 开头，且后缀是展示字段分隔符时才归一化。
   - 归一化必须选最长 executorId 前缀，避免 runtime-action ID 内部冒号导致误截断。
   - 不对未知 executorId 做猜测映射；无法安全归一化时继续交给现有 validator 报 `executor_not_found`。

3. **持续观测口径**
   - 每轮运行后记录 `request_full/success/timeout/without terminal`。
   - 记录 `prompt/cached/miss/hit ratio`，同时记录 warm-only hit ratio，避免 prompt 刚变更时误判。
   - 记录 `stablePrefixHash/cacheKey/dynamicPayloadHash` 数量。
   - 记录 non-empty patches、空 patch、按角色 patch 分布。
   - 记录 malformed executorId 的数量，目标为 0。

九阶段验收口径：

- 文档先落地，再进行代码开发。
- 单测覆盖 schema-valid 但带展示后缀的 `executorId` 能归一化为 catalog 中的精确 executorId。
- 单测覆盖 unknown executorId 不被猜测修正。
- `npm test -- tests/agents/agent-loop-runner.test.ts` 通过。
- `npm run build` 通过。
- `./LaViCDeploy/scripts/dev/finish-check.sh --scope changed` 通过。
- 下一轮真实运行中 malformed executorId 数量为 0。
- 在不继续改 md 的前提下，warm-only cache hit ratio 目标维持或高于 `73.78%`，总 hit ratio 随缓存预热回升到 `70%+`。

### 11.9 2026-08-06 TaskGoal AgentLoop cache 十阶段优化

观测来源：

- 日志文件：`/tmp/runtime-agent.llm-debug.ndjson`
- 审计文件：`/tmp/runtime-agent.audit.ndjson`
- LLM 窗口：`2026-08-06T05:23:35.348Z` 到 `2026-08-06T05:28:18.310Z`，本地时间约 `2026-08-06 13:23:35-13:28:18`
- stage：以 `request_full/http_body/http_body_error` 统计请求、usage 与 timeout；成功响应以 `http_body` 去重，避免 `response_full` 双写
- recordSig/agentId：`task-goal-agent-loop`
- provider model：`deepseek-v4-flash`

九阶段后实测结果：

```text
request_full:                    36
successful usage responses:      29
http_body_error timeout:          3
requests without terminal:        4

prompt tokens:              212,160
cached prompt tokens:       134,912
uncached prompt tokens:      77,248
cache hit ratio:              63.59%

warm-only calls:                 25
warm-only cache hit ratio:    72.45%

avg prompt tokens:            7,316
avg stable/system chars:     18,021
avg dynamic/user chars:       5,315
avg request body chars:      24,455

Current TaskGoals avg chars:   316
Current World State avg chars:1,888
Recent Events avg chars:     1,227
Session Memory avg chars:    1,125

cacheKey count:                  4
stablePrefixHash count:          4
dynamicPayloadHash count:       36

agent.run.coalesced audit:      95
agent.run.pending_started:      17
agent.run.pending_debounced:     8
agent.run.semantic_deduped:    101

non-empty patches:              16
empty patches:                  13
malformed executorId:            0
```

十阶段判断：

- 九阶段 executorId 修复有效：LLM response 原文中 malformed executorId 从 `2` 降为 `0`，`air-resource-coordinator` 变为 `7/7` non-empty patches。
- cache 总命中从 `58.56%` 回升到 `63.59%`，miss tokens 从 `83,416` 降到 `77,248`，方向正确。
- warm-only hit 从 `73.78%` 小降到 `72.45%`，原因是九阶段修改了 Output Contract，4 个 role 的 stable prefix hash 全部换新；该现象属于 prompt 变更后的再次预热，不作为本轮失败判断。
- 本轮不应继续修改 stable prompt、agent markdown 或 Output Contract，避免再次重置 cache。
- 动态区中的 `Current World State/Recent Events` 已因 compact JSON 下降，但 `Session Memory` 从 `831` chars 升至 `1,125` chars；其中 `activeTodos.executorId` 是重复且很长的 runtime-action ID。
- `Current TaskGoals` 平均 `316` chars，绝对值不大，但自由文本包含 owner/group/objective 装饰语，仍可改为结构化短 JSON，减少模型解析负担。
- request 数没有下降：`request_full` 从 `35` 到 `36`，`pending_started` 从 `13` 到 `17`。本阶段先压单次动态 payload，不同时调整调度阈值，避免变量混杂。
- timeout 从 `5` 降到 `3`，但仍集中在 `uav-fire-scene-observer` 和 `fire-suppression-planner`；下一阶段再处理终止收口和 provider timeout。

十阶段开发目标：

1. **Current TaskGoals 动态短 JSON**
   - 将 `# Current TaskGoals` 从多行自由文本改成 compact JSON array。
   - 每个 TaskGoal 只保留决策必需字段：
     - `id`
     - `state`
     - `owner`
     - `group`
     - `objective`
     - `priority`
     - `updatedAtTick`
     - `executor`
     - `dependsOn`
   - `executor` 对 runtime action 使用短结构 `{instanceId, action}`；generic executor 保留原 `executorId`。
   - 不改变 `visibleTaskGoals` 的排序、过滤和数量上限。

2. **Session Memory 去重压缩**
   - 对 JSON session memory 做二次压缩；无法解析时保留原文，保证兼容。
   - `recentEvents` 不再重复携带最近 5 条完整 id/type 列表，改为：
     - `recentEventCount`
     - `lastEvent`
   - `activeTodos` 不再携带 `todoId` 和完整 runtime-action executorId，改为：
     - `goalId`
     - `state`
     - `executor` 短结构
   - 保留 `tickId/simTime`。

3. **不触碰 stable prefix**
   - 本阶段不修改 `# Output` 契约、不改 agent markdown、不改 Available Executors。
   - 预期下一轮 stable prefix hash 不因十阶段变化再变化；如果 hash 变化，应检查是否误改 stable 区。

十阶段验收口径：

- 文档先落地，再进行代码开发。
- 单测覆盖 Current TaskGoals 输出为 compact JSON，且包含 executor 短结构。
- 单测覆盖 Session Memory JSON 压缩、非 JSON session memory 原样保留。
- `npm test -- tests/agents/agent-loop-runner.test.ts` 通过。
- `npm run build` 通过。
- `./LaViCDeploy/scripts/dev/finish-check.sh --scope changed` 通过。
- 下一轮真实运行中：
  - `malformed executorId = 0`
  - `avgUserChars < 5,315`
  - `Session Memory avg chars < 800`
  - `Current TaskGoals avg chars <= 316`
  - 总 cache hit 预热后继续向 `70%+` 回升

### 11.10 2026-08-06 TaskGoal AgentLoop cache 十一阶段优化

观测来源：

- 日志文件：`/tmp/runtime-agent.llm-debug.ndjson`
- 审计文件：`/tmp/runtime-agent.audit.ndjson`
- LLM 窗口：`2026-08-06T06:05:10.934Z` 到 `2026-08-06T06:08:17.452Z`，本地时间约 `2026-08-06 14:05:10-14:08:17`
- stage：以 `request_full/http_body/http_body_error` 统计请求、usage 与 timeout；成功响应以 `http_body` 去重
- recordSig/agentId：`task-goal-agent-loop`
- provider model：`deepseek-v4-flash`

十阶段后实测结果：

```text
request_full:                    22
successful usage responses:      14
http_body_error timeout:          4
requests without terminal:        4

prompt tokens:              101,889
cached prompt tokens:        46,080
uncached prompt tokens:      55,809
cache hit ratio:              45.23%

warm-only calls:                  8
warm-only cache hit ratio:    74.39%

avg prompt tokens:            7,278
avg stable/system chars:     17,931
avg dynamic/user chars:       5,247
avg request body chars:      24,348

Current TaskGoals avg chars:   592
Current World State avg chars:1,821
Recent Events avg chars:     1,602
Session Memory avg chars:      467

cacheKey count:                  4
stablePrefixHash count:          4
dynamicPayloadHash count:       22

agent.run.coalesced audit:      93
agent.run.pending_started:      16
agent.run.pending_debounced:     1
agent.run.semantic_deduped:     57

non-empty patches:              10
empty patches:                   4
malformed executorId:            0
```

十一阶段判断：

- 十阶段动态压缩有效：`Session Memory` 从 `1,125` chars 降到 `467` chars，`avgUserChars` 从 `5,315` 降到 `5,247`。
- `Current TaskGoals` 从 `316` chars 升到 `592` chars，原因是结构化 JSON 增加了 executor 短结构和 revision 等字段；总体动态区仍略降。
- warm-only cache hit 达到 `74.39%`，说明平台 cache 本身仍可命中。
- 总 cache hit 降到 `45.23%`，根因不是动态区，而是 stable prefix 变更。
- 已确认 4 个 role 的 `Available Executors` 集合完全相同，均为 `62` 个 executor；但集合顺序在两次运行间不同，导致 4 个 role 的 `stablePrefixHash/cacheKey` 全部换新。
- 该问题不能通过多跑自然恢复：只要 executor catalog 每轮以不同顺序进入 prompt，stable hash 就会持续抖动。
- 不应增加人工维护的 executor 序号字段；序号本身会成为新的 cache 抖动来源。

十一阶段开发目标：

1. **Available Executors deterministic sort**
   - 在 AgentLoopRunner 渲染 `# Available Executors` 前，对 `availableExecutors` 做 canonical sort。
   - 不改 executor schema，不新增 `order/index/displayOrder` 字段。
   - 不改 Available Executors 行格式，不改 Output Contract，不改 agent markdown。

2. **排序规则**
   - 已知 generic executor 固定排前：
     - `flight-profile-executor`
     - `target-binding-executor`
     - `action-dispatcher`
     - `todo-executor`
   - 未知 non-runtime executor 排在已知 generic 之后、runtime-action 之前，按 `executorId` 排序。
   - runtime-action executor 按稳定字段排序：
     - `instanceSelector.instanceId`，缺失时从 `runtime-action:<instanceId>:` 解析
     - `engineAction`
     - `executorId`
   - 所有字符串比较使用代码内固定的字典序比较，不依赖 locale。

3. **可观测性**
   - 同一 executor 集合无论输入顺序如何，渲染出的 `# Available Executors` 文本必须完全一致。
   - 下一轮真实运行中，如果 executor 集合未变，4 个 role 的 stable hash 不应再因为 executor 顺序变化而换新。

十一阶段验收口径：

- 文档先落地，再进行代码开发。
- 单测覆盖同一 executor 集合不同输入顺序时，AgentLoopRunner 输出的 `# Available Executors` section 完全一致。
- 单测覆盖 generic executor 固定排在 runtime-action 前。
- 单测覆盖 runtime-action 按 `instanceId/engineAction/executorId` 排序。
- `npm test -- tests/agents/agent-loop-runner.test.ts` 通过。
- `npm run build` 通过。
- `./LaViCDeploy/scripts/dev/finish-check.sh --scope changed` 通过。
- 下一轮真实运行中：
  - executor 集合不变时，stable hash 不应再因顺序抖动换新
  - warm-only hit 维持 `74%+`
  - 总 cache hit 在预热后回升到 `70%+`
  - `malformed executorId = 0`

### 11.11 2026-08-06 TaskGoal AgentLoop cache 十二阶段优化

观测来源：

- 日志文件：`/tmp/runtime-agent.llm-debug.ndjson`
- 审计文件：`/tmp/runtime-agent.audit.ndjson`
- LLM 窗口：`2026-08-06T06:39:44.760Z` 到 `2026-08-06T06:43:16.914Z`，本地时间约 `2026-08-06 14:39:44-14:43:16`
- stage：以 `request_full/http_body/http_body_error/response_full` 统计请求、usage、patch 与未闭合请求
- recordSig/agentId：`task-goal-agent-loop`
- provider model：`deepseek-v4-flash`

十一阶段后实测结果：

```text
request_full:                    35
successful usage responses:      31
http_body_error timeout:          0
requests without terminal:        4

prompt tokens:              221,771
cached prompt tokens:       127,232
uncached prompt tokens:      94,539
cache hit ratio:              57.37%

warm rows with cached > 1000:     23
warm cache hit ratio:         75.46%

avg prompt tokens:            7,154
avg stable/system chars:     17,899
avg dynamic/user chars:       5,188
avg request body chars:      24,260

Current TaskGoals avg chars:   737
Current World State avg chars:1,862
Recent Events avg chars:     1,403
Session Memory avg chars:      415

cacheKey count:                  4
stablePrefixHash count:          4
dynamicPayloadHash count:       35
executor order signatures:       1
executor set signatures:         1
executor count:                 62

agent.run.coalesced audit:     104
agent.run.pending_started:      15
agent.run.pending_debounced:    13
agent.run.semantic_deduped:     75

parseable responses:            31
non-empty patches:              17
empty patches:                  14
display-suffix malformed executorId: 0
catalog exact executorId misses:     1
```

十二阶段判断：

- 十一阶段 deterministic sort 已生效：同一运行窗口内 `executorOrderSigs=1`、`executorSetSigs=1`，每个 role 只有一个 stable hash/cache key。
- 与十一阶段前一轮相比，stable hash 全部换新一次，这是排序规则落地后的预期冷启动。
- 整体 hit ratio 为 `57.37%`，但过滤首轮冷写入后，成熟 warm 段达到 `75.46%`。说明 cache 能命中，主要损耗来自同一 `cacheKey/stablePrefixHash` 首次写入完成前已有后续请求发出。
- 当前 agent-level in-flight 只能限制同 agent 同时运行；无法阻止 provider 层同一 `cacheKey` 的冷写入并发。
- 输出侧仍有一个严格 catalog miss：`air-resource-coordinator` 生成了 `runtime-action:233169447719174196`，缺少完整 runtime-action executorId 后缀。该值没有携带 `: action=` display suffix，因此九阶段的 display-suffix 归一化无法覆盖。
- reasoning/completion 仍高达 `91.99%`，但本阶段先不同时调整 provider reasoning 参数，避免 cache 调度和输出行为两个变量混杂。

十二阶段开发目标：

1. **cacheKey 首次 warm barrier**
   - 在 `LlmGateway.runPromptEnvelope` 中以 `envelope.cacheKey` 作为 key。
   - 同一进程内，某个 `cacheKey` 第一次成功完成前，只允许一个请求实际进入 provider fetch。
   - 同一 `cacheKey` 的后续请求等待首个请求完成；首个请求成功后将该 `cacheKey` 标记为 warmed，后续请求不再串行化。
   - 首个请求失败时不标记 warmed，下一次请求重新作为 warmup 请求。
   - 该 barrier 不改变 prompt 文本、cacheKey、stablePrefixHash，也不改变 AgentOrchestrator 的 semantic/coalescing 语义。
   - LLM debug 增加可观测 stage：
     - `cache_warm_wait_started`
     - `cache_warm_wait_completed`

2. **短 runtime executorId 归一化**
   - AgentLoopRunner 在 schema parse 后继续归一化 `create.executorId` 与 `update.changes.executorId`。
   - 若输出为 `runtime-action:<instanceId>`：
     - 如果 catalog 中该 instance 只有一个 runtime-action executor，归一化为该完整 executorId。
     - 如果 `executorParams.action` 能唯一匹配该 instance 下的 `engineAction`，归一化为对应完整 executorId。
     - 如果无 action 且多候选，或 action 匹配多候选/无候选，则保持原值，让 validator 暴露 `executor_not_found`，不做猜测。
   - 保留已有 display-suffix 归一化逻辑，仍优先处理 `: action=...; instance=...` 这类复制错误。

十二阶段验收口径：

- 文档先落地，再进行代码开发。
- 单测覆盖同 `cacheKey` 并发请求时，第二个请求等待第一个请求成功后才进入 HTTP server。
- 单测覆盖第一个请求成功后，同 `cacheKey` 后续请求不再被 barrier 串行化。
- 单测覆盖短 `runtime-action:<instanceId>` 在 action 唯一时归一化为完整 catalog executorId。
- 单测覆盖短 `runtime-action:<instanceId>` 在多候选且无 action 时保持原值。
- `npm test -- tests/llm/gateway.test.ts tests/agents/agent-loop-runner.test.ts` 通过。
- `npm run build` 通过。
- `./LaViCDeploy/scripts/dev/finish-check.sh --scope changed` 通过。
- 下一轮真实运行中：
  - stable hash 不再因为 executor 顺序变化换新。
  - 首轮同 `cacheKey` 的 `cached=256` 冷写入响应数量下降，目标从本轮 `8` 降到 `<=4`。
  - warm hit 维持 `75%+`。
  - `catalog exact executorId misses = 0`。

### 11.12 2026-08-06 TaskGoal AgentLoop cache 十三阶段优化

观测来源：

- 日志文件：`/tmp/runtime-agent.llm-debug.ndjson`
- 审计文件：`/tmp/runtime-agent.audit.ndjson`
- LLM 窗口：`2026-08-06T07:08:53.146Z` 到 `2026-08-06T07:19:50.014Z`，本地时间约 `2026-08-06 15:08:53-15:19:50`
- stage：以 `request_full/http_body/http_body_error/response_full` 统计请求、usage、patch 与未闭合请求
- recordSig/agentId：`task-goal-agent-loop`
- provider model：`deepseek-v4-flash`

十二阶段后实测结果：

```text
request_full:                   100
successful usage responses:      90
http_body_error timeout:          7
requests without terminal:        3

prompt tokens:              674,758
cached prompt tokens:       496,128
uncached prompt tokens:     178,630
cache hit ratio:              73.53%

cached <= 1000 cold rows:         0
zero cached rows:                 0

avg prompt tokens:            7,497
avg stable/system chars:     17,952
avg dynamic/user chars:       6,079
avg request body chars:      25,304

Current World State avg chars:2,225
Recent Events avg chars:     1,331
Session Memory avg chars:      629

cacheKey count:                  4
stablePrefixHash count:          4
dynamicPayloadHash count:      100
executor order signatures:       1
executor set signatures:         1
executor count:                 62

agent.run.coalesced audit:     212
agent.run.pending_started:      41
agent.run.pending_debounced:    29
agent.run.semantic_deduped:    334

parseable responses:            90
patches:                        48
patches with executorId:        43
display-suffix executorId:       0
short runtime executorId:        0
catalog exact executorId misses: 0
```

十三阶段判断：

- 十二阶段 cold cache barrier 目标已达成：成功响应中 `cached <= 1000` 的冷响应为 `0`，相比上一轮 `8` 明显下降。
- stable prefix 已稳定：4 个 role 对应 4 个 stable hash/cache key，同一运行窗口 executor order/set signature 均为 `1`。
- executor 输出已稳定：display-suffix、短 `runtime-action:<instanceId>`、catalog miss 均为 `0`。
- 当前命中率停在 `73.53%` 的主要原因是 dynamic payload 每次都变，平均仍贡献约 `1,985` miss tokens。
- 动态区最大来源是 `Current World State/Recent Events/Session Memory`。继续提升命中率需要减少这些动态段 token，而不是继续追求 dynamic hash 复用。
- 本轮仍有 `7` 个 60s `http_body_error` 和 `3` 个无终态请求。失败请求输入长度与成功请求接近，暂不把 timeout 归因于单个超大 prompt；十三阶段先通过动态段压缩降低请求成本和推理时长，再在后续阶段单独评估并发/超时策略。

十三阶段开发目标：

1. **AgentLoop prompt 动态段二次压缩**
   - 保持 event-router、context scoping 和 TaskGoal runtime 内部语义不变。
   - 在 `AgentLoopRunner` 渲染 prompt 时，对已经筛选过的 `worldStateSummary/recentEvents` 做 prompt-only compact。
   - 不改变 `stablePrefixHash/cacheKey` 的组成，不改 Available Executors 和 Output Contract。

2. **Current World State 字段裁剪**
   - 保留：`recordSig/simTime/health/viewRole/counts/scope`。
   - `platforms` 只保留 TaskGoal 决策必要字段：
     - `id/agentId/label/status/position/entitySignature/agentKeyword/payloadType/fireBombsRemaining/runtimeActionCount/sensingInfoCount/sensing`
   - `targets/tracks` 只保留目标识别、来源、状态和位置字段。
   - `resourceState/commandAcks` 只保留资源绑定、状态、目标和任务引用字段。
   - 坐标、距离、置信度等数值做固定精度压缩，减少高精度浮点抖动。

3. **Recent Events 摘要瘦身**
   - 对已聚合事件继续移除重复长字段：
     - 删除 `recentEventIds`。
     - 删除与 `type/sourceAgentId/targetId/fireSourceId` 重复的信息，如可推导的 `eventType/entityId/sensorId/sourceSubsystem`。
   - 保留持续观测判定所需字段：
     - `type/count/firstTickId/lastTickId/firstSimTime/lastSimTime/sourceAgentId/detectedBy/targetId/fireSourceId/canonicalTargetId/semanticId/latestLocation/latestSensorLocation/latestDistance/confidence/status/commandId`。

4. **Session Memory 轻量化**
   - 继续保留 `tickId/simTime/recentEventCount/lastEvent/activeTodos`。
   - 对 `activeTodos` 增加上限和 compact executor ref，避免长 runtime executorId 重新进入 dynamic payload。
   - 非 JSON session memory 保持原样，避免破坏人工记忆输入。

十三阶段验收口径：

- 文档先落地，再进行代码开发。
- 单测覆盖：
  - World State prompt compact 删除 displayName/source plugin/redundant aliases 等非必要字段。
  - Recent Events prompt compact 删除 `recentEventIds`，但保留稳定观测所需 `count/lastTickId/latestLocation/detectedBy/fireSourceId`。
  - 高精度坐标/距离被压缩为固定精度。
  - 非 JSON Session Memory 仍原样保留。
- `npm test -- tests/agents/agent-loop-runner.test.ts` 通过。
- `npm run build` 通过。
- `./LaViCDeploy/scripts/dev/finish-check.sh --scope changed` 通过。
- 下一轮真实运行中：
  - `cache hit ratio >= 80%` 作为短期目标。
  - `avg dynamic/user chars < 5,000`。
  - `Current World State avg chars < 1,700`。
  - `Recent Events avg chars < 900`。
  - `Session Memory avg chars < 600`。
  - `cached <= 1000 cold rows = 0`。
  - `catalog exact executorId misses = 0`。
  - `http_body_error timeout <= 2` 作为观察目标；若仍高于目标，下一阶段再单独做 provider 并发/超时调度优化。

### 11.13 2026-08-06 TaskGoal AgentLoop cache 十四阶段优化

观测来源：

- 日志文件：`/tmp/runtime-agent.llm-debug.ndjson`
- 审计文件：`/tmp/runtime-agent.audit.ndjson`
- LLM 窗口：`2026-08-06T07:54:22.813Z` 到 `2026-08-06T07:58:39.233Z`，本地时间约 `2026-08-06 15:54:22-15:58:39`
- stage：以 `request_full/http_body/http_body_error/response_full` 统计请求、usage、patch 与未闭合请求
- recordSig/agentId：`task-goal-agent-loop`
- provider model：`deepseek-v4-flash`

十三阶段后实测结果：

```text
request_full:                    43
successful usage responses:      38
http_body_error timeout:          2
requests without terminal:        3

prompt tokens:              260,580
cached prompt tokens:       208,256
uncached prompt tokens:      52,324
cache hit ratio:              79.92%

cached <= 1000 cold rows:         0
zero cached rows:                 0

avg prompt tokens:            6,857
avg uncached tokens:          1,377
avg stable/system chars:     17,911
avg dynamic/user chars:       4,438
avg request body chars:      23,489

Current World State avg chars:1,878
Recent Events avg chars:       469
Session Memory avg chars:      478

cacheKey count:                  4
stablePrefixHash count:          4
dynamicPayloadHash count:       43

agent.run.coalesced audit:      84
agent.run.pending_started:      17
agent.run.pending_debounced:    12
agent.run.semantic_deduped:    100

parseable responses:            38
patches:                        18
display-suffix executorId:       0
short runtime executorId:        0
catalog exact executorId misses: 0

phase13 deleted field hits:
recentEventIds:                  0
sensorCorePlugin:                0
displayName:                     0
targetAliases:                   0
sourceSubsystem:                 0
sensorId:                        0
```

十四阶段判断：

- 十三阶段已经生效：`avg dynamic/user chars` 从 `6,079` 降到 `4,438`，`Recent Events` 从 `1,331` 降到 `469`，cache hit 从 `73.53%` 升到 `79.92%`。
- 当前距离 `80%` 只差 `0.08%`，但 `Current World State avg chars=1,878` 未达到十三阶段 `<1,700` 目标，是新的主要瓶颈。
- `Recent Events` 和 `Session Memory` 已达标，本阶段不继续大改二者，避免牺牲持续观测判定所需上下文。
- `entityId` 字符串仍在每条 dynamic payload 中出现，主要来源是 `scope.entityIds/triggerEntityIds` 字段名与 world state 内重复 id。可以通过 scope 短字段和同值去重降低 token。
- 最新 timeout 已从 `7` 降到 `2`，满足十三阶段观察目标。本阶段仍不改 provider 并发策略，继续观察动态压缩后是否稳定。

十四阶段开发目标：

1. **Scope 字段短名化**
   - prompt-only compact 中把：
     - `scope.entityIds` 改为 `scope.ids`
     - `scope.triggerEntityIds` 改为 `scope.triggerIds`
     - `scope.taskGoalIds` 改为 `scope.goalIds`
   - 只影响 AgentLoop prompt，不改变 event-router、audit、runtime state。

2. **World State 同值字段去重**
   - 平台记录中若 `agentId === id`，省略 `agentId`。
   - 目标记录中若 `targetId === id`，省略 `targetId`。
   - 若 `canonicalTargetId/semanticId === fireSourceId`，省略重复字段。
   - 保留不同值字段，避免丢失跨系统 id 映射。

3. **Role-aware platform compact**
   - 根据 `worldStateSummary.viewRole` 选择平台字段。
   - `observe_fire/plan_suppression`：
     - 保留 `id/kind/status/position/sensing`。
     - 省略 `label/entitySignature/agentKeyword/runtimeActionCount/sensingInfoCount`。
   - `assign_resources/build_commands/review_dispatch`：
     - 保留 `id/kind/status/position/payloadType/fireBombsRemaining`。
     - 省略观测 sensing、label 和可推导字段。
   - `kind` 从 `label/entitySignature/agentKeyword/payloadType` 推导为短值：
     - `uav`
     - `fire_source`
     - `airtanker`
     - `munition`
     - `platform`

4. **Recent Events 小幅同值去重**
   - 保持十三阶段字段集合基本不变。
   - 仅当 `canonicalTargetId/semanticId === fireSourceId` 时省略重复字段。
   - 不删除 `detectedBy/sourceAgentId/targetId/fireSourceId/count/lastTickId/latestLocation`，保证持续观测链路可解释。

十四阶段验收口径：

- 文档先落地，再进行代码开发。
- 单测覆盖：
  - scope 输出为 `ids/triggerIds/goalIds`，不再出现 `entityIds/triggerEntityIds/taskGoalIds`。
  - `observe_fire` world state 平台输出包含 `kind`，删除 label/entitySignature/agentKeyword/runtimeActionCount/sensingInfoCount。
  - 平台 `agentId === id` 时去重，`agentId !== id` 时保留。
  - 目标 `targetId/canonicalTargetId/semanticId` 与已有 id/fireSourceId 重复时去重，差异值保留。
  - Recent Events 的重复 canonical/semantic id 去重，但持续观测关键字段仍保留。
- `npm test -- tests/agents/agent-loop-runner.test.ts` 通过。
- `npm test -- tests/llm/gateway.test.ts tests/agents/agent-loop-runner.test.ts` 通过。
- `npm run build` 通过。
- `./LaViCDeploy/scripts/dev/finish-check.sh --scope changed` 通过。
- 下一轮真实运行中：
  - `cache hit ratio >= 80%`，目标稳定高于 `80.5%`。
  - `avg dynamic/user chars < 4,200`。
  - `Current World State avg chars < 1,600`。
  - `Recent Events avg chars <= 500`。
  - `Session Memory avg chars <= 500`。
  - `cached <= 1000 cold rows = 0`。
  - `catalog exact executorId misses = 0`。
  - `http_body_error timeout <= 2`。

## 十五阶段：事件空决策缓存（2026-08-17）

### 15.1 最新日志结论

最新森林火灾运行持续到 OODA tick 1407。LLM 调用统计如下：

```text
request_full:                 375
completed responses:          374
observe_fire requests:        370
assign_resources requests:      3
build_commands requests:        1
review_dispatch requests:       1

prompt tokens:          5,988,497
completion tokens:         23,347
cached prompt tokens:   5,396,992
empty patch responses:        365
```

资源分配和投弹阶段已经能被确定性策略大量前置裁剪。新的主要浪费来自
`observe_fire`：同一 UAV 对同一目标持续产生内容不变的 `target_updated`，现有语义去重仅提供
8 tick 冷却，因此每过 8 tick 仍会重新调用一次 LLM。

### 15.2 设计目标

在不绑定森林火灾字段、不延迟真正状态变化的前提下，引入结果感知的事件空决策缓存：

1. 只缓存已经正常完成且 `patches=[]` 的 AgentLoop 结果。
2. 缓存键由以下部分共同决定：
   - agent、subscription 和语义事件键；
   - 事件的实质内容指纹；
   - TaskGoal 图 revision；
   - executor catalog version。
3. 事件 ID、tick、仿真时间、时间戳、批次数量等易变字段不进入实质内容指纹。
4. 事件类型、实体、来源、位置、状态和其他业务字段仍进入指纹；目标位置或状态变化时必须立即重新调用 LLM。
5. 同一语义键允许保存多个实质内容变体，兼容同一传感器事件有/无位置等稳定交替形态。
6. 缓存最多保留 2048 项，按插入顺序淘汰，避免长会话无界增长。
7. 非空决策、失败结果、TaskGoal 图变化或执行器目录变化都不得复用旧空决策。

### 15.3 可观测性

命中缓存时写入 journal 和 audit：

```text
type: agent.run.noop_cache_hit
agentId
semanticKey
materialFingerprint
graphRevision
executorCatalogVersion
referenceRunKey
referenceTickId
skippedRunKey
```

该事件与 `agent.run.semantic_deduped` 分开统计：前者表示复用已完成的空决策，后者仍表示短周期并发/冷却去重。

### 15.4 预期效果

对于本轮 370 次 `observe_fire` 请求，首次生成 TaskGoal、TaskGoal 状态变化和事件实质内容变化仍会调用 LLM；稳定回波在一次空决策后持续命中缓存。预期观察阶段调用量从数百次下降到个位数或低两位数，且不会用固定长冷却牺牲目标移动时的响应速度。
