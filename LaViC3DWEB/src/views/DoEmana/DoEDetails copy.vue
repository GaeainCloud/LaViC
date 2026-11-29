<template>
    <!-- 运行详情 -->
    <div class="doeDetails-container">
        <div class="header-container">
            <a-page-header 
                class="demo-page-header"
                title="DoE运行详情"
                @back="handleBack"
                >
                <template #extra>
                    <!-- <a-button key="1" :disabled="DoeRecord.isRun != '1'" @click="startAll" type="primary">全部开始</a-button>
                    <a-button key="2" :disabled="DoeRecord.isRun == '3' || DoeRecord.isRun == '1'" type="primary" @click="endAll" danger>全部停止</a-button> -->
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
        <div class="table-container">
            <a-table :loading="loading" :dataSource="runDataTableList" :columns="columns"  :pagination="false" >
                <template v-slot:bodyCell="{ column, record }">
                    <template  v-if="column.key === 'operation'">
                        <a-button @click="getAgentDoeData(record)" v-if="isShowBtn" type="link">获取数据</a-button>
                        <a-button @click="showMainMap(record)" type="link">查看态势</a-button>
                        <a-button @click="showSampleDetails(record)" type="link">查看采样状态</a-button>
                    </template>
                    <template  v-if="column.key === 'doeInstanceStatus'">
                        <a-tag v-if="record.doeInstanceStatus == 'Unstart'" color="error">未启动</a-tag>
                        <a-tag v-else-if="record.doeInstanceStatus == 'Running'" color="success">启动中</a-tag>
                    </template>
                </template>
            </a-table>
            <a-pagination v-model:current="current" :show-size-changer="false" @change="changeTable" :page-size="pageSize" :total="total" />
        </div>
        
        <a-modal v-model:open="samplModel" :footer="null" title="采样信息">
            <a-table :dataSource="sampleTable" :columns="sampColumns"  :pagination="false" ></a-table>
        </a-modal>
    </div>
</template>

<script setup>
import { message } from "ant-design-vue";
import { ref,onMounted ,defineProps,defineEmits,watch,onUnmounted, toRefs } from "vue"
import { getDoeById,getDoeInstByDoEAndCopy,startDoeBySig,stopDoE,getInstanceByConfig,getDoeInstData } from '../../utils/cesium'
import { useStore } from 'vuex';
import { useRouter, useRoute } from 'vue-router';

const $router = useRouter()
const $route = useRoute()
const store = useStore(); // 获取 Vuex store 实例

let props = defineProps({
    DoeRecord: {
        type: Object
    },
    selectedKeys: {
        type: Array
    },
    runDoeId: {
        type: Array
    },
    batchDetails: {
        type: String
    }
})
let isShowBtn = window.isShowDebugGetDataBtn
let selectedKeys = toRefs(props).selectedKeys
const emit = defineEmits(['goBack']);
let batchDetails = toRefs(props).batchDetails
const loading = ref(false)
let current = ref(1)
let pageSize = ref(10)
let IntervalTime = ref(5000)
let total = ref(0)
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
const runDataTableList = ref([]);//列表
const columns = [
    {
        title: '运行id',
        dataIndex: 'doeInstSignature',
        key: 'doeInstSignature',
        align: "center",
    },
    {
        title: '服务器',
        dataIndex: 'server',
        key: 'server',
        align: "center",
    },
    {
        title: '剩余时间',
        dataIndex: 'purpose',
        key: 'purpose',
        align: "center",
    },
    {
        title: '状态',
        dataIndex: 'doeInstanceStatus',
        key: 'doeInstanceStatus',
        align: "center",
    },
    {
        title: '操作',
        dataIndex: 'operation',
        key: 'operation',
        align: "center",
    },
]
const sampColumns = ref([
    {
        title: '采样id',
        dataIndex: 'varSampleSig',
        key: 'varSampleSig',
        align: "center",
    },
    {
        title: '参数id',
        dataIndex: 'varSelectionSig',
        key: 'varSelectionSig',
        align: "center",
    },
    {
        title: '计算值',
        dataIndex: 'varSampleValue',
        key: 'varSampleValue',
        align: "center",
    },
])
let sampleTable = ref([])
let samplModel = ref(false)
const getListInterVal = ref(null)
let DoeRecord = toRefs(props).DoeRecord

