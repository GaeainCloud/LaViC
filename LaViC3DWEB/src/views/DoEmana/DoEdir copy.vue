<template>
    <!-- 运行编辑 -->
    <div class="doeEdir-container">
        <div class="header-container">
            <a-page-header 
                class="demo-page-header"
                title="DoE编辑参数"
                @back="handleBack"
                >
                <template #extra>
                    <a-button key="1" type="primary" @click="clickUpdate(formstate)">编辑</a-button>
                </template>
                <a-descriptions size="small" :column="3">
                    <a-descriptions-item label="选择想定">{{ formstate.attachedScenarioSig }}</a-descriptions-item>
                    <a-descriptions-item label="实验主题">{{ formstate.topic }}</a-descriptions-item>
                    <a-descriptions-item label="实验背景">{{ formstate.background }}</a-descriptions-item>
                    <a-descriptions-item label="实验目的">{{ formstate.purpose }}</a-descriptions-item>
                    <a-descriptions-item label="实验采样方法">{{ formstate.samplingMethod }}</a-descriptions-item>
                    <a-descriptions-item label="分析因子设计">{{ formstate.factorDesign }}</a-descriptions-item>
                </a-descriptions>
            </a-page-header>
        </div>
        <div class="content-container" style="color: #000;">
            <a-row>
                <a-col :span="4">
                    <a-tree
                        v-model:selectedKeys="selectedKeys"
                        show-line
                        :tree-data="treeData"
                        @select="agentSelect"
                        >
                        <template #switcherIcon="{ switcherCls }"><down-outlined :class="switcherCls" /></template>
                    </a-tree>
                </a-col>
                <a-col :span="18" style="padding: 0 10px;" v-if="treeData">
                    <a-tabs v-model:activeKey="activeKey" style="color: #fff;height: 100%" @change="paramChange">
                        <a-tab-pane key="1" tab="路径选择">
                            <!-- <cesium v-if="activeKey === '1'" :waypoints="waypoints" /> -->
                             <cesiumWaypoint v-if="activeKey === '1'&& paramSelection.agentId" :paramSelection="paramSelection" :waypoints="waypoints"></cesiumWaypoint>
                        </a-tab-pane>
                        <a-tab-pane key="input" tab="输入参数选择">
                            <InsParam  :titleName="titleName" :paramSelection="paramSelection"></InsParam>
                        </a-tab-pane>
                        <a-tab-pane key="output" tab="输出参数选择">
                            <InsParam :titleName="titleName" :paramSelection="paramSelection"></InsParam>
                        </a-tab-pane>
                        <a-tab-pane key="4" tab="Doe退出判据列表结果">
                            <a-form-item label="退出判据列表结果汇总表达式" name="criterionSummaryExpr">
                                <a-textarea v-model:value="exitingCriterionsSummary.criterionSummaryExpr" />
                            </a-form-item>
                            <div style="margin-top: 20px;text-align: center;">
                                <a-button type="primary" @click="updateDoeData">确认</a-button>
                            </div>
                        </a-tab-pane>
                        <a-tab-pane key="2" tab="起始条件配置">
                            <startConditionConfig :attachedScenarioSig="formstate.attachedScenarioSig" :formstate="formstate" :paramSelection="paramSelection"></startConditionConfig>
                        </a-tab-pane>
                        <a-tab-pane key="3" tab="终止条件配置">
                            <endConditionConfig :titleName="titleName" :attachedScenarioSig="formstate.attachedScenarioSig" :formstate="formstate" :paramSelection="paramSelection"></endConditionConfig>
                        </a-tab-pane>
                    </a-tabs>
                </a-col>
            </a-row>
        </div>
        <DoEsave v-if="DoEsaveVis == 1" :open="open" :name="'编辑'" :record="record" @handleClose="handleClose"></DoEsave>
    </div>
</template>

<script setup>
import { ref,onMounted,defineProps,defineEmits,watch } from "vue" 
import {DownOutlined} from '@ant-design/icons-vue'
import {getDoeById,getInstanceBySId,getPatternByAgentId,updateDoe } from '../../utils/cesium'
import {buildTree} from '/public/js/treeParamPath'
import cesiumWaypoint from './cesiumWaypoint.vue'
import DoEsave from './DoEsave.vue'
import InsParam from './InsParam.vue'
import startConditionConfig from './startConditionConfig.vue';//起始条件配置
import endConditionConfig from './endConditionConfig.vue';//终止条件配置
import { message } from "ant-design-vue"
import { useStore } from 'vuex';

const store = useStore(); // 获取 Vuex store 实例
const waypoints = ref([]) //路径航路信息
const record = ref({}) //编辑信息
const open = ref(false) //打开或关闭编辑窗口
const DoEsaveVis = ref(0) //编辑窗口是否可见
const paramSelection = ref({}) //参数tab传递信息
const titleName = ref('')
const props = defineProps({
    DoeRecord: {
        type: Object,
        default: () => ({})
    }
})
const emit = defineEmits(['goBack']);
let exitingCriterionsSummary = ref({
    criterionSummaryExpr: ''
})
const activeKey = ref('1');
const formstate = ref(
    {
        topic: '',
        background: '',
        purpose: '',
        samplingMethod: '',
        factorDesign: '',
        attachedScenarioSig: ''
    }
)

