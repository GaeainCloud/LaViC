<template>
  <div class="bottom-panel-container " 
       :style="{ 
         height: `${panelHeight}px`
       }" 
       :class="{ 
         'collapsed': isCollapsed,
         'left-panel-expanded': leftPanelExpanded,
         'left-panel-collapsed': !leftPanelExpanded
       }">
    <div class="resize-handle rounded-xl cursor-ns-resize" @mousedown="startResize" v-if="!isCollapsed"></div>
    
    <!-- 收起/展开按钮 -->
    <button class="collapse-button button-collapsed" v-if="isCollapsed" @click="toggleCollapse">
      <i class="fa-solid fa-chevron-up"></i>
    </button>
    <button class="collapse-button" v-else @click="toggleCollapse">
      <i class="fa-solid fa-chevron-down"></i>
    </button>
    
    <!-- 只有在未收起时才显示内容区域 -->
    <div class="h-full rounded-t-xl" v-if="!isCollapsed">
      <div class="p-2 h-full">
        <!-- 尺寸调节按钮 -->
        <div class="panel-controls">
          <button class="size-btn" @click="setHeightPercentage(25)" title="25%">25%</button>
          <button class="size-btn" @click="setHeightPercentage(50)" title="50%">50%</button>
          <button class="size-btn" @click="setHeightPercentage(75)" title="75%">75%</button>
          <!-- <button class="size-btn" @click="openInNewWindow" title="在新窗口打开">
            <i class="fa-solid fa-external-link-alt"></i>
          </button> -->
        </div>
        
        <!-- 模式相关的Tab组 -->
        <div class="daisy-tabs daisy-tabs-lift h-full">
          <!-- 编辑模式的Tab -->
          <input type="radio" name="bottom_panel_tabs" class="daisy-tab" aria-label="想定配置" 
            :checked="activeTabKey === 'scenario-config'" 
            @change="activeTabKey = 'scenario-config'" />
          <div class="daisy-tab-content p-4 h-full border border-white"  style="overflow: auto;">
            <!-- 想定配置 -->
            <div class="daisy-tab-container  relative">
              <!-- 保存按钮悬浮在右上方 -->
              <div class="fixed-save-btn" v-if="!isFormDisabled">
                <button @click="submitScenarioForm" :disabled="submitLoading" class="daisy-btn daisy-btn-primary daisy-btn-sm" :class="{'daisy-btn-disabled daisy-loading': submitLoading}">
                  <i class="fas fa-save mr-1"></i>保存
                </button>
              </div>

              <!-- 运行模式提示 -->
              <div v-if="isFormDisabled" class="mb-4 p-3 bg-warning bg-opacity-20 border border-warning rounded-lg">
                <div class="flex items-center">
                  <i class="fa-solid fa-exclamation-triangle text-warning mr-2"></i>
                  <span class="font-medium">当前处于运行模式或想定正在运行中，无法修改想定配置</span>
                </div>
              </div>
              
              <!-- 基本信息部分 -->
              <div id="basic-info " class="mb-6">
                <div class="grid grid-cols-1 md:grid-cols-2 gap-4">
                  <div class="basic-info">
                    <!-- <h3 class="text-lg font-medium mb-4 pb-2 ">基本信息</h3> -->
                    <div class="space-y-4">
                      <div class="form-control">
                        <label class="daisy-label">
                          <span class="daisy-label-text">想定名称<span class="text-error">*</span></span>
                        </label>
                        <input type="text" 
                               :value="props.scenarioForm.simulationName" 
                               @input="(e) => { updateFormField('simulationName', e.target.value); formErrors.simulationName = false; }"
                               :class="{'daisy-input-error': formErrors.simulationName}"
                               :disabled="isFormDisabled"
                               placeholder="请输入想定名称" 
                               class="daisy-input daisy-input-bordered w-full" />
                        <label v-if="formErrors.simulationName" class="daisy-label">
                          <span class="daisy-label-text-alt text-error">请输入想定名称</span>
                        </label>
                      </div>
                      
                      <div class="form-control">
                        <label class="daisy-label">
                          <span class="daisy-label-text">想定国际化名称<span class="text-error">*</span></span>
                        </label>
                        <input type="text" 
                               :value="props.scenarioForm.simulationNameI18n" 
                               @input="(e) => { updateFormField('simulationNameI18n', e.target.value); formErrors.simulationNameI18n = false; }"
                               :class="{'daisy-input-error': formErrors.simulationNameI18n}"
                               :disabled="isFormDisabled"
                               placeholder="请输入想定国际化名称" 
                               class="daisy-input daisy-input-bordered w-full" />
                        <label v-if="formErrors.simulationNameI18n" class="daisy-label">
                          <span class="daisy-label-text-alt text-error">请输入想定国际化名称</span>
                        </label>
                      </div>
                      
                      <div class="form-control">
                        <label class="daisy-label">
                          <span class="daisy-label-text">想定描述<span class="text-error">*</span></span>
                        </label>
                        <textarea :value="props.scenarioForm.simulationNote" 
                                  @input="(e) => { updateFormField('simulationNote', e.target.value); formErrors.simulationNote = false; }"
                                  :class="{'daisy-textarea-error': formErrors.simulationNote}"
                                  :disabled="isFormDisabled"
                                  class="daisy-textarea daisy-textarea-bordered w-full" 
                                  placeholder="请输入想定描述"></textarea>
                        <label v-if="formErrors.simulationNote" class="daisy-label">
                          <span class="daisy-label-text-alt text-error">请输入想定描述</span>
                        </label>
                      </div>
                      <div class="form-control">
                        <label class="daisy-label">
                          <span class="daisy-label-text">评估体系</span>
                        </label>
                        <a-style-provider hash-priority="high"> 
                          <a-select :value="props.scenarioForm.evalSysPlanSigs" @change="(value) => updateFormField('evalSysPlanSigs', value)" style="height:100%;border:none;font-size:14px;" class="w-full" size="large" mode="multiple" placeholder="请选择评估体系" :disabled="isFormDisabled" :getPopupContainer="getBottomPanelPopupContainer" :dropdownStyle="{ maxHeight: '200px', overflow: 'auto', zIndex: 2147483647, position: 'fixed' }" :dropdownClassName="'high-z-index-dropdown panel-select-dropdown'">
                            <a-select-option v-for="item in evalSysList" :key="item.evalSysPlanSig" :value="item.evalSysPlanSig">{{ item.evalSysPlanNameI18n }}</a-select-option>
                          </a-select>
                        </a-style-provider>
                      </div>
                      
                      <!-- 高级设置开关 -->
                      <div class="form-control pt-2">
                        <label class="daisy-label cursor-pointer justify-start">
                          <span class="daisy-label-text mr-4">高级设置</span>
                          <input type="checkbox" v-model="showAdvancedSettings" :disabled="isFormDisabled" class="daisy-toggle daisy-toggle-primary" />
                        </label>
                      </div>
                    </div>
                  </div>
                  
                  <div class="preview-upload">
                    <!-- <h3 class="text-lg font-medium mb-4 pb-2 ">想定预览图</h3> -->
                    <div class="daisy-form-control pb-4">
                      <label class="daisy-label">
                        <span class="daisy-label-text">想定预览图</span>
                      </label>
                      <a-upload v-model:file-list="fileList" list-type="picture-card" accept="image/*" :max-count="1" :customRequest="handleUploadPreview" 
                        :showUploadList="{ showPreviewIcon: false, showRemoveIcon: !isFormDisabled }" :remove="handleRemove" :disabled="isFormDisabled">
                        <div v-if="fileList.length < 1">
                          <plus-outlined />
                          <div style="margin-top: 8px">{{ isFormDisabled ? '预览' : '上传' }}</div>
                        </div>
                      </a-upload>
                    </div>
                  </div>
                </div>
              </div>
              
              <!-- 高级设置内容 - 只在开关打开时显示 -->
              <div v-if="showAdvancedSettings" class="advanced-settings mt-6 space-y-8">
                <!-- 退出判据配置 -->
                <div id="exit-criterions" class="pb-4 border-b border-base-300">
                  <h3 class="text-lg font-medium mb-4">退出判据</h3>
                  <div class="daisy-form-control mb-4">
                    <label class="daisy-label">
                      <span class="daisy-label-text">想定退出判据列表结果汇总表达式</span>
                    </label>
                    <textarea v-model="exitingCriterionsSummary.criterionSummaryExpr" :disabled="isFormDisabled" class="daisy-textarea daisy-textarea-bordered w-full" rows="4"></textarea>
                  </div>
                </div>
                
                <!-- 起始条件配置 -->
                <div id="start-conditions" class="pb-4 border-b border-base-300">
                  <h3 class="text-lg font-medium mb-4">起始条件</h3>
                  <startScemarioConfig :showScenario="props.scenarioForm.simulationSig || ''" />
                </div>
                
                <!-- 终止条件配置 -->
                <div id="end-conditions" class="pb-4">
                  <h3 class="text-lg font-medium mb-4">终止条件</h3>
                  <endScemarioConfig :showScenario="props.scenarioForm.simulationSig || ''" />
                </div>
              </div>
            </div>
          </div>
          <input type="radio" name="bottom_panel_tabs" class="daisy-tab" aria-label="实例配置" 
            :checked="activeTabKey === 'instance-management'" 
            @change="activeTabKey = 'instance-management'" />
          <div class="daisy-tab-content border border-white" style="height: 97%;overflow: hidden;" v-if="activeTabKey === 'instance-management'">
            <!-- 使用addInstanceList组件替换原有内容 -->
            <addInstanceList 
              v-if="props.scenarioForm && props.scenarioForm.simulationSig" 
              :openScenarios="props.scenarioForm.simulationSig" 
              :isFormDisabled="isFormDisabled"
              :containerHeight="panelHeight * 0.97" 
              ref="instanceListRef"
              @instance-added="handleInstanceAdded"
            />
          </div>
          <!-- 气象模型配置 -->
          <input type="radio" name="bottom_panel_tabs" class="daisy-tab" aria-label="气象模型配置" 
            :checked="activeTabKey === 'weather-config'" 
            @change="activeTabKey = 'weather-config'" />
          <div class="daisy-tab-content border border-white" style="height: 97%; overflow: hidden;" v-if="activeTabKey === 'weather-config'">
             <WeatherModelConfig @weather-model-added="$emit('weather-model-added')" />
          </div>
          <!-- 环境模型配置 -->
          <input type="radio" name="bottom_panel_tabs" class="daisy-tab" aria-label="环境模型" 
            :checked="activeTabKey === 'env-config'" 
            @change="activeTabKey = 'env-config'" />
          <div class="daisy-tab-content border border-white" style="height: 97%; overflow: hidden;" v-if="activeTabKey === 'env-config'">
             <EnvironmentModelConfig
               :isFormDisabled="isFormDisabled"
               :simulationSig="props.scenarioForm?.simulationSig || ''"
               :simulationBuildings="props.scenarioForm?.buildings || []"
               @build-added="$emit('build-added')"
             />
          </div>
          <!-- 高程数据配置 -->
          <input type="radio" name="bottom_panel_tabs" class="daisy-tab" aria-label="高程数据"
            :checked="activeTabKey === 'elevation-config'"
            @change="activeTabKey = 'elevation-config'" />
          <div class="daisy-tab-content border border-white" style="height: 97%; overflow: hidden;" v-if="activeTabKey === 'elevation-config'">
            <ElevationAssetConfig
              :disabled="isFormDisabled"
              :simulationSig="props.scenarioForm?.simulationSig || ''"
              :simulationAssets="props.scenarioForm?.elevationAssets || []"
              @preview-change="$emit('elevation-preview-change', $event)"
              @assets-changed="$emit('elevation-assets-changed')"
            />
          </div>
          <!-- <input type="radio" name="bottom_panel_tabs" class="daisy-tab" aria-label="想定编排" 
            :checked="activeTabKey === 'scenario-plan'" 
            @change="activeTabKey = 'scenario-plan'" />
          <div class="daisy-tab-content border-white p-4" v-if="activeTabKey === 'scenario-plan'">
            <div class="daisy-tab-container">
              <div class="gantt-chart-container rounded-lg">
                <div class="gantt-header bg-base-200 p-3 flex justify-between items-center">
                  <div class="font-bold">想定编排时间轴</div>
                  <div class="flex gap-2">
                    <button class="daisy-btn daisy-btn-sm daisy-btn-ghost daisy-btn-circle">
                      <i class="fas fa-plus"></i>
                    </button>
                    <button class="daisy-btn daisy-btn-sm daisy-btn-ghost daisy-btn-circle">
                      <i class="fas fa-minus"></i>
                    </button>
                  </div>
                </div>
                
                <div class="gantt-body overflow-auto p-4">
                  <div class="gantt-timeline">
                    <div class="time-axis flex border-b border-gray-200">
                      <div v-for="i in 24" :key="i" class="time-mark flex-1 text-center text-xs py-1 border-r border-gray-200">
                        {{ i }}:00
                      </div>
                    </div>
                    
                    <div class="gantt-rows">
                      <div v-for="(instance, index) in instanceData" :key="index" class="gantt-row flex h-10 border-b border-gray-100">
                        <div class="row-label w-40 py-3 px-2 bg-base-200 text-xs border-r border-gray-200 truncate">
                          {{ instance.name }}
                        </div>
                        <div class="row-timeline flex-1 relative">
                          <div 
                            class="timeline-bar absolute h-6 top-2 flex items-center px-2 text-white text-xs truncate"
                            :style="{
                              left: `${instance.startTime * 100 / 24}%`,
                              width: `${(instance.endTime - instance.startTime) * 100 / 24}%`,
                              backgroundColor: instance.faction === 'red' ? 'var(--error)' : 'var(--primary)'
                            }">
                            {{ instance.name }}
                          </div>
                        </div>
                      </div>
                    </div>
                  </div>
                </div>
              </div>
            </div>
          </div> -->
          <input type="radio" name="bottom_panel_tabs" class="daisy-tab" aria-label="终端 " 
            :checked="activeTabKey === 'terminal'" 
            @change="setActiveTab('terminal')" />
          <div class="daisy-tab-content border-white p-4" v-if="terminalPanelMounted" v-show="activeTabKey === 'terminal'" style="height: 97%; overflow: hidden;">
            <!-- 终端 -->
            <div class="daisy-tab-container h-full">
              <div class="terminal-container h-full">
                <terminalPrint 
                  :containerHeight="panelHeight - 60"
                  @startSSEConnection="$emit('startSSEConnection')"
                  @closeSSEConnection="$emit('closeSSEConnection')"
                />
              </div>
            </div>
          </div>
          <!-- 调试模式的Tab -->
          <template v-if="currentMode === 'debug' || (configOptions && configOptions.enableDebug)">
            <div class="tab-content bg-base-100 border-base-300 p-4">
              <!-- 调试面板 -->
              <div class="grid grid-cols-2 gap-4">
                <div class="daisy-card bg-base-200 shadow-sm">
                  <div class="daisy-card-body">
                    <h2 class="daisy-card-title text-base">系统日志</h2>
                    <div class="bg-base-100 p-2 rounded-lg h-48 overflow-auto font-mono text-xs whitespace-pre-line">
                      {{ systemLogs }}
                    </div>
                  </div>
                </div>
                
                <div class="daisy-card bg-base-200 shadow-sm">
                  <div class="daisy-card-body">
                    <h2 class="daisy-card-title text-base">系统性能</h2>
                    <div class="space-y-2">
                      <div class="flex justify-between items-center">
                        <span>CPU 使用率</span>
                        <div class="daisy-radial-progress text-primary" :style="`--value:${cpuUsage}; --size:3rem;`">{{ cpuUsage }}%</div>
                      </div>
                      <div class="flex justify-between items-center">
                        <span>内存使用</span>
                        <span>{{ memoryUsage }}MB</span>
                      </div>
                      <div class="flex justify-between items-center">
                        <span>FPS</span>
                        <span>{{ fps }}</span>
                      </div>
                    </div>
                  </div>
                </div>
                
                <div class="daisy-card bg-base-200 shadow-sm col-span-2">
                  <div class="daisy-card-body">
                    <h2 class="daisy-card-title text-base">命令控制台</h2>
                    <div class="bg-base-100 p-2 rounded-lg h-32 overflow-auto font-mono text-xs mb-2 whitespace-pre-line">
                      {{ commandOutput }}
                    </div>
                    <div class="daisy-join w-full">
                      <input class="daisy-input daisy-input-bordered daisy-join-item flex-1" placeholder="输入调试命令..." v-model="debugCommand" @keyup.enter="executeDebugCommand" />
                      <button class="daisy-btn daisy-join-item" @click="executeDebugCommand">执行</button>
                    </div>
                  </div>
                </div>
              </div>
            </div>
          </template>
        </div>
      </div>
    </div>
  </div>
</template>

<script setup>
import { ref, defineProps, defineEmits, watch, onMounted, nextTick, computed } from 'vue';
import { PlusOutlined } from '@ant-design/icons-vue';
import { message } from 'ant-design-vue';
import { uploadObject, updateSysOfSysStep, getAllEvalSys } from '../../utils/cesium.js'
import { useStore } from 'vuex';
import startScemarioConfig from '../scenarioConfig/startScemarioConfig.vue';
import endScemarioConfig from '../scenarioConfig/endScemarioConfig.vue';
import addInstanceList from '../situation/addInstanceList.vue';
import WeatherModelConfig from './WeatherModelConfig.vue';
import EnvironmentModelConfig from './EnvironmentModelConfig.vue';
import ElevationAssetConfig from './ElevationAssetConfig.vue';
import terminalPrint from './terminalPrint.vue';
import { useRoute } from 'vue-router';

const _store = useStore(); // 获取 Vuex store 实例，添加下划线避免unused警告

const route = useRoute();

const props = defineProps({
  currentMode: {
    type: String,
    default: 'edit'
  },
  configOptions: {
    type: Object,
    default: null
  },
  leftPanelCollapsed: {
    type: Boolean,
    default: false
  },
  aiPanelOpen: {
    type: Boolean,
    default: false
  },
  scenarioForm: {
    type: Object,
    default: null
  },
  isRunning: {
    type: String,
    default: 'Unstart'
  }
});

const emit = defineEmits(['heightChange', 'formReset', 'update:scenarioForm', 'instance-added', 'startSSEConnection', 'closeSSEConnection', 'weather-model-added', 'build-added', 'elevation-preview-change', 'elevation-assets-changed']);
let showScenarioSig = ref('');

// 面板高度和状态
const panelHeight = ref(250);
const initialY = ref(0);
const isCollapsed = ref(false);
const leftPanelExpanded = ref(!props.leftPanelCollapsed);
const windowHeight = ref(window.innerHeight);

// 监听父组件属性变化
watch(() => props.aiPanelOpen, (_isOpen) => {
  // 在状态变化后触发布局更新
  nextTick(() => {
    window.dispatchEvent(new Event('resize'));
  });
});

// 计算最大可用高度
const maxAvailableHeight = computed(() => {
  return Math.floor(windowHeight.value * 0.9); // 最大使用90%的窗口高度
});

// 计算是否应该禁用想定配置表单
const isFormDisabled = computed(() => {
  // 仅根据当前模式与运行状态控制禁用，不再依赖路由参数
  return props.currentMode === 'run' || props.isRunning === 'Running';
});
let isMineScenario = ref()
// 监听窗口大小变化
onMounted(() => {
  if(route.query.isMineScenario === 'true') {
    isMineScenario.value = true
  }else{
    isMineScenario.value = false
  }
  isCollapsed.value = route.query.type === 'run' ? true : false;
  window.addEventListener('resize', updateWindowHeight);
});

