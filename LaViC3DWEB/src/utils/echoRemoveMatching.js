const ECHO_DOMAIN_USAGE_NAME = 'ECHOSENSE';
const DOMAIN_SENSOR_SUFFIX = '_3D_Sensor';
const ECHO_RELATION_USAGE = 1;
const RELATION_REFRESH_REMOVE = 2;

export function classifyEchoRelationLifecycle (message) {
  const isEchoRelation = Number(message?.usage) === ECHO_RELATION_USAGE;
  const isRemove = Number(message?.refershtype) === RELATION_REFRESH_REMOVE;
  return {
    isEchoRelation,
    isRemove,
    // A relationship REMOVE only means one sensor stopped perceiving this
    // echo media. The media can still be alive and perceived by other sensors,
    // so its polygon must be closed by an empty polygon frame or authoritative
    // owner removal instead of by this per-observer relationship event.
    shouldRemoveEchoDomain: false,
    shouldUpdateRelation: !isRemove,
  };
}

export function normalizeRelationId (value) {
  if (value === undefined || value === null) return '';
  return String(value).trim();
}

export function getRelationAgentId (agent) {
  return normalizeRelationId(agent?.agentid ?? agent?.agentId ?? agent?.id);
}

export function getRelationSensingMediaId (agent) {
  return normalizeRelationId(
    agent?.sensingmediaid
      ?? agent?.sensingMediaId
      ?? agent?.sensingMediaID
      ?? agent?.mSensingmediaid
      ?? agent?.m_sensingmediaid
      ?? agent?.smd_ulid
      ?? agent?.smdUlid
  );
}

export function addRelationId (targetSet, value) {
  const id = normalizeRelationId(value);
  if (id) targetSet.add(id);
}

export function collectEchoRelationIds (message) {
  const srcAgent = message?.src_agent;
  const dstAgent = message?.dst_agent;
  const agentIds = new Set();
  const mediaIds = new Set();

  addRelationId(agentIds, getRelationAgentId(srcAgent));
  addRelationId(agentIds, getRelationAgentId(dstAgent));
  addRelationId(mediaIds, getRelationSensingMediaId(srcAgent));
  addRelationId(mediaIds, getRelationSensingMediaId(dstAgent));
  addRelationId(mediaIds, message?.sensingmediaid);
  addRelationId(mediaIds, message?.sensingMediaId);
  addRelationId(mediaIds, message?.smd_ulid);
  addRelationId(mediaIds, message?.smdUlid);

  return { agentIds, mediaIds };
}

export function parseEchoDomainBaseId (baseId, usageName = ECHO_DOMAIN_USAGE_NAME) {
  if (!baseId || !usageName) return null;
  let normalized = String(baseId);
  if (normalized.endsWith(DOMAIN_SENSOR_SUFFIX)) {
    normalized = normalized.slice(0, -DOMAIN_SENSOR_SUFFIX.length);
  }
  if (!normalized.endsWith(usageName)) return null;
  const pair = normalized.slice(0, -usageName.length);
  const separatorIndex = pair.indexOf('_');
  if (separatorIndex <= 0 || separatorIndex >= pair.length - 1) return null;
  return {
    srcId: pair.slice(0, separatorIndex),
    dstId: pair.slice(separatorIndex + 1),
    baseId: normalized,
  };
}

export function isEchoDomainMatchedByRelation (baseId, message) {
  return explainEchoDomainRelationMatch(baseId, message).matched;
}

export function collectMatchingEchoDomainBaseIds (baseIds, message) {
  const matches = new Set();
  if (!baseIds || typeof baseIds[Symbol.iterator] !== 'function') return matches;
  for (const value of baseIds) {
    const key = normalizeRelationId(value);
    if (!key || !isEchoDomainMatchedByRelation(key, message)) continue;
    matches.add(key.endsWith(DOMAIN_SENSOR_SUFFIX)
      ? key.slice(0, -DOMAIN_SENSOR_SUFFIX.length)
      : key);
  }
  return matches;
}

export function explainEchoDomainRelationMatch (baseId, message) {
  if (!baseId) {
    return {
      key: '',
      normalizedBaseId: '',
      parsed: null,
      matched: false,
      matchedByCandidate: false,
      matchedByExpandedCandidate: false,
      matchedBySrcMedia: false,
      reason: 'empty_key',
      srcAgentId: getRelationAgentId(message?.src_agent),
      dstAgentId: getRelationAgentId(message?.dst_agent),
      agentIds: [],
      mediaIds: [],
      candidateBaseIds: [],
    };
  }

  let normalized = String(baseId);
  if (normalized.endsWith(DOMAIN_SENSOR_SUFFIX)) {
    normalized = normalized.slice(0, -DOMAIN_SENSOR_SUFFIX.length);
  }

  const candidates = buildEchoBaseIdCandidates(message);
  const parsed = parseEchoDomainBaseId(normalized);
  const srcAgentId = getRelationAgentId(message?.src_agent);
  const dstAgentId = getRelationAgentId(message?.dst_agent);
  const { agentIds, mediaIds } = collectEchoRelationIds(message);
  const matchedByCandidate = candidates.has(normalized);
  const matchedByExpandedCandidate = isExpandedEchoBaseIdCandidate(normalized, candidates);
  const matchedBySrcMedia = Boolean(parsed && srcAgentId && mediaIds.size > 0 && parsed.srcId === srcAgentId && mediaIds.has(parsed.dstId));
  let reason = 'not_matched';

  if (!parsed) {
    reason = 'not_echo_domain_key';
  } else if (!srcAgentId) {
    reason = 'missing_src_agent_id';
  } else if (mediaIds.size === 0) {
    reason = 'missing_media_id';
  } else if (matchedByCandidate) {
    reason = 'exact_candidate';
  } else if (matchedByExpandedCandidate) {
    reason = 'expanded_candidate';
  } else if (matchedBySrcMedia) {
    reason = 'src_agent_media_match';
  } else if (parsed.srcId !== srcAgentId) {
    reason = 'src_agent_mismatch';
  } else {
    reason = 'media_mismatch';
  }

  return {
    key: String(baseId),
    normalizedBaseId: normalized,
    parsed,
    matched: matchedByCandidate || matchedByExpandedCandidate || matchedBySrcMedia,
    matchedByCandidate,
    matchedByExpandedCandidate,
    matchedBySrcMedia,
    reason,
    srcAgentId,
    dstAgentId,
    agentIds: Array.from(agentIds),
    mediaIds: Array.from(mediaIds),
    candidateBaseIds: Array.from(candidates),
  };
}

export function isExpandedEchoBaseIdCandidate (baseId, candidates, usageName = ECHO_DOMAIN_USAGE_NAME) {
  if (!baseId || !usageName || !candidates || candidates.size === 0) return false;
  const normalized = String(baseId).endsWith(DOMAIN_SENSOR_SUFFIX)
    ? String(baseId).slice(0, -DOMAIN_SENSOR_SUFFIX.length)
    : String(baseId);
  if (!normalized.endsWith(usageName)) return false;
  for (const candidate of candidates) {
    if (!candidate || !String(candidate).endsWith(usageName)) continue;
    const candidatePrefix = String(candidate).slice(0, -usageName.length);
    if (normalized.startsWith(`${candidatePrefix}_`) && normalized.endsWith(usageName)) {
      return true;
    }
  }
  return false;
}

export function addEchoBaseIdCandidate (baseIds, leftId, rightId) {
  const srcId = normalizeRelationId(leftId);
  const dstId = normalizeRelationId(rightId);
  if (!srcId || !dstId) return;
  baseIds.add(`${srcId}_${dstId}${ECHO_DOMAIN_USAGE_NAME}`);
}

export function buildEchoBaseIdCandidates (message) {
  const srcAgentId = getRelationAgentId(message?.src_agent);
  const { mediaIds } = collectEchoRelationIds(message);
  const baseIds = new Set();

  mediaIds.forEach((mediaId) => {
    addEchoBaseIdCandidate(baseIds, srcAgentId, mediaId);
  });

  return baseIds;
}
