<template>
    <!-- 情报板 -->
    <div class="intell" >
        <div class="top">
            <div class="left">
                <div class="toolbar-button">
                    <button class="daisy-btn daisy-btn-sm daisy-btn-warning" title="返回" @click="goBack">
                        <i class="fas fa-arrow-left"></i>
                    </button>
                </div>
                <!-- <div class="toolbar-info">
                    <div class="info-content">
                        <i class="fas fa-chart-line mr-2"></i>
                        <span>目标识别</span>
                    </div>
                </div> -->
            </div>
            <div class="right">
                <!-- 使用简单的侧边栏而不是复杂的drawer -->
                <div class="sidebar" :class="{'sidebar-open': open}">
                    <div class="sidebar-content daisy-bg-base-100 p-4">
                        <!-- 使用DaisyUI的tabs -->
                        <div class="daisy-tabs daisy-tabs-lift mb-4">
                            <input type="radio" name="intelligence_tabs" class="daisy-tab" aria-label="目标识别" 
                                :checked="activeKey === '1'" 
                                @change="changeTab('1')" />
                            <!-- 目标识别内容 -->
                            <div class="daisy-tab-content p-3 border-base-300" v-if="activeKey === '1'">
                                <div class="flex h-[calc(100vh-400px)] overflow-y-auto">
                                    <div class="w-3/5 border-r border-gray-200">
                                        <div id="targetData" class="w-full h-full"></div>
                                    </div>
                                    <div class="w-2/5 pl-5 h-full">
                                        <div class="w-full">
                                            <div class="w-full h-full">
                                                <div class="daisy-form-control">
                                                    <div class="grid grid-cols-2 gap-4">
                                                        <div>
                                                            <label class="daisy-label">
                                                                <span class="daisy-label-text">经度</span>
                                                            </label>
                                                            <span class="text-sm">{{ targetDetails.alon || 0 + '°' }}</span>
                                                        </div>
                                                        <div>
                                                            <label class="daisy-label">
                                                                <span class="daisy-label-text">纬度</span>
                                                            </label>
                                                            <span class="text-sm">{{ targetDetails.alat || 0 + '°' }}</span>
                                                        </div>
                                                        <div>
                                                            <label class="daisy-label">
                                                                <span class="daisy-label-text">高度</span>
                                                            </label>
                                                            <span class="text-sm">{{ targetDetails.ahgt || 0 + 'm' }}</span>
                                                        </div>
                                                        <div>
                                                            <label class="daisy-label">
                                                                <span class="daisy-label-text">距离</span>
                                                            </label>
                                                            <span class="text-sm">{{ targetDetails.distab || 0 + 'm' }}</span>
                                                        </div>
                                                        <div>
                                                            <label class="daisy-label">
                                                                <span class="daisy-label-text">方位</span>
                                                            </label>
                                                            <span class="text-sm">{{ targetDetails.direction }}</span>
                                                        </div>
                                                        <div>
                                                            <label class="daisy-label">
                                                                <span class="daisy-label-text">速度</span>
                                                            </label>
                                                            <span class="text-sm">{{ targetDetails.speed + 'm/s' }}</span>
                                                        </div>
                                                    </div>
                                                </div>
                                            </div>
                                        </div>
                                    </div>
                                </div>
                            </div>

                            <input type="radio" name="intelligence_tabs" class="daisy-tab" aria-label="指派" 
                                :checked="activeKey === '2'" 
                                @change="changeTab('2')" />
                            <!-- 指派内容 -->
                            <div class="daisy-tab-content p-3 border-base-300" v-if="activeKey === '2'">
                                <div class="mb-6">
                                    <div class="flex justify-between items-center mb-4">
                                        <span class="text-lg font-semibold text-gray-800">子级列表</span>
                                        <button class="modern-btn modern-btn-primary" @click="setAgentsListToAxn(1)">
                                            <i class="fas fa-arrow-right mr-1"></i>
                                            挂载
                                        </button>
                                    </div>
                                    <div class="h-56 py-2 overflow-x-auto overflow-y-hidden flex gap-3">
                                        <div 
                                            v-for="(item, index) in attchAgentList" 
                                            @click.stop="clickAttch(item)" 
                                            :key="index" 
                                            :class="{'agent-card-selected': item.isSelected}"
                                            class="agent-card"
                                        >
                                            <div class="agent-card-header">
                                                <div class="target-badge">
                                                    <i class="fas fa-sitemap mr-1"></i>
                                                    <span class="target-name">{{ item.agentName }}</span>
                                                </div>
                                                <input 
                                                    type="checkbox" 
                                                    class="modern-checkbox" 
                                                    :checked="item.isSelected" 
                                                    @click.stop="item.isSelected = !item.isSelected"
                                                >
                                            </div>
                                            <div class="agent-card-body">
                                                <div class="agent-id">{{ item.agentId }}</div>
                                                <div class="agent-symbol">
                                                    <img :src="item.symbolName" alt="符号" />
                                                </div>
                                            </div>
                                        </div>
                                    </div>
                                </div>
                                
                                <div class="mb-6">
                                    <div class="flex justify-between items-center mb-4">
                                        <span class="text-lg font-semibold text-gray-800">协作列表</span>
                                        <button class="modern-btn modern-btn-primary" @click="setAgentsListToAxn(2)">
                                            <i class="fas fa-arrow-right mr-1"></i>
                                            挂载
                                        </button>
                                    </div>
                                    <div class="h-56 py-2 overflow-x-auto overflow-y-hidden flex gap-3">
                                        <div 
                                            v-for="(item, index) in cooperationList" 
                                            @click.stop="clickAttch(item)" 
                                            :key="index" 
                                            :class="{'agent-card-selected': item.isSelected}"
                                            class="agent-card"
                                        >
                                            <div class="agent-card-header">
                                                <div class="target-badge">
                                                    <span class="target-name text-white">{{ item.agentName }}</span>
                                                </div>
                                                <input 
                                                    type="checkbox" 
                                                    class="modern-checkbox" 
                                                    :checked="item.isSelected" 
                                                    @click.stop="item.isSelected = !item.isSelected"
                                                >
                                            </div>
                                            <div class="agent-card-body">
                                                <div class="agent-id">{{ item.agentId }}</div>
                                                <div class="agent-symbol">
                                                    <img :src="item.symbolName" alt="符号" />
                                                </div>
                                            </div>
                                        </div>
                                    </div>
                                </div>
                            </div>

                            <input type="radio" name="intelligence_tabs" class="daisy-tab" aria-label="载波脉冲频率" 
                                :checked="activeKey === '3'" 
                                @change="changeTab('3')" />
                            <!-- 载波脉冲频率内容 -->
                            <div class="daisy-tab-content p-3 border-base-300" v-if="activeKey === '3'">
                                <div v-for="(item,index) in agentDomainList" :key="item.sensingMediaModsig" class="mb-8">
                                    <div v-if="index > 0" class="daisy-divider"></div>
                                    <h2 class="text-xl font-bold mb-4 text-gray-800">感知范围{{ index + 1 }}</h2>
                                    <div class="flex gap-6">
                                        <div class="w-3/5">
                                            <!-- 左侧图表 -->
                                            <div :id="'freqChart'+index" class="w-full h-96 bg-white rounded-lg shadow-sm border border-gray-200 p-2"></div>
                                            <!-- 指标卡片 -->
                                            <div class="flex gap-3 mt-4">
                                                <div class="metric-card flex-1">
                                                    <div class="metric-label">当前频率</div>
                                                    <div class="metric-value text-blue-600">
                                                        {{ item.freqDataList ? item.freqDataList[item.freqDataList.length - 1]?.freqHzB + 'GHz' : '0.00GHz' }}
                                                    </div>
                                                </div>
                                                <div class="metric-card flex-1">
                                                    <div class="metric-label">信号功率</div>
                                                    <div class="metric-value text-green-600">
                                                        {{ item.freqDataList ? item.freqDataList[item.freqDataList.length - 1]?.loss + 'dB' : '0.00dB' }}
                                                    </div>
                                                </div>
                                                <div class="metric-card flex-1">
                                                    <div class="metric-label">噪声功率</div>
                                                    <div class="metric-value text-purple-600">
                                                        {{ item.freqDataList ? item.freqDataList[item.freqDataList.length - 1]?.gain + 'dB' : '0.00dB' }}
                                                    </div>
                                                </div>
                                            </div>
                                        </div>
                                        <div class="w-2/5 flex-shrink-0">
                                            <!-- 右侧参数信息 -->
                                            <div class="info-card mb-4">
                                                <h3 class="info-card-title">雷达标识</h3>
                                                <div class="info-grid">
                                                    <div class="info-item">
                                                        <span class="info-item-label">频率分布</span>
                                                        <div class="info-item-value">{{ item.smdData?.frqdist }}</div>
                                                    </div>
                                                    <div class="info-item">
                                                        <span class="info-item-label">频率均值</span>
                                                        <div class="info-item-value">{{ item.smdData?.frqmean + 'GHz' }}</div>
                                                    </div>
                                                    <div class="info-item">
                                                        <span class="info-item-label">频率标差</span>
                                                        <div class="info-item-value">{{ item.smdData?.frqvarn + 'GHz' }}</div>
                                                    </div>
                                                    <div class="info-item">
                                                        <span class="info-item-label">静默时隙</span>
                                                        <div class="info-item-value">{{ item.smdData?.silencegap + 'ms' }}</div>
                                                    </div>
                                                </div>
                                            </div>
                                            
                                            <div class="info-card mb-4">
                                                <h3 class="info-card-title">电磁波属性</h3>
                                                <div class="info-grid">
                                                    <div class="info-item">
                                                        <span class="info-item-label">电磁波属性</span>
                                                        <div class="info-item-value">
                                                            <span v-if="item.smdData?.emgwpty === 0">非电磁波</span>
                                                            <span v-else-if="item.smdData?.emgwpty === 16">γ射线</span>
                                                            <span v-else-if="item.smdData?.emgwpty === 32">X射线</span>
                                                            <span v-else-if="item.smdData?.emgwpty === 48">紫外线</span>
                                                            <span v-else-if="item.smdData?.emgwpty === 64">可见光</span>
                                                            <span v-else-if="item.smdData?.emgwpty === 96">红外线</span>
                                                            <span v-else-if="item.smdData?.emgwpty === 112">微波</span>
                                                            <span v-else-if="item.smdData?.emgwpty === 128">工业电波</span>
                                                        </div>
                                                    </div>
                                                    <div class="info-item">
                                                        <span class="info-item-label">信号发射能力</span>
                                                        <div class="info-item-value">{{ item.smdData?.passive ? '主动发' : '被动发' }}</div>
                                                    </div>
                                                    <div class="info-item">
                                                        <span class="info-item-label">电磁波功率</span>
                                                        <div class="info-item-value">{{ item.smdData?.pwr_watts + 'W' }}</div>
                                                    </div>
                                                    <div class="info-item">
                                                        <span class="info-item-label">感知范围半径</span>
                                                        <div class="info-item-value">{{ item.smdData?.radius + 'm' }}</div>
                                                    </div>
                                                    <div class="info-item">
                                                        <span class="info-item-label">波动收发特性</span>
                                                        <div class="info-item-value">
                                                            <span v-if="item.smdData?.wavesndrcv === 0">未定义</span>
                                                            <span v-else-if="item.smdData?.wavesndrcv === 1">发射接收</span>
                                                            <span v-else-if="item.smdData?.wavesndrcv === 2">只发射</span>
                                                            <span v-else-if="item.smdData?.wavesndrcv === 3">只接收</span>
                                                            <span v-else-if="item.smdData?.wavesndrcv === 254">二次回波</span>
                                                            <span v-else-if="item.smdData?.wavesndrcv === 255">一次回波</span>
                                                        </div>
                                                    </div>
                                                    <div class="info-item">
                                                        <span class="info-item-label">波动用途</span>
                                                        <div class="info-item-value">
                                                            <span v-if="item.smdData?.frqusage === 1">回波</span>
                                                            <span v-else-if="item.smdData?.frqusage === 2">干扰</span>
                                                            <span v-else-if="item.smdData?.frqusage === 3">压制</span>
                                                            <span v-else-if="item.smdData?.frqusage === 4">激光烧蚀</span>
                                                            <span v-else-if="item.smdData?.frqusage === 5">振动</span>
                                                            <span v-else-if="item.smdData?.frqusage === 6">微波烧蚀</span>
                                                            <span v-else-if="item.smdData?.frqusage === 7">激波</span>
                                                            <span v-else-if="item.smdData?.frqusage === 8">感知</span>
                                                            <span v-else-if="item.smdData?.frqusage === 9">爆炸</span>
                                                            <span v-else-if="item.smdData?.frqusage === 253">空间覆盖</span>
                                                            <span v-else-if="item.smdData?.frqusage === 254">通信</span>
                                                            <span v-else-if="item.smdData?.frqusage === 255">红外辐射</span>
                                                        </div>
                                                    </div>
                                                </div>
                                            </div>
                                            
                                            <div class="info-card">
                                                <h3 class="info-card-title">信号特征</h3>
                                                <div class="info-grid">
                                                    <div class="info-item">
                                                        <span class="info-item-label">信噪比</span>
                                                        <div class="info-item-value">{{ item.commData?.snr ? item.commData?.snr.toFixed(2) : '0' }}</div>
                                                    </div>
                                                    <div class="info-item">
                                                        <span class="info-item-label">信干比</span>
                                                        <div class="info-item-value">{{ item.commData?.sinr ? item.commData?.sinr.toFixed(2) : '0' }}</div>
                                                    </div>
                                                </div>
                                            </div>
                                        </div>
                                    </div>
                                </div>
                            </div>
                        </div>
                    </div>
                </div>
            </div>
        </div>
        <div class="bottom">
            <div v-for="(item, index) in targetList" @click.stop="clickTarget(item)" :key="index" :class="{'bg-blue-500 text-white shadow-lg': item.isSelected}" class="bottomTarget target-card cursor-pointer">
                <div class="target-card-header">
                    <div class="target-badge">
                        <i class="fas fa-crosshairs mr-1"></i>
                        <span class="target-name">{{ item.number }}</span>
                    </div>
                    <input 
                        type="checkbox" 
                        class="target-checkbox" 
                        :checked="item.isSelected" 
                        @click.stop="item.isSelected = !item.isSelected"
                    >
                </div>
                <div class="target-card-body">
                    <div class="target-info-row">
                        <i class="fas fa-compass text-blue-600"></i>
                        <span class="info-label">航向:</span>
                        <span class="info-value">{{ item.direction }}°</span>
                    </div>
                    <div class="target-info-row">
                        <i class="fas fa-tachometer-alt text-green-600"></i>
                        <span class="info-label">速度:</span>
                        <span class="info-value">{{ item.speed }} m/s</span>
                    </div>
                    <div class="target-info-row">
                        <i class="fas fa-tags text-purple-600"></i>
                        <span class="info-label">类型:</span>
                        <span class="info-value">{{ item.type }}</span>
                    </div>
                    <div class="target-info-row">
                        <i class="fas fa-wifi text-orange-600"></i>
                        <span class="info-label">IFF:</span>
                        <span class="info-value">{{ item.iff }}</span>
                    </div>
                </div>
            </div>
        </div>
    </div>
</template>

<script setup>
import { ref,onMounted ,defineEmits,nextTick, watch,onUnmounted } from "vue" 
import * as echarts from 'echarts';
import { getInstanceByAgentId,getAgentByAgentId,getInstanceBySIdAndIffCode,getPluginByType,SensingAgentQueryRunning,AttachAgentQueryRunning,TargetAgentQueryRunning,setHandleAgents,AgentQueryRunning,requestAgentSensingmediaInfo } from '../utils/cesium.js'
import { message } from 'ant-design-vue';
import { useStore } from 'vuex';
import { useRoute } from 'vue-router';

const store = useStore(); // 获取 Vuex store 实例
const route = useRoute();

let targetList = ref([])
let targetDetails = ref({})
let open = ref(false)
const emit = defineEmits(['goBack']);
let selectedId = ref('');
const props = defineProps({
    clickEntityId: {
        type: String
    },
    recordSig: {
        type: String,
        default: ''
    }
})

let checkGetId = ref(props.clickEntityId)
let agentInsData = ref()
let cooperationList = ref([])

const parseRuntimePayload = (payload, fallback = {}) => {
    if (payload === null || payload === undefined || payload === '') return fallback;
    if (typeof payload === 'string') {
        try {
            return JSON.parse(payload);
        } catch (error) {
            console.warn('解析运行态接口数据失败:', error, payload);
            return fallback;
        }
    }
    if (typeof payload === 'object') {
        if (payload.data !== undefined && !payload.sensingInfos && !payload.targetInfos && !payload.parentagentattachinfos) {
            return parseRuntimePayload(payload.data, fallback);
        }
        return payload;
    }
    return fallback;
}
let attchAgentList = ref([])
let freqDataList = ref([])
let agentDomainList = ref([])
watch(() => store.getters.getscoutData, (newVal) => {
    if(newVal) {
        console.log(newVal)
    }
})


onMounted(() => {
    getFreqDistData()
    getTargetList()
    // 现有代码
    getIndsDetails()
    
})

watch(() => props.clickEntityId, (newVal) => {
    checkGetId.value = newVal
    if (newVal) {
        getTargetList()
    }
})

watch(() => props.recordSig, (newVal) => {
    if (newVal && checkGetId.value) {
        getTargetList()
    }
})

onUnmounted(() => {
    // 清理载波脉冲频率的定时器
    clearInterval(getFreqDataInterval);
    getFreqDataInterval = null;
    
    // 清理位置更新定时器
    clearInterval(updatePositionInterval.value);
    
    // 清理目标识别图表
    if (myChart) {
        myChart.dispose();
        myChart = null;
    }
    
    // 清理载波脉冲频率图表
    if (agentDomainList.value && agentDomainList.value.length > 0) {
        agentDomainList.value.forEach(item => {
            if (item.freqChart) {
                item.freqChart.dispose();
                item.freqChart = null;
            }
        });
    }
});

let frqdistOptions = ref([])
const getFreqDistData = () => {
    getPluginByType({
        pluginType: 'freqhopping',
    }).then(res => {
        if (res.code === 200) {
            frqdistOptions.value = res.data.content
                .filter(e => !e.pluginName.startsWith('lib') && !e.pluginName.endsWith('foo')) // 过滤掉以 lib 开头或以 foo 结尾的项
                .map(e => {
                // 安全地访问 item.pluginObjectSetting.pluginNote
                const pluginNote = e.pluginObjectSetting?.pluginNote;
                const pluginNoteI18n = e.pluginObjectSetting?.pluginNoteI18n;

                let label = '';
                if (pluginNote) {
                    label += ` (${pluginNote})`; // 如果 pluginNote 存在，则也添加到 label
                }
                if (pluginNoteI18n) {
                    label += `(${pluginNoteI18n})`; // 如果 pluginNoteI18n 存在，则添加到 label
                }
                label += e.pluginName;
                // 假设如果 item.pluginObjectSetting 不存在则使用空对象 {}
                return {
                    value: e.pluginObjectSetting.pluginIndex,
                    label: label,
                    data: e.pluginObjectSetting
                }
                });
        }else{
            console.log(res.message,'情报板获取频率分布失败！')
        }
    })
}


let getFreqDataInterval = null
//获取到选择的目标的感知范围
const getAgentDomainList = () => {
    AgentQueryRunning({
        agentsId: [selectedId.value],
        recordSig: props.recordSig || store.getters.getCurrentRecordSigMap?.[route.query.simulationSig] || ''
    }).then(res => {
        if(res.code === 200) {
            let domainData = JSON.parse(res.data)
            agentDomainList.value = domainData.agentsStatus[0].agentsSeningMediasStatus
            agentDomainList.value.forEach(async item => {
                //右侧显示的静态数据从agentData中比对感知范围集合的key进行查询赋值
                await getAgentByAgentId({ agentId: selectedId.value }).then(res => {
                    if(res.code === 200) {
                        const agentData = domainData
                        agentData.fldmds.forEach(fld => {
                            if(item.sensingMediaFieldKey === fld.fldmdkey) {
                                item.smdData = fld.smds[0]
                                item.smdData.passive = fld.passive
                                item.smdData.frqdist = frqdistOptions.value.find(e => e.value === item.smdData.frqdist).label
                            }
                        })
                    }
                })
            })
            nextTick(() => {
                if(getFreqDataInterval) {
                    clearInterval(getFreqDataInterval);
                    getFreqDataInterval = null
                }
                getFreqDataInterval = setInterval(() => {
                    initFreqChart()
                }, 1000)
            })
        }
    }).catch(err => {
        message.error(err.message)
    })
}

//切换到载波脉冲频率标签时，获取载波脉冲频率数据
const changeTab = (newVal) => {
    // 更新activeKey
    activeKey.value = newVal;
    
    if(newVal === '3') {
        // 切换到载波脉冲频率标签
        timeCounter.value = 0 // 重置计数器
        getAgentDomainList()
    } else {
        // 清除载波脉冲频率的定时器
        clearInterval(getFreqDataInterval);
        getFreqDataInterval = null
        
        // 如果切换到目标识别标签，重新创建图表
        if(newVal === '1') {
            // 使用nextTick确保DOM已更新
            nextTick(() => {
                recreateTargetChart();
            });
        }
    }
}


//通过iffcode和agentId获取到协作列表
const getcoopeListByIffCodeAgentId =() => {
    getInstanceBySIdAndIffCode({
        iffcode: agentInsData.value.iffcode,
        simulationId: route.query.simulationSig,
    }).then(res => {
        if(res.code === 200) {
            cooperationList.value = res.data
            cooperationList.value.forEach(AData => {
                AData.symbolName = (AData.modelUrlSymbols?.[0]?.symbolName || AData.modelUrlSymbols?.[0]?.mapIconUrl?.url || '/img/unknow.png'),
                AData.isSelected = false
            })
        }else{
            message.error(res.message)
        }
    })
}

//获取到实例详情
const getIndsDetails =() => {
    getInstanceByAgentId({
        agentId: checkGetId.value
    }).then(res => {
        if(res.code === 200) {
            agentInsData.value = res.data
            getcoopeListByIffCodeAgentId()
        }else{
            message.error(res.message)
        }
    })
}

//挂载子级接口
const setAgent = (hash,handleId) => {
    let agentsId = []
    for (const iterator of attchAgentList.value) {
        if(iterator.isSelected) {
            agentsId.push(iterator.agentId)
        }
    }
    setHandleAgents( {
        handleagentids: [{
            "handleId": handleId,
            targetId: hash.targetInfos[0].targetId,
            "handleagentsId": agentsId
        }],
        recordSig: props.recordSig || store.getters.getCurrentRecordSigMap?.[route.query.simulationSig] || '',
    }).then(() => {
        message.success('挂载成功！')
        //挂载后跳转到动作版
        emit('goBack',2,agentsId)
    })
}

//挂载协作接口
const setAgentCoop = (hash,handleId) => {
    let agentsId = []
    for (const iterator of cooperationList.value) {
        if(iterator.isSelected) {
            agentsId.push(iterator.agentId)
        }
    }
    setHandleAgents( {
        handleagentids: [{
            "handleId": handleId,
            targetId: hash.targetInfos[0].targetId,
            "handleagentsId": agentsId
        }],
        recordSig: props.recordSig || store.getters.getCurrentRecordSigMap?.[route.query.simulationSig] || '',
    }).then(() => {
        message.success('挂载成功！')
        //挂载后跳转到动作版
        emit('goBack',2,agentsId)
    })
}

//点击挂载到鱼雷上
const setAgentsListToAxn =(type) => {
    TargetAgentQueryRunning({
        targetsId: [targetDetails.value.agnt_aid],
        recordSig: props.recordSig || store.getters.getCurrentRecordSigMap?.[route.query.simulationSig] || '',
    }).then(res => {
        let handleId = ''
        let targetData = JSON.parse(res.data)
        for (const item of targetData.targetInfos[0].targetmodsighandles) {
            if(item.modsighandle.iffcode !== item.modsighandle.biffcode) {
                handleId = item.modsighandle.handling_agnt_ids_hash_key
                break
            }
        }
        if(type === 1) {
            setAgent(targetData,handleId)
        }else{
            setAgentCoop(targetData,handleId)
        }
    })
}

//点击指派列表
const clickAttch = (item) => {
    item.isSelected = !item.isSelected
    // let entity = window.$viewer.entities.getById(item.agentId);
    // if (entity) {
    //     let position = entity.position.getValue(window.$viewer.clock.currentTime);
    //     let ellipsoid = window.$viewer.scene.globe.ellipsoid;
    //     let cartographicPosition = ellipsoid.cartesianToCartographic(position);
    //     let destination = ellipsoid.cartographicToCartesian(new Cesium.Cartographic(cartographicPosition.longitude, cartographicPosition.latitude, cartographicPosition.height + 100));
    //     window.$viewer.camera.flyTo({
    //         destination: destination,
    //         orientation: {
    //             roll: 0 // 设置相机的旋转角度
    //         }
    //     });
    // }
}

//获取到指派列表
const getActtchList = (item) => {
    AttachAgentQueryRunning({
        "agentsId": [item.agnt_bid],
        "agentLabels": [],
        "recordSig": props.recordSig || store.getters.getCurrentRecordSigMap?.[route.query.simulationSig] || '',
    }).then(res => {
        attchAgentList.value.length = 0
        let patternData = JSON.parse(res.data)
        for (const iterator of patternData.parentagentattachinfos[0].agentattachinfos[0].attachagentids) {
           let attchDetails = getInsAgentDetail(iterator)
           attchDetails.then(AData => {
                attchAgentList.value.push({
                    agentId: iterator,
                    symbolName: (AData.modelUrlSymbols?.[0]?.symbolName || AData.modelUrlSymbols?.[0]?.mapIconUrl?.url || '/img/unknow.png'),
                    agentName: AData.agentName,
                    isSelected: false
                })
            })
        }
    })
}

//根据agentId获取到agentData
const getInsAgentDetail = (id) => {
    // 返回一个 Promise
    return new Promise((resolve) => {
        getAgentByAgentId({ agentId: id })
            .then(res => {
                if (res.code === 200) {
                    resolve(res.data); // 解析并返回结果
                } else {
                    resolve(null);
                }
            })
            .catch(error => {
                console.warn('获取实例详情失败:', id, error);
                resolve(null);
            });
    });
};

// 计算两个实体之间的直线距离
function computeDistance (lon1, lat1, height1, lon2, lat2, height2) {
    // 根据两个实体的经纬度和高度创建 Cartesian3 对象
    const position1 = Cesium.Cartesian3.fromDegrees(lon1, lat1, height1);
    const position2 = Cesium.Cartesian3.fromDegrees(lon2, lat2, height2);
    
    // 计算两个实体之间的直线距离
    return Cesium.Cartesian3.distance(position1, position2);
}

const getRuntimeTargetName = (agentData, fallbackId) => {
    return agentData?.agentName || agentData?.name || fallbackId || '未知目标'
}

