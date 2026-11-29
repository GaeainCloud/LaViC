---
planId: red-air-strike-v1
mode: hybrid
tickBudgetMs: 1000
llmBudgetMs: 5000
slowPlanner:
  agent: red-strike-commander
  triggers:
    - scenario_start
    - target_set_changed
    - command_failed
    - target_lost
  output: mission_plan
fastExecutors:
  - flight-profile-executor
  - target-binding-executor
  - strike-executor
  - safety-guard
goals:
  - id: maintain-flight-profile
    subject: label:SWE
    platformSelector:
      label: SWE
    desired:
      heading: 110
      speed: 300
      height: 3000
      ncycles: 1
  - id: strike-detected-target
    trigger:
      targetDetectedBy: label:SWE
      targetTypes:
        - air_platform
        - ground_target
        - AWC
        - CCA
        - bunker
        - fort
        - 碉堡
    policy:
      assignBeforeStrike: true
      allowDirectStrikeWithoutHandle: true
      launchWpk: route0
      strikeAssetLabels:
        - UYK
        - KD88
        - missile
        - 导弹
        - mounted_asset
        - precision_strike
    phases:
      - detected
      - assigned
      - struck
---

# Red Air Strike Hybrid Plan

The runtime uses this plan as the executable contract for hybrid decision mode.

The slow planner can reason over the full situation and propose mission-level
adjustments. It must not be on the critical tick path. It has a soft runtime
budget of five seconds.

The fast executors run every tick from structured plan data. They maintain the
SWE platform at heading 110, speed 300, and height 3000. When a target detected
by SWE matches the configured target types, the executor first binds available
handle agents to the target, then sends the strike command from a mounted UYK/KD88
missile asset with target Location and LaunchWpk once the assignment has been
accepted or direct strike fallback is required.
