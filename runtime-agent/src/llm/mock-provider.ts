import type { Proposal, ReviewDecision } from "../schemas/runtime.js";

import type { LlmProvider, LlmTask, ProposalTask, ReviewTask } from "./types.js";
import { writeProviderDebugLog } from "./debug-log.js";
import { nextLlmRoundId } from "./task-round.js";
import { filterDomainRejectedCommandActions } from "./domain-policy.js";
import {
  buildFireSuppressionAssignments,
  collectArtifactsByType,
  collectFireDetectionArtifacts,
  collectFireDetectionsFromSnapshot,
  collectFireObservationEvents,
  collectPreviousSuppressionKeys,
  fireDetectionReadyForSuppression,
  isForestFireTask,
  suppressionCommandKey,
  type FireSuppressionDetection,
} from "./domain-adapters/forest-fire.js";
import {
  collectPreviousWorldActions,
  extractPlatformId,
  isLikelyStrikeAssetPlatform,
  latestTargetDetection,
  resolvePreferredStrikeAsset,
} from "./domain-adapters/air-strike.js";
import {
  commandActionTargetKey,
  commandDedupKey,
} from "./normalizer.js";
import { buildDerivedContext } from "./prompt-builder.js";
import {
  extractStrikeFlightProfile,
  isStrikeCommanderRole,
  isStrikeObserverRole,
  isStrikeReviewerRole,
} from "./roles.js";
import { summarizeCommandExecutionResults } from "./summaries.js";
import {
  asRecord,
  firstNonEmptyStringArray,
  firstString,
  isCompletedExecutionStatus,
  isFailedExecutionStatus,
  normalizeLaunchLocation,
  stableId,
} from "./shared.js";

export function applyStrikeProposalFallback(
  proposal: Proposal,
  task: ProposalTask,
): Proposal {
  if (
    !isStrikeObserverRole(task.agent) &&
    !isStrikeCommanderRole(task.agent)
  ) {
    return proposal;
  }

  const fallback = buildMockProposal(task);
  if (
    fallback.commands.length === 0 &&
    fallback.artifacts.length === 0 &&
    fallback.actions.length === 0
  ) {
    return proposal;
  }

  const commandKeys = new Set(proposal.commands.map(commandDedupKey));
  const actionTargetKeys = new Set(
    proposal.commands.flatMap((command) => {
      const key = commandActionTargetKey(command);
      return key ? [key] : [];
    }),
  );
  const mergedCommands = [...proposal.commands];
  for (const command of fallback.commands) {
    const key = commandDedupKey(command);
    if (commandKeys.has(key)) {
      continue;
    }
    const actionTargetKey = commandActionTargetKey(command);
    if (actionTargetKey && actionTargetKeys.has(actionTargetKey)) {
      continue;
    }
    commandKeys.add(key);
    if (actionTargetKey) {
      actionTargetKeys.add(actionTargetKey);
    }
    mergedCommands.push(command);
  }

  const artifactKeys = new Set(
    proposal.artifacts
      .filter((artifact): artifact is Record<string, unknown> => !!artifact && typeof artifact === "object")
      .map(artifactDedupKey),
  );
  const mergedArtifacts = [...proposal.artifacts];
  for (const artifact of fallback.artifacts) {
    if (!artifact || typeof artifact !== "object") {
      continue;
    }
    const key = artifactDedupKey(artifact);
    if (artifactKeys.has(key)) {
      continue;
    }
    artifactKeys.add(key);
    mergedArtifacts.push(artifact);
  }

  if (
    mergedCommands.length === proposal.commands.length &&
    mergedArtifacts.length === proposal.artifacts.length &&
    proposal.actions.length > 0
  ) {
    return proposal;
  }

  return {
    ...proposal,
    confidence: mergedCommands.length > proposal.commands.length
      ? Math.max(proposal.confidence, fallback.confidence)
      : proposal.confidence,
    rationale:
      mergedCommands.length > proposal.commands.length ||
      mergedArtifacts.length > proposal.artifacts.length
        ? `${proposal.rationale} 后备打击策略填充了强制命令/artifacts。`
        : proposal.rationale,
    commands: mergedCommands,
    artifacts: mergedArtifacts,
    actions: proposal.actions.length > 0 ? proposal.actions : fallback.actions,
  };
}

