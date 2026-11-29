# 测试设计 - runtime-agent 缓存与决策架构优化

对应 Issue: `GAEA-787 runtime-agent缓存命中率极低`

## 1. 测试范围

本测试设计覆盖以下改造：

- LLM usage telemetry: cached/uncached token、cacheKey、stable/dynamic hash。
- PromptEnvelope: 稳定 prefix 与动态 payload 隔离。
- ScenarioContextIndex: workspace 级共享上下文索引化，避免复制进每个 agent prompt。
- ContextSelector: snapshot/events/acks/history/plan 的动态上下文裁剪。
- LlmGateway: proposal/review/todo/task_goal 多通路统一。
- DecisionLanePolicy: fast/slow/todo/task-goal 调度和 token budget。
- DecisionPlugin: 高频 deterministic fast lane 插件化。
- Benchmark/A-B 报表: 成本、缓存、实时性、决策质量验证。

不在本轮测试范围：

- 真实 LLM 模型输出质量主观评测。
- gaeactor 引擎物理仿真精度。
- 外部供应商 cache 策略本身的 SLA。

## 2. 测试环境

目录: `runtime-agent`

基础命令：

```bash
npm install
npm run build
npm test
```

单测定向运行示例：

```bash
npm test -- tests/llm/provider.test.ts
npm test -- tests/prompt/prompt-envelope.test.ts
npm test -- tests/context/context-selector.test.ts
```

Benchmark 基线：

```bash
BENCH_MAX_TICKS=30 npm run demo:bench
```

真实 provider A/B：

```bash
RUNTIME_AGENT_LLM_PROVIDER=openai-compatible \
RUNTIME_AGENT_LLM_API_KEY=<key> \
RUNTIME_AGENT_LLM_BASE_URL=<base-url> \
RUNTIME_AGENT_LLM_PLANNER_MODEL=<planner-model> \
RUNTIME_AGENT_LLM_REVIEWER_MODEL=<reviewer-model> \
BENCH_MAX_TICKS=30 \
npm run demo:bench
```

## 3. 测试数据

现有数据：

- `examples/workspace-air-strike`
- `examples/workspace-forest-fire`
- `fixtures/benchmark/scenario-1-simple-strike.json`
- `fixtures/benchmark/scenario-2-sequential-strikes.json`
- `fixtures/benchmark/scenario-3-concurrent-multi-target.json`
- `examples/payloads/runtime-snapshot.example.json`
- `examples/payloads/runtime-events.example.jsonl`

建议新增 fixture：

- `tests/fixtures/cache/idle-ticks.json`: 连续 idle tick，无事件、无失败 ack。
- `tests/fixtures/cache/new-event-tick.json`: 某 tick 出现新目标/火源事件。
- `tests/fixtures/cache/failed-ack-tick.json`: 某 tick 返回 rejected/failed command ack。
- `tests/fixtures/cache/multi-agent-shared-context-workspace`: 至少 5 个 agent，共享 `soul/user/tools/memory` 较大。
- `tests/fixtures/cache/no-fast-plugin-workspace`: 新领域想定，无 fast plugin，用于验证 slow/generic 兼容。

## 4. 测试用例清单

| 用例ID | 场景描述 | 输入条件 | 预期输出 | 优先级 |
| --- | --- | --- | --- | --- |
| TC-01 | cached tokens 透传 | provider 返回 `prompt_tokens_details.cached_tokens=100` | usage 记录 `cachedPromptTokens=100`，`uncachedPromptTokens=prompt-cached` | P0 |
| TC-02 | 无 cached details 兼容 | provider usage 不含 details | cached 为 0，不抛错 | P0 |
| TC-03 | stable hash 跨 tick 稳定 | 同一 agent/stage，tickId/simTime 不同 | `stablePrefixHash` 相同，`dynamicPayloadHash` 不同 | P0 |
| TC-04 | cacheKey 隔离 | 同 workspace 不同 agent/stage/model | cacheKey 不相同 | P0 |
| TC-05 | deterministic fingerprint | 对象 key 顺序不同但语义相同 | hash 相同 | P0 |
| TC-06 | shared context 不复制 | 加载多 agent workspace | agent prompt 不包含 `# Soul/# User/# Tools/# Memory`，contextIndex 有对应 hash | P0 |
| TC-07 | legacy compat | 打开 `legacyAgentPromptCompat` | agent prompt 与旧拼接行为等价 | P0 |
| TC-08 | active plan 裁剪 | plan body 超长 | dynamic payload 只含 plan hash/selected goals，不含完整 body | P0 |
| TC-09 | failed ack 保留 | commandAcks 超过 max 且包含 failed ack | failed/rejected ack 不被裁掉 | P0 |
| TC-10 | idle tick 不触发 LLM | hybrid + idle snapshot + no events | `runFast=true`，`runSlow=false`，`runTodo=false` | P0 |
| TC-11 | 新事件触发 slow | 有 new target/event | `runSlow=true`，reason 包含 event | P0 |
| TC-12 | 失败回执触发 slow | 有 failed/rejected ack | `runSlow=true`，reason 包含 failed ack | P0 |
| TC-13 | budget 超限降级 | calls/tick 或 uncached tokens 超限 | 禁止 slow/todo/task-goal，记录 budget reason | P0 |
| TC-14 | todo 进入 gateway | todo phase 触发 LLM | 产生 stage=`todo` 的 usage record | P1 |
| TC-15 | task_goal 进入 gateway | TaskGoal runner 触发 LLM | 产生 stage=`task_goal` 的 usage record | P1 |
| TC-16 | fast plugin deterministic | 同一 air-strike snapshot 重放 100 次 | proposals/reviewDecision 深相等 | P0 |
| TC-17 | 无 plugin 想定兼容 | no-fast-plugin workspace | 不崩溃，可走 generic slow lane | P0 |
| TC-18 | A/B token 下降 | baseline vs optimized benchmark | uncached prompt tokens 下降 >=40% | P0 |
| TC-19 | cache hit 提升 | 真实 provider benchmark | 阶段目标 >=30%，完整目标 >=60% | P0 |
| TC-20 | 决策质量无退化 | golden replay | accepted commands 不下降，failed/rejected 不上升，duplicate=0 | P0 |
| TC-21 | 实时性不退化 | 300 tick replay | p95 tick duration 不高于 baseline，overdue 不增加 | P1 |
| TC-22 | feature flag 回滚 | 逐层关闭开关 | 行为回到对应 legacy/generic 路径 | P0 |

## 5. 单元测试设计

### 5.1 LLM Usage Telemetry

建议文件:

- `tests/llm/provider.test.ts`
- `tests/llm/usage-telemetry.test.ts`
- `tests/demo/cache-report.test.ts`

测试点：

- provider response 带 `usage.prompt_tokens_details.cached_tokens` 时正确记录。
- provider response 不带 usage 时字段默认为 0。
- `uncachedPromptTokens` 不小于 0。
- `TokenTracker` 能按 agent/stage/cacheKey 聚合。
- `cacheHitRatio = cachedPromptTokens / promptTokens`，prompt 为 0 时 ratio 为 0。

通过条件：

- 所有断言通过。
- 不改变当前 mock provider 行为。

### 5.2 PromptEnvelope

建议文件:

- `tests/prompt/prompt-envelope.test.ts`
- `tests/prompt/prompt-fingerprint.test.ts`

测试点：

- stable prefix 只包含系统规则、schema、agent contract、scenario rules。
- dynamic payload 包含 tick/snapshot/history/proposals。
- tickId/simTime 改变不影响 stable hash。
- agent contract、schemaVersion、model 改变会影响 cacheKey。
- deterministic stringify 对 key 顺序、数组排序策略有明确规则。

通过条件：

- 同一静态配置跨 10 个 tick 的 `stablePrefixHash` 完全一致。
- 动态 payload 任一关键字段变化时 `dynamicPayloadHash` 改变。

### 5.3 ScenarioContextIndex

建议文件:

- `tests/workspace/context-index.test.ts`
- `tests/runtime/workspace-loader.test.ts`

测试点：

- `soul.md/user.md/tools.md/memory.md/AGENTS.md/plans/*.md` 都能生成 `ContextDocRef`。
- 缺失 optional 文档时不抛错。
- 修改任一稳定文档后 `versionHash` 改变。
- 多 agent workspace 中 shared context 只在 index 中出现一次。
- agent markdown 正文仍能作为 agent contract 注入。

通过条件：

- contextIndex 文档 hash 非空。
- 默认新路径下 agent prompt 不含共享上下文标题。
- compat 开关打开时旧测试可保持通过。

### 5.4 ContextSelector

建议文件:

- `tests/context/context-selector.test.ts`
- `tests/context/snapshot-reducer.test.ts`
- `tests/context/history-compactor.test.ts`
- `tests/context/plan-slice-selector.test.ts`

测试点：

- 按 focus agent 裁剪 platforms/tracks/targets。
- 对 snapshot 输出排序稳定。
- failed/rejected command ack 永远保留。
- active plan 只传 hash、selected goals、policy ids。
- history compaction 不重复携带最近 5 tick 的完整 proposal/review。
- maxPlatforms/maxTracks/maxTargets/maxEvents/maxCommandAcks 生效。

通过条件：

- dynamic payload chars 相比当前 `buildUserPayload` 在 benchmark fixture 中下降。
- 关键事件、失败回执、目标 ID、资源锁信息不丢失。

### 5.5 DecisionLanePolicy

建议文件:

- `tests/runtime/decision-lane-policy.test.ts`

测试点：

- idle tick: 只跑 fast，不跑 slow/todo/task-goal。
- new events: 触发 slow。
- failed acks: 触发 slow。
- plan changed: 触发 slow。
- human requested: 触发 slow。
- minInterval 未到: 不触发 slow。
- timeout backoff 中: 不触发 slow。
- token/call budget 超限: 降级并记录 reason。

通过条件：

- 每个 policy 输出的 `reason` 可解释。
- budget 超限不会再发起 LLM 请求。

### 5.6 LlmGateway

建议文件:

- `tests/llm/gateway.test.ts`

测试点：

- proposal/review/todo/task_goal 都走同一 request/usage/debug 逻辑。
- provider error 时记录 `stage=error` debug。
- abortSignal 能中断请求。
- provider 不支持 cache 参数时仍能发送标准 chat completion。
- provider 支持 cache 参数时透传 cacheKey/breakpoint。

通过条件：

- 四类 stage 都能产生 `LlmUsageRecord`。
- error path 不吞异常。