const selectedKeys = ref([]);
const treeData = ref([])

onMounted( async () =>{
    if(props.DoeRecord.doeConfigSig) {
       await DoeById(props.DoeRecord.doeConfigSig)
       await loadScenarioList(props.DoeRecord.attachedScenarioSig)
    }
})

//修改doe数据
const updateDoeData = () => {
    if (formstate.value?.scenarioLifecycleCtrls?.criterions) {
        formstate.value.scenarioLifecycleCtrls.criterions.exitingCriterionsSummary = exitingCriterionsSummary.value
    }else{
        formstate.value.scenarioLifecycleCtrls = {
            criterions: {
                exitingCriterionsSummary: exitingCriterionsSummary.value
            }
        }
    }
    formstate.value.scenarioLifecycleCtrls.sostepSig = formstate.value.attachedScenarioSig
    updateDoe(formstate.value).then(res => {
        if(res.code === 200) {
            message.success('修改成功')
        }else{
            message.error('修改失败！')
        }
    })
}

//获取到doe详情
const DoeById = async (id) =>{
    let res = await getDoeById({doeSig: id})
    if(res.code === 200) {
        formstate.value = res.data
        // 获取退出判据列表结果
        if(formstate.value.scenarioLifecycleCtrls) {
            exitingCriterionsSummary.value = formstate.value.scenarioLifecycleCtrls.criterions.exitingCriterionsSummary
            if(exitingCriterionsSummary.value === null) {
                exitingCriterionsSummary.value = {
                    criterionSummaryExpr: ''
                }
            }
        }
    }
}
const loadScenarioList = async (ScenarioSig) =>{
    let res = await getInstanceBySId({
        key: ScenarioSig,
        campSig: store.getters.getUserCheckCampSig.campSig,
    })
    if(res.code === 200) {
        if(res.data) {
            treeData.value = buildTree(res.data)
            selectedKeys.value = [treeData.value[0].key]
            agentSelect([treeData.value[0].key])
            paramSelection.value = {
                agentId: treeData.value[0].key,
                doeSig: formstate.value.doeConfigSig,
                simulationId: formstate.value.attachedScenarioSig
            }
            if(!treeData.value) {
                message.warning('无实例数据！')
            }
        }else{
            message.warning('实例数据为空！')
        }
        
    }
}

//选择
const agentSelect = async (event) =>{
    selectedKeys.value = event
    paramSelection.value.agentId = event[0]
    let res = await getPatternByAgentId({agentId: event[0],simulationId: formstate.value.attachedScenarioSig})
    if(res.code === 200) {
        waypoints.value = res.data.patternAgents.find(agent => agent.agentId === event[0]).waypoints
    }else{
        message.error('路径获取错误！')
    }
}

const paramChange = async (event) =>{
    if(event !== '1') {
        titleName.value = event
        DoeById(props.DoeRecord.doeConfigSig)
    }else{
        agentSelect(selectedKeys.value)
    }
}

const handleBack = () =>{  //回退
    emit('goBack');
}
const handleClose = (id) =>{  //取消关闭按钮
    open.value = false
    DoeById(id)
}
const clickUpdate = () =>{ //编辑打开按钮
    open.value = true
    DoEsaveVis.value = 1
    record.value = formstate.value
}

watch(()=>props.DoeRecord,(newValue)=>{
    if(newValue.doeConfigSig) {
        DoeById(props.DoeRecord.doeConfigSig)
    }
})

watch(paramSelection.value, (newVal) => {
    // 强制触发子组件更新
    // paramSelection.value = { ...newVal };
    console.log(newVal,'watchparent')
}, { deep: true });
</script>

<style>
.doeEdir-container{
    background-color: #000;
    width: 100%;
    /* height: 100vh; */
    /* height: calc(100vh - 50px); */
    height: 100%;
    /* color: #fff !important; */
    padding: 20px;
}
.doeEdir-container .three-container .anticon{
    color: #000 !important;
}
.doeEdir-container .ant-input {
    background-color: rgba(0, 0, 0, 0) !important;
    color: #000 !important;
}

