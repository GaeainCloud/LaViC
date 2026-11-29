<template>
    <!-- DoE列表 -->
    <div v-if="DoEVisual == 0" class="DoE-container">
        <h3>DoE管理</h3>
        <div style="text-align: right;padding-bottom: 20px;">
            <a-upload v-model:file-list="doeUploadList" accept=".json" name="file" :showUploadList="false"
                :beforeUpload="handleImportDoEData">
                <a-button title="导入DoE" :loading="uploadLoding">
                    <ImportOutlined />
                </a-button>
            </a-upload>
            <a-button style="margin-left: 5px;" title="新增DoE" @click="handleClick">
                <PlusOutlined  />
            </a-button>
        </div>
        <a-table :loading="loading" :dataSource="dataSource" :columns="columns" :pagination="false">
            <template v-slot:bodyCell="{ column, record }">
                <template v-if="column.key === 'startTime'">
                    <span>{{ record.audit ? record.audit.startTime : '' }}</span>
                </template>
                <template v-if="column.key === 'startBy'">
                    <span>{{ record.audit ? record.audit.startBy : '' }}</span>
                </template>
                <template v-if="column.key === 'operation'">
                    <!-- 主按钮：启动 / 暂停 / 恢复 -->
                    <a-button type="link" :disabled="record.doeStatus === 'Stopping' || record.doeStatus === 'Starting'" @click="handleMainButton(record)"
                        style="padding: 0">
                        <!-- 根据 doeStatus 显示不同图标 -->
                        <PauseCircleOutlined v-if="record.doeStatus === 'Running'" title="暂停" />
                        <PlayCircleOutlined v-else-if="record.doeStatus === 'Paused'" title="恢复" />
                        <PlayCircleOutlined v-else title="启动" />
                    </a-button>
                    <!-- 停止按钮 -->
                    <a-button @click="handlestopDoE(record)" :disabled="record.doeStatus === 'Stopping' || record.doeStatus === 'Unstart'" 
                    :loading="record.doeStatus === 'Stopping'" type="link" style="padding: 0; margin-left: 10px;">
                        <BorderOutlined :title="record.doeStatus === 'Stopping' ? '停止中' : '停止'" />
                    </a-button>
                    <a-button @click="edirDoE(record, 1)" type="link" style="margin-left: 10px;padding: 0;">
                        <FormOutlined title="编辑想定" />
                    </a-button>
                    <a-popconfirm title="你确定删除该数据吗?" ok-text="是" cancel-text="否" :disabled="record.doeStatus !== 'Unstart'" @confirm="delDoE(record)">
                        <a-button type='link' :disabled="record.doeStatus !== 'Unstart'" danger style="padding: 0;margin-left: 10px;">
                            <DeleteOutlined title="删除" />
                        </a-button>
                    </a-popconfirm>
                    <a-button @click="downloadDoE(record)" type="link" :loading="exportLoading"
                        style="padding: 0;margin-left: 10px;">
                        <DownloadOutlined title="导出DoE数据" />
                    </a-button>
                    <a-button @click="startupDetailDoE(record, 2)" type="link" style="padding: 0;margin-left: 10px;">
                        <DatabaseOutlined title="批次" />
                        <!-- <span title="批次"><img src="/public/img-menu/batch.svg" style="width: 1.5rem;" /></span> -->
                    </a-button>
                </template>
            </template>
        </a-table>
        <a-pagination v-model:current="current" :show-size-changer="false" @change="changeTable" :page-size="pageSize"
            :total="total" />
        <DoEsave v-if="DoEsaveVis == 1" :open="open" :name="'新增'" :record="''" @handleClose="handleClose"></DoEsave>
    </div>
    <a-modal v-model:open="isShowProgress" :closable="false" :maskClosable="false" :keyboard="false" :footer="null">
        <div v-for="(item, index) in progressList"
            style="display: flex;justify-content: space-between;color: #fff;padding: 10px 0;" :key="index">
            <div>{{ item.progress }}</div>
            <!-- 如果enable为true则显示启动成功，否则显示未启动,启动字体为绿色，未启动为红色 -->
            <div :style="{ color: item.enable ? '#1afa29' : '#f5222d' }">{{ item.enable ? '启动成功' : '未启动' }}</div>
        </div>
        <a-progress :percent="progressNum" status="active" />
    </a-modal>
    <!-- 编辑 -->
    <DoEedir v-if="DoEVisual == 1" :DoeRecord="DoeRecord" @goBack="goBack"></DoEedir>
    <!-- 详情 -->
    <!-- 如果没有批次应显示运行详情，（先不做这个处理，后续需要显示运行的话可以加上） -->
    <CustomDoeBatchList v-if="DoEVisual == 2" :selectedKeys="selectedKeys" :DoeRecord="DoeRecord" @goBack="goBack"></CustomDoeBatchList>
    <a-modal v-model:visible="scenarioOpen" title="导入" @ok="inputSimFile" cancelText="取消" okText="确定">
        <template #footer>
            <a-button key="back" @click="inputSimClose">取消</a-button>
            <a-button key="submit" type="primary" :loading="exportLoading" @click="inputSimFile">确定</a-button>
        </template>
        <p style="color:#fff">存在导入残留文件是否覆盖？</p>
    </a-modal>
