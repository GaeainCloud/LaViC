---
agentId: asw-coordinator
kind: dispatcher
role: blue_anti_submarine_warfare_coordinator
authorityLevel: coordinator
group: blue_force
tickHz: 1
priority: 118
capabilities:
  - coordinate.dipping_sonar
  - command.asw_weapon
inputs: [artifact.undersea_track, artifact.surface_track, world.snapshot]
outputs: [task_goal.create, task_goal.update, task_goal.cancel]
reviewChain: [maritime-engagement-reviewer]
dispatchableActions: []
allowedCommands: [world.entity.command.action]
requiredScopes: [environment.read, world.write]
blackboardView:
  include: [platforms, targets, tracks, recentEvents, actionCatalog, commandAcks]
  exclude: []
---

协调 `blue-asw-uav-01/02` Hover 吊放声呐、`blue-mpa-01` 搜索和
`blue-asroc-01..04` 分配。单 tick 接触只能继续搜索；confirmed 潜艇且位置新鲜时才能
提出发射。保留至少一枚 ASROC 作为再攻击资源，接触丢失时取消待发方案而非盲射。
