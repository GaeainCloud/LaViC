# V1 Agent 规划有效性与 TaskGoal 原子提交设计

## 1. 背景与问题定义

当前 V1 的 AgentLoop 能根据最终目标、阵营可见世界状态和 TaskGoal 图生成规划，但模型直接输出完整 `TaskGoalPatch`，同时承担任务判断和图结构拼装。模型必须自行填写目标 ID、执行器 ID、批次父子关系、协调组、重试序号、依赖、执行参数和成功判据。任何一个结构字段发生漂移，整条 Action 就会在权限、图或执行器校验阶段被拒绝。

运行记录 `sr_234607419739238402` 暴露了这一问题：批次 6 完成后，执行 Agent 连续两轮生成批次 7。两轮模型调用分别耗时约 35.6 秒和 37.1 秒，但没有产生一条可下发命令。

- 已毁伤的 M901 `234267188224286798` 仍有旧 confirmed track，模型再次选择该目标，Patch 被 `coordination_target_already_assigned` 拒绝。
- 仍存活的 M901 `234267188224286744` 已有三次旧分支尝试，模型生成 `attemptNo=4`，Patch 被 `replan_attempt_limit_exceeded` 拒绝。
- 批次 milestone 与子 Action 分别提交。子 Action 全部失败后，仍留下没有可执行子节点的空批次。
- 另一个批次原计划覆盖两个目标，但只有一个子 Action 成功入图；`completionPolicy=all` 只统计已经入图的子节点，因此一个目标完成后整个批次就被错误标记成功。
- Patch 全部失败后，运行时没有立即形成一次受约束的修复提交，只能等待下一次完整模型调用；第二次调用又重复相同错误。

这类问题同时降低规划通过率、增加 token 与等待时间，并使“批次完成”不再等价于“声明的目标均被处理”。

## 2. 设计目标

### 2.1 核心目标

1. **提高首次规划通过率**：Agent 第一次输出的语义规划应有至少 95% 能在不再次调用模型的情况下形成可执行 TaskGoal。
2. **保证规划目标有效**：模型只能规划当前阵营可见、身份已解析、非本方、未终态且允许分配的目标。
3. **保证执行器有效**：模型只能选择运行时已经验证为可用、兼容、未占用且能完成参数绑定的执行器候选。
4. **保证批次完整**：一个批次声明的每个目标都必须有明确结果：创建有效 Action、已由权威证据满足，或整批拒绝。不得产生空批次或静默缺少子任务的部分批次。
5. **减少结构性模型错误**：`attemptNo`、父子关系、协调组、参数补全、资源锁和 TaskGoal ID 等确定性字段由运行时生成，模型不再自行拼装。
6. **快速处理可修复错误**：目标在模型调用期间进入终态、执行器瞬时不可用等情况由运行时确定性修复；确需模型重新判断时只提供精简错误上下文，并限制为一次修复调用。
7. **保持 Agent 决策主体不变**：继续使用现有 AgentLoop 和 workspace Agent 职责。Agent 决定打击哪些目标、采用何种方法、优先级、并行关系和暂缓理由；运行时只把该决定编译为合法 TaskGoal 图。
8. **形成可度量的规划质量闭环**：记录提议、预校验、修复、提交和下发各阶段结果，能够区分模型语义错误、候选数据错误、图结构错误和运行时竞争。

### 2.2 质量指标

| 指标 | 定义 | V1 目标 |
| --- | --- | --- |
| 首次编译通过率 | 首次 Agent 输出无需再次调用模型即可通过编译的规划数 / 总规划数 | `>= 95%` |
| 最终提交通过率 | 首次输出经过确定性修复后成功原子提交的规划数 / 总规划数 | `>= 99%` |
| 可执行 Action 比例 | 提交后能进入 `validated` 的 Action / 提交的 Action | `100%` |
| 空批次数量 | 没有 Action 或已满足目标清单的 sealed milestone | `0` |
| 终态目标重复规划数 | 已有权威终态证据仍创建新 Action 的次数 | `0` |
| 重复活动分配数 | 同一目标同时存在多个非终态叶 Action 的次数 | `0` |
| 响应后下发延迟 | 模型响应完成到首条命令下发，不含人工审批 | `<= 2` 个 runtime tick |
| 规划修复模型次数 | 同一规划提交后的模型修复调用次数 | `<= 1` |
| 目标覆盖完整率 | 批次声明目标中有 Action、终态证据或显式暂缓原因的比例 | `100%` |

