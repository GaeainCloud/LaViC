const normalizeId = (value) => String(value ?? '').trim();

export function isParallelRuntimeDomainUsage(usage) {
  return Number(usage) === 1;
}

export function getRuntimeDomainModsig(domain) {
  return normalizeId(
    domain?.PARAM_wave_modsig_id
      ?? domain?.PARAMWaveModsigId
      ?? domain?.modsig
  );
}

export function isDetectionRuntimeDomain(domain) {
  return Number(domain?.PARAM_wave_usage ?? domain?.usageType) === 8;
}

export function isEchoRuntimeDomainFromSensingSignatures(domain, sensingSignatures) {
  if (Number(domain?.PARAM_wave_usage ?? domain?.usageType) !== 1) return false;
  if (!sensingSignatures || typeof sensingSignatures.has !== 'function') return false;
  const modsig = getRuntimeDomainModsig(domain);
  return Boolean(modsig && sensingSignatures.has(modsig));
}

export function getAttachedRuntimeParentId(position) {
  if (Number(position?.PARAM_attached) !== 1) return '';
  const parentId = normalizeId(position?.PARAM_attached_agentid);
  if (!parentId || parentId === '0' || parentId === 'null' || parentId === 'undefined') return '';
  return parentId;
}

export function collectAttachedRuntimeDescendants(childrenByParent, parentId) {
  const rootId = normalizeId(parentId);
  const descendants = [];
  if (!rootId || !childrenByParent || typeof childrenByParent.get !== 'function') {
    return descendants;
  }

  const visited = new Set([rootId]);
  const pending = [rootId];
  while (pending.length > 0) {
    const currentParentId = pending.shift();
    const children = childrenByParent.get(currentParentId);
    if (!children || typeof children[Symbol.iterator] !== 'function') continue;
    for (const childValue of children) {
      const childId = normalizeId(childValue);
      if (!childId || visited.has(childId)) continue;
      visited.add(childId);
      descendants.push(childId);
      pending.push(childId);
    }
  }
  return descendants;
}

export function isRuntimeDomainOwnedByAgent(domain, agentId) {
  const normalizedAgentId = normalizeId(agentId);
  if (!normalizedAgentId || !domain) return false;
  return [domain.uildsrc, domain.mSensorid]
    .some(value => normalizeId(value) === normalizedAgentId);
}

export function getRuntimeRelationAgentIds(relation) {
  if (!relation) return [];
  return [
    relation?.src_agent?.agentid ?? relation?.src_agent?.agentId ?? relation?.srcAgent,
    relation?.dst_agent?.agentid ?? relation?.dst_agent?.agentId ?? relation?.dstAgent,
  ].map(normalizeId).filter(Boolean);
}

export function isRuntimeRelationAttachedToAgent(relation, agentId) {
  const normalizedAgentId = normalizeId(agentId);
  if (!normalizedAgentId) return false;
  return getRuntimeRelationAgentIds(relation).includes(normalizedAgentId);
}
