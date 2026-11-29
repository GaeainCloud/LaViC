<template>
    <div class="operateFunction">
        <!-- <div style="margin-right: 5px;padding: 5px;display: flex;"> -->
        <a-flex wrap="wrap" gap="small" style="background: rgba(48, 51, 54, 0.5);">
            <div type="text" title="当前运行Hz数" v-if='stepSizeTimeData.stepFreq' class="button-container">
                {{ stepSizeTimeData.stepFreq.toFixed(2) + ' Hz' }}
            </div>
            <!-- 物理时间表 -->
            <div type="text" v-if="!mine" @click="actionHandle" style="position: relative;"
                class="button-container clock">
                <ClockModule :timeInt="stepSizeTimeData.simtimestamp.utcTimestampCur" @clockDate="clockDate" />
                <a-tooltip>
                    <template #title>仿真步长(ms) / 物理步长(ms)</template>
                    <div type="text" style="margin-left: 25px;">
                        ts/tp={{ (stepSizeTimeData.stepDt * 1000).toFixed(1) }} ms/{{ stepSizeTimeData.stepInterval }}
                        ms
                    </div>
                </a-tooltip>
            </div>
            <!-- 倍速控制条 -->
            <div type="text" class="button-container">
                <RocketOutlined title="倍速" style="padding: 4px;font-size: 20px;" />
                <a-select @change="changeSpeed" style="width: 80px;" v-model:value="speedControl"
                    :disabled="processStatus || ctrlparam == 'Unstart'">
                    <a-select-option v-for="item in filteredSpeedList" :key="item.val" :value="item.val"
                        style="width: 100%;">
                        {{ item.name }}
                    </a-select-option>
                </a-select>
            </div>
            <!-- doe运行 -->
            <div type="text" class="button-container" style="min-width: 100px;">
                <DatabaseOutlined title="运行列表" style="padding: 4px;font-size: 15px;" />
                <a-select @change="checkDoeInstance" style="width: 100px;" placeholder="请选择"
                    v-model:value="checkDoEInstanceValue">
                    <template v-if="fetching" #notFoundContent>
                        <div style="text-align: center;">
                            <a-spin size="small" />
                        </div>
                    </template>
                    <a-select-option v-for="item in simlitionIpList" :key="item.doeInstance" :value="item.doeInstance"
                        style="width: 100%;">{{ item.doeInstanceNo }}</a-select-option>
                </a-select>
            </div>
            <div type="text" class="button-container start" title="暂停仿真" v-if="ctrlparam == 'Running'"
                @click="pauseGaeactor()">
                <!-- <a-spin v-if="loading" /> -->
                <a-button :loading="loading" class="control-button">
                    <PauseOutlined style="font-size: 16px;" />
                </a-button>
            </div>
            <!-- 启动 -->
            <div type="text" class="button-container start" title="启动仿真" v-else-if="ctrlparam == 'Unstart' || ctrlparam == 'Stopping'"
                @click="startGaeactor('start')">
                <template v-if="debugStatus">
                    <a-button :loading="loading"  :disabled="ctrlparam === 'Stopping' || isEditMode" class="control-button">
                        <img src="/public/img-menu/startDebug.png" alt="Debug Start" style="width: 16px;" />
                    </a-button>
                </template>
                <template v-else>
                    <a-button
                        :loading="loading"
                        :disabled="ctrlparam === 'Stopping' || isEditMode"
                        class="control-button"
                    >
                        <CaretRightOutlined style="font-size: 16px;" />
                    </a-button>
                </template>
            </div>
            <!-- 恢复 -->
            <div type="text" class="button-container start" title="恢复仿真" v-else-if="ctrlparam == 'Paused'">
                <a-button :loading="loading" @click="resumeGaeactor()" :disabled="debugStatus" class="control-button">
                    <CaretRightOutlined  style="font-size: 16px;" />
                </a-button>
            </div>
            <!-- 停止 -->
            <div type="text" title="结束仿真" class="button-container start">
                <!-- <template v-if="debugStatus">
                    <a-button @click="endGaeactor" :disabled="ctrlparam == 'Unstart' || ctrlparam == 'Stopping'" class="control-button">
                        <img src="/public/img-menu/stopDebug.png" alt="" style="width: 16px;">
                    </a-button>
                </template> -->
                <!-- <template> -->
                    <a-button  @click="endGaeactor" :disabled="ctrlparam == 'Unstart' || ctrlparam == 'Stopping' || debugStatus" class="control-button">
                        <BorderOutlined style="font-size: 16px;" />
                    </a-button>
                <!-- </template> -->
            </div>
            <!-- 态势线 -->
            <div style="display: flex;align-items: center;">
                <div type="text" class="button-container">
                    <a-popover placement="bottomLeft" trigger="hover">
                        <template #content>
                            <a-checkbox-group @change="handleChangeLineShowType" v-model:value="selectShowLinesType">
                                <a-row>
                                    <a-col :span="12" v-for="(item) in linesTypeList" :key="item.value">
                                        <a-checkbox :value="item.value" :label="item.value">
                                            <div style="display: flex;align-items: center;">
                                                <div style="margin-right: 5px;">{{ item.label }}</div>
                                                <div v-if="item.color" :style="getColorStyle(item)"></div>
                                            </div>
                                        </a-checkbox>
                                    </a-col>
                                </a-row>
                            </a-checkbox-group>
                        </template>
                        <div>
                            <DotChartOutlined title="态势线管理" style="padding: 5px;font-size: 15px;" />
                        </div>
                    </a-popover>
                </div>
                <a-modal v-model:open="isShowProgress" :closable="false" :maskClosable="false" :keyboard="false"
                    :footer="null">
                    <div v-for="(item, index) in progressList"
                        style="display: flex;justify-content: space-between;color: #fff;padding: 10px 0;" :key="index">
                        <div>{{ item.progress }}</div>
                        <!-- 如果enable为true则显示启动成功，否则显示未启动,启动字体为绿色，未启动为红色 -->
                        <div :style="{ color: item.enable ? '#1afa29' : '#f5222d' }">{{ item.enable ? '启动成功' : '未启动' }}
                        </div>
                    </div>
                    <a-progress :percent="progressNum" status="active" />
                </a-modal>
            </div>
            <!-- -->
            <!-- 调试模式显示 -->
            <div type="text" title="调试模式" v-if="debugVis" class="button-container start">
                <a-button @click="debugHandle" :disabled="!checkDoEInstanceValue" class="control-button">
                    <BugOutlined />
                </a-button>
            </div>
            <div type="text" title="运行时添加实例" v-if="ctrlparam != 'Unstart'"
                class="button-container start">
                <a-button @click="importOpen = true" class="control-button">
                    <PlusOutlined style="font-size: 16px;" />
                </a-button>
            </div>
            <div type="text" title="编辑位置" v-if="ctrlparam === 'Unstart'" class="button-container start">
                <operateFunctionUpdateCesiumEntity ref="cesiumEditRef" />
            </div>
        </a-flex>
        <div style="display: flex;align-items: center;justify-content: center;margin-top: 5px;">
            <span>{{ rightLogLa.longitude }}</span>
            <span style="margin-left: 1rem;">{{ rightLogLa.latitude }}</span>
        </div>
        <!-- 导入实例 -->
        <importExample :importOpen="importOpen" :isRunningImport="true" v-if="importOpen" @closeForm="closeForm" />
    </div>
