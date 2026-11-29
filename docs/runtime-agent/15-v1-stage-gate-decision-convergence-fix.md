# Runtime-Agent V1 阶段门控与决策收敛修复设计

> 日期：2026-09-25
>
> 范围：`runtime-agent` V1 接入、原版 Agent 循环、红方时间轴 workspace、Legacy Command Center
>
> 状态：已实现（V1）

## 1. 问题定义

本轮运行已经能够识别蓝方火控雷达，并生成“等待电子战无人机建立压制窗口”的 TaskGoal。但是该目标创建以后，指挥员、参谋和执行人员仍被周期规划及大量 `target_updated` 事件反复唤醒。无人机尚未进入压制距离时，每次决策得到的结论都相同，既不会产生新动作，也不会推进任务状态。

同时，当前页面把压制窗口里程碑显示为“待执行、未指定执行器”。这混淆了两种不同产物：

- **阶段里程碑**：描述必须由世界状态证明的条件，由运行时核验，不绑定执行器；
- **实例行动**：描述具体红方实例执行的动作，必须绑定该实例的可用执行器。

本轮还暴露出两个会破坏后续闭环的问题：已接受的压制里程碑可能缺少 `contribution: suppression_window`，导致“压制后打击”找不到前置条件；权限仲裁又以目标中文描述与 `mission_scope` 做字面包含判断，使“电子压制”和“电子对抗”被错误判为越权。

## 2. 设计目标

1. 保持现有原版 Agent 循环、TaskGoalPatch 协议和 V1 执行链路，不另建一套规划系统。
2. Agent 创建合法阶段里程碑后，停止针对同一未变化条件的周期性 LLM 判断。
3. 压制条件由 LaViC 引擎真实状态逐 tick 核验；runtime-agent 不根据距离或普通目标更新推测压制效果。
4. 所有阶段门控里程碑必须结构完整、ID 稳定，并能被后续行动可靠引用。
5. 同一 Agent 在本组内创建结构化里程碑或使用已授权执行器创建行动时，不因中文同义词差异进入人工审批。
6. Legacy Command Center 明确区分“态势门控”和“实例行动”，不再把里程碑标记为缺少执行器。
7. 保持阵营隔离、目标身份校验、压制后打击顺序及无需人工确认的既有约束。

## 3. 核心状态模型

```mermaid
stateDiagram-v2
  [*] --> Agent规划
  Agent规划 --> 门控等待: 创建 sealed milestone
  门控等待 --> 门控等待: 每 tick 确定性核验证据
  门控等待 --> Agent规划: 目标/来源失效或需重规划
  门控等待 --> 后续规划: 引擎确认雷达扫描关闭
  后续规划 --> 实例行动: 创建 action + executorId
  实例行动 --> 效果回读
  效果回读 --> 后续规划: 失败或需修正
  效果回读 --> [*]: 最终目标完成
```

`validating` 的阶段里程碑是“等待世界状态满足条件”，不是等待平台调度。它不进入 Todo/执行器队列。`action` 才能进入执行链路，并必须绑定具体实例执行器。

## 4. 阶段门控规范化

运行时在权限和校验之前规范化带有 `successCriteria.stageGate` 的里程碑：

1. `kind` 固定为 `milestone`；
2. `executorId` 固定为空；
3. `decompositionStatus` 固定为 `sealed`；
4. 只有一个已配置阶段门控时，缺失的 `contribution` 由配置中的 `prerequisiteContribution` 补齐；
5. `taskGoalId` 由 `parentGlobalGoalId + contribution + targetId` 确定性生成；
6. 相同规范 ID 已存在时，把重复 create 转为 update，避免生成多个语义相同的等待目标。
7. `suppression_window` 的来源必须是本轮 `platforms` 中的电子战平台；若模型误把 Track 的塔台探测来源写入门控，而本轮只有一个电子战平台，运行时确定性改绑该平台。

压制窗口的标准结构为：

```json
{
  "kind": "milestone",
  "contribution": "suppression_window",
  "decompositionStatus": "sealed",
  "executorId": "",
  "successCriteria": {
    "stageGate": {
      "type": "target_effect",
      "targetId": "<火控雷达实例 ID>",
      "sourceAgentId": "<电子战无人机实例 ID>",
      "targetRole": "fire_control_radar",
      "eventTypes": [],
      "acceptedEffects": ["scan_inactive"]
    }
  }
}
```

