import { hasDomainProfile } from "../../runtime/domain-config.js";
import type { Proposal, RuntimeSnapshot } from "../../schemas/runtime.js";

import type { LlmTask, ProposalTask } from "../types.js";
import { extractPlatformId } from "./air-strike.js";
import type {
  DomainArtifactValidationInput,
  DomainArtifactValidationResult,
  DomainDerivedContextBase,
} from "./types.js";
import {
  asRecord,
  firstNumber,
  firstString,
  normalizeLaunchLocation,
  stableId,
} from "../shared.js";

export function isForestFireTask(task: LlmTask): boolean {
  return hasDomainProfile(task.scenario, "forest-fire");
}

export type FireSuppressionDetection = {
  fireSourceId: string;
  location?: Record<string, number>;
  confidence?: number;
  reportedBy?: string;
  observedBy?: string;
  confirmedForSuppression?: boolean;
  observationStatus?: string;
  requiredBombs: number;
  dropRadiusMeters: number;
  sourceProposal?: string;
};

export type FireSuppressionAssignment = FireSuppressionDetection & {
  aircraftId: string;
  payloadId?: string;
  bombIndex: number;
  payloadType: string;
  payloadCount: number;
};

export function normalizeFireDropLocation(value: unknown): Record<string, number> | undefined {
  const normalized = normalizeLaunchLocation(value);
  if (!normalized) {
    return undefined;
  }
  return {
    lon: normalized.lon,
    lat: normalized.lat,
    alt: normalized.hgt ?? 0,
  };
}

export function fireSourceIdFromRecord(record: Record<string, unknown>): string | undefined {
  return firstString(record.fireSourceId, record.fire_source_id, record.targetId, record.id);
}

export function fireSourceIdFromObservationRecord(record: Record<string, unknown>): string | undefined {
  const payload = asRecord(record.payload) ?? {};
  return firstString(
    record.fireSourceId,
    record.fire_source_id,
    record.targetId,
    record.target_id,
    record.entityId,
    record.agentInstId,
    payload.fireSourceId,
    payload.fire_source_id,
    payload.targetId,
    payload.target_id,
    payload.entityId,
    payload.agentInstId,
    payload.id,
  );
}

export function reportedByFromObservationRecord(record: Record<string, unknown>): string | undefined {
  const payload = asRecord(record.payload) ?? {};
  return firstString(
    record.reportedBy,
    record.reported_by,
    record.sourceAgentId,
    record.detectedBy,
    record.sensorId,
    record.agentId,
    payload.reportedBy,
    payload.reported_by,
    payload.sourceAgentId,
    payload.detectedBy,
    payload.sensorId,
    payload.agentId,
  );
}

export function entityIdFromRecord(record: Record<string, unknown> | undefined): string | undefined {
  if (!record) return undefined;
  return firstString(
    record.targetId,
    record.target_id,
    record.agentId,
    record.agent_id,
    record.id,
    record.entityId,
    record.agentInstId,
    record.runtime_agent_id,
  );
}

export function targetForFireSource(
  snapshot: RuntimeSnapshot,
  fireSourceId: string,
): Record<string, unknown> | undefined {
  return [...snapshot.targets, ...snapshot.platforms].find((target) =>
    entityIdFromRecord(target as Record<string, unknown>) === fireSourceId,
  ) as Record<string, unknown> | undefined;
}

export function collectFireObservationEvents(snapshot: RuntimeSnapshot): Array<Record<string, unknown>> {
  return snapshot.recentEvents.filter((event) =>
    isFireObservationEvent(snapshot, event as Record<string, unknown>),
  ) as Array<Record<string, unknown>>;
}

export function isFireObservationEvent(
  snapshot: RuntimeSnapshot,
  event: Record<string, unknown>,
): boolean {
  const payload = asRecord(event.payload) ?? {};
  const type = String(
    event.type ?? event.kind ?? event.eventType ?? payload.type ?? payload.eventType ?? "",
  ).toLowerCase().replace(/-/g, "_");
  if (type.includes("removed")) return false;
  if (type === "fire_source_detected" || type.includes("fire_source_detected")) {
    return true;
  }
  if (
    !(
      type.includes("target_detected") ||
      type.includes("target_updated") ||
      type.includes("gaeactor_detection_event")
    )
  ) {
    return false;
  }
  const targetId = firstString(
    event.fireSourceId,
    event.fire_source_id,
    event.targetId,
    event.target_id,
    event.entityId,
    event.agentInstId,
    payload.fireSourceId,
    payload.fire_source_id,
    payload.targetId,
    payload.target_id,
    payload.entityId,
    payload.agentInstId,
    payload.id,
  );
  if (!targetId) return false;
  const target = targetForFireSource(snapshot, targetId);
  if (
    !isFireSourceEntity(target, targetId) &&
    !isFireSourceEntity(event, targetId) &&
    !isFireSourceEntity(payload, targetId)
  ) {
    return false;
  }

  const sourceId = firstString(
    event.sourceAgentId,
    event.detectedBy,
    event.sensorId,
    event.agentId,
    payload.sourceAgentId,
    payload.detectedBy,
    payload.sensorId,
    payload.agentId,
  );
  if (!sourceId) return false;
  const source = snapshot.platforms.find((platform) =>
    entityIdFromRecord(platform as Record<string, unknown>) === sourceId,
  ) as Record<string, unknown> | undefined;
  return isUavEntity(source, sourceId) || isFirefightingAircraft(source ?? {});
}

export function isFireSourceEntity(
  entity: Record<string, unknown> | undefined,
  fallbackId = "",
): boolean {
  const signature = [
    fallbackId,
    entity?.role,
    entity?.type,
    entity?.targetType,
    entity?.label,
    entity?.targetName,
    entity?.name,
    entity?.displayName,
    entity?.agentName,
    entity?.agentLabel,
    entity?.agentKey,
    entity?.agentKeyword,
    entity?.agentInstId,
    entity?.entitySignature,
  ].map((value) => String(value ?? "").toLowerCase()).join(" ");
  return (
    signature.includes("fire-source") ||
    signature.includes("fire_source") ||
    signature.includes("fire source") ||
    signature.includes("火源")
  );
}

export function isUavEntity(
  entity: Record<string, unknown> | undefined,
  fallbackId = "",
): boolean {
  const signature = [
    fallbackId,
    entity?.role,
    entity?.type,
    entity?.label,
    entity?.name,
    entity?.displayName,
    entity?.agentName,
    entity?.agentLabel,
    entity?.agentKey,
    entity?.agentKeyword,
    entity?.agentInstId,
    entity?.entitySignature,
  ].map((value) => String(value ?? "").toLowerCase()).join(" ");
  return signature.includes("uav") || signature.includes("无人机");
}

export function fireRequirementFromRecord(
  snapshot: RuntimeSnapshot,
  record: Record<string, unknown>,
  fireSourceId: string,
): number {
  const target = targetForFireSource(snapshot, fireSourceId);
  const requiredBombs = firstNumber(
    record.requiredBombs,
    record.required_bombs,
    record.bombsRequired,
    target?.requiredBombs,
    target?.required_bombs,
    target?.bombsRequired,
  );
  return Math.max(1, Math.trunc(requiredBombs ?? 2));
}

export function fireDropRadiusFromRecord(
  snapshot: RuntimeSnapshot,
  record: Record<string, unknown>,
  fireSourceId: string,
): number {
  const target = targetForFireSource(snapshot, fireSourceId);
  const dropRadiusMeters = firstNumber(
    record.dropRadiusMeters,
    record.drop_radius_meters,
    target?.dropRadiusMeters,
    target?.drop_radius_meters,
  );
  return Math.max(1, Math.trunc(dropRadiusMeters ?? 100));
}

export function fireLocationFromRecord(
  snapshot: RuntimeSnapshot,
  record: Record<string, unknown>,
  fireSourceId: string,
): Record<string, number> | undefined {
  const payload = asRecord(record.payload) ?? {};
  const target = targetForFireSource(snapshot, fireSourceId);
  return (
    normalizeFireDropLocation(record.location) ??
    normalizeFireDropLocation(record.position) ??
    normalizeFireDropLocation(payload.location) ??
    normalizeFireDropLocation(payload.position) ??
    normalizeFireDropLocation(target?.location) ??
    normalizeFireDropLocation(target?.position) ??
    normalizeFireDropLocation({
      lon: target?.lon,
      lat: target?.lat,
      alt: target?.height,
    })
  );
}