const buildRuntimeTarget = (targetInfo) => {
    const target = { ...targetInfo }
    target.agentName = target.agentName || target.agnt_aid
    target.number = target.number || target.agnt_aid
    target.speed = Number.isFinite(Number(target.distab)) ? Number(target.distab).toFixed(2) : '0.00'
    const direction = getAngle(target.alat, target.alon, target.blat, target.blon)
    target.direction = Number.isFinite(direction) ? direction.toFixed(2) : '0.00'
    target.iff = target.iff || target.modsig || ''
    target.xData = target.xData || {
        xLabel: target.number,
        xValue: [Number(target.distab) || 0, Number(target.ahgt) || 0]
    }
    target.yData = target.yData || {
        yLabel: target.agnt_bid,
        yValue: [0, Number(target.bhgt) || 0]
    }
    return target
}

// 获取目标列表
const getTargetList = () => {
    if (!checkGetId.value) return
    const recordSig = props.recordSig || store.getters.getCurrentRecordSigMap?.[route.query.simulationSig] || ''
    SensingAgentQueryRunning({ agentsId: [checkGetId.value], recordSig }).then(res => {
        // targetList.value = res.data.sensingInfos;
        // 循环处理每个目标
        let sensingData = parseRuntimePayload(res?.data ?? res, { sensingInfos: [] })
        const sensingInfos = Array.isArray(sensingData.sensingInfos) ? sensingData.sensingInfos : []
        targetList.value = []
        if (sensingInfos.length === 0) {
            return
        }
        for (const item of sensingInfos) {
            if (Array.isArray(item.modsigaids) && item.modsigaids.length > 0) {
                for (const itemModSig of item.modsigaids) {
                    const aidinfos = Array.isArray(itemModSig.aidinfos) ? itemModSig.aidinfos : []
                    for (const iterator of aidinfos) {
                        const targetItem = buildRuntimeTarget(iterator)
                        // 获取 A 和 B 的详细信息
                        const ADataPromise = getInsAgentDetail(iterator.agnt_aid);
                        const BDataPromise = getInsAgentDetail(iterator.agnt_bid);
                        Promise.allSettled([ADataPromise, BDataPromise]).then(([AResult, BResult]) => {
                            const AData = AResult.status === 'fulfilled' ? AResult.value : null
                            const BData = BResult.status === 'fulfilled' ? BResult.value : null
                            targetItem.agentName = getRuntimeTargetName(AData, iterator.agnt_aid)
                            targetItem.number = targetItem.agentName
                            const distance = computeDistance(iterator.alon, iterator.alat, iterator.ahgt, iterator.blon, iterator.blat, iterator.bhgt);
                            targetItem.xData = {
                                xLabel: targetItem.agentName,
                                xValue: [distance, iterator.ahgt]
                            };
                            targetItem.yData = {
                                yLabel: getRuntimeTargetName(BData, iterator.agnt_bid),
                                yValue: [0, iterator.bhgt]
                            };
                            targetItem.agentCamp = AData?.agentCamp
                            targetItem.baseAgentCamp = BData?.agentCamp
                            if (AData?.agentCamp !== BData?.agentCamp) {
                                targetList.value.push(targetItem)
                            }
                        });
                    }
                }
            }
        }
    });
};

function getAngle (lat1, lon1, lat2, lon2) {
  const deg2rad = Math.PI / 180;
  const _dlat = (lat2 - lat1) * deg2rad;
  const dlon = (lon2 - lon1) * deg2rad;
  const y = Math.sin(dlon) * Math.cos(lat2 * deg2rad);
  const x = Math.cos(lat1 * deg2rad) * Math.sin(lat2 * deg2rad) - Math.sin(lat1 * deg2rad) * Math.cos(lat2 * deg2rad) * Math.cos(dlon);
  const angle = Math.atan2(y, x) * 180 / Math.PI;
  return angle;
}
let updatePositionInterval = ref('')
//点击目标
const clickTarget = (item) => {
    clearInterval(getFreqDataInterval);
    getFreqDataInterval = null
    if (selectedId.value === item.agnt_aid) {
            open.value = false
            selectedId.value = ''
        } else {
            selectedId.value = item.agnt_aid
            open.value = true
        }
        freqDataList.value = []
        // 遍历目标列表
        for (const iterator of targetList.value) {
            // 设置选中状态
            iterator.isSelected = (item.agnt_aid === iterator.agnt_aid) && open.value;
        }
        if (open.value) {
            getActtchList(item)
            nextTick(() => {
                initLoad(item)
            })
        }
        targetDetails.value = item
        let primitiveModel = store.getters.getPrimitiveModel
        updatePositionInterval.value = setInterval(() => {
            let primitive = primitiveModel.get(item.agnt_aid)
            if (primitive) {
                //如果模型存在，那么就获取到primitve模型的位置转换为经纬高
                const modelMatrix = primitive.modelMatrix;
                // 获取模型的世界坐标
                const position = Cesium.Matrix4.getTranslation(modelMatrix, new Cesium.Cartesian3());
                // 将世界坐标转换为地理坐标（经纬度）
                const cartographic = Cesium.Cartographic.fromCartesian(position);
                const longitude = Cesium.Math.toDegrees(cartographic.longitude);
                const latitude = Cesium.Math.toDegrees(cartographic.latitude);
                const height = cartographic.height;
                targetDetails.value.alat = latitude.toFixed(6)
                targetDetails.value.alon = longitude.toFixed(6)
                targetDetails.value.ahgt = height.toFixed(2)
                //修改targetDetails.value的xData.xValue和yData.yValue
                const distance = computeDistance(latitude, longitude,height, item.blat, item.blon,item.bhgt);
                targetDetails.value.xData.xValue = [distance, height]
                targetDetails.value.yData.yValue = [0, item.bhgt]
                initLoad(targetDetails.value)
            }
        }, 1000)
}

