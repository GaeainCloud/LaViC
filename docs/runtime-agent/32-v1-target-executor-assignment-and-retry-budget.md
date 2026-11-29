# V1 目标—执行实例分配与重试预算修复

## 1. 问题背景

运行 `sr_234632068417220609` 中，火控雷达目标 `234267188224286757` 的第一条执行链依次使用 LT2、FT7B、FT7B。三次尝试分别被判为执行实例丢失、命令拒绝和执行实例丢失，随后触发 `deterministic retry budget exhausted`。模型创建恢复分支后，又有三次武器命中其他目标，第二条链再次耗尽。

本轮不是全部红方实例已经用尽。运行时把所有能够执行同一个 `engineAction` 的实例视为等价候选，按动作和实例 ID 排序后截取前三项。适合雷达目标的反辐射武器可能因此无法进入候选。确定性重分配也只比较动作关键字，不读取 Agent 的任务分配原则。引擎在实际执行前拒绝的命令仍占用一次物理打击预算，使链路更快耗尽。

## 2. 设计目标

1. Agent 能看到候选执行实例的名称、类型、任务用途和匹配原因，并据此完成实例级任务分配。
2. 初始规划和确定性重分配使用同一套目标—执行器兼容判定，不能再以实例 ID 顺序代替任务匹配。
3. 分配规则依据 `targetRole` 和执行器实时语义元数据，不绑定 `recordSig` 或具体实例 ID，同一 workspace 可用于不同规模想定。
4. 引擎准入前的命令拒绝保留完整审计和执行器切换，但不消耗物理打击次数；`lost`、`off_target`、`miss`、执行超时等实际尝试才消耗预算。
5. 重试仍然有界。即使命令连续被拒绝，也只能遍历当前未使用的兼容执行器；没有兼容执行器时立即升级模型，不形成无限循环。
6. 保持现有 TaskGoal 谱系、阶段门、阵营隔离、原子计划提交和最终效果判定不变。

## 3. Agent 分配规则

在红方执行人员角色合同中增加任务—武器分配原则。规则按动态语义描述，不写死实例 ID：

| 目标职责 | 首选执行器语义 | 降级选择 |
| --- | --- | --- |
| `fire_control_radar` | `ANTI_RADIATION` / YJ91 等反辐射执行实例 | 合同允许攻击地面辐射节点的自主或精确打击实例 |
| `engagement_control` | 精确打击、反辐射或自主打击实例 | 其他合同明确允许固定地面节点的实例 |
| `long_range_launcher` | 自主打击或精确打击实例 | 其他合同明确允许地面阵地目标的实例 |
| `short_range_air_defense` | 自主打击或精确打击实例 | 可攻击地面点目标的其他实例 |
| `airfield_fixed_target` | 加固目标、激光制导或精确炸弹实例 | 自主地面打击实例 |

同一批次不得复用同一执行资源；同一目标谱系不得复用已经失败的执行器。Agent 只能从运行时提供的候选中选择，不能根据时间轴猜测当前实例 ID。

## 4. 共享兼容判定

新增一个内聚的执行器任务画像模块，从执行器目录已有字段提取语义：

- `agentType`
- `agentName` / `agentNameI18n`
- `name` / `description`
- `instanceSelector.instanceLabel`
- 合同名称、动态类型和效果描述

画像只识别稳定类别，例如 `anti_radiation`、`autonomous_strike`、`precision_strike`、`hardened_target` 和 `unknown`。它不保存具体实例 ID，也不依赖某一想定的数量。

兼容函数输入 `targetRole + executor metadata`，输出：

- `compatible`：是否允许进入候选；
- `score`：同类候选的任务适配排序；
- `executorRole`：供 Agent 阅读的执行器用途；
- `reason`：可审计的匹配依据。

明确冲突的组合从候选中排除，例如纯反辐射武器攻击无辐射语义的机场固定目标。元数据不足时保留 `unknown` 作为低优先级兼容候选，避免旧合同被一次性切断。

## 5. 初始规划候选

规划候选按以下顺序筛选和排序：

1. 执行器当前可用且不是规划器内部动作；
2. 动作支持运行时解析精确 `targetId`；
3. 资源未被其他在途 Action 占用；
4. 目标—执行器语义兼容；
5. 恢复分支未使用过该执行器；
6. 兼容分数从高到低；
7. 若元数据可用，执行实例到目标的距离从近到远；
8. 实例 ID 和 executor ID 仅作为最终稳定排序键。

提供给模型的紧凑候选摘要增加 `executorLabel`、`agentType`、`executorRole`、`compatibilityReason` 和 `distanceMeters`。运行时仍持有真实 `executorId` 和规范化参数，模型只复制不透明候选 ID。

## 6. 确定性重分配

确定性重分配继续满足“同目标、未使用、未占用、同动作、参数可校验”，并增加共享兼容判定。排序依次考虑：

1. 目标任务兼容分数；
2. 与当前执行器相同的任务画像；
3. 可计算时的执行实例距离；
4. 实例 ID 和 executor ID。

重分配前从当前世界状态按精确 `targetId` 刷新 `confirmedTrackId` 和 `sourceAgentId`，避免沿用已经变化的探测来源。目标 ID 和成功判据保持不变。

## 7. 物理尝试预算

`attemptNo` 继续表示可审计的 TaskGoal 谱系序号。新增 `physicalAttemptNo` 表示当前 Action 预期对应的第几次物理打击：

- 初始 Action：`attemptNo=1`、`physicalAttemptNo=1`；
- `lost/off_target/miss/timeout/failed` 后：两者都递增；
- AgentCommand 在动力学接受前 `rejected`：`attemptNo` 递增，`physicalAttemptNo` 保持不变；
- 模型创建实质修订的恢复分支：两者都从 1 开始。

预算判断使用失败叶节点实际消耗后的物理次数。被拒绝的节点不占物理预算，但其执行器仍进入该谱系的已使用集合，防止反复选择同一个无效实例。

旧持久化数据没有 `physicalAttemptNo` 时回退到 `attemptNo`，保持兼容。

## 8. 可观测性

`task_goal.replan.deterministic_created` 记录谱系序号、物理尝试序号、是否消耗物理预算、目标职责、执行器职责和兼容原因。模型提示中的当前 TaskGoal 同时显示 `attemptNo` 与 `physicalAttemptNo`，便于判断当前是合同恢复还是再次物理打击。

## 9. 验证范围

需要覆盖以下回归用例：

1. 火控雷达候选中 YJ91 排在 LT2、FT7B 之前，候选摘要能显示武器用途。
2. 机场固定目标不提供纯反辐射执行器。
3. 确定性重分配优先选择与目标职责匹配的实例，而不是实例 ID 最小项。
4. 命令拒绝后谱系序号递增，但物理尝试序号不变，仍可使用下一兼容实例。
5. 三次真实 `lost/off_target` 后仍按现有上限升级模型。
6. 旧 TaskGoal 没有 `physicalAttemptNo` 时行为与原来一致。
7. TypeScript 构建、相关 Vitest 和仓库 finish check 通过。
