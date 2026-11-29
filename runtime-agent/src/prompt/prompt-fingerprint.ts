import { createHash } from "node:crypto";

export function toDeterministicValue(value: unknown): unknown {
  if (value === undefined) {
    return null;
  }
  if (value === null || typeof value !== "object") {
    return value;
  }
  if (Array.isArray(value)) {
    return value.map((entry) => toDeterministicValue(entry));
  }
  if (value instanceof Date) {
    return value.toISOString();
  }

  const record = value as Record<string, unknown>;
  const normalized: Record<string, unknown> = {};
  for (const key of Object.keys(record).sort()) {
    const entry = record[key];
    if (entry !== undefined) {
      normalized[key] = toDeterministicValue(entry);
    }
  }
  return normalized;
}

export function deterministicStringify(value: unknown, space?: number): string {
  return JSON.stringify(toDeterministicValue(value), null, space);
}

export function promptFingerprint(value: unknown): string {
  return createHash("sha256")
    .update(deterministicStringify(value))
    .digest("hex");
}