export function applyStrikeReviewFallback(
  review: ReviewDecision,
  task: ReviewTask,
): ReviewDecision {
  if (!isStrikeReviewerRole(task.agent)) {
    return review;
  }

  const hasPendingOutputs = task.proposals.some(
    (proposal) => proposal.commands.length > 0 || proposal.actions.length > 0,
  );
  if (
    !hasPendingOutputs ||
    review.approvedCommands.length > 0 ||
    review.approvedActions.length > 0
  ) {
    return review;
  }

  const fallback = buildMockReview(task);
  return {
    ...fallback,
    notes: [...review.notes, ...fallback.notes, "应用了打击审核后备策略。"],
  };
}

export function artifactDedupKey(artifact: Record<string, unknown>): string {
  return [
    typeof artifact.type === "string" ? artifact.type : "",
    typeof artifact.targetId === "string" ? artifact.targetId : "",
    typeof artifact.sourceAgentId === "string" ? artifact.sourceAgentId : "",
  ].join("|");
}

function fireDetectionArtifactsForObserver(
  task: ProposalTask,
  detections: FireSuppressionDetection[],
): Array<Record<string, unknown>> {
  return detections.flatMap((detection) => {
    const observedBy = detection.observedBy ?? detection.reportedBy;
    const confirmedForSuppression = fireDetectionReadyForSuppression(task, detection);
    const detectionArtifact: Record<string, unknown> = {
      type: "fire_detection",
      source: "uav",
      fireSourceId: detection.fireSourceId,
      observedBy,
      reportedBy: detection.reportedBy,
      ...(detection.location ? { location: detection.location } : {}),
      confidence: detection.confidence,
      requiredBombs: detection.requiredBombs,
      dropRadiusMeters: detection.dropRadiusMeters,
      confirmedForSuppression,
      observationStatus: confirmedForSuppression
        ? "sustained_observation_established"
        : "initial_detection_needs_sustained_observation",
    };
    if (!observedBy || confirmedForSuppression) {
      return [detectionArtifact];
    }
    return [
      detectionArtifact,
      {
        type: "uav_observation_task",
        task: "sustain_fire_observation",
        fireSourceId: detection.fireSourceId,
        targetId: detection.fireSourceId,
        observedBy,
        action: "NewHeading",
        waypoint: detection.location,
        commandParams: uavObservationCommandParams(detection),
      },
    ];
  });
}

function uavObservationCommandParams(
  detection: FireSuppressionDetection,
): Record<string, unknown> {
  const params: Record<string, unknown> = {
    targetId: detection.fireSourceId,
    TargetFireSourceId: detection.fireSourceId,
  };
  if (detection.location) {
    params.TargetLoc_lon = detection.location.lon;
    params.TargetLoc_lat = detection.location.lat;
    params.TargetLoc_hgt =
      detection.location.hgt ??
      detection.location.alt ??
      detection.location.height ??
      0;
  }
  return Object.fromEntries(
    Object.entries(params).filter(([, value]) => value !== undefined),
  );
}

function observationTaskCommandParams(artifact: Record<string, unknown>): Record<string, unknown> {
  const commandParams = asRecord(artifact.commandParams);
  if (commandParams) {
    return commandParams;
  }
  const waypoint = normalizeLaunchLocation(artifact.waypoint);
  const fireSourceId = firstString(artifact.fireSourceId, artifact.targetId);
  const params = {
    targetId: fireSourceId,
    TargetFireSourceId: fireSourceId,
    ...(waypoint
      ? {
          TargetLoc_lon: waypoint.lon,
          TargetLoc_lat: waypoint.lat,
          TargetLoc_hgt: waypoint.hgt ?? 0,
        }
      : {}),
  };
  return Object.fromEntries(
    Object.entries(params).filter(([, value]) => value !== undefined),
  );
}