对于 `suppression_window`，规范化器会删除 `eventTypes` 和 `maxDistanceMeters`，并将唯一允许的完成效果固定为 `scan_inactive`。校验器拒绝任何重新引入普通事件或距离阈值的压制里程碑，也拒绝缺少 `scan_inactive` 的配置。

## 5. 决策触发收敛

### 5.1 周期规划暂停

当某个活动最终目标存在以下 TaskGoal 时，暂停该最终目标的周期性全局规划：

- `kind = milestone`；
- `state = validating`；
- `decompositionStatus = sealed`；
- `contribution` 对应工作区已配置的阶段门控；
- 存在结构化 `successCriteria.stageGate`。

运行时仍在每个 tick 调用 `milestoneStageGateEvidence`。证据满足后，里程碑进入 `succeeded`，周期规划自动恢复，并由原有指挥员、参谋、执行人员继续拆解下一阶段。

LaViC 雷达实例维护并通过 `/AgentRuntimeState` 回传以下权威状态：

- `ewSuppressed`：雷达是否处于电子压制状态；
- `radarScanState`：`search`、`track`、`sleep` 或 `offline`；
- `suppressionSourceAgentId`：当前造成压制的电子战平台实例 ID；
- `effectState`：只有 `ewSuppressed=true` 且 `radarScanState=sleep` 时由引擎输出 `scan_inactive`；
- `effectSourceAgentId`：与该效果对应的压制源实例 ID。

雷达收到 `usage=3` ADD/UPDATE 后立即关闭搜索感知域、记录压制源并发布 `scan_inactive`；收到同一压制源的 REMOVE 后清除压制状态并恢复搜索。runtime-agent 只透传这些字段到已发现目标，不从位置、距离或 `target_updated` 合成效果。

显式 `forceGlobalPlanning` 保留为重置和运维入口，可以越过暂停状态触发一次规划。

### 5.2 事件触发缩减

执行人员不再订阅通用 `target_detected/target_updated` 作为决策触发。目标事件仍保留在其可见上下文中，但不会因塔台对几十个目标的逐 tick 更新而反复调用 LLM。

执行人员只由以下事件唤醒：

- `task_goal_state_changed`：阶段门控成功、任务状态变化；
- `command_feedback`：已派发实例行动产生执行反馈。

阶段等待期间由确定性门控读取引擎效果字段。`target_updated`、`target_removed`、进入作用距离和命令 ACK 都不表示压制成功。

## 6. 权限判断

保留现有 authority、owner、group、风险执行器与显式 review 策略。创建目标时优先使用结构化授权事实：

- 自己名下、同组的 milestone，且包含 contribution 与结构化 stageGate。

满足上述条件时，不再要求目标中文描述必须逐字包含 `mission_scope`。Action 和缺少结构化归属的请求仍走原有 scope、执行器风险和人工审批分支。

## 7. 页面表达

Legacy Command Center 的 TaskGoal 面板按产物类型显示：

| 类型 | 状态文案 | 执行器文案 | 目标来源 |
|---|---|---|---|
| validating milestone | 等待阶段条件 | 态势门控（无需执行器） | `successCriteria.stageGate.targetId` |
| succeeded milestone | 阶段条件已满足 | 态势门控（无需执行器） | `successCriteria.stageGate.targetId` |
| action | 原有执行状态 | 具体 `executorId` | `executorParams.targetId` |

统计栏分别显示“行动待执行、行动执行中、阶段等待、执行完成”。压制窗口反馈显示正在等待引擎确认的 `scan_inactive` 状态，不再用距离阈值暗示压制成功。

## 8. 引擎与 V1 接口边界

- 不在 runtime-agent 中重新实现航迹融合；
- 不把塔台发现事件解释成电子战压制效果；
- 不使用 runtime-agent 计算距离替代引擎效果；
- 不绕过“压制成功后才能生成打击行动”的阶段门控；
- 不启用 V2 接入。

