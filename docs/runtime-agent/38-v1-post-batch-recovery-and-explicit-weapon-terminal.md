# V1 批次续行与武器终态闭环修复设计

## 1. 设计目标

本轮修改解决一次打击批次结束后，runtime-agent 长时间不产生下一批 TaskGoal，或把仍存在的目标误判为无候选的问题。V1 的最终目标驱动方式、原有 agent 循环、阶段门和批次完成后再规划的原则保持不变。

具体目标如下：

1. 规划、最终目标收敛和页面展示共同使用阵营投影给出的 `currentTargets`，避免同一时刻出现“页面还有目标、规划器无目标、汇总认为已完成”三种结论。
2. 每批 TaskGoal 全部结束后，只要仍有可执行目标和可用物理执行器，就必须在有限 tick 内进入下一轮规划，不能依赖偶然出现的事件唤醒。
3. 普通 `target_updated` 不直接触发 LLM；只有可规划目标集合或可用物理执行器集合发生变化时才唤醒规划，从而兼顾响应速度和 token 成本。
4. 对模型输出实行原子校验：存在可执行候选时不能用无条件 `wait_for_event` 跳过规划；同一物理执行器在一个并行批次中最多使用一次。
5. 重试耗尽后把对应失败叶节点及其目标完整交给模型处置，模型必须选择重新分配、等待明确条件、确认已完成或判定不可达，并保留 TaskGoal 派生关系。
6. 优先消费引擎已经提供的武器明确终态；300 tick 超时只作为引擎终态缺失时的最后保护，不再成为正常失败反馈路径。
7. 单个执行器契约异常只能隔离该执行器，不能清空整个目录并阻断后续规划。

## 2. 本轮日志暴露的问题

当前运行中 15 条命令有 7 条完成，5 条偏离目标，3 条在 300 tick 后才因执行器消失被判定为 lost。最后仍有 6 个已发现目标，其中两个从未分配，两个重试耗尽，两个受阶段约束。最近一次 agent 决策却得到 0 个候选并进入 `wait_for_event`，此后系统既无在途 TaskGoal，也无新的模型规划。

问题由几条链路叠加造成：

- 上游已经形成权威 `currentTargets`，规划器又将它和旧的 `targets`、`terminalTargets`、recent events 二次投影，导致有效目标被旧证据排除。
- 事件驱动调度只识别少数事件，忽略频繁的 `target_updated` 是合理的，但缺少“候选集合发生变化”这一语义唤醒条件。
- `wait_for_event` 只限制重试恢复目标，对普通可执行目标仍可返回空计划。
- 重试触发只携带裁剪后的最新叶节点，被后续派生节点覆盖的失败节点可能无法映射回目标。
- 执行器数量按 target-executor 选项计数，同一个物理发射平台会在多个目标下重复出现，不能代表并发容量。
- 引擎快照已把回收武器表示为 `status=removed`，并通过 `effectState=destroyed|invalid`、`effectReason=physical_hit|lifespan_invalid` 给出原因；runtime-agent 没有及时读取 platform 终态，只能等待 300 tick 的“平台消失”兜底。
- 契约批量刷新使用 `Promise.all`，一个异常响应会让整个批次失败并长期保留陈旧目录。

## 3. 统一口径

### 3.1 当前目标

阵营世界状态只要显式提供 `currentTargets`，它就是该 tick 唯一的当前目标集合。规划器可以去重和排序，但不得再用低层 `targets`、`tracks`、历史终态或 recent events 删除其中的记录。

只有在上游没有提供 `currentTargets` 时，公共投影函数才从 `targets + tracks - terminal evidence` 生成兼容视图。

最终目标完成条件仍需同时满足：

- `currentTargets` 为空；
- 没有在途行动；
- 没有待恢复失败分支；
- 阶段门和最终目标约束均已满足。

### 3.2 规划机会指纹

每个活动最终目标维护一个规划机会指纹，内容只包括：

- 可选目标：`targetId + planningState + targetRole`；
- 可用物理资源：去重后的 `resourceKey`；
- 当前阶段门产生的候选结果。

它不包含位置、更新时间或原始事件文本，因此目标持续移动不会造成 LLM 轮询。目标进入或离开候选集、重试状态改变、执行器恢复或消失时，指纹才改变。

### 3.3 批次续行

调度顺序为：

1. 处理在途命令反馈并收敛 TaskGoal；
2. 完成里程碑聚合；
3. 重新计算规划机会指纹；
4. 若无在途行动且存在“目标 + 唯一可用物理资源”，在指纹变化时立即唤醒规划；
5. 若事件和图修订均遗漏了变化，连续 2 tick 保持可执行空闲状态时触发一次兜底唤醒；同一指纹只触发一次，避免模型空转。

## 4. 规划有效性与恢复分支

`PlanningCandidateSet` 增加 `executorOptionCount` 和 `uniqueExecutorResourceCount`。前者用于诊断匹配关系，后者才表示本批次的并发容量。

当存在至少一个带可用执行器的候选目标时，`wait_for_event` 无效。模型必须创建批次，或者在确有恢复上下文时给出可验证的完成/不可达结论。

重试耗尽触发模型时，运行器在常规上下文裁剪后补回所有 `requiredRecoveryTaskGoalIds` 对应的节点。候选构建保留这些节点，即使它们已被后续节点 supersede，也应优先把目标的 `recoveryFromTaskGoalId` 绑定到本轮要求处置的节点。这样生成的新 action 可以用 `supersedesTaskGoalId` 形成可见树关系。

## 5. 引擎终态消费

不通过距离或运行时间猜测命中/自毁。处理顺序如下：

1. 目标明确出现 accepted terminal effect：命中或由其他火力完成；
2. 明确 miss/off-target/lost 事件：立即重规划；
3. 快照中分配的武器平台出现 `removed/destroyed/disabled/invalid/dead/inactive/expired/self_destructed/out_of_fuel/intercepted`：若目标仍有效，立即以 lost 结束本次尝试，并记录 `effectReason`；
4. 只有平台记录和明确事件都缺失时，才在 300 tick 后使用“执行器从快照消失”的兼容兜底。

命令关联继续使用 command resource IDs 与 platform IDs，避免把其他并发武器的终态归到当前 TaskGoal。

## 6. 执行器目录容错

契约获取改为逐项收集。成功的契约立即装载；缺失或格式错误的执行器被跳过，并在 catalog health 中记录 `skippedExecutorIds`。只要至少一个 Agent API 执行器有效，就更新目录并标为 degraded；若所有 Agent API 项都无效，则保留上一版目录。

degraded 状态会让下一次刷新继续拉取契约，即使上游 catalog version 和 etag 没变化，从而允许瞬态故障自动恢复。

## 7. 可观测性

运行状态增加每个最终目标的规划机会：候选目标数、执行器选项数、唯一物理资源数、是否可执行、计算 tick 和指纹。日志记录候选指纹变化和兜底唤醒原因。页面可据此区分：

- 正在等待在途批次；
- 有目标但无执行器；
- 有可执行机会，正在等待/运行 agent；
- 无当前目标，正在进行最终收敛。

## 8. 验收标准

1. 显式 `currentTargets` 中的目标不会被旧终态记录删除。
2. 上一批结束后，候选从 0 变为非 0 时，不依赖特殊事件即可启动下一次规划。
3. 同一候选指纹不会每 tick 调用模型。
4. 有普通可执行目标时，`wait_for_event` 被编译器拒绝。
5. required recovery 节点即使已被 supersede 也能映射到目标并生成派生 TaskGoal。
6. 快照出现武器明确 invalid/removed 且目标仍活动时，当 tick 即产生 lost/replan_required；仅“平台缺席”仍保留 300 tick 兜底。
7. 一个无效契约不会清空其他有效执行器，健康状态可见并可自动恢复。
8. 规划批次的最大并发数不超过去重后的物理资源数量。

## 9. 边界

本设计仅覆盖 V1 接入和 legacy command center 使用的 runtime-agent 链路。不改变原有 agent 角色、提示词主体、阶段门含义和“批次完成后重新规划”原则，也不新增基于距离的命中推断。
