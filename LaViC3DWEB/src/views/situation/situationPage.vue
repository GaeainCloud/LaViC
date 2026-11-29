<template>
  <div class="drawer-container">
    <!-- 主内容区域 -->
    <div class="situation-page" :class="{ 'ai-panel-open': aiPanelOpen && clickEntityId === '' }">
      <!-- 地图容器 -->
      <div id="cesiumContainer" class="background-map"></div>
      <intelligenceVersion v-if="clickEntityId" @goBack="handleGoBack" :clickEntityId="clickEntityId" :recordSig="currentRecordSig" />
      <div class="ui-container">
        <div
          v-if="isScenarioLoading || isCesiumClearing || isSSEConnecting || isSSEClosing || isResetting"
          class="absolute top-20 right-4 p-4 bg-base-100 bg-opacity-90 shadow-lg rounded-lg flex items-center z-50"
        >
          <span class="loading loading-spinner loading-md text-primary"></span>
          <span class="ml-2 text-sm">{{ operationHint }}</span>
        </div>
        <!-- 顶部控制栏 -->
        <top-control-bar 
          ref="topControlBarRef"
          v-show="clickEntityId === ''"
          v-if="route.query.startType !== 'review' && isLoad"
          :clickEntityId="clickEntityId"
          :runningType="isRunning"
          :record-ip-list="recordIpList"
          :tacview-scenario-snapshot="tacviewScenarioSnapshot"
          :show-debug-mode="showDebugMode"
          :currentModes="currentMode"
          @mode-change="handleModeChange"
          @zoom-in="handleZoomIn"
          @zoom-out="handleZoomOut"
          @reset-view="() => handleReset({ showFeedback: true })"
          @toggle-measure="handleToggleMeasure"
          @search-coordinate="handleSearchCoordinate"
          @toggle-system-config="handleToggleSystemConfig"  
          @participant-change="handleParticipantChange"
          @layer-change="handleLayerChange"
          @startSSEConnection="() => initSSEConnection({ showFeedback: true })"
          @closeSSEConnection="() => closeSSEConnection({ showFeedback: true })"
          @initSocketReview="handleInitSocketReview"
          @clearCesiumEntities="(options) => clearCesiumEntities({ ...(options || {}), showFeedback: true })"
          @hanldeGetSimulationById="() => hanldeGetSimulationById({ showFeedback: true })"
        />
        
        <!-- 回放控制栏 -->
        <div v-if="isReviewMode === 'review' && clickEntityId === ''" class="review-control-container ">
          <div class="review-control-bar bg-white p-4 rounded-lg absolute bottom-10 left-1/2 -translate-x-1/2">
            <review-speed-control @handleSliderAfterChange="handleReviewSliderAfterChange" @clearCesiumEntities="(options) => clearCesiumEntities({ ...(options || {}), showFeedback: true })" />
          </div>
        </div>
        
        <!-- 左侧面板加载指示器 -->
        <div v-if="!campListLoaded && isReviewMode !== 'review' && clickEntityId === '' && isLoad" class="left-panel-loading">
          <div class="absolute top-20 left-4 p-4 bg-base-100 bg-opacity-90 shadow-lg rounded-lg">
            <span class="loading loading-spinner loading-md text-primary"></span>
            <span class="ml-2 text-sm">加载中...</span>
          </div>
        </div>
        
        <!-- 左侧面板 -->
        <left-panel
          v-if="campListLoaded && isReviewMode !== 'review' && clickEntityId === '' && isLoad && scenarioForm.simulationName"
          :CampList="CampList"
          :scenarioForm="scenarioForm"
          :patternDataDetails="patternDataDetails"
          :currentMode="currentMode"
          @instanceEdit="handleInstanceEdit"
          @collapseChange="handleCollapseChange"
          @instanceSelect="handleInstanceSelectFromPanel"
          @weather-model-added="() => hanldeGetSimulationById({ showFeedback: true })"
          @build-model-changed="() => hanldeGetSimulationById({ showFeedback: true })"
          @elevation-assets-changed="handleElevationAssetsChanged"
        />
        
        <!-- 底部面板加载指示器 -->
        <div v-if="!scenarioFormLoaded && campListLoaded && isReviewMode !== 'review' && clickEntityId === '' && isLoad" class="bottom-panel-loading">
          <div class="absolute bottom-4 right-4 p-4 bg-base-100 bg-opacity-90 shadow-lg rounded-lg">
            <span class="loading loading-spinner loading-md text-primary"></span>
            <span class="ml-2 text-sm">加载想定配置中...</span>
          </div>
        </div>
        
        <!-- 底部面板 -->
        <bottom-panel 
          v-if="scenarioFormLoaded && isReviewMode !== 'review' && clickEntityId === '' && isLoad"
          :currentMode="currentMode"
          :leftPanelCollapsed="leftPanelCollapsed"
          :aiPanelOpen="aiPanelOpen"
          :isRunning="isRunning"
          v-model:scenarioForm="scenarioForm"
          @height-change="handlePanelHeightChange"
          @formReset="resetScenarioForm"
          @instance-added="handleInstanceAdded"
          @startSSEConnection="() => initSSEConnection({ showFeedback: true })"
          @closeSSEConnection="() => closeSSEConnection({ showFeedback: true })"
          @weather-model-added="() => hanldeGetSimulationById({ showFeedback: true })"
          @build-added="() => hanldeGetSimulationById({ showFeedback: true })"
          @elevation-preview-change="handleElevationPreviewChange"
          @elevation-assets-changed="handleElevationAssetsChanged"
        />
        <div
          v-if="showFpsOverlay"
          class="map-fps-overlay"
          :class="{ 'map-fps-overlay-low': fpsValue > 0 && fpsValue < 50 }"
          :style="{ bottom: fpsOverlayBottom }"
        >
          FPS: {{ fpsValue }}
        </div>
      </div>
    </div>

    <!-- AI助手 -->
    <!-- <ai-assistant 
      v-if="isReviewMode !== 'review' && clickEntityId === ''"
      :current-mode="currentMode" 
      :bottom-panel-height="bottomPanelHeight"
      :bottom-panel-collapsed="leftPanelCollapsed"
      @panel-change="handleAIPanelChange"
    /> -->
  </div>
</template>

<script setup name="situationPage">
import { message } from "ant-design-vue";
import { onMounted, ref, onUnmounted, nextTick, computed } from "vue";
import { useStore } from 'vuex';
import { checkWebGLSupport, getRecommendedBrowsers } from '../../assets/js/checkWebGL';
import { getSimulationById,getInstanceBySId,getRunPatternBySId,selectAllModel,getAllCamp,findUserByToken,getAgentByAgentId,getAllSimulationElevationAsset,getElevationAssetById } from '../../utils/cesium';
import { useRoute, onBeforeRouteLeave } from 'vue-router';
import { closeWebsocket } from '../../assets/js/socket';
import '@/assets/js/weatherMaterialProperty.js';
import { addWeatherModelToViewer } from '../../utils/weatherModels.js';
import { extractElevationPage, isSuccessfulResponse, unwrapResponseData } from '../../components/simModelLib/elevationAssetResponse.js';
import { getElevationAssetBounds, getElevationAssetSig, unwrapElevationAsset } from '../../components/simModelLib/elevationAssetBounds.js';
import { hasUsableRuntimeContainerStatus } from '../../utils/runtimeContainerStatus.js';

// 导入组件
import TopControlBar from "../../components/situation/TopControlBar.vue";
import LeftPanel from "../../components/situation/LeftPanel.vue";
import BottomPanel from "../../components/situation/BottomPanel.vue";
// import _AiAssistant from "../../components/situation/AIAssistant.vue";
import ReviewSpeedControl from "../../components/reviewSpeedControl.vue";
import { createPoint,createPrimitiveLine,createAgent,createSimpleInstanceLabel,updateSimpleInstanceLabel } from '../../assets/js/cesiumCreateAgent.js'
import intelligenceVersion from '../../components/intelligenceVersion.vue';

const store = useStore();
const route = useRoute();

// 状态变量
let loadOver = ref(false);
let isMapLoaded = ref(false); // 防止地图重复加载的标记
const currentMode = ref('edit'); // 默认编辑模式
const showDebugMode = ref(false); // 默认不显示调试模式
const aiPanelOpen = ref(false); // AI助手面板是否打开
const bottomPanelHeight = ref(250); // 默认底部面板高度
const campListLoaded = ref(false); // 控制CampList是否加载完成
const isReviewMode = ref(false); // 控制是否显示回放模式
const reviewValue = ref(0); // 回放进度值
const reviewPercent = ref(0); // 回放百分比
let _abortController = null; // 用于取消SSE连接的控制器
const topControlBarRef = ref(null); // TopControlBar组件引用
let sseConsecutiveFailures = 0;
let hasShownServiceDownToast = false;

const isScenarioLoading = ref(false);
const isCesiumClearing = ref(false);
const isSSEConnecting = ref(false);
const isSSEClosing = ref(false);
const isResetting = ref(false);
const loadedWeatherEntityIds = ref([]);
const loadedBuildingEntityIds = ref([]);
const loadedBuildingPrimitiveIds = ref([]);
const loadedElevationEntityIds = ref([]);
const previewElevationEntityIds = ref([]);

const TEST_PRINT_SCRIPT_NAME = 'test_print';
const AIRCRAFT_ALERT_HIGHLIGHT_MS = 6000;
const ALERT_AGENT_COOLDOWN_MS = 1200;
const BUILDING_GRID_CELL_SIZE_RAD = 1000 / 6378137;
const BUILDING_GRID_MAX_SEARCH_RINGS = 2;
const BUILDING_ALERT_DISTANCE_METERS = 120;
const BUILDING_ALERT_CLEAR_DISTANCE_METERS = 180;
const BUILDING_ALERT_MAX_COUNT = 5;
const BUILDING_ALERT_MONITOR_MS = 300;
const LINE_DEPTH_DISABLE_DISTANCE = Number.POSITIVE_INFINITY;
const OVERLAY_DEPTH_DISABLE_DISTANCE = Number.POSITIVE_INFINITY;
const MARKER_DEPTH_DISABLE_DISTANCE = Number.POSITIVE_INFINITY;
const buildingAlertMetaByEntityId = new Map();
const buildingEntityIdsByGridKey = new Map();
const buildingEntityStylesById = new Map();
const buildingInfoBySig = new Map();
const currentAlertBuildingEntityIds = new Set();

const setDepthDisableDistance = (collection, distance) => {
  if (collection && 'disableDepthTestDistance' in collection) {
    collection.disableDepthTestDistance = distance;
  }
};

const configureRuntimePrimitiveDepth = ({ points, lines, labels, billboards }) => {
  setDepthDisableDistance(points, MARKER_DEPTH_DISABLE_DISTANCE);
  setDepthDisableDistance(lines, LINE_DEPTH_DISABLE_DISTANCE);
  setDepthDisableDistance(labels, OVERLAY_DEPTH_DISABLE_DISTANCE);
  setDepthDisableDistance(billboards, OVERLAY_DEPTH_DISABLE_DISTANCE);
};
let buildingAlertResetTimer = null;
let currentAlertAircraftId = null;
let aircraftAlertResetTimer = null;
let terminalAlertUnwatch = null;
let lastHandledTerminalSize = Array.isArray(store.getters.getTerminalData)
  ? store.getters.getTerminalData.length
  : 0;
const processedTerminalAlertKeys = [];
const processedTerminalAlertKeySet = new Set();
const MAX_PROCESSED_TERMINAL_ALERTS = 200;
const lastAgentAlertAt = new Map();

// 标牌显示控制
const currentDisplayedLabelId = ref(null); // 当前显示的标牌ID

const fpsValue = ref(0);
let fpsFrameCount = 0;
let fpsLastUpdateAt = 0;
let fpsPostRenderHandler = null;
let fpsAdaptiveCooldownAt = 0;
let fpsAdaptiveLowCount = 0;
let fpsAdaptiveHighCount = 0;
let cameraMoveStartHandler = null;
let cameraMoveEndHandler = null;
let savedSkyAtmosphereShow = null;
let lodLastUpdateAt = 0;
let farViewMode = false;

const showFpsOverlay = computed(() => {
  return isLoad.value && isReviewMode.value !== 'review' && clickEntityId.value === '';
});

const fpsOverlayBottom = computed(() => {
  const showBottomPanel = scenarioFormLoaded.value && isReviewMode.value !== 'review' && clickEntityId.value === '' && isLoad.value;
  return showBottomPanel ? `${Math.max(0, Number(bottomPanelHeight.value) || 0) + 12}px` : '12px';
});

const operationHint = computed(() => {
  if (isCesiumClearing.value) return '正在清理场景...';
  if (isScenarioLoading.value) return '正在加载想定...';
  if (isSSEClosing.value) return '正在关闭连接...';
  if (isSSEConnecting.value) return '正在连接仿真服务...';
  if (isResetting.value) return '正在复位视角...';
  return '处理中...';
});

const waitForUiFeedback = async () => {
  await nextTick();
  await new Promise(resolve => requestAnimationFrame(() => resolve()));
};

const applyPerformanceTuning = () => {
  const viewer = window.$viewer;
  if (!viewer) return;
  const scene = viewer.scene;
  try {
    if (scene?.postProcessStages?.fxaa) {
      scene.postProcessStages.fxaa.enabled = false;
    }
  } catch (e) {
    void e;
  }
  try {
    if (typeof scene.msaaSamples === 'number') {
      scene.msaaSamples = 1;
    }
  } catch (e) {
    void e;
  }
  try {
    scene.highDynamicRange = false;
  } catch (e) {
    void e;
  }
  try {
    if (typeof window.devicePixelRatio === 'number' && window.devicePixelRatio > 1.25) {
      scene.useBrowserRecommendedResolution = false;
      viewer.resolutionScale = 1.0;
    }
  } catch (e) {
    void e;
  }
}

const setMovingVisualOptimization = (isMoving) => {
  const viewer = window.$viewer;
  if (!viewer) return;
  try {
    const labelCollection = store.getters.getLabelPrimitiveColl;
    if (labelCollection && typeof labelCollection.show === 'boolean') {
      labelCollection.show = true;
    }
  } catch (e) {
    void e;
  }
  try {
    const scene = viewer.scene;
    if (scene?.skyAtmosphere) {
      if (isMoving) {
        if (savedSkyAtmosphereShow === null) {
          savedSkyAtmosphereShow = !!scene.skyAtmosphere.show;
        }
        scene.skyAtmosphere.show = false;
      } else if (savedSkyAtmosphereShow !== null) {
        scene.skyAtmosphere.show = savedSkyAtmosphereShow;
        savedSkyAtmosphereShow = null;
      }
    }
  } catch (e) {
    void e;
  }
}

const setFarViewMode = (isFar) => {
  const viewer = window.$viewer;
  if (!viewer) return;

  const next = !!isFar;
  if (next === farViewMode) return;
  farViewMode = next;

  try {
    const primitiveModelMap = store.getters.getPrimitiveModel;
    for (const [, primitive] of primitiveModelMap.entries()) {
      try {
        if (primitive && typeof Cesium !== 'undefined' && Cesium.Model && primitive instanceof Cesium.Model) {
          if (typeof primitive.minimumPixelSize === 'number') {
            primitive.minimumPixelSize = farViewMode ? 16 : 32;
          }
          if (typeof primitive.show === 'boolean') {
            primitive.show = true;
          }
        }
      } catch (e) {
        void e;
      }
    }
  } catch (e) {
    void e;
  }

  try {
    const labelCollection = store.getters.getLabelPrimitiveColl;
    if (labelCollection && typeof labelCollection.show === 'boolean') {
      labelCollection.show = true;
    }
  } catch (e) {
    void e;
  }
}

const updateLodByCameraHeight = () => {
  const viewer = window.$viewer;
  if (!viewer) return;
  const now = performance.now();
  if (now - lodLastUpdateAt < 250) return;
  lodLastUpdateAt = now;

  let height = 0;
  try {
    height = Number(viewer.camera?.positionCartographic?.height || 0);
  } catch (e) {
    void e;
    height = 0;
  }

  let modelCount = 0;
  try {
    const primitiveModelMap = store.getters.getPrimitiveModel;
    for (const [, primitive] of primitiveModelMap.entries()) {
      try {
        if (primitive && typeof Cesium !== 'undefined' && Cesium.Model && primitive instanceof Cesium.Model) {
          modelCount += 1;
        }
      } catch (e) {
        void e;
      }
    }
  } catch (e) {
    void e;
  }

  const enterHeight = modelCount >= 80 ? 8000 : 12000;
  const exitHeight = Math.round(enterHeight * 0.8);

  if (!farViewMode && height > enterHeight) {
    setFarViewMode(true);
  } else if (farViewMode && height < exitHeight) {
    setFarViewMode(false);
  }
}

const updateAdaptiveQuality = (fps) => {
  const viewer = window.$viewer;
  if (!viewer || !Number.isFinite(fps)) return;
  const now = performance.now();
  if (now - fpsAdaptiveCooldownAt < 1200) return;

  const minScale = 0.7;
  const maxScale = 1.0;
  const lowThreshold = 48;
  const highThreshold = 56;

  if (fps < lowThreshold) {
    fpsAdaptiveLowCount += 1;
    fpsAdaptiveHighCount = 0;
  } else if (fps > highThreshold) {
    fpsAdaptiveHighCount += 1;
    fpsAdaptiveLowCount = 0;
  } else {
    fpsAdaptiveLowCount = 0;
    fpsAdaptiveHighCount = 0;
    return;
  }

  const current = typeof viewer.resolutionScale === 'number' ? viewer.resolutionScale : 1.0;

  if (fpsAdaptiveLowCount >= 2) {
    const next = Math.max(minScale, Math.round((current - 0.05) * 100) / 100);
    if (next !== current) {
      viewer.resolutionScale = next;
      fpsAdaptiveCooldownAt = now;
    }
    fpsAdaptiveLowCount = 0;
  }

  if (fpsAdaptiveHighCount >= 3) {
    const next = Math.min(maxScale, Math.round((current + 0.05) * 100) / 100);
    if (next !== current) {
      viewer.resolutionScale = next;
      fpsAdaptiveCooldownAt = now;
    }
    fpsAdaptiveHighCount = 0;
  }
}

const startFpsMonitor = () => {
  const viewer = window.$viewer;
  if (!viewer || fpsPostRenderHandler) return;
  fpsFrameCount = 0;
  fpsLastUpdateAt = performance.now();
  fpsAdaptiveCooldownAt = 0;
  fpsAdaptiveLowCount = 0;
  fpsAdaptiveHighCount = 0;
  lodLastUpdateAt = 0;
  farViewMode = false;
  fpsPostRenderHandler = () => {
    updateLodByCameraHeight();
    fpsFrameCount += 1;
    const now = performance.now();
    const elapsed = now - fpsLastUpdateAt;
    if (elapsed >= 1000) {
      fpsValue.value = Math.round((fpsFrameCount * 1000) / elapsed);
      updateAdaptiveQuality(fpsValue.value);
      fpsFrameCount = 0;
      fpsLastUpdateAt = now;
    }
  };
  viewer.scene.postRender.addEventListener(fpsPostRenderHandler);

  if (!cameraMoveStartHandler && !cameraMoveEndHandler) {
    cameraMoveStartHandler = () => setMovingVisualOptimization(true);
    cameraMoveEndHandler = () => setMovingVisualOptimization(false);
    viewer.camera.moveStart.addEventListener(cameraMoveStartHandler);
    viewer.camera.moveEnd.addEventListener(cameraMoveEndHandler);
  }
};

