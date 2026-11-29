export function combineMetadataSources(simulation, instanceTree) {
  return [simulation, instanceTree].filter(Boolean);
}

const SNAPSHOT_ALIAS_KEYS = ['agentKey', 'instanceName', 'agentName'];

function snapshotAliasValues(value) {
  return SNAPSHOT_ALIAS_KEYS
    .map((key) => value?.[key])
    .filter((item) => item !== undefined && item !== null && String(item).trim())
    .map((item) => String(item).trim());
}

export function collectUniqueSnapshotAliases(objects) {
  const counts = new Map();
  for (const object of objects || []) {
    for (const alias of new Set(snapshotAliasValues(object))) {
      counts.set(alias, (counts.get(alias) || 0) + 1);
    }
  }
  return new Set([...counts].filter(([, count]) => count === 1).map(([alias]) => alias));
}

export function buildSnapshotMetadataIds(value, key, uniqueAliases = new Set()) {
  const primaryIds = [key, value?.agentId, value?.agentInstId, value?.sourceId, value?.hexId];
  const aliases = snapshotAliasValues(value).filter((alias) => uniqueAliases.has(alias));
  return [...new Set([...primaryIds, ...aliases]
    .filter((item) => item !== undefined && item !== null && String(item).trim())
    .map((item) => String(item).trim()))];
}
