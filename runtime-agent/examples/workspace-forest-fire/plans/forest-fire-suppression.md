---
planId: forest-fire-suppression-v1
mode: legacy
contractMode: agent_contract
contractVersion: 2
tickBudgetMs: 1000
llmBudgetMs: 5000

domainRuntime:
  profile: forest-fire
  taskGoal:
    assignmentPolicies:
      - id: sustained-observation-air-resource-assignment
        match:
          agentIds:
            - air-resource-coordinator
        target:
          collection: targets
          idFields:
            - fireSourceId
            - canonicalTargetId
            - semanticId
            - targetId
            - id
          referenceFields:
            - fireSourceId
            - canonicalTargetId
            - semanticId
            - targetId
            - entityId
            - id
          locationFields:
            - location
            - position
          matchFields:
            - targetType
            - type
            - label
            - targetName
          includesAny:
            - fire_source
            - fire-source
            - fire source
          observerFields:
            - detectedBy
            - sourceAgentId
          removalEventTypes:
            - target_removed
            - fire_source_removed
        prerequisite:
          goalIdPrefixes:
            - observe-fire-
          ownerAgentIds:
            - uav-fire-scene-observer
          observerRequired: true
          evidence:
            eventTypes:
              - target_updated
              - fire_source_updated
            targetFields:
              - fireSourceId
              - canonicalTargetId
              - semanticId
              - targetId
              - entityId
            sourceFields:
              - sourceAgentId
              - detectedBy
              - sensorId
            sourceBinding: observer
            minCount: 2
            distinctTicks: true
            afterGoalCreated: true
        resources:
          primary:
            collection: platforms
            idFields:
              - agentId
              - id
            locationFields:
              - position
              - location
            availableValues:
              - available
            statusAliases:
              running: available
            includesAny:
              - airtanker
            executorAction: setAircraftSpeedHeadingHeight
            usageParamKeys:
              - aircraftId
          secondary:
            collection: platforms
            idFields:
              - agentId
              - id
            locationFields:
              - position
              - location
            availableValues:
              - available
            statusAliases:
              running: available
            includesAny:
              - fire-suppression-bomb
            executorAction: releaseFireSuppressionBomb
            usageParamKeys:
              - payloadId
          pairing:
            secondaryLinkFields:
              - carrierAircraftId
              - aircraftId
            maxDistanceMeters: 50
        concurrency:
          blockingGoalIdPrefixes:
            - position-aircraft-
            - release-fire-
          blockingActions:
            - setAircraftSpeedHeadingHeight
            - releaseFireSuppressionBomb
          reusableResourceStates:
            - cancelled
        taskGoal:
          idTemplate: position-aircraft-{primaryId}-for-{targetId}
          acceptPatchIdPrefixes:
            - position-aircraft-
          objectiveTemplate: Position airtanker {primaryId} near {targetId} for fire suppression
          reasonTemplate: Deterministic policy {policyId} selected {primaryId} and {secondaryId} after sustained observation.
          ownerAgentId: air-resource-coordinator
          group: emergency_response
          authorityLevel: coordinator
          executorFrom: primary
          priority: 100
          executorParams:
            action: "$primary.action"
            targetId: "$target.id"
            fireSourceId: "$target.id"
            aircraftId: "$primary.id"
            payloadId: "$secondary.id"
            dropLocation: "$target.location"
            dropRadiusMeters: 100
            targetLocation: "$target.location"
            CommandSpeedMps: 65
            CommandHeadingDeg: "$compute.bearingPrimaryToTarget"
            CommandHeightM: 900
          preconditions:
            sustainedObservationTaskGoalId: "$prerequisite.taskGoalId"
            observedBy: "$observer.id"
          successCriteria:
            action: "$primary.action"
            targetId: "$target.id"
            temporalEvidence:
              ruleId: assigned-aircraft-fire-perception
              eventTypes:
                - target_detected
                - target_updated
                - fire_source_detected
                - fire_source_updated
              sourceParam: aircraftId
              targetParam: fireSourceId
              sourceFields:
                - sourceAgentId
                - detectedBy
                - sensorId
              targetFields:
                - fireSourceId
                - canonicalTargetId
                - semanticId
                - targetId
                - entityId
              after: command_accepted
              excludePreconditionEventIds: true
              locationRequired: true
              minValidEvents: 1
              minDistinctTicks: 1
              maxGapTicks: 3
              maxLocationJumpMeters: 300
          dependsOnPrerequisite: true
      - id: airtanker-perception-payload-release
        match:
          agentIds:
            - forest-fire-incident-commander
        target:
          collection: targets
          idFields:
            - fireSourceId
            - canonicalTargetId
            - semanticId
            - targetId
            - id
          referenceFields:
            - fireSourceId
            - canonicalTargetId
            - semanticId
            - targetId
            - entityId
            - id
          locationFields:
            - location
            - position
          matchFields:
            - targetType
            - type
            - label
            - targetName
          includesAny:
            - fire_source
            - fire-source
            - fire source
          observerFields: []
          removalEventTypes:
            - target_removed
            - fire_source_removed
        prerequisite:
          goalIdPrefixes:
            - position-aircraft-
          ownerAgentIds:
            - air-resource-coordinator
          observerRequired: true
          evidence:
            eventTypes:
              - target_detected
              - target_updated
              - fire_source_detected
              - fire_source_updated
            targetFields:
              - fireSourceId
              - canonicalTargetId
              - semanticId
              - targetId
              - entityId
            sourceFields:
              - sourceAgentId
              - detectedBy
              - sensorId
            sourceBinding: primary
            minCount: 1
            distinctTicks: false
            afterGoalCreated: true
        resources:
          primary:
            collection: platforms
            idFields:
              - agentId
              - id
            locationFields:
              - position
              - location
            availableValues:
              - available
            statusAliases:
              running: available
            includesAny:
              - airtanker
            executorAction: setAircraftSpeedHeadingHeight
            usageParamKeys:
              - releaseAircraftId
          secondary:
            collection: platforms
            idFields:
              - agentId
              - id
            locationFields:
              - position
              - location
            availableValues:
              - available
            statusAliases:
              running: available
            includesAny:
              - fire-suppression-bomb
            executorAction: releaseFireSuppressionBomb
            usageParamKeys:
              - releasePayloadId
          pairing:
            secondaryLinkFields:
              - carrierAircraftId
              - aircraftId
            maxDistanceMeters: 50
        concurrency:
          blockingGoalIdPrefixes:
            - release-payload-
          blockingActions:
            - releaseFireSuppressionBomb
          reusableResourceStates:
            - cancelled
        taskGoal:
          idTemplate: release-payload-{secondaryId}-for-{targetId}
          acceptPatchIdPrefixes:
            - release-payload-
          objectiveTemplate: Release payload {secondaryId} from airtanker {primaryId} onto {targetId}
          reasonTemplate: Deterministic policy {policyId} observed fire-source evidence from assigned airtanker {primaryId}.
          ownerAgentId: forest-fire-incident-commander
          group: emergency_response
          authorityLevel: coordinator
          executorFrom: secondary
          priority: 110
          executorParams:
            action: "$secondary.action"
            targetId: "$target.id"
            fireSourceId: "$target.id"
            aircraftId: "$primary.id"
            releaseAircraftId: "$primary.id"
            payloadId: "$secondary.id"
            releasePayloadId: "$secondary.id"
            Location: "$target.location"
            dropLocation: "$target.location"
          preconditions:
            aircraftApproachTaskGoalId: "$prerequisite.taskGoalId"
            perceivedBy: "$primary.id"
            requiresAircraftPerception: true
          successCriteria: {}
          dependsOnPrerequisite: true
    cleanupRules:
      - id: remove-obsolete-suppression-planning-stage
        ownerAgentIds:
          - fire-suppression-planner
        taskGoalIdPrefixes:
          - plan-suppression-
        reason: legacy plan_suppression removed
  llm:
    outputContracts:
      - match:
          roleIncludes:
            - fire_source_observer
        lines:
          - 只返回一个Proposal JSON对象。
          - 只在snapshot.recentEvents存在火源探测/更新事件时输出fire_detection artifact。
          - 如需让无人机持续观测，输出uav_observation_task artifact；命令必须使用发现火源的无人机和NewHeading。
          - UAV NewHeading执行航点必须是火源附近安全观测点，不能直接使用火源中心；params必须是五维Location。
          - 首次发现火源只表示需要建立UAV观测；持续观测成功由Runtime时序证据账本判定。
          - 已有同一观测TaskGoal且火源位置没有明显变化时，返回空patches；不要重复刷新航点或用布尔字段替代时序证据。
          - 不要输出灭火飞机投弹命令。
      - match:
          roleIncludes:
            - resource_coordinator
        lines:
          - 只返回一个Proposal JSON对象。
          - TaskGoal模式下只接受deterministicAssignmentCandidate中的飞机接近TaskGoalPatch；legacy模式才输出resource_assignment artifact。
          - 直接根据同一火源的UAV观测任务和后续稳定回波判断是否可分配；accepted/applied NewHeading本身不是充分证据。
          - 同一轮内同一aircraftId/payloadId只能分配一次。
          - 每条resource_assignment必须带fireSourceId、aircraftId、payloadId、dropLocation、dropRadiusMeters。
          - TaskGoal模式下resource_assignment只是中间语义，不要把resource_assignment本身创建为TaskGoal。
          - TaskGoal模式下只能创建具体灭火飞机setAircraftSpeedHeadingHeight目标，executorId必须绑定对应aircraftId的runtime action executor。
          - 禁止为resource_assignment或灭火飞机处置选择target-binding-executor或action=unknown的generic executor。
      - match:
          roleIncludes:
            - incident_commander
        lines:
          - 只返回一个Proposal JSON对象。
          - 只在deterministicAssignmentCandidate.status=eligible时接受其中的投弹TaskGoalPatch，否则返回空patches。
          - releaseFireSuppressionBomb目标只能在已分配灭火飞机自身感知到同一fireSourceId后创建；接近任务成功、距离接近、UAV回波或载荷回波都不能替代飞机感知。
          - 投弹目标executorId必须绑定对应payloadId的runtime action executor，dependsOn必须包含对应飞机接近火源TaskGoal。
          - 禁止为投弹选择target-binding-executor或action=unknown的generic executor。
    reviewContracts:
      - match:
          roleIncludes:
            - safety_reviewer
        lines:
          - 只返回一个ReviewDecision JSON对象。
          - 只批准来自当前dispatch_order且匹配当前动作目录的world.entity.command.action。
          - 允许UAV NewHeading用于建立观测意图；拒绝把火源中心作为NewHeading执行航点，拒绝未形成跨tick持续UAV回波的灭火飞机分配或接近飞行命令。
          - 投弹必须有已分配灭火飞机自身对同一火源的后续回波；接近状态、距离、UAV回波、其他飞机回波和载荷回波均不得替代。
          - 拒绝EXECUTE_FIRE_SUPPRESSION这类旧伪动作。
          - 不要在JSON之外输出叙述文字。
    roleGuidance:
      - match:
          roleIncludes:
            - fire_source_observer
        lines:
          - 观察者只负责从世界事件中提取已观测火源，并为发现火源的无人机生成持续观测任务。
          - 观察者必须输出火源中心fireLocation和独立的UAV观测航点waypoint；waypoint必须在火源附近，不能等于火源中心。
          - 观察者声明successCriteria.temporalEvidence；持续观测是否成立由Runtime按同一fireSourceId + observedBy的后续有效回波确定。
          - 不要凭空创建未在world.recentEvents或world.targets中出现的火源。
      - match:
          roleIncludes:
            - resource_coordinator
        lines:
          - 协调者把可用灭火飞机和载荷一对一绑定到火源需求。
          - 协调者不得为缺少有效观测证据的火源分配灭火飞机。
          - 优先避免同一飞机或同一灭火弹被重复分配。
          - TaskGoal模式下，协调者直接生成具体灭火飞机飞行TaskGoal，不生成resource_assignment可执行TaskGoal。
      - match:
          roleIncludes:
            - incident_commander
        lines:
          - UAV航点TaskGoal由火源观察者创建，灭火飞机接近TaskGoal由资源协调者创建。
          - 指挥官只接受runtime生成的确定性投弹候选，且候选证据源必须是已分配灭火飞机自身。
          - 接近火源或接近TaskGoal成功都不是投弹充分条件，必须等待该飞机的火源回波。
      - match:
          roleIncludes:
            - safety_reviewer
        lines:
          - 复核者检查命令是否来自当前动作目录、UAV持续观测门禁与灭火飞机自身感知门禁是否分别满足、载荷是否未重复使用。
    defaultArtifactTypes:
      - match:
          roleIncludes:
            - fire_source_observer
        type: fire_detection
      - match:
          roleIncludes:
            - resource_coordinator
        type: resource_assignment
      - match:
          roleIncludes:
            - incident_commander
        type: dispatch_order
    rejectedCommandActions:
      - EXECUTE_FIRE_SUPPRESSION
    entityValidatedArtifacts:
      - fire_detection
      - uav_observation_task
      - resource_assignment
      - dispatch_order
  todo:
    executorPromptPatterns:
      - runtime-action:releaseFireSuppressionBomb
      - action:releaseFireSuppressionBomb
    targetIdParamKeys:
      - targetId
      - target_id
      - TargetFireSourceId
      - fireSourceId
      - fire_source_id
    eventTargetIdFields:
      - fireSourceId
      - fire_source_id
    goalTargetIdFields:
      - fireSourceId
      - fire_source_id
    targetEffects:
      - id: fire-suppression-effect
        initialExpansion: false
        titleTemplate: 投放第 {index}/{total} 发灭火弹至 {targetId}
        descriptionTemplate: 根据 plan goal {goalId} 生成灭火效果任务。
        blockedReason: 无可用灭火弹投放执行器
        goalTypeIncludes:
          - fire-suppression
          - extinguish
        actionKeywords:
          - releaseFireSuppressionBomb
        requiredEffectKey: fire_suppression_hit
        defaultTriggerEventTypes:
          - fire_source_detected
          - fire-source-detected
        detectionEventTypes:
          - fire_source_detected
          - fire-source-detected
          - fire_source
        detectionEventTypeIncludes:
          - fire_source
          - target_detected
          - target_updated
          - gaeactor_detection_event
        targetTextIncludes:
          - fire-source
          - fire_source
          - fire source
          - fire
          - 火源
        releaseTodoMarkers:
          - releaseFireSuppressionBomb
          - fire-suppression-effect
          - fire-suppression
          - extinguish-fire-source
        targetParamKeys:
          - targetId
          - TargetFireSourceId
        targetMatchParamKeys:
          - targetId
          - target_id
          - TargetFireSourceId
          - fireSourceId
          - fire_source_id
        goalParamFields:
          - dropRadiusMeters
          - releaseRadiusMeters
          - releaseDistanceMeters
          - suppression_radius_m
          - payloadType
          - payloadCount
          - carrierAircraftId
        locationFields:
          - dropLocation
          - location
          - targetLocation
        radiusParamKeys:
          - releaseRadiusMeters
          - releaseDistanceMeters
          - dropRadiusMeters
          - suppression_radius_m
        defaultRadiusMeters: 100
        locationParamKey: Location
        locationComponentParams:
          lon: TargetLoc_lon
          lat: TargetLoc_lat
          hgt: TargetLoc_hgt
        launchParamKey: LaunchWpk
        launchParamPrefix: bomb_route_
  identity:
    entityIdFields:
      - fireSourceId
      - fire_source_id
    eventTargetIdFields:
      - fireSourceId
      - fire_source_id
    semanticAliases:
      - pattern: fire\s*-?\s*source\s*-?\s*0*(\d+)
        template: fire-source-{pad3:1}
      - pattern: fire-source-0*(\d+)
        template: fire-source-{pad3:1}
      - pattern: 火源\s*0*(\d+)
        template: fire-source-{pad3:1}

