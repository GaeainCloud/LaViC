import type { ExecutorCatalogEntry } from "./executor-catalog.js";

const TARGET_RESOLVED_ACTIONS = new Set(["wtwpscul"]);

export function omitIncompleteTargetResolvedLocation(
  entry: Pick<ExecutorCatalogEntry, "engineAction" | "paramSchema"> | undefined,
  params: Record<string, unknown>,
): Record<string, unknown> {
  if (!entry || !isTargetResolvedAction(entry.engineAction)) return params;
  const targetId = stringValue(params.targetId ?? params.target_id);
  if (!targetId) return params;

  const key = locationParamKey(entry.paramSchema) ??
    Object.keys(params).find((candidate) => comparable(candidate) === "location");
  if (!key) return params;

  const next = { ...params };
  delete next[key];
  for (const candidate of Object.keys(next)) {
    if (comparable(candidate) === "location") delete next[candidate];
  }
  return next;
}

export function isEngineResolvedLocationRequirement(input: {
  entry: Pick<ExecutorCatalogEntry, "engineAction" | "paramSchema">;
  field: string;
  params: Record<string, unknown>;
}): boolean {
  if (!isTargetResolvedAction(input.entry.engineAction)) return false;
  if (!stringValue(input.params.targetId ?? input.params.target_id)) return false;
  return comparable(input.field) === "location";
}

export function isEngineResolvedTargetReference(input: {
  entry: Pick<ExecutorCatalogEntry, "engineAction">;
  field: string;
}): boolean {
  return isTargetResolvedAction(input.entry.engineAction) &&
    comparable(input.field) === "targetid";
}

export function isCompleteLavicLocation(value: unknown): boolean {
  if (!Array.isArray(value) || value.length !== 5) return false;
  const numbers = value.map(finiteNumber);
  if (numbers.some((entry) => entry === undefined)) return false;
  const [lon, lat] = numbers as number[];
  return lon >= -180 && lon <= 180 && lat >= -90 && lat <= 90 && !(lon === 0 && lat === 0);
}

export function isTargetResolvedAction(action: unknown): boolean {
  return TARGET_RESOLVED_ACTIONS.has(comparable(String(action ?? "")));
}

function locationParamKey(schema: Record<string, unknown>): string | undefined {
  const properties = objectRecord(schema.properties);
  return Object.entries(properties).find(([, value]) =>
    isLavicLocationProperty(objectRecord(value))
  )?.[0];
}

function isLavicLocationProperty(property: Record<string, unknown>): boolean {
  const lavicType = comparable(String(
    property.lavicType ?? property["x-lavic-type"] ?? property.valueType ?? "",
  ));
  return lavicType === "location" || (
    property.type === "array" && comparable(String(property.title ?? "")) === "location"
  );
}

function finiteNumber(value: unknown): number | undefined {
  const parsed = typeof value === "number" ? value : Number(value);
  return Number.isFinite(parsed) ? parsed : undefined;
}

function stringValue(value: unknown): string | undefined {
  return typeof value === "string" && value.trim().length > 0 ? value.trim() : undefined;
}

function objectRecord(value: unknown): Record<string, unknown> {
  return value && typeof value === "object" && !Array.isArray(value)
    ? value as Record<string, unknown>
    : {};
}

function comparable(value: string): string {
  return value.replace(/[^a-zA-Z0-9]/g, "").toLowerCase();
}
