<template>
    <div class="modelInfoDetails bg-white" style="overflow-y: auto; height: 100vh;">
        <div class="container mx-auto px-6 py-6">
            <!-- 面包屑导航 -->
            <div class="daisy-breadcrumbs text-sm mb-2">
                <ul>
                    <li><a class="text-blue-500" @click="goBack"><i class="fas fa-arrow-left text-xs"></i>仿真模型</a></li>
                    <li class="text-gray-500">{{ route.query.agentName }}</li>
                </ul>
            </div>

            <div class="flex gap-6">
                <!-- 左侧主要内容 -->
                <div class="flex-1">
                    <!-- 标题部分 -->
                    <div class="mb-8">
                        <h1 class="text-2xl font-bold text-gray-800 mb-2">{{ route.query.agentName }}</h1>
                        <!-- <span class="daisy-badge custom-badge px-3 py-1">我的模型</span> -->
                    </div>

                    <!-- 核心功能 -->
                    <div class="daisy-card bg-base-100 shadow-md mb-6 card-hover">
                        <div class="daisy-card-body">
                            <div class="flex justify-between items-center mb-4">
                                <h2 class="daisy-card-title text-xl">核心功能</h2>
                                <button @click="editCoreFunction" class="daisy-btn daisy-btn-link daisy-btn-sm"
                                    v-if="!isEditingCore">
                                    <i class="fas fa-pencil-alt"></i>
                                    编辑
                                </button>
                                <button @click="saveAgentData" class="daisy-btn daisy-btn-link daisy-btn-sm" v-else>
                                    <i class="fas fa-check"></i>
                                    保存
                                </button>
                            </div>
                            <div v-if="!isEditingCore" class="edit-transition">
                                <div class="relative group">
                                    <p class="text-base-content leading-relaxed cursor-pointer hover:bg-base-200 p-2 rounded"
                                        @click="editCoreFunction">{{ agentData.agentCoreFunc || '暂无核心功能描述' }}</p>
                                    <div
                                        class="absolute -top-8 left-2 bg-base-content text-base-100 text-xs px-2 py-1 rounded opacity-0 group-hover:opacity-100 transition-opacity pointer-events-none">
                                        点击编辑
                                    </div>
                                </div>
                            </div>
                            <div v-else class="edit-transition">
                                <textarea v-model="agentData.agentCoreFunc"
                                    class="daisy-textarea daisy-textarea-bordered w-full h-24"
                                    placeholder="请输入核心功能描述..." @blur="saveAgentData" ref="coreTextarea"></textarea>
                            </div>
                        </div>
                    </div>

                    <!-- 常见搭配 -->
                    <div class="daisy-card bg-base-100 shadow-md mb-6 card-hover">
                        <div class="daisy-card-body">
                            <div class="flex justify-between items-center mb-4">
                                <h2 class="daisy-card-title text-xl">常见搭配</h2>
                                <button @click="editCommonConfig" class="daisy-btn daisy-btn-link daisy-btn-sm"
                                    v-if="!isEditingConfig">
                                    <i class="fas fa-pencil-alt"></i>
                                    编辑
                                </button>
                                <button @click="saveAgentData" class="daisy-btn daisy-btn-link daisy-btn-sm" v-else>
                                    <i class="fas fa-check"></i>
                                    保存
                                </button>
                            </div>
                            <!-- 非编辑状态：显示搭配卡片 -->
                            <div v-if="!isEditingConfig" class="grid gap-4 grid-cols-1 sm:grid-cols-2 lg:grid-cols-3">
                                <div v-for="(agent, index) in commonlyUsedAgents" :key="index"
                                    class="rounded-lg p-2 common-config-item">
                                    <div class="flex items-start gap-3 h-full">
                                        <!-- 左侧图片区域 占1/4 -->
                                        <div class="w-1/4 flex-shrink-0 h-full">
                                            <img :src="agent.agentThumbnail || '/public/img/icon/circle.png'"
                                                :alt="agent.agentName"
                                                class="h-full aspect-square object-cover rounded">
                                        </div>
                                        <!-- 右侧内容区域 占3/4 -->
                                        <div class="w-3/4 flex flex-col">
                                            <div class="flex items-center justify-between mb-2">
                                                <h3 class="font-semibold text-base truncate pr-2"
                                                    :title="agent.agentName">{{ agent.agentName }}</h3>
                                                <button title="查看仿真模型" @click="handleViewAgent(agent)" class="daisy-btn daisy-btn-link daisy-btn-sm">
                                                    <i class="fas fa-external-link-alt"></i>
                                                </button>
                                            </div>
                                            <p class="text-sm text-gray-600 line-clamp-3 flex-1"
                                                :title="agent.agentDesc">{{ agent.agentDesc || '暂无描述' }}</p>
                                        </div>
                                    </div>
                                </div>
                                <div v-if="commonlyUsedAgents.length === 0"
                                    class="col-span-full text-center text-gray-500 py-8">
                                    暂无常见搭配信息
                                </div>
                            </div>

                            <!-- 编辑状态：显示选择框和添加按钮 -->
                            <div v-else class="space-y-4">
                                <div v-for="(agent, index) in commonlyUsedAgents" :key="index"
                                    class="flex items-center gap-4 p-4 border border-gray-300 rounded-lg">
                                    <a-select v-model:value="agent.agentKey" placeholder="请选择仿真模型" class="flex-1"
                                        @change="(value) => updateSelectedAgent(index, availableAgents.find(a => a.agentKey === value))"
                                        show-search
                                        :filter-option="(input, option) => option.label.toLowerCase().includes(input.toLowerCase())">
                                        <a-select-option v-for="availableAgent in availableAgents"
                                            :key="availableAgent.agentKey" :value="availableAgent.agentKey"
                                            :label="availableAgent.agentName">
                                            <div class="flex items-center">
                                                {{ availableAgent.agentName }}
                                            </div>
                                        </a-select-option>
                                    </a-select>
                                    <button @click="removeCommonAgent(index)"
                                        class="daisy-btn daisy-btn-circle daisy-btn-error daisy-btn-sm">
                                        <i class="fas fa-times"></i>
                                    </button>
                                </div>

                                <button @click="addCommonAgent" class="daisy-btn daisy-btn-outline daisy-btn-sm ">
                                    <i class="fas fa-plus mr-2"></i>
                                    添加搭配
                                </button>
                            </div>
                        </div>
                    </div>

                    <!-- 支持的动作列表 -->
                    <div class="daisy-card bg-base-100 shadow-md mb-6 card-hover">
                        <div class="daisy-card-body">
                            <div class="flex justify-between items-center mb-4">
                                <h2 class="daisy-card-title text-xl">支持的动作列表</h2>
                            </div>
                            <div class="daisy-overflow-x-auto">
                                <table class="daisy-table daisy-table-zebra w-full">
                                    <thead>
                                        <tr>
                                            <th>动作名称</th>
                                            <th>参数信息</th>
                                            <th>模式</th>
                                            <th>功能描述</th>
                                        </tr>
                                    </thead>
                                    <tbody>
                                        <tr v-for="(action, index) in actionList" :key="index">
                                            <td>
                                                <span>{{ action.name }}</span>
                                            </td>
                                            <td>
                                                <span>{{ action.paramType }}</span>
                                            </td>
                                            <td>
                                                <span class="block truncate" :title="action.checkRunningPlan">{{
                                                    action.checkRunningPlan }}</span>
                                            </td>
                                            <td>
                                                <span>{{ action.axnDesc }}</span>
                                            </td>
                                        </tr>
                                        <tr v-if="actionList.length === 0">
                                            <td colspan="6" class="text-center text-gray-500 py-8">
                                                暂无动作列表数据
                                            </td>
                                        </tr>
                                    </tbody>
                                </table>
                            </div>
                        </div>
                    </div>

                    <!-- 支持的事件列表 -->
                    <div class="daisy-card bg-base-100 shadow-md mb-6 card-hover">
                        <div class="daisy-card-body">
                            <div class="flex justify-between items-center mb-4">
                                <h2 class="daisy-card-title text-xl">支持的事件列表</h2>
                            </div>
                            <div class="daisy-overflow-x-auto">
                                <table class="daisy-table daisy-table-zebra w-full">
                                    <thead>
                                        <tr>
                                            <th>事件名称</th>
                                            <th>感知行为过滤</th>
                                            <th>功能描述</th>
                                        </tr>
                                    </thead>
                                    <tbody>
                                        <tr v-for="(event, index) in eventList" :key="index">
                                            <td>
                                                <span>{{ event.name }}</span>
                                            </td>
                                            <td>
                                                <span class="daisy-badge daisy-badge-sm daisy-badge-info">{{
                                                    event.usageFilter }}</span>
                                            </td>
                                            <td>
                                                <span>{{ event.description }}</span>
                                            </td>
                                        </tr>
                                        <tr v-if="eventList.length === 0">
                                            <td colspan="3" class="text-center text-gray-500 py-8">
                                                暂无事件列表数据
                                            </td>
                                        </tr>
                                    </tbody>
                                </table>
                            </div>
                        </div>
                    </div>

                    <!-- 相关想定案例 -->
                    <div class="daisy-card bg-base-100 shadow-md card-hover">
                        <div class="daisy-card-body">
                            <div class="flex justify-between items-center mb-4">
                                <h2 class="daisy-card-title text-xl">相关想定案例</h2>
                                <button @click="editCases" class="daisy-btn daisy-btn-link daisy-btn-sm"
                                    v-if="!isEditingCases">
                                    <i class="fas fa-pencil-alt"></i>
                                    编辑
                                </button>
                                <button @click="saveAgentData" class="daisy-btn daisy-btn-link daisy-btn-sm" v-else>
                                    <i class="fas fa-check"></i>
                                    保存
                                </button>
                            </div>

                            <!-- 非编辑状态：显示想定案例卡片 -->
                            <div v-if="!isEditingCases" class="grid gap-4 grid-cols-1 sm:grid-cols-2 lg:grid-cols-3">
                                <div v-for="(scenario, index) in relatedScenarios" :key="index"
                                    class="daisy-card daisy-card-compact shadow-md hover:shadow-xl transition-shadow duration-300 scenario-case-item">
                                    <!-- 想定预览图 -->
                                    <figure class="relative">
                                        <img :src="scenario?.iconUrl || '/img/sim.jpg'"
                                            :alt="scenario.simulationName" class="w-full h-36 object-cover">
                                    </figure>

                                    <!-- 想定信息 -->
                                    <div class="daisy-card-body p-4 pt-2">
                                        <div class="flex justify-between items-center mb-2">
                                            <h3 class="text-lg font-medium truncate pr-2"
                                                :title="scenario?.simulationName">
                                                {{ scenario?.simulationName }}
                                            </h3>
                                            <button title="查看想定案例" @click="handleViewScenario(scenario)" class="daisy-btn daisy-btn-link daisy-btn-sm">
                                                <i class="fas fa-external-link-alt"></i>
                                            </button>
                                        </div>
                                        <p class="text-sm text-gray-500 line-clamp-3"
                                            :title="scenario['simulationNote ']">
                                            {{ scenario['simulationNote '] || '暂无描述' }}
                                        </p>
                                    </div>
                                </div>
                                <div v-if="relatedScenarios.length === 0"
                                    class="col-span-full text-center text-gray-500 py-8">
                                    暂无相关想定案例
                                </div>
                            </div>

                            <!-- 编辑状态：显示选择框和添加按钮 -->
                            <div v-else class="space-y-4">
                                <div v-for="(scenario, index) in relatedScenarios" :key="index"
                                    class="flex items-center gap-4 p-4 border border-gray-300 rounded-lg">
                                    <a-select v-model:value="scenario.simulationSig" placeholder="请选择想定案例"
                                        class="flex-1"
                                        @change="(value) => updateSelectedScenario(index, availableScenarios.find(s => s.simulationSig === value))"
                                        show-search
                                        :filter-option="(input, option) => option.label.toLowerCase().includes(input.toLowerCase())">
                                        <a-select-option v-for="availableScenario in availableScenarios"
                                            :key="availableScenario.simulationSig"
                                            :value="availableScenario.simulationSig"
                                            :label="availableScenario.simulationName">
                                            <div class="flex items-center">
                                                {{ availableScenario.simulationName }}
                                            </div>
                                        </a-select-option>
                                    </a-select>
                                    <button @click="removeRelatedScenario(index)"
                                        class="daisy-btn daisy-btn-circle daisy-btn-error daisy-btn-sm">
                                        <i class="fas fa-times"></i>
                                    </button>
                                </div>

                                <button @click="addRelatedScenario" class="daisy-btn daisy-btn-outline daisy-btn-sm">
                                    <i class="fas fa-plus mr-2"></i>
                                    添加想定案例
                                </button>
                            </div>
                        </div>
                    </div>
                </div>

                <!-- 右侧边栏 -->
                <div class="w-80">
                    <!-- 视频功能展示 -->
                    <div class="daisy-card bg-base-100 shadow-md mb-6 card-hover">
                        <div class="daisy-card-body">
                            <h3 class="daisy-card-title text-lg pb-4">视频功能展示</h3>
                            <div class="relative">
                                <div v-if="!uploadedVideo" class="video-upload-container">
                                    <a-upload-dragger v-model:fileList="fileList" name="video" :multiple="false"
                                        accept="video/*" :before-upload="beforeUpload" @change="handleChange"
                                        @drop="handleDrop" :show-upload-list="false" :custom-request="customUploadRequest" 
                                        class="custom-video-upload">
                                        <div class="upload-content text-center">
                                            <div class="upload-icon mb-4">
                                                <i class="fas fa-upload text-2xl text-gray-500"></i>
                                            </div>
                                            <div class=" text-center">点击或拖拽文件到此处可上传</div>
                                        </div>
                                    </a-upload-dragger>
                                </div>
                                <div v-else class="relative">
                                    <video :src="uploadedVideo" controls class="w-full aspect-video rounded-lg"></video>
                                    <button @click="removeVideo"
                                        class="absolute top-2 right-2 daisy-btn daisy-btn-circle daisy-btn-error daisy-btn-sm">
                                        <i class="fas fa-close"></i>
                                    </button>
                                </div>
                            </div>
                        </div>
                    </div>

                    <!-- 使用方法介绍 -->
                    <div class="daisy-card bg-base-100 shadow-md card-hover">
                        <div class="daisy-card-body">
                            <div class="flex justify-between items-center mb-4">
                                <h3 class="daisy-card-title text-lg">使用方法介绍</h3>
                                <button @click="editUsage" class="daisy-btn daisy-btn-link daisy-btn-sm"
                                    v-if="!isEditingUsage">
                                    <i class="fas fa-pencil-alt"></i>
                                    编辑
                                </button>
                                <button @click="saveAgentData" class="daisy-btn daisy-btn-link daisy-btn-sm" v-else>
                                    <i class="fas fa-check"></i>
                                    保存
                                </button>
                            </div>
                            <div v-if="!isEditingUsage" class="space-y-2">
                                <!-- <div v-for="line in usageDisplayLines" :key="line.index" :class="line.class">
                                    {{ line.text }}
                                </div> -->
                                <div>
                                    {{ agentData.agentUsage }}
                                </div>
                            </div>
                            <div v-else class="edit-transition">
                                <textarea v-model="agentData.agentUsage"
                                    class="daisy-textarea daisy-textarea-bordered w-full"
                                    style="min-height: 200px; resize: vertical;" placeholder="请输入使用方法介绍..."
                                    @blur="saveAgentData" ref="usageTextarea"></textarea>
                            </div>
                        </div>
                    </div>
                </div>
            </div>
        </div>
    </div>
