import type {
  ControlPlaneCommand,
  Proposal,
  RuntimeSnapshot,
} from "../../schemas/runtime.js";

import type { LlmTask, ProposalTask } from "../types.js";
import {
  firstFiniteNumber,
  firstNonEmptyStringArray,
  isCompletedExecutionStatus,
  isFailedExecutionStatus,
  normalizeLaunchLocation,
  recordNumber,
  summarizeLocation,
} from "../shared.js";
import {
  extractStrikeFlightProfile,
  isStrikeCommanderRole,
  isStrikeObserverRole,
  isStrikeReviewerRole,
} from "../roles.js";
import {
  summarizeArtifact,
  summarizeCommand,
} from "../summaries.js";
import type { DomainDerivedContextBase } from "./types.js";

export function isAirStrikeTask(task: LlmTask): boolean {
  return (
    isStrikeObserverRole(task.agent) ||
    isStrikeCommanderRole(task.agent) ||
    isStrikeReviewerRole(task.agent)
  );
}

export type TargetDetectionCandidate = {
  targetId: string;
  sourceAgentId?: string;
  location: Record<string, unknown> | undefined;
  targetName?: string;
  targetType?: string;
  handleAgentIds: string[];
};

export function latestTargetDetection(snapshot: RuntimeSnapshot) {
  const candidates: Array<TargetDetectionCandidate & {
    order: number;
    score: number;
  }> = [];
  const buildScore = (
    candidate: TargetDetectionCandidate,
    record: Record<string, unknown>,
  ) => {
    let score = recordNumber(record, "sourceScore") ?? 0;
    if (candidate.sourceAgentId) {
      score += 5;
    }
    if (candidate.handleAgentIds.length > 0) {
      score += 25 + Math.min(candidate.handleAgentIds.length, 4) * 4;
    }
    const targetType = candidate.targetType?.toLowerCase() ?? "";
    if (
      targetType.includes("bunker") ||
      targetType.includes("ground") ||
      targetType.includes("target")
    ) {
      score += 20;
    } else if (targetType.includes("air")) {
      score += 8;
    }
    return score;
  };
  const pushCandidate = (
    record: Record<string, unknown>,
    order: number,
  ) => {
    const candidate = buildTargetDetectionCandidate(record);
    if (!candidate) {
      return;
    }
    candidates.push({
      ...candidate,
      order,
      score: buildScore(candidate, record),
    });
  };

  snapshot.recentEvents.forEach((record, index) => {
    const eventType = String(record.eventType ?? record.type ?? record.kind ?? "");
    if (eventType === "target_detected") {
      pushCandidate(record as Record<string, unknown>, index);
    }
  });
  snapshot.targets.forEach((record, index) => {
    if (record && typeof record === "object") {
      pushCandidate(
        record as Record<string, unknown>,
        snapshot.recentEvents.length + index,
      );
    }
  });

  if (candidates.length === 0) {
    return null;
  }

  candidates.sort((left, right) => {
    if (right.score !== left.score) {
      return right.score - left.score;
    }
    return right.order - left.order;
  });
  return candidates[0];
}

export function buildTargetDetectionCandidate(
  record: Record<string, unknown>,
): TargetDetectionCandidate | null {
  const targetId =
    typeof record.targetId === "string"
      ? record.targetId
      : typeof record.id === "string"
        ? record.id
        : undefined;
  if (!targetId) {
    return null;
  }

    const location = summarizeLocation(
      record.location ?? {
        lon: record.lon,
        lat: record.lat,
        hgt: record.height ?? record.alt,
      },
    );
    const targetName =
      typeof record.targetName === "string"
        ? record.targetName
        : typeof record.name === "string"
          ? record.name
          : typeof record.label === "string"
            ? record.label
            : undefined;
    const targetType =
      typeof record.targetType === "string"
        ? record.targetType
        : typeof record.typeName === "string"
          ? record.typeName
          : typeof record.category === "string"
            ? record.category
            : undefined;
    const handleAgentIds = firstNonEmptyStringArray(
      record.handleAgentIds,
      record.handleagentsId,
      record.weaponIds,
      record.missileIds,
    );

    return {
      targetId,
      sourceAgentId:
        typeof record.sourceAgentId === "string" ? record.sourceAgentId : undefined,
      location,
      targetName,
      targetType,
      handleAgentIds,
    };
}