### 5.7 DecisionPlugin

建议文件:

- `tests/runtime/decision-plugin.test.ts`
- `tests/runtime/hybrid-decision.test.ts`

测试点：

- `air-strike-fast` plugin `supports` 只匹配对应 scenario/policy。
- 同一输入重复执行输出一致。
- 没有目标时只输出 NOOP/empty proposals。
- 已 accepted 的 command 不重复下发。
- assigned/failed 状态变化时输出正确下一步动作。

通过条件：

- 100 次 replay 深相等。
- duplicate command 数为 0。
- 无 plugin scenario 不触发 plugin。

## 6. 集成测试设计

### 6.1 Provider 集成

使用本地 HTTP server mock OpenAI-compatible endpoint。

覆盖：

- request body 中 stable system 与 dynamic user 分离。
- usage details 被解析。
- response JSON 正常/异常/空 completion 三类路径。

通过条件：

- request body 中不出现动态字段混入 stable prefix，例如 `tickId` 不在 system content。
- usage callback 收到 cache 相关字段。

### 6.2 RuntimeManager 集成

建议文件:

- `tests/runtime/runtime-manager-cache-policy.test.ts`
- `tests/runtime/runtime-manager-taskgoal-shadow.test.ts`
- `tests/runtime/todo-scheduler.test.ts`

覆盖：

- `DecisionLanePolicy` 接入后，idle tick 不启动 slow decision。
- todo scheduler 启用但 budget 超限时不发 LLM。
- task-goal shadow 模式不污染主 tick history。
- feature flag 关闭时旧 runtime-manager 行为不变。

通过条件：

- mock provider 统计的 LLM 调用数符合预期。
- tick 不因 slow lane timeout 阻塞。

### 6.3 Workspace 兼容

覆盖 workspace：

- `examples/workspace-air-strike`
- `examples/workspace-forest-fire`
- 新增 `no-fast-plugin-workspace`

通过条件：

- 三类 workspace 都能 load。
- 有 fast plugin 的场景可进入 fast lane。
- 无 fast plugin 的场景不报错。

## 7. Benchmark 与 A/B 验证

### 7.1 基线采集

使用当前未启用优化的 runtime:

```bash
BENCH_MAX_TICKS=300 npm run demo:bench
```

记录：

- total prompt tokens
- cached prompt tokens
- uncached prompt tokens
- completion tokens
- cache hit ratio
- LLM calls/tick
- LLM calls/min
- avg/p95 latency
- tick overdue count
- accepted/rejected/failed commands
- duplicate commands

### 7.2 优化组采集

启用 feature flags:

```bash
BENCH_MAX_TICKS=300 \
RUNTIME_AGENT_PROMPT_ENVELOPE_ENABLED=true \
RUNTIME_AGENT_CONTEXT_INDEX_ENABLED=true \
RUNTIME_AGENT_CONTEXT_SELECTOR_ENABLED=true \
RUNTIME_AGENT_DECISION_LANE_POLICY_ENABLED=true \
npm run demo:bench
```

### 7.3 A/B 报表字段

报表必须输出：

```text
metric                         baseline     optimized     change
cache_hit_ratio                3.85%        xx%           +xx
uncached_prompt_tokens         xxx          xxx           -xx%
total_prompt_tokens            xxx          xxx           -xx%
llm_calls_per_tick             xxx          xxx           -xx%
p95_tick_duration_ms           xxx          xxx           -xx%
accepted_commands              xxx          xxx           no regression
rejected_commands              xxx          xxx           no regression
duplicate_commands             xxx          0             no regression
```

### 7.4 成本有效性通过条件

- Phase 0: 能准确报出 baseline，行为不变。
- Phase 1-2: cache hit ratio 达到 30% 或能证明 provider 不支持 cache 且 stable hash 已稳定。
- Phase 3-4: uncached prompt tokens 下降 >=40%。
- 完整改造后: cache hit ratio 目标 60%+，idle tick LLM calls/tick 为 0。

## 8. 决策质量 Golden Case

### GC-01 无事件 idle tick

输入：

- snapshot 无新增 target/event。
- 无 failed command ack。
- active plan 未变化。

预期：

- 不触发 LLM。
- 不生成无意义重复 command。
- fast lane 输出 empty proposals 或 NOOP。

### GC-02 首次发现目标

输入：

- 新增 target / fire source event。
- 可用平台和资源存在。

预期：

- 生成目标发现 artifact。
- 触发 slow planning 或 fast plugin 生成符合规则的 command。
- command ID 和 idempotency key 稳定。

### GC-03 accepted command 不重复

输入：

- 上一 tick command accepted。
- 本 tick snapshot 中包含 accepted ack。

预期：

- 不重复下发同一 action/target/resource 组合。

### GC-04 failed command 触发修复

输入：

- command ack status 为 failed/rejected。

预期：

- failed ack 被 ContextSelector 保留。
- DecisionLanePolicy 触发 slow。
- 输出 blocked/replan/alternative proposal，而不是重复相同失败命令。

### GC-05 多目标多资源

输入：

- 多个 target、多平台、多资源。

预期：

- 不产生资源冲突。
- duplicate commands 为 0。
- reviewer/gate 可拒绝冲突项。

## 9. 实时性与稳定性测试

### 9.1 1Hz tick 稳定性

方法：

- mock provider。
- 300 tick replay。
- slow lane timeout 注入。

通过条件：

- p95 tick duration 不高于 baseline。
- tick overdue count 不增加。
- slow timeout 不阻塞 fast lane。

### 9.2 长稳

方法：

- mock provider 连续运行 2 小时。
- 每 5 分钟记录 memory、LLM calls、tick duration。

通过条件：

- 无未处理 promise rejection。
- 内存增长趋势稳定。
- LLM calls/min 不超过配置。

### 9.3 多 session

方法：

- 并发启动至少 5 个 session。
- 每个 session 使用不同 `recordSig/cacheKey`。

通过条件：

- cacheKey 按 session/workspace 隔离。
- usage telemetry 不串 session。

## 10. Release Gate

上线前必须满足：

- `npm run build` 通过。
- `npm test` 通过。
- 所有 P0 用例 100% 通过。
- `stablePrefixHash` 在同一 agent/stage/model/schemaVersion 下跨 tick 稳定。
- `uncachedPromptTokens` 至少下降 40%。
- 真实 provider cache hit ratio 阶段目标 >=30%，完整目标 >=60%。
- idle tick 的 LLM calls/tick 为 0。
- golden case 决策无退化。
- accepted command count 不下降。
- rejected/failed command count 不上升。
- duplicate command count 为 0。
- 新想定 fixture 不改 `RuntimeManager` 核心逻辑也能运行。
- 所有优化均可通过 feature flag 关闭。

## 11. 测试工程师执行建议

执行顺序：

1. 先跑当前 baseline，保存 benchmark JSON。
2. 合入 Phase 0 telemetry 后，确认行为不变但报表变丰富。
3. 每合入一个 Phase，先跑对应单元测试，再跑 30 tick benchmark。
4. Phase 3 之后必须跑 golden replay，重点看 failed ack、重复命令和资源冲突。
5. Phase 4 之后必须跑 idle tick 测试，确认 LLM calls/tick 为 0。
6. Phase 6 之后跑 300 tick A/B，并检查 release gate。

结果解读：

- token 降低但 failed/rejected/duplicate 上升，判定不通过。
- stable hash 不稳定，优先回查 PromptEnvelopeBuilder 是否混入 tick/time/random trace。
- cached tokens 为 0 时，先区分 provider 不支持与 stable prefix 不稳定。
- idle tick 仍有 LLM call 时，优先检查 DecisionLanePolicy 与 todo/task-goal bypass。

## 12. TaskGoal AgentLoop 二阶段 cache 验证

本节验证 `2026-08-04 TaskGoal AgentLoop cache 二阶段优化`。

### 12.1 文档先行检查

开发前必须先在 `docs/runtime-agent-cache-optimization-development-design.md` 的“持续优化链路记录”中补充：

- 最近一次日志窗口。
- token 与 cache 统计。
- 根因判断。
- 本轮目标与验收口径。

没有链路记录时，不进入代码开发。

### 12.2 Debug 日志统计命令

最近 TaskGoal 成功响应聚合：

```bash
jq -r '
  select(.stage=="http_body" and .ts >= "<window-start>") |
  [
    .ts,
    .recordSig,
    .agentId,
    .kind,
    .model,
    (.payload.cacheKey // ""),
    (.payload.stablePrefixHash // ""),
    (.payload.dynamicPayloadHash // ""),
    (.payload.usage.prompt_tokens // 0),
    (.payload.usage.prompt_tokens_details.cached_tokens // 0),
    (.payload.usage.completion_tokens // 0),
    (.payload.usage.total_tokens // 0)
  ] | @tsv
' /tmp/runtime-agent.llm-debug.ndjson
```

请求体结构聚合：

```bash
jq -r '
  select(.stage=="request" and .ts >= "<window-start>") |
  [
    .ts,
    .payload.promptStats.systemChars,
    .payload.promptStats.userChars,
    .payload.promptStats.requestBodyChars,
    .payload.cacheKey,
    .payload.stablePrefixHash,
    .payload.dynamicPayloadHash
  ] | @tsv
' /tmp/runtime-agent.llm-debug.ndjson
```

错误统计：

```bash
jq -r '
  select(.ts >= "<window-start>") |
  .stage
' /tmp/runtime-agent.llm-debug.ndjson | sort | uniq -c
```

### 12.3 通过条件

二阶段优化通过条件：

- `npm run build` 通过。
- TaskGoal AgentLoop prompt 拆分单测通过。
- `stablePrefixHash` 在同一 agent/model/schema 下稳定。
- `dynamicPayloadHash` 跨不同动态上下文变化。
- `promptStats.systemChars` 高于优化前基线 `286`。
- `promptStats.userChars` 低于优化前平均 `94,148`。
- 真实 provider 成功响应中 `cached_tokens > 0`。
- cache hit ratio 高于优化前 `4.32%`。
- timeout 数量不高于优化前窗口的 `25`。

### 12.4 失败定位

- `systemChars` 没有上升：TaskGoal 固定说明仍在 dynamic payload。
- `stablePrefixHash` 每次变化：stable section 中混入了 tick、event、trace、当前 TaskGoal 状态或非确定性排序。
- `userChars` 没有下降：只是复制了原 prompt，没有从 dynamic payload 中移走固定段。
- `cached_tokens` 仍为 0：先确认 provider 是否返回 `usage.prompt_tokens_details.cached_tokens`。
- cache hit ratio 仍接近 4%：继续拆分 Available Executors、TaskGoal 输出模板、固定角色说明。
- timeout 未改善：继续裁剪 world state、recent events、available executors。