</template>

<script setup>
import { ref, nextTick, computed, onMounted } from 'vue'
import { getAgentDescById, updateAgentDesc, getAllAgent, getAllSysOfSysStep,selectSim } from '../../utils/cesium.js';

import { useRouter, useRoute } from 'vue-router'
import { message } from 'ant-design-vue';
import { useStore } from 'vuex';
import axios from 'axios'
import { closeWebsocket } from '../../assets/js/socket';


const router = useRouter()
const route = useRoute()
const store = useStore()
// 编辑状态
const isEditingCore = ref(false)
const isEditingConfig = ref(false)
const isEditingCases = ref(false)
const isEditingUsage = ref(false)
let sessionUserId = sessionStorage.getItem('userId')

// 移除临时编辑变量，直接使用 agentData

const handleViewScenario = (scenario) => {
    // 禁用表格单选按钮
  store.commit('SET_GEOJSON_DATA', []);
  selectSim({
    SmiSig: scenario.simulationSig
  }).then(res => {
    if(res.code === 200) {
      router.push({
        path: '/situationPage',
        query: {
          name: scenario.simulationName,
          simulationSig: scenario.simulationSig,
          startType: 'simulation',
          type: 'edit',
          simulationStatus: scenario.simulationStatus,
          isMineScenario: scenario.audit ? scenario.audit.createdById === sessionUserId : false 
        }
      })
      closeWebsocket()
      store.commit('SET_selectReviewDataId', '');  //存储选中的回放id
      store.commit('SET_reviewData', '');  //启动的回放的id
    }else{
      message.error(res.message)
    }
  })
}