export function collectPreviousWorldActions(task: ProposalTask): Array<{
  agentId?: string;
  action?: string;
  targetId?: string;
  status?: string;
}> {
  const previousProposalActions = task.previousTicks.flatMap((tick) => {
    const proposals = Array.isArray(tick.proposals)
      ? (tick.proposals as Array<{ commands?: Proposal["commands"] }>)
      : [];
    return proposals.flatMap((proposal) =>
      (proposal.commands ?? []).map((command) => {
        const payload =
          command.payload && typeof command.payload === "object"
            ? (command.payload as Record<string, unknown>)
            : {};
        const params =
          payload.params && typeof payload.params === "object"
            ? (payload.params as Record<string, unknown>)
            : {};
        return {
          agentId: typeof payload.agent_id === "string" ? payload.agent_id : undefined,
          action: typeof payload.action === "string" ? payload.action : undefined,
          targetId:
            typeof params.targetId === "string"
              ? params.targetId
              : typeof payload.targetId === "string"
                ? payload.targetId
                : undefined,
          status: undefined,
        };
      }),
    );
  });
  const snapshotAckActions = task.snapshot.commandAcks.flatMap((ack) => {
    const params =
      ack.params && typeof ack.params === "object"
        ? (ack.params as Record<string, unknown>)
        : {};
    const action = typeof ack.action === "string" ? ack.action : undefined;
    if (!action) {
      return [];
    }
    return [
      {
        agentId:
          typeof ack.agentId === "string"
            ? ack.agentId
            : typeof ack.agent_id === "string"
              ? ack.agent_id
              : undefined,
        action,
        targetId:
          typeof ack.targetId === "string"
            ? ack.targetId
            : typeof params.targetId === "string"
              ? params.targetId
              : undefined,
        status: typeof ack.status === "string" ? ack.status : undefined,
      },
    ];
  });
  return [...previousProposalActions, ...snapshotAckActions];
}

export function extractPlatformId(platform: Record<string, unknown>): string | undefined {
  if (typeof platform.agentId === "string" && platform.agentId.length > 0) {
    return platform.agentId;
  }
  if (typeof platform.id === "string" && platform.id.length > 0) {
    return platform.id;
  }
  return undefined;
}

export function extractPlatformLabel(platform: Record<string, unknown>): string | undefined {
  for (const key of ["label", "name"] as const) {
    const value = platform[key];
    if (typeof value === "string" && value.length > 0) {
      return value;
    }
  }
  return undefined;
}

export function extractPlatformString(
  platform: Record<string, unknown>,
  key: string,
): string | undefined {
  const value = platform[key];
  return typeof value === "string" && value.length > 0 ? value : undefined;
}

export function extractPlatformNumber(
  platform: Record<string, unknown>,
  key: string,
): number | undefined {
  const value = platform[key];
  return typeof value === "number" && Number.isFinite(value) ? value : undefined;
}

export function extractPlatformCapabilities(platform: Record<string, unknown>): string[] {
  const value = platform.capabilities;
  if (Array.isArray(value)) {
    return value.filter((item): item is string => typeof item === "string");
  }
  return [];
}

