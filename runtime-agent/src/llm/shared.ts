

export function extractNumberByLabels(
  text: string,
  labels: string[],
  fallback: number,
): number {
  for (const label of labels) {
    const match = text.match(
      new RegExp(`${label}\\s*[:=： ]\\s*(-?\\d+(?:\\.\\d+)?)`, "i"),
    );
    if (match) {
      const parsed = Number(match[1]);
      if (Number.isFinite(parsed)) {
        return parsed;
      }
    }
  }
  return fallback;
}

export function toStringArray(value: unknown): string[] {
  return Array.isArray(value)
    ? value.filter((entry): entry is string => typeof entry === "string" && entry.length > 0)
    : [];
}

export function firstNonEmptyStringArray(...values: unknown[]): string[] {
  for (const value of values) {
    const normalized = toStringArray(value);
    if (normalized.length > 0) {
      return normalized;
    }
  }
  return [];
}

export function recordNumber(
  record: Record<string, unknown>,
  key: string,
): number | undefined {
  const value = record[key];
  if (typeof value === "number" && Number.isFinite(value)) {
    return value;
  }
  if (typeof value === "string") {
    const parsed = Number(value);
    return Number.isFinite(parsed) ? parsed : undefined;
  }
  return undefined;
}

function numberValue(value: unknown): number | undefined {
  const parsed = Number(value);
  return Number.isFinite(parsed) ? parsed : undefined;
}

export function truncateText(value: string, maxLength = 160): string {
  if (value.length <= maxLength) {
    return value;
  }
  return `${value.slice(0, maxLength - 1)}…`;
}

export function summarizeLocation(
  value: unknown,
): Record<string, unknown> | undefined {
  if (typeof value === "string") {
    const parts = value
      .split(",")
      .map((item) => Number(item.trim()))
      .filter((item) => Number.isFinite(item));
    if (parts.length >= 2) {
      const [lon, lat, hgt] = parts;
      const summary: Record<string, unknown> = {
        lon,
        lat,
      };
      if (typeof hgt === "number" && Number.isFinite(hgt)) {
        summary.hgt = hgt;
      }
      return summary;
    }
  }
  if (Array.isArray(value) && value.length >= 2) {
    const [lon, lat, hgt] = value;
    const lonValue = numberValue(lon);
    const latValue = numberValue(lat);
    const hgtValue = numberValue(hgt);
    const summary: Record<string, unknown> = {};
    if (lonValue !== undefined) {
      summary.lon = lonValue;
    }
    if (latValue !== undefined) {
      summary.lat = latValue;
    }
    if (hgtValue !== undefined) {
      summary.hgt = hgtValue;
    }
    return Object.keys(summary).length > 0 ? summary : undefined;
  }
  if (!value || typeof value !== "object") {
    return undefined;
  }
  const location = value as Record<string, unknown>;
  const summary: Record<string, unknown> = {};
  for (const key of ["lon", "lat", "lng", "hgt", "alt", "height"]) {
    const entry = location[key];
    if (
      typeof entry === "string" ||
      (typeof entry === "number" && Number.isFinite(entry))
    ) {
      summary[key] = entry;
    }
  }
  return Object.keys(summary).length > 0 ? summary : undefined;
}

export function summarizeParams(
  value: unknown,
): Record<string, unknown> | undefined {
  if (!value || typeof value !== "object") {
    return undefined;
  }
  const params = value as Record<string, unknown>;
  const summary: Record<string, unknown> = {};
  for (const key of [
    "heading",
    "height",
    "speed",
    "targetId",
    "LaunchWpk",
    "route",
    "routeId",
  ]) {
    const entry = params[key];
    if (
      typeof entry === "string" ||
      (typeof entry === "number" && Number.isFinite(entry)) ||
      typeof entry === "boolean"
    ) {
      summary[key] = entry;
    }
  }
  if (Array.isArray(params.params)) {
    const waypoints = params.params
      .map((entry) => summarizeLocation(entry))
      .filter((entry): entry is Record<string, unknown> => Boolean(entry))
      .slice(0, 3);
    if (waypoints.length > 0) {
      summary.params = waypoints;
    }
  }
  const location = summarizeLocation(params.Location ?? params.location);
  if (location) {
    summary.Location = location;
  }
  if (Object.keys(summary).length > 0) {
    return summary;
  }

  const entries = Object.entries(params).slice(0, 4);
  if (entries.length === 0) {
    return undefined;
  }

  return Object.fromEntries(
    entries.map(([key, entry]) => [
      key,
      typeof entry === "string" ? truncateText(entry, 80) : entry,
    ]),
  );
}

export function normalizeLaunchLocation(value: unknown): Record<string, number> | undefined {
  if (typeof value === "string") {
    const [lon, lat, hgt] = value.split(",").map((entry) => Number(entry.trim()));
    if (Number.isFinite(lon) && Number.isFinite(lat)) {
      return { lon, lat, hgt: Number.isFinite(hgt) ? hgt : 0 };
    }
  }
  if (Array.isArray(value)) {
    const [lon, lat, hgt] = value.map((entry) => Number(entry));
    if (Number.isFinite(lon) && Number.isFinite(lat)) {
      return { lon, lat, hgt: Number.isFinite(hgt) ? hgt : 0 };
    }
  }
  if (!value || typeof value !== "object") return undefined;
  const record = value as Record<string, unknown>;
  const lon = firstFiniteNumber(record.lon, record.lng, record.longitude);
  const lat = firstFiniteNumber(record.lat, record.latitude);
  const hgt = firstFiniteNumber(record.hgt, record.alt, record.height) ?? 0;
  if (lon === undefined || lat === undefined) return undefined;
  return { lon, lat, hgt };
}

export function firstFiniteNumber(...values: unknown[]): number | undefined {
  for (const value of values) {
    const parsed = Number(value);
    if (Number.isFinite(parsed)) return parsed;
  }
  return undefined;
}

export function stableId(parts: Array<string | number>): string {
  return createHash("sha1")
    .update(parts.map((part) => String(part)).join("\u0000"))
    .digest("base64url")
    .slice(0, 32);
}

export function asRecord(value: unknown): Record<string, unknown> | undefined {
  return value && typeof value === "object" && !Array.isArray(value)
    ? value as Record<string, unknown>
    : undefined;
}

export function firstString(...values: unknown[]): string | undefined {
  for (const value of values) {
    if (typeof value === "string" && value.length > 0) {
      return value;
    }
  }
  return undefined;
}

export function firstNumber(...values: unknown[]): number | undefined {
  for (const value of values) {
    const parsed = Number(value);
    if (Number.isFinite(parsed)) {
      return parsed;
    }
  }
  return undefined;
}

export function normalizeExecutionStatus(status: unknown): string {
  return String(status ?? "").toLowerCase();
}

export function isCompletedExecutionStatus(status: unknown): boolean {
  return ["accepted", "applied", "success", "succeeded"].includes(
    normalizeExecutionStatus(status),
  );
}

export function isFailedExecutionStatus(status: unknown): boolean {
  return ["failed", "rejected", "unsupported", "error"].includes(
    normalizeExecutionStatus(status),
  );
}
import { createHash } from "node:crypto";