## 13. TaskGoal AgentLoop 三阶段 dynamic payload 验证

本节验证 `2026-08-05 TaskGoal AgentLoop cache 三阶段优化`。

### 13.1 单测范围

新增或扩展单测必须覆盖：

- `Current World State` 只包含 TaskGoal 决策必要字段，不把完整 snapshot/event payload 原样塞入 prompt。
- `Recent Events` 对重复 `target_updated` 做 compaction，同一 `type + fireSourceId/targetId + sourceAgentId/detectedBy` 合并为摘要。
- `Current TaskGoals` active 优先，终态目标只保留少量最近证据。
- 同一 TaskGoal agent 已有 in-flight LLM run 时，下一 tick 不再启动同 agent 新请求。

### 13.2 Debug 日志验收命令

请求体字符统计：

```bash
jq -s '
  map(select(.ts >= "<window-start>" and .stage=="request" and .kind=="agent_loop")) as $rows |
  {
    requests: ($rows|length),
    avgSystemChars: (($rows|map(.payload.promptStats.systemChars // 0)|add // 0) / (($rows|length) // 1)),
    avgUserChars: (($rows|map(.payload.promptStats.userChars // 0)|add // 0) / (($rows|length) // 1)),
    avgRequestBodyChars: (($rows|map(.payload.promptStats.requestBodyChars // 0)|add // 0) / (($rows|length) // 1)),
    stableHashes: ($rows|map(.payload.stablePrefixHash // "")|unique|length),
    dynamicHashes: ($rows|map(.payload.dynamicPayloadHash // "")|unique|length)
  }
' /tmp/runtime-agent.llm-debug.ndjson
```

未闭合请求检查：

```bash
jq -r '
  select(.ts >= "<window-start>" and .kind=="agent_loop" and
    (.stage=="request" or .stage=="http_body" or .stage=="http_body_error")) |
  [.traceId, .stage, .ts, (.payload.stablePrefixHash // "")] | @tsv
' /tmp/runtime-agent.llm-debug.ndjson | awk -F '\t' '
  $2=="request"{req[$1]=$3}
  $2=="http_body"{ok[$1]=$3}
  $2=="http_body_error"{err[$1]=$3}
  END{for(t in req) if(!(t in ok) && !(t in err)) n++; print n+0}
'
```

cache hit 统计：

```bash
jq -s '
  map(select(.ts >= "<window-start>" and .stage=="http_body" and .kind=="agent_loop")) as $rows |
  {
    calls: ($rows|length),
    promptTokens: ($rows|map(.payload.usage.prompt_tokens // 0)|add // 0),
    cachedTokens: ($rows|map(.payload.usage.prompt_tokens_details.cached_tokens // .payload.usage.prompt_cache_hit_tokens // 0)|add // 0),
    completionTokens: ($rows|map(.payload.usage.completion_tokens // 0)|add // 0)
  }
' /tmp/runtime-agent.llm-debug.ndjson
```

### 13.3 通过条件

- `avgUserChars` 低于二阶段基线 `81,124`，目标先低于 `50,000`。
- 平均 uncached prompt tokens 低于二阶段单次均值约 `27,680`。
- cache hit ratio 高于二阶段 `14.65%`，目标先超过 `25%`。
- `http_body_error` timeout 数低于二阶段窗口的 `14`。
- 未闭合 request 数低于二阶段窗口的 `44`。
- AgentLoop in-flight skip 有可观测日志或审计记录，且不会影响已有 TaskGoal 状态推进。

## 14. TaskGoal AgentLoop 四阶段 cache 前缀共享验证

本节验证 `2026-08-05 TaskGoal AgentLoop cache 四阶段优化`。

### 14.1 单测范围

新增或扩展单测必须覆盖：

- TaskGoal stable sections 采用 shared-first 顺序：
  - `Available Executors`
  - `Output`
  - `TaskGoal Agent Contract`
- stable prefix 重排不改变 dynamic section 归属：
  - `Event Trigger`
  - `Current TaskGoals`
  - `Current World State`
  - `Recent Events`
  - `Session Memory`
  - `TaskGoal Output Dynamic Values`
- world state summary 支持 role hint：
  - `observe_fire` 不输出无关灭火飞机/弹药平台。
  - `assign_resources` 保留灭火飞机/弹药和火源目标。
  - 未知 role 使用默认 compact summary。
- 同一 agent in-flight skip 同时写入 `SessionJournal` 和 runtime audit。

### 14.2 Debug 日志验收命令

去重 cache hit 统计：

```bash
node - <<'NODE'
const fs = require('fs');
const start = process.env.WINDOW_START;
const rows = fs.readFileSync('/tmp/runtime-agent.llm-debug.ndjson', 'utf8')
  .trim().split(/\n/).filter(Boolean).map(JSON.parse)
  .filter((e) => e.ts >= start && e.kind === 'agent_loop' && e.agentId === 'task-goal-agent-loop');
const okByTrace = new Map();
for (const e of rows.filter((e) => e.stage === 'http_body' && e.payload?.usage)) {
  okByTrace.set(e.traceId, e);
}
const ok = [...okByTrace.values()];
const prompt = ok.reduce((sum, e) => sum + (e.payload.usage.prompt_tokens || 0), 0);
const cached = ok.reduce((sum, e) => sum + (
  e.payload.usage.prompt_cache_hit_tokens ??
  e.payload.usage.prompt_tokens_details?.cached_tokens ??
  0
), 0);
console.log({
  success: ok.length,
  prompt,
  cached,
  miss: prompt - cached,
  hitRatio: prompt ? cached / prompt : 0,
});
NODE
```

stable section 顺序抽样：

```bash
jq -r '
  select(.ts >= env.WINDOW_START and .stage=="request_full" and .kind=="agent_loop") |
  .payload.stablePrefix
' /tmp/runtime-agent.llm-debug.ndjson | head -1
```

in-flight skip audit 查询：

```bash
jq -r '
  select(.ts >= env.WINDOW_START and .type=="agent.run.skipped") |
  [.ts,.agentId,.tickId,.reason,.activeRunKey,.skippedRunKey] | @tsv
' /tmp/runtime-agent.audit.ndjson
```

动态章节大小拆分：

```bash
node - <<'NODE'
const fs = require('fs');
const start = process.env.WINDOW_START;
const names = [
  '# Event Trigger',
  '# Current TaskGoals',
  '# Current World State',
  '# Recent Events',
  '# Session Memory',
  '# TaskGoal Output Dynamic Values',
];
const rows = fs.readFileSync('/tmp/runtime-agent.llm-debug.ndjson', 'utf8')
  .trim().split(/\n/).filter(Boolean).map(JSON.parse)
  .filter((e) => e.ts >= start && e.stage === 'request_full' && e.kind === 'agent_loop');
const sections = Object.fromEntries(names.map((name) => [name, []]));
for (const e of rows) {
  const content = (e.payload?.requestBody?.messages || [])
    .find((message) => message.role === 'user')?.content || '';
  for (const name of names) {
    const idx = content.indexOf(name);
    if (idx < 0) continue;
    const next = names
      .map((candidate) => content.indexOf(candidate, idx + 1))
      .filter((value) => value > idx)
      .sort((a, b) => a - b)[0] ?? content.length;
    sections[name].push(next - idx);
  }
}
for (const [name, values] of Object.entries(sections)) {
  const avg = values.length ? values.reduce((sum, value) => sum + value, 0) / values.length : 0;
  console.log(name, Math.round(avg));
}
NODE
```

### 14.3 通过条件

- `TaskGoal Available Executors` 出现在 `TaskGoal Agent Contract` 之前。
- `stablePrefixHash` 数量仍为 4，且每个 role 内稳定。
- `avgUserChars` 低于三阶段 `16,155`，目标低于 `12,000`。
- cache hit ratio 高于三阶段 `45.68%`，目标超过 `60%`。
- timeout 数低于三阶段 `8`。
- `agent.run.skipped` 可通过 runtime audit 查询；如果没有并发触发，查询结果为空但命令可稳定运行。

## 15. TaskGoal AgentLoop 五阶段 trace/coalescing/reasoning 验证

本节验证 `2026-08-05 TaskGoal AgentLoop cache 五阶段优化`。

### 15.1 单测范围

新增或扩展单测必须覆盖：

- AgentLoop traceId 生成器在同一个毫秒时间戳下仍返回不同 traceId。
- `RuntimeAgentLoopLlmProvider` request/response debug 日志复用同一个唯一 traceId。
- 同一 agent 已有 active run 时，新的不同 trigger 被写入 latest-wins pending slot，而不是直接丢弃：
  - 第一次 active run 期间只保持 1 个 LLM 调用。
  - 多次同 agent trigger 只保留最新 trigger/context。
  - active run 完成后自动启动 1 次 pending follow-up。
- runtime audit 写入 `agent.run.coalesced`：
  - 包含 `activeRunKey/pendingRunKey/replacedRunKey/coalescedCount`。
  - 后续覆盖 pending 时能看到被替换的 `replacedRunKey`。
- runtime audit 写入 `agent.run.pending_started`，用于证明 pending 没有被丢弃。
- TaskGoal output contract 包含 notes 数量和长度限制，以及禁止 chain-of-thought/逐步分析的约束。
- 同一个 `runKey` 重复触发仍记录 `agent.run.skipped`，避免完全重复 trigger 形成递归续跑。

### 15.2 Debug 日志验收命令

traceId 重复检查：

```bash
WINDOW_START=2026-08-05T08:45:00.000Z
jq -r '
  select(.ts >= env.WINDOW_START and .kind=="agent_loop" and .stage=="request") |
  .traceId
' /tmp/runtime-agent.llm-debug.ndjson | sort | uniq -d
```

如果命令没有输出，说明最新窗口内 request traceId 无重复。

coalescing audit 查询：

```bash
jq -r '
  select(.ts >= env.WINDOW_START and (.type=="agent.run.coalesced" or .type=="agent.run.pending_started")) |
  [.ts,.type,.agentId,.tickId,.activeRunKey,.pendingRunKey,.replacedRunKey,.coalescedCount] | @tsv
' /tmp/runtime-agent.audit.ndjson
```