//点击返回
const goBack = () => {
    if(window.$viewer.trackedEntity) {
        window.$viewer.trackedEntity = null;
    }
    emit('goBack',0)
}

 
 let option = {
  tooltip: {
    trigger: 'item',
    formatter: function (params) {
      return params.seriesName + '<br/>' + params.name + ': (' + params.value[0] + ', ' + params.value[1] + ')';
    },
    hideDelay: 100,
    transitionDuration: 0.2,
    backgroundColor: 'rgba(255, 255, 255, 0.95)',
    borderColor: '#e2e8f0',
    borderWidth: 1,
    textStyle: {
      color: '#374151',
      fontSize: 13
    }
  },
  dataZoom: [
    {
      type: 'inside',
      xAxisIndex: 0,
      filterMode: 'filter'
    },
    {
      type: 'inside',
      yAxisIndex: 0,
      filterMode: 'filter'
    }
  ],
  xAxis: {
    type: 'value',
    name: '距离(m)', // X 轴名称
    nameTextStyle: {
      color: '#374151',
      fontSize: 14,
      fontWeight: 'bold'
    },
    nameGap: 25,
    splitLine: {
      show: true,
      lineStyle: {
        color: '#d1d5db',
        type: 'dashed',
        width: 1
      }
    },
    axisLine: {
      show: true,
      lineStyle: {
        color: '#374151',
        width: 2
      }
    },
    axisLabel: {
      color: '#374151',
      fontSize: 12,
      fontWeight: '500'
    },
    axisTick: {
      show: true,
      lineStyle: {
        color: '#374151'
      }
    }
  },
  yAxis: {
    type: 'value',
    name: '高度(m)', // Y 轴名称
    nameTextStyle: {
      color: '#374151',
      fontSize: 14,
      fontWeight: 'bold'
    },
    nameGap: 25,
    splitLine: {
      show: true,
      lineStyle: {
        color: '#d1d5db',
        type: 'dashed',
        width: 1
      }
    },
    axisLine: {
      show: true,
      lineStyle: {
        color: '#374151',
        width: 2
      }
    },
    axisLabel: {
      color: '#374151',
      fontSize: 12,
      fontWeight: '500'
    },
    axisTick: {
      show: true,
      lineStyle: {
        color: '#374151'
      }
    }
  },
   grid: {
    show: false,
    left: '15%',
    right: '10%',
    top: '20%',
    bottom: '15%',
    containLabel: true
   },
  series: [
    {
        type: 'scatter',
        name: '目标A',
        data: [],
        symbol: 'circle', 
        symbolSize: 12,
        itemStyle: {
          color: '#3b82f6',
          borderColor: '#ffffff',
          borderWidth: 2
        },
        label: {
          show: true,
          formatter: '', 
          position: 'top',
          color: '#374151',
          fontSize: 12,
          fontWeight: 'bold',
          backgroundColor: 'rgba(255, 255, 255, 0.8)',
          borderColor: '#3b82f6',
          borderWidth: 1,
          borderRadius: 4,
          padding: [4, 8]
        }
    },
    {
        type: 'scatter',
        name: '目标B',
        data: [],
        symbol: 'circle', 
        symbolSize: 12,
        itemStyle: {
          color: '#ef4444',
          borderColor: '#ffffff',
          borderWidth: 2
        },
        label: {
          show: true,
          formatter: '', 
          position: 'bottom',
          color: '#374151',
          fontSize: 12,
          fontWeight: 'bold',
          backgroundColor: 'rgba(255, 255, 255, 0.8)',
          borderColor: '#ef4444',
          borderWidth: 1,
          borderRadius: 4,
          padding: [4, 8]
        }
    },
    {
        type: 'line',
        name: '连接线',
        data: [], 
        symbol: 'none', 
        lineStyle: {
            color: '#10b981', 
            width: 3,
            type: 'solid'
        }
    }
  ]
};
let chartDom
let myChart
const initLoad = (data) => {
    if (!data || !data.xData || !data.yData) {
        console.warn('数据不完整，无法初始化图表');
        return;
    }
    
    option.series[0].data = [data.xData.xValue]
    option.series[0].label.formatter = data.xData.xLabel
    option.series[1].data = [data.yData.yValue]
    option.series[1].label.formatter = data.yData.yLabel
    option.series[2].data = [data.xData.xValue, data.yData.yValue]

    // 只在图表不存在时创建，存在时直接更新数据
    if(!chartDom || !myChart) {
        chartDom = document.getElementById('targetData');
        if (!chartDom) {
            console.error('找不到目标识别图表容器');
            return;
        }
        myChart = echarts.init(chartDom);
        console.log('目标识别图表已初始化');
    }
    
    // 更新图表数据
    myChart.setOption(option);
}

let freqOptionTemp = {
    grid: {
        left: '12%',
        right: '8%',
        top: '12%',
        bottom: '25%',
        containLabel: true
    },
    tooltip: {
        trigger: 'axis',
        axisPointer: {
            type: 'line',
            lineStyle: {
                color: '#94a3b8',
                width: 1,
                type: 'dashed'
            },
            animation: false
        },
        backgroundColor: 'rgba(255, 255, 255, 0.95)',
        borderColor: '#e2e8f0',
        borderWidth: 1,
        textStyle: {
            color: '#374151',
            fontSize: 12
        },
        hideDelay: 100,
        transitionDuration: 0.2,
        formatter: function (params) {
            if (params && params.length > 0) {
                const data = params[0];
                return `时间: ${data.name}<br/>频率: ${data.value} GHz`;
            }
            return '';
        }
    },
    dataZoom: [
        {
            type: 'inside',
            start: 70,
            end: 100,
            filterMode: 'filter'
        },
        {
            type: 'slider',
            start: 70,
            end: 100,
            height: 20,
            bottom: 0,
            filterMode: 'filter',
            backgroundColor: '#f8fafc',
            borderColor: '#e2e8f0',
            fillerColor: 'rgba(59, 130, 246, 0.2)',
            handleStyle: {
                color: '#3b82f6'
            },
            textStyle: {
                color: '#6b7280'
            }
        }
    ],
    xAxis: {
        type: 'category',
        name: '时间(s)',
        data: [],
        nameTextStyle: {
            color: '#374151',
            fontSize: 12
        },
        axisLine: {
            lineStyle: {
                color: '#d1d5db'
            }
        },
        axisLabel: {
            color: '#6b7280',
            fontSize: 11
        },
        splitLine: {
            show: true,
            lineStyle: {
                color: '#f1f5f9',
                type: 'dashed'
            }
        }
    },
    yAxis: {
        type: 'value',
        name: '频率(GHz)',
        axisLine: {
            lineStyle: {
                color: '#d1d5db'
            }
        },
        axisLabel: {
            color: '#6b7280',
            fontSize: 11
        },
        nameTextStyle: {
            color: '#374151',
            fontSize: 12
        },
        splitLine: {
            lineStyle: {
                color: '#f1f5f9',
                type: 'dashed'
            }
        }
    },
    series: [{
        data: [],
        type: 'line',
        name: '载波频率',
        smooth: true,
        symbol: 'circle',
        symbolSize: 6,
        lineStyle: {
            color: '#3b82f6',
            width: 2
        },
        itemStyle: {
            color: '#3b82f6',
            borderColor: '#ffffff',
            borderWidth: 2
        },
        areaStyle: {
            color: {
                type: 'linear',
                x: 0,
                y: 0,
                x2: 0,
                y2: 1,
                colorStops: [{
                    offset: 0, color: 'rgba(59, 130, 246, 0.3)'
                }, {
                    offset: 1, color: 'rgba(59, 130, 246, 0.05)'
                }]
            }
        }
    }]
}

// 在 script 部分添加格式化函数
const formatScientific = (num) => {
    if (!num) return '0.00E+00';
    return Number(num).toExponential(2);
}

// 添加一个计数器变量
let timeCounter = ref(0)
let errorCount = ref(0)

