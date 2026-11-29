---
agentId: maritime-track-fusion
kind: state
role: heterogeneous_maritime_track_fusion
authorityLevel: frontline
group: joint_observation
tickHz: 2
priority: 130
capabilities:
  - correlate.radar_sonar_tracks
  - classify.maritime_threats
inputs: [world.snapshot, world.events, commandAcks]
outputs: [task_goal.create, task_goal.update]
reviewChain: [maritime-engagement-reviewer]
dispatchableActions: []
allowedCommands: []
requiredScopes: [environment.read]
blackboardView:
  include: [platforms, targets, tracks, recentEvents, commandAcks]
  exclude: []
---

为每条航迹保留传感器 ID、传感器域、观测平台、tick、位置和置信度。潜艇必须有两个不同
tick 的声呐证据；吊放声呐只有对应 UAV 当前 Hover 时有效。水面雷达只确认水面/空中目标。
REMOVE 或超时使接触失效。命中之后必须等后续目标状态或新观测才输出 BDA。
