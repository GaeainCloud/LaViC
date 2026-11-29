# runtime-agent 输出 Token 与 Reasoning 优化开发记录

## 1. 背景与目标

`runtime-agent` 的 prompt cache 已经把主要输入优化方向从“重复发送稳定上下文”推进到“稳定前缀命中 + 动态载荷裁剪”。随着输入 cache hit ratio 提升，输出侧逐渐成为新的主要成本和延迟来源。

历史实测中，TaskGoal AgentLoop 的 `reasoning_tokens / completion_tokens` 长期处于约 `88%～94%`。2026-08-15 对本机最新 `/tmp/runtime-agent.llm-debug.ndjson` 尾部窗口复核：

```text
successful http_body rows: 33
completion tokens:         87,908
reasoning tokens:          84,752
reasoning ratio:            96.41%
max completion/call:        6,308
p50 completion/call:        2,057
```

这说明当前高 completion 并非主要来自最终 JSON，而是 provider thinking/reasoning。Prompt cache 只复用输入前缀，不复用模型输出，因此该问题需要独立治理。

本开发记录的目标：

- 把 completion 拆分为 `reasoningTokens` 与 `visibleCompletionTokens`，避免把隐藏推理误判为业务输出。
- 为 OpenAI-compatible gateway 增加显式、可回滚的输出控制。
- 对已确认支持 thinking 开关的 provider 做能力门控，不向未知 provider 盲发私有参数。
- 保持严格 JSON 输出的完整性；任何 token cap 都必须同时观察 `finish_reason=length` 和解析失败率。
- 每轮先记录方案、基线和验收标准，再修改代码。

## 2. 指标口径

统一采用以下定义：

```text
promptTokens             = provider usage.prompt_tokens
cachedPromptTokens       = provider 报告的缓存命中输入
uncachedPromptTokens     = max(promptTokens - cachedPromptTokens, 0)
completionTokens         = provider usage.completion_tokens
reasoningTokens          = min(completionTokens, usage.completion_tokens_details.reasoning_tokens)
visibleCompletionTokens  = max(completionTokens - reasoningTokens, 0)
reasoningRatio           = reasoningTokens / completionTokens
rawOutputRatio           = completionTokens / (promptTokens + completionTokens)
effectiveOutputRatio     = completionTokens / (uncachedPromptTokens + completionTokens)
```

`cachedPromptTokens` 是 `promptTokens` 的子集，报表不得把两者相加。优化输入缓存后 `effectiveOutputRatio` 上升是正常的分母效应，必须结合 completion 的绝对值与 reasoning ratio 判断。

## 3. 当前实现问题

### 3.1 Reasoning 只存在于原始日志

`LlmGateway` 会把 provider 原始 usage 写入 debug log，但 `OpenAiCompatibleUsage`、`LlmUsageRecord` 和 benchmark report 未保存 `completion_tokens_details.reasoning_tokens`。常规报表只能看到 completion 总数，无法判断最终 JSON 与隐藏推理各占多少。

### 3.2 Gateway 没有输出控制

当前 Chat Completions request 只包含 `model/temperature/response_format/messages`。没有：

- provider thinking mode；
- `max_tokens`；
- completion 截断的结构化观测。

Prompt 中对 `notes` 的长度限制已经明显压缩最终可见文本，但无法关闭或降低 provider 内部推理。

### 3.3 Provider 兼容能力不同

`openai-compatible` 只是传输协议标签，不代表所有服务都接受相同扩展字段。本轮采用以下原则：

- `max_tokens` 只在用户显式配置时发送。
- thinking 开关支持 `auto/provider-default/enabled/disabled`。
- `auto` 只对代码已识别且官方接口已确认支持的 DeepSeek V4 Chat Completions 请求发送 `thinking: { type: "disabled" }`；未知 endpoint 等价于 `provider-default`。
- 用户可设置 `provider-default` 完全恢复 provider 默认行为。

DeepSeek V4 官方 Chat Completions 文档说明 `thinking.type` 支持 `enabled/disabled`，默认 `enabled`；`max_tokens` 包含生成输出，usage 会返回 `completion_tokens_details.reasoning_tokens`。

官方参考：

- <https://api-docs.deepseek.com/api/create-chat-completion>
- <https://api-docs.deepseek.com/guides/reasoning_model>
- <https://api-docs.deepseek.com/guides/json_mode/>

## 4. 分阶段优化方案

### Phase 1：Reasoning Telemetry 与能力门控

本轮实施：

1. 扩展 provider usage 和 `LlmUsageRecord`：
   - `reasoningTokens`
   - `visibleCompletionTokens`
   - `reasoningRatio`
2. benchmark 按 scenario 和 tick 聚合 reasoning/visible completion，并在文本与 JSON 报表中展示。
3. `llm` 配置增加：
   - `thinkingMode?: "auto" | "provider-default" | "enabled" | "disabled"`
   - `maxCompletionTokens?: number`
4. Gateway 根据 endpoint/model 做能力门控：
   - `auto + api.deepseek.com + deepseek-v4-*`：发送非思考模式。
   - 未知 provider：不发送 thinking 字段。
   - 显式 `enabled/disabled`：按用户配置发送。
5. 环境变量：
   - `RUNTIME_AGENT_LLM_THINKING_MODE`
   - `RUNTIME_AGENT_LLM_MAX_COMPLETION_TOKENS`

本轮不做：

- 不默认设置 `maxCompletionTokens`，避免 reasoning 开启时在最终 JSON 之前耗尽预算。
- 不修改 TaskGoal 业务 prompt、executor 选择规则或事件路由。
- 不更换模型。