export function resolvePreferredStrikePlatform(snapshot: RuntimeSnapshot) {
  const detection = latestTargetDetection(snapshot);
  const platforms = snapshot.platforms.filter(
    (platform): platform is Record<string, unknown> =>
      Boolean(platform && typeof platform === "object"),
  );
  if (platforms.length === 0) {
    return null;
  }

  const detectionSourceAgentId = detection?.sourceAgentId;
  if (detectionSourceAgentId) {
    const matched = platforms.find((platform) => {
      const agentId = extractPlatformId(platform);
      return agentId === detectionSourceAgentId;
    });
    if (matched) {
      return matched;
    }
  }

  const iffCounts = new Map<string, number>();
  for (const platform of platforms) {
    const iffcode = extractPlatformString(platform, "iffcode");
    if (!iffcode) {
      continue;
    }
    iffCounts.set(iffcode, (iffCounts.get(iffcode) ?? 0) + 1);
  }
  const preferredIffcode = [...iffCounts.entries()]
    .sort((left, right) => right[1] - left[1])[0]?.[0];

  let bestPlatform: Record<string, unknown> | null = null;
  let bestScore = Number.NEGATIVE_INFINITY;
  for (const platform of platforms) {
    const agentId = extractPlatformId(platform);
    if (!agentId) {
      continue;
    }
    const label = (extractPlatformLabel(platform) ?? "").toLowerCase();
    const parentAgentId = extractPlatformString(platform, "parentAgentId");
    const iffcode = extractPlatformString(platform, "iffcode");
    const role = extractPlatformString(platform, "role")?.toLowerCase() ?? "";
    const waypointKeyword =
      extractPlatformString(platform, "waypointKeyword")?.toLowerCase() ?? "";
    const childCount = extractPlatformNumber(platform, "childCount") ?? 0;

    let score = 0;
    if (preferredIffcode) {
      score += iffcode === preferredIffcode ? 40 : -20;
    }
    if (!parentAgentId || parentAgentId === agentId) {
      score += 25;
    } else {
      score -= 10;
    }
    score += Math.min(childCount, 6) * 6;
    if (role.includes("strike")) {
      score += 50;
    }
    const capabilities = extractPlatformCapabilities(platform);
    if (capabilities.some((cap) => cap.toLowerCase().includes("strike"))) {
      score += 30;
    }
    if (detection && agentId === detectionSourceAgentId) {
      score += 40;
    }

    if (score > bestScore) {
      bestScore = score;
      bestPlatform = platform;
    }
  }

  return bestPlatform;
}

export function summarizePreferredStrikePlatform(snapshot: RuntimeSnapshot) {
  const platform = resolvePreferredStrikePlatform(snapshot);
  if (!platform) {
    return undefined;
  }

  const summary: Record<string, unknown> = {};
  for (const key of [
    "agentId",
    "id",
    "label",
    "name",
    "iffcode",
    "parentAgentId",
    "role",
    "waypointKeyword",
  ]) {
    const value = platform[key];
    if (typeof value === "string" && value.length > 0) {
      summary[key] = value;
    }
  }
  for (const key of ["childCount", "azimuth", "speed", "ncycles"]) {
    const value = platform[key];
    if (typeof value === "number" && Number.isFinite(value)) {
      summary[key] = value;
    }
  }
  if (summary.agentId || summary.id) {
    return summary;
  }
  return undefined;
}

export function resolvePreferredStrikeAsset(
  snapshot: RuntimeSnapshot,
  sourceAgentId: string | undefined,
  handleAgentIds: string[] = [],
) {
  const platforms = snapshot.platforms.filter(
    (platform): platform is Record<string, unknown> =>
      Boolean(platform && typeof platform === "object"),
  );
  const explicitHandle = handleAgentIds
    .map((agentId) => platforms.find((platform) => extractPlatformId(platform) === agentId))
    .find((platform): platform is Record<string, unknown> => Boolean(platform));
  if (explicitHandle) return explicitHandle;
  if (platforms.length === 0) return null;

  const sourcePlatform = sourceAgentId
    ? platforms.find((platform) => extractPlatformId(platform) === sourceAgentId)
    : undefined;
  const sourceIffcode = sourcePlatform
    ? extractPlatformString(sourcePlatform, "iffcode") ??
      extractPlatformString(sourcePlatform, "group")
    : undefined;
  let bestPlatform: Record<string, unknown> | null = null;
  let bestScore = Number.NEGATIVE_INFINITY;

  for (const platform of platforms) {
    const agentId = extractPlatformId(platform);
    if (!agentId || agentId === sourceAgentId) continue;
    if (!isLikelyStrikeAssetPlatform(platform, sourceAgentId)) continue;
    if (
      sourcePlatform &&
      sourceAgentId &&
      isMountedUnder(platform, sourceAgentId) &&
      !isNearPlatform(platform, sourcePlatform)
    ) {
      continue;
    }

    let score = 0;
    if (sourceAgentId && isMountedUnder(platform, sourceAgentId)) score += 100;
    score += 40;
    const iffcode =
      extractPlatformString(platform, "iffcode") ??
      extractPlatformString(platform, "group");
    if (sourceIffcode && iffcode === sourceIffcode) score += 25;
    const status = extractPlatformString(platform, "status")?.toLowerCase() ?? "";
    if (status === "running" || status === "active" || status === "loaded") score += 10;
    if (score > bestScore) {
      bestScore = score;
      bestPlatform = platform;
    }
  }

  return bestPlatform;
}

export function summarizePreferredStrikeAsset(
  snapshot: RuntimeSnapshot,
  sourceAgentId: string | undefined,
  handleAgentIds: string[] = [],
) {
  const platform = resolvePreferredStrikeAsset(snapshot, sourceAgentId, handleAgentIds);
  if (!platform) return undefined;
  const summary: Record<string, unknown> = {};
  for (const key of [
    "agentId",
    "id",
    "label",
    "name",
    "displayName",
    "agentName",
    "iffcode",
    "parentAgentId",
    "asmParentPath",
    "role",
    "status",
  ]) {
    const value = platform[key];
    if (typeof value === "string" && value.length > 0) {
      summary[key] = value;
    }
  }
  const position = summarizeLocation(platform.position);
  if (position) summary.position = position;
  return summary.agentId || summary.id ? summary : undefined;
}

export function isMountedUnder(platform: Record<string, unknown>, sourceAgentId: string) {
  const parentAgentId = extractPlatformString(platform, "parentAgentId");
  if (parentAgentId === sourceAgentId) return true;
  const path = extractPlatformString(platform, "asmParentPath");
  return Boolean(path && path.split("/").includes(sourceAgentId));
}

export function isLikelyStrikeAssetPlatform(
  platform: Record<string, unknown>,
  sourceAgentId?: string,
) {
  if (sourceAgentId && isMountedUnder(platform, sourceAgentId)) return true;
  const assetLabels = ["uyk", "kd88", "missile", "导弹", "mounted_asset", "precision_strike"];
  const text = [
    platform.label,
    platform.name,
    platform.displayName,
    platform.agentName,
    platform.agentKey,
    platform.role,
    Array.isArray(platform.capabilities) ? platform.capabilities.join(" ") : platform.capabilities,
  ]
    .map((value) => String(value ?? "").toLowerCase())
    .join(" ");
  return assetLabels.some((label) => text.includes(label));
}

export function isNearPlatform(
  candidate: Record<string, unknown>,
  platform: Record<string, unknown>,
) {
  const left = positionOf(candidate);
  const right = positionOf(platform);
  if (!left || !right) return true;
  return (
    Math.abs(left.lon - right.lon) <= 0.02 &&
    Math.abs(left.lat - right.lat) <= 0.02 &&
    Math.abs(left.hgt - right.hgt) <= 500
  );
}

export function positionOf(platform: Record<string, unknown>) {
  const position = platform.position;
  const normalized = normalizeLaunchLocation(position);
  return normalized
    ? { lon: normalized.lon, lat: normalized.lat, hgt: normalized.hgt }
    : undefined;
}

export function buildAirStrikeOutputContractFallback(task: LlmTask): string[] | undefined {
  if (!isAirStrikeTask(task)) {
    return undefined;
  }

  if (task.kind === "proposal") {
    if (isStrikeObserverRole(task.agent)) {
      return [
        "只返回一个Proposal JSON对象。",
        "设置actions=[]和commands=[]。",
        "如果没有检测到掩体或打击目标，返回artifacts=[]。",
        "如果存在target_detected，artifacts必须包含恰好一个type=\"strike_target_detection\"的对象。",
      ];
    }
    if (isStrikeCommanderRole(task.agent)) {
      return [
        "只返回一个Proposal JSON对象。",
        "使用commands而非叙述文字来维护飞行剖面和打击执行。",
        "保持红色飞机speed=300, heading=110, height=3000，除非载荷已确认该剖面。",
        "当derivedContext.preferredStrikePlatform.agentId存在时，使用该单一平台进行检测前的飞行剖面命令。",
        "当存在已确认的target_detected时，在wTWpSCUl打击之前优先使用一对一ASSIGN_HANDLE_AGENTS；如果没有可用的handle agent id，使用derivedContext.preferredStrikeAsset.agentId进行wTWpSCUl。",
        "wTWpSCUl必须发送到导弹/打击资产而非感知飞机，且params必须包含Location{lon,lat,hgt}和LaunchWpk。",
        "如果missionState.backendHandleBindingUnavailable或missionState.assignFailed为true，不要重复ASSIGN_HANDLE_AGENTS；直接发出wTWpSCUl。",
        "Each commands item must be {\"name\":\"world.entity.command.action\",\"payload\":{\"agent_id\":\"<id>\",\"action\":\"Heading|Height|Speed|ASSIGN_HANDLE_AGENTS|wTWpSCUl\",\"params\":{...}}}.",
        "永远不要返回DISPATCH_PLATFORM、worldEntity或任何非规范命令封装。",
        "CLOSED-LOOP：检查executionFeedback.lastCommandResults以避免重复已成功的命令。",
        "如果missionState.phase为\"striking\"或\"struck\"，不要对同一目标重新发出打击命令。",
        "按照missionState.pendingDecisions作为你的行动清单。",
      ];
    }
    return undefined;
  }

  if (isStrikeReviewerRole(task.agent)) {
    return [
      "只返回一个ReviewDecision JSON对象。",
      "只能批准保持飞行剖面或对已确认检测目标执行一对一打击的命令。",
      "拒绝针对同一目标的重复打击或分配命令。",
      "如果missionState.backendHandleBindingUnavailable或missionState.assignFailed为true，批准对已检测目标的首次直接wTWpSCUl打击。",
      "不要在JSON之外输出叙述文字。",
      "CLOSED-LOOP：检查missionState.lastStrikeCommand——如果目标已被打击，拒绝针对它的新打击命令。",
      "CLOSED-LOOP：使用executionFeedback识别已接受的命令；拒绝重复项。",
    ];
  }

  return undefined;
}

