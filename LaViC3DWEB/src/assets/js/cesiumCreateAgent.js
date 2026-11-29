//引入vuex
import store from '../../store'  // 如果store在src/store目录下
import { DynamicLabelGenerator } from './dynamicLabelGenerator.js';

const MODEL_TERRAIN_CLEARANCE_METERS = 2;
const MARKER_TERRAIN_CLEARANCE_METERS = 2;
const LABEL_TERRAIN_CLEARANCE_METERS = 2;
const LABEL_RIGHT_OFFSET_PIXELS = 28;
const OVERLAY_UP_OFFSET_PIXELS = -30;
const LINE_TERRAIN_CLEARANCE_METERS = 2;
const ELEVATED_LINE_HEIGHT_THRESHOLD_METERS = 10;
const LINE_DEPTH_DISABLE_DISTANCE = Number.POSITIVE_INFINITY;
const TERRAIN_HEIGHT_CACHE_PRECISION = 100000;
const TERRAIN_HEIGHT_CACHE_MAX_SIZE = 5000;
// Terrain height correction is temporarily disabled because repeated terrain sampling
// and clamp-to-ground entities made dense runtime scenes drop to very low FPS.
const ENABLE_TERRAIN_POSITION_ADJUSTMENT = false;

const getTerrainHeightReference = () => ENABLE_TERRAIN_POSITION_ADJUSTMENT
    ? Cesium.HeightReference.RELATIVE_TO_GROUND
    : Cesium.HeightReference.NONE;
const elevatedLineRefineVersions = new Map();
const terrainHeightCache = new Map();

const getTerrainHeightCacheKey = (cartographic) => {
    if (!cartographic) return '';
    const lon = Math.round(cartographic.longitude * TERRAIN_HEIGHT_CACHE_PRECISION);
    const lat = Math.round(cartographic.latitude * TERRAIN_HEIGHT_CACHE_PRECISION);
    return `${lon}:${lat}`;
};

const setTerrainHeightCache = (key, height) => {
    if (!key || !Number.isFinite(height)) return;
    if (terrainHeightCache.size >= TERRAIN_HEIGHT_CACHE_MAX_SIZE) {
        const firstKey = terrainHeightCache.keys().next().value;
        if (firstKey) terrainHeightCache.delete(firstKey);
    }
    terrainHeightCache.set(key, height);
};

const toTerrainRelativePosition = (position, clearanceMeters = 0) => {
    if (!position) return position;
    if (!ENABLE_TERRAIN_POSITION_ADJUSTMENT) return position;
    try {
        const cartographic = Cesium.Cartographic.fromCartesian(position);
        if (!cartographic) return position;
        const relativeHeight = Math.max(
            Number.isFinite(cartographic.height) ? cartographic.height : 0,
            clearanceMeters
        );
        return Cesium.Cartesian3.fromRadians(
            cartographic.longitude,
            cartographic.latitude,
            relativeHeight
        );
    } catch {
        return position;
    }
};

const getIconOverlayPosition = (position) => toTerrainRelativePosition(position, MARKER_TERRAIN_CLEARANCE_METERS);
const getLabelOverlayPosition = (position) => toTerrainRelativePosition(position, LABEL_TERRAIN_CLEARANCE_METERS);

const toTerrainAbsolutePosition = (position, clearanceMeters = 0) => {
    if (!position) return position;
    if (!ENABLE_TERRAIN_POSITION_ADJUSTMENT) return position;
    try {
        const cartographic = Cesium.Cartographic.fromCartesian(position);
        if (!cartographic) return position;
        const terrainHeight = getTerrainHeightAtPosition(cartographic);
        const relativeHeight = Math.max(
            Number.isFinite(cartographic.height) ? cartographic.height : 0,
            clearanceMeters
        );

        return Cesium.Cartesian3.fromRadians(
            cartographic.longitude,
            cartographic.latitude,
            (terrainHeight ?? 0) + relativeHeight
        );
    } catch {
        return position;
    }
};

const toTerrainAbsolutePositionAsync = async (position, clearanceMeters = 0) => {
    if (!position) return position;
    if (!ENABLE_TERRAIN_POSITION_ADJUSTMENT) return position;
    try {
        const cartographic = Cesium.Cartographic.fromCartesian(position);
        if (!cartographic) return position;
        const terrainHeight = await getTerrainHeightAtPositionAsync(cartographic);
        const relativeHeight = Math.max(
            Number.isFinite(cartographic.height) ? cartographic.height : 0,
            clearanceMeters
        );

        return Cesium.Cartesian3.fromRadians(
            cartographic.longitude,
            cartographic.latitude,
            (terrainHeight ?? 0) + relativeHeight
        );
    } catch {
        return toTerrainAbsolutePosition(position, clearanceMeters);
    }
};

const removeViewerEntityById = (id) => {
    const entities = window.$viewer?.entities;
    const existing = entities?.getById?.(id);
    if (existing) {
        entities.remove(existing);
    }
};

const isCesiumObjectDestroyed = (target) => {
    try {
        return Boolean(target?.isDestroyed?.());
    } catch {
        return false;
    }
};

const removeOverlayObject = (target, fallbackCollection) => {
    if (!target) return;
    const entities = window.$viewer?.entities;
    if (entities?.contains?.(target)) {
        entities.remove(target);
        return;
    }
    if (fallbackCollection?.contains?.(target)) {
        fallbackCollection.remove(target);
    }
};

const setOverlayPosition = (target, position) => {
    if (!target || !position) return;
    target.position = position;
};

const setOverlayShow = (target, show) => {
    if (!target) return;
    target.show = show;
    if (target.point) target.point.show = show;
    if (target.label) target.label.show = show;
    if (target.billboard) target.billboard.show = show;
};

const setOverlayText = (target, text) => {
    if (!target) return;
    if (target.label) {
        target.label.text = text;
    } else {
        target.text = text;
    }
};

const getTerrainHeightAtPosition = (cartographic) => {
    if (!ENABLE_TERRAIN_POSITION_ADJUSTMENT) return null;
    try {
        const cacheKey = getTerrainHeightCacheKey(cartographic);
        if (terrainHeightCache.has(cacheKey)) {
            return terrainHeightCache.get(cacheKey);
        }

        const scene = window.$viewer?.scene;
        if (scene?.sampleHeight && cartographic) {
            const sampledHeight = scene.sampleHeight(cartographic);
            if (Number.isFinite(sampledHeight)) {
                setTerrainHeightCache(cacheKey, sampledHeight);
                return sampledHeight;
            }
        }

        const globe = window.$viewer?.scene?.globe;
        if (!globe?.getHeight || !cartographic) return null;
        const height = globe.getHeight(cartographic);
        if (Number.isFinite(height)) {
            setTerrainHeightCache(cacheKey, height);
            return height;
        }
        return null;
    } catch {
        return null;
    }
};

const getTerrainHeightAtPositionAsync = async (cartographic) => {
    if (!ENABLE_TERRAIN_POSITION_ADJUSTMENT) return null;
    const immediateHeight = getTerrainHeightAtPosition(cartographic);
    if (Number.isFinite(immediateHeight)) return immediateHeight;

    try {
        const provider = window.$viewer?.terrainProvider;
        if (!provider || !Cesium.sampleTerrainMostDetailed) return null;
        const samples = [new Cesium.Cartographic(cartographic.longitude, cartographic.latitude, 0)];
        const [sampled] = await Cesium.sampleTerrainMostDetailed(provider, samples);
        return Number.isFinite(sampled?.height) ? sampled.height : null;
    } catch {
        return null;
    }
};

const liftPositionAboveTerrain = (position, clearanceMeters = MODEL_TERRAIN_CLEARANCE_METERS) => {
    if (!position) return position;
    if (!ENABLE_TERRAIN_POSITION_ADJUSTMENT) return position;
    try {
        const cartographic = Cesium.Cartographic.fromCartesian(position);
        if (!cartographic) return position;

        const terrainHeight = getTerrainHeightAtPosition(cartographic);
        const currentHeight = Number.isFinite(cartographic.height) ? cartographic.height : 0;
        const minHeight = (terrainHeight ?? 0) + clearanceMeters;

        if (currentHeight >= minHeight) {
            return position;
        }

        return Cesium.Cartesian3.fromRadians(
            cartographic.longitude,
            cartographic.latitude,
            minHeight
        );
    } catch {
        return position;
    }
};

const liftPositionAboveTerrainAsync = async (position, clearanceMeters = MODEL_TERRAIN_CLEARANCE_METERS) => {
    if (!position) return position;
    if (!ENABLE_TERRAIN_POSITION_ADJUSTMENT) return position;
    try {
        const cartographic = Cesium.Cartographic.fromCartesian(position);
        if (!cartographic) return position;

        const terrainHeight = await getTerrainHeightAtPositionAsync(cartographic);
        if (!Number.isFinite(terrainHeight)) {
            return liftPositionAboveTerrain(position, clearanceMeters);
        }

        const currentHeight = Number.isFinite(cartographic.height) ? cartographic.height : 0;
        const minHeight = terrainHeight + clearanceMeters;
        if (currentHeight >= minHeight) {
            return position;
        }

        return Cesium.Cartesian3.fromRadians(
            cartographic.longitude,
            cartographic.latitude,
            minHeight
        );
    } catch {
        return liftPositionAboveTerrain(position, clearanceMeters);
    }
};