// 修改初始化载波脉冲频率图表的函数
const initFreqChart = () => {
    agentDomainList.value.forEach(async (item,index) => {
        let agentComm = store.getters.getCommVerList.get(selectedId.value)
        if(agentComm) {
            if(agentComm.srcAgent === selectedId.value ) {
                item.commData = agentComm
            }
        }
        const chartDom = document.getElementById('freqChart'+index);
        if (!chartDom) return
        await requestAgentSensingmediaInfo({
            agentId: selectedId.value,
            sensingmediaId: item.sensingMediaId,
            requestRes: 255,
            requestCode: 0,
            recordSig: props.recordSig || store.getters.getCurrentRecordSigMap?.[route.query.simulationSig] || ''
        }).then(res => {
            if(res.status === 200 && res.data.coordinateFreqs?.length > 0) {
                const freqData = res.data.coordinateFreqs[0]
                freqData.freqHzB = (freqData.powergained / 1000000).toFixed(2);
                freqData.gain = formatScientific(freqData.gain);
                freqData.loss = formatScientific(freqData.loss);
                // 初始化数据和配置
                if(!item.freqDataList) {
                    item.freqDataList = []
                    item.xAxisData = []
                    item.freqOption = JSON.parse(JSON.stringify(freqOptionTemp))
                }
                
                // 添加新数据
                item.freqDataList.push(freqData)
                item.xAxisData.push(`T：${timeCounter.value}`)
                
                // 更新图表配置
                item.freqOption.xAxis.data = item.xAxisData
                item.freqOption.series[0].data.push(freqData.freqHzB)
                
                // 初始化或更新图表
                if(!item.freqChart) {
                    item.freqChart = echarts.init(chartDom)
                } else {
                    // 清除可能残留的tooltip线条
                    item.freqChart.dispatchAction({
                        type: 'hideTip'
                    });
                }
                
                // 设置图表选项，使用notMerge确保完全更新
                item.freqChart.setOption(item.freqOption, {
                    notMerge: false,
                    lazyUpdate: false
                })
                
                // 更新计数器
                timeCounter.value++
            }
        }).catch(err => {
            console.log(err,'情报板获取到脉冲频率失败！')
            errorCount.value++
            if(errorCount.value > 3) {
                clearInterval(getFreqDataInterval);
                getFreqDataInterval = null
            }
        })
    })
}


// activeKey初始值
const activeKey = ref('1')

// 强制重新创建目标识别图表（用于标签切换）
const recreateTargetChart = () => {
    // 销毁现有图表
    if (myChart) {
        myChart.dispose();
        myChart = null;
    }
    chartDom = null;
    
    // 如果有目标详情数据，重新初始化图表
    if(targetDetails.value && targetDetails.value.xData && targetDetails.value.yData) {
        // 延迟一点时间确保DOM完全渲染
        setTimeout(() => {
            initLoad(targetDetails.value);
        }, 100);
    }
}

</script>

<style>
.intell{
    position: absolute;
    top: 0;
    left: 0;
    background: transparent;
    color: inherit;
    font-family: -apple-system, BlinkMacSystemFont, 'Segoe UI', Roboto, sans-serif;
}

.intell .bottom{
    position: fixed;
    bottom: 0;
    width: 100vw;
    height: 230px;
    padding: 16px 20px;
    background: rgba(255,255,255,0.5);
    backdrop-filter: blur(10px);
    border-top: 1px solid #e2e8f0;
    display: flex;
    overflow-x: auto;
    overflow-y: hidden;
    gap: 16px;
    box-shadow: 0 -4px 6px -1px rgba(0, 0, 0, 0.05);
}

.intell .bottomTarget {
    background-color: transparent;
    border-radius: 8px;
    height: 100%;
    text-align: center;
    min-width: 200px;
    max-width: 200px;
    flex-shrink: 0;
}

/* 新的目标卡片样式 */
.target-card {
    background: linear-gradient(145deg, #ffffff, #f0f0f0);
    border: 1px solid #e0e0e0;
    border-radius: 12px;
    box-shadow: 0 4px 6px rgba(0, 0, 0, 0.1), 0 1px 3px rgba(0, 0, 0, 0.08);
    transition: all 0.3s ease;
    display: flex;
    flex-direction: column;
    overflow: hidden;
}

.target-card:hover {
    transform: translateY(-2px);
    box-shadow: 0 8px 25px rgba(0, 0, 0, 0.15);
    border-color: #3b82f6;
}

.target-card-header {
    background: linear-gradient(135deg, #3b82f6 0%, #2563eb 100%);
    color: white;
    padding: 8px 12px;
    display: flex;
    justify-content: space-between;
    align-items: center;
}

.target-badge {
    display: flex;
    align-items: center;
    font-weight: 600;
    font-size: 0.9rem;
}

.target-name {
    max-width: 120px;
    overflow: hidden;
    text-overflow: ellipsis;
    white-space: nowrap;
}

.target-checkbox {
    width: 16px;
    height: 16px;
    border-radius: 3px;
    border: 2px solid rgba(255, 255, 255, 0.8);
    background-color: transparent;
    cursor: pointer;
    transition: all 0.2s ease;
}

.target-checkbox:checked {
    background-color: #10b981;
    border-color: #10b981;
}

.target-card-body {
    flex: 1;
    padding: 8px 12px;
    display: flex;
    flex-direction: column;
    gap: 4px;
}

.target-info-row {
    display: flex;
    align-items: center;
    gap: 6px;
    font-size: 0.75rem;
    padding: 2px 0;
}

.target-info-row i {
    width: 14px;
    font-size: 0.7rem;
    text-align: center;
}

.info-label {
    font-weight: 500;
    color: #6b7280;
    min-width: 35px;
}

.info-value {
    font-weight: 600;
    color: #374151;
    flex: 1;
    text-align: left;
}

.target-card-footer {
    background-color: #f9fafb;
    border-top: 1px solid #e5e7eb;
    padding: 6px 12px;
    display: flex;
    justify-content: center;
    align-items: center;
}

.status-indicator {
    display: flex;
    align-items: center;
    gap: 4px;
    font-size: 0.7rem;
    font-weight: 500;
    color: #d97706;
}

/* 选中状态样式覆盖 */
.target-card.bg-blue-500 {
    border-color: #3b82f6 !important;
    box-shadow: 0 4px 12px rgba(59, 130, 246, 0.2) !important;
}

.target-card.bg-blue-500 .target-card-header {
    background: linear-gradient(135deg, #2563eb 0%, #1d4ed8 100%);
}

.target-card.bg-blue-500 .target-card-body .info-label,
.target-card.bg-blue-500 .target-card-body .info-value {
    color: #374151;
}

.target-card.bg-blue-500 .target-card-footer {
    background-color: #f9fafb;
    border-top-color: #e5e7eb;
}

.target-card.bg-blue-500 .status-indicator {
    color: #d97706;
}

.left{
    display: flex;
    align-items: center;
    gap: 16px;
    position: absolute;
    top: 20px;
    left: 20px;
    z-index: 1001;
}

.toolbar-button {
    display: flex;
    align-items: center;
}

.toolbar-info {
    background: rgba(255, 255, 255, 0.95);
    backdrop-filter: blur(10px);
    border: 1px solid #e2e8f0;
    border-radius: 12px;
    box-shadow: 0 4px 6px -1px rgba(0, 0, 0, 0.05);
    padding: 12px 20px;
}

.info-content {
    display: flex;
    align-items: center;
    color: #374151;
    font-weight: 600;
    font-size: 0.95rem;
}

.info-content i {
    color: #3b82f6;
}

.intell .right{
    height: calc(100vh - 230px);
    position: fixed;
    right: 0;
    top: 0;
    z-index: 100;
}

.intell .top{
    position: relative;
    width: 100%;
    height: 80px;
}

.tab-content {
    width: 100%;
    height: calc(100vh - 400px);
    overflow-y: auto;
}

/* 响应式调整 */
@media (max-width: 768px) {
    .intell .bottom {
        height: 200px;
        padding: 5px 10px;
    }
    
    .intell .bottomTarget {
        min-width: 150px;
        max-width: 150px;
    }
}

/* 侧边栏样式 */
.intell .sidebar {
    position: fixed;
    right: 0;
    top: 0;
    height: calc(100vh - 230px);
    width: 50vw;
    z-index: 1000;
    transform: translateX(100%);
    transition: transform 0.3s ease;
}

.intell .sidebar.sidebar-open {
    transform: translateX(0);
}

.intell .sidebar-content {
    width: 100%;
    height: 100%;
    background: rgba(255, 255, 255, 0.5);
    backdrop-filter: blur(12px);
    border-left: 1px solid #e2e8f0;
    box-shadow: -4px 0 12px -2px rgba(0, 0, 0, 0.08);
    overflow-y: auto;
}

/* 现代化按钮样式 */
.modern-btn {
    display: inline-flex;
    align-items: center;
    justify-content: center;
    padding: 10px 20px;
    border-radius: 8px;
    font-weight: 500;
    font-size: 0.875rem;
    transition: all 0.2s ease;
    cursor: pointer;
    border: none;
    text-decoration: none;
    box-shadow: 0 1px 3px rgba(0, 0, 0, 0.1);
}

.modern-btn-primary {
    background: linear-gradient(135deg, #3b82f6 0%, #1d4ed8 100%);
    color: white;
    box-shadow: 0 2px 4px rgba(59, 130, 246, 0.2);
}

.modern-btn-primary:hover {
    transform: translateY(-1px);
    box-shadow: 0 4px 8px rgba(59, 130, 246, 0.3);
    background: linear-gradient(135deg, #2563eb 0%, #1d4ed8 100%);
}

/* 统一的智能体卡片样式 */
.agent-card {
    background: white;
    border: 1px solid #e2e8f0;
    border-radius: 12px;
    box-shadow: 0 2px 4px rgba(0, 0, 0, 0.05);
    transition: all 0.3s ease;
    width: 200px;
    flex-shrink: 0;
    cursor: pointer;
    overflow: hidden;
}

.agent-card:hover {
    transform: translateY(-2px);
    box-shadow: 0 4px 12px rgba(0, 0, 0, 0.1);
    border-color: #3b82f6;
}

.agent-card-selected {
    border-color: #3b82f6 !important;
    box-shadow: 0 4px 12px rgba(59, 130, 246, 0.2) !important;
}

.agent-card-selected .agent-card-header {
    background: linear-gradient(135deg, #2563eb 0%, #1d4ed8 100%) !important;
}

.agent-card-header {
    background: linear-gradient(135deg, #3b82f6 0%, #2563eb 100%);
    padding: 12px;
    display: flex;
    justify-content: space-between;
    align-items: center;
}

.agent-badge {
    background: rgba(255, 255, 255, 0.2);
    color: white;
    padding: 4px 8px;
    border-radius: 6px;
    font-size: 0.8rem;
    font-weight: 600;
    max-width: 120px;
    overflow: hidden;
    text-overflow: ellipsis;
    white-space: nowrap;
}

.agent-card-body {
    background: white;
    padding: 16px;
    text-align: center;
}

.agent-id {
    font-size: 0.85rem;
    color: #6b7280;
    margin-bottom: 12px;
    font-weight: 500;
}

.agent-symbol {
    display: flex;
    justify-content: center;
    align-items: center;
}

.agent-symbol img {
    height: 50px;
    width: auto;
    object-fit: contain;
}

.modern-checkbox {
    width: 16px;
    height: 16px;
    border-radius: 4px;
    border: 2px solid rgba(255, 255, 255, 0.8);
    background-color: transparent;
    cursor: pointer;
    transition: all 0.2s ease;
}

.modern-checkbox:checked {
    background-color: #10b981;
    border-color: #10b981;
}

/* 指标卡片样式 */
.metric-card {
    background: white;
    border: 1px solid #e5e7eb;
    border-radius: 8px;
    padding: 12px;
    flex: 1;
    min-width: 110px;
    box-shadow: 0 1px 3px rgba(0, 0, 0, 0.1);
    transition: all 0.2s ease;
}

.metric-card:hover {
    transform: translateY(-1px);
    box-shadow: 0 2px 6px rgba(0, 0, 0, 0.15);
}

.metric-label {
    font-size: 0.8rem;
    color: #6b7280;
    margin-bottom: 6px;
    font-weight: 500;
}

.metric-value {
    font-size: 1.3rem;
    font-weight: 700;
    line-height: 1.2;
    word-break: break-word;
}

/* 载波脉冲频率页面布局优化 */
@media (max-width: 1200px) {
    .metric-card {
        min-width: 100px;
        padding: 10px;
    }
    
    .metric-value {
        font-size: 1.1rem;
    }
    
    .metric-label {
        font-size: 0.75rem;
    }
}

/* 信息卡片样式 */
.info-card {
    background: white;
    border: 1px solid #e5e7eb;
    border-radius: 12px;
    box-shadow: 0 2px 4px rgba(0, 0, 0, 0.05);
    overflow: hidden;
}

.info-card-title {
    background: #3b82f6;
    color: white;
    font-size: 1rem;
    font-weight: 600;
    padding: 12px 16px;
    margin: 0;
    border-bottom: none;
}

.info-grid {
    display: grid;
    grid-template-columns: 1fr 1fr;
    gap: 12px;
    padding: 16px;
    background: white;
}

.info-grid-single {
    display: flex;
    flex-direction: column;
    gap: 12px;
    padding: 16px;
    background: white;
}

.info-item {
    display: flex;
    flex-direction: column;
    gap: 4px;
}

.info-item-full {
    display: flex;
    flex-direction: column;
    gap: 4px;
}

.info-item-label {
    font-size: 0.8rem;
    color: #6b7280;
    font-weight: 500;
}

.info-item-value {
    font-size: 0.9rem;
    color: #374151;
    font-weight: 600;
}
</style>