export function buildAirStrikeRoleGuidanceFallback(task: LlmTask): string[] | undefined {
  if (!isAirStrikeTask(task)) {
    return undefined;
  }

  if (isStrikeObserverRole(task.agent)) {
    return [
      "只有当snapshot.recentEvents包含target_detected时才发出strike_target_detection artifact。",
      "保持artifact紧凑：targetId, sourceAgentId, location, targetName, targetType。",
    ];
  }
  if (isStrikeCommanderRole(task.agent)) {
    return [
      "在目标检测前，如果固定飞行剖面尚未发出，仅使用Heading、Height、Speed命令维护它。",
      "如果derivedContext.preferredStrikePlatform存在，只向该平台发出飞行剖面命令。",
      "检测后，保持相同飞行剖面，并在handleAgentIds可用时产生一对一ASSIGN_HANDLE_AGENTS命令。",
      "如果之前的ASSIGN_HANDLE_AGENTS因后端未返回handleId而失败，不要重试分配；直接进行wTWpSCUl。",
      "为选定的handle agent或derivedContext.preferredStrikeAsset产出wTWpSCUl world.entity.command.action打击命令；不要将感知飞机作为备选。",
      "wTWpSCUl params必须包含targetId、LaunchWpk和从检测目标复制的Location（lon/lat/hgt）。",
      "一旦相同打击在近期历史中已存在，不要在后继tick中重复。",
      "Each commands entry must use the canonical schema {name:\"world.entity.command.action\", payload:{agent_id, action, params}}.",
      "不要发出worldEntity包装器、DISPATCH_PLATFORM或自定义封装名称。",
      "CLOSED-LOOP：读取executionFeedback查看哪些命令在之前tick中已被接受/拒绝。",
      "CLOSED-LOOP：使用missionState.phase和missionState.pendingDecisions确定下一步操作。",
      "如果命令已为当前目标/tick接受，跳过它。",
    ];
  }
  if (isStrikeReviewerRole(task.agent)) {
    return [
      "只批准与target_detected关联的已确认打击命令。",
      "拒绝针对同一目标的重复ASSIGN_HANDLE_AGENTS或重复wTWpSCUl。",
      "如果ASSIGN_HANDLE_AGENTS已经对检测到的目标失败，允许首次直接wTWpSCUl作为备选收尾步骤。",
      "以短字符串返回notes。",
      "CLOSED-LOOP：检查missionState查看目标是否已被打击。如果是，拒绝针对它的新打击命令。",
      "CLOSED-LOOP：如果executionFeedback显示命令已为该目标接受，拒绝重复项。",
    ];
  }
  return undefined;
}

export function buildAirStrikeDerivedContext(
  task: LlmTask,
  _base: DomainDerivedContextBase,
): Record<string, unknown> | undefined {
  if (!isAirStrikeTask(task)) {
    return undefined;
  }

  const detection = latestTargetDetection(task.snapshot);
  const flightProfile = extractStrikeFlightProfile(task);
  const preferredStrikePlatform = summarizePreferredStrikePlatform(task.snapshot);
  const focusPlatformAgentId =
    detection?.sourceAgentId ??
    (typeof preferredStrikePlatform?.agentId === "string"
      ? preferredStrikePlatform.agentId
      : typeof preferredStrikePlatform?.id === "string"
        ? preferredStrikePlatform.id
        : undefined);
  const preferredStrikeAsset = summarizePreferredStrikeAsset(
    task.snapshot,
    focusPlatformAgentId,
    detection?.handleAgentIds ?? [],
  );
  const upstreamArtifacts =
    task.kind === "proposal"
      ? task.upstreamProposals.flatMap((proposal) =>
          proposal.artifacts.map((artifact) => ({
            from: proposal.agentId,
            type: artifact.type ?? "artifact",
            artifact: summarizeArtifact(artifact),
          })),
        ).slice(-4)
      : task.proposals.flatMap((proposal) =>
          proposal.artifacts.map((artifact) => ({
            from: proposal.agentId,
            type: artifact.type ?? "artifact",
            artifact: summarizeArtifact(artifact),
          })),
        ).slice(-4);

  return {
    triggerEventTypes: Array.from(
      new Set(
        task.snapshot.recentEvents
          .map((event) => String(event.eventType ?? event.type ?? event.kind ?? ""))
          .filter((value) => value.length > 0 && value !== "event_summary"),
      ),
    ).slice(-4),
    desiredFlightProfile: flightProfile,
    detection:
      detection && {
        targetId: detection.targetId,
        sourceAgentId: detection.sourceAgentId,
        targetName: detection.targetName,
        targetType: detection.targetType,
        location: detection.location,
        handleAgentIds: detection.handleAgentIds.slice(0, 2),
      },
    preferredStrikePlatform,
    preferredStrikeAsset,
    priorWorldActions:
      task.kind === "proposal"
        ? collectPreviousWorldActions(task)
            .filter((entry) =>
              !focusPlatformAgentId
                ? true
                : entry.agentId === focusPlatformAgentId ||
                  (detection?.targetId !== undefined &&
                    entry.targetId === detection.targetId),
            )
            .slice(-6)
        : task.proposals
            .flatMap((proposal) =>
              proposal.commands.map((command) => summarizeCommand(command)),
            )
            .slice(-6),
    upstreamArtifacts,
  };
}

export function resolveAirStrikeFocusAgentId(
  task: LlmTask,
  derivedContext: Record<string, unknown>,
): string | undefined {
  if (!isAirStrikeTask(task)) {
    return undefined;
  }
  const detection = derivedContext.detection as { sourceAgentId?: string } | undefined;
  const preferredStrikePlatform = derivedContext.preferredStrikePlatform as
    | { agentId?: string; id?: string }
    | undefined;
  return (
    detection?.sourceAgentId ??
    preferredStrikePlatform?.agentId ??
    preferredStrikePlatform?.id
  );
}

