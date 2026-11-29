<template>
    <div class="review-container">
        <!-- <a-switch v-model:checked="checkBlean" checked-children="开" un-checked-children="关" @change="changeCtrl"/> -->
        <div style="text-align: right;padding-right: 20px;">
            <a-popconfirm title="您确定要删除全部回放吗？" ok-text="确认" cancel-text="取消" @confirm="removeAllReview">
                <a-button type="primary" danger>删除全部</a-button>
            </a-popconfirm>
        </div>
        <a-table :columns="columns" :data-source="tableData" @change="handleChangeStatusTable" :loading="loading" :locale="tableLocale" :pagination="false" :rowKey="record => record.reviewdata"  
            :rowSelection="{
                type: 'radio',
                selectedRowKeys: tableSelectedKey,
                onChange: handleRowSelectionChange,
                getCheckboxProps: (record) => ({
                disabled: isDisabledRadio
                })
            }">
            <template v-slot:bodyCell="{ column, record,index }">
                <template v-if="column.key === 'reviewStatus'">
                    <a-tag v-if="record.reviewStatus" color="success">运行中</a-tag>
                    <a-tag v-else color="error">未运行</a-tag>
                </template>
                <template v-if="column.key === 'operation'">
                    <a-button v-if="record.reviewStatus" :disabled="tableSelectedKey.length == 0 || tableSelectedKey[0] !== record.reviewdata || record.reviewStatus" type="link">
                        <PauseCircleOutlined style="font-size: 18px;"/>
                    </a-button>
                    <a-button v-else :disabled="tableSelectedKey.length == 0 || tableSelectedKey[0] !== record.reviewdata" @click="handleReview(record,'start')" type="link" title="启动回放">
                        <PlayCircleOutlined style="font-size: 18px;" />
                    </a-button>
                    <a-button title="关闭回放" :disabled="tableSelectedKey.length == 0 || tableSelectedKey[0] !== record.reviewdata" @click="endGaeactor('stop')" type="link">
                        <CloseCircleOutlined style="font-size: 18px;"/>
                    </a-button>
                    <a-popconfirm title="您确定要删除此回放吗？"
                        ok-text="确认" :disabled="record.reviewStatus"
                        cancel-text="取消" @confirm="handleDel(record,index)">
                        <a-button title="删除回放" :disabled="record.reviewStatus" danger type="link">
                            <DeleteOutlined style="font-size: 18px;"/>
                        </a-button>
                    </a-popconfirm>
                </template>
            </template>
        </a-table>
        <a-pagination style="margin-top: 20px;padding: 10px 0;border-radius: 8px;color: #fff;" v-model:current="currentPage" :show-size-changer="false" @change="changeTable" show-less-items :total="total" />
    </div>
    <div style="width: 100vw;height: 100vh;display: flex;justify-content: center;align-items: center;position: fixed;top: 0;left: 0;z-index: 9999;background: rgba(0, 0, 0, 0.4);" v-if="startLoading">
        <a-spin />
    </div>
</template>

<script setup>
import { ref,onMounted,defineEmits,defineProps,watch } from "vue" 
import {PauseCircleOutlined,DeleteOutlined,PlayCircleOutlined,CloseCircleOutlined} from '@ant-design/icons-vue'
// import {Gaea90,Gaea} from '/public/js/config/index.js'
import { closeWebsocket } from '../../assets/js/socket'

import {getReviewProcessCtrl,getRecordCtrl} from '../../utils/agent89Model.js'
import { simulationReview } from '../../utils/reviewModel.js'
import { getSimulationById, startReview, getReviewStatus, stopReview, getReviewList,selectSim } from '../../utils/cesium.js'
import {message} from 'ant-design-vue'
import { useStore } from 'vuex';

const store = useStore(); // 获取 Vuex store 实例
const tableData = ref([])
const loading = ref(true);
let startLoading = ref(false)
let ctrlparam = ref('')
const checkBlean = ref(false)
const props = defineProps({
    stopRevData: {
        type: String,
    }
})
let isDisabledRadio = ref(false)
let reviewdataValue = ref('')
let tableSelectedKey = ref([])
let pageSize = ref(10)
let currentPage = ref(1)
let total = ref(0)
let isRunning = ref(false)