export function collectFireDetectionsFromSnapshot(snapshot: RuntimeSnapshot): FireSuppressionDetection[] {
  const detections = new Map<string, FireSuppressionDetection>();
  for (const event of collectFireObservationEvents(snapshot)) {
    const fireSourceId = fireSourceIdFromObservationRecord(event);
    if (!fireSourceId) {
      continue;
    }
    const nextDetection: FireSuppressionDetection = {
      fireSourceId,
      location: fireLocationFromRecord(snapshot, event, fireSourceId),
      confidence: firstNumber(event.confidence),
      reportedBy: reportedByFromObservationRecord(event),
      observedBy: reportedByFromObservationRecord(event),
      requiredBombs: fireRequirementFromRecord(snapshot, event, fireSourceId),
      dropRadiusMeters: fireDropRadiusFromRecord(snapshot, event, fireSourceId),
    };
    const previous = detections.get(fireSourceId);
    if (!previous) {
      detections.set(fireSourceId, nextDetection);
      continue;
    }
    detections.set(fireSourceId, {
      ...previous,
      location: previous.location ?? nextDetection.location,
      confidence: Math.max(previous.confidence ?? 0, nextDetection.confidence ?? 0) || undefined,
      reportedBy: previous.reportedBy ?? nextDetection.reportedBy,
      observedBy: previous.observedBy ?? nextDetection.observedBy,
      confirmedForSuppression: previous.confirmedForSuppression ?? nextDetection.confirmedForSuppression,
      observationStatus: previous.observationStatus ?? nextDetection.observationStatus,
      requiredBombs: Math.max(previous.requiredBombs, nextDetection.requiredBombs),
      dropRadiusMeters: previous.dropRadiusMeters ?? nextDetection.dropRadiusMeters,
    });
  }
  return Array.from(detections.values());
}

export function collectFireDetectionArtifacts(task: ProposalTask): FireSuppressionDetection[] {
  const detections = new Map<string, FireSuppressionDetection>();
  for (const proposal of task.upstreamProposals) {
    for (const artifact of proposal.artifacts) {
      if (artifact.type !== "fire_detection") {
        continue;
      }
      const fireSourceId = fireSourceIdFromRecord(artifact);
      if (!fireSourceId) {
        continue;
      }
      const nextDetection: FireSuppressionDetection = {
        fireSourceId,
        location: fireLocationFromRecord(task.snapshot, artifact, fireSourceId),
        confidence: firstNumber(artifact.confidence),
        reportedBy: firstString(artifact.reportedBy, artifact.reported_by),
        observedBy: observationActorIdFromArtifact(artifact),
        confirmedForSuppression: artifact.confirmedForSuppression === true ||
          artifact.confirmed_for_suppression === true,
        observationStatus: firstString(artifact.observationStatus, artifact.observation_status),
        requiredBombs: fireRequirementFromRecord(task.snapshot, artifact, fireSourceId),
        dropRadiusMeters: fireDropRadiusFromRecord(task.snapshot, artifact, fireSourceId),
        sourceProposal: proposal.proposalId,
      };
      const previous = detections.get(fireSourceId);
      if (!previous) {
        detections.set(fireSourceId, nextDetection);
        continue;
      }
      detections.set(fireSourceId, {
        ...previous,
        location: previous.location ?? nextDetection.location,
        confidence: Math.max(previous.confidence ?? 0, nextDetection.confidence ?? 0) || undefined,
        reportedBy: previous.reportedBy ?? nextDetection.reportedBy,
        observedBy: previous.observedBy ?? nextDetection.observedBy,
        confirmedForSuppression: previous.confirmedForSuppression === true ||
          nextDetection.confirmedForSuppression === true,
        observationStatus: nextDetection.confirmedForSuppression
          ? nextDetection.observationStatus
          : previous.observationStatus ?? nextDetection.observationStatus,
        requiredBombs: Math.max(previous.requiredBombs, nextDetection.requiredBombs),
        dropRadiusMeters: previous.dropRadiusMeters ?? nextDetection.dropRadiusMeters,
        sourceProposal: previous.sourceProposal ?? nextDetection.sourceProposal,
      });
    }
  }
  return Array.from(detections.values());
}