export function buildAirStrikeMissionState(
  task: LlmTask,
  derivedContext: Record<string, unknown>,
  executionResults: Array<Record<string, unknown>>,
): Record<string, unknown> | undefined {
  if (!isAirStrikeTask(task)) {
    return undefined;
  }

  const detection = derivedContext.detection as Record<string, unknown> | undefined;
  const targetDetected = Boolean(detection?.targetId);
  const flightProfile = derivedContext.desiredFlightProfile as Record<string, number> | undefined;
  const completedExecutionResults = executionResults.filter((result) =>
    isCompletedExecutionStatus(result.status),
  );

  const flightCommandsDispatched = completedExecutionResults.filter(
    (r) => ["Heading", "Height", "Speed", "flying"].includes(String(r.action ?? "")),
  );
  const assignCommandAttempts = executionResults.filter(
    (r) => String(r.action ?? "") === "ASSIGN_HANDLE_AGENTS",
  );
  const assignCommandsDispatched = completedExecutionResults.filter(
    (r) => String(r.action ?? "") === "ASSIGN_HANDLE_AGENTS",
  );
  const strikeCommandsDispatched = completedExecutionResults.filter(
    (r) => String(r.action ?? "") === "wTWpSCUl",
  );

  const lastStrikeCommand = strikeCommandsDispatched.at(-1);
  const lastAssignCommand = assignCommandsDispatched.at(-1);
  const lastAssignAttempt = assignCommandAttempts.at(-1);
  const assignFailed = Boolean(
    lastAssignAttempt && isFailedExecutionStatus(lastAssignAttempt.status),
  );

  let phase = "searching";
  if (!targetDetected) {
    phase = flightCommandsDispatched.length > 0 ? "transit" : "searching";
  } else if (lastStrikeCommand) {
    phase = "struck";
  } else if (assignFailed && !lastAssignCommand) {
    phase = "assign_failed_direct_strike";
  } else if (!lastAssignCommand) {
    phase = "detected";
  } else if (lastAssignCommand && !lastStrikeCommand) {
    phase = "assigned";
  }

  return {
    phase,
    missionPhase: phase,
    targetDetected,
    flightProfile,
    flightProfileMaintained: flightCommandsDispatched.length > 0,
    assignedToTarget: lastAssignCommand
      ? {
          targetId: lastAssignCommand.targetId,
          status: lastAssignCommand.status,
        }
      : null,
    assignAttempt: lastAssignAttempt
      ? {
          targetId: lastAssignAttempt.targetId,
          status: lastAssignAttempt.status,
          tickId: lastAssignAttempt.tickId,
        }
      : null,
    assignFailed,
    backendHandleBindingUnavailable: assignFailed && !lastAssignCommand,
    lastStrikeCommand: lastStrikeCommand
      ? {
          targetId: lastStrikeCommand.targetId,
          status: lastStrikeCommand.status,
          tickId: lastStrikeCommand.tickId,
        }
      : null,
    pendingDecisions: (() => {
      const pending: string[] = [];
      if (!flightCommandsDispatched.length && targetDetected) {
        pending.push("maintain_flight_profile");
      }
      if (targetDetected && !lastAssignCommand && !assignFailed) {
        pending.push("assign_handle_agents");
      }
      if (
        targetDetected &&
        !lastStrikeCommand &&
        (lastAssignCommand || assignFailed)
      ) {
        pending.push("execute_strike");
      }
      return pending;
    })(),
  };
}

function airStrikeCommandDedupKey(command: ControlPlaneCommand): string {
  const payload =
    command.payload && typeof command.payload === "object"
      ? (command.payload as Record<string, unknown>)
      : {};
  const params =
    payload.params && typeof payload.params === "object"
      ? (payload.params as Record<string, unknown>)
      : {};

  return [
    command.name,
    typeof payload.agent_id === "string" ? payload.agent_id : "",
    typeof payload.action === "string" ? payload.action : "",
    typeof params.targetId === "string" ? params.targetId : "",
    JSON.stringify(
      Object.fromEntries(
        Object.entries(params)
          .filter(([key]) => key !== "source")
          .sort(([left], [right]) => left.localeCompare(right)),
      ),
    ),
  ].join("|");
}

function airStrikeIsFlightLikeAction(actionName: unknown): boolean {
  if (typeof actionName !== "string") {
    return false;
  }
  const normalizedAction =
    {
      SetHeading: "Heading",
      SetHeight: "Height",
      SetSpeed: "Speed",
      setHeading: "Heading",
      setHeight: "Height",
      setSpeed: "Speed",
      flight_control: "flying",
      flightControl: "flying",
      KeepRoute: "flying",
      keepRoute: "flying",
      keep_route: "flying",
      MaintainRoute: "flying",
      maintainRoute: "flying",
    }[actionName] ?? actionName;
  return ["Heading", "Height", "Speed", "flying"].includes(normalizedAction);
}

