<template>
    <div class="common-map-container">
        <div ref="containerRef" class="w-full h-full relative">
            <!-- 内置绘制工具栏 (可选) -->
            <div v-if="showToolbar && (drawList.length > 0 || enableClear)" class="absolute top-4 left-4 z-50 bg-black/60 p-2 rounded flex gap-2">
                <button v-if="enableClear" class="daisy-btn daisy-btn-sm daisy-btn-error" @click="clearDraw">
                    <i class="fas fa-trash mr-1"></i> 清除
                </button>
                <button 
                    v-for="item in drawList" 
                    :key="item.type" 
                    class="daisy-btn daisy-btn-sm daisy-btn-primary"
                    @click="startDraw(item.type)"
                >
                    <i v-if="item.type === 'polygon'" class="fas fa-draw-polygon mr-1"></i>
                    <i v-else-if="item.type === 'rectangle'" class="far fa-square mr-1"></i>
                    <i v-else-if="item.type === 'point'" class="fas fa-map-marker-alt mr-1"></i>
                    <i v-else-if="item.type === 'line'" class="fas fa-route mr-1"></i>
                    <i v-else-if="item.type === 'circle' || item.type === 'cricle'" class="far fa-circle mr-1"></i>
                    <i v-else class="fas fa-pencil-alt mr-1"></i>
                    {{ item.name }}
                </button>
            </div>
            <slot name="overlay"></slot>
        </div>
    </div>
</template>

<script setup>
import { onMounted, onUnmounted, ref, defineEmits, defineProps, defineExpose, nextTick } from "vue"
import Draw from '/public/js/drawMap.js'
import { findUserByToken } from '../../utils/cesium'
import { message } from 'ant-design-vue'

const props = defineProps({
    // 初始相机位置 [lng, lat, height]
    initPosition: {
        type: Array,
        default: () => [113.2828, 23.3760, 5000] 
    },
    // 是否显示内置工具栏
    showToolbar: {
        type: Boolean,
        default: false
    },
    // 工具栏按钮配置
    drawList: {
        type: Array,
        default: () => [
            { name: '绘制点', type: 'point' },
            { name: '绘制线', type: 'line' },
            { name: '绘制区域', type: 'polygon' },
            { name: '绘制矩形', type: 'rectangle' },
            { name: '绘制圆', type: 'cricle' } // 注意：drawMap.js 中可能是 cricle 拼写
        ]
    },
    // 是否允许清除
    enableClear: {
        type: Boolean,
        default: true
    },
    // 初始底图类型
    baseLayer: {
        type: String,
        default: 'dark'
    },
    // 是否启用搜索 (Geocoder)
    enableGeocoder: {
        type: Boolean,
        default: false
    },
    // 是否自动飞向初始位置
    showDrawHint: {
        type: Boolean,
        default: false
    },
    autoFlyTo: {
        type: Boolean,
        default: true
    }
});

const emits = defineEmits(['map-loaded', 'draw-complete', 'clear-draw']);

let viewer = null;
let draw = null;
const selectedBaseLayer = ref(props.baseLayer);
const containerRef = ref(null);

const setMapCursor = (cursor = '') => {
    if (viewer?.scene?.canvas) {
        viewer.scene.canvas.style.cursor = cursor;
    }
    if (containerRef.value) {
        containerRef.value.style.cursor = cursor;
    }
};

const resetDrawState = () => {
    setMapCursor('');
};

const showStartDrawHint = (type) => {
    if (!props.showDrawHint) return;
    const defaultHint = '\u8bf7\u5728\u5730\u56fe\u4e2d\u5de6\u51fb\u9f20\u6807\u8fdb\u884c\u7ed8\u5236';
    const hintMap = {
        polygon: '\u8bf7\u5728\u5730\u56fe\u4e2d\u5de6\u51fb\u9f20\u6807\u6dfb\u52a0\u9876\u70b9\uff0c\u53f3\u51fb\u5b8c\u6210\u7ed8\u5236',
        rectangle: '\u8bf7\u5728\u5730\u56fe\u4e2d\u5de6\u51fb\u9f20\u6807\u786e\u5b9a\u8d77\u70b9\uff0c\u79fb\u52a8\u540e\u53f3\u51fb\u5b8c\u6210\u7ed8\u5236',
        point: defaultHint,
        line: '\u8bf7\u5728\u5730\u56fe\u4e2d\u5de6\u51fb\u9f20\u6807\u6dfb\u52a0\u70b9\u4f4d\uff0c\u53f3\u51fb\u5b8c\u6210\u7ed8\u5236',
        circle: '\u8bf7\u5728\u5730\u56fe\u4e2d\u5de6\u51fb\u9f20\u6807\u786e\u5b9a\u5706\u5fc3\uff0c\u79fb\u52a8\u540e\u53f3\u51fb\u5b8c\u6210\u7ed8\u5236',
        cricle: '\u8bf7\u5728\u5730\u56fe\u4e2d\u5de6\u51fb\u9f20\u6807\u786e\u5b9a\u5706\u5fc3\uff0c\u79fb\u52a8\u540e\u53f3\u51fb\u5b8c\u6210\u7ed8\u5236',
        arrow: defaultHint
    };
    message.info(hintMap[type] || defaultHint);
};

onMounted(() => {
    nextTick(async () => {
        await getUserStatus();
        await initMap(selectedBaseLayer.value);
        if (!window.isOutLine) {
            window.addEventListener('map-layer-changed', onGlobalLayerChanged);
        }
    });
});

onUnmounted(() => {
    window.removeEventListener('map-layer-changed', onGlobalLayerChanged);
    resetDrawState();
    if (viewer) {
        viewer.destroy();
        viewer = null;
    }
});

// 获取用户偏好
const getUserStatus = async () => {
    try {
        const res = await findUserByToken();
        if (res && res.code === 200) {
            selectedBaseLayer.value = res.data?.mapLayer || props.baseLayer;
        }
    } catch (error) {
        console.warn('获取用户状态失败，使用默认图层', error);
    }
};

// 监听全局图层变更
const onGlobalLayerChanged = (e) => {
    const layer = e?.detail?.layer;
    if (!layer || !viewer) return;
    selectedBaseLayer.value = layer;
    applyBaseLayer(viewer, layer);
};

// 初始化地图
const initMap = async (layerType) => {
    try {
        if (!containerRef.value) {
            console.error('CommonMap 初始化失败: 容器未就绪');
            return;
        }
        const viewerConfig = {
            orderIndependentTranslucency: false,
            infoBox: false,
            selectionIndicator: false,
            shouldAnimate: true,
            timeline: false,
            fullscreenButton: false,
            navigationHelpButton: false,
            animation: false,
            baseLayerPicker: false,
            geocoder: props.enableGeocoder,
            homeButton: false,
            sceneModePicker: false
        };

        if (window.isOutLine) {
            Cesium.Ion.defaultAccessToken = '';
            viewerConfig.imageryProvider = false;
            viewerConfig.terrainProvider = new Cesium.EllipsoidTerrainProvider();
        } else {
            Cesium.Ion.defaultAccessToken = window.cesiumIonCommonMapToken || '';
            viewerConfig.terrain = Cesium.Terrain.fromWorldTerrain({
                requestWaterMask: true,
                requestVertexNormals: true
            });
        }

        viewer = new Cesium.Viewer(containerRef.value, viewerConfig);

        // 设置环境
        viewer.scene.globe.enableLighting = true;
        viewer.scene.globe.depthTestAgainstTerrain = false;
        
        // 隐藏版权信息
        if (viewer.cesiumWidget.creditContainer) {
            viewer.cesiumWidget.creditContainer.style.display = "none";
        }

        // 相机定位
        if (props.autoFlyTo) {
            const [lng, lat, height] = props.initPosition;
            viewer.camera.flyTo({
                destination: Cesium.Cartesian3.fromDegrees(lng, lat, height),
                orientation: {
                    heading: Cesium.Math.toRadians(0),
                    pitch: Cesium.Math.toRadians(-90), // 俯视
                    roll: 0.0
                }
            });
        }

        // 加载底图
        if (window.isOutLine) {
            viewer.imageryLayers.removeAll();
            viewer.imageryLayers.addImageryProvider(
                new Cesium.WebMapTileServiceImageryProvider({
                    url: window.offLineMap + '/geoserver/ne/gwc/service/wmts',
                    layer: 'ne:world',
                    style: '',
                    tileMatrixSetID: 'EPSG:900913',
                    format: 'image/jpeg',
                    maximumLevel: 10
                })
            );
        } else {
            await applyBaseLayer(viewer, layerType);
        }

        emits('map-loaded', viewer);

    } catch (error) {
        console.error('CommonMap initialization error:', error);
    }
};