//生命周期
onMounted(()=>{
    if(props.DoeRecord.doeConfigSig) {
        DoeById(props.DoeRecord.doeConfigSig)
        if(!batchDetails.value.running) {
            getInsDetailsRunningList(props.DoeRecord.doeConfigSig)
            getListInterVal.value = setInterval(() => {
                getInsDetailsRunningList(props.DoeRecord.doeConfigSig)
            },IntervalTime.value)
        }else{
            getInsDetailsList(props.DoeRecord.doeConfigSig)
            getListInterVal.value = setInterval(() => {
                getInsDetailsList(props.DoeRecord.doeConfigSig)
            },IntervalTime.value)
        }
        
    }
})
//组件销毁前清除定时器
onUnmounted(() => {
    // 清除所有定时器
    clearInterval(getListInterVal.value);
})

//下载json文件
const downloadJson = (data, filename) => {
  const blob = new Blob([JSON.stringify(data, null, 2)], { type: 'application/json' });
  const url = URL.createObjectURL(blob);
  const a = document.createElement('a');
  a.href = url;
  a.download = filename;
  document.body.appendChild(a);
  a.click();
  document.body.removeChild(a);
  URL.revokeObjectURL(url);
};

//点击获取到agentData和运行样式，条令，doe数据
const getAgentDoeData = (record) => {
    getDoeInstData({
        doeSig: props.DoeRecord.doeConfigSig,
        doeInstId: record.doeInstSignature
    }).then(res => {
        // if (res.code == 200) {
        // // 转成 json 字符串输出
        // console.log(JSON.stringify(res.data), '这是全部数据');
        // let agentData = res.data.agents;
        // console.log(JSON.stringify(agentData), '这是 AgentData 数据');
        // let runningStyle = res.data.agentRunningPattern;
        // console.log(JSON.stringify(runningStyle), '这是运行样式');
        // let doc = res.data.doctrinesVo;
        // console.log(JSON.stringify(doc), '这是条令数据');
        // let doeData = res.data.doeConfig;
        // console.log(JSON.stringify(doeData), '这是 doe 数据');
        // let formations = res.data.formations;
        // console.log(JSON.stringify(formations), '这是编队数据');

        // 下载 JSON 文件
        downloadJson(res, 'doeInstData.json');
        // }
    }).catch(err => {
        console.log(err);
    });
}


//点击查看态势
const showMainMap = (record) => {
    const params = new URLSearchParams({
        batchId: batchDetails.value.copyFileNo || '',
        instanceId: record.doeInstSignature || '',
        recordSig: record.recordSig || record.doeInstSignature || '',
        ScenarioSig: formstate.value.attachedScenarioSig || '',
        campSig: store.getters.getUserCheckCampSig.campSig || '',
        isRunning: String(batchDetails.value.running),
        iffcode: store.getters.getUserCheckCampSig.iffCode || '',
        isLeader: String(store.getters.getUserCheckCampSig.isLeader)
    });
    window.open(window.oodaPage + '?' + params.toString(), "_blank");
    selectedKeys.value.length = 0
}

//点击显示采样详情
const showSampleDetails = (record) => {
    samplModel.value = true
    sampleTable.value = record.varSamples
}

//传递实验设计配置id，全部停止
const endAll = () => {
    changeTime()
    stopDoE({
        doeSig: props.DoeRecord.doeConfigSig
    }).then(res => {
        if(res.code == 200) {
            DoeRecord.value.isRun = '1'
            store.commit('SET_startSimlitionStatus', '');
            message.success('关闭成功，请稍后！')
        }
    })
}

//改变定时调用列表的接口时长
const changeTime = () => {
    IntervalTime.value = 1000
    setTimeout(() => {
        IntervalTime.value = 5000
    },60000)
}

//传递实验设计配置id，全部开始
const startAll =() => {
    changeTime()
    startDoeBySig({
        configId: props.DoeRecord.doeConfigSig
    }).then(res => {
        if(res.code == 200) {
            DoeRecord.value.isRun = '2'
            store.commit('SET_startSimlitionStatus', ('doe' + props.DoeRecord.doeConfigSig));
            message.success('启动成功！')
        }
    })
}

//切换分页
const changeTable = ((page) => {
    current.value = page
    if(!batchDetails.value.running) {
        getInsDetailsRunningList(props.DoeRecord.doeConfigSig)
    }else{
        getInsDetailsList(props.DoeRecord.doeConfigSig)
    }
})


//获取到运行详情中的列表数据
const getInsDetailsRunningList = (id) => {
    getInstanceByConfig({
        doeSig: id,
        pageNum: current.value,
        pageSize: pageSize.value
    }).then(res => {
        if(res.code === 200) {
            total.value = res.data.totalElements
            runDataTableList.value = res.data.content
        }
    })
}

//获取到运行详情中的列表数据,已经运行结束时调用
const getInsDetailsList = (id) => {
    getDoeInstByDoEAndCopy({
        doeSig: id,
        copyNo: batchDetails.value.copyFileNo,
        pageNum: current.value,
        pageSize: pageSize.value
    }).then(res => {
        if(res.code == 200) {
            total.value = res.data.totalElements
            runDataTableList.value = res.data.content
        }
    })
}

//获取到运行详情
const DoeById = async (id) =>{
    let res = await getDoeById({doeSig: id})
    if(res.code == 200) {
        formstate.value = res.data
    }
}

const handleBack = () =>{
    emit('goBack');
}

watch(()=>props.DoeRecord,(newValue)=>{
    formstate.value = newValue
})
</script>

<style>
.doeDetails-container{
    background-color: #000;
    width: calc(100vw - 150px);
    height: calc(100vh - 60px);
    color: #fff !important;
    padding: 20px;
}
.doeDetails-container .header-container{
    height: 134px;
}
.doeDetails-container .ant-descriptions .ant-descriptions-item-label{
    color: rgba(255, 255, 255, 0.88) !important;
}
.doeDetails-container .ant-descriptions .ant-descriptions-item-content{
    color: rgba(255, 255, 255, 0.88) !important;
}
:where(.css-dev-only-do-not-override-kqecok).ant-descriptions .ant-descriptions-item-label{
    color: rgba(255, 255, 255, 0.88) !important;
}
:where(.css-dev-only-do-not-override-kqecok).ant-descriptions .ant-descriptions-item-content{
    color: rgba(255, 255, 255, 0.88) !important;
}
:where(.css-dev-only-do-not-override-kqecok).ant-descriptions .ant-descriptions-item-container{
    display: flex !important;
    align-items: center !important;
}
.doeDetails-container .ant-descriptions .ant-descriptions-item-container{
    display: flex !important;
    align-items: center !important;
}
:where(.css-dev-only-do-not-override-16pw25h).ant-page-header .ant-page-header-heading-title{
    color: rgba(255, 255, 255, 0.88) !important;
}
.doeDetails-container .ant-page-header .ant-page-header-heading-title{
    color: rgba(255, 255, 255, 0.88) !important;
}
:where(.css-dev-only-do-not-override-16pw25h).ant-page-header .ant-page-header-back-button{
    color: #fff !important;
}
.doeDetails-container .ant-page-header .ant-page-header-back-button{
    color: #fff !important;
}
.doeDetails-container .table-container{
    margin-top: 50px;
    /* height: 100%; */
}

</style>
