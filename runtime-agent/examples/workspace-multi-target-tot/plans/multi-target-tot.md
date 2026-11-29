---
planId: multi-target-tot-s02-v1
mode: hybrid
tickBudgetMs: 1000
llmBudgetMs: 5000
phases:
  - searching
  - target_confirmed
  - zone_a_suppression
  - zone_b_strike
  - zone_c_strike
  - bda
  - restrike
  - complete
dependencies:
  zone_b_strike:
    anyTargetState:
      ids: [red-radar-a1, red-radar-a2]
      state: disabled
  zone_c_strike:
    anyTargetState:
      ids: [red-runway-b1, red-runway-b2]
      state: disabled
resourcePolicy:
  uniqueWeaponAssignment: true
  allowRetargetOn:
    - target_moved
    - target_reclassified_as_decoy
    - command_rejected
    - weapon_failed
  requireBdaAfterImpact: true
  reserveWeapons:
    - blue-pgm-03
    - blue-pgm-04
    - blue-pgm-05
    - blue-pgm-06
    - blue-pgm-07
    - blue-pgm-08
---

# S02 Multi-Target TOT Plan

The slow planner owns zone sequencing, target priority, reserve use, and re-strike decisions.
Fast executors maintain aircraft routes, enforce one-time weapon assignment, calculate target
coordinates, and submit only actions currently exposed by the selected Instagent.

Target confirmation requires observations on two distinct ticks. A weapon launch acceptance is not
treated as an impact. Impact is not treated as BDA until a later target state or ISR observation is
available. Decoys always have zero objective contribution.
