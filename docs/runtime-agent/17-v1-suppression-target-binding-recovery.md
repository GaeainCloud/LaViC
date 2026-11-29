# V1 压制里程碑目标绑定与决策恢复修复

## 1. 问题与现场证据

本轮运行中，引擎已经确认蓝方 MPQ-65 雷达实例 `234267188224286757` 被红方电子战无人机 `234267188224286838` 有效压制：

```json
{
  "targetId": "234267188224286757",
  "targetRole": "fire_control_radar",
  "ewSuppressed": true,
  "radarScanState": "sleep",
  "suppressionSourceAgentId": "234267188224286838",
  "effectState": "scan_inactive",
  "effectSourceAgentId": "234267188224286838"
}
```

runtime-agent 中的压制里程碑却绑定了实例 `234267188224286762`，并把它声明为 `fire_control_radar`。该实例的实际身份是 AN/MSQ-104 交战控制站，实际角色为 `engagement_control`，因此它不会产生雷达扫描关闭证据。

里程碑判定按实例 ID 和目标角色精确匹配，不能使用 `234267188224286757` 的效果满足 `234267188224286762` 的条件。与此同时，运行时把这个错误里程碑视为正常等待中的阶段门，暂停了周期 Agent 规划，最终形成永久等待：

```text
错误目标绑定
→ 永远没有同目标的 scan_inactive
→ milestone 保持 validating
→ 周期规划持续暂停
→ Agent 无机会修正目标
```

## 2. 设计目标

1. 压制里程碑只能绑定当前阵营已经稳定识别的敌方火控雷达实例。
2. LLM 表达压制作战意图，目标 ID 和真实角色由确定性世界状态校验，不能由 LLM 覆盖实例身份。
3. 当当前阵营只发现一个合法火控雷达候选时，运行时可确定性修正 LLM 给出的错误目标 ID。
4. 存在多个候选时不进行猜测；拒绝新建错误里程碑，或取消历史错误里程碑并重新唤醒 Agent 规划。
5. 目标角色不一致的里程碑不能进入正常“等待效果”状态，避免无效门控永久冻结决策。
6. 继续以引擎回传的 `ewSuppressed + radarScanState=sleep + scan_inactive + effectSourceAgentId` 作为唯一压制成功依据。
7. 保持 V1、原有 Agent 循环、阵营视图和引擎接口主体不变。

## 3. 目标绑定规则

### 3.1 权威输入

目标绑定和校验读取完整的当前阵营证据视图 `stageGateEvidenceState`，不读取经过数量裁剪的 LLM 提示词摘要。候选目标必须来自当前阵营可见的 `targets`；只有在没有目标实例记录时才使用已确认航迹补充身份。

合法压制目标满足：

- `targetRole = fire_control_radar`；
- 如存在 `identityStatus`，必须为 `resolved`；
- 如存在 `affiliation`，必须为 `opposing`；
- 能解析出具体实例 `targetId`；
- 同一实例的重复观测按实例 ID 去重。

### 3.2 确定性归一化

对于 `contribution = suppression_window` 的 milestone：

1. 已配置 `targetId` 对应合法火控雷达时，保留该实例并把 `targetRole` 固定为 `fire_control_radar`。
2. 已配置目标不存在或实际角色错误，且世界状态中只有一个合法火控雷达候选时，改绑到该候选。
3. 合法候选不唯一时不自动选择，交给校验器拒绝。
4. 继续把唯一电子战平台确定性绑定为 `sourceAgentId`。
5. `eventTypes` 固定为空，`acceptedEffects` 固定为 `scan_inactive`，删除距离条件。
6. create patch 必须先完成目标和来源绑定，再计算稳定 TaskGoal ID，确保 ID 使用修正后的目标实例。

### 3.3 入图校验

压制里程碑入图前增加以下错误：

- `milestone_suppression_target_unresolved`：目标 ID 不在当前阵营完整证据中；
- `milestone_suppression_target_role_mismatch`：实例实际角色不是火控雷达；
- `milestone_suppression_target_identity_unresolved`：实例身份尚未稳定解析；
- `milestone_suppression_target_affiliation_invalid`：目标不是已识别敌方；
- `milestone_suppression_declared_role_invalid`：stageGate 声明的角色不是火控雷达。

