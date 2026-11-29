const normalizeId = value => String(value ?? '').trim();

const hasUsableLocation = value => {
  if (!Array.isArray(value) || value.length < 3) return false;

  const longitude = Number(value[0]);
  const latitude = Number(value[1]);
  const height = Number(value[2]);

  return Number.isFinite(longitude)
    && Number.isFinite(latitude)
    && Number.isFinite(height)
    && longitude >= -180
    && longitude <= 180
    && latitude >= -90
    && latitude <= 90
    && !(longitude === 0 && latitude === 0);
};

const normalizeLocation = value => {
  if (!hasUsableLocation(value)) return null;

  return [
    String(value[0]),
    String(value[1]),
    String(value[2]),
    String(value[3] ?? 0),
    String(value[4] ?? 0)
  ];
};

const runtimePositionToLocation = position => normalizeLocation([
  position?.PARAM_longitude,
  position?.PARAM_latitude,
  position?.PARAM_altitude ?? position?.PARAM_height ?? position?.PARAM_amsl ?? 0,
  position?.PARAM_ref ?? 0,
  position?.PARAM_sim_timestamp ?? 0
]);

const findRuntimeLocation = (runtimePositions, targetId) => {
  const normalizedTargetId = normalizeId(targetId);
  if (!normalizedTargetId) return null;

  const positions = Array.isArray(runtimePositions)
    ? runtimePositions
    : runtimePositions ? [runtimePositions] : [];

  const targetPosition = positions.find(position => {
    const positionId = position?.uildsrc ?? position?.agentId;
    return normalizeId(positionId) === normalizedTargetId;
  });

  return runtimePositionToLocation(targetPosition);
};

const defaultValue = vardef => Array.isArray(vardef?.varDefault)
  ? vardef.varDefault
  : [];

const serializeDefault = vardef => {
  const values = defaultValue(vardef);
  if (vardef?.varType === 'Location') return normalizeLocation(values);
  if (vardef?.varType === 'Number' || vardef?.varType === 'Integer') {
    return values.length > 0 ? Number(values[0]) : undefined;
  }
  return values.length > 0 ? values[0] : undefined;
};

const collectActionParams = (action, visibleParams) => {
  const params = { ...(visibleParams || {}) };
  const vardefs = Array.isArray(action?.vardefs) ? action.vardefs : [];

  for (const vardef of vardefs) {
    const keyword = vardef?.varKeyword;
    if (!keyword || Object.prototype.hasOwnProperty.call(params, keyword)) continue;

    const value = serializeDefault(vardef);
    if (value !== undefined && value !== null) params[keyword] = value;
  }

  return { params, vardefs };
};

const completeTargetLocationActionParams = ({ action, visibleParams, runtimePositions }) => {
  const { params, vardefs } = collectActionParams(action, visibleParams);
  const targetVardef = vardefs.find(vardef => vardef?.varKeyword === 'targetId');
  const locationVardef = vardefs.find(vardef => vardef?.varType === 'Location');
  const longitudeVardef = vardefs.find(vardef => vardef?.varKeyword === 'longitude');
  const latitudeVardef = vardefs.find(vardef => vardef?.varKeyword === 'latitude');
  const altitudeVardef = vardefs.find(vardef => vardef?.varKeyword === 'altitude');
  const referenceVardef = vardefs.find(vardef => vardef?.varKeyword === 'reference');
  const targetId = normalizeId(targetVardef ? params[targetVardef.varKeyword] : '');
  const hasTargetId = Boolean(targetId && targetId !== '0');

  if (targetVardef) params[targetVardef.varKeyword] = targetId;

  if (locationVardef) {
    const keyword = locationVardef.varKeyword;
    const liveTargetLocation = hasTargetId ? findRuntimeLocation(runtimePositions, targetId) : null;
    const requestedLocation = normalizeLocation(params[keyword]);
    const completedLocation = hasTargetId ? liveTargetLocation : requestedLocation;

    if (!completedLocation) {
      throw new Error(hasTargetId
        ? `未获取到目标 ${targetId} 的有效实时位置，请等待位置数据后重试`
        : '主动压制动作缺少目标ID或有效指定位置');
    }
    params[keyword] = completedLocation;
  } else if (longitudeVardef && latitudeVardef && altitudeVardef) {
    const liveTargetLocation = hasTargetId ? findRuntimeLocation(runtimePositions, targetId) : null;
    const requestedLocation = normalizeLocation([
      params[longitudeVardef.varKeyword],
      params[latitudeVardef.varKeyword],
      params[altitudeVardef.varKeyword],
      referenceVardef ? params[referenceVardef.varKeyword] : 1,
      0
    ]);
    const completedLocation = hasTargetId ? liveTargetLocation : requestedLocation;

    if (!completedLocation) {
      throw new Error(hasTargetId
        ? `未获取到目标 ${targetId} 的有效实时位置，请等待位置数据后重试`
        : '主动压制动作缺少目标ID或有效指定位置');
    }

    params[longitudeVardef.varKeyword] = Number(completedLocation[0]);
    params[latitudeVardef.varKeyword] = Number(completedLocation[1]);
    params[altitudeVardef.varKeyword] = Number(completedLocation[2]);
    if (referenceVardef) {
      params[referenceVardef.varKeyword] = Number(completedLocation[3]);
    }
  }

  return params;
};

/**
 * Completes the legacy launch-action payload without relying on hidden engine defaults.
 * Visible form values win, except that a selected target's live position is preferred
 * over a stale/default Location value.
 */
const completeLaunchActionParams = ({ action, visibleParams, runtimePositions }) => {
  const { params, vardefs } = collectActionParams(action, visibleParams);

  const targetVardef = vardefs.find(vardef => vardef?.varKeyword === 'targetId');
  const locationVardef = vardefs.find(vardef => vardef?.varType === 'Location');
  const launchWpkVardef = vardefs.find(vardef => vardef?.varKeyword === 'LaunchWpk');
  const targetId = normalizeId(targetVardef ? params[targetVardef.varKeyword] : '');

  if (targetVardef) params[targetVardef.varKeyword] = targetId;

  if (locationVardef) {
    const keyword = locationVardef.varKeyword;
    const liveTargetLocation = findRuntimeLocation(runtimePositions, targetId);
    const requestedLocation = normalizeLocation(params[keyword]);
    const completedLocation = liveTargetLocation || requestedLocation;

    if (!completedLocation) {
      throw new Error(targetId
        ? `未获取到目标 ${targetId} 的有效实时位置，请等待位置数据后重试`
        : '发射动作缺少有效目标位置，请选择目标点后重试');
    }
    params[keyword] = completedLocation;
  }

  if (launchWpkVardef) {
    const keyword = launchWpkVardef.varKeyword;
    const launchWpk = normalizeId(params[keyword]);
    if (!launchWpk) {
      throw new Error('发射动作缺少有效发射路径');
    }
    params[keyword] = launchWpk;
  }

  return params;
};

export {
  completeLaunchActionParams,
  completeTargetLocationActionParams,
  findRuntimeLocation,
  hasUsableLocation,
  normalizeLocation,
  runtimePositionToLocation
};
