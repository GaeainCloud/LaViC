# 测试设计 - Runtime-Agent Multi-Agent TaskGoal

更新时间：2026-06-16

对应开发文档：`runtime-agent/docs/07-multi-agent-taskgoal-detailed-design.md`

## 1. 测试范围

本测试设计覆盖 TaskGoal v2 架构的开发、联调和验收路径，目标是让 Codex 可以按阶段直接补测试并判断是否完成。

范围内：

- `Agent.md` frontmatter 到 `AgentContract` 的解析和错误报告。
- `ExecutorCatalog` 解析、缓存、版本 hash、参数 schema 校验。
- `TaskGoal` / `TaskGoalPatch` schema、状态机、revision、依赖与环检测。
- `PermissionArbiter` 权限矩阵和 human_required payload。
- `ApprovalTaskClient` 接口与 in-memory fake。
- `AgentLoopRunner` 结构化输出校验、失败分类、输入视图裁剪。
- `AgentOrchestrator` 事件触发、redirect、approval、replan。
- `SessionJournal` append/replay。
- RuntimeManager shadow mode 集成不破坏旧 TODO/fast-slow pipeline。

范围外：

- 真实任务系统 API 端到端审批。
- 真实 gaeactor 物理仿真效果。
- 大规模长稳压测。
- 多进程 Agent 隔离。

范围外内容必须在交付注释中标为未覆盖风险，不得当作已验证。

## 2. 测试命令

常规命令：

```bash
cd runtime-agent
npm run build
npm test
```

定向命令：

```bash
cd runtime-agent
npx vitest run tests/agents/agent-md-loader.test.ts
npx vitest run tests/runtime/executor-catalog.test.ts
npx vitest run tests/runtime/task-goal-graph.test.ts
npx vitest run tests/runtime/permission-arbiter.test.ts
npx vitest run tests/runtime/approval-task-client.test.ts
npx vitest run tests/agents/agent-loop-runner.test.ts
npx vitest run tests/runtime/agent-orchestrator.test.ts
npx vitest run tests/runtime/session-journal-replay.test.ts
npx vitest run tests/runtime/runtime-manager-taskgoal-shadow.test.ts
```

最低验收命令：

```bash
cd runtime-agent
npm run build
npx vitest run tests/agents tests/runtime
```

如果依赖未安装，先执行项目内安装：

```bash
cd runtime-agent
npm install
```

不要求全仓库 clean build、Docker 重建或真实仿真联调，除非 issue 明确要求。

## 3. Fixtures 与测试工具

建议新增目录：

```text
runtime-agent/tests/fixtures/taskgoal/
  agents/
    frontline-valid.md
    coordinator-valid.md
    supervisor-valid.md
    missing-agent-id.md
    invalid-authority.md
    empty-body.md
  executor-catalog/
    catalog-valid.json
    catalog-invalid-param-schema.json
    catalog-high-risk.json
  journal/
    taskgoal-session.ndjson
    taskgoal-session-corrupted.ndjson
```

建议新增测试 fake：

```text
runtime-agent/tests/helpers/taskgoal-fakes.ts
```

Fake 内容：

- `createAgentContract(overrides)`
- `createTaskGoal(overrides)`
- `createTaskGoalPatch(overrides)`
- `createExecutorCatalogEntry(overrides)`
- `FakeApprovalTaskClient`
- `FakeAgentLoopLlmProvider`
- `createRuntimeSnapshot(overrides)`

Fake 原则：

- fixture 必须模拟真实 contract shape，不允许只填测试当前断言用到的字段。
- task goal revision、catalog version、snapshot hash 必须显式传入或由 helper 稳定生成。
- fake LLM provider 必须能返回合法 JSON、非法 JSON、schema-invalid JSON 和超时错误。

## 4. 单元测试用例清单

### 4.1 Agent.md loader

| 用例ID | 场景 | 输入 | 预期 | 优先级 |
| --- | --- | --- | --- | --- |
| AG-01 | 加载合法 frontline agent | `frontline-valid.md` | 返回 `AgentContract`，snake_case 正确映射 | P0 |
| AG-02 | 缺少 `agent_id` | `missing-agent-id.md` | 抛错，错误含文件路径和 `agent_id` | P0 |
| AG-03 | authority level 非法 | `invalid-authority.md` | 抛错，错误含 `authority_level` | P0 |
| AG-04 | 正文为空 | `empty-body.md` | 抛错，不进入 registry | P0 |
| AG-05 | source hash 稳定 | 同一文件加载两次 | `sourceHash` 相同 | P1 |
| AG-06 | source hash 反映正文变化 | 修改正文但 frontmatter 不变 | `sourceHash` 改变 | P1 |
| AG-07 | input policy 默认值 | 省略 optional inputs | 默认 `taskGoals=own`、`memory=session` | P0 |
| AG-08 | 旧 AgentSpec 兼容 | 旧 workspace loader 测试 | 旧 `workspace-loader.test.ts` 不回归 | P0 |