const updateWindowHeight = () => {
  windowHeight.value = window.innerHeight;
};

// 监听左侧面板折叠状态变化 - 强化监听，保证状态同步
watch(() => props.leftPanelCollapsed, (newValue) => {
  console.log('左侧面板折叠状态变化:', newValue);
  leftPanelExpanded.value = !newValue;
  
  // 强制更新DOM并触发重新布局
  nextTick(() => {
    window.dispatchEvent(new Event('resize'));
    console.log('底部面板已更新状态:', leftPanelExpanded.value ? '左侧展开' : '左侧收起');
  });
}, { immediate: true, deep: true });

// Tab状态
const activeTabKey = ref('scenario-config');
const terminalPanelMounted = ref(false);
const setActiveTab = (key) => {
  activeTabKey.value = key;
  if (key === 'terminal') {
    terminalPanelMounted.value = true;
  }
};

// 根据当前模式选择初始Tab
if (props.currentMode === 'run') {
  activeTabKey.value = 'instance-management';
} else if (props.currentMode === 'debug') {
  activeTabKey.value = 'debug-panel';
}

// 表单错误状态
const formErrors = ref({
  simulationName: false,
  simulationNameI18n: false,
  simulationNote: false
});

// 想定配置数据 - 确保在watch之前定义所有必要变量
const showAdvancedSettings = ref(false);
const exitingCriterionsSummary = ref({
  criterionSummaryExpr: ''
});
const evalSysList = ref([]);
const fileList = ref([]);
const _instanceData = ref([]);

// 调试数据
const systemLogs = ref('');
const cpuUsage = ref(45);
const memoryUsage = ref(1024);
const fps = ref(60);
const commandOutput = ref('> 等待命令输入...');
const debugCommand = ref('');

const submitLoading = ref(false);
const _editTabs = ref('basic');

// 重置表单错误状态
const _resetFormErrors = () => {
  formErrors.value = {
    simulationName: false,
    simulationNameI18n: false,
    simulationNote: false
  };
};
// 监听scenarioForm变化
watch(() => props.scenarioForm, (newVal) => {
  if (newVal) {
    // 当父组件传递新的scenarioForm时，更新相关状态
    showScenarioSig.value = newVal.simulationSig || '';
    
    // 更新退出判据
    if (newVal.scenarioLifecycleCtrls?.criterions?.exitingCriterionsSummary) {
      exitingCriterionsSummary.value = newVal.scenarioLifecycleCtrls.criterions.exitingCriterionsSummary;
    } else {
      exitingCriterionsSummary.value = {
        criterionSummaryExpr: ''
      };
    }
    
    // 更新文件列表显示预览图
    if (newVal.iconUrl) {
      fileList.value = [{
        uid: '-1',
        name: '已有图片',
        status: 'done',
        url: newVal.iconUrl
      }];
    } else {
      fileList.value = [{
        uid: '-1',
        name: '已有图片',
        status: 'done',
        url: '/img/sim.jpg'
      }]
    }
    
  }
}, { deep: true, immediate: true });

const handleRemove = (file) => {
  fileList.value = fileList.value.filter(item => item.uid !== file.uid)
  // props.scenarioForm.iconUrl = ''
  return true
}

// 上传预览图
const handleUploadPreview = (e) => {
  const file = e.file
  let params = new FormData();
  params.append("file", file);
  uploadObject(params).then(res => {
    if(res.code === 200) {
      // 通过事件通知父组件更新iconUrl
      const updatedForm = {...props.scenarioForm, iconUrl: res.data};
      emit('update:scenarioForm', updatedForm);
      
      // 更新fileList状态，使上传后的图片能够显示
      fileList.value = [{
        uid: '-1',
        name: file.name,
        status: 'done',
        url: res.data
      }]
      // 通知Ant Design上传组件上传成功
      e.onSuccess(res, file)
    } else {
      // 上传失败时通知
      e.onError(new Error(res.message || '上传失败'), file)
    }
  }).catch(error => {
    // 捕获并处理网络错误
    e.onError(error, file)
  })
}

// 获取底部面板下拉框的弹出容器
const getBottomPanelPopupContainer = (_triggerNode) => {
  // 优先使用 body 以避免被底部面板容器裁剪
  return document.body;
};

// 设置面板高度百分比
const setHeightPercentage = (percentage) => {
  const newHeight = Math.floor(windowHeight.value * percentage / 100);
  setHeight(newHeight);
};

// 设置面板高度
const setHeight = (height) => {
  const newHeight = Math.max(150, Math.min(maxAvailableHeight.value, height));
  panelHeight.value = newHeight;
  localStorage.setItem('bottomPanelHeight', newHeight.toString());
  emit('heightChange', newHeight);
  
  // 触发布局更新
  nextTick(() => {
    window.dispatchEvent(new Event('resize'));
  });
};

// 在新窗口打开面板
const _openInNewWindow = () => {
  // 获取当前Tab内容
  const tabContent = activeTabKey.value;
  
  // 这里仅为示例，实际实现可能需要根据项目路由或窗口管理系统调整
  const url = `/panel?tab=${tabContent}`;
  window.open(url, '_blank', 'width=800,height=600');
  
  // 也可以使用事件通知父组件处理新窗口逻辑
  // emit('openInNewWindow', { tab: tabContent });
};

// 面板高度调整 - 优化版本
const startResize = (e) => {
  e.preventDefault(); // 防止默认行为
  initialY.value = e.clientY;
  
  // 添加样式指示正在调整大小
  document.body.style.cursor = 'ns-resize';
  document.body.classList.add('resizing');
  
  // 使用requestAnimationFrame优化性能
  let ticking = false;
  
  const onMouseMove = (e) => {
    if (!ticking) {
      window.requestAnimationFrame(() => {
        const deltaY = initialY.value - e.clientY;
        const newHeight = Math.max(150, Math.min(maxAvailableHeight.value, panelHeight.value + deltaY));
        panelHeight.value = newHeight;
        initialY.value = e.clientY;
        emit('heightChange', newHeight);
        ticking = false;
      });
      ticking = true;
    }
  };
  
  const onMouseUp = () => {
    document.removeEventListener('mousemove', onMouseMove);
    document.removeEventListener('mouseup', onMouseUp);
    document.body.style.cursor = '';
    document.body.classList.remove('resizing');
    
    // 存储当前高度
    localStorage.setItem('bottomPanelHeight', panelHeight.value.toString());
  };
  
  document.addEventListener('mousemove', onMouseMove);
  document.addEventListener('mouseup', onMouseUp);
};

// 切换面板收起/展开
const toggleCollapse = () => {
  isCollapsed.value = !isCollapsed.value;
  
  if (isCollapsed.value) {
    const oldHeight = panelHeight.value;
    panelHeight.value = 10; // 收起时的高度更小，只足够放一个按钮
    
    // 存储上一次的高度，以便展开时恢复
    if (oldHeight > 10) {
      localStorage.setItem('bottomPanelHeight', oldHeight.toString());
    }
  } else {
    // 恢复之前的高度，如果没有则使用默认值250
    const savedHeight = localStorage.getItem('bottomPanelHeight');
    panelHeight.value = savedHeight ? parseInt(savedHeight) : 250;
  }
  
  emit('heightChange', panelHeight.value);
  
  // 添加一个小延迟，确保DOM更新完成
  setTimeout(() => {
    // 手动触发一个window resize事件，以便其他组件可以响应
    window.dispatchEvent(new Event('resize'));
  }, 300);
};

// 在组件挂载后强制应用一次左侧面板状态
onMounted(() => {
  // 确保底部面板初始状态与左侧面板状态同步
  leftPanelExpanded.value = !props.leftPanelCollapsed;
  console.log('初始化左侧面板状态:', leftPanelExpanded.value ? '展开' : '收起');
  
  // 加载保存的高度
  const savedHeight = localStorage.getItem('bottomPanelHeight');
  if (savedHeight) {
    panelHeight.value = parseInt(savedHeight);
  }
  
  // 发送初始高度
  emit('heightChange', panelHeight.value);
  
  // 强制进行一次DOM更新
  nextTick(() => {
    window.dispatchEvent(new Event('resize'));
  });

  // 加载评估体系列表
  getEvalSysList();
});

// 执行调试命令
const executeDebugCommand = () => {
  if (!debugCommand.value.trim()) return;
  
  commandOutput.value += `\n> ${debugCommand.value}`;
  
  // 模拟命令执行结果
  setTimeout(() => {
    commandOutput.value += `\n执行结果: 命令已执行 (${new Date().toLocaleTimeString()})`;
    debugCommand.value = '';
  }, 300);
};

// 监听模式变化
watch(() => props.currentMode, (newMode, oldMode) => {
  console.log('BottomPanel: 监听到模式变化', { from: oldMode, to: newMode });
  
  if (newMode === 'edit') {
    activeTabKey.value = 'scenario-config';
  } else if (newMode === 'run') {
    activeTabKey.value = 'instance-management';
  } else if (newMode === 'debug') {
    activeTabKey.value = 'debug-panel';
  }
  
  console.log('BottomPanel: 切换到标签页', { activeTabKey: activeTabKey.value });
});

// 监听面板高度变化
watch(panelHeight, (newHeight) => {
  // 发出高度变化事件
  emit('heightChange', newHeight);
  
  // 通知实例列表组件容器高度已变化
  nextTick(() => {
    // 如果当前活动Tab是实例管理，且实例列表组件存在
    if (activeTabKey.value === 'instance-management' && props.scenarioForm?.simulationSig) {
      const instanceListRef = ref('instanceListRef').value;
      if (instanceListRef && typeof instanceListRef.resizeContainer === 'function') {
        instanceListRef.resizeContainer(newHeight * 0.97);
      }
    }
  });
});

// 监听收起状态变化
watch(isCollapsed, (_newCollapsed) => {
  // 发出高度变化事件
  emit('heightChange', panelHeight.value);
});

// 添加updateFormField函数到script部分
const updateFormField = (field, value) => {
  const updatedForm = { ...props.scenarioForm };
  updatedForm[field] = value;
  emit('update:scenarioForm', updatedForm);
};

// 获取所有评估体系
const getEvalSysList = () => {
  getAllEvalSys().then(res => {
    if(res.code === 200) {
      evalSysList.value = res.data;
    } else {
      message.error(res.message);
    }
  });
};

// 处理实例添加事件，转发给父组件
const handleInstanceAdded = (data) => {
  emit('instance-added', data);
};

// 修改submitScenarioForm函数，使用props.scenarioForm
const submitScenarioForm = () => {
  // 创建一个本地副本进行修改
  const formData = { ...props.scenarioForm };
  if(fileList.value.length === 0) {
    formData.iconUrl = '';
  }
  // 验证表单
  if (!formData.simulationName) {
    formErrors.value.simulationName = true;
    message.error('请填写想定名称！');
    return;
  }
  
  if (!formData.simulationNameI18n) {
    formErrors.value.simulationNameI18n = true;
    message.error('请填写想定国际化名称！');
    return;
  }
  
  if (!formData.simulationNote) {
    formErrors.value.simulationNote = true;
    message.error('请填写想定描述！');
    return;
  }
  
  submitLoading.value = true;
  
  // 如果在编辑模式下且在编辑退出判据
  if (_editTabs.value === 'exit') {
    // 确保必要的对象结构存在
    if (!formData.scenarioLifecycleCtrls) {
      formData.scenarioLifecycleCtrls = {};
    }
    if (!formData.scenarioLifecycleCtrls.criterions) {
      formData.scenarioLifecycleCtrls.criterions = {};
    }
    
    // 更新退出判据
    formData.scenarioLifecycleCtrls.criterions.exitingCriterionsSummary = exitingCriterionsSummary.value;
    formData.scenarioLifecycleCtrls.sostepSig = showScenarioSig.value;
  }
  
  if (formData.simulationSig) {
    // 编辑模式
    updateSysOfSysStep(formData).then(res => {
      submitLoading.value = false;
      if (res.code === 200) {
        message.success('修改成功');
        // resetForm();
      } else {
        message.error(res.message || '修改失败');
      }
    }).catch(err => {
      submitLoading.value = false;
      message.error('修改失败：' + err.message);
    });
  }
};

// 修改resetForm函数，发送事件通知父组件重置表单
const resetForm = () => {
  _resetFormErrors();
  // 通知父组件重置表单
  emit('formReset');
  // 清空本地的fileList
  fileList.value = [];
};
</script>

<style scoped>
.bottom-panel-container {
  position: absolute;
  bottom: 0;
  right: 10px;
  border-top-right-radius: 8px;
  border-top-left-radius: 8px;
  z-index: 9;
  display: flex;
  flex-direction: column;
  transition: all 0.3s ease;
  background-color: rgba(255, 255, 255, 0.5); /* 半透明背景 */
  backdrop-filter: blur(5px); /* 添加背景模糊效果 */
  box-shadow: 0 -2px 10px rgba(0, 0, 0, 0.1);
  will-change: left, width, height; /* 优化性能 */
  max-width: 100%; /* 确保不超出父容器 */
}

/* 当面板收起时，移除边框、背景和阴影，只显示按钮 */
.bottom-panel-container.collapsed {
  height: 40px !important;
  background-color: transparent;
  backdrop-filter: none;
  box-shadow: none;
  border: none;
}

/* 当左侧面板展开时，底部面板应当为剩余空间 */
.bottom-panel-container.left-panel-expanded {
  left: 310px !important; /* 使用!important确保优先级 */
  width: calc(100% - 320px) !important;
}