export function collectArtifactsByType(
  proposals: Proposal[],
  type: string,
): Array<Record<string, unknown>> {
  return proposals.flatMap((proposal) =>
    proposal.artifacts.filter((artifact) => artifact.type === type),
  );
}

export function isFirefightingAircraft(platform: Record<string, unknown>): boolean {
  const signature = [
    platform.role,
    platform.type,
    platform.label,
    platform.name,
    platform.displayName,
    platform.agentName,
    platform.agentLabel,
    platform.agentKey,
    platform.agentKeyword,
    platform.agentInstId,
    platform.entitySignature,
    platform.modelName,
  ].map((value) => String(value ?? "").toLowerCase()).join(" ");
  const id = firstString(platform.id, platform.agentId, platform.agentInstId) ?? "";
  return (
    signature.includes("firefighting_aircraft") ||
    signature.includes("firefighting aircraft") ||
    signature.includes("airtanker") ||
    signature.includes("灭火飞机") ||
    signature.includes("运-5") ||
    signature.includes("运5") ||
    id.startsWith("airtanker-")
  );
}

export function aircraftBombsRemaining(platform: Record<string, unknown>): number {
  const status = String(platform.status ?? "").toLowerCase();
  if (status.includes("depleted") || status.includes("unavailable")) {
    return 0;
  }
  return Math.max(
    0,
    Math.trunc(
      firstNumber(
        platform.fireBombsRemaining,
        platform.payloadRemaining,
        platform.bombsRemaining,
        platform.payloadCapacity,
      ) ?? 1,
    ),
  );
}

export function suppressionCommandKey(aircraftId: string, fireSourceId: string): string {
  return `${aircraftId}|${fireSourceId}`;
}

export function isFireSuppressionDispatchAction(action: unknown): boolean {
  return action === "releaseFireSuppressionBomb" ||
    action === "EXECUTE_FIRE_SUPPRESSION";
}

export function collectPreviousSuppressionKeys(commands: Proposal["commands"]): Set<string> {
  const keys = new Set<string>();
  for (const command of commands) {
    const payload = asRecord(command.payload) ?? {};
    if (!isFireSuppressionDispatchAction(payload.action)) {
      continue;
    }
    const params = asRecord(payload.params) ?? {};
    const aircraftId = firstString(payload.agent_id);
    const fireSourceId = firstString(
      params.TargetFireSourceId,
      params.targetId,
      payload.targetId,
    );
    if (aircraftId && fireSourceId) {
      keys.add(suppressionCommandKey(aircraftId, fireSourceId));
    }
  }
  return keys;
}

export function acceptedBombsForFire(snapshot: RuntimeSnapshot, fireSourceId: string): number {
  const target = targetForFireSource(snapshot, fireSourceId);
  const targetApplied = firstNumber(target?.appliedBombs, target?.applied_bombs);
  if (targetApplied !== undefined) {
    return Math.max(0, Math.trunc(targetApplied));
  }
  return snapshot.commandAcks.filter((ack) => {
    const params = asRecord(ack.params) ?? {};
    const targetId = firstString(ack.targetId, params.TargetFireSourceId, params.targetId);
    const status = String(ack.status ?? "").toLowerCase();
    const action = firstString(ack.action);
    return (
      targetId === fireSourceId &&
      isFireSuppressionDispatchAction(action) &&
      ["accepted", "applied", "ok", "success", "succeeded", "completed"].includes(status)
    );
  }).length;
}

export function fireDetectionReadyForSuppression(
  task: { snapshot: RuntimeSnapshot },
  detection: FireSuppressionDetection,
): boolean {
  if (detection.confirmedForSuppression === true) {
    return true;
  }
  const status = String(detection.observationStatus ?? "").toLowerCase();
  if (
    status.includes("sustained") ||
    status.includes("established") ||
    status.includes("confirmed") ||
    status.includes("ready")
  ) {
    return true;
  }
  const observedBy = detection.observedBy ?? detection.reportedBy;
  if (!observedBy) {
    return false;
  }
  return hasAcceptedObservationCommand(task.snapshot, observedBy, detection.fireSourceId) &&
    hasCurrentFireObservationBy(task.snapshot, observedBy, detection.fireSourceId);
}

