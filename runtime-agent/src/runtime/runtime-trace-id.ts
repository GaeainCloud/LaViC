const MAX_SEQUENCE = Number.MAX_SAFE_INTEGER;

let sequence = 0;

export function nextRuntimeTraceId(prefix: string, nowMs = Date.now()): string {
  sequence = sequence >= MAX_SEQUENCE ? 1 : sequence + 1;
  return `${prefix}:${nowMs}:${sequence.toString(36)}`;
}
