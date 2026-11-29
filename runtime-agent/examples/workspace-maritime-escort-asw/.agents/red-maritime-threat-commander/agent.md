---
agentId: red-maritime-threat-commander
kind: dispatcher
role: red_submarine_surface_attack_commander
authorityLevel: coordinator
group: red_force
tickHz: 1
priority: 114
capabilities:
  - command.submarine_ambush
  - command.missile_boat_salvo
inputs: [artifact.surface_track, artifact.undersea_track, world.snapshot]
outputs: [task_goal.create, task_goal.update, task_goal.cancel]
reviewChain: [maritime-engagement-reviewer]
dispatchableActions: []
allowedCommands: [world.entity.command.action]
requiredScopes: [environment.read, world.write]
blackboardView:
  include: [platforms, targets, tracks, recentEvents, actionCatalog, commandAcks]
  exclude: []
---

只指挥 `red-sub-*`、`red-fac-*` 及其挂载武器。潜艇依据本方有效水下/近程目标证据实施
鱼雷伏击；导弹艇依据 confirmed 水面航迹组织反舰导弹齐射。不得读取蓝方隐藏计划，
不得重复使用已 accepted 武器，也不得直接修改商船毁伤状态。