通过条件：

- P0 全部通过。
- 错误消息可定位具体文件和字段。
- 不修改旧 `AgentSpec` 输出 shape，除非同步更新旧测试。

### 4.2 ExecutorCatalog

| 用例ID | 场景 | 输入 | 预期 | 优先级 |
| --- | --- | --- | --- | --- |
| EX-01 | 解析合法 catalog | `catalog-valid.json` | 返回 catalogVersion 与 executors | P0 |
| EX-02 | registry fallback | `FastExecutorRegistry` with two executors | 生成 system executor catalog | P0 |
| EX-03 | required 参数缺失 | schema required `speed`，params `{}` | validator rejected | P0 |
| EX-04 | type 错误 | `speed` 期望 number，输入 string | validator rejected | P0 |
| EX-05 | enum 错误 | `mode` 不在 enum | validator rejected | P0 |
| EX-06 | disabled executor | availability disabled | validator rejected | P0 |
| EX-07 | version 稳定 | 同一 catalog 两次 refresh | version/hash 相同 | P1 |
| EX-08 | availability 变化 | 同 executor disabled -> available | version/hash 改变 | P1 |

通过条件：

- 参数错误必须返回结构化 code，例如 `executor_param_required_missing`。
- disabled/temporarily_unavailable 不得进入可 dispatch TaskGoal。

### 4.3 TaskGoalGraph

| 用例ID | 场景 | 输入 | 预期 | 优先级 |
| --- | --- | --- | --- | --- |
| TG-01 | create patch | 合法 create | 生成 revision 0，状态 `queued` 或 `validating->queued` | P0 |
| TG-02 | update patch | expectedRevision 匹配 | 更新字段，revision +1 | P0 |
| TG-03 | update revision mismatch | expectedRevision 旧值 | rejected，graph revision 不变 | P0 |
| TG-04 | cancel patch | 非终态 TaskGoal | 状态 `cancelled`，revision +1 | P0 |
| TG-05 | cancel succeeded | 已 succeeded | rejected，不允许取消终态 | P0 |
| TG-06 | dependency missing | dependsOn 指向不存在 id | rejected 或 blocked，需一致定义 | P0 |
| TG-07 | dependency cycle | A depends B, B update depends A | rejected | P0 |
| TG-08 | state transition invalid | `queued -> succeeded` 未经过 executing | rejected | P1 |
| TG-09 | list filter | owner/group/state filter | 返回正确子集 | P1 |
| TG-10 | journal event | 成功 apply patch | append `task_goal.state.changed` | P0 |

通过条件：

- graph revision 只在成功变更时递增。
- 拒绝结果必须包含 code、reason。
- dependency cycle 使用确定性算法，结果不依赖 Map 插入顺序。

### 4.4 PermissionArbiter

| 用例ID | 场景 | 输入 | 预期 | 优先级 |
| --- | --- | --- | --- | --- |
| PA-01 | outputPolicy 不含 create | Agent 仅允许 update | rejected | P0 |
| PA-02 | frontline create own | ownerAgentId 等于 agentId | allowed | P0 |
| PA-03 | frontline update other owner | ownerAgentId 不同 | redirect coordinator 或 rejected | P0 |
| PA-04 | coordinator update same group | group 相同 | allowed | P0 |
| PA-05 | coordinator update cross group | group 不同 | redirect supervisor | P0 |
| PA-06 | supervisor update cross group | supervisor | allowed | P0 |
| PA-07 | high-risk executor | riskLevel high，requiresReviewFor 命中 | human_required | P0 |
| PA-08 | out of scope objective | objective 不匹配 mission scope | human_required | P1 |
| PA-09 | stale snapshot | AgentRun snapshot hash 过期 | rejected 或 human_required stale_context | P0 |
| PA-10 | payload completeness | human_required | payload 含 runId、hash、revision、catalogVersion | P0 |

通过条件：

- 权限矩阵每一行至少一个测试。
- human_required payload 不得缺少 replay 需要的上下文。

### 4.5 ApprovalTaskClient

| 用例ID | 场景 | 输入 | 预期 | 优先级 |
| --- | --- | --- | --- | --- |
| AP-01 | create approval task | human_required payload | 返回 taskId 和 created | P0 |
| AP-02 | pending result | 未设置结果 | 返回 pending | P0 |
| AP-03 | approved result | set approved | 返回 approved decidedBy | P0 |
| AP-04 | rejected result | set rejected | 返回 rejected | P0 |
| AP-05 | request_replan | set request_replan | 返回 request_replan | P0 |
| AP-06 | unknown taskId | get missing | 返回 pending 或明确 not_found，需文档固定 | P1 |

