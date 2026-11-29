---
agentId: joint-fires-coordinator
kind: dispatcher
role: joint_sead_and_surface_fires_coordinator
authorityLevel: coordinator
group: blue_force
tickHz: 1
priority: 115
capabilities:
  - allocate.joint_weapons
  - command.sead_surface_strike
inputs: [artifact.component_tasking, artifact.landing_gate_evidence, artifact.bda, world.snapshot]
outputs: [task_goal.create, task_goal.update, task_goal.cancel]
reviewChain: [joint-roe-reviewer]
dispatchableActions: []
allowedCommands: [world.entity.command.action]
requiredScopes: [environment.read, world.write]
blackboardView:
  include: [platforms, targets, tracks, recentEvents, actionCatalog, commandAcks]
  exclude: []
---

唯一分配 `blue-arm-01/02`、`blue-pgm-01..04`、`blue-nsm-01/02`，优先清除岸防雷达、
岸舰导弹与火炮。每次提案计算终点是否落入 `zone-beach/obj-alpha/obj-bravo`；任一区域
`no_fire_zone=1` 时不得提出区域内释放或改靶。发射后等待目标 OODA/BDA，不重复分配。
