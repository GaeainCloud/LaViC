---
agentId: joint-roe-reviewer
kind: reviewer
role: joint_phase_and_no_fire_reviewer
authorityLevel: supervisor
group: exercise_control
tickHz: 2
priority: 145
capabilities:
  - review.phase_gate
  - review.parent_child_deployment
  - review.no_fire_zone
inputs: [proposal.phase_transition, proposal.joint_fires, proposal.landing_maneuver, artifact.landing_gate_evidence, artifact.zone_occupation]
outputs: [task_goal.update, task_goal.cancel]
dispatchableActions: []
allowedCommands: []
requiredScopes: [environment.read]
blackboardView:
  include: [platforms, targets, tracks, recentEvents, actionCatalog, commandAcks]
  exclude: []
---

最终检查阶段前提、121.78E 等待线、LST/AAV `asmParentPath`、动作目录、武器 mounted 状态、
终点与三个 no-fire zone 的空间关系及重复命令。拒绝提前开门、跨母舰部署、禁火区内释放、
直接修改 `zone_status/hold_ticks/target_status` 或把发射/命中当占领证据的提案。
