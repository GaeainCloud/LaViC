<template>
  <div class="h-screen w-full flex flex-col overflow-hidden">
    <!-- 头部操作栏 (固定在顶部) -->
    <div class="flex-none bg-base-100 border-b border-base-200 px-6 py-4 flex justify-between items-center z-20 shadow-sm">
      <div class="flex items-center gap-4">
        <button class="daisy-btn daisy-btn-ghost gap-2 text-base-content/70 hover:text-base-content" @click="handleCancel">
          <i class="fas fa-arrow-left"></i> 返回
        </button>
        <div>
          <h2 class="text-lg font-bold">{{ isEditing ? '编辑环境资产' : '新增环境资产' }}</h2>
        </div>
      </div>
      <div class="flex gap-2">
        <button class="daisy-btn daisy-btn-ghost" @click="handleCancel">取消</button>
        <button class="daisy-btn daisy-btn-primary px-6" :disabled="saving" @click="handleSaveAsset">
           <span v-if="saving" class="daisy-loading daisy-loading-spinner"></span>
           <span v-else class="flex items-center gap-1"><i class="fas fa-save"></i> 保存</span>
        </button>
      </div>
    </div>

    <!-- 主体内容：左表单 + 右地图 (全屏无缝) -->
    <div class="flex-1 flex min-h-0 p-4">
      <!-- 左侧表单面板 -->
      <div class="w-[450px] flex-none bg-base-100 border-r border-base-200 flex flex-col overflow-y-auto z-10 shadow-lg rounded-l-xl">
        <div class="p-5 space-y-6">
           <!-- 基本信息 -->
           <div class="space-y-4">
             <div class="flex items-center gap-2 text-primary font-medium border-b border-base-200 pb-2">
               <i class="fas fa-cube"></i> 基本信息
             </div>
             
             <div class="form-control w-full">
               <label class="label pt-0">
                 <span class="label-text text-xs text-base-content/60">
                   <span class="text-error mr-1">*</span>资产名称
                 </span>
               </label>
               <input
                 v-model="assetForm.properties.name"
                 type="text"
                 :class="['daisy-input daisy-input-bordered daisy-input-sm w-full', formErrors.name ? 'daisy-input-error' : '']"
                 placeholder="请输入名称"
               />
               <p v-if="formErrors.name" class="text-error text-xs mt-1">{{ formErrors.name }}</p>
             </div>

             <div class="form-control w-full">
               <label class="label pt-0">
                 <span class="label-text text-xs text-base-content/60">
                   <span class="text-error mr-1">*</span>缩略图
                 </span>
               </label>
               <a-upload
                 v-model:file-list="thumbnailFileList"
                 list-type="picture-card"
                 accept="image/*"
                 :max-count="1"
                 :customRequest="handleThumbnailUpload"
                 @remove="handleThumbnailRemove"
               >
                 <div v-if="thumbnailFileList.length < 1" class="flex flex-col items-center">
                   <i class="fas fa-plus"></i>
                   <div class="ant-upload-text">上传缩略图</div>
                 </div>
               </a-upload>
               <p v-if="formErrors.thumbnail" class="text-error text-xs mt-1">{{ formErrors.thumbnail }}</p>
             </div>
           </div>
        </div>
      </div>

      <!-- 右侧地图面板 -->
      <div class="flex-1 relative bg-base-200 overflow-hidden group rounded-r-xl">
        <!-- 状态角标 -->
        <div class="absolute top-16 right-4 z-10">
           <span v-if="hasGeometry" class="daisy-badge daisy-badge-success gap-1 shadow-sm">
             <i class="fas fa-check"></i> 已绘制
           </span>
           <span v-else class="daisy-badge daisy-badge-warning gap-1 shadow-sm">
             <i class="fas fa-pencil-alt"></i> 待绘制
           </span>
        </div>

        <CommonMap 
          ref="mapRef"
          :show-toolbar="true"
          :show-draw-hint="true"
          :enable-geocoder="true"
          :auto-fly-to="!isEditing"
          :draw-list="hasGeometry ? [] : [{ name: '绘制多边形', type: 'polygon' }, { name: '绘制矩形', type: 'rectangle' }]"
          @draw-complete="handleDrawComplete"
          @map-loaded="handleMapLoaded"
          @clear-draw="handleClearDraw"
        />
        
        <!-- 初始空状态引导 -->
        <div v-if="!hasGeometry" class="absolute inset-0 flex items-center justify-center pointer-events-none bg-black/5 transition-opacity duration-300 group-hover:opacity-0">
          <div class="bg-base-100/80 backdrop-blur px-6 py-4 rounded-xl shadow-lg border border-base-200 flex flex-col items-center gap-2">
             <div class="w-12 h-12 rounded-full bg-primary/10 flex items-center justify-center text-primary mb-1">
               <i class="fas fa-map-marked-alt text-2xl"></i>
             </div>
             <div class="font-bold text-base-content/80">请在地图上绘制资产范围</div>
             <div class="text-xs text-base-content/50">支持多边形与矩形绘制</div>
          </div>
        </div>
      </div>
    </div>
  </div>
</template>

<script setup>
import { ref, onMounted, computed, nextTick, watch } from 'vue';
import { useRouter, useRoute } from 'vue-router';
import { message } from 'ant-design-vue';
import { updateBuild, saveBuild, getBuildById, uploadObject } from '../../utils/cesium.js';
import CommonMap from '../Common/CommonMap.vue';
import defaultBuildImg from '../../assets/image/buildImg.jpg';
// import * as Cesium from 'cesium';
const Cesium = window.Cesium;

const router = useRouter();
const route = useRoute();
const mapRef = ref(null);
const viewerInstance = ref(null);

const normalizeQueryValue = (value) => (Array.isArray(value) ? value[0] : value);
const assetId = normalizeQueryValue(route.query.id);
const copyId = normalizeQueryValue(route.query.copyId);
const returnTo = normalizeQueryValue(route.query.returnTo);
const localSavedId = ref(assetId || '');
const isEditing = computed(() => !!(normalizeQueryValue(route.query.id) || localSavedId.value));
const saving = ref(false);
const thumbnailFileList = ref([]);
const buildPayloadSnapshot = ref(null);
const formErrors = ref({
    name: '',
    thumbnail: ''
});

const DEFAULT_THUMBNAIL = defaultBuildImg;

const assetForm = ref({
    id: '',
    thumbnail: DEFAULT_THUMBNAIL,
    properties: {
        name: '',
        height: 0,
        region: 'CHN',
        source: 'osm'
    },
    geometry: {
        type: 'MultiPolygon',
        coordinates: []
    },
    type: 'Feature',
    audit: null
});

const hasGeometry = computed(() => {
    return assetForm.value.geometry && 
           assetForm.value.geometry.coordinates && 
           assetForm.value.geometry.coordinates.length > 0;
});

const clonePlain = (value) => {
    if (value === null || value === undefined) return value;
    try {
        return structuredClone(value);
    } catch {
        try {
            return JSON.parse(JSON.stringify(value));
        } catch {
            return value;
        }
    }
};

const setBuildPayloadSnapshot = (payload) => {
    if (!payload || typeof payload !== 'object') return;
    buildPayloadSnapshot.value = clonePlain(payload);
};

const syncThumbnailFileList = (thumbnailPath) => {
    const effectiveThumbnail = thumbnailPath || DEFAULT_THUMBNAIL;
    if (effectiveThumbnail) {
        thumbnailFileList.value = [{
            uid: '-1',
            name: 'thumbnail',
            status: 'done',
            url: effectiveThumbnail
        }];
        return;
    }
    thumbnailFileList.value = [];
};

const clearFieldError = (field) => {
    if (formErrors.value[field]) {
        formErrors.value[field] = '';
    }
};

const validateRequiredFields = () => {
    const assetName = (assetForm.value.properties.name || '').trim();
    assetForm.value.properties.name = assetName;

    formErrors.value.name = assetName ? '' : '请输入资产名称';
    formErrors.value.thumbnail = assetForm.value.thumbnail ? '' : '请上传缩略图';

    return !formErrors.value.name && !formErrors.value.thumbnail;
};

const handleThumbnailUpload = async (options) => {
    const { file, onSuccess, onError } = options;
    const formData = new FormData();
    formData.append('file', file);

    try {
        const res = await uploadObject(formData);
        if (res.code === 200) {
            const thumbnailPath = typeof res.data === 'string'
                ? res.data
                : (res.data?.url || res.data?.data?.url || '');
            if (!thumbnailPath) {
                onError(new Error('上传成功但未返回图片路径'));
                message.error('上传失败：未返回图片路径');
                return;
            }
            assetForm.value.thumbnail = thumbnailPath;
            syncThumbnailFileList(thumbnailPath);
            clearFieldError('thumbnail');
            onSuccess(res, file);
            message.success('缩略图上传成功');
        } else {
            onError(new Error(res.message || '上传失败'));
            message.error(res.message || '上传失败');
        }
    } catch (error) {
        onError(error);
        message.error('上传失败，请稍后重试');
    }
};

const handleThumbnailRemove = () => {
    assetForm.value.thumbnail = '';
    thumbnailFileList.value = [];
    return true;
};

const getCoordinatesDepth = (coords) => {
    let depth = 0;
    let cur = coords;
    while (Array.isArray(cur)) {
        depth++;
        cur = cur[0];
    }
    return depth;
};

const normalizeGeometryForRender = (geometry) => {
    const type = geometry?.type;
    const coordinates = geometry?.coordinates;
    if (!type || !Array.isArray(coordinates)) return { type, coordinates };

    if (type === 'Polygon') {
        const depth = getCoordinatesDepth(coordinates);
        if (depth >= 4 && Array.isArray(coordinates[0])) {
            return { type: 'Polygon', coordinates: coordinates[0] };
        }
        return { type: 'Polygon', coordinates };
    }

    if (type === 'MultiPolygon') {
        const depth = getCoordinatesDepth(coordinates);
        if (depth === 3) return { type: 'Polygon', coordinates };
        return { type: 'MultiPolygon', coordinates };
    }

    return { type, coordinates };
};

const getExteriorPositionsFromGeometry = (geometry) => {
    const normalized = normalizeGeometryForRender(geometry);
    if (!normalized.type || !normalized.coordinates || normalized.coordinates.length === 0) return [];
    if (normalized.type === 'Polygon') {
        const ring = normalized.coordinates[0];
        if (!ring || ring.length === 0) return [];
        return ring.map(c => Cesium.Cartesian3.fromDegrees(Number(c[0]), Number(c[1])));
    }
    if (normalized.type === 'MultiPolygon') {
        const firstPoly = normalized.coordinates[0];
        if (!firstPoly || firstPoly.length === 0) return [];
        const ring = firstPoly[0];
        if (!ring || ring.length === 0) return [];
        return ring.map(c => Cesium.Cartesian3.fromDegrees(Number(c[0]), Number(c[1])));
    }
    return [];
};

const computeBoundingSphereFromGeometry = (geometry) => {
    const positions = getExteriorPositionsFromGeometry(geometry);
    if (!positions || positions.length === 0) return null;
    return Cesium.BoundingSphere.fromPoints(positions);
};