.doeEdir-container .ant-page-header .ant-page-header-back-button{
    color: #fff !important;
}
.doeEdir-container .ant-page-header .ant-page-header-heading-title{
    color:rgba(255, 255, 255, 0.88) !important;
}
.doeEdir-container .ant-page-header .ant-page-header-heading-sub-title{
    color: rgba(255, 255, 255, 0.45) !important;
}
.doeEdir-container .ant-descriptions .ant-descriptions-item-label{
    color: rgba(255, 255, 255, 0.88) !important;
}
.doeEdir-container .ant-descriptions .ant-descriptions-item-content{
    color: rgba(255, 255, 255, 0.88) !important;
}
.doeEdir-container .ant-input{
    color: rgba(255, 255, 255, 0.88) !important;
    background-color: rgba(0, 0, 0, 0) !important;
}
.doeEdir-container .ant-tree{
    color: rgba(255, 255, 255, 0.88) !important;
    background: rgba(0, 0, 0, 0) !important;
}
.doeEdir-container .ant-table-wrapper .ant-table{
    color: rgba(255, 255, 255, 0.88) !important;
    background: rgba(0, 0, 0, 0) !important;
}
.doeEdir-container .ant-table-wrapper .ant-table-thead >tr>th,
.doeEdir-container .ant-table-wrapper .ant-table-thead >tr>td{
    color: rgba(255, 255, 255, 0.88) !important;
    background: rgba(0, 0, 0, 0) !important;
}
.doeEdir-container .ant-table-wrapper .ant-table-tbody >tr.ant-table-row:hover>td, :where(.css-dev-only-do-not-override-kqecok).ant-table-wrapper .ant-table-tbody >tr >td.ant-table-cell-row-hover {
    background: rgba(255, 255, 255, 0.28) !important;
}
/* :where(.css-dev-only-do-not-override-kqecok).ant-page-header .ant-page-header-back-button{
    color: #fff !important;
}
:where(.css-dev-only-do-not-override-kqecok).ant-page-header .ant-page-header-heading-title{
    color:rgba(255, 255, 255, 0.88) !important;
}
:where(.css-dev-only-do-not-override-kqecok).ant-page-header .ant-page-header-heading-sub-title{
    color: rgba(255, 255, 255, 0.45) !important;
}
:where(.css-dev-only-do-not-override-kqecok).ant-descriptions .ant-descriptions-item-label{
    color: rgba(255, 255, 255, 0.88) !important;
}
:where(.css-dev-only-do-not-override-kqecok).ant-descriptions .ant-descriptions-item-content{
    color: rgba(255, 255, 255, 0.88) !important;
}
:where(.css-dev-only-do-not-override-kqecok).ant-input{
    color: rgba(255, 255, 255, 0.88) !important;
    background-color: rgba(0, 0, 0, 0) !important;
} */
.doeEdir-container .detailInput-container{
    width:70%;
 }

/* .doeEdir-container .demo-page-header .ant-descriptions-item {
  display: inline-block;
  width: 33.33%; 
  vertical-align: top; 
  box-sizing: border-box; 
  padding: 0 12px; 
  margin-bottom: 12px; 
}

.doeEdir-container .demo-page-header .ant-descriptions-item-label {
  flex: 0 0 auto;
  width: 100px; 
  margin-right: 16px; 
}

.doeEdir-container .demo-page-header .ant-descriptions-item-content {
  flex: 1; 
} */
/* :where(.css-dev-only-do-not-override-kqecok).ant-tree{
    color: rgba(255, 255, 255, 0.88) !important;
    background: rgba(0, 0, 0, 0) !important;
} */
.doeEdir-container .header-container{
    height: 134px;
}
.doeEdir-container .content-container{
    margin-top: 50px;
    height: calc(100vh - 220px);
}
/* :where(.css-dev-only-do-not-override-kqecok).ant-table-wrapper .ant-table{
    color: rgba(255, 255, 255, 0.88) !important;
    background: rgba(0, 0, 0, 0) !important;
}
:where(.css-dev-only-do-not-override-kqecok).ant-table-wrapper .ant-table-thead >tr>th, 
:where(.css-dev-only-do-not-override-kqecok).ant-table-wrapper .ant-table-thead >tr>td{
    color: rgba(255, 255, 255, 0.88) !important;
    background: rgba(0, 0, 0, 0) !important;
}
:where(.css-dev-only-do-not-override-kqecok).ant-table-wrapper .ant-table-tbody >tr.ant-table-row:hover>td, :where(.css-dev-only-do-not-override-kqecok).ant-table-wrapper .ant-table-tbody >tr >td.ant-table-cell-row-hover {
    background: rgba(255, 255, 255, 0.28) !important;
} */
.goBack{
    cursor: pointer;
} 
.goBack:hover{
    background-color: rgba(255, 255, 255, 0.3);
}
/* .doeEdir-container .content-container{ */
    /* background-color: black; */
/* } */
/* :where(.css-dev-only-do-not-override-kqecok).ant-descriptions .ant-descriptions-item-container{
    display: flex !important;
    align-items: center !important;
} */
.doeEdir-container .ant-descriptions .ant-descriptions-item-container{
    display: flex !important;
    align-items: center !important;
}
.doeEdir-container .ant-tree .ant-tree-node-content-wrapper.ant-tree-node-selected, :where(.css-dev-only-do-not-override-16pw25h).ant-tree .ant-tree-checkbox+span.ant-tree-node-selected {
    background-color: rgba(255, 255, 255, 0.2);
}
</style>