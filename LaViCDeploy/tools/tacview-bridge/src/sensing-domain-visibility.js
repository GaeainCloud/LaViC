export function buildSensingDomainControlFields(metadata = {}, includeInitialVisibility = false) {
  const fields = [];
  const append = (name, value) => {
    const text = String(value ?? '').trim();
    if (text) fields.push(`${name}=${text}`);
  };

  append('LaViCDomainKey', metadata.key);
  append('LaViCDomainOwnerAgentId', metadata.ownerAgentId);
  append('LaViCDomainOwnerName', metadata.ownerName);
  append('LaViCDomainSensorId', metadata.sensorId);
  append('LaViCDomainLabel', metadata.label);
  if (includeInitialVisibility) fields.push('Visible=0');

  return fields;
}

export function shouldIncludeInitialDomainVisibility(initializedKeys, key, force = false) {
  return force === true || !initializedKeys?.has(key);
}

export function selectSensingDomainOwnerId(candidates = [], hasLivePosition, hasMetadata) {
  const ids = [...new Set(candidates
    .map((value) => String(value ?? '').trim())
    .filter(Boolean))];
  const liveMatch = typeof hasLivePosition === 'function'
    ? ids.find((id) => hasLivePosition(id))
    : '';
  if (liveMatch) return liveMatch;

  const metadataMatch = typeof hasMetadata === 'function'
    ? ids.find((id) => hasMetadata(id))
    : '';
  return metadataMatch || ids[0] || '';
}

export function shouldEmitSensingDomainProperties(previousSignature, nextSignature, force = false) {
  return force === true || !previousSignature || previousSignature !== nextSignature;
}

export function shouldRefreshSensingDomainProperties(previousEmittedAt, now, refreshMs) {
  const emittedAt = Number(previousEmittedAt);
  const currentTime = Number(now);
  const interval = Number(refreshMs);
  if (!Number.isFinite(emittedAt) || emittedAt <= 0) return true;
  if (!Number.isFinite(currentTime) || !Number.isFinite(interval) || interval <= 0) return false;
  return currentTime - emittedAt >= interval;
}

export function claimSensingDomainPropertyRefresh(refreshNeeded, budget) {
  if (!refreshNeeded) return false;
  if (!budget || !Number.isFinite(Number(budget.remaining))) return true;
  if (Number(budget.remaining) <= 0) return false;
  budget.remaining = Number(budget.remaining) - 1;
  return true;
}

export function buildSensingDomainUpdateFields(motion = {}, staticFields = [], includeStatic = false) {
  const fields = [
    String(motion.id ?? '').trim(),
    `T=${String(motion.transform ?? '').trim()}`,
    `RadarAzimuth=${String(motion.azimuth ?? '').trim()}`
  ];
  if (includeStatic) fields.push(...staticFields);
  return fields;
}

export function buildSensingDomainPositionMap(positions = []) {
  const positionById = new Map();
  const primaryIds = new Set(positions
    .map((position) => String(position?.key ?? '').trim())
    .filter(Boolean));

  for (const position of positions) {
    const aliases = [position?.sourceId, position?.hexId]
      .map((value) => String(value ?? '').trim())
      .filter(Boolean);
    for (const id of aliases) {
      if (primaryIds.has(id)) continue;
      positionById.set(id, position);
    }
  }

  for (const position of positions) {
    const key = String(position?.key ?? '').trim();
    if (key) positionById.set(key, position);
  }
  return positionById;
}

export function addSensingDomainOwnerAliases(positionById, positions = [], getOwnerId) {
  if (!(positionById instanceof Map) || typeof getOwnerId !== 'function') return positionById;
  const source = [...positions];
  const primaryIds = new Set(source
    .map((position) => String(position?.key ?? '').trim())
    .filter(Boolean));

  for (const position of source) {
    const ownerId = String(getOwnerId(position) ?? '').trim();
    if (!ownerId || primaryIds.has(ownerId)) continue;
    positionById.set(ownerId, position);
  }
  return positionById;
}

export function findSensingDomainOwnerPosition(positionById, candidates = []) {
  if (!(positionById instanceof Map)) return null;
  for (const candidate of candidates) {
    const id = String(candidate ?? '').trim();
    if (id && positionById.has(id)) return positionById.get(id);
  }
  return null;
}

export function buildSensingDomainVisualIdentity(record = {}) {
  const text = (value) => String(value ?? '').trim();
  const sourceId = text(record.position?.sourceId);
  const usage = text(record.position?.usageType ?? record.info?.usageType);
  const stableSensorId = text(
    record.info?.sensorId ||
    record.info?.sensingMediaId ||
    record.position?.sensingMediaId ||
    record.info?.fieldId
  );

  if (sourceId) {
    return ['domain', sourceId, stableSensorId !== sourceId ? stableSensorId : '', usage]
      .filter(Boolean)
      .join(':');
  }

  const stableId = stableSensorId || text(record.key);
  const lon = Number(record.info?.lon ?? record.position?.lon);
  const lat = Number(record.info?.lat ?? record.position?.lat);
  const range = Number(record.info?.radius ?? record.position?.radius);
  const fallbackGeometry = [
    Number.isFinite(lon) ? lon.toFixed(4) : '',
    Number.isFinite(lat) ? lat.toFixed(4) : '',
    Number.isFinite(range) ? range.toFixed(0) : ''
  ].filter(Boolean).join(':');

  return ['domain', stableId, usage, stableId ? '' : fallbackGeometry]
    .filter(Boolean)
    .join(':');
}
