# V1 压制后执行闭环与人工确认设计

## 1. 问题背景

在 `sr_234471767728832512` 的运行中，电子压制窗口已经由引擎状态正确判定为成功，执行人员也生成了绑定具体 YJ-91 实例、火控雷达目标和坐标的 Action TaskGoal。但该 Action 因目标自然语言没有逐字包含 `mission_scope` 条目而被误判为 `objective_out_of_scope`，没有进入派发。

随后指挥员和参谋重复生成“打击就绪”“雷达毁伤核验”等 milestone。未声明 `contribution` 的毁伤门控被错误推断为 `suppression_window`，普通 readiness milestone 则因为没有结构化判据永久停留在 `validating`。最终没有命令进入引擎。

## 2. 设计目标

1. 压制成功后，执行人员能够基于本方可见目标和具体执行器生成实例级 Action，并自动进入派发。
2. 权限判定使用 Agent 所有权、工作组、执行器目录和风险合同等结构化信息，避免依赖目标描述的字面包含关系。
3. 只有明确配置的阶段贡献才能形成 stage gate，不从“唯一门控”推断未声明的 `contribution`。
4. 不允许无法由运行时判定完成的 milestone 进入目标图；分析性结论使用 notes 表达。
5. 打击 Action 的完成必须同时满足动作完成和引擎目标效果，发射 ACK 不能等同于目标毁伤。
6. 真正需要人工确认的 TaskGoal 必须保留在目标图中，页面能够明确标色，并提供“允许并继续”和“拒绝并取消”操作。
7. Action 等待派发、确认或反馈时停止重复全局规划；出现拒绝、取消或重规划状态后重新唤醒执行人员。

## 3. 权限与人工确认

### 3.1 结构化权限

Agent 创建自身名下、同组且绑定当前可用目录执行器的 Action 时，视为结构化授权。自然语言 `objective` 只作为没有具体执行器的泛化提案的补充范围判断。阵营边界仍由执行器目录投影和 V1 派发守卫校验。

高风险执行器、合同 `requiresApproval` 或运行异常仍可要求人工确认。

### 3.2 TaskGoal 状态

需要确认的 create patch 先完成结构校验并写入 TaskGoalGraph，然后进入：

```text
validating/dispatch_planned/manual_required
                    ↓
             waiting_approval
              ↙             ↘
       approve               reject
 validated/replan_required   cancelled
```

批准后，普通 Action 回到 `validated` 并由 active loop 自动派发；运行异常产生的人工确认在批准后进入 `replan_required`。拒绝后目标进入 `cancelled`，状态事件会触发后续重新决策。

### 3.3 页面交互

`waiting_approval` 使用独立紫红色边框和背景，不与普通 pending、warning 混用。Goal 卡片显示：

- `允许并继续`：批准当前 TaskGoal，恢复自动派发或重规划；
- `拒绝并取消`：拒绝当前 TaskGoal并停止其后续执行。

操作通过当前阵营的 Legacy API 提交，不能跨阵营处理其他 TaskGoal。

## 4. 压制后角色分工

- 指挥员：压制窗口成功后停止创建打击效果 milestone，只报告当前阶段。
- 参谋：通过 notes 提供目标、航迹、位置、资源和效果证据，不创建“打击就绪”占位目标。
- 执行人员：选择具体本方执行器，创建一个实例级 Action，并根据命令与目标效果反馈更新或重规划。

Legacy 全局规划在门控打开后调度执行人员。存在未终结 Action 时暂停重复全局规划，避免指挥员和参谋持续产生同义目标。

## 5. 打击结果判定

面向 `fire_control_radar`、`engagement_control`、`short_range_air_defense` 和 `airfield_fixed_target` 的武器 Action，由运行时补全结构化判据：

```json
{
  "events": ["action_completed:<action>"],
  "targetId": "<exact-target-id>",
  "targetRole": "fire_control_radar",
  "acceptedTargetEffects": ["destroyed", "disabled", "invalid"]
}
```

Action 完成事件只证明执行器动作结束。目标效果必须来自同一目标的引擎快照或目标效果事件；普通 `target_updated`、距离变化和发射 ACK 均不能满足毁伤判据。

动作已经完成但在反馈超时窗口内始终没有同一目标的毁伤/失能/无效证据时，TaskGoal 进入 `waiting_approval`，由操作员决定继续重规划或拒绝取消，避免永久停留在等待反馈状态。

## 6. 诊断与审计

权限决定、校验失败和图写入失败都写入审计日志。此前只写内存 journal 的 `task_goal.patch.apply_failed` 也进入审计文件，使进程重启后的复盘能够区分权限拒绝、校验失败、依赖缺失和重复目标。

Workspace 将全局 LLM 周期从 5 tick 调整为 20 tick。阶段状态变化仍通过事件即时触发执行人员，不依赖周期轮询。