const stopFpsMonitor = () => {
  const viewer = window.$viewer;
  if (viewer && fpsPostRenderHandler) {
    try {
      viewer.scene.postRender.removeEventListener(fpsPostRenderHandler);
    } catch (e) {
      void e;
    }
  }
  fpsPostRenderHandler = null;
  fpsFrameCount = 0;
  fpsLastUpdateAt = 0;
  fpsAdaptiveCooldownAt = 0;
  fpsAdaptiveLowCount = 0;
  fpsAdaptiveHighCount = 0;
  lodLastUpdateAt = 0;
  fpsValue.value = 0;
  farViewMode = false;

  if (viewer && cameraMoveStartHandler && cameraMoveEndHandler) {
    try {
      viewer.camera.moveStart.removeEventListener(cameraMoveStartHandler);
    } catch (e) {
      void e;
    }
    try {
      viewer.camera.moveEnd.removeEventListener(cameraMoveEndHandler);
    } catch (e) {
      void e;
    }
  }
  cameraMoveStartHandler = null;
  cameraMoveEndHandler = null;
  savedSkyAtmosphereShow = null;
};

onMounted(async () => {
  try {
    console.log(' situationPage组件开始初始化...');
    
    // 检查是否已有viewer实例
    if (window.$viewer && isMapLoaded.value) {
      console.log('⚠️ 检测到现有的地图实例，跳过重复初始化');
      return;
    }
    
    // 1. 先加载基础数据
    await getModelUrlList();
    
    isReviewMode.value = route.query.startType;
    
    // 2. 获取用户状态（包括图层配置）
    const userConfig = await getUserStatus();
    
    // 3. 获取阵营列表
    await getCampList();
    
    // 4. 等待地图完全加载完成
    await load(userConfig.mapLayer);
    
    store.commit('SET_simulationServiceDown', false);
    store.commit('SET_simulationServiceDownMessage', '');

    // 5. 设置运行状态和模式
    if (route.query.type) {
      currentMode.value = route.query.type === 'run' ? 'run' : 'edit';
      console.log('根据type参数设置模式:', currentMode.value);
    } else if (isRunning.value === 'Running') {
      currentMode.value = 'run';
      console.log('根据仿真状态设置模式:', currentMode.value);
    } else {
      currentMode.value = 'edit';
      console.log('默认设置为编辑模式:', currentMode.value);
    }
    
    // 6. 添加军标显示状态监听器
    store.watch(() => store.getters.getshowMJBIcon, (newValue) => {
      updateIconVisibilityOnly(newValue !== '0');
    });
    
    // 7. 添加刷新触发器监听器，当AI助手触发刷新时重新加载想定数据
    store.watch(() => store.getters.getRefreshTrigger, async (newValue) => {
      if (newValue && newValue > 0) {
        console.log('收到刷新触发器信号，开始重新加载完整想定数据...');
        await refreshCompleteScenarioData();
      }
    });

    terminalAlertUnwatch = store.watch(() => store.getters.getTerminalAppendVersion, () => {
      handleTerminalAlertChunk(store.getters.getTerminalData, store.getters.getTerminalAppendChunk);
    });
  } catch (initError) {
    console.error('❌ situationPage初始化失败:', initError);
    message.error('页面初始化失败，请刷新重试');
  }
});

onUnmounted(() => {
  clearActiveBuildingAlert();
  if (typeof terminalAlertUnwatch === 'function') {
    terminalAlertUnwatch();
    terminalAlertUnwatch = null;
  }
  try {
    clearCesiumEntities({ skipRecreate: true, force: true, reason: 'situation_unmount' });
  } catch (e) {
    console.warn('clearCesiumEntities 执行失败: ', e);
  }
  try {
    stopFpsMonitor();
  } catch (e) {
    console.warn('stopFpsMonitor 执行失败: ', e);
  }
  try {
    destroyCesiumViewer();
  } catch (e) {
    console.warn('destroyCesiumViewer 执行失败: ', e);
  }
  try {
    closeSSEConnection();
  } catch (e) {
    console.warn('closeSSEConnection 执行失败: ', e);
  }
});

// 路由离开时的兜底清理，防止异常场景残留
onBeforeRouteLeave(() => {
  try {
    clearCesiumEntities({ skipRecreate: true, force: true, reason: 'route_leave' });
  } catch (e) {
    console.warn('onBeforeRouteLeave clearCesiumEntities 异常: ', e);
  }
  try {
    stopFpsMonitor();
  } catch (e) {
    console.warn('onBeforeRouteLeave stopFpsMonitor 异常: ', e);
  }
  try {
    destroyCesiumViewer();
  } catch (e) {
    console.warn('onBeforeRouteLeave destroyCesiumViewer 异常: ', e);
  }
  try {
    closeSSEConnection();
  } catch (e) {
    console.warn('onBeforeRouteLeave closeSSEConnection 异常: ', e);
  }
});
let leftPanelCollapsed = ref(false);
// 处理折叠状态变化
const handleCollapseChange = (isCollapsed) => {
  leftPanelCollapsed.value = isCollapsed;
};

// 处理情报板返回按钮点击事件
const handleGoBack = (type) => {
  console.log('🔄 从情报板返回，type:', type);
  
  // 记录当前地图状态
  let currentCameraState = null;
  if (window.$viewer?.camera) {
    currentCameraState = {
      position: window.$viewer.camera.position.clone(),
      heading: window.$viewer.camera.heading,
      pitch: window.$viewer.camera.pitch,
      roll: window.$viewer.camera.roll
    };
    console.log('🗺️ 保存当前相机状态');
  }
  
  clickEntityId.value = '';
  
  // 如果是从情报板正常返回（type === 0），保持当前地图状态
  if (type === 0) {
    console.log('✅ 从情报板正常返回，保持当前地图状态');
    
    // 在下一个tick恢复相机状态，确保组件重新渲染后执行
    nextTick(() => {
      if (window.$viewer && currentCameraState) {
        window.$viewer.camera.setView({
          destination: currentCameraState.position,
          orientation: {
            heading: currentCameraState.heading,
            pitch: currentCameraState.pitch,
            roll: currentCameraState.roll
          }
        });
        console.log('🔄 相机状态已恢复');
      }
    });
  } else {
    console.log('⚠️ 特殊返回类型，type:', type);
  }
};

// 用户状态缓存
let userStatusCache = null;
const STEREO_PERCEPTION_ON_FLAG = '__STEREO_PERCEPTION_DOMAIN_ON__';
const STEREO_PERCEPTION_OFF_FLAG = '__STEREO_PERCEPTION_DOMAIN_OFF__';

const parseSimulationLineAndStereo = (userData = {}) => {
  const rawList = Array.isArray(userData.simulationLine) ? userData.simulationLine.map(item => String(item)) : [];
  const hasOnFlag = rawList.includes(STEREO_PERCEPTION_ON_FLAG);
  const hasOffFlag = rawList.includes(STEREO_PERCEPTION_OFF_FLAG);
  const lineTypes = rawList.filter(item => item !== STEREO_PERCEPTION_ON_FLAG && item !== STEREO_PERCEPTION_OFF_FLAG);

  let showStereoPerceptionDomain;
  if (hasOnFlag) {
    showStereoPerceptionDomain = true;
  } else if (hasOffFlag) {
    showStereoPerceptionDomain = false;
  } else {
    const stereoSettingRaw = userData.showStereoPerceptionDomain;
    showStereoPerceptionDomain = stereoSettingRaw === undefined || stereoSettingRaw === null
      ? true
      : (stereoSettingRaw === true || stereoSettingRaw === 'true' || stereoSettingRaw === 1 || stereoSettingRaw === '1');
  }

  return { lineTypes, showStereoPerceptionDomain };
};

//获取到用户详情
const getUserStatus = async () => {
  try {
    // 如果已有缓存且地图已加载，直接返回缓存
    if (userStatusCache && isMapLoaded.value) {
      console.log('🎯 使用缓存的用户状态');
      return userStatusCache;
    }
    
    console.log('📡 获取用户状态...');
    const res = await findUserByToken();
    if (res.code === 200) {
      const { lineTypes, showStereoPerceptionDomain } = parseSimulationLineAndStereo(res.data);
      //获取到用户中选择显示的线
      store.commit('SET_lineTypesShowList', lineTypes);
      store.commit('SET_showStereoPerceptionDomain', showStereoPerceptionDomain);
      store.commit('SET_showMJBIcon', res.data.showMilitaryStandard);
      store.commit('SET_showColorCamp', res.data.enableColor);
      
      // 缓存用户配置
      userStatusCache = {
        mapLayer: res.data.mapLayer || 'dark', // 默认黑色图层
        ...res.data
      };
      
      console.log('✅ 用户状态获取成功，图层:', userStatusCache.mapLayer);
      return userStatusCache;
    }
    
    // 默认配置
    userStatusCache = { mapLayer: 'dark' };
    return userStatusCache;
  } catch (error) {
    console.error('获取用户状态失败:', error);
    userStatusCache = { mapLayer: 'dark' };
    return userStatusCache;
  }
}

let CampList = new Map()
const tacviewScenarioSnapshot = ref([]);

const toFiniteNumber = (value, fallback = null) => {
  const n = Number(value);
  return Number.isFinite(n) ? n : fallback;
};

const getCampMetaForTacview = (instance) => {
  const camp = instance?.agentCamp ? CampList.get(instance.agentCamp) : null;
  return {
    campName: camp?.campName || camp?.name || instance?.agentCampName || instance?.campName || instance?.agentCamp || '',
    campColor: camp?.campColor || camp?.color || instance?.campColor || ''
  };
};

const getInstanceWaypointForTacview = (instance, fallbackPosition = null) => {
  const waypoints = Array.isArray(instance?.waypoints) ? instance.waypoints : [];
  const activeIndex = Number.isInteger(Number(instance?.waypointsIndexActive))
    ? Number(instance.waypointsIndexActive)
    : 0;
  const candidates = [
    waypoints[activeIndex],
    waypoints[0],
    instance
  ];

  for (const candidate of candidates) {
    const wps = Array.isArray(candidate?.wps) ? candidate.wps : [];
    const core = Array.isArray(wps[0]?.wpsCore) ? wps[0].wpsCore : null;
    if (core && core.length >= 2) {
      const lon = toFiniteNumber(core[0]);
      const lat = toFiniteNumber(core[1]);
      const alt = toFiniteNumber(core[2], 0);
      if (lon !== null && lat !== null) return { lon, lat, alt };
    }

    const lon = toFiniteNumber(candidate?.longitude ?? candidate?.lon ?? candidate?.lng);
    const lat = toFiniteNumber(candidate?.latitude ?? candidate?.lat);
    const alt = toFiniteNumber(candidate?.altitude ?? candidate?.alt ?? candidate?.height, 0);
    if (lon !== null && lat !== null) return { lon, lat, alt };
  }

  return fallbackPosition;
};

const getModelNameForTacview = (instance) => (
  instance?.model?.modelName ||
  instance?.model?.name ||
  instance?.model?.modelKey ||
  instance?.agentName ||
  instance?.instanceName ||
  ''
);

const appendTacviewSnapshotInstance = (objects, instance, parentPosition = null, parentId = '') => {
  if (!instance || typeof instance !== 'object') return;

  const position = getInstanceWaypointForTacview(instance, parentPosition);
  const id = String(instance.agentId || instance.agentInstId || instance.agentKey || instance.id || '').trim();
  const { campName, campColor } = getCampMetaForTacview(instance);
  const modelName = getModelNameForTacview(instance);

  if (id) {
    objects.push({
      id,
      agentId: id,
      sourceId: id,
      agentName: instance.agentName || instance.agentNameI18n || modelName || id,
      instanceName: instance.instanceName || '',
      modelName,
      modelUrlSlim: instance.modelUrlSlim || '',
      agentType: instance.agentType || '',
      agentCamp: instance.agentCamp || '',
      campName,
      campColor,
      lon: position?.lon,
      lat: position?.lat,
      alt: position?.alt ?? 0,
      attachedTo: position === parentPosition ? parentId : '',
      isStatic: true
    });
  }

  const children = Array.isArray(instance.subAgentInstances) ? instance.subAgentInstances : [];
  for (const child of children) {
    appendTacviewSnapshotInstance(objects, child, position, id);
  }
};

const updateTacviewScenarioSnapshot = (instances) => {
  const objects = [];
  for (const instance of Array.isArray(instances) ? instances : []) {
    appendTacviewSnapshotInstance(objects, instance);
  }
  tacviewScenarioSnapshot.value = objects;
  console.info('[Tacview] scenario snapshot prepared', {
    simulationSig: route.query?.simulationSig || '',
    objects: objects.length
  });
};

const getCampList = async () =>{
  await getAllCamp().then(res =>{
    if (res.code === 200) {
      res.data.map(item=>{
        if( !(item === null)) {
          CampList.set(item.campSig,item)
        }
      })
      campListLoaded.value = true; // 标记CampList加载完成
    } else {
      message.error(res.message);
    }
  }).catch(err => {
    console.error('获取阵营列表出错：', err);
  })
}

// 完整刷新想定数据的函数
const refreshCompleteScenarioData = async () => {
  try {
    console.log('🔄 开始完整刷新想定数据...');
    
    // 1. 先清除当前地图中的所有实例和数据
    console.log('📝 清除当前地图内容...');
    await clearCesiumEntities({ force: true, reason: 'refresh_complete_scenario_data' });
    
    // 2. 重新获取阵营列表（确保阵营数据是最新的）
    console.log('👥 重新获取阵营列表...');
    campListLoaded.value = false; // 重置加载状态
    await getCampList();
    
    // 3. 重新加载想定数据
    console.log('🎯 重新加载想定数据...');
    scenarioFormLoaded.value = false; // 重置加载状态
    await hanldeGetSimulationById();
    
    console.log('✅ 想定数据刷新完成');
    message.success('想定数据已刷新');
    
  } catch (refreshError) {
    console.error('❌ 刷新想定数据失败:', refreshError);
    message.error('刷新想定数据失败，请重试');
  }
};

let scenarioForm = ref({})
let isRunning = ref('Unstart');
// 添加标志变量跟踪scenarioForm加载状态
const scenarioFormLoaded = ref(false);

const clearLoadedWeatherModels = () => {
  const viewer = window.$viewer;
  if (!viewer || !viewer.entities) return;
  for (const id of loadedWeatherEntityIds.value) {
    try {
      if (typeof viewer.entities.removeById === 'function') {
        viewer.entities.removeById(id);
      } else {
        const e = viewer.entities.getById?.(id);
        if (e) viewer.entities.remove(e);
      }
    } catch (e) {
      console.warn('清理气象模型实体失败:', id, e);
    }
  }
  loadedWeatherEntityIds.value = [];
};

const loadWeatherModelsToMap = async (weatherModels) => {
  const viewer = window.$viewer;
  if (!viewer || typeof Cesium === 'undefined') return;

  clearLoadedWeatherModels();
  if (!Array.isArray(weatherModels) || weatherModels.length === 0) return;

  weatherModels.forEach((m, index) => {
    const type = m?.weatherModelType || m?.type || 'unknown';
    const sig = m?.weatherModelSig ?? '';
    const id = `weather-model-${type}-${sig || index}-${index}`;
    const res = addWeatherModelToViewer(viewer, m, { id, index });
    if (!res?.polygonEntity) return;

    m.__entityId = res.polygonEntity.id;
    m.__effectEntityIds = Array.isArray(res.effects) ? res.effects.map((e) => e.id).filter(Boolean) : [];
    m.__parsed = res.parsed || {};

    loadedWeatherEntityIds.value.push(res.polygonEntity.id);
    if (Array.isArray(m.__effectEntityIds) && m.__effectEntityIds.length > 0) {
      loadedWeatherEntityIds.value.push(...m.__effectEntityIds);
    }
  });
};

const clearElevationEntities = (entityIdsRef) => {
  const viewer = window.$viewer;
  if (!viewer?.entities) return;
  entityIdsRef.value.forEach(id => {
    try {
      viewer.entities.removeById(id);
    } catch (error) {
      console.warn('清理高程区域实体失败:', id, error);
    }
  });
  entityIdsRef.value = [];
};

const addElevationRegionsToMap = (assets, options = {}) => {
  const viewer = window.$viewer;
  if (!viewer || typeof Cesium === 'undefined') return [];
  const preview = !!options.preview;
  const entityIds = [];
  (Array.isArray(assets) ? assets : []).forEach((record, index) => {
    const asset = unwrapElevationAsset(record);
    const bounds = getElevationAssetBounds(asset);
    if (!bounds) return;
    const elevationSig = getElevationAssetSig(asset) || index;
    const id = `${preview ? 'elevation-preview' : 'elevation-asset'}-${elevationSig}-${index}`;
    viewer.entities.removeById(id);
    const entity = viewer.entities.add({
      id,
      name: asset.assetName || asset.fileName || '高程覆盖区域',
      properties: { elevationSig },
      rectangle: {
        coordinates: Cesium.Rectangle.fromDegrees(
          bounds.minLongitude,
          bounds.minLatitude,
          bounds.maxLongitude,
          bounds.maxLatitude
        ),
        material: (preview ? Cesium.Color.CYAN : Cesium.Color.ORANGE).withAlpha(preview ? 0.3 : 0.22),
        outline: true,
        outlineColor: preview ? Cesium.Color.CYAN : Cesium.Color.YELLOW,
        outlineWidth: preview ? 4 : 3,
        height: preview ? 20 : 5
      }
    });
    if (entity?.id) entityIds.push(String(entity.id));
  });
  viewer.scene?.requestRender();
  return entityIds;
};

const loadElevationAssetsToMap = (assets) => {
  clearElevationEntities(loadedElevationEntityIds);
  loadedElevationEntityIds.value = addElevationRegionsToMap(assets);
};

const handleElevationPreviewChange = (assets) => {
  clearElevationEntities(previewElevationEntityIds);
  previewElevationEntityIds.value = addElevationRegionsToMap(assets, { preview: true });
  const firstBounds = getElevationAssetBounds(assets?.[0]);
  if (firstBounds && window.$viewer && typeof Cesium !== 'undefined') {
    window.$viewer.camera.flyTo({
      destination: Cesium.Rectangle.fromDegrees(
        firstBounds.minLongitude,
        firstBounds.minLatitude,
        firstBounds.maxLongitude,
        firstBounds.maxLatitude
      ),
      duration: 0.8
    });
  }
};

const resolveElevationAssetDetails = async (records) => Promise.all((Array.isArray(records) ? records : []).map(async record => {
  const asset = unwrapElevationAsset(record);
  const elevationSig = getElevationAssetSig(asset);
  if (!elevationSig || getElevationAssetBounds(asset)) return asset;
  try {
    const res = await getElevationAssetById({ elevationSig });
    if (!isSuccessfulResponse(res)) return asset;
    return unwrapElevationAsset({ ...asset, ...(unwrapResponseData(res) || {}) });
  } catch (error) {
    console.warn('获取想定高程资产详情失败:', elevationSig, error);
    return asset;
  }
}));

const refreshScenarioElevationAssets = async () => {
  const simulationSig = route.query.simulationSig;
  if (!simulationSig) {
    scenarioForm.value.elevationAssets = [];
    loadElevationAssetsToMap([]);
    return [];
  }
  try {
    const res = await getAllSimulationElevationAsset({ simulationSig });
    if (!isSuccessfulResponse(res)) throw new Error(res?.message || '查询想定高程数据失败');
    const records = extractElevationPage(res).content;
    const assets = await resolveElevationAssetDetails(records);
    scenarioForm.value.elevationAssets = assets;
    loadElevationAssetsToMap(assets);
    return assets;
  } catch (error) {
    console.error('查询想定高程数据失败:', error);
    scenarioForm.value.elevationAssets = [];
    loadElevationAssetsToMap([]);
    return [];
  }
};

const handleElevationAssetsChanged = async () => {
  clearElevationEntities(previewElevationEntityIds);
  await refreshScenarioElevationAssets();
};

const normalizeBuildSig = (build, index = 0) => {
  const raw = build?.buildAgentKey || build?.buildSig || build?.id || build?.key || `build_${index}`;
  return String(raw || `build_${index}`).trim();
};

const buildColorStops = [
  { t: 0, color: Cesium.Color.fromCssColorString('#f5d08a') },
  { t: 0.35, color: Cesium.Color.fromCssColorString('#f2a65a') },
  { t: 0.7, color: Cesium.Color.fromCssColorString('#e86a63') },
  { t: 1, color: Cesium.Color.fromCssColorString('#b84a9f') }
];

const normalizeBuildFeaturesHeight = (features = [], defaultHeight = 3) => {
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

const parseBuildFeatureHeight = (props = {}) => {
  const rawHeight = Number(props.height);
  if (Number.isFinite(rawHeight) && rawHeight > 0) return rawHeight;

  const floors = Number(props.num_floors ?? props.numFloors);
  if (Number.isFinite(floors) && floors > 0) return floors * 3;

  return 0;
};

const getBuildHeightColor = (height, minHeight, maxHeight) => {
  if (!Number.isFinite(height) || height <= 0) {
    return Cesium.Color.fromCssColorString('#efe8d8').withAlpha(0.95);
  }

  if (!Number.isFinite(minHeight) || !Number.isFinite(maxHeight) || maxHeight <= minHeight) {
    return buildColorStops[1].color.withAlpha(0.95);
  }

  const t = Math.min(1, Math.max(0, (height - minHeight) / (maxHeight - minHeight)));
  for (let i = 0; i < buildColorStops.length - 1; i++) {
    const start = buildColorStops[i];
    const end = buildColorStops[i + 1];
    if (t >= start.t && t <= end.t) {
      const localT = (t - start.t) / (end.t - start.t);
      return Cesium.Color.lerp(start.color, end.color, localT, new Cesium.Color()).withAlpha(0.95);
    }
  }
  return buildColorStops[buildColorStops.length - 1].color.withAlpha(0.95);
};

const getCoordinatesDepth = (coords) => {
  let depth = 0;
  let current = coords;
  while (Array.isArray(current)) {
    depth++;
    current = current[0];
  }
  return depth;
};

const normalizeBuildGeometryForRender = (geometry) => {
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

const clearLoadedSimulationBuildings = () => {
  const viewer = window.$viewer;

  if (viewer && viewer.entities) {
    loadedBuildingEntityIds.value.forEach((id) => {
      try {
        viewer.entities.removeById(id);
      } catch (e) {
        console.warn('清理建筑实体失败:', id, e);
      }
    });
  }
  loadedBuildingEntityIds.value = [];

  const primitiveModel = store.getters.getPrimitiveModel;
  const pointPrimitives = store.getters.getPointPrimitiveColl;
  loadedBuildingPrimitiveIds.value.forEach((id) => {
    try {
      const primitive = primitiveModel?.get?.(id);
      if (primitive && pointPrimitives?.contains?.(primitive)) {
        pointPrimitives.remove(primitive);
      }
      store.commit('REMOVE_PrimitiveModel', id);
    } catch (e) {
      console.warn('清理建筑POI点失败:', id, e);
    }
  });
  loadedBuildingPrimitiveIds.value = [];
  clearActiveAircraftAlert();
  clearBuildingAlertTimer();
  currentAlertBuildingEntityIds.clear();
  currentAlertAircraftId = null;
  buildingAlertMetaByEntityId.clear();
  buildingEntityIdsByGridKey.clear();
  buildingEntityStylesById.clear();
  buildingInfoBySig.clear();
  lastAgentAlertAt.clear();
};

const clearBuildingAlertTimer = () => {
  if (buildingAlertResetTimer) {
    clearInterval(buildingAlertResetTimer);
    buildingAlertResetTimer = null;
  }
};

const registerLoadedBuildingEntity = (buildSig, buildName, entity, anchorPosition) => {
  if (!buildSig || !entity || !entity.id || !anchorPosition) return;

  const entityId = String(entity.id);
  const cartographic = Cesium.Cartographic.fromCartesian(anchorPosition);
  if (!cartographic) return;
  const gridKey = getBuildingGridKey(cartographic.longitude, cartographic.latitude);
  buildingAlertMetaByEntityId.set(entityId, {
    buildSig,
    buildName,
    anchorPosition: Cesium.Cartesian3.clone(anchorPosition),
    longitude: cartographic?.longitude ?? null,
    latitude: cartographic?.latitude ?? null,
    gridKey
  });

  const entityIds = buildingEntityIdsByGridKey.get(gridKey) || [];
  entityIds.push(entityId);
  buildingEntityIdsByGridKey.set(gridKey, entityIds);

  if (entity.polygon && !buildingEntityStylesById.has(entityId)) {
    buildingEntityStylesById.set(entityId, {
      kind: 'polygon',
      material: entity.polygon.material
    });
  } else if (entity.point && !buildingEntityStylesById.has(entityId)) {
    buildingEntityStylesById.set(entityId, {
      kind: 'point',
      color: entity.point.color
    });
  }
};

const restoreBuildingHighlight = (entityId) => {
  if (!entityId || !window.$viewer?.entities) return;

  const entity = window.$viewer.entities.getById(entityId);
  const originalStyle = buildingEntityStylesById.get(entityId);
  if (!entity || !originalStyle) return;

  if (originalStyle.kind === 'polygon' && entity.polygon) {
    entity.polygon.material = originalStyle.material;
  } else if (originalStyle.kind === 'point' && entity.point) {
    entity.point.color = originalStyle.color;
  }
};

const clearActiveBuildingAlert = () => {
  currentAlertBuildingEntityIds.forEach((entityId) => {
    restoreBuildingHighlight(entityId);
  });
  currentAlertBuildingEntityIds.clear();
  clearBuildingAlertTimer();
  clearActiveAircraftAlert();
};

const syncHighlightedBuildings = (entityIds) => {
  const nextEntityIds = Array.isArray(entityIds)
    ? entityIds.filter(Boolean)
    : [];

  const nextEntityIdSet = new Set(nextEntityIds);
  currentAlertBuildingEntityIds.forEach((entityId) => {
    if (!nextEntityIdSet.has(entityId)) {
      restoreBuildingHighlight(entityId);
    }
  });

  nextEntityIds.forEach((entityId) => {
    const entity = window.$viewer?.entities?.getById(entityId);
    if (!entity) return;

    if (entity.polygon) {
      entity.polygon.material = Cesium.Color.RED.withAlpha(0.92);
    } else if (entity.point) {
      entity.point.color = Cesium.Color.RED.withAlpha(0.95);
    }
  });

  currentAlertBuildingEntityIds.clear();
  nextEntityIds.forEach((entityId) => currentAlertBuildingEntityIds.add(entityId));
};

const monitorActiveBuildingAlerts = () => {
  if (currentAlertBuildingEntityIds.size === 0 || !currentAlertAircraftId) {
    clearActiveBuildingAlert();
    return;
  }

  const agentPosition = getAlertAgentPosition(currentAlertAircraftId);
  if (!agentPosition) {
    clearActiveBuildingAlert();
    return;
  }

  const agentCartographic = Cesium.Cartographic.fromCartesian(agentPosition);
  if (!agentCartographic) {
    clearActiveBuildingAlert();
    return;
  }

  const remainedEntityIds = [];
  currentAlertBuildingEntityIds.forEach((entityId) => {
    const meta = buildingAlertMetaByEntityId.get(entityId);
    const distanceMeters = getApproxDistanceMeters(agentCartographic, meta);
    if (distanceMeters <= BUILDING_ALERT_CLEAR_DISTANCE_METERS) {
      remainedEntityIds.push(entityId);
    }
  });

  if (remainedEntityIds.length === 0) {
    clearActiveBuildingAlert();
    return;
  }

  if (remainedEntityIds.length !== currentAlertBuildingEntityIds.size) {
    syncHighlightedBuildings(remainedEntityIds);
  }
};

const highlightBuildingsForAlert = (entityIds) => {
  const nextEntityIds = Array.isArray(entityIds)
    ? entityIds.filter(Boolean)
    : [];
  if (nextEntityIds.length === 0 || !window.$viewer?.entities) return;
  syncHighlightedBuildings(nextEntityIds);
  clearBuildingAlertTimer();
  buildingAlertResetTimer = setInterval(monitorActiveBuildingAlerts, BUILDING_ALERT_MONITOR_MS);
};

const clearAircraftAlertTimer = () => {
  if (aircraftAlertResetTimer) {
    clearTimeout(aircraftAlertResetTimer);
    aircraftAlertResetTimer = null;
  }
};

const restoreAircraftAlert = (agentId) => {
  if (!agentId) return;

  if (currentSelectedAgentId === agentId) {
    highlightInstanceLine(agentId);
    highlightInstancePoi(agentId);
    return;
  }

  restoreInstanceLineColor(agentId);
  restoreInstancePoiColor(agentId);
};

const clearActiveAircraftAlert = () => {
  if (currentAlertAircraftId) {
    restoreAircraftAlert(currentAlertAircraftId);
    currentAlertAircraftId = null;
  }
  clearAircraftAlertTimer();
};

const highlightAircraftForAlert = (agentId) => {
  if (!agentId) return;

  if (currentAlertAircraftId && currentAlertAircraftId !== agentId) {
    restoreAircraftAlert(currentAlertAircraftId);
  }

  highlightInstanceLine(agentId);
  highlightInstancePoi(agentId);
  currentAlertAircraftId = agentId;

  clearAircraftAlertTimer();
  if (currentSelectedAgentId === agentId) {
    return;
  }

  aircraftAlertResetTimer = setTimeout(() => {
    if (currentSelectedAgentId !== agentId) {
      restoreAircraftAlert(agentId);
    }
    if (currentAlertAircraftId === agentId) {
      currentAlertAircraftId = null;
    }
    aircraftAlertResetTimer = null;
  }, AIRCRAFT_ALERT_HIGHLIGHT_MS);
};

const getTerminalElementMap = (elements) => {
  const map = Object.create(null);
  if (!Array.isArray(elements)) return map;
  elements.forEach((element) => {
    if (!element || !element.dataname) return;
    map[element.dataname] = element.datacontent ?? '';
  });
  return map;
};

const buildTerminalAlertMessageKey = (rawMessage, elementMap) => {
  const messagecode = rawMessage?.messagecode ?? '';
  const agentId = String(elementMap.agentid || '').trim();
  const scriptId = String(elementMap.scriptid || '').trim();
  const scriptName = String(elementMap.scriptname || '').trim();
  const content = String(elementMap.content || '').trim();
  const status = String(elementMap.status || '').trim();
  const type = String(elementMap.type || '').trim();
  return [messagecode, agentId, scriptId, scriptName, status, type, content].join('|');
};

const markTerminalAlertProcessed = (messageKey) => {
  if (!messageKey || processedTerminalAlertKeySet.has(messageKey)) return;

  processedTerminalAlertKeySet.add(messageKey);
  processedTerminalAlertKeys.push(messageKey);
  if (processedTerminalAlertKeys.length > MAX_PROCESSED_TERMINAL_ALERTS) {
    const expiredKey = processedTerminalAlertKeys.shift();
    if (expiredKey) {
      processedTerminalAlertKeySet.delete(expiredKey);
    }
  }
};

const resetProcessedTerminalAlerts = () => {
  processedTerminalAlertKeys.length = 0;
  processedTerminalAlertKeySet.clear();
  lastAgentAlertAt.clear();
};

const getBuildingGridBucket = (value) => {
  if (!Number.isFinite(value)) return 0;
  return Math.floor(value / BUILDING_GRID_CELL_SIZE_RAD);
};

const getBuildingGridKey = (longitude, latitude) => {
  return `${getBuildingGridBucket(longitude)}:${getBuildingGridBucket(latitude)}`;
};

const getBuildingCandidatesFromGrid = (longitude, latitude) => {
  const lonBucket = getBuildingGridBucket(longitude);
  const latBucket = getBuildingGridBucket(latitude);
  const candidateIds = new Set();

  for (let lonOffset = -BUILDING_GRID_MAX_SEARCH_RINGS; lonOffset <= BUILDING_GRID_MAX_SEARCH_RINGS; lonOffset++) {
    for (let latOffset = -BUILDING_GRID_MAX_SEARCH_RINGS; latOffset <= BUILDING_GRID_MAX_SEARCH_RINGS; latOffset++) {
        const gridKey = `${lonBucket + lonOffset}:${latBucket + latOffset}`;
        const entityIds = buildingEntityIdsByGridKey.get(gridKey);
        if (!Array.isArray(entityIds) || entityIds.length === 0) continue;
        entityIds.forEach((entityId) => candidateIds.add(entityId));
    }
  }

  return candidateIds.size > 0
    ? Array.from(candidateIds)
    : Array.from(buildingAlertMetaByEntityId.keys());
};

const getNewTerminalAlertMessages = (source, chunk) => {
  const allMessages = Array.isArray(source) ? source : [];
  const incomingChunk = Array.isArray(chunk) ? chunk : [];

  if (allMessages.length === 0) {
    lastHandledTerminalSize = 0;
    resetProcessedTerminalAlerts();
    return [];
  }

  let nextMessages = incomingChunk;
  if (incomingChunk.length === allMessages.length) {
    if (allMessages.length <= lastHandledTerminalSize) {
      nextMessages = [];
    } else {
      nextMessages = allMessages.slice(lastHandledTerminalSize);
    }
  }

  lastHandledTerminalSize = allMessages.length;
  return nextMessages;
};

const getAlertAgentPosition = (agentId) => {
  if (!agentId || typeof Cesium === 'undefined') return null;

  const latestPositions = Array.isArray(store.getters.getAllAgentPosition)
    ? store.getters.getAllAgentPosition
    : [];
  for (let i = latestPositions.length - 1; i >= 0; i--) {
    const item = latestPositions[i];
    if (!item) continue;
    const currentAgentId = String(item.agentId || item.uildsrc || '').trim();
    if (currentAgentId !== String(agentId)) continue;

    const longitude = Number(item.PARAM_longitude);
    const latitude = Number(item.PARAM_latitude);
    const altitudeRaw = item.PARAM_altitude ?? item.PARAM_height ?? item.PARAM_amsl ?? 0;
    const altitude = Number(altitudeRaw);
    if (Number.isFinite(longitude) && Number.isFinite(latitude)) {
      return Cesium.Cartesian3.fromDegrees(longitude, latitude, Number.isFinite(altitude) ? altitude : 0);
    }
  }

  const primitiveModel = store.getters.getPrimitiveModel;
  const modelPrimitive = primitiveModel?.get?.(agentId);
  if (modelPrimitive?.modelMatrix && Cesium.Matrix4) {
    return Cesium.Matrix4.getTranslation(modelPrimitive.modelMatrix, new Cesium.Cartesian3());
  }

  const poiPrimitive = primitiveModel?.get?.(agentId + 'poiPoint');
  if (poiPrimitive?.position) {
    return poiPrimitive.position;
  }

  const poiEntity = window.$viewer?.entities?.getById?.(agentId + 'poiPointEntity');
  if (poiEntity?.position) {
    return typeof poiEntity.position.getValue === 'function'
      ? poiEntity.position.getValue(Cesium.JulianDate.now())
      : poiEntity.position;
  }

  return null;
};

const getApproxDistanceScore = (agentCartographic, buildingMeta) => {
  if (!agentCartographic || !buildingMeta) return Number.POSITIVE_INFINITY;
  if (!Number.isFinite(buildingMeta.longitude) || !Number.isFinite(buildingMeta.latitude)) {
    return Number.POSITIVE_INFINITY;
  }

  const avgLat = (agentCartographic.latitude + buildingMeta.latitude) / 2;
  const lonScale = Math.cos(avgLat);
  const dLon = (agentCartographic.longitude - buildingMeta.longitude) * lonScale;
  const dLat = agentCartographic.latitude - buildingMeta.latitude;
  return dLon * dLon + dLat * dLat;
};

const getApproxDistanceMeters = (agentCartographic, buildingMeta) => {
  const score = getApproxDistanceScore(agentCartographic, buildingMeta);
  if (!Number.isFinite(score)) return Number.POSITIVE_INFINITY;
  return Math.sqrt(score) * 6378137;
};

const findAlertBuildingEntityIds = (agentPosition) => {
  const agentCartographic = Cesium.Cartographic.fromCartesian(agentPosition);
  if (!agentCartographic) return [];

  const candidateIds = getBuildingCandidatesFromGrid(agentCartographic.longitude, agentCartographic.latitude);
  const nearbyBuildings = [];
  let nearestEntityId = '';
  let nearestDistance = Number.POSITIVE_INFINITY;

  candidateIds.forEach((entityId) => {
    const meta = buildingAlertMetaByEntityId.get(entityId);
    const distanceMeters = getApproxDistanceMeters(agentCartographic, meta);
    if (!Number.isFinite(distanceMeters)) return;

    if (distanceMeters < nearestDistance) {
      nearestDistance = distanceMeters;
      nearestEntityId = entityId;
    }

    if (distanceMeters <= BUILDING_ALERT_DISTANCE_METERS) {
      nearbyBuildings.push({ entityId, distanceMeters });
    }
  });

  if (nearbyBuildings.length > 0) {
    nearbyBuildings.sort((a, b) => a.distanceMeters - b.distanceMeters);
    return nearbyBuildings
      .slice(0, BUILDING_ALERT_MAX_COUNT)
      .map((item) => item.entityId);
  }

  return nearestEntityId ? [nearestEntityId] : [];
};

const shouldThrottleAgentAlert = (agentId) => {
  if (!agentId) return true;

  const now = Date.now();
  const lastAt = lastAgentAlertAt.get(agentId) || 0;
  if (now - lastAt < ALERT_AGENT_COOLDOWN_MS) {
    return true;
  }

  lastAgentAlertAt.set(agentId, now);
  return false;
};

const handleBuildingProximityAlertMessage = (rawMessage) => {
  if (!rawMessage || !Array.isArray(rawMessage.elements)) return;

  const elementMap = getTerminalElementMap(rawMessage.elements);
  const scriptName = String(elementMap.scriptname || '').trim();
  if (scriptName !== TEST_PRINT_SCRIPT_NAME) return;

  const messageKey = buildTerminalAlertMessageKey(rawMessage, elementMap);
  if (processedTerminalAlertKeySet.has(messageKey)) return;

  const agentId = String(elementMap.agentid || '').trim();
  if (!agentId) return;
  if (shouldThrottleAgentAlert(agentId)) return;

  const agentPosition = getAlertAgentPosition(agentId);
  if (!agentPosition) return;

  const alertBuildingEntityIds = findAlertBuildingEntityIds(agentPosition);
  if (alertBuildingEntityIds.length === 0) return;

  highlightAircraftForAlert(agentId);
  highlightBuildingsForAlert(alertBuildingEntityIds);
  markTerminalAlertProcessed(messageKey);
};

const handleTerminalAlertChunk = (source, chunk) => {
  const nextMessages = getNewTerminalAlertMessages(source, chunk);
  if (nextMessages.length === 0) return;

  const latestMessageByAgent = new Map();
  nextMessages.forEach((rawMessage) => {
    if (!rawMessage || !Array.isArray(rawMessage.elements)) return;
    const elementMap = getTerminalElementMap(rawMessage.elements);
    const scriptName = String(elementMap.scriptname || '').trim();
    if (scriptName !== TEST_PRINT_SCRIPT_NAME) return;

    const agentId = String(elementMap.agentid || '').trim();
    if (!agentId) return;

    latestMessageByAgent.set(agentId, rawMessage);
  });

  latestMessageByAgent.forEach((rawMessage) => {
    handleBuildingProximityAlertMessage(rawMessage);
  });
};
const extractBuildFeatures = (build) => {
  const features = [];
  if (Array.isArray(build?.features)) {
    build.features.forEach((feature) => {
      if (feature?.geometry && Array.isArray(feature.geometry.coordinates)) {
        features.push(feature);
      }
    });
  }
  if (Array.isArray(build?.poiGeoJSON?.features)) {
    build.poiGeoJSON.features.forEach((feature) => {
      if (feature?.geometry && Array.isArray(feature.geometry.coordinates)) {
        features.push(feature);
      }
    });
  }
  if (features.length === 0) {
    if (build?.geometry && Array.isArray(build.geometry.coordinates)) {
      features.push({
        type: 'Feature',
        geometry: build.geometry,
        properties: build?.properties || {}
      });
    }
    if (build?.sourceGeometry && Array.isArray(build.sourceGeometry.coordinates)) {
      features.push({
        type: 'Feature',
        geometry: build.sourceGeometry,
        properties: build?.properties || {}
      });
    }
  }
  return features;
};

const loadSimulationBuildingsToMap = async (buildings) => {
  const viewer = window.$viewer;
  if (!viewer || typeof Cesium === 'undefined') return;

  clearLoadedSimulationBuildings();
  if (!Array.isArray(buildings) || buildings.length === 0) return;

  buildings.forEach((build, buildIndex) => {
    const buildSig = normalizeBuildSig(build, buildIndex);
    const buildName = build?.name || build?.properties?.name || '';
    buildingInfoBySig.set(buildSig, { buildName });
    const features = normalizeBuildFeaturesHeight(extractBuildFeatures(build));
    const featureHeights = features
      .map(feature => parseBuildFeatureHeight(feature?.properties || build?.properties || {}))
      .filter(h => Number.isFinite(h) && h > 0);
    const minHeight = featureHeights.length ? Math.min(...featureHeights) : 0;
    const maxHeight = featureHeights.length ? Math.max(...featureHeights) : 0;
    let anchorPosition = null;

    features.forEach((feature, featureIndex) => {
      const geometry = feature?.geometry;
      const featureProps = feature?.properties || build?.properties || {};
      const height = parseBuildFeatureHeight(featureProps);
      const color = getBuildHeightColor(height, minHeight, maxHeight);

      const normalized = normalizeBuildGeometryForRender(geometry);
      if (!normalized.type || !normalized.coordinates) return;

      if (normalized.type === 'Polygon') {
        const polygonCoords = normalized.coordinates;
        if (!polygonCoords || polygonCoords.length === 0) return;
        const exteriorRing = polygonCoords[0];
        if (!Array.isArray(exteriorRing) || exteriorRing.length < 3) return;
        const polygonAnchorPosition = Array.isArray(exteriorRing[0]) && exteriorRing[0].length >= 2
          ? Cesium.Cartesian3.fromDegrees(Number(exteriorRing[0][0]), Number(exteriorRing[0][1]), 0)
          : null;
        const positions = exteriorRing.map(coord => Cesium.Cartesian3.fromDegrees(Number(coord[0]), Number(coord[1])));
        const polygonId = `simulation-build-${buildSig}-polygon-${featureIndex}`;
        const polygonEntity = viewer.entities.add({
          id: polygonId,
          name: '建筑模型',
          properties: { buildSig, buildName },
          polygon: {
            hierarchy: positions,
            material: color,
            height: 0,
            extrudedHeight: height,
            outline: false
          }
        });
        if (polygonEntity?.id) {
          loadedBuildingEntityIds.value.push(String(polygonEntity.id));
          registerLoadedBuildingEntity(buildSig, buildName, polygonEntity, polygonAnchorPosition);
        }
        if (!anchorPosition && polygonAnchorPosition) {
          anchorPosition = Cesium.Cartesian3.clone(polygonAnchorPosition);
        }
      } else if (normalized.type === 'MultiPolygon') {
        normalized.coordinates.forEach((poly, polyIndex) => {
          if (!poly || poly.length === 0) return;
          const exteriorRing = poly[0];
          if (!Array.isArray(exteriorRing) || exteriorRing.length < 3) return;
          const polygonAnchorPosition = Array.isArray(exteriorRing[0]) && exteriorRing[0].length >= 2
            ? Cesium.Cartesian3.fromDegrees(Number(exteriorRing[0][0]), Number(exteriorRing[0][1]), 0)
            : null;
          const positions = exteriorRing.map(coord => Cesium.Cartesian3.fromDegrees(Number(coord[0]), Number(coord[1])));
          const polygonId = `simulation-build-${buildSig}-polygon-${featureIndex}-${polyIndex}`;
          const polygonEntity = viewer.entities.add({
            id: polygonId,
            name: '建筑模型',
            properties: { buildSig, buildName },
            polygon: {
              hierarchy: positions,
              material: color,
              height: 0,
              extrudedHeight: height,
              outline: false
            }
          });
          if (polygonEntity?.id) {
            loadedBuildingEntityIds.value.push(String(polygonEntity.id));
            registerLoadedBuildingEntity(buildSig, buildName, polygonEntity, polygonAnchorPosition);
          }
          if (!anchorPosition && polygonAnchorPosition) {
            anchorPosition = Cesium.Cartesian3.clone(polygonAnchorPosition);
          }
        });
      } else if (normalized.type === 'Point' && Array.isArray(normalized.coordinates) && normalized.coordinates.length >= 2) {
        const lon = Number(normalized.coordinates[0]);
        const lat = Number(normalized.coordinates[1]);
        const alt = Number(normalized.coordinates[2] || 0);
        if (!Number.isFinite(lon) || !Number.isFinite(lat)) return;
        const pointAnchorPosition = Cesium.Cartesian3.fromDegrees(lon, lat, Number.isFinite(alt) ? alt : 0);
        const pointId = `simulation-build-${buildSig}-point-${featureIndex}`;
        const pointEntity = viewer.entities.add({
          id: pointId,
          name: '建筑模型',
          position: pointAnchorPosition,
          point: {
            pixelSize: 8,
            color
          }
        });
        if (pointEntity?.id) {
          loadedBuildingEntityIds.value.push(String(pointEntity.id));
          registerLoadedBuildingEntity(buildSig, buildName, pointEntity, pointAnchorPosition);
        }
        if (!anchorPosition) {
          anchorPosition = Cesium.Cartesian3.clone(pointAnchorPosition);
        }
      }
    });

    if (anchorPosition) {
      const poiPointEntityId = `${buildSig}poiPointEntity`;
      const poiPointId = `${buildSig}poiPoint`;
      viewer.entities.add({
        id: poiPointEntityId,
        position: anchorPosition,
        point: { pixelSize: 0, show: false }
      });
      loadedBuildingEntityIds.value.push(poiPointEntityId);

      createPoint(anchorPosition, poiPointId, false);
      loadedBuildingPrimitiveIds.value.push(poiPointId);
    }
  });
};

//获取到想定的状态
const hanldeGetSimulationById = async (options = {}) => {
  const showFeedback = !!options?.showFeedback;
  if (showFeedback) {
    if (isScenarioLoading.value) return;
    isScenarioLoading.value = true;
    await waitForUiFeedback();
  }
  try {
    
    const res = await getSimulationById({
      key: route.query.simulationSig
    });
    
    if(res.code === 200 && res.data) {
      scenarioForm.value = res.data;
      // 确保evalSysPlanSigs是数组
      if (!Array.isArray(scenarioForm.value.evalSysPlanSigs)) {
        scenarioForm.value.evalSysPlanSigs = [];
      }
      if (!Array.isArray(scenarioForm.value.buildings)) {
        scenarioForm.value.buildings = [];
      }
      scenarioForm.value.elevationAssets = [];
      await refreshScenarioElevationAssets();
      
      isRunning.value = res.data.simulationStatus;
      
      if(['Running', 'Paused'].includes(isRunning.value)) {
        currentMode.value = 'run';
        initSSEConnection();
      }
      
      // 标记scenarioForm已加载完成
      scenarioFormLoaded.value = true;

      const loadScenarioLayers = async () => {
        const viewer = window.$viewer;
        if (!viewer || typeof Cesium === 'undefined') return;
        await loadWeatherModelsToMap(scenarioForm.value.weatherModel);
        await loadSimulationBuildingsToMap(scenarioForm.value.buildings);
        loadElevationAssetsToMap(scenarioForm.value.elevationAssets);
        await loadRunPattern(route.query.simulationSig);
      };
      
      // 确保Cesium完全初始化后再加载实例模型
      if (window.$viewer && loadOver.value) {
        
        // 等待一个更短的时间，确保Cesium集合准备就绪
        await new Promise(resolve => setTimeout(resolve, 500));
        
        // 确保所有必要的集合都已初始化
        const requiredCollections = [
          store.getters.getBillboardCollection,
          store.getters.getPointPrimitiveColl,
          store.getters.getLabelPrimitiveColl,
          store.getters.getLinePrimitiveColl
        ];
        
        const allCollectionsReady = requiredCollections.every(collection => 
          collection !== null && collection !== undefined
        );
        
        if (allCollectionsReady) {
          await loadScenarioLayers();
        } else {
          // 如果集合还没准备好，等待一段时间后重试
          setTimeout(async () => {
            if (window.$viewer && loadOver.value) {
              await loadScenarioLayers();
            }
          }, 1000);
        }
      } else {
        
        // 如果viewer还没准备好，等待它初始化完成
        const checkViewer = setInterval(async () => {
          if (window.$viewer && loadOver.value) {
            clearInterval(checkViewer);
            
            // 等待集合准备就绪
            await new Promise(resolve => setTimeout(resolve, 500));
            
            await loadScenarioLayers();
          }
        }, 100);
      }
    } else {
      scenarioFormLoaded.value = true;
    }
  } catch (err) {
    console.error('❌ 获取想定信息出错:', err);
    scenarioFormLoaded.value = true;
  } finally {
    if (showFeedback) {
      isScenarioLoading.value = false;
    }
  }
}

// 加载想定中运行的的运行样式
const loadRunPattern = async (scenario) => {
  try {
    
    // 确保Cesium和所有必要的集合都已初始化
    if (!window.$viewer || !loadOver.value) {
      await new Promise(resolve => setTimeout(resolve, 500));
      return loadRunPattern(scenario);
    }
    
    // 确保所有Cesium集合都已创建
    const requiredCollections = [
      store.getters.getBillboardCollection,
      store.getters.getPointPrimitiveColl,
      store.getters.getLabelPrimitiveColl,
      store.getters.getLinePrimitiveColl
    ];
    
    const allCollectionsReady = requiredCollections.every(collection => {
      const isReady = collection !== null && collection !== undefined;
      if (!isReady) {
        console.warn('⚠️ 集合未准备好:', collection);
      }
      return isReady;
    });
    
    if (!allCollectionsReady) {
      await new Promise(resolve => setTimeout(resolve, 500));
      return loadRunPattern(scenario);
    }
    
    // 获取用户检查的阵营签名。回放需要恢复完整想定，即使当前用户没有配置阵营，
    // 也应使用已加载的导调/Leader 阵营获取全部实例，不能在位置帧到达前提前退出。
    let userCheckCampSig = store.getters.getUserCheckCampSig;
    if ((!userCheckCampSig || !userCheckCampSig.campSig) && route.query.startType === 'review') {
      const availableCamps = Array.from(CampList.values()).filter(camp => camp?.campSig);
      const reviewCamp = availableCamps.find(camp => camp.isLeader) || availableCamps[0];
      if (reviewCamp) {
        userCheckCampSig = reviewCamp;
        store.commit('SET_userCheckCamp', reviewCamp);
        console.info('回放用户未配置阵营，使用想定全局阵营加载实例:', reviewCamp.campSig);
      }
    }
    if (!userCheckCampSig || !userCheckCampSig.campSig) {
      message.error('用户阵营信息未设置，无法加载实例');
      return;
    }
    
    const instanceList = await getInstanceBySId({ 
      campSig: userCheckCampSig.campSig, 
      key: scenario 
    });
    
    if (!instanceList || !instanceList.data || instanceList.data.length === 0) {
      message.info('当前想定中没有可显示的实例');
      return;
    }
    
    
    const visibleInstances = instanceList.data.filter(element => (
      userCheckCampSig.isLeader || element.iffcode === userCheckCampSig.iffCode
    ));
    updateTacviewScenarioSnapshot(visibleInstances);

    // let loadedCount = 0;
    for (const element of visibleInstances) {
      try {
        // 加载父级实例
        if (userCheckCampSig.isLeader || element.iffcode === userCheckCampSig.iffCode) {
          if(element.agentType === "Instagent") {
            //加载装备实体
            // 加载模型及路径线
            await instagentInitLoad(element, 'parent', scenario, element.agentKey);
            // loadedCount++;
            
            // 加载获取到子级实体的数据，当运行时，根据dettch状态来判断是否创建子实例
            if(element.subAgentInstances && element.subAgentInstances.length > 0) {
              await loadInitChildinstance(element.subAgentInstances, scenario, element);
            }
          }else {
            const res = await getAgentByAgentId({ agentId: element.agentId });
            //加载场景实体
            initLoadSence(res.data, element.agentId);
          }
          
        }
      } catch (error) {
        console.error(`❌ 加载实例 ${element.agentId} 失败:`, error);
      }
    }
    
    // if (loadedCount > 0) {
    //   message.success(`实例加载成功！共加载 ${loadedCount} 个实例`);
    // } else {
    //   message.info('没有符合条件的实例可加载');
    // }
    
    // 想定加载完成后，等待所有实例与模型加载就绪后再复位
    console.log('🎯 想定加载完成，等待实例渲染就绪后复位');
    await waitForAllInstancesLoaded({ maxWaitMs: 10000 });
    await handleReset();
    
  } catch (error) {
    console.error('❌ 加载运行样式失败:', error);
    message.error('实例加载失败，请重试');
  }
};

//加载场景实体的函数
const initLoadSence = (data, agentId) => {
  // 兼容不规范的 GeoJSON，增加健壮性检查
  if (!data || !Array.isArray(data.pois) || data.pois.length === 0) {
    console.warn('initLoadSence: 未找到有效的pois数据', { agentId, data });
    return;
  }
  for (let poiIndex = 0; poiIndex < data.pois.length; poiIndex++) {
    const iterator = data.pois[poiIndex];
    const feature = iterator?.poiGeoJSON?.features[0];
    const geometry = feature?.geometry;
    const coordinates = geometry?.coordinates;

    if (!geometry || !coordinates) {
      const poiPoint = iterator?.poiPoint;
      let lon = null, lat = null, alt = 0;
      if (Array.isArray(poiPoint) && poiPoint.length >= 2) {
        const _lon = typeof poiPoint[0] === 'string' ? parseFloat(poiPoint[0]) : poiPoint[0];
        const _lat = typeof poiPoint[1] === 'string' ? parseFloat(poiPoint[1]) : poiPoint[1];
        const _altRaw = poiPoint.length >= 3 ? poiPoint[2] : 0;
        const _alt = typeof _altRaw === 'string' ? parseFloat(_altRaw) : (typeof _altRaw === 'number' ? _altRaw : 0);
        lon = Number.isFinite(_lon) ? _lon : null;
        lat = Number.isFinite(_lat) ? _lat : null;
        alt = Number.isFinite(_alt) ? _alt : 0;
      } else if (poiPoint && typeof poiPoint === 'object') {
        const _lon = poiPoint.longitude ?? poiPoint.lon ?? poiPoint.lng ?? null;
        const _lat = poiPoint.latitude ?? poiPoint.lat ?? null;
        const _altRaw = poiPoint.altitude ?? poiPoint.alt ?? 0;
        lon = typeof _lon === 'string' ? parseFloat(_lon) : _lon;
        lat = typeof _lat === 'string' ? parseFloat(_lat) : _lat;
        const _alt = typeof _altRaw === 'string' ? parseFloat(_altRaw) : (typeof _altRaw === 'number' ? _altRaw : 0);
        alt = Number.isFinite(_alt) ? _alt : 0;
      } else if (typeof poiPoint === 'string') {
        const parts = poiPoint.split(/[\s,]+/).map(p => parseFloat(p)).filter(n => Number.isFinite(n));
        if (parts.length >= 2) {
          lon = parts[0];
          lat = parts[1];
          alt = parts.length >= 3 ? parts[2] : 0;
        }
      }
      if (Number.isFinite(lon) && Number.isFinite(lat)) {
        const pos = Cesium.Cartesian3.fromDegrees(lon, lat, Number.isFinite(alt) ? alt : 0);
        createPoint(pos, agentId + 'poiPoint', true);
        // 添加一个隐形实体参与视角回退计算
        if (window.$viewer && window.$viewer.entities) {
          const id = agentId + 'poiPointEntity';
          const exists = window.$viewer.entities.getById?.(id);
          if (!exists) {
            window.$viewer.entities.add({ id, position: pos, point: { pixelSize: 0, show: false } });
          }
        }
        continue;
      }
      console.warn('initLoadSence: 缺少geometry/coordinates且无有效poiPoint，跳过该POI', iterator);
      continue;
    }

    let ring = null;
    switch (geometry.type) {
      case 'Polygon':
        ring = Array.isArray(coordinates[0]) ? coordinates[0] : null;
        break;
      case 'MultiPolygon':
        ring = Array.isArray(coordinates[0]?.[0]) ? coordinates[0][0] : null;
        break;
      case 'Point':
        ring = null; // 单点不绘制多边形
        break;
      default:
        ring = null;
        break;
    }

    const isValidRing = Array.isArray(ring) && Array.isArray(ring[0]) && ring[0].length >= 2;
    if (isValidRing) {
      // 支持坐标含高程：若存在第三维，则使用 fromDegreesArrayHeights
      const hasHeights = ring.some(coord => Array.isArray(coord) && coord.length >= 3 && Number.isFinite(typeof coord[2] === 'string' ? parseFloat(coord[2]) : coord[2]));
      const numericRing = ring.map(coord => {
        const lon = typeof coord[0] === 'string' ? parseFloat(coord[0]) : coord[0];
        const lat = typeof coord[1] === 'string' ? parseFloat(coord[1]) : coord[1];
        let alt = 0;
        if (hasHeights) {
          const rawAlt = coord[2];
          alt = typeof rawAlt === 'string' ? parseFloat(rawAlt) : (typeof rawAlt === 'number' ? rawAlt : 0);
        }
        return hasHeights ? [lon, lat, alt] : [lon, lat];
      });
      const flatCoords = hasHeights
        ? numericRing.flatMap(c => [c[0], c[1], c[2]])
        : numericRing.flatMap(c => [c[0], c[1]]);
      const outerPositions = hasHeights
        ? Cesium.Cartesian3.fromDegreesArrayHeights(flatCoords)
        : Cesium.Cartesian3.fromDegreesArray(flatCoords);

      // 获取或创建多边形 Primitive（修正键名的一致性）
      const getModel = store.getters.getPrimitiveModel;
      const polygonPrimitiveId = agentId + 'polygonPrimitive' + poiIndex;
      let polygonPrimitive = getModel.get(polygonPrimitiveId);
      if (!polygonPrimitive) {
        const polygonInstance = new Cesium.GeometryInstance({
          geometry: new Cesium.PolygonGeometry({
            polygonHierarchy: new Cesium.PolygonHierarchy(outerPositions),
            perPositionHeight: hasHeights
          }),
          id: polygonPrimitiveId
        });
        polygonPrimitive = new Cesium.Primitive({
          geometryInstances: polygonInstance,
          appearance: new Cesium.MaterialAppearance({
            material: Cesium.Material.fromType('Color', {
              color: Cesium.Color.RED.withAlpha(0.5)
            })
          })
        });
        // 确保Primitive拥有id，便于LeftPanel刷新后按ID删除
        polygonPrimitive.id = polygonPrimitiveId;
        // 存储进vuex中的primitive对象中
        store.commit('SET_PrimitiveModel', { key: polygonPrimitiveId, value: polygonPrimitive });
        window.$viewer.scene.primitives.add(polygonPrimitive);
      }
      // 绘制多边形各顶点（兼容高程）
      for (let index = 0; index < ring.length; index++) {
        const element = ring[index];
        if (Array.isArray(element) && element.length >= 2) {
          const lon = typeof element[0] === 'string' ? parseFloat(element[0]) : element[0];
          const lat = typeof element[1] === 'string' ? parseFloat(element[1]) : element[1];
          const rawAlt = element.length >= 3 ? element[2] : 0;
          const alt = typeof rawAlt === 'string' ? parseFloat(rawAlt) : (typeof rawAlt === 'number' ? rawAlt : 0);
          if (Number.isFinite(lon) && Number.isFinite(lat)) {
            const pos = Cesium.Cartesian3.fromDegrees(lon, lat, Number.isFinite(alt) ? alt : 0);
            createPoint(pos, agentId + 'polygonPoint' + poiIndex + '_' + index, true);
          } else {
            console.warn('initLoadSence: 顶点坐标无法解析为数字', element);
          }
        }
      }
      continue;
    }

    // 单点类型直接绘制点
    if (geometry.type === 'Point' && Array.isArray(coordinates) && coordinates.length >= 2) {
      const lon = typeof coordinates[0] === 'string' ? parseFloat(coordinates[0]) : coordinates[0];
      const lat = typeof coordinates[1] === 'string' ? parseFloat(coordinates[1]) : coordinates[1];
      const _altRaw = coordinates.length >= 3 ? coordinates[2] : 0;
      const alt = typeof _altRaw === 'string' ? parseFloat(_altRaw) : (typeof _altRaw === 'number' ? _altRaw : 0);
      if (Number.isFinite(lon) && Number.isFinite(lat)) {
        const pos = Cesium.Cartesian3.fromDegrees(lon, lat, Number.isFinite(alt) ? alt : 0);
        createPoint(pos, agentId + 'poiPoint' + poiIndex, true);
        if (window.$viewer && window.$viewer.entities) {
          const id = agentId + 'poiPointEntity' + poiIndex;
          const exists = window.$viewer.entities.getById?.(id);
          if (!exists) {
            window.$viewer.entities.add({ id, position: pos, point: { pixelSize: 0, show: false } });
          }
        }
      } else {
        console.warn('initLoadSence: Point坐标无法解析为数字', coordinates);
      }
    } else {
      console.warn('initLoadSence: 未支持的几何类型或坐标格式', geometry.type);
    }
  }
}

//递归加载子级实例
const loadInitChildinstance = async (childList, scenario) => {
  // 循环加载子级实例
  for (const iterator of childList) {
    await instagentInitLoad(iterator, 'child', scenario, iterator.agentKey);
  }
  // 递归加载子级实例
  await Promise.all(childList.map(async (iterator) => {
    if (iterator.subAgentInstances) {
      await loadInitChildinstance(iterator.subAgentInstances, scenario, iterator);
    }
  }));
};

// let previousSecondPart = null;
// let cachedPatternData = null;
let patternDataDetails = ref({});
//加载常规实体的函数
const instagentInitLoad = async (element, data, scenarioSig) => {
  try {
    
    let position;
    let positions = [];
    
    if (!element.waypoints || element.waypoints.length === 0) {
      return;
    }
  store.commit('SET_initInstance', { key: element.agentId, value: element })
  if (data === 'parent') {
    let lineTypeList = store.getters.getLineTypesShowList
    let isShow
    //如果找到为10的值则显示初始路径线
    let lineType = lineTypeList.find(item => item === '10');
    isShow = lineType ? true : false;
    if (element.waypoints.length === 0) {
      return
    }
    patternDataDetails.value = await getRunPatternBySId({ key: scenarioSig })
    //找到对应的agentId的数据
    let patternItem
    patternDataDetails.value.data.forEach(item => {
      for (const itemAgent of item.patternAgents) {
        if(itemAgent.agentId === element.agentId) {
          patternItem = itemAgent
          break;
        }
      }
    })
    if(!patternItem) {
      patternItem = element
    }
    if(!patternItem.waypoints[patternItem.waypointsIndexActive]) {
      return;
    }
    for (let index = 0; index < patternItem.waypoints[patternItem.waypointsIndexActive].wps.length; index++) {
      const wayEle = patternItem.waypoints[patternItem.waypointsIndexActive].wps[index];
      const pos = Cesium.Cartesian3.fromDegrees(wayEle.wpsCore[0], wayEle.wpsCore[1], wayEle.wpsCore[2]);
      createPoint(pos, patternItem.agentId + 'linePointEntity' + index, isShow);
      positions.push(pos);
    }
    createPrimitiveLine(element.agentId + 'lineEntity', positions, Cesium.Color.fromCssColorString('#0033A0'), isShow);
    position = positions[0];
    //获取到子实例数量，为agentData.subagents数组中的childVolume相加
    // let _childVolume = 0;
    // if (element.subAgentInstances) {
    //   _childVolume = element.subAgentInstances.length;
    // }
    let isShowIcon = false
    if(store.getters.getshowMJBIcon === '0') {
        isShowIcon = false
    }else{
        isShowIcon = true
    }
    let imgUrl
    if(element.model) {
      if(element.model.mapIconUrl) {
          imgUrl = element.model.mapIconUrl.url
      }
    }
    if(!imgUrl) {
      imgUrl = await getModelUrlForIconUrl(element.modelUrlSlim);
    }
    // 使用简易标牌创建功能 - 图标根据isShowIcon显示，文字默认隐藏
    const createSimpleLabelResult = createSimpleInstanceLabel(
      element,
      position,
      element.agentId + 'dialogPosition',
      imgUrl,
      isShowIcon, // 图标根据设置显示
      false // 文字标牌默认隐藏
    );
    
    if (createSimpleLabelResult) {
      // 存储标牌信息，用于后续控制显示
      store.commit('SET_labelDisplayMap', {
        key: element.agentId,
        value: {
          labelId: element.agentId + 'dialogPosition',
          isShowIcon: isShowIcon,
          textVisible: false // 文字是否显示
        }
      });
    } else {
      console.warn(`简易标牌创建失败: ${element.agentId}`);
    }
  } 
  // else {
  //   const firstPart = element.asmParentPath.split('/')[0];
  //   // 判断是否需要重新获取路径数据，如果secondPart与previousSecondPart相同时则证明是同一个父级所以不需要重新请求
  //   if (firstPart !== previousSecondPart) {
  //     previousSecondPart = firstPart;
  //     cachedPatternData = await getPatternByAgentId({
  //       agentId: firstPart,
  //       simulationId: scenarioSig
  //     });
  //   }
  //   const patternData = cachedPatternData;
  //   if (patternData.data.patternAgents) {
  //     const patternItem = patternData.data.patternAgents.find(item => item.agentId === firstPart);
  //     if(patternItem.waypoints.length === 0) {
  //       return
  //     }
  //     if (!patternItem || !patternItem.waypoints[0].wps[0]) {
  //       return;
  //     }
  //     let waypointParent = patternItem.waypoints[0].wps[0];
  //     position = Cesium.Cartesian3.fromDegrees(waypointParent.wpsCore[0], waypointParent.wpsCore[1], waypointParent.wpsCore[2]);
  //   }
  // }

  if (!position) {
    return;
  }
  // let modelList = store.getters.getPrimitiveModel
  // let entity = modelList.get(element.agentId)
  // if(entity) {
  //   return
  // }
  // 把模型添加到primitive的集合中
  let modelUrl = getModelUrlFormodelUrlSlim(element.modelUrlSlim); // 获取到的该实例的模型url
  if(!modelUrl) {
    if(element.model) {
      if(element.model.dimModelUrls && element.model.dimModelUrls.length > 0) {
        modelUrl = element.model.dimModelUrls[0].url
      }else {
        modelUrl = 'public/img/agent/arrow.glb'
      }
    }else {
      modelUrl = 'public/img/agent/arrow.glb'
    }
    
  }
  const DEFAULT_COLOR = '#ffffff';
  const modelColor = element.agentCamp 
    ? CampList.get(element.agentCamp) || { campColor: DEFAULT_COLOR }
    : { campColor: DEFAULT_COLOR };
  
  // 创建模型
  const _createdModel = await createAgent(element.agentId, modelUrl, position, modelColor);
    
  } catch (error) {
    console.error(`❌ 加载实体 ${element.agentId} 失败:`, error);
    throw error;
  }
}

// 从三维模型库中获取到JB
const getModelUrlForIconUrl = async (model) => {
  let modelSlim = modelUrlList.value.filter(item => {
    return item.sig === model;
  });
  if(modelSlim.length > 0) {
    if (modelSlim[0].mapIconUrl) {
      return modelSlim[0].mapIconUrl.url
    }
  }
}

let modelUrlList = ref([]);
//获取到三维模型库的数据
const getModelUrlList = async () => {
  await selectAllModel({
    pageNum: 1,
    pageSize: 9999,
  }).then(async res => {
    if (res.code === 200) {
      modelUrlList.value = res.data.content
      for (const iterator of modelUrlList.value) {
        if (iterator.dimModelUrls && iterator.dimModelUrls.length > 0) { // 确保 dimModelUrls 存在且不是 null
          for (const item of iterator.dimModelUrls) {
              if (item.selected) {
              iterator.modelUrl = item.url;
              break; // 找到选中的 url 后可以跳出循环
            }
          }
        }
      }
      //把模型库的数据存储到vuex中
      store.commit('SET_modelUrlList', modelUrlList.value);
    }
  })
}

// 根据modelUrlSlim获取到对应的模型url
const getModelUrlFormodelUrlSlim = (model) => {
  let modelSlim = modelUrlList.value.filter(item => {
    return item.sig === model;
  });
  if(modelSlim.length > 0) {
    return modelSlim[0].modelUrl
  }
}

// 记录IP列表
let recordIpList = ref([]);
// 初始化SSE连接
const initSSEConnection = async (options = {}) => {
  const showFeedback = !!options?.showFeedback;
  if (showFeedback) {
    if (isSSEConnecting.value) return;
    isSSEConnecting.value = true;
    await waitForUiFeedback();
  }
  try {
    // 关闭现有连接
    closeSSEConnection();
    
    // 获取token
    const token = sessionStorage.getItem('token');
    
    // 创建AbortController用于取消fetch请求
    _abortController = new AbortController();
    const signal = _abortController.signal;
    
    // 构建SSE URL - 注意这里修改为正确的API路径
    const baseUrl = window.BaseUrl || '';
    const sseEndpoint = '/lavic-core/getContainerStatus';  // 使用与cesium.js中一致的路径
    const fullUrl = `${baseUrl}${sseEndpoint + '?simulationSig=' + route.query.simulationSig}`;
    
    // 设置请求头，将token放在Authorization头中
    const headers = new Headers();
    if (token) {
      headers.append('Authorization', 'admin-Token=' + token);
    }
    
    try {
      // 使用fetch API发起请求
      const response = await fetch(fullUrl, {
        method: 'GET',
        headers: headers,
        signal: signal,
        cache: 'no-store',
        credentials: 'same-origin'
      });
      
      if (!response.ok) {
        throw new Error(`HTTP错误 ${response.status}: ${response.statusText}`);
      }
      
      if (!response.body) {
        throw new Error('ReadableStream不受支持');
      }
      
      // 创建一个reader来读取response数据流
      const reader = response.body.getReader();
      const decoder = new TextDecoder();
      let buffer = '';
      
      
      // 循环读取数据流
      const processStream = async () => {
        try {
          while (true) {
            const { value, done } = await reader.read();
            
            // 如果流结束，退出循环
            if (done) {
              console.log('SSE连接已关闭');
              sseConsecutiveFailures += 1;
              store.commit('SET_simulationServiceDown', true);
              store.commit(
                'SET_simulationServiceDownMessage',
                sseConsecutiveFailures >= 3
                  ? '无法连接仿真服务，请检查后台服务或刷新页面'
                  : '仿真服务连接中断，正在尝试重新连接...'
              );
              if (sseConsecutiveFailures >= 3 && !hasShownServiceDownToast) {
                hasShownServiceDownToast = true;
                message.error('无法连接仿真服务，请检查后台服务或刷新页面');
              }
              if (_abortController) {
                const retryTimeout = setTimeout(() => {
                  clearTimeout(retryTimeout);
                  if (_abortController) {
                    initSSEConnection();
                  }
                }, 5000);
              }
              return;
            }
            
            // 解码接收到的数据
            const chunk = decoder.decode(value, { stream: true });
            buffer += chunk;
            
            // 按照SSE协议处理数据 - 每条消息以双换行分隔
            while (buffer.includes('\n\n')) {
              const messageIndex = buffer.indexOf('\n\n');
              const message = buffer.slice(0, messageIndex);
              buffer = buffer.slice(messageIndex + 2);
              
              // 处理消息 - 提取data字段
              if (message.startsWith('data:')) {
                const data = message.slice(5).trim();
                handleContainerStatus(data);
              }
            }
          }
        } catch (error) {
          if (error.name === 'AbortError') {
            console.log('SSE连接被手动取消');
          } else {
            console.error('处理SSE数据流时出错:', error);
            sseConsecutiveFailures += 1;
            store.commit('SET_simulationServiceDown', true);
            store.commit(
              'SET_simulationServiceDownMessage',
              sseConsecutiveFailures >= 3
                ? '无法连接仿真服务，请检查后台服务或刷新页面'
                : '仿真服务连接中断，正在尝试重新连接...'
            );
            if (sseConsecutiveFailures >= 3 && !hasShownServiceDownToast) {
              hasShownServiceDownToast = true;
              message.error('无法连接仿真服务，请检查后台服务或刷新页面');
            }
            // 使用一个标志位来避免多次重连
            if (_abortController) {
              console.log('5秒后尝试重新连接...');
              const retryTimeout = setTimeout(() => {
                clearTimeout(retryTimeout);
                if (_abortController) { // 再次检查，确保在超时期间没有被清理
                  initSSEConnection();
                }
              }, 5000);
            }
          }
        }
      };
      
      // 开始处理流
      processStream();
      
    } catch (error) {
      console.error('SSE请求失败:', error);
      sseConsecutiveFailures += 1;
      store.commit('SET_simulationServiceDown', true);
      store.commit(
        'SET_simulationServiceDownMessage',
        sseConsecutiveFailures >= 3
          ? '无法连接仿真服务，请检查后台服务或刷新页面'
          : '仿真服务连接中断，正在尝试重新连接...'
      );
      if (sseConsecutiveFailures >= 3 && !hasShownServiceDownToast) {
        hasShownServiceDownToast = true;
        message.error('无法连接仿真服务，请检查后台服务或刷新页面');
      }
      // 使用一个标志位来避免多次重连
      if (_abortController) {
        console.log('5秒后尝试重新连接...');
        const retryTimeout = setTimeout(() => {
          clearTimeout(retryTimeout);
          if (_abortController) { // 再次检查，确保在超时期间没有被清理
            initSSEConnection();
          }
        }, 5000);
      }
    }
  } catch (error) {
    console.error('初始化SSE连接失败:', error);
    message.error('无法连接到容器状态监控');
  } finally {
    if (showFeedback) {
      isSSEConnecting.value = false;
    }
  }
};

// 关闭SSE连接
const closeSSEConnection = (options = {}) => {
  const showFeedback = !!options?.showFeedback;
  if (showFeedback) {
    if (isSSEClosing.value) return;
    isSSEClosing.value = true;
  }
  try {
    if (_abortController) {
      _abortController.abort();
      _abortController = null;
    }
  } finally {
    if (showFeedback) {
      isSSEClosing.value = false;
    }
  }
};

// 处理容器状态数据
const handleContainerStatus = (data) => {
  if (!data) return;
  
  // 解析JSON数据
  if (typeof data === 'string') {
    try {
      data = JSON.parse(data);
    } catch (error) {
      console.error('解析容器状态数据失败:', error);
      return;
    }
  }
  
  // 确保数据是数组
  if (!Array.isArray(data)) {
    console.error('容器状态数据不是数组格式:', data);
    return;
  }
  sseConsecutiveFailures = 0;
  hasShownServiceDownToast = false;
  store.commit('SET_simulationServiceDown', false);
  store.commit('SET_simulationServiceDownMessage', '');
  if (!hasUsableRuntimeContainerStatus(data)) {
    // SSE 容器列表是发现快照。空快照不具备关闭 record、清空 OODA
    // 呈现或刷新页面的权威性；明确 stop/record 切换负责生命周期收口。
    console.warn('忽略非权威的空容器状态快照，保留当前运行记录与地图数据');
    return;
  }

  // 仅接受带 record/容器身份或端口绑定的有效发现快照。
  recordIpList.value = data

  // 从容器状态中获取当前运行的recordSig并存储，供对话发送使用
  try {
    const firstItem = Array.isArray(data) && data.length > 0 ? data[0] : null;
    const currentRecordSig = firstItem && firstItem.recordSig ? String(firstItem.recordSig) : '';
    // 使用 Vuex 维护每个想定对应的 recordSig，替代 sessionStorage
    store.commit('SET_currentRecordSig', {
      simulationSig: route.query.simulationSig,
      recordSig: currentRecordSig
    });
  } catch (e) {
    console.warn('提取recordSig失败:', e);
    // 提取失败时清空对应记录
    store.commit('SET_currentRecordSig', {
      simulationSig: route.query.simulationSig,
      recordSig: ''
    });
  }
  store.commit('SET_containerStatus', data);
  try {
    const newEntries = data.map((item) => {
      const scriptId = String(item.recordSig || item.doeConfigSig || item.Id || '');
      const agentId = String(item.recordName || item.Name || item.containerName || '');
      return {
        messagecode: 65536,
        elements: [
          { dataname: 'status', datacontent: 'output' },
          { dataname: 'type', datacontent: 'engine' },
          { dataname: 'scriptname', datacontent: 'getContainerStatus' },
          { dataname: 'scriptid', datacontent: scriptId },
          { dataname: 'agentid', datacontent: agentId },
          { dataname: 'content', datacontent: JSON.stringify(item) }
        ]
      };
    });
    store.commit('APPEND_terminalData', newEntries);
  } catch (e) {
    console.warn('写入终端数据失败:', e);
  }
};
let isLoad = ref(false)
//加载地图
const load = async (userMapLayer = 'dark') => {
  try {
    
    // 防止重复加载
    if (isMapLoaded.value && window.$viewer) {
      return;
    }
    
    // 在初始化Cesium之前检查WebGL支持
    const webglSupport = checkWebGLSupport();
    if (!webglSupport.isSupported) {
      const errorMsg = webglSupport.message + '\n\n' + getRecommendedBrowsers();
      message.error({
        content: errorMsg,
        duration: 10,
        key: 'webglError'
      });
      throw new Error('WebGL不支持: ' + errorMsg);
    }

  // WebGL支持检查通过，继续加载Cesium
  if (window.isOutLine) {
    //离线地图
    window.$viewer = new Cesium.Viewer("cesiumContainer", {
      imageryProvider: false,
      navigationHelpButton: false,
      infoBox: false,
      animation: false,
      baseLayerPicker: false,
      geocoder: false,
      timeline: false,
      sceneModePicker: false,
      homeButton: false,
      contextOptions: {
        webgl: {
          preserveDrawingBuffer: true
        },
        requestWebGL: true
      },
      msaaSamples: 4,
    });
    isLoad.value = true
    // 创建并注册各类集合，确保运行样式加载前集合已就绪
    const _offlinePointPrimitives = window.$viewer.scene.primitives.add(new Cesium.PointPrimitiveCollection());
    store.commit('SET_pointPrimitiveColl', _offlinePointPrimitives);

    const _offlineLinePrimitives = window.$viewer.scene.primitives.add(new Cesium.PolylineCollection());
    store.commit('SET_linePrimitiveColl', _offlineLinePrimitives);

    const _offlineLabelPrimitives = window.$viewer.scene.primitives.add(new Cesium.LabelCollection());
    store.commit('SET_labelPrimitiveColl', _offlineLabelPrimitives);

    const _offlineOtherPrimitives = window.$viewer.scene.primitives.add(new Cesium.PrimitiveCollection());
    store.commit('SET_primitiveColl', _offlineOtherPrimitives);

    const _offlineBillboardCollection = window.$viewer.scene.primitives.add(new Cesium.BillboardCollection());
    store.commit('SET_BillboardCollection', _offlineBillboardCollection);
    configureRuntimePrimitiveDepth({
      points: _offlinePointPrimitives,
      lines: _offlineLinePrimitives,
      labels: _offlineLabelPrimitives,
      billboards: _offlineBillboardCollection
    });

    // 添加本地地图数据
    window.$viewer.imageryLayers.addImageryProvider(
      new Cesium.WebMapTileServiceImageryProvider({
          url: window.offLineMap + '/geoserver/ne/gwc/service/wmts', // 修改为 WMTS 服务的 URL
          layer: 'ne:world', // 根据提供的 URL 修改 layer 参数
          style: '', // 保持不变
          tileMatrixSetID: 'EPSG:900913', // 根据提供的 URL 修改 tileMatrixSetID
          format: 'image/jpeg', // 根据提供的 URL 修改 format
          tileMatrixLabels: [
              'EPSG:900913:0', 'EPSG:900913:1', 'EPSG:900913:2', 'EPSG:900913:3', 
              'EPSG:900913:4', 'EPSG:900913:5', 'EPSG:900913:6', 'EPSG:900913:7', 
              'EPSG:900913:8', 'EPSG:900913:9', 'EPSG:900913:10'
          ], // 根据 tileMatrixSetID 修改标签
          maximumLevel: 10, // 根据数据的最大缩放级别进行设置，如果不确定可以保持或修改为实际最大级别
      })
    );
  } else {
      Cesium.Ion.defaultAccessToken = window.cesiumIonToken || '';
      const mapboxAccessToken = window.mapboxAccessToken;
      
      window.$viewer = new Cesium.Viewer("cesiumContainer", {
        orderIndependentTranslucency: false,
        imageryProvider: false, // 禁用默认图层，避免重复
        infoBox: false, // 禁用信息框
        selectionIndicator: false, // 禁用选择指示器
        shouldAnimate: true, // 启用动画
        timeline: false, // 隐藏时间轴
        fullscreenButton: false,
        navigationHelpButton: false, // 隐藏导航帮助按钮
        baseLayerPicker: false,
        animation: false,
        geocoder: false,
        sceneModePicker: false,
        homeButton: false, // 不显示home按钮
        terrainProvider: new Cesium.EllipsoidTerrainProvider(),
        contextOptions: {
          webgl: {
            preserveDrawingBuffer: true
          },
          requestWebGL: true
        },
        msaaSamples: 4,
      });
      isLoad.value = true
      // 创建点集合并存储到vuex中（禁用深度测试以防止被地形遮盖）
      const pointPrimitives = window.$viewer.scene.primitives.add(new Cesium.PointPrimitiveCollection());
      // pointPrimitives.disableDepthTestDistance = Number.POSITIVE_INFINITY;
      store.commit('SET_pointPrimitiveColl', pointPrimitives);
      
      //创建线集合并存储到vuex中（禁用深度测试以防止被地形遮盖）
      const linePrimitives = window.$viewer.scene.primitives.add(new Cesium.PolylineCollection());
      // linePrimitives.disableDepthTestDistance = Number.POSITIVE_INFINITY;
      store.commit('SET_linePrimitiveColl', linePrimitives);
      
      //创建label集合并存储到vuex中（禁用深度测试以防止被地形遮盖）
      const labelPrimitives = window.$viewer.scene.primitives.add(new Cesium.LabelCollection());
      store.commit('SET_labelPrimitiveColl', labelPrimitives);
      
      //创建其他集合并存储到vuex中
      const otherPrimitives = window.$viewer.scene.primitives.add(new Cesium.PrimitiveCollection());
      store.commit('SET_primitiveColl', otherPrimitives);
      
      //创建图标集合并存储到vuex中（禁用深度测试以防止被地形遮盖）
      const billboardCollection = window.$viewer.scene.primitives.add(new Cesium.BillboardCollection());
      store.commit('SET_BillboardCollection', billboardCollection);
      configureRuntimePrimitiveDepth({
        points: pointPrimitives,
        lines: linePrimitives,
        labels: labelPrimitives,
        billboards: billboardCollection
      });
      
      const effectiveMapLayer = ['satellite', 'white', 'dark'].includes(userMapLayer) ? userMapLayer : 'dark';

      // 根据用户配置选择图层提供者
      let imageryProvider;
      switch (effectiveMapLayer) {
        case 'satellite':
          try {
            // 使用Cesium Ion默认卫星图层
            imageryProvider = await Cesium.createWorldImageryAsync();
          } catch (ionError) {
            console.warn('Ion卫星图层加载失败，尝试备用方案:', ionError);
            // 避免使用空 key 的 BingMapsImageryProvider（会在部分环境触发 requestImage 异常）
            imageryProvider = new Cesium.OpenStreetMapImageryProvider({
              url: 'https://tile.openstreetmap.org/'
            });
          }
          break;
          
        case 'white':
          if (!mapboxAccessToken) break;
          console.log('🤍 加载白色图层（根据用户配置）');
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
          console.log('🖤 加载黑色图层（根据用户配置）');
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

      if (!imageryProvider || typeof imageryProvider.requestImage !== 'function') {
        console.warn('影像图层提供器无效，回退为 OpenStreetMap');
        imageryProvider = new Cesium.OpenStreetMapImageryProvider({
          url: 'https://tile.openstreetmap.org/'
        });
      }
      
      // 确保移除所有现有图层（如果有的话）
      window.$viewer.imageryLayers.removeAll();
      
      // 添加用户选择的图层
      const userImageryLayer = window.$viewer.imageryLayers.addImageryProvider(imageryProvider);
      if (imageryProvider?.errorEvent?.addEventListener) {
        imageryProvider.errorEvent.addEventListener((imageryError) => {
          console.warn('影像图层某瓦片请求失败:', imageryError.message || imageryError);
          // 注意：不要在这里直接 removeAll()，否则单个瓦片失败会导致整个地图变成单色背景（通常是蓝色或黑色）
          if (imageryError.timesRetried < 3) {
            imageryError.retry = true;
          }
        });
      }
      userImageryLayer.alpha = 1.0;  // 确保完全不透明
      
      // 在图层对象上添加自定义标记，便于RightToolBar识别
      userImageryLayer._userLayerType = effectiveMapLayer;
    }

  
  loadOver.value = true;
  store.commit('SET_mapViewer', window.$viewer);
  applyPerformanceTuning();
  startFpsMonitor();
  
  if(!window.isOutLine) {
    // 可以选择是否添加3D建筑
    // 以下为原有3D建筑代码，如果不需要可注释掉
    /*
    let tileset = await Cesium.Cesium3DTileset.fromIonAssetId(2521176);
    window.$viewer.scene.primitives.add(tileset);
    let heightStyle = new Cesium.Cesium3DTileStyle({
      color: {
        conditions: [
          ["${Height} >= 300", "rgba(45, 0, 75, 0.5)"],
          ["${Height} >= 200", "rgb(102, 71, 151)"],
          ["${Height} >= 100", "rgb(170, 162, 204)"],
          ["${Height} >= 50", "rgb(224, 226, 238)"],
          ["${Height} >= 25", "rgb(252, 230, 200)"],
          ["${Height} >= 10", "rgb(248, 176, 87)"],
          ["${Height} >= 5", "rgb(198, 106, 11)"],
          ["true", "rgba(145,183,205, 0.5)"],
        ],
      },
      defines: {
        Height: "(${Height} !== undefined && ${Height} !== null) ? Number(${Height}) : 0"
      }
    });
    tileset.style = heightStyle;
    */
  }
  
  // 通用错误处理
  window.addEventListener('error', function (event) {
    console.error('捕获到错误:', event.error);
    // 阻止默认的错误处理（例如弹窗）
    event.preventDefault();
  });

  // 覆盖 Cesium 的默认错误处理函数
  Cesium.CesiumWidget.prototype.showErrorPanel = function (title, message, error) {
    console.error('捕获到错误:', title, message, error);
  };

  // 启用地形数据显示
  if (!window.isOutLine) {
    const effectiveMapLayer = ['satellite', 'white', 'dark'].includes(userMapLayer) ? userMapLayer : 'dark';
    await loadTerrainData(effectiveMapLayer);
  }
  
  // 关闭地形光照效果（日照显示）
  window.$viewer.scene.globe.enableLighting = false;
  
  // 显示地形，但不要让地形把低空路线、文字、图标和模型吞掉
  window.$viewer.scene.globe.depthTestAgainstTerrain = false;
  
  // 设置全局深度测试配置，确保所有元素都不会被地形遮盖
  window.$viewer.scene.screenSpaceCameraController.enableCollisionDetection = false;
  
  window.$viewer.cesiumWidget.screenSpaceEventHandler.removeInputAction(
    Cesium.ScreenSpaceEventType.LEFT_DOUBLE_CLICK
  );
  
  // 添加地图点击事件处理，用于控制标牌显示
  const handler = new Cesium.ScreenSpaceEventHandler(window.$viewer.scene.canvas);
  handler.setInputAction((event) => {
    handleMapClick(event);
  }, Cesium.ScreenSpaceEventType.LEFT_CLICK);
  
  // 只限制相机最大缩小距离，不影响放大
  const earthRadius = 6378137;
  // 设置最小缩放距离（最大高度）为地球半径的3倍
  window.$viewer.scene.screenSpaceCameraController.minimumZoomDistance = 0; // 不限制最小距离（最大放大）
  window.$viewer.scene.screenSpaceCameraController.maximumZoomDistance = earthRadius * 3; // 限制最大距离（最大缩小）
  
  // 将视图定位到大兴安岭位置 
  // 直接设置相机位置，不使用飞行动画
  setViewPosition(119.59397153998634,24.54049390720097,500000.0);
  
      
    // 标记地图已加载完成
    isMapLoaded.value = true;
    console.log('✅ 地图加载完成');
    
    // 回放同样需要先加载想定及实例模型，后续位置帧只负责驱动模型运动。
    // 如果跳过这里，回放页只能临时按位置帧逐个查询实例，容易只显示感知域而没有实体。
    if (route.query.simulationSig) {
      await hanldeGetSimulationById();
    }
    
  } catch (error) {
    console.error('❌ 地图加载失败:', error);
    isMapLoaded.value = false; // 加载失败时重置标记
    throw error;
  }
};

// 直接设置相机位置，不使用飞行动画
const setViewPosition = (longitude, latitude, height) => {
  if (window.$viewer) {
    window.$viewer.camera.setView({
      destination: Cesium.Cartesian3.fromDegrees(longitude, latitude, height),
      orientation: {
        heading: 0.0,
        pitch: 30, // 稍微俯视一点
        roll: 0.0
      }
    });
  }
};

// 飞行到指定位置
// 飞行到POI点位置
const flyToPoiLocation = (agentId) => {
  if (!agentId || !window.$viewer) return;
  
  try {
    const viewer = window.$viewer;
    const primitiveModel = store.getters.getPrimitiveModel;
    
    // 查找该实例的POI点
    const poiPointKey = agentId + 'poiPoint';
    const poiEntity = primitiveModel.get(poiPointKey);
    
    let poiPosition = poiEntity?.position || null;
    if (!poiPosition) {
      const fallbackEntity = window.$viewer.entities?.getById?.(agentId + 'poiPointEntity');
      const fallbackPos = fallbackEntity?.position?.getValue
        ? fallbackEntity.position.getValue(Cesium.JulianDate.now())
        : fallbackEntity?.position;
      if (fallbackPos) {
        poiPosition = fallbackPos;
      }
    }

    if (poiPosition) {
      // 获取POI点的经纬度
      const cartographic = Cesium.Cartographic.fromCartesian(poiPosition);
      const longitude = Cesium.Math.toDegrees(cartographic.longitude);
      const latitude = Cesium.Math.toDegrees(cartographic.latitude);
      
      // 计算安全飞行高度，避免相机进入地下
      const baseHeight = Number.isFinite(cartographic.height) ? cartographic.height : 0;
      const globeHeight = viewer.scene?.globe?.getHeight?.(
        new Cesium.Cartographic(cartographic.longitude, cartographic.latitude, 0)
      );
      const terrainHeight = Number.isFinite(globeHeight) ? globeHeight : baseHeight;
      const safeHeight = Math.max(terrainHeight + 2500, 3000);

      // 飞行到POI点位置（使用弧度制 pitch）
      viewer.camera.flyTo({
        destination: Cesium.Cartesian3.fromDegrees(longitude, latitude, safeHeight),
        orientation: {
          heading: 0.0,
          pitch: Cesium.Math.toRadians(-60),
          roll: 0.0
        },
        duration: 1.5
      });
      
      console.log(`飞行到POI点: ${agentId} (${longitude.toFixed(6)}, ${latitude.toFixed(6)}) 高度=${safeHeight.toFixed(2)}`);
    } else {
      console.warn(`未找到POI点: ${poiPointKey}`);
    }
  } catch (error) {
    console.error(`飞行到POI点失败 (${agentId}):`, error);
  }
};

// 加载地形数据
const loadTerrainData = async (_userMapLayer = 'dark') => {
  if (window.isOutLine) {
    return;
  }
  try {
    if (!window.$viewer) {
      console.warn('Cesium viewer未初始化，跳过地形加载');
      return;
    }

    console.log('🏔️ 开始加载地形数据...');
    
    // 根据地图类型选择不同的地形加载策略
    let terrainProvider = null;
    
    try {
      // 方案1: 使用Cesium Ion世界地形（推荐）
      console.log('尝试加载Cesium Ion世界地形...');
      terrainProvider = await Cesium.createWorldTerrainAsync({
        requestVertexNormals: true,   // 请求顶点法线以获得更好的光照效果
        requestWaterMask: false       // 禁用水体遮罩，避免海水动态效果
      });
      console.log('✅ Cesium Ion世界地形加载成功');
      
    } catch (ionError) {
      console.warn('❌ Cesium Ion地形加载失败，尝试备用方案:', ionError);
      
             try {
         // 方案2: 使用备用地形数据
         console.log('尝试加载备用地形数据...');
         terrainProvider = new Cesium.CesiumTerrainProvider({
           url: Cesium.IonResource.fromAssetId(1), // 使用Cesium World Terrain
           requestVertexNormals: true,
           requestWaterMask: false
         });
         console.log('✅ 备用地形数据加载成功');
        
      } catch (mapboxError) {
        console.warn('❌ Mapbox地形加载失败，使用椭球地形:', mapboxError);
        
        // 方案3: 使用椭球地形（最终回退方案）
        terrainProvider = new Cesium.EllipsoidTerrainProvider({});
        console.log('🌍 使用椭球地形作为回退方案');
      }
    }
    
    // 应用地形提供者
    if (terrainProvider) {
      window.$viewer.terrainProvider = terrainProvider;
      
      // 配置地形相关设置
      configureTerrainSettings();
      
      console.log('✅ 地形数据设置完成');
    }
    
  } catch (error) {
    console.error('❌ 地形数据加载过程中发生错误:', error);
    
    // 最终回退：使用椭球地形
    try {
      window.$viewer.terrainProvider = new Cesium.EllipsoidTerrainProvider({});
      console.log('🔄 使用椭球地形作为最终回退方案');
    } catch (fallbackError) {
      console.error('❌ 连椭球地形都设置失败:', fallbackError);
    }
  }
};

// 配置地形相关设置
const configureTerrainSettings = () => {
  if (!window.$viewer) return;
  
  try {
    // 地形基本设置
    const scene = window.$viewer.scene;
    const globe = scene.globe;
    
    // 显示地形，但不要让地形把低空路线、文字、图标和模型吞掉
    globe.depthTestAgainstTerrain = false;
    
    // 关闭地形光照效果（避免日照影响）
    globe.enableLighting = false;
    
    // 地形细分设置
    globe.maximumScreenSpaceError = 6; // 降低这个值可以提高地形细节，但会影响性能
    
    // 地形渲染设置
    globe.tileCacheSize = 100; // 地形瓦片缓存大小
    
    // 海洋设置
    globe.showWaterEffect = false; // 关闭水面效果
    // 注：不要给 oceanNormalMapUrl 赋值 undefined，否则 Cesium 会尝试将其解析为 URI 并抛错
    // 若需要禁用海洋法线贴图，保持默认值或提供合法 URL；此处直接不修改它
    
    // 大气层设置
    scene.skyAtmosphere.show = true; // 显示大气层
    scene.fog.enabled = false; // 启用雾效
    
    console.log('✅ 地形设置配置完成');
    
  } catch (error) {
    console.error('❌ 配置地形设置时出错:', error);
  }
};

// 动态切换地形类型
const switchTerrainType = async (terrainType) => {
  try {
    if (!window.$viewer) {
      console.warn('Cesium viewer未初始化');
      return false;
    }
    
    console.log(`🔄 切换地形类型为: ${terrainType}`);
    
    let terrainProvider = null;
    
    switch (terrainType) {
      case 'world':
        // Cesium Ion世界地形
        terrainProvider = await Cesium.createWorldTerrainAsync({
          requestVertexNormals: true,
          requestWaterMask: false
        });
        break;
        
      case 'ellipsoid':
        // 椭球地形（平滑）
        terrainProvider = new Cesium.EllipsoidTerrainProvider({});
        break;
        
      case 'none':
        // 无地形
        terrainProvider = new Cesium.EllipsoidTerrainProvider({});
        window.$viewer.scene.globe.show = false;
        break;
        
      default:
        console.warn(`未知的地形类型: ${terrainType}`);
        return false;
    }
    
    window.$viewer.terrainProvider = terrainProvider;
    
    if (terrainType !== 'none') {
      window.$viewer.scene.globe.show = true;
      configureTerrainSettings();
    }
    
    console.log(`✅ 地形切换完成: ${terrainType}`);
    return true;
    
  } catch (error) {
    console.error(`❌ 切换地形类型失败 (${terrainType}):`, error);
    return false;
  }
};

// 事件处理方法
const handleModeChange = (mode) => {
  console.log('situationPage: 接收到模式切换事件', { from: currentMode.value, to: mode });
  
  currentMode.value = mode;
  
  console.log('situationPage: 模式切换完成', { currentMode: currentMode.value });
  
  // 当模式改变时，通知其他组件
  if (mode === 'run') {
    // 可以添加进入运行模式的初始化逻辑
    message.success('已切换到运行模式');
  } else if (mode === 'edit') {
    // 可以添加进入编辑模式的初始化逻辑
    message.success('已切换到编辑模式');
  } else if (mode === 'debug') {
    // 可以添加进入调试模式的初始化逻辑
    message.success('已切换到调试模式');
  }
};

const handleZoomIn = () => {
  if (window.$viewer) {
    const camera = window.$viewer.camera;
    
    // 获取当前相机的位置、方向和上方向
    const position = camera.position.clone();
    const direction = camera.direction.clone();
    const up = camera.up.clone();
    
    // 计算沿视线方向前进的距离（放大）
    const moveDistance = camera.positionCartographic.height * 0.5; // 移动距离为当前高度的一半
    
    // 计算沿视线方向前进的新位置
    // direction 是归一化的方向向量，乘以 moveDistance 得到移动向量
    const moveVector = Cesium.Cartesian3.multiplyByScalar(
      direction,
      moveDistance,
      new Cesium.Cartesian3()
    );
    
    // 新位置 = 当前位置 + 移动向量
    const destination = Cesium.Cartesian3.add(
      position,
      moveVector,
      new Cesium.Cartesian3()
    );
    
    // 飞行到新位置，保持相机的旋转
    window.$viewer.camera.flyTo({
      destination: destination,
      orientation: {
        direction: direction,
        up: up
      },
      duration: 1.0
    });
  }
};

const handleZoomOut = () => {
  if (window.$viewer) {
    const camera = window.$viewer.camera;
    
    // 获取当前相机的位置、方向和上方向
    const position = camera.position.clone();
    const direction = camera.direction.clone();
    const up = camera.up.clone();
    
    // 计算沿视线方向后退的距离（缩小）
    const moveDistance = camera.positionCartographic.height * 0.5; // 移动距离为当前高度的一半
    
    // 计算沿视线方向后退的新位置
    // 后退需要反方向，所以乘以负值
    const moveVector = Cesium.Cartesian3.multiplyByScalar(
      direction,
      -moveDistance,
      new Cesium.Cartesian3()
    );
    
    // 新位置 = 当前位置 + 移动向量
    const destination = Cesium.Cartesian3.add(
      position,
      moveVector,
      new Cesium.Cartesian3()
    );
    
    // 飞行到新位置，保持相机的旋转
    window.$viewer.camera.flyTo({
      destination: destination,
      orientation: {
        direction: direction,
        up: up
      },
      duration: 1.0
    });
  }
};

const handleReset = async (options = {}) => {
  const showFeedback = !!options?.showFeedback;
  if (showFeedback) {
    if (isResetting.value) return;
    isResetting.value = true;
    await waitForUiFeedback();
  }
  try {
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
    
    // 如果有模型数据，执行聚焦到模型
    if (model.length > 0) {
      zoomToModels(model, window.$viewer);
    } else {
      // 如果没有模型数据，回退到原来的大兴安岭位置
      // flyToLocation(123.0, 52.0, 500000.0);
    }
  } catch (error) {
    console.error('复位功能执行失败:', error);
    // 出错时回退到原来的大兴安岭位置
    // flyToLocation(123.0, 52.0, 500000.0);
  } finally {
    if (showFeedback) {
      isResetting.value = false;
    }
  }
};

const handleToggleMeasure = () => {
  console.log('Toggle measure tool');
};

const handleSearchCoordinate = (coords) => {
  console.log('Search coordinates:', coords);
  if (window.$viewer && coords.longitude && coords.latitude) {
    window.$viewer.camera.flyTo({
      destination: Cesium.Cartesian3.fromDegrees(coords.longitude, coords.latitude, 10000.0),
      duration: 2.0
    });
  }
};

const handleToggleSystemConfig = () => {
  console.log('Toggle system config');
};

const handleParticipantChange = (participant) => {
  console.log('Participant changed:', participant);
};

const handleLayerChange = (layers) => {
  console.log('Layers changed:', layers);
};

//实例树点击了情报板
let clickEntityId = ref('')
const handleInstanceEdit = (instance) => {
  clickEntityId.value = typeof instance === 'string'
    ? instance
    : (instance?.agentId || instance?.key || '')
};

const currentRecordSig = computed(() => {
  const simulationSig = route.query.simulationSig;
  if (!simulationSig) return '';
  return store.getters.getCurrentRecordSigMap?.[simulationSig] || '';
});


const handlePanelHeightChange = (height) => {
  console.log('Panel height changed:', height);
  bottomPanelHeight.value = height;
};

const handleInitSocketReview = (review) => {
  console.log('Init socket review:', review);
};

const reportSituationOodaChain = (payload) => {
  try {
    const baseUrl = String(window.BaseUrl || window.location.origin || '').replace(/\/+$/, '');
    if (!baseUrl || typeof fetch !== 'function') return;
    const headers = { 'Content-Type': 'application/json' };
    const token = sessionStorage.getItem('token');
    if (token) {
      headers.Authorization = `admin-Token=${token}`;
    }
    fetch(`${baseUrl}/lavic-core/debug/oodaChain`, {
      method: 'POST',
      headers,
      body: JSON.stringify({
        utcMs: Date.now(),
        ...payload,
      }),
      keepalive: true,
    }).catch(() => {});
  } catch (_e) {
    void _e;
  }
};

const isRuntimeActiveForClearGuard = () => {
  const status = String(
    isRunning.value
      || route.query.simulationStatus
      || route.query.reviewerStatus
      || ''
  ).toLowerCase();
  return status === 'running' || status === 'paused';
};

// 清除Cesium实体和primitive
const clearCesiumEntities = async (options = {}) => {
  const viewer = window.$viewer;
  if (!viewer) return;
  const showFeedback = !!options?.showFeedback;
  const skipRecreate = !!options?.skipRecreate;
  const force = !!options?.force;
  const reason = options?.reason || 'unspecified';
  const runtimeActive = isRuntimeActiveForClearGuard();

  if (!force && runtimeActive) {
    console.warn('跳过运行态未强制清理 Cesium 实体', {
      reason,
      isRunning: isRunning.value,
      simulationStatus: route.query.simulationStatus,
      reviewerStatus: route.query.reviewerStatus,
    });
    reportSituationOodaChain({
      stage: 'clear_cesium_entities_skipped_unforced',
      reason,
      isRunning: isRunning.value,
      simulationStatus: route.query.simulationStatus || '',
      reviewerStatus: route.query.reviewerStatus || '',
    });
    return false;
  }

  reportSituationOodaChain({
    stage: 'clear_cesium_entities_begin',
    reason,
    force,
    skipRecreate,
    isRunning: isRunning.value,
    simulationStatus: route.query.simulationStatus || '',
    reviewerStatus: route.query.reviewerStatus || '',
    primitiveMapSize: store.getters.getPrimitiveModel?.size ?? 0,
  });

  if (showFeedback) {
    if (isCesiumClearing.value) return;
    isCesiumClearing.value = true;
    await waitForUiFeedback();
    if (window.$viewer !== viewer) return;
  }
  try {
    // 1. 首先停止所有动画和渲染
    if (viewer?.clock) {
      viewer.clock.shouldAnimate = false;
    }

    clearLoadedWeatherModels();
    clearLoadedSimulationBuildings();
    clearElevationEntities(loadedElevationEntityIds);
    clearElevationEntities(previewElevationEntityIds);
    
    // 2. 清除所有实体（最优先）
    if (viewer?.entities?.removeAll) {
      viewer.entities.removeAll();
    }
    
    // 3. 清除socketRequest.vue中管理的感知域相关数据
    try {
      // 首先调用socketRequest组件的清理方法
      if (topControlBarRef.value) {
        topControlBarRef.value.clearSocketRequestData({ force: true, reason: `clearCesiumEntities:${reason}` });
        console.log('已调用socketRequest的清理方法');
      } else {
        console.warn('TopControlBar组件引用不存在，无法调用socketRequest清理方法');
      }
      
      // 然后清除Vuex中的感知域相关数据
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
      
      console.log('已清除感知域相关数据');
    } catch (err) {
      console.warn('清除感知域数据时出错:', err);
    }
    
    // 4. 获取并清除vuex中的各种集合
    const pointPrimitives = store.getters.getPointPrimitiveColl;
    const linePrimitives = store.getters.getLinePrimitiveColl;
    const labelPrimitives = store.getters.getLabelPrimitiveColl;
    const otherPrimitives = store.getters.getPrimitiveColl;
    const iconPrimitives = store.getters.getBillboardCollection;

    // 清除预定义集合中的所有内容
    if (pointPrimitives && pointPrimitives.removeAll) {
      pointPrimitives.removeAll();
    }
    if (linePrimitives && linePrimitives.removeAll) {
      linePrimitives.removeAll();
    }
    if (labelPrimitives && labelPrimitives.removeAll) {
      labelPrimitives.removeAll();
    }
    if (otherPrimitives && otherPrimitives.removeAll) {
      otherPrimitives.removeAll();
    }
    if (iconPrimitives && iconPrimitives.removeAll) {
      iconPrimitives.removeAll();
    }

    // 5. 清除store中存储的primitive模型
    const primitiveModelMap = store.getters.getPrimitiveModel;
    if (primitiveModelMap && primitiveModelMap.size > 0) {
      
      // 专门处理感知域相关的primitive
      const domainKeywords = ['EXPLOSION', 'DETECTION', 'SUPRESSOR', 'ECHOSENSE', 'SHOCKWAVE', '__COMM___', '_INFRARED'];
      const relationKeywords = ['_friend', '_warning', '_danger', '_default'];
      const trajectoryKeywords = ['_dashedLine', '_prediction', '_DashedFERLine'];
      const dialogKeywords = ['dialogPosition', 'rangeCircle'];
      
      for (const [key, primitive] of primitiveModelMap.entries()) {
        try {
          if (primitive) {
            // 检查是否是感知域、关系线、轨迹线或对话框等需要特殊处理的primitive
            const _isDomain = domainKeywords.some(keyword => key.includes(keyword));
            const _isRelation = relationKeywords.some(keyword => key.includes(keyword));
            const _isTrajectory = trajectoryKeywords.some(keyword => key.includes(keyword));
            const _isDialog = dialogKeywords.some(keyword => key.includes(keyword));
            
            // 从不同的集合中移除primitive
            if (linePrimitives && linePrimitives.contains && linePrimitives.contains(primitive)) {
              linePrimitives.remove(primitive);
            } else if (labelPrimitives && labelPrimitives.contains && labelPrimitives.contains(primitive)) {
              labelPrimitives.remove(primitive);
            } else if (pointPrimitives && pointPrimitives.contains && pointPrimitives.contains(primitive)) {
              pointPrimitives.remove(primitive);
            } else if (iconPrimitives && iconPrimitives.contains && iconPrimitives.contains(primitive)) {
              iconPrimitives.remove(primitive);
            } else if (viewer?.scene?.primitives?.contains?.(primitive)) {
              viewer.scene.primitives.remove(primitive);
            }
            
            // 如果primitive有destroy方法，调用它
            if (typeof primitive.destroy === 'function') {
              primitive.destroy();
            }
          }
        } catch (err) {
          console.error(`清除primitive时出错 (${key}):`, err);
        }
      }
    }
    
    // 6. 清除待删除实体列表
    try {
      store.commit('CLEAR_EntityToRemove');
    } catch (err) {
      console.warn('清除待删除实体列表时出错:', err);
    }
    
    // 7. 彻底遍历并清除scene中的所有primitives
    if (!viewer?.scene?.primitives) {
      return;
    }
    const scenePrimitives = viewer.scene.primitives;
    const primitivesToRemove = [];
    
    // 收集需要移除的primitives
    for (let i = 0; i < scenePrimitives.length; i++) {
      try {
        const primitive = scenePrimitives.get(i);
        if (primitive) {
          // 检查是否是我们创建的primitive（通过ID或类型判断）
          if ((primitive.id && (primitive.id.includes('agent') || primitive.id.includes('model') || primitive.id.includes('line') || primitive.id.includes('point') || 
               primitive.id.includes('EXPLOSION') || primitive.id.includes('DETECTION') || primitive.id.includes('SUPRESSOR') || 
               primitive.id.includes('ECHOSENSE') || primitive.id.includes('SHOCKWAVE') || primitive.id.includes('__COMM___') || 
               primitive.id.includes('_INFRARED') || primitive.id.includes('dialog') || primitive.id.includes('range'))) ||
              primitive._primitiveType === 'Model' ||
              primitive.constructor?.name === 'Model' ||
              primitive.constructor?.name === 'Primitive' ||
              primitive.constructor?.name === 'GroundPrimitive' ||
              primitive.constructor?.name === 'GroundPolylinePrimitive' ||
              primitive.constructor?.name === 'PolylineCollection' ||
              primitive.constructor?.name === 'LabelCollection' ||
              primitive.constructor?.name === 'BillboardCollection' ||
              primitive.constructor?.name === 'PointPrimitiveCollection' ||
              primitive.constructor?.name === 'PrimitiveCollection') {
            primitivesToRemove.push(primitive);
          }
        }
      } catch (err) {
        console.error(`检查primitive索引${i}时出错:`, err);
      }
    }
    
    // 移除收集到的primitives
    primitivesToRemove.forEach(primitive => {
      try {
        if (scenePrimitives.contains(primitive)) {
          scenePrimitives.remove(primitive);
        }
        if (typeof primitive.destroy === 'function') {
          primitive.destroy();
        }
      } catch (err) {
        console.error('移除primitive时出错:', err);
      }
    });
    
    // 8. 清除DOM中的相关元素
    const agentElements = document.querySelectorAll('.agentKeyModel, [class*="agent"], [class*="model"], [class*="dialog"], [class*="canvas"]');
    agentElements.forEach(element => {
      try {
        if (element && element.parentNode) {
          element.parentNode.removeChild(element);
        }
      } catch (err) {
        console.error('移除DOM元素时出错:', err);
      }
    });
    
    // 9. 清除store中的所有相关记录
    store.commit('CLEAR_initInstance');
    store.commit('CLEAR_PrimitiveModel');
    store.commit('CLEAR_ModelCampColor');
    store.commit('CLEAR_separateInstanceList');
    store.commit('CLEAR_instanceSelectCustomData');
    console.log('已清除store记录');
    
    // 10. 强制垃圾回收和场景更新
    if (window.gc && typeof window.gc === 'function') {
      window.gc();
    }
    
    // 11. 重新创建primitive集合（确保在下一个tick中执行）
    if (skipRecreate) {
      return;
    }

    await new Promise(resolve => setTimeout(resolve, 500));
    if (window.$viewer !== viewer) {
      return;
    }
    
    try {
      
      // 重新创建点集合（禁用深度测试以防止被地形遮盖）
      if (!viewer?.scene?.primitives) {
        return;
      }

      const newPointPrimitives = viewer.scene.primitives.add(new Cesium.PointPrimitiveCollection());
      store.commit('SET_pointPrimitiveColl', newPointPrimitives);
      
      // 重新创建线集合（禁用深度测试以防止被地形遮盖）
      const newLinePrimitives = viewer.scene.primitives.add(new Cesium.PolylineCollection());
      store.commit('SET_linePrimitiveColl', newLinePrimitives);
      
      // 重新创建标签集合（禁用深度测试以防止被地形遮盖）
      const newLabelPrimitives = viewer.scene.primitives.add(new Cesium.LabelCollection());
      store.commit('SET_labelPrimitiveColl', newLabelPrimitives);
      
      // 重新创建其他集合
      const newOtherPrimitives = viewer.scene.primitives.add(new Cesium.PrimitiveCollection());
      store.commit('SET_primitiveColl', newOtherPrimitives);
      
      // 重新创建图标集合（禁用深度测试以防止被地形遮盖）
      const newIconPrimitives = viewer.scene.primitives.add(new Cesium.BillboardCollection());
      store.commit('SET_BillboardCollection', newIconPrimitives);
      configureRuntimePrimitiveDepth({
        points: newPointPrimitives,
        lines: newLinePrimitives,
        labels: newLabelPrimitives,
        billboards: newIconPrimitives
      });
      
      // 12. 强制渲染更新
      viewer.scene.requestRender();
      
      // 13. 重新启动动画
      if (viewer?.clock) {
        viewer.clock.shouldAnimate = true;
      }
      
      // 14. 触发删除事件，通知其他组件刷新数据
      store.commit('SET_exampleTreeDeleteData', Date.now());
      
    } catch (err) {
      console.error('重新创建primitive集合时出错:', err);
    }
    
  } catch (err) {
    console.error('清除地图内容时出错:', err);
  } finally {
    reportSituationOodaChain({
      stage: 'clear_cesium_entities_end',
      reason,
      force,
      primitiveMapSize: store.getters.getPrimitiveModel?.size ?? 0,
    });
    if (showFeedback) {
      isCesiumClearing.value = false;
    }
  }
};

// 添加resetScenarioForm函数
const resetScenarioForm = () => {
  scenarioForm.value = {
    i18nLabels: {
      transtgt: "",
      uuid: ""
    },
    runningPatterns: [],
    simulationName: "",
    simulationNameI18n: "",
    simulationNote: "",
    evalSysPlanSigs: [],
    buildings: [],
    simulationUpdateStatus: true,
    iconUrl: ''
  };
};

const handleReviewSliderAfterChange = (value) => {
  console.log('回放进度设置为:', value);
  reviewPercent.value = value;
  reviewValue.value = value;
};

// 切换回放模式
const toggleReviewMode = (isReview = false) => {
  isReviewMode.value = isReview;
  if (isReview) {
    console.log('进入回放模式');
    // 可以在这里添加进入回放模式的初始化逻辑
  } else {
    console.log('退出回放模式');
    // 可以在这里添加退出回放模式的清理逻辑
  }
};

// 地图点击事件处理函数
const handleMapClick = (event) => {
  try {
    const pickedObject = window.$viewer.scene.pick(event.position);
    if (pickedObject && pickedObject.primitive) {
      // 检查是否点击了模型实体
      const primitiveModelMap = store.getters.getPrimitiveModel;
      let clickedAgentId = null;
      
      // 遍历找到对应的实体ID
      for (const [key] of primitiveModelMap.entries()) {
        if (key === pickedObject.id) {
          // 检查是否是军标图标（以_icon结尾）
          if (key.includes('_icon')) {
            // 从军标图标ID中提取agentId
            // 格式：agentId + 'dialogPosition_icon'
            clickedAgentId = key.replace('dialogPosition_icon', '');
            console.log(`点击了军标图标: ${key}, 对应实体: ${clickedAgentId}`);
          } else {
            // 模型实体的ID就是agentId
            clickedAgentId = key;
            console.log(`点击了模型实体: ${clickedAgentId}`);
          }
          break;
        }
      }
      
      if (clickedAgentId) {
        toggleLabelDisplay(clickedAgentId);
      }
    } else {
      // 点击了空白区域，隐藏当前显示的标牌
      hideCurrentLabel();
    }
  } catch (error) {
    console.error('处理地图点击事件时出错:', error);
  }
};

// 切换标牌显示状态
const toggleLabelDisplay = (agentId) => {
  try {
    const labelDisplayMap = store.getters.getLabelDisplayMap;
    let labelInfo = labelDisplayMap.get(agentId);
    let targetLabelId = labelInfo ? labelInfo.labelId : null;
    
    // 2. 兜底校验：检查底层实体是否真实存在，或尝试组装可能的ID
    const primitiveModel = store.getters.getPrimitiveModel;
    const possibleIds = [
      agentId + 'dialogPosition',
      agentId + 'dialogPosition_canvasLabel',
      agentId + '_canvasLabel'
    ];

    // 如果原映射不存在，或底层已丢失该实体（被清场了），则尝试重新在底层寻找
    if (!targetLabelId || (!primitiveModel.has(targetLabelId) && !primitiveModel.has(targetLabelId + '_canvasLabel'))) {
      targetLabelId = null;
      for (const pid of possibleIds) {
        if (primitiveModel.has(pid) || primitiveModel.has(pid + '_canvasLabel')) {
          targetLabelId = pid;
          break;
        }
      }
    }
    
    if (!targetLabelId) {
      console.warn(`未找到实体 ${agentId} 的底层标牌实体，可能已被清除或尚未创建`);
      return;
    }

    // 1. 仅在确认存在有效目标后，再隐藏当前显示的文字标牌
    hideCurrentLabel();
    
    // 3. 显示点击的文字标牌
    const success = updateSimpleInstanceLabel(targetLabelId, { showText: true });
    
    if (success) {
      currentDisplayedLabelId.value = agentId;
      // 4. 自动修复并更新 Vuex 中的状态映射
      store.commit('SET_labelDisplayMap', {
        key: agentId,
        value: {
          labelId: targetLabelId,
          isShowIcon: labelInfo ? labelInfo.isShowIcon : true,
          textVisible: true
        }
      });
      console.log(`显示文字标牌: ${agentId}`);
    } else {
      console.warn(`显示文字标牌失败: ${agentId}`);
    }
    
  } catch (error) {
    console.error(`切换标牌显示失败 (${agentId}):`, error);
  }
};

// 隐藏当前显示的文字标牌
const hideCurrentLabel = () => {
  try {
    if (currentDisplayedLabelId.value) {
      const labelDisplayMap = store.getters.getLabelDisplayMap;
      const labelInfo = labelDisplayMap.get(currentDisplayedLabelId.value);
      
      if (labelInfo) {
        const success = updateSimpleInstanceLabel(labelInfo.labelId, { showText: false });
        
        if (success) {
          labelInfo.textVisible = false;
          // 更新Vuex中的状态
          store.commit('SET_labelDisplayMap', {
            key: currentDisplayedLabelId.value,
            value: labelInfo
          });
          console.log(`隐藏文字标牌: ${currentDisplayedLabelId.value}`);
        }
      }
      
      currentDisplayedLabelId.value = null;
    }
  } catch (error) {
    console.error('隐藏当前文字标牌时出错:', error);
  }
};

// 只更新图标显示状态，不影响文字标牌
const updateIconVisibilityOnly = (showIcon) => {
  try {
    const primitiveModelMap = store.getters.getPrimitiveModel;
    
    // 只更新图标的显示状态
    for (const [key, entity] of primitiveModelMap.entries()) {
      if (key.includes('_icon')) {
        entity.show = showIcon;
      }
    }
    
    // 更新labelDisplayMap中的图标状态记录，但不影响文字状态
    const labelDisplayMap = store.getters.getLabelDisplayMap;
    labelDisplayMap.forEach((labelInfo, key) => {
      labelInfo.isShowIcon = showIcon;
      store.commit('SET_labelDisplayMap', {
        key: key,
        value: labelInfo
      });
    });
    
    console.log(`situationPage: 图标显示状态已更新为: ${showIcon ? '显示' : '隐藏'}`);
  } catch (error) {
    console.error('更新图标显示状态时出错:', error);
  }
};

// 处理实例添加事件，更新patternDataDetails
const handleInstanceAdded = async (data) => {
  console.log('收到实例添加事件:', data);
  try {
    // 重新获取运行样式数据
    const newPatternData = await getRunPatternBySId({ key: data.simulationSig });
    patternDataDetails.value = newPatternData;
    console.log('patternDataDetails已更新:', newPatternData);
  } catch (error) {
    console.error('更新patternDataDetails失败:', error);
  }
};

// 存储当前选中的实例ID和原始颜色
let currentSelectedAgentId = null;
const originalLineColors = new Map(); // 存储线段的原始颜色
const originalPoiColors = new Map(); // 存储POI点的原始颜色

// POI点颜色切换功能
const highlightInstancePoi = (agentId) => {
  if (!agentId) return;
  
  try {
    const primitiveModel = store.getters.getPrimitiveModel;
    
    // 动态查找该实例的所有POI点
    const allKeys = Array.from(primitiveModel.keys());
    const poiKeys = allKeys.filter(key => {
      return key.startsWith(agentId) && (
        key.endsWith('poiPoint') || 
        key.includes('polygonPoint')
      );
    });
    
    poiKeys.forEach(poiKey => {
      const poiEntity = primitiveModel.get(poiKey);
      if (poiEntity && poiEntity.color) {
        // 保存原始颜色（如果还没有保存）
        if (!originalPoiColors.has(poiKey)) {
          const originalColor = poiEntity.color.clone();
          originalPoiColors.set(poiKey, originalColor);
        }
        
        // 设置选中颜色（黄色）
        poiEntity.color = Cesium.Color.YELLOW;
      }
    });
    
    // 同时检查点集合中的POI点（场景实体的POI点存储在这里）
    const pointCollection = store.getters.getPointPrimitiveColl;
    if (pointCollection) {
      for (let i = 0; i < pointCollection.length; i++) {
        const point = pointCollection.get(i);
        if (point.id && point.id.startsWith(agentId) && 
            (point.id.endsWith('poiPoint') || point.id.includes('polygonPoint'))) {
          
          // 保存原始颜色（如果还没有保存）
          if (!originalPoiColors.has(point.id)) {
            const originalColor = point.color.clone();
            originalPoiColors.set(point.id, originalColor);
          }
          
          // 设置选中颜色（黄色）
          point.color = Cesium.Color.YELLOW;
        }
      }
    }
    
    console.log(`POI点高亮显示: ${agentId}, 找到 ${poiKeys.length} 个POI点`);
  } catch (error) {
    console.error(`高亮POI点失败 (${agentId}):`, error);
  }
};

// 恢复POI点原始颜色
const restoreInstancePoiColor = (agentId) => {
  if (!agentId) return;
  
  try {
    const primitiveModel = store.getters.getPrimitiveModel;
    
    // 动态查找该实例的所有POI点
    const allKeys = Array.from(primitiveModel.keys());
    const poiKeys = allKeys.filter(key => {
      return key.startsWith(agentId) && (
        key.endsWith('poiPoint') || 
        key.includes('polygonPoint')
      );
    });
    
    poiKeys.forEach(poiKey => {
      const poiEntity = primitiveModel.get(poiKey);
      if (poiEntity && poiEntity.color && originalPoiColors.has(poiKey)) {
        // 恢复原始颜色
        const originalColor = originalPoiColors.get(poiKey);
        poiEntity.color = originalColor;
      }
    });
    
    // 同时检查点集合中的POI点（场景实体的POI点存储在这里）
    const pointCollection = store.getters.getPointPrimitiveColl;
    if (pointCollection) {
      for (let i = 0; i < pointCollection.length; i++) {
        const point = pointCollection.get(i);
        if (point.id && point.id.startsWith(agentId) && 
            (point.id.endsWith('poiPoint') || point.id.includes('polygonPoint')) &&
            originalPoiColors.has(point.id)) {
          
          // 恢复原始颜色
          const originalColor = originalPoiColors.get(point.id);
          point.color = originalColor;
        }
      }
    }
    
    console.log(`POI点颜色已恢复: ${agentId}, 恢复了 ${poiKeys.length} 个POI点`);
  } catch (error) {
    console.error(`恢复POI点颜色失败 (${agentId}):`, error);
  }
};

// 清除所有POI点的选中状态
const clearAllPoiHighlights = () => {
  try {
    originalPoiColors.forEach((originalColor, poiKey) => {
      const primitiveModel = store.getters.getPrimitiveModel;
      const poiEntity = primitiveModel.get(poiKey);
      if (poiEntity && poiEntity.color) {
        poiEntity.color = originalColor;
      }
    });
    console.log('已清除所有POI点高亮');
  } catch (error) {
    console.error('清除POI点高亮失败:', error);
  }
};
const highlightInstanceLine = (agentId) => {
  if (!agentId) return;
  
  try {
    const lineKey = agentId + 'lineEntity';
    const primitiveModel = store.getters.getPrimitiveModel;
    const lineEntity = primitiveModel.get(lineKey);
    
    if (lineEntity?.polyline) {
      const originalColor = lineEntity.polyline.material;
      if (!originalLineColors.has(agentId)) {
        originalLineColors.set(agentId, originalColor);
      }
      lineEntity.polyline.material = Cesium.Color.YELLOW;
      console.log(`绾挎楂樹寒鏄剧ず: ${agentId}`);
    } else if (lineEntity && lineEntity.material) {
      // 保存原始颜色（如果还没有保存）
      if (!originalLineColors.has(agentId)) {
        const originalColor = lineEntity.material.uniforms.color.clone();
        originalLineColors.set(agentId, originalColor);
      }
      
      // 设置选中颜色（亮黄色）
      lineEntity.material.uniforms.color = Cesium.Color.YELLOW;
      console.log(`线段高亮显示: ${agentId}`);
    }
  } catch (error) {
    console.error(`高亮线段失败 (${agentId}):`, error);
  }
};

// 恢复线段原始颜色
const restoreInstanceLineColor = (agentId) => {
  if (!agentId) return;
  
  try {
    const lineKey = agentId + 'lineEntity';
    const primitiveModel = store.getters.getPrimitiveModel;
    const lineEntity = primitiveModel.get(lineKey);
    
    if (lineEntity?.polyline && originalLineColors.has(agentId)) {
      const originalColor = originalLineColors.get(agentId);
      lineEntity.polyline.material = originalColor;
      console.log(`绾挎棰滆壊宸叉仮澶? ${agentId}`);
    } else if (lineEntity && lineEntity.material && originalLineColors.has(agentId)) {
      // 恢复原始颜色
      const originalColor = originalLineColors.get(agentId);
      lineEntity.material.uniforms.color = originalColor;
      console.log(`线段颜色已恢复: ${agentId}`);
    }
  } catch (error) {
    console.error(`恢复线段颜色失败 (${agentId}):`, error);
  }
};

// 清除所有线段的选中状态
const clearAllLineHighlights = () => {
  try {
    originalLineColors.forEach((originalColor, agentId) => {
      restoreInstanceLineColor(agentId);
    });
    currentSelectedAgentId = null;
    console.log('已清除所有线段高亮');
  } catch (error) {
    console.error('清除线段高亮失败:', error);
  }
};

// 处理来自LeftPanel的实例选择事件
const handleInstanceSelectFromPanel = (instance) => {
  console.log('从左侧面板选择了实例:', instance);
  
  // 兼容字符串或对象的事件参数，统一解析为agentId
  const agentId = typeof instance === 'string'
    ? instance
    : (instance ? (instance.agentId || instance.key) : null);
  const agentType = typeof instance === 'object' && instance ? instance.agentType : '';
  
  // 如果有之前选中的实例，先恢复其线段和POI点颜色
  if (currentSelectedAgentId && currentSelectedAgentId !== agentId) {
    restoreInstanceLineColor(currentSelectedAgentId);
    restoreInstancePoiColor(currentSelectedAgentId);
  }
  
  // 如果选中了新的实例
  if (agentId) {
    if (agentType !== 'Build' && agentType !== 'Elevation') {
      highlightInstanceLine(agentId);
      highlightInstancePoi(agentId);
    }
    currentSelectedAgentId = agentId;
    
    // 场景实体、建筑模型点击时定位到POI点
    if (typeof instance === 'object' && instance && (instance.agentType === 'Scene' || instance.agentType === 'Build')) {
      flyToPoiLocation(agentId);
    }
    if (agentType === 'Elevation') {
      const bounds = getElevationAssetBounds(instance.elevationData);
      if (bounds && window.$viewer && typeof Cesium !== 'undefined') {
        window.$viewer.camera.flyTo({
          destination: Cesium.Rectangle.fromDegrees(
            bounds.minLongitude,
            bounds.minLatitude,
            bounds.maxLongitude,
            bounds.maxLatitude
          ),
          duration: 0.8
        });
      }
    }
  } else {
    // 如果取消选中（agentId为null或undefined）
    clearAllLineHighlights();
    clearAllPoiHighlights();
  }
  
  // 建筑不涉及实例标牌显示
  if (agentType !== 'Build' && agentType !== 'Elevation') {
    toggleLabelDisplay(agentId);
  } else {
    hideCurrentLabel();
  }
};

// 暴露方法供外部调用（如果需要）
defineExpose({
  toggleReviewMode,
  toggleLabelDisplay,
  hideCurrentLabel,
  switchTerrainType,
  loadTerrainData,
  configureTerrainSettings
});

// 获取模型经纬度信息（容错增强，避免访问 boundingSphere）
const getModelsLongitudeLatitude = (models) => {
  const results = [];
  const now = Cesium.JulianDate.now();
  for (const model of models) {
    if (!model) continue;
    try {
      // 优先使用 Entity.position（稳定）
      if (model.position && typeof model.position.getValue === 'function') {
        const pos = model.position.getValue(now);
        if (pos) {
          const cartographic = Cesium.Cartographic.fromCartesian(pos);
          results.push({
            longitude: Cesium.Math.toDegrees(cartographic.longitude),
            latitude: Cesium.Math.toDegrees(cartographic.latitude)
          });
          continue;
        }
      }
      // 使用 modelMatrix 提取位置（适用于 Primitive/Model）
      if (model.modelMatrix && Cesium.Matrix4) {
        const translation = Cesium.Matrix4.getTranslation(model.modelMatrix, new Cesium.Cartesian3());
        if (translation) {
          const cartographic = Cesium.Cartographic.fromCartesian(translation);
          results.push({
            longitude: Cesium.Math.toDegrees(cartographic.longitude),
            latitude: Cesium.Math.toDegrees(cartographic.latitude)
          });
          continue;
        }
      }
      // 某些对象可能具备 _boundingSphere（仅在存在时使用，不读取 boundingSphere）
      if (model._boundingSphere && model._boundingSphere.center) {
        const cartographic = Cesium.Cartographic.fromCartesian(model._boundingSphere.center);
        results.push({
          longitude: Cesium.Math.toDegrees(cartographic.longitude),
          latitude: Cesium.Math.toDegrees(cartographic.latitude)
        });
        continue;
      }
    } catch (e) {
      // 降低日志噪音，避免频繁打印
      console.debug('位置计算失败，忽略该模型', e);
    }
  }

  // 若未获取到任何位置，尝试从全局实体集合回退
  if (results.length === 0 && window.$viewer) {
    const entities = window.$viewer.entities?.values || [];
    for (const entity of entities) {
      try {
        const pos = entity.position?.getValue?.(now);
        if (pos) {
          const cartographic = Cesium.Cartographic.fromCartesian(pos);
          results.push({
            longitude: Cesium.Math.toDegrees(cartographic.longitude),
            latitude: Cesium.Math.toDegrees(cartographic.latitude)
          });
        }
      } catch (e) {
        // 忽略单个实体错误
        console.debug('实体位置计算失败，忽略该实体', e);
      }
    }
  }
  return results;
};

// 缩放到模型位置（增加回退）
const zoomToModels = (models, viewer) => {
  let locations = getModelsLongitudeLatitude(models);  // 尝试从模型获取经纬度坐标
  if (!locations || locations.length === 0) {
    console.warn('未获取到模型位置，尝试从实体集合回退');
    const now = Cesium.JulianDate.now();
    const entities = viewer?.entities?.values || [];
    locations = entities.map(e => {
      const pos = e.position?.getValue?.(now);
      if (!pos) return null;
      const cartographic = Cesium.Cartographic.fromCartesian(pos);
      return {
        longitude: Cesium.Math.toDegrees(cartographic.longitude),
        latitude: Cesium.Math.toDegrees(cartographic.latitude)
      };
    }).filter(Boolean);
  }
  if (!locations || locations.length === 0) {
    console.warn('未获取到任何位置，使用默认复位位置');
    viewer.camera.flyTo({
      destination: Cesium.Cartesian3.fromDegrees(124.571, 52.960, 5000000),
      orientation: { heading: Cesium.Math.toRadians(0), pitch: Cesium.Math.toRadians(-90), roll: 0 },
      duration: 2,
    });
    return;
  }
  console.log(locations, 'locations');
  zoomTo(locations, viewer);  // 执行 zoomTo 方法
};

// 飞行到指定位置
const zoomTo = (locations, viewer) => {
  if (!locations || locations.length === 0) {
    console.error("经纬度列表为空，无法计算视角");
    return;
  }

  // 获取最小和最大经纬度
  const { minLongitude, maxLongitude, minLatitude, maxLatitude } = locations.reduce(
    (acc, { longitude, latitude }) => {
      acc.minLongitude = Math.min(acc.minLongitude, longitude);
      acc.maxLongitude = Math.max(acc.maxLongitude, longitude);
      acc.minLatitude = Math.min(acc.minLatitude, latitude);
      acc.maxLatitude = Math.max(acc.maxLatitude, latitude);
      return acc;
    },
    {
      minLongitude: locations[0].longitude,
      maxLongitude: locations[0].longitude,
      minLatitude: locations[0].latitude,
      maxLatitude: locations[0].latitude
    }
  );

  // 计算包围盒中心点的经纬度
  const centerLongitude = (minLongitude + maxLongitude) / 2;
  const centerLatitude = (minLatitude + maxLatitude) / 2;

  // 计算经纬度之间的最大距离，用于估算相机的高度
  const maxDistance = Cesium.Cartesian3.distance(
    Cesium.Cartesian3.fromDegrees(minLongitude, minLatitude),
    Cesium.Cartesian3.fromDegrees(maxLongitude, maxLatitude)
  );

  // 通过最大距离来估算相机的高度，确保模型全部显示
  // 修复单个实体时高度为0导致钻入地底的问题
  let height;
  if (maxDistance === 0 || locations.length === 1) {
    // 单个实体时，设置合理的默认高度（5000米）
    height = 5000;
  } else {
    // 多个实体时，使用原有逻辑
    height = maxDistance * 2;
    // 确保最小高度不低于1000米
    height = Math.max(height, 1000);
  }

  // 设置相机飞行到包围盒中心，并调整视角
  viewer.camera.flyTo({
    destination: Cesium.Cartesian3.fromDegrees(centerLongitude, centerLatitude, height),
    orientation: {
      heading: Cesium.Math.toRadians(0),  // 朝向东
      pitch: Cesium.Math.toRadians(-90),  // 俯视
      roll: 0,
    },
    duration: 2, // 飞行时间
  });
};

/**
 * 等待所有运行中的实例对应的模型加载完成并至少渲染一帧
 * - 检查 store.getters.getRunningTreeAgentData 的 key 是否都在 primitiveModel 中
 * - 等待一帧 postRender，确保包围球等派生属性就绪
 */
const waitForAllInstancesLoaded = async ({ maxWaitMs = 8000, pollIntervalMs = 200 } = {}) => {
  try {
    if (!window.$viewer) return;

    const start = Date.now();
    const primitiveModel = store.getters.getPrimitiveModel;

    const getRunningKeys = () => {
      const arr = store.getters.getRunningTreeAgentData || [];
      return Array.isArray(arr) ? arr.map(a => a.key || a.agentKey || a.agentId).filter(Boolean) : [];
    };

    // 等待所有运行实例的模型进入 primitiveModel
    while (Date.now() - start < maxWaitMs) {
      const keys = getRunningKeys();
      if (keys.length === 0) {
        await new Promise(r => setTimeout(r, pollIntervalMs));
        continue;
      }
      const allPresent = keys.every(k => primitiveModel.get(k));
      if (allPresent) break;
      await new Promise(r => setTimeout(r, pollIntervalMs));
    }

    // 再等待一帧渲染，确保几何信息已计算
    await new Promise(resolve => {
      const handler = () => {
        window.$viewer.scene.postRender.removeEventListener(handler);
        resolve();
      };
      window.$viewer.scene.postRender.addEventListener(handler);
    });
  } catch (e) {
    console.warn('等待实例加载就绪发生异常，继续执行复位', e);
  }
};

const destroyCesiumViewer = () => {
  const viewer = window.$viewer
  if (!viewer) return
  try {
    viewer.clock.shouldAnimate = false
  } catch (e) {
    console.warn('停止 Cesium clock 失败: ', e)
  }
  try {
    if (typeof viewer.isDestroyed === 'function' && viewer.isDestroyed()) {
      window.$viewer = null
      return
    }
  } catch (e) {
    console.warn('检测 Cesium isDestroyed 失败: ', e)
  }
  try {
    viewer.destroy()
  } catch (e) {
    console.warn('Cesium destroy 失败: ', e)
  } finally {
    window.$viewer = null
  }
}

</script>

<style>
.drawer-container {
  position: relative;
  height: 100vh;
  display: flex;
}

.situation-page {
  width: 100%;
  height: 100vh;
  position: relative;
  transition: all 0.3s ease;
  overflow: hidden; /* 防止内容溢出 */
}

/* 当AI面板打开时的样式 */
.situation-page.ai-panel-open {
  width: calc(100vw - 400px); /* 减去AI面板的宽度 */
}

.ui-container {
  position: absolute;
  top: 0;
  left: 0;
  width: 100%;
  height: 100%;
  pointer-events: none; /* 允许点击穿透到地图 */
}

.ui-container > * {
  pointer-events: auto; /* 恢复UI元素的交互 */
}

#cesiumContainer {
  width: 100%;
  height: 100vh;
  transition: width 0.3s ease;
}

/* 支持动画过渡效果 */
.situation-page .left-panel-container {
  transition: transform 0.3s ease;
}

.cesium-viewer-bottom {
  display: none !important;
}

.review-control-bar {
  min-width: 600px;
}

.map-fps-overlay {
  position: absolute;
  right: 12px;
  padding: 6px 10px;
  border-radius: 8px;
  background: rgba(0, 0, 0, 0.55);
  color: #e5e7eb;
  font-size: 12px;
  line-height: 1;
  z-index: 20;
  pointer-events: none;
  font-variant-numeric: tabular-nums;
}

.map-fps-overlay-low {
  background: rgba(185, 28, 28, 0.75);
  color: #fff;
}

</style>
