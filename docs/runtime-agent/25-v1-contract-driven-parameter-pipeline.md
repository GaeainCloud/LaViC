# V1 契约驱动参数链路修复设计

## 背景

当前 V1 指令链路由 runtime-agent、gaeactor-cli 和 gaeactor-hub 共同处理参数。`paramSchema` 同时承担调用参数约束和动作脚本变量约束，runtime-agent 会按字段名补参数，gaeactor-cli 会先归一化再把归一化结果提交给引擎，引擎收到后再次归一化。只要想定脚本的 `vardefs` 发生变化，三处规则就可能失配。

本轮现场问题就是这种失配：部分 `wTWpSCUl` 动作把 `targetId` 声明为脚本变量，部分旧动作只声明 `Location + LaunchWpk`。旧实现无法表达“所有发射请求都可使用 targetId，但只有部分脚本需要接收 targetId”，最终在位置解析后出现 `parameter_required` 或 `parameter_unknown`。

## 设计目标

1. 保持 V1 `/AgentExecutors`、`/AgentCommand/validate`、`/AgentCommand` 接入模式，不启用 V2。
2. 明确区分调用方输入、引擎解析结果和动作脚本参数，消除同一个 schema 的多重含义。
3. 参数解析只由 gaeactor-hub 执行；runtime-agent 和 gaeactor-cli 不再复制引擎归一化规则。
4. 目标位置始终在实际提交时从引擎实时状态解析，验证结果不能作为下一次归一化的输入。
5. 契约内容变化必须改变摘要和目录版本，禁止旧缓存静默复用。
6. 参数错误必须在动作执行前确定性拒绝，并提供可定位的阶段、字段和契约摘要。
7. 同时兼容旧发射动作和声明 `targetId` 的新发射动作。

## 契约模型

执行器契约新增以下字段，同时保留 `paramSchema` 作为 `requestSchema` 的 V1 兼容别名：

```json
{
  "contractId": "contract.agent.<agentId>.<action>.v1",
  "contractDigest": "sha256:<digest>",
  "requestSchema": {},
  "executionSchema": {},
  "resolvers": [
    {
      "source": "targetId",
      "kind": "live_agent_location",
      "target": "Location"
    }
  ],
  "paramSchema": {},
  "paramMapping": {
    "orderedParams": []
  }
}
```

- `requestSchema`：调用方允许提交的语义参数。
- `resolvers`：引擎使用实时世界状态执行的参数解析规则。
- `executionSchema`：最终动作脚本或 dynamics 实际接收的参数。
- `paramSchema`：等同 `requestSchema`，供现有 V1 客户端渐进兼容。
- `contractDigest`：对请求 schema、执行 schema、resolver、mapping、动作关键字和调度方式生成的稳定摘要。

对直接发射动作：

- `requestSchema` 接收 `targetId`，并允许调用方省略由 resolver 生成的 `Location`。
- `executionSchema` 直接来自当前动作的 `vardefs`。
- 旧动作的执行参数为 `Location + LaunchWpk`。
- 新动作的执行参数为 `targetId + LaunchWpk + Location`。

## 命令处理

gaeactor-hub 内部使用同一个准备函数完成：

```text
raw request params
  -> validate requestSchema
  -> run resolvers against live engine state
  -> project execution fields
  -> validate executionSchema
  -> build orderedParams
```

`/AgentCommand/validate` 对该过程执行 dry-run。`/AgentCommand` 必须重新使用原始请求参数执行同一过程，并立即下发动作。gaeactor-cli 不得把前一次验证返回的 `normalizedParams` 再作为提交参数，从而避免重复归一化和位置冻结。

验证和状态返回同时提供：

- `requestParams`
- `resolvedParams`
- `executionParams`
- `normalizedParams`（兼容别名，等于 `executionParams`）
- `orderedParams`
- `contractDigest`

命令可携带 `contractDigest`。若它与当前执行器契约不一致，引擎返回 `contract_stale`，调用方刷新目录后重新校验，不得使用旧契约继续执行。

## 失败分类

- `parameter_required`、`parameter_unknown`、`parameter_invalid`：确定性契约错误，动作尚未执行。
- `contract_stale`：目录缓存已过期，需要刷新契约。
- `target_unavailable`：resolver 无法从实时引擎取得存活目标，允许任务重规划。
- `action_unavailable`、`dynamics_unavailable`：执行器运行状态变化，允许刷新目录或更换执行器。
- `engine_rejected`：完成参数准备后，引擎动作接口仍拒绝执行。

参数和契约错误不得被当作已经发射后的执行失败，也不得让 LLM 对同一个不可用契约无限生成同构重试。

## 目录一致性

- catalog item 暴露 `contractDigest`。
- `catalogVersion/etag` 的计算包含 digest。
- runtime-agent 将 digest 保存到目录项和下发命令中。
- 场次重置、目录版本变化或 `contract_stale` 都必须清除旧契约缓存。
- `paramMapping.orderedParams` 中的字段必须全部存在于 `executionSchema.properties`；不符合条件的契约不得进入可用执行器目录。

## 验证矩阵

1. 旧发射契约：请求 `{targetId, LaunchWpk}`，执行参数只有 `{Location, LaunchWpk}`。
2. 新发射契约：请求 `{targetId, LaunchWpk}`，执行参数包含 `{targetId, LaunchWpk, Location}`。
3. CLI 验证后提交时仍发送原始 `targetId`，不发送验证阶段生成的位置。
4. 未声明请求字段在 request 阶段拒绝。
5. resolver 找不到目标时返回 `target_unavailable`，不进入动作执行。
6. command 携带旧 digest 时返回 `contract_stale`。
7. vardefs、resolver 或 ordered mapping 变化时，contract digest 和 catalog version 同步变化。
8. 所有 `orderedParams` 均可从 execution params 取得，不产生隐式 `null`。

## 实施范围

- gaeactor-hub：契约生成、摘要、两阶段校验、实时 resolver、状态字段。
- gaeactor-cli：协议 schema、原始参数提交、摘要透传、兼容返回。
- runtime-agent：保存 request schema 和 digest，按 request schema 生成及校验 TaskGoal 参数。
- 文档和自动化测试：覆盖新旧契约及重复归一化回归。