通过条件：

- fake 实现只用于测试，不写入生产任务系统假逻辑。
- payload 在 journal 中完整保存。

### 4.6 AgentLoopRunner

| 用例ID | 场景 | 输入 | 预期 | 优先级 |
| --- | --- | --- | --- | --- |
| LR-01 | 合法 JSON 输出 | Fake LLM 返回 patches | AgentRun completed | P0 |
| LR-02 | 非 JSON 输出 | Fake LLM 返回文本 | AgentRun failed，不 apply patch | P0 |
| LR-03 | schema invalid | patch 缺 op | AgentRun failed | P0 |
| LR-04 | 空 patches | patches `[]` | completed 或 failed 需固定；建议 completed with no-op | P1 |
| LR-05 | 输入视图裁剪 | Agent 只允许 own taskGoals | 不包含其他 owner TaskGoal | P0 |
| LR-06 | LLM timeout | Fake timeout | AgentRun failed，error code `llm_timeout` | P0 |
| LR-07 | source hashes | input 包含 snapshot/catalog/contract hash | AgentRunRecord 输入完整 | P0 |

通过条件：

- 所有失败都不能进入 `TaskGoalGraph.applyPatch()`。
- AgentRunRecord 状态机完整记录 started/completed/failed。

## 5. 集成测试用例清单

### 5.1 Orchestrator

| 用例ID | 场景 | 步骤 | 预期 | 优先级 |
| --- | --- | --- | --- | --- |
| OR-01 | global goal 触发 AgentRun | 注入 `global_goal.created` | 创建 supervisor/coordinator AgentRun | P0 |
| OR-02 | failed 触发 owner replan | 将 TaskGoal 标为 failed | 启动 owner AgentRun | P0 |
| OR-03 | blocked 升级 coordinator | 同一 TaskGoal 多次 blocked | 启动 coordinator AgentRun | P1 |
| OR-04 | redirect 流程 | frontline 更新 group goal | 生成 coordinator AgentRun | P0 |
| OR-05 | human_required 流程 | high-risk patch | 创建 approval task，patch escalated | P0 |
| OR-06 | approval approved | approval 返回 approved | 重新 validate 并 apply | P0 |
| OR-07 | approval stale | approval 返回时 snapshot/catalog 过期 | 不 apply，触发 replan 或 stale_context | P0 |
| OR-08 | 并行 frontline 冲突 | 两个 frontline 竞争同 executor | 进入 coordinator/supervisor 或 human_required | P1 |

### 5.2 RuntimeManager shadow mode

| 用例ID | 场景 | 步骤 | 预期 | 优先级 |
| --- | --- | --- | --- | --- |
| RM-01 | shadow mode 启动 | config `taskGoalRuntime.enabled=true, mode=shadow` | session 返回 taskGoal runtime 状态 | P0 |
| RM-02 | 旧 pipeline 不回归 | 同时运行旧 runtime-manager 测试 | 原 dispatch 行为不变 | P0 |
| RM-03 | tick 不等待 LLM | Fake LLM 延迟 2s，tickHz=1 | tick 仍推进 | P0 |
| RM-04 | catalog refresh journal | tick 中 refresh catalog | journal 有 `executor.catalog.refreshed` | P0 |
| RM-05 | shadow 不 dispatch | AgentRun 生成 TaskGoal | 不调用 control-plane dispatch | P0 |
| RM-06 | state API 可观测 | 请求 session state | 返回 contract count、catalogVersion、graphRevision | P1 |

通过条件：

- shadow mode 下真实 control-plane dispatch 调用次数保持旧逻辑，不因 TaskGoal 额外增加。
- tick 不等待 LLM 用 fake timer 或可控 promise 测试，避免真实 sleep。

## 6. Replay 测试

| 用例ID | 场景 | 输入 | 预期 | 优先级 |
| --- | --- | --- | --- | --- |
| RP-01 | 完整 replay | 一轮 tick + AgentRun + patch + dispatch ack | 重建 TaskGoalGraph 等价 | P0 |
| RP-02 | 查询因果链 | TaskGoalId | 能找到 source AgentRun 和 commandId | P0 |
| RP-03 | approval replay | human_required + approved | 重建 escalated -> queued 链路 | P0 |
| RP-04 | corrupted line | journal 中混入非法 JSON | 跳过坏行，返回 degraded | P1 |
| RP-05 | duplicate event | 同一 event 重复写入 | replay 幂等或明确 rejected | P1 |

通过条件：