因此，新错误里程碑不会进入 TaskGoalGraph，也不会成为阶段阻塞条件。

## 4. 历史错误里程碑恢复

每个 tick 推进 `validating` milestone 时，运行时先重新执行确定性绑定：

- 可以唯一修正：更新 stageGate，随后在同一 tick 用修正后的实例检查引擎效果；
- 无法安全修正且绑定已确定无效：取消该里程碑，记录明确原因并发出 `task_goal_state_changed`；
- 世界状态暂时没有可判定数据：保持等待，不把数据暂缺当成目标错误。

被取消的里程碑不再暂停周期规划。状态事件会唤醒订阅该事件的执行人员，周期规划也可由指挥员和参谋重新形成正确的压制里程碑。

运行时禁止使用另一个目标的压制效果“补偿”错误绑定。修复目标是重新绑定或重新规划，而不是放宽效果证据匹配。

## 5. 压制成功后的恢复流程

以本轮实例为例，修复后的过程为：

```text
LLM 提议 762/ECS 作为压制目标
→ 完整阵营证据识别 762 的实际角色为 engagement_control
→ 唯一合法火控雷达候选为 757
→ stageGate 确定性改绑 757/fire_control_radar
→ 稳定 TaskGoal ID 使用 757
→ 读取 757 的引擎 scan_inactive 状态
→ suppression_window 在同一 tick 进入 succeeded
→ 产生 task_goal_state_changed
→ 原有 Agent 循环继续生成压制后的实例级打击 Action
```

## 6. 不修改的边界

- 不修改 LaViC 雷达压制状态定义；
- 不在 runtime-agent 中根据距离推测压制；
- 不允许不同 `targetId` 之间共享效果证据；
- 不新增 V2 接入；
- 不替换原有指挥员、参谋、执行人员循环；
- 不自动选择多个同角色候选中的任意一个。

## 7. 验收标准

1. LLM 把唯一 ECS 错写为火控雷达时，如果当前阵营只有一个合法火控雷达，create patch 被确定性改绑到该雷达。
2. 修正后的稳定 TaskGoal ID 包含真实雷达实例 ID。
3. 已存在的错误 `validating` 里程碑可在 tick 中改绑并读取同一实例的引擎效果。
4. 真实雷达已经返回完整压制状态时，改绑后的里程碑在同一 tick 成功，并恢复 Agent 决策。
5. 多个合法火控雷达候选存在时，系统不猜测目标；错误 create 被拒绝。
6. 无法修复的历史错误里程碑被取消并产生状态事件，不再暂停全局规划。
7. 目标实例、真实角色、阵营身份或解析状态任一不满足要求时，校验器给出明确错误码。
8. 普通 `target_updated`、距离进入范围以及其他目标的 `scan_inactive` 仍不能完成里程碑。
9. runtime-agent 定向测试、完整测试、TypeScript 构建和仓库 finish-check 通过。

## 8. 实现与验证记录

- `normalizeTaskGoalStageGateSource` 扩展为目标与来源的确定性绑定：先核对目标实际角色，在唯一合法雷达候选存在时修正目标，再固定引擎效果条件。
- Agent 仍只读取裁剪后的规划上下文；patch 归一化与校验新增独立的完整 `stageGateEvidenceState`，上下文优化不再影响目标绑定正确性。
- `TaskGoalValidator` 增加目标实例、角色、身份解析状态和阵营关系校验。
- `validating` 历史里程碑在每个 tick 先尝试安全改绑；无法唯一修复的无效绑定被取消并发出状态变化，周期规划不再被错误门控冻结。
- create patch 的处理顺序调整为“目标/来源绑定 → 阶段依赖与稳定 ID”，稳定 ID 使用真实目标实例。
- 定向测试 56 项通过；runtime-agent 完整测试 560 项通过、1 项集成测试按配置跳过；TypeScript 构建和 `git diff --check` 通过。