</template>

<script setup>
import { ref, onMounted, defineProps, toRefs, defineEmits } from "vue"
import { getAllDoeConfig, deleteDoe, startDoeBySig, stopDoE, getStartProgress, inputDoE, isDoeExist, pauseByDoeSig, resumeSimulation,selectSim,getSimulationById } from '../../utils/cesium'
import { BorderOutlined, PlayCircleOutlined, FormOutlined, DeleteOutlined, DownloadOutlined, PlusOutlined, ImportOutlined, PauseCircleOutlined,DatabaseOutlined } from '@ant-design/icons-vue'
import { message } from 'ant-design-vue'
import DoEedir from './DoEdir.vue'
import DoEsave from './DoEsave.vue'
import CustomDoeBatchList from './DoeBatchList.vue'
import deepCopy from '/public/js/deepCopy.js';
import { useStore } from 'vuex';
import { closeWebsocket } from '../../assets/js/socket';
const store = useStore(); // 获取 Vuex store 实例
let current = ref(1);
let total = ref(0);
let pageSize = ref(10)
const DoEVisual = ref(0)  //详情/编辑/窗口可见
const DoEsaveVis = ref(0)  //新增窗口是否可见
const loading = ref(false) //数据加载
const open = ref(false)  //新增窗口是否可见
const DoeRecord = ref({})  //编辑传递信息
const dataSource = ref([]) //table信息
let isShowProgress = ref(false) //是否显示启动进度
let getProgess = ref() //获取启动进度定时器
let progressNum = ref(0) //进度条
let scenarioOpen = ref(false) //是否显示覆盖弹窗
const columns = [
    {
        title: '实验主题',
        dataIndex: 'topic',
        key: 'topic',
        align: "center",

    },
    {
        title: '实验背景',
        dataIndex: 'background',
        key: 'background',
        align: "center",
    },
    {
        title: '实验目的',
        dataIndex: 'purpose',
        key: 'purpose',
        align: "center",
    },
    {
        title: '采样方法',
        dataIndex: 'samplingMethod',
        key: 'samplingMethod',
        align: "center",
    },
    {
        title: '分析因子设计',
        dataIndex: 'factorDesign',
        key: 'factorDesign',
        align: "center",
    },
    {
        title: '关联想定',
        dataIndex: 'attachedScenarioSig',
        key: 'attachedScenarioSig',
        align: "center",
    },
    {
        title: 'DoE启动人',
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
        title: '操作',
        dataIndex: 'operation',
        key: 'operation',
        align: "center",
    }
]
let uploadLoding = ref(false)
let doeUploadList = ref([])
let exportLoading = ref(false)
const formState = ref({})
const props = defineProps({
    selectedKeys: {
        type: Array
    }
})
let selectedKeys = toRefs(props).selectedKeys
let AgentFile = ref(null)
const emit = defineEmits(['delCesium','loadRunPattern','hideDialog','scenChangeisInitUser'])

onMounted(() => {
    load()
})


//关闭确认覆盖弹窗
const inputSimClose = () => {
    scenarioOpen.value = false
    uploadLoding.value = false
    doeUploadList.value = []
}

//导入DoE上传文件前
const handleImportDoEData = async (file) => {
    uploadLoding.value = true
    let params = new FormData();
    params.append("file", file);
    let existRes = await isDoeExist(params)
    if (existRes.code === 200) {
        AgentFile.value = file
        if (!existRes.data) {
            await inputSimFile()
        }
    } else if (existRes.code === 402) {
        AgentFile.value = file
        scenarioOpen.value = true
    }

    return false
}

//上传文件接口
const inputSimFile = async () => {
    let params = new FormData();
    params.append("file", AgentFile.value);
    let res = await inputDoE(params)
    if (res.code === 200) {
        scenarioOpen.value = false
        doeUploadList.value = []
        message.success('导入成功!')
        uploadLoding.value = false
        load()
    } else {
        scenarioOpen.value = false
        doeUploadList.value = []
        message.error(res.message)
    }
}

const changeTable = ((page) => {
    current.value = page
    load()
})
let requestType = ref('')
if(window.requestType === 'unified') {
  requestType.value = 'lavic-core'
}else {
  requestType.value = 'lavic_doe'
}

//导入DoE数据
const downloadDoE = (record) => {
    message.success('正在下载请稍后！');
    exportLoading.value = true;
    try {
        const xhr = new XMLHttpRequest();

        // 将 doeSig 作为查询参数放在请求的链接中
        const url = `${window.BaseUrl}/${requestType.value}/exportDoE?doeSig=${record.doeConfigSig}`;
        xhr.open('GET', url); // 使用 GET 请求
        // 添加 Authorization 请求头
        xhr.setRequestHeader('Content-Type', 'application/json');
        const token = sessionStorage.getItem('token');
        xhr.setRequestHeader('Authorization', 'admin-Token=' + token);
        xhr.responseType = 'blob'; // 必须设置为 blob 才能获取文件内容

        xhr.onload = () => {
            if (xhr.status === 200) {
                exportLoading.value = false;
                const blob = xhr.response;
                let filename = record.topic + 'DoE.json'; // 默认文件名
                const contentDisposition = xhr.getResponseHeader('Content-Disposition');
                const matches = /filename[^;=\n]*=((['"]).*?\2|[^;\n]*)/.exec(contentDisposition);
                if (matches !== null && matches[1]) {
                    filename = matches[1].replace(/['"]/g, ''); // 去除引号
                }
                const a = document.createElement('a');
                const url = window.URL.createObjectURL(blob);
                a.href = url;
                a.download = filename; // 你可以根据需要更改文件名
                a.click();
                window.URL.revokeObjectURL(url);
            } else {
                message.error('下载失败！请重试！');
                exportLoading.value = false;
            }
        };
        xhr.send(); // 不需要请求体
    } catch (err) {
        console.log(err);
    }
};

//停止成功
const handlestopDoE = (record) => {
    stopDoE({
        doeSig: record.doeConfigSig
    }).then(res => {
        if (res.code === 200) {
            load(1)
            store.commit('SET_startSimlitionStatus', '');
            store.commit('SET_doeChangeStatus', 0)
            message.success('停止成功！');
        } else {
            message.error(res.message)
        }
    })
}
let progressList = ref([])

//暂停实验设计
const pauseDoe = (record) => {
    pauseByDoeSig({
        doeSig: record.doeConfigSig
    }).then(res => {
        if (res.code === 200) {
            load()
             message.success('暂停成功！')
        } else {
            message.error(res.message)
        }
    })
}

//恢复实验设计
const resumeDoe = (record) => {
    resumeSimulation({
        doeSig: record.doeConfigSig
    }).then(res => {
        if (res.code === 200) {
            load()
            store.commit('SET_startSimlitionStatus', ('doe' + record.doeConfigSig));
            message.success('恢复成功！')
        } else {
            message.error(res.message)
        }
    })
}

//启动
const startUpDoE = (record) => {
    isShowProgress.value = true
    if(getProgess.value) {
        return
    }
    getProgess.value = setInterval(() => {
        // 获取到启动进度
        // progressList.value = []
        getStartProgress().then(res => {
            if (res.code === 200) {
                progressList.value = res.data
                let pNum = deepCopy(progressNum.value)
                let num = Math.random() * 10
                pNum += num
                progressNum.value = Number(pNum.toFixed(2))
                if (res.data.length > 0) {
                    //循环数据，获取到enable值全都为true时，清除定时器
                    let isReady = res.data.every(item => {
                        return item.enable === true
                    })
                    if (isReady) {
                        progressNum.value = 100
                        setTimeout(() => {
                            progressNum.value = 0
                            isShowProgress.value = false
                            clearInterval(getProgess.value)
                            getProgess.value = null
                            load();
                            store.commit('SET_heartBeat', 'OPEN');
                            store.commit('SET_startSimlitionStatus', ('doe' + record.doeConfigSig));
                        }, 500);
                    }
                }
            }else{
                message.error(res.message)
            }
        })
    }, 1000);
    startDoeBySig({
        configId: record.doeConfigSig
    }).then(async res => {
        if (res.code === 200) {
            load()
            //判断启动的doe关联的想定是否和store.getters.getopenScenarios一致
            if(record.attachedScenarioSig !== store.getters.getopenScenarios) {
                //如果关联的想定不一致，那么把想定设置为当前想定
               await selectSim({
                    SmiSig: record.attachedScenarioSig
                }).then(res => {
                    if(res.code === 200) {
                        closeWebsocket();
                        emit('delCesium');
                        message.success('已切换为DoE对应想定！');
                        store.commit('SET_selectReviewDataId', '');  //存储选中的回放id
                        store.commit('SET_reviewData', '');  //启动的回放的id
                        getSimulationById({
                            key: record.attachedScenarioSig
                        }).then(res => {
                            if(res.code === 200) {
                                message.success('启动成功！');
                                setTimeout(() => {
                                    emit('loadRunPattern', res.data.runningPatterns, record.attachedScenarioSig);
                                    store.commit('SET_openScenarios',record.attachedScenarioSig);
                                    emit('scenChangeisInitUser');
                                    emit('hideDialog')
                                    store.commit('SET_startSimlitionStatus', ('doe' + record.doeConfigSig));
                                }, 100);
                            }
                        })
                    }
                })
            }else{
                message.success('启动成功！');
                emit('hideDialog');
                store.commit('SET_startSimlitionStatus', ('doe' + record.doeConfigSig));
            }
        } else {
            clearInterval(getProgess.value)
            getProgess.value = null;
            isShowProgress.value = false
            message.error(res.message,5)
        }
    })
}

const stopCheckInterval = ref(null) // 新增定时器，用于检测 Stopping 状态
const load = async () => {  //初始加载
    loading.value = true
    getAllDoeConfig({
        pageNum: current.value,
        pageSize: pageSize.value
    }).then(async res => {
        if (res.code === 200) {
            dataSource.value = res.data.content
            // 如果有任何记录为 Stopping，则启动 stopCheckInterval，让它不断调用 load(1)
            const hasStopping = dataSource.value.some(item => item.doeStatus === 'Stopping')
            if (hasStopping && !stopCheckInterval.value) {
                stopCheckInterval.value = setInterval(() => {
                load()
                }, 1000)
            } else if (!hasStopping && stopCheckInterval.value) {
                // 如果没有记录为 Stopping 且定时器存在，说明都已变为 Unstart 或其它状态
                clearInterval(stopCheckInterval.value)
                store.commit('SET_doeChangeStatus', -1)
                stopCheckInterval.value = null
            }
            //如果运行的id等于当前id，并且状态为running，那么按钮显示为，暂停，并且停止可用，其他数据的按钮不可用，如果为pasued，那么按钮显示为恢复，停止可用，其他按钮不可用，如果为unstart，那么按钮显示为启动，停止不可用，其他数据的按钮都可用，如果为stopping,那么当前数据的按钮不可用，其他数据的启动按钮可用，停止不可用，如果为starting，那么当前数据的按钮不可用，其他数据的按钮都不可用
            total.value = res.data.totalElements
            loading.value = false
        }else {
            message.error(res.message)
        }
    })
}

/**
 * 主按钮点击逻辑
 */
const handleMainButton = (record) => {
    let num = store.getters.getDoeChangeStatus
    num++
    store.commit('SET_doeChangeStatus', num)
    if (record.doeStatus === 'Unstart') {
        startUpDoE(record);
    } else if (record.doeStatus === 'Running') {
        pauseDoe(record);
    } else if (record.doeStatus === 'Paused') {
        resumeDoe(record);
    }
};


const handleClick = () => {  //新增窗口
    DoEsaveVis.value = 1
    open.value = true
    formState.value = {}
}
const edirDoE = (record, value) => {  //编辑页面
    DoEVisual.value = value
    DoeRecord.value = record
}

const startupDetailDoE = (record, value) => {  //运行详情
    DoEVisual.value = value
    DoeRecord.value = record
}

const goBack = () => {  //返回编辑运行详情显示消除
    DoEVisual.value = 0
    DoeRecord.value = {}
    load()
}
const handleClose = () => { //新增页面回退
    open.value = false
    load()
}

const delDoE = async (data) => {
    let res = await deleteDoe({ doeSig: data.doeConfigSig })
    if (res.code === 200) {
        message.success(res.message)
        load()
    } else {
        message.error(res.message)
    }
}

</script>

<style>
.DoE-container {
    width: calc(100vw - 145px);
    color: #fff;
    padding: 20px 10px;
}

.ant-pagination .ant-pagination-disabled .ant-pagination-item-link,
.ant-pagination .ant-pagination-disabled:hover .ant-pagination-item-link {
    color: #fff !important;
}

.ant-btn-link:disabled {
    color: #999;
}
</style>