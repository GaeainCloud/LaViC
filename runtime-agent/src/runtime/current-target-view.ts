const TERMINAL_STATES = [
  "terminal",
  "removed",
  "destroyed",
  "disabled",
  "invalid",
  "dead",
] as const;

const TERMINAL_EVENT_TYPES = new Set([
  "target_removed",
  "target_destroyed",
  "target_disabled",
]);

export interface CurrentTargetViewInput {
  targets?: unknown;
  tracks?: unknown;
  terminalTargets?: unknown;
  recentEvents?: unknown;
  currentTargets?: unknown;
}

/**
 * Canonical faction-visible target projection used by planning, reporting and UI.
 * Stable tracks remain current until an explicit remove/effect terminal record exists.
 */
export function projectCurrentTargets(input: CurrentTargetViewInput | undefined): Array<Record<string, unknown>> {
  if (!input) return [];
  // The faction projector owns current-target lifecycle. Once it publishes an
  // explicit view, lower-level target rows and retained events must not remove
  // records from that authoritative set a second time.
  if (Array.isArray(input.currentTargets)) {
    return mergeTargetRecords(recordArray(input.currentTargets))
      .filter((target) => !isTerminalTargetRecord(target))
      .filter(isCurrentTarget)
      .sort(compareCurrentTargets);
  }
  const candidates = [
    ...recordArray(input.targets),
    ...recordArray(input.tracks),
  ];
  const recentEvents = recordArray(input.recentEvents).map((event) => {
    const payload = event.payload;
    return payload && typeof payload === "object" && !Array.isArray(payload)
      ? { ...(payload as Record<string, unknown>), ...event }
      : event;
  });
  const terminalIds = new Set([
    ...recordArray(input.terminalTargets),
    ...recordArray(input.targets).filter(isTerminalTargetRecord),
    ...recordArray(input.tracks).filter(isTerminalTargetRecord),
    ...recentEvents.filter(isTerminalTargetRecord),
  ].flatMap(targetIdentifiers));

  return mergeTargetRecords(candidates)
    .filter((target) => !isTerminalTargetRecord(target))
    .filter((target) => !targetIdentifiers(target).some((id) => terminalIds.has(id)))
    .filter(isCurrentTarget)
    .sort(compareCurrentTargets);
}

export function targetIdentifiers(target: Record<string, unknown>): string[] {
  return uniqueStrings([
    target.targetId,
    target.target_id,
    target.canonicalTargetId,
    target.semanticId,
    target.entityId,
    target.entity_id,
    target.observedEntityId,
    target.fireSourceId,
  ].map(stringValue).filter((value): value is string => Boolean(value)));
}

export function currentTargetId(target: Record<string, unknown>): string | undefined {
  return firstString(
    target.targetId,
    target.target_id,
    target.canonicalTargetId,
    target.semanticId,
    target.entityId,
    target.entity_id,
    target.observedEntityId,
    target.fireSourceId,
  );
}

export function isTerminalTargetRecord(target: Record<string, unknown>): boolean {
  const eventType = String(target.type ?? target.eventType ?? target.eventTypeName ?? "")
    .trim()
    .toLowerCase();
  if (TERMINAL_EVENT_TYPES.has(eventType)) return true;
  return [
    target.discoveryStatus,
    target.engineStatus,
    target.effectState,
    target.effect,
    target.status,
    target.state,
  ].map((value) => String(value ?? "").trim().toLowerCase())
    .some((value) => TERMINAL_STATES.some((terminal) =>
      value === terminal || value.includes(terminal)
    ));
}

function isCurrentTarget(target: Record<string, unknown>): boolean {
  if (!currentTargetId(target)) return false;
  if (String(target.affiliation ?? "").trim().toLowerCase() !== "opposing") return false;
  const discoveryStatus = String(target.discoveryStatus ?? target.status ?? "").trim().toLowerCase();
  return String(target.identityStatus ?? "").trim().toLowerCase() === "resolved" ||
    target.confirmed === true ||
    discoveryStatus === "confirmed" ||
    discoveryStatus === "stable";
}

function mergeTargetRecords(rows: Array<Record<string, unknown>>): Array<Record<string, unknown>> {
  const groups: Array<{ ids: Set<string>; target: Record<string, unknown> }> = [];
  for (const row of rows) {
    const ids = new Set(targetIdentifiers(row));
    if (ids.size === 0) continue;
    const matches = groups.filter((group) => [...ids].some((id) => group.ids.has(id)));
    let target = { ...row };
    for (const match of matches) {
      for (const id of match.ids) ids.add(id);
      target = mergeTargetRecord(match.target, target);
      groups.splice(groups.indexOf(match), 1);
    }
    const targetId = currentTargetId(target);
    groups.push({
      ids,
      target: {
        ...target,
        ...(targetId ? { targetId } : {}),
        targetAliases: uniqueStrings([
          ...ids,
          ...stringArray(target.targetAliases),
        ]),
      },
    });
  }
  return groups.map((group) => group.target);
}

function mergeTargetRecord(
  existing: Record<string, unknown>,
  incoming: Record<string, unknown>,
): Record<string, unknown> {
  const incomingPreferred = targetRecordScore(incoming) >= targetRecordScore(existing);
  const merged = incomingPreferred
    ? { ...existing, ...incoming }
    : { ...incoming, ...existing };
  const targetId = firstString(existing.targetId, incoming.targetId, currentTargetId(merged));
  const canonicalTargetId = firstString(existing.canonicalTargetId, incoming.canonicalTargetId);
  return {
    ...merged,
    ...(targetId ? { targetId } : {}),
    ...(canonicalTargetId ? { canonicalTargetId } : {}),
  };
}

function targetRecordScore(target: Record<string, unknown>): number {
  return Number(target.identityStatus === "resolved") * 1_000_000_000 +
    Number(target.confirmed === true || ["stable", "confirmed"].includes(
      String(target.discoveryStatus ?? target.status ?? "").toLowerCase(),
    )) * 100_000_000 +
    Number(Boolean(target.targetId)) * 10_000_000 +
    (finiteNumber(target.lastUpdateTick ?? target.lastSeenTick ?? target.tickId ?? target.simTime) ?? 0);
}

function compareCurrentTargets(left: Record<string, unknown>, right: Record<string, unknown>): number {
  return (finiteNumber(right.lastUpdateTick ?? right.lastSeenTick) ?? 0) -
      (finiteNumber(left.lastUpdateTick ?? left.lastSeenTick) ?? 0) ||
    String(currentTargetId(left) ?? "").localeCompare(String(currentTargetId(right) ?? ""));
}

function recordArray(value: unknown): Array<Record<string, unknown>> {
  return Array.isArray(value)
    ? value.filter((entry): entry is Record<string, unknown> =>
      Boolean(entry && typeof entry === "object" && !Array.isArray(entry)))
    : [];
}

function firstString(...values: unknown[]): string | undefined {
  for (const value of values) {
    const text = stringValue(value);
    if (text) return text;
  }
  return undefined;
}

function stringValue(value: unknown): string | undefined {
  if (typeof value !== "string" && typeof value !== "number") return undefined;
  const text = String(value).trim();
  return text || undefined;
}

function stringArray(value: unknown): string[] {
  return Array.isArray(value)
    ? value.map(stringValue).filter((entry): entry is string => Boolean(entry))
    : [];
}

function uniqueStrings(values: string[]): string[] {
  return [...new Set(values.map((value) => value.trim()).filter(Boolean))];
}

function finiteNumber(value: unknown): number | undefined {
  const number = Number(value);
  return Number.isFinite(number) ? number : undefined;
}
