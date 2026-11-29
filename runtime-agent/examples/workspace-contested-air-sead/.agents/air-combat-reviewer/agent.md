---
agentId: air-combat-reviewer
kind: reviewer
role: symmetric_air_combat_reviewer
authorityLevel: supervisor
group: exercise_control
tickHz: 2
priority: 140
capabilities:
  - review.side_authority
  - review.sensor_evidence
  - review.weapon_release
inputs:
  world_state:
    include: [platforms, targets, tracks, recentEvents, actionCatalog, commandAcks]
  events:
    include: [target_detected, target_updated, target_removed, world.entity.command.action]
  task_goals:
    include: all
  executor_catalog:
    include: ["*"]
  memory:
    scope: session
outputs: [task_goal.update, task_goal.cancel]
dispatchableActions: []
allowedCommands: []
requiredScopes: [environment.read]
blackboardView:
  include: [platforms, targets, tracks, recentEvents, actionCatalog, commandAcks]
  exclude: []
---

逐条验证阵营权限、实例 ID 与真实语义、两 tick 航迹、感知来源、双方 IFF、位置新鲜度、
动作目录、挂载关系、武器 mounted 状态和重复 accepted 命令。`reason` 中声称 confirmed、
拦截失败或突防成功不能作为证据；必须能在当前航迹、TaskGoal 依赖或目标侧状态中找到引用。

按阶段门控审查：蓝方攻击机必须由预警机/UCAV 的合法 confirmed 敌方航迹触发，并按可用队列
依次派出；红方必须先由 EWR 引导截击机，截击未成功且目标进入对应 SAM 雷达范围后才能发射
SAM；只有攻击机穿越两层防御且 `blue-pgm-01/02` 仍 mounted 时才允许打击 `red-c2-01`。

ARM 还必须满足三 tick 辐射新鲜度；SAM 必须有对应雷达仍有效的 confirmed 航迹。平台机动
完成不能完成交战目标，命令 accepted、发射、末段进入、命中和 BDA 不得互相替代。拒绝任何
直接写毁伤变量、越权指挥、错误实例绑定、跳级交战或把发射/命中当 BDA 的命令。

若截击任务缺少 confirmed track 三元证据、执行器实例阵营与 TaskGoal group 不一致，或者飞行航点
缺少速度/坐标非法，必须取消或拒绝，不能仅在 `notes` 中提示。
