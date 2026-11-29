<template>
  <div>
  </div>
</template>

<script setup>
import { ref, onMounted, watch, toRefs, onBeforeUnmount } from 'vue';
import { closeWebsocket } from '../assets/js/socket'
// import DataBuffer from '/public/js/dataBuffer'; // 导入数据缓冲池模块
import { useStore } from 'vuex';
import Worker from '../assets/js/workers/agentPositionWorker.js?worker';
import positionWorker from '../assets/js/workers/handleAgentPosWorker.js?worker';
import deepCopy from '/public/js/deepCopy.js';//深拷贝
// import { rdp } from '/public/js/rdp/rdp.js'; // 
import simplify from 'simplify-js'; // 导入EDPimport { Category20 } from '@antv/g2/lib/palette/category20';
// import { message } from 'ant-design-vue';
// import { line } from 'd3';
import { useRoute } from 'vue-router';
import { getAgentByAgentId, getAllCamp } from '../utils/cesium';
import {
  classifyEchoRelationLifecycle,
} from '../utils/echoRemoveMatching';
import { resolveDomainVisualStyle } from '../utils/domainVisualPolicy';
import {
  collectAttachedRuntimeDescendants,
  getAttachedRuntimeParentId,
  getRuntimeDomainModsig,
  getRuntimeRelationAgentIds,
  isDetectionRuntimeDomain,
  isEchoRuntimeDomainFromSensingSignatures,
  isParallelRuntimeDomainUsage,
  isRuntimeDomainOwnedByAgent,
  isRuntimeRelationAttachedToAgent,
} from '../utils/runtimeArtifactOwnership';
import { createKeyedSingleFlight } from '../utils/keyedSingleFlight';
import {
  classifyRuntimeEntityPositionFrame,
  normalizeRuntimePosition,
} from '../utils/runtimePositionGuard';
import { createRuntimeWorkerTaskQueue } from '../utils/runtimeWorkerTaskQueue';
import { createRuntimeLifecyclePoller } from '../utils/runtimeLifecyclePoller';
import {
  createRuntimeLifecycleScope,
  parseRuntimeLifecycleScope,
} from '../utils/runtimeLifecycleScope';
import {
  collectAuthoritativeLifecycleRemovals,
  collectRuntimeStateRemovals,
  matchesRuntimeAgentRenderId,
  reconcileRuntimeLifecycleTombstones,
} from '../utils/runtimeLifecycleEvents';
import { getAgentRuntimeState } from '../utils/agentModule.js';
import {
  allowAgentModelCreation,
  blockAgentModelCreation,
  clearAllFllowDialogs,
  createAgent,
  createPrimitiveLine,
  createSimpleInstanceLabel,
  getLabelStats,
  removeRuntimeAgentScenePrimitives,
  resetAgentModelCreationState,
  updateRuntimeInstanceLabel,
  toTerrainRelativePosition,
  getIconOverlayPosition,
  getLabelOverlayPosition,
  liftLinePositionsAboveTerrain,
} from '../assets/js/cesiumCreateAgent.js'
// import { sw } from 'element-plus/es/locale';
const store = useStore(); // 获取 Vuex store 实例
const route = useRoute();
// const emits = defineEmits([]);
//获得父组件waypointsData传递的值
let props = defineProps({
  socketUrl: String,
  runtimeRecordSig: String,
});
const { socketUrl, runtimeRecordSig } = toRefs(props);
let posMapData = new Map();
let agentPosition = ref([]);
let relationPosition = ref([]);
//感知域信息数据
let domainPolyPosition = ref([]);
//自定义信息数据
let customInfoData = ref([]);
let relationMap = new Map();
let commonDataMap = store.getters.getCommVerList;
//感知域位置信息数据
let domainMapData = new Map();
let domainDirtyKeys = new Set();
const DOMAIN_UPDATE_MAX_PER_FRAME = 80;
const DOMAIN_RENDER_MIN_INTERVAL = 100;
const UPDATE_TIMESTAMP_MAX_AGE = 120000;
const DOMAIN_USAGE_NAME_MAP = {
  9: 'EXPLOSION',
  8: 'DETECTION',
  3: 'SUPRESSOR',
  1: 'ECHOSENSE',
  7: 'SHOCKWAVE',
  254: '__COMM___',
  255: '_INFRARED',
};
const DOMAIN_SENSOR_SUFFIX = '_3D_Sensor';
const domainRenderTimestamps = new Map();
//感知域信息存储下标map
let domainInfo = new Map();
//自定义信息存储下标map
let customInfo = new Map();
let commonDataFERMap = store.getters.getCommFERList;
let commVerList = new Map();
let commFERList = new Map();
// let $wayPointViewer = ref(store.getters.getMapViewer)
let worker;
const MAX_WORKERS = 5;
let workers = [];
let workerQueue = new Set();
let lastWorkerTaskDropLogAt = 0;
const runtimeDiagnostics = {
  socketFrames: 0,
  positionFrames: 0,
  renderedFrames: 0,
  lastSocketFrameAt: 0,
  lastPositionFrameAt: 0,
  lastRenderedFrameAt: 0,
  workerDrops: { position: 0, control: 0, state: 0 },
};
const workerTaskQueue = createRuntimeWorkerTaskQueue({
  onDrop: ({ queue, reason, dropped }) => {
    runtimeDiagnostics.workerDrops = { ...dropped };
    const now = Date.now();
    if (now - lastWorkerTaskDropLogAt < 5000) return;
    lastWorkerTaskDropLogAt = now;
    console.warn('[runtime-worker-backpressure] 丢弃或合并待处理消息', { queue, reason, dropped });
  },
});
const runtimeDiagnosticsProvider = () => ({
  ...runtimeDiagnostics,
  workerDrops: { ...runtimeDiagnostics.workerDrops },
  workerQueue: workerTaskQueue.snapshot(),
  observedAt: Date.now(),
});
if (typeof window !== 'undefined') {
  window.__LAVIC_RUNTIME_DIAGNOSTICS__ = runtimeDiagnosticsProvider;
}
let activeWorkerTasks = new Map();
let fallbackSocketSequence = 0;
const latestDomainSequence = new Map();
const latestAgentSequence = new Map();
const runtimeSensingSignaturesByAgent = new Map();
const retiredRuntimeSensingSignatures = new Set();
const resolvedRuntimeAgentIds = new Set();
// These stores are used by the immediate socketUrl watcher during setup.
// Keep them initialized before that watcher can call resetRuntimeAsyncState().
const pendingRuntimeInstanceRequests = new Map();
const runtimeModelCreation = createKeyedSingleFlight();
const latestRuntimePositionRevision = new Map();
let runtimePositionRevision = 0;
const warnedInvalidRuntimePositions = new Set();
let primitiveModel = store.getters.getPrimitiveModel;
let allInstance = store.getters.getInitInstance;
let updateTimestamps = new Map();
let predictTrajMap = new Map();
let eventTriggerMap = new Map();
let userCheckCampSig = ref(null)
let lastFERKey = ref()
let lastMapKey = ref()
let lastPackindex = ref()
let _rajectoryDate
let sharedBuffer; // 添加SharedArrayBuffer
let _dataTypeView; // 未使用，加下划线前缀
let _dataLengthView; // 未使用，加下划线前缀
const HEADER_SIZE = 12; // 与worker中保持一致
let linePrimitive = store.getters.getLinePrimitiveColl;//线段集合

const MOTION_MIN_TRANSITION_MS = 180;
const MOTION_MAX_TRANSITION_MS = 2500;
const MOTION_DEFAULT_TRANSITION_MS = 500;
const MOTION_INTERVAL_SMOOTHING = 0.65;
const MOTION_DURATION_FACTOR = 1.35;
const MOTION_EXTRAPOLATE_FACTOR = 0.45;
const MOTION_MAX_EXTRAPOLATE_MS = 900;
const MOTION_MAX_REASONABLE_SPEED_MPS = 5000;
const LINE_DEPTH_DISABLE_DISTANCE = Number.POSITIVE_INFINITY;
const motionStates = new Map();
const attachedChildStates = new Map();
const attachedTrailCleanedIds = new Set();
const attachedParentByChild = new Map();
const attachedChildrenByParent = new Map();
const suppressedAttachedChildIds = new Set();
let motionAnimationFrame = null;

const resetRuntimeAsyncState = () => {
  workerTaskQueue.clear();
  activeWorkerTasks.clear();
  runtimeModelCreation.clear();
  pendingRuntimeInstanceRequests.clear();
  latestRuntimePositionRevision.clear();
  runtimePositionRevision = 0;
  warnedInvalidRuntimePositions.clear();
  resolvedRuntimeAgentIds.clear();
  attachedParentByChild.clear();
  attachedChildrenByParent.clear();
  suppressedAttachedChildIds.clear();
};

const clampMotionDuration = (duration) => {
  if (!Number.isFinite(duration) || duration <= 0) {
    return MOTION_DEFAULT_TRANSITION_MS;
  }
  return Math.max(MOTION_MIN_TRANSITION_MS, Math.min(MOTION_MAX_TRANSITION_MS, duration));
};

const getMotionNow = () => (
  typeof performance !== 'undefined' && typeof performance.now === 'function'
    ? performance.now()
    : Date.now()
);

const normalizeAngleDelta = (delta) => {
  let value = delta;
  while (value > 180) value -= 360;
  while (value < -180) value += 360;
  return value;
};

const lerpNumber = (start, end, alpha) => start + (end - start) * alpha;

const lerpAngleDeg = (start, end, alpha) => (
  start + normalizeAngleDelta(end - start) * alpha
);

const normalizeAngleDeg = (value) => {
  let angle = value;
  while (angle > 180) angle -= 360;
  while (angle < -180) angle += 360;
  return angle;
};

const createMotionSnapshot = (posItem) => ({
  lon: Number(posItem.PARAM_longitude) || 0,
  lat: Number(posItem.PARAM_latitude) || 0,
  alt: Number(posItem.PARAM_amsl) || 0,
  yaw: Number(posItem.PARAM_yaw) || 0,
  pitch: Number(posItem.PARAM_pitch) || 0,
  roll: Number(posItem.PARAM_roll) || 0
});

const isZeroImpactPosition = (posItem) => {
  if (!posItem) return false;
  const hasLon = posItem.PARAM_longitude !== undefined && posItem.PARAM_longitude !== null;
  const hasLat = posItem.PARAM_latitude !== undefined && posItem.PARAM_latitude !== null;
  const hasAlt = posItem.PARAM_amsl !== undefined && posItem.PARAM_amsl !== null;
  if (!hasLon || !hasLat || !hasAlt) return false;

  const lon = Number(posItem.PARAM_longitude);
  const lat = Number(posItem.PARAM_latitude);
  const alt = Number(posItem.PARAM_amsl);
  return Number.isFinite(lon)
    && Number.isFinite(lat)
    && Number.isFinite(alt)
    && Math.abs(lon) < 1e-9
    && Math.abs(lat) < 1e-9
    && Math.abs(alt) < 1e-9;
};

const motionSnapshotToCartesian = (snapshot) => Cesium.Cartesian3.fromDegrees(
  snapshot.lon,
  snapshot.lat,
  snapshot.alt
);

const buildModelAlignedHpr = (snapshot) => {
  // Runtime aircraft glb axes are corrected by baseHpr below. After that correction,
  // Cesium's pitch channel visually rolls the model, while the roll channel pitches it.
  return new Cesium.HeadingPitchRoll(
    Cesium.Math.toRadians(snapshot.yaw),
    Cesium.Math.toRadians(-snapshot.roll),
    Cesium.Math.toRadians(snapshot.pitch)
  );
};

const buildMotionModelMatrix = (position, snapshot) => {
  const dynamicHpr = buildModelAlignedHpr(snapshot);

  const baseHpr = new Cesium.HeadingPitchRoll(
    Cesium.Math.toRadians(180),
    Cesium.Math.toRadians(90),
    0
  );

  const dynamicRot = Cesium.Matrix3.fromHeadingPitchRoll(dynamicHpr);
  const baseRot = Cesium.Matrix3.fromHeadingPitchRoll(baseHpr);
  const combinedRot = Cesium.Matrix3.multiply(dynamicRot, baseRot, new Cesium.Matrix3());
  const fixedFrame = Cesium.Transforms.eastNorthUpToFixedFrame(position);
  const rotationTranslation = Cesium.Matrix4.fromRotationTranslation(combinedRot);
  return Cesium.Matrix4.multiply(fixedFrame, rotationTranslation, new Cesium.Matrix4());
};

const setRuntimeLabelPosition = (agentId, position) => {
  if (!position) return;
  const iconPosition = getIconOverlayPosition(position);
  const labelPosition = getLabelOverlayPosition(position);
  const dialogEntity = primitiveModel.get(agentId + 'dialogPosition');
  const entityLabel = primitiveModel.get(agentId + 'dialogPosition_canvasLabel');
  const entityLabelIcon = primitiveModel.get(agentId + 'dialogPosition_icon');
  const entityInsNumber = primitiveModel.get(agentId + 'dialogPosition_insNum');

  if (dialogEntity) dialogEntity.position = labelPosition;
  if (entityLabel) entityLabel.position = labelPosition;
  if (entityLabelIcon) entityLabelIcon.position = iconPosition;
  if (entityInsNumber) entityInsNumber.position = labelPosition;
};

const applyMotionSnapshot = (agentId, snapshot) => {
  const entity = primitiveModel.get(agentId);
  const position = motionSnapshotToCartesian(snapshot);
  if (entity) {
    entity.modelMatrix = buildMotionModelMatrix(toTerrainRelativePosition(position, 2), snapshot);
    syncAttachedChildrenForParent(agentId);
  }
  setRuntimeLabelPosition(agentId, position);
  return position;
};

const interpolateMotionSnapshot = (from, target, alpha) => ({
  lon: lerpNumber(from.lon, target.lon, alpha),
  lat: lerpNumber(from.lat, target.lat, alpha),
  alt: lerpNumber(from.alt, target.alt, alpha),
  yaw: lerpAngleDeg(from.yaw, target.yaw, alpha),
  pitch: lerpAngleDeg(from.pitch, target.pitch, alpha),
  roll: lerpAngleDeg(from.roll, target.roll, alpha)
});

const getMotionDistanceMeters = (from, target) => {
  try {
    return Cesium.Cartesian3.distance(
      motionSnapshotToCartesian(from),
      motionSnapshotToCartesian(target)
    );
  } catch {
    return 0;
  }
};

const buildMotionVelocity = (from, target, durationMs, previousVelocity) => {
  if (!from || !target || !Number.isFinite(durationMs) || durationMs <= 0) {
    return previousVelocity || null;
  }

  const seconds = durationMs / 1000;
  const distance = getMotionDistanceMeters(from, target);
  if (!Number.isFinite(distance) || distance / seconds > MOTION_MAX_REASONABLE_SPEED_MPS) {
    return null;
  }

  const currentVelocity = {
    lon: (target.lon - from.lon) / durationMs,
    lat: (target.lat - from.lat) / durationMs,
    alt: (target.alt - from.alt) / durationMs,
    yaw: normalizeAngleDelta(target.yaw - from.yaw) / durationMs,
    pitch: normalizeAngleDelta(target.pitch - from.pitch) / durationMs,
    roll: normalizeAngleDelta(target.roll - from.roll) / durationMs
  };

  if (!previousVelocity) return currentVelocity;

  const keep = 0.55;
  const fresh = 1 - keep;
  return {
    lon: previousVelocity.lon * keep + currentVelocity.lon * fresh,
    lat: previousVelocity.lat * keep + currentVelocity.lat * fresh,
    alt: previousVelocity.alt * keep + currentVelocity.alt * fresh,
    yaw: previousVelocity.yaw * keep + currentVelocity.yaw * fresh,
    pitch: previousVelocity.pitch * keep + currentVelocity.pitch * fresh,
    roll: previousVelocity.roll * keep + currentVelocity.roll * fresh
  };
};

const extrapolateMotionSnapshot = (target, velocity, elapsedMs) => ({
  lon: target.lon + velocity.lon * elapsedMs,
  lat: target.lat + velocity.lat * elapsedMs,
  alt: target.alt + velocity.alt * elapsedMs,
  yaw: normalizeAngleDeg(target.yaw + velocity.yaw * elapsedMs),
  pitch: normalizeAngleDeg(target.pitch + velocity.pitch * elapsedMs),
  roll: normalizeAngleDeg(target.roll + velocity.roll * elapsedMs)
});

const getMotionSnapshotAt = (state, now) => {
  if (!state) return null;
  const alpha = Math.min(1, Math.max(0, (now - state.startAt) / state.duration));
  if (alpha < 1) {
    return interpolateMotionSnapshot(state.from, state.target, alpha);
  }

  const transitionEndAt = state.startAt + state.duration;
  if (!state.velocity || now <= transitionEndAt) {
    return state.target;
  }

  const extrapolateMs = Math.max(0, Math.min(now, state.extrapolateUntil) - transitionEndAt);
  if (extrapolateMs <= 0) return state.target;
  return extrapolateMotionSnapshot(state.target, state.velocity, extrapolateMs);
};

const requestMotionSceneRender = () => {
  try {
    window.$viewer?.scene?.requestRender?.();
  } catch {
    // ignore render requests while the viewer is being torn down
  }
};

const runMotionAnimation = () => {
  motionAnimationFrame = null;
  if (motionStates.size === 0) return;

  const now = getMotionNow();
  let hasActiveMotion = false;

  motionStates.forEach((state, agentId) => {
    const display = getMotionSnapshotAt(state, now) || state.target;
    state.display = display;
    applyMotionSnapshot(agentId, display);

    if (now < state.extrapolateUntil) {
      hasActiveMotion = true;
    }
  });

  requestMotionSceneRender();

  if (hasActiveMotion) {
    motionAnimationFrame = requestAnimationFrame(runMotionAnimation);
  }
};

const scheduleMotionAnimation = () => {
  if (motionAnimationFrame !== null || typeof requestAnimationFrame !== 'function') return;
  motionAnimationFrame = requestAnimationFrame(runMotionAnimation);
};

const getMotionDisplayPosition = (agentId) => {
  const state = motionStates.get(agentId);
  if (!state?.display) return null;
  return motionSnapshotToCartesian(state.display);
};

const setRuntimeOverlayVisible = (target, show) => {
  if (!target) return;
  target.show = show;
  if (target.billboard) target.billboard.show = show;
  if (target.label) target.label.show = show;
  if (target.point) target.point.show = show;
};

const setRuntimeAgentVisualVisible = (agentId, show) => {
  const model = primitiveModel.get(agentId);
  if (model) {
    model.show = show;
  }

  const labelDisplayInfo = store.getters.getLabelDisplayMap?.get(agentId);
  const iconVisible = show && (labelDisplayInfo?.isShowIcon ?? store.getters.getshowMJBIcon !== '0');
  const textVisible = show && (labelDisplayInfo?.textVisible ?? false);
  setRuntimeOverlayVisible(primitiveModel.get(agentId + 'dialogPosition'), show);
  setRuntimeOverlayVisible(primitiveModel.get(agentId + 'dialogPosition_icon'), iconVisible);
  setRuntimeOverlayVisible(primitiveModel.get(agentId + 'dialogPosition_canvasLabel'), textVisible);
  setRuntimeOverlayVisible(primitiveModel.get(agentId + 'dialogPosition_insNum'), show);
  setRuntimeOverlayVisible(primitiveModel.get(agentId + 'dialogPosition_deleteIcon'), false);
};

const stopAgentMotionSmoothing = (agentId) => {
  motionStates.delete(agentId);
  if (motionStates.size === 0 && motionAnimationFrame !== null && typeof cancelAnimationFrame === 'function') {
    cancelAnimationFrame(motionAnimationFrame);
    motionAnimationFrame = null;
  }
};

const isDetachedAgentPosition = (posItem) => Number(posItem?.PARAM_attached) === 0;

const isChildRuntimeInstance = (instanceDetails, agentId) => {
  const parentPath = instanceDetails?.asmParentPath;
  return Boolean(parentPath && agentId && parentPath !== agentId);
};

const getAttachedParentId = (posItem, instanceDetails) => {
  const attachedParentId = String(posItem?.PARAM_attached_agentid ?? '').trim();
  if (attachedParentId && attachedParentId !== '0' && attachedParentId !== 'null' && attachedParentId !== 'undefined') {
    return attachedParentId;
  }
  const parentPath = String(instanceDetails?.asmParentPath ?? '').trim();
  if (!parentPath || parentPath === String(posItem?.uildsrc ?? '')) return '';
  return parentPath.split('/').filter(Boolean)[0] || '';
};

const getModelMatrixPosition = (model) => {
  if (!model?.modelMatrix) return null;
  return Cesium.Matrix4.getTranslation(model.modelMatrix, new Cesium.Cartesian3());
};

const ensureAttachedChildState = (agentId, parentId) => {
  const existingState = attachedChildStates.get(agentId);
  if (existingState?.parentId === parentId) {
    return existingState;
  }

  const parentModel = primitiveModel.get(parentId);
  if (!parentModel?.modelMatrix) return null;

  const state = {
    parentId
  };
  attachedChildStates.set(agentId, state);
  return state;
};

const syncAttachedChildToParent = (agentId, parentId) => {
  if (!agentId || !parentId) return false;
  const childModel = primitiveModel.get(agentId);
  const parentModel = primitiveModel.get(parentId);
  if (!childModel || !parentModel?.modelMatrix) return false;
  const state = ensureAttachedChildState(agentId, parentId);
  if (!state) return false;

  childModel.show = true;
  childModel.modelMatrix = Cesium.Matrix4.clone(parentModel.modelMatrix, new Cesium.Matrix4());
  const childPosition = getModelMatrixPosition(childModel);
  if (childPosition) {
    setRuntimeLabelPosition(agentId, childPosition);
  }
  return true;
};

const syncAttachedChildrenForParent = (parentId) => {
  attachedChildStates.forEach((state, agentId) => {
    if (state.parentId === parentId) {
      syncAttachedChildToParent(agentId, parentId);
    }
  });
};

const isAttachedChildPosition = (posItem) => {
  if (route.query.startType === 'review') return false;
  const agentId = String(posItem?.uildsrc ?? '');
  if (!agentId || isDetachedAgentPosition(posItem)) return false;
  const instanceDetails = store.getters.getInitInstance?.get?.(agentId);
  return isChildRuntimeInstance(instanceDetails, agentId);
};

const queueMotionSnapshot = (posItem) => {
  const agentId = posItem.uildsrc;
  const target = createMotionSnapshot(posItem);
  if (posItem.isCrashed === true || isZeroImpactPosition(posItem)) {
    motionStates.delete(agentId);
    applyMotionSnapshot(agentId, target);
    return;
  }
  const now = getMotionNow();
  const previous = motionStates.get(agentId);
  const sampleInterval = previous?.lastSampleAt ? now - previous.lastSampleAt : MOTION_DEFAULT_TRANSITION_MS;
  const smoothedSampleInterval = previous?.smoothedSampleInterval
    ? previous.smoothedSampleInterval * MOTION_INTERVAL_SMOOTHING + sampleInterval * (1 - MOTION_INTERVAL_SMOOTHING)
    : sampleInterval;
  const from = previous ? (getMotionSnapshotAt(previous, now) || previous.display || previous.target) : target;
  const duration = clampMotionDuration(smoothedSampleInterval * MOTION_DURATION_FACTOR);
  const velocity = previous
    ? buildMotionVelocity(previous.target, target, sampleInterval, previous.velocity)
    : null;
  const extrapolateDuration = velocity
    ? Math.min(MOTION_MAX_EXTRAPOLATE_MS, Math.max(0, smoothedSampleInterval * MOTION_EXTRAPOLATE_FACTOR))
    : 0;

  motionStates.set(agentId, {
    from,
    target,
    display: from,
    startAt: now,
    duration,
    lastSampleAt: now,
    smoothedSampleInterval,
    velocity,
    extrapolateUntil: now + duration + extrapolateDuration
  });

  if (!previous) {
    applyMotionSnapshot(agentId, target);
    const state = motionStates.get(agentId);
    if (state) {
      state.display = target;
    }
  } else {
    scheduleMotionAnimation();
  }
};

const stopMotionSmoothing = () => {
  if (motionAnimationFrame !== null && typeof cancelAnimationFrame === 'function') {
    cancelAnimationFrame(motionAnimationFrame);
  }
  motionAnimationFrame = null;
  motionStates.clear();
  attachedChildStates.clear();
  attachedTrailCleanedIds.clear();
};

const getDomainUsageName = (waveUsage) => DOMAIN_USAGE_NAME_MAP[Number(waveUsage)];

const buildDomainPrimitiveBaseId = (domainData) => {
  if (!domainData) return '';
  const usageName = getDomainUsageName(domainData.PARAM_wave_usage);
  if (!usageName) return '';
  if (domainData.uildsrc === undefined || domainData.uilddst === undefined) return '';
  return `${domainData.uildsrc}_${domainData.uilddst}${usageName}`;
};

const buildDomainMapKey = (domainData) => {
  return buildDomainPrimitiveBaseId(domainData) || String(domainData?.uildsrc ?? '');
};

const buildDomainInfoKey = (domainData) => {
  const sensorId = domainData?.mSensorid ?? domainData?.uildsrc;
  const mediaId = domainData?.mSensingmediaid ?? domainData?.PARAM_source_sensingmediaid ?? domainData?.uilddst;
  if (!sensorId) return '';
  return mediaId ? `${sensorId}_${mediaId}` : String(sensorId);
};

const purgeDomainCacheByBaseId = (baseId) => {
  if (!baseId) return;
  for (const [mapKey, value] of domainMapData.entries()) {
    const valueBaseId = buildDomainPrimitiveBaseId(value);
    if (valueBaseId === baseId) {
      domainMapData.delete(mapKey);
      domainDirtyKeys.delete(mapKey);
    }
  }
  domainRenderTimestamps.delete(baseId);
};

const purgeSupersededDomainRuntimeInstances = (domainData, currentBaseId) => {
  const sourceId = String(domainData?.uildsrc ?? '');
  const usage = Number(domainData?.PARAM_wave_usage);
  const fieldId = String(domainData?.PARAM_wave_field_media_id ?? '');
  if (!sourceId || !Number.isFinite(usage) || !fieldId) return;
  // One target field may expose several echo media at the same time, one per
  // reflected sensing signature. They are parallel instances, not stale
  // replacements for one another.
  if (isParallelRuntimeDomainUsage(usage)) return;

  const staleBaseIds = new Set();
  for (const value of domainMapData.values()) {
    const baseId = buildDomainPrimitiveBaseId(value);
    if (!baseId || baseId === currentBaseId) continue;
    if (String(value?.uildsrc ?? '') !== sourceId) continue;
    if (Number(value?.PARAM_wave_usage) !== usage) continue;
    if (String(value?.PARAM_wave_field_media_id ?? '') !== fieldId) continue;
    staleBaseIds.add(baseId);
  }

  for (const baseId of staleBaseIds) {
    purgeDomainCacheByBaseId(baseId);
    removePrimitiveImmediately(baseId);
    removePrimitiveImmediately(baseId + DOMAIN_SENSOR_SUFFIX);
  }

  // HMR/component remounts can discard domainMapData while Cesium primitives
  // from the previous runtime remain in the shared Vuex map. Suppressor fields
  // are single-instance per Agent field, so remove an untagged legacy primitive
  // (or a tagged primitive for the same field) when its runtime media ID differs.
  const usageName = getDomainUsageName(usage);
  const primitiveMap = store.getters.getPrimitiveModel;
  if (!usageName || !primitiveMap || typeof primitiveMap.entries !== 'function') return;
  const prefix = `${sourceId}_`;
  const stalePrimitiveIds = [];
  for (const [key, primitive] of primitiveMap.entries()) {
    const primitiveId = String(key ?? '');
    const baseId = primitiveId.endsWith(DOMAIN_SENSOR_SUFFIX)
      ? primitiveId.slice(0, -DOMAIN_SENSOR_SUFFIX.length)
      : primitiveId;
    if (baseId === currentBaseId) continue;
    if (!baseId.startsWith(prefix) || !baseId.endsWith(usageName)) continue;
    const primitiveFieldId = String(primitive?.__lavicDomainFieldId ?? '');
    if (primitiveFieldId === fieldId || (usage === 3 && !primitiveFieldId)) {
      stalePrimitiveIds.push(primitiveId);
    }
  }
  for (const primitiveId of stalePrimitiveIds) {
    removePrimitiveImmediately(primitiveId);
  }
};

const tagDomainPrimitive = (primitive, domainData) => {
  if (!primitive || !domainData) return;
  primitive.__lavicDomainOwnerId = String(domainData.uildsrc ?? '');
  primitive.__lavicDomainMediaId = String(domainData.uilddst ?? '');
  primitive.__lavicDomainFieldId = String(domainData.PARAM_wave_field_media_id ?? '');
  primitive.__lavicDomainUsage = Number(domainData.PARAM_wave_usage);
};

const rebuildDomainInfoIndex = () => {
  domainInfo.clear();
  domainPolyPosition.value.forEach((message, index) => {
    const infoKey = buildDomainInfoKey(message);
    if (infoKey) domainInfo.set(infoKey, index);
    const sensorId = String(message?.mSensorid ?? '').trim();
    if (sensorId) domainInfo.set(sensorId, index);
  });
};

const removeRuntimeAgentDomains = (agentId) => {
  const normalizedId = String(agentId ?? '').trim();
  if (!normalizedId) return 0;

  const ownedBaseIds = new Set();
  for (const [mapKey, domainData] of [...domainMapData.entries()]) {
    if (!isRuntimeDomainOwnedByAgent(domainData, normalizedId)) continue;
    const baseId = buildDomainPrimitiveBaseId(domainData);
    if (baseId) ownedBaseIds.add(baseId);
    domainMapData.delete(mapKey);
    domainDirtyKeys.delete(mapKey);
    latestDomainSequence.delete(mapKey);
  }

  for (const baseId of ownedBaseIds) {
    purgeDomainCacheByBaseId(baseId);
    latestDomainSequence.delete(baseId);
  }

  domainPolyPosition.value = domainPolyPosition.value.filter(
    message => !isRuntimeDomainOwnedByAgent(message, normalizedId)
  );
  rebuildDomainInfoIndex();

  const selectedDomain = store.getters.getCheckSensorInfoData;
  if (isRuntimeDomainOwnedByAgent(selectedDomain, normalizedId)) {
    store.commit('CLEAR_sensorInfoData');
  }

  // Shared Cesium collections may contain domains from many agents. Remove
  // only exact cached base IDs or primitives carrying this owner tag.
  const primitiveKeys = new Set();
  const primitiveMap = store.getters.getPrimitiveModel;
  if (primitiveMap && typeof primitiveMap.entries === 'function') {
    for (const [key, primitive] of primitiveMap.entries()) {
      if (String(primitive?.__lavicDomainOwnerId ?? '').trim() === normalizedId) {
        primitiveKeys.add(key);
      }
    }
  }
  for (const baseId of ownedBaseIds) {
    primitiveKeys.add(baseId);
    primitiveKeys.add(baseId + DOMAIN_SENSOR_SUFFIX);
  }
  let removed = 0;
  primitiveKeys.forEach((key) => {
    if (removePrimitiveImmediately(key)) removed += 1;
  });
  return removed;
};

const removeRuntimeEchoDomainsBySourceSignatures = (sensingSignatures) => {
  if (!sensingSignatures || sensingSignatures.size === 0) return 0;

  const dependentBaseIds = new Set();
  const dependentMediaIds = new Set();
  for (const [mapKey, domainData] of [...domainMapData.entries()]) {
    if (!isEchoRuntimeDomainFromSensingSignatures(domainData, sensingSignatures)) continue;
    const baseId = buildDomainPrimitiveBaseId(domainData);
    if (baseId) dependentBaseIds.add(baseId);
    const mediaId = String(domainData?.uilddst ?? '').trim();
    if (mediaId) dependentMediaIds.add(mediaId);
    domainMapData.delete(mapKey);
    domainDirtyKeys.delete(mapKey);
    latestDomainSequence.delete(mapKey);
  }

  for (const baseId of dependentBaseIds) {
    purgeDomainCacheByBaseId(baseId);
    latestDomainSequence.delete(baseId);
  }

  if (dependentMediaIds.size > 0) {
    domainPolyPosition.value = domainPolyPosition.value.filter(message => {
      const mediaId = String(message?.mSensingmediaid ?? '').trim();
      return !dependentMediaIds.has(mediaId);
    });
    rebuildDomainInfoIndex();
  }

  const selectedDomain = store.getters.getCheckSensorInfoData;
  if (isEchoRuntimeDomainFromSensingSignatures(selectedDomain, sensingSignatures)
      || dependentMediaIds.has(String(selectedDomain?.mSensingmediaid ?? '').trim())) {
    store.commit('CLEAR_sensorInfoData');
  }

  let removed = 0;
  for (const baseId of dependentBaseIds) {
    if (removePrimitiveImmediately(baseId)) removed += 1;
    if (removePrimitiveImmediately(baseId + DOMAIN_SENSOR_SUFFIX)) removed += 1;
  }
  return removed;
};

const removeRuntimeRelationPrimitive = (lineId) => {
  if (!lineId) return 0;
  const depthId = `${lineId}__depthVisibleLine`;
  const depthEntity = primitiveModel.get(depthId);
  if (depthEntity) {
    try { window.$viewer?.entities?.remove?.(depthEntity); } catch (_e) { void _e; }
  }
  let removed = 0;
  if (removePrimitiveImmediately(depthId)) removed += 1;
  if (removePrimitiveImmediately(lineId)) removed += 1;
  return removed;
};

const removeRuntimeAgentRelations = (agentId) => {
  const normalizedId = String(agentId ?? '').trim();
  if (!normalizedId) return 0;
  const keptRelations = [];
  let removed = 0;
  const lineTypes = ['_friend', '_warning', '_danger', '_default'];

  for (const relation of relationPosition.value) {
    if (!isRuntimeRelationAttachedToAgent(relation, normalizedId)) {
      keptRelations.push(relation);
      continue;
    }
    const relationId = String(relation?.relationID ?? '').trim();
    if (relationId) {
      lineTypes.forEach(type => {
        removed += removeRuntimeRelationPrimitive(`${relationId}${type}`);
      });
    }
  }

  relationPosition.value = keptRelations;
  relationMap.clear();
  relationPosition.value.forEach((relation, index) => {
    const relationId = String(relation?.relationID ?? '').trim();
    if (relationId) relationMap.set(relationId, index);
  });
  return removed;
};

const removeRuntimeAgentCommunicationArtifacts = (agentId) => {
  const normalizedId = String(agentId ?? '').trim();
  if (!normalizedId) return 0;
  const dashedLineIds = new Set();
  let removed = 0;

  const purgeLatestMap = (map) => {
    if (!map || typeof map.entries !== 'function') return;
    for (const [key, message] of [...map.entries()]) {
      if (!isRuntimeRelationAttachedToAgent(message, normalizedId)) continue;
      const srcId = String(message?.srcAgent ?? '').trim();
      const dstId = String(message?.dstAgent ?? '').trim();
      if (srcId && dstId) dashedLineIds.add(`${srcId}${dstId}_DashedFERLine`);
      map.delete(key);
      removed += 1;
    }
  };

  const purgeHistoryMap = (map) => {
    if (!map || typeof map.entries !== 'function') return;
    for (const [key, messages] of [...map.entries()]) {
      const values = Array.isArray(messages) ? messages : [messages];
      const kept = values.filter(message => (
        !isRuntimeRelationAttachedToAgent(message, normalizedId)
      ));
      if (kept.length === values.length) continue;
      removed += values.length - kept.length;
      if (kept.length === 0) map.delete(key);
      else map.set(key, kept);
    }
  };

  purgeLatestMap(commonDataMap);
  purgeLatestMap(commonDataFERMap);
  purgeHistoryMap(commVerList);
  purgeHistoryMap(commFERList);
  dashedLineIds.forEach((lineId) => {
    if (removePrimitiveImmediately(lineId)) removed += 1;
  });
  store.commit('SET_SNRSINRMap', commVerList);
  store.commit('SET_FERBERMap', commFERList);
  return removed;
};

// 全局API调用监控
const API_CALL_STATS = {
  totalCalls: 0,
  successCalls: 0,
  failedCalls: 0,
  lastResetTime: Date.now()
};

// 定期重置统计信息
const resetStatsInterval = setInterval(() => {
  const now = Date.now();
  if (now - API_CALL_STATS.lastResetTime > 60000) { // 每分钟重置
    // 如果失败率过高，暂停一段时间
    if (API_CALL_STATS.failedCalls > API_CALL_STATS.successCalls * 2) {
      console.warn('API失败率过高，暂停API调用30秒');
      failedRequests.add('GLOBAL_PAUSE');
      setTimeout(() => {
        failedRequests.delete('GLOBAL_PAUSE');
      }, 30000);
    }
    
    API_CALL_STATS.totalCalls = 0;
    API_CALL_STATS.successCalls = 0;
    API_CALL_STATS.failedCalls = 0;
    API_CALL_STATS.lastResetTime = now;
  }
}, 60000);

// 运行时定时器与渲染绑定的持有引用，便于清理
let dataCleanInterval = null;
let canvasHealthInterval = null;
let isPreRenderAttached = false;
let socketInitTimeout = null;
let renderFramePending = false;
let positionStoreDirty = false;
let relationRenderDirty = false;
let customRenderDirty = false;
let commRenderDirty = false;
let commFerRenderDirty = false;
let predictionRenderDirty = false;
let attachedPreRender = null;
let runtimeFrameLoopRetryTimer = null;
let lastLifecyclePollErrorAt = 0;
let lastLifecycleSnapshotScope = '';
let modelCreationSocketScope = '';
const seenLifecycleEventIds = new Set();
const removedRuntimeAgentIds = new Set();
const isRuntimeAgentRemoved = (agentId) => {
  const normalizedId = String(agentId ?? '').trim();
  return normalizedId !== '' && removedRuntimeAgentIds.has(normalizedId);
};
const isRuntimeAgentUnavailable = (agentId) => {
  const normalizedId = String(agentId ?? '').trim();
  return normalizedId !== '' && (
    removedRuntimeAgentIds.has(normalizedId) ||
    suppressedAttachedChildIds.has(normalizedId)
  );
};

const scheduleRuntimeFrameUpdate = () => {
  if (renderFramePending) return;
  renderFramePending = true;
  requestAnimationFrame(() => {
    renderFramePending = false;
    runtimeDiagnostics.renderedFrames += 1;
    runtimeDiagnostics.lastRenderedFrameAt = Date.now();
    if (positionStoreDirty) {
      positionStoreDirty = false;
      // 高频位置包先更新本地缓存，Vuex 最多每个浏览器帧提交一次。
      store.commit('SET_allAgentPosition', agentPosition.value);
    }
    updateDomainPolygonPosition();
    if (relationRenderDirty) {
      relationRenderDirty = false;
      updateRelationLinePosition();
    }
    updateAgentPosition();
    if (customRenderDirty) {
      customRenderDirty = false;
      updateCustomInfoData();
    }
    if (commFerRenderDirty) {
      commFerRenderDirty = false;
      loadFERBERData();
    }
    if (commRenderDirty) {
      commRenderDirty = false;
      loadSNRSINRData();
    }
    if (predictionRenderDirty) {
      predictionRenderDirty = false;
      handleDrawPredictTrajectory();
    }
    // 模型矩阵是在本帧回调中更新的，更新完成后再请求 Cesium 绘制。
    try { window.$viewer?.scene?.requestRender?.(); } catch (_e) { void _e; }
  });
};

const detachRuntimeRenderLoop = () => {
  const preRender = attachedPreRender || window.$viewer?.scene?.preRender;
  if (isPreRenderAttached && preRender?.removeEventListener) {
    preRender.removeEventListener(handleChangePositionFunction);
  }
  isPreRenderAttached = false;
  attachedPreRender = null;
};

const stopRuntimeMaintenance = () => {
  if (runtimeFrameLoopRetryTimer) {
    clearInterval(runtimeFrameLoopRetryTimer);
    runtimeFrameLoopRetryTimer = null;
  }
  if (dataCleanInterval) {
    clearInterval(dataCleanInterval);
    dataCleanInterval = null;
  }
  if (canvasHealthInterval) {
    clearInterval(canvasHealthInterval);
    canvasHealthInterval = null;
  }
  lifecyclePoller.stop();
};

const rebuildAgentPositionIndex = () => {
  posMapData.clear();
  agentPosition.value.forEach((position, index) => {
    posMapData.set(position.uildsrc, index);
  });
  positionStoreDirty = true;
};

const unlinkAttachedRuntimeChild = (childId) => {
  const normalizedChildId = String(childId ?? '').trim();
  const previousParentId = attachedParentByChild.get(normalizedChildId);
  if (!previousParentId) return;
  attachedParentByChild.delete(normalizedChildId);
  const siblings = attachedChildrenByParent.get(previousParentId);
  siblings?.delete?.(normalizedChildId);
  if (siblings?.size === 0) attachedChildrenByParent.delete(previousParentId);
};

const linkAttachedRuntimeChild = (childId, parentId) => {
  const normalizedChildId = String(childId ?? '').trim();
  const normalizedParentId = String(parentId ?? '').trim();
  if (!normalizedChildId || !normalizedParentId || normalizedChildId === normalizedParentId) return;
  const previousParentId = attachedParentByChild.get(normalizedChildId);
  if (previousParentId !== normalizedParentId) {
    unlinkAttachedRuntimeChild(normalizedChildId);
  }
  attachedParentByChild.set(normalizedChildId, normalizedParentId);
  let children = attachedChildrenByParent.get(normalizedParentId);
  if (!children) {
    children = new Set();
    attachedChildrenByParent.set(normalizedParentId, children);
  }
  children.add(normalizedChildId);
};

const removeRuntimeAgentEntity = (agentId, options = {}) => {
  const normalizedId = String(agentId ?? '').trim();
  if (!normalizedId) return;
  const attachedCascade = options.attachedCascade === true;
  const visited = options.visited instanceof Set ? options.visited : new Set();
  if (visited.has(normalizedId)) return;
  visited.add(normalizedId);
  const firstRemoval = attachedCascade
    ? !suppressedAttachedChildIds.has(normalizedId)
    : !removedRuntimeAgentIds.has(normalizedId);
  blockAgentModelCreation(normalizedId);
  if (attachedCascade) {
    suppressedAttachedChildIds.add(normalizedId);
  } else {
    removedRuntimeAgentIds.add(normalizedId);
  }
  resolvedRuntimeAgentIds.delete(normalizedId);

  // Attached children remain separate runtime agents in Gaeactor. Once their
  // parent is authoritatively removed, suppress every still-attached
  // descendant and all of its artifacts. A later detached position frame can
  // explicitly reactivate a child that was launched before destruction.
  const attachedDescendants = collectAttachedRuntimeDescendants(
    attachedChildrenByParent,
    normalizedId,
  );
  attachedDescendants.forEach((childId) => {
    removeRuntimeAgentEntity(childId, {
      attachedCascade: true,
      visited,
    });
  });

  // Remove only artifacts whose cached data or explicit metadata identifies
  // this runtime agent as owner/endpoint. Never sweep a shared collection by a
  // loose string prefix: other agents' sensing and echoes must remain intact.
  const relationArtifactCount = removeRuntimeAgentRelations(normalizedId);
  const domainArtifactCount = removeRuntimeAgentDomains(normalizedId);
  const communicationArtifactCount = removeRuntimeAgentCommunicationArtifacts(normalizedId);
  const trackedPrimitiveCount = removeRuntimeAgentScenePrimitives(normalizedId);
  const sourceSignatures = runtimeSensingSignaturesByAgent.get(normalizedId);
  sourceSignatures?.forEach?.(signature => retiredRuntimeSensingSignatures.add(signature));
  const dependentEchoArtifactCount = removeRuntimeEchoDomainsBySourceSignatures(sourceSignatures);
  runtimeSensingSignaturesByAgent.delete(normalizedId);

  const primitiveKeys = [...store.getters.getPrimitiveModel.keys()].filter((key) => {
    return matchesRuntimeAgentRenderId(key, normalizedId);
  });
  const mappedPrimitiveCount = primitiveKeys.length;
  primitiveKeys.forEach(removePrimitiveImmediately);
  const entityIds = [
    normalizedId,
    `${normalizedId}dialogPosition`,
    `${normalizedId}dialogPosition_canvasLabel`,
    `${normalizedId}dialogPosition_icon`,
    `${normalizedId}dialogPosition_insNum`,
    `${normalizedId}dialogPosition_deleteIcon`,
    `${normalizedId}lineEntity`,
    `${normalizedId}rangeCircle`,
    `${normalizedId}_prediction`,
    `${normalizedId}__runtimePrimitiveTracker`,
  ];
  let entityCount = 0;
  entityIds.forEach((id) => {
    try {
      if (window.$viewer?.entities?.removeById?.(id) === true) entityCount += 1;
    } catch (_e) { void _e; }
  });

  agentPosition.value = agentPosition.value.filter(
    (position) => String(position?.uildsrc ?? '') !== normalizedId
  );
  rebuildAgentPositionIndex();
  latestAgentSequence.delete(normalizedId);
  updateTimestamps.delete(normalizedId);
  delete idTimestamps[normalizedId];
  delete idTimestamps[`${normalizedId}_creating`];
  pendingRuntimeInstanceRequests?.delete?.(normalizedId);
  latestRuntimePositionRevision?.delete?.(normalizedId);
  allInstance?.delete?.(normalizedId);
  agentMap?.delete?.(normalizedId);
  store.commit('REMOVE_labelDisplayMap', normalizedId);
  const separateInstances = store.getters.getSeparateInstanceList;
  if (Array.isArray(separateInstances) && separateInstances.some(id => String(id) === normalizedId)) {
    store.commit('SET_separateInstanceList', separateInstances.filter(id => String(id) !== normalizedId));
  }
  if (firstRemoval) {
    store.commit('SET_exampleTreeDeleteData', {
      agentId: normalizedId,
      recordSig: String(runtimeRecordSig.value ?? '').trim(),
      runtimeLifecycle: !attachedCascade,
      attachedParentRemoved: attachedCascade,
      timestamp: Date.now(),
    });
    console.info('[runtime-lifecycle] removal-applied', {
      agentId: normalizedId,
      removalReason: attachedCascade ? 'attached_parent_removed' : 'authoritative_lifecycle',
      domainArtifactCount,
      relationArtifactCount,
      communicationArtifactCount,
      trackedPrimitiveCount,
      dependentEchoArtifactCount,
      mappedPrimitiveCount,
      entityCount,
    });
  }
  try { window.$viewer?.scene?.requestRender?.(); } catch (_e) { void _e; }
};

const updateRuntimeAttachmentOwnership = (position) => {
  const childId = String(position?.uildsrc ?? '').trim();
  if (!childId) return false;
  const parentId = getAttachedRuntimeParentId(position);
  if (parentId) {
    linkAttachedRuntimeChild(childId, parentId);
    if (isRuntimeAgentUnavailable(parentId)) {
      removeRuntimeAgentEntity(childId, { attachedCascade: true });
      return true;
    }
    return suppressedAttachedChildIds.has(childId);
  }

  unlinkAttachedRuntimeChild(childId);
  if (suppressedAttachedChildIds.delete(childId) && !isRuntimeAgentRemoved(childId)) {
    allowAgentModelCreation(childId);
  }
  return false;
};

const removeRuntimeAgentByLifecycle = (agentId) => {
  removeRuntimeAgentEntity(agentId);
};

// Async model/label work may cross the authoritative lifecycle tombstone.
const reconcileRuntimeAgentRemovalAfterAsyncBoundary = (agentId) => {
  const normalizedId = String(agentId ?? '').trim();
  if (!normalizedId || !isRuntimeAgentUnavailable(normalizedId)) return;
  removeRuntimeAgentEntity(normalizedId, {
    attachedCascade: suppressedAttachedChildIds.has(normalizedId) && !isRuntimeAgentRemoved(normalizedId),
  });
};

const lifecyclePoller = createRuntimeLifecyclePoller({
  fetchSnapshot: ({ scope, signal, timeoutMs }) => {
    const parsedScope = parseRuntimeLifecycleScope(scope);
    if (!parsedScope) throw new Error('invalid runtime lifecycle scope');
    return getAgentRuntimeState({
      recordSig: parsedScope.recordSig,
      signal,
      timeoutMs,
    });
  },
  onSnapshot: (response, { scope }) => {
    const runtimeAgents = Array.isArray(response?.data?.agents) ? response.data.agents : [];
    const statusRemovalIds = collectRuntimeStateRemovals(runtimeAgents);
    const statusRemovalIdSet = new Set(statusRemovalIds);
    const activeAgentIds = new Set(
      runtimeAgents
        .map(agent => String(agent?.agentId ?? '').trim())
        .filter(agentId => agentId && !statusRemovalIdSet.has(agentId)),
    );
    // Recover any active entity that an older heuristic cleanup may have
    // tombstoned. Authoritative runtime status is the only lifecycle source.
    activeAgentIds.forEach((agentId) => {
      if (removedRuntimeAgentIds.delete(agentId)) {
        allowAgentModelCreation(agentId);
      }
    });
    const removals = collectAuthoritativeLifecycleRemovals(
      response?.data?.lifecycleEvents,
      seenLifecycleEventIds,
      { activeAgentIds },
    );
    if (lastLifecycleSnapshotScope !== scope) {
      lastLifecycleSnapshotScope = scope;
      const parsedScope = parseRuntimeLifecycleScope(scope);
      console.info('[runtime-lifecycle] first-snapshot-received', {
        socketUrl: parsedScope?.socketUrl,
        recordSig: parsedScope?.recordSig,
        activeAgentCount: activeAgentIds.size,
        lifecycleEventCount: Array.isArray(response?.data?.lifecycleEvents)
          ? response.data.lifecycleEvents.length
          : 0,
      });
    }
    if (removals.length > 0) {
      console.info('[runtime-lifecycle] authoritative-removals-received', {
        removals: removals.map(({ eventId, targetAgentId, type, role }) => ({
          eventId,
          targetAgentId,
          type,
          role,
        })),
      });
    }
    statusRemovalIds.forEach(removeRuntimeAgentByLifecycle);
    removals.forEach(({ targetAgentId }) => removeRuntimeAgentByLifecycle(targetAgentId));
    // Model and label loading is asynchronous. Reconcile all tombstones on every
    // authoritative snapshot so a last in-flight position frame cannot recreate
    // an entity permanently after its one-shot lifecycle event was consumed.
    reconcileRuntimeLifecycleTombstones(
      removedRuntimeAgentIds,
      removeRuntimeAgentByLifecycle,
    );
  },
  onError: (error, { scope }) => {
    const now = Date.now();
    if (now - lastLifecyclePollErrorAt >= 30000) {
      lastLifecyclePollErrorAt = now;
      const parsedScope = parseRuntimeLifecycleScope(scope);
      console.warn('[runtime-lifecycle] poll-failed; retry scheduled', {
        recordSig: parsedScope?.recordSig,
        error,
      });
    }
  },
  intervalMs: 1000,
  timeoutMs: 3000,
});

const startRuntimeLifecyclePolling = () => {
  const scope = createRuntimeLifecycleScope(socketUrl.value, runtimeRecordSig.value);
  if (!scope) return false;
  const started = lifecyclePoller.start(scope);
  if (started) {
    const parsedScope = parseRuntimeLifecycleScope(scope);
    console.info('[runtime-lifecycle] poller-bound', parsedScope);
  }
  return started;
};

const ensureRuntimeRenderLoop = () => {
  const preRender = window.$viewer?.scene?.preRender;
  if (preRender?.addEventListener && (!isPreRenderAttached || attachedPreRender !== preRender)) {
    if (isPreRenderAttached && attachedPreRender?.removeEventListener) {
      attachedPreRender.removeEventListener(handleChangePositionFunction);
    }
    preRender.addEventListener(handleChangePositionFunction);
    attachedPreRender = preRender;
    isPreRenderAttached = true;
  }
  if (!runtimeFrameLoopRetryTimer && socketUrl.value) {
    runtimeFrameLoopRetryTimer = setInterval(() => {
      if (!socketUrl.value) {
        clearInterval(runtimeFrameLoopRetryTimer);
        runtimeFrameLoopRetryTimer = null;
        return;
      }
      ensureRuntimeRenderLoop();
    }, 1000);
  }
  if (!dataCleanInterval) {
    dataCleanInterval = setInterval(pruneStaleRuntimeData, 30000);
  }
  if (!canvasHealthInterval) {
    canvasHealthInterval = setInterval(() => {
      try {
        const stats = getLabelStats();
        if (stats.generatorStats && stats.generatorStats.totalCanvases > 10) {
          console.warn('Canvas数量过多，可能存在内存泄漏风险:', stats.generatorStats.totalCanvases);
        }
        if (window.gc) {
          window.gc();
        }
      } catch (error) {
        console.warn('Canvas健康检查失败:', error);
      }
    }, 300000);
  }
  startRuntimeLifecyclePolling();
};

onMounted(async () => {
  await getCampList()

  // closeWebsocket()
  // init()
  userCheckCampSig.value = deepCopy(store.getters.getUserCheckCampSig)
  
  // 不再需要动态注册 Vuex module，直接使用 store 中预先定义的状态
  
})

// 组件销毁时关闭 Worker, 关闭 WebSocket 连接, 移除事件监听器
onBeforeUnmount(() => {
  if (socketInitTimeout) {
    clearTimeout(socketInitTimeout);
    socketInitTimeout = null;
  }
  stopMotionSmoothing();
  resetRuntimeAsyncState();
  if (worker) {
    worker.terminate();
  }
  closeWebsocket()
  resetAgentModelCreationState();
  store.commit('SET_heartBeat', 'CLOSED');
  cleanUpData()
  detachRuntimeRenderLoop();
  stopRuntimeMaintenance();
  if (typeof window !== 'undefined' && window.__LAVIC_RUNTIME_DIAGNOSTICS__ === runtimeDiagnosticsProvider) {
    delete window.__LAVIC_RUNTIME_DIAGNOSTICS__;
  }
  
  // 清理API调用相关资源
  requestQueue.length = 0; // 清空请求队列
  failedRequests.clear(); // 清空失败请求记录
  agentMap.clear(); // 清空agent缓存
  currentRequests = 0; // 重置并发计数
  
  // 清理定时器
  if (resetStatsInterval) {
    clearInterval(resetStatsInterval);
  }
  
  // 清理Canvas标牌生成器资源
  try {
    clearAllFllowDialogs();
  } catch (error) {
    console.warn('清理Canvas资源失败:', error);
  }
  
  // 清理idTimestamps中的创建标记
  Object.keys(idTimestamps).forEach(key => {
    if (key.endsWith('_creating')) {
      delete idTimestamps[key];
    }
  });
  
  console.log('资源清理完成');
})
// 监听 waypointsData 的变化
watch(() => props.socketUrl, async (newsocketUrl) => {
  stopMotionSmoothing();
  resetRuntimeAsyncState();
  const nextModelCreationScope = String(newsocketUrl ?? '').trim();
  if (modelCreationSocketScope && modelCreationSocketScope !== nextModelCreationScope) {
    // 只在已有 socket scope 真正退出/切换时取消旧 record 的在途创建。
    // 首次挂接当前 record 不应打断 situationPage 同时进行的初始模型加载。
    resetAgentModelCreationState();
  }
  modelCreationSocketScope = nextModelCreationScope;
  // 关闭 WebSocket 连接
  // 移除渲染帧更新与定时器，避免残留更新
  detachRuntimeRenderLoop();
  stopRuntimeMaintenance();
  if (socketInitTimeout) {
    clearTimeout(socketInitTimeout);
    socketInitTimeout = null;
  }
  if (newsocketUrl === '') {
    // 关闭 WebSocket 连接（如有）
    try { closeWebsocket(); } catch (_e) { void _e; }
  }
  // closeWebsocket();
  //清除所有的webWorker
  workers.forEach(work => {
    work.terminate();
  });
  workers = [];
  workerQueue.clear();
  workerTaskQueue.clear();
  lastWorkerTaskDropLogAt = 0;
  activeWorkerTasks.clear();
  latestDomainSequence.clear();
  latestAgentSequence.clear();
  runtimeSensingSignaturesByAgent.clear();
  retiredRuntimeSensingSignatures.clear();
  resolvedRuntimeAgentIds.clear();
  seenLifecycleEventIds.clear();
  removedRuntimeAgentIds.clear();
  if(worker) {
    worker.terminate();
  }
  
  // 不再需要清除定时清理器
  // 当 socketUrl 非空时才重新初始化
  if (newsocketUrl) {
    const expectedSocketUrl = newsocketUrl;
    socketInitTimeout = setTimeout(() => {
      socketInitTimeout = null;
      if (socketUrl.value !== expectedSocketUrl) return;
      init()
      // 不再需要重新启动定时清理器
    }, 100)
  }
}, { immediate: true });

// record scope 单独变化时必须立即换代并取消旧请求。
watch(() => props.runtimeRecordSig, () => {
  if (socketUrl.value) startRuntimeLifecyclePolling();
}, { immediate: true });

let checkSceneDataId = ref('')

watch(() => store.getters.getCheckSensorId, (newVal) => {
  checkSceneDataId.value = newVal
});

watch(() => store.getters.getshowMJBIcon, (newVal) => {
  changeShowDialog(newVal)
});

// watch(() => store.getters.getshowColorCamp, (newVal) => {
//   changeShowCampColor(newVal)
// });

watch(() => store.getters.getStartSimlitionStatus, () => {
  // 控制状态可能短暂清空；只要 socket 仍有效就继续消费和渲染运行数据。
  if (!socketUrl.value) {
    detachRuntimeRenderLoop();
    stopRuntimeMaintenance();
  } else {
    ensureRuntimeRenderLoop();
  }
});

// 强制更新所有感知域
const forceUpdateAllDomains = () => {
  for (const key of domainMapData.keys()) {
    domainDirtyKeys.add(key);
  }
};

// 监听感知域显示设置变化
watch(() => store.getters.getLineTypesShowList, () => {
  forceUpdateAllDomains();
  relationRenderDirty = true;
  commFerRenderDirty = true;
  predictionRenderDirty = true;
  scheduleRuntimeFrameUpdate();
}, { deep: true });

watch(() => store.getters.getShowStereoPerceptionDomain, () => {
  forceUpdateAllDomains();
});

//修改军标是否显示
const changeShowDialog = (value) => {
  const isShowIcon = value !== '0'; // 是否显示图标
  //从primitiveModel中找到id中带有_icon的实体（只控制图标，不影响文字）
  for (let [key, entity] of primitiveModel) {
    if (key.includes('_icon')) {
      entity.show = isShowIcon;
    }
  }
  console.log(`军标图标显示状态已更新为: ${isShowIcon ? '显示' : '隐藏'}`);
}

// 创建并接受 Worker 处理的数据
const createWorker = () => {
  const posWork = new positionWorker(new URL('/js/workers/handleAgentPosWorker.js', import.meta.url), { type: 'module' });
  posWork.onmessage = function (event) {
    const { type, data } = event.data;
    if (type === 'processingComplete') {
      const activeTask = activeWorkerTasks.get(posWork);
      if (!activeTask || activeTask.sequence === data?.sequence) {
        activeWorkerTasks.delete(posWork);
        workerQueue.add(posWork);
        dispatchPendingWorkerTasks();
      }
      return;
    } else if (type === 'agentPosition') {
      // 位置数据
      loadMapOrArrayData(data.updatedPositions, data.sequence);
    } else if (type === 'relationshipData') {
      // 关系连接线
      updateAgentRelationLine(data.relationshipData);
    } else if (type === 'commonData') {
      //通信版信干比\信噪比
      initCommonData(data.commonData)
    } else if (type === 'commonFER') {
      //误码率\误帧率
      loadCustomFERBERData(data.commonDataFER)
    } else if (type === 'stepSizeData') {
      //仿真步长
      if (data.stepSizeData) {
        // stepSizeTimeData.value = data.stepSizeData;
        store.commit('SET_stepSizeTimeData', data.stepSizeData);
      }
    } else if (type === 'domainInfo') {
      //感知域信息
      loadDominPolygonData(data.domainInfos)
    } else if (type === 'customInfo') {
      //自定义信息
      loadCustomData(data.customInfos)
    } else if (type === 'polygonPosition') {
      //感知域位置
      if (data.polygonPosition) {
        const domainKey = buildDomainMapKey(data.polygonPosition);
        if (isDetectionRuntimeDomain(data.polygonPosition)) {
          const sourceId = String(data.polygonPosition.uildsrc ?? '').trim();
          const modsig = getRuntimeDomainModsig(data.polygonPosition);
          if (sourceId && modsig && !isRuntimeAgentUnavailable(sourceId)) {
            let signatures = runtimeSensingSignaturesByAgent.get(sourceId);
            if (!signatures) {
              signatures = new Set();
              runtimeSensingSignaturesByAgent.set(sourceId, signatures);
            }
            signatures.add(modsig);
            retiredRuntimeSensingSignatures.delete(modsig);
          }
        }
        if (isEchoRuntimeDomainFromSensingSignatures(
          data.polygonPosition,
          retiredRuntimeSensingSignatures,
        )) {
          if (domainKey) {
            purgeDomainCacheByBaseId(domainKey);
            removePrimitiveImmediately(domainKey);
            removePrimitiveImmediately(domainKey + DOMAIN_SENSOR_SUFFIX);
          }
          return;
        }
        if (isRuntimeAgentUnavailable(data.polygonPosition.uildsrc)) {
          if (domainKey) {
            purgeDomainCacheByBaseId(domainKey);
            removePrimitiveImmediately(domainKey);
            removePrimitiveImmediately(domainKey + DOMAIN_SENSOR_SUFFIX);
          }
          return;
        }
        const sequence = Number(data.sequence) || 0;
        const latestSequence = domainKey ? (latestDomainSequence.get(domainKey) || 0) : 0;
        if (domainKey && sequence > 0 && sequence < latestSequence) {
          return;
        }
        if (domainKey && sequence > 0) {
          latestDomainSequence.set(domainKey, sequence);
        }
        const polygonArray = data.polygonPosition.polygonArray;
        const isEmptyPolygon = Array.isArray(polygonArray) && polygonArray.length === 0;
        //需要使用感知域信息来绘制相关感知域时使用如下
        // domainMapData.set(data.polygonPosition.uildsrc, data.polygonPosition);
        //直接使用感知域位置来绘制相关感知域
        if (domainKey && isEmptyPolygon) {
          purgeDomainCacheByBaseId(domainKey);
          removePrimitiveImmediately(domainKey);
          removePrimitiveImmediately(domainKey + DOMAIN_SENSOR_SUFFIX);
          try { window.$viewer?.scene?.requestRender?.(); } catch (_e) { void _e; }
        } else if (domainKey) {
          // Runtime sensing-media IDs change after every simulation restart.
          // Remove the previous primitive for the same agent/field so a stale
          // static sector cannot remain drawn over the newly rotating sector.
          purgeSupersededDomainRuntimeInstances(data.polygonPosition, domainKey);
          domainMapData.set(domainKey, data.polygonPosition);
          domainDirtyKeys.add(domainKey);
          // Domain polygons can change independently of Agent position frames
          // (for example when smd_orient rotates a suppressor field). Flush the
          // dirty geometry on the next animation frame instead of waiting for a
          // later position packet or an incidental Cesium preRender callback.
          scheduleRuntimeFrameUpdate();
        }
        if (checkSceneDataId.value) {
          if (data.polygonPosition.uilddst === checkSceneDataId.value) {
            // 存储感知域位置信息
            store.commit('SET_sensorInfoData', data.polygonPosition);
          }
        }
      }
    } else if (type === 'predictTrajectory') {
      // 预测轨迹
      predictTrajMap.set(data.predictTrajectory.handlekey, data.predictTrajectory)
      predictionRenderDirty = true;
      scheduleRuntimeFrameUpdate();
    } else if (type === 'eventTriggerData') {
      const list = Array.isArray(data?.eventTriggerData?.transeventlistdatasimple) ? data.eventTriggerData.transeventlistdatasimple : []
      const newEntries = list.map((evt) => {
        const e = evt?.event || {}
        const info = e?.eventifo || {}
        const scriptId = String(e?.eventType ?? '')
        const agentId = String(info?.mEntityid ?? info?.mSensorid ?? '')
        return {
          messagecode: 65537,
          elements: [
            { dataname: 'status', datacontent: 'event' },
            { dataname: 'type', datacontent: 'event' },
            { dataname: 'scriptname', datacontent: 'eventTriggerData' },
            { dataname: 'scriptid', datacontent: scriptId },
            { dataname: 'agentid', datacontent: agentId },
            { dataname: 'content', datacontent: JSON.stringify(evt) }
          ]
        }
      })
      if (newEntries.length > 0) {
        store.commit('APPEND_terminalData', newEntries)
      }
      eventTriggerMap.set(data.eventTriggerData, data.eventTriggerData)
    } else if (type === 'sharedBufferSetup') {
      // 处理共享缓冲区设置结果
      console.log('Worker SharedBuffer 设置' + (data.success ? '成功' : '失败'));
    }
  };
  
  // 如果有共享缓冲区，则初始化
  if (sharedBuffer) {
    posWork.postMessage({ 
      type: 'setupSharedBuffer', 
      buffer: sharedBuffer 
    });
  }
  
  posWork.onerror = function (error) {
    workers = workers.filter(worker => worker !== posWork);
    workerQueue.delete(posWork);
    const activeTask = activeWorkerTasks.get(posWork);
    activeWorkerTasks.delete(posWork);
    if (activeTask) {
      workerTaskQueue.enqueue(activeTask);
    }
    // 销毁出错的 Worker
    posWork.terminate();
    // 重新创建 Worker 并放入队列
    createWorker();
    dispatchPendingWorkerTasks();
    console.error('Error in Worker:', error);
  };
  workers.push(posWork);
  workerQueue.add(posWork);
  return posWork;
};

// 获取有没有空闲的线程
const getAvailableWorker = () => {
  if (workerQueue.size > 0) {
    const worker = workerQueue.values().next().value;
    workerQueue.delete(worker);
    return worker;
  } else if (workers.length < MAX_WORKERS) {
    return createWorker(); // 创建新的 Worker
  } else {
    return null; // 达到最大 Worker 数量
  }
};

// 按有界、公平队列分发 Worker 任务；序列号用于拒绝过期回包。
const dispatchPendingWorkerTasks = () => {
  while (workerTaskQueue.hasPending()) {
    const worker = getAvailableWorker();
    if (!worker) return;
    // 位置包携带挂载/脱离状态，优先于控制消息和可合并状态解码。
    const task = workerTaskQueue.dequeue();
    if (!task) {
      workerQueue.add(worker);
      return;
    }
    activeWorkerTasks.set(worker, task);
    // WebSocket Worker 已复制共享缓冲区内容；必须发送任务自己的副本，
    // 否则排队期间共享缓冲区被覆盖会把旧任务解码成最新帧。
    worker.postMessage({
      type: 'processData',
      data: {
        dataBytesP: task.dataBytesP,
        datatype: task.datatype,
        sequence: task.sequence
      }
    });
  }
};

// 所有包先进入队列；控制类消息不会被持续的位置流饿死。
const creatHandlePosWorker = (dataBytesP, datatype, sequence) => {
  const task = { dataBytesP, datatype, sequence };
  workerTaskQueue.enqueue(task);
  dispatchPendingWorkerTasks();
};
let subscribeData = store.getters.getSubscribeData;
let lastExecutionTime = 0;

const updateSubscribeData = (dataBytesP) => {
  subscribeData += dataBytesP;
  store.commit('SET_subscribeData', subscribeData);
};

const handleSocketArrayBuffer = (arrayBuffer, sequence) => {
  if (!(arrayBuffer instanceof ArrayBuffer) || arrayBuffer.byteLength < 16) {
    return;
  }
  const data = new DataView(arrayBuffer);
  const datatype = data.getInt32(8, true);
  const datalen = data.getUint32(12, true);
  const payloadEnd = Math.min(arrayBuffer.byteLength, 16 + datalen);
  const dataBytesP = new Uint8Array(arrayBuffer.slice(16, payloadEnd));
  runtimeDiagnostics.socketFrames += 1;
  runtimeDiagnostics.lastSocketFrameAt = Date.now();
  if (datatype === 0x0d) {
    runtimeDiagnostics.positionFrames += 1;
    runtimeDiagnostics.lastPositionFrameAt = runtimeDiagnostics.lastSocketFrameAt;
  }

  const isSub = store.getters.getIsSubscribe;
  const now = Date.now();
  if (isSub && now - lastExecutionTime > 3000) {
    lastExecutionTime = now;
    updateSubscribeData(dataBytesP);
  }
  creatHandlePosWorker(dataBytesP, datatype, sequence);
};

// webSocket 连接与返回
const init = () => {
  // 若无有效 socketUrl，直接跳过初始化，避免重复绑定
  if (!socketUrl.value) return;
  _rajectoryDate = Date.now();
  worker = new Worker(new URL('../assets/js/workers/agentPositionWorker.js', import.meta.url), { type: 'module' });
  // 创建工作线程
  for (let i = 0; i < MAX_WORKERS; i++) {
    createWorker();
  }
  
  worker.onmessage = function (event) {
    const { type, data } = event.data;
    if (type === 'socketSuccess') {
      const sequence = Number(data?.sequence) || ++fallbackSocketSequence;
      fallbackSocketSequence = Math.max(fallbackSocketSequence, sequence);
      if (data?.arrayBuffer instanceof ArrayBuffer) {
        handleSocketArrayBuffer(data.arrayBuffer, sequence);
        return;
      }
      const blob = data?.blob ?? data;
      const read = new FileReader();
      read.onload = (e) => {
        handleSocketArrayBuffer(e.target.result, sequence);
      };
      read.readAsArrayBuffer(blob);
    } else if (type === 'sharedBufferInit') {
      // 初始化共享缓冲区
      sharedBuffer = data.buffer;
      _dataTypeView = new Int32Array(sharedBuffer, 0, 1);
      _dataLengthView = new Int32Array(sharedBuffer, 4, 1);
      console.log('SharedArrayBuffer 初始化完成，大小:', sharedBuffer.byteLength);
      
      // 将SharedArrayBuffer传递给所有工作线程
      workers.forEach(worker => {
        worker.postMessage({ 
          type: 'setupSharedBuffer', 
          buffer: sharedBuffer 
        });
      });
    } else if (type === 'dataReady') {
      // 从共享缓冲区读取数据
      const datatype = data.datatype;
      const dataLength = data.dataLength;
      
      // 使用共享内存中的数据创建视图
      const dataView = new Uint8Array(sharedBuffer, HEADER_SIZE, dataLength);
      const dataBytesP = new Uint8Array(dataLength);
      
      // 复制数据以避免数据被覆盖
      dataBytesP.set(dataView.slice(0, dataLength));
      
      let isSub = store.getters.getIsSubscribe;
      const now = Date.now();
      if (isSub && now - lastExecutionTime > 3000) {
        lastExecutionTime = now;
        updateSubscribeData(dataBytesP);
      }
      
      // 处理数据
      fallbackSocketSequence += 1;
      creatHandlePosWorker(dataBytesP, datatype, fallbackSocketSequence);
    }
  };
  worker.postMessage({ type: 'init', data: { socketUrl: socketUrl.value, token: sessionStorage.getItem('token') } });
  // socketUrl 可能在同一次运行中更新；每次初始化都必须恢复位置渲染监听。
  ensureRuntimeRenderLoop();
};

//在每帧调用的函数中加入清理逻辑
const handleChangePositionFunction = () => {
  scheduleRuntimeFrameUpdate();
};

// 创建模型坐标系XYZ轴线
// 创建模型坐标系XYZ轴线 - 支持HPR参数确保与模型旋转一致
const _createModelAxisLines = (agentId, position, hpr = null) => {
  try {
    // 定义轴线长度（米）
    const axisLength = 100;
    
    // 首先移除已存在的坐标轴
    const existingAxisIds = [agentId + '_modelX', agentId + '_modelY', agentId + '_modelZ'];
    existingAxisIds.forEach(axisId => {
      const existingAxis = store.getters.getPrimitiveModel.get(axisId);
      if (existingAxis) {
        const linePrimitive = store.getters.getLinePrimitiveColl;
        if (linePrimitive) {
          linePrimitive.remove(existingAxis);
        }
      }
    });

    let transform;
    
    // 如果提供了HPR参数，使用HPR创建变换矩阵（与模型保持一致）
    if (hpr) {
      transform = Cesium.Transforms.headingPitchRollToFixedFrame(position, hpr);
    } else {
      // 如果没有HPR，尝试从模型获取变换矩阵
      const modelPrimitive = store.getters.getPrimitiveModel.get(agentId);
      if (modelPrimitive && modelPrimitive.modelMatrix) {
        transform = modelPrimitive.modelMatrix;
      } else {
        // 如果都没有，使用默认的ENU坐标系
        transform = Cesium.Transforms.eastNorthUpToFixedFrame(position);
      }
    }
    
    // 从变换矩阵中提取旋转部分
    const rotationMatrix = Cesium.Matrix4.getMatrix3(transform, new Cesium.Matrix3());
    
    // 定义模型坐标系中的轴向量
    const modelX = new Cesium.Cartesian3(axisLength, 0, 0); // 模型的X轴（红色）
    const modelY = new Cesium.Cartesian3(0, axisLength, 0); // 模型的Y轴（绿色）
    const modelZ = new Cesium.Cartesian3(0, 0, axisLength); // 模型的Z轴（蓝色）
    
    // 将模型坐标系的轴向量转换为世界坐标系
    const worldX = Cesium.Matrix3.multiplyByVector(rotationMatrix, modelX, new Cesium.Cartesian3());
    const worldY = Cesium.Matrix3.multiplyByVector(rotationMatrix, modelY, new Cesium.Cartesian3());
    const worldZ = Cesium.Matrix3.multiplyByVector(rotationMatrix, modelZ, new Cesium.Cartesian3());
    
    // 获取位置（如果提供了HPR，使用传入的position；否则从变换矩阵中提取）
    const axisPosition = hpr ? position : Cesium.Matrix4.getTranslation(transform, new Cesium.Cartesian3());
    
    // 计算轴线的终点位置
    const xEndPoint = Cesium.Cartesian3.add(axisPosition, worldX, new Cesium.Cartesian3());
    const yEndPoint = Cesium.Cartesian3.add(axisPosition, worldY, new Cesium.Cartesian3());
    const zEndPoint = Cesium.Cartesian3.add(axisPosition, worldZ, new Cesium.Cartesian3());
    
    // 创建X轴线（红色 - 模型的X轴方向）
    createPrimitiveLine(
      agentId + '_modelX', 
      [axisPosition, xEndPoint], 
      Cesium.Color.RED, 
      true
    );
    
    // 创建Y轴线（绿色 - 模型的Y轴方向）
    createPrimitiveLine(
      agentId + '_modelY', 
      [axisPosition, yEndPoint], 
      Cesium.Color.GREEN, 
      true
    );
    
    // 创建Z轴线（蓝色 - 模型的Z轴方向）
    createPrimitiveLine(
      agentId + '_modelZ', 
      [axisPosition, zEndPoint], 
      Cesium.Color.BLUE, 
      true
    );
    
    // console.log(`已为模型 ${agentId} 创建机体坐标系轴线（长度：${axisLength}米）`);
    // console.log(`红色X轴：模型前向，绿色Y轴：模型右向，蓝色Z轴：模型上向`);
    
  } catch (error) {
    console.error(`创建模型 ${agentId} 的机体坐标系轴线时出错:`, error);
  }
};

// 加载信干比、信噪比数据
const initCommonData = (message) => {
  const currentTime = Date.now();
  if (!message) {
    return
  }
  if (getRuntimeRelationAgentIds(message).some(isRuntimeAgentUnavailable)) {
    return;
  }

  if (!shouldUpdateData(message.srcAgent, currentTime)) {
    return;
  }
  store.commit('SET_commVerList', { key: message.srcAgent, value: message });
  commonDataMap.set(message.srcAgent, message);
  commRenderDirty = true;
  scheduleRuntimeFrameUpdate();
};

// 加载误码率、误帧率数据
const loadCustomFERBERData = async (message) => {
  if (!message) {
    return
  }
  if (getRuntimeRelationAgentIds(message).some(isRuntimeAgentUnavailable)) {
    return;
  }
  // if(!message.fer){
  //   return
  // }
  const currentTime = Date.now();
  if (!shouldUpdateData(message.srcAgent, currentTime)) {
    return;
  }
  store.commit('SET_commFERList', { key: message.srcAgent, value: message });
  commonDataFERMap.set(message.srcAgent, message);
  commFerRenderDirty = true;
  scheduleRuntimeFrameUpdate();
};
let lastExecutionTimeCustom = 0;
// 修改自定义信息的数据
const loadCustomData = async (message) => {
  if (!message) {
    return
  }
  const getCustomMessageAgentId = (data) => {
    const directId = data?.agentid ?? data?.agentId ?? data?.uildsrc ?? data?.mEntityid ?? data?.mSensorid;
    if (directId !== undefined && directId !== null && directId !== '') {
      return String(directId);
    }
    if (!Array.isArray(data?.elements)) return '';

    const agentElement = data.elements.find(item => {
      const name = String(item?.dataname ?? '').trim().toLowerCase();
      return ['agentid', 'agent_id', 'agentkey', 'agent_key', 'uildsrc', 'mentityid', 'msensorid'].includes(name);
    });
    const elementId = agentElement?.datacontent ?? agentElement?.resultinfo;
    return elementId !== undefined && elementId !== null && elementId !== '' ? String(elementId) : '';
  };
  const customAgentId = getCustomMessageAgentId(message);
  switch (message.messagecode) {
    case 0, 1, 2:
      // 0 ppi
      //1目标列表
      //2时域、频域
      break;
    case 3:
      if (message.elements[0].resultinfo !== 'invaild base dir') {
        store.commit('SET_sarRadaImg', message.elements[0].resultinfo);
      }
      break;
    case 5:
        //脉冲频率(侦察数据)
        store.commit('SET_scoutData', message);
      break;
    case 65537:
      store.commit('APPEND_terminalData', message);
      break;
    case 65536:
      store.commit('APPEND_terminalData', message);
    break;
    case 65535:
      var customData = new Map(store.getters.getCustomData || []);
      if (customAgentId) {
        customData.set(customAgentId, message);
      }
      store.commit('SET_customData', customData);
    break;
    default:
      break;
  }
  const messageElements = Array.isArray(message.elements) ? message.elements : [];
  if(messageElements.length > 0) {
    // 极化域、时域、频域等信息
    if (messageElements[0].datatype === 5) {
      const currentTime = Date.now();
      if (currentTime - lastExecutionTimeCustom < 300) {
        return;
      }
      lastExecutionTimeCustom = currentTime;
      store.commit('SET_scenePhasedRadarData', messageElements);
    } else {
      const currentTime = Date.now();
      if (!customAgentId || !shouldUpdateData(customAgentId, currentTime)) {
        return;
      }
      let agentData = customInfo.get(customAgentId);
      if (agentData !== undefined) {
        customInfoData.value[agentData] = message;
      } else {
        customInfoData.value.push(message);
        customInfo.set(customAgentId, customInfoData.value.length - 1);
      }
      customRenderDirty = true;
      scheduleRuntimeFrameUpdate();
    }
  }
};

// 修改感知域信息的数据
const loadDominPolygonData = async (message) => {
  if (!message) {
    return
  }
  if (isRuntimeAgentUnavailable(message.mSensorid)) {
    return;
  }
  const currentTime = Date.now();
  if (!shouldUpdateData(message.mSensorid, currentTime)) {
    return;
  }
  const infoKey = buildDomainInfoKey(message);
  let agentData = domainInfo.get(infoKey);
  if (agentData !== undefined) {
    domainPolyPosition.value[agentData] = message;
  } else {
    domainPolyPosition.value.push(message);
    agentData = domainPolyPosition.value.length - 1;
    domainInfo.set(infoKey, agentData);
  }
  domainInfo.set(String(message.mSensorid), agentData);
};

// 修改关系连接线的数据
const updateAgentRelationLine = async (message) => {
  const {
    isRemove,
    shouldUpdateRelation,
  } = classifyEchoRelationLifecycle(message);
  const relationAgentIds = getRuntimeRelationAgentIds(message);
  if (relationAgentIds.some(isRuntimeAgentUnavailable)) {
    // Delayed frames must not recreate a relation after either endpoint was
    // removed. Domain ownership is independent: removing an observer must not
    // delete an echo media owned by the other endpoint.
    return;
  }
  // A relation REMOVE closes only this observer link. The echo media itself
  // is closed by its empty polygon frame or by authoritative owner removal.
  // Deleting the shared domain here makes scanning sensors erase and recreate
  // an echo that another sensor is still perceiving.
  const currentTime = Date.now();
  // REMOVE 是权威生命周期消息，不能被关系更新节流挡住。
  if (shouldUpdateRelation && !shouldUpdateData(message.relationID, currentTime)) {
    return;
  }
  
  // 如果refershtype为2，则标记为需要删除
  if (isRemove) {
    const lineTypes = ['_friend', '_warning', '_danger', '_default'];
    // 检查并标记所有可能的关系线类型
    lineTypes.forEach(type => {
      const lineId = message.relationID + type;
      const line = primitiveModel.get(lineId);
      if (line) {
        store.commit('SET_EntityToRemove', { key: lineId, type: 'relation' });
        // 如果触发了删除，则把该实体的位置置空
        line.positions = [];
        return
        // 立即执行清理
        // checkAndRemoveInactiveEntities();
      }
    });
    
    // 从关系数组中移除
    if (relationMap.has(message.relationID)) {
      const index = relationMap.get(message.relationID);
      if (index >= 0 && index < relationPosition.value.length) {
        // 移除数组中的元素
        relationPosition.value.splice(index, 1);
        // 更新后续索引
        relationMap.forEach((value, key) => {
          if (value > index) {
            relationMap.set(key, value - 1);
          }
        });
        // 从map中删除该关系
        relationMap.delete(message.relationID);
      }
    }
    relationRenderDirty = true;
    scheduleRuntimeFrameUpdate();
    return;
  }
  
  // 正常更新关系数据
  let agentData = relationMap.get(message.relationID);
  if (agentData !== undefined) {
    relationPosition.value[agentData] = message;
  } else {
    relationPosition.value.push(message);
    relationMap.set(message.relationID, relationPosition.value.length - 1);
  }
  relationRenderDirty = true;
  scheduleRuntimeFrameUpdate();
};

// 清理数据
const cleanUpData = () => {
  posMapData.clear();
  agentPosition.value = [];
  relationMap.clear();
  relationPosition.value = [];
  domainInfo.clear();
  domainPolyPosition.value = [];
  domainDirtyKeys.clear();
  latestDomainSequence.clear();
  latestAgentSequence.clear();
  runtimeSensingSignaturesByAgent.clear();
  retiredRuntimeSensingSignatures.clear();
  positionStoreDirty = false;
  relationRenderDirty = false;
  customRenderDirty = false;
  commRenderDirty = false;
  commFerRenderDirty = false;
  predictionRenderDirty = false;
  workerTaskQueue.clear();
  lastWorkerTaskDropLogAt = 0;
  activeWorkerTasks.clear();
  pendingRuntimeInstanceRequests.clear();
  runtimeModelCreation.clear();
  latestRuntimePositionRevision.clear();
  runtimePositionRevision = 0;
  warnedInvalidRuntimePositions.clear();
  customInfo.clear();
  customInfoData.value = [];
  updateTimestamps.clear();
};

const pruneStaleRuntimeData = () => {
  const cutoff = Date.now() - UPDATE_TIMESTAMP_MAX_AGE;
  for (const [key, updatedAt] of updateTimestamps.entries()) {
    if (updatedAt < cutoff) {
      updateTimestamps.delete(key);
    }
  }
  for (const [key, renderedAt] of domainRenderTimestamps.entries()) {
    if (renderedAt < cutoff) {
      domainRenderTimestamps.delete(key);
    }
  }
};

// 增强版清理数据函数，专门清理感知域相关的所有数据
const cleanUpAllDomainData = () => {
  stopMotionSmoothing();
  console.log('开始清理socketRequest中的感知域数据...');
  
  // 1) 停止渲染与定时任务，防止清理过程中被重新创建
  try {
    detachRuntimeRenderLoop();
    stopRuntimeMaintenance();
  } catch (e) {
    console.warn('移除 preRender 监听器失败:', e);
  }
  
  // 2) 关闭 WebSocket 与终止所有 Worker
  try { closeWebsocket(); } catch (_e) { void _e; }
  store.commit('SET_heartBeat', 'CLOSED');
  if (worker) {
    try { worker.terminate(); } catch (_e) { void _e; }
    worker = null;
  }
  workers.forEach(w => { try { w.terminate(); } catch (_e) { void _e; } });
  workers = [];
  workerQueue.clear();
  resetRuntimeAsyncState();
  
  // 3) 清理基本数据与各类感知域缓存
  cleanUpData();
  domainMapData.clear();
  domainDirtyKeys.clear();
  domainRenderTimestamps.clear();
  positionDataMap.clear();
  predictTrajMap.clear();
  commVerList.clear();
  commFERList.clear();
  
  // 4) 清理 Vuex 中的相关数据（通信/自定义/侦察/场景等）
  try {
    store.commit('CLEAR_sensorInfoData');
    store.commit('CLEAR_commVerList');
    store.commit('CLEAR_commFERList');
    store.commit('CLEAR_stepSizeTimeData');
    store.commit('CLEAR_allAgentPosition');
    store.commit('CLEAR_customData');
    store.commit('CLEAR_terminalData');
    store.commit('CLEAR_scoutData');
    store.commit('CLEAR_scenePhasedRadarData');
    store.commit('CLEAR_sarRadaImg');
    store.commit('CLEAR_SNRSINRMap');
    store.commit('CLEAR_FERBERMap');
  } catch (e) {
    console.warn('清理 Vuex 相关数据时出现问题:', e);
  }
  
  // 5) 有针对性地移除 socketRequest 创建的 primitives
  try {
    const pointPrimitives = store.getters.getPointPrimitiveColl;
    const linePrimitives = store.getters.getLinePrimitiveColl;
    const labelPrimitives = store.getters.getLabelPrimitiveColl;
    const iconPrimitives = store.getters.getBillboardCollection;
    const otherPrimitives = store.getters.getPrimitiveColl;
    const primitiveMap = store.getters.getPrimitiveModel;
    
    if (primitiveMap && primitiveMap.size > 0) {
      const domainKeywords = ['EXPLOSION', 'DETECTION', 'SUPRESSOR', 'ECHOSENSE', 'SHOCKWAVE', '__COMM___', '_INFRARED'];
      const relationKeywords = ['_friend', '_warning', '_danger', '_default'];
      const trajectoryKeywords = ['_dashedLine', '_prediction', '_DashedFERLine'];
      const dialogKeywords = ['dialogPosition', 'rangeCircle'];
      const axisKeywords = ['_modelX', '_modelY', '_modelZ'];
      
      for (const [key, primitive] of primitiveMap.entries()) {
        const match = (
          domainKeywords.some(k => key.includes(k)) ||
          relationKeywords.some(k => key.includes(k)) ||
          trajectoryKeywords.some(k => key.includes(k)) ||
          dialogKeywords.some(k => key.includes(k)) ||
          axisKeywords.some(k => key.includes(k))
        );
        if (!match) continue;
        
        try {
          if (linePrimitives && linePrimitives.contains && linePrimitives.contains(primitive)) {
            linePrimitives.remove(primitive);
          } else if (labelPrimitives && labelPrimitives.contains && labelPrimitives.contains(primitive)) {
            labelPrimitives.remove(primitive);
          } else if (pointPrimitives && pointPrimitives.contains && pointPrimitives.contains(primitive)) {
            pointPrimitives.remove(primitive);
          } else if (iconPrimitives && iconPrimitives.contains && iconPrimitives.contains(primitive)) {
            iconPrimitives.remove(primitive);
          } else if (otherPrimitives && otherPrimitives.contains && otherPrimitives.contains(primitive)) {
            otherPrimitives.remove(primitive);
          } else if (window.$viewer?.scene?.primitives?.contains(primitive)) {
            window.$viewer.scene.primitives.remove(primitive);
          }
          if (typeof primitive.destroy === 'function') {
            primitive.destroy();
          }
        } catch (remErr) {
          console.warn(`移除 primitive 失败 (${key}):`, remErr);
        }
        
        try {
          primitiveMap.delete(key);
          store.commit('REMOVE_PrimitiveModel', key);
          store.commit('REMOVE_ModelCampColor', key);
        } catch (mapErr) {
          console.warn(`更新 primitive 存储失败 (${key}):`, mapErr);
        }
      }
    }
    try { window.$viewer?.scene?.requestRender?.(); } catch (_e) { void _e; }
  } catch (e) {
    console.warn('清理 socketRequest primitives 时异常:', e);
  }
  
  // 6) 重置计数器与变量
  agentPositionCount = 0;
  lastExecutionTimeCustom = 0;
  lastExecutionTime = 0;
  lastFERKey.value = null;
  lastMapKey.value = null;
  lastPackindex.value = null;
  console.log('socketRequest 清理完成');
};

// 修改位置数据
const loadMapOrArrayData = async (data, sequence = 0) => {
  const currentTime = Date.now();
  const incomingSequence = Number(sequence) || 0;
  let changed = false;
  data.forEach(message => {
    const normalizedMessage = normalizePositionRuntimeStatus(message);
    const uildsrc = normalizedMessage.uildsrc;
    const normalizedId = String(uildsrc ?? '').trim();
    const lastSequence = latestAgentSequence.get(uildsrc) || 0;
    const frameAction = classifyRuntimeEntityPositionFrame(normalizedMessage, {
      authoritativeRemoved: removedRuntimeAgentIds.has(normalizedId),
      wasResolved: resolvedRuntimeAgentIds.has(normalizedId),
      incomingSequence,
      lastSequence,
    });
    if (frameAction === 'stale' || frameAction === 'blocked') {
      return;
    }
    if (frameAction === 'remove') {
      if (incomingSequence > 0) {
        latestAgentSequence.set(uildsrc, incomingSequence);
      }
      removeRuntimeAgentByLifecycle(normalizedId);
      return;
    }
    if (frameAction === 'await-lifecycle') {
      // Preserve only a first-ever unresolved startup placeholder. Once a
      // valid position has been observed, bClear follows the remove branch.
      if (incomingSequence > 0) {
        latestAgentSequence.set(uildsrc, incomingSequence);
      }
      return;
    }
    if (updateRuntimeAttachmentOwnership(normalizedMessage)) {
      if (incomingSequence > 0) {
        latestAgentSequence.set(uildsrc, incomingSequence);
      }
      return;
    }
    resolvedRuntimeAgentIds.add(normalizedId);
    if (incomingSequence > 0) {
      latestAgentSequence.set(uildsrc, incomingSequence);
    }
    const forcePositionUpdate = normalizedMessage.isCrashed || isZeroImpactPosition(normalizedMessage);
    if (!forcePositionUpdate && !shouldUpdateData(uildsrc, currentTime)) {
      return;
    }
    let agentData = posMapData.get(uildsrc);
    if (agentData !== undefined) {
      agentPosition.value[agentData] = normalizedMessage;
    } else {
      agentPosition.value.push(normalizedMessage);
      posMapData.set(uildsrc, agentPosition.value.length - 1);
    }
    changed = true;
  });
  if (changed) {
    positionStoreDirty = true;
    // 数据到达后直接调度一次合帧更新，避免渲染监听生命周期异常造成画面停滞。
    scheduleRuntimeFrameUpdate();
  }
};

// 判断是否需要更新数据
const shouldUpdateData = (uildsrc, currentTime) => {
  const lastUpdateTime = updateTimestamps.get(uildsrc);
  const primitiveCount = typeof primitiveModel?.size === 'number'
    ? primitiveModel.size
    : (Number(primitiveModel?.length) || 0);
  const minInterval = primitiveCount > 3000 ? 200 : (primitiveCount > 500 ? 100 : 0);
  if (minInterval > 0 && lastUpdateTime && (currentTime - lastUpdateTime < minInterval)) {
    return false;
  }
  // 更新时间戳
  updateTimestamps.set(uildsrc, currentTime);
  return true;
};

// 存储每个 posItem.uildsrc 的位置数据
const positionDataMap = new Map();

const removeTrajectoryLinesByPrefix = (idPrefix) => {
  if (!idPrefix) return;
  const primitiveEntries = Array.from(primitiveModel.entries());
  for (const [key, primitive] of primitiveEntries) {
    if (!key.startsWith(idPrefix)) continue;
    try {
      if (linePrimitive?.contains?.(primitive)) {
        linePrimitive.remove(primitive);
      } else if (window.$viewer?.entities?.contains?.(primitive)) {
        window.$viewer.entities.remove(primitive);
      } else {
        primitive.show = false;
      }
    } catch {
      if (primitive) {
        primitive.show = false;
      }
    }
    store.commit('REMOVE_PrimitiveModel', key);
  }
};

// 绘制轨迹线段的函数
const drawTrajectoryLine = (idTime, positions, isShow) => {
  try {
    //使用RDP算法对轨迹进行抽稀
    const simplifiedPositions = simplify(positions, 0.001, true); // 0.001 是 epsilon 值，可以根据需要调整

    // 将简化后的位置转换为 Cesium.Cartesian3
    const cesiumPositions = simplifiedPositions.map(pos =>
      Cesium.Cartesian3.fromDegrees(pos.x, pos.y, pos.z)
    );
    const renderPositions = liftLinePositionsAboveTerrain(cesiumPositions);
    const lineId = idTime + new Date().getTime();
    if(!linePrimitive) {
      linePrimitive = window.$viewer.scene.primitives.add(new Cesium.PolylineCollection());
      linePrimitive.disableDepthTestDistance = LINE_DEPTH_DISABLE_DISTANCE;
    }
    // 绘制线段
    const polyline = linePrimitive.add({
      positions: renderPositions,
      width: 2.0,
      material: Cesium.Material.fromType('Color', {
        color: Cesium.Color.fromCssColorString('#6A1B9A')
      }),
      id: lineId,
      show: isShow
    });
    store.commit('SET_PrimitiveModel', { key: lineId, value: polyline });
    // 删除该idTime的数据
    positionDataMap.delete(idTime);
  } catch (error) {
    console.error('Error drawing trajectory line:', error);
  }
}
let agentPositionCount = 0
// 改变 agent 位置的函数
const updateAgentPosition = async () => {
  for (let i = 0; i < agentPosition.value.length; i++) {
    const posItem = agentPosition.value[i];
    if (posItem.needsUpdate) {
      const skipIndependentTrail = isAttachedChildPosition(posItem);
      handlePosition(posItem);
      const lineTypeList = store.getters.getLineTypesShowList;
      const isShow = lineTypeList.includes('11');
      const idTime = posItem.uildsrc + '_dashedLine';
      posItem.needsUpdate = false;
      if (skipIndependentTrail) {
        positionDataMap.delete(idTime);
        if (!attachedTrailCleanedIds.has(idTime)) {
          removeTrajectoryLinesByPrefix(idTime);
          attachedTrailCleanedIds.add(idTime);
        }
        continue;
      }
      agentPositionCount++
      // 前几个包只用于快速刷新实体位置，轨迹线稍后再开始累积。
      if(agentPositionCount >= 5) {
        // 获取或初始化位置数组
        let positions = positionDataMap.get(idTime);
        if (!positions) {
          positions = [];
          positionDataMap.set(idTime, positions);
        }

        // 记录新位置（过滤无效经纬度）
        const lon = Number(posItem.PARAM_longitude);
        const lat = Number(posItem.PARAM_latitude);
        const alt = Number(posItem.PARAM_amsl);
        if (!Number.isFinite(lon) || !Number.isFinite(lat) || lon === 0 || lat === 0) {
          continue;
        }
        const newPosition = { x: lon, y: lat, z: alt };
        positions.push(newPosition);

        // 如果记录了 100 次，使用 RDP 算法进行抽稀并绘制线段
        if (positions.length >= 100) {
          drawTrajectoryLine(idTime, positions, isShow);
        }
      }
    }
  }
}

// 改变关系连接线的函数
const updateRelationLinePosition = async () => {
  for (let i = 0; i < relationPosition.value.length; i++) {
    agentRelationDraw(relationPosition.value[i]);
  }
};

// 循环自定义信息数组调用改变自定义信息的函数
const updateCustomInfoData = async () => {
  for (let i = 0; i < customInfoData.value.length; i++) {
    customInfoEmits(customInfoData.value[i]);
  }
};

// 循环感知域信息数组调用改变感知域位置的函数
const updateDomainPolygonPosition = async () => {
  // 使用感知域信息数组调用改变感知域位置
  // for (let i = 0; i < domainPolyPosition.value.length; i++) {
  //   polygonInfo(domainPolyPosition.value[i]);
  // }
  if (domainDirtyKeys.size === 0) {
    return;
  }
  const currentTime = Date.now();
  let processed = 0;
  for (const key of Array.from(domainDirtyKeys)) {
    const lastRenderAt = domainRenderTimestamps.get(key) || 0;
    if (currentTime - lastRenderAt < DOMAIN_RENDER_MIN_INTERVAL) {
      continue;
    }
    const value = domainMapData.get(key);
    domainDirtyKeys.delete(key);
    if (value) {
      domainRenderTimestamps.set(key, currentTime);
      polygonInfo(value);
    }
    processed += 1;
    if (processed >= DOMAIN_UPDATE_MAX_PER_FRAME) {
      break;
    }
  }
};

//加载非己方目标的模型
const initNotIffModel = async (dstInstance, position) => {
  if (!position || isRuntimeAgentUnavailable(dstInstance?.agentId)) return;
  let hpr = new Cesium.HeadingPitchRoll(40, Cesium.Math.toRadians(90), 0);
  let orientation = Cesium.Transforms.headingPitchRollToFixedFrame(position, hpr);
  try {
    const loadedModel = await Cesium.Model.fromGltfAsync({
        url: '/module/Unknow.glb',
        id: dstInstance.agentId,
        name: 'agentKeyModel',
        modelMatrix: orientation,
        minimumPixelSize: 12,
        maximumScale: 20000,
      });
    if (isRuntimeAgentUnavailable(dstInstance.agentId)) {
      loadedModel.destroy?.();
      return;
    }
    const model = window.$viewer.scene.primitives.add(loadedModel);
    store.commit('SET_PrimitiveModel', { key: dstInstance.agentId, value: model });
  } catch (error) {
    console.error('Error initializing model:', error);
  }
}

// 定义生成圆形边界点的函数
function generateCirclePoints (centerCartesian, radius, numPoints) {
  // 将 Cartesian3 转换为 Cartographic
  let centerCartographic = Cesium.Ellipsoid.WGS84.cartesianToCartographic(centerCartesian);
  let centerLongitude = Cesium.Math.toDegrees(centerCartographic.longitude);
  let centerLatitude = Cesium.Math.toDegrees(centerCartographic.latitude);

  // 生成圆形边界点
  let positions = [];
  for (let i = 0; i < numPoints; i++) {
    let angle = (i / numPoints) * Cesium.Math.TWO_PI;
    let x = centerLongitude + (radius / 111319.9) * Math.cos(angle); // 将米转换为度数
    let y = centerLatitude + (radius / 111319.9) * Math.sin(angle);
    let point = Cesium.Cartesian3.fromDegrees(x, y);
    positions.push(point);
  }
  positions.push(positions[0]); // 闭合圆形
  return positions;
}

// 信干比信噪比数据处理
const loadSNRSINRData = () => {
  commonDataMap.forEach((value) => {
    let mapKey = value.srcAgent + '/' + value.dstAgent;
    let mapArray = commVerList.get(mapKey) || [];
    if (mapKey === lastMapKey.value) {
      if (value.packindex === lastPackindex.value) {
        mapArray.push(value);
      } else {
        lastPackindex.value = value.packindex;
        mapArray = [value];
      }
    } else {
      lastMapKey.value = mapKey;
      mapArray = [value];
    }
    commVerList.set(mapKey, mapArray);
    store.commit('SET_SNRSINRMap', commVerList);
  });
}

//FER和BER数据加载
const loadFERBERData = () => {
  const lineTypeList = store.getters.getLineTypesShowList;
  const isShow = lineTypeList.includes('13');
  commonDataFERMap.forEach(async (value) => {
    // 判断误码率是否存在，不存在则创建或改变通信链路的位置，存在则改变误码率的值并删除虚线
    if (value.fer) {
      // 删除虚线
      let line = primitiveModel.get(value.srcAgent + value.dstAgent + '_DashedFERLine');
      if (line) {
        linePrimitive.remove(line);
      }
      let mapKey = value.srcAgent + '/' + value.dstAgent;
      let mapArray = commFERList.get(mapKey) || [];
      if (mapKey === lastFERKey.value) {
        mapArray.push(value);
      } else {
        lastFERKey.value = mapKey;
        mapArray = [value];
      }
      commFERList.set(mapKey, mapArray);
      store.commit('SET_FERBERMap', commFERList);
    } else {
      // 使用 primitive 创建一条虚线，连接 srcAgent 和 dstAgent
      let srcInstance = primitiveModel.get(value.srcAgent);
      let dstAgentInstance = primitiveModel.get(value.dstAgent);
      if (!srcInstance) {
        return;
      }
      if (!dstAgentInstance) {
        return;
      }
      // 获取模型的世界坐标
      const srcPosition = Cesium.Matrix4.getTranslation(srcInstance.modelMatrix, new Cesium.Cartesian3());
      const dstPosition = Cesium.Matrix4.getTranslation(dstAgentInstance.modelMatrix, new Cesium.Cartesian3());
      if (srcInstance && dstAgentInstance) {
        // 获取创建的虚线
        let lineId = value.srcAgent + value.dstAgent + '_DashedFERLine'
        let line = primitiveModel.get(lineId);
        const renderPositions = liftLinePositionsAboveTerrain([srcPosition, dstPosition]);
        if (line) {
          line.positions = renderPositions;
        } else {
          // 使用 primitive 创建一条虚线
          const polyline = linePrimitive.add({
            positions: renderPositions,
            width: 2,
            id: lineId,
            show: isShow,
            material: Cesium.Material.fromType('PolylineDash', {
              color: Cesium.Color.YELLOW,
              gapColor: Cesium.Color.TRANSPARENT, // 虚线间隔的颜色
            }),
          });
          store.commit('SET_PrimitiveModel', { key: lineId, value: polyline });
        }
      }
    }
  });
}

//自定义参数绘制航程
const customInfoEmits = (value) => {
  // 参数为数组，遍历数组
  if (value.elements.length > 0) {
    // if(value.elements[0].datatype == 5){
    //   store.commit('SET_scenePhasedRadarData', value.elements);
    //   return
    // }
    // 获取实体
    let primitiveModel = store.getters.getPrimitiveModel;
    let entity = primitiveModel.get(value.agentid)
    if (!entity) {
      return
    }
    //获取到primitive中的模型实体的位置
    let _entityInstance = store.getters.getInitInstance.get(value.agentid) // 未使用，加下划线前缀
    let color = Cesium.Color.RED
    let circle = primitiveModel.get(value.agentid + 'rangeCircle');
    for (const element of value.elements) {
      // 根据_截取name，获取_后面的值，判断如果为Draw则进行绘制
      let name = element.dataname.split('_')
      if (name[1] === 'Draw') {
        //获取到绘制的数据，element.datacontent为半径，使用线段绘制一个圆形
        let position = Cesium.Matrix4.getTranslation(entity.modelMatrix, new Cesium.Cartesian3());
        if (!circle) {
          // 生成圆形点
          let circlePoints = generateCirclePoints(position, Number(element.datacontent), 99);
          createPrimitiveLine(value.agentid + 'rangeCircle', circlePoints, color, true);
        }
      } else {
        let circle = primitiveModel.get(value.agentid + 'rangeCircle');
        if (element.datacontent === '地对地武器') {
          color = Cesium.Color.fromCssColorString('#A67D3D') // 设置轮廓颜色为棕色#A67D3D
          //如果圆存在则改变圆的颜色
          if (circle) {
            circle.material.uniforms.color = color
          }
        } else if (element.datacontent === '对海武器') {
          color = Cesium.Color.fromCssColorString('#ff6699')
          //如果圆存在则改变圆的颜色
          if (circle) {
            circle.material.uniforms.color = color
          }
        } else if (element.datacontent === '航程') {
          color = Cesium.Color.fromCssColorString('#f9ff00') // 设置轮廓颜色为红色#FF0000
          //如果圆存在则改变圆的颜色
          if (circle) {
            circle.material.uniforms.color = color
          }
        }
      }
    }
  }
}

// 定义函数来计算终点(轴线)
function computeDestinationPoint (lon, lat, distance, bearing) {
  const radius = 6371000; // 地球半径，单位为米
  const δ = distance / radius; // 距离转换为地球弧度
  const θ = Cesium.Math.toRadians(bearing); // 方位角转换为弧度

  const φ1 = Cesium.Math.toRadians(lat); // 初始纬度
  const λ1 = Cesium.Math.toRadians(lon); // 初始经度

  const φ2 = Math.asin(Math.sin(φ1) * Math.cos(δ) + Math.cos(φ1) * Math.sin(δ) * Math.cos(θ));
  const λ2 = λ1 + Math.atan2(Math.sin(θ) * Math.sin(δ) * Math.cos(φ1), Math.cos(δ) - Math.sin(φ1) * Math.sin(φ2));

  const newLat = Cesium.Math.toDegrees(φ2);
  const newLon = Cesium.Math.toDegrees(λ2);
  return { lon: newLon, lat: newLat };
}

// 计算并生成轴线的点数组
function _generateAxisPoints (lon, lat, distance, azimuth) {
  let points = [];
  let endPoint = computeDestinationPoint(lon, lat, distance, azimuth);
  points.push(Cesium.Cartesian3.fromDegrees(lon, lat));
  points.push(Cesium.Cartesian3.fromDegrees(endPoint.lon, endPoint.lat));
  return points;
}

// 预测轨迹
const handleDrawPredictTrajectory = () => {
  try {
    // 循环预测轨迹的map，获取到预测轨迹的数据并在地图上绘制该条线段，如果存在时更新，不存在时创建
    predictTrajMap.forEach((value) => {
      let line = primitiveModel.get(value.handlekey + '_prediction');
      // 把value.prejudmentline转换为Cartesian3数组
      const cartesian3Array = value.prejudmentline.map(point => {
        return Cesium.Cartesian3.fromDegrees(point.PARAMLongitude, point.PARAMLatitude, point.PARAMAmsl);
      });
      // 获取颜色 - 使用固定的预测轨迹线颜色
      const color = Cesium.Color.fromCssColorString('#BF360C'); // 暗橙色 - 预测轨迹线

      if (line) {
        if (!line.material) {
          return
        }
        line.material.uniforms.color = color;
        line.positions = liftLinePositionsAboveTerrain(cartesian3Array);
      } else {
        const lineTypeList = store.getters.getLineTypesShowList;
        const isShow = lineTypeList.includes('17');
        // 创建预测轨迹，数据格式为数组，数组中为PARAMAmsl: 22.5, PARAMLatitude: 23.216670171934965, PARAMLongitude: 113.4430005451261，颜色为value.clB, clG, clR
        createPrimitiveLine(value.handlekey + '_prediction', cartesian3Array, color, isShow);
      }
    });
  } catch (error) {
    console.error('Error drawing predicted trajectory:', error);
  }
}
let agentMap = new Map();
// 添加API调用限制和缓存管理
const MAX_CONCURRENT_REQUESTS = 5; // 最大并发请求数
let currentRequests = 0;
const requestQueue = [];
const failedRequests = new Set(); // 记录失败的请求，避免重复请求

// API调用限制器
const apiCallLimiter = async (apiCall) => {
  return new Promise((resolve, reject) => {
    const executeCall = async () => {
      // 检查全局暂停状态
      if (failedRequests.has('GLOBAL_PAUSE')) {
        reject(new Error('API调用已暂停，失败率过高'));
        return;
      }
      
      if (currentRequests >= MAX_CONCURRENT_REQUESTS) {
        // 如果并发数超限，加入队列等待
        requestQueue.push(executeCall);
        return;
      }
      
      currentRequests++;
      API_CALL_STATS.totalCalls++;
      
      try {
        const result = await apiCall();
        API_CALL_STATS.successCalls++;
        resolve(result);
      } catch (error) {
        API_CALL_STATS.failedCalls++;
        reject(error);
      } finally {
        currentRequests--;
        // 处理队列中的下一个请求
        if (requestQueue.length > 0) {
          const nextCall = requestQueue.shift();
          setTimeout(nextCall, 100); // 短延时避免过于频繁
        }
      }
    };
    
    executeCall();
  });
};

// 基于MATLAB算法的立体感知域创建函数
const createMatlabBasedSensor = async (centerLon, centerLat, centerHeight, sensorInfo, agentId, color, id, dazm, dpch) => {
  try {
    if (isRuntimeAgentUnavailable(id)) {
      return null;
    }
    // 检查是否是失败的请求，避免重复尝试
    if (failedRequests.has(id)) {
      console.warn(`跳过失败的agent请求: ${id}`);
      return null;
    }
    
    let posItem = agentPosition.value.find(item => item.uildsrc === id);
    let agentData = agentMap.get(id);
    
    if (!agentData) {
      try {
        // 使用API调用限制器
        const res = await apiCallLimiter(() => getAgentByAgentId({ agentId: id }));
        
        if (res.code === 200) {
          agentData = res.data;
          agentMap.set(id, res.data);
          // console.log(`成功获取agent数据: ${id}`);
        } else {
          // console.error('获取agent数据失败:', res.message);
          failedRequests.add(id); // 标记为失败请求
          return;
        }
      } catch (error) {
        console.error(`API调用失败 (${id}):`, error);
        failedRequests.add(id); // 标记为失败请求
        // 如果是网络错误，等待一段时间后从失败列表移除，允许重试
        if (error.message === 'Network Error' || error.code === 'ERR_NETWORK') {
          setTimeout(() => {
            failedRequests.delete(id);
          }, 30000); // 30秒后允许重试
        }
        return null;
      }
    }
    
    let orient = agentData.fldmds[0].orient;
    let flmdPitch = 0
    if(orient === -1) {
      // 如果orient为-1，朝向朝下，则俯仰角为-80.15度，因为返回的pitch是-90度，再加上偏移的90度的基础上再加上-80.15显示才会朝向下方
      flmdPitch = -80.15
    }
    // 从感知域信息中提取参数
    const x = 0, y = 0, z = 0; // 相对坐标原点
    // 从感知域信息中提取姿态角参数
    const roll = sensorInfo.PARAM_wave_direction_roll || posItem.PARAM_roll;
    const pitch = sensorInfo.PARAM_wave_direction_pitch + 90 + flmdPitch;
    // const pitch = 90;
    const yaw = posItem.PARAM_yaw - sensorInfo.PARAM_wave_direction_azimuth;
    // 方位角范围计算
    const azimuthCenter = Cesium.Math.toRadians(sensorInfo.PARAM_wave_direction_azimuth);
    // 优弧和劣弧
    let totalAngle = dazm; // 总角度范围
    let azi1 = azimuthCenter - (totalAngle / 2);
    let azi2 = azimuthCenter + (totalAngle / 2);

    // 俯仰角范围
      // 俯仰角范围计算（假设传感器参数中包含俯仰范围）；因为坐标轴不一致所以需要给俯仰角添加90度
    const elevationCenter =  sensorInfo.PARAM_wave_direction_pitch + 90; // 俯仰角中心（假设传感器参数中包含俯仰角度）
    const elevationRange = dpch;
    // 计算俯仰角范围
    // 俯仰角范围的下限
    const ele1 = elevationCenter - (elevationRange / 2);// 下限
    // 俯仰角范围的上限
    const ele2 = elevationCenter + (elevationRange / 2);
    
    // 半径范围（处理大半径值）
    const r1 = sensorInfo.PARAM_min_radius || Math.max(2, Math.floor(sensorInfo.PARAM_wave_direction_radius * 0.01)); // 半径的1%作为最小值
    const r2 = sensorInfo.PARAM_wave_direction_radius;
    
    // // 计算变换矩阵
    const modelPrimitive = store.getters.getPrimitiveModel.get(id);
    let transform
    if (modelPrimitive && modelPrimitive.modelMatrix) {
      transform = Cesium.Matrix4.clone(modelPrimitive.modelMatrix);
    }
        
    // 孔径角度（根据实际感知域类型调整）
    const aparture = 20;
    if (isRuntimeAgentUnavailable(id)) {
      return null;
    }
    sensingVolume(x, y, z, roll, pitch, yaw, r1, r2, azimuthCenter, elevationCenter, aparture, azi1, azi2, ele1, ele2, id, transform, agentId, color,totalAngle);
    tagDomainPrimitive(store.getters.getPrimitiveModel.get(agentId), sensorInfo);
    
  } catch (error) {
    console.error('创建基于MATLAB算法的立体感知域失败:', error);
    return null;
  }
};

// 感知域绘制函数
const sensingVolume = (x, y, z, roll, pitch, yaw, r1, r2, azimuthCenter, elevationCenter, aperture, azi1, azi2, ele1, ele2, id, transform, agentId, color, totalAngle) => {
    // 检查是否已存在primitive
    let primitive = store.getters.getPrimitiveModel.get(agentId);
    
    // 使用共享的计算函数
    const { rotatedVertices, allFaces } = calculateSensorVertices(
        x, y, z, roll, pitch, yaw, r1, r2, 
        azimuthCenter, elevationCenter, aperture, 
        azi1, azi2, ele1, ele2, id, transform, totalAngle
    );

    if (primitive) {
         const geometry = new Cesium.Geometry({
        attributes: {
            position: new Cesium.GeometryAttribute({
                componentDatatype: Cesium.ComponentDatatype.DOUBLE,
                componentsPerAttribute: 3,
                values: new Float64Array(rotatedVertices.flat())
            })
        },
        indices: new Uint16Array(allFaces.flat()),
        primitiveType: Cesium.PrimitiveType.TRIANGLES
    });
    
    geometry.boundingSphere = Cesium.BoundingSphere.fromVertices(new Float64Array(rotatedVertices.flat()));
    
    // 保留原始的外观设置
    const appearance = primitive.appearance || new Cesium.PerInstanceColorAppearance({
        translucent: true,
        closed: true
    });
    
    // 创建新的几何体实例
    const instance = new Cesium.GeometryInstance({
        geometry: geometry,
        attributes: {
            color: primitive.geometryInstances?.attributes?.color || 
                 Cesium.ColorGeometryInstanceAttribute.fromColor(color)
        },
        id: agentId
    });
    
    // 更新 Primitive
    primitive.geometryInstances = instance;
    primitive.appearance = appearance;
    primitive.modelMatrix = transform; // 更新变换矩阵

    // 强制重新创建渲染资源
    // primitive._createVertexArray = undefined;
    // primitive._createRenderStates = undefined;
    // primitive._shaderProgram = undefined;
    } else {
        // 只有在不存在时才创建新的primitive
        primitive = createPrimitive(rotatedVertices, allFaces, agentId, color, transform, id);
        window.$viewer.scene.primitives.add(primitive);
        store.commit('SET_PrimitiveModel', { key: agentId, value: primitive });
    }    
};

// 扇区分割函数
function generateNonOverlappingSectors (azimuthCenter, aperture, azi1, azi2, elevationCenter, ele1, ele2, totalAngle) {
    const sectors = [];
    // ===== 1. 方位角切分 =====
    const totalAzimuth = totalAngle;
    const azimuthSectorCount = Math.max(1, Math.round(totalAzimuth / aperture));
    const azimuthStep = totalAzimuth / azimuthSectorCount;
    
    // ===== 2. 俯仰角切分 =====
    const totalElevation = ele2 - ele1;
    const elevationSectorCount = Math.max(1, Math.round(totalElevation / aperture));
    const elevationStep = totalElevation / elevationSectorCount;
    // ===== 3. 双重循环生成扇区 =====
    // 方位角循环
    for (let i = 0; i < azimuthSectorCount; i++) {
      let azStart, azEnd;
      azStart = azi1 + i * azimuthStep;
      azEnd = azStart + azimuthStep;
      for (let j = 0; j < elevationSectorCount; j++) {
          const elStart = ele1 + j * elevationStep;
          const elEnd = elStart + elevationStep;
          sectors.push({
              // 方位角信息
              azStart: azStart,
              azEnd: azEnd,
              azCenter: (azStart + azEnd) / 2,
              azRange: azimuthStep,
              
              // 俯仰角信息
              elStart: elStart,
              elEnd: elEnd ,
              elCenter: (elStart + elEnd) / 2,
              elRange: elevationStep,
              
              // 组合ID（用于去重）
              id: `az${i}_el${j}`
          });
      }
    }

    // ===== 4. 特殊处理 =====
    // 处理跨越0°的扇区
    const normalizedSectors = sectors.map(sector => {
        if (sector.azStart > sector.azEnd) {
            return {
                ...sector,
                azEnd: sector.azEnd + 360
            };
        }
        return sector;
    });

    // ===== 5. 去重 =====
    const uniqueSectors = [];
    const seen = new Set();
    
    normalizedSectors.forEach(sector => {
        if (!seen.has(sector.id)) {
            seen.add(sector.id);
            uniqueSectors.push(sector);
        }
    });
    
    return uniqueSectors;
}

// 创建primitive的封装函数
function createPrimitive (vertices, faces, agentId, color, transform) {
    const positionAttribute = new Cesium.GeometryAttribute({
        componentDatatype: Cesium.ComponentDatatype.DOUBLE,
        componentsPerAttribute: 3,
        values: new Float64Array(vertices.flat())
    });
    
    const geometry = new Cesium.Geometry({
        attributes: { position: positionAttribute },
        indices: new Uint16Array(faces.flat()),
        primitiveType: Cesium.PrimitiveType.TRIANGLES
    });
    
    geometry.boundingSphere = Cesium.BoundingSphere.fromVertices(new Float64Array(vertices.flat()));
    
    const instance = new Cesium.GeometryInstance({
        geometry: geometry,
        attributes: { color: Cesium.ColorGeometryInstanceAttribute.fromColor(color) },
        id: agentId
    });
    
    const primitive = new Cesium.Primitive({
        geometryInstances: instance,
        appearance: new Cesium.PerInstanceColorAppearance({
            translucent: true,
            closed: true
        }),
        modelMatrix: transform
    });
  
    return primitive;
}

const isDomainLineVisible = (waveUsage) => {
  const lineTypeList = store.getters.getLineTypesShowList || [];
  return lineTypeList.includes(String(waveUsage));
};

// 计算单个顶点函数
const senseVolumeOne = (roll, pitch, yaw, aparture, r1, r2, id, transform, azm, azx, elm, elx) => {

    let az0 = azm + azx
    let azn = azm - azx
    let el0 = degToRad(elm + elx);
    let eln = degToRad(elm - elx);
    
    // 旋转得到两条
    let eleAxis = [0, 1, 0]; // Y轴旋转
    let vplus1 = rotatePointVector([r1, 0, 0], eleAxis, el0);
    let vplus2 = rotatePointVector([r2, 0, 0], eleAxis, el0);

    let vminus1 = rotatePointVector([r1, 0, 0], eleAxis, eln);
    let vminus2 = rotatePointVector([r2, 0, 0], eleAxis, eln);

    let aziAxis = [0, 0, 1]; // Z轴旋转
    let v1 = rotatePointVector(vplus1, aziAxis, az0);
    let v2 = rotatePointVector(vplus2, aziAxis, az0);
    // createVolumeEdge(roll, pitch, yaw, v1, v2, id,transform,1); // 创建边线
    let v3 = rotatePointVector(vminus1, aziAxis, az0);
    let v4 = rotatePointVector(vminus2, aziAxis, az0);
    // createVolumeEdge(roll, pitch, yaw, v3, v4, id,transform,2); // 创建边线
    let v5 = rotatePointVector(vplus1, aziAxis, azn);
    let v6 = rotatePointVector(vplus2, aziAxis, azn);
    // createVolumeEdge(roll, pitch, yaw, v5, v6, id,transform,3); // 创建边线
    let v7 = rotatePointVector(vminus1, aziAxis, azn);
    let v8 = rotatePointVector(vminus2, aziAxis, azn);
    // createVolumeEdge(roll, pitch, yaw, v7, v8, id,transform,4); // 创建边线

    let vertices = [v1, v2, v3, v4, v5, v6, v7, v8];
    let faces = [[4, 5, 7],[4, 7, 6],
                 [0, 4, 6],[0, 6, 2],
                 [1, 3, 7],[1, 7, 5],
                 [2, 6, 7],[2, 7, 3],
                 [0, 1, 5],[0, 5, 4]
                ];
  return [vertices, faces];
};

// 辅助函数：角度转弧度
const degToRad = (deg) => deg * Math.PI / 180;

// 绕点向量旋转 (未使用，保留备用)
const rotatePointVector = (v, axis, theta) => {
  return rotatePoint(v[0], v[1], v[2], axis[0], axis[1], axis[2], theta);
};

// 欧拉角旋转实现（Roll-Pitch-Yaw）
const rotateByRPY = (x, y, z, roll, pitch, yaw) => {
  // 验证输入角度值
  if (!isFinite(roll) || !isFinite(pitch) || !isFinite(yaw)) {
    console.warn('旋转角度包含无效值:', { roll, pitch, yaw });
    return [x, y, z]; // 返回原始坐标
  }
  
  // Z-Y-X旋转顺序 (Yaw-Pitch-Roll)
  const cosYaw = Math.cos(yaw);
  const sinYaw = Math.sin(yaw);
  const cosPitch = Math.cos(pitch);
  const sinPitch = Math.sin(pitch);
  const cosRoll = Math.cos(roll);
  const sinRoll = Math.sin(roll);
  
  const R_z = [
    [cosYaw, -sinYaw, 0],
    [sinYaw, cosYaw, 0],
    [0, 0, 1]
  ];
  
  const R_y = [
    [cosPitch, 0, sinPitch],
    [0, 1, 0],
    [-sinPitch, 0, cosPitch]
  ];
  
  const R_x = [
    [1, 0, 0],
    [0, cosRoll, -sinRoll],
    [0, sinRoll, cosRoll]
  ];
  
  // 矩阵乘法 R = R_z * R_y * R_x
  const R_temp = matrixMultiply(R_z, R_y);
  const R = matrixMultiply(R_temp, R_x);
  
  // 应用旋转
  const point = [x, y, z];
  const rotated = matrixVectorMultiply(R, point);
  
  // 验证输出
  if (!isFinite(rotated[0]) || !isFinite(rotated[1]) || !isFinite(rotated[2])) {
    console.warn('旋转后坐标包含无效值:', rotated, '原始坐标:', [x, y, z]);
    return [x, y, z]; // 返回原始坐标
  }
  
  return rotated;
};

// 绕任意轴旋转点
const rotatePoint = (x1, y1, z1, u, v, w, theta) => {
  const point = [x1, y1, z1];
  
  // 归一化旋转轴
  const norm_axis = Math.sqrt(u*u + v*v + w*w);
  if (norm_axis < 1e-10) {
    console.warn('旋转轴为零向量，返回原始坐标');
    return [x1, y1, z1];
  }
  
  const axis_unit = [u/norm_axis, v/norm_axis, w/norm_axis];
  
  // 叉积矩阵
  const K = [
    [0, -axis_unit[2], axis_unit[1]],
    [axis_unit[2], 0, -axis_unit[0]],
    [-axis_unit[1], axis_unit[0], 0]
  ];
  
  // 罗德里格旋转公式
  const I = [[1,0,0], [0,1,0], [0,0,1]];
  const K_squared = matrixMultiply(K, K);
  
  const R = matrixAdd(
    I,
    matrixScale(K, Math.sin(theta)),
    matrixScale(K_squared, 1 - Math.cos(theta))
  );
  
  // 应用旋转矩阵
  const rotated_point = matrixVectorMultiply(R, point);
  return rotated_point;
};

// 矩阵运算辅助函数
const matrixMultiply = (A, B) => {
  const result = [];
  for (let i = 0; i < 3; i++) {
    result[i] = [];
    for (let j = 0; j < 3; j++) {
      let sum = 0;
      for (let k = 0; k < 3; k++) {
        sum += A[i][k] * B[k][j];
      }
      result[i][j] = sum;
    }
  }
  return result;
};

const matrixVectorMultiply = (matrix, vector) => {
  const result = [];
  for (let i = 0; i < 3; i++) {
    let sum = 0;
    for (let j = 0; j < 3; j++) {
      sum += matrix[i][j] * vector[j];
    }
    result[i] = sum;
  }
  return result;
};

const matrixAdd = (A, B, C = null) => {
  const result = [];
  for (let i = 0; i < 3; i++) {
    result[i] = [];
    for (let j = 0; j < 3; j++) {
      result[i][j] = A[i][j] + B[i][j];
      if (C) result[i][j] += C[i][j];
    }
  }
  return result;
};

const matrixScale = (matrix, scalar) => {
  const result = [];
  for (let i = 0; i < 3; i++) {
    result[i] = [];
    for (let j = 0; j < 3; j++) {
      result[i][j] = matrix[i][j] * scalar;
    }
  }
  return result;
};

// 更新立体感知域的位置
// 计算感知域顶点的辅助函数，可被多个函数重用
const calculateSensorVertices = (x, y, z, roll, pitch, yaw, r1, r2, azimuthCenter, elevationCenter, aperture, azi1, azi2, ele1, ele2, id, transform, totalAngle) => {
  // 生成不重复的扇区
  const sectors = generateNonOverlappingSectors(azimuthCenter, aperture, azi1, azi2, elevationCenter, ele1, ele2, totalAngle);
  let vertexOffset = 0;
  const allVertices = [];
  const allFaces = [];
  
  sectors.forEach(sector => {
      const azm = degToRad(sector.azCenter);
    const azx = degToRad((sector.azEnd - sector.azStart) / 2);
    const elm = sector.elCenter
    const elx = (sector.elEnd - sector.elStart) / 2
    const [vertices, faces] = senseVolumeOne(
      roll, pitch, yaw,
      aperture, r1, r2, id, transform, 
      azm, azx, elm, elx
    );
    
    // 调整面索引并合并
    allVertices.push(...vertices);
    allFaces.push(...faces.map(face => face.map(idx => idx + vertexOffset)));
    vertexOffset += vertices.length;
  });

  // 旋转所有顶点
  const rotatedVertices = allVertices.map(vertex => {
    // 将顶点从局部坐标系旋转到全局方向
    const [vx, vy, vz] = rotateByRPY(
      vertex[0], vertex[1], vertex[2], 
      roll, pitch, yaw
    );
    //转换矩阵

    // 矩阵第一行[0,0,1]  第二行[-1,0,0]  第三行[0,-1,0]
    // [vx, vy, vz]乘上矩阵后得到
    return [vz, -vx, -vy];
  });

  return { rotatedVertices, allFaces };
};

// 立即移除指定 key 的 primitive（不依赖异步清理队列）
const removePrimitiveImmediately = (key) => {
  if (!key) return false;
  const primitiveMap = store.getters.getPrimitiveModel;
  const primitive = primitiveMap.get(key);
  if (!primitive) return false;

  const linePrimitives = store.getters.getLinePrimitiveColl;
  const labelPrimitives = store.getters.getLabelPrimitiveColl;
  const pointPrimitives = store.getters.getPointPrimitiveColl;
  const iconPrimitives = store.getters.getBillboardCollection;
  const otherPrimitives = store.getters.getPrimitiveColl;

  try {
    if (linePrimitives?.contains && linePrimitives.contains(primitive)) {
      linePrimitives.remove(primitive);
    } else if (labelPrimitives?.contains && labelPrimitives.contains(primitive)) {
      labelPrimitives.remove(primitive);
    } else if (pointPrimitives?.contains && pointPrimitives.contains(primitive)) {
      pointPrimitives.remove(primitive);
    } else if (iconPrimitives?.contains && iconPrimitives.contains(primitive)) {
      iconPrimitives.remove(primitive);
    } else if (otherPrimitives?.contains && otherPrimitives.contains(primitive)) {
      otherPrimitives.remove(primitive);
    } else if (window.$viewer?.scene?.primitives?.contains(primitive)) {
      window.$viewer.scene.primitives.remove(primitive);
    }
  } catch (removeError) {
    console.warn(`立即移除 primitive 失败 (${key}):`, removeError);
  }

  try {
    const alreadyDestroyed = typeof primitive.isDestroyed === 'function' && primitive.isDestroyed();
    if (!alreadyDestroyed && typeof primitive.destroy === 'function') {
      primitive.destroy();
    }
  } catch (destroyError) {
    console.warn(`销毁 primitive 失败 (${key}):`, destroyError);
  }

  try {
    primitiveMap.delete(key);
    store.commit('REMOVE_PrimitiveModel', key);
    store.commit('REMOVE_ModelCampColor', key);
  } catch (mapError) {
    console.warn(`清理 primitive 存储失败 (${key}):`, mapError);
  }

  return true;
};

const createDomainLineMaterial = (visualStyle) => {
  const color = Cesium.Color.fromCssColorString(visualStyle.color);
  const materialOptions = { color };
  if (visualStyle.materialType === 'PolylineDash') {
    materialOptions.gapColor = Cesium.Color.TRANSPARENT;
    materialOptions.dashLength = visualStyle.dashLength;
    materialOptions.dashPattern = visualStyle.dashPattern;
  }
  return Cesium.Material.fromType(visualStyle.materialType, materialOptions);
};

const applyDomainPolylineVisualStyle = (polyline, waveUsage) => {
  if (!polyline) return;
  const visualStyle = resolveDomainVisualStyle(waveUsage);
  if (polyline.__lavicVisualStyleKey === visualStyle.styleKey) return;
  polyline.width = visualStyle.lineWidth;
  polyline.material = createDomainLineMaterial(visualStyle);
  polyline.__lavicVisualStyleKey = visualStyle.styleKey;
};

// 修改和创建感知域位置
const polygonInfo = async (value) => {
  try {
    let domainData = value;
    // let domainData = domainMapData.get(value.mSensorid);
    if (!domainData) {
      return;
    }
    if (isRuntimeAgentUnavailable(domainData.uildsrc)) {
      return;
    }
    const isNeed3DSensor = domainData.PARAM_wave_usage === 8;
    const shouldShow2DDomain = isDomainLineVisible(domainData.PARAM_wave_usage);
    const shouldShow3DSensor = isNeed3DSensor
      && shouldShow2DDomain
      && !!store.getters.getShowStereoPerceptionDomain;
    const usageTypeMap = {
      9: 'EXPLOSION',
      8: 'DETECTION',
      3: 'SUPRESSOR',
      1: 'ECHOSENSE',
      7: 'SHOCKWAVE',//激波
      254: '__COMM___',
      255: '_INFRARED',//红外辐射
    };
    let name = usageTypeMap[value.PARAM_wave_usage];
    if (!name) {
      // console.error('Invalid PARAM_wave_usage:', value.PARAM_wave_usage);
      return;
    }
    let entityPolyLineId = domainData.uildsrc + '_' + domainData.uilddst + name
    let entityPolyline = store.getters.getPrimitiveModel.get(entityPolyLineId);
    const sensor3DId = entityPolyLineId + '_3D_Sensor';
    const existingSensor = store.getters.getPrimitiveModel.get(sensor3DId);

    // 立体感知域未显示时，不执行立体感知域绘制分支，仅更新显示状态
    if (isNeed3DSensor && !shouldShow3DSensor && existingSensor) {
      existingSensor.show = false;
    }
    
    //创建立体几何体
    if (isNeed3DSensor && shouldShow3DSensor && domainData.polygonArray && domainData.polygonArray.length > 0) {
      try {
        // 从posMapData中获取源实体的位置信息作为锥心/圆心
        const sourceIndex = posMapData.get(domainData.uildsrc);
        if (sourceIndex === undefined || !agentPosition.value[sourceIndex]) {
          return;
        }
        
        const sourcePos = agentPosition.value[sourceIndex];
        const centerLon = sourcePos.PARAM_longitude;
        const centerLat = sourcePos.PARAM_latitude;
        const centerHeight = sourcePos.PARAM_amsl;
        
        const visualStyle = resolveDomainVisualStyle(value.PARAM_wave_usage);
        const color = Cesium.Color.fromCssColorString(visualStyle.color)
          .withAlpha(visualStyle.fillAlpha);
        const infoIndex = domainInfo.get(buildDomainInfoKey(domainData)) ?? domainInfo.get(String(domainData.uildsrc));
        const info = infoIndex !== undefined ? domainPolyPosition.value[infoIndex] : null;
        if (info) {
          const now = Date.now();
          if (existingSensor) {
            existingSensor.show = true;
            const lastAt = existingSensor.__lavicLastUpdateAt || 0;
            if (now - lastAt >= 120) {
              existingSensor.__lavicLastUpdateAt = now;
              createMatlabBasedSensor(
                centerLon,
                centerLat,
                centerHeight,
                value,
                sensor3DId,
                color,
                domainData.uildsrc,
                info.dazm,
                info.dpch
              );
            }
          } else {
            checkAndExecute(sensor3DId, () => {
              setTimeout(() => {
                if (isRuntimeAgentUnavailable(domainData.uildsrc)) return;
                createMatlabBasedSensor(
                  centerLon,
                  centerLat,
                  centerHeight,
                  value,
                  sensor3DId,
                  color,
                  domainData.uildsrc,
                  info.dazm,
                  info.dpch
                );
              }, 500);
            });
          }
        }
        
        
      } catch (sensorError) {
        console.error('创建立体感知域时出错:', sensorError);
      }
    }
    
    if (entityPolyline) {
      tagDomainPrimitive(entityPolyline, domainData);
      entityPolyline.show = shouldShow2DDomain;
      applyDomainPolylineVisualStyle(entityPolyline, value.PARAM_wave_usage);
      // 当polygonArray长度为0时，标记该实体需要删除，但不直接删除
      // 让分散清理系统来处理删除操作
      if (domainData.polygonArray.length === 0) {
        // 感知域清空时立即删除，不依赖异步清理队列
        removePrimitiveImmediately(entityPolyLineId);
        removePrimitiveImmediately(sensor3DId);
        try { window.$viewer?.scene?.requestRender?.(); } catch (_e) { void _e; }
        return;
      }
      
      let cartesianArray = domainData.polygonArray.map(coords => {
        if (coords.polygon_PARAM_longitude === undefined || coords.polygon_PARAM_latitude === undefined) {
          console.error('Invalid coordinates in polygonArray:', coords);
          return null;
        }
        return Cesium.Cartesian3.fromDegrees(coords.polygon_PARAM_longitude, coords.polygon_PARAM_latitude);
      }).filter(coord => coord !== null);

      if (cartesianArray.length === 0) {
        return;
      }
      cartesianArray.push(cartesianArray[0]);
      entityPolyline.positions = liftLinePositionsAboveTerrain(cartesianArray);
    } else {
      if (domainData.polygonArray.length === 0) {
        // 2D 不存在但 3D 可能残留，仍执行一次立即清理
        removePrimitiveImmediately(entityPolyLineId);
        removePrimitiveImmediately(sensor3DId);
        try { window.$viewer?.scene?.requestRender?.(); } catch (_e) { void _e; }
        return
      }

      await dataListPolyArray(domainData, value);
    }
  } catch (error) {
    console.error('Error in polygonInfo:', error);
  }
};

// 创建感知域
const dataListPolyArray = async (posP, info) => {
  return new Promise((resolve, reject) => {
    try {
      if (!posP) {
        return reject('posP is undefined');
      }

      // 将坐标转换为 Cartesian3 数组
      const cartesianArray = posP.polygonArray.map(coords =>
        Cesium.Cartesian3.fromDegrees(coords.polygon_PARAM_longitude, coords.polygon_PARAM_latitude, coords.polygon_PARAM_amsl)
      );
      const uild = posP.uildsrc + '_' + posP.uilddst;
      const lineTypeList = store.getters.getLineTypesShowList;
      let color, name, isShow1;
      const visualStyle = resolveDomainVisualStyle(info.PARAM_wave_usage);
      color = Cesium.Color.fromCssColorString(visualStyle.color);

      // 态势用途决定颜色、名称、可见性和线型。
      switch (info.PARAM_wave_usage) {
        case 9:
          //爆炸
          name = 'EXPLOSION';
          isShow1 = lineTypeList.includes('9');
          break;
        case 8:
          //感知
          name = 'DETECTION';
          isShow1 = lineTypeList.includes('8');
          break;
        case 3:
          //压制
          name = 'SUPRESSOR';
          isShow1 = lineTypeList.includes('3');
          break;
        case 1:
          //回波
          name = 'ECHOSENSE';
          isShow1 = lineTypeList.includes('1');
          break;
        case 254:
          //通信
          name = '__COMM___';
          isShow1 = lineTypeList.includes('254');
          break;
        case 255:
          //红外辐射
          name = '_INFRARED';
          isShow1 = lineTypeList.includes('255');
          break;
        case 7:
          //激波
          name = 'SHOCKWAVE';
          isShow1 = lineTypeList.includes('7');
          break;
        default:
          return;
      }
      // 确保多边形闭合，添加第一个点作为最后一个点
      cartesianArray[cartesianArray.length - 1] = cartesianArray[0];
      cartesianArray.push(cartesianArray[0]);
      // 创建感知域
      checkAndExecute(
        uild + name,
        () => {
          const primitive = createPrimitiveLine(uild + name, cartesianArray, color, isShow1, visualStyle);
          tagDomainPrimitive(primitive, posP);
          return primitive;
        });
      // 定义距离为常量,绘制威胁轴线使用的感知信息中的数据,使用感知域位置时暂时注释
      // const distance = info.radius; // 10公里
      // if (info.usageType === 8 && info.lon && info.lat) {
      //   // 找到 lineTypeList 数组中是否有等于 12 的值
      //   const isShow = lineTypeList.includes('12');
      //   // 正北方向的线
      //   const northAxisPoints = generateAxisPoints(info.lon, info.lat, distance, 0);
      //   createPrimitiveLine(uild + '_northAxis', northAxisPoints, Cesium.Color.RED, isShow);
      //   // 方位角方向的线
      //   const waveAxisPoints = generateAxisPoints(info.lon, info.lat, distance, posP.PARAM_wave_direction_azimuth);
      //   createPrimitiveLine(uild + '_waveAxis', waveAxisPoints, Cesium.Color.RED, isShow);
      // }

      resolve(); // 完成后调用 resolve
    } catch (error) {
      console.error('Error in dataListPolyArray:', error);
      reject(error);
    }
  });
};

//关系连接线
const agentRelationDraw = async (value) => {
  try {
    // 如果refershtype为2，则直接返回，因为已经在updateAgentRelationLine中处理了删除
    if (value.refershtype === 2) {
      return;
    }
    
    if (!store.getters.getReviewData) {
      let dstInstance = store.getters.getInitInstance.get(value.dst_agent.agentid);
      if (userCheckCampSig.value === null) {
        return;
      }
      if (!userCheckCampSig.value.isLeader) {
        if (value.dst_agent.iffcode !== userCheckCampSig.value.iffCode && value.src_agent.iffcode !== userCheckCampSig.value.iffCode) {
          return;
        }
      }
      if (userCheckCampSig.value.isLeader) {
        if (dstInstance) {
          dstInstance.isShowModelJB = '2';
        }
      } else {
        if (value.src_agent.iffcode === userCheckCampSig.value.iffCode && value.dst_agent.iffcode !== userCheckCampSig.value.iffCode) {
          if (dstInstance) {
            dstInstance.isShowModelJB = '1';
          }
        } else {
          return;
        }
      }
    }
    if (value.relationtype === 1 || value.relationtype === 5 || value.relationtype === 4) {
      //暂时不绘制友军线
      return;
    }
    let lineTypeList = store.getters.getLineTypesShowList;
    let isShow;
    let lineType;
    let color;
    let name;
    if (value.relationtype === 2 || value.relationtype === 4 || value.relationtype === 5 || value.relationtype === 7) {
      return;
    }
    switch (value.relationtype) {
      case 1:
        // 友军线
        color = Cesium.Color.BLUE;
        name = '_friend';
        break;
      case 3:
        color = Cesium.Color.fromCssColorString('#B71C1C'); // 红色 - 目标线
        name = '_warning';
        //如果找到为14的值则显示目标线
        lineType = lineTypeList.find(item => item === '14');
        isShow = lineType ? true : false;
        break;
      case 6:
        color = Cesium.Color.fromCssColorString('#5D4037'); // 棕色 - 威胁线
        name = '_danger';
        //如果找到为15的值则显示威胁线
        lineType = lineTypeList.find(item => item === '15');
        isShow = lineType ? true : false;
        break;
      default:
        color = Cesium.Color.WHITE;
        name = '_default';
        break;
    }
    let line = primitiveModel.get(value.relationID + name);
    const lineId = value.relationID + name;

    // 数据验证
    if (
      typeof value.src_agent.lon !== 'number' ||
      typeof value.src_agent.lat !== 'number' ||
      typeof value.dst_agent.lon !== 'number' ||
      typeof value.dst_agent.lat !== 'number'
    ) {
      return;
    }

    // 定义两个点的经纬度
    let newposition1 = Cesium.Cartesian3.fromDegrees(value.src_agent.lon, value.src_agent.lat);
    let newposition2 = Cesium.Cartesian3.fromDegrees(value.dst_agent.lon, value.dst_agent.lat);
    let newpositions = liftLinePositionsAboveTerrain([newposition1, newposition2]);

    if (line) {
      const depthVisibleLine = primitiveModel.get(lineId + '__depthVisibleLine');
      if (depthVisibleLine) {
        try {
          window.$viewer?.entities?.remove?.(depthVisibleLine);
        } catch (_e) { void _e; }
        store.commit('REMOVE_PrimitiveModel', lineId + '__depthVisibleLine');
      }
      line.positions = newpositions;
      if(line.material) {
        line.material.uniforms.color = color;
      }
    } else {
      // 创建线段
      checkAndExecute(
        lineId,
        () => createPrimitiveLine(lineId, newpositions, color, isShow));
    }
  } catch (error) {
    console.error('Error in agentRelationDraw:', error);
  }
};

function parseSensorPropertyValue (value) {
  if (value === null || value === undefined) return 0;
  if (typeof value === 'number') return Number.isFinite(value) ? value : 0;
  if (typeof value === 'bigint') return Number(value & BigInt(0xffffffff));
  if (typeof value === 'string') {
    const trimmed = value.trim();
    if (!trimmed) return 0;
    try {
      if (/^0x/i.test(trimmed)) {
        return Number(BigInt(trimmed) & BigInt(0xffffffff));
      }
    } catch {
      // Fallback to Number below.
    }
    const parsed = Number(trimmed);
    return Number.isFinite(parsed) ? parsed : 0;
  }
  if (typeof value === 'object') {
    if (typeof value.toNumber === 'function') {
      try {
        const parsed = value.toNumber();
        if (Number.isFinite(parsed)) return parsed;
      } catch {
        // Fallback to low below.
      }
    }
    if (value.low !== undefined) {
      return parseSensorPropertyValue(value.low) >>> 0;
    }
  }
  const parsed = Number(value);
  return Number.isFinite(parsed) ? parsed : 0;
}

function comSensorPropertyBits (value) {
  return (Math.trunc(parseSensorPropertyValue(value)) >>> 12) & 0x07;
}

function normalizePositionRuntimeStatus (position) {
  if (!position) return position;
  const rawSensorProperty = position.PARAM_sensor_property
    ?? position.PARAMSensorProperty
    ?? position.PARAM_sensorProperty
    ?? position.sensorProperty
    ?? position.sensorPropertyBits
    ?? 0;
  const sensorPropertyValue = parseSensorPropertyValue(rawSensorProperty);
  const reservedStatus = position.PARAM_reserved_status !== undefined
    ? (parseSensorPropertyValue(position.PARAM_reserved_status) & 0x07)
    : (position.sensorPropertyBits !== undefined && position.PARAM_sensor_property === undefined && position.PARAMSensorProperty === undefined && position.sensorProperty === undefined
      ? (parseSensorPropertyValue(position.sensorPropertyBits) & 0x07)
      : comSensorPropertyBits(sensorPropertyValue));
  const isCrashed = position.isCrashed === true || reservedStatus === 5;
  position.PARAM_sensor_property = sensorPropertyValue;
  position.PARAMSensorProperty = sensorPropertyValue;
  position.sensorProperty = sensorPropertyValue;
  position.PARAM_reserved_status = reservedStatus;
  position.sensorPropertyBits = reservedStatus;
  position.isCrashed = isCrashed;
  position.runtimeStatus = isCrashed ? '坠毁' : '正常';
  return position;
}

function getRuntimeStatusText (position) {
  if (!position) return '正常';
  return position.isCrashed === true ? '坠毁' : (position.runtimeStatus || '正常');
}

// 定义对象来存储每个uildsrcValue对应的计数器
let _openSimulation = store.getters.getopenScenarios

const resolveRuntimeInstanceDetails = async (agentId) => {
  if (isRuntimeAgentUnavailable(agentId)) return null;
  const cached = allInstance.get(agentId);
  if (cached) return cached;

  if (pendingRuntimeInstanceRequests.has(agentId)) {
    return pendingRuntimeInstanceRequests.get(agentId);
  }

  const request = (async () => {
    try {
      const res = await getAgentByAgentId({ agentId });
      if (res?.code === 200 && res.data && !isRuntimeAgentUnavailable(agentId)) {
        store.commit('SET_initInstance', { key: agentId, value: res.data });
        return res.data;
      }
    } catch (error) {
      console.warn(`获取运行时分离实例详情失败 (${agentId}):`, error);
    } finally {
      pendingRuntimeInstanceRequests.delete(agentId);
    }
    return null;
  })();

  pendingRuntimeInstanceRequests.set(agentId, request);
  return request;
};

const createDetachedRuntimeEntity = (posItem, instanceDetails, newPosition) => {
  const agentId = posItem.uildsrc;
  return runtimeModelCreation.run(agentId, async () => {
    if (isRuntimeAgentUnavailable(agentId)) return null;
    const existing = primitiveModel.get(agentId);
    if (existing) return existing;

    let modelUrl = '';
    try {
      modelUrl = getModelUrlFormodelUrlSlim(instanceDetails.modelUrlSlim);
    } catch (error) {
      console.warn('getModelUrlFormodelUrlSlim 调用失败，尝试回退方案:', error);
    }

    if (!modelUrl) {
      if (instanceDetails.model?.dimModelUrls?.length > 0) {
        modelUrl = instanceDetails.model.dimModelUrls[0].url;
      } else {
        modelUrl = 'public/img/agent/arrow.glb';
      }
    }

    const DEFAULT_COLOR = '#ffffff';
    const modelColor = instanceDetails.agentCamp
      ? CampList.get(instanceDetails.agentCamp) || { campColor: DEFAULT_COLOR }
      : { campColor: DEFAULT_COLOR };

    const createdModel = await createAgent(agentId, modelUrl, newPosition, modelColor);
    if (!createdModel) {
      console.warn(`分离实体模型创建失败: ${agentId}`);
      return null;
    }
    if (isRuntimeAgentUnavailable(agentId)) {
      reconcileRuntimeAgentRemovalAfterAsyncBoundary(agentId);
      return null;
    }

    const isShow = store.getters.getshowMJBIcon !== '0';
    let imgUrl = instanceDetails.model?.mapIconUrl?.url || '';
    if (!imgUrl) {
      imgUrl = await getModelUrlForIconUrl(instanceDetails.modelUrlSlim);
    }

    if (isRuntimeAgentUnavailable(agentId)) {
      reconcileRuntimeAgentRemovalAfterAsyncBoundary(agentId);
      return null;
    }

    if (!primitiveModel.get(agentId + 'dialogPosition_canvasLabel')) {
      const createdLabel = createSimpleInstanceLabel(
        instanceDetails,
        newPosition,
        agentId + 'dialogPosition',
        imgUrl,
        isShow,
        false
      );

      if (createdLabel) {
        store.commit('SET_labelDisplayMap', {
          key: agentId,
          value: {
            labelId: agentId + 'dialogPosition',
            isShowIcon: isShow,
            textVisible: false
          }
        });
      }
    }

    return createdModel;
  });
};

const getRuntimeInstanceDetails = (agentId) => pendingRuntimeInstanceRequests.run(agentId, async () => {
  const cached = store.getters.getInitInstance.get(agentId);
  if (cached) return cached;

  const response = await apiCallLimiter(() => getAgentByAgentId({ agentId }));
  const instanceDetails = response?.code === 200 ? response.data : null;
  if (!instanceDetails) {
    throw new Error(response?.message || `未获取到实例 ${agentId} 的详情`);
  }

  store.commit('SET_initInstance', { key: agentId, value: instanceDetails });
  return instanceDetails;
});

const ensureDetachedRuntimeVisual = (agentId, instanceDetails, position) => runtimeModelCreation.run(agentId, async () => {
  let model = primitiveModel.get(agentId);
  if (!model) {
    let modelUrl = '';
    try {
      modelUrl = getModelUrlFormodelUrlSlim(instanceDetails.modelUrlSlim);
    } catch (error) {
      console.warn('获取分离实体模型地址失败，尝试回退方案:', error);
    }
    if (!modelUrl) {
      modelUrl = instanceDetails.model?.dimModelUrls?.[0]?.url || 'public/img/agent/arrow.glb';
    }

    const modelColor = instanceDetails.agentCamp
      ? CampList.get(instanceDetails.agentCamp) || { campColor: '#ffffff' }
      : { campColor: '#ffffff' };
    await createAgent(agentId, modelUrl, position, modelColor);
    model = primitiveModel.get(agentId);
    if (!model) {
      throw new Error(`分离实体模型创建失败: ${agentId}`);
    }
  }

  const dialogId = agentId + 'dialogPosition';
  const hasLabel = primitiveModel.has(dialogId) ||
    primitiveModel.has(dialogId + '_canvasLabel') ||
    primitiveModel.has(dialogId + '_icon');
  if (!hasLabel) {
    let imgUrl = instanceDetails.model?.mapIconUrl?.url || '';
    if (!imgUrl) {
      imgUrl = await getModelUrlForIconUrl(instanceDetails.modelUrlSlim);
    }
    const isShow = store.getters.getshowMJBIcon !== '0';
    const createdLabel = createSimpleInstanceLabel(
      instanceDetails,
      position,
      dialogId,
      imgUrl,
      isShow,
      false
    );
    if (createdLabel) {
      store.commit('SET_labelDisplayMap', {
        key: agentId,
        value: {
          labelId: dialogId,
          isShowIcon: isShow,
          textVisible: false
        }
      });
    }
  }

  return model;
});

// 处理位置信息
const handlePosition = async (posItem) => {
  try {
    if (isRuntimeAgentUnavailable(posItem?.uildsrc)) return;
    const normalizedPosition = normalizeRuntimePosition(posItem);
    if (!normalizedPosition.valid) {
      if (!warnedInvalidRuntimePositions.has(posItem.uildsrc)) {
        warnedInvalidRuntimePositions.add(posItem.uildsrc);
        console.warn(`忽略无效实例位置 (${normalizedPosition.reason}): ${posItem.uildsrc}`, posItem);
      }
      return;
    }
    posItem = normalizedPosition.position;
    normalizePositionRuntimeStatus(posItem);
    const { longitude, latitude, altitude } = normalizedPosition;
    // 防止创建极端大小的数组
    // if (Math.abs(posItem.PARAM_longitude) > 180 || 
    //     Math.abs(posItem.PARAM_latitude) > 90 || 
    //     Math.abs(posItem.PARAM_amsl) > 100000) {
    //   console.warn('位置数据超出合理范围:', posItem);
    //   return;
    // }
    const agentId = String(posItem.uildsrc ?? '');
    if (!agentId) return;
    const positionRevision = ++runtimePositionRevision;
    latestRuntimePositionRevision.set(agentId, positionRevision);
    let entity = primitiveModel.get(agentId);
    const newPosition = Cesium.Cartesian3.fromDegrees(longitude, latitude, altitude);
    const newPositionFlyReview = Cesium.Cartesian3.fromDegrees(longitude, latitude, altitude + 2000);
    let entityLabel = primitiveModel.get(agentId + 'dialogPosition_canvasLabel');
    // const speed = posItem.PARAM_speed / 1000 || '未知';
    //获得实例数据
    let instanceDetails = allInstance.get(agentId) || store.getters.getInitInstance?.get?.(agentId);
    if (!instanceDetails && !entity && route.query.startType !== 'review') {
      instanceDetails = await resolveRuntimeInstanceDetails(agentId);
      if (isRuntimeAgentUnavailable(agentId)) return;
      if (latestRuntimePositionRevision.get(agentId) !== positionRevision) return;
    }
    const isDetached = isDetachedAgentPosition(posItem);
    const isChildInstance = isChildRuntimeInstance(instanceDetails, agentId);
    const dialogDeleteEntity = primitiveModel.get(agentId + 'dialogPosition_deleteIcon');
    if(dialogDeleteEntity) {
      dialogDeleteEntity.show = false;
    }
    if (isChildInstance && !isDetached && route.query.startType !== 'review') {
      const parentId = getAttachedParentId(posItem, instanceDetails);
      const syncedToParent = syncAttachedChildToParent(agentId, parentId);
      setRuntimeAgentVisualVisible(agentId, syncedToParent);
      stopAgentMotionSmoothing(agentId);
      return;
    }
    // 如果实例存在并且不是当前实例的父实例
    if (isChildInstance && isDetached && route.query.startType !== 'review') {
      attachedChildStates.delete(agentId);
      attachedTrailCleanedIds.delete(agentId + '_dashedLine');
      setRuntimeAgentVisualVisible(agentId, true);
      const list = store.getters.getSeparateInstanceList;
      if (!list.includes(agentId)) {
        list.push(agentId);
        // 将分离的实例存储到 Vuex
        store.commit('SET_separateInstanceList', list);
      }
      
      if (!instanceDetails) return;
      try {
        entity = await createDetachedRuntimeEntity(posItem, instanceDetails, newPosition);
      } catch (error) {
        console.error(`创建分离实体时出错 (${agentId}):`, error);
        return;
      }
      if (isRuntimeAgentUnavailable(agentId)) return;
      if (latestRuntimePositionRevision.get(agentId) !== positionRevision) return;
      entityLabel = primitiveModel.get(agentId + 'dialogPosition_canvasLabel');

      const dialogEntity = primitiveModel.get(agentId + 'dialogPosition');
      const dialogIconEntity = primitiveModel.get(agentId + 'dialogPosition_icon');
      const dialogPosition = getMotionDisplayPosition(agentId) || newPosition;
      const labelDialogPosition = getLabelOverlayPosition(dialogPosition);
      const iconDialogPosition = getIconOverlayPosition(dialogPosition);
      if (dialogEntity) {
        dialogEntity.position = labelDialogPosition;
      }
      if (dialogIconEntity) {
        dialogIconEntity.position = iconDialogPosition;
      }
    }
    if (latestRuntimePositionRevision.get(agentId) !== positionRevision) return;
    if (!entity) {
      if (route.query.startType === 'review') {
        //如果是回放并且实体不存在则去创建实体
        // 添加更严格的检查避免重复创建
        if (!primitiveModel.get(agentId)) {
          checkAndExecute(
            agentId,
            async () => await addAgentModel(agentId, newPosition, newPositionFlyReview));
        }
      } else {
        const dstInstance = store.getters.getInitInstance.get(agentId);
        if (dstInstance && dstInstance.isShowModelJB === 1) {
          if (!primitiveModel.get(agentId)) {
            initNotIffModel(dstInstance, newPosition);
          }
        }
      }
    } else {
      if (latestRuntimePositionRevision.get(agentId) !== positionRevision) {
        return;
      }
      //移动二进制位
      normalizePositionRuntimeStatus(posItem);
      if (newPosition) {
        queueMotionSnapshot({ ...posItem, uildsrc: agentId });
      }
    }
    //实体标牌
    if (entityLabel) {
      const labelPosition = getMotionDisplayPosition(agentId) || newPosition;
      // 使用新的简洁版标牌更新
      try {

        // 计算朝向 - 从偏航角度转换
        const heading = Math.round(posItem.PARAM_yaw || 0) + '°';
        let height,AGL
        // 计算高度
        height = Math.round(posItem.PARAM_amsl || 0);
        AGL = Math.round(posItem.PARAM_terrain_elevation || 0);
        if(posItem.PARAM_ref === 1 && posItem.PARAM_amsl === 0) {
          //贴地
          AGL = posItem.PARAM_ref
        }else {
          //不贴地
          height = height - AGL
        }

        // 计算速度 - 转换为 m/s
        const speed = Number(posItem.PARAM_speed || 0).toFixed(2) + ' m/s';
        const runtimeStatus = getRuntimeStatusText(posItem);
        // 获取实例名称
        const instanceName = instanceDetails ?
          (instanceDetails.agentName || instanceDetails.agentId || '未知实例') :
          posItem.uildsrc;

        // 构建显示文本
        const displayText = `${instanceName}
状态：${runtimeStatus}
朝向：${heading}
MSL：${height}m
AGL：${AGL}
速度：${speed}`;
        // 更新简洁标牌 - 只更新文本和位置，保持显示状态不变
        updateRuntimeInstanceLabel(agentId + 'dialogPosition', {
          text: displayText,
          position: labelPosition
          // 重要：运行时更新不改变图标和文字的显示状态，保持用户设置的状态
        });


      } catch (error) {
        console.warn('更新简洁标牌失败:', error);
      }

      // 位置更新（兼容旧版本）
      try {
        setRuntimeLabelPosition(agentId, labelPosition);
      } catch (error) {
        console.warn('更新标牌位置失败:', error);
      }
    }
  } catch (error) {
    console.error('Error handling position:', error);
  }
};

let CampList = new Map()
const getCampList = async () => {
  getAllCamp().then(res => {
    if (res.code === 200) {
      res.data.map(item => {
        if (item) {
          CampList.set(item.campSig, item)
        }
      })
    }
  })
}

let isInitReview = false;

// 回放时新增实例
const addAgentModel = async (agentId, position, reviewPos) => {
  try {
    if (isRuntimeAgentUnavailable(agentId)) return;
    let primitiveModelAdd = store.getters.getPrimitiveModel;
    const entity = primitiveModelAdd.get(agentId);
    if (entity) {
      return;
    }
    
    // 检查是否正在创建中（防止并发创建）
    if (idTimestamps[agentId + '_creating']) {
      return;
    }
    
    // 检查是否是失败的请求
    if (failedRequests.has(agentId)) {
      console.warn(`跳过失败的agent请求: ${agentId}`);
      return;
    }
    
    // 标记正在创建
    idTimestamps[agentId + '_creating'] = Date.now();
    
    let agentData = null;
    //判断isInitReview为false时，地图跳转到position位置
    if (!isInitReview) {
      isInitReview = true;
      window.$viewer.camera.flyTo({
        destination: reviewPos,
        orientation: {
          heading: Cesium.Math.toRadians(0),
          pitch: Cesium.Math.toRadians(-90),
          roll: 0.0
        }
      });
    }

    if (agentId) {
      await getCampList()
      if (isRuntimeAgentUnavailable(agentId)) return;
      
      // 首先检查缓存
      agentData = agentMap.get(agentId);
      
      if (!agentData) {
        try {
          // 使用API调用限制器
          const res = await apiCallLimiter(() => getAgentByAgentId({ agentId: agentId }));
          if (isRuntimeAgentUnavailable(agentId)) return;
          
          if (res.code === 200) {
            agentData = res;
            agentMap.set(agentId, res); // 缓存完整的响应数据
          } else {
            console.error('获取agent数据失败:', res.message);
            failedRequests.add(agentId);
            return;
          }
        } catch (error) {
          console.error(`API调用失败 (${agentId}):`, error);
          failedRequests.add(agentId);
          // 如果是网络错误，等待一段时间后从失败列表移除，允许重试
          if (error.message === 'Network Error' || error.code === 'ERR_NETWORK') {
            setTimeout(() => {
              failedRequests.delete(agentId);
            }, 30000); // 30秒后允许重试
          }
          return;
        }
      }
      let modelUrl = getModelUrlFormodelUrlSlim(agentData.data.modelUrlSlim); // 获取到的该实例的模型url
      if(!modelUrl) {
          if(agentData.data.model.dimModelUrls && agentData.data.model.dimModelUrls.length > 0) {
              modelUrl = agentData.data.model.dimModelUrls[0].url
          }else {
              modelUrl = 'public/img/agent/arrow.glb'
          }
      }
      if (!position) {
        console.warn(`实体 ${agentId} 位置无效`);
        return;
      }
      
      // 再次检查实体是否已被创建（异步操作后的双重检查）
      if (primitiveModelAdd.get(agentId)) {
        return;
      }
      if (isRuntimeAgentUnavailable(agentId)) return;
      
      let modelColor = CampList.get(agentData.data.agentCamp)
      if (!modelColor) {
        modelColor = {
          campColor: '#ffffff'
        }
      }
      let useColor = store.getters.getshowColorCamp
      let hpr = new Cesium.HeadingPitchRoll(40, Cesium.Math.toRadians(90), 0);
      let orientation = Cesium.Transforms.headingPitchRollToFixedFrame(position, hpr);
      
      const loadedModel = await Cesium.Model.fromGltfAsync({
          url: modelUrl,
          id: agentId,
          name: 'agentKeyModel',
          modelMatrix: orientation,
          minimumPixelSize: 64,
          maximumScale: 20000,
          ...(useColor ? {
            color: Cesium.Color.fromCssColorString(modelColor.campColor),
            colorBlendMode: Cesium.ColorBlendMode.REPLACE
          } : {})
        });
      if (isRuntimeAgentUnavailable(agentId)) {
        loadedModel.destroy?.();
        return;
      }
      const model = window.$viewer.scene.primitives.add(loadedModel);
      
      store.commit('SET_PrimitiveModel', { key: agentId, value: model });
      store.commit('SET_ModelCampColor', { key: agentId, value: modelColor.campColor });
      
      const isShow = store.getters.getshowMJBIcon !== '0';
      let imgUrl = await getModelUrlForIconUrl(agentData.data.modelUrlSlim);
      if (isRuntimeAgentUnavailable(agentId)) {
        reconcileRuntimeAgentRemovalAfterAsyncBoundary(agentId);
        return;
      }
      if(!imgUrl) {
          if(agentData.data.model && agentData.data.model.mapIconUrl) {
              imgUrl = agentData.data.model.mapIconUrl.url
          }
      }
      
      // 确保标牌不重复创建，包括完整的状态检查
      const dialogId = agentId + 'dialogPosition';
      const labelId = dialogId + '_canvasLabel';
      const iconId = dialogId + '_icon';
      
      // 检查所有可能的标牌形式是否已存在
      const existingDialog = primitiveModelAdd.get(dialogId);
      const existingLabel = primitiveModelAdd.get(labelId);
      const existingIcon = primitiveModelAdd.get(iconId);
      
      if (!existingDialog && !existingLabel && !existingIcon) {
        try {
          // 使用简易标牌创建（与situationPage保持一致）
          const createdLabel = createSimpleInstanceLabel(
            agentData.data,
            position,
            dialogId,
            imgUrl,
            isShow, // 图标根据设置显示
            false // 文字标牌默认隐藏
          );
          
          // 将标牌信息添加到Vuex中的labelDisplayMap，以便点击控制
          if (createdLabel) {
            store.commit('SET_labelDisplayMap', {
              key: agentId,
              value: {
                labelId: dialogId,
                isShowIcon: isShow,
                textVisible: false // 文字默认隐藏
              }
            });
          } else {
            console.warn(`回放模式简易标牌创建失败: ${dialogId}`);
          }
        } catch (error) {
          console.error(`回放模式创建简易标牌时出错 (${dialogId}):`, error);
        }
      }
      
    }
  } catch (error) {
    console.error(`创建实体模型时出错 (${agentId}):`, error);
  } finally {
    // 清除创建标记
    delete idTimestamps[agentId + '_creating'];
  }
}

//获取到模型
const getModelUrlFormodelUrlSlim = (model) => {
  if(!model) {
    return null
  }
  let modelSlim = store.getters.getModelUrlList.filter(item => {
    return item.sig === model;
  });
  return modelSlim[0].modelUrl
}

// 从三维模型库中获取到JB
const getModelUrlForIconUrl = async (model) => {
  try {
    if (!model) {
      console.warn('模型参数为空，使用默认图片');
      return "/public/img/undefined.png";
    }
    
    const modelSlim = store.getters.getModelUrlList.filter(item => {
      return item.sig === model;
    });
    
    if (modelSlim.length > 0) {
      if (modelSlim[0].mapIconUrl && modelSlim[0].mapIconUrl.url) {
        const imageUrl = modelSlim[0].mapIconUrl.url;
        // 验证图片URL是否有效
        try {
          // 简单的URL格式验证
          if (imageUrl.startsWith('http') || imageUrl.startsWith('/') || imageUrl.startsWith('./')) {
            return imageUrl;
          } else {
            console.warn(`无效的图片URL格式: ${imageUrl}`);
            return "/public/img/undefined.png";
          }
        } catch (urlError) {
          console.warn('图片URL验证失败:', urlError);
          return "/public/img/undefined.png";
        }
      } else {
        console.warn(`模型 ${model} 没有mapIconUrl，使用默认图片`);
        return "/public/img/undefined.png";
      }
    } else {
      console.warn(`未找到模型 ${model}，使用默认图片`);
      return "/public/img/undefined.png";
    }
  } catch (error) {
    console.error('获取模型图标URL时出错:', error);
    return "/public/img/undefined.png";
  }
}

// 定义一个对象来存储ID的触发时间戳
let idTimestamps = {};
const CHECK_INTERVAL = 5000; // 增加到5秒间隔，防止频繁创建

// 检查时间间隔内是否触发过，如果触发过则终止执行
const checkAndExecute = (id, callback) => {
  const currentTime = Date.now();
  if (idTimestamps[id] && (currentTime - idTimestamps[id] < CHECK_INTERVAL)) {
    // 如果在指定时间内触发过，终止执行
    return false;
  }
  
  // 额外检查：确保实体确实不存在
  const primitiveModel = store.getters.getPrimitiveModel;
  if (primitiveModel.get(id)) {
    // 如果实体已存在，不执行回调
    return false;
  }
  
  // 更新ID的触发时间
  idTimestamps[id] = currentTime;
  
  try {
    // 执行回调函数
    callback();
    return true;
  } catch (error) {
    console.error(`执行回调函数时出错 (ID: ${id}):`, error);
    return false;
  }
};

// 暴露函数给父组件调用
defineExpose({
  cleanUpData,
  cleanUpAllDomainData
});


</script>