export function constrainAirStrikeCommanderProposal(
  proposal: Proposal,
  task: ProposalTask,
): Proposal {
  if (!isStrikeCommanderRole(task.agent)) {
    return proposal;
  }

  const preferredPlatform = resolvePreferredStrikePlatform(task.snapshot);
  const preferredPlatformId = preferredPlatform
    ? extractPlatformId(preferredPlatform)
    : undefined;
  const detection = latestTargetDetection(task.snapshot);
  const strikeArtifact = task.upstreamProposals
    .flatMap((upstreamProposal) => upstreamProposal.artifacts)
    .find((artifact) => artifact.type === "strike_target_detection");
  const selectedTargetId =
    (typeof strikeArtifact?.targetId === "string" && strikeArtifact.targetId) ||
    detection?.targetId;
  const selectedSourceAgentId =
    (typeof strikeArtifact?.sourceAgentId === "string" && strikeArtifact.sourceAgentId) ||
    detection?.sourceAgentId ||
    preferredPlatformId;
  const selectedHandleAgentIds = firstNonEmptyStringArray(
    strikeArtifact?.handleAgentIds,
    detection?.handleAgentIds,
  );
  const preferredStrikeAsset = resolvePreferredStrikeAsset(
    task.snapshot,
    selectedSourceAgentId,
    selectedHandleAgentIds,
  );
  const selectedStrikeAssetId = preferredStrikeAsset
    ? extractPlatformId(preferredStrikeAsset)
    : selectedHandleAgentIds[0];
  const selectedLocation =
    normalizeLaunchLocation(strikeArtifact?.location) ??
    normalizeLaunchLocation(detection?.location);
  if (!selectedSourceAgentId) {
    return proposal;
  }
  const deduped = [...new Map(
    proposal.commands.map((command) => [airStrikeCommandDedupKey(command), command] as const),
  ).values()];
  const filteredCommands: ControlPlaneCommand[] = [];
  const seenFlightActions = new Set<string>();
  let assigned = false;
  let struck = false;

  for (const command of deduped) {
    if (command.name !== "world.entity.command.action") {
      filteredCommands.push(command);
      continue;
    }

    const payload =
      command.payload && typeof command.payload === "object"
        ? (command.payload as Record<string, unknown>)
        : {};
    const params =
      payload.params && typeof payload.params === "object"
        ? (payload.params as Record<string, unknown>)
        : {};
    const agentId =
      typeof payload.agent_id === "string" ? payload.agent_id : undefined;
    const action =
      typeof payload.action === "string" ? payload.action : undefined;
    const targetId =
      typeof params.targetId === "string"
        ? params.targetId
        : typeof payload.targetId === "string"
          ? payload.targetId
          : undefined;
    if (!action) {
      continue;
    }

    if (airStrikeIsFlightLikeAction(action)) {
      if (!selectedSourceAgentId || agentId !== selectedSourceAgentId) {
        continue;
      }
      if (seenFlightActions.has(action)) {
        continue;
      }
      seenFlightActions.add(action);
      filteredCommands.push(command);
      continue;
    }

    if (action === "wTWpSCUl") {
      if (struck) {
        continue;
      }
      const commandPlatform = agentId
        ? task.snapshot.platforms.find((platform) => extractPlatformId(platform) === agentId)
        : undefined;
      const commandAgentIsStrikeAsset = Boolean(
        commandPlatform &&
          agentId !== selectedSourceAgentId &&
          isLikelyStrikeAssetPlatform(commandPlatform, selectedSourceAgentId),
      );
      const effectiveStrikeAssetId = commandAgentIsStrikeAsset ? agentId : selectedStrikeAssetId;
      if (!effectiveStrikeAssetId) {
        continue;
      }
      const normalizedParams = {
        ...params,
        ...(selectedTargetId ? { targetId: selectedTargetId } : {}),
        LaunchWpk:
          typeof params.LaunchWpk === "string" && params.LaunchWpk.length > 0
            ? params.LaunchWpk
            : "route0",
        ...(selectedLocation ? { Location: selectedLocation } : {}),
      };
      struck = true;
      filteredCommands.push({
        ...command,
        payload: {
          ...payload,
          agent_id: effectiveStrikeAssetId,
          action,
          params: normalizedParams,
        },
      });
      continue;
    }

    if (!selectedTargetId || targetId !== selectedTargetId) {
      continue;
    }

    if (action === "ASSIGN_HANDLE_AGENTS") {
      if (assigned) {
        continue;
      }
      if (selectedSourceAgentId && agentId !== selectedSourceAgentId) {
        continue;
      }
      assigned = true;
      filteredCommands.push(command);
      continue;
    }

    filteredCommands.push(command);
  }

  const filteredArtifacts = proposal.artifacts.filter((artifact) => {
    if (
      artifact.type !== "strike_plan" ||
      typeof selectedTargetId !== "string"
    ) {
      return true;
    }
    return artifact.targetId === selectedTargetId;
  });

  return {
    ...proposal,
    commands: filteredCommands,
    artifacts: filteredArtifacts,
  };
}

export function shouldAlignAirStrikeReviewCommands(task: LlmTask): boolean {
  return isStrikeReviewerRole(task.agent);
}