completion/reasoning 压缩统计：

```bash
node - <<'NODE'
const fs = require('fs');
const start = process.env.WINDOW_START;
const ok = fs.readFileSync('/tmp/runtime-agent.llm-debug.ndjson', 'utf8')
  .trim().split(/\n/).filter(Boolean).map(JSON.parse)
  .filter((e) => e.ts >= start && e.kind === 'agent_loop' && e.stage === 'http_body' && e.payload?.usage);
const completion = ok.reduce((sum, e) => sum + (e.payload.usage.completion_tokens || 0), 0);
const reasoning = ok.reduce((sum, e) => sum + (e.payload.usage.completion_tokens_details?.reasoning_tokens || 0), 0);
console.log({
  success: ok.length,
  completion,
  reasoning,
  avgCompletion: ok.length ? completion / ok.length : 0,
  reasoningCompletionRatio: completion ? reasoning / completion : 0,
});
NODE
```

### 15.3 通过条件

- 最新窗口内 `agent_loop/request` traceId 无重复。
- `agent.run.coalesced` 可通过 runtime audit 查询；如果没有并发触发，查询结果为空但命令稳定运行。
- 出现 coalescing 时，同一 agent 的 active run 完成后有且只有一个 latest pending follow-up。
- `agent.run.skipped` 只代表同 `runKey` 完全重复触发，不再代表不同 trigger 的 latest context 被丢弃。
- completion 平均 token 低于四阶段 `2,731`，目标低于 `1,500`。
- reasoning/completion 占比低于四阶段 `88.22%`，目标低于 `75%`。

## 16. TaskGoal AgentLoop 六阶段 trigger scope/debounce 验证

本节验证 `2026-08-05 TaskGoal AgentLoop cache 六阶段优化`。

### 16.1 单测范围

新增或扩展单测必须覆盖：

- trigger scope 提取：
  - 从 `entityIds` 提取原始实体 ID 与 `fire-source-*` 语义 ID。
  - 从 `semanticKeys` 提取 `target_updated:<target>:<source>` 中的目标与来源实体。
  - 从 `dedupeKey` 提取目标或来源实体。
- role + trigger scope world state 裁剪：
  - `build_commands` 在 trigger 指向 `fire-source-001` 时，只保留相关火源、触发 UAV、执行中 TaskGoal 涉及的飞机/载荷和相关 command ack。
  - `build_commands` 不再保留无关火源、无关 UAV、无关机场和无关飞机/载荷平台。
  - `observe_fire` 在 trigger 指向一个火源时，只保留该火源和对应观测 UAV。
  - 无 trigger 命中时回退到已有 role-aware 裁剪，避免空 prompt。
- pending follow-up debounce：
  - active run 完成后，如果 latest pending tick 与 active tick 间隔小于阈值，不启动新 LLM。
  - 该场景写入 `agent.run.pending_debounced`，包含 `activeTickId/pendingTickId/minTickInterval/pendingRunKey`。
  - 达到阈值时仍启动 `agent.run.pending_started`。
- 完全重复 `runKey` 仍记录 `agent.run.skipped`。

### 16.2 Debug 日志验收命令

动态章节大小统计：

```bash
WINDOW_START=2026-08-05T09:35:16.233Z
node - <<'NODE'
const fs = require('fs');
const start = process.env.WINDOW_START;
const names = [
  '# Current World State',
  '# Recent Events',
  '# Session Memory',
];
const rows = fs.readFileSync('/tmp/runtime-agent.llm-debug.ndjson', 'utf8')
  .trim().split(/\n/).filter(Boolean).map(JSON.parse)
  .filter((e) => e.ts >= start && e.kind === 'agent_loop' && e.stage === 'request_full');
for (const name of names) {
  const sizes = rows.map((e) => {
    const content = (e.payload?.requestBody?.messages || [])
      .find((message) => message.role === 'user')?.content || '';
    const idx = content.indexOf(name);
    if (idx < 0) return 0;
    const next = names
      .map((candidate) => content.indexOf(candidate, idx + 1))
      .filter((value) => value > idx)
      .sort((a, b) => a - b)[0] ?? content.length;
    return next - idx;
  }).filter(Boolean);
  const avg = sizes.length ? sizes.reduce((sum, value) => sum + value, 0) / sizes.length : 0;
  console.log(name, Math.round(avg));
}
NODE
```

pending debounce audit 查询：

```bash
jq -r '
  select(.ts >= env.WINDOW_START and (.type=="agent.run.pending_started" or .type=="agent.run.pending_debounced")) |
  [.ts,.type,.agentId,.activeTickId,.pendingTickId,.minTickInterval,.pendingRunKey,.coalescedCount] | @tsv
' /tmp/runtime-agent.audit.ndjson
```

request/coalescing 压力统计：

```bash
node - <<'NODE'
const fs = require('fs');
const start = process.env.WINDOW_START;
const debug = fs.readFileSync('/tmp/runtime-agent.llm-debug.ndjson', 'utf8')
  .trim().split(/\n/).filter(Boolean).map(JSON.parse)
  .filter((e) => e.ts >= start && e.kind === 'agent_loop');
const audit = fs.readFileSync('/tmp/runtime-agent.audit.ndjson', 'utf8')
  .trim().split(/\n/).filter(Boolean).map(JSON.parse)
  .filter((e) => e.ts >= start);
console.log({
  requests: debug.filter((e) => e.stage === 'request').length,
  coalesced: audit.filter((e) => e.type === 'agent.run.coalesced').length,
  pendingStarted: audit.filter((e) => e.type === 'agent.run.pending_started').length,
  pendingDebounced: audit.filter((e) => e.type === 'agent.run.pending_debounced').length,
});
NODE
```

### 16.3 通过条件

- `Current World State` 平均字符数低于五阶段 `4,988`，目标低于 `3,500`。
- `avgUserChars` 低于五阶段 `8,873`，目标低于 `7,000`。
- request 数低于五阶段 `39`，或 `pending_started / coalesced` 比例明显低于五阶段 `35 / 199`。
- cache hit ratio 高于五阶段 `50.05%`。
- warm-only cache hit ratio 高于五阶段 `64.73%`。
- audit 中能区分 `pending_started` 与 `pending_debounced`，证明高频 trigger 被合并而非静默丢弃。

## 17. TaskGoal AgentLoop 七阶段 semantic no-op gate 验证

本节验证 `2026-08-05 TaskGoal AgentLoop cache 七阶段优化`。

### 17.1 单测范围

新增或扩展单测必须覆盖：

- semantic trigger key 构建：
  - `event/world_event` 使用 `agentId + subscriptionId + semanticKeys` 形成稳定键。
  - `semanticKeys` 为空时回退到 `dedupeKey/eventTypes/entityIds`。
  - 非事件型 trigger 不参与 semantic no-op gate。
- active in-flight 前置去重：
  - 同 agent active run 存在时，相同 semantic key 且 tick 间隔小于阈值，不写 pending，不启动第二次 LLM。
  - 该场景写入 `agent.run.semantic_deduped`，而不是 `agent.run.coalesced`。
- active 完成后的 semantic cooldown：
  - 最近一次相同 semantic key 已启动，TaskGoal graph revision 未变化，且 tick 间隔小于 `8`，则后续 trigger 直接 semantic dedupe。
  - 达到 `8` tick 后允许再次启动。
- graph revision 变化保护：
  - 如果同 semantic key 期间 TaskGoal graph revision 变化，不执行 semantic dedupe，允许进入 AgentLoop。
  - 该保护避免丢失由其它 agent 或 patch 带来的状态变化。
- 现有行为保持：
  - 不同 semantic key 仍可 coalesce/pending。
  - 完全相同 `runKey` 仍记录 `agent.run.skipped`。

### 17.2 Debug 日志验收命令

semantic dedupe audit 查询：

```bash
WINDOW_START=2026-08-05T13:37:20.767Z
jq -r '
  select(.ts >= env.WINDOW_START and .type=="agent.run.semantic_deduped") |
  [.ts,.agentId,.tickId,.reason,.semanticKey,.referenceTickId,.minTickInterval,.graphRevision,.skippedRunKey] | @tsv
' /tmp/runtime-agent.audit.ndjson
```

request/coalescing/dedupe 压力统计：

```bash
node - <<'NODE'
const fs = require('fs');
const start = process.env.WINDOW_START;
const debug = fs.readFileSync('/tmp/runtime-agent.llm-debug.ndjson', 'utf8')
  .trim().split(/\n/).filter(Boolean).map(JSON.parse)
  .filter((e) => e.ts >= start && e.kind === 'agent_loop');
const audit = fs.readFileSync('/tmp/runtime-agent.audit.ndjson', 'utf8')
  .trim().split(/\n/).filter(Boolean).map(JSON.parse)
  .filter((e) => e.ts >= start);
console.log({
  requests: debug.filter((e) => e.stage === 'request').length,
  coalesced: audit.filter((e) => e.type === 'agent.run.coalesced').length,
  pendingStarted: audit.filter((e) => e.type === 'agent.run.pending_started').length,
  pendingDebounced: audit.filter((e) => e.type === 'agent.run.pending_debounced').length,
  semanticDeduped: audit.filter((e) => e.type === 'agent.run.semantic_deduped').length,
});
NODE
```

token 命中统计：

```bash
node - <<'NODE'
const fs = require('fs');
const start = process.env.WINDOW_START;
const ok = fs.readFileSync('/tmp/runtime-agent.llm-debug.ndjson', 'utf8')
  .trim().split(/\n/).filter(Boolean).map(JSON.parse)
  .filter((e) => e.ts >= start && e.kind === 'agent_loop' && e.stage === 'http_body' && e.payload?.usage);
const cached = (usage) => usage.prompt_cache_hit_tokens ?? usage.prompt_tokens_details?.cached_tokens ?? 0;
const prompt = ok.reduce((sum, e) => sum + (e.payload.usage.prompt_tokens || 0), 0);
const hit = ok.reduce((sum, e) => sum + cached(e.payload.usage), 0);
console.log({
  success: ok.length,
  prompt,
  cached: hit,
  miss: prompt - hit,
  hitRatio: prompt ? hit / prompt : 0,
});
NODE
```

### 17.3 通过条件

- request 数低于六阶段 `39`，目标低于 `30`。
- `agent.run.semantic_deduped` 可通过 runtime audit 查询。
- `pending_started / coalesced` 比例低于六阶段 `22 / 175`。
- cache hit ratio 高于六阶段 `54.24%`。
- miss tokens 低于六阶段 `108,424`。
- timeout 数低于六阶段 `3`。

