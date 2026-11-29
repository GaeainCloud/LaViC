# Runtime-Agent TaskGoal v2 实现计划

基于 `07-multi-agent-taskgoal-detailed-design.md` 和 `08-multi-agent-taskgoal-test-design.md`，按 Phases 顺序完整实现所有功能。

## 实现顺序

按设计文档 7 Phase 分步实施，每个 Phase 包含对应的 DEV 任务卡。

---

## Phase 1: Schema 与 Parser 并行落地 (DEV-01)

### 1.1 新增文件

**`src/agents/agent-contract.ts`** — AgentContract Zod schema
- `AuthorityLevel`、`TaskGoalOperation`、`InputPolicy` 类型
- `agentContractSchema`（按设计文档 4.1 节）
- snake_case → camelCase 映射表

**`src/agents/agent-md-loader.ts`** — Agent.md 加载器
- 扫描 `.agents/*/agent.md` 和 `.agents/*.md`
- 使用 `gray-matter` 解析 frontmatter
- snake_case → camelCase 映射
- `sourceHash`：SHA-256 of raw file content
- `promptBody`：正文内容
- 返回 `AgentContract[]` + 结构化错误

### 1.2 测试文件

**`tests/agents/agent-md-loader.test.ts`** — 8 用例 (AG-01 ~ AG-08)

### 1.3 Fixture 文件

```
tests/fixtures/taskgoal/agents/frontline-valid.md
tests/fixtures/taskgoal/agents/coordinator-valid.md
tests/fixtures/taskgoal/agents/supervisor-valid.md
tests/fixtures/taskgoal/agents/missing-agent-id.md
tests/fixtures/taskgoal/agents/invalid-authority.md
tests/fixtures/taskgoal/agents/empty-body.md
```

### 1.4 集成点
- 不修改 `src/workspace/loader.ts`、`src/schemas/agent-spec.ts`
- 旧加载路径完全保留，新 loader 为独立模块

---

## Phase 2: ExecutorCatalog Store (DEV-02)

### 2.1 新增文件

**`src/runtime/executor-catalog.ts`** — ExecutorCatalog
- `executorCatalogEntrySchema` + `executorCatalogResponseSchema`
- `ExecutorCatalogStore` 类：
  - `refreshFromControlPlane(recordSig, tickId)`
  - `refreshFromFastExecutorRegistry(registry, recordSig, tickId)`
  - `getAvailable(executorId)`
  - `filterByPolicy(agentContract)`
  - `version()` → catalogVersion
- `validateExecutorParams(entry, params)` — 最小校验

### 2.2 测试文件

**`tests/runtime/executor-catalog.test.ts`** — 8 用例 (EX-01 ~ EX-08)

### 2.3 Fixture 文件

```
tests/fixtures/taskgoal/executor-catalog/catalog-valid.json
tests/fixtures/taskgoal/executor-catalog/catalog-invalid-param-schema.json
tests/fixtures/taskgoal/executor-catalog/catalog-high-risk.json
```

---

## Phase 3: TaskGoalGraph + PermissionArbiter (DEV-03 + DEV-04)

### 3.1 DEV-03: TaskGoalGraph

**`src/runtime/task-goal-types.ts`** — TaskGoal 类型定义
- `taskGoalStateSchema` (11 states)
- `taskGoalTriggerSchema` (discriminated union)
- `taskGoalSchema`
- `taskGoalPatchSchema` (discriminated union of create/update/cancel)

**`src/runtime/task-goal-graph.ts`** — TaskGoal 状态机
- `TaskGoalGraph` class：
  - `revision()` → number
  - `list(filter?)` → TaskGoal[]
  - `get(taskGoalId)` → TaskGoal | undefined
  - `applyPatch(input)` → TaskGoalApplyResult
  - `markState(input)` → TaskGoalApplyResult
- 状态转移合法性检查
- Dependency cycle detection
- Revision check (optimistic locking)

**`src/runtime/task-goal-validator.ts`** — TaskGoal 校验
- Executor 存在/可用检查
- Param schema 校验
- Dependency 合法性
- Single-use executor 冲突

**`tests/runtime/task-goal-graph.test.ts`** — 10 用例 (TG-01 ~ TG-10)

### 3.2 DEV-04: PermissionArbiter

**`src/runtime/permission-arbiter.ts`** — 权限裁决
- `PermissionDecision` union type
- `ApprovalTaskPayload` interface
- `PermissionArbiter` class：
  - `evaluate(agentContract, patch, existingTaskGoal?, context)` → PermissionDecision

**`tests/runtime/permission-arbiter.test.ts`** — 10 用例 (PA-01 ~ PA-10)

---

## Phase 4: ApprovalTaskClient (DEV-05)

### 4.1 新增文件

**`src/runtime/approval-task-client.ts`** — 审批客户端
- `ApprovalTaskClient` interface
- `InMemoryApprovalTaskClient` class

### 4.2 测试文件

**`tests/runtime/approval-task-client.test.ts`** — 6 用例 (AP-01 ~ AP-06)

---

## Phase 5: AgentLoopRunner + AgentRunRecord (DEV-06)

### 5.1 新增文件

**`src/agents/agent-run-record.ts`** — AgentRunRecord 类型

**`src/agents/agent-loop-runner.ts`** — Agent Loop Runner
- 组装输入视图（按 `inputPolicy` 裁剪）
- 调用 LLM
- 解析结构化输出为 `TaskGoalPatch[]`
- 写入 `AgentRunRecord`

### 5.2 测试文件

**`tests/agents/agent-loop-runner.test.ts`** — 7 用例 (LR-01 ~ LR-07)

### 5.3 测试 Helper

**`tests/helpers/taskgoal-fakes.ts`** — 所有 fake/helper 函数
- `createAgentContract(overrides)`
- `createTaskGoal(overrides)`
- `createTaskGoalPatch(overrides)`
- `createExecutorCatalogEntry(overrides)`
- `FakeApprovalTaskClient`
- `FakeAgentLoopLlmProvider`
- `createRuntimeSnapshot(overrides)`

---

## Phase 6: Orchestrator + SessionJournal + Shadow Mode (DEV-07)

### 6.1 新增文件

**`src/runtime/session-journal.ts`** — Session Journal
- 13 种 journal event 类型
- NDJSON append
- Replay 构建

**`src/runtime/agent-orchestrator.ts`** — Agent Orchestrator
- 事件驱动 AgentRun 选择
- redirect/replan/human_required 处理
- 并行 frontline，串行 coordinator/supervisor

### 6.2 修改文件

**`src/runtime/runtime-manager.ts`** — 集成点
- Phase 5: 只读接入（加载 contracts + catalog，暴露 state API）
- Phase 6: Shadow mode（TaskGoal 生成/验证/journal，不 dispatch）
- 不修改 `TodoScheduler` 行为
- Feature flag: `taskGoalRuntime.enabled` / `taskGoalRuntime.mode`

### 6.3 测试文件

**`tests/runtime/agent-orchestrator.test.ts`** — 8 用例 (OR-01 ~ OR-08)
**`tests/runtime/runtime-manager-taskgoal-shadow.test.ts`** — 6 用例 (RM-01 ~ RM-06)

---

## Phase 7: Replay (DEV-08)

### 7.1 功能

在 `session-journal.ts` 中实现完整的 replay 功能

### 7.2 测试文件

**`tests/runtime/session-journal-replay.test.ts`** — 5 用例 (RP-01 ~ RP-05)

### 7.3 Fixture 文件

```
tests/fixtures/taskgoal/journal/taskgoal-session.ndjson
tests/fixtures/taskgoal/journal/taskgoal-session-corrupted.ndjson
```

---

## 验收标准

每个 Phase 完成时：
- `npm run build` 通过
- 该 Phase 新增 P0 单元测试全部通过
- 受影响旧测试不回归
- 新旧契约差异写入设计文档
