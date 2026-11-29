---
planId: maritime-escort-asw-s03-v1
mode: hybrid
tickBudgetMs: 1000
llmBudgetMs: 5000
phases:
  - convoy_form_up
  - gate_start
  - threat_search
  - gate_mid
  - coordinated_engagement
  - gate_end
  - bda
  - complete
sensorPolicy:
  requireSourceProvenance: true
  submarineConfirmationTicks: 2
  dippingSonarRequiresHover: true
resourcePolicy:
  uniqueWeaponAssignment: true
  preserveAsrocReserve: 1
  preserveSamReserve: 1
  requireBdaAfterImpact: true
escortPolicy:
  minimumSurvivingMerchants: 2
  orderedGates: [gate-start, gate-mid, gate-end]
---

# S03 Maritime Escort and ASW Plan

The convoy route, undersea search, air-defense response, and red-force attacks run concurrently.
Replanning is mandatory when a merchant is damaged, formation spacing is lost, a sonar contact
expires, or a weapon command is rejected. Sensor-domain provenance is retained through review.