// 查看仿真模型
const handleViewAgent = (agent) => {
    router.push({
        path: '/agentEditPage',
        query: {
            agentKey: agent.agentKey,
            page: 2,
            type: agent.agentType,
            status: 'update',
        }
    })
}

// 动作描述和OODA描述的解析数据
const actionList = computed(() => {
    if (!agentData.value.axns || !Array.isArray(agentData.value.axns)) return []
    return agentData.value.axns.map(action => ({
        name: action.axnNameI18n || action.axnName || action.axnKeyword,
        keyword: action.axnKeyword,
        paramType: action.vardefs && action.vardefs.length > 0
            ? action.vardefs.map(v => {
                const name = v.varNameI18n || v.varName
                const defaultValue = Array.isArray(v.varDefault) && v.varDefault.length > 0
                    ? v.varDefault.join(',')
                    : (v.varDefault || '无默认值')
                return `${name}：${defaultValue}`
            }).join('; ')
            : '无参数',
        focus: action.actionTypeOODA || '系统维护',
        axnDesc: action.axnDesc || '暂无描述',
        runningPlan: action.axnRunningPlan || 0,
        checkRunningPlan: getRunningPlanDisplay(action.axnRunningPlan),
        activated: action.axnActivated,
        async: action.axnAsync,
        focusClass: getFocusClass(action.actionTypeOODA || '系统维护')
    }))
})

// 获取焦点类型对应的样式类
const getFocusClass = (focus) => {
    switch (focus) {
        case '导弹制导':
            return 'daisy-badge-error'
        case '首次生成':
            return 'daisy-badge-warning'
        case '系统维护':
        default:
            return 'daisy-badge-neutral'
    }
}

// 获取运行计划的显示文本
const getRunningPlanDisplay = (axnRunningPlan) => {
    if (axnRunningPlan >= 100) {
        return `PerfByTimer按照一定的调用间隔触发定时器调用 (${axnRunningPlan}ms)`
    } else {
        switch (axnRunningPlan) {
            case 0:
                return 'PerfOnce人在环手动调用，将会显示在操作界面上'
            case 1:
                return 'PerfAsPreplan是作为目标动作预案呈现的动作，将会出现在装备目标动作预案列表中'
            case -1:
                return 'PerfByStep每次指定到当前Agent之后调用'
            default:
                return `未知模式 (${axnRunningPlan})`
        }
    }
}

const eventList = computed(() => {
    if (!agentData.value.oodas || !Array.isArray(agentData.value.oodas)) return []
    return agentData.value.oodas.map(ooda => ({
        name: ooda.oodaNameI18n || ooda.oodaName || `事件_${ooda.scriptId}`,
        scriptId: ooda.scriptId,
        usageFilter: getOodaUsageFilterText(ooda.oodaUsageFilter),
        activated: ooda.oodaActivated,
        version: ooda.oodaVersion,
        description: ooda.oodaDesc || getOodaScriptSummary(ooda.oodaScript),
        scriptLang: ooda.scriptLang === 0 ? 'Gaea Script' : '其他语言'
    }))
})

// 获取OODA使用过滤器的文本描述
const getOodaUsageFilterText = (filter) => {
    switch (filter) {
        case 0:
            return '(UNDEFINED)未定义'
        case 1:
            return '(ECHOSENSE)回波'
        case 2:
            return '(INTFERNCE)干扰'
        case 3:
            return '(SUPRESSOR)压制'
        case 4:
            return '(LASERBURN)激光烧蚀'
        case 5:
            return '(VIBRATION)振动'
        case 6:
            return '(MCRWVBURN)微波烧蚀'
        case 7:
            return '(SHOCKWAVE)激波'
        case 8:
            return '(DETECTION)感知'
        case 9:
            return '(EXPLOSION)爆炸'
        case 253:
            return '(SPACEOVLP)空间覆盖'
        case 254:
            return '(__COMM___)通信'
        case 255:
            return '(_INFRARED)红外辐射'
        default:
            return `[${filter}]未知类型`
    }
}

// 获取OODA脚本的简要描述
const getOodaScriptSummary = (scriptArray) => {
    if (!scriptArray || scriptArray.length === 0) return '无脚本内容'

    // 提取注释作为描述
    const comments = scriptArray.filter(line => line.trim().startsWith('//'))
    if (comments.length > 0) {
        return comments[0].replace('//', '').trim()
    }

    // 如果没有注释，返回脚本行数
    const codeLines = scriptArray.filter(line => line.trim() && !line.trim().startsWith('//'))
    return `包含 ${codeLines.length} 行代码`
}

// 视频上传
const uploadedVideo = ref(null)
const fileList = ref([])
const agentData = ref({})
const uploadProgress = ref(0)
// 模板引用
const coreTextarea = ref(null)
const usageTextarea = ref(null)

// 常见搭配相关
const availableAgents = ref([]) // 可选择的仿真模型列表

// 想定案例相关
const availableScenarios = ref([]) // 可选择的想定案例列表

// 计算属性：解析常见搭配数据
const commonlyUsedAgents = computed({
    get () {
        // 如果是字符串，解析成数组；如果已经是数组，直接返回
        if (typeof agentData.value.agentCommonlyUsed === 'string') {
            try {
                return JSON.parse(agentData.value.agentCommonlyUsed || '[]')
            } catch {
                return []
            }
        }
        return agentData.value.agentCommonlyUsed || []
    },
    set (value) {
        // 直接设置为数组，不转换为字符串
        agentData.value.agentCommonlyUsed = value
    }
})

// 计算属性：解析想定案例数据
const relatedScenarios = computed({
    get () {
        let scenarios = []
        // 如果是字符串，解析成数组；如果已经是数组，直接返回
        if (typeof agentData.value.relatedSimulation === 'string') {
            try {
                scenarios = JSON.parse(agentData.value.relatedSimulation || '[]')
            } catch {
                scenarios = []
            }
        } else {
            scenarios = agentData.value.relatedSimulation || []
        }
        
        // 过滤掉 null、undefined 和空对象的值
        return scenarios.filter(item => 
            item !== null && 
            item !== undefined && 
            typeof item === 'object' && 
            Object.keys(item).length > 0
        )
    },
    set (value) {
        // 过滤掉无效值后再设置
        const filteredValue = value.filter(item => 
            item !== null && 
            item !== undefined && 
            typeof item === 'object' && 
            Object.keys(item).length > 0
        )
        agentData.value.relatedSimulation = filteredValue
    }
})

// 计算属性：将字符串转换为显示格式（暂时不使用）
const _usageDisplayLines = computed(() => {
    const usageText = agentData.value.agentUsage || ''
    if (!usageText) return []

    return usageText.split('\n').map((line, index) => {
        const trimmedLine = line.trim()
        if (!trimmedLine) {
            return { text: '', class: 'h-2', index }
        } else if (trimmedLine.startsWith('- ')) {
            return {
                text: '• ' + trimmedLine.substring(2),
                class: 'text-sm text-gray-600 ml-4',
                index
            }
        } else {
            return {
                text: trimmedLine,
                class: 'font-semibold text-sm mb-1',
                index
            }
        }
    })
})

onMounted(() => {
    getAllAgentData()
    getAllScenariosData()
    getAgentData()
})

//获取所有仿真模型
const getAllAgentData = async () => {
    const res = await getAllAgent({
        pageNum: 1,
        findUserId: '',
        pageSize: 9999,
    })
    if (res.code === 200) {
        availableAgents.value = res.data.content
    }
}

//获取所有想定案例
const getAllScenariosData = async () => {
    const res = await getAllSysOfSysStep({
        pageNum: 1,
        pageSize: 9999,
        findUserId: '',
        status: '',
        order: 'desc',
    })
    if (res.code === 200) {
        availableScenarios.value = res.data.content
    }
}


//保存仿真模型数据
const saveAgentData = async (skipValidation = false) => {
    // 如果不跳过验证，进行编辑状态验证
    if (!skipValidation) {
        // 验证常见搭配是否有空选择
        if (isEditingConfig.value) {
            const hasEmptySelection = commonlyUsedAgents.value.some(item => !item.agentKey)
            if (hasEmptySelection) {
                message.error('请填写所有常见搭配选项')
                return
            }
        }
        
        // 验证想定案例是否有空选择
        if (isEditingCases.value) {
            const hasEmptyScenarioSelection = relatedScenarios.value.some(item => !item.simulationSig)
            if (hasEmptyScenarioSelection) {
                message.error('请填写所有想定案例选项')
                return
            }
        }
    }
    
    const res = await updateAgentDesc(agentData.value)
    if (res.code === 200) {
        message.success('保存成功')
        // 关闭所有编辑状态
        isEditingCore.value = false
        isEditingConfig.value = false
        isEditingCases.value = false
        isEditingUsage.value = false
    } else {
        if (!skipValidation) {
            message.error('保存失败')
        }
        throw new Error(res.message || '保存失败')
    }
}

//获取agentData数据
const getAgentData = async () => {
    const agent = await getAgentDescById({ id: route.query.agentKey })
    if (agent.code === 200) {
        agentData.value = agent.data
        // 如果已有视频URL，显示视频
        if (agentData.value.agentVideoUrl) {
            uploadedVideo.value = agentData.value.agentVideoUrl
        }
    }
}

//点击面包屑返回
const goBack = () => {
    const navigationSource = sessionStorage.getItem('navigationSource');
    if (navigationSource === 'mineModelList') {
        sessionStorage.removeItem('navigationSource');
        router.push({ path: '/mineModelList' });
        return;
    }
    if (navigationSource === 'agentModelList') {
        sessionStorage.removeItem('navigationSource');
        router.push({ path: '/agentModelList' });
        return;
    }
    router.push({ path: '/mineModelList' });
}

// 编辑功能（简化版，直接操作 agentData）
const editCoreFunction = () => {
    isEditingCore.value = true
    nextTick(() => {
        if (coreTextarea.value) {
            coreTextarea.value.focus()
        }
    })
}

const editCommonConfig = () => {
    isEditingConfig.value = true
}

// 添加常见搭配
const addCommonAgent = () => {
    const newAgent = {
        agentKey: '',
        agentName: '',
        agentDesc: '',
        agentThumbnail: '',
        agentType: null
    }
    const currentAgents = commonlyUsedAgents.value
    commonlyUsedAgents.value = [...currentAgents, newAgent]
}

// 移除常见搭配
const removeCommonAgent = (index) => {
    const currentAgents = commonlyUsedAgents.value
    currentAgents.splice(index, 1)
    commonlyUsedAgents.value = [...currentAgents]
}

// 更新选择的Agent信息
const updateSelectedAgent = (index, selectedAgent) => {
    if (!selectedAgent) return
    const currentAgents = commonlyUsedAgents.value
    currentAgents[index] = {
        agentKey: selectedAgent.agentKey,
        agentName: selectedAgent.agentName,
        agentDesc: selectedAgent.agentDesc || selectedAgent.agentNameI18n || '',
        agentThumbnail: selectedAgent.modelUrlSymbols?.[0]?.thumbnail || selectedAgent.model?.thumbnail?.url || '/public/img/icon/circle.png',
        agentType: selectedAgent.agentType
    }
    commonlyUsedAgents.value = [...currentAgents]
}

const editCases = () => {
    isEditingCases.value = true
}

// 添加想定案例
const addRelatedScenario = () => {
    const newScenario = {
        simulationSig: '',
        simulationName: '',
        'simulationNote ': '', // 注意字段名后面有空格
        iconUrl: ''
    }
    const currentScenarios = relatedScenarios.value
    relatedScenarios.value = [...currentScenarios, newScenario]
}

// 移除想定案例
const removeRelatedScenario = (index) => {
    const currentScenarios = [...relatedScenarios.value]
    currentScenarios.splice(index, 1)
    // 过滤掉可能的 null 值
    relatedScenarios.value = currentScenarios.filter(item => 
        item !== null && 
        item !== undefined && 
        typeof item === 'object' && 
        Object.keys(item).length > 0
    )
}

// 更新选择的想定案例信息
const updateSelectedScenario = (index, selectedScenario) => {
    if (!selectedScenario) return

    const currentScenarios = [...relatedScenarios.value]
    currentScenarios[index] = {
        simulationSig: selectedScenario.simulationSig,
        simulationName: selectedScenario.simulationName,
        'simulationNote ': selectedScenario['simulationNote '] || selectedScenario.simulationNameI18n || '', // 注意字段名后面有空格
        iconUrl: selectedScenario.iconUrl || '/img/sim.jpg'
    }
    // 过滤掉可能的 null 值
    relatedScenarios.value = currentScenarios.filter(item => 
        item !== null && 
        item !== undefined && 
        typeof item === 'object' && 
        Object.keys(item).length > 0
    )
}

const editUsage = () => {
    isEditingUsage.value = true
    nextTick(() => {
        if (usageTextarea.value) {
            usageTextarea.value.focus()
        }
    })
}

// 视频上传处理
const beforeUpload = (file) => {
  const isVideo = file.type.startsWith('video/')
  if (!isVideo) {
    message.error('只能上传视频文件!')
    return false
  }
  const isLt100M = file.size / 1024 / 1024 < 100
  if (!isLt100M) {
    message.error('视频文件不能超过 100MB!')
    return false
  }
  return true // 允许上传
}

const handleChange = (info) => {
  const { fileList: newFileList } = info
  fileList.value = newFileList
}

// 自定义上传方法
const customUploadRequest = (options) => {
  const { file, onProgress, onSuccess, onError } = options
  
  const formData = new FormData()
  formData.append('file', file)
    
  axios.post(`${window.BaseUrl}/lavic-core/uploadModel`, formData, {
    headers: {
      'Authorization': 'admin-Token=' + sessionStorage.getItem('token'),
      'Content-Type': 'multipart/form-data'
    },
    onUploadProgress: progressEvent => {
      const percent = Math.round((progressEvent.loaded * 100) / progressEvent.total)
      uploadProgress.value = percent
      onProgress({ percent })
    }
  }).then(async (response) => {
    if (response.data.code === 200) {
      uploadedVideo.value = response.data.data
      agentData.value.agentVideoUrl = response.data.data
      onSuccess(response.data, file)
      message.success('视频上传成功')
      
      // 自动保存视频链接
      try {
        await saveAgentData(true) // 跳过验证
      } catch (error) {
        message.error('保存视频链接失败：' + error.message)
      }
    } else {
      onError(new Error(response.data.message || '上传失败'))
      message.error(response.data.message || '上传失败')
    }
  }).catch((error) => {
    onError(error)
    message.error('上传失败：' + error.message)
  }).finally(() => {
    uploadProgress.value = 0
  })
}

const handleDrop = (e) => {
    console.log('Dropped files', e.dataTransfer.files)
}

const removeVideo = () => {
    if (uploadedVideo.value) {
        URL.revokeObjectURL(uploadedVideo.value)
        uploadedVideo.value = null
        fileList.value = []
    }
}
</script>

<style scoped>
/* 页面基础样式 */
.modelInfoDetails {
    font-family: 'Inter', sans-serif;
    line-height: 1.6;
}

/* 视频上传区域自定义样式 */
.video-upload-container {
    height: 180px;
}

.custom-video-upload :deep(.ant-upload-drag) {
    border: 2px dashed #d1d5db;
    border-radius: 8px;
    background: #f9fafb;
    height: 180px;
    display: flex;
    align-items: center;
    justify-content: center;
    transition: all 0.3s ease;
}

.custom-video-upload :deep(.ant-upload-drag:hover) {
    border-color: #3b82f6;
    background: #f0f9ff;
}

.custom-video-upload :deep(.ant-upload-drag.ant-upload-drag-hover) {
    border-color: #3b82f6;
    background: #f0f9ff;
}

.upload-content {
    text-align: center;
    display: flex;
    flex-direction: column;
    align-items: center;
    justify-content: center;
    height: 100%;
}

.upload-icon {
    display: flex;
    justify-content: center;
    align-items: center;
}

.upload-text {
    color: #6b7280;
    font-size: 14px;
    margin: 0;
}

/* 表格响应式样式 */
@media (max-width: 768px) {
    .daisy-table {
        font-size: 0.875rem;
    }

    .daisy-table th,
    .daisy-table td {
        padding: 0.5rem;
    }
}

/* 编辑状态动画 */
.edit-transition {
    transition: all 0.2s ease-in-out;
}

/* 自定义徽章样式 */
.custom-badge {
    background: linear-gradient(135deg, #667eea 0%, #764ba2 100%);
    color: white;
    border: none;
}

/* 卡片阴影效果 */
.card-hover {
    transition: box-shadow 0.3s ease;
}

.card-hover:hover {
    box-shadow: 0 10px 25px rgba(0, 0, 0, 0.1);
}

/* 常见搭配样式 */
.common-config-item {
    border: 1px solid #e5e7eb;
    box-shadow: 0 2px 8px rgba(0, 0, 0, 0.08);
    transition: all 0.3s ease;
    background: #ffffff;
}

.common-config-item:hover {
    border-color: #d1d5db;
    box-shadow: 0 6px 20px rgba(0, 0, 0, 0.12);
    transform: translateY(-2px);
}


/* 搭配卡片网格样式 */
.grid-auto-fit {
    grid-template-columns: repeat(auto-fit, minmax(250px, 1fr));
}

/* 文本截断样式 */
.line-clamp-2 {
    display: -webkit-box;
    -webkit-line-clamp: 2;
    line-clamp: 2;
    -webkit-box-orient: vertical;
    overflow: hidden;
    line-height: 1.4;
    max-height: 2.8em;
}

.line-clamp-3 {
    display: -webkit-box;
    -webkit-line-clamp: 3;
    line-clamp: 3;
    -webkit-box-orient: vertical;
    overflow: hidden;
    line-height: 1.4;
    max-height: 4.2em;
}

/* 常见搭配卡片优化 */
.common-config-item {
    min-height: 120px;
}

/* 想定案例卡片样式 */
.scenario-case-item {
    background: #ffffff;
    width: 100%;
    max-width: none;
}

.scenario-case-item:hover {
    transform: translateY(-2px);
}
</style>
