<template>
  <div class="right-tool-bar rounded-lg">
    <!-- 所有工具按钮放在同一行 -->
    <div class="tool-group ">
      <button class="daisy-btn daisy-btn-ghost daisy-btn-circle" @click="handleZoomIn" title="放大">
        <i class="fa-solid fa-plus"></i>
      </button>
      <button class="daisy-btn daisy-btn-ghost daisy-btn-circle" @click="handleZoomOut" title="缩小">
        <i class="fa-solid fa-minus"></i>
      </button>
      <button class="daisy-btn daisy-btn-ghost daisy-btn-circle" @click="handleReset" title="复位">
        <i class="fa-solid fa-rotate-left"></i>
      </button>
      <button class="daisy-btn daisy-btn-ghost daisy-btn-circle" @click="toggleMeasureTool" title="测距">
        <i class="fa-solid fa-ruler"></i>
      </button>
      <button class="daisy-btn daisy-btn-ghost daisy-btn-circle" v-if="isMeasuring" @click="clearMeasureTool" title="清除测距">
        <i class="fa-solid fa-eraser text-red-500"></i>
      </button>
      <button class="daisy-btn daisy-btn-ghost daisy-btn-circle" @click="toggleSearchPanel" title="坐标搜索">
        <i class="fa-solid fa-magnifying-glass"></i>
      </button>
      <button class="daisy-btn daisy-btn-ghost daisy-btn-circle" @click="toggleLayerPanel" title="图层管理">
        <i class="fa-solid fa-layer-group"></i>
      </button>
      <button class="daisy-btn daisy-btn-ghost daisy-btn-circle" @click="toggleSystemConfig" title="系统想定配置">
        <i class="fa-solid fa-gear"></i>
      </button>
      
      <select class="daisy-select daisy-select-bordered  ml-2 max-w-[90px]" v-model="selectedParticipant" @change="handleParticipantChange">
        <option value="commander">导调方</option>
        <option value="red">红方</option>
        <option value="blue">蓝方</option>
      </select>
      
      <!-- <div class="coordinate-display ml-2">
        <span class="whitespace-nowrap">{{ displayLongitude }}, {{ displayLatitude }}</span>
      </div> -->
    </div>

    <!-- 坐标搜索面板 -->
    <div v-if="showSearchPanel" class="floating-panel search-panel">
      <div class="daisy-card bg-base-100 shadow-md">
        <div class="daisy-card-body p-4">
          <div class="flex justify-between items-center mb-2 pb-1 border-b border-gray-200">
            <span class="font-bold">坐标搜索</span>
            <button class="daisy-btn daisy-btn-ghost daisy-btn-xs daisy-btn-circle" @click="toggleSearchPanel">
              <i class="fa-solid fa-xmark"></i>
            </button>
          </div>
          <div class="mt-2">
            <div class="flex">
              <input type="text" placeholder="经度" v-model="longitude" class="daisy-input daisy-input-bordered daisy-input-sm w-2/5 mr-1" />
              <input type="text" placeholder="纬度" v-model="latitude" class="daisy-input daisy-input-bordered daisy-input-sm w-2/5 mr-1" />
              <button class="daisy-btn daisy-btn-sm daisy-btn-primary w-1/5" @click="searchCoordinate">
                <i class="fa-solid fa-magnifying-glass"></i>
              </button>
            </div>
          </div>
        </div>
      </div>
    </div>

    <!-- 图层管理面板 -->
    <div v-if="showLayerPanel" class="floating-panel layer-panel">
      <div class="daisy-card bg-base-100 shadow-md">
        <div class="daisy-card-body p-4">
          <div class="flex justify-between items-center mb-2 pb-1 border-b border-gray-200">
            <span class="font-bold">图层管理</span>
            <button class="daisy-btn daisy-btn-ghost daisy-btn-xs daisy-btn-circle" @click="toggleLayerPanel">
              <i class="fa-solid fa-xmark"></i>
            </button>
          </div>
          <ul class="daisy-menu bg-base-200 w-full p-2 rounded-lg">
            <li>
              <details open>
                <summary>基础图层</summary>
                <ul>
                  <li>
                    <label class="daisy-label cursor-pointer justify-start">
                      <input 
                        type="radio" 
                        name="baseLayer" 
                        value="satellite" 
                        class="daisy-radio daisy-radio-sm mr-2" 
                        v-model="selectedBaseLayer"
                        @change="handleLayerChange" 
                      />
                      <span>卫星图层</span>
                    </label>
                  </li>
                  <li>
                    <label class="daisy-label cursor-pointer justify-start">
                      <input 
                        type="radio" 
                        name="baseLayer" 
                        value="white" 
                        class="daisy-radio daisy-radio-sm mr-2" 
                        v-model="selectedBaseLayer"
                        @change="handleLayerChange" 
                      />
                      <span>白色图层</span>
                    </label>
                  </li>
                  <li>
                    <label class="daisy-label cursor-pointer justify-start">
                      <input 
                        type="radio" 
                        name="baseLayer" 
                        value="dark" 
                        class="daisy-radio daisy-radio-sm mr-2" 
                        v-model="selectedBaseLayer"
                        @change="handleLayerChange" 
                      />
                      <span>黑色图层</span>
                    </label>
                  </li>
                </ul>
              </details>
            </li>
            <li>
              <details>
                <summary>GeoJSON数据</summary>
                <ul>
                  <li>
                    <label class="daisy-label cursor-pointer justify-start">
                      <input type="checkbox" class="daisy-checkbox daisy-checkbox-sm mr-2" />
                      <span>边界数据</span>
                    </label>
                  </li>
                  <li>
                    <!-- <label class="daisy-label cursor-pointer justify-start">
                      <input type="checkbox" class="daisy-checkbox daisy-checkbox-sm mr-2" />
                      <span>路网数据</span>
                    </label> -->
                  </li>
                </ul>
              </details>
            </li>
          </ul>
        </div>
      </div>
    </div>

    <!-- 系统想定配置面板 -->
    <div v-if="showSystemConfigPanel" class="floating-panel config-panel">
      <div class="daisy-card bg-base-100 shadow-md">
        <div class="daisy-card-body p-4">
          <div class="flex justify-between items-center mb-2 pb-1 border-b border-gray-200">
            <span class="font-bold">系统想定配置</span>
            <button class="daisy-btn daisy-btn-ghost daisy-btn-xs daisy-btn-circle" @click="toggleSystemConfig">
              <i class="fa-solid fa-xmark"></i>
            </button>
          </div>
          <div class="mt-2 space-y-3">
            <div class="form-control">
              <label class="daisy-label cursor-pointer">
                <span class="daisy-label-text">随动信息配置</span> 
                <input type="checkbox" class="daisy-toggle daisy-toggle-primary" @change="disabledJbShow" v-model="configOptions.followInfo" />
              </label>
            </div>
            <!-- <div class="form-control">
              <label class="daisy-label cursor-pointer">
                <span class="daisy-label-text">协议栈配置</span> 
                <input type="checkbox" class="daisy-toggle daisy-toggle-primary" v-model="configOptions.protocolStack" checked />
              </label>
            </div> -->
            <div class="form-control">
              <label class="daisy-label cursor-pointer">
                <span class="daisy-label-text">显示阵营颜色</span> 
                <input type="checkbox" class="daisy-toggle daisy-toggle-primary" @change="changeHideCampColor" v-model="configOptions.showFactionColor" />
              </label>
            </div>
            <div class="form-control">
              <label class="daisy-label cursor-pointer">
                <span class="daisy-label-text">启动调试</span> 
                <input type="checkbox" class="daisy-toggle daisy-toggle-primary" v-model="configOptions.enableDebug" />
              </label>
            </div>
          </div>
        </div>
      </div>
    </div>
  </div>
</template>

<script setup>
import { ref, defineEmits, watch, onMounted, onUnmounted } from 'vue';
import { useStore } from 'vuex';
import deepCopy from '/public/js/deepCopy.js'; // 深拷贝
import { getIconTypeList, findUserByToken, updateProtocolStack, updateCampColor,updateMilitaryStandard,updateMapLayer } from '../../utils/cesium';
import { message } from 'ant-design-vue';

const store = useStore();
const emit = defineEmits([
  'zoomIn', 
  'zoomOut', 
  'reset', 
  'toggleMeasure', 
  'searchCoordinate', 
  'toggleSystemConfig',
  'participantChange',
  'layerChange'
]);

// 状态变量
const showSearchPanel = ref(false);
const showLayerPanel = ref(false);
const showSystemConfigPanel = ref(false);
const longitude = ref('');
const latitude = ref('');
const selectedParticipant = ref('commander');
const selectedBaseLayer = ref('dark'); // 默认选择黑色图层

// 系统想定配置选项
const configOptions = ref({
  followInfo: false,
  protocolStack: true,
  showFactionColor: false,
  enableDebug: false
});

// 设置表单数据，对应 settings.vue 中的 settingsForm
const settingsForm = ref({
  geojsonData: false,
  showDrawList: [],
  isShowRunningTitle: '0',
  showMapImage: true,
  protocolData: false,
  subscribe: false,
  enableColor: false,
  DebugData: false,
});

const mapIconList = ref([]);

// 显示坐标
const _displayLongitude = ref('116.3912');
const _displayLatitude = ref('39.9073');
const _displayHeight = ref('0');

// —— 测距工具状态 ——
const isMeasuring = ref(false);
let measureHandler = null;
let measurePositions = [];
let mouseMovePos = null;
let measureLineEntity = null;
let measureLabelEntity = null;
const measurePointEntities = [];

const formatDistance = (meters) => {
  if (!Number.isFinite(meters)) return '';
  return meters >= 1000 ? `${(meters / 1000).toFixed(2)} km` : `${meters.toFixed(1)} m`;
};

const computeTotalDistance = (positions) => {
  if (!positions || positions.length < 2) return 0;
  let total = 0;
  for (let i = 1; i < positions.length; i++) {
    const c1 = Cesium.Cartographic.fromCartesian(positions[i - 1]);
    const c2 = Cesium.Cartographic.fromCartesian(positions[i]);
    const geodesic = new Cesium.EllipsoidGeodesic(c1, c2);
    total += geodesic.surfaceDistance || 0; // 单位：米
  }
  return total;
};

const pickCartesianFromMousePosition = (viewer, position) => {
  // 优先使用 pickPosition（支持有模型时的深度测试拾取）
  let cartesian = viewer.scene.pickPosition(position);
  if (!Cesium.defined(cartesian)) {
    // 回退到通过射线与地球相交
    const ray = viewer.camera.getPickRay(position);
    cartesian = viewer.scene.globe.pick(ray, viewer.scene);
  }
  return cartesian;
};

const addMeasurePoint = (viewer, position) => {
  const point = viewer.entities.add({
    position,
    point: {
      pixelSize: 8,
      color: Cesium.Color.YELLOW,
      outlineColor: Cesium.Color.BLACK,
      outlineWidth: 2
    }
  });
  measurePointEntities.push(point);
};

const ensureMeasureLineEntity = (viewer) => {
  if (measureLineEntity) return;
  measureLineEntity = viewer.entities.add({
    polyline: {
      positions: new Cesium.CallbackProperty(() => {
        const base = measurePositions || [];
        return mouseMovePos ? base.concat([mouseMovePos]) : base;
      }, false),
      width: 3,
      material: Cesium.Color.YELLOW.withAlpha(0.85)
    }
  });
};

const updateMeasureLabel = (viewer) => {
  const currentPositions = mouseMovePos ? measurePositions.concat([mouseMovePos]) : measurePositions;
  const total = computeTotalDistance(currentPositions);
  const lastPos = currentPositions[currentPositions.length - 1];
  if (!lastPos) return;

  if (!measureLabelEntity) {
    measureLabelEntity = viewer.entities.add({
      position: lastPos,
      label: {
        text: `总距离: ${formatDistance(total)}`,
        font: '14px sans-serif',
        fillColor: Cesium.Color.WHITE,
        outlineColor: Cesium.Color.BLACK,
        outlineWidth: 3,
        showBackground: true,
        backgroundColor: Cesium.Color.BLACK.withAlpha(0.5),
        pixelOffset: new Cesium.Cartesian2(0, -20),
        disableDepthTestDistance: Number.POSITIVE_INFINITY
      }
    });
  } else {
    measureLabelEntity.position = lastPos;
    measureLabelEntity.label.text = `总距离: ${formatDistance(total)}`;
  }
};

const startMeasure = () => {
  emit('toggleMeasure'); // 保持原有事件通知
  if (!window.$viewer) {
    message.warning('地图未初始化，无法测距');
    return;
  }
  const viewer = window.$viewer;

  // 清理旧的测距痕迹
  clearMeasure(false);

  isMeasuring.value = true;
  // 使用提示
  message.info('测距用法：左键打点，鼠标移动预览，双击结束，右键清除', 5);
  ensureMeasureLineEntity(viewer);
  measureHandler = new Cesium.ScreenSpaceEventHandler(viewer.scene.canvas);

  // 左键点击：落点
  measureHandler.setInputAction((movement) => {
    const cartesian = pickCartesianFromMousePosition(viewer, movement.position);
    if (!Cesium.defined(cartesian)) return;
    measurePositions.push(cartesian);
    addMeasurePoint(viewer, cartesian);
    updateMeasureLabel(viewer);
  }, Cesium.ScreenSpaceEventType.LEFT_CLICK);

  // 鼠标移动：动态预览末段
  measureHandler.setInputAction((movement) => {
    if (!isMeasuring.value || measurePositions.length === 0) return;
    const cartesian = pickCartesianFromMousePosition(viewer, movement.endPosition);
    if (!Cesium.defined(cartesian)) return;
    mouseMovePos = cartesian;
    updateMeasureLabel(viewer);
  }, Cesium.ScreenSpaceEventType.MOUSE_MOVE);

  // 左键双击：结束测距（固定最后一点）
  measureHandler.setInputAction(() => {
    if (!isMeasuring.value) return;
    if (mouseMovePos) {
      measurePositions.push(mouseMovePos);
      addMeasurePoint(viewer, mouseMovePos);
    }
    mouseMovePos = null;
    updateMeasureLabel(viewer);
    // 停止事件监听，但保留图形
    if (measureHandler) {
      measureHandler.destroy();
      measureHandler = null;
    }
    isMeasuring.value = false;
    message.success('测距完成');
  }, Cesium.ScreenSpaceEventType.LEFT_DOUBLE_CLICK);

  // 右键：取消并清除
  measureHandler.setInputAction(() => {
    cancelMeasure();
  }, Cesium.ScreenSpaceEventType.RIGHT_CLICK);
};

const cancelMeasure = () => {
  clearMeasure(true);
  message.info('已清除测距');
};

const clearMeasure = (destroyHandler = true) => {
  const viewer = window.$viewer;
  if (!viewer) return;

  // 移除线、点、标签
  if (measureLineEntity) {
    viewer.entities.remove(measureLineEntity);
    measureLineEntity = null;
  }
  if (measureLabelEntity) {
    viewer.entities.remove(measureLabelEntity);
    measureLabelEntity = null;
  }
  while (measurePointEntities.length) {
    const e = measurePointEntities.pop();
    viewer.entities.remove(e);
  }

  // 清空状态
  measurePositions = [];
  mouseMovePos = null;
  isMeasuring.value = false;

  // 销毁事件处理器
  if (destroyHandler && measureHandler) {
    measureHandler.destroy();
    measureHandler = null;
  }
};

// 方法
const handleZoomIn = () => {
  emit('zoomIn');
};

const handleZoomOut = () => {
  emit('zoomOut');
};

// 复位方法，使用新的逻辑
const handleReset = async () => {
  let primitiveModel = store.getters.getPrimitiveModel;
  let RunningTreeAgentData = store.getters.getRunningTreeAgentData;
  let model = [];
  
  // 使用异步操作逐个填充 model 数组
  for (let item of RunningTreeAgentData) {
    let modelData = await primitiveModel.get(item.key);  // 确保模型数据获取完成
    if (modelData) {
      model.push(modelData);
    }
  }
  // 在所有模型数据被填充后，执行 zoomToModels
  zoomToModels(model, window.$viewer);
};

// 获取模型经纬度信息
const getModelsLongitudeLatitude = (models) => {
  return models.map(model => {
    // 获取模型的包围球中心点
    const boundingSphere = model.boundingSphere;
    const center = boundingSphere.center;

    // 将笛卡尔坐标转换为经纬度坐标
    const cartographic = Cesium.Cartographic.fromCartesian(center);

    // 转换为经纬度并返回
    return {
      longitude: Cesium.Math.toDegrees(cartographic.longitude),
      latitude: Cesium.Math.toDegrees(cartographic.latitude)
    };
  });
};

// 缩放到模型位置
const zoomToModels = (models, viewer) => {
  const locations = getModelsLongitudeLatitude(models);  // 直接获取经纬度坐标
  console.log(locations, 'locations');
  zoomTo(locations, viewer);  // 执行 zoomTo 方法
};

// 飞行到指定位置
const zoomTo = (locations, viewer) => {
  if (!locations || locations.length === 0 || !viewer) {
    console.error("经纬度列表为空或 viewer 未初始化，无法计算视角");
    return;
  }

  // 过滤无效经纬度
  const validLocations = locations.filter(({ longitude, latitude }) =>
    Number.isFinite(longitude) && Number.isFinite(latitude)
  );
  if (validLocations.length === 0) {
    console.error("无有效经纬度，无法计算视角");
    return;
  }

  // 获取最小和最大经纬度（有效值）
  let { minLongitude, maxLongitude, minLatitude, maxLatitude } = validLocations.reduce(
    (acc, { longitude, latitude }) => {
      acc.minLongitude = Math.min(acc.minLongitude, longitude);
      acc.maxLongitude = Math.max(acc.maxLongitude, longitude);
      acc.minLatitude = Math.min(acc.minLatitude, latitude);
      acc.maxLatitude = Math.max(acc.maxLatitude, latitude);
      return acc;
    },
    {
      minLongitude: validLocations[0].longitude,
      maxLongitude: validLocations[0].longitude,
      minLatitude: validLocations[0].latitude,
      maxLatitude: validLocations[0].latitude
    }
  );

  // 防止包围盒退化为点：加入最小跨度
  const MIN_SPAN_DEG = 0.01; // ~1km 级别
  if (maxLongitude - minLongitude < MIN_SPAN_DEG) {
    const centerLongitude = (minLongitude + maxLongitude) / 2;
    minLongitude = centerLongitude - MIN_SPAN_DEG / 2;
    maxLongitude = centerLongitude + MIN_SPAN_DEG / 2;
  }
  if (maxLatitude - minLatitude < MIN_SPAN_DEG) {
    const centerLatitude = (minLatitude + maxLatitude) / 2;
    minLatitude = centerLatitude - MIN_SPAN_DEG / 2;
    maxLatitude = centerLatitude + MIN_SPAN_DEG / 2;
  }

  // 使用 Rectangle 让 Cesium 自动计算安全高度，避免飞入地球内部
  const rect = Cesium.Rectangle.fromDegrees(minLongitude, minLatitude, maxLongitude, maxLatitude);

  // 额外的安全措施：限制最小缩放距离，避免相机贴地过近
  try {
    const controller = viewer.scene?.screenSpaceCameraController;
    if (controller) {
      controller.minimumZoomDistance = Math.max(controller.minimumZoomDistance || 0, 50);
    }
  } catch (_) {}

  viewer.camera.flyTo({
    destination: rect,
    orientation: {
      heading: Cesium.Math.toRadians(0),
      pitch: Cesium.Math.toRadians(-90),
      roll: 0,
    },
    duration: 2,
  });
};

const toggleMeasureTool = () => {
  if (!isMeasuring.value) {
    startMeasure();
  } else {
    cancelMeasure();
  }
};

// 显式提供清除入口：绘制完成后也可以一键清除
const clearMeasureTool = () => {
  cancelMeasure();
};

// 关闭所有面板
const closeAllPanels = () => {
  showSearchPanel.value = false;
  showLayerPanel.value = false;
  showSystemConfigPanel.value = false;
};

const toggleSearchPanel = () => {
  if (showSearchPanel.value) {
    showSearchPanel.value = false;
  } else {
    closeAllPanels();
    showSearchPanel.value = true;
  }
};

const toggleLayerPanel = () => {
  if (showLayerPanel.value) {
    showLayerPanel.value = false;
  } else {
    closeAllPanels();
    showLayerPanel.value = true;
  }
};

const toggleSystemConfig = () => {
  if (showSystemConfigPanel.value) {
    showSystemConfigPanel.value = false;
  } else {
    closeAllPanels();
    showSystemConfigPanel.value = true;
  }
  
  emit('toggleSystemConfig');
};

const searchCoordinate = () => {
  if (longitude.value && latitude.value) {
    emit('searchCoordinate', {
      longitude: parseFloat(longitude.value),
      latitude: parseFloat(latitude.value)
    });
  }
};

const handleParticipantChange = (event) => {
  emit('participantChange', event.target.value);
};

// 处理图层切换
const handleLayerChange = async () => {
  if (window.isOutLine) {
    return;
  }
  updateMapLayer({
    mapLayer: selectedBaseLayer.value
  }).then(async res => {
    if(res.code === 200) {
      // 通过事件通知父组件更改图层
      emit('layerChange', {
        type: 'baseLayer',
        value: selectedBaseLayer.value
      });
      
      // 直接操作Cesium viewer进行图层切换
      await switchMapLayer(selectedBaseLayer.value);
    }else {
      message.error(res.message);
    }
  });
};

// 图层切换逻辑
const switchMapLayer = async (layerType) => {
  if (window.isOutLine) {
    return;
  }
  if (!window.$viewer) {
    console.warn('Cesium viewer 未初始化');
    return;
  }

  try {
    // 检查是否需要切换（避免重复加载相同图层）
    if (window.$viewer.imageryLayers.length > 0) {
      const currentLayer = window.$viewer.imageryLayers.get(0);
      const imageryProvider = currentLayer._imageryProvider;
      
      // 如果是Mapbox图层，检查样式ID是否匹配
      if (imageryProvider && imageryProvider.constructor.name === 'MapboxStyleImageryProvider') {
        const currentStyleId = imageryProvider._styleId;
        const targetStyleId = layerType === 'dark' ? 'dark-v11' : 
                             layerType === 'white' ? 'streets-v12' : null;
        
        if (currentStyleId === targetStyleId) {
          console.log(`ℹ️  当前已经是 ${layerType} 图层 (${currentStyleId})，跳过切换`);
          return;
        }
      }
    }

    console.log(`🔄 开始切换到 ${layerType} 图层...`);
    
    // 移除所有现有图层
    window.$viewer.imageryLayers.removeAll();

    let imageryProvider;

    const mapboxAccessToken = window.mapboxAccessToken;
    switch (layerType) {
      case 'satellite':
        console.log('🛰️ 切换到卫星图层');
        try {
          // 使用Cesium Ion默认卫星图层
          imageryProvider = await Cesium.createWorldImageryAsync();
          console.log('成功加载Ion卫星图层');
        } catch (ionError) {
          console.warn('Ion卫星图层加载失败，尝试备用方案:', ionError);
          try {
            // 备用方案1：使用Bing Maps卫星图
            imageryProvider = new Cesium.BingMapsImageryProvider({
              url: 'https://dev.virtualearth.net',
              key: '', // 使用默认key
              mapStyle: Cesium.BingMapsStyle.AERIAL
            });
            console.log('使用Bing Maps卫星图层');
          } catch (bingError) {
            console.warn('Bing Maps也失败，使用最终备用方案:', bingError);
            // 最终备用方案：使用OSM
            imageryProvider = new Cesium.OpenStreetMapImageryProvider({
              url: 'https://tile.openstreetmap.org/'
            });
            console.log('使用OpenStreetMap作为卫星图层备用');
          }
        }
        break;
        
      case 'white':
        if (!mapboxAccessToken) break;
        console.log('🤍 切换到白色图层（街道地图）');
        // 使用Mapbox streets-v12
        imageryProvider = new Cesium.MapboxStyleImageryProvider({
          styleId: 'streets-v12',
          username: 'mapbox',
          accessToken: mapboxAccessToken,
          tilesize: 512,
          scaleFactor: true
        });
        break;
        
      case 'dark':
      default:
        if (!mapboxAccessToken) break;
        console.log('🖤 切换到黑色图层');
        // 使用Mapbox dark-v11
        imageryProvider = new Cesium.MapboxStyleImageryProvider({
          styleId: 'dark-v11',
          username: 'mapbox',
          accessToken: mapboxAccessToken,
          tilesize: 512,
          scaleFactor: true
        });
        break;
    }

    imageryProvider ??= new Cesium.OpenStreetMapImageryProvider({ url: 'https://tile.openstreetmap.org/' });

    // 添加新图层
    const layer = window.$viewer.imageryLayers.addImageryProvider(imageryProvider);
    layer.alpha = 1.0;
    
    // 为新图层添加自定义标记，便于后续识别
    layer._userLayerType = layerType;
    
    // 强制渲染更新
    window.$viewer.scene.requestRender();
    
    console.log(`图层切换完成: ${layerType}`);
    console.log('🏷️ 已为新图层添加自定义标记:', layerType);
    
  } catch (error) {
    console.error('图层切换失败:', error);
    
    // 如果失败，尝试使用最基本的图层
    try {
      console.log('尝试使用基础图层作为备用...');
      const fallbackProvider = new Cesium.SingleTileImageryProvider({
        url: 'data:image/png;base64,iVBORw0KGgoAAAANSUhEUgAAAAEAAAABCAYAAAAfFcSJAAAADUlEQVR42mNkYPhfDwAChwGA60e6kgAAAABJRU5ErkJggg=='
      });
      const fallbackLayer = window.$viewer.imageryLayers.addImageryProvider(fallbackProvider);
      fallbackLayer._userLayerType = layerType; // 也为备用图层添加标记
    } catch (fallbackError) {
      console.error('备用图层也失败了:', fallbackError);
    }
  }
};

//点击是否禁用军标切换显示
const disabledJbShow = () => {
    updateMilitaryStandard({
        status: configOptions.value.followInfo ? '1' : '0'
    }).then(res => {
        if(res.code === 200) {
          // 先更新Vuex状态，然后触发全局更新
          store.commit('SET_showMJBIcon', configOptions.value.followInfo ? '1' : '0');
          
          // 注意：不需要在这里直接操作图标，让watch监听器自动处理
          // 这样可以确保所有地方的图标都会被正确更新
        }
    })
}

// 获取到用户详情
const getUserStatus = async () => {
  try {
    const res = await findUserByToken();
    if(res.code === 200) {
      if(res.data.mapLayer) {
        selectedBaseLayer.value = res.data.mapLayer;
        console.log('从用户配置获取图层:', res.data.mapLayer);
      }
      // 获取到用户的军标状态
      configOptions.value.followInfo = res.data.showMilitaryStandard === '1' ? true : false;
      store.commit('SET_showMJBIcon', configOptions.value.followInfo);

      settingsForm.value.enableColor = res.data.enableColor;
      store.commit('SET_showColorCamp', settingsForm.value.enableColor);

      // 获取到用户的协议栈状态
      settingsForm.value.protocolData = res.data.showProtocolStack;
      settingsForm.value.subscribe = res.data.subscribe;
      settingsForm.value.DebugData = res.data.DebugData || false;

      // 同步到 configOptions
      configOptions.value.protocolStack = settingsForm.value.protocolData;
      configOptions.value.showFactionColor = settingsForm.value.enableColor;
      configOptions.value.enableDebug = settingsForm.value.DebugData;
    }
    return res;
  } catch (error) {
    console.error('获取用户状态失败:', error);
    return null;
  }
};

// 获取到地图类型list
const getMapIcon = () => {
  getIconTypeList().then(res => {
    if(res.code === 200) {
      mapIconList.value = res.data;
    }
  });
};

// 点击切换显示阵营颜色
const changeHideCampColor = () => {
  updateCampColor({
    colorStatus: configOptions.value.showFactionColor
  }).then(res => {
    if(res.code === 200) {
      // debugger
      store.commit('SET_showColorCamp', configOptions.value.showFactionColor);
      changeShowCampColor(configOptions.value.showFactionColor)
    }
  });
};

//修改是否显示阵营颜色
const changeShowCampColor = (show) => {
  //从primitiveModel中找到id中带有dialogPosition的实体
  for (let [key, value] of store.getters.getPrimitiveModel) {
    if (value instanceof Cesium.Model) {

      // 获取模型的 Campcolor
      const campColor = store.getters.getModelCampColor.get(key);

      // 例如根据 value 设置模型的颜色
      value.color = show
        ? Cesium.Color.fromCssColorString(campColor)
        : Cesium.Color.WHITE; // 根据 value 设置颜色
      value.colorBlendMode = show
        ? Cesium.ColorBlendMode.REPLACE
        : Cesium.ColorBlendMode.HIGHLIGHT; // 设置颜色混合模式

      // 这里可以执行其他更新操作，视情况而定
    }
  }
}

// 切换是否显示Debug
const changeDebug = () => {
  // 提交 mutation 更新 Vuex 中的数据
  store.commit('SET_debugData', settingsForm.value.DebugData);
};

// 改变是否展示协议栈
const changeCommon = () => {
  updateProtocolStack({
    status: settingsForm.value.protocolData
  }).then(res => {
    if(res.code === 200) {
      let selectId = store.getters.getCheckCommInsAgentId;
      if(selectId !== '') {
        // 需要使用深拷贝，不然不会更新列表
        settingsForm.value.showDrawList = deepCopy(store.getters.getGeojsonData);
        const index = settingsForm.value.showDrawList.findIndex(item => item.value === 2);
        // 如果包含 value 等于 2 的项，则删除
        if (index !== -1) {
          settingsForm.value.showDrawList.splice(index, 1);
        } else {
          settingsForm.value.showDrawList.push({
            name: '通信协议栈',
            value: 2
          });
        }
        // 提交 mutation 更新 Vuex 中的数据
        store.commit('SET_GEOJSON_DATA', settingsForm.value.showDrawList);
      }
    }
  });
};

// 监听配置选项变化
watch(configOptions, (newValue, oldValue) => {
  // 检查协议栈配置变化
  if (newValue.protocolStack !== oldValue.protocolStack) {
    settingsForm.value.protocolData = newValue.protocolStack;
    changeCommon();
  }
  
  // 检查阵营颜色配置变化
  if (newValue.showFactionColor !== oldValue.showFactionColor) {
    settingsForm.value.enableColor = newValue.showFactionColor;
    changeHideCampColor();
  }
  
  // 检查调试配置变化
  if (newValue.enableDebug !== oldValue.enableDebug) {
    settingsForm.value.DebugData = newValue.enableDebug;
    changeDebug();
  }
  
  console.log('Config options changed:', newValue);
}, { deep: true });

// 添加点击外部关闭面板的功能
const handleClickOutside = (event) => {
  // 检查点击是否在面板外部
  if (showSearchPanel.value || showLayerPanel.value || showSystemConfigPanel.value) {
    // 判断点击是否在工具栏或面板内，如果不是则关闭所有面板
    const isClickInside = event.target.closest('.right-tool-bar') !== null;
    if (!isClickInside) {
      closeAllPanels();
    }
  }
};

// 监听 Vuex 中的数据变化
store.watch(() => store.getters.getGeojsonData, (newData) => {
  settingsForm.value.showDrawList = newData;
});

// 在组件挂载时添加点击事件监听
onMounted(async () => {
  
  document.addEventListener('mousedown', handleClickOutside);
  getMapIcon();
  if (window.isOutLine) {
      return;
    }
  // 先获取用户状态，确保图层配置正确
  await getUserStatus();
  console.log('用户状态获取完成，当前选择的图层:', selectedBaseLayer.value);
  
  // 等待Cesium初始化完成后检查图层状态
  const checkAndInitLayer = async () => {
    if (window.isOutLine) {
      return;
    }
    if (window.$viewer) {
      console.log('开始检查图层状态，目标图层:', selectedBaseLayer.value);
      
      // 检查当前是否已有图层
      if (window.$viewer.imageryLayers.length > 0) {
        
        // 获取最后添加的图层（situationPage.vue加载的图层）
        const lastLayerIndex = window.$viewer.imageryLayers.length - 1;
        const currentLayer = window.$viewer.imageryLayers.get(lastLayerIndex);
        const imageryProvider = currentLayer._imageryProvider;
        
        console.log('🔍 检查图层信息:');
        console.log('- 图层总数:', window.$viewer.imageryLayers.length);
        console.log('- 当前检查的图层索引:', lastLayerIndex);
        console.log('- 图层提供者类型:', imageryProvider?.constructor.name);
        console.log('- StyleID:', imageryProvider?._styleId);
        console.log('- 图层自定义标记:', currentLayer._userLayerType);
        console.log('- 图层对象键:', Object.keys(currentLayer).filter(key => key.startsWith('_user')));
        
        // 检查当前图层是否匹配目标图层
        let isCorrectLayer = false;
        
        // 首先检查是否有自定义标记（由situationPage.vue添加的）
        const userLayerType = currentLayer._userLayerType;
        console.log('🏷️ 检查自定义图层标记:', userLayerType, '期望:', selectedBaseLayer.value);
        
        if (userLayerType) {
          isCorrectLayer = userLayerType === selectedBaseLayer.value;
          console.log('🏷️ 自定义标记匹配结果:', isCorrectLayer);
        } else {
          console.log('⚠️ 没有找到自定义图层标记，使用传统检查方式');
          
          // 回退到原有的检查逻辑
          if (selectedBaseLayer.value === 'satellite') {
            // 检查是否是卫星图层 - 包含各种可能的卫星图层类型
            isCorrectLayer = imageryProvider && (
              imageryProvider.constructor.name === 'IonImageryProvider' ||
              imageryProvider.constructor.name === 'BingMapsImageryProvider' ||
              imageryProvider.constructor.name === 'OpenStreetMapImageryProvider' ||
              imageryProvider.constructor.name === 'Kh' || // Cesium Ion 卫星图层的内部类名
              imageryProvider.constructor.name.includes('Ion') ||
              imageryProvider.constructor.name.includes('World') ||
              imageryProvider.constructor.name.includes('Satellite') ||
              (imageryProvider._url && (
                imageryProvider._url.includes('virtualearth.net') ||
                imageryProvider._url.includes('cesium.com') ||
                imageryProvider._url.includes('ion.cesium.com')
              ))
            );
          } else if (imageryProvider && imageryProvider._styleId) {
            const currentStyleId = imageryProvider._styleId;
            console.log('🔍 Mapbox图层检查 - 当前StyleID:', currentStyleId, '期望:', selectedBaseLayer.value);
            
            if (selectedBaseLayer.value === 'dark') {
              isCorrectLayer = currentStyleId === 'dark-v11';
            } else if (selectedBaseLayer.value === 'white') {
              isCorrectLayer = currentStyleId === 'streets-v12';
            }
            
            console.log('🔍 Mapbox图层匹配结果:', isCorrectLayer);
          }
        }
        
                 // 如果当前图层已经是目标图层，不需要切换
         if (isCorrectLayer) {
           console.log(`✅ 当前图层已经是目标图层: ${selectedBaseLayer.value}，无需切换`);
           console.log('✅ 当前图层类型:', imageryProvider?.constructor.name);
           console.log('✅ 当前图层StyleID:', imageryProvider?._styleId || 'N/A');
           console.log('✅ 当前图层自定义标记:', currentLayer._userLayerType || 'N/A');
           return; // 直接返回，不执行切换
         }
         
         console.log('❌ 当前图层与目标图层不匹配，需要切换');
         console.log('当前图层类型:', imageryProvider?.constructor.name);
         console.log('当前图层ID:', imageryProvider?._styleId || 'N/A');
         console.log('当前图层URL:', imageryProvider?._url || 'N/A');
         console.log('当前图层自定义标记:', currentLayer._userLayerType || 'N/A');
         console.log('目标图层类型:', selectedBaseLayer.value);
         
         // 只有在图层真的不匹配时才切换
         await switchMapLayer(selectedBaseLayer.value);
      } else {
        console.log('⚠️ 没有找到图层，需要加载');
        await switchMapLayer(selectedBaseLayer.value);
      }
    } else {
      // 如果viewer还没准备好，延迟重试
      console.log('⏳ Viewer未准备好，1秒后重试');
      setTimeout(checkAndInitLayer, 1000);
    }
  };
  
  // 延迟检查，确保situationPage.vue中的viewer和图层已经创建
  // 增加延迟时间，确保situationPage.vue中的图层加载完成
  setTimeout(checkAndInitLayer, 8000); // 增加到8秒，确保图层完全加载
});

// 在组件卸载时移除事件监听
onUnmounted(() => {
  document.removeEventListener('mousedown', handleClickOutside);
  // 清理测距资源
  clearMeasure(true);
});

// 暴露方法供外部调用
defineExpose({
  switchMapLayer,
  setSelectedLayer: async (layerType) => {
    selectedBaseLayer.value = layerType;
    await switchMapLayer(layerType);
  }
});
</script>

<style scoped>
.right-tool-bar {
  background-color: rgba(255, 255, 255, 0.5);
  padding: 5px 10px;
  box-shadow: 0 2px 8px rgba(0, 0, 0, 0.15);
  max-width: 100%;
  overflow-x: auto;
  height: 100%;
}

.tool-group {
  display: flex;
  align-items: center;
  gap: 4px;
  flex-wrap: nowrap;
  min-width: min-content;
  height: 100%;
}

.floating-panel {
  position: absolute;
  right: calc(var(--chat-assistant-offset, 0px) + var(--chat-assistant-gap, 0px));
  top: 45px;
  min-width: 250px;
  z-index: 20;
}

.search-panel {
  position: fixed;
  top: 65px;
  right: calc(var(--chat-assistant-offset, 15px) + var(--chat-assistant-gap, 0px));
  width: 280px;
  z-index: 30;
}

.layer-panel {
  position: fixed;
  top: 70px;
  right: calc(var(--chat-assistant-offset, 15px) + var(--chat-assistant-gap, 0px));
  width: 280px;
  z-index: 30;
}

.config-panel {
  position: fixed;
  top: 65px;
  right: calc(var(--chat-assistant-offset, 30px) + var(--chat-assistant-gap, 0px));
  width: 280px;
  z-index: 30;
}

/* 暗色主题适配 */
[data-theme="gaea_dark"] .right-tool-bar {
  background-color: rgba(24, 24, 27, 0.8);
}

/* 为了避免同时打开多个面板时重叠，使用DaisyUI的drawer组件 */
/* 添加面板容器样式，让面板可以滚动 */
.daisy-card-body {
  max-height: calc(100vh - 120px);
  overflow-y: auto;
}

.coordinate-display {
  min-width: max-content;
  display: flex;
  align-items: center;
  padding: 0 4px;
  border-radius: 2px;
}
</style>