const refinePrimitivePositionAboveTerrain = (position, clearanceMeters, applyPosition) => {
    if (!position || typeof applyPosition !== 'function') return;
    if (!ENABLE_TERRAIN_POSITION_ADJUSTMENT) return;
    liftPositionAboveTerrainAsync(position, clearanceMeters).then((terrainPosition) => {
        if (!terrainPosition) return;
        applyPosition(terrainPosition);
        try {
            window.$viewer?.scene?.requestRender?.();
        } catch {
            // ignore render requests while the viewer is being torn down
        }
    });
};

const liftLinePositionsAboveTerrain = (positions) => {
    if (!Array.isArray(positions)) return positions;
    if (!ENABLE_TERRAIN_POSITION_ADJUSTMENT) return positions;
    return positions.map(position => liftPositionAboveTerrain(position, LINE_TERRAIN_CLEARANCE_METERS));
};

const getDepthVisibleLineId = (key) => `${key}__depthVisibleLine`;
const getGroundProjectionLineId = (key) => `${key}__groundProjection`;
const isGroundPathLineKey = (key) => String(key || '').endsWith('lineEntity');

const hasElevatedLinePositions = (positions) => {
    if (!Array.isArray(positions)) return false;
    return positions.some((position) => {
        try {
            const cartographic = Cesium.Cartographic.fromCartesian(position);
            return Number.isFinite(cartographic?.height)
                && cartographic.height > ELEVATED_LINE_HEIGHT_THRESHOLD_METERS;
        } catch {
            return false;
        }
    });
};

const getIconPrimitivePosition = (position) => liftPositionAboveTerrain(position, MARKER_TERRAIN_CLEARANCE_METERS);
const getLabelPrimitivePosition = (position) => liftPositionAboveTerrain(position, LABEL_TERRAIN_CLEARANCE_METERS);

const projectPositionsToGround = (positions) => {
    if (!Array.isArray(positions)) return positions;
    return positions.map((position) => {
        try {
            const cartographic = Cesium.Cartographic.fromCartesian(position);
            return Cesium.Cartesian3.fromRadians(
                cartographic.longitude,
                cartographic.latitude,
                0
            );
        } catch {
            return position;
        }
    });
};

const toTerrainAbsoluteLinePositions = (positions) => {
    if (!Array.isArray(positions)) return positions;
    return positions.map(position => toTerrainAbsolutePosition(position, LINE_TERRAIN_CLEARANCE_METERS));
};

const refineElevatedLinePositions = async (key, positions) => {
    const viewer = window.$viewer;
    if (!viewer?.entities || !Array.isArray(positions) || positions.length < 2) return;

    const version = (elevatedLineRefineVersions.get(key) || 0) + 1;
    elevatedLineRefineVersions.set(key, version);

    const refinedPositions = await Promise.all(
        positions.map(position => toTerrainAbsolutePositionAsync(position, LINE_TERRAIN_CLEARANCE_METERS))
    );

    if (elevatedLineRefineVersions.get(key) !== version) return;

    const entity = viewer.entities.getById?.(key);
    if (entity?.polyline) {
        entity.polyline.positions = refinedPositions;
        viewer.scene?.requestRender?.();
    }
};

const upsertGroundPathLineEntity = (key, positions, color, isShow) => {
    const viewer = window.$viewer;
    if (!viewer?.entities || !Array.isArray(positions) || positions.length < 2) return null;

    const lineColor = color || Cesium.Color.WHITE;
    const existing = viewer.entities.getById?.(key);

    if (existing?.polyline) {
        existing.polyline.positions = positions;
        existing.polyline.material = lineColor;
        existing.polyline.show = isShow;
        existing.show = isShow;
        return existing;
    }

    return viewer.entities.add({
        id: key,
        show: isShow,
        polyline: {
            positions,
            width: 4,
            material: lineColor,
            clampToGround: true,
            show: isShow,
            zIndex: 20
        }
    });
};

const upsertElevatedPathLineEntity = (key, positions, color, isShow) => {
    const viewer = window.$viewer;
    if (!viewer?.entities || !Array.isArray(positions) || positions.length < 2) return null;

    const renderPositions = toTerrainAbsoluteLinePositions(positions);
    const lineColor = color || Cesium.Color.WHITE;
    const depthColor = typeof lineColor.withAlpha === 'function'
        ? lineColor.withAlpha(0.65)
        : lineColor;
    const existing = viewer.entities.getById?.(key);

    if (existing?.polyline) {
        existing.polyline.positions = renderPositions;
        existing.polyline.material = lineColor;
        existing.polyline.depthFailMaterial = depthColor;
        existing.polyline.clampToGround = false;
        existing.polyline.show = isShow;
        existing.show = isShow;
        refineElevatedLinePositions(key, positions);
        return existing;
    }

    const entity = viewer.entities.add({
        id: key,
        show: isShow,
        polyline: {
            positions: renderPositions,
            width: 4,
            material: lineColor,
            depthFailMaterial: depthColor,
            clampToGround: false,
            show: isShow
        }
    });
    refineElevatedLinePositions(key, positions);
    return entity;
};

const upsertGroundProjectionLineEntity = (key, positions, color, isShow) => {
    const viewer = window.$viewer;
    if (!viewer?.entities || !Array.isArray(positions) || positions.length < 2) return null;

    const id = getGroundProjectionLineId(key);
    const baseColor = color || Cesium.Color.WHITE;
    const projectionColor = typeof baseColor.withAlpha === 'function'
        ? baseColor.withAlpha(0.28)
        : baseColor;
    const groundPositions = projectPositionsToGround(positions);
    const existing = viewer.entities.getById?.(id);

    if (existing?.polyline) {
        existing.polyline.positions = groundPositions;
        existing.polyline.material = projectionColor;
        existing.polyline.show = isShow;
        existing.show = isShow;
        return existing;
    }

    return viewer.entities.add({
        id,
        show: isShow,
        polyline: {
            positions: groundPositions,
            width: 4,
            material: projectionColor,
            clampToGround: true,
            show: isShow,
            zIndex: 10
        }
    });
};

const upsertDepthVisibleLineEntity = (key, positions, color, isShow) => {
    const viewer = window.$viewer;
    if (!viewer?.entities || !Array.isArray(positions) || positions.length < 2) return null;

    const id = getDepthVisibleLineId(key);
    const lineColor = color || Cesium.Color.WHITE;
    const depthColor = typeof lineColor.withAlpha === 'function'
        ? lineColor.withAlpha(0.85)
        : lineColor;
    const existing = viewer.entities.getById?.(id);

    if (existing?.polyline) {
        existing.polyline.positions = positions;
        existing.polyline.material = lineColor;
        existing.polyline.depthFailMaterial = depthColor;
        existing.polyline.show = isShow;
        return existing;
    }

    return viewer.entities.add({
        id,
        polyline: {
            positions,
            width: 4,
            material: lineColor,
            depthFailMaterial: depthColor,
            clampToGround: false,
            show: isShow
        }
    });
};

//引入store
// const store = useStore()

// 所有页面入口共用同一模型创建门禁。想定刷新、实时位置和异步 GLTF
// 加载可能同时请求同一实例；Map 只能保存一份引用，因此必须在加入
// Cesium 场景前完成 single-flight 和二次去重。
const pendingAgentModelCreations = new Map();
const blockedAgentModelIds = new Set();
const agentModelCreationRevisions = new Map();
let agentModelCreationEpoch = 0;

const normalizeAgentModelId = (id) => String(id ?? '').trim();
const isUsablePrimitive = (primitive) => {
    if (!primitive) return false;
    try {
        return typeof primitive.isDestroyed !== 'function' || !primitive.isDestroyed();
    } catch (_error) {
        return false;
    }
};

const invalidateAgentModelCreation = (id) => {
    const normalizedId = normalizeAgentModelId(id);
    if (!normalizedId) return;
    agentModelCreationRevisions.set(
        normalizedId,
        (agentModelCreationRevisions.get(normalizedId) || 0) + 1
    );
};

const blockAgentModelCreation = (id) => {
    const normalizedId = normalizeAgentModelId(id);
    if (!normalizedId) return;
    blockedAgentModelIds.add(normalizedId);
    invalidateAgentModelCreation(normalizedId);
};

const allowAgentModelCreation = (id) => {
    const normalizedId = normalizeAgentModelId(id);
    if (!normalizedId) return;
    blockedAgentModelIds.delete(normalizedId);
};

const resetAgentModelCreationState = () => {
    agentModelCreationEpoch += 1;
    blockedAgentModelIds.clear();
    agentModelCreationRevisions.clear();
    // 旧 promise 仍会完成，但 epoch 检查会销毁其未提交模型。清空后允许
    // 新 record 的同 ID 立即创建，不必等待旧 GLTF 请求结束。
    pendingAgentModelCreations.clear();
};

// Keep object identities for every runtime model committed to Cesium. The
// Vuex map can only retain the last object for a key, while an older duplicate
// may still be present in the scene after asynchronous model loading races.
const runtimeAgentScenePrimitives = new Map();

const registerRuntimeAgentScenePrimitive = (id, primitive) => {
    const normalizedId = normalizeAgentModelId(id);
    if (!normalizedId || !primitive) return;
    let primitives = runtimeAgentScenePrimitives.get(normalizedId);
    if (!primitives) {
        primitives = new Set();
        runtimeAgentScenePrimitives.set(normalizedId, primitives);
    }
    primitives.add(primitive);
};

const isPrimitiveDestroyed = (primitive) => {
    try {
        return typeof primitive?.isDestroyed === 'function' && primitive.isDestroyed();
    } catch (_error) {
        return false;
    }
};

const removePrimitiveFromCollection = (collection, primitive) => {
    if (!collection || !primitive || typeof collection.remove !== 'function') return false;
    try {
        if (typeof collection.contains === 'function' && !collection.contains(primitive)) return false;
        return collection.remove(primitive) !== false;
    } catch (_error) {
        return false;
    }
};

const removeRuntimeAgentScenePrimitives = (id) => {
    const normalizedId = normalizeAgentModelId(id);
    if (!normalizedId) return 0;
    blockAgentModelCreation(normalizedId);

    const tracked = runtimeAgentScenePrimitives.get(normalizedId);
    if (!tracked || tracked.size === 0) return 0;

    const viewer = window.$viewer;
    const collections = [
        store.getters.getLinePrimitiveColl,
        store.getters.getLabelPrimitiveColl,
        store.getters.getPointPrimitiveColl,
        store.getters.getBillboardCollection,
        store.getters.getPrimitiveColl,
        viewer?.scene?.primitives,
    ].filter(Boolean);

    let removed = 0;
    for (const primitive of tracked) {
        let removedFromCollection = false;
        for (const collection of collections) {
            if (removePrimitiveFromCollection(collection, primitive)) {
                removedFromCollection = true;
                break;
            }
        }
        if (!removedFromCollection && !isPrimitiveDestroyed(primitive)) {
            try { primitive.destroy?.(); } catch (_error) { void _error; }
        }
        removed += 1;
    }
    runtimeAgentScenePrimitives.delete(normalizedId);
    return removed;
};

//使用window.$viewer中的primitive创建模型，传入id，url和经纬度对象
const createAgent = async (id, url, position, color) => {
    const normalizedId = normalizeAgentModelId(id);
    if (!normalizedId || blockedAgentModelIds.has(normalizedId)) return false;

    const currentPrimitive = store.getters.getPrimitiveModel.get(normalizedId);
    if (isUsablePrimitive(currentPrimitive)) return currentPrimitive;

    const pendingCreation = pendingAgentModelCreations.get(normalizedId);
    if (pendingCreation) return pendingCreation;

    const creationEpoch = agentModelCreationEpoch;
    const creationRevision = agentModelCreationRevisions.get(normalizedId) || 0;
    const isCreationStale = () => (
        creationEpoch !== agentModelCreationEpoch ||
        creationRevision !== (agentModelCreationRevisions.get(normalizedId) || 0) ||
        blockedAgentModelIds.has(normalizedId)
    );

    const creationPromise = (async () => {
      try {
        const renderPosition = toTerrainRelativePosition(position, MODEL_TERRAIN_CLEARANCE_METERS);
        // 验证基本参数
        if (!url || !renderPosition) {
            console.warn('createAgent: 缺少必要参数', { id: normalizedId, url, position });
            return false;
        }
        
        // 验证viewer是否存在
        if (!window.$viewer) {
            console.warn('createAgent: viewer未初始化');
            return false;
        }
        
        // 验证position是否有效
        if (!renderPosition || !isFinite(renderPosition.x) || !isFinite(renderPosition.y) || !isFinite(renderPosition.z)) {
            console.warn('createAgent: 位置坐标无效', position);
            return false;
        }
        
        let useColor = store.getters.getshowColorCamp
        let hpr = new Cesium.HeadingPitchRoll(40, Cesium.Math.toRadians(90), 0); // 旋转90度
        let orientation = Cesium.Transforms.headingPitchRollToFixedFrame(renderPosition, hpr);
        
        // 验证变换矩阵是否有效
        if (!orientation || !isFinite(orientation[0]) || !isFinite(orientation[5]) || !isFinite(orientation[10])) {
            console.warn('createAgent: 变换矩阵无效', orientation);
            return false;
        }
        
        // 等待模型加载完成
        const model = await Cesium.Model.fromGltfAsync({
            url: url,
            id: normalizedId,
            name: 'agentKeyModel',
            modelMatrix: orientation,
            heightReference: getTerrainHeightReference(),
            scene: window.$viewer.scene,
            minimumPixelSize: 32,
            maximumScale: 20000,
            shadows: Cesium.ShadowMode.DISABLED,

            ...(useColor ? { 
                color: Cesium.Color.fromCssColorString(color.campColor),
                colorBlendMode: Cesium.ColorBlendMode.REPLACE
            } : {
              color: Cesium.Color.WHITE,
              colorBlendMode: Cesium.ColorBlendMode.REPLACE
            })
        });

        if (isCreationStale()) {
            model.destroy?.();
            return false;
        }

        // 另一个页面入口可能未经过本模块的 pending map，但已经在 await
        // 期间完成提交。只保留场景中已经存在的那一份。
        const existingAfterLoad = store.getters.getPrimitiveModel.get(normalizedId);
        if (isUsablePrimitive(existingAfterLoad)) {
            model.destroy?.();
            return existingAfterLoad;
        }

        // 添加到场景
        const primitive = window.$viewer.scene.primitives.add(model);

        registerRuntimeAgentScenePrimitive(normalizedId, primitive);

        if (isCreationStale()) {
            window.$viewer.scene.primitives.remove(primitive);
            const tracked = runtimeAgentScenePrimitives.get(normalizedId);
            tracked?.delete(primitive);
            if (tracked?.size === 0) runtimeAgentScenePrimitives.delete(normalizedId);
            return false;
        }
        
        // 存储到 store
        store.commit('SET_PrimitiveModel', { key: normalizedId, value: primitive });
        store.commit('SET_ModelCampColor', { key: normalizedId, value: color.campColor });
        
        return primitive;
      } catch (error) {
        console.error('Error creating agent:', error);
        return false;
      }
    })();

    pendingAgentModelCreations.set(normalizedId, creationPromise);
    try {
        return await creationPromise;
    } finally {
        if (pendingAgentModelCreations.get(normalizedId) === creationPromise) {
            pendingAgentModelCreations.delete(normalizedId);
        }
    }
}

// Cesium 的 trackedEntity 只能跟踪 Entity，而装备模型使用的是 Primitive。
// 创建一个不可见的 Entity 作为运行时模型的位置代理，使相机可以持续跟随导弹等分离实例。
const trackRuntimePrimitive = (id) => {
    const viewer = window.$viewer;
    if (!viewer || !id) return null;

    const trackerId = `${id}__runtimePrimitiveTracker`;
    let tracker = viewer.entities.getById(trackerId);

    if (!tracker) {
        let lastPosition;
        const position = new Cesium.CallbackProperty((_time, result) => {
            const primitiveMap = store.getters.getPrimitiveModel;
            const primitive = primitiveMap.get(id);
            const modelMatrix = primitive?.modelMatrix;

            if (modelMatrix) {
                lastPosition = Cesium.Matrix4.getTranslation(
                    modelMatrix,
                    result || new Cesium.Cartesian3()
                );
                return lastPosition;
            }

            const label = primitiveMap.get(`${id}dialogPosition_canvasLabel`)
                || primitiveMap.get(`${id}dialogPosition_icon`);
            if (label?.position) {
                lastPosition = Cesium.Cartesian3.clone(
                    label.position,
                    result || new Cesium.Cartesian3()
                );
                return lastPosition;
            }

            const runtimePosition = store.getters.getAllAgentPosition
                ?.find(item => String(item.uildsrc) === String(id));
            if (runtimePosition) {
                lastPosition = Cesium.Cartesian3.fromDegrees(
                    Number(runtimePosition.PARAM_longitude),
                    Number(runtimePosition.PARAM_latitude),
                    Number(runtimePosition.PARAM_amsl) || 0,
                    undefined,
                    result || new Cesium.Cartesian3()
                );
            }

            return lastPosition;
        }, false);

        tracker = viewer.entities.add({
            id: trackerId,
            position,
            show: false
        });
    }

    viewer.trackedEntity = tracker;
    return tracker;
};

// 创建点的函数
const createPoint = (position, id, isShow, color) => {
    if(isShow === undefined) {
        isShow = true
    }
    if(!color) {
        color = Cesium.Color.BLUE
    }
    const viewer = window.$viewer;
    const renderPosition = toTerrainRelativePosition(position, MARKER_TERRAIN_CLEARANCE_METERS);
    if (viewer?.entities) {
        removeViewerEntityById(id);
        const pointWay = viewer.entities.add({
          id: id,
          name: "agentPoint",
          position: renderPosition,
          show: isShow,
          point: {
            pixelSize: 8,
            color: color,
            show: isShow,
            heightReference: getTerrainHeightReference(),
            disableDepthTestDistance: Number.POSITIVE_INFINITY,
          }
        });
        store.commit('SET_PrimitiveModel', { key: id, value: pointWay });
        return pointWay;
    }

    const pointPrimitives = store.getters.getPointPrimitiveColl;
    const fallbackPosition = liftPositionAboveTerrain(position, MARKER_TERRAIN_CLEARANCE_METERS);
    const pointWay = pointPrimitives.add({
      id: id,
      name: "agentPoint",
      position: fallbackPosition,
      pixelSize: 8,
      color: color,
      show: isShow,
      disableDepthTestDistance: Number.POSITIVE_INFINITY,
    //   heightReference: Cesium.HeightReference.CLAMP_TO_GROUND // 贴地设置
    });
    refinePrimitivePositionAboveTerrain(position, MARKER_TERRAIN_CLEARANCE_METERS, (terrainPosition) => {
      pointWay.position = terrainPosition;
    });
    store.commit('SET_PrimitiveModel', { key: id, value: pointWay });
    return pointWay;
};

// 创建任务路径上点顺序标签的函数
const createLabel = (position, index, id, name, isShow) => {
    const viewer = window.$viewer;
    const renderPosition = toTerrainRelativePosition(position, LABEL_TERRAIN_CLEARANCE_METERS);
    if (viewer?.entities) {
      removeViewerEntityById(id);
      const label = viewer.entities.add({
        id: id,
        name: name,
        position: renderPosition,
        show: isShow,
        label: {
          text: (index + 1).toString(),
          fillColor: Cesium.Color.WHITE,
          backgroundColor: Cesium.Color.BLACK,
          font: '24px sans-serif',
          style: Cesium.LabelStyle.FILL_AND_OUTLINE,
          outlineWidth: 2,
          pixelOffset: Cesium.Cartesian2.ZERO,
          show: isShow,
          heightReference: getTerrainHeightReference(),
          disableDepthTestDistance: Number.POSITIVE_INFINITY,
        }
      });
      store.commit('SET_PrimitiveModel', { key: id, value: label });
      return label;
    }

    const labelPrimitives = store.getters.getLabelPrimitiveColl;
    const fallbackPosition = liftPositionAboveTerrain(position, LABEL_TERRAIN_CLEARANCE_METERS);
    const label = labelPrimitives.add({
      position: fallbackPosition,
      text: (index + 1).toString(), // 使用索引作为编号
      fillColor: Cesium.Color.WHITE,
      backgroundColor: Cesium.Color.BLACK,
      font: '24px sans-serif',
      id: id,
      name: name,
      style: Cesium.LabelStyle.FILL_AND_OUTLINE,
      outlineWidth: 2,
      pixelOffset: Cesium.Cartesian2.ZERO,
      show: isShow, // 根据 showLabel 的值控制显示/隐藏
      disableDepthTestDistance: Number.POSITIVE_INFINITY,
    });
    refinePrimitivePositionAboveTerrain(position, LABEL_TERRAIN_CLEARANCE_METERS, (terrainPosition) => {
      label.position = terrainPosition;
    });
    store.commit('SET_PrimitiveModel', { key: id, value: label });
    return label;
};

  // 使用primitive创建线段
const createPrimitiveLine = (key, newpositions, color, isShow, visualStyle = {}) => {
    let linePrimitive = store.getters.getLinePrimitiveColl;
    const renderPositions = liftLinePositionsAboveTerrain(newpositions);
    if(!color) {
        color = Cesium.Color.WHITE
    }
    if (ENABLE_TERRAIN_POSITION_ADJUSTMENT && isGroundPathLineKey(key)) {
      const pathLine = upsertGroundPathLineEntity(key, newpositions, color, isShow);
      removeViewerEntityById(getGroundProjectionLineId(key));
      removeViewerEntityById(getDepthVisibleLineId(key));

      if (pathLine) {
        store.commit('SET_PrimitiveModel', { key, value: pathLine });
        return pathLine;
      }
    }
    removeViewerEntityById(key);
    removeViewerEntityById(getGroundProjectionLineId(key));
    removeViewerEntityById(getDepthVisibleLineId(key));
    if (!linePrimitive) {
      linePrimitive = window.$viewer?.scene?.primitives?.add
        ? window.$viewer.scene.primitives.add(new Cesium.PolylineCollection())
        : new Cesium.PolylineCollection();
      linePrimitive.disableDepthTestDistance = LINE_DEPTH_DISABLE_DISTANCE;
      store.commit('SET_linePrimitiveColl', linePrimitive);
    }
    const materialOptions = { color };
    if (visualStyle.materialType === 'PolylineDash') {
      materialOptions.gapColor = Cesium.Color.TRANSPARENT;
      materialOptions.dashLength = visualStyle.dashLength ?? 16;
      materialOptions.dashPattern = visualStyle.dashPattern ?? 0x00ff;
    }
    const polyline = linePrimitive.add({
      positions: renderPositions,
      width: visualStyle.lineWidth ?? 2.0,
      material: Cesium.Material.fromType(visualStyle.materialType ?? 'Color', materialOptions),
      id: key,
      show: isShow,
    //   clampToGround: true // 贴地设置
    });
    polyline.__lavicVisualStyleKey = visualStyle.styleKey ?? '';
    // 将 polyline 存储到 Vuex
    removeViewerEntityById(getDepthVisibleLineId(key));
    store.commit('SET_PrimitiveModel', { key, value: polyline });
    return polyline;
};

// 全局Canvas标牌生成器实例
let globalLabelGenerator = null;
const instanceLabels = new Map(); // 存储所有实例标牌
const labelContentCache = new Map(); // 存储标牌内容缓存，用于检测变化
const labelConfigCache = new Map(); // 存储标牌的完整配置信息

// 标牌状态管理
const labelStates = new Map(); // 存储标牌状态信息
const labelCreationLocks = new Map(); // 防止重复创建的锁
const labelUpdateThrottle = new Map(); // 更新节流控制

const readPositiveEnvNumber = (name, fallback, minValue = 1) => {
    const raw = import.meta.env?.[name];
    const parsed = Number(raw);
    return Number.isFinite(parsed) && parsed >= minValue ? parsed : fallback;
};
const LABEL_UPDATE_TARGET_FPS = readPositiveEnvNumber('VITE_LAVIC_LABEL_UPDATE_FPS', 45);
const LABEL_UPDATE_INTERVAL_MS = 1000 / LABEL_UPDATE_TARGET_FPS;
const LABEL_UPDATE_MIN_INTERVAL_MS = readPositiveEnvNumber('VITE_LAVIC_LABEL_UPDATE_MIN_INTERVAL_MS', 250, 0);

// 标牌监控和恢复系统
let labelMonitorInterval = null;
const MONITOR_INTERVAL = 120000; // 增加到2分钟检查间隔，减少不必要的检查
const labelCreationTime = new Map(); // 记录标牌创建时间
const labelCanvasRefs = new Map(); // 跟踪Canvas引用，防止被意外清理

// 内存管理
let memoryCleanupInterval = null;
const MEMORY_CLEANUP_INTERVAL = 600000; // 增加到10分钟清理一次内存

// 添加重建冷却机制，防止频繁重建
const rebuildCooldown = new Map();
const REBUILD_COOLDOWN_TIME = 30000; // 30秒重建冷却期

// 生成标牌内容的唯一键，用于检测变化
const generateLabelContentKey = (config) => {
  try {
    // 生成基于内容的唯一键
    const keyData = {
      title: config.title,
      subtitle: config.subtitle,
      customParams: config.customParams?.map(param => `${param.name}:${param.value}`).join('|') || '',
      iconUrl: config.iconUrl
    };
    return JSON.stringify(keyData);
  } catch (error) {
    console.warn('生成标牌内容键失败:', error);
    return Date.now().toString(); // 降级处理
  }
};

// 初始化全局标牌生成器
const initLabelGenerator = () => {
  if (!globalLabelGenerator && window.$viewer) {
    globalLabelGenerator = new DynamicLabelGenerator();
    
    // 启动内存清理
    startMemoryManagement();
  }
  return globalLabelGenerator;
};

// 启动内存管理
const startMemoryManagement = () => {
  if (memoryCleanupInterval) return;
  
  memoryCleanupInterval = setInterval(() => {
    try {
      if (globalLabelGenerator) {
        // 执行健康检查
        const health = globalLabelGenerator.healthCheck();
        
        // 如果有问题，执行强制清理
        if (health.issues.length > 0) {
          console.warn('检测到Canvas健康问题:', health.issues);
          const cleaned = globalLabelGenerator.forceCleanup();
          console.log(`强制清理了 ${cleaned} 个Canvas`);
        }
        
        // 定期适度清理
        globalLabelGenerator.dispose();
        
        // 手动提示垃圾回收
        if (window.gc) {
          window.gc();
        }
      }
    } catch (error) {
      console.error('内存管理出错:', error);
    }
  }, MEMORY_CLEANUP_INTERVAL);
  
  console.log('内存管理系统已启动');
};

