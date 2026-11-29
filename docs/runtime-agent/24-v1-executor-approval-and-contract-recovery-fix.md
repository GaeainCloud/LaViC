# V1 执行器审批与契约恢复修复

## 问题

Legacy 指挥室的红方 workspace 已将各 Agent 的 `requires_review_for` 配置为空，当前仿真也不要求人工确认，但打击 TaskGoal 仍进入了 `waiting_approval`。

后续运行还暴露了另一条错误路径：指挥员先创建了合法的压制阶段门控，参谋在同一轮又生成了语义重复的门控。运行时把第二个 create 规范化为对指挥员目标的 update；参谋合同明确设置 `group_task_goals: false`，权限仲裁器却把这项禁止更新判为 `insufficient_group_permission` 并创建人工审批，连带把原目标改成 `waiting_approval`。

V1 链路存在两层审批判定：

1. 权限仲裁器根据 Agent 的 `requires_review_for` 和执行器合同的 `requiresApproval` 判定是否需要审批；
2. TaskGoal 派发计划在执行器合同缺失时，以 `riskLevel === "high"` 作为兜底并生成 `approvalRequired=true`。

第二层规则把“执行器合同暂时没有加载成功”错误解释为“合同明确要求人工审批”。打击执行器通常为高风险，因此即使 workspace 已关闭审批、引擎合同实际声明 `requiresApproval=false`，仍可能创建审批任务并阻塞自动执行。

## 设计目标

1. 人工审批只能由明确策略触发，不能由合同缺失、目录降级或风险等级推测产生。
2. `requiresApproval=true` 继续触发审批；`requiresApproval=false` 必须自动派发。
3. `requires_review_for: []` 时，高风险等级本身不触发审批。
4. 外部执行器合同缺失时暂停该 TaskGoal 的派发，保留在可自动重试的状态，并由后续目录刷新恢复；不得进入 `waiting_approval`。
5. 页面必须显示“执行器契约不可用”的具体原因，避免将其误解为 Agent 没有继续决策。
6. 合同等待和恢复写入会话 journal 与审计日志，且同一目录版本只记录一次等待事件，避免逐 tick 刷屏。
7. 未收到人工决定的审批保持 `pending`；只有明确的“拒绝并取消”操作可以把新建 TaskGoal 转为 `cancelled`。
8. 本次只修改 Legacy/V1 TaskGoal 活动派发链路，不启用 V2 接入模式。
9. Agent 合同明确禁止的跨 owner 更新直接拒绝并保留原目标；不得把角色边界自动升级成人工审批，也不得改变原目标状态。

## 判定规则

### 审批

Legacy/V1 派发计划采用以下唯一判定：

```text
approvalRequired = executor.contract.requiresApproval === true
```

Agent 创建或更新 TaskGoal 时，权限仲裁器仍可依据 `requires_review_for` 请求审批。当前红方 workspace 配置为空，因此风险等级不会单独触发审批。

同组更新采用以下规则：

```text
目标 owner 自己更新                    -> 按 ownTaskGoals 判定
其他 Agent 更新且 groupTaskGoals=true  -> 允许
其他 Agent 更新且 groupTaskGoals=false -> 拒绝提案，原目标保持原状态
```

第三种情况属于 Agent 输出与角色合同不一致，不是人工审批事项。尤其是语义重复的压制门控被规范化为 update 后，参谋不能借此改写指挥员目标，也不能使该目标进入 `waiting_approval`。

### 执行器合同就绪

以下执行器在派发前必须具有完整合同：

- 来自 `agent_api` 的执行器；
- 来自 `runtime_fallback` 的引擎动作执行器；
- 带有 `contractId`、`contractRef` 或 `commandExecutorId` 的外部执行器；
- 风险等级为 `high` 的非内部执行器。

`runtime_internal` 执行器不依赖引擎合同，可以继续按内部运行时规则执行。

合同暂时缺失时：

```text
validated
   ├─ 合同缺失：保持 validated，记录 dispatch.contract.unavailable
   └─ 合同恢复：记录 dispatch.contract.recovered，继续生成派发计划
```

保持 `validated` 能让每个世界 tick 在目录刷新后自然重试，同时不会触发 LLM 重复创建替代目标。

## 页面与审计

TaskGoal 投影增加 `dispatchIssue`：

- `code=executor_contract_unavailable`；
- 执行器 ID；
- 首次等待 tick 和最近检查 tick；
- 当前目录版本；
- 可读原因。

Legacy 指挥室优先显示该原因。合同恢复后移除 `dispatchIssue`，TaskGoal 自动进入正常派发状态。

会话 journal 增加：

- `dispatch.contract.unavailable`；
- `dispatch.contract.recovered`。

## 验证

1. 高风险执行器缺少合同时，派发计划不再要求人工审批。
2. 高风险执行器明确 `requiresApproval=false` 时自动派发。
3. 执行器明确 `requiresApproval=true` 时仍进入人工审批。
4. 合同缺失时 TaskGoal 保持 `validated` 并显示契约等待原因，不创建 ApprovalTask。
5. 下一次目录刷新获得合同后，同一 TaskGoal 自动继续派发。
6. 同一目录版本连续多个 tick 不重复写入合同缺失事件。
7. 审批未被处理时保持 `waiting_approval`；只有明确拒绝才取消 TaskGoal。
8. 参谋重复创建指挥员已创建的压制门控时，规范化后的跨 owner update 被拒绝，原压制门控继续处于 `validating` 或其后续自动状态，且不生成 ApprovalTask。
