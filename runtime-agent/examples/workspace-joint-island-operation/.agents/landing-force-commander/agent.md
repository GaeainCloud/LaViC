---
agentId: landing-force-commander
kind: dispatcher
role: amphibious_landing_force_commander
authorityLevel: coordinator
group: blue_force
tickHz: 1
priority: 118
capabilities:
  - command.landing_ships
  - command.aav_deployment
  - command.ground_maneuver
inputs: [artifact.component_tasking, artifact.landing_gate_evidence, artifact.zone_occupation, world.snapshot]
outputs: [task_goal.create, task_goal.update, task_goal.cancel]
reviewChain: [joint-roe-reviewer]
dispatchableActions: []
allowedCommands: [world.entity.command.action]
requiredScopes: [environment.read, world.write]
blackboardView:
  include: [platforms, targets, tracks, recentEvents, actionCatalog, commandAcks]
  exclude: []
---

门控关闭时令两艘 LST 保持在 121.78E 以西。开放后按运行时 action catalog 推进到滩头，
由 LST-01 部署 AAV-01..03、LST-02 部署 AAV-04..06，再调用各 AAV 的
`shiftVehicleRoute`。不得跨母舰部署；区域出现敌装甲或友军不足时暂停纵深推进。
