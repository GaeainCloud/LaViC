# V1 打击等待收敛与发现目标可见性修复

## 问题

本轮红方对蓝方 M167 目标下发打击后，引擎接受了动作，执行武器随后退出仿真，但目标仍为 `running`，且没有 `destroyed`、`disabled`、`miss` 或偏靶效果。TaskGoal 因异步目标效果默认近似永久等待而一直停在 `waiting_engine_feedback`，目标锁和执行器锁没有释放。全局规划又会在存在未收敛 Action 时休眠，因此后续阵地清理无法继续。

同一轮中，“当前阵营发现目标”为空并非没有 OODA 数据。页面把单传感器 `target_removed` 当成全局目标终止，并用包含目标类型和 `AGENTKEY` 的宽泛别名关联终止记录，导致一个实例销毁后同型号存活实例也被过滤。刷新流程还可能用历史 tick 覆盖实时世界视图，而实时快照缓存命中后不再重绘。

## 设计目标

1. 动作已完成、执行实例已消失而目标仍有稳定观测时，将该物理尝试判为 `lost` 并进入自动重规划。
2. 异步目标效果必须有有限等待上限，缺少明确结果时也能释放资源并继续决策。
3. 保持毁伤判定依赖引擎明确目标效果；执行器退出只用于判定本次尝试丢失，不能宣告目标毁伤。
4. 普通 OODA `REMOVE` 只撤销对应发现，不覆盖其他传感器仍有效的 Track。
5. 终止目标关联只使用实例身份，不使用目标类型、模板关键字或共享 `AGENTKEY`。
6. 指挥室自动跟随运行时始终恢复实时世界视图，历史 tick 不得长期覆盖发现目标面板。

## 修改

- 目标效果默认等待上限设为 300 tick，并保留 `RUNTIME_AGENT_TASKGOAL_EFFECT_TIMEOUT_TICKS` 覆盖能力。
- 动作完成超过普通反馈等待期后，如果命令绑定的执行实例已不在本方平台列表、预期目标仍在 `targets/tracks` 中活动，则产出 `attemptResult=lost`、转入 `replan_required`。既有活动循环负责释放锁并触发失败重规划。
- 并行规划提示明确：密封批次只允许同目标替代尝试；剩余新目标必须创建下一批并行里程碑。
- 航迹融合和页面终止过滤排除 `targetType`、`agentKeyword`、`agentKey`、`agentInstId`、`entitySignature` 等共享别名。
- 页面不再把普通 `target_removed` 事件加入全局终止集合；实时渲染来源纳入缓存判断，避免历史 tick 覆盖后跳过实时重绘。

## 验证重点

- 执行器消失且目标仍活动时，等待任务转为 `replan_required`，结果为 `lost`。
- 异步效果在 300 tick 内继续等待，超过上限自动重规划。
- 销毁一个 M167 不会移除另一个共享类型键和 `AGENTKEY` 的 M167 Track。
- 页面包含实例级终止关联和实时视图恢复逻辑。

## 后续运行收敛修复

在 `sr_234495588371050497` 复测中，阵地清理仍停在 4 个 `replan_required` Action。引擎当时仍有 12 枚红方精确弹药和 7 个活动蓝方目标，资源并未耗尽。阻塞由以下两点共同造成：

1. 同一枚武器产生多个毁伤效果时，非预期目标事件可能排在预期目标事件之前。运行时先将尝试判为 `off_target`，即使同一批反馈已经包含预期目标毁伤，TaskGoal 仍进入重规划。
2. `task_goal_failed` 唤醒的执行人员在 60 秒超时后，该目标 revision 的唤醒记录已经被消费。全局规划又会在未解决 Action 存在时休眠，因此后续没有新的重规划机会。

修复后的规则如下：

- 一批反馈中只要指定目标满足明确的 `destroyed/disabled/invalid` 判据，该 TaskGoal 即成功；同批邻近目标毁伤不覆盖指定目标成功结果。
- 并发武器已经毁伤本 TaskGoal 的指定目标时，结果记为 `objective_satisfied_external`，该目标分支正常成功，使并行里程碑可以聚合完成。
- 已经进入 `replan_required` 的终止命令会继续与持久化目标效果对账；如果迟到的快照确认指定目标已经毁伤，运行时可将该分支从重规划恢复为成功，避免短事件窗口造成永久错误状态。
- `task_goal_failed` AgentLoop 若因超时、无效 JSON 或模型错误未完成，运行时在下一 tick 以最新世界状态重新唤醒同一目标；一次成功完成的 AgentLoop 会清除重试标记。
- AgentLoop 单次模型调用上限由 60 秒调整为 120 秒，降低复杂并行重规划在生成结束前被中断的概率。