// 停止内存管理
const stopMemoryManagement = () => {
  if (memoryCleanupInterval) {
    clearInterval(memoryCleanupInterval);
    memoryCleanupInterval = null;
    console.log('内存管理系统已停止');
  }
};

// 安全更新Billboard图像 - 支持ImageBitmap和Canvas
const safeUpdateBillboardImage = (billboard, newImageSource, labelId) => {
    try {
        if (!billboard || isCesiumObjectDestroyed(billboard)) {
            return false;
        }
        
        // 检查图像源有效性
        if (!newImageSource) {
            console.warn(`无效的图像源，跳过更新: ${labelId}`);
            return false;
        }
        
        // 对Canvas进行额外检查
        if (newImageSource instanceof HTMLCanvasElement) {
            if (newImageSource.width === 0 || newImageSource.height === 0) {
                console.warn(`无效的Canvas尺寸，跳过更新: ${labelId}`);
                return false;
            }
        }
        
        // 立即更新Billboard图像（仅处理Canvas）
        if (billboard.billboard) {
            billboard.billboard.image = newImageSource;
        } else {
            billboard.image = newImageSource;
        }
        
        // Canvas不需要特殊的清理逻辑，只需要确保引用正确保存
        
        // 只有Canvas需要保存引用以供监控
        if (newImageSource instanceof HTMLCanvasElement) {
            labelCanvasRefs.set(labelId, newImageSource);
        }
        
        return true;
    } catch (error) {
        console.warn(`更新Billboard图像失败 (${labelId}):`, error);
        return false;
    }
};

// 检查标牌是否正在创建中
const isLabelBeingCreated = (labelId) => {
    return labelCreationLocks.has(labelId);
};

// 设置标牌创建锁
const setLabelCreationLock = (labelId) => {
    labelCreationLocks.set(labelId, Date.now());
    // 30秒后自动释放锁，防止死锁
    setTimeout(() => {
        labelCreationLocks.delete(labelId);
    }, 30000);
};

// 释放标牌创建锁
const releaseLabelCreationLock = (labelId) => {
    labelCreationLocks.delete(labelId);
};

// 创建文字军牌的函数 - 使用Canvas动态生成
const createFllowDialog = async (insData, position, id, name, _num, imgUrl, isShow) => {
    const labelId = id + '_canvasLabel';
    
    // 验证基本参数
    if (!insData || !position || !id) {
        console.warn(`创建标牌参数无效: ${labelId}`, { insData, position, id });
        return null;
    }
    
    // 验证位置坐标
    if (!position || !isFinite(position.x) || !isFinite(position.y) || !isFinite(position.z)) {
        console.warn(`标牌位置坐标无效: ${labelId}`, position);
        return null;
    }
    
    // 检查是否正在创建中，防止重复创建
    if (isLabelBeingCreated(labelId)) {
        console.log(`标牌 ${labelId} 正在创建中，跳过重复创建`);
        return null;
    }
    
    // 检查标牌是否已存在且有效
    const existingLabel = instanceLabels.get(labelId);
    if (existingLabel && !isCesiumObjectDestroyed(existingLabel)) {
        console.log(`标牌 ${labelId} 已存在且有效，跳过创建`);
        return existingLabel;
    }
    
    // 设置创建锁
    setLabelCreationLock(labelId);
    
    try {
        // 确保标牌生成器已初始化
        const labelGenerator = initLabelGenerator();
        if (!labelGenerator || !window.$viewer) {
            console.warn('标牌生成器或viewer未初始化');
            releaseLabelCreationLock(labelId);
            return null;
        }

        const billboardCollection = store.getters.getBillboardCollection;
        const viewer = window.$viewer;
        
        // 检查billboardCollection是否存在，如果不存在则跳过创建
        if (!billboardCollection && !viewer?.entities) {
            console.warn(`BillboardCollection未初始化，无法创建标牌: ${labelId}`);
            releaseLabelCreationLock(labelId);
            return null;
        }

        // 安全清理可能存在的旧标牌
        if (existingLabel) {
            try {
                removeOverlayObject(existingLabel, billboardCollection);
                instanceLabels.delete(labelId);
                labelCanvasRefs.delete(labelId);
                labelStates.delete(labelId);
                store.commit('REMOVE_PrimitiveModel', labelId);
            } catch (cleanupError) {
                console.warn(`清理旧标牌失败 (${labelId}):`, cleanupError);
            }
        }

        // 确定样式和状态
        const campName = insData.agentCamp || '';
        const style = campName.includes('红') ? 'military' : 'modern';
        const healthPoint = insData.healthPoint || 100;
        const status = healthPoint > 80 ? 'success' : 
                      healthPoint > 50 ? 'normal' : 
                      healthPoint > 20 ? 'warning' : 'error';

        // 准备自定义参数
        const customParams = [];
        
        // 添加坐标信息
        if (position) {
            const cartographic = Cesium.Cartographic.fromCartesian(position);
            const longitude = Cesium.Math.toDegrees(cartographic.longitude);
            const latitude = Cesium.Math.toDegrees(cartographic.latitude);
            const height = cartographic.height;
            
            // 格式化经纬度显示，添加方向标识
            const formatCoordinates = (longitude, latitude) => {
                const lonDir = longitude >= 0 ? 'E' : 'W';
                const latDir = latitude >= 0 ? 'N' : 'S';
                const lonStr = Math.abs(longitude).toFixed(6);
                const latStr = Math.abs(latitude).toFixed(6);
                return `${lonStr}°${lonDir}, ${latStr}°${latDir}`;
            };
            
            customParams.push(
                { name: '经纬度（°）', value: formatCoordinates(longitude, latitude) },
                { name: '高度（m）', value: Math.round(height) }
            );
        }

        // 生成标牌配置 - 增大尺寸以显示完整数据
        const labelConfig = {
            title: insData.agentName || insData.title || '未知实例',
            subtitle: insData.instanceName || '',
            customParams: customParams,
            status: status,
            style: style,
            width: 480,
            autoHeight: true,
            iconUrl: imgUrl
        };

        // 生成纹理（最多重试3次）
        let texture = null;
        let retryCount = 0;
        const maxRetries = 3;
        
        while (retryCount < maxRetries && !texture) {
            try {
                texture = await labelGenerator.generateTexture(labelConfig);
                if (!texture || !texture.ready) {
                    throw new Error('纹理生成失败或未就绪');
                }
                break;
            } catch (textureError) {
                retryCount++;
                console.warn(`纹理生成失败 (尝试 ${retryCount}/${maxRetries}):`, textureError);
                
                if (retryCount < maxRetries) {
                    // 等待一段时间后重试
                    await new Promise(resolve => setTimeout(resolve, 100 * retryCount));
                } else {
                    console.error(`标牌 ${labelId} 纹理生成彻底失败`);
                    releaseLabelCreationLock(labelId);
                    return null;
                }
            }
        }

        let imageSource = null;
        
        // 使用Canvas
        if (texture.type === 'canvas' && texture.canvas) {
            imageSource = texture.canvas;
            labelCanvasRefs.set(labelId, texture.canvas);
            console.log(`使用Canvas创建标牌 (${labelId}): ${texture.canvas.width}x${texture.canvas.height}`);
        }
        
        if (!imageSource) {
            console.error(`无法获取有效的图像源: ${labelId}`);
            releaseLabelCreationLock(labelId);
            return null;
        }

        // 创建Billboard标牌
        const labelRenderPosition = getLabelOverlayPosition(position);
        const labelPrimitivePosition = getLabelPrimitivePosition(position);

        const billboard = viewer?.entities ? viewer.entities.add({
            id: labelId,
            position: labelRenderPosition,
            show: isShow !== false,
            billboard: {
                image: imageSource,
                scale: 1.0,
                pixelOffset: new Cesium.Cartesian2(LABEL_RIGHT_OFFSET_PIXELS, OVERLAY_UP_OFFSET_PIXELS),
                horizontalOrigin: Cesium.HorizontalOrigin.LEFT,
                verticalOrigin: Cesium.VerticalOrigin.CENTER,
                show: isShow !== false,
                heightReference: getTerrainHeightReference(),
                disableDepthTestDistance: Number.POSITIVE_INFINITY
            }
        }) : billboardCollection.add({
            position: labelPrimitivePosition,
            image: imageSource,
            scale: 1.0,
            pixelOffset: new Cesium.Cartesian2(LABEL_RIGHT_OFFSET_PIXELS, OVERLAY_UP_OFFSET_PIXELS),
            horizontalOrigin: Cesium.HorizontalOrigin.LEFT,
            verticalOrigin: Cesium.VerticalOrigin.CENTER,
            id: labelId,
            show: isShow !== false, // 默认显示，除非明确设置为false
            disableDepthTestDistance: Number.POSITIVE_INFINITY
        });
        if (!viewer?.entities) {
            refinePrimitivePositionAboveTerrain(position, LABEL_TERRAIN_CLEARANCE_METERS, (terrainPosition) => {
                setOverlayPosition(billboard, terrainPosition);
            });
        }
        // 存储标牌引用和状态
        instanceLabels.set(labelId, billboard);
        labelConfigCache.set(labelId, labelConfig);
        labelCreationTime.set(labelId, Date.now());
        labelContentCache.set(labelId, generateLabelContentKey(labelConfig));
        
        // 设置标牌状态
        labelStates.set(labelId, {
            isHealthy: true,
            lastCheck: Date.now(),
            rebuildCount: 0,
            position: position
        });
        
        store.commit('SET_PrimitiveModel', { key: labelId, value: billboard });

        // 启动监控系统（如果还没启动）
        if (!labelMonitorInterval) {
            startLabelMonitoring();
        }

        console.log(`标牌创建成功: ${labelId}`);
        releaseLabelCreationLock(labelId);
        return billboard;

    } catch (error) {
        console.error(`创建Canvas标牌失败 (${labelId}):`, error);
        releaseLabelCreationLock(labelId);
        return null;
    }
};

// GPU优化的标牌更新系统
const updateQueue = new Map(); // 更新队列
let isProcessingUpdates = false;
const MAX_UPDATES_PER_FRAME = Math.max(
    1,
    Math.floor(readPositiveEnvNumber('VITE_LAVIC_LABEL_UPDATES_PER_FRAME', 3))
); // 每帧处理多个标牌更新，避免多实例运行时积压

// 节流更新函数 - 增强版本
const throttledUpdate = (labelId, updates) => {
    const now = Date.now();
    const lastUpdate = labelUpdateThrottle.get(labelId) || 0;
    
    // 如果更新太频繁，跳过本次更新
    if (now - lastUpdate < LABEL_UPDATE_MIN_INTERVAL_MS) {
        return;
    }
    
    labelUpdateThrottle.set(labelId, now);
    
    // 将更新请求加入队列
    updateQueue.set(labelId, {
        updates: updates,
        timestamp: now
    });
    
    // 启动处理循环
    if (!isProcessingUpdates) {
        processUpdateQueue();
    }
};

// 处理更新队列 - 优化版本
const processUpdateQueue = () => {
    if (updateQueue.size === 0) {
        isProcessingUpdates = false;
        return;
    }
    
    isProcessingUpdates = true;
    let processed = 0;
    
    // 每次处理限定数量的更新
    const entries = Array.from(updateQueue.entries()).slice(0, MAX_UPDATES_PER_FRAME);
    
    const processNext = async () => {
        if (processed >= entries.length) {
            // 继续处理剩余的更新，增加处理间隔
            setTimeout(processUpdateQueue, LABEL_UPDATE_INTERVAL_MS);
            return;
        }
        
        const [labelId, updateData] = entries[processed];
        updateQueue.delete(labelId);
        
        try {
            await performLabelUpdate(labelId, updateData.updates);
        } catch (error) {
            console.warn(`标牌更新失败 (${labelId}):`, error);
        }
        
        processed++;
        
        // 使用requestAnimationFrame确保不阻塞主线程
        requestAnimationFrame(processNext);
    };
    
    processNext();
};

// 执行实际的标牌更新 - 增强版本
const performLabelUpdate = async (fullLabelId, updates) => {
    // 检查是否正在创建中
    if (isLabelBeingCreated(fullLabelId)) {
        return;
    }
    
    const labelGenerator = initLabelGenerator();
    if (!labelGenerator) return;

    const existingLabel = instanceLabels.get(fullLabelId);
    
    if (!existingLabel || isCesiumObjectDestroyed(existingLabel)) {
        console.warn(`标牌不存在或已销毁: ${fullLabelId}`);
        return;
    }
    
    if (updates) {
        // 获取原有配置
        const originalConfig = labelConfigCache.get(fullLabelId) || {
            style: 'modern',
            status: 'normal',
            width: 480,
            autoHeight: true
        };
        
        // 合并配置
        const updateConfig = {
            ...originalConfig,
            ...updates
        };
        
        // 检查内容变化
        const contentKey = generateLabelContentKey(updateConfig);
        const lastContentKey = labelContentCache.get(fullLabelId);
        
        // 只有内容真正变化时才更新
        if (contentKey !== lastContentKey) {
            try {
                // 使用GPU优化的纹理生成
                const texture = await labelGenerator.generateTexture(updateConfig);
                
                if (texture && texture.ready && texture.canvas) {
                    const success = safeUpdateBillboardImage(existingLabel, texture.canvas, fullLabelId);
                    
                    if (success) {
                        labelContentCache.set(fullLabelId, contentKey);
                        labelConfigCache.set(fullLabelId, updateConfig);
                        labelCreationTime.set(fullLabelId, Date.now());
                        labelCanvasRefs.set(fullLabelId, texture.canvas);
                        
                        // 更新标牌状态
                        const state = labelStates.get(fullLabelId) || {};
                        labelStates.set(fullLabelId, {
                            ...state,
                            isHealthy: true,
                            lastCheck: Date.now()
                        });
                        
                        console.log(`标牌更新成功: ${fullLabelId}`);
                    }
                } else {
                    console.warn(`GPU优化纹理生成失败 (${fullLabelId})`);
                }
            } catch (error) {
                console.warn(`GPU优化标牌更新失败 (${fullLabelId}):`, error);
                // 不删除缓存，避免频繁重试
            }
        }
    }
};

// 更新标牌内容 - GPU优化版本
const updateFllowDialog = async (id, updates) => {
    const fullLabelId = id + '_canvasLabel';
    
    // 检查标牌是否存在
    const existingLabel = instanceLabels.get(fullLabelId);
    if (!existingLabel || isCesiumObjectDestroyed(existingLabel)) {
        return;
    }
    
    // 检查GPU负载，如果过高则使用节流
    const labelGenerator = initLabelGenerator();
    if (labelGenerator && labelGenerator.gpuLoad > 70) {
        throttledUpdate(fullLabelId, updates);
    } else {
        // GPU负载正常，但仍使用节流避免过于频繁的更新
        throttledUpdate(fullLabelId, updates);
    }
};

// 批量创建标牌
const batchCreateFllowDialog = async (instanceList) => {
    const results = [];
    for (const instance of instanceList) {
        try {
            const result = await createFllowDialog(
                instance.data,
                instance.position,
                instance.id,
                instance.name,
                0,
                instance.imgUrl,
                instance.isShow
            );
            results.push(result);
            
            // 在批量创建时添加短暂延迟，避免同时创建太多
            await new Promise(resolve => setTimeout(resolve, 10));
        } catch (error) {
            console.error(`批量创建标牌失败 (${instance.id}):`, error);
            results.push(null);
        }
    }
    return results;
};

// 清理所有标牌
const clearAllFllowDialogs = () => {
    
    const billboardCollection = store.getters.getBillboardCollection;
    
    // 清理所有标牌实例，包括ImageBitmap资源
    instanceLabels.forEach((billboard, labelId) => {
        try {
            // 清理ImageBitmap资源
            const billboardImage = billboard.billboard?.image?.getValue
                ? billboard.billboard.image.getValue(Cesium.JulianDate.now())
                : (billboard.billboard?.image || billboard.image);
            if (billboardImage instanceof ImageBitmap && billboardImage.close) {
                try {
                    billboardImage.close();
                } catch (closeError) {
                    console.warn(`释放ImageBitmap失败 (${labelId}):`, closeError);
                }
            }
            
            // 只有在billboardCollection存在时才尝试移除
            removeOverlayObject(billboard, billboardCollection);
            store.commit('REMOVE_PrimitiveModel', labelId);
        } catch (error) {
            console.warn(`清理标牌失败 (${labelId}):`, error);
        }
    });
    
    // 清理所有缓存和状态
    instanceLabels.clear();
    labelContentCache.clear();
    labelConfigCache.clear();
    labelCreationTime.clear();
    labelCanvasRefs.clear();
    labelStates.clear();
    labelCreationLocks.clear();
    labelUpdateThrottle.clear();
    rebuildCooldown.clear();
    
    // 停止监控
    stopLabelMonitoring();
    stopMemoryManagement();
    
    // 清理Canvas生成器
    if (globalLabelGenerator) {
        globalLabelGenerator.dispose();
        globalLabelGenerator = null;
    }
};

