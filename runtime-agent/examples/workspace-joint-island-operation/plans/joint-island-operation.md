---
planId: joint-island-operation-s04-v1
mode: hybrid
tickBudgetMs: 1000
llmBudgetMs: 5000
phases:
  - intelligence_preparation
  - coastal_shaping
  - landing_gate_open
  - aav_deployment
  - beachhead_secure
  - obj_alpha_secure
  - obj_bravo_secure
  - consolidate
  - complete
dependencies:
  landing_gate_open:
    all:
      - target: red-coastal-radar-01
        state: disabled
      - anyTargetState:
          ids: [red-asm-site-01, red-asm-site-02]
          state: destroyed
  aav_deployment:
    requires: [landing_gate_open]
  obj_alpha_secure:
    requiresZoneState:
      id: zone-beach
      state: secured
  obj_bravo_secure:
    requiresZoneState:
      id: obj-alpha
      state: secured
resourcePolicy:
  uniqueWeaponAssignment: true
  requireBdaAfterImpact: true
roePolicy:
  enforceNoFireZones: true
  zones: [zone-beach, obj-alpha, obj-bravo]
occupationPolicy:
  minimumFriendlyCount: 2
  beachHoldTicks: 10
  objectiveHoldTicks: 60
---

# S04 Joint Island Operation Plan

The slow planner owns phase transitions and rollback. Fire, landing, child deployment, ground
maneuver, and occupation are separate command/evidence domains. A phase advances only from current
runtime evidence; no-fire zones and parent-child relationships remain hard review constraints.