- Replay 不依赖内存中的 RuntimeManager。
- Replay 不访问 CLI 或 LLM。
- Replay 输出包含 warnings，用于解释坏行或缺失事件。

## 7. 边界一致性检查

每个 PR 必须检查四面：

| 边界 | Producer | Contract | Consumer | Test |
| --- | --- | --- | --- | --- |
| Agent.md | workspace files | `AgentContract` zod schema | loader/orchestrator | `agent-md-loader.test.ts` |
| ExecutorCatalog | CLI/control-plane 或 registry fallback | `ExecutorCatalogEntry` | validator/dispatch planner | `executor-catalog.test.ts` |
| TaskGoalPatch | AgentLoopRunner | `taskGoalPatchSchema` | PermissionArbiter/Graph | `agent-loop-runner.test.ts`, `task-goal-graph.test.ts` |
| PermissionDecision | PermissionArbiter | union type | Orchestrator/ApprovalTaskClient | `permission-arbiter.test.ts` |
| ApprovalTaskPayload | PermissionArbiter | interface/schema | task system client/replay | `approval-task-client.test.ts`, replay test |
| JournalEvent | runtime modules | `SessionJournalEvent` | replay | `session-journal-replay.test.ts` |

任何字段改名必须同时更新 producer、schema、consumer 和测试 fixture。

## 8. 性能与稳定性测试

第一阶段不要求真实 2 小时长稳，但需要轻量性能边界：

| 用例ID | 场景 | 方法 | 预期 | 优先级 |
| --- | --- | --- | --- | --- |
| PF-01 | graph apply 1000 patches | 单测中循环 create/update | 不抛错，耗时 < 1s 本地参考 | P2 |
| PF-02 | permission 1000 decisions | 构造权限矩阵循环 | 不抛错，无共享状态污染 | P2 |
| PF-03 | replay 5000 events | 临时 NDJSON fixture | replay 完成，graph 正确 | P2 |
| PF-04 | tick/LLM 解耦 | Fake LLM pending promise | tick promise 可完成 | P0 |

性能阈值用于发现明显退化，不作为跨机器硬门槛。若本机性能差异导致阈值不稳定，测试应改为“操作次数可完成 + 无阻塞 LLM”。

## 9. 验收标准

P0 验收：

- `npm run build` 通过。
- 新增 P0 单元测试全部通过。
- 受影响旧测试全部通过：

```bash
cd runtime-agent
npx vitest run tests/runtime/workspace-loader.test.ts tests/runtime/todo-scheduler.test.ts tests/runtime/runtime-manager.test.ts
```

- shadow mode 不影响旧 dispatch。
- human_required payload 包含 replay 所需全部字段。
- stale snapshot/catalog/revision 不直接 apply patch。

P1 验收：

- redirect、approval、replay 主要分支覆盖。
- dependency cycle、corrupted journal、source hash 稳定性覆盖。
- state API 或 session debug 输出可观察 TaskGoal runtime 状态。

P2 验收：

- 轻量性能测试通过。
- 文档示例与 fixture 保持一致。

## 10. 测试工程师执行指导

环境准备：

```bash
cd runtime-agent
npm install
npm run build
```

执行顺序：

1. 先跑新增模块定向测试，定位实现阶段是否完成。
2. 再跑旧 runtime 回归测试，确认兼容。
3. 最后跑集成和 replay 测试，确认端到端因果链。

建议命令：

```bash
cd runtime-agent
npx vitest run tests/agents/agent-md-loader.test.ts tests/agents/agent-loop-runner.test.ts
npx vitest run tests/runtime/executor-catalog.test.ts tests/runtime/task-goal-graph.test.ts tests/runtime/permission-arbiter.test.ts
npx vitest run tests/runtime/approval-task-client.test.ts tests/runtime/agent-orchestrator.test.ts tests/runtime/session-journal-replay.test.ts
npx vitest run tests/runtime/workspace-loader.test.ts tests/runtime/todo-scheduler.test.ts tests/runtime/runtime-manager.test.ts
```

结果解读：

- schema/loader 失败通常是 contract 字段映射问题。
- graph/permission 失败通常是状态转移或权限矩阵实现问题。
- orchestrator 失败通常是事件触发或 redirect/human_required 分支没有串起来。
- runtime-manager shadow 失败如果表现为旧 dispatch 多了一次，说明 shadow mode 破坏旧 pipeline。
- replay 失败如果图状态正确但因果链缺失，说明 journal event 信息不足。

提测交接必须包含：

- 实现阶段编号。
- 改动文件列表。
- 新增测试列表。
- 执行命令和结果。
- 未接入真实 CLI/任务系统的残余风险。
- 需要独立复核的边界：Agent.md、ExecutorCatalog、TaskGoalPatch、PermissionDecision、JournalEvent。