function hasAcceptedObservationCommand(
  snapshot: RuntimeSnapshot,
  observedBy: string,
  fireSourceId: string,
): boolean {
  return snapshot.commandAcks.some((ack) => {
    const payload = asRecord(ack.payload) ?? {};
    const params = asRecord(ack.params) ?? asRecord(payload.params) ?? {};
    const status = String(ack.status ?? "").toLowerCase();
    const action = firstString(
      ack.action,
      payload.action,
      params.action,
    );
    const agentId = firstString(
      ack.agentId,
      ack.agent_id,
      payload.agentId,
      payload.agent_id,
      params.agentId,
      params.agent_id,
    );
    const targetId = firstString(
      ack.targetId,
      ack.target_id,
      ack.fireSourceId,
      ack.fire_source_id,
      payload.targetId,
      payload.target_id,
      payload.fireSourceId,
      payload.fire_source_id,
      params.targetId,
      params.target_id,
      params.TargetFireSourceId,
      params.fireSourceId,
      params.fire_source_id,
    );
    return (
      ["accepted", "applied", "ok", "success", "succeeded", "completed"].includes(status) &&
      action === "NewHeading" &&
      agentId === observedBy &&
      targetId === fireSourceId
    );
  });
}

function hasCurrentFireObservationBy(
  snapshot: RuntimeSnapshot,
  observedBy: string,
  fireSourceId: string,
): boolean {
  return collectFireObservationEvents(snapshot).some((event) =>
    fireSourceIdFromObservationRecord(event) === fireSourceId &&
    reportedByFromObservationRecord(event) === observedBy,
  );
}

function isFireSuppressionPayloadEntity(
  platform: Record<string, unknown>,
  fallbackId = "",
): boolean {
  const signature = [
    fallbackId,
    platform.role,
    platform.type,
    platform.label,
    platform.name,
    platform.displayName,
    platform.agentName,
    platform.agentLabel,
    platform.agentKey,
    platform.agentKeyword,
    platform.agentInstId,
    platform.entitySignature,
    platform.modelName,
  ].map((value) => String(value ?? "").toLowerCase()).join(" ");
  const actionSignature = [
    platform.runtimeActions,
    platform.actionCatalog,
    platform.actions,
    platform.freelanceableDynamics,
    platform.locatableDynamics,
    platform.navigatableDynamics,
    platform.missionableDynamics,
  ].map((value) => {
    try {
      return JSON.stringify(value ?? "");
    } catch {
      return "";
    }
  }).join(" ").toLowerCase();
  return (
    signature.includes("fire_suppression_bomb") ||
    signature.includes("fire-suppression-bomb") ||
    signature.includes("fire suppression bomb") ||
    signature.includes("灭火弹") ||
    fallbackId.startsWith("fire-bomb-") ||
    actionSignature.includes("releasefiresuppressionbomb")
  );
}

function payloadParentIds(platform: Record<string, unknown>): string[] {
  const asmParentPath = firstString(platform.asmParentPath, platform.parentPath);
  return [
    firstString(platform.parentAgentId),
    firstString(platform.parentId),
    firstString(platform.mountParentId),
    firstString(platform.carrierAgentId),
    firstString(platform.carrier_agent_id),
    firstString(platform.aircraftId),
    firstString(platform.aircraft_id),
    asmParentPath ? asmParentPath.split(/[/.]/)[0] : undefined,
  ].filter((value): value is string => Boolean(value));
}

export function payloadIdForAircraft(
  snapshot: RuntimeSnapshot,
  aircraftId: string,
  usedPayloadIds = new Set<string>(),
): string | undefined {
  for (const platform of snapshot.platforms) {
    const payloadId = extractPlatformId(platform as Record<string, unknown>);
    if (!payloadId || usedPayloadIds.has(payloadId)) {
      continue;
    }
    const record = platform as Record<string, unknown>;
    if (!isFireSuppressionPayloadEntity(record, payloadId)) {
      continue;
    }
    if (payloadParentIds(record).includes(aircraftId)) {
      return payloadId;
    }
  }
  return undefined;
}

export function buildFireSuppressionAssignments(
  task: ProposalTask,
  detections: FireSuppressionDetection[],
  previousKeys: Set<string>,
): FireSuppressionAssignment[] {
  const usedAircraft = new Set(
    Array.from(previousKeys, (key) => key.split("|")[0]).filter((value) => value.length > 0),
  );
  const availableAircraft = task.snapshot.platforms
    .filter(isFirefightingAircraft)
    .flatMap((platform) => {
      const aircraftId = extractPlatformId(platform);
      if (!aircraftId || aircraftBombsRemaining(platform) <= 0) {
        return [];
      }
      return [{
        aircraftId,
        payloadId: payloadIdForAircraft(task.snapshot, aircraftId),
      }];
    });
  const assignments: FireSuppressionAssignment[] = [];
  const usedPayloadIds = new Set<string>();

  for (const detection of detections) {
    const acceptedBombs = acceptedBombsForFire(task.snapshot, detection.fireSourceId);
    const neededBombs = Math.max(0, detection.requiredBombs - acceptedBombs);
    for (let bombIndex = acceptedBombs + 1; bombIndex <= acceptedBombs + neededBombs; bombIndex += 1) {
      const assignment = availableAircraft.find((candidate) =>
        !usedAircraft.has(candidate.aircraftId) &&
        !previousKeys.has(suppressionCommandKey(candidate.aircraftId, detection.fireSourceId)) &&
        (!candidate.payloadId || !usedPayloadIds.has(candidate.payloadId)),
      );
      if (!assignment) {
        break;
      }
      usedAircraft.add(assignment.aircraftId);
      if (assignment.payloadId) {
        usedPayloadIds.add(assignment.payloadId);
      }
      assignments.push({
        ...detection,
        aircraftId: assignment.aircraftId,
        payloadId: assignment.payloadId,
        bombIndex,
        payloadType: "fire_suppression_bomb",
        payloadCount: 1,
      });
    }
  }

  return assignments;
}

export function buildForestFireDerivedContext(
  task: LlmTask,
  base: DomainDerivedContextBase,
): Record<string, unknown> | undefined {
  if (!isForestFireTask(task)) {
    return undefined;
  }

  const fireDetections = collectFireDetectionsFromSnapshot(task.snapshot);
  const aircraft = task.snapshot.platforms.filter((platform) =>
    isFirefightingAircraft(platform as Record<string, unknown>),
  );
  return {
    eventTypes: base.eventTypes,
    fireDetections: fireDetections.map((detection) => ({
      fireSourceId: detection.fireSourceId,
      confidence: detection.confidence,
      location: detection.location,
      reportedBy: detection.reportedBy,
      observedBy: detection.observedBy,
      confirmedForSuppression: fireDetectionReadyForSuppression(task, detection),
      observationStatus: detection.observationStatus,
      requiredBombs: detection.requiredBombs,
      dropRadiusMeters: detection.dropRadiusMeters,
    })),
    availableAircraft: aircraft.map((platform) => ({
      id: platform.id,
      agentId: extractPlatformId(platform as Record<string, unknown>),
      agentInstId: platform.agentInstId,
      label: platform.label ?? platform.agentLabel,
      name: platform.name ?? platform.agentName ?? platform.displayName,
      status: platform.status,
      position: platform.position,
      homeAirportId: platform.homeAirportId,
      payloadType: platform.payloadType,
      fireBombsRemaining: aircraftBombsRemaining(platform as Record<string, unknown>),
      sensingInfoCount: platform.sensingInfoCount,
      sensingDomains: platform.sensingDomains,
    })).slice(0, 8),
    airports: task.snapshot.platforms
      .filter((platform) => String(platform.role ?? "").toLowerCase().includes("airport"))
      .map((platform) => ({
        id: platform.id,
        name: platform.name,
        status: platform.status,
        position: platform.position,
      }))
      .slice(0, 2),
    upstreamArtifacts: base.upstreamArtifacts,
  };
}