// 启动标牌监控系统 - 优化版本，减少不必要的重建
const startLabelMonitoring = () => {
    if (labelMonitorInterval) return;
    
    labelMonitorInterval = setInterval(() => {
        try {
            if (!globalLabelGenerator) return;
            
            const currentTime = Date.now();
            let rebuiltCount = 0;
            let checkedCount = 0;
        
            // 检查所有标牌，但减少检查频率
            instanceLabels.forEach((billboard, labelId) => {
                try {
                    checkedCount++;
                    
                    // 检查Billboard是否存在且有效
                    if (!billboard || isCesiumObjectDestroyed(billboard)) {
                        return;
                    }
                    
                    // 获取标牌状态
                    const state = labelStates.get(labelId) || {};
                    
                    // 检查重建冷却期
                    const lastRebuild = rebuildCooldown.get(labelId) || 0;
                    if (currentTime - lastRebuild < REBUILD_COOLDOWN_TIME) {
                        return; // 还在冷却期内，跳过检查
                    }
                    
                    // 检查Canvas引用
                    const canvasRef = labelCanvasRefs.get(labelId);
                    if (!canvasRef) {
                        console.warn(`Canvas引用丢失: ${labelId}`);
                        // 标记需要重建，但不立即执行
                        state.needsRebuild = true;
                        labelStates.set(labelId, state);
                        return;
                    }
                    
                    // 降低损坏检测的敏感度，只检查明显的问题
                    if (globalLabelGenerator.isCanvasDamaged && globalLabelGenerator.isCanvasDamaged(canvasRef)) {
                        console.warn(`检测到Canvas严重损坏: ${labelId}`);
                        
                        // 增加重建计数
                        state.rebuildCount = (state.rebuildCount || 0) + 1;
                        
                        // 如果重建次数过多，暂停重建
                        if (state.rebuildCount > 3) {
                            console.warn(`标牌 ${labelId} 重建次数过多，暂停重建`);
                            labelStates.set(labelId, { ...state, disabled: true });
                            return;
                        }
                        
                        rebuildLabel(labelId, billboard);
                        rebuildCooldown.set(labelId, currentTime);
                        rebuiltCount++;
                    }
                    
                    // 更新健康状态
                    labelStates.set(labelId, {
                        ...state,
                        isHealthy: true,
                        lastCheck: currentTime,
                        needsRebuild: false
                    });
                    
                } catch (error) {
                    console.warn(`监控标牌时出错 (${labelId}):`, error);
                }
            });
            
            if (rebuiltCount > 0) {
                console.log(`标牌监控报告: 检查 ${checkedCount} 个标牌，重建 ${rebuiltCount} 个标牌`);
            }
            
        } catch (error) {
            console.error('标牌监控系统出错:', error);
        }
    }, MONITOR_INTERVAL);
    
    console.log('标牌监控系统已启动');
};

// 重建损坏的标牌 - 优化版本
const rebuildLabel = async (labelId, billboard) => {
    try {
        const config = labelConfigCache.get(labelId);
        if (!config || !globalLabelGenerator) {
            console.warn(`无法重建标牌 ${labelId}: 缺少配置或生成器`);
            return false;
        }
        
        console.log(`开始重建标牌 ${labelId}...`);
        
        // 确保配置包含正确的尺寸
        const rebuildConfig = {
            ...config,
            width: config.width || 480,
            autoHeight: true
        };
        
        // 重新生成纹理（带重试机制）
        let texture = null;
        let retryCount = 0;
        const maxRetries = 2;
        
        while (retryCount < maxRetries && !texture) {
            try {
                texture = await globalLabelGenerator.generateTexture(rebuildConfig);
                if (texture && texture.canvas) {
                    break;
                }
            } catch (textureError) {
                retryCount++;
                console.warn(`重建纹理失败 (尝试 ${retryCount}/${maxRetries}):`, textureError);
                if (retryCount < maxRetries) {
                    await new Promise(resolve => setTimeout(resolve, 200));
                }
            }
        }
        
        if (texture && texture.canvas) {
            const success = safeUpdateBillboardImage(billboard, texture.canvas, labelId);
            
            if (success) {
                // 更新缓存和引用
                labelConfigCache.set(labelId, rebuildConfig);
                labelCanvasRefs.set(labelId, texture.canvas);
                labelCreationTime.set(labelId, Date.now());
                
                // 更新状态
                const state = labelStates.get(labelId) || {};
                labelStates.set(labelId, {
                    ...state,
                    isHealthy: true,
                    lastCheck: Date.now(),
                    needsRebuild: false
                });
                
                console.log(`标牌重建成功: ${labelId}`);
                return true;
            }
        } else {
            console.warn(`纹理生成失败: ${labelId}`);
        }
        
    } catch (error) {
        console.error(`重建标牌失败 (${labelId}):`, error);
    }
    return false;
};

// 停止标牌监控
const stopLabelMonitoring = () => {
    if (labelMonitorInterval) {
        clearInterval(labelMonitorInterval);
        labelMonitorInterval = null;
    }
};

// 获取标牌统计信息 - 增强版本
const getLabelStats = () => {
    const stats = {
        totalLabels: instanceLabels.size,
        canvasRefs: labelCanvasRefs.size,
        contentCache: labelContentCache.size,
        configCache: labelConfigCache.size,
        monitoringActive: !!labelMonitorInterval,
        memoryManagementActive: !!memoryCleanupInterval,
        creationLocks: labelCreationLocks.size,
        updateQueue: updateQueue.size,
        throttleCache: labelUpdateThrottle.size,
        rebuildCooldowns: rebuildCooldown.size
    };
    
    // 统计标牌状态
    let healthyCount = 0;
    let unhealthyCount = 0;
    let disabledCount = 0;
    
    labelStates.forEach((state) => {
        if (state.disabled) {
            disabledCount++;
        } else if (state.isHealthy) {
            healthyCount++;
        } else {
            unhealthyCount++;
        }
    });
    
    stats.labelHealth = {
        healthy: healthyCount,
        unhealthy: unhealthyCount,
        disabled: disabledCount
    };
    
    if (globalLabelGenerator) {
        stats.generatorStats = globalLabelGenerator.getStats();
    }
    
    return stats;
};

// 测试标牌生成器 - 用于调试
const testLabelGenerator = () => {
    const labelGenerator = initLabelGenerator();
    if (labelGenerator && labelGenerator.testCanvasOrientation) {
        return labelGenerator.testCanvasOrientation();
    }
    return null;
};

// 创建简易标牌 - 使用Cesium原生标签和图标
const createSimpleInstanceLabel = (insData, position, id, imgUrl, showIcon = true, showText = true) => {
    try {
        const iconRenderPosition = getIconOverlayPosition(position);
        const labelRenderPosition = getLabelOverlayPosition(position);
        const iconPrimitivePosition = getIconPrimitivePosition(position);
        const labelPrimitivePosition = getLabelPrimitivePosition(position);
        // 保持与原标牌ID格式的兼容性
        const labelId = id + '_canvasLabel'; // 使用与原复杂标牌相同的后缀
        const iconId = id + '_icon';
        
        // 获取标签和图标集合
        const labelCollection = store.getters.getLabelPrimitiveColl;
        const billboardCollection = store.getters.getBillboardCollection;
        const viewer = window.$viewer;
        
        if ((!labelCollection || !billboardCollection) && !viewer?.entities) {
            console.warn('标签或图标集合未初始化');
            return null;
        }
        if (viewer?.entities) {
            removeViewerEntityById(labelId);
            removeViewerEntityById(iconId);
        }
        
        // 计算位置信息
        let heightText = '0m';
        // let coordsText = '';
        
        // if (position) {
        //     const cartographic = Cesium.Cartographic.fromCartesian(position);
        //     const height = Math.round(cartographic.height);
        //     heightText = `${height}m`;
            
        //     const longitude = Cesium.Math.toDegrees(cartographic.longitude);
        //     const latitude = Cesium.Math.toDegrees(cartographic.latitude);
        //     coordsText = `${longitude.toFixed(4)}°, ${latitude.toFixed(4)}°`;
        // }
        
        // 构建显示文本
        const instanceName = insData.agentName || insData.agentId || '未知实例';
        const heading = '0°'; // 默认航向
        const pitch = '0°'; // 默认俯仰
        const roll = '0°'; // 默认滚转
         const speed = '0 m/s'; // 默认速度

                  const displayText = `${instanceName}
状态：正常
航向：${heading}
俯仰：${pitch}
滚转：${roll}
高度：${heightText}
速度：${speed}`;
         
         // 坐标: ${coordsText}
        
        let iconBillboard = null;
        // 检查是否有军标图标URL，如果有则创建图标
        if (imgUrl && imgUrl !== "/public/img/undefined.png") {
            try {
                iconBillboard = viewer?.entities ? viewer.entities.add({
                    id: iconId,
                    position: iconRenderPosition,
                    show: showIcon,
                    billboard: {
                        image: imgUrl,
                        scale: 0.3,
                        pixelOffset: new Cesium.Cartesian2(0, OVERLAY_UP_OFFSET_PIXELS),
                        horizontalOrigin: Cesium.HorizontalOrigin.CENTER,
                        verticalOrigin: Cesium.VerticalOrigin.BOTTOM,
                        show: showIcon,
                        heightReference: getTerrainHeightReference(),
                        disableDepthTestDistance: Number.POSITIVE_INFINITY
                    }
                }) : billboardCollection.add({
                    position: iconPrimitivePosition,
                    image: imgUrl,
                    scale: 0.3,
                    pixelOffset: new Cesium.Cartesian2(0, OVERLAY_UP_OFFSET_PIXELS),
                    horizontalOrigin: Cesium.HorizontalOrigin.CENTER,
                    verticalOrigin: Cesium.VerticalOrigin.BOTTOM,
                    id: iconId,
                    show: showIcon, // 根据参数控制图标显示
                    disableDepthTestDistance: Number.POSITIVE_INFINITY
                });
                
                // 存储图标引用
                store.commit('SET_PrimitiveModel', { key: iconId, value: iconBillboard });
                
                console.log(`军标图标创建成功: ${iconId}`);
            } catch (error) {
                console.warn(`创建军标图标失败: ${iconId}`, error);
            }
        }
        
                          // 创建文字标签
         const textLabel = viewer?.entities ? viewer.entities.add({
             id: labelId,
             position: labelRenderPosition,
             show: showText,
             label: {
                 text: displayText,
                 fillColor: Cesium.Color.fromCssColorString('#1FFFFF'),
                 backgroundColor: Cesium.Color.BLACK.withAlpha(0.6),
                 font: 'bold 16px Microsoft YaHei, Arial, sans-serif',
                 style: Cesium.LabelStyle.FILL_AND_OUTLINE,
                 outlineWidth: 1,
                 outlineColor: Cesium.Color.BLACK,
                 pixelOffset: new Cesium.Cartesian2(LABEL_RIGHT_OFFSET_PIXELS, OVERLAY_UP_OFFSET_PIXELS),
                 horizontalOrigin: Cesium.HorizontalOrigin.LEFT,
                 verticalOrigin: Cesium.VerticalOrigin.CENTER,
                 show: showText,
                 eyeOffset: Cesium.Cartesian3.ZERO,
                 translucencyByDistance: new Cesium.NearFarScalar(1.5e2, 1.0, 1.5e8, 0.0),
                 scaleByDistance: new Cesium.NearFarScalar(1.5e2, 1.0, 1.5e8, 0.5),
                 heightReference: getTerrainHeightReference(),
                 disableDepthTestDistance: Number.POSITIVE_INFINITY
             }
         }) : labelCollection.add({
             position: labelPrimitivePosition,
             text: displayText,
             fillColor: Cesium.Color.fromCssColorString('#1FFFFF'),
             backgroundColor: Cesium.Color.BLACK.withAlpha(0.6),
             font: 'bold 16px Microsoft YaHei, Arial, sans-serif',
             style: Cesium.LabelStyle.FILL_AND_OUTLINE,
             outlineWidth: 1,
             outlineColor: Cesium.Color.BLACK,
             pixelOffset: new Cesium.Cartesian2(LABEL_RIGHT_OFFSET_PIXELS, OVERLAY_UP_OFFSET_PIXELS),
             horizontalOrigin: Cesium.HorizontalOrigin.LEFT,
             verticalOrigin: Cesium.VerticalOrigin.CENTER,
             id: labelId,
             show: showText, // 根据参数控制文字显示
             eyeOffset: Cesium.Cartesian3.ZERO,
             translucencyByDistance: new Cesium.NearFarScalar(1.5e2, 1.0, 1.5e8, 0.0), // 距离透明度控制
             scaleByDistance: new Cesium.NearFarScalar(1.5e2, 1.0, 1.5e8, 0.5), // 距离缩放控制
             disableDepthTestDistance: Number.POSITIVE_INFINITY
         });
        if (!viewer?.entities) {
            refinePrimitivePositionAboveTerrain(position, MARKER_TERRAIN_CLEARANCE_METERS, (terrainPosition) => {
                if (iconBillboard) {
                    setOverlayPosition(iconBillboard, terrainPosition);
                }
            });
            refinePrimitivePositionAboveTerrain(position, LABEL_TERRAIN_CLEARANCE_METERS, (terrainPosition) => {
                setOverlayPosition(textLabel, terrainPosition);
            });
        }
        
        // 存储标签引用
        store.commit('SET_PrimitiveModel', { key: labelId, value: textLabel });
        
        // 返回创建的组件
        return {
            label: textLabel,
            icon: iconBillboard,
            labelId: labelId,
            iconId: iconId
        };
        
    } catch (error) {
        console.error(`创建简易实例标签失败 (${id}):`, error);
        return null;
    }
};

