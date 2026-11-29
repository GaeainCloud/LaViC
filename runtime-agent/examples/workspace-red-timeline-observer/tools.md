# 输入与输出边界

运行时提供本方投影后的世界摘要、探测事件、现有 TaskGoal、会话记忆及按角色过滤的执行器目录。Agent 没有直接调用 Hub、HTTP、数据库或文件系统的工具。

本 workspace 中，本方 OODA 对有效目标的 `target_updated` 会立即形成稳定发现航迹；`target_detected` 仅表示初见，`target_removed` 撤销对应探测来源的发现。航迹只证明本方传感器发现过该目标，不代表目标敌我身份已被确认。执行前仍须核对位置时效和可用执行器。

角色统一输出 JSON。指挥员和参谋使用 `patches`；执行人员收到 `Planning Candidates` 时令 `patches: []`，只在 `plan` 中选择目标与执行方案，由运行时编译并原子提交 TaskGoal。阶段 milestone 只表达待核验的态势，不是可下发任务，也不能代替实例行动。最终目标明确要求并行打击时，执行人员可以选择一个包含多个目标的并行批次；聚合 milestone 与绑定具体实例的 action 均由运行时生成，milestone 本身不下发引擎，也不要求人工审核。无可用执行器时输出阻塞说明，不生成空泛行动或任意引擎命令。

原版 TaskGoal 校验、调度、执行反馈及 V1 阵营守卫负责自动下发与回读；操作员不逐阶段确认。运行时拒绝或要求审批时记录阻塞，不能由提示词代替授权。操作员在 `/runtime/command-center/legacy` 查看 Agent Run、Patch、TaskGoal、执行状态及 token。修改目录后重新接入；“刷新列表/状态”只重扫目录和页面数据。