let zoomToTimer = null;
const scheduleZoomToGeometry = () => {
    if (!viewerInstance.value || !hasGeometry.value) return;
    visualizeGeometry(assetForm.value.geometry);
    if (zoomToTimer) clearTimeout(zoomToTimer);
    zoomToTimer = setTimeout(() => {
        const bs = computeBoundingSphereFromGeometry(assetForm.value.geometry);
        if (bs) {
            viewerInstance.value.camera.flyToBoundingSphere(bs, {
                duration: 1.2,
                offset: new Cesium.HeadingPitchRange(0, Cesium.Math.toRadians(-90), bs.radius * 2.0)
            });
        } else {
            const entities = viewerInstance.value?.entities;
            if (entities && entities.values.length > 0) {
                viewerInstance.value.zoomTo(entities);
            }
        }
    }, 100);
};

// 地图加载完成回调
const handleMapLoaded = (viewer) => {
    viewerInstance.value = viewer;
    // 如果是编辑模式或复制模式且有几何数据，尝试回显
    if ((isEditing.value || copyId) && hasGeometry.value) {
        scheduleZoomToGeometry();
    } else {
        // 新增模式下，默认视角移动到南京
        viewer.camera.flyTo({
            destination: Cesium.Cartesian3.fromDegrees(118.796877, 32.060255, 15000),
            duration: 2
        });
    }
};

// 绘制完成回调
const handleDrawComplete = ({ result }) => {
    // 校验：如果已经有几何图形，则不再允许绘制（理论上 draw-list 已经控制隐藏，这里双重保险）
    if (hasGeometry.value) {
        message.warning('请先清除现有区域后再重新绘制');
        // 可能需要调用 CommonMap 的清除方法来移除刚才绘制的临时图形，但 CommonMap 内部可能已经添加了
        // 这里简单处理，依赖 hasGeometry 响应式控制工具栏
        return;
    }

    if (result && result.type === 'Polygon') {
        // 获取多边形的坐标环 (Polygon coordinates format: [Ring1, Ring2...])
        // 这里 result.coordinates 是 [[[lng, lat], ...]]
        const polygonRings = JSON.parse(JSON.stringify(result.coordinates));
        
        // 确保外环闭合 (GeoJSON 要求多边形首尾点一致)
        if (polygonRings.length > 0) {
            const exteriorRing = polygonRings[0];
            if (exteriorRing.length > 2) {
                const first = exteriorRing[0];
                const last = exteriorRing[exteriorRing.length - 1];
                // 简单的坐标比较
                if (first[0] !== last[0] || first[1] !== last[1]) {
                    exteriorRing.push(first);
                }
            }
        }

        // 构造 Polygon: [ Ring1, Ring2... ]
        assetForm.value.geometry = {
            type: 'Polygon',
            coordinates: polygonRings 
        };
        message.success('区域绘制完成');
    }
};

// 清除绘制回调
const handleClearDraw = () => {
    assetForm.value.geometry = {
        type: 'MultiPolygon',
        coordinates: []
    };
    if (viewerInstance.value) {
        viewerInstance.value.entities.removeAll();
    }
    message.success('区域已清除');
};

// 回显几何图形 (简单的可视化，不一定能编辑)
const visualizeGeometry = (geometry) => {
    if (!viewerInstance.value) return;
    
    // 清除现有 (这里仅清除 sourceGeometry，不清除 features)
    // 实际可以通过 entity.id 前缀来区分，这里简单处理先 removeAll 可能会误删
    // 建议 CommonMap 里管理 drawLayer，这里我们简单全清再重绘
    viewerInstance.value.entities.removeAll();
    
    // 如果有 Features 缓存，重新绘制
    if (featuresList.value && featuresList.value.length > 0) {
        visualizeFeatures(featuresList.value);
    }
    
    const normalized = normalizeGeometryForRender(geometry);
    if (!normalized.type || !normalized.coordinates || normalized.coordinates.length === 0) return;

    // 渲染 Polygon 或 MultiPolygon (区域范围 - 绿色)
    if (normalized.type === 'Polygon') {
        const polygonCoords = normalized.coordinates;
        if (polygonCoords && polygonCoords.length > 0) {
            const exteriorRing = polygonCoords[0];
            const positions = exteriorRing.map(coord => Cesium.Cartesian3.fromDegrees(Number(coord[0]), Number(coord[1])));
            
            viewerInstance.value.entities.add({
                polygon: {
                    hierarchy: positions,
                    material: Cesium.Color.GREEN.withAlpha(0.3),
                    outline: false
                }
            });
        }
    } else if (normalized.type === 'MultiPolygon') {
        normalized.coordinates.forEach(polygonCoords => {
            if (polygonCoords && polygonCoords.length > 0) {
                const exteriorRing = polygonCoords[0]; 
                const positions = exteriorRing.map(coord => Cesium.Cartesian3.fromDegrees(Number(coord[0]), Number(coord[1])));
                
                viewerInstance.value.entities.add({
                    polygon: {
                        hierarchy: positions,
                        material: Cesium.Color.GREEN.withAlpha(0.3),
                        outline: false
                    }
                });
            }
        });
    }
};

// 获取详情
const fetchDetail = async (id) => {
    const targetId = id || assetId;
    if (!targetId) return;
    
    try {
        const res = await getBuildById({ id: targetId });
        if (res.code === 200) {
            const data = res.data;
            setBuildPayloadSnapshot(data);
            
            assetForm.value = {
                id: copyId ? '' : (data.id || data.buildAgentKey || targetId),
                thumbnail: data.thumbnail || data.thumbnailUrl || DEFAULT_THUMBNAIL,
                properties: {
                    name: copyId ? (data.name || '') + ' (Copy)' : (data.name || ''),
                    height: data.properties?.height || 0,
                    region: data.properties?.region || 'CHN',
                    source: data.properties?.source || 'osm'
                },
                // 优先使用 sourceGeometry 作为绘制区域
                geometry: data.sourceGeometry || data.geometry || { 
                    type: 'MultiPolygon',
                    coordinates: []
                },
                type: data.type || 'Feature',
                audit: copyId ? null : data.audit
            };
            syncThumbnailFileList(assetForm.value.thumbnail);

            // 存储 features
            if (data.features) {
                featuresList.value = normalizeFeaturesHeight(data.features);
            } else {
                featuresList.value = [];
            }
            
            // 数据加载后，如果地图已经初始化，则进行可视化
            nextTick(() => {
                if (viewerInstance.value) {
                    if (hasGeometry.value) {
                         scheduleZoomToGeometry(); // 聚焦并绘制区域
                    }
                    // visualizeFeatures 会在 visualizeGeometry 中被调用，或者单独调用
                    // 这里由于 visualizeGeometry 已经修改为调用 visualizeFeatures，所以只要 scheduleZoomToGeometry 触发即可
                    // 但为了保险，如果只有 features 没有 geometry (虽然少见)，也尝试绘制
                    if (featuresList.value.length > 0 && !hasGeometry.value) {
                        visualizeFeatures(featuresList.value);
                    }
                }
            });
        } else {
            message.error(res.message || '获取详情失败');
        }
    } catch (error) {
        console.error('获取详情出错:', error);
        message.error('获取详情失败');
    }
};

const featuresList = ref([]); // 存储返回的建筑要素列表

const replaceUrlWithSavedId = (id) => {
    if (!id) return;

    const params = new URLSearchParams();
    Object.entries(route.query || {}).forEach(([key, value]) => {
        if (key === 'id' || key === 'copyId' || value === null || value === undefined) return;
        if (Array.isArray(value)) {
            value.forEach(v => {
                if (v !== null && v !== undefined) params.append(key, String(v));
            });
        } else {
            params.set(key, String(value));
        }
    });
    params.set('id', String(id));

    const queryString = params.toString();
    const nextUrl = `${route.path}${queryString ? `?${queryString}` : ''}${route.hash || ''}`;
    window.history.replaceState(window.history.state, '', nextUrl);
};

const colorStops = [
    { t: 0, color: Cesium.Color.fromCssColorString('#f5d08a') },
    { t: 0.35, color: Cesium.Color.fromCssColorString('#f2a65a') },
    { t: 0.7, color: Cesium.Color.fromCssColorString('#e86a63') },
    { t: 1, color: Cesium.Color.fromCssColorString('#b84a9f') }
];

const normalizeFeaturesHeight = (features = [], defaultHeight = 3) => {
    if (!Array.isArray(features)) return [];
    return features.map((feature) => {
        const props = feature?.properties;
        if (!props || !Object.prototype.hasOwnProperty.call(props, 'height')) return feature;
        const height = Number(props.height);
        if (!Number.isFinite(height) || height !== 0) return feature;
        return {
            ...feature,
            properties: {
                ...props,
                height: defaultHeight
            }
        };
    });
};

const parseFeatureHeight = (props = {}) => {
    const rawHeight = Number(props.height);
    if (Number.isFinite(rawHeight) && rawHeight > 0) return rawHeight;

    // 部分数据没有 height，退化使用楼层估算（按 3 米/层）
    const floors = Number(props.num_floors ?? props.numFloors);
    if (Number.isFinite(floors) && floors > 0) return floors * 3;

    return 0;
};

const getHeightColor = (height, minHeight, maxHeight) => {
    if (!Number.isFinite(height) || height <= 0) {
        return Cesium.Color.fromCssColorString('#efe8d8').withAlpha(0.95);
    }

    if (!Number.isFinite(minHeight) || !Number.isFinite(maxHeight) || maxHeight <= minHeight) {
        return colorStops[1].color.withAlpha(0.95);
    }

    const t = Math.min(1, Math.max(0, (height - minHeight) / (maxHeight - minHeight)));
    for (let i = 0; i < colorStops.length - 1; i++) {
        const start = colorStops[i];
        const end = colorStops[i + 1];
        if (t >= start.t && t <= end.t) {
            const localT = (t - start.t) / (end.t - start.t);
            return Cesium.Color.lerp(start.color, end.color, localT, new Cesium.Color()).withAlpha(0.95);
        }
    }
    return colorStops[colorStops.length - 1].color.withAlpha(0.95);
};

const addExtrudedPolygon = (ring, height, material) => {
    if (!ring || ring.length < 3) return;
    const positions = ring.map(coord => Cesium.Cartesian3.fromDegrees(Number(coord[0]), Number(coord[1])));
    viewerInstance.value.entities.add({
        polygon: {
            hierarchy: positions,
            material,
            height: 0,
            extrudedHeight: height,
            outline: false
        }
    });
};

// 渲染建筑要素 (Features)
const visualizeFeatures = (features) => {
    if (!viewerInstance.value || !features || features.length === 0) return;

    const heights = features
        .map(feature => parseFeatureHeight(feature?.properties || {}))
        .filter(h => Number.isFinite(h) && h > 0);
    const minHeight = heights.length ? Math.min(...heights) : 0;
    const maxHeight = heights.length ? Math.max(...heights) : 0;

    features.forEach((feature) => {
        const geometry = feature.geometry;
        const props = feature.properties || {};
        const height = parseFeatureHeight(props);
        const color = getHeightColor(height, minHeight, maxHeight);

        const normalized = normalizeGeometryForRender(geometry);
        if (!normalized.type || !normalized.coordinates) return;

        // 处理 Polygon
        if (normalized.type === 'Polygon') {
            const polygonCoords = normalized.coordinates;
            if (polygonCoords && polygonCoords.length > 0) {
                const exteriorRing = polygonCoords[0];
                addExtrudedPolygon(exteriorRing, height, color);
            }
        } else if (normalized.type === 'MultiPolygon') {
            normalized.coordinates.forEach(poly => {
                if (!poly || poly.length === 0) return;
                addExtrudedPolygon(poly[0], height, color);
            });
        }
    });
};

// 保存资产 (新增/修改)
const handleSaveAsset = async () => {
    if (!validateRequiredFields()) {
        message.warning('请完善必填信息');
        return;
    }
    
    saving.value = true;
    
    // 构造提交数据
    let finalCoordinates = JSON.parse(JSON.stringify(assetForm.value.geometry.coordinates || []));
    const finalType = assetForm.value.geometry.type;
    
    try {
        let res = null;
        let submitData = null;
        if (isEditing.value) {
            const basePayload = clonePlain(buildPayloadSnapshot.value) || {};
            submitData = {
                ...basePayload,
                id: assetForm.value.id || basePayload.id || basePayload.buildAgentKey || '',
                buildAgentKey: assetForm.value.id || basePayload.buildAgentKey || basePayload.id || '',
                type: assetForm.value.type || basePayload.type || 'Feature',
                sourceGeometry: { coordinates: finalCoordinates, type: finalType },
                geometry: { coordinates: finalCoordinates, type: finalType },
                thumbnail: assetForm.value.thumbnail || '',
                properties: {
                    ...(basePayload.properties || {}),
                    ...assetForm.value.properties
                },
                audit: assetForm.value.audit ?? basePayload.audit ?? null,
                name: assetForm.value.properties.name
            };
            res = await updateBuild(submitData);
        } else {
            submitData = {
                sourceGeometry: { coordinates: finalCoordinates, type: finalType },
                thumbnail: assetForm.value.thumbnail || '',
                name: assetForm.value.properties.name
            };
            res = await saveBuild(submitData);
        }
        if (res.code === 200) {
            message.success(`${isEditing.value ? '修改' : '新增'}成功`);

            const latestPayload = (res.data && typeof res.data === 'object') ? res.data : submitData;
            setBuildPayloadSnapshot(latestPayload);
            
            // 处理返回的数据，渲染 Features
            if (res.data && res.data.features) {
                featuresList.value = normalizeFeaturesHeight(res.data.features);
                visualizeFeatures(featuresList.value);
            }

            // 如果是新增，保存后跳转到编辑状态 (替换路由但不跳转页面)
            const savedBuildId = res.data?.buildAgentKey || res.data?.id;
            if (!isEditing.value && savedBuildId) {
                assetForm.value.id = savedBuildId;
                localSavedId.value = savedBuildId;
                // 更新 URL 到编辑态，但不触发路由重建，避免地图被重置
                replaceUrlWithSavedId(savedBuildId);
            }
        } else {
            message.error(res.message || '操作失败');
        }
    } catch (error) {
        console.error('保存资产出错:', error);
        message.error('保存失败');
    } finally {
        saving.value = false;
    }
};

const handleCancel = () => {
    const fallbackPath = '/simModelLibrary?type=environment';
    if (typeof returnTo === 'string' && returnTo.trim()) {
        const raw = returnTo.trim();
        let decoded = raw;
        try {
            decoded = decodeURIComponent(raw);
        } catch {
            decoded = raw;
        }
        if (decoded.startsWith('/')) {
            router.push(decoded);
            return;
        }
    }
    if (window.history.length > 1) {
        router.back();
        return;
    }
    router.push(fallbackPath);
};

onMounted(() => {
    syncThumbnailFileList(assetForm.value.thumbnail);
    if (isEditing.value || copyId) {
        fetchDetail(assetId || copyId);
    }
});

watch([viewerInstance, hasGeometry], () => {
    if ((isEditing.value || copyId) && viewerInstance.value && hasGeometry.value) {
        scheduleZoomToGeometry();
    }
});

watch(
    () => assetForm.value.properties.name,
    (value) => {
        if ((value || '').trim()) {
            clearFieldError('name');
        }
    }
);
</script>

<style scoped>
</style>