todoDerivation:
  assignmentTodos:
    - id: position-aircraft-for-drop
      goalId: position-aircraft-for-drop
      goalTemplateId: maintain-firefighting-aircraft-drop-profile
      sourceArtifacts:
        - resource_assignment
        - dispatch_order
      action: setAircraftSpeedHeadingHeight
      actorIdFields:
        - aircraftId
        - actorId
        - agentId
      targetIdFields:
        - fireSourceId
        - targetId
      locationFields:
        - dropLocation
        - targetLocation
        - location
      deriveHeadingToTarget: true
      priority: 130
      trigger:
        type: immediate
    - id: release-fire-suppression-bomb
      goalId: release-fire-suppression-bomb
      sourceArtifacts:
        - resource_assignment
        - dispatch_order
      action: releaseFireSuppressionBomb
      actorIdFields:
        - payloadId
        - payload_id
        - bombId
        - bomb_id
      targetIdFields:
        - fireSourceId
        - targetId
      locationFields:
        - dropLocation
        - targetLocation
        - location
      targetParamKeys:
        - targetId
        - TargetFireSourceId
      locationParamKey: Location
      locationComponentParams:
        lon: TargetLoc_lon
        lat: TargetLoc_lat
        hgt: TargetLoc_hgt
      launchParamKey: LaunchWpk
      launchParamPrefix: bomb_route_
      paramFields:
        - dropRadiusMeters
        - releaseRadiusMeters
        - releaseDistanceMeters
        - suppression_radius_m
      priority: 115
      trigger:
        type: on_event
        eventTypes:
          - fire_source_detected
          - fire-source-detected

facts:
  source: world_snapshot
  fallbackDocuments:
    - scenario.md
  rule: facts_are_observed_not_copied

objective:
  type: forest_fire_suppression
  successSignal: fire_source_extinguished
  stopWhenSatisfied: true

workflow:
  - step: observe_fire
    agent: uav-fire-scene-observer
    reads:
      - world.recentEvents
      - world.targets
      - world.platforms
      - world.commandAcks
    writes:
      - fire_detection
      - uav_observation_task
  - step: assign_resources
    agent: air-resource-coordinator
    reads:
      - fire_detection
      - uav_observation_task
      - world.recentEvents
      - world.platforms
      - world.resourceState
      - world.commandAcks
      - world.targets
      - task_goal.all
      - deterministicAssignmentCandidate
    writes:
      - position-aircraft TaskGoal
  - step: build_commands
    agent: forest-fire-incident-commander
    reads:
      - uav_observation_task
      - resource_assignment
      - world.platforms
      - world.targets
      - world.actionCatalog
      - world.commandAcks
      - world.recentEvents
      - task_goal.all
      - deterministicAssignmentCandidate
    writes:
      - release-payload TaskGoal
    allowedCommands:
      - world.entity.command.action
      - environment.query.overview
  - step: review_dispatch
    agent: forest-fire-safety-reviewer
    reads:
      - dispatch_order
      - uav_observation_task
      - resource_assignment
      - world.targets
      - world.platforms
      - world.commandAcks
    writes:
      - review_decision

artifacts:
  fire_detection:
    required:
      - fireSourceId
      - location
      - confidence
    optional:
      - observedBy
      - requiredBombs
      - dropRadiusMeters
      - observationStatus
      - confirmedForSuppression
      - observationEvidence
  uav_observation_task:
    note: 火源由无人机发现后，要求发现者切换到 NewHeading 指点飞行，到火源附近安全观测点持续观测火源。
    required:
      - fireSourceId
      - observedBy
      - action
      - waypoint
      - fireLocation
      - commandParams
    optional:
      - eventId
      - reason
      - observationStatus
      - requiresAck
      - readyForSuppression
      - confirmationEvidence
      - observationStandoffMeters
    commandShape:
      name: world.entity.command.action
      payload:
        agent_id: observedBy
        action: NewHeading
        params:
          targetId: fireSourceId
          params:
            - lon
            - lat
            - hgt
            - ref
            - simTime
  resource_assignment:
    required:
      - fireSourceId
      - aircraftId
      - payloadId
      - payloadType
      - payloadCount
    optional:
      - dropLocation
      - observationStatus
      - observationEvidence
      - reserveUsed
      - reason
  dispatch_order:
    required:
      - fireSourceId
      - commands
    optional:
      - orderType
      - aircraftId
      - payloadId
      - observedBy
      - dropLocation
      - dropRadiusMeters
      - observationStatus
    commandShape:
      name: world.entity.command.action
      payloadRequired:
        - agent_id
        - action
        - params
  review_decision:
    required:
      - approvedCommands
      - rejectedActions
      - notes