export function buildMockProposal(task: ProposalTask): Proposal {
  const forestFireDomain = isForestFireTask(task);
  const text = [
    task.agent.agentId,
    task.agent.role,
    task.agent.prompt,
  ]
    .join("\n")
    .toLowerCase();
  const previousCommands = task.previousTicks.flatMap((tick) => {
    const proposals = Array.isArray(tick.proposals)
      ? (tick.proposals as Array<{ commands?: Proposal["commands"] }>)
      : [];
    return proposals.flatMap((proposal) => proposal.commands ?? []);
  });
  const previousSuppressionKeys = forestFireDomain
    ? collectPreviousSuppressionKeys(previousCommands)
    : new Set<string>();
  const strikeDetection = latestTargetDetection(task.snapshot);
  const strikeFlightProfile = extractStrikeFlightProfile(task);
  const priorWorldActions = collectPreviousWorldActions(task);
  const priorExecutionResults = [
    ...summarizeCommandExecutionResults(task.previousTicks),
    ...task.snapshot.commandAcks.flatMap((ack) => {
      const params =
        ack.params && typeof ack.params === "object"
          ? (ack.params as Record<string, unknown>)
          : {};
      return typeof ack.commandId === "string"
        ? [
            {
              tickId: task.tickId,
              commandId: ack.commandId,
              status: typeof ack.status === "string" ? ack.status : undefined,
              handledBy:
                typeof ack.handledBy === "string" ? ack.handledBy : undefined,
              action: typeof ack.action === "string" ? ack.action : undefined,
              agentId:
                typeof ack.agentId === "string"
                  ? ack.agentId
                  : typeof ack.agent_id === "string"
                    ? ack.agent_id
                    : undefined,
              targetId:
                typeof ack.targetId === "string"
                  ? ack.targetId
                  : typeof params.targetId === "string"
                    ? params.targetId
                    : undefined,
            },
          ]
        : [];
    }),
  ];

  if (isStrikeObserverRole(task.agent)) {
    if (!strikeDetection) {
      return {
        proposalId: `proposal_${stableId([task.agent.agentId, task.tickId, "strike-observe-noop"])}`,
        agentId: task.agent.agentId,
        tickId: task.tickId,
        type: "command",
        confidence: 0.55,
        rationale: "尚未检测到值得打击的目标。",
        actions: [],
        commands: [],
        artifacts: [],
        consumes: ["snapshot"],
      };
    }

    return {
      proposalId: `proposal_${stableId([task.agent.agentId, task.tickId, "strike-detection"])}`,
      agentId: task.agent.agentId,
      tickId: task.tickId,
      type: "command",
      confidence: 0.91,
      rationale: "从紧凑的target_detected事件流中确认了打击目标。",
      actions: [],
      commands: [],
      artifacts: [
        {
          type: "strike_target_detection",
          targetId: strikeDetection.targetId,
          sourceAgentId: strikeDetection.sourceAgentId,
          targetName: strikeDetection.targetName,
          targetType: strikeDetection.targetType,
          location: strikeDetection.location,
          handleAgentIds: strikeDetection.handleAgentIds.slice(0, 2),
        },
      ],
      consumes: ["snapshot"],
    };
  }

  if (isStrikeCommanderRole(task.agent)) {
    const strikeArtifacts = task.upstreamProposals
      .flatMap((proposal) => proposal.artifacts)
      .find((artifact) => artifact.type === "strike_target_detection");
    const selectedTargetId =
      (typeof strikeArtifacts?.targetId === "string" && strikeArtifacts.targetId) ||
      strikeDetection?.targetId;
    const selectedSourceAgentId =
      (typeof strikeArtifacts?.sourceAgentId === "string" && strikeArtifacts.sourceAgentId) ||
      strikeDetection?.sourceAgentId ||
      (typeof task.snapshot.platforms[0]?.id === "string"
        ? String(task.snapshot.platforms[0]?.id)
        : typeof task.snapshot.platforms[0]?.agentId === "string"
          ? String(task.snapshot.platforms[0]?.agentId)
          : undefined);
    const selectedHandleAgentIds = firstNonEmptyStringArray(
      strikeArtifacts?.handleAgentIds,
      strikeDetection?.handleAgentIds,
    );
    const preferredStrikeAsset = resolvePreferredStrikeAsset(
      task.snapshot,
      selectedSourceAgentId,
      selectedHandleAgentIds,
    );
    const selectedStrikeAssetId = preferredStrikeAsset
      ? extractPlatformId(preferredStrikeAsset)
      : selectedHandleAgentIds[0];
    const strikeLocation =
      normalizeLaunchLocation(strikeArtifacts?.location) ??
      normalizeLaunchLocation(strikeDetection?.location);
    const alreadyIssuedFlightProfile = ["Heading", "Height", "Speed"].every((action) =>
      priorWorldActions.some(
        (entry) =>
          entry.agentId === selectedSourceAgentId && entry.action === action,
      ),
    );
    const alreadyAssigned = selectedTargetId
      ? priorWorldActions.some(
          (entry) =>
            entry.action === "ASSIGN_HANDLE_AGENTS" &&
            entry.targetId === selectedTargetId,
        )
      : false;
    const assignFailed = selectedTargetId
      ? priorExecutionResults.some(
          (entry) =>
            entry.action === "ASSIGN_HANDLE_AGENTS" &&
            entry.targetId === selectedTargetId &&
            isFailedExecutionStatus(entry.status),
        )
      : false;
    const assignSucceeded = selectedTargetId
      ? priorExecutionResults.some(
          (entry) =>
            entry.action === "ASSIGN_HANDLE_AGENTS" &&
            entry.targetId === selectedTargetId &&
            isCompletedExecutionStatus(entry.status),
        )
      : false;
    const alreadyStruck = selectedTargetId
      ? priorExecutionResults.some(
          (entry) =>
            entry.action === "wTWpSCUl" &&
            entry.targetId === selectedTargetId &&
            isCompletedExecutionStatus(entry.status),
        )
      : false;

    const commands: Proposal["commands"] = [];
    const pushWorldCommand = (
      action: string,
      agentId: string,
      params: Record<string, unknown>,
    ) => {
      commands.push({
        commandId: `cmd_${stableId([task.agent.agentId, task.tickId, commands.length, action])}`,
        actor: {
          actorId: task.agent.agentId,
          actorType: "agent",
          roles: [task.agent.role],
          scopes: task.agent.requiredScopes,
          sourceAdapter: "runtime-agent",
        },
        name: "world.entity.command.action",
        version: "v1",
        execution: {
          dryRun: false,
          idempotencyKey: `${task.scenario.recordSig}:${task.tickId}:${task.agent.agentId}:${action}:${commands.length}`,
          priority: "high",
        },
        payload: {
          agent_id: agentId,
          action,
          params,
        },
      });
    };

    if (selectedSourceAgentId && !alreadyIssuedFlightProfile) {
      pushWorldCommand("Heading", selectedSourceAgentId, {
        heading: strikeFlightProfile.heading,
      });
      pushWorldCommand("Height", selectedSourceAgentId, {
        height: strikeFlightProfile.height,
      });
      pushWorldCommand("Speed", selectedSourceAgentId, {
        speed: strikeFlightProfile.speed,
      });
    }

    if (
      selectedTargetId &&
      !alreadyAssigned &&
      !assignSucceeded &&
      !assignFailed &&
      selectedHandleAgentIds.length > 0
    ) {
      pushWorldCommand("ASSIGN_HANDLE_AGENTS", selectedSourceAgentId ?? selectedHandleAgentIds[0], {
        targetId: selectedTargetId,
        handleAgentIds: [selectedHandleAgentIds[0]],
        source: "runtime-agent-mock",
      });
    }

    if (selectedTargetId && selectedStrikeAssetId && !alreadyStruck) {
      pushWorldCommand(
        "wTWpSCUl",
        selectedStrikeAssetId,
        {
          targetId: selectedTargetId,
          LaunchWpk: "route0",
          ...(strikeLocation ? { Location: strikeLocation } : {}),
          source: "runtime-agent-mock",
        },
      );
    }

    if (commands.length > 0) {
      return {
        proposalId: `proposal_${stableId([task.agent.agentId, task.tickId, "strike-dispatch"])}`,
        agentId: task.agent.agentId,
        tickId: task.tickId,
        type: "command",
        confidence: selectedTargetId ? 0.9 : 0.72,
        rationale: selectedTargetId
          ? "维护了飞行剖面并为检测到的目标发出一对一打击命令。"
          : "在等待目标检测时维护了所需的红色飞行剖面。",
        actions: [],
        commands,
        artifacts: selectedTargetId
          ? [
              {
                type: "strike_plan",
                strikePlatformId: selectedSourceAgentId,
                strikeAssetId: selectedStrikeAssetId,
                targetId: selectedTargetId,
              },
            ]
          : [],
        consumes: selectedTargetId ? ["snapshot", "upstreamProposals"] : ["snapshot"],
      };
    }
  }

  if (
    forestFireDomain &&
    (task.agent.role.includes("fire_source_observer") ||
      task.agent.agentId.includes("observer")) &&
    collectFireObservationEvents(task.snapshot).length > 0
  ) {
    const detections = collectFireDetectionsFromSnapshot(task.snapshot);
    if (detections.length === 0) {
      return {
        proposalId: `proposal_${stableId([task.agent.agentId, task.tickId, "detection"])}`,
        agentId: task.agent.agentId,
        tickId: task.tickId,
        type: "command",
        confidence: 0.5,
        rationale: "检测事件中没有有效的火源ID——跳过artifact。",
        actions: [],
        commands: [],
        artifacts: [],
        consumes: ["snapshot"],
      };
    }
    return {
      proposalId: `proposal_${stableId([task.agent.agentId, task.tickId, "detection"])}`,
      agentId: task.agent.agentId,
      tickId: task.tickId,
      type: "command",
      confidence: 0.9,
      rationale:
        "LLM从无人机事件流中提取火源检测；未建立持续观测的火源只生成UAV指点观测任务。",
      actions: [],
      commands: [],
      artifacts: fireDetectionArtifactsForObserver(task, detections),
      consumes: ["snapshot"],
    };
  }

  if (
    forestFireDomain &&
    (task.agent.role.includes("air_attack_planner") ||
      task.agent.agentId.includes("planner"))
  ) {
    const detections = collectFireDetectionArtifacts(task);
    const confirmedDetections = detections.filter((detection) =>
      fireDetectionReadyForSuppression(task, detection),
    );
    if (detections.length === 0) {
      return {
        proposalId: `proposal_${stableId([task.agent.agentId, task.tickId, "air-attack-plan-empty"])}`,
        agentId: task.agent.agentId,
        tickId: task.tickId,
        type: "command",
        confidence: 0.35,
        rationale: "上游没有可用火源检测——跳过air_attack_plan artifact。",
        actions: [],
        commands: [],
        artifacts: [],
        consumes: ["snapshot", "upstreamProposals"],
      };
    }
    if (confirmedDetections.length === 0) {
      return {
        proposalId: `proposal_${stableId([task.agent.agentId, task.tickId, "air-attack-plan-wait-observation"])}`,
        agentId: task.agent.agentId,
        tickId: task.tickId,
        type: "command",
        confidence: 0.45,
        rationale: "火源仅被首次发现，尚未建立UAV指点持续观测——暂不生成air_attack_plan artifact。",
        actions: [],
        commands: [],
        artifacts: [],
        consumes: ["snapshot", "upstreamProposals"],
      };
    }
    const assignments = buildFireSuppressionAssignments(
      task,
      confirmedDetections,
      previousSuppressionKeys,
    );
    if (assignments.length === 0) {
      return {
        proposalId: `proposal_${stableId([task.agent.agentId, task.tickId, "air-attack-plan"])}`,
        agentId: task.agent.agentId,
        tickId: task.tickId,
        type: "command",
        confidence: 0.3,
        rationale: "在快照平台中找不到灭火飞机——跳过air_attack_plan artifact。",
        actions: [],
        commands: [],
        artifacts: [],
        consumes: ["snapshot", "upstreamProposals"],
      };
    }
    return {
      proposalId: `proposal_${stableId([task.agent.agentId, task.tickId, "air-attack-plan"])}`,
      agentId: task.agent.agentId,
      tickId: task.tickId,
      type: "command",
      confidence: 0.84,
      rationale:
        "LLM从已建立持续观测的火源检测中生成一机一弹灭火计划。",
      actions: [],
      commands: [],
      artifacts: assignments.map((assignment) => ({
          type: "air_attack_plan",
          planId: `${assignment.fireSourceId}-bomb-${assignment.bombIndex}`,
          aircraftId: assignment.aircraftId,
          payloadId: assignment.payloadId,
          targetId: assignment.fireSourceId,
          fireSourceId: assignment.fireSourceId,
          bombIndex: assignment.bombIndex,
          requiredBombs: assignment.requiredBombs,
          payloadType: assignment.payloadType,
          payloadCount: assignment.payloadCount,
          dropLocation: assignment.location,
          dropRadiusMeters: assignment.dropRadiusMeters,
          sourceProposal: assignment.sourceProposal,
        })),
      consumes: ["snapshot", "upstreamProposals"],
    };
  }

  const airAttackPlans = collectArtifactsByType(task.upstreamProposals, "air_attack_plan");
  if (
    forestFireDomain &&
    (task.agent.role.includes("resource_coordinator") ||
      task.agent.agentId.includes("coordinator"))
  ) {
    const confirmedDetections = collectFireDetectionArtifacts(task).filter((detection) =>
      fireDetectionReadyForSuppression(task, detection),
    );
    const directAssignments = airAttackPlans.length === 0
      ? buildFireSuppressionAssignments(task, confirmedDetections, previousSuppressionKeys)
      : [];
    const artifacts = airAttackPlans.length > 0
      ? airAttackPlans.map((airAttackPlan) => ({
          type: "resource_assignment",
          aircraftId: airAttackPlan.aircraftId,
          payloadId: airAttackPlan.payloadId,
          fireSourceId: airAttackPlan.fireSourceId ?? airAttackPlan.targetId,
          targetId: airAttackPlan.fireSourceId ?? airAttackPlan.targetId,
          bombIndex: airAttackPlan.bombIndex,
          requiredBombs: airAttackPlan.requiredBombs,
          payloadType: airAttackPlan.payloadType ?? "fire_suppression_bomb",
          payloadCount: airAttackPlan.payloadCount ?? 1,
          dropLocation: airAttackPlan.dropLocation,
          dropRadiusMeters: airAttackPlan.dropRadiusMeters ?? 100,
          task: "direct_extinguish",
        }))
      : directAssignments.map((assignment) => ({
          type: "resource_assignment",
          aircraftId: assignment.aircraftId,
          payloadId: assignment.payloadId,
          fireSourceId: assignment.fireSourceId,
          targetId: assignment.fireSourceId,
          bombIndex: assignment.bombIndex,
          requiredBombs: assignment.requiredBombs,
          payloadType: assignment.payloadType,
          payloadCount: assignment.payloadCount,
          dropLocation: assignment.location,
          dropRadiusMeters: assignment.dropRadiusMeters,
          task: "direct_extinguish",
          observationStatus: "sustained_observation_established",
        }));
    return {
      proposalId: `proposal_${stableId([task.agent.agentId, task.tickId, "resource-assignment"])}`,
      agentId: task.agent.agentId,
      tickId: task.tickId,
      type: "command",
      confidence: 0.8,
      rationale:
        airAttackPlans.length > 0
          ? "LLM将兼容灭火计划映射为一机一弹资源分配。"
          : "LLM根据已建立持续观测的火源直接生成一机一弹资源分配。",
      actions: [],
      commands: [],
      artifacts,
      consumes: ["snapshot", "upstreamProposals"],
    };
  }

  const uavObservationTasks = collectArtifactsByType(task.upstreamProposals, "uav_observation_task");
  if (
    forestFireDomain &&
    uavObservationTasks.length > 0 &&
    task.agent.allowedCommands.includes("world.entity.command.action") &&
    (task.agent.role.includes("incident_commander") ||
      task.agent.agentId.includes("commander"))
  ) {
    const dispatchableTasks = uavObservationTasks.filter((observationTask) => {
      const observedBy = firstString(observationTask.observedBy, observationTask.uavId);
      const fireSourceId = firstString(observationTask.fireSourceId, observationTask.targetId);
      return Boolean(
        observedBy &&
        fireSourceId &&
        !priorWorldActions.some((action) =>
          action.agentId === observedBy &&
          action.action === "NewHeading" &&
          action.targetId === fireSourceId,
        ),
      );
    });
    return {
      proposalId: `proposal_${stableId([task.agent.agentId, task.tickId, "uav-observation-dispatch"])}`,
      agentId: task.agent.agentId,
      tickId: task.tickId,
      type: "command",
      confidence: dispatchableTasks.length > 0 ? 0.86 : 0.45,
      rationale: dispatchableTasks.length > 0
        ? "LLM指挥官将首次火源发现转为UAV NewHeading指点观测命令，先建立持续观测。"
        : "对应火源的UAV指点观测命令已下发，等待持续观测证据。",
      actions: [],
      commands: dispatchableTasks.map((observationTask) => {
        const observedBy = firstString(observationTask.observedBy, observationTask.uavId) ?? "";
        const fireSourceId = firstString(observationTask.fireSourceId, observationTask.targetId) ?? "";
        const commandId = `cmd_${stableId([task.agent.agentId, task.tickId, "uav-observation", observedBy, fireSourceId])}`;
        return {
          commandId,
          actor: {
            actorId: task.agent.agentId,
            actorType: "agent",
            roles: [task.agent.role],
            scopes: ["world.write"],
            sourceAdapter: "runtime-agent",
          },
          name: "world.entity.command.action",
          version: "v1",
          execution: { dryRun: false, idempotencyKey: commandId, priority: "high" },
          payload: {
            agent_id: observedBy,
            action: "NewHeading",
            targetId: fireSourceId,
            params: observationTaskCommandParams(observationTask),
          },
        };
      }),
      artifacts: dispatchableTasks.map((observationTask) => ({
          type: "dispatch_order",
          task: "sustain_fire_observation",
          observedBy: observationTask.observedBy,
          fireSourceId: observationTask.fireSourceId ?? observationTask.targetId,
          targetId: observationTask.fireSourceId ?? observationTask.targetId,
          action: "NewHeading",
          commandParams: observationTaskCommandParams(observationTask),
        })),
      consumes: ["upstreamProposals"],
    };
  }

  const resourceAssignments = collectArtifactsByType(task.upstreamProposals, "resource_assignment");
  if (
    forestFireDomain &&
    resourceAssignments.length > 0 &&
    task.agent.allowedCommands.includes("world.entity.command.action") &&
    (task.agent.role.includes("incident_commander") ||
      task.agent.agentId.includes("commander"))
  ) {
    const dispatchableAssignments = resourceAssignments.filter((assignment) => {
      const aircraftId = firstString(assignment.aircraftId);
      const fireSourceId = firstString(assignment.fireSourceId, assignment.targetId);
      return Boolean(
        aircraftId &&
        fireSourceId &&
        !previousSuppressionKeys.has(suppressionCommandKey(aircraftId, fireSourceId)),
      );
    });
    return {
      proposalId: `proposal_${stableId([task.agent.agentId, task.tickId, "dispatch"])}`,
      agentId: task.agent.agentId,
      tickId: task.tickId,
      type: "command",
      confidence: 0.86,
      rationale:
        "LLM指挥官确认一机一弹资源分配，并将真实投弹动作交由TODO执行器在灭火飞机接近火源后闭环执行。",
      actions: [],
      commands: [],
      artifacts: dispatchableAssignments.map((assignment) => ({
          type: "dispatch_order",
          aircraftId: assignment.aircraftId,
          payloadId: assignment.payloadId,
          fireSourceId: assignment.fireSourceId ?? assignment.targetId,
          payloadType: assignment.payloadType ?? "fire_suppression_bomb",
          payloadCount: assignment.payloadCount ?? 1,
          dropLocation: assignment.dropLocation,
          dropRadiusMeters: assignment.dropRadiusMeters ?? 100,
        })),
      consumes: ["upstreamProposals"],
    };
  }

  if (task.agent.allowedCommands.includes("environment.query.overview")) {
    return {
      proposalId: `proposal_${stableId([task.agent.agentId, task.tickId, "heartbeat"])}`,
      agentId: task.agent.agentId,
      tickId: task.tickId,
      type: "command",
      confidence: 0.55,
      rationale:
        "LLM将agent保持在观察模式并请求了概览心跳。",
      actions: [],
      commands: [
        {
          commandId: `cmd_${stableId([task.agent.agentId, task.tickId, "heartbeat"])}`,
          actor: {
            actorId: task.agent.agentId,
            actorType: "agent",
            roles: [task.agent.role],
            scopes: task.agent.requiredScopes,
            sourceAdapter: "runtime-agent",
          },
          name: "environment.query.overview",
          version: "v1",
          execution: {
            dryRun: false,
            idempotencyKey: `${task.agent.agentId}:${task.tickId}:heartbeat`,
            priority: "normal",
          },
          payload: {},
        },
      ],
      artifacts: [],
      consumes: ["snapshot"],
    };
  }

  return {
    proposalId: `proposal_${stableId([task.agent.agentId, task.tickId, "noop"])}`,
    agentId: task.agent.agentId,
    tickId: task.tickId,
    type: "command",
    confidence: 0.5,
    rationale: "LLM在此tick没有返回可调度的动作。",
    actions: [],
    commands: [],
    artifacts: [],
    consumes: ["snapshot"],
  };
}

export function buildMockReview(task: ReviewTask): ReviewDecision {
  const approvedCommands = task.proposals.flatMap((proposal) => proposal.commands);
  const approvedActions = task.proposals.flatMap((proposal) => proposal.actions);

  return filterDomainRejectedCommandActions({
    tickId: task.tickId,
    approvedActions,
    approvedCommands,
    rejectedActions: [],
    notes: [
        "仿真LLM审核者批准了提案命令。",
      ],
  }, task.scenario);
}

export class MockLlmProvider implements LlmProvider {
  async runTask(task: LlmTask): Promise<Proposal | ReviewDecision> {
    const roundId = nextLlmRoundId(task);
    await writeProviderDebugLog({
      roundId,
      stage: "request",
      task,
      model: "mock",
      payload: {
        provider: "mock",
        derivedContext: buildDerivedContext(task),
      },
    });
    const result =
      task.kind === "proposal" ? buildMockProposal(task) : buildMockReview(task);
    await writeProviderDebugLog({
      roundId,
      stage: "raw",
      task,
      model: "mock",
      payload: result as Record<string, unknown>,
    });
    await writeProviderDebugLog({
      roundId,
      stage: "normalized",
      task,
      model: "mock",
      payload: result as Record<string, unknown>,
    });
    return result;
  }

  async ping(): Promise<{ ok: boolean; latencyMs: number; model: string; error?: string }> {
    return { ok: true, latencyMs: 0, model: "mock" };
  }
}