## 3. 非目标

- 不引入 V2 控制面或 V2 TaskGoal 协议。
- 不替换现有 workspace、Agent 合同和 AgentLoop 调度主体。
- 不让运行时自行解释最终任务意图或决定战术优先级。
- 不使用 runtime-agent 推测毁伤、压制或目标消失；目标终态仍以引擎权威反馈为准。
- 不通过放宽 Validator 来提高表面通过率。非法目标、无效执行器和不完整批次必须继续被拒绝。
- 不把结构性规划错误转成人工审核。人工流程只由明确的任务或执行器风险策略触发。

## 4. 总体原则

### 4.1 Agent 决定语义，运行时编译结构

Agent 应回答：

- 本轮是否需要创建行动批次；
- 选择哪些候选目标；
- 每个目标采用哪个候选执行方案；
- 哪些行动并行、哪些行动有先后依赖；
- 优先级和暂缓理由；
- 任务是否已经满足，或是否需要等待新的世界事件。

运行时负责：

- 生成 `taskGoalId`、`parentTaskGoalId` 和 `coordinationGroupId`；
- 计算普通重试或恢复分支的 `attemptNo`；
- 生成并绑定 `executorId` 与规范化参数；
- 继承阶段门、最终目标和阵营范围；
- 建立 `supersedesTaskGoalId` 谱系；
- 生成批次目标清单和成功判据；
- 对整批 Patch 进行预校验并原子提交。

### 4.2 模型只引用候选 ID

模型不得从大段世界状态中自行复制实例 ID，也不得从完整执行器 schema 中拼接参数。运行时先建立本轮不可变候选集，模型只能引用候选集中的稳定 ID。

### 4.3 权威终态覆盖旧航迹

同一 canonical target 同时存在 confirmed track 和 `destroyed/removed/disabled` 权威终态时，终态具有最高优先级。旧航迹可以保留在审计信息中，但不得进入可规划目标集合。

### 4.4 规划提交必须原子化

批次 milestone 和所有子 Action 是一个提交单元。只有当批次目标清单中的每个条目都得到解释，且所有需执行 Action 均通过校验时，才写入 TaskGoal 图。

## 5. 规划流水线

```mermaid
flowchart LR
  A[阵营可见世界状态] --> B[PlanningSnapshot]
  G[TaskGoal 图与执行器目录] --> B
  B --> C[候选目标与候选执行方案]
  C --> D[AgentLoop 生成语义 PlanProposal]
  D --> E[PlanCompiler 补全确定性字段]
  E --> F[整批 Dry-run Validator]
  F -->|可确定性修复| H[Reconciler 修复]
  H --> F
  F -->|语义错误| I[一次精简 Repair Run]
  I --> E
  F -->|通过| J[原子写入 TaskGoal 图]
  J --> K[资源锁与命令下发]
  F -->|仍失败| L[记录 rejected，不留下半成品]
```

流水线使用同一个 `planningSnapshotId`，包含 `worldSnapshotHash`、`graphRevision` 和 `executorCatalogVersion`。模型响应返回后若这些版本发生变化，先执行提交前重校验，不直接使用旧快照写图。

## 6. PlanningSnapshot

### 6.1 数据结构

```ts
interface PlanningSnapshot {
  planningSnapshotId: string;
  globalGoalId: string;
  factionId: string;
  tickId: number;
  worldSnapshotHash: string;
  graphRevision: number;
  executorCatalogVersion: string;
  stageGateState: StageGatePlanningState[];
  targetCandidates: TargetPlanningCandidate[];
  executorCandidates: ExecutorPlanningCandidate[];
  activeAssignments: ActiveTargetAssignment[];
  recentOutcomeSummary: PlanningOutcomeSummary[];
}
```

Snapshot 是一次 AgentRun 的规划边界。提交阶段必须验证它与当前状态的差异，禁止把过期选择直接应用到最新图。

### 6.2 目标事实归并

运行时按以下顺序构建 canonical target facts：

1. 收集当前阵营可见的 `targets`、`terminalTargets`、`tracks` 和目标效果事件。
2. 使用 `targetId`、`canonicalTargetId`、`semanticId` 和已验证 alias 合并同一目标。
3. 若任一权威效果记录为 `destroyed`、`disabled`、`invalid`、`removed` 或 `terminal`，目标进入 `already_satisfied`，旧 track 不得把它恢复为活动目标。
4. 只有身份已解析、阵营为 `opposing`、发现状态稳定且未终态的目标进入 `eligible`。
5. 本方目标、不明阵营目标、身份未解析目标和过期目标保留在诊断区，不提供给模型作为可选目标。
6. 已有非终态叶 Action 的目标进入 `in_flight`，禁止重复分配。
7. 已达到同分支重试上限的目标进入 `recovery_required`，只提供恢复分支候选方案。

```ts
interface TargetPlanningCandidate {
  candidateId: string;
  targetId: string;
  canonicalTargetId: string;
  targetRole: string;
  identityStatus: "resolved";
  affiliation: "opposing";
  distanceMeters?: number;
  lastUpdateTick: number;
  freshness: "fresh" | "stable";
  planningState:
    | "eligible"
    | "in_flight"
    | "already_satisfied"
    | "recovery_required"
    | "ineligible";
  reasonCode?: string;
  activeTaskGoalId?: string;
  recoveryFromTaskGoalId?: string;
}
```

提供给模型的 `targetCandidates` 只包含 `eligible` 和 `recovery_required`。其他状态只以数量和简短原因汇总出现，防止已毁伤目标重新进入计划。

### 6.3 活动分配索引

运行时建立 `canonicalTargetId -> leaf TaskGoal` 索引，并忽略已经被 `supersedesTaskGoalId` 替代的历史节点。索引用于保证：

- 同一目标只有一个活动叶 Action；
- 已成功目标不再分配；
- 历史失败节点不会阻塞新恢复分支；
- 模型看到的是当前叶节点状态，而不是整条原始历史列表。

## 7. 执行方案候选

### 7.1 候选生成

运行时为每个可规划目标预先生成执行方案，而不是把全部执行器完整 schema 交给模型。候选必须满足：

1. 执行器 `availability=available`；
2. Agent 合同允许访问该执行器；
3. 资源未被其他非终态 Action 锁定；
4. 执行动作与目标角色兼容；
5. 所需目标引用、位置和固定参数能够完成绑定；
6. 规范化参数通过执行器 schema；
7. 阶段门和依赖已经满足；
8. 普通重试不复用本分支已经失败的执行器；
9. 恢复分支使用与耗尽分支不同的执行器或执行方法。

```ts
interface ExecutorPlanningCandidate {
  candidateId: string;
  targetCandidateId: string;
  executorId: string;
  executorInstanceId: string;
  engineAction: string;
  method: string;
  resourceKey: string;
  normalizedParams: Record<string, unknown>;
  successCriteria: Record<string, unknown>;
  recoveryBranch: boolean;
}
```

模型只看到与本轮候选目标有关的候选摘要，以及不透明候选 ID、执行实例、动作和方法；`executorId`、规范化参数、精确位置、完整 schema、成功判据和解析器配置只保留在运行时，避免模型复制或篡改执行字段。

### 7.2 候选排序与裁剪

每个目标最多向模型提供一个可配置数量的候选，默认 3 个。排序采用确定性规则：

1. 方法与任务阶段匹配；
2. 未在该目标重试谱系中使用；
3. 距离较近；
4. 资源无冲突；
5. executor instance ID 稳定排序。

若一个目标没有可用执行方案，目标保留为 `deferred_no_executor`，并带结构化原因。Agent 可以规划其他目标，但不得为空目标创建 Action。

## 8. Agent 输出协议

### 8.1 PlanProposal

AgentLoop 继续由原 Agent 合同和 Markdown 指令驱动，但输出从完整图 Patch 收敛为语义规划：

```json
{
  "decision": "create_batch",
  "objective": "清除仍存活的远程防空发射车",
  "executionMode": "parallel",
  "maxConcurrency": 2,
  "completionPolicy": "all",
  "assignments": [
    {
      "targetCandidateId": "target:234267188224286744",
      "executorCandidateId": "option:234267188224286744:234267188224286836:wTWpSCUl",
      "priority": 67,
      "reason": "该目标仍为稳定发现的非终态远程防空节点"
    }
  ],
  "deferredTargets": [],
  "notes": []
}
```