// 应用底图逻辑 (复用现有逻辑)
const applyBaseLayer = async (viewerInstance, layerType) => {
    if (window.isOutLine || !viewerInstance) return;

    try {
        viewerInstance.imageryLayers.removeAll();
        let imageryProvider;
        
        const mapboxToken = window.mapboxAccessToken;

        switch (layerType) {
            case 'satellite':
                try {
                    imageryProvider = await Cesium.createWorldImageryAsync();
                } catch {
                    imageryProvider = new Cesium.OpenStreetMapImageryProvider({ url: 'https://tile.openstreetmap.org/' });
                }
                break;
            case 'white':
                if (!mapboxToken) break;
                imageryProvider = new Cesium.MapboxStyleImageryProvider({
                    styleId: 'streets-v12',
                    username: 'mapbox',
                    accessToken: mapboxToken,
                    tilesize: 512,
                    scaleFactor: true
                });
                break;
            case 'dark':
            default:
                if (!mapboxToken) break;
                imageryProvider = new Cesium.MapboxStyleImageryProvider({
                    styleId: 'dark-v11',
                    username: 'mapbox',
                    accessToken: mapboxToken,
                    tilesize: 512,
                    scaleFactor: true
                });
                break;
        }

        imageryProvider ??= new Cesium.OpenStreetMapImageryProvider({ url: 'https://tile.openstreetmap.org/' });

        const layer = viewerInstance.imageryLayers.addImageryProvider(imageryProvider);
        layer.alpha = 1.0;
    } catch (error) {
        console.error('底图加载失败:', error);
    }
};

// 绘制完成回调
const drawCompleteCallback = (infoDetail, entities, entity) => {
    // 整理返回数据，统一格式
    let result = null;
    
    // 根据 infoDetail 最后一个添加的元素来判断类型
    // infoDetail: { point: [], line: [], rectangle: [], circle: [], planeSelf: [], arrow: [] }
    
    if (infoDetail.planeSelf.length > 0) {
        // 多边形
        const lastPoly = infoDetail.planeSelf[infoDetail.planeSelf.length - 1];
        result = {
            type: 'Polygon',
            coordinates: [lastPoly.positions], // GeoJSON 格式: [[[lng, lat], ...]]
            raw: lastPoly
        };
    } else if (infoDetail.point.length > 0) {
        // 点
        const lastPoint = infoDetail.point[infoDetail.point.length - 1];
        result = {
            type: 'Point',
            coordinates: lastPoint.position,
            raw: lastPoint
        };
    } else if (infoDetail.line.length > 0) {
         // 线
        const lastLine = infoDetail.line[infoDetail.line.length - 1];
        result = {
            type: 'LineString',
            coordinates: lastLine.positions,
            raw: lastLine
        };
    } else if (infoDetail.rectangle.length > 0) {
        // 矩形 (转为 Polygon)
        const lastRect = infoDetail.rectangle[infoDetail.rectangle.length - 1];
        result = {
            type: 'Polygon',
            coordinates: [lastRect.position], 
            raw: lastRect,
            isRectangle: true
        };
    }
    
    emits('draw-complete', { result, infoDetail, entity });
    resetDrawState();
};

// 开始绘制
const startDraw = (type) => {
    if (!viewer) return;
    
    // 如果已有 draw 实例，可能需要清理？drawMap.js 似乎每次 new 会接管 handler
    // 但为了安全，先清理旧的 handler 如果有
    if (draw && draw.handler) {
        draw.handler.destroy();
    }

    draw = new Draw(viewer, drawCompleteCallback);
    showStartDrawHint(type);
    setMapCursor('crosshair');
    
    switch (type) {
        case 'point':
            draw.drawPoint();
            break;
        case 'line':
            draw.drawLine();
            break;
        case 'polygon':
            draw.drawPlane();
            break;
        case 'rectangle':
            draw.drawRectangle();
            break;
        case 'cricle': // 保持拼写一致
        case 'circle':
            draw.drawCircle();
            break;
        case 'arrow':
            draw.drawArrow();
            break;
        default:
            resetDrawState();
            break;
    }
};

// 清除绘制
const clearDraw = () => {
    if (viewer) {
        viewer.entities.removeAll();
    }
    if (draw) {
        // drawMap.js 没有显式的 destroy 方法，但我们可以重新初始化
        draw = null;
    }
    resetDrawState();
    emits('clear-draw');
};

// 暴露方法
defineExpose({
    startDraw,
    clearDraw,
    getViewer: () => viewer
});
</script>

<style scoped>
.common-map-container {
    width: 100%;
    height: 100%;
    overflow: hidden;
}
</style>