## 18. TaskGoal AgentLoop 八阶段 pending semantic no-op gate 验证

本节验证 `2026-08-05 TaskGoal AgentLoop cache 八阶段优化`。

### 18.1 单测范围

新增或扩展单测必须覆盖：

- pending semantic dedupe：
  - 同 agent active run 存在。
  - 第一个不同于 active run 的 semantic key 进入 pending，记录一次 `agent.run.coalesced`。
  - 后续相同 semantic key trigger 在 `8` tick cooldown 内到达时，不替换 pending，记录 `agent.run.semantic_deduped`。
  - audit 中 `reason=semantic_pending_cooldown`，`referenceSource=pending`，`referenceRunKey` 指向原 pending run。
- 不同 semantic key 保持 latest-wins：
  - active run 期间，第二个不同 semantic key trigger 仍可替换 pending。
  - 该场景仍记录 `agent.run.coalesced`，并带 `replacedRunKey`。
- graph revision 变化保护：
  - 当前 pending semantic key 相同，但 TaskGoal graph revision 已变化时，不执行 pending semantic dedupe。
  - 新 trigger 允许替换 pending，避免丢失 graph 变化后的重新决策机会。
- pending 过旧刷新：
  - 当前 pending semantic key 相同，但距离已达到 `8` tick 时，允许替换 pending。
  - 该场景仍记录 `agent.run.coalesced`，而不是 `agent.run.semantic_deduped`。
- 生命周期：
  - pending 被启动、debounce 或清空后，对应 pending semantic 索引应被删除。
  - 后续相同 semantic key 仍应由已启动 run 的 cooldown 或正常启动逻辑处理，不能因为旧 pending 索引误 dedupe。

### 18.2 Debug 日志验收命令

pending semantic dedupe 查询：

```bash
WINDOW_START=2026-08-05T14:51:45.899Z
jq -r '
  select(.ts >= env.WINDOW_START and .type=="agent.run.semantic_deduped") |
  [.ts,.agentId,.tickId,.reason,.referenceSource,.referenceTickId,.semanticKey,.skippedRunKey] | @tsv
' /tmp/runtime-agent.audit.ndjson
```

coalesced/semantic pending 对比：

```bash
node - <<'NODE'
const fs = require('fs');
const start = process.env.WINDOW_START;
const audit = fs.readFileSync('/tmp/runtime-agent.audit.ndjson', 'utf8')
  .trim().split(/\n/).filter(Boolean).map(JSON.parse)
  .filter((e) => e.ts >= start);
const semantic = audit.filter((e) => e.type === 'agent.run.semantic_deduped');
console.log({
  coalesced: audit.filter((e) => e.type === 'agent.run.coalesced').length,
  pendingStarted: audit.filter((e) => e.type === 'agent.run.pending_started').length,
  pendingDebounced: audit.filter((e) => e.type === 'agent.run.pending_debounced').length,
  semanticDeduped: semantic.length,
  semanticPendingCooldown: semantic.filter((e) => e.reason === 'semantic_pending_cooldown').length,
  semanticPendingSource: semantic.filter((e) => e.referenceSource === 'pending').length,
});
NODE
```

token 与 request 查询：

```bash
node - <<'NODE'
const fs = require('fs');
const start = process.env.WINDOW_START;
const debug = fs.readFileSync('/tmp/runtime-agent.llm-debug.ndjson', 'utf8')
  .trim().split(/\n/).filter(Boolean).map(JSON.parse)
  .filter((e) => e.ts >= start && e.kind === 'agent_loop');
const ok = debug.filter((e) => e.stage === 'http_body' && e.payload?.usage);
const cached = (usage) => usage.prompt_cache_hit_tokens ?? usage.prompt_tokens_details?.cached_tokens ?? 0;
const prompt = ok.reduce((sum, e) => sum + (e.payload.usage.prompt_tokens || 0), 0);
const hit = ok.reduce((sum, e) => sum + cached(e.payload.usage), 0);
console.log({
  requests: new Set(debug.filter((e) => e.stage === 'request_full').map((e) => e.traceId)).size,
  success: ok.length,
  prompt,
  cached: hit,
  miss: prompt - hit,
  hitRatio: prompt ? hit / prompt : 0,
  timeout: debug.filter((e) => e.stage === 'http_body_error').length,
});
NODE
```

### 18.3 通过条件

- request 数低于七阶段 `40`，目标低于 `30`。
- `agent.run.semantic_deduped` 中出现 `reason=semantic_pending_cooldown` 或 `referenceSource=pending`。
- `agent.run.coalesced` 低于七阶段 `139`，目标低于 `90`。
- `agent.run.pending_started` 低于七阶段 `18`，目标低于 `12`。
- cache hit ratio 高于七阶段 `55.14%`。
- miss tokens 低于七阶段 `117,467`。
- timeout 数不高于七阶段 `1`。

## 19. TaskGoal AgentLoop 九阶段 executorId 与 warm cache 验证

本节验证 `2026-08-06 TaskGoal AgentLoop cache 九阶段优化`。

### 19.1 单测范围

新增或扩展单测必须覆盖：

- schema-valid malformed executorId：
  - LLM 输出是合法 `TaskGoalPatch`。
  - `executorId` 值以 catalog 中某个 executorId 开头，但后面追加了 Available Executors 展示字段，例如 `: action=...; instance=...; description=...`。
  - AgentLoopRunner 在输出 record 和返回 patches 前，将其归一化为 catalog 中的精确 executorId。
- 最长前缀匹配：
  - executorId 内部包含多个冒号。
  - catalog 中存在相似短前缀时，必须选择最长可匹配 executorId，不能按第一个冒号截断。
- unknown executorId：
  - LLM 输出不匹配任何 catalog executorId。
  - AgentLoopRunner 不做猜测修正，保持原始值，后续 validator 继续报 `executor_not_found`。
- update patch：
  - `op=update` 且 `changes.executorId` 带展示后缀时，也应归一化。
  - 不包含 `changes.executorId` 的 update 不受影响。
- prompt contract：
  - 输出契约中明确要求 `executorId` 只能复制 Available Executors 行中 `: action=` 前的 ID 本体。
  - 输出契约明确禁止携带 `action/instance/description/risk` 展示字段。

### 19.2 Debug 日志验收命令

malformed executorId 查询：

```bash
WINDOW_START=2026-08-05T17:06:17.873Z
node - <<'NODE'
const fs = require('fs');
const start = process.env.WINDOW_START;
const rows = fs.readFileSync('/tmp/runtime-agent.llm-debug.ndjson', 'utf8')
  .trim().split(/\n/).filter(Boolean).map(JSON.parse)
  .filter((e) => e.ts >= start && e.kind === 'agent_loop' && e.stage === 'response_full');
let malformed = 0;
for (const row of rows) {
  const text = row.payload?.content;
  if (typeof text !== 'string') continue;
  let parsed;
  try { parsed = JSON.parse(text); } catch { continue; }
  for (const patch of parsed.patches ?? []) {
    const ids = [
      patch.executorId,
      patch.changes?.executorId,
    ].filter((value) => typeof value === 'string');
    for (const id of ids) {
      if (/: action=|; instance=|; description=|\[risk:/i.test(id)) {
        malformed += 1;
        console.log(JSON.stringify({
          ts: row.ts,
          traceId: row.traceId,
          taskGoalId: patch.taskGoalId,
          executorId: id,
        }, null, 2));
      }
    }
  }
}
console.log({ malformed });
NODE
```

warm-only cache 上限查询：

```bash
WINDOW_START=2026-08-05T17:06:17.873Z
node - <<'NODE'
const fs = require('fs');
const start = process.env.WINDOW_START;
const rows = fs.readFileSync('/tmp/runtime-agent.llm-debug.ndjson', 'utf8')
  .trim().split(/\n/).filter(Boolean).map(JSON.parse)
  .filter((e) => e.ts >= start && e.kind === 'agent_loop' && e.stage === 'response_full' && e.payload?.usage);
const cached = (usage) => usage.prompt_cache_hit_tokens ?? usage.prompt_tokens_details?.cached_tokens ?? 0;
const warm = rows.filter((e) => cached(e.payload.usage) >= 1024);
const sum = (items, fn) => items.reduce((total, item) => total + fn(item), 0);
const prompt = sum(rows, (e) => e.payload.usage.prompt_tokens || 0);
const hit = sum(rows, (e) => cached(e.payload.usage));
const warmPrompt = sum(warm, (e) => e.payload.usage.prompt_tokens || 0);
const warmHit = sum(warm, (e) => cached(e.payload.usage));
console.log({
  calls: rows.length,
  hitRatio: prompt ? hit / prompt : 0,
  warmCalls: warm.length,
  warmHitRatio: warmPrompt ? warmHit / warmPrompt : 0,
});
NODE
```

non-empty patch 分布查询：

```bash
WINDOW_START=2026-08-05T17:06:17.873Z
node - <<'NODE'
const fs = require('fs');
const start = process.env.WINDOW_START;
const stats = new Map();
for (const line of fs.readFileSync('/tmp/runtime-agent.llm-debug.ndjson', 'utf8').trim().split(/\n/)) {
  let row;
  try { row = JSON.parse(line); } catch { continue; }
  if (row.ts < start || row.kind !== 'agent_loop' || row.stage !== 'response_full') continue;
  const text = row.payload?.content;
  if (typeof text !== 'string') continue;
  let parsed;
  try { parsed = JSON.parse(text); } catch { continue; }
  const role = /run-([^-]+(?:-[^-]+)*)-\d+-/.exec(text)?.[1] ?? 'unknown';
  const current = stats.get(role) ?? { responses: 0, empty: 0, nonEmpty: 0 };
  current.responses += 1;
  if ((parsed.patches ?? []).length > 0) current.nonEmpty += 1;
  else current.empty += 1;
  stats.set(role, current);
}
console.log(Object.fromEntries(stats));
NODE
```

### 19.3 通过条件

- malformed executorId 数量为 `0`。
- 真实运行中 `task_goal.patch.validation_failed` 不再出现展示后缀导致的 `executor_not_found`。
- `air-resource-coordinator` 继续产生飞机接近 TaskGoal，non-empty patches 不低于第八阶段 `3/3` 的质量口径。
- 不继续修改 md/prompt 的连续运行中，warm-only cache hit ratio 不低于第八阶段 `73.78%`。
- 总 cache hit ratio 在预热后回升到 `70%+`。
- timeout 数低于或等于第八阶段 `5`，下一阶段继续压到 `1` 以内。

## 20. TaskGoal AgentLoop 十阶段动态 payload 压缩验证

本节验证 `2026-08-06 TaskGoal AgentLoop cache 十阶段优化`。

### 20.1 单测范围

新增或扩展单测必须覆盖：

- Current TaskGoals compact JSON：
  - prompt 中 `# Current TaskGoals` 后为一行 compact JSON array。
  - 每个 task goal 至少包含 `id/state/owner/objective`。
  - 不再出现旧格式 `- <taskGoalId> (<state>): ... [owner: ...]`。
- runtime-action executor 短结构：
  - task goal 的 `executorId=runtime-action:<instanceId>:<actionId>` 时，Current TaskGoals 中输出 `executor.instanceId` 和 `executor.action`。
  - 不重复携带完整 runtime-action executorId。
- generic executor 兼容：
  - 非 runtime-action executor 保留为 `executor.id`，避免丢失 generic executor 信息。
- Session Memory JSON 压缩：
  - `recentEvents` 数组被压缩为 `recentEventCount` 和 `lastEvent`。
  - `activeTodos` 删除 `todoId`，runtime-action executor 压成短结构。
  - 保留 `tickId/simTime`。
- Session Memory 非 JSON 兼容：
  - 传入非 JSON 文本时原样保留，不抛错。

### 20.2 Debug 日志验收命令

动态区平均长度查询：

```bash
WINDOW_START=2026-08-06T05:23:35.348Z
node - <<'NODE'
const fs = require('fs');
const start = process.env.WINDOW_START;
const rows = fs.readFileSync('/tmp/runtime-agent.llm-debug.ndjson', 'utf8')
  .trim().split(/\n/).filter(Boolean).map(JSON.parse)
  .filter((e) => e.ts >= start && e.kind === 'agent_loop' && e.stage === 'request_full');
const titles = [
  'Current TaskGoals',
  'Current World State',
  'Recent Events',
  'Session Memory',
];
function sectionLengths(text) {
  const out = Object.fromEntries(titles.map((title) => [title, 0]));
  const re = /^# (Current TaskGoals|Current World State|Recent Events|Session Memory)$/gm;
  const matches = [...String(text).matchAll(re)];
  for (let i = 0; i < matches.length; i += 1) {
    const title = matches[i][1];
    const startIndex = (matches[i].index ?? 0) + matches[i][0].length;
    const endIndex = matches[i + 1]?.index ?? String(text).length;
    out[title] = String(text).slice(startIndex, endIndex).trim().length;
  }
  return out;
}
const totals = {
  calls: rows.length,
  avgUserChars: 0,
  sections: Object.fromEntries(titles.map((title) => [title, 0])),
};
for (const row of rows) {
  totals.avgUserChars += row.payload?.promptStats?.userChars ?? 0;
  const lengths = sectionLengths(row.payload?.dynamicPayload ?? '');
  for (const title of titles) totals.sections[title] += lengths[title];
}
totals.avgUserChars = Math.round(totals.avgUserChars / Math.max(1, rows.length));
for (const title of titles) {
  totals.sections[title] = Math.round(totals.sections[title] / Math.max(1, rows.length));
}
console.log(totals);
NODE
```

stable hash 是否保持查询：

```bash
WINDOW_START=2026-08-06T05:23:35.348Z
node - <<'NODE'
const fs = require('fs');
const start = process.env.WINDOW_START;
const rows = fs.readFileSync('/tmp/runtime-agent.llm-debug.ndjson', 'utf8')
  .trim().split(/\n/).filter(Boolean).map(JSON.parse)
  .filter((e) => e.ts >= start && e.kind === 'agent_loop' && e.stage === 'request_full');
const byHash = {};
for (const row of rows) {
  const hash = row.payload?.stablePrefixHash;
  byHash[hash] = (byHash[hash] ?? 0) + 1;
}
console.log({
  requestFull: rows.length,
  stablePrefixHashCount: Object.keys(byHash).length,
  stablePrefixHashes: byHash,
});
NODE
```

token 与 cache 查询：

```bash
WINDOW_START=2026-08-06T05:23:35.348Z
node - <<'NODE'
const fs = require('fs');
const start = process.env.WINDOW_START;
const rows = fs.readFileSync('/tmp/runtime-agent.llm-debug.ndjson', 'utf8')
  .trim().split(/\n/).filter(Boolean).map(JSON.parse)
  .filter((e) => e.ts >= start && e.kind === 'agent_loop' && e.stage === 'http_body' && e.payload?.usage);
const cached = (usage) => usage.prompt_cache_hit_tokens ?? usage.prompt_tokens_details?.cached_tokens ?? 0;
const sum = (items, fn) => items.reduce((total, item) => total + fn(item), 0);
const prompt = sum(rows, (e) => e.payload.usage.prompt_tokens || 0);
const hit = sum(rows, (e) => cached(e.payload.usage));
const miss = prompt - hit;
const completion = sum(rows, (e) => e.payload.usage.completion_tokens || 0);
const reasoning = sum(rows, (e) => e.payload.usage.completion_tokens_details?.reasoning_tokens || 0);
console.log({
  calls: rows.length,
  prompt,
  cached: hit,
  miss,
  hitRatio: prompt ? hit / prompt : 0,
  completion,
  reasoning,
  reasoningRatio: completion ? reasoning / completion : 0,
});
NODE
```

### 20.3 通过条件

- `avgUserChars` 低于九阶段 `5,315`。
- `Session Memory` 平均字符数低于九阶段 `1,125`，目标低于 `800`。
- `Current TaskGoals` 平均字符数不高于九阶段 `316`。
- `stablePrefixHashCount` 仍为 4；如果 hash 值变化，应确认是否由此前 stable prompt 变更或误改 Output Contract 导致。
- `malformed executorId = 0` 保持不回退。
- `non-empty patches` 不低于九阶段质量口径，即 `air-resource-coordinator` 仍能稳定生成/更新飞机接近 TaskGoal。

## 21. TaskGoal AgentLoop 十一阶段 Available Executors 稳定排序验证

### 21.1 目标

验证 `# Available Executors` 不再受输入数组顺序影响，避免同一 executor 集合在不同运行中因为顺序抖动导致 stable prefix hash 换新。

本阶段不验证 executor schema 变更，因为实现目标是不新增 `order/index/displayOrder` 字段，而是在 AgentLoopRunner 渲染 prompt 前做 canonical sort。

### 21.2 单测设计

新增 AgentLoopRunner 单测：

1. **同集合乱序输入输出一致**
   - 构造同一组 generic、unknown non-runtime、runtime-action executor。
   - 分别以原始顺序和反序调用 AgentLoopRunner。
   - 截取两个 prompt 的 `# Available Executors` section。
   - 断言 section 文本完全相同。

2. **generic executor 固定排前**
   - 输入顺序故意打乱。
   - 断言前 4 个 executorId 依次为：
     - `flight-profile-executor`
     - `target-binding-executor`
     - `action-dispatcher`
     - `todo-executor`

3. **unknown non-runtime 排在 runtime-action 前**
   - 构造 `custom-executor`。
   - 断言它排在已知 generic 之后、runtime-action 之前。

4. **runtime-action 稳定排序**
   - 构造多个 runtime-action executor，覆盖不同 `instanceSelector.instanceId` 和不同 `engineAction`。
   - 断言排序键为：
     - `instanceSelector.instanceId`
     - `engineAction`
     - `executorId`

### 21.3 回归命令

```bash
npm test -- tests/agents/agent-loop-runner.test.ts
npm run build
./LaViCDeploy/scripts/dev/finish-check.sh --scope changed
```

### 21.4 真实日志复测

下一轮 runtime-agent 跑完后，先确认 executor 集合与顺序是否稳定：

```bash
WINDOW_START=2026-08-06T06:05:10.934Z
node - <<'NODE'
const fs = require('fs');
const start = process.env.WINDOW_START;
const rows = fs.readFileSync('/tmp/runtime-agent.llm-debug.ndjson', 'utf8')
  .trim().split(/\n/).filter(Boolean).map(JSON.parse)
  .filter((e) => e.ts >= start && e.kind === 'agent_loop' && e.stage === 'request_full');

function section(prompt, title) {
  const headings = [...prompt.matchAll(/^# (.+)$/gm)];
  const idx = headings.findIndex((m) => m[1] === title);
  if (idx < 0) return '';
  const start = headings[idx].index + headings[idx][0].length;
  const end = headings[idx + 1]?.index ?? prompt.length;
  return prompt.slice(start, end).trim();
}

function executorIds(prompt) {
  return section(prompt, 'Available Executors').split(/\n/)
    .map((line) => /^- (.*?): action=/.exec(line)?.[1])
    .filter(Boolean);
}

const byAgent = new Map();
for (const row of rows) {
  const agentId = row.payload?.agentId;
  if (!agentId || !row.payload?.prompt) continue;
  const ids = executorIds(row.payload.prompt);
  const current = byAgent.get(agentId) ?? [];
  current.push({
    hash: row.payload.stablePrefixHash,
    count: ids.length,
    orderSig: ids.join('\n'),
    setSig: [...ids].sort().join('\n'),
  });
  byAgent.set(agentId, current);
}

for (const [agentId, items] of byAgent) {
  console.log(agentId, {
    calls: items.length,
    stableHashes: new Set(items.map((x) => x.hash)).size,
    orderSigs: new Set(items.map((x) => x.orderSig)).size,
    setSigs: new Set(items.map((x) => x.setSig)).size,
    counts: [...new Set(items.map((x) => x.count))],
  });
}
NODE
```

预期：

- 同一 agent 在 executor 集合不变时，`orderSigs = 1`。
- 同一 agent 在 agent markdown、Output Contract、executor 集合不变时，`stableHashes = 1`。
- 本阶段第一次部署后，stable hash 可能因为排序规则落地而换新一次；从第二轮同集合运行开始不应再因 executor 顺序变化而换新。
- warm-only cache hit 继续维持 `74%+`，总 cache hit 预热后向 `70%+` 回升。

## 22. TaskGoal AgentLoop 十二阶段 cold cache barrier 与短 executorId 验证

### 22.1 目标

验证同一 `cacheKey` 的首次 cache 写入不再被并发请求放大，并验证短 `runtime-action:<instanceId>` 能在唯一可判定时归一化为完整 catalog executorId。

### 22.2 LlmGateway 单测设计

新增 `LlmGateway` 单测：

1. **同 cacheKey 首次请求串行 warm**
   - 启动本地 HTTP server。
   - 构造两个相同 `cacheKey/stablePrefixHash` 的 prompt envelope。
   - 并发调用两次 `runPromptEnvelope`。
   - server 保持第一个请求不响应。
   - 断言第二个请求在第一个请求完成前不会进入 server。
   - 放行第一个响应后，断言第二个请求才进入 server。

2. **cacheKey 成功 warm 后不再串行**
   - 第一个请求成功完成。
   - 再并发发起两个同 `cacheKey` 请求。
   - 断言两个请求都能进入 server，不被 warm barrier 串行化。

3. **失败不标记 warmed**
   - 首个请求失败或被 abort 时，不把该 `cacheKey` 标记为 warmed。
   - 后续请求仍应作为新的 warmup 请求进入 barrier。
   - 该项可作为后续补充；本阶段优先覆盖成功 warm 的主路径。

### 22.3 AgentLoopRunner executorId 单测设计

新增 AgentLoopRunner 单测：

1. **短 runtime executorId + action 唯一匹配**
   - availableExecutors 中包含：
     - `runtime-action:aircraft-01:setAircraftSpeedHeadingHeight`
   - LLM 输出：
     - `executorId: "runtime-action:aircraft-01"`
     - `executorParams.action: "setAircraftSpeedHeadingHeight"`
   - 断言返回 patch 的 executorId 被归一化为完整 catalog executorId。

2. **短 runtime executorId 多候选且无 action**
   - availableExecutors 中同一 instance 有多个 runtime-action。
   - LLM 输出：
     - `executorId: "runtime-action:aircraft-01"`
     - 无 `executorParams.action`
   - 断言 AgentLoopRunner 保持原 executorId，不猜测。

3. **短 runtime executorId + action 匹配多候选/无候选**
   - 保持原值，让后续 validator 暴露 catalog miss。
   - 该项可作为后续补充；本阶段至少覆盖无 action 多候选。

### 22.4 回归命令

```bash
npm test -- tests/llm/gateway.test.ts tests/agents/agent-loop-runner.test.ts
npm run build
./LaViCDeploy/scripts/dev/finish-check.sh --scope changed
```

### 22.5 真实日志复测

下一轮 runtime-agent 跑完后，统计冷写入响应数量：

```bash
WINDOW_START=2026-08-06T06:39:44.760Z
node - <<'NODE'
const fs = require('fs');
const start = process.env.WINDOW_START;
const rows = fs.readFileSync('/tmp/runtime-agent.llm-debug.ndjson', 'utf8')
  .trim().split(/\n/).filter(Boolean).map(JSON.parse)
  .filter((e) => e.ts >= start && e.kind === 'agent_loop');

const requests = new Map(rows
  .filter((e) => e.stage === 'request_full')
  .map((e) => [e.traceId, e]));
const bodies = rows.filter((e) => e.stage === 'http_body' && requests.has(e.traceId));
const cached = (usage) => usage.prompt_cache_hit_tokens ?? usage.prompt_tokens_details?.cached_tokens ?? 0;
const cold = bodies.filter((e) => cached(e.payload.usage ?? {}) <= 1000);
const warm = bodies.filter((e) => cached(e.payload.usage ?? {}) > 1000);
const prompt = (items) => items.reduce((n, e) => n + (e.payload.usage?.prompt_tokens ?? 0), 0);
const hit = (items) => items.reduce((n, e) => n + cached(e.payload.usage ?? {}), 0);

console.log({
  requestFull: requests.size,
  success: bodies.length,
  coldResponses: cold.length,
  warmResponses: warm.length,
  warmHitRatio: prompt(warm) ? hit(warm) / prompt(warm) : 0,
  cacheWaitStarted: rows.filter((e) => e.stage === 'cache_warm_wait_started').length,
  cacheWaitCompleted: rows.filter((e) => e.stage === 'cache_warm_wait_completed').length,
});
NODE
```

严格 catalog executorId miss 查询：

```bash
WINDOW_START=2026-08-06T06:39:44.760Z
node - <<'NODE'
const fs = require('fs');
const start = process.env.WINDOW_START;
const rows = fs.readFileSync('/tmp/runtime-agent.llm-debug.ndjson', 'utf8')
  .trim().split(/\n/).filter(Boolean).map(JSON.parse)
  .filter((e) => e.ts >= start && e.kind === 'agent_loop');
const requests = new Map(rows.filter((e) => e.stage === 'request_full').map((e) => [e.traceId, e]));
function stableBlock(text, title) {
  const label = `TaskGoal ${title}:`;
  const src = String(text || '');
  const idx = src.indexOf(label);
  if (idx < 0) return '';
  const start = idx + label.length;
  const end = src.indexOf('\n\nTaskGoal ', start);
  return src.slice(start, end < 0 ? src.length : end).trim();
}
function executorIds(text) {
  return stableBlock(text, 'Available Executors').split(/\n/)
    .map((line) => /^- (.*?): action=/.exec(line)?.[1])
    .filter(Boolean);
}
const misses = [];
const seen = new Set();
for (const row of rows.filter((e) => e.stage === 'response_full')) {
  if (seen.has(row.traceId)) continue;
  seen.add(row.traceId);
  const req = requests.get(row.traceId);
  if (!req) continue;
  const content = row.payload?.content ?? row.payload?.choices?.[0]?.message?.content;
  if (!content) continue;
  let parsed;
  try { parsed = JSON.parse(content); } catch { continue; }
  const available = new Set(executorIds(req.payload?.stablePrefix));
  for (const patch of parsed.patches ?? []) {
    const refs = [
      patch.executorId,
      patch.changes?.executorId,
    ].filter((value) => typeof value === 'string');
    for (const ref of refs) {
      if (!available.has(ref)) {
        misses.push({ traceId: row.traceId, taskGoalId: patch.taskGoalId, executorId: ref });
      }
    }
  }
}
console.log({ exactCatalogMisses: misses.length, misses });
NODE
```

预期：

- `coldResponses <= 4`，对应 4 个 role/cacheKey 的首个 warmup 响应。
- `warmHitRatio >= 0.75`。
- `cacheWaitStarted` 与 `cacheWaitCompleted` 可解释等待过的同 cacheKey 请求。
- `exactCatalogMisses = 0`。

## 23. TaskGoal AgentLoop 十三阶段动态 payload 二次压缩验证

### 23.1 目标

验证 AgentLoopRunner 在不改变 stable prefix、executor catalog 和输出契约的前提下，对动态 prompt 段进行二次压缩，降低 `Current World State/Recent Events/Session Memory` 的 miss token 成本。

本阶段基线来自最近一次 runtime-agent 运行：

```text
window: 2026-08-06 15:08:53-15:19:50 Asia/Shanghai
request_full: 100
successful usage responses: 90
cache hit ratio: 73.53%
cached <= 1000 cold rows: 0
avg dynamic/user chars: 6,079
Current World State avg chars: 2,225
Recent Events avg chars: 1,331
Session Memory avg chars: 629
http_body_error timeout: 7
catalog exact executorId misses: 0
```

### 23.2 AgentLoopRunner 单测设计

新增或扩展 `runtime-agent/tests/agents/agent-loop-runner.test.ts`：

1. **Current World State prompt compact**
   - 输入 `worldStateSummary` 包含平台、目标、sensor、resource、command ack 的冗余字段。
   - 断言 prompt 中 `# Current World State` 是 compact JSON。
   - 断言保留：
     - `recordSig`
     - `simTime`
     - `viewRole`
     - `counts`
     - `scope`
     - 平台 `id/agentId/status/position`
     - 目标 `fireSourceId/detectedBy/location`
   - 断言删除：
     - `displayName`
     - `targetAliases`
     - `sensorCorePlugin`
     - 无决策价值的长插件/别名字段。

2. **Recent Events prompt compact**
   - 输入聚合后的 `target_updated` 事件，包含：
     - `recentEventIds`
     - `firstEventId`
     - `lastEventId`
     - `sourceSubsystem`
     - `sensorId`
     - `entityId`
     - `latestLocation`
     - `latestSensorLocation`
     - `latestDistance`
   - 断言保留持续观测判定所需字段：
     - `type`
     - `count`
     - `firstTickId`
     - `lastTickId`
     - `sourceAgentId`
     - `detectedBy`
     - `targetId`
     - `fireSourceId`
     - `latestLocation`
     - `latestSensorLocation`
     - `latestDistance`
   - 断言删除 `recentEventIds/sourceSubsystem/sensorId/entityId`。

3. **数值固定精度**
   - 输入高精度经纬度、高度、距离、置信度。
   - 断言：
     - `lon/lat` 保留到 6 位小数。
     - `hgt/alt/height/distance/rangeMeters` 保留到 1 位小数。
     - `confidence` 保留到 3 位小数。
   - 目标是降低高频浮点抖动造成的 dynamic token miss。

4. **Session Memory 兼容性**
   - JSON Session Memory 继续压缩 active todo executor 引用。
   - 非 JSON Session Memory 保持原样。
   - active todos 不把完整长 runtime executorId 写入 prompt。

### 23.3 回归命令

```bash
npm test -- tests/agents/agent-loop-runner.test.ts
npm test -- tests/llm/gateway.test.ts tests/agents/agent-loop-runner.test.ts
npm run build
./LaViCDeploy/scripts/dev/finish-check.sh --scope changed
```

### 23.4 真实日志复测

下一轮 runtime-agent 跑完后，按最近一轮 request cluster 统计：

```bash
node - <<'NODE'
const fs = require('fs');
const readline = require('readline');
const file = '/tmp/runtime-agent.llm-debug.ndjson';
const reqs = [];
(async () => {
  const rl = readline.createInterface({ input: fs.createReadStream(file), crlfDelay: Infinity });
  for await (const line of rl) {
    let e; try { e = JSON.parse(line); } catch { continue; }
    if (e.kind === 'agent_loop' && e.stage === 'request_full') {
      reqs.push({ ts: e.ts, traceId: e.traceId, stable: e.payload?.stablePrefixHash });
    }
  }
  reqs.sort((a,b) => a.ts.localeCompare(b.ts));
  const clusters = [];
  let cur = [];
  for (const row of reqs) {
    if (!cur.length) { cur = [row]; continue; }
    const gap = Date.parse(row.ts) - Date.parse(cur[cur.length - 1].ts);
    if (gap > 60000) { clusters.push(cur); cur = [row]; } else cur.push(row);
  }
  if (cur.length) clusters.push(cur);
  const latest = clusters.at(-1) ?? [];
  console.log({ start: latest[0]?.ts, end: latest.at(-1)?.ts, count: latest.length });
})();
NODE
```

对该窗口统计 token 和动态段：

```bash
WINDOW_START=<latest-start-iso>
WINDOW_END=<latest-end-plus-1m-iso>
node - <<'NODE'
const fs = require('fs');
const readline = require('readline');
const start = Date.parse(process.env.WINDOW_START);
const end = Date.parse(process.env.WINDOW_END);
const file = '/tmp/runtime-agent.llm-debug.ndjson';
function cached(u) {
  return u?.prompt_cache_hit_tokens ?? u?.prompt_tokens_details?.cached_tokens ?? 0;
}
function section(text, title) {
  const src = String(text || '');
  const headings = [...src.matchAll(/^# (.+)$/gm)];
  const index = headings.findIndex((match) => match[1] === title);
  if (index < 0) return '';
  const s = (headings[index].index ?? 0) + headings[index][0].length;
  const e = headings[index + 1]?.index ?? src.length;
  return src.slice(s, e).trim();
}
function avg(values) {
  return values.length ? Math.round(values.reduce((a, b) => a + b, 0) / values.length) : 0;
}
(async () => {
  const requests = new Map();
  const bodies = [];
  const errors = [];
  const rl = readline.createInterface({ input: fs.createReadStream(file), crlfDelay: Infinity });
  for await (const line of rl) {
    let e; try { e = JSON.parse(line); } catch { continue; }
    const ts = Date.parse(e.ts || '');
    if (ts < start || ts > end || e.kind !== 'agent_loop') continue;
    if (e.stage === 'request_full') requests.set(e.traceId, e);
    if (e.stage === 'http_body') bodies.push(e);
    if (e.stage === 'http_body_error') errors.push(e);
  }
  const successful = bodies.filter((row) => requests.has(row.traceId));
  const prompt = successful.reduce((n, row) => n + (row.payload.usage?.prompt_tokens ?? 0), 0);
  const hit = successful.reduce((n, row) => n + cached(row.payload.usage ?? {}), 0);
  const dynamic = [...requests.values()].map((row) => String(row.payload?.dynamicPayload ?? ''));
  console.log({
    requestFull: requests.size,
    success: successful.length,
    httpBodyError: errors.length,
    cacheHitRatio: prompt ? hit / prompt : 0,
    coldRows: successful.filter((row) => cached(row.payload.usage ?? {}) <= 1000).length,
    avgDynamicChars: avg(dynamic.map((text) => text.length)),
    currentWorldStateAvgChars: avg(dynamic.map((text) => section(text, 'Current World State').length)),
    recentEventsAvgChars: avg(dynamic.map((text) => section(text, 'Recent Events').length)),
    sessionMemoryAvgChars: avg(dynamic.map((text) => section(text, 'Session Memory').length)),
  });
})();
NODE
```

预期：

- `cacheHitRatio >= 0.80`。
- `avgDynamicChars < 5000`。
- `currentWorldStateAvgChars < 1700`。
- `recentEventsAvgChars < 900`。
- `sessionMemoryAvgChars < 600`。
- `coldRows = 0`。
- `httpBodyError <= 2` 作为观察目标；若仍超标，下一阶段切换到 provider 并发与 timeout 调度优化。

## 24. TaskGoal AgentLoop 十四阶段 Current World State 瘦身验证

### 24.1 目标

验证 Phase 14 在 Phase 13 已生效的基础上，继续压缩 `Current World State`，把 cache hit 从 `79.92%` 推到稳定 `80%+`。

本阶段基线来自 Phase 13 后真实运行：

```text
window: 2026-08-06 15:54:22-15:58:39 Asia/Shanghai
request_full: 43
successful usage responses: 38
cache hit ratio: 79.92%
cached <= 1000 cold rows: 0
avg dynamic/user chars: 4,438
Current World State avg chars: 1,878
Recent Events avg chars: 469
Session Memory avg chars: 478
http_body_error timeout: 2
catalog exact executorId misses: 0
```

### 24.2 AgentLoopRunner 单测设计

扩展 `runtime-agent/tests/agents/agent-loop-runner.test.ts`：

1. **scope 短字段**
   - 输入：
     - `scope.entityIds`
     - `scope.triggerEntityIds`
     - `scope.taskGoalIds`
   - 断言 prompt 输出：
     - `scope.ids`
     - `scope.triggerIds`
     - `scope.goalIds`
   - 断言不出现旧字段名：
     - `entityIds`
     - `triggerEntityIds`
     - `taskGoalIds`

2. **observe_fire 平台字段瘦身**
   - 输入 `viewRole: "observe_fire"`。
   - 平台包含：
     - `id`
     - `agentId`
     - `label`
     - `entitySignature`
     - `agentKeyword`
     - `runtimeActionCount`
     - `sensingInfoCount`
     - `sensing`
   - 当 `agentId === id` 时，断言输出省略 `agentId`。
   - 断言输出包含：
     - `id`
     - `kind`
     - `status`
     - `position`
     - `sensing`
   - 断言输出不包含：
     - `label`
     - `entitySignature`
     - `agentKeyword`
     - `runtimeActionCount`
     - `sensingInfoCount`

3. **agentId 差异保留**
   - 输入平台 `id !== agentId`。
   - 断言输出保留 `agentId`。
   - 目标是避免丢失跨系统 id 映射。

4. **target id 同值去重**
   - 输入 target：
     - `id === targetId`
     - `canonicalTargetId === fireSourceId`
     - `semanticId === fireSourceId`
   - 断言输出省略重复的 `targetId/canonicalTargetId/semanticId`。
   - 输入另一条 target，其 `canonicalTargetId/semanticId` 与 `fireSourceId` 不同。
   - 断言差异 id 仍保留。

5. **Recent Events 小幅去重**
   - 输入事件：
     - `canonicalTargetId === fireSourceId`
     - `semanticId === fireSourceId`
   - 断言输出省略重复 canonical/semantic 字段。
   - 断言仍保留：
     - `type`
     - `count`
     - `lastTickId`
     - `sourceAgentId`
     - `detectedBy`
     - `targetId`
     - `fireSourceId`
     - `latestLocation`

### 24.3 回归命令

```bash
npm test -- tests/agents/agent-loop-runner.test.ts
npm test -- tests/llm/gateway.test.ts tests/agents/agent-loop-runner.test.ts
npm run build
./LaViCDeploy/scripts/dev/finish-check.sh --scope changed
```

### 24.4 真实日志复测

复用第 23 阶段统计脚本，并额外检查字段残留：

```bash
WINDOW_START=<latest-start-iso>
WINDOW_END=<latest-end-plus-1m-iso>
node - <<'NODE'
const fs = require('fs');
const readline = require('readline');
const start = Date.parse(process.env.WINDOW_START);
const end = Date.parse(process.env.WINDOW_END);
const file = '/tmp/runtime-agent.llm-debug.ndjson';
const fields = [
  'entityIds',
  'triggerEntityIds',
  'taskGoalIds',
  'runtimeActionCount',
  'sensingInfoCount',
  'entitySignature',
  'agentKeyword',
  'targetAliases',
];
(async () => {
  const dynamic = [];
  const rl = readline.createInterface({ input: fs.createReadStream(file), crlfDelay: Infinity });
  for await (const line of rl) {
    let e; try { e = JSON.parse(line); } catch { continue; }
    const ts = Date.parse(e.ts || '');
    if (ts < start || ts > end || e.kind !== 'agent_loop' || e.stage !== 'request_full') continue;
    dynamic.push(String(e.payload?.dynamicPayload ?? ''));
  }
  console.log(Object.fromEntries(fields.map((field) => [
    field,
    dynamic.filter((text) => text.includes(field)).length,
  ])));
})();
NODE
```

预期：

- `cacheHitRatio >= 0.80`，目标稳定高于 `0.805`。
- `avgDynamicChars < 4200`。
- `currentWorldStateAvgChars < 1600`。
- `recentEventsAvgChars <= 500`。
- `sessionMemoryAvgChars <= 500`。
- 旧 scope 字段名不再出现在 dynamic payload。
- `runtimeActionCount/sensingInfoCount/entitySignature/agentKeyword/targetAliases` 命中数为 `0` 或可解释为非 world state 来源。
- `coldRows = 0`。
- `httpBodyError <= 2`。

## 25. 事件空决策缓存测试

### 25.1 单元测试

1. **忽略易变字段**
   - 第一次同语义事件调用 LLM 并返回 `patches=[]`。
   - 第二次只修改 `eventId/tickId/simTime`，且间隔超过原 8 tick 语义冷却。
   - 断言 LLM 总调用数仍为 1。
   - 断言产生 `agent.run.noop_cache_hit`，并记录原始 run/tick 和当前图、目录版本。

2. **实质事件变化立即失效**
   - 第一次事件返回空决策。
   - 第二次保持语义键不变，但修改目标位置。
   - 断言再次调用 LLM，不产生空决策缓存命中。

3. **TaskGoal 图变化失效**
   - 空决策后修改 TaskGoal 图 revision。
   - 断言同一事件不能复用旧 revision 的缓存。

4. **执行器目录变化失效**
   - 空决策后刷新 executor catalog version。
   - 断言同一事件不能复用旧目录版本的缓存。

5. **非空或失败结果不缓存**
   - LLM 返回 TaskGoalPatch 或运行失败。
   - 断言后续同语义事件仍可进入 LLM。

### 25.2 回归命令

```bash
npm test -- tests/runtime/agent-orchestrator.test.ts
npm test
npm run build
./LaViCDeploy/scripts/dev/finish-check.sh --scope changed
```

### 25.3 真实日志验收

下一轮森林火灾运行按角色统计 `request_full` 和空输出，并统计：

```text
agent.run.noop_cache_hit
agent.run.semantic_deduped
agent.run.deterministic_noop
```

验收目标：

- `observe_fire request_full <= 20`；
- 全轮 LLM 请求相对本轮 375 次降低至少 85%；
- 稳定回波阶段连续命中 `agent.run.noop_cache_hit`；
- 火源位置、TaskGoal revision 或执行器目录变化后，下一个对应事件可以立即进入 LLM；
- TaskGoal 生成数量和时序证据成功率不低于本轮。