guards:
  - id: no_direct_fire_source_action
    appliesTo:
      - forest-fire-incident-commander
      - forest-fire-safety-reviewer
    description: 火源状态只能由仿真/OODA更新，agent 不直接操作火源。
  - id: no_duplicate_aircraft_assignment
    appliesTo:
      - air-resource-coordinator
      - forest-fire-safety-reviewer
    description: 同一处置轮次中，同一飞机只承担一个火源任务。
  - id: no_duplicate_payload_release
    appliesTo:
      - air-resource-coordinator
      - forest-fire-safety-reviewer
    description: 同一灭火载荷只释放一次。
  - id: stop_when_requirement_satisfied
    appliesTo:
      - air-resource-coordinator
      - forest-fire-incident-commander
    description: 火源已满足命中需求后停止生成新任务。
  - id: command_must_match_action_catalog
    appliesTo:
      - forest-fire-incident-commander
      - forest-fire-safety-reviewer
    description: 命令 action 必须来自当前世界状态暴露的实体动作目录。
  - id: uav_observation_uses_detecting_uav
    appliesTo:
      - uav-fire-scene-observer
      - forest-fire-incident-commander
      - forest-fire-safety-reviewer
    description: 无人机发现火源后，只有发现该火源的无人机可执行 NewHeading 指点观测；不得把该命令发给灭火飞机、灭火弹或火源实体。
  - id: no_duplicate_uav_observation_command
    appliesTo:
      - uav-fire-scene-observer
      - forest-fire-incident-commander
      - forest-fire-safety-reviewer
    description: 同一 fireSourceId + observedBy 已有 accepted/applied NewHeading 后不重复下发，除非目标位置发生明显变化。
  - id: uav_observation_waypoint_must_be_standoff_point
    appliesTo:
      - uav-fire-scene-observer
      - forest-fire-incident-commander
      - forest-fire-safety-reviewer
    description: UAV NewHeading 的执行航点必须是火源附近观测点，不得等于火源中心；距离火源中心 150-250 米，minimumObservationDistanceMeters=150、preferredObservationDistanceMeters=200、observationRadiusMeters=250，params 必须为五维 Location。
  - id: suppression_requires_sustained_uav_observation
    appliesTo:
      - air-resource-coordinator
      - forest-fire-safety-reviewer
    description: 灭火飞机分配和接近飞行必须等同一火源已有 UAV 指点飞行意图，且之后同一 UAV 在不同 tick 持续产生有效火源回波。
  - id: payload_release_requires_assigned_aircraft_perception
    appliesTo:
      - forest-fire-incident-commander
      - forest-fire-safety-reviewer
    description: 投弹必须等待已分配灭火飞机自身感知到对应火源；接近任务状态、距离、UAV 回波、其他飞机回波和载荷回波均不能替代该证据。

