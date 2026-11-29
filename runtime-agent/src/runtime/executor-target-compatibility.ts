import type { ExecutorCatalogEntry } from "./executor-catalog.js";
import { geographicDistanceMeters, isUsableGeographicCoordinate } from "./geospatial.js";

export type ExecutorMissionRole =
  | "anti_radiation"
  | "autonomous_strike"
  | "precision_strike"
  | "hardened_target"
  | "unknown";

export type ExecutorTargetCompatibility = {
  compatible: boolean;
  score: number;
  executorRole: ExecutorMissionRole;
  reason: string;
};

/**
 * Derive a reusable mission role from live catalog metadata. Exact instance
 * IDs and scenario record signatures deliberately do not participate.
 */
export function executorMissionRole(entry: ExecutorCatalogEntry): ExecutorMissionRole {
  const signature = executorSemanticSignature(entry);
  if (/(?:anti[\W_]*radiation|反辐射)/i.test(signature)) return "anti_radiation";
  if (/(?:hardened[\W_]*target|penetrat|bunker|加固|钻地)/i.test(signature)) return "hardened_target";
  if (/(?:precision[\W_]*bomb|laser[\W_]*guided|精确|激光制导)/i.test(signature)) return "precision_strike";
  if (/(?:autonomous[\W_]*attack|loiter|自主攻击|巡飞)/i.test(signature)) return "autonomous_strike";
  return "unknown";
}

export function executorTargetCompatibility(
  targetRole: string | undefined,
  entry: ExecutorCatalogEntry,
): ExecutorTargetCompatibility {
  const normalizedTargetRole = normalize(targetRole || "unknown");
  const executorRole = executorMissionRole(entry);
  const score = compatibilityScore(normalizedTargetRole, executorRole);
  const compatible = score >= 0;
  return {
    compatible,
    score,
    executorRole,
    reason: compatible
      ? `${executorRole} supports ${normalizedTargetRole || "unknown"} with priority ${score}`
      : `${executorRole} is incompatible with ${normalizedTargetRole || "unknown"}`,
  };
}

export function executorDisplayLabel(entry: ExecutorCatalogEntry): string {
  return firstString(
    entry.instanceSelector.instanceLabel,
    entry.agentNameI18n,
    entry.agentName,
    entry.name,
    entry.description,
    entry.agentType,
  ) ?? entry.executorId;
}

export function executorDistanceToTarget(
  entry: ExecutorCatalogEntry,
  targetId: string | undefined,
  worldStateSummary?: Record<string, unknown>,
): number | undefined {
  if (!targetId || !worldStateSummary) return undefined;
  const target = [...records(worldStateSummary.targets), ...records(worldStateSummary.tracks)]
    .find((row) => [row.targetId, row.canonicalTargetId, row.semanticId, row.id]
      .some((value) => String(value ?? "") === targetId));
  const instanceId = firstString(
    entry.instanceSelector.instanceId,
    entry.instanceSelector.engineAgentId,
    entry.agentInstanceId,
    entry.agentId,
  );
  const platform = records(worldStateSummary.platforms)
    .find((row) => [row.agentId, row.id, row.agentInstanceId, row.instanceId]
      .some((value) => String(value ?? "") === instanceId));
  const targetPoint = geographicPoint(target?.location ?? target?.position ?? target);
  const platformPoint = geographicPoint(platform?.position ?? platform?.location ?? platform);
  return targetPoint && platformPoint
    ? geographicDistanceMeters(platformPoint, targetPoint)
    : undefined;
}

function compatibilityScore(targetRole: string, executorRole: ExecutorMissionRole): number {
  switch (targetRole) {
    case "fire_control_radar":
      return roleScore(executorRole, {
        anti_radiation: 100,
        precision_strike: 70,
        autonomous_strike: 60,
        hardened_target: 35,
        unknown: 30,
      });
    case "engagement_control":
      return roleScore(executorRole, {
        anti_radiation: 95,
        precision_strike: 90,
        autonomous_strike: 75,
        hardened_target: 60,
        unknown: 30,
      });
    case "long_range_launcher":
    case "short_range_air_defense":
      return roleScore(executorRole, {
        autonomous_strike: 95,
        precision_strike: 90,
        hardened_target: 65,
        anti_radiation: 25,
        unknown: 30,
      });
    case "airfield_fixed_target":
      return roleScore(executorRole, {
        hardened_target: 100,
        precision_strike: 95,
        autonomous_strike: 70,
        anti_radiation: -1,
        unknown: 30,
      });
    case "air_defense_support":
      return roleScore(executorRole, {
        precision_strike: 95,
        autonomous_strike: 85,
        hardened_target: 75,
        anti_radiation: 20,
        unknown: 30,
      });
    default:
      return executorRole === "unknown" ? 40 : 50;
  }
}

function roleScore(
  role: ExecutorMissionRole,
  scores: Record<ExecutorMissionRole, number>,
): number {
  return scores[role];
}

function executorSemanticSignature(entry: ExecutorCatalogEntry): string {
  return [
    entry.agentType,
    entry.agentName,
    entry.agentNameI18n,
    entry.name,
    entry.description,
    entry.instanceSelector.instanceLabel,
    entry.contract?.name,
    entry.contract?.agentType,
    entry.contract?.dynKeyword,
    ...records(entry.contract?.effects).flatMap((effect) => Object.values(effect)),
  ].map((value) => String(value ?? "")).join(" ");
}

function geographicPoint(value: unknown): { lon: number; lat: number } | undefined {
  if (!value || typeof value !== "object" || Array.isArray(value)) return undefined;
  const row = value as Record<string, unknown>;
  const lon = Number(row.lon ?? row.longitude ?? row.lng);
  const lat = Number(row.lat ?? row.latitude);
  return isUsableGeographicCoordinate(lon, lat) ? { lon, lat } : undefined;
}

function records(value: unknown): Array<Record<string, unknown>> {
  return Array.isArray(value)
    ? value.filter((entry): entry is Record<string, unknown> => Boolean(entry && typeof entry === "object" && !Array.isArray(entry)))
    : [];
}

function firstString(...values: unknown[]): string | undefined {
  return values.map((value) => typeof value === "string" ? value.trim() : "").find(Boolean);
}

function normalize(value: string): string {
  return value.trim().toLowerCase().replace(/[\s-]+/g, "_");
}