允许的 `decision`：

- `create_batch`：创建新的行动批次；
- `wait_for_event`：当前没有可安全执行的行动，等待指定事件；
- `goal_satisfied`：最终目标已由当前权威证据满足，请求进入收口评估；
- `goal_unachievable`：已无可行方案，请求 supervisor 评估取消或修改目标。

模型不再输出：

- `taskGoalId`；
- `parentTaskGoalId`；
- `coordinationGroupId`；
- `attemptNo`；
- `supersedesTaskGoalId`；
- 原始 `executorParams`；
- 可以由执行器契约确定的成功事件和效果字段。

这些字段由 `PlanCompiler` 从候选和图状态生成。最终形成的 TaskGoal 仍记录 `sourceAgentRunId`、Agent 决策理由和 proposal 摘要，Agent 的规划归属不会丢失。

### 8.2 决策完整性规则

`create_batch` 必须满足：

- `assignments` 非空；
- 每个 `targetCandidateId` 在本轮候选集内且不重复；
- 每个 `executorCandidateId` 属于对应目标；
- 同一 executor resource 不被批次内多个 Action 重复使用；
- `maxConcurrency` 不超过 assignment 数量和 workspace 限制；
- 所有被 Agent 声明为本批目标的对象都出现在 `assignments` 或 `deferredTargets` 中。

`wait_for_event` 必须指定等待的结构化原因，例如 `target_discovery`、`stage_gate_effect`、`executor_available` 或 `active_action_outcome`，避免无原因休眠。

## 9. PlanCompiler

`PlanCompiler` 把合法的 `PlanProposal` 编译为一个 `TaskGoalPatchSet`：

```ts
interface TaskGoalPatchSet {
  planId: string;
  sourceAgentRunId: string;
  planningSnapshotId: string;
  expectedWorldSnapshotHash: string;
  expectedGraphRevision: number;
  expectedCatalogVersion: string;
  targetManifest: TargetManifestEntry[];
  patches: TaskGoalPatch[];
}
```

### 9.1 批次目标清单

milestone 增加目标清单：

```ts
interface TargetManifestEntry {
  targetId: string;
  targetRole: string;
  disposition: "action" | "already_satisfied" | "deferred";
  actionTaskGoalId?: string;
  evidenceRef?: string;
  deferReason?: string;
}
```

`completionPolicy=all` 不再只根据已入图子节点计算，而是根据 `targetManifest` 计算：

- `action` 必须对应一个已成功或由权威终态证据满足的子 Action；
- `already_satisfied` 必须有权威终态证据；
- `deferred` 不能被计为批次完成，只能从本批目标范围中显式移出，并由后续规划继续处理。

批次目标描述与实际子节点数量不一致时禁止提交。

### 9.2 重试与恢复分支编译

普通重试由运行时继续确定性处理。模型只在重试预算耗尽、需要修改执行方案时收到 `recovery_required` 候选。

选择恢复候选后，Compiler 自动：

- 创建新的 sealed 恢复批次；
- 将 Action 挂到新批次和新 coordination group；
- 保留 `supersedesTaskGoalId` 指向旧分支叶节点；
- 在新分支中将 `attemptNo` 设为 1；
- 使用与耗尽分支不同的 executor 或 method；
- 继承目标 ID、阶段门和有效成功判据。

模型不再有机会把恢复分支误写为旧批次的 `attemptNo=4`。

### 9.3 参数编译

Compiler 使用执行器候选中的 `normalizedParams`：

- `targetId` 绑定 canonical target ID；
- `Location` 由 live target resolver 在提交和下发前刷新；
- 路径包、动作枚举和默认值来自 executor contract；
- 必填但无安全默认值的参数必须在候选生成阶段解决，否则不生成该候选；
- 模型不得覆盖契约固定参数。

## 10. Dry-run 校验与原子提交

### 10.1 校验顺序

整个 PatchSet 在副本图上按以下顺序校验：

1. Snapshot 版本和阵营范围；
2. 最终目标与阶段门；
3. 目标身份、阵营、终态和新鲜度；
4. 活动目标唯一分配；
5. 执行器存在性、可用性和资源冲突；
6. 执行参数 schema 和 live resolver；
7. 重试谱系和恢复分支；
8. 依赖存在性与环检测；
9. milestone、target manifest 和子 Action 完整性；
10. 权限与人工审批策略；
11. 所有 Action 的可派发性。

### 10.2 确定性重协调

模型响应期间状态可能变化。以下情况由运行时修复，不重新调用模型：

- 目标刚刚进入终态：manifest 条目改为 `already_satisfied` 并附证据；
- 首选执行器刚被占用：在同一目标的预计算候选中选择下一个等价方案；
- track 更新但 canonical target 未变：刷新位置和 resolver 参数；
- 图 revision 只发生与本计划无冲突的终态收口：基于新 revision 重新 dry-run；
- 模型省略可确定生成的结构字段：由 Compiler 补全。

以下情况属于语义变化，不能静默修复：

- 候选目标身份或阵营发生变化；
- 阶段门丢失；
- 所有可用执行方案消失；
- 新出现的更高优先级任务使原批次策略不再适用；
- Agent 选择了不在候选域中的目标或方案；
- 批次目标集合与 assignments/deferredTargets 无法一致解释。

### 10.3 原子提交语义

TaskGoalGraph 增加 `applyPatchSetAtomically`：

1. 在图副本上应用并校验全部 Patch；
2. 校验 target manifest 与实际子节点；
3. 预检查资源锁；
4. 全部通过后一次性替换正式图并递增 graph revision；
5. 任一失败则不修改正式图，不产生 milestone、Action 或资源锁。

提交成功后，所有 Action 已处于可继续提升到 `validated` 的状态。运行时不得先创建 milestone，再逐条尝试写入 Action。

## 11. 受约束的规划修复

### 11.1 修复层级

规划失败按以下层级处理：

1. **规范化**：补全 ID、父子关系、参数和已知别名。
2. **重协调**：处理终态目标和等价执行器替换。
3. **精简 Repair Run**：只有剩余错误涉及 Agent 语义选择时调用一次模型。
4. **拒绝并等待有效事件**：一次 Repair Run 仍失败时结束本次规划，记录结构化错误，不连续进行完整模型调用。

### 11.2 Repair Run 输入

Repair Run 不重发完整历史上下文，只提供：

- 原 PlanProposal；
- 未通过的 assignment；
- 结构化错误码；
- 最新仍可选择的 target/executor candidates；
- 已成功解释的目标摘要；
- 允许的修改动作。

Repair Run 必须复用同一 Agent，输出同一 `PlanProposal` schema。每个 `planId` 最多一次。第二次仍失败时写入 `plan.commit.rejected`，并由新的目标、效果、资源或阶段门事件重新唤醒，而不是固定 tick 重复调用。

## 12. 上下文与 token 控制

### 12.1 动态上下文

每次规划只包含：

- 最终目标与当前阶段摘要；
- eligible/recovery target candidates；
- 每个目标最多 3 个 executor candidates；
- 当前活动 Action 叶节点；
- 最近相关结果摘要；
- 本轮 PlanProposal schema。

不再包含：

- 完整终态目标列表；
- 全部执行器动作脚本和 schema；
- 已被替代的完整重试历史；
- 与当前阶段无关的 TaskGoal；
- 高频重复 target update 事件。

重试历史压缩为：

```json
{
  "targetId": "234267188224286744",
  "attempts": 3,
  "usedExecutorIds": ["...818", "...830"],
  "lastOutcome": "off_target",
  "planningState": "recovery_required"
}
```

### 12.2 稳定缓存

Agent 职责、输出 schema、阶段规则、目标角色语义和执行器方法说明放入稳定 prompt 分区。每轮变化的候选集放入动态分区，提高缓存命中率并避免完整执行器目录反复进入 uncached input。

## 13. 唤醒与调度

### 13.1 正常规划

- 上一批完成后立即创建一个 planning snapshot 并启动下一阶段 AgentRun。
- 模型响应通过 dry-run 后，最多 2 个 runtime tick 内完成 TaskGoal 原子提交和首条命令下发。
- 已存在在途 Action 时继续休眠，等待目标效果或命令失败。

### 13.2 提交失败

