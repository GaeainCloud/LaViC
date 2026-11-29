const DEFAULT_ORIGIN_EPSILON = 1e-7
const warnedAgentIds = new Set()

const getRuntimeAgentId = (position) => String(
  position?.uildsrc ?? position?.agentId ?? position?.agentid ?? 'unknown'
)

export function normalizeRuntimePosition (position, options = {}) {
  const longitude = Number(position?.PARAM_longitude)
  const latitude = Number(position?.PARAM_latitude)
  const rawAltitude = Number(position?.PARAM_amsl)
  const altitude = Number.isFinite(rawAltitude) ? rawAltitude : 0
  const epsilon = Number.isFinite(options.originEpsilon)
    ? Math.abs(options.originEpsilon)
    : DEFAULT_ORIGIN_EPSILON

  if (!Number.isFinite(longitude) || !Number.isFinite(latitude)) {
    return {
      valid: false,
      reason: 'non-finite-coordinate',
      agentId: getRuntimeAgentId(position),
      longitude,
      latitude,
      altitude
    }
  }
  if (Math.abs(longitude) <= epsilon && Math.abs(latitude) <= epsilon) {
    return {
      valid: false,
      reason: 'unresolved-origin',
      agentId: getRuntimeAgentId(position),
      longitude,
      latitude,
      altitude
    }
  }
  return {
    valid: true,
    reason: null,
    agentId: getRuntimeAgentId(position),
    longitude,
    latitude,
    altitude,
    position: {
      ...position,
      PARAM_longitude: longitude,
      PARAM_latitude: latitude,
      PARAM_amsl: altitude
    }
  }
}

export function warnInvalidRuntimePositionOnce (position, result, warn = console.warn) {
  if (result?.valid !== false) return false
  const agentId = result.agentId || getRuntimeAgentId(position)
  if (warnedAgentIds.has(agentId)) return false
  warnedAgentIds.add(agentId)
  warn(`忽略实例 ${agentId} 的无效运行位置帧: ${result.reason}`)
  return true
}

export function resetRuntimePositionWarnings () {
  warnedAgentIds.clear()
}

export const isRuntimeEntityZeroHexFrame = (position) => {
  const hexIndex = position?.PARAM_pos_hexidx
  if (hexIndex === null || hexIndex === undefined) return false
  if (typeof hexIndex === 'bigint') return hexIndex === 0n
  if (typeof hexIndex === 'number') return Number.isFinite(hexIndex) && hexIndex === 0
  if (typeof hexIndex === 'string') return hexIndex.trim() === '0'
  if (typeof hexIndex?.isZero === 'function') return hexIndex.isZero()
  if (typeof hexIndex?.toString === 'function') return hexIndex.toString().trim() === '0'
  return false
}

export const classifyRuntimeEntityPositionFrame = (
  position,
  {
    authoritativeRemoved = false,
    wasResolved = false,
    incomingSequence = 0,
    lastSequence = 0
  } = {}
) => {
  const incoming = Number(incomingSequence) || 0
  const last = Number(lastSequence) || 0
  if (incoming > 0 && last > 0 && incoming < last) return 'stale'
  if (authoritativeRemoved) return 'blocked'
  if (isRuntimeEntityZeroHexFrame(position)) {
    // The legacy wire format encodes bClear as H3=0, but unresolved startup
    // placeholders also use H3=0. Once this runtime scope has observed a valid
    // position for the instance, a later ordered zero-H3 frame is authoritative
    // removal. A first-ever zero-H3 frame remains a harmless placeholder.
    if (wasResolved) return 'remove'
    return 'await-lifecycle'
  }
  return 'position'
}