</template>

<script setup>
import { onMounted, ref, watch, defineEmits, onUnmounted, defineProps, createVNode, nextTick, computed } from "vue"
import ClockModule from "./clock/clockModule.vue";
import { PauseOutlined, ExclamationCircleOutlined, BorderOutlined, RocketOutlined, DotChartOutlined, DatabaseOutlined, PlusOutlined,CaretRightOutlined,BugOutlined } from '@ant-design/icons-vue';

import { updateUser, pauseSimulation, resumeDoeInstance, getSimulationById, getInstanceByConfig, getDoeById, getInstanceByAgentId, getPatternByAgentId, getAgentByAgentId, stopSimulation, startSimulation,
    getContainerStatus, getStartProgress, startService, pauseStatellite, presumeStatellite, findUserByToken ,canStartNewSimulation } from '../utils/cesium'

import { message, Modal } from 'ant-design-vue';
import { progressCtrlRest, getPrgCtrl } from '../utils/agent89Model'
import {  getReviewPrgCtrl, progressReviewCtrl } from '../utils/agent89.js'
import { useStore } from 'vuex';
import deepCopy from '/public/js/deepCopy.js';
import importExample from './importExample.vue'
import operateFunctionUpdateCesiumEntity from './cesiumVue/operateFunction_updateCesiumEntity.vue'

const mine = ref(window.mine)
const store = useStore(); // 获取 Vuex store 实例
let loading = ref(false)
let fetching = ref(true)
let heartbeat = ref(false)
let progressNum = ref(0);//启动进度条的值
const props = defineProps({
    agentValue: {
        type: Number,
        default: 0,
    },
    wayPointViewer: {
        type: Object,
    },
    reviewdata: {
        type: String
    },
    dataBuffer: {
        type: Object
    },
    modelUrlList: {
        type: Array
    }
})
let wayPointViewer = ref(props.wayPointViewer)
let speedList04 = ref([{
    val: '1.0',
    name: 'x1'
}, {
    val: '2.0',
    name: 'x2'
}, {
    val: '4.0',
    name: 'x4'
}, {
    val: ' 8.0  ',
    name: 'x8'
}])
let speedList = ref([{
    val: '1.0',
    name: 'x1'
}, {
    val: '5.0',
    name: 'x5'
}, {
    val: '10.0',
    name: 'x10'
}, 
// {
//     val: ' 20.0  ',
//     name: 'x20'
// }, {
//     val: '50.0   ',
//     name: 'x50'
// }, {
//     val: '80.0   ',
//     name: 'x80'
// }, {
//     val: '100.0  ',
//     name: 'x100'
// }
])
let progressList = ref([])
let isShowProgress = ref(false)
let importOpen = ref(false)
let ctrlparam = ref('Unstart')
let reviewParam = ref(store.getters.getReviewData)
let speedControl = ref('1.0')
const emit = defineEmits(['customEvent', 'actionhandle', 'changeImgOfModel', 'stopReview', 'initSocketReview', 'clearRunTimeData', 'runAddConfigSimlation', 'loadRunPattern', 'delCesium', 'dataBufferFunc', 'handleRev'])
let stepSizeTimeData = ref({
    stepDt: 0,
    stepInterval: 0,
    simtimestamp: {
        utcTimestampBegin: 0,
        utcTimestampCur: 0
    },
    oneSecondSimStepSecond: 0

});//仿真、物理 步长和时间
let simlitionIpList = ref([]);//实验设计中的运行的想定以及IP和端口
let checkDoEInstanceValue = null
let checkDoeInsCorrelationSimlition = ref();//选中运行的对应想定的详情
let checkDoeInsdetails = ref();//选中运行详情
let checkDoeInsDoeConfig = ref();//选中运行对应的配置详情
let btnStatus939 = ref(null)
let modelUrlList = ref(deepCopy(props.modelUrlList))
let selectShowLinesType = ref([]);//态势线显隐
let linesTypeList = ref([
    {
        value: '0',
        label: '未定义'
    },
    {
        value: '1',
        label: '回波',
        color: 'yellow'
    }, {
        value: '2',
        label: '干扰',
    }, {
        value: '3',
        label: '压制',
        color: '#ff6699'
    }, {
        value: '4',
        label: '激光烧蚀',
    }, {
        value: '5',
        label: '振动',
    }, {
        value: '6',
        label: '微波烧蚀',
    }, {
        value: '7',
        label: '激波',
        color: '#CE532B'
    }, {
        value: '8',
        label: '感知',
        color: 'white'
    }, {
        value: '9',
        label: '爆炸',
        color: 'red'
    }, {
        value: '253',
        label: '空间覆盖',
    }, {
        value: '254',
        label: '通信',
        color: '#3cfb3f'
    }, {
        value: '255',
        label: '红外辐射',
        color: '#ce2b97'
    }, {
        value: '10',
        label: '初始路径线',
        color: 'white'
    }, {
        value: '11',
        label: '历史轨迹线',
        color: 'green'
    }, 
    // {
    //     value: '12',
    //     label: '威胁轴线',
    //     color: 'red'
    // }, 
    {
        value: '13',
        label: '数据链路线',
        color: 'yellow',
        type: 'dashed'
    }, {
        value: '14',
        label: '目标线',
        color: 'yellow'
    }, {
        value: '15',
        label: '威胁线',
        color: 'red'
    }
    // ,{
    //     value: '16',
    //     label: '友军线',
    //     color:'blue'
    // }
    , {
        value: '17',
        label: '预测轨迹线',
        color: 'blue'
    }, {
        value: '18',
        label: '路径冲突线',
        color: 'red'
    }, {
        value: '19',
        label: '增益',
        color: '#e67e22'
    },
    {
        value: '20',
        label: '损失增益',
        color: '#8e44ad'
    }, {
        value: '21',
        label: '损失后功率',
        color: '#17a589'
    }
])
let isRunning = ref('')
// 定义计算属性
const filteredSpeedList = computed(() => {
    if (sessionStorage.getItem('tenantId') === '000004') {
        return speedList04.value.filter(item => item.val === '1.0' || (item.val !== '1.0' && window.mine === false));
    } else {
        return speedList.value.filter(item => item.val === '1.0' || (item.val !== '1.0' && window.mine === false));
    }
});

watch(() => props.reviewdata, (newValue) => {
    reviewParam.value = newValue
})

watch(() => store.getters.getStartSimlitionStatus, (newValue) => {
    if(newValue) {
        getDoeInstanceIp(1)
    }
})

watch(() => store.getters.getheartBeat, (newValue) => {
    newValue === 'OPEN' ? heartbeat.value = true : heartbeat.value = false
    isRunning.value = newValue
})
//监听是否为回放 
watch(() => store.getters.getReviewData, (newValue) => {
    // newValue不为空时，获取倍速开始回放
    // 为空时，停止回放，请求loadInit得到1后设置btn939的值，请求仿真配速
    if (newValue) {
        getSpeed(true)
    } else {
        getSpeed()
    }
})

// 状态
const debugVis = ref(false); // 调试显示可见性
const debugStatus = ref(false); // 调试状态
//监听是否为debug模式
watch(()=> store.getters.getdebugData, (newValue) => {
    debugVis.value = newValue
})

//监听仿真步长和物理步长
watch(() => store.getters.getStepSizeTimeData, (newValue) => {
    stepSizeTimeData.value = newValue
    if (stepSizeTimeData.value.stepInterval === 0 || stepSizeTimeData.value.stepDt === 0) {
        speedControl.value = 'NaN'
        processStatus.value = true
    } else {
        speedControl.value = stepSizeTimeData.value.oneSecondSimStepSecond + '.0'
        processStatus.value = false
    }
})

watch(() => selectShowLinesType.value, (newValue, oldValue) => {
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

//监听doe控制状态是否有变化
watch(() => store.getters.getDoeChangeStatus, async (newValue) => {
    if(newValue === 0) {
        // 如果为0则证明是点击了doe结束按钮
        loading.value = true
        processStatus.value = true
        simlitionIpList.value.length = 0;
        checkDoEInstanceValue = null
        ctrlparam.value = 'Stopping'
        emit('delCesium')
        let checkDoeInsCorrelationSimlition = await getSimulationById({
            key: store.getters.getopenScenarios
        })
        setTimeout(() => {
            emit('loadRunPattern', checkDoeInsCorrelationSimlition.data.runningPatterns, store.getters.getopenScenarios)
        }, 1000)
    }else if(newValue === -1) {
        //如果是-1则证明是Stopping关闭后的状态（防止刷新后）
        emit('delCesium')
        let checkDoeInsCorrelationSimlition = await getSimulationById({
            key: store.getters.getopenScenarios
        })
        setTimeout(() => {
            emit('loadRunPattern', checkDoeInsCorrelationSimlition.data.runningPatterns, store.getters.getopenScenarios)
        }, 1000)
        loading.value = false
        processStatus.value = false
        ctrlparam.value = 'Unstart'
        doeIp(1)
    }else{
        doeIp(1)
        checkDoeInstance(checkDoEInstanceValue, 2);
    }
})

//监听仿真状态
watch(()=>ctrlparam.value,(newValue)=>{
    setTimeout(()=>{
        if(newValue === 'Unstart') {
            //找到primitive中所有带_deleteIcon的primitive，设置其show为true
            const primitive = store.getters.getPrimitiveModel;
            for (const [key, value] of primitive) {
                if (key.includes('dialogPosition_deleteIcon')) {
                    value.show = true;
                }
            }
        }else{
            //找到primitive中所有带_deleteIcon的primitive，设置其show为false
            const primitive = store.getters.getPrimitiveModel;
            for (const [key, value] of primitive) {
                if (key.includes('dialogPosition_deleteIcon')) {
                    value.show = false;
                }
            }
        }
    },700)
    store.commit('SET_simulationStatus',newValue)
},{immediate: true})
let isEditMode = ref(false)
//监听是否进入编辑模式
watch(()=>store.getters.getIsEditMode,(newValue)=>{
    isEditMode.value = newValue
})

let doeIpInterval = ref()

const resetChannel = new BroadcastChannel('reset-map');

onMounted(() => {
    resetChannel.onmessage = (event) => {
        if (event.data === 'reset') {
            if(checkDoeInsCorrelationSimlition.value) {
                emit('delCesium','end')
                setTimeout(() => {
                    emit('loadRunPattern', checkDoeInsCorrelationSimlition.value.data.runningPatterns, store.getters.getopenScenarios,'icon')
                }, 1000);
                // 重置地图相关操作
                store.commit('SET_heartBeat', 'CLOSED');
                processStatus.value = true;
            }
        }
    }
    getDoeInstanceIp(1)
    selectShowLinesType.value = store.getters.getLineTypesShowList
    nextTick(() => {
        watchCesiumHover()
    })
})

//销毁时清除定时器
onUnmounted(() => {
    clearInterval(doeIpInterval.value);
})

//点击恢复仿真
const resumeGaeactor = () => {
    let port = window.Gaea88Url.split(':')[2].split('/')[0]
    loading.value = true
    resumeDoeInstance({
        doeInstSignature: checkDoEInstanceValue,
        doePort: port
    }).then(async res => {
        if (res.code === 200) {
            presumeStatellite().then(() => { })
            loading.value = false
            message.success('恢复成功！');
            //获取到当前运行的详情，给状态赋值控制按钮的状态
            // 获取到运行详情
            let instanceDataList = await getInstanceByConfig({
                doeSig: doeConfigSig.value,
                pageNum: 1,
                pageSize: 9999,

            })
            const matchedInstance = findDoEInstance(instanceDataList, checkDoEInstanceValue);
            ctrlparam.value = matchedInstance.doeInstanceStatus
        } else {
            message.error(res.message)
        }
    })
}

//点击暂停仿真
const pauseGaeactor = () => {
    let port = window.Gaea88Url.split(':')[2].split('/')[0]
    loading.value = true
    pauseSimulation({
        doeInstSignature: checkDoEInstanceValue,
        doePort: port
    }).then(async res => {
        if (res.code === 200) {
            pauseStatellite().then(() => { })
            loading.value = false
            message.success('暂停成功！')
            // 获取到运行详情
            let instanceDataList = await getInstanceByConfig({
                doeSig: doeConfigSig.value,
                pageNum: 1,
                pageSize: 9999,

            })
            const matchedInstance = findDoEInstance(instanceDataList, checkDoEInstanceValue);
            ctrlparam.value = matchedInstance.doeInstanceStatus
        } else {
            message.error(res.message)
        }
    })
}

// 关闭导入实例弹窗
const closeForm = () => {
    importOpen.value = false
}

//改变时调用改变用户的显示线的状态
const handleChangeLineShowType = async () => {
    findUserByToken().then(res => {
        if (res.code === 200) {
            res.data.simulationLine = selectShowLinesType.value
            updateUser(res.data).then(updateRes => {
                if (updateRes.code === 200) {
                    store.commit('SET_lineTypesShowList', selectShowLinesType.value)
                } else {
                    message.error(res.message)
                }
            })
        }
    })
}

// 控制线段显示隐藏的函数
const togglePrimitiveVisibility = (idString, visible) => {
    const primitive = store.getters.getPrimitiveModel;
    //要在这个map中找到所有包含传入的idString的primitive，设置其visible属性为visible
    for (const [key, value] of primitive) {
        if (key.includes(idString)) {
            value.show = visible;
        }
    }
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

//用于去配置详情中获取agentVarType是AgentWpkIndex的agentId
const findAgentIdsByVarType = async (data) => {
    // 使用 Set 来存储唯一的 agentId
    const agentIdsSet = new Map();
    // 检查 varSelections 是否存在且是非空数组
    if (Array.isArray(data.varSelections)) {
        for (const varSelection of data.varSelections) {
            // 检查每个 agent 的 inputVarSelections
            if (Array.isArray(varSelection.inputVarSelections)) {
                for (const inputVar of varSelection.inputVarSelections) {
                    // 检查 agentVarType 是否为 "AgentWpkIndex"
                    if (inputVar.agentVarType === "AgentWpkIndex") {
                        // 使用 Set 添加 agentId，自动去重
                        agentIdsSet.set(varSelection.agentId, varSelection.inputVarSelections);
                    }
                }
            }
        }
    }
    // 返回一个 Promise 并解决为 agentId 数组或 null
    agentIdsSet.size
    return agentIdsSet.size > 0 ? agentIdsSet : null;
}

//获取到父级并找到其路径
async function getTopLevelAgentIds (agentIdMap, scenarioSig) {
    const topLevelAgentIds = {
        parentAgent: [],
        childAgent: []
    };
    // 使用 Promise.all 并行处理所有 agentId 的获取过程
    const instancesPromises = Array.from(agentIdMap.keys()).map(agentId => {
        // 由于 Map 的键是 agentId，我们直接使用这个 agentId 获取实例
        return getInstanceByAgentId({ agentId }).then(async instance => {
            // 检查 asmParentPath 是否包含子级路径
            if (!instance.data.asmParentPath.includes('/')) {
                let InsPattern = await getPatternByAgentId({
                    simulationId: scenarioSig,
                    agentId
                })
                for (const iterator of InsPattern.data.patternAgents) {
                    if (iterator.agentId === agentId) {
                        // 如果没有子级路径，添加到顶级数组中
                        topLevelAgentIds.parentAgent.push({
                            agentId,
                            waypoints: iterator.waypoints
                        });
                    }
                }
            } else {
                let childIds = instance.data.asmParentPath.split('/')
                topLevelAgentIds.childAgent.push({
                    agentId: childIds[childIds.length - 1],
                    parentAgentId: childIds[0]
                });
            }
        }).catch(error => {
            console.error(`获取实例失败: ${agentId}`, error);
        });
    });

    // 等待所有 Promise 完成
    await Promise.all(instancesPromises);
    return topLevelAgentIds;
}

//遍历运行详情数组找到对应选中运行的对象
function findDoEInstance (data, checkInsValue) {
    // 遍历数据数组
    let forData
    if (data.data.content) {
        forData = data.data.content
    } else {
        forData = data.data
    }
    for (const item of forData) {
        // 检查当前项的 doeInstSignature 是否与 checkInsValue.doeInstance 相等
        if (item.doeInstSignature === checkInsValue) {
            // 如果找到匹配的对象，返回该对象
            return item;
        }
    }
    // 如果没有找到匹配的对象，返回 null
    return null;
}

//改变window.Gaea等IP和端口为选中的运行的服务器的ip和地址
const updateWindowGaeaIp = async (checkVal) => {
    let httpUrl = 'http://'
    let wsUrl = 'ws://'
    if(window.isHttps) {
        httpUrl = 'https://'
        wsUrl = 'wss://'
    }
    for (const iterator of checkVal.ports) {
        switch (iterator.name) {
            case 'gaeactor_hub_http_port':
                window.GaeaUrl = httpUrl + iterator.hostIP + ':' + iterator.hostPort + '/'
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
    emit('initSocketReview', window.Gaea)
}

//查找运行详情中运行参数选择的是哪个下标
function matchVarSelectionsAndCollect (matchedInstance, map) {
    // 用于存储结果的数组
    const result = [];
    // 遍历数组 a
    for (const itemA of matchedInstance) {
        // 检查 map 中的每个值
        for (const [key, varSamplesArray] of map.entries()) {
            // 在当前 map 的值中查找匹配的 varSelectionSig
            const matchingVarSample = varSamplesArray.find(
                varSample => varSample.varSelectionSig === itemA.varSelectionSig
            );
            if (matchingVarSample) {
                // 如果找到匹配项，将 map 的键和数组 a 中的 varSampleValue 组合
                result.push({
                    agentId: key,
                    varSampleValue: itemA.varSampleValue
                });
                break; // 跳出当前循环，处理数组 a 的下一项
            }
        }
    }
    // 返回结果数组
    return result;
}

// 从获取到的运行样式的数组中找到运行详情中选择的下标数据对应的实例路径
function matchAgentIdAndGetWaypoints (topLevelAgentIds, selectVarIndex) {
    // 用于存储结果的数组，每个元素是一个包含 agentId 和对应 waypoints 值的对象
    const result = [];
    // 遍历数组 topLevelAgentIds
    for (const itemA of topLevelAgentIds) {
        // 在数组 selectVarIndex 中寻找匹配的 agentId
        const itemB = selectVarIndex.find(item => item.agentId === itemA.agentId);
        if (itemB && itemA.waypoints && Array.isArray(itemA.waypoints)) {
            // 获取 waypoints 数组的下标值，假设 varSampleValue 是一个数组且有至少一个元素
            const index = parseInt(itemB.varSampleValue[0], 10);
            // 确保下标在 waypoints 数组的范围内
            if (!isNaN(index) && index >= 0 && index < itemA.waypoints.length) {
                // 获取 waypoints 数组中对应下标的值
                const waypointValue = itemA.waypoints[index];
                // 将结果存储到数组中
                result.push({
                    agentId: itemA.agentId,
                    waypointValue: waypointValue
                });
            }
        }
    }
    // 返回结果数组
    return result;
}

//获取到模型路径
const getModelUrlFormodelUrlSlim = (model) => {
    let modelSlim = modelUrlList.value.filter(item => {
        return item.sig === model;
    });
    return modelSlim[0].modelUrl
}

// 使用primitive创建线段
const createPrimitive = (key, newpositions, color, isShow) => {
    let linePrimitive = store.getters.getLinePrimitiveColl;
    if (!linePrimitive) {
        linePrimitive = new Cesium.PolylineCollection();
        store.commit('SET_linePrimitiveColl', linePrimitive);
    }
    const polyline = linePrimitive.add({
        positions: newpositions,
        width: 2.0,
        material: Cesium.Material.fromType('Color', {
            color: color
        }),
        id: key,
        show: isShow
    });
    // 将 polyline 存储到 Vuex
    store.commit('SET_PrimitiveModel', { key, value: polyline });
};

// 创建点的函数
const createPoint = (position, id, isShow) => {
    const pointPrimitives = store.getters.getPointPrimitiveColl;
    const pointWay = pointPrimitives.add({
        id: id,
        position: position,
        pixelSize: 8,
        color: Cesium.Color.BLUE,
        show: isShow
    });

    store.commit('SET_PrimitiveModel', { key: id, value: pointWay });
    return pointWay;
};

let cachedAgentData = null;
let cachedAgentKey = null;

// 验证避免重复请求
const fetchAgentData = async (agentId, agentKey) => {
    if (cachedAgentKey !== agentKey) {
        cachedAgentData = await getAgentByAgentId({ agentId: agentId })
        cachedAgentKey = agentKey;
    }
    return cachedAgentData;
};

//加载常规实体的函数
const instagentInitLoad = async (element) => {
    let agentData = await fetchAgentData(element.agentId, element.agentKey);
    let position;
    let positions = [];
    let lineTypeList = store.getters.getLineTypesShowList
    let isShow
    //如果找到为10的值则显示初始路径线
    let lineType = lineTypeList.find(item => item === 10);
    isShow = lineType ? true : false;
    for (let index = 0; index < element.waypointValue.wps.length; index++) {
        const wayEle = element.waypointValue.wps[index];
        const pos = Cesium.Cartesian3.fromDegrees(wayEle.wpsCore[0], wayEle.wpsCore[1], wayEle.wpsCore[2]);
        createPoint(pos, element.agentId + 'linePointEntity' + index);
        positions.push(pos);
    }
    const polyline = createPrimitive(element.agentId + 'lineEntity', positions, Cesium.Color.WHITE, isShow);
    // 将primitive存储到Vuex
    store.commit('SET_PrimitiveModel', { key: element.agentId + 'lineEntity', value: polyline });
    position = positions[0];
    // 加载模型
    let modelUrl = getModelUrlFormodelUrlSlim(agentData.data.modelUrlSlim);//获取到的该实例的模型url
    if(!modelUrl) {
        if(agentData.model.dimModelUrls && agentData.model.dimModelUrls.length > 0) {
            modelUrl = agentData.model.dimModelUrls[0].url
        }else {
            modelUrl = 'public/img/agent/arrow.glb'
        }
    }
    let hpr = new Cesium.HeadingPitchRoll(40, Cesium.Math.toRadians(90), 0); // 旋转90度
    let orientation = Cesium.Transforms.headingPitchRollToFixedFrame(position, hpr);
    const model = wayPointViewer.value.scene.primitives.add(
        await Cesium.Model.fromGltfAsync({
            url: modelUrl,
            id: element.agentId,
            name: 'agentKeyModel',
            modelMatrix: orientation,
            minimumPixelSize: 12,
            maximumScale: 20000,
        })
    );
    store.commit('SET_PrimitiveModel', { key: element.agentId, value: model })
}

// 加载模型
const initChildAgentModel = async (childAgents) => {
    for (const iterator of childAgents) {
        let agentData = await getAgentByAgentId({ agentId: iterator.agentId })
        let modelList = store.getters.getPrimitiveModel
        let parentModel = modelList.get(iterator.parentAgentId)
        let modelUrl = getModelUrlFormodelUrlSlim(agentData.data.modelUrlSlim);//获取到的该实例的模型url
        if(!modelUrl) {
            if(agentData.model.dimModelUrls && agentData.model.dimModelUrls.length > 0) {
                modelUrl = agentData.model.dimModelUrls[0].url
            }else {
                modelUrl = 'public/img/agent/arrow.glb'
            }
        }
        let position = Cesium.Matrix4.getTranslation(parentModel.modelMatrix, new Cesium.Cartesian3());
        let hpr = new Cesium.HeadingPitchRoll(40, Cesium.Math.toRadians(90), 0); // 旋转90度
        let orientation = Cesium.Transforms.headingPitchRollToFixedFrame(position, hpr);
        const model = wayPointViewer.value.scene.primitives.add(
            await Cesium.Model.fromGltfAsync({
                url: modelUrl,
                id: iterator.agentId,
                name: 'agentKeyModel',
                modelMatrix: orientation,
                minimumPixelSize: 12,
                maximumScale: 20000,
            })
        );
        store.commit('SET_PrimitiveModel', { key: iterator.agentId, value: model })
    }
}
let isFirtInit = true
let doeConfigSig = ref()
let instanceTimeInterval = ref(null)
//改变选中的doe详情的接口
const checkDoeInstance = async (changeValue) => {
    let checkInsValue
    store.commit('SET_operaFunCheckDoeInsId', changeValue);
    if (!isFirtInit) {
        emit('delCesium')
    }
    clearInterval(instanceTimeInterval.value)
    for (const iterator of simlitionIpList.value) {
        if (iterator.doeInstance === changeValue) {
            checkInsValue = iterator
            store.commit('SET_openScenarios', checkInsValue.scenarioSig);
            if(checkInsValue.ports) {
                checkDoEInstanceValue = checkInsValue.doeInstance
                await updateWindowGaeaIp(checkInsValue)
            }else{
                checkDoEInstanceValue = ''
            }
            // 根据id查询实验设计配置信息
            checkDoeInsDoeConfig.value = await getDoeById({
                doeSig: checkInsValue.doeConfigSig
            })
            // 获取到运行详情
            checkDoeInsdetails.value = await getInstanceByConfig({
                doeSig: checkInsValue.doeConfigSig,
                pageNum: 1,
                pageSize: 9999,

            })
            doeConfigSig.value = checkInsValue.doeConfigSig
            const matchedInstance = findDoEInstance(checkDoeInsdetails.value, checkInsValue.doeInstance);
            ctrlparam.value = matchedInstance.doeInstanceStatus
            if (ctrlparam.value === 'Starting' || ctrlparam.value === 'Stopping') {
                loading.value = true
                processStatus.value = true
                if(ctrlparam.value === 'Starting') {
                    getProgress()
                }
                instanceTimeInterval.value = setInterval(async () => {
                    // 获取到运行详情
                    let insDataList = await getInstanceByConfig({
                        doeSig: checkInsValue.doeConfigSig,
                        pageNum: 1,
                        pageSize: 9999,
                    })
                    const insData = findDoEInstance(insDataList, checkInsValue.doeInstance);
                    ctrlparam.value = insData.doeInstanceStatus
                    if (insData.doeInstanceStatus === 'Running' || insData.doeInstanceStatus === 'Unstart') {
                        clearInterval(instanceTimeInterval.value)
                        loading.value = false
                        if (insData.doeInstanceStatus === 'Running') {
                            store.commit('SET_heartBeat', 'OPEN');
                            processStatus.value = false
                        } else {
                            processStatus.value = true
                            store.commit('SET_heartBeat', 'CLOSED');
                        }
                    }
                }, 1000)
            }else{
                processStatus.value = false
                loading.value = false
                store.commit('SET_heartBeat', 'CLOSED');
            }
            // 异步调用获取到修改了路径的AgentId
            try {
                //判断运行单个想定
                if (checkDoeInsDoeConfig.value.dataisSingleton) {
                    const agentIds = await findAgentIdsByVarType(checkDoeInsDoeConfig.value.data);
                    const selectVarIndex = matchVarSelectionsAndCollect(matchedInstance.varSamples, agentIds)
                    // 根据结果进行处理
                    if (agentIds) {
                        const topLevelAgentIds = await getTopLevelAgentIds(agentIds, checkInsValue.scenarioSig);
                        let agentWayPoint = matchAgentIdAndGetWaypoints(topLevelAgentIds.parentAgent, selectVarIndex)
                        for (const agentWay of agentWayPoint) {
                            instagentInitLoad(agentWay)
                        }
                        initChildAgentModel(topLevelAgentIds.childAgent)
                    } else {
                        checkDoeInsCorrelationSimlition.value = await getSimulationById({
                            key: checkInsValue.scenarioSig
                        })
                        if (!isFirtInit) {
                            setTimeout(() => {
                                emit('loadRunPattern', checkDoeInsCorrelationSimlition.value.data.runningPatterns, checkInsValue.scenarioSig, 'icon')
                            }, 100);
                        } else {
                            isFirtInit = false
                        }
                        // 加载选中运行的想定中的数据，与常规仿真一致
                    }
                } else {
                    if(!checkInsValue.scenarioSig) {
                        return
                    }
                    checkDoeInsCorrelationSimlition.value = await getSimulationById({
                        key: checkInsValue.scenarioSig
                    })
                    if (!isFirtInit) {
                        setTimeout(() => {
                            emit('loadRunPattern', checkDoeInsCorrelationSimlition.value.data.runningPatterns, checkInsValue.scenarioSig, 'icon')
                        }, 150);
                    } else {
                        isFirtInit = false
                    }
                }
                !store.getters.getReviewData ? getSpeed() : getSpeed(true);
                btnStatus939.value = store.getters.getopenScenarios   //939状态赋值
                // setTimeout(() => {
                //     isRunCheckDoeInstance = true
                // }, 5000);
            } catch (error) {
                console.error('在查找 agentId 时发生错误:', error);
            }
            let showMJBIcon = store.getters.getshowMJBIcon
            store.commit('SET_showMJBIcon', '0');
            setTimeout(() => {
                store.commit('SET_showMJBIcon', showMJBIcon);
            }, 100);
            break
        }
    }
}

let isRunGetDoeIP = ref(false)
//获取到实验设计(doe)，正在运行的想定以及ip
const getDoeInstanceIp = (type) => {
    if (isRunGetDoeIP.value) {
        return
    }
    isRunGetDoeIP.value = true
    // doeIp(type)
    // doeIpInterval.value = setInterval(() => {
    //     doeIp(type)
    // }, 10000)
}

let checkDoEInstanceStatus = true
//非联调模式下获取ip
const doeIp = async (type) => {
    let simLition = {}
    if (window.isDebugger) {
        let simData = store.getters.getopenScenarios
        if(!simData) {
            return
        }
        simLition = {
            simulationSig: simData,
        }
    } else {
        simLition = {
            simulationSig: ''
        }
    }
    // 获取容器状态信息
    getContainerStatus(simLition).then(async res => {
        // 检查响应状态码，如果不是200则直接返回
        if (res.code !== 200) return;
        
        // 检查响应数据是否存在
        if (!res.data) return;
        
        // 如果没有运行中的实例，重置相关状态
        if (res.data.length === 0) {
            fetching.value = true;                // 设置加载状态
            checkDoEInstanceValue = null;         // 清空当前选中的实例
            simlitionIpList.value.length = 0;     // 清空实例列表
            return;
        }
        
        // 标记是否找到当前选中的实例
        let isCheckDoeInstanceFound = false;
        
        // 遍历所有返回的DoE实例
        for (const doeItem of res.data) {
            // 获取实例的详细配置信息
            let ins = await getInstanceByConfig({
                doeSig: doeItem.doeConfigSig,
                pageNum: 1,
                pageSize: 9999,
            });
            
            // 在配置中查找匹配的实例
            const matchedInstance = findDoEInstance(ins, doeItem.doeInstance);
            
            // 更新当前控制参数状态
            ctrlparam.value = matchedInstance.doeInstanceStatus;
            
            // 如果实例正在停止中，则跳过处理
            if (ctrlparam.value === 'Stopping') return;
            
            // 检查是否是当前选中的实例
            if (doeItem.doeInstance === checkDoEInstanceValue) {
                isCheckDoeInstanceFound = true;
                
                // 如果实例状态为运行中，更新实例列表
                if (doeItem.status === 'running') {
                    // 清空当前实例列表，准备重新填充
                    simlitionIpList.value.length = 0;
                    
                    // 延迟重置运行状态标志
                    setTimeout(() => {
                        isRunGetDoeIP.value = false;
                    }, 100);
                    
                    // 如果有运行中的实例，更新实例列表
                    if (res.data.length > 0) {
                        for (let index = 0; index < res.data.length; index++) {
                            const item = res.data[index];
                            simlitionIpList.value.push(item);
                            
                            // 如果是首次加载且是第一个实例，自动选中
                            if (index === 0 && type === 1 && checkDoEInstanceStatus) {
                                checkDoEInstanceStatus = false;
                                store.commit('SET_operaFunCheckDoeInsId', checkDoEInstanceValue);
                                checkDoeInstance(checkDoEInstanceValue, 2);
                            }
                        }
                    } else {
                        // 如果没有运行中的实例，设置状态为未启动
                        ctrlparam.value = 'Unstart';
                    }
                }
            }
        }
        
        // 如果未找到当前选中的实例，重置选中状态
        if (!isCheckDoeInstanceFound) {
            checkDoEInstanceValue = '';
            checkDoEInstanceStatus = true;
        }
        
        // 如果需要选择实例且当前没有选中的实例
        if (checkDoEInstanceStatus && !checkDoEInstanceValue) {
            // 清空实例列表，准备重新填充
            simlitionIpList.value.length = 0;
            
            // 延迟重置运行状态标志
            setTimeout(() => {
                isRunGetDoeIP.value = false;
            }, 100);
            
            // 重置选择状态
            checkDoEInstanceStatus = false;
            
            // 如果有运行中的实例，更新实例列表并选中第一个
            if (res.data.length > 0) {
                for (let index = 0; index < res.data.length; index++) {
                    const item = res.data[index];
                    // 设置实例名称并添加到列表
                    simlitionIpList.value.push(item);
                    
                    // 如果是首次加载且是第一个实例，自动选中
                    if (type === 1 && index === 0) {
                        checkDoEInstanceValue = item.doeInstance;
                        store.commit('SET_openScenarios', item.scenarioSig);
                        checkDoeInstance(item.doeInstance, 2);
                    }
                }
            } else {
                // 如果没有运行中的实例，设置状态为未启动
                ctrlparam.value = 'Unstart';
            }
        }
        
        // 更新加载状态和全局仿真状态
        fetching.value = false;
        store.commit('SET_startSimlitionStatus', ctrlparam.value);
    });
}

let processStatus = ref(true)

//获取到倍速
const getSpeed = async (isSpeedControlEnabled) => {
    try {
        let res;
        if (isSpeedControlEnabled) {
            res = await getReviewPrgCtrl();
        } else {
            res = await getPrgCtrl();
        }
        if (res.status === 200) {
            speedControl.value = res.data.ctrlparam + '.0';
        }
    } catch (err) {
        speedControl.value = '1.0';
        console.error('获取倍速失败:', err);
    }
}

//倍速调整
const changeSpeed = async () => {
    let data = {
        "ctrltype": "prgctrl",
        "ctrlparam": speedControl.value,
    }
    let res;
    if (store.getters.getReviewData) {
        res = await progressReviewCtrl(data);
    } else {
        res = await progressCtrlRest(data);
    }
    if (res.status === 200) {
        message.success('设置' + speedControl.value + '倍成功')
    }
}

// 调用后端接口通过doe来结束仿真
const newEndGaeactor = async () => {
    loading.value = true
    processStatus.value = true
    checkDoeInstance(checkDoEInstanceValue, 2)
    stopSimulation({
        doeInstSignature: checkDoEInstanceValue,
    }).then(async res => {
        if (res.code === 200) {
            // getDoeInstanceIp(1)
            //置空运行列表数组
            store.commit('SET_startSimlitionStatus', '');
            loading.value = false
            speedControl.value = '1.0';
            processStatus.value = true
            reviewParam.value = ''
            // clearInterval(doeIpInterval.value)
            // 发送广播消息
            resetChannel.postMessage('reset');
            if (window.isDebugger) {
                emit('delCesium','end')
                message.success('停止成功！')
                store.commit('SET_heartBeat', 'CLOSED');
                let num = store.getters.getUpdateInstanceTree
                store.commit('SET_updateInstanceTree', num++);
            }else{
                message.success('停止中，请稍后！')
                emit('initSocketReview', '');
            }
            setTimeout(() => {
                ctrlparam.value = 'Unstart'
                simlitionIpList.value.length = 0
                checkDoEInstanceValue = null
            }, 500);
        }
    })
}

//点击停止
const endGaeactor = () => {
    Modal.confirm({
        title: () => '确定要停止仿真吗?',
        icon: () => createVNode(ExclamationCircleOutlined),
        okText: () => '确认',
        okType: 'danger',
        cancelText: () => '取消',
        onOk () {
            loading.value = true
            newEndGaeactor()
            startService({
                serviceName: 'satellite'
            }).then(() => { })
            speedControl.value = '1.0';
        },
        onCancel () { },
    });
}

//启动仿真
const runSimulationUseSerId = async () => {
    message.success('正在启动，请稍后！')
    let id = store.getters.getopenScenarios
    startSimulation({
        simulationId: id,
        startType: 'simulation'
    }).then(res => {
        if (res.code === 200) {
            doeIp(1)
            if (window.isDebugger) {
                emit('initSocketReview', '')
                setTimeout(() => {
                    emit('initSocketReview', window.Gaea)
                }, 100);
                store.commit('SET_startSimlitionStatus', 'start');
                store.commit('SET_heartBeat', 'OPEN');
            } else {
                store.commit('SET_startSimlitionStatus', 'doe001');
            }
            ctrlparam.value = 'Running'
            // message.success('启动成功！');
            message.success(res.message);
            return
        } else if (res.code === 502) {
            clearInterval(getProgess.value)
            isShowProgress.value = false
            loading.value = false
            message.error(res.message, 10)
        } else {
            isShowProgress.value = false
            clearInterval(getProgess.value)
            message.error(res.message, 3)
        }
    }).catch(error => {
        clearInterval(getProgess.value)
        getProgess.value = null
        isShowProgress.value = false
        loading.value = false
        const errorMessage = error?.response?.data?.message || error?.message || '启动仿真失败'
        message.error(errorMessage, 10)
    })
}

let getProgess = ref(null)
//点击启动
const startGaeactor = async () => {
    let runList = store.getters.getRunningInsList
    if (runList.length === 0) {
        message.error('该想定无实例，请添加后再启动！')
        return
    }
    
    if (store.getters.getReviewData) {
        message.info('请关闭回放！')
        return
    }
    if (store.getters.getopenScenarios === '') {
        message.info('请选择启动的想定！')
        return
    }
    canStartNewSimulation().then(res => {
        if (res.code === 200) {
            if (ctrlparam.value === 'Unstart') {
                if (!window.mine) {
                    getProgress()
                }
                runSimulationUseSerId()
                return
            }
        } else {
            message.error(res.message)
            return
        }
    })
    
}

//获取启动进度
const getProgress = async (type) => {
    if(getProgess.value) {
        return
    }
    isShowProgress.value = true
    getProgess.value = setInterval(() => {
        if(getProgess.value === null) {
            return
        }
        // 获取到启动进度
        getStartProgress().then(res => {
            if (res.code === 200) {
                progressList.value = res.data
                let pNum = deepCopy(progressNum.value)
                let num = Math.random() * 30
                pNum += num
                progressNum.value = Number(pNum.toFixed(2))
                if (res.data.length > 0) {
                    //循环数据，获取到enable值全都为true时，清除定时器
                    let isReady = res.data.every(item => {
                        return item.enable === true
                    })
                    if (isReady) {
                        if(type === 1) {
                            getDoeInstanceIp(1)
                        }
                        progressNum.value = 100
                        setTimeout(() => {
                            isShowProgress.value = false
                            progressNum.value = 0
                            clearInterval(getProgess.value)
                            getProgess.value = null
                        }, 500);
                    }
                }
            }
        })
    }, 1000);
}

const clockDateValue = ref('')
// 时间显示
const clockDate = (date) => {
    clockDateValue.value = date
}

const rightLogLa = ref({ longitude: '', latitude: '', height: '' });  //经纬度
const watchCesiumHover = () => {
    let viewer = window.$viewer
    const handler = new Cesium.ScreenSpaceEventHandler(viewer.scene.canvas);
    handler.setInputAction((movement) => {
        // 获取点击位置的射线
        const ray = viewer.camera.getPickRay(movement.endPosition);
        // console.log('jingweidu',ray)
        // 获取射线与地球表面的交点
        const intersection = viewer.scene.globe.pick(ray, viewer.scene);

        if (intersection) {
            //   // 将世界坐标转换为经纬度
            const cartographic = Cesium.Cartographic.fromCartesian(intersection);
            const longitude = Cesium.Math.toDegrees(cartographic.longitude);
            const latitude = Cesium.Math.toDegrees(cartographic.latitude);

            const lon = (longitude >= 0) ? 'E' : 'W';
            const lat = (latitude >= 0) ? 'N' : 'S';

            rightLogLa.value.longitude = ` ${lon} ${Math.abs(longitude.toFixed(7))}°`
            rightLogLa.value.latitude = `${lat} ${Math.abs(latitude.toFixed(7))}°`

        } else {
            rightLogLa.value.longitude = 'NaN'
            rightLogLa.value.latitude = 'NaN'
            //   console.log('未获取到有效的地球表面位置');
        }
    }, Cesium.ScreenSpaceEventType.MOUSE_MOVE);
}

// 切换调试模式的处理方法
const debugHandle = () =>{
    // 切换调试状态
    debugStatus.value = !debugStatus.value
    
    // 如果打开调试工具，则暂停仿真
    if (debugStatus.value) {
        pauseGaeactor()
    } else {
        // 如果关闭调试工具，则清除地图上的实例位置图标并继续运行仿真
        // 清除地图上的所有调试位置图标
        const viewer = window.$viewer;
        if (viewer) {
            // 查找并移除所有以_debuggerPos结尾的实体
            const entitiesToRemove = [];
            viewer.entities.values.forEach(entity => {
                if (entity.id && entity.id.endsWith('_debuggerPos')) {
                    entitiesToRemove.push(entity);
                }
            });
            
            // 移除找到的实体
            entitiesToRemove.forEach(entity => {
                viewer.entities.remove(entity);
            });
        }
        
        // 继续运行仿真
        resumeGaeactor()
    }
    
    // 更新Vuex状态
    store.commit('SET_debugDataVis', debugStatus.value);
}

</script>

<style lang="scss">
.start {
    position: relative;
    z-index: 99;
}

.control-button {
    border: 0;
    background: none;
    display: flex;
    justify-content: center;
    align-items: center;
    padding: 0;
}
.operateFunction {
    position: absolute;
    top: 5px;
    left: 30%;
    user-select: none;
    color: #fff;
    cursor: pointer;
    z-index: 99;
    
    @media screen and (max-width: 1800px) {
        left: 25%; // 在小屏幕时向左偏移
    }
    
    @media screen and (max-width: 1600px) {
        left: 50px; // 在更小的屏幕时进一步向左偏移
    }
    
    @media screen and (max-width: 1040px) {
        left: 50px; // 在非常小的屏幕时靠左对齐
        .ant-flex {
            .button-container {
                margin-bottom: 5px; // 增加按钮之间的垂直间距
            }
        }
    }
}

.operateFunction .ant-select:not(.ant-select-customize-input) .ant-select-selector {
    // background: rgba(48, 51, 54,0.6) !important;
    border: solid 1px rgba(0, 0, 0, 0) !important;
}

.operateFunction .ant-select-single.ant-select-open .ant-select-selection-item {
    color: rgba(255, 255, 255, 0.3);
}

.operateFunction .button-container {
    // border-radius: 1px;
    // margin-right: 5px;
    // width: 30px;
    height: 32px;
    padding: 4px;
    display: flex;
    flex-direction: row;
    justify-content: center;
    align-items: center;
}

.operateFunction .disabled {
    opacity: 0.5;
    /* 降低按钮的不透明度 */
    pointer-events: none;
    /* 禁止按钮被点击 */
    /* 添加任何其他样式以指示按钮的禁用状态 */
}

.webDrawSelect {
    position: absolute;
}

.ant-progress-text {
    color: #fff !important;
}

.ant-popover-inner {
    max-width: 300px;
}
</style>