原始 WS 事件中的 `PARAMWaveUsage=3` 仍可用于诊断压制场 ADD/UPDATE/REMOVE 链，但它不是里程碑完成证据。完成证据来自雷达 OODA 已处理事件后的实例状态，因而能够证明扫描域确实进入 `SLEEP`。

## 9. 验收标准

1. 压制里程碑创建后，连续普通 `target_updated` 不再触发执行人员 LLM 决策。
2. 压制里程碑处于 `validating` 时，周期性全局 Agent 规划暂停。
3. 即使电子战无人机已进入作用距离并持续产生 `target_updated`，里程碑仍保持 `validating`。
4. 只有目标雷达回传 `ewSuppressed=true`、`radarScanState=sleep`、`effectState=scan_inactive`，且 `effectSourceAgentId` 匹配里程碑来源时，里程碑才成功并恢复下一阶段 Agent 规划。
5. 缺失 contribution/decompositionStatus 的 LLM create 在规范化后形成完整稳定里程碑；无法确定配置时被校验器拒绝。
6. 同义中文描述不会使合法的本组结构化里程碑进入人工审批。
7. 页面把压制目标显示为“态势门控（无需执行器）/等待阶段条件”，并从 stageGate 展示精确 targetId。
8. 后续打击 Action 仍需绑定具体红方实例 executor，且自动依赖成功的 `suppression_window` 里程碑。
9. `usage=3` REMOVE 清除引擎压制状态，后续新压制必须重新获得引擎确认。

## 10. 实现记录与实测结果

### 10.1 引擎实现

- `AgentRuntimeStateItemDto` 增加 `ewSuppressed`、`radarScanState`、`suppressionSourceAgentId`、`effectState`、`effectSourceAgentId`。
- `queryAgentRuntimeState()` 只读取实例变量池中的实际状态。只有压制标志为真且扫描状态为 `sleep` 时才发布 `effectState=scan_inactive`。
- 场景二蓝方 MPQ-65 的压制 OODA 升级为版本 3：`usage=3` ADD/UPDATE 记录压制源并立即把搜索感知域置为 `SLEEP`；同一来源 REMOVE 清除状态并恢复 `SEARCH`。
- 雷达周期扫描动作同步维护 `search`、`track`、`sleep`、`offline`，供接口逐 tick 返回。

涉及文件：

- `GaeactorEngineDynaModex/dyniel/gaeactor-hub/httpserver/dto/AgentDto.hpp`
- `GaeactorEngineDynaModex/dyniel/gaeactor-hub/datadriver/driverpool.cpp`
- `LaViCDeploy/scripts/dev/fix-scenario2-blue-sensing.sh`
- `LaViCDeploy/scripts/dev/fix-scenario2-ew-active-suppression.sh`

### 10.2 runtime-agent 实现

- V1 适配器把引擎字段原样加入平台和已观测目标，不根据距离、回波更新或命令反馈构造压制状态。
- 阵营视图投影白名单允许这些字段随“本方传感器已经观测到的目标”进入本方视图；没有本方观测来源的敌方状态仍不可见。
- TaskGoal 世界状态摘要、角色裁剪和 Agent 提示词压缩继续保留这些字段，避免证据在上下文优化层被丢弃。
- `suppression_window` 的验证只接受完整的引擎状态组合及匹配的压制源实例 ID。

### 10.3 2026-09-25 本机实测

1. amd64/native Release 引擎构建完成，静态引擎重部署及全栈 smoke 检查通过。
2. 重新启动场景二后，动态组 `sr_234430792483586049` 装载 103 个实例。
3. MPQ-65 实例 `234267188224286757` 在压制前返回：

   ```json
   {
     "ewSuppressed": false,
     "radarScanState": "search",
     "suppressionSourceAgentId": "0",
     "effectState": ""
   }
   ```

4. 为缩短验证等待时间临时设置 32 倍速，状态建立后已恢复 1 倍速。电子战无人机 `234267188224286838` 建立实际压制后，引擎返回：

   ```json
   {
     "ewSuppressed": true,
     "radarScanState": "sleep",
     "suppressionSourceAgentId": "234267188224286838",
     "effectState": "scan_inactive",
     "effectSourceAgentId": "234267188224286838"
   }
   ```

5. 通过 Legacy 红方阵营绑定读取同一目标，目标视图保留了上述五个字段，目标身份为 `fire_control_radar`，压制来源与红方电子战无人机实例一致。
6. runtime-agent 相关定向测试共 96 项通过，完整测试共 544 项通过、1 项集成测试按配置跳过；TypeScript 构建通过。该实测证明证据链为“场景 OODA → 引擎实例变量 → `/AgentRuntimeState` → V1 适配器 → 阵营投影 → TaskGoal 世界状态”，中间不包含 runtime-agent 推测。

## 11. 2026-09-28 里程碑漏判与长时间运行内存修复

### 11.1 故障现象

动态组 `sr_234471004193800193` 中，蓝方 MPQ-65 实例 `234267188224286757` 已由红方 AWG 实例 `234267188224286838` 有效压制。引擎实时返回：

```json
{
  "ewSuppressed": true,
  "radarScanState": "sleep",
  "suppressionSourceAgentId": "234267188224286838",
  "effectState": "scan_inactive",
  "effectSourceAgentId": "234267188224286838"
}
```

红方完整阵营视图也包含相同字段，但 `suppression_window` 里程碑从 tick 19 到 tick 1836 一直停在 `validating`，后续 Agent 规划没有恢复。运行约 52 分钟后，runtime-agent 的 V8 heap 接近 4 GB，并以 `JavaScript heap out of memory` 退出。

### 11.2 根因

里程碑状态机与 LLM 共用了 `buildTaskGoalWorldStateSummary()`。该摘要为控制提示词大小，只保留前 12 条目标观测。本轮共有 66 条观测，目标雷达位于原数组下标 12 和 35，因此确定性门控看不到已经存在的引擎证据。

这违反了以下边界：

- 提示词摘要可以有容量限制；
- 确定性任务状态转换必须读取完整的阵营可见权威状态；
- 上下文优化不能改变 TaskGoal 状态机的判断结果。

内存问题由两个保留结构共同放大：

1. `FactStore` 每 tick 将平台、目标、航迹事实追加到无上限内存 journal；
2. tickHistory 保留 200 个完整快照，而平台快照重复携带 `runtimeActions`、`actionCatalog`、`actions` 三份大型执行器描述。

### 11.3 修复设计

TaskGoal tick 输入拆分为两类世界数据：

| 数据 | 用途 | 容量策略 |
|---|---|---|
| `worldStateSummary` | Agent/LLM 规划上下文 | 继续限制数量；按目标 ID 聚合；阶段门引用目标优先进入摘要 |
| `stageGateEvidenceState` | 确定性里程碑判定 | 从完整阵营快照生成；不受提示词数量限制；只保留判定需要的紧凑字段 |

目标聚合以 `targetId/canonicalTargetId/semanticId/id` 为稳定键，合并不同本方传感器的观测来源，并优先保留引擎确认的 `ewSuppressed`、`scan_inactive` 和效果来源。里程碑来源规范化与完成判定统一读取 `stageGateEvidenceState`。旧调用未提供该字段时，才兼容回退到 `worldStateSummary`。

完成条件保持不变：只有目标、目标角色、压制源以及完整引擎效果组合匹配时，里程碑才从 `validating` 进入 `succeeded`。同一 tick 随后恢复原有全局 Agent 规划，生成依赖该里程碑的实例行动 TaskGoal。

### 11.4 内存保留策略

- `FactStore` 的活动区域继续保存所有当前事实；revision 和累计事实计数保持单调递增。
- 内存 replay 热日志最多保留 4096 条事实，防止实体数据随 tick 无限累积。
- tickHistory 最多保留最近 60 个 tick。
- 写入 tickHistory 前移除平台中的 `runtimeActions`、`actionCatalog`、`actions`，保留平台状态、`runtimeActionCount`、目标、事件、决策、审查和派发结果，继续满足指挥室历史查看需求。
- SessionJournal 和决策观测仍使用各自既有的轻量事件容量策略，不承担完整世界快照存储。

### 11.5 验收标准

1. 雷达出现在第 12 条以后时，完整证据视图仍能使对应压制里程碑成功。
2. 多个传感器观测同一目标时，证据视图只形成一个目标条目，并保留所有观测来源。
3. LLM 摘要仍最多保留 12 个目标，但活动阶段门引用的目标必须优先出现。
4. LLM 摘要不含目标时，只要 `stageGateEvidenceState` 中存在匹配的引擎状态，里程碑仍成功并恢复规划。
5. 普通 `target_updated`、距离进入范围或来源不匹配均不能完成压制里程碑。
6. FactStore 写入超过容量后，活动事实和累计 revision 不丢失，热日志保持有界。
7. tickHistory 超过 60 个 tick 后淘汰最旧记录，且历史快照不再保留重复执行器动作目录。

### 11.6 实现与验证记录

- 新增独立的 `stageGateEvidenceState`，由完整阵营快照构造，并在里程碑来源规范化和完成判定中优先使用。
- LLM 目标摘要按稳定目标 ID 聚合，记录 `observationSourceAgentIds`，并优先放入活动阶段门引用的目标。
- `FactStore` 默认最多保留 4096 条热日志事实，同时继续维护全部活动事实、累计事实数和单调 revision。
- tickHistory 统一经单一入口写入，最多保留 60 个 tick，并移除历史平台中的三份重复动作目录。
- 定向测试 45 项通过；runtime-agent 全量测试 547 项通过、1 项按配置跳过；TypeScript 构建通过；`git diff --check` 通过。
- runtime-agent 已使用修改后的源码重新启动，Legacy Command Center 返回 HTTP 200。验证时原动态想定组已经结束，因此没有伪造或重建本轮仿真，权威证据链的在线复验留到下一次新想定运行完成。

## 12. 2026-10-09 里程碑误入执行器链路修复

### 12.1 故障机制

阶段门证据尚未满足时，`onTick()` 正确地让 sealed milestone 保持 `validating`。随后通用的 `syncTaskGoalsToTodos()` 却遍历了全部 TaskGoal，没有排除 milestone，于是把它推进为 `queued/assigned` 并生成 `executorId=""` 的 TODO。TODO 调度器无法执行空执行器任务，将 TODO 标记为 `blocked`；状态回写再把对应里程碑标记为 `failed`。

该缺陷具有时间竞争特征：如果压制效果在第一次 TODO 同步前建立，里程碑直接成功，问题不会出现；如果电子战平台需要等待进入作用位置，里程碑就更容易先进入错误执行链。因此相同配置在不同运行中表现不一致。

### 12.2 稳定性约束

本轮把以下规则改为运行时硬约束，而不再依赖调用顺序：

1. milestone 只允许由 `completeMilestone()` 根据结构化世界证据或子目标聚合完成，普通 `markState()` 无权把它推进到执行状态机。
2. `syncTaskGoalsToTodos()` 对 milestone 永远不创建 TODO，不绑定执行器，也不读取 TODO 状态反向更新里程碑。
3. 如果升级前版本已经留下 milestone TODO，运行时将该 TODO 标记为 cancelled，并说明它属于确定性证据判定，不可执行。
4. 如果升级前版本已经把非终态 milestone 写成 `queued/assigned/executing/blocked/failed`，下一 tick 自动恢复到 `validating`，随后继续读取阶段门证据。
5. `#todoFromTaskGoal()` 增加最后一道失败保护；任何未来代码若再次尝试把 milestone 转成 TODO，会立即抛出 `MILESTONE_NOT_EXECUTABLE`，而不是产生空执行器任务。

### 12.3 回归验证

新增三类回归覆盖：延迟压制期间多次同步不产生 TODO；旧版 failed milestone 能恢复为 validating 并清除泄漏 TODO；图层拒绝 milestone 进入 queued。阶段门、TaskGoal 图和运行时同步相关 65 项测试通过，TypeScript 构建通过。

## 13. 2026-10-09 压制里程碑误取消修复

### 13.1 故障机制

压制里程碑已经进入 `validating` 后，运行时会在每个 tick 校验 `targetId`、目标角色、身份、阵营和压制来源绑定。旧逻辑把下列绑定问题直接转换为 `cancel`：

- 当前帧暂时没有目标记录；
- 目标身份仍在解析；
- 同时存在多个雷达候选，无法唯一自动重绑；
- 目标记录短暂使用错误角色或阵营。

这些情况只能说明“当前证据不足以完成里程碑”，不能证明“里程碑已经失效”。动态探测视图在 add/update/remove、身份融合和帧同步期间可能短暂变化，因此直接取消会造成同一想定有时成功、有时取消。

### 13.2 生命周期约束

1. 已接受的 `suppression_window` 阶段门在绑定异常时继续保持 `validating`，不进入 `cancelled`。
2. 首次出现或类型发生变化的绑定异常写入 `task_goal.stage_gate.binding` 日志，状态为 `waiting`；绑定恢复由确定性证据归一化处理，不唤醒 Agent。
3. 相同绑定异常在后续 tick 去重，避免日志膨胀和模型轮询。
4. 绑定恢复后记录 `recovered`；若同一帧还具备目标雷达 `scan_inactive`、来源一致等引擎证据，则原里程碑直接完成。
5. Agent 规划补丁不得取消活动的结构化压制阶段门。目标暂时缺失、身份未解析或角色歧义时只能等待或更新绑定。想定重置和最终任务终止仍由会话或最终目标生命周期统一处理。

### 13.3 验收标准

1. 绑定目标暂时从完整阵营证据中消失时，里程碑保持 `validating`。
2. 目标重新出现并携带匹配的引擎压制证据时，同一个里程碑进入 `succeeded`，不创建替代里程碑。
3. 多雷达候选导致无法自动重绑时保持休眠，不按 tick 调用模型；唯一权威候选出现后由运行时自动重绑。
4. Agent 返回压制阶段门 `cancel` 补丁时，校验器以 `milestone_stage_gate_cancel_forbidden` 拒绝。
5. 明确的最终目标终止、想定重置和普通 action/聚合 milestone 的合法取消行为不受影响。

### 13.4 实现与验证记录

- 新增绑定等待/恢复日志，并按 TaskGoal 与问题指纹去重。
- 新增“目标暂时消失后携带引擎压制证据恢复”的端到端运行时回归，以及 Agent 取消补丁拒绝测试。
- runtime-agent 全量测试 633 项通过、1 项按配置跳过；TypeScript 构建通过。
- runtime-agent 已使用修改后的源码重新启动，daemon 健康检查通过。

## 14. 2026-10-09 阶段等待休眠、角色路由与 CP 断联恢复

### 14.1 本轮运行证据

动态想定 `sr_234596080040701953` 共完成 26 次模型请求，累计输入 283380 token、输出 71390 token、推理 63824 token，总计 354770 token，缓存输入占比约 46.5%。压制阶段的无效调用包括：

- tick 15 首次规划同时调用指挥员、参谋和执行人员；两名规划角色重复提出同一个压制里程碑，执行人员只能返回等待。
- tick 35 压制里程碑仍为 `validating`，三名 Agent 再次调用，全部只复述尚无 `scan_inactive` 证据。
- tick 88 普通 `target_removed` 被全局规划视为有效唤醒，三名 Agent 再次调用，但该事件不能完成压制门控。
- 后续每次 ECS 打击进入 `replan_required` 时，owner 执行人员已经生成替代尝试，同时全局规划又调用参谋和指挥员复述同一失败状态。

CP 在仿真 tick 763 后出现 `ECONNREFUSED 127.0.0.1:30001`。现场进程检查显示动态组的 `gaeactor-hub-manager`、`gaeactor-process-monitor`、Redis 和物理服务仍存活，但提供 30001 端口的 `gaeactor-hub` 进程已经退出。旧运行时随后每秒递增内部 tick 并重复请求世界状态、执行器目录和页面世界视图，session 被标记为 `error`，无法继续取得权威世界证据。

### 14.2 决策唤醒规则

1. 任一已配置 sealed 阶段门处于 `validating` 时，全局 Agent 规划完全休眠。目标暂时消失、身份波动和普通 add/update/remove 都只更新证据，不触发模型。
2. 阶段门满足并进入 `succeeded` 时立即唤醒下一阶段规划。
3. 有 action 在途时继续休眠；action 成功、明确失败、引擎异常效果或出现新的可行动目标时再唤醒。
4. 事件驱动模式下，`decisionIntervalTicks` 只作为真实唤醒的防抖下限，不再作为周期性 LLM 轮询间隔。
5. 同一时刻已有 Agent run 时不排队新的全局规划，等待当前补丁落图后再基于新 revision 决策。

### 14.3 职责路由

- 尚未建立首个阶段门时，只调用最高权限的阶段作者，当前 workspace 为红方指挥员。
- 压制门成功后的实例行动规划只调用执行人员；没有 frontline 时才依次回退到参谋或指挥员。
- action 失败重规划只调用该目标的 owner。参谋和指挥员不再与 owner 并发复述失败。
- 最终收束继续只由指挥员执行；普通无阶段门 workspace 保留原 Agent 循环兼容行为。

### 14.4 CP 断联状态机

1. 拉取世界快照失败时不再递增 runtime tick，不修改 TaskGoal 图，也不启动 Agent。
2. session 保持 `running/deciding`，健康状态改为 `waiting_control_plane`；保留最后世界快照、TaskGoal、命令账本和模型记录。
3. 重试间隔按 1、2、4、8、16、30 秒指数退避，30 秒封顶；相同退避档位不重复打印错误日志。
4. 页面和执行器轮询在断联期间读取缓存，避免绕过退避持续访问失效 CP。
5. 同一 CP 地址恢复后，运行时恢复原 tick 频率并从保留 tick 的下一帧继续，阶段门和 action 状态不重置。
6. 指挥室状态显示“等待 CP 重连 · 状态已保留”，并展示当前重试间隔；不再显示为决策已经停止。

### 14.5 验证记录

- 新增阶段规划/执行规划职责路由回归：三角色 workspace 首阶段只运行指挥员，门控完成后只运行执行人员。
- 新增 CP 失败/恢复回归：失败期间 tick 保持不变、session 保持运行、页面读取缓存；恢复后同一 session 从下一 tick 继续。
- runtime-agent 全量测试 635 项通过、1 项按配置跳过；TypeScript 构建通过。

## 15. 2026-10-09 首轮模型 Patch 格式失败恢复

### 15.1 运行证据

想定 `sr_234596558109962242` 的首轮阶段规划由 `red-simulation-commander` 在 runtime tick 32 发起。模型服务正常返回 HTTP 200，耗时 7.0 秒，消耗 input 10325、output 1158、reasoning 662、cached input 4480 tokens。模型生成了绑定火控雷达 `234267188224286757` 与电子战 UAV `234267188224286833` 的压制窗口里程碑。

该产物没有进入目标图，直接原因是模型同时输出了 `parentTaskGoalId: null`。TaskGoalPatch schema 将该字段定义为可省略的非空字符串，`null` 因而导致整项 patch 校验失败。原错误只记录 `Invalid TaskGoalPatch schema in LLM output`，无法从页面确定具体字段；同时事件驱动模式会在一次全局规划后休眠，使首轮格式失败没有补偿机会。

### 15.2 修复规则

1. 在 schema 校验前，只对 TaskGoalPatch 中定义为可选或带默认值的字段执行 `null -> omitted` 归一化；必填字段仍严格拒绝。
2. schema 失败记录最多四条字段路径和校验原因，例如 `parentTaskGoalId: Expected string, received null`。
3. 同一 GlobalGoal、同一目标图 revision 的全局规划失败时自动安排一次重试。第二次仍失败则停止自动重试，避免格式错误造成无限模型调用。
4. 成功完成规划或目标图 revision 改变后清理失败计数，不影响后续事件驱动决策。

### 15.3 验证记录

- AgentLoop 测试覆盖可选父目标、协调组、重试引用和 attempt 编号为 `null` 时按缺省字段接收。
- 无效必填结构仍被拒绝，并返回字段级错误。
- 事件驱动全局规划首轮失败后只自动重试一次；重试成功后继续休眠，不形成固定 tick 模型轮询。

## 16. 2026-10-09 末段重复打击、误审核与最终汇总修复

### 16.1 本轮运行证据

最终目标 `sr_234596558109962242` 本轮共完成 35 次模型请求，累计耗时 1,134,477 ms，平均 32.4 秒，最长 79.5 秒；累计输入 461,532 token、输出 264,824 token，其中推理 token 232,867，总计 726,356 token，缓存命中输入 155,264 token。末段单轮仍需要约 30 至 57 秒，主要消耗来自失败目标的第 4 至第 6 次重复重规划，以及每轮携带当前 TaskGoal 局部图、世界状态和执行器契约后的长推理输出。

从 runtime tick 1510 开始，规划摘要的 `targets=0`，但融合账本仍保留 5 条 `stable/confirmed` Track。后续 tick 1519、1576 和 1601 仍把这些 Track 当成可打击 M901，继续生成第 4 至第 6 次替代 Action。这里的 `targets` 是当前阵营实时发现集合，Track 是历史融合记忆；旧实现没有在两者冲突时建立收束优先级，导致页面已经没有当前发现目标，Agent 仍围绕旧 Track 重试。

三次人工审核分别对应 `parallel-clear-b4/b5/b6`，审批类型均为 `task_goal_out_of_scope`。这些节点是执行人员创建的密封并行协调 milestone，不绑定执行器。权限层过去只把带 `contribution + successCriteria.stageGate` 的态势里程碑视为结构化授权目标，因而对合法聚合批次退回自然语言范围匹配，最终误判为超范围。实际打击执行器的派发记录均为 `approvalRequired=false`，人工审核并非武器动作的风险策略触发。

### 16.2 当前发现集合与融合 Track 的收束规则

1. `targets` 继续表示当前阵营实时发现集合；`tracks` 保留发现历史、来源和身份融合结果。
2. 当前对方目标集合连续 3 个世界帧为空后，写入 `currentDiscoveryEmptyStable`。单帧空集合不触发收束。
3. 任一最新 Action 已进入命令派发、等待引擎 ACK/反馈或实际执行状态时，不取消任务，也不提前生成报告。
4. 至少已有一个物理 Action 成功、没有命令在途且当前发现稳定为空时，取消只依赖旧 Track 的未下发最新重试，并关闭其聚合 milestone。
5. 收束判断在此状态下不再把融合 Track 当作剩余可行动目标，不再唤醒执行人员做下一次打击规划。
6. 运行时随后只调用 supervisor 进行最终评估；supervisor 无有效结论时沿用运行时证据兜底报告。报告生成后停止 orchestrator。

该规则表达的是“基于本方有限观测完成本轮任务收束”，不把当前不可见直接改写为引擎真值毁伤。被取消的旧 Track 重试、偏靶和失败命令仍保留在 TaskGoal 树与报告统计中。

### 16.3 并行批次权限修复

同一 Agent 持有、同组、无执行器，并同时具备以下结构字段的 milestone 作为合法协调节点直接放行：

- `coordinationGroupId`；
- `decompositionStatus=sealed`；
- `executionMode=parallel|sequential`；
- `completionPolicy=all|any`；
- 并行模式具有正数 `maxConcurrency`。

开放分解、缺少并发上限或跨 owner/group 的节点不获得该结构授权。执行器契约明确配置 `requiresApproval`，或角色明确要求审核高风险执行器时，原人工审核流程继续生效。

### 16.4 最终结果汇总模块

legacy 指挥室顶部新增“最终结果汇总”按钮，打开独立汇总模块。最终报告生成前展示：TaskGoal 总数、未终态数、当前发现目标数、待人工确认数、当前 tick、决策阶段和具体阻塞 TaskGoal。报告生成后展示：

- 最终目标原文、完成/部分完成/失败结论和依据；
- TaskGoal 成功、取消和未完成统计；
- 命令成功、失败、重规划和偏靶统计；
- 当前剩余发现目标、剩余事项和评估条目；
- 评估 Agent、证据来源、tick 与证据引用；
- 本轮模型请求、输入/输出 token、缓存命中量和命中率。

顶部按钮在报告生成后显示“已生成”，最终汇总不再依赖右侧模型思考区的小型结果卡片。

### 16.5 回归要求

1. 合法密封并行协调 milestone 不产生 `task_goal_out_of_scope` 审批。
2. 开放或无界并行 milestone 仍不能绕过权限判断。
3. 当前发现连续 3 帧为空时，未下发的旧 Track 重试及其聚合批次进入取消终态。
4. 命令在途时，即使当前发现为空也保持原状态并等待引擎反馈。
5. 收束只产生一次 supervisor 最终评估，报告落盘后停止继续攻击规划。
6. legacy 页面脚本可解析，顶部按钮能分别呈现“尚未生成”和完整报告状态。
