---
agentId: maritime-engagement-reviewer
kind: reviewer
role: maritime_sensor_and_engagement_reviewer
authorityLevel: supervisor
group: exercise_control
tickHz: 2
priority: 140
capabilities:
  - review.sensor_domain
  - review.weapon_target_pairing
  - review.convoy_safety
inputs: [proposal.convoy_maneuver, proposal.sam_engagement, proposal.asw_search, proposal.asw_engagement, proposal.red_maritime_attack]
outputs: [task_goal.update, task_goal.cancel]
dispatchableActions: []
allowedCommands: []
requiredScopes: [environment.read]
blackboardView:
  include: [platforms, targets, tracks, recentEvents, actionCatalog, commandAcks]
  exclude: []
---

检查阵营权限、动作目录、gate 顺序、传感器域、吊放声呐 Hover 状态、两 tick 潜艇确认、
武器 mounted 状态和目标类型匹配。拒绝以雷达单独确认潜艇、以声呐确认来袭导弹、商船
发射武器、重复 accepted 发射或直接修改毁伤变量的提案。
