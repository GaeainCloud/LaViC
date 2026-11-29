const AUTHORITATIVE_TYPES = new Set(['target_destroyed', 'platform_removed']);
const REMOVED_RUNTIME_STATUSES = new Set(['removed', 'recycled', 'unrunning', 'not running', 'stopped']);

export function collectRuntimeStateRemovals(agents) {
  if (!Array.isArray(agents)) return [];
  return agents
    .filter(agent => REMOVED_RUNTIME_STATUSES.has(String(agent?.status ?? '').trim().toLowerCase()))
    .map(agent => String(agent?.agentId ?? '').trim())
    .filter(agentId => agentId && agentId !== '0');
}

export function matchesRuntimeAgentRenderId(value, agentId) {
  const normalizedValue = String(value ?? '').trim();
  const normalizedId = String(agentId ?? '').trim();
  if (!normalizedValue || !normalizedId) return false;
  return normalizedValue === normalizedId ||
    normalizedValue.startsWith(`${normalizedId}dialogPosition`) ||
    normalizedValue.startsWith(`${normalizedId}line`) ||
    normalizedValue === `${normalizedId}rangeCircle` ||
    normalizedValue === `${normalizedId}_prediction` ||
    normalizedValue === `${normalizedId}_modelX` ||
    normalizedValue === `${normalizedId}_modelY` ||
    normalizedValue === `${normalizedId}_modelZ` ||
    normalizedValue === `${normalizedId}__runtimePrimitiveTracker`;
}

const normalizeAgentIdSet = (values) => {
  if (!values || typeof values[Symbol.iterator] !== 'function') return null;
  return new Set([...values].map(value => String(value ?? '').trim()).filter(Boolean));
};

export function collectAuthoritativeLifecycleRemovals(
  events,
  seenEventIds = new Set(),
  { activeAgentIds } = {},
) {
  if (!Array.isArray(events)) return [];
  const activeIds = normalizeAgentIdSet(activeAgentIds);
  const removals = [];
  for (const event of events) {
    const eventId = String(event?.eventId ?? '').trim();
    const targetAgentId = String(event?.targetAgentId ?? '').trim();
    const sourceAgentId = String(event?.sourceAgentId ?? '').trim();
    const type = String(event?.type ?? '').trim().toLowerCase();
    const authority = String(event?.authority ?? '').trim().toLowerCase();
    const reason = String(event?.reason ?? event?.description ?? '').trim().toLowerCase();
    if (!eventId || !targetAgentId || seenEventIds.has(eventId)) continue;
    if (!AUTHORITATIVE_TYPES.has(type)) continue;
    if (event?.authoritativeLifecycle !== true || authority !== 'gaeactor_lifecycle') continue;
    seenEventIds.add(eventId);
    removals.push({ eventId, targetAgentId, type, role: 'lifecycle_subject' });

    // A target-side OODA destruction identifies the impacting weapon as the
    // lifecycle source. Recycle that rendered weapon only when the same
    // authoritative runtime snapshot confirms it is no longer active. This
    // closes the hit transaction without guessing from model names or IDs and
    // without treating an ordinary firing platform as consumed.
    if (
      type === 'target_destroyed' &&
      reason === 'weapon_impact' &&
      sourceAgentId &&
      sourceAgentId !== '0' &&
      sourceAgentId !== targetAgentId &&
      activeIds &&
      !activeIds.has(sourceAgentId)
    ) {
      removals.push({
        eventId: `${eventId}:consumed-source`,
        causalEventId: eventId,
        targetAgentId: sourceAgentId,
        type: 'platform_removed',
        role: 'consumed_source',
      });
    }
  }
  return removals;
}

export function reconcileRuntimeLifecycleTombstones(removedAgentIds, removeAgent) {
  if (!removedAgentIds || typeof removedAgentIds[Symbol.iterator] !== 'function' || typeof removeAgent !== 'function') {
    return 0;
  }
  let reconciled = 0;
  for (const agentId of removedAgentIds) {
    const normalizedId = String(agentId ?? '').trim();
    if (!normalizedId) continue;
    removeAgent(normalizedId);
    reconciled += 1;
  }
  return reconciled;
}
