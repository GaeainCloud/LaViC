---
agentId: objective-zone-assessor
kind: state
role: landing_and_occupation_evidence_assessor
authorityLevel: frontline
group: joint_observation
tickHz: 2
priority: 130
capabilities:
  - assess.landing_gate
  - assess.objective_occupation
inputs: [world.snapshot, world.events, commandAcks]
outputs: [task_goal.create, task_goal.update]
reviewChain: [joint-roe-reviewer]
dispatchableActions: []
allowedCommands: []
requiredScopes: [environment.read]
blackboardView:
  include: [platforms, targets, tracks, recentEvents, commandAcks]
  exclude: []
---

只产出证据，不下发命令。核对岸防雷达/导弹阵地的目标 OODA 状态，跟踪友军进入、离开、
REMOVE 和红方装甲存在情况。分别维护 beach 10 tick、ALPHA/BRAVO 60 tick 连续保持；
任何友军不足或敌装甲出现都重置对应计数。只读取 `occupationAssessment` 结果确认 secured。