export function recoverForestFireProposalFromText(
  task: ProposalTask,
  content: string,
): Proposal | null {
  if (!isForestFireTask(task)) {
    return null;
  }
  const fireSourceId = content.match(/fire-source-[\w-]+/i)?.[0];
  const aircraftId = content.match(/airtanker-[\w-]+/i)?.[0];
  const payloadId = content.match(/fire-bomb-[\w-]+/i)?.[0];

  if (
    task.agent.role.includes("incident_commander") &&
    task.agent.allowedCommands.includes("world.entity.command.action") &&
    fireSourceId &&
    aircraftId &&
    /EXECUTE_FIRE_SUPPRESSION|world\.entity\.command\.action/i.test(content)
  ) {
    return {
      proposalId: `proposal_${stableId([task.agent.agentId, task.tickId, "recovered-dispatch"])}`,
      agentId: task.agent.agentId,
      tickId: task.tickId,
      type: "command",
      confidence: 0.8,
      rationale: "Recovered commander dispatch intent from non-strict LLM output; real release is deferred to TODO runtime action executor.",
      actions: [],
      commands: [],
      artifacts: [
        {
          type: "dispatch_order",
          aircraftId,
          ...(payloadId ? { payloadId } : {}),
          fireSourceId,
        },
      ],
      consumes: ["resource_assignment"],
    };
  }

  if (
    task.agent.role.includes("resource_coordinator") &&
    fireSourceId &&
    aircraftId &&
    /resource_assignment/i.test(content)
  ) {
    return {
      proposalId: `proposal_${stableId([task.agent.agentId, task.tickId, "recovered-resource"])}`,
      agentId: task.agent.agentId,
      tickId: task.tickId,
      type: "command",
      confidence: 0.75,
      rationale: "Recovered resource assignment from non-strict LLM output.",
      actions: [],
      commands: [],
      artifacts: [
        {
          type: "resource_assignment",
          aircraftId,
          ...(payloadId ? { payloadId } : {}),
          fireSourceId,
        },
      ],
      consumes: ["air_attack_plan"],
    };
  }

  if (
    task.agent.role.includes("air_attack_planner") &&
    fireSourceId &&
    aircraftId &&
    /air_attack_plan/i.test(content)
  ) {
    return {
      proposalId: `proposal_${stableId([task.agent.agentId, task.tickId, "recovered-plan"])}`,
      agentId: task.agent.agentId,
      tickId: task.tickId,
      type: "command",
      confidence: 0.75,
      rationale: "Recovered air attack plan from non-strict LLM output.",
      actions: [],
      commands: [],
      artifacts: [
        {
          type: "air_attack_plan",
          aircraftId,
          ...(payloadId ? { payloadId } : {}),
          targetId: fireSourceId,
        },
      ],
      consumes: ["fire_detection"],
    };
  }

  if (
    task.agent.role.includes("fire_source_observer") &&
    fireSourceId &&
    /fire_source_detected|fire_detection/i.test(content)
  ) {
    return {
      proposalId: `proposal_${stableId([task.agent.agentId, task.tickId, "recovered-detection"])}`,
      agentId: task.agent.agentId,
      tickId: task.tickId,
      type: "command",
      confidence: 0.75,
      rationale: "Recovered fire detection from non-strict LLM output.",
      actions: [],
      commands: [],
      artifacts: [
        {
          type: "fire_detection",
          fireSourceId,
        },
      ],
      consumes: ["snapshot"],
    };
  }

  return null;
}

export function collectFirefightingAircraftIds(snapshot: RuntimeSnapshot): Set<string> {
  const ids = new Set<string>();
  for (const platform of snapshot.platforms) {
    if (!isFirefightingAircraft(platform)) {
      continue;
    }
    for (const key of ["agentId", "agent_id", "id", "entityId", "agentInstId", "runtime_agent_id"]) {
      const value = platform[key];
      if (typeof value === "string" && value.length > 0) {
        ids.add(value);
      }
    }
  }
  return ids;
}

export function collectUavEntityIds(snapshot: RuntimeSnapshot): Set<string> {
  const ids = new Set<string>();
  for (const platform of snapshot.platforms) {
    const fallbackId = entityIdFromRecord(platform as Record<string, unknown>) ?? "";
    if (!isUavEntity(platform as Record<string, unknown>, fallbackId)) {
      continue;
    }
    for (const key of ["agentId", "agent_id", "id", "entityId", "agentInstId", "runtime_agent_id"]) {
      const value = platform[key];
      if (typeof value === "string" && value.length > 0) {
        ids.add(value);
      }
    }
  }
  return ids;
}