const emit = defineEmits(['handleRev','initSocketReview','delCesium','dataBufferFunc'])

watch(()=> props.stopRevData,(newValue) =>{
    ctrlparam.value = newValue
})

const columns = [
//   {
//     title: '回放Id',
//     dataIndex: "reviewdata",
//     key: "reviewdata",
//     align: "center",
//   },
//   {
//     title: '仿真任务名称',
//     dataIndex: "titlename",
//     key: "titlename",
//     align: "center"
//   },
//   {
//     title: '想定ID',
//     dataIndex: "simid",
//     key: "simid",
//     align: "center",
//   },
  {
    title: '想定名称',
    dataIndex: "simname",
    key: "simname",
    align: "center",

  },
  {
    title: '运行开始时间',
    dataIndex: "itimeStampStartStr",
    key: "itimeStampStartStr",
    align: "center",

  },
  {
    title: '运行结束时间',
    dataIndex: "itimeStampEndStr",
    key: "itimeStampEndStr",
    align: "center",
  },
  {
    title: '回放运行状态',
    dataIndex: "reviewStatus",
    key: "reviewStatus",
    align: "center",
    filters: [{
        text: '运行中',
        value: true
    }],
    filterMultiple: false,
    filterResetToDefaultFilteredValue: true,
  },
  {
    title: '操作',
    width: '20%',
    key: "operation",
    fixed: "right",
    align: "center"
  }
];

let tableLocale = ref({
    filterConfirm: '确定',
    filterReset: '重置',
})

onMounted(()=>{
    reviewdataValue.value = store.getters.getReviewData
    tableSelectedKey.value = [store.getters.getSelectReviewDataId]
    getStatus()
    loadrecordCtrl()
    load()
})

//改变回放选中状态
const handleRowSelectionChange = (key) => {
    tableSelectedKey.value = key
    // 禁用表格单选按钮
    isDisabledRadio.value = true
    store.commit('SET_selectReviewDataId', key[0]);  //存储选中的回放id
    //获取回放的ip和端口
    getReviewStatus({
        reviewId: key[0]
    }).then(res => {
        if (res.code === 200) {
            selectSim({
                SmiSig: ''
            })
            message.success('回放切换成功！');
            if(res.data && res.data[0]) {
                // 更改回放的ip和端口
                updateWindowGaeaIp(res.data[0],key[0]);
            }
            setTimeout(() => {
                isDisabledRadio.value = false
            }, 1000);
            store.commit('SET_openScenarios', '');  //回放状态
        }else {
            message.error(res.message);
        }
    });
}

const handleChangeStatusTable = (pagination, filters, sorter, extra) => {
    if (extra.action === 'filter') {
        isRunning.value = filters.reviewStatus === null ? false : filters.reviewStatus[0]
        load();
    }
}

//分页改变
const changeTable = (page) => {
    currentPage.value = page
    load()
}

//获取到回放启动状态
const getStatus = async () =>{
    // await closeWebsocket()
    try {
        let res = await getReviewProcessCtrl();
        if (res.status === 200) {
            ctrlparam.value = res.data.ctrlparam || '';
            if (ctrlparam.value) {
                ctrlparam.value = 'resume';
            }
        }else {
            ctrlparam.value = '';
        }
    } catch (err) {
        ctrlparam.value = '';
        console.log(err);
    }
}

//获取到回放列表
const load = async () =>{
    try {
        let res = await getReviewList({
            "pageSize": pageSize.value,
            "pageNum": currentPage.value,
            "isRunning": isRunning.value
        })
        if(res.code === 200) {
            if(res.data) {
                tableData.value = res.data.content
                total.value = res.data.totalElements
            }else{
                tableData.value = []
                total.value = 0
            }
            loading.value = false
        }else {
            message.error(res.message);
        }
    } catch (error) {
        // message.error('获取回放列表失败！');
        console.log(error);
        loading.value = false
    }
}