验收：

- reasoning token 能从 provider usage 正确解析，且不大于 completion token。
- provider 未返回 reasoning details 时，reasoning 为 0、visible completion 等于 completion。
- DeepSeek V4 auto 模式发送 `thinking.type=disabled`。
- 未知 OpenAI-compatible endpoint 的 auto 模式不发送 thinking。
- 显式 max completion 配置渲染为 `max_tokens`。
- 原有 gateway/cache barrier 测试、runtime-agent build 通过。

### Phase 2：真实运行 A/B

固定同一场景、模型、输入窗口，对比：

```text
A: thinkingMode=provider-default
B: thinkingMode=auto（DeepSeek V4 自动 disabled）
```

必须记录：

- request/success/timeout/without-terminal 数量；
- prompt/cached/uncached/completion/reasoning/visible token；
- reasoning ratio、平均和 p95 latency；
- `finish_reason` 分布；
- parseable response、non-empty patch、validator reject 数；
- 最终命令质量与安全审查结果。

进入下一阶段的门槛：

- reasoning tokens 相比 A 下降至少 80%；
- JSON parse success 不下降；
- TaskGoal 有效 patch 比例无显著退化；
- timeout 不增加。

### Phase 3：Stage 级输出预算

在 Phase 2 证明非思考模式质量可接受后，再引入 stage 级预算。初始建议只针对短结构化输出：

```text
todo:       768～1024
task_goal:  1536～2048
proposal:   2048
review:     1536
```

若出现 `finish_reason=length`、JSON parse error 或 patch 尾部截断，立即回滚 cap；不得通过文本修复猜测被截断的执行命令。

### Phase 4：确定性 No-op 与模型分层

- 对无状态变化、无失败反馈、无待处理目标的请求在进入 LLM 前直接 NOOP。
- 对只需 schema 映射的 stage 使用非 reasoning/更小模型。
- 对复杂 replan、安全冲突和失败恢复保留 reasoning 模式。

## 5. 回滚策略

配置级回滚：

```json5
llm: {
  thinkingMode: "provider-default"
}
```

完整撤销输出 cap：删除 `maxCompletionTokens` 或对应环境变量。

回滚后 telemetry 继续保留，确保可以比较回滚前后的 reasoning、visible completion 和错误率。

## 6. 修改记录

### 2026-08-15 Phase 1

状态：代码与本地自动化测试已完成，等待真实 provider A/B。

计划修改：

- `runtime-agent/src/llm/usage-telemetry.ts`
- `runtime-agent/src/llm/types.ts`
- `runtime-agent/src/llm/gateway.ts`
- `runtime-agent/src/prompt/prompt-renderer.ts`
- `runtime-agent/src/schemas/runtime.ts`
- `runtime-agent/src/index.ts`
- `runtime-agent/src/demo/benchmark/token-tracker.ts`
- `runtime-agent/src/demo/benchmark/report.ts`
- 对应 Vitest 测试

完成后在本节追加实际测试结果和剩余风险，不覆盖历史记录。

实际完成：

- usage telemetry 增加 `reasoningTokens/visibleCompletionTokens/reasoningRatio/finishReason`。
- 同时兼容 `prompt_tokens_details.cached_tokens` 和 DeepSeek `prompt_cache_hit_tokens`。
- benchmark 文本与 JSON 报表增加 reasoning、visible completion 和 reasoning ratio。
- Gateway 增加 capability-gated thinking mode：
  - `auto` 仅对 `api.deepseek.com + deepseek-v4-*` 自动发送 `thinking.type=disabled`。
  - 未知 endpoint 不发送 thinking 字段。
  - `provider-default` 可回退到 provider 默认行为。
- 增加可选 `maxCompletionTokens -> max_tokens`，本轮默认未设置 cap。
- 增加环境变量入口：
  - `RUNTIME_AGENT_LLM_THINKING_MODE`
  - `RUNTIME_AGENT_LLM_MAX_COMPLETION_TOKENS`

自动化验收：

```text
npm test
Test Files: 51 passed
Tests:      336 passed

npm run build
result: passed
```

剩余风险与下一步：

- 本轮没有发起收费的真实 provider A/B 请求；reasoning 降幅和 TaskGoal 决策质量需要在 Phase 2 运行窗口验证。
- 如果非思考模式导致复杂 replan 质量下降，应改为 stage/trigger 级模式选择，而不是全局恢复高 reasoning。
- 在真实 A/B 证明 JSON 完整性前，不启用默认 `maxCompletionTokens`。

### 2026-08-17 Phase 2 真实运行复核

本轮 `sr_forest_fire_example` 运行共记录 109 个请求、107 个成功响应：

```text
thinkingMode:                  disabled (109 / 109)
reasoning tokens:              0
completion tokens:             28,968
average completion/call:       271
p50 completion/call:           255
max completion/call:           604
prompt cache hit ratio:         86.32%
JSON parse success:             107 / 107
finish_reason:                  stop (107 / 107)
```

与优化前样本相比，平均 completion 下降约 89.8%，reasoning ratio 从 96.41% 降至 0，且没有 `length` 截断或 JSON 解析退化，输出侧指标通过 Phase 2 门槛。

业务质量门槛未通过：17 个飞机指派 patch 全部校验失败。根因属于 TaskGoal 业务建模、资源上下文裁剪和参数契约，不是输出 token 截断。后续治理见 [runtime-agent TaskGoal 质量优化开发记录](./runtime-agent-taskgoal-quality-optimization-development-design.md)。