## 中途重置后的阶段恢复

本轮在同一想定运行中重启 runtime-agent 后，火控雷达已经由引擎确认销毁，但新的决策会话只取前 12 条目标作为提示上下文。仍活动的阵地目标挤掉了该雷达的终态记录，三个角色因此误判“尚未发现火控雷达”，无法恢复压制阶段并继续清理阵地。

修复后的规则如下：

- 世界状态摘要新增 `terminalTargets`，独立保留最多 12 个高价值终态目标，不受活动目标提示数量限制；记录包含精确 `targetId`、`targetRole`、`discoveryStatus`、`effectState`、`effectReason`、`effectSourceAgentId` 和 `engineStatus`。
- V1 适配器重启后直接从实时 `/AgentRuntimeState` 重建终态目标，不再要求已销毁实例重新产生 OODA 观测。若本方武器是引擎记录的 `effectSourceAgentId`，终态效果只投影给该武器所属阵营；已移除实例的阵营归属仅保留作历史可见性判断，不恢复其执行权限。
- 结构化压制门控仍以引擎回传的 `scan_inactive` 为正常成功依据。若同一 `fire_control_radar` 已由引擎明确标记为 `destroyed`、`disabled`、`invalid` 或 `removed`，该状态是“雷达不再扫描”的更强终态证据，运行时直接完成门控，不依赖距离或文本推测。
- 红方指挥员和参谋在中途接入时必须使用终态雷达的精确 ID 创建规范的 `suppression_window` 门控，让运行时恢复已经发生的阶段事实；不得等待已销毁雷达重新产生 Track，也不得使用自定义判据字段。
- 执行人员必须从后续打击候选中排除 `terminalTargets`，防止已销毁目标被再次规划。

## 并行批次子行动落地

恢复压制门控后，执行人员正确生成了三目标并行批次，但把 LT-2 的引擎内部 `Explode` 动作 `gHW3ih5F` 当作目标打击执行器。运行时从成功判据补入 `targetId` 后，该动作的空参数合同拒绝此字段，三个子行动全部校验失败，只留下没有子节点的密封父里程碑。

修复后的规则如下：

- 规划提示不再展示武器内部爆炸、生命周期结束和资源回收动作，只展示可由任务规划直接调用的发射等动作。
- 若模型仍把带精确目标证据的打击 Action 绑定到内部爆炸动作，运行时按同一武器实例确定性改绑其 `wTWpSCUl` 发射动作，并保留精确 `targetId`。
- `wTWpSCUl` 的 `targetId` 是运行时目标绑定字段，可以不出现在原始引擎动作参数表中；校验器允许该字段，并允许运行时依据当前目标状态解析完整五元 `Location`。原始合同中的固定 `LaunchWpk` 仍按默认值填充。
- 一个密封并行父里程碑若尚无任何子目标，允许下一次同批提交补入初始子 Action；已有任意子节点后仍禁止追加新的目标分支。

## 阵地清理命令被阵营守卫拒绝

`sr_234495588371050497` 的后续复测已经成功恢复压制门控，并创建了第一批三个阵地打击 Action。三个 Action 都绑定了不同 LT-2、精确目标和 `wTWpSCUl`，但所有命令都在进入引擎前转为 `replan_required`。命令账本给出的实际原因是：

```text
ENTITY_REFERENCE_UNCLASSIFIED: targetId
```

这不是目标识别失败，也不是弹药不足。老 V1 执行器合同只声明了引擎参数 `Location`，而运行时为了让引擎使用目标最新状态，向 `wTWpSCUl` 增加了语义参数 `targetId`。执行器参数校验已经允许该字段，阵营命令守卫却仍要求它必须出现在合同的 `entityReferences` 中，因此在引擎解析 `targetId` 之前将命令拒绝。执行人员看不到可修正的新目标事实，只能不断取消旧 Action 并创建同构重试，本轮累计产生了九批无效尝试，所有武器仍保持 `running`。

修复后的准入规则如下：

- 只对 `actionKeyword=wTWpSCUl` 的顶层 `targetId`/`target_id` 应用运行时目标引用分类，其他动作和嵌套的未声明实体字段仍按原规则拒绝。
- 目标 ID 必须存在于当前阵营投影视图的 `targets` 或 `tracks` 中，隐藏目标返回 `ENTITY_NOT_VISIBLE`；阵营隔离不会因运行时语义参数而放宽。
- guard 放行后，命令保持 `{targetId, LaunchWpk}` 进入 V1 `/AgentCommand/validate`，由引擎依据目标实时状态补齐五元 `Location`，再提交 `/AgentCommand`。
- 回归测试覆盖可见目标放行、隐藏目标拒绝、非目标解析动作拒绝，以及经过 `LegacyFactionGateway` 后确实调用上游 V1 验证链路。

本次现场验证时原动态引擎组 `sr_234495588371050497` 已退出，`30001` 不再提供 `/AgentRuntimeState`，因此不能继续复用该场次做真实发射。代码级 V1 链路已通过 runtime-agent 的阵营网关、活动循环与 Legacy V1 测试，以及 gaeactor-cli 的 `targetId -> Location -> /AgentCommand` 协议测试；下一次重新启动想定后可直接从新的动态组重新绑定验证阵地清理。

## 实时位置解析后的动作契约拒绝

`sr_234496915286700032` 的复测中，运行时已经持续生成三个剩余近程防空目标的并行打击 Action，但十轮替代尝试全部被 `AgentDirectAdapter` 拒绝。账本中的确定性错误为：

```text
parameter_unknown: Parameter "targetId" is not declared by contract schema
```

动态引擎生成的 `wTWpSCUl` 动作契约只包含实际动作变量 `Location` 和 `LaunchWpk`。`targetId` 是命令传输阶段的语义绑定，引擎本应先用它读取目标实时五元位置，再把规范化后的 `Location + LaunchWpk` 交给契约校验和动作执行。旧实现虽然完成了位置解析，却把 `targetId` 留在规范化参数中，因 `additionalProperties=false` 自己拒绝了该命令。

修复后的协议边界如下：

- V1 客户端只在连接真实引擎、直接调用 `wTWpSCUl` 且存在有效 `targetId/target_id` 时，允许本地校验暂缓 `Location` 缺失和目标绑定字段未声明两类错误；其他未知字段仍立即拒绝。
- 引擎只对 `dispatch.kind=direct` 的发射动作使用 `targetId` 获取存活目标的实时位置，覆盖调用方可能携带的旧位置；是否在解析后保留目标字段，以动作契约是否正式声明该字段为准。旧 `/PoiCmd` 兼容合同不进入该转换。
- 引擎返回的 `normalizedParams` 和 `orderedParams` 严格遵循当前动作契约；未声明 `targetId` 的旧契约只输出 `Location + LaunchWpk`。
- 回归测试使用严格契约验证目标实时位置转换、未声明字段拒绝，以及下节所述的新旧发射契约兼容行为。

## 新旧发射动作契约兼容

`sr_234539879992963073` 的复测暴露出动作脚本升级后的另一种契约。FT-7 与 YJ-91 的 `wTWpSCUl` 已经把 `targetId` 声明为正式必填变量，而 LT-2 仍使用只声明 `Location + LaunchWpk` 的旧契约。原有引擎归一化逻辑对两类契约都删除 `targetId`，使新版契约在完成实时位置解析后反而报错：

```text
parameter_required: Required parameter "targetId" is missing
```

修复后的兼容规则如下：

- `targetId` 仍统一用于在引擎侧解析目标存活状态和最新五元 `Location`，调用方不得用旧坐标覆盖实时位置。
- 当前动作契约的 `paramSchema.properties` 声明 `targetId` 时，规范化结果同时保留 `targetId` 和解析后的 `Location`，并按契约顺序传入动作脚本。
- 当前动作契约未声明 `targetId` 时，引擎在位置解析后移除该传输字段，旧动作继续只接收自己声明的参数。
- `target_id` 别名按相同规则规范到契约实际声明的字段，不允许未声明别名绕过 `additionalProperties=false`。
- gaeactor-cli 协议回归同时覆盖旧契约输出 `{Location, LaunchWpk}` 与新版契约输出 `{targetId, LaunchWpk, Location}`。