// 更新简易标牌信息
const updateSimpleInstanceLabel = (id, updates) => {
    try {
        // 处理ID格式 - 如果已经包含后缀，直接使用；否则添加后缀
        let labelId, iconId;
        if (id.includes('_canvasLabel')) {
            labelId = id;
            iconId = id.replace('_canvasLabel', '_icon');
        } else if (id.includes('dialogPosition')) {
            labelId = id + '_canvasLabel';
            iconId = id + '_icon';
        } else {
            labelId = id + 'dialogPosition_canvasLabel';
            iconId = id + 'dialogPosition_icon';
        }
        
        const label = store.getters.getPrimitiveModel.get(labelId);
        
        if (!label) {
            console.warn(`标签不存在: ${labelId}`);
            return false;
        }
        
        // 更新标签文本
        if (updates.text) {
            setOverlayText(label, updates.text);
        }
        
        // 更新位置
        if (updates.position) {
            const labelRenderPosition = getLabelOverlayPosition(updates.position);
            const iconRenderPosition = getIconOverlayPosition(updates.position);
            setOverlayPosition(label, labelRenderPosition);
            
            // 同时更新图标位置（如果存在）
            const icon = store.getters.getPrimitiveModel.get(iconId);
            if (icon) {
                setOverlayPosition(icon, iconRenderPosition);
            }
        }
        
        // 更新显示状态
        if (updates.show !== undefined) {
            setOverlayShow(label, updates.show);
            
            // 同时更新图标显示状态（如果存在）
            const icon = store.getters.getPrimitiveModel.get(iconId);
            if (icon) {
                setOverlayShow(icon, updates.show);
            }
        }
        
        // 分别控制文字显示状态
        if (updates.showText !== undefined) {
            setOverlayShow(label, updates.showText);
        }
        
        // 分别控制图标显示状态
        if (updates.showIcon !== undefined) {
            const icon = store.getters.getPrimitiveModel.get(iconId);
            if (icon) {
                setOverlayShow(icon, updates.showIcon);
            }
        }
        
        return true;
        
    } catch (error) {
        console.error(`更新简易实例标签失败 (${id}):`, error);
        return false;
    }
};

// 运行时更新标牌信息 - 只更新文本和位置，不影响显示状态
const updateRuntimeInstanceLabel = (id, updates) => {
    try {
        // 处理ID格式 - 如果已经包含后缀，直接使用；否则添加后缀
        let labelId, iconId;
        if (id.includes('_canvasLabel')) {
            labelId = id;
            iconId = id.replace('_canvasLabel', '_icon');
        } else if (id.includes('dialogPosition')) {
            labelId = id + '_canvasLabel';
            iconId = id + '_icon';
        } else {
            labelId = id + 'dialogPosition_canvasLabel';
            iconId = id + 'dialogPosition_icon';
        }
        
        const label = store.getters.getPrimitiveModel.get(labelId);
        
        if (!label) {
            console.warn(`标签不存在: ${labelId}`);
            return false;
        }
        
        // 只更新标签文本
        if (updates.text) {
            setOverlayText(label, updates.text);
        }
        
        // 只更新位置
        if (updates.position) {
            const labelRenderPosition = getLabelOverlayPosition(updates.position);
            const iconRenderPosition = getIconOverlayPosition(updates.position);
            setOverlayPosition(label, labelRenderPosition);
            
            // 同时更新图标位置（如果存在）
            const icon = store.getters.getPrimitiveModel.get(iconId);
            if (icon) {
                setOverlayPosition(icon, iconRenderPosition);
            }
        }
        
        // 运行时更新不改变显示状态，保持用户设置
        
        return true;
        
    } catch (error) {
        console.error(`运行时更新实例标签失败 (${id}):`, error);
        return false;
    }
};

// 移除简易标牌
const removeSimpleInstanceLabel = (id) => {
    try {
        const labelId = id + '_canvasLabel';
        const iconId = id + '_icon';
        
        const labelCollection = store.getters.getLabelPrimitiveColl;
        const billboardCollection = store.getters.getBillboardCollection;
        
        // 移除标签
        const label = store.getters.getPrimitiveModel.get(labelId);
        if (label) {
            removeOverlayObject(label, labelCollection);
            store.commit('REMOVE_PrimitiveModel', labelId);
        }
        
        // 移除图标
        const icon = store.getters.getPrimitiveModel.get(iconId);
        if (icon) {
            removeOverlayObject(icon, billboardCollection);
            store.commit('REMOVE_PrimitiveModel', iconId);
        }
        
        console.log(`简易实例标签已移除: ${id}`);
        return true;
        
    } catch (error) {
        console.error(`移除简易实例标签失败 (${id}):`, error);
        return false;
    }
};

export {
    createAgent,
    allowAgentModelCreation,
    blockAgentModelCreation,
    invalidateAgentModelCreation,
    resetAgentModelCreationState,
    removeRuntimeAgentScenePrimitives,
    trackRuntimePrimitive,
    createPoint,
    createLabel,
    createPrimitiveLine,
    liftPositionAboveTerrain,
    toTerrainRelativePosition,
    getIconOverlayPosition,
    getLabelOverlayPosition,
    liftLinePositionsAboveTerrain,
    createFllowDialog,
    updateFllowDialog,
    batchCreateFllowDialog,
    clearAllFllowDialogs,
    startLabelMonitoring,
    stopLabelMonitoring,
    getLabelStats,
    testLabelGenerator,
    createSimpleInstanceLabel,
    updateSimpleInstanceLabel,
    updateRuntimeInstanceLabel,
    removeSimpleInstanceLabel
}