/* 当左侧面板收回时，底部面板应当撑满宽度但保持边距 */
.bottom-panel-container.left-panel-collapsed {
  left: 10px !important; /* 与左侧面板的margin-left保持一致 */
  width: calc(100% - 20px) !important; /* 左右各10px边距 */
}

.resize-handle {
  position: absolute;
  top: 0;
  left: 0;
  right: 0;
  height: 8px; /* 增加高度使其更容易点击 */
  cursor: ns-resize;
  transition: background-color 0.2s;
  z-index: 21;
}

.resize-handle::before {
  content: '';
  position: absolute;
  top: 0px;
  width: 99%;
  height: 4px;
  left: 0.5%;
  border-radius: 1rem;
  /* background-color: rgba(0, 0, 0, 0.2); */
}

.resize-handle:hover::before {
  background-color: rgba(0, 0, 0, 0.1);
}

/* 尺寸控制按钮样式 */
.panel-controls {
  position: absolute;
  top: 10px;
  right: 20px;
  display: flex;
  gap: 4px;
  z-index: 30;
}

.fixed-save-btn {
  position: sticky;
  top: -16px; /* 抵消父容器的 padding-top */
  right: -16px; /* 抵消父容器的 padding-right */
  z-index: 50;
  display: flex;
  justify-content: flex-end;
  height: 0;
  pointer-events: none; /* 穿透容器，避免遮挡下方点击 */
}

.fixed-save-btn button {
  pointer-events: auto; /* 恢复按钮自身的点击 */
  box-shadow: 0 4px 6px -1px rgba(0, 0, 0, 0.1), 0 2px 4px -1px rgba(0, 0, 0, 0.06);
}

.size-btn {
  width: 36px;
  height: 24px;
  background-color: white;
  border: 1px solid #ddd;
  border-radius: 4px;
  display: flex;
  justify-content: center;
  align-items: center;
  font-size: 12px;
  cursor: pointer;
  box-shadow: 0 1px 3px rgba(0, 0, 0, 0.1);
  transition: all 0.2s;
}

.size-btn:hover {
  background-color: #f5f5f5;
  transform: translateY(-1px);
  box-shadow: 0 2px 5px rgba(0, 0, 0, 0.15);
}

.size-btn:active {
  transform: translateY(0);
  box-shadow: 0 1px 2px rgba(0, 0, 0, 0.1);
}

/* 收起/展开按钮 */
.collapse-button {
  position: absolute;
  top: -15px;
  left: 50%;
  transform: translateX(-50%);
  width: 30px;
  height: 30px;
  background-color: white;
  border-radius: 50%;
  display: flex;
  justify-content: center;
  align-items: center;
  cursor: pointer;
  box-shadow: 0 2px 8px rgba(0, 0, 0, 0.15);
  z-index: 21;
  transition: all 0.3s;
}

.button-collapsed {
  top: 0;
}

.collapse-button:hover {
  background-color: rgba(240, 240, 240, 0.95);
}

/* 调整中样式 */
:global(body.resizing) {
  user-select: none; /* 防止拖动过程中选中文本 */
}

.tab-content {
  height: calc(100% - 50px);
  overflow: auto;
}

.tab-container {
  height: 100%;
  padding: 10px;
}

/* 甘特图样式 */
.gantt-chart-container {
  height: calc(100% - 20px);
}

/* 调试信息样式 */
.debug-info {
  font-family: monospace;
  font-size: 10px;
  padding: 2px 4px;
  border-bottom: 1px dashed #f59e0b;
}

/* 标签样式 - 匹配左侧面板 */
.daisy-tabs-boxed {
  display: flex;
  justify-content: flex-start;
  flex-wrap: wrap;
  gap: 4px;
  background: transparent;
  border: none;
}

/* 确保底部面板中的下拉框能够正确显示 */
.bottom-panel-container {
  overflow: visible !important;
}

/* 最高层级下拉框 - 确保超越所有面板 */
.ant-select-dropdown,
:global(.ant-select-dropdown) {
  z-index: 2147483647 !important;
  position: fixed !important;
}

/* 高层级下拉框专用样式 */
:global(.high-z-index-dropdown) {
  z-index: 2147483647 !important;
  position: fixed !important;
}

/* 强制覆盖任何可能的z-index设置 */
body .ant-select-dropdown {
  z-index: 2147483647 !important;
  position: fixed !important;
}

/* 面板内下拉框的特殊样式 */
:global(.panel-select-dropdown) {
  z-index: 2147483647 !important;
  position: fixed !important;
  top: auto !important;
  left: auto !important;
}

/* 强制覆盖所有可能的层级设置 */
[class*="ant-select-dropdown"] {
  z-index: 2147483647 !important;
  position: fixed !important;
}

</style>