promptSlices:
  uav-fire-scene-observer:
    focus: detect_fire_sources
    output: fire_detection,uav_observation_task
  air-resource-coordinator:
    focus: bind_available_aircraft_and_payload_after_observation_gate
    output: resource_assignment
  forest-fire-incident-commander:
    focus: accept_payload_release_only_after_assigned_aircraft_perception
    output: task_goal
  forest-fire-safety-reviewer:
    focus: apply_guards_before_dispatch
    output: review_decision

dispatchPolicy:
  commandName: world.entity.command.action
  action: releaseFireSuppressionBomb
  payloadType: fire_suppression_bomb
  payloadCount: 1
  uavObservation:
    action: NewHeading
    commandAgent: observedBy
    gateForSuppression: true
    establishedWhen: accepted_or_applied_newheading_and_same_uav_followup_valid_target_update
    fireLocationField: fireLocation
    waypointField: waypoint
    waypointRule: standoff_150_to_250m_prefer_200m_not_fire_center
    paramsShape:
      targetId: fireSourceId
      params:
        - lon
        - lat
        - hgt
        - ref
        - simTime

goals:
  - id: maintain-firefighting-aircraft-drop-profile
    type: maintain-flight-profile
    templateOnly: true
    dispatchMode: assignment-derived
    title: 维持灭火飞机投放飞行剖面
    action: setAircraftSpeedHeadingHeight
    actors:
      labelIncludes: airtanker
      maxCount: 4
    desired:
      CommandSpeedMps: 65
      CommandHeadingDeg: target_bearing
      CommandHeightM: 900
    priority: 120
  - id: extinguish-fire-source-001
    type: fire-suppression
    targetId: fire-source-001
    preferredAction: releaseFireSuppressionBomb
    requiredEffects:
      fire_suppression_hit: 2
    requiredBombs: 2
    dropRadiusMeters: 100
  - id: extinguish-fire-source-002
    type: fire-suppression
    targetId: fire-source-002
    preferredAction: releaseFireSuppressionBomb
    requiredEffects:
      fire_suppression_hit: 2
    requiredBombs: 2
    dropRadiusMeters: 100
---

# Forest Fire Suppression Plan

This plan is an agent collaboration contract. It defines the workflow, artifact
schemas, and cross-agent guards used by the forest-fire workspace.

It is not the source of world facts. Entity IDs, positions, runtime status,
payload availability, and exposed actions should come from the current world
snapshot. `scenario.md` is only a human-readable fallback when an event omits
context that is otherwise stable for this demo.

Agent prompts should stay small. Each agent reads only its workflow slice,
produces one artifact type, and leaves validation to the reviewer. This keeps
the collaboration chain precise without copying the full scenario into every
agent prompt.