- 确定性可修复错误立即重协调，不等待下一 tick 的新世界事件。
- 语义错误立即执行一次 compact Repair Run。
- Repair Run 失败后进入 `planning_blocked`，记录具体错误和所需唤醒事件。
- 新的目标发现、目标终态、执行器可用性、阶段门变化或操作员修改最终目标可重新唤醒。
- 普通 `target_updated` 不得反复唤醒相同失败计划。

这样避免批次 7 中“35 秒失败、再等待并进行另一次 37 秒完整调用”的情况。

## 14. 最终目标收敛

每次原子提交前后都重新计算目标覆盖：

- 有 eligible 目标且存在方案：继续创建批次；
- 有 eligible 目标但无方案：保持最终目标 active，记录 deferred 原因；
- 没有 eligible 目标但仍有在途 Action：等待结果；
- 没有 eligible 目标、没有在途 Action，且全部预期结果由权威证据满足：唤醒 supervisor 进行最终汇总；
- 没有 eligible 目标，但最终目标仍需要尚未发现的目标类别：等待探测事件，不虚假完成。

最终汇总前再次执行证据收口，确保 TaskGoal 图、当前阵营发现目标和最终报告使用同一份终态事实。

## 15. 可观测性与页面呈现

### 15.1 新增记录

每次候选规划把紧凑审计信息写入既有 `AgentRunRecord.output.planning`，不再引入一套与 AgentRun 重复的持久化模型：

```ts
interface PlanningRunOutput {
  mode: "candidate_plan";
  status: "compiled" | "no_batch" | "rejected";
  planningSnapshotId: string;
  planId?: string;
  decision?: string;
  targetCandidateCount: number;
  executorCandidateCount: number;
  assignmentCount: number;
  compiledPatchCount: number;
  repairAttempts?: number;
  reason?: string;
}
```

原子提交结果新增 Journal 事件：

- `plan.commit.succeeded`
- `plan.commit.rejected`

### 15.2 指挥室显示

Agent 决策流中每次规划显示：

- 输入候选目标数量；
- Agent 选择后编译出的目标 Action 与执行器；
- 首次编译是否通过以及是否发生一次 Repair Run；
- 最终提交的 milestone 和 Action 数量；
- 既有模型请求面板中的耗时、Token 和缓存命中信息；
- 若失败，显示明确错误码以及是否留下图变更。

批次节点显示 `目标覆盖数 / 声明目标数`。覆盖不完整的批次不能显示为成功；原子提交失败的批次不出现在正式 TaskGoal 树中，只保留在决策审计记录里。

## 16. 本轮故障在新流程中的处理

以批次 6 完成后的状态为例：

1. 目标 `234267188224286798` 已有权威 `destroyed/removed` 证据。它进入 `already_satisfied`，不会出现在可选择目标中。
2. 目标 `234267188224286744` 仍为 stable、opposing、非终态，且旧分支三次尝试耗尽。它进入 `recovery_required`。
3. 运行时只向 Agent 提供 `744` 及其不同执行器的恢复方案候选。
4. Agent 选择目标和执行方案，不填写 `attemptNo=4`。
5. Compiler 创建批次 7，将新 Action 作为恢复分支 `attemptNo=1`，保留对旧 a3 的 `supersedesTaskGoalId`。
6. milestone 和 Action 在副本图中一起校验，通过后原子写入。
7. 下一 runtime tick 进入资源锁和命令下发。

该流程不会重复规划 `798`，不会产生空批次，也不会因旧分支 attempt 上限拒绝 `744`。

## 17. 代码修改边界

建议按以下位置实现：

- `runtime-agent/src/runtime/`
  - 新增内聚的 `planning-validity.ts`：构建 canonical target facts、活动分配索引、目标与执行方案候选，并将 PlanProposal 编译为 PatchSet。当前流水线规模不需要拆成三层空壳模块。
  - `task-goal-graph.ts`：增加副本 dry-run、target manifest 校验和 `applyPatchSetAtomically`。
  - `agent-orchestrator.ts`：把 AgentRun 输出接入 compile/reconcile/commit 流程，增加一次 Repair Run。
  - `runtime-manager-taskgoal.ts`：接入新唤醒、planning blocked 和提交后快速派发。
- `runtime-agent/src/agents/agent-loop-runner.ts`
  - 使用 PlanProposal schema；
  - 构建候选化上下文；
  - 保留原 Agent 合同、职责提示和决策记录。
- `runtime-agent/src/runtime/runtime-manager.ts` 与 legacy 指挥室页面
  - 从 AgentRun 和 plan commit journal 计算规划质量指标与批次覆盖信息。

现有 `TaskGoal`、`TaskGoalPatch`、命令账本和引擎反馈接口继续使用。新增字段保持可选，已有 session journal 可以继续读取；旧记录没有 target manifest 时按 legacy 视图展示，但不能用于新批次的原子提交。

## 18. 测试设计

### 18.1 目标候选

1. 同一目标同时有 confirmed track 和 destroyed terminal record，只产生 `already_satisfied`，不产生 eligible candidate。
2. 本方目标、身份未解析目标和过期目标不进入可选择集合。
3. 已有活动叶 Action 的目标标记为 `in_flight`。
4. 达到运行时配置的同目标重试上限且仍存活的目标标记为 `recovery_required`。

### 18.2 执行方案

1. 每个候选的参数在交给模型前已经通过 executor schema。
2. 已占用、已消耗或本谱系已失败的执行器不进入普通重试候选。
3. 恢复候选必须改变 executor 或 method。
4. 模型输入和 Proposal 不携带目标位置；V1 `wTWpSCUl` 在派发时由引擎按 `targetId` 解析位置。

### 18.3 编译与原子提交

1. 一个 milestone 和三个 Action 全部合法时一次性提交。
2. 任一 Action 非法时正式图零变更。
3. `assignments=[]` 的 create_batch 被拒绝且不创建空 milestone。
4. milestone 声明三个目标但只有两个 Action、另一个没有终态证据或 deferred 原因时整批拒绝。
5. 目标在模型调用期间毁伤时，重协调为 already_satisfied，其他 Action 仍可一起提交。
6. 图 revision 发生冲突时重新 dry-run，不重复写入。

### 18.4 重试恢复

1. attempt 1 至 3 的普通重试保持原批次和递增序号。
2. 达到运行时配置的同目标重试上限后，恢复候选生成新批次 attempt 1，并保留 supersedes 谱系。
3. 已成功或已有终态证据的目标不能创建恢复分支。
4. 同一目标不能同时存在两个活动恢复 Action。

### 18.5 调度与质量

1. 批次完成后立即启动下一次规划。
2. 模型返回后两个 tick 内提交并下发。
3. 确定性修复不调用模型。
4. Repair Run 最多一次，失败后不固定 tick 重复调用。
5. 规划指标能区分首次通过、确定性修复通过、Repair Run 通过和最终拒绝。
6. 长流程仿真中空批次数、终态目标重复规划数和重复活动分配数均为零。

## 19. 实施顺序

### 第一阶段：候选事实层

- 建立 canonical target facts；
- 实现终态优先和活动分配索引；
- 建立精简执行方案候选；
- 保持旧 TaskGoal 提交流程，先通过日志对比候选与现有模型选择。

### 第二阶段：语义 Proposal 与 Compiler

- 切换执行规划 Agent 的输出 schema；
- 编译确定性 TaskGoal 字段；
- 接入恢复分支生成和参数绑定；
- 保持指挥员阶段 milestone 语义兼容。

### 第三阶段：原子提交

- 增加 target manifest；
- 增加 PatchSet dry-run 和原子提交；
- 禁止空批次和部分批次；
- 接入资源锁预检查。

### 第四阶段：修复调用与可观测性

- 增加确定性重协调；
- 增加一次 compact Repair Run；
- 接入 AgentRun planning 审计字段、质量指标和页面显示；
- 完成长流程回放与真实引擎验收。

## 20. 验收标准

1. 复现 `798` 已毁伤但 track 仍存在的场景时，模型输入中不再出现可选择的 `798`。
2. `744` 的旧分支达到配置的重试上限后，Agent 选择恢复候选能生成新批次 attempt 1 并成功下发。
3. milestone 与子 Action 任一校验失败时，TaskGoal 图不产生任何本批节点。
4. 每个 sealed 批次都有完整 target manifest，批次完成代表 manifest 中全部目标已由 Action 或权威证据满足。
5. 模型不再输出 TaskGoal ID、父子关系、重试序号和原始执行参数。
6. 模型响应完成后，成功规划在 2 个 runtime tick 内开始命令下发。
7. 同一失败规划最多进行一次 compact Repair Run，不重复进行完整模型调用。
8. 指挥室能够显示规划首次通过率、最终提交通过率、Repair Run 次数和失败原因；确定性重分配仍由既有 TaskGoal 重规划事件单独审计。
9. 长流程真实仿真中，空批次为 0、终态目标重复规划为 0、重复活动分配为 0。
10. `runtime-agent` 构建、定向测试、全量测试、LaViC smoke 和仓库 finish-check 全部通过。

## 21. 实施记录

本轮已在 V1 legacy AgentLoop 中落地以下实现，未改变指挥员、参谋、执行人员的原有调度主体：

- 新增 `runtime-agent/src/runtime/planning-validity.ts`，在一个内聚模块内完成目标事实归并、终态优先、活动叶节点索引、恢复分支识别、执行方案候选和 PlanProposal 编译，避免为同一条短流水线拆出多层空壳模块。
- 仅对 legacy `globalGoal` 下、具有执行器目录权限的 frontline 执行 Agent 启用候选计划；任务级 faction runtime 和指挥/参谋原有 TaskGoalPatch 流程保持兼容。
- 执行 Agent 的动态输入不再重复携带完整目标、航迹和执行器 schema，只携带运行时验证后的目标候选、执行方案候选及简短阻塞统计；模型只选择候选 ID。
- 候选构建读取未受提示词数量裁剪的完整阵营证据视图，提示词仍只呈现紧凑候选摘要，避免低优先级目标因 world summary 截断而永久漏规划。
- 运行时生成批次/行动 ID、父子关系、协调组、重试序号、执行器参数、依赖、成功判据和 `targetManifest`。达到运行时配置的同目标重试上限后，有效恢复方案创建新批次、从 attempt 1 开始并保留 supersedes 谱系。
- 任何带结构化 `stageGate` 判据且尚未完成的阶段里程碑都会在候选层阻止后续行动，当前 `suppression_window` 直接复用该机制；终态证据覆盖旧 confirmed track；已有在途叶行动的目标不再重复进入候选。
- 执行器候选在进入模型输入前检查可用性、资源占用、目标动作兼容性、恢复分支执行器变化和必填参数可绑定性。
- `TaskGoalGraph.applyPatchSetAtomically` 在隔离图中校验并应用整个批次，检查 sealed milestone 的 manifest 与实际子行动完全一致；任何节点失败时正式图保持不变。
- 明确由执行器合同或风险策略要求审批的 Action 随批次原子创建，随后进入 `waiting_approval` 并登记审批任务；普通低风险行动不引入人工确认。
- 提交使用 AgentRun 开始时的 graph revision。若模型期间只有无关图变更，运行时基于当前图确定性重校验一次；仍冲突则整批拒绝。
- PlanProposal 语义或候选引用错误时，允许同一 AgentRun 进行一次精简 repair 调用；第二次仍失败即结束本轮，不进入固定 tick 重复调用。
- 当前 V1 的 compact repair 只处理模型输出解析、语义 schema 和候选引用错误。原子 dry-run 发现的权限、合同、图冲突属于运行时事实错误，整批拒绝并等待目标、资源、阶段门或图状态发生实质变化后重新唤醒，不再用同一份过期上下文调用模型。
- session journal 增加 `plan.commit.succeeded/rejected`，规划明细沿用 `AgentRunRecord.output.planning`，避免重复的 PlanAttempt 持久化结构；legacy 指挥室显示候选目标数、执行方案数、分配数、repair 次数、原子提交成功/拒绝数，并继续显示缓存命中和 token 使用。
- 硬编码审计未在规划链路和 workspace 中保留 `recordSig`、`campSig`、iffCode、实例 ID 或本次仿真目标 ID。`wTWpSCUl` 是当前 V1 引擎的目标解析动作协议，`target-identity.ts` 中的雷达、发射车、防空与固定目标词表是 V1 身份分类规则，不参与实例绑定；场景专用修复值只存在于显式命名的 `fix-scenario2-*` 运维脚本。

对应自动化覆盖了终态目标压过旧航迹、恢复分支 attempt 重置、阶段门阻断、必填参数预检、语义计划编译、一次 repair、manifest 完整性、原子回滚及 graph revision 重协调。
