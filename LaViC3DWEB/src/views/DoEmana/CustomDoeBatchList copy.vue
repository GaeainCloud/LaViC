<template>
    <!-- doe批次列表 -->
    <div  v-if="showBatch == '0'" class="doeBatch">
        <a-page-header 
            class="demo-page-header"
            title="批次列表"
            @back="handleBack"
            >
        </a-page-header>
        <a-table :columns="columns" :data-source="tableData" :rowKey="record => record.simulationSig" :loading="loading" :pagination="false" @expand="handleExpand">
            <template v-slot:bodyCell="{ column, record }">
                <template v-if="column.key === 'startBy'">
                    <span>{{ record.audit ? record.audit.startBy : '' }}</span>
                </template>
                <template v-else-if="column.key === 'startTime'">
                    <span>{{ record.audit ? record.audit.startTime : '' }}</span>
                </template>
                <template v-else-if="column.key === 'doeCopyStatus'">
                    <a-tag v-if="record.doeCopyStatus == 'Unstart'" color="red">未启动</a-tag>
                    <a-tag v-else-if="record.doeCopyStatus == 'Stopping'" color="red">关闭中</a-tag>
                    <a-tag v-else color="green">启动中</a-tag>
                </template>
                <template v-if="column.key === 'operation'">
                    <FormOutlined  title="运行详情" @click="updateData(record)" />
                </template>
            </template>
        </a-table>
        <a-pagination v-model:current="current" :show-size-changer="false" @change="changeTable" :page-size="pageSize" :total="total" />
    </div>
    <DoEDetails v-else-if="showBatch == 1" :selectedKeys="selectedKeys" :batchDetails="batchDetails" :DoeRecord="DoeRecord" @goBack="goBack"></DoEDetails>
</template>

<script setup>
import { message } from "ant-design-vue";
import { ref,onMounted ,defineProps,defineEmits,watch,onUnmounted, toRefs } from "vue"
import { getInstanceByConfig,getCopyNos } from '../../utils/cesium'
import { useStore } from 'vuex';
import DoEDetails from './DoEDetails.vue'
import { FormOutlined } from '@ant-design/icons-vue';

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
    }
})
let selectedKeys = toRefs(props).selectedKeys
let DoeRecord = toRefs(props).DoeRecord
const emit = defineEmits(['goBack']);
const loading = ref(false)
let current = ref(1)
let pageSize = ref(10)
let IntervalTime = ref(5000)
let total = ref(0)
let batchDetails = ref(null)
let showBatch = ref('0')
const tableData = ref([]);//列表
const columns = [
    {
        title: '批次号',
        dataIndex: 'copyFileNo',
        key: 'copyFileNo',
        align: "center",
    },
    {
        title: '启动人',
        dataIndex: 'startBy',
        key: 'startBy',
        align: "center",
    },
    {
        title: '启动时间',
        dataIndex: 'startTime',
        key: 'startTime',
        align: "center",
    },
    {
        title: '启动状态',
        dataIndex: 'doeCopyStatus',
        key: 'doeCopyStatus',
        align: "center",
    },
    {
        title: '操作',
        dataIndex: 'operation',
        key: 'operation',
        align: "center",
    },
]
const getListInterVal = ref(null)
//生命周期
onMounted(()=>{
    if(props.DoeRecord.doeConfigSig) {
        getInsDetailsList(props.DoeRecord.doeConfigSig)
    }
})

//组件销毁前清除定时器
onUnmounted(() => {
    // 清除所有定时器
    clearInterval(getListInterVal.value);
})

const handleBack = () =>{
    emit('goBack');
}

//点击返回当前页面
const goBack = () =>{  //返回编辑运行详情显示消除
    showBatch.value = 0
    getInsDetailsList(props.DoeRecord.doeConfigSig)
}

//点击运行详情
const updateData = (record) => {
    batchDetails.value = record
    showBatch.value = 1
}

//切换分页
const changeTable = ((page) => {
    current.value = page
    getInsDetailsList(props.DoeRecord.doeConfigSig)
})

//获取到运行详情中的列表数据
const getInsDetailsList = (id) => {
    getCopyNos({
        doeSig: id,
        pageNum: current.value,
        pageSize: pageSize.value
    }).then(res => {
        if(res.code == 200) {
            total.value = res.data.totalElements
            if(total.value == 0) {
            }else{
                tableData.value = res.data.content
            }
        }
    })
}
</script>

<style>
.doeBatch{
    background-color: #000;
    width: calc(100vw - 150px);
    height: calc(100vh - 60px);
    color: #fff !important;
    padding: 20px;
}
.doeBatch .header-container{
    height: 134px;
}
.doeBatch .ant-descriptions .ant-descriptions-item-label{
    color: rgba(255, 255, 255, 0.88) !important;
}
.doeBatch .ant-descriptions .ant-descriptions-item-content{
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
.doeBatch .ant-descriptions .ant-descriptions-item-container{
    display: flex !important;
    align-items: center !important;
}
:where(.css-dev-only-do-not-override-16pw25h).ant-page-header .ant-page-header-heading-title{
    color: rgba(255, 255, 255, 0.88) !important;
}
.doeBatch .ant-page-header .ant-page-header-heading-title{
    color: rgba(255, 255, 255, 0.88) !important;
}
:where(.css-dev-only-do-not-override-16pw25h).ant-page-header .ant-page-header-back-button{
    color: #fff !important;
}
.doeBatch .ant-page-header .ant-page-header-back-button{
    color: #fff !important;
}
.doeBatch .table-container{
    margin-top: 50px;
    /* height: 100%; */
}

</style>