<template>
  <div>
    <socketRequest
      ref="socketRequestRef"
      v-if="socketUrl"
      :socket-url="socketUrl"
      :runtime-record-sig="runtimeRecordSig"
    />
  <div v-show="isShowIntelligenceVersion === ''" class="top-control-bar">
    <!-- 左侧功能区：模式切换和态势线显示选项 -->
    <div class="left-function-area rounded-lg">
      <div class="flex items-center space-x-2 whitespace-nowrap h-full">
        <button class="daisy-btn daisy-btn-circle daisy-btn-warning" @click="handleGoBack">
          <!-- 返回按钮 -->
          <i class="fa-solid fa-arrow-left"  title="返回"></i>
        </button>
        <!-- 模式切换按钮组 -->
        <div class="daisy-join">
          <button class="daisy-btn daisy-join-item" 
            :class="{ 'daisy-btn-primary': currentMode === 'edit'}"
            :disabled="isRunning === 'Running' || !hasEditPermission"
            @click="switchMode('edit')">编辑模式</button>
          <button class="daisy-btn daisy-join-item " :class="{ 'daisy-btn-primary': currentMode === 'run' }"
            @click="switchMode('run')">运行模式</button>
        </div>
        <!-- <operateFunctionUpdateCesiumEntity v-if="currentMode === 'edit'" :simulationId="route.query.simulationSig" /> -->
        <!-- 运行模式下的指示器 -->
        <div v-if="currentMode === 'run'" class="flex items-center">
          <div>仿真步长:{{ simulationStep.toFixed(2) }}ms</div>
          <div class="ml-1">物理步长:{{ physicalStep.toFixed(2) }}ms</div>
        </div>

        <!-- 态势线显示选项 -->
        <div v-if="currentMode === 'run'" class="situation-line-options">
          <a-popover placement="bottomLeft" trigger="click">
            <template #content>
              <div tabindex="0" style="height: 240px;overflow-y: auto;">
                <div class="form-control mb-2">
                  <label class="daisy-label cursor-pointer flex items-center gap-2">
                    <input
                      type="checkbox"
                      class="daisy-checkbox"
                      :checked="showStereoPerceptionDomain"
                      @change="handleStereoPerceptionDomainChange"
                    />
                    <div class="flex items-center">
                      <span class="daisy-label-text">立体感知域</span>
                    </div>
                  </label>
                </div>
                <div class="grid grid-cols-2 gap-2">
                  <div v-for="item in linesTypeList" :key="item.value" style="ml-2" class="form-control">
                    <label class="daisy-label cursor-pointer flex items-center gap-2">
                      <input type="checkbox" class="daisy-checkbox" 
                        :checked="selectShowLinesType.includes(item.value)"
                        @change="(e) => handleCheckboxChange(e, item.value)" />
                      <div class="flex items-center">
                        <span class="daisy-label-text">{{ item.label }}</span>
                        <div v-if="item.color" class="ml-1" :style="getColorStyle(item)"></div>
                      </div>
                    </label>
                  </div>
                </div>
              </div>
            </template>
            <div>
              <button @click="handleShowLineTypeManage" class="daisy-btn daisy-btn-sm daisy-btn-circle ">
                <i class="fa-solid fa-chart-line" title="态势线管理"></i>
              </button>
            </div>
          </a-popover>
        </div>
      </div>
    </div>

    <!-- 中央控制区：仿真控制（只在运行模式下显示） -->
    <div v-if="currentMode === 'run'" class="central-control-area rounded-lg">
      <div v-if="simulationServiceDown" class="simulation-control">
        <div class="daisy-alert daisy-alert-error">
          <span>{{ simulationServiceDownMessage || '无法连接仿真服务，请检查后台服务或刷新页面' }}</span>
        </div>
      </div>
      <div v-else class="simulation-control">
        <button v-if="isRunning === 'Unstart' || isRunning === 'Paused' || isRunning === 'Finished'" class="daisy-btn font-bold daisy-btn-primary"
          @click="toggleRunState">
          <i class="fa-solid fa-play"></i>
          启动
        </button>
        <button v-else class="daisy-btn font-bold daisy-btn-warning" @click="toggleRunState">
          <i class="fa-solid fa-pause"></i>
          暂停
        </button>
        <button class="daisy-btn daisy-btn-md ml-2 h-[38px] font-bold daisy-btn-error" v-if="isRunning !== 'Unstart' && isRunning !== 'Finished'"
          @click="handleStopSimulation">
          <i class="fa-solid fa-stop" v-if="isRunning === 'Running'"></i>
          停止
        </button>

        <div class="ml-2" v-show="isRunning !== 'Unstart' && isRunning !== 'Finished'">
          <select class="daisy-select daisy-select-bordered h-[38px] w-full" title="仿真倍速调整" v-model="speedFactor"
            @change="changeSpeed(speedFactor)">
            <option value="1">x1</option>
            <option value="5">x5</option>
            <option value="10">x10</option>
            <option value="20">x20</option>
            <option value="50">x50</option>
          </select>
        </div>

        <div v-if="isRunning !== 'Unstart' && route.query.doeConfigSig && isRunning !== 'Finished'" class="ml-2">
          <select class="daisy-select daisy-select-bordered h-[38px]" v-model="selectedRunName"
            @change="handleChangeRunName">
            <option disabled value="">选择运行名称</option>
            <option v-for="item in recordIpsList" :key="item.recordSig" :value="item.recordSig">{{ item.recordName }}
            </option>
          </select>
        </div>

        <label
          class="ml-2 flex cursor-pointer items-center gap-2 whitespace-nowrap text-xs"
          title="开启后保存本次 Tacview ACMI 回放文件，会持续占用磁盘空间"
        >
          <input
            data-testid="tacview-recording-toggle"
            type="checkbox"
            class="daisy-toggle daisy-toggle-primary daisy-toggle-sm"
            :checked="tacviewRecordingEnabled"
            :disabled="isTacviewBusy"
            @change="handleTacviewRecordingChange"
          />
          <span>{{ tacviewRecordingActive ? '正在保存 Tacview 回放' : '保存 Tacview 回放' }}</span>
        </label>

        <div v-if="tacviewConnectAddress" class="ml-2 flex items-center gap-1 whitespace-nowrap text-xs">
          <span title="Tacview实时遥测连接地址">Tacview {{ tacviewConnectAddress }}</span>
          <button
            type="button"
            class="daisy-btn daisy-btn-circle daisy-btn-ghost daisy-btn-xs"
            title="复制Tacview连接地址"
            @click="copyTacviewConnectAddress"
          >
            <i class="fa-regular fa-copy"></i>
          </button>
        </div>

      </div>
    </div>

    <!-- 右侧功能区 -->
    <div class="right-function-area">
      <right-tool-bar @zoom-in="handleZoomInFromRight" @zoom-out="handleZoomOutFromRight" @reset="handleResetFromRight"
        @toggle-measure="handleToggleMeasureFromRight" @search-coordinate="handleSearchCoordinateFromRight"
        @toggle-system-config="handleToggleSystemConfigFromRight" @participant-change="handleParticipantChangeFromRight"
        @layer-change="handleLayerChangeFromRight" />
    </div>

    <!-- 启动进度模态框 -->
    <dialog id="progressModal" class="daisy-modal" :class="{ 'daisy-modal-open': showProgressModal }">
      <div class="daisy-modal-box">
        <h3 class="daisy-font-bold daisy-text-lg">{{ operationType === 'start' ? '正在启动仿真' : operationType === 'stop' ? '正在停止仿真' : '正在处理' }}</h3>
        <div class="daisy-py-4">
          <progress class="daisy-progress daisy-progress-primary daisy-w-full" :value="progressValue"
            max="100"></progress>
          <p class="daisy-text-center daisy-mt-2">{{ '总进度：' + progressValue + '%' }}</p>
          <p class="daisy-mt-2 daisy-text-center daisy-text-sm daisy-text-slate-600 gaea-dark:daisy-text-slate-300">
            {{ progressText }}
          </p>
          <div v-if="progressList.length > 0" class="daisy-mt-4 daisy-max-h-60 daisy-space-y-2 daisy-overflow-y-auto">
            <div
              v-for="(item, index) in progressList"
              :key="`${item.status || 'info'}-${index}-${item.progress}`"
              class="daisy-rounded-lg daisy-border daisy-p-3"
              :class="{
                'daisy-border-blue-200 daisy-bg-blue-50 gaea-dark:daisy-border-blue-700 gaea-dark:daisy-bg-blue-900': item.status !== 'success' && item.status !== 'error',
                'daisy-border-green-200 daisy-bg-green-50 gaea-dark:daisy-border-green-700 gaea-dark:daisy-bg-green-900': item.status === 'success',
                'daisy-border-red-200 daisy-bg-red-50 gaea-dark:daisy-border-red-700 gaea-dark:daisy-bg-red-900': item.status === 'error'
              }">
              <div class="daisy-flex daisy-items-center">
                <div v-if="item.status === 'success'" class="daisy-mr-2 daisy-text-green-600 gaea-dark:daisy-text-green-400">
                  <i class="fas fa-check-circle"></i>
                </div>
                <div v-else-if="item.status === 'error'" class="daisy-mr-2 daisy-text-red-600 gaea-dark:daisy-text-red-400">
                  <i class="fas fa-circle-exclamation"></i>
                </div>
                <div v-else class="daisy-mr-2 daisy-text-blue-600 gaea-dark:daisy-text-blue-400">
                  <i class="fas fa-circle-info"></i>
                </div>
                <p class="daisy-font-medium">{{ item.progress }}</p>
              </div>
            </div>
          </div>
        </div>
      </div>
    </dialog>
  </div>
  </div>
</template>

<script setup>
import { ref, defineEmits, defineProps, onMounted, onUnmounted, watch, toRefs, computed } from 'vue';
import RightToolBar from './RightToolBar.vue';
import { pauseSimulation, findUserByToken, updateUser, resumeSimulation,progressCtrlRest,getPrgCtrl,startSimulation } from '../../utils/cesium'
import { useRoute, useRouter } from 'vue-router';
import { message } from 'ant-design-vue';
import { useStore } from 'vuex';
import socketRequest from '../../views/socketRequest.vue';
import { closeWebsocket as _closeWebsocket } from '../../assets/js/socket'
import { getReviewPrgCtrl, progressReviewCtrl } from '../../utils/agent89.js'
import { hasUsableRuntimeContainerStatus } from '../../utils/runtimeContainerStatus.js';
import {
  buildTacviewAuthorizationHeaders,
  formatTacviewConnectAddress
} from '../../utils/tacviewConnection.js'
// import operateFunctionUpdateCesiumEntity from '../../components/cesiumVue/operateFunction_updateCesiumEntity.vue'

// 注释掉未使用的导入
// import deepCopy from '/public/js/deepCopy.js';//深拷贝

const store = useStore();
const route = useRoute();
const router = useRouter();
let isMineScenario = ref()
const isSimulationTagOne = computed(() => route.query.simulationTag === '1' || route.query.simulationTag === 1)
const isAdmin = computed(() => {
  const rn = store.getters.getUserPermission
  return rn && ['管理员','超级管理员'].includes(String(rn).trim())
})
const hasEditPermission = computed(() => {
  if (isSimulationTagOne.value) {
    return !!isAdmin.value
  }
  return !!isMineScenario.value
})
const simulationServiceDown = computed(() => store.getters.getSimulationServiceDown)
const simulationServiceDownMessage = computed(() => store.getters.getSimulationServiceDownMessage)
// 定义props
const props = defineProps({
  showDebugMode: {
    type: Boolean,
    default: false
  },
  currentModes: {
    type: String,
    default: 'edit'
  },
  recordIpList: {
    type: Array,
    default: () => []
  },
  tacviewScenarioSnapshot: {
    type: Array,
    default: () => []
  },
  runningType: {
    type: String,
    default: 'Unstart'
  },
  clickEntityId: {
    type: String,
    default: ''
  }
});
let isShowIntelligenceVersion = toRefs(props).clickEntityId;
let recordIpsList = ref([]);
// 添加启动进度相关状态变量
let showProgressModal = ref(false); // 是否显示进度模态框
let progressValue = ref(0); // 进度值
let progressText = ref('正在处理...'); // 进度文本
let progressList = ref([]); // 进度列表
let operationType = ref(''); // 操作类型：'start' 或 'stop'

// 自动进度相关变量
let lastProgressUpdateTime = ref(0); // 上次进度更新时间
let progressCheckTimer = null; // 检查进度是否停滞的定时器
let autoProgressTimer = null; // 自动增加进度的定时器

let linesTypeList = ref([
  // {
  //   value: '0',
  //   label: '未定义'
  // },
  {
    value: '1',
    label: '回波',
    color: '#00695C' // 深绿色 - 回波范围线
  }, {
    value: '2',
    label: '干扰',
    color: '#455A64' // 深灰色
  }, {
    value: '3',
    label: '压制',
    color: '#F57F17' // 深黄色 - 压制范围线
  }, {
    value: '4',
    label: '激光烧蚀',
    color: '#4A0072' // 深紫色 - 激光烧蚀
  }, {
    value: '5',
    label: '振动',
    color: '#37474F' // 深灰色 - 振动
  }, {
    value: '6',
    label: '微波烧蚀',
    color: '#7B1FA2' // 栗色 - 微波烧蚀
  }, {
    value: '7',
    label: '激波',
    color: '#5D4037' // 深棕色 - 激波
  }, {
    value: '8',
    label: '感知',
    color: '#E65100' // 橙色 - 感知探测线
  }, {
    value: '9',
    label: '爆炸',
    color: '#AD1457' // 深粉色 - 爆炸范围线
  }, {
    value: '253',
    label: '空间覆盖',
    color: '#0D47A1' // 海军蓝 - 空间覆盖
  }, {
    value: '254',
    label: '通信',
    color: '#4B830D' // 橄榄绿 - 通信
  }, {
    value: '255',
    label: '红外辐射',
    color: '#B71C1C' // 砖红色 - 红外辐射
  }, {
    value: '10',
    label: '初始路径线',
    color: '#0033A0' // 深蓝色 - 路径线
  }, {
    value: '11',
    label: '历史轨迹线',
    color: '#6A1B9A' // 紫色 - 运动轨迹线
  },
  // {
  //     value: '12',
  //     label: '威胁轴线',
  //     color: 'red'
  // }, 
  {
    value: '13',
    label: '数据链路线',
    color: '#00838F', // 青色 - 数据链路线
    type: 'dashed'
  }, {
    value: '14',
    label: '目标线',
    color: '#B71C1C' // 红色 - 目标线
  }, {
    value: '15',
    label: '威胁线',
    color: '#5D4037' // 棕色 - 威胁线
  }
  // ,{
  //     value: '16',
  //     label: '友军线',
  //     color:'blue'
  // }
  , {
    value: '17',
    label: '预测轨迹线',
    color: '#BF360C' // 暗橙色 - 预测轨迹线
  }, {
    value: '18',
    label: '路径冲突线',
    color: '#8B0000' // 暗红色 - 路径冲突线
  }, {
    value: '19',
    label: '增益',
    color: '#1B5E20' // 暗绿色 - 增益
  },
  {
    value: '20',
    label: '损失增益',
    color: '#006064' // 暗青色 - 损失增益
  }, {
    value: '21',
    label: '损失后功率',
    color: '#4A148C' // 暗紫色 - 损失后功率
  }
])

const emit = defineEmits([
  'modeChange',
  'runningStateChange',
  'speedChange',
  'runNameChange',
  'zoomIn',
  'zoomOut',
  'resetView',
  'toggleMeasure',
  'searchCoordinate',
  'toggleSystemConfig',
  'participantChange',
  'layerChange',
  'startSSEConnection',
  'closeSSEConnection',
  'clearCesiumEntities',
  'hanldeGetSimulationById'
]);

// 引用socketRequest组件
const socketRequestRef = ref(null);

// 状态变量
// 使用父组件传入的当前模式作为初始值，避免依赖路由参数
const currentMode = ref(props.currentModes || 'edit')
let isRunning = ref('Unstart');
let speedFactor = ref('1');
const DEFAULT_SPEED_FACTOR = '1';
let syncedSpeedRecordSig = '';
let speedRequestRevision = 0;
let selectedRunName = ref('');
let simulationStep = ref(100);
let physicalStep = ref(10);
let stepSizeTimeData = ref({}); // 步长时间数据
let selectShowLinesType = ref([]); // 添加缺失的变量
let socketUrl = ref('');
let runtimeRecordSig = ref('');
let isManualChange = ref(false); // 添加标志避免重复处理
let isStopping = ref(false);

const normalizeSpeedFactor = (value) => {
  const numericValue = Number(value);
  return Number.isFinite(numericValue) ? String(numericValue) : DEFAULT_SPEED_FACTOR;
};

const resetSpeedFactor = () => {
  speedFactor.value = DEFAULT_SPEED_FACTOR;
  syncedSpeedRecordSig = '';
  speedRequestRevision += 1;
};
const showStereoPerceptionDomain = computed(() => store.getters.getShowStereoPerceptionDomain);
const STEREO_PERCEPTION_ON_FLAG = '__STEREO_PERCEPTION_DOMAIN_ON__';
const STEREO_PERCEPTION_OFF_FLAG = '__STEREO_PERCEPTION_DOMAIN_OFF__';
const TACVIEW_CONTROL_DEFAULT_URL = 'http://127.0.0.1:42673';
const TACVIEW_CONTROL_DEFAULT_PORT = '42673';
const TACVIEW_LISTEN_DEFAULT = '0.0.0.0:42674';
const tacviewControlUrl = ref('');
const tacviewListenAddress = ref('');
const tacviewStatus = ref(null);
const tacviewError = ref('');
const tacviewState = ref('idle');
const isTacviewBusy = ref(false);
const tacviewRecordingEnabled = ref(false);
const tacviewRecordingActive = computed(() => tacviewStatus.value?.outputFileActive === true);
const tacviewConnectAddress = computed(() => formatTacviewConnectAddress(
  tacviewStatus.value || {},
  typeof window === 'undefined' ? '' : window.location?.hostname
));
let tacviewStatusTimer = null;
let tacviewAutoTimer = null;
let tacviewAutoAttemptRecordSig = '';
let tacviewAutoAttemptAt = 0;

const getWindowConfigValue = (key, fallback = '') => {
  if (typeof window === 'undefined') return fallback;
  const runtimeConfig = window.tacviewRuntimeConfig || {};
  const runtimeAliases = {
    tacviewBridgeControlUrl: ['tacviewBridgeControlUrl', 'bridgeControlUrl', 'controlUrl'],
    tacviewListenAddress: ['tacviewListenAddress', 'listenAddress'],
    tacviewAutoConnectEnabled: ['tacviewAutoConnectEnabled', 'autoConnectEnabled']
  };
  for (const alias of runtimeAliases[key] || []) {
    const runtimeValue = runtimeConfig[alias];
    if (runtimeValue !== undefined && runtimeValue !== null && runtimeValue !== '') {
      return String(runtimeValue);
    }
  }
  const value = window[key];
  return value === undefined || value === null || value === '' ? fallback : String(value);
};

const normalizeUrlWithoutTrailingSlash = (value) => String(value || '').replace(/\/+$/, '');

const getTacviewAutoControlUrl = () => {
  if (typeof window === 'undefined') return TACVIEW_CONTROL_DEFAULT_URL;
  const protocol = window.location?.protocol === 'https:' ? 'https:' : 'http:';
  const hostname = window.location?.hostname || '127.0.0.1';
  return `${protocol}//${hostname}:${TACVIEW_CONTROL_DEFAULT_PORT}`;
};

const resolveTacviewControlUrl = () => {
  const stored = localStorage.getItem('lavicTacviewBridgeControlUrl');
  const configured = String(stored || getWindowConfigValue('tacviewBridgeControlUrl', '')).trim();
  if (!configured || configured.toLowerCase() === 'auto') {
    return getTacviewAutoControlUrl();
  }
  return normalizeUrlWithoutTrailingSlash(
    configured || TACVIEW_CONTROL_DEFAULT_URL
  );
};

const resolveTacviewListenAddress = () => {
  const stored = localStorage.getItem('lavicTacviewListenAddress');
  return stored || getWindowConfigValue('tacviewListenAddress', TACVIEW_LISTEN_DEFAULT);
};

const resolveTacviewAutoConnectEnabled = () => {
  const stored = localStorage.getItem('lavicTacviewAutoConnectEnabled');
  const configured = stored ?? getWindowConfigValue('tacviewAutoConnectEnabled', 'true');
  return !['false', '0', 'off', 'no'].includes(String(configured).trim().toLowerCase());
};

const getTacviewCampSig = () => {
  const camp = store.getters.getUserCheckCampSig || {};
  return camp.campSig || '';
};

const resolveLavicBaseUrl = () => {
  const configured = getWindowConfigValue('BaseUrl', '');
  if (configured) return configured;
  return `${window.location.protocol}//${window.location.host}/api/v1`;
};

const cleanSimulationLine = (lineTypes) => {
  const list = Array.isArray(lineTypes) ? lineTypes : [];
  return list
    .map(item => String(item))
    .filter(item => item !== STEREO_PERCEPTION_ON_FLAG && item !== STEREO_PERCEPTION_OFF_FLAG);
};

const buildSimulationLinePayload = (lineTypes, stereoEnabled) => {
  const cleaned = cleanSimulationLine(lineTypes);
  if (stereoEnabled) {
    cleaned.push(STEREO_PERCEPTION_ON_FLAG);
  } else {
    cleaned.push(STEREO_PERCEPTION_OFF_FLAG);
  }
  return cleaned;
};

const normalizeRecordSig = (value) => {
  if (value === null || value === undefined) return '';
  return String(value);
};

const getRecordSigFromStore = () => {
  const simulationSig = route.query?.simulationSig;
  if (!simulationSig) return '';
  const map = store.getters.getCurrentRecordSigMap || {};
  return normalizeRecordSig(map[simulationSig]);
};

const getEffectiveRecordSig = () => {
  return (
    normalizeRecordSig(selectedRunName.value) ||
    normalizeRecordSig(route.query?.recordSig) ||
    normalizeRecordSig(recordIpsList.value?.[0]?.recordSig) ||
    getRecordSigFromStore()
  );
};

const waitForEffectiveRecordSig = async (timeoutMs = 3000) => {
  const startTime = Date.now();
  while (Date.now() - startTime < timeoutMs) {
    const sig = getEffectiveRecordSig();
    if (sig) return sig;
    await new Promise(resolve => setTimeout(resolve, 100));
  }
  return '';
};

const syncSelectedRecordSig = (recordSig) => {
  const normalized = normalizeRecordSig(recordSig);
  if (!normalized) return '';
  selectedRunName.value = normalized;
  if (route.query?.simulationSig) {
    store.commit('SET_currentRecordSig', { simulationSig: route.query.simulationSig, recordSig: normalized });
  }
  const recordIp = recordIpsList.value.find(item => normalizeRecordSig(item.recordSig) === normalized);
  if (recordIp) {
    updateWindowGaeaIp(recordIp);
  }
  return normalized;
};

const getReadyRecordSig = async (timeoutMs = 5000) => {
  const recordSig = await waitForEffectiveRecordSig(timeoutMs);
  return syncSelectedRecordSig(recordSig);
};

const clearTacviewStatusTimer = () => {
  if (tacviewStatusTimer) {
    clearInterval(tacviewStatusTimer);
    tacviewStatusTimer = null;
  }
};

const clearTacviewAutoTimer = () => {
  if (tacviewAutoTimer) {
    clearTimeout(tacviewAutoTimer);
    tacviewAutoTimer = null;
  }
};

const getTacviewSessionStatus = async (recordSig = getEffectiveRecordSig()) => {
  if (!tacviewControlUrl.value) {
    tacviewControlUrl.value = resolveTacviewControlUrl();
  }
  const response = await fetch(`${tacviewControlUrl.value}/api/sessions`, {
    method: 'GET',
    headers: buildTacviewAuthorizationHeaders(sessionStorage.getItem('token')),
    cache: 'no-store'
  });
  if (!response.ok) {
    throw new Error(`Tacview桥接状态获取失败: ${response.status}`);
  }
  const data = await response.json();
  const sessions = Array.isArray(data.sessions) ? data.sessions : [];
  return sessions.find(item => String(item.recordSig || '') === String(recordSig || '')) || null;
};

const copyTacviewConnectAddress = async () => {
  const address = tacviewConnectAddress.value;
  if (!address) return;
  let textarea = null;
  try {
    if (navigator.clipboard?.writeText) {
      await navigator.clipboard.writeText(address);
    } else {
      textarea = document.createElement('textarea');
      textarea.value = address;
      textarea.setAttribute('readonly', '');
      textarea.style.position = 'fixed';
      textarea.style.opacity = '0';
      document.body.appendChild(textarea);
      textarea.select();
      if (!document.execCommand('copy')) throw new Error('copy failed');
    }
    message.success(`已复制Tacview地址：${address}`);
  } catch {
    message.error(`复制失败，请手动使用：${address}`);
  } finally {
    textarea?.remove();
  }
};

const refreshTacviewStatus = async () => {
  try {
    const status = await getTacviewSessionStatus();
    tacviewStatus.value = status;
    if (status) {
      tacviewState.value = 'connected';
      tacviewError.value = status.lastError || '';
    } else if (!isTacviewBusy.value) {
      tacviewState.value = 'idle';
      tacviewError.value = '';
    }
  } catch (error) {
    tacviewError.value = error?.message || 'Tacview桥接工具不可用';
    if (tacviewState.value === 'connected') {
      tacviewState.value = 'error';
    }
  }
};

const startTacviewStatusPolling = () => {
  clearTacviewStatusTimer();
  tacviewStatusTimer = setInterval(() => {
    refreshTacviewStatus();
  }, 3000);
};

const buildTacviewScenarioSnapshotPayload = (recordSig = getEffectiveRecordSig()) => ({
  recordSig,
  simulationSig: route.query?.simulationSig || '',
  title: route.query?.simulationName || route.query?.scenarioName || route.query?.name || recordSig,
  objects: Array.isArray(props.tacviewScenarioSnapshot) ? props.tacviewScenarioSnapshot : []
});

const postTacviewScenarioSnapshot = async (recordSig = getEffectiveRecordSig()) => {
  if (!tacviewControlUrl.value) {
    tacviewControlUrl.value = resolveTacviewControlUrl();
  }
  const snapshot = buildTacviewScenarioSnapshotPayload(recordSig);
  if (!recordSig || snapshot.objects.length === 0) return false;

  const controller = new AbortController();
  const timeoutId = setTimeout(() => controller.abort(), 2500);
  try {
    const response = await fetch(`${tacviewControlUrl.value}/api/sessions/snapshot`, {
      method: 'POST',
      headers: buildTacviewAuthorizationHeaders(sessionStorage.getItem('token'), {
        'Content-Type': 'application/json'
      }),
      signal: controller.signal,
      body: JSON.stringify(snapshot)
    });
    const data = await response.json().catch(() => ({}));
    if (!response.ok || data.error) {
      throw new Error(data.error || `Tacview snapshot sync failed: ${response.status}`);
    }
    console.info('[Tacview] scenario snapshot synced', {
      recordSig,
      objects: snapshot.objects.length
    });
    return true;
  } catch (error) {
    console.info('[Tacview] scenario snapshot sync skipped', {
      recordSig,
      reason: error?.message || String(error)
    });
    return false;
  } finally {
    clearTimeout(timeoutId);
  }
};

const startTacviewBridgeSilently = async () => {
  const recordSig = await waitForEffectiveRecordSig(5000);
  if (!recordSig) return false;

  const token = sessionStorage.getItem('token') || '';
  if (!token) return false;

  tacviewControlUrl.value = resolveTacviewControlUrl();
  tacviewListenAddress.value = resolveTacviewListenAddress();
  isTacviewBusy.value = true;
  tacviewError.value = '';

  const controller = new AbortController();
  const timeoutId = setTimeout(() => controller.abort(), 2500);

  try {
    const response = await fetch(`${tacviewControlUrl.value}/api/sessions/start`, {
      method: 'POST',
      headers: buildTacviewAuthorizationHeaders(token, {
        'Content-Type': 'application/json'
      }),
      signal: controller.signal,
      body: JSON.stringify({
        lavicBaseUrl: resolveLavicBaseUrl(),
        recordSig,
        simulationSig: route.query?.simulationSig || '',
        campSig: getTacviewCampSig(),
        token,
        listen: tacviewListenAddress.value,
        acmiFileEnabled: tacviewRecordingEnabled.value,
        title: route.query?.simulationName || route.query?.scenarioName || route.query?.name || recordSig,
        scenarioSnapshot: buildTacviewScenarioSnapshotPayload(recordSig)
      })
    });

    const data = await response.json().catch(() => ({}));
    if (!response.ok || data.error) {
      throw new Error(data.error || `Tacview bridge start failed: ${response.status}`);
    }

    tacviewStatus.value = data;
    tacviewState.value = 'connected';
    tacviewError.value = '';
    console.info('[Tacview] bridge auto connected', {
      controlUrl: tacviewControlUrl.value,
      listen: tacviewListenAddress.value,
      recordSig
    });
    postTacviewScenarioSnapshot(recordSig);
    startTacviewStatusPolling();
    return true;
  } catch (error) {
    tacviewState.value = 'idle';
    tacviewStatus.value = null;
    tacviewError.value = '';
    console.info('[Tacview] bridge unavailable, skip auto connect', {
      controlUrl: tacviewControlUrl.value,
      listen: tacviewListenAddress.value,
      recordSig,
      reason: error?.message || String(error)
    });
    return false;
  } finally {
    clearTimeout(timeoutId);
    isTacviewBusy.value = false;
  }
};

const handleTacviewRecordingChange = async (event) => {
  tacviewRecordingEnabled.value = Boolean(event?.target?.checked);

  if (tacviewState.value !== 'connected') {
    return;
  }

  const restarted = await startTacviewBridgeSilently();
  if (restarted) {
    message.success(tacviewRecordingEnabled.value
      ? '已开始保存 Tacview 回放'
      : '已停止保存 Tacview 回放');
  } else {
    message.warning('Tacview 回放设置将在下次连接时生效');
  }
};

const maybeAutoStartTacviewBridge = async () => {
  if (!resolveTacviewAutoConnectEnabled()) return false;
  if (currentMode.value !== 'run') return false;
  if (isRunning.value === 'Unstart' || isRunning.value === 'Finished') return false;
  if (isTacviewBusy.value) return false;

  const recordSig = await waitForEffectiveRecordSig(5000);
  if (!recordSig) return false;

  const connectedRecordSig = normalizeRecordSig(tacviewStatus.value?.recordSig);
  if (tacviewState.value === 'connected' && connectedRecordSig === recordSig) {
    return true;
  }

  const now = Date.now();
  if (tacviewAutoAttemptRecordSig === recordSig && now - tacviewAutoAttemptAt < 15000) {
    return false;
  }
  tacviewAutoAttemptRecordSig = recordSig;
  tacviewAutoAttemptAt = now;

  return startTacviewBridgeSilently();
};

const scheduleAutoStartTacviewBridge = (delayMs = 800) => {
  clearTacviewAutoTimer();
  tacviewAutoTimer = setTimeout(() => {
    maybeAutoStartTacviewBridge();
  }, delayMs);
};

const resetTacviewBridgeState = () => {
  clearTacviewStatusTimer();
  tacviewState.value = 'idle';
  tacviewStatus.value = null;
  tacviewError.value = '';
};

const MAX_PROGRESS_LOG_ITEMS = 8;

const getSseMessageText = (payload) => {
  if (payload === null || payload === undefined) return '';
  if (typeof payload === 'string') return payload.trim();
  if (typeof payload === 'number' || typeof payload === 'boolean') return String(payload);
  if (Array.isArray(payload)) {
    return payload.map(item => getSseMessageText(item)).filter(Boolean).join('，');
  }
  if (typeof payload !== 'object') return '';

  const candidates = [
    payload.info,
    payload.message,
    payload.msg,
    payload.content,
    payload.detail,
    payload.error,
    payload.reason,
    payload.text
  ];

  for (const candidate of candidates) {
    const text = getSseMessageText(candidate);
    if (text) return text;
  }

  return '';
};

const pushProgressMessage = (text, status = 'info') => {
  const normalizedText = getSseMessageText(text);
  if (!normalizedText) return;

  progressText.value = normalizedText;

  const nextItem = {
    progress: normalizedText,
    status,
    enable: status === 'success'
  };
  const nextList = Array.isArray(progressList.value) ? [...progressList.value] : [];
  const lastItem = nextList[nextList.length - 1];

  if (lastItem && lastItem.progress === nextItem.progress && lastItem.status === nextItem.status) {
    nextList[nextList.length - 1] = nextItem;
  } else {
    nextList.push(nextItem);
  }

  if (nextList.length > MAX_PROGRESS_LOG_ITEMS) {
    nextList.splice(0, nextList.length - MAX_PROGRESS_LOG_ITEMS);
  }

  progressList.value = nextList;
};

const getNormalizedSseType = (payload) => {
  if (!payload || typeof payload !== 'object') return '';
  const rawType = payload.type ?? payload.status ?? payload.state ?? payload.event ?? payload.result;
  return String(rawType || '').trim().toLowerCase();
};

const parseSseMessageBlock = (messageBlock) => {
  const lines = String(messageBlock || '').split('\n');
  const dataLines = [];
  let eventName = '';

  for (const line of lines) {
    if (line.startsWith('event:')) {
      eventName = line.slice(6).trim();
      continue;
    }
    if (line.startsWith('data:')) {
      dataLines.push(line.slice(5).trimStart());
    }
  }

  const rawData = (dataLines.length > 0 ? dataLines.join('\n') : String(messageBlock || '')).trim();
  if (!rawData) return null;

  try {
    const parsedPayload = JSON.parse(rawData);
    if (
      eventName &&
      parsedPayload &&
      typeof parsedPayload === 'object' &&
      !Array.isArray(parsedPayload) &&
      !parsedPayload.type &&
      !parsedPayload.event
    ) {
      return {
        ...parsedPayload,
        event: eventName
      };
    }
    return parsedPayload;
  } catch {
    return {
      type: eventName || '',
      info: rawData
    };
  }
};

const resolveSseMessageState = (payload, options = {}) => {
  const normalizedType = getNormalizedSseType(payload);
  const messageText = getSseMessageText(payload);
  const successTypes = (options.successTypes || []).map(item => String(item).trim().toLowerCase());
  const errorTypes = (options.errorTypes || []).map(item => String(item).trim().toLowerCase());
  const progressTypes = (options.progressTypes || []).map(item => String(item).trim().toLowerCase());
  const successKeywords = options.successKeywords || [];
  const errorKeywords = options.errorKeywords || [];

  if (errorTypes.includes(normalizedType) || /(fail|error|exception|timeout)/.test(normalizedType)) {
    return 'error';
  }
  if (successTypes.includes(normalizedType) || /(success|complete|completed|done|finished)/.test(normalizedType)) {
    return 'success';
  }
  if (progressTypes.includes(normalizedType) || /(step|progress|info|starting|stopping)/.test(normalizedType)) {
    return 'progress';
  }
  if (messageText && errorKeywords.some(keyword => messageText.includes(keyword))) {
    return 'error';
  }
  if (messageText && successKeywords.some(keyword => messageText.includes(keyword))) {
    return 'success';
  }

  return messageText ? 'progress' : 'unknown';
};

const updateProgressFromPayload = (payload) => {
  if (!payload || typeof payload !== 'object' || payload.progress === undefined || payload.progress === null) {
    return;
  }

  const rawProgress = Number(payload.progress);
  if (!Number.isFinite(rawProgress)) {
    return;
  }

  const percentage = rawProgress <= 1 ? rawProgress * 100 : rawProgress;
  const normalizedProgress = Math.max(0, Math.min(100, Math.floor(percentage)));
  updateProgressValue(normalizedProgress);
};

const readSseStream = async (response, options = {}) => {
  if (!response.ok) {
    throw new Error(`HTTP错误 ${response.status}: ${response.statusText}`);
  }

  if (!response.body) {
    throw new Error('ReadableStream不受支持');
  }

  const reader = response.body.getReader();
  const decoder = new TextDecoder();
  let buffer = '';

  const handleMessageBlock = async (messageBlock) => {
    const payload = parseSseMessageBlock(messageBlock);
    if (!payload) {
      return null;
    }

    const messageText = getSseMessageText(payload);
    const state = resolveSseMessageState(payload, options);

    if (state === 'progress') {
      options.onProgress?.(payload, messageText);
    } else if (state === 'success') {
      await options.onSuccess?.(payload, messageText);
      return 'success';
    } else if (state === 'error') {
      await options.onError?.(payload, messageText);
      return 'error';
    } else if (messageText) {
      options.onUnknown?.(payload, messageText);
    }

    return state;
  };

  try {
    while (true) {
      const { value, done } = await reader.read();
      if (done) {
        buffer += decoder.decode().replace(/\r\n/g, '\n').replace(/\r/g, '\n');
        break;
      }

      buffer += decoder.decode(value, { stream: true }).replace(/\r\n/g, '\n').replace(/\r/g, '\n');

      while (buffer.includes('\n\n')) {
        const messageIndex = buffer.indexOf('\n\n');
        const messageBlock = buffer.slice(0, messageIndex).trim();
        buffer = buffer.slice(messageIndex + 2);

        if (!messageBlock) {
          continue;
        }

        const terminalState = await handleMessageBlock(messageBlock);
        if (terminalState === 'success' || terminalState === 'error') {
          try {
            await reader.cancel();
          } catch (error) {
            void error;
          }
          return terminalState;
        }
      }
    }

    const tailMessage = buffer.trim();
    if (tailMessage) {
      return await handleMessageBlock(tailMessage);
    }

    return 'done';
  } finally {
    try {
      reader.releaseLock();
    } catch (error) {
      void error;
    }
  }
};

watch(() => props.recordIpList, (newVal) => {
  const list = Array.isArray(newVal) ? newVal : [];

  if (!hasUsableRuntimeContainerStatus(list)) {
    // 容器状态是发现快照，不是 record 生命周期信号。注册表刷新时的
    // 瞬时空值不能关闭 WebSocket，更不能全量清理感知域/回波。
    // 明确停止、切换 record 和页面卸载都有各自的权威清理入口。
    return;
  }

  recordIpsList.value = list;

  const currentSelected = normalizeRecordSig(selectedRunName.value);
  const storeSelected = getRecordSigFromStore();

  let nextSelected = '';
  if (currentSelected && list.some(item => normalizeRecordSig(item.recordSig) === currentSelected)) {
    nextSelected = currentSelected;
  } else if (storeSelected && list.some(item => normalizeRecordSig(item.recordSig) === storeSelected)) {
    nextSelected = storeSelected;
  } else {
    nextSelected = normalizeRecordSig(list[0]?.recordSig);
  }

  if (nextSelected) {
    selectedRunName.value = nextSelected;
  }

  const recordIp = list.find(item => normalizeRecordSig(item.recordSig) === normalizeRecordSig(selectedRunName.value)) || list[0];
  if (recordIp) {
    updateWindowGaeaIp(recordIp);
  }

  if (route.query?.simulationSig) {
    store.commit('SET_currentRecordSig', { simulationSig: route.query.simulationSig, recordSig: normalizeRecordSig(selectedRunName.value) });
  }

  scheduleAutoStartTacviewBridge();
}, { deep: true })

watch(() => props.runningType, (newVal) => {
  isRunning.value = newVal;
  if (newVal === 'Unstart' || newVal === 'Finished') {
    resetSpeedFactor();
  }
  scheduleAutoStartTacviewBridge();
})

watch(() => props.currentModes, (newVal) => {
  currentMode.value = newVal;
  scheduleAutoStartTacviewBridge();
})

watch(() => props.tacviewScenarioSnapshot, () => {
  const recordSig = getEffectiveRecordSig();
  if (tacviewState.value === 'connected' && recordSig) {
    postTacviewScenarioSnapshot(recordSig);
  }
}, { deep: true })

watch(() => selectShowLinesType.value, (newValue, oldValue) => {
    // 如果是手动修改，跳过watch处理
    if (isManualChange.value) {
        isManualChange.value = false;
        return;
    }
    
    //监听态势线显隐，判断如果newValue比oldValue多，说明有新增的线，反之则为减少的线
    if (newValue.length > oldValue.length) {
        //如果新增线时，比对出新增的数据，调用handleChangeVisableLines函数
        let addValue = newValue.filter(item => !oldValue.includes(item))
        handleChangeVisableLines(addValue, true)
    } else {
        //如果减少线时，比对出减少的数据，调用handleChangeVisableLines函数
        let delValue = oldValue.filter(item => !newValue.includes(item))
        handleChangeVisableLines(delValue, false)
    }
}, { deep: true })

//监听仿真步长和物理步长
watch(() => store.getters.getStepSizeTimeData, (newValue) => {
    stepSizeTimeData.value = newValue
    if (newValue && newValue.stepInterval && newValue.stepDt) {
        // 仿真步长（单位：毫秒）
        simulationStep.value = newValue.stepInterval
        // 物理步长（单位：毫秒）  
        physicalStep.value = newValue.stepDt
    } else {
        // 如果没有数据或数据无效，使用默认值
        simulationStep.value = 100
        physicalStep.value = 10
    }
}, { deep: true })

onMounted(() => {
  tacviewControlUrl.value = resolveTacviewControlUrl();
  tacviewListenAddress.value = resolveTacviewListenAddress();
  if(route.query.isMineScenario === 'true') {
    isMineScenario.value = true
  }else{
    isMineScenario.value = false
  }
  
  // 初始化步长数据
  const currentStepData = store.getters.getStepSizeTimeData
  if (currentStepData && currentStepData.stepInterval && currentStepData.stepDt) {
    stepSizeTimeData.value = currentStepData
    simulationStep.value = currentStepData.stepInterval
    physicalStep.value = currentStepData.stepDt
  }
  syncStereoPerceptionDomainVisibility();

  // 如果页面加载时状态是Starting，则重新建立SSE连接
  if (route.query.simulationStatus === 'Starting' && route.query.recordSig) {
    handleStartSimulation(route.query.recordSig);
  }
  scheduleAutoStartTacviewBridge(1200);
});

// 组件销毁时清理定时器和事件监听器
onUnmounted(() => {
  if (debounceTimer) {
    clearTimeout(debounceTimer);
    debounceTimer = null;
  }
  clearProgressTimers();
  clearTacviewStatusTimer();
  clearTacviewAutoTimer();
});

// 清理进度相关定时器
const clearProgressTimers = () => {
  if (progressCheckTimer) {
    clearTimeout(progressCheckTimer);
    progressCheckTimer = null;
  }
  if (autoProgressTimer) {
    clearInterval(autoProgressTimer);
    autoProgressTimer = null;
  }
};

// 重置进度状态
const resetProgressState = () => {
  clearProgressTimers();
  showProgressModal.value = false;
  progressValue.value = 0;
  progressText.value = '正在处理...';
  progressList.value = [];
  operationType.value = '';
  lastProgressUpdateTime.value = 0;
};

// 启动进度检查定时器
const startProgressCheck = () => {
  clearProgressTimers();
  lastProgressUpdateTime.value = Date.now();
  
  progressCheckTimer = setTimeout(() => {
    // 如果1秒没有进度更新，启动自动进度增加
    if (progressValue.value < 99) {
      startAutoProgress();
    }
  }, 1000);
};

// 启动自动进度增加
const startAutoProgress = () => {
  if (autoProgressTimer) return; // 防止重复启动
  
  autoProgressTimer = setInterval(() => {
    if (progressValue.value < 99) {
      progressValue.value += 1;
    } else {
      // 到达99%后停止自动增加
      clearInterval(autoProgressTimer);
      autoProgressTimer = null;
    }
  }, 400);
};

// 更新进度值（真实进度）
const updateProgressValue = (newProgress) => {
  // 更新进度值
  progressValue.value = newProgress;
  lastProgressUpdateTime.value = Date.now();
  
  // 重新启动进度检查定时器
  startProgressCheck();
};

//点击显示态势线管理
const handleShowLineTypeManage = () => {
  selectShowLinesType.value = store.getters.getLineTypesShowList
}

// 控制线段显示隐藏的函数
const togglePrimitiveVisibility = (idString, visible) => {
    const primitive = store.getters.getPrimitiveModel;
    //要在这个map中找到所有包含传入的idString的primitive，设置其visible属性为visible
    for (const [key, value] of primitive) {
        if (key.includes(idString)) {
          if(value) {
            value.show = visible;
          }
        }
    }
};

const syncStereoPerceptionDomainVisibility = () => {
  const lineTypeList = store.getters.getLineTypesShowList || [];
  const visible = !!store.getters.getShowStereoPerceptionDomain && lineTypeList.includes('8');
  const primitive = store.getters.getPrimitiveModel;
  for (const [key, value] of primitive) {
    if (key.includes('DETECTION_3D_Sensor')) {
      if (value) {
        value.show = visible;
      }
    }
  }
};

const handleStereoPerceptionDomainChange = (event) => {
  const checked = !!event?.target?.checked;
  const previous = !!store.getters.getShowStereoPerceptionDomain;

  // 与其他勾选项一致：先更新界面，再调用用户配置接口持久化
  store.commit('SET_showStereoPerceptionDomain', checked);
  syncStereoPerceptionDomainVisibility();

  findUserByToken().then(res => {
    if (res.code === 200) {
      res.data.simulationLine = buildSimulationLinePayload(store.getters.getLineTypesShowList, checked);
      res.data.showStereoPerceptionDomain = checked;
      updateUser(res.data).then(updateRes => {
        if (updateRes.code !== 200) {
          store.commit('SET_showStereoPerceptionDomain', previous);
          syncStereoPerceptionDomainVisibility();
          message.error(updateRes.message || '保存立体感知域显示配置失败');
        }
      }).catch(() => {
        store.commit('SET_showStereoPerceptionDomain', previous);
        syncStereoPerceptionDomainVisibility();
        message.error('保存立体感知域显示配置失败');
      });
    } else {
      store.commit('SET_showStereoPerceptionDomain', previous);
      syncStereoPerceptionDomainVisibility();
      message.error(res.message || '获取用户信息失败');
    }
  }).catch(() => {
    store.commit('SET_showStereoPerceptionDomain', previous);
    syncStereoPerceptionDomainVisibility();
    message.error('保存立体感知域显示配置失败');
  });
};

//改变选中的显示隐藏的线
const handleChangeVisableLines = (value, type) => {
    // let primitiveModel = store.getters.getPrimitiveModel;
    //循环value数组，根据value数组中的值来判断是否显示对应的线
    for (const element of value) {
        //使用switch判断类型
        switch (element) {
            case '0':
                //未定义
                break;
            case '1':
                //回波
                togglePrimitiveVisibility('ECHOSENSE', type);
                break;
            case '2':
                //干扰
                togglePrimitiveVisibility('INTFERNCE', type);
                break;
            case '3':
                //压制
                togglePrimitiveVisibility('SUPRESSOR', type);
                break;
            case '4':
                //激光烧蚀
                togglePrimitiveVisibility('LASERBURN', type);
                break;
            case '5':
                //振动
                togglePrimitiveVisibility('VIBRATION', type);
                break;
            case '6':
                //微波烧蚀
                togglePrimitiveVisibility('MCRWVBURN', type);
                break;
            case '7':
                //激波
                togglePrimitiveVisibility('SHOCKWAVE', type);
                break;
            case '8':
                //感知
                togglePrimitiveVisibility('DETECTION', type);
                syncStereoPerceptionDomainVisibility();
                break;
            case '9':
                //爆炸
                togglePrimitiveVisibility('EXPLOSION', type);
                break;
            case '253':
                //空间覆盖
                togglePrimitiveVisibility('SPACEOVLP', type);
                break;
            case '254':
                //通信
                togglePrimitiveVisibility('__COMM___', type);
                break;
            case '255':
                //红外辐射
                togglePrimitiveVisibility('_INFRARED', type);
                break;
            case '10':
                //初始路径线
                togglePrimitiveVisibility('lineEntity', type);
                togglePrimitiveVisibility('linePointEntity', type);
                break;
            case '11':
                //历史轨迹线
                togglePrimitiveVisibility('_dashedLine', type);
                break;
            case '12':
                //威胁轴线
                togglePrimitiveVisibility('_northAxis', type);
                togglePrimitiveVisibility('_waveAxis', type);
                break;
            case '13':
                //数据链路线
                togglePrimitiveVisibility('_DashedFERLine', type);
                break;
            case '14':
                //目标线
                togglePrimitiveVisibility('_warning', type);
                break;
            case '15':
                //威胁线
                togglePrimitiveVisibility('_danger', type);
                break;
            case '16':
                //友军线
                togglePrimitiveVisibility('_friend', type);
                break;
            case '17':
                //预测轨迹线
                togglePrimitiveVisibility('_prediction', type);
                break;
            case '18':
                //路径冲突线
                togglePrimitiveVisibility('_conflictPoint', type);
                togglePrimitiveVisibility('_conflictLine', type);
                togglePrimitiveVisibility('_conflictCircle', type);
                break;
            case '19':
                //路径冲突线
                togglePrimitiveVisibility('_gainCircle', type);
                // togglePrimitiveVisibility('_gainLabel',type);
                break;
            case '20':
                //路径冲突线
                togglePrimitiveVisibility('_lossCircle', type);
                // togglePrimitiveVisibility('_lossLabel',type);
                break;
            case '21':
                //路径冲突线
                togglePrimitiveVisibility('_powerCircle', type);
                // togglePrimitiveVisibility('_powerLabel',type);
                break;
            default:
                break;
        }
    }
}

// 处理态势线类型变化的函数
const handleChangeLineShowType = () => {
  findUserByToken().then(res => {
    if (res.code === 200) {
      res.data.simulationLine = buildSimulationLinePayload(selectShowLinesType.value, store.getters.getShowStereoPerceptionDomain)
      updateUser(res.data).then(updateRes => {
        if (updateRes.code === 200) {
          store.commit('SET_lineTypesShowList', cleanSimulationLine(selectShowLinesType.value))
        } else {
          message.error(res.message)
        }
      })
    }
  })
};

//根据传入的值判断是否为虚线，返回对应的样式
const getColorStyle = (item) => {
  if (item.type === 'dashed') {
    // 如果值为 'dashed'，返回虚线样式
    return {
      width: '12px',
      height: '12px',
      border: `2.5px solid ${item.color}`,
      borderRadius: '2px',
      backgroundColor: 'transparent'
    };
  } else {
    return {
      width: '12px',
      height: '12px',
      backgroundColor: item.color,
      borderRadius: '2px'
    };
  }
};

// 处理返回按钮点击
const handleGoBack = () => {  
  // 检查导航来源标记，优先处理特定来源
  const navigationSource = sessionStorage.getItem('navigationSource');
  if (navigationSource === 'scenarioCaseList') {
    sessionStorage.removeItem('navigationSource');
    router.push('/scenarioCaseList');
    return;
  }
  if (navigationSource === 'scenarioCaseDetails') {
    // 如果来自AI助手页面或其布局，返回AI助手页面
    console.log('🔄 从想定页面返回到AI助手页面');
    
    // 清除导航来源标记
    sessionStorage.removeItem('navigationSource');
    
    // 返回到AI助手页面
    router.push('/scenarioCaseDetails');
    return;
  }
  
  // 如果来自对话详情页面（AI对话页），返回对话详情并恢复会话
  if (navigationSource === 'scenarioCaseDetail_DialogueDetailsPage') {
    // 清除导航来源标记
    sessionStorage.removeItem('navigationSource');
    // 静默替换导航，避免过渡与重挂载导致的闪烁/白屏
    router.back()
    return;
  }
  
  // 检查当前路由来源，如果是从想定表格进入的，则返回想定表格
  if (document.referrer.includes('/scenarioTable') || 
      sessionStorage.getItem('fromScenarioTable') === 'true') {
    
    // 清除标记
    sessionStorage.removeItem('fromScenarioTable');
    
    // 导航到想定表格，Vue Router 会自动使用缓存
    router.push({
      path: '/scenarioTable'
    });
  } else {
    router.back();
  }
};

// 模式切换（不触发路由跳转，避免页面加载过渡）
const switchMode = (mode) => {
  if (isRunning.value !== 'Unstart') {
    message.error('仿真运行中，无法切换模式');
    return;
  }

  router.push({
    path: '/situationPage',
    query: {
      ...route.query,
      type: mode
    }
  });
  
  // 仅更新本地状态并通知父组件，保持 SPA 不刷新
  currentMode.value = mode;
  emit('modeChange', mode);
  
  console.log('TopControlBar: 模式切换完成', { currentMode: currentMode.value });
};

//停止仿真
const handleStopSimulation = async () => {
  if (isStopping.value) {
    return;
  }
  isStopping.value = true;

  // 重置进度状态
  resetProgressState();
  showProgressModal.value = true;
  operationType.value = 'stop';
  progressText.value = '正在停止...';
  
  // 启动进度检查定时器
  startProgressCheck();

  const recordSig = await waitForEffectiveRecordSig();
  if (!recordSig) {
    isStopping.value = false;
    message.error('未获取到运行名称，请稍后重试');
    clearProgressTimers();
    resetProgressState();
    return;
  }
  selectedRunName.value = recordSig;
  if (route.query?.simulationSig) {
    store.commit('SET_currentRecordSig', { simulationSig: route.query.simulationSig, recordSig });
  }
  
  let doeSig
  let isStopAll = false
  if (route.query.doeConfigSig) {
    doeSig = route.query.doeConfigSig
    isStopAll = true
  }
  
  // 直接创建SSE连接来接收停止进度
  const token = sessionStorage.getItem('token');
  const headers = new Headers();
  if (token) {
    headers.append('Authorization', 'admin-Token=' + token);
  }
  headers.append('Content-Type', 'application/json');

  // 构建SSE URL
  const baseUrl = window.BaseUrl || '';
  const sseEndpoint = '/lavic-core/stopSimulation';
  const fullUrl = `${baseUrl}${sseEndpoint}`;

  const requestData = {
    isStopAll: isStopAll,
    recordSig: recordSig,
    configId: doeSig
  };

  try {
    const response = await fetch(fullUrl, {
      method: 'POST',
      headers: headers,
      body: JSON.stringify(requestData),
      cache: 'no-store',
      credentials: 'same-origin'
    });

    await readSseStream(response, {
      successTypes: ['success', 'stopped', 'unstart', 'stop_success'],
      errorTypes: ['fail', 'failed', 'error', 'stop_fail'],
      progressTypes: ['step_info', 'progress', 'info', 'stopping', 'stop_progress'],
      successKeywords: ['成功', '完成', '已停止'],
      errorKeywords: ['失败', '错误', '异常'],
      onProgress: (payload, messageText) => {
        updateProgressFromPayload(payload);
        pushProgressMessage(messageText || '正在停止...', 'info');
      },
      onError: (payload, messageText) => {
        clearProgressTimers();
        progressValue.value = 0;
        const displayMessage = messageText || '停止失败！';
        pushProgressMessage(displayMessage, 'error');
        message.error(displayMessage);
        setTimeout(() => {
          resetProgressState();
        }, 1000);
      },
      onSuccess: async (payload, messageText) => {
        clearProgressTimers();
        progressValue.value = 100;
        const displayMessage = messageText || '停止完成！';
        pushProgressMessage(displayMessage, 'success');

        await router.replace({
          path: route.path,
          query: {
            ...route.query,
            simulationStatus: 'Unstart',
            silentNav: '1'
          }
        });

        isRunning.value = 'Unstart';
        resetSpeedFactor();
        sessionStorage.setItem('scenarioStatusUpdated', 'true');
        socketUrl.value = '';
        runtimeRecordSig.value = '';
        emit('closeSSEConnection');
        socketUrl.value = '';
        emit('clearCesiumEntities');
        setTimeout(() => {
          emit('hanldeGetSimulationById');
        }, 500);
        message.success(displayMessage);

        setTimeout(() => {
          resetProgressState();
        }, 1000);
      },
      onUnknown: (payload, messageText) => {
        pushProgressMessage(messageText, 'info');
      }
    });
  } catch (error) {
    console.error('停止SSE请求失败:', error);
    const displayMessage = error?.message || '停止仿真失败';
    clearProgressTimers();
    progressValue.value = 0;
    pushProgressMessage(displayMessage, 'error');
    message.error(displayMessage);
    setTimeout(() => {
      resetProgressState();
    }, 1000);
  } finally {
    isStopping.value = false;
  }
}

// 切换运行状态
const toggleRunState = () => {
  // 防抖处理：如果正在处理中，则忽略后续点击
  if (isToggling.value) {
    return;
  }

  // 清除之前的定时器
  if (debounceTimer) {
    clearTimeout(debounceTimer);
  }

  // 设置防抖定时器，300ms内只允许执行一次
  debounceTimer = setTimeout(async () => {
    isToggling.value = true;
    
    let doeSig
    let ctrlDoe = false
    if (route.query.doeConfigSig) {
      doeSig = route.query.doeConfigSig
      ctrlDoe = true
    }
    
    if (isRunning.value === 'Unstart' || isRunning.value === 'Finished') {
      resetSpeedFactor();
      startSimulation({
        "simulationId": route.query.simulationSig,
        "startType": "simulation"
      }).then(res => {
        if (res.code === 200) {
          router.replace({
            path: route.path,
            query: {
              ...route.query,
              simulationStatus: 'Starting',
              silentNav: '1',
              recordSig: res.data
            }
          })
          handleStartSimulation(res.data);
          // 启动仿真后重置防抖状态
          setTimeout(() => {
            isToggling.value = false;
          }, 1000);
        }else {
          // + JSON.stringify(res.data)
          message.error(res.message);
          isToggling.value = false;
        }
      }).catch(err => {
        message.error(err?.message || '校验失败');
        isToggling.value = false;
      })
    } else if (isRunning.value === 'Running') {
      const recordSig = await getReadyRecordSig();
      if (!recordSig) {
        message.error('未获取到recordSig');
        isToggling.value = false;
        return;
      }
      pauseSimulation({
        recordSig: recordSig,
        doeSig: doeSig,
        ctrlDoe: ctrlDoe
      }).then(res => {
        if (res.code === 200) {
          isRunning.value = 'Paused';
          message.success('暂停仿真成功')
          // emit('runningStateChange', isRunning.value);
        } else {
          message.error(res.message);
        }
      }).catch(err => {
        message.error(err?.message || '暂停仿真失败');
      }).finally(() => {
        isToggling.value = false;
      })
    } else if (isRunning.value === 'Paused') {
      const recordSig = await getReadyRecordSig();
      if (!recordSig) {
        message.error('未获取到recordSig');
        isToggling.value = false;
        return;
      }
      resumeSimulation({
        recordSig: recordSig,
        doeSig: doeSig,
        ctrlDoe: ctrlDoe
      }).then(res => {
        if (res.code === 200) {
          isRunning.value = 'Running';
          message.success('恢复仿真成功')
          // emit('runningStateChange', isRunning.value);
        } else {
          message.error(res.message);
        }
      }).catch(err => {
        message.error(err?.message || '恢复仿真失败');
      }).finally(() => {
        isToggling.value = false;
      })
    }
  }, 300);
};

// 注释掉未使用的变量
// let progressNum = ref(0);

// 防抖相关变量
let isToggling = ref(false);
let debounceTimer = null;

//点击调用启动仿真
const handleStartSimulation = async (sig) => {
  // 重置进度状态
  resetProgressState();
  showProgressModal.value = true;
  operationType.value = 'start';
  progressText.value = '正在启动...';
  
  // 启动进度检查定时器
  startProgressCheck();
  
  // 直接创建SSE连接来接收启动进度
  const token = sessionStorage.getItem('token');
  const headers = new Headers();
  if (token) {
    headers.append('Authorization', 'admin-Token=' + token);
  }
  headers.append('Content-Type', 'application/json');

  // 构建SSE URL
  const baseUrl = window.BaseUrl || '';
  const sseEndpoint = '/lavic-core/getStartSse?recordSig=' + sig;
  const fullUrl = `${baseUrl}${sseEndpoint}`;

  try {
    const response = await fetch(fullUrl, {
      method: 'POST',
      headers: headers,
      cache: 'no-store',
      credentials: 'same-origin'
    });

    await readSseStream(response, {
      successTypes: ['success', 'running', 'started', 'start_success'],
      errorTypes: ['fail', 'failed', 'error', 'start_fail'],
      progressTypes: ['step_info', 'progress', 'info', 'starting', 'start_progress'],
      successKeywords: ['成功', '完成', '运行中', '已启动'],
      errorKeywords: ['失败', '错误', '异常'],
      onProgress: (payload, messageText) => {
        updateProgressFromPayload(payload);
        pushProgressMessage(messageText || '正在启动...', 'info');
      },
      onError: (payload, messageText) => {
        clearProgressTimers();
        progressValue.value = 0;
        const displayMessage = messageText || '启动失败！';
        pushProgressMessage(displayMessage, 'error');
        message.error(displayMessage);
        setTimeout(() => {
          resetProgressState();
        }, 1000);
      },
      onSuccess: async (payload, messageText) => {
        clearProgressTimers();
        progressValue.value = 100;
        const displayMessage = messageText || '启动完成！';
        pushProgressMessage(displayMessage, 'success');

        await router.replace({
          path: route.path,
          query: {
            ...route.query,
            simulationStatus: 'Running',
            silentNav: '1'
          }
        });

        isRunning.value = 'Running';
        sessionStorage.setItem('scenarioStatusUpdated', 'true');
        message.success(displayMessage);
        emit('startSSEConnection');
        scheduleAutoStartTacviewBridge(500);

        setTimeout(() => {
          resetProgressState();
        }, 1000);
      },
      onUnknown: (payload, messageText) => {
        pushProgressMessage(messageText, 'info');
      }
    });
  } catch (error) {
    console.error('启动SSE请求失败:', error);
    const displayMessage = error?.message || '启动仿真失败';
    clearProgressTimers();
    progressValue.value = 0;
    pushProgressMessage(displayMessage, 'error');
    message.error(displayMessage);
    setTimeout(() => {
      resetProgressState();
    }, 1000);
  }
}

//获取到倍速
const getSpeed = async (isSpeedControlEnabled, recordSig = selectedRunName.value) => {
  const requestedRecordSig = normalizeRecordSig(recordSig);
  const requestRevision = ++speedRequestRevision;
  try {
    let res;
    if (isSpeedControlEnabled) {
      res = await getReviewPrgCtrl();
    } else {
      res = await getPrgCtrl({
        recordSig: requestedRecordSig,
      });
    }
    if (res.code === 200) {
      if (requestRevision !== speedRequestRevision
        || (!isSpeedControlEnabled && requestedRecordSig !== normalizeRecordSig(selectedRunName.value))) {
        return;
      }
      const ctrlData = typeof res.data === 'string' ? JSON.parse(res.data) : res.data;
      const nextSpeedFactor = normalizeSpeedFactor(ctrlData?.ctrlparam);
      speedFactor.value = nextSpeedFactor;
    }
  } catch (err) {
    console.error('获取倍速失败:', err);
  }
}

//倍速调整
const changeSpeed = async () => {
  let data = {
    "ctrltype": "prgctrl",
    "ctrlparam": speedFactor.value,
    "recordSig": selectedRunName.value,
  }
  let res;
  if (store.getters.getReviewData) {
    res = await progressReviewCtrl(data);
  } else {
    res = await progressCtrlRest(data);
  }
  if (res.code === 200) {
    message.success('设置' + speedFactor.value + '倍成功')
    if(store.getters.getReviewData) {
      getSpeed(true);
    }else {
       getSpeed(false);
    }
  }
}

const handleChangeRunName = () => {
  let checkVal = recordIpsList.value.find(item => item.recordSig === selectedRunName.value)
  updateWindowGaeaIp(checkVal)
  resetTacviewBridgeState();
  // 用户切换运行时，同步到 Vuex 映射，避免 sessionStorage 造成的冲突
  if (route.query?.simulationSig) {
    store.commit('SET_currentRecordSig', { simulationSig: route.query.simulationSig, recordSig: selectedRunName.value });
  }
  emit('clearCesiumEntities');
  setTimeout(() => {
    // 触发加载运行模式的事件
    emit('hanldeGetSimulationById');
  }, 500);
  scheduleAutoStartTacviewBridge(800);
}

//切换运行改变window.Gaea等IP和端口为选中的运行的服务器的ip和地址
const updateWindowGaeaIp = async (checkVal) => {
  // 如果checkVal为空或不是对象，则直接返回
  if (!checkVal || typeof checkVal !== 'object') {
    console.error('无效的参数', checkVal);
    return;
  }

  // 确保ports存在且是数组
  if (!Array.isArray(checkVal.ports)) {
    console.error('ports不是数组或不存在', checkVal);
    return;
  }

  let httpUrl = 'http://'
  let wsUrl = 'ws://'
  let nextRuntimeHubHttpUrl = ''
  if (window.isHttps) {
    httpUrl = 'https://'
    wsUrl = 'wss://'
  }
  for (const iterator of checkVal.ports) {
    if (!iterator || !iterator.name || !iterator.hostIP || !iterator.hostPort) {
      console.warn('端口配置不完整，跳过:', iterator);
      continue;
    }

    switch (iterator.name) {
      case 'gaeactor_hub_http_port':
        nextRuntimeHubHttpUrl = httpUrl + iterator.hostIP + ':' + iterator.hostPort + '/'
        window.GaeaUrl = nextRuntimeHubHttpUrl
        break;
      case 'gaeactor_hub_manager_http_port':
        window.Gaea88Url = httpUrl + iterator.hostIP + ':' + iterator.hostPort + '/'
        break;
      case 18089:
        window.Gaea89Url = httpUrl + iterator.hostIP + ':' + iterator.hostPort + '/'
        break;
      case 18090:
        window.Gaea90 = wsUrl + iterator.hostIP + ':' + iterator.hostPort + '/'
        break;
      case 18091:
        // window.Gaea71 = httpUrl + iterator.hostIP + ':' + iterator.hostPort + '/'
        break;
      case 'gaeactor_hub_manager_websocket_port':
        // window.GaeaFKFD = wsUrl + iterator.hostIP + ':' + iterator.hostPort + '/'
        window.GaeaFKFD = "ws://" + window.wsUrl + 'api/v1/lavic-core/log/' + checkVal.recordSig
        break;
      case 'gaeactor_hub_websocket_port':
        window.Gaea = wsUrl + iterator.hostIP + ':' + iterator.hostPort + '/'
        break;
      // case 'gaeactor_hub_heartbeat_port':
      //     window.Gaea = iterator.hostIP + iterator.hostPort
      // break;
      case 'playback':
        window.Gaea71 = httpUrl + iterator.hostIP + ':' + iterator.hostPort + '/'
        break;
      default:
        break;
    }
  }
  // 生命周期读取由 Core 按 recordSig 解析内部 Hub 地址，
  // 浏览器不再直连动态端口。
  runtimeRecordSig.value = normalizeRecordSig(checkVal.recordSig)
  const nextSocketUrl = 'ws://' + window.wsUrl + 'api/v1/lavic-core/connect/' + checkVal.recordSig;
  if (socketUrl.value !== nextSocketUrl) {
    socketUrl.value = nextSocketUrl;
  }
  const recordSig = normalizeRecordSig(checkVal.recordSig);
  if (recordSig && syncedSpeedRecordSig !== recordSig) {
    speedFactor.value = DEFAULT_SPEED_FACTOR;
    syncedSpeedRecordSig = recordSig;
    getSpeed(false, recordSig);
  }
}


// 处理右侧工具栏的事件，转发给父组件
const handleZoomInFromRight = () => {
  emit('zoomIn');
};

const handleZoomOutFromRight = () => {
  emit('zoomOut');
};

const handleResetFromRight = () => {
  emit('resetView');
};

const handleToggleMeasureFromRight = () => {
  emit('toggleMeasure');
};

const handleSearchCoordinateFromRight = (coords) => {
  emit('searchCoordinate', coords);
};

const handleToggleSystemConfigFromRight = () => {
  emit('toggleSystemConfig');
};

const handleParticipantChangeFromRight = (participant) => {
  emit('participantChange', participant);
};

const handleLayerChangeFromRight = (layers) => {
  emit('layerChange', layers);
};

// 处理复选框变化
const handleCheckboxChange = (event, value) => {
  // 保存旧值
  const oldValue = [...selectShowLinesType.value];
  
  // 设置手动修改标志
  isManualChange.value = true;
  
  if (event.target.checked) {
    if (!selectShowLinesType.value.includes(value)) {
      selectShowLinesType.value.push(value);
    }
  } else {
    const index = selectShowLinesType.value.indexOf(value);
    if (index > -1) {
      selectShowLinesType.value.splice(index, 1);
    }
  }
  
  // 手动触发线条显示隐藏逻辑
  const newValue = [...selectShowLinesType.value];
  
  // 手动比较新旧值并处理变化
  if (newValue.length > oldValue.length) {
    // 如果新增线时，比对出新增的数据
    const addValue = newValue.filter(item => !oldValue.includes(item));
    handleChangeVisableLines(addValue, true);
  } else if (newValue.length < oldValue.length) {
    // 如果减少线时，比对出减少的数据
    const delValue = oldValue.filter(item => !newValue.includes(item));
    handleChangeVisableLines(delValue, false);
  }
  
  // 保存用户设置
  handleChangeLineShowType();
};

// 清理socketRequest中的感知域数据
const clearSocketRequestData = () => {
  if (socketRequestRef.value) {
    try {
      socketRequestRef.value.cleanUpAllDomainData();
      console.log('TopControlBar: 已调用socketRequest的清理方法');
    } catch (error) {
      console.error('TopControlBar: 调用socketRequest清理方法失败:', error);
    }
  } else {
    console.warn('TopControlBar: socketRequest组件引用不存在');
  }
};

// 暴露清理方法给父组件
defineExpose({
  clearSocketRequestData
});
</script>

<style scoped>
.top-control-bar {
  position: absolute;
  top: 10px;
  left: 10px;
  right: 10px;
  z-index: 10;
  display: flex;
  justify-content: space-between;
  align-items: center;
  padding: 0;
  transition: width 0.3s ease, right 0.3s ease;
  /* 添加平滑过渡效果 */
  max-width: 100%;
  /* 确保不超出父容器 */
}

.left-function-area {
  background-color: rgba(255, 255, 255, 0.5);
  padding: 8px 12px;
  box-shadow: 0 2px 8px rgba(0, 0, 0, 0.15);
  overflow-x: auto;
  height: 54px;
}

.central-control-area {
  position: absolute;
  left: 50%;
  transform: translateX(-50%);
  display: flex;
  align-items: center;
  justify-content: center;
  background-color: rgba(255, 255, 255, 0.5);
  padding: 8px 12px;
  box-shadow: 0 2px 8px rgba(0, 0, 0, 0.15);
  height: 54px;
}

.right-function-area {
  display: flex;
  justify-content: flex-end;
  height: 54px;
}

.simulation-control {
  display: flex;
  align-items: center;
  height: 100%;
}

.run-mode-indicators {
  display: flex;
  gap: 10px;
  font-size: 12px;
}

/* 启动进度模态框样式 */
.daisy-modal-box {
  max-width: 32rem;
}

/* 暗色主题适配 */
[data-theme="gaea_dark"] .top-control-bar .left-function-area,
[data-theme="gaea_dark"] .top-control-bar .central-control-area {
  background-color: rgba(24, 24, 27, 0.9);
  box-shadow: 0 2px 8px rgba(0, 0, 0, 0.4);
}
</style>
