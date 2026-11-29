<template>
    <div class="addWaypoints">
        <div id='cesiumContainer'>
            <div v-if="drawList.length > 0" class="cesiumBtnDiv">
                <a-button v-if="isShowClear && drawList.length > 0" style="margin-right: 20px;" @click="clearDraw"
                    danger>重新绘制</a-button>
                <a-button @click="showCheckMap(item.type)" v-for="item in drawList" :key="item.type" :disabled="isreset">{{ item.name
                    }}</a-button>
                <a-button style="background-color:rgba(0, 0, 0, 0.6);color: #fff !important;" @click="showLabels"
                    v-if="isShowLabels">
                    {{ showHideText ? '隐藏名称' : '显示名称' }}
                </a-button>
            </div>
        </div>
    </div>
</template>

<script setup>
import { onMounted, onUnmounted, ref, defineEmits, defineProps, watch, defineExpose, nextTick } from "vue"
import Draw from '/public/js/drawMap.js'
import { findUserByToken } from '../../../utils/cesium'

var viewer
let draw
let isreset = ref(false)
let showHideText = ref(true)
const emits = defineEmits(['wayPointsLineData', 'linePointData', 'clearWaypoint', 'initMapViewer'])
const props = defineProps({
    isShowClear: {
        type: Boolean,
    },
    drawList: {
        type: Array,
        default: () => []
    },
    initPosition: {
        type: Array,
        default: () => []
    },
    isShowLabels: {
        type: Boolean,
    }
});

const isShowClear = ref(props.isShowClear || false)
const drawList = ref(props.drawList || [])
const isShowLabels = ref(props.isShowLabels || false)
const initPosition = ref(props.initPosition || [])

const selectedBaseLayer = ref('dark')

watch(() => props.isShowClear, (newValue) => {
    isShowClear.value = newValue
});
onMounted(() => {
    nextTick(async () => {
        await getUserStatus()
        await initMap(selectedBaseLayer.value)
        if (!window.isOutLine) {
            window.addEventListener('map-layer-changed', onGlobalLayerChanged)
        }
    })
})

// 在组件卸载时取消订阅以避免内存泄漏
onUnmounted(() => {
    window.removeEventListener('map-layer-changed', onGlobalLayerChanged)
})

// 获取用户状态（仅用于读取地图图层偏好）
const getUserStatus = async () => {
    try {
        const res = await findUserByToken();
        if (res && res.code === 200) {
            selectedBaseLayer.value = res.data?.mapLayer || 'dark';
        } else {
            selectedBaseLayer.value = 'dark';
        }
    } catch (error) {
        console.warn('获取用户状态失败，使用默认图层', error);
        selectedBaseLayer.value = 'dark';
    }
};

// 监听来自全局的图层切换事件并应用到本地 viewer
const onGlobalLayerChanged = (e) => {
    const layer = e?.detail?.layer;
    if (!layer) return;
    selectedBaseLayer.value = layer;
    if (viewer) {
        applyBaseLayer(viewer, layer);
    } else {
        console.warn('本地 viewer 未初始化，稍后将应用图层:', layer);
    }
};

// 应用底图到本地 viewer（与全局逻辑一致）
const applyBaseLayer = async (viewerInstance, layerType) => {
    if (window.isOutLine) {
        return
    }
    if (!viewerInstance) {
        console.warn('Cesium viewer 未初始化')
        return
    }
    try {
        if (viewerInstance.imageryLayers.length > 0) {
            const currentLayer = viewerInstance.imageryLayers.get(0)
            const imageryProvider = currentLayer._imageryProvider
            if (imageryProvider && imageryProvider.constructor.name === 'MapboxStyleImageryProvider') {
                const currentStyleId = imageryProvider._styleId
                const targetStyleId = layerType === 'dark' ? 'dark-v11'
                                  : layerType === 'white' ? 'streets-v12'
                                  : null
                if (currentStyleId === targetStyleId) {
                    return
                }
            }
        }

        viewerInstance.imageryLayers.removeAll()
        let imageryProvider
        const mapboxAccessToken = window.mapboxAccessToken
        switch (layerType) {
            case 'satellite':
                try {
                    imageryProvider = await Cesium.createWorldImageryAsync()
                } catch (ionError) {
                    try {
                        imageryProvider = new Cesium.BingMapsImageryProvider({
                            url: 'https://dev.virtualearth.net',
                            key: '',
                            mapStyle: Cesium.BingMapsStyle.AERIAL
                        })
                    } catch (bingError) {
                        imageryProvider = new Cesium.OpenStreetMapImageryProvider({
                            url: 'https://tile.openstreetmap.org/'
                        })
                    }
                }
                break
            case 'white':
                if (!mapboxAccessToken) break
                imageryProvider = new Cesium.MapboxStyleImageryProvider({
                    styleId: 'streets-v12',
                    username: 'mapbox',
                    accessToken: mapboxAccessToken,
                    tilesize: 512,
                    scaleFactor: true
                })
                break
            case 'dark':
            default:
                if (!mapboxAccessToken) break
                imageryProvider = new Cesium.MapboxStyleImageryProvider({
                    styleId: 'dark-v11',
                    username: 'mapbox',
                    accessToken: mapboxAccessToken,
                    tilesize: 512,
                    scaleFactor: true
                })
                break
        }

        imageryProvider ??= new Cesium.OpenStreetMapImageryProvider({ url: 'https://tile.openstreetmap.org/' })

        const layer = viewerInstance.imageryLayers.addImageryProvider(imageryProvider)
        layer.alpha = 1.0
        layer._userLayerType = layerType
        viewerInstance.scene.requestRender()
    } catch (error) {
        console.error('图层应用失败:', error)
        try {
            const fallbackProvider = new Cesium.SingleTileImageryProvider({
                url: 'data:image/png;base64,iVBORw0KGgoAAAANSUhEUgAAAAEAAAABCAYAAAAfFcSJAAAADUlEQVR42mNkYPhfDwAChwGA60e6kgAAAABJRU5ErkJggg=='
            })
            viewerInstance.imageryLayers.addImageryProvider(fallbackProvider)
            viewerInstance.scene.requestRender()
        } catch (fallbackError) {
            console.error('备用图层加载失败:', fallbackError)
        }
    }
}

//点击显示或者隐藏标注
const showLabels = () => {
    showHideText.value = !showHideText.value
    // 遍历所有的实体
    for (let i = 0; i < viewer.entities.values.length; i++) {
        let entity = viewer.entities.values[i];
        // 如果这个实体是一个标签实体
        if (entity.label) {
            // 改变标签的显示状态
            entity.label.show = showHideText.value;
        }
    }
}
//点击重新绘制
const clearDraw = () => {
    viewer.entities.removeAll()
    isShowClear.value = false
    isreset.value = false
    draw = null
    emits('clearWaypoint');
}
// 定义绘制完成回调函数
const drawCompleteCallback = (infoDetail, pEntity, lineEntity) => {
    // 在这里处理绘制完成的信息，可以将信息存储到组件的数据中，或者执行其他操作
    console.log('绘制完成:', infoDetail);
    // 这里可以添加你的逻辑，例如保存数据到组件的数据对象或向父组件传递数据
    // 例如，将信息传递给父组件：
    emits('wayPointsLineData', infoDetail, pEntity, lineEntity, viewer);
};
//点击开始绘制
const showCheckMap = (type, name, direction, modelUrl) => {
    // if(draw){
    //     isreset.value = true
    //     return
    // }
    draw = null
    isShowClear.value = true
    draw = new Draw(viewer, drawCompleteCallback)  //viewer 初始化的cesium对象
    if (type === 'point') {
        draw.drawPoint(name)//绘制点
    } else if (type === 'waypointPoint') {
        draw.drawWaypointPoint(name, modelUrl)//绘制任务路径单独点
    } else if (type === 'line') {
        // draw = new Draw(viewer,drawLineCallback) 
        draw.drawLine(name)//绘制线
    } else if (type === 'cricle') {
        draw.drawCircle() //圆形区域
    } else if (type === 'rectangle') {
        draw.drawRectangle()
    } else if (type === 'polygon') {
        draw.drawPlane()
    } else if (type === 'remove') {
        draw.removeEntity()//移除选区  鼠标移动到上面 点击清除
    } else if (type === 'arrow') {
        draw.drawArrow(name, direction)//绘制带方向的箭头
    }
    isreset.value = true
}
//初始化地图
const initMap = async (initialLayerType) => {
    try {
        if (window.isOutLine) {
            Cesium.Ion.defaultAccessToken = ''
            viewer = new Cesium.Viewer("cesiumContainer", {
                orderIndependentTranslucency: false,
                infoBox: false,
                selectionIndicator: false,
                shouldAnimate: true,
                timeline: false,
                fullscreenButton: false,
                navigationHelpButton: false,
                animation: false,
                imageryProvider: false,
                terrainProvider: new Cesium.EllipsoidTerrainProvider()
            })
            viewer.imageryLayers.removeAll()
            viewer.imageryLayers.addImageryProvider(
                new Cesium.WebMapTileServiceImageryProvider({
                    url: window.offLineMap + '/geoserver/ne/gwc/service/wmts',
                    layer: 'ne:world',
                    style: '',
                    tileMatrixSetID: 'EPSG:900913',
                    format: 'image/jpeg',
                    tileMatrixLabels: [
                        'EPSG:900913:0','EPSG:900913:1','EPSG:900913:2','EPSG:900913:3',
                        'EPSG:900913:4','EPSG:900913:5','EPSG:900913:6','EPSG:900913:7',
                        'EPSG:900913:8','EPSG:900913:9','EPSG:900913:10'
                    ],
                    maximumLevel: 10
                })
            )
        } else {
            Cesium.Ion.defaultAccessToken = window.cesiumIonCommonMapToken || ''
            viewer = new Cesium.Viewer('cesiumContainer', {
                orderIndependentTranslucency: false,
                infoBox: false, //Disable InfoBox widget
                selectionIndicator: false, //Disable selection indicator
                shouldAnimate: true, // Enable animations
                timeline: false, // 隐藏时间轴
                fullscreenButton: false,
                navigationHelpButton: false, // Hide navigation help button
                animation: false,
                terrain: Cesium.Terrain.fromWorldTerrain({
                    requestWaterMask: true,
                    requestVertexNormals: true
                })
            });
        }

        // 设置地图属性
        viewer.scene.globe.enableLighting = true;
        viewer.scene.globe.depthTestAgainstTerrain = false;

        // 设置相机位置
        let position = initPosition.value.length > 0
            ? Cesium.Cartesian3.fromDegrees(initPosition.value[0], initPosition.value[1], initPosition.value[2])
            : Cesium.Cartesian3.fromDegrees(113.282893525957, 23.375968549577436, 5000);

        viewer.camera.flyTo({
            destination: position,
            orientation: {
                heading: Cesium.Math.toRadians(90),
                pitch: Cesium.Math.toRadians(-50),
                roll: 0.0
            }
        });

        await applyBaseLayer(viewer, initialLayerType)

        // 事件处理
        let handler = new Cesium.ScreenSpaceEventHandler(viewer.scene.canvas);

        // 鼠标移动事件
        handler.setInputAction((movement) => {
            try {
                const pickedObject = viewer.scene.pick(movement.endPosition);
                viewer.scene.canvas.style.cursor = (Cesium.defined(pickedObject) &&
                    pickedObject.id instanceof Cesium.Entity &&
                    pickedObject.id.label) ? "pointer" : "auto";
            } catch (error) {
                console.warn('Mouse move event error:', error);
                viewer.scene.canvas.style.cursor = "auto";
            }
        }, Cesium.ScreenSpaceEventType.MOUSE_MOVE);

        // 鼠标点击事件
        handler.setInputAction((movement) => {
            try {
                const pickedObject = viewer.scene.pick(movement.position);
                if (Cesium.defined(pickedObject) &&
                    pickedObject.id instanceof Cesium.Entity &&
                    pickedObject.id.position) {
                    const position = pickedObject.id.position.getValue(viewer.clock.currentTime);
                    if (position) {
                        const cartographic = Cesium.Cartographic.fromCartesian(position);
                        const lng = Cesium.Math.toDegrees(cartographic.longitude);
                        const lat = Cesium.Math.toDegrees(cartographic.latitude);
                        const height = cartographic.height;
                        emits('linePointData', { lng, lat, height });
                    }
                }
            } catch (error) {
                console.warn('Click event error:', error);
            }
        }, Cesium.ScreenSpaceEventType.LEFT_CLICK);

        // 禁用双击事件
        viewer.cesiumWidget.screenSpaceEventHandler.removeInputAction(
            Cesium.ScreenSpaceEventType.LEFT_DOUBLE_CLICK
        );

    } catch (error) {
        console.error('Map initialization error:', error);
    }
}

const loadWayPoint = (type) => {
    setTimeout(() => {
        emits('initMapViewer', viewer, type);
    }, 0);
}
defineExpose({
    clearDraw,
    showCheckMap,
    loadWayPoint
    // 其他你想要暴露的方法
});


</script>

<style>
.cesium-viewer-bottom {
    display: none !important;
}

.addWaypoints {
    width: 100%;
    height: 100%;
}

#cesiumContainer {
    width: 100%;
    height: 100%;
    position: relative;
}

.cesiumBtn {
    cursor: pointer;
    padding: 5px 10px;
    border: 1px solid rgba(0, 0, 0, 0.3);
    background-color: rgba(0, 0, 0, 0.5);
}

.cesiumBtnDiv {
    position: absolute;
    top: 10px;
    right: 50%;
    z-index: 99;
    width: 30vw;
    padding: 10px;
    border-radius: 5px;
    margin-right: -15vw;
    /* height: 100px; */
    overflow-x: auto;
    background-color: rgba(0, 0, 0, 0.5);
}
</style>