//获取到回放控制状态
const loadrecordCtrl = async () =>{
    let res = await getRecordCtrl()
    if(res.status === 200) {
        checkBlean.value = res.data.ctrl
    }else{
        message.error('获取回放状态失败！');
    }
}

//点击启动回放
const handleReview = async (data,param) =>{
    let simID = store.getters.getopenScenarios
    if(simID) {
        message.info('请先关闭想定后再进行回放！')
        return
    }
    closeWebsocket()  //关闭socket连接
    startLoading.value = true
    if(param === 'start') {
        // 调用启动函数
        proReview(param,data)  
    }
}

//启动
const proReview = async (name,data) =>{
    try{
        message.info('正在启动，请稍后...');
        //启动回放接口
        let res = await startReview({
            "reviewId": data.reviewdata
        });
        if(res.code === 200) {
            if(name ==='start') {
                // 获取到回放的ip和端口
                updateWindowGaeaIp(res.data,data.reviewdata)
                message.success('启动成功！')
            }else if(name === 'pause') {
                message.success('暂停成功！')
            }else{
                message.success('恢复成功！')
            }
            load()
            setTimeout(() => {
                ctrlparam.value = name
            }, 0);
        }else {
            message.error('启动失败，请先启动客户端');
            startLoading.value = false
        }
    }catch(err) {
        message.error('启动失败，请先启动客户端');
        console.log(err);
    }
}

const updateWindowGaeaIp = async (checkVal,data) => {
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
            case 'gaeactor_hub_manager_websocket_port':
                // window.GaeaFKFD = wsUrl + iterator.hostIP + ':' + iterator.hostPort + '/'
                window.GaeaFKFD = "ws://" + window.wsUrl + 'api/v1/lavic-core/log/' + checkVal.recordSig
                break;
            case "review":
                window.Gaea71 = httpUrl + iterator.hostIP + ':' + iterator.hostPort + '/'
                break;
            default:
                break;
        }
    }
    startLoading.value = false
    store.commit('SET_reviewData', data);  //更改回放状态
    reviewdataValue.value = data
    emit('handleRev',reviewdataValue.value)
    emit('initSocketReview',window.Gaea71)
}

//点击停止
const endGaeactor = async () => {
    let res = await stopReview({
        reviewId: tableSelectedKey.value[0]
    })
    if(res.code === 200) {
        sessionStorage.setItem("reviewdata",'');
        store.commit('SET_reviewData', '');  //回放状态
        reviewdataValue.value = ''
        emit('handleRev',reviewdataValue.value)
        emit('delCesium','')
        message.success('停止成功！');
        setTimeout(() => {
            load()
        }, 1000);
    }else{
        message.error(res.message);
    }
}

//删除回放的响应
const handleReviewResponse = (res, successMessage, errorMessage, callback) => {
    if (res.status === 200) {
        message.success(successMessage);
        if (callback) callback();
    } else {
        message.error(errorMessage);
    }
};

//删除全部回放
const removeAllReview = async () => {
    let res = await simulationReview({
        "reviewdata": '', 
        "operate": "delete_all"
    });
    handleReviewResponse(res, '删除成功', '删除失败', () => {
        tableData.value = [];
    });
};

//点击删除回放
const handleDel = async (data, index) => {
    let res = await simulationReview({
        "reviewdata": data.reviewdata, 
        "operate": "delete"
    });
    handleReviewResponse(res, '删除成功', '删除失败', () => {
        //刷新列表
        tableData.value.splice(index, 1);
    });
};

</script>

<style lang="scss">
.review-container{
    margin-top: 40px;
}
.review-container .ant-table-wrapper .ant-table-cell-fix-left, .ant-table-wrapper .ant-table-cell-fix-right {
    background: rgba(0,0,0,0); 
}

// .ant-popconfirm .ant-popconfirm-message {
//     color: #fff;
// }
.review-container .ant-table-wrapper .ant-table-tbody >tr.ant-table-row-selected >td{
  background: #444;
}
</style>