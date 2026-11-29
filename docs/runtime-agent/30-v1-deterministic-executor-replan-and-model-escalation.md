# V1 TaskGoal 确定性重规划与模型升级设计

## 1. 背景

当前 V1 链路在 Action TaskGoal 进入 `replan_required` 或 `failed` 后，会直接唤醒责任 Agent。模型随后往往只是选择另一架可用平台、复制目标参数并创建下一次尝试。这类工作没有新的任务判断，却重复消耗上下文和 token；模型输出稍有漂移，还会改变目标、依赖或成功判据，造成重规划不稳定。

本轮把“同一任务目标换一个可用执行器重试”收回运行时，以确定性规则完成。模型只处理运行时无法继续机械重试的决策问题。

## 2. 设计目标

1. **重分配不调用模型**：同一目标的普通执行失败，由运行时选择另一个兼容且可用的执行器，创建下一次物理尝试。
2. **先核验目标是否已经完成**：如果世界状态已经证明目标被摧毁、失效或移除，直接把当前失败 Goal 标记为成功，不再生成新尝试。
3. **限制同一 Goal 的重规划次数**：默认每条重试链最多进行 2 次确定性重分配，即最多形成 attempt 1、2、3。不得无限生成后继 Goal。
4. **超限后由模型判断任务语义**：重试预算耗尽后，才唤醒原责任 Agent。Agent 必须根据最新世界状态选择取消当前目标，或取消旧目标并创建目标/方法发生实质变化的新分支；不得继续创建同一目标的机械重试。
5. **保持任务树和审计完整**：每次物理尝试均为新的 Action TaskGoal，通过 `supersedesTaskGoalId` 和递增的 `attemptNo` 形成重试链。旧尝试保留，界面可继续展示树结构和失败原因。
6. **并行任务互不抢占执行器**：确定性分配避开同一并行组中仍在执行的执行器，也避开该重试链已经失败过的执行器。

## 3. 非目标

- 不让运行时重新解释最终任务意图。
- 不让运行时修改目标 ID、成功判据、依赖顺序或任务优先级。
- 不把范围毁伤改成严格的精确命中判定。
- 不引入 V2 接入模式。

## 4. 状态机

失败 Action 的处理顺序固定如下：

```mermaid
flowchart TD
  A[Action 进入 replan_required/failed] --> B{目标终态证据已满足?}
  B -- 是 --> C[原 Goal 直接 succeeded]
  B -- 否 --> D{确定性重规划次数未超限?}
  D -- 否 --> H[升级给责任 Agent]
  D -- 是 --> E{存在兼容且可用的新执行器?}
  E -- 暂时不可用 --> F[保持等待并在后续 tick 重试]
  E -- 是 --> G[创建下一 attempt 并取消旧 attempt]
  E -- 已无未使用兼容执行器 --> H
  H --> I[模型取消旧目标或创建实质修订目标]
```

优先级必须保持为“终态证据 > 重试预算 > 执行器分配”。因此即使 attempt 已经达到上限，只要目标随后被清理，也应直接完成 Goal，而不是再调用模型。

## 5. 确定性重分配规则

### 5.1 重试链

- 初始 Action 的 `attemptNo` 缺省按 1 处理。
- 新 Action 的 `supersedesTaskGoalId` 指向当前叶子 Action。
- 新 Action 的 `attemptNo = 当前 attemptNo + 1`。
- 新 Action 保留以下字段：
  - `parentGlobalGoalId`
  - `parentTaskGoalId`
  - `coordinationGroupId`
  - `ownerAgentId`、`group`、`authorityLevel`
  - `objective`
  - `preconditions`、`successCriteria`
  - `dependsOn`、`priority`、`trigger`
- 只允许变更 `executorId`，并依据新执行器契约重新规范化 `executorParams`。

### 5.2 执行器候选

候选执行器必须同时满足：

1. `availability=available`；
2. 与失败执行器的 `engineAction` 相同；
3. 未在本重试链中使用过；
4. 未被其他非终态 Action 占用；
5. 在并行组中未被其他当前分支使用；
6. 继承并规范化参数后通过执行器参数、世界绑定、依赖和阶段门校验。

一次性弹药发射后，已消耗实例可能立即从实时执行器目录消失。此时运行时必须从规范 executor ID `exec.agent.<instanceId>.<engineAction>` 恢复原动作类型和已用实例，继续选择同动作的新实例；不得因为旧目录项消失而直接唤醒模型。

候选按 `agentType` 一致性、实例 ID 和 executor ID 稳定排序，保证同一输入产生同一分配结果。

### 5.3 原子性

运行时先生成并校验后继 Action，创建成功后再取消旧 Action。若任何候选均无法通过校验，旧 Action 保持失败状态，不产生半成品重试链。

## 6. 完成判定

重规划前复用当前阵营可见的终态证据：

- 从 `targets`、`terminalTargets` 和 `tracks` 中按 `targetId`、`canonicalTargetId`、`semanticId` 或 `fireSourceId` 匹配；
- `effectState`、`engineStatus`、`discoveryStatus`、`status` 或 `state` 命中 Goal 的 `acceptedTargetEffects`；
- 同时兼容 `destroyed`、`disabled`、`invalid`、`removed`、`terminal`、`dead` 等已有终态表达。

证据满足时，Graph 提供运行时专用的 Action 终态收口接口，使 `replan_required` 或 `failed` 可以直接进入 `succeeded`，不伪造 queued、executing 等中间状态。

如果重试链的最新叶子已经因预算耗尽被取消，但随后被另一枚范围武器的权威毁伤证据覆盖，运行时也将该最新叶子改为 `succeeded`。历史上已经被后继 attempt 替代的旧节点保持原状态，避免把每一次失败尝试都伪装成成功。

最终目标汇总模型运行期间仍可能到达迟发毁伤事件。接受 supervisor 结论前，运行时再次用该结论携带的权威世界证据收口所有已满足的非终态 Action，然后再生成报告并结束全局目标，避免出现“报告已计入命中，但 TaskGoal 仍显示 waiting_engine_feedback”的不一致。

## 7. 次数上限与模型升级

新增配置：

```json
{
  "taskGoal": {
    "maxDeterministicReplans": 2
  }
}
```

- 配置值表示初始尝试之后允许运行时创建的后继次数。
- 默认值为 2，允许 attempt 1、2、3。
- 环境变量为 `RUNTIME_AGENT_TASKGOAL_MAX_DETERMINISTIC_REPLANS`。
- 达到上限后，同一失败 revision 只触发一次模型升级；模型调用自身失败时最多补偿重试一次。

升级上下文必须明确包含：

- 当前 Goal 和完整重试链摘要；
- 已使用执行器和失败原因；
- 最新目标终态证据；
- `deterministic_replan_exhausted` 原因；
- 禁止在原批次中无限递增同一目标的 attempt；
- 允许的结果为：取消当前 Goal，或在新批次下创建执行器/方法发生实质变化的恢复分支。

普通同批次重试继续使用 `attemptNo=前一次+1`，Validator 在运行时配置下拒绝超过确定性上限的同目标后继，防止模型绕过限制。

模型介入后的实质修订使用下列独立语义：

1. 新建一个 sealed 恢复批次 milestone；
2. 使用与耗尽分支不同的可用执行器或执行方法；
3. `supersedesTaskGoalId` 仍指向耗尽分支的最后一个 Action，用于保留 TaskGoal 树和审计关系；
4. `parentTaskGoalId` 与 `coordinationGroupId` 指向新恢复批次；
5. `attemptNo` 在新分支内重置为 1；
6. 已经 `succeeded` 或已被权威终态证据满足的目标不得进入恢复分支。

运行时兼容模型仍按旧规则输出 `attemptNo=4` 的情况：仅当旧分支确实达到上限、旧 Action 为失败/取消等可恢复终态、模型明确指定新批次且更换执行器时，编排器才把它规范化为恢复分支的 `attemptNo=1`。缺少任一条件时仍按普通重试拒绝。

为避免中途重新接入想定时首个阶段门因常见 JSON 层级偏差而丢失，Agent 输出解析器还会把 milestone 的 `successCriteria.contribution` 规范化到 TaskGoal 顶层 `contribution`，并从 `successCriteria` 中移除重复字段。该兼容只修正字段层级，不推断贡献类型、目标或证据。

## 8. 日志与可观测性

新增 Journal 事件：

- `task_goal.replan.target_already_satisfied`
- `task_goal.replan.deterministic_created`
- `task_goal.replan.waiting_executor`
- `task_goal.replan.model_escalated`
- `task_goal.replan.model_retry_exhausted`

事件记录 Goal ID、attempt、执行器、tick 和原因。页面继续从 TaskGoal 树读取父链，无需增加新的平行数据源。

## 9. 验收条件

1. 失败目标已有毁伤终态时，原 Goal 变为 `succeeded`，模型调用数为 0。
2. 首次失败且存在另一兼容执行器时，自动创建 attempt 2，目标、判据、依赖不变，模型调用数为 0。
3. 新尝试不会选择重试链已使用或其他活动 Goal 正在占用的执行器。
4. 达到配置上限后，运行时不自行创建 attempt 4，只唤醒责任 Agent。
5. 模型在原批次中创建超限同目标后继时，Patch 被明确拒绝并记录原因；模型在新批次中更换执行器形成实质修订时，创建 attempt 1 恢复分支并保留 supersedes 树关系。
6. 模型升级失败最多重试一次，不形成无限调用。
7. 全量测试、构建、运行时健康检查和仓库 finish-check 通过。