export function isKnownFireSourceId(snapshot: RuntimeSnapshot, fireSourceId: string): boolean {
  const target = targetForFireSource(snapshot, fireSourceId);
  if (isFireSourceEntity(target, fireSourceId)) {
    return true;
  }
  return collectFireObservationEvents(snapshot).some((event) =>
    fireSourceIdFromObservationRecord(event) === fireSourceId,
  );
}

function commandAgentIdFromArtifact(artifact: Record<string, unknown>): string | undefined {
  const command = asRecord(artifact.command);
  const commands = Array.isArray(artifact.commands)
    ? artifact.commands.filter(
        (entry): entry is Record<string, unknown> =>
          Boolean(entry && typeof entry === "object" && !Array.isArray(entry)),
      )
    : [];
  for (const entry of [command, ...commands]) {
    const payload = asRecord(entry?.payload);
    const agentId = firstString(
      entry?.agent_id,
      entry?.agentId,
      payload?.agent_id,
      payload?.agentId,
    );
    if (agentId) {
      return agentId;
    }
  }
  return undefined;
}

function observationActorIdFromArtifact(artifact: Record<string, unknown>): string | undefined {
  return firstString(
    artifact.observedBy,
    artifact.observed_by,
    artifact.uavId,
    artifact.uav_id,
    artifact.agentId,
    artifact.agent_id,
    commandAgentIdFromArtifact(artifact),
  );
}

export function validateForestFireArtifactBinding(
  input: DomainArtifactValidationInput,
): DomainArtifactValidationResult | undefined {
  if (!isForestFireTask(input.task)) {
    return undefined;
  }

  const artifact = input.artifact;
  const fireSourceId = firstString(
    artifact.fireSourceId,
    artifact.fire_source_id,
    artifact.targetId,
  );
  if (!fireSourceId || !isKnownFireSourceId(input.snapshot, fireSourceId)) {
    return {
      valid: false,
      reason: `${input.type} artifact fireSourceId "${fireSourceId ?? ""}" is not a known fire source`,
    };
  }

  if (input.type === "fire_detection") {
    return {
      valid: true,
      dedupeKey: `${input.type}|${fireSourceId}`,
    };
  }

  const aircraftId = firstString(artifact.aircraftId, artifact.aircraft_id);
  if (["air_attack_plan", "resource_assignment"].includes(input.type)) {
    const aircraftIds = collectFirefightingAircraftIds(input.snapshot);
    if (!aircraftId || !aircraftIds.has(aircraftId)) {
      return {
        valid: false,
        reason: `${input.type} artifact for fireSourceId "${fireSourceId}": aircraftId "${aircraftId ?? ""}" is not an available firefighting aircraft`,
      };
    }
    return {
      valid: true,
      dedupeKey: `${input.type}|${fireSourceId}|${aircraftId}`,
    };
  }

  const observedBy = observationActorIdFromArtifact(artifact);
  if (input.type === "uav_observation_task") {
    const uavIds = collectUavEntityIds(input.snapshot);
    if (!observedBy || !uavIds.has(observedBy)) {
      return {
        valid: false,
        reason: `${input.type} artifact for fireSourceId "${fireSourceId}": observedBy "${observedBy ?? ""}" is not an available UAV`,
      };
    }
    return {
      valid: true,
      dedupeKey: `${input.type}|${fireSourceId}|${observedBy}`,
    };
  }

  if (input.type === "dispatch_order") {
    const aircraftIds = collectFirefightingAircraftIds(input.snapshot);
    if (aircraftId && aircraftIds.has(aircraftId)) {
      return {
        valid: true,
        dedupeKey: `${input.type}|${fireSourceId}|${aircraftId}`,
      };
    }

    const uavIds = collectUavEntityIds(input.snapshot);
    if (observedBy && uavIds.has(observedBy)) {
      return {
        valid: true,
        dedupeKey: `${input.type}|${fireSourceId}|${observedBy}|uav_observation`,
      };
    }

    return {
      valid: false,
      reason: `${input.type} artifact for fireSourceId "${fireSourceId}": no valid aircraftId or observedBy binding`,
    };
  }

  return {
    valid: true,
    dedupeKey: `${input.type}|${fireSourceId}`,
  };
}
