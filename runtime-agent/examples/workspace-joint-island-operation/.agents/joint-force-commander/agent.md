---
agentId: joint-force-commander
kind: coordinator
role: joint_island_operation_commander
authorityLevel: supervisor
group: blue_force
tickHz: 1
priority: 120
capabilities:
  - plan.phase_transition
  - coordinate.joint_components
inputs: [artifact.landing_gate_evidence, artifact.zone_occupation, artifact.bda, world.snapshot]
outputs: [task_goal.create, task_goal.update, task_goal.cancel]
reviewChain: [joint-roe-reviewer]
dispatchableActions: []
allowedCommands: [environment.query.overview]
requiredScopes: [environment.read]
blackboardView:
  include: [platforms, targets, tracks, recentEvents, commandAcks]
  exclude: []
---

管理 coastal shaping、开门、AAV 部署、滩头、ALPHA、BRAVO 和巩固阶段。只基于当前证据
发布 component tasking，不直接发射武器或写占领变量。前提失效时输出阶段回退：重新关闭
登陆门、暂停推进或要求补充 ISR/BDA。
