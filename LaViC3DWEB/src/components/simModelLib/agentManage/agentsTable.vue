<template>
  <router-view v-if="route.query.page == 2"></router-view>
  <div v-else class="agentsTable" ref="agentsTable">
    <a-anchor :affix="true" :bounds="10">
        <div ref="anchorElement" style="padding: 10px;background-color: rgb(255, 2552, 255);">
            <div style="display: flex; justify-content: space-between;">
                <div>
                    <!-- <a-input placeholder="请输入智能体关键字" />
                    <a-button @click="handleSearch(searchName)">{{ $t('message.search') }}</a-button> -->
                    <a-row style="margin-bottom: 20px;">
                        <a-col :span='20' align='left' style="display: flex;">
                            <a-input v-model:value="agentSearch.agentKwd" style="width:200px;margin-right: 10px;" :placeholder="$t('message.pleaseEnter') + $t('message.agentKeyword')" />
                            <!-- <a-input v-model:value="agentSearch.campSigValue" style="width: 200px;margin-right: 10px;" :placeholder="$t('message.pleaseEnter') + '阵营'" /> -->
                            <a-select allowClear v-model:value="agentSearch.campSig" :placeholder="$t('message.pleaseChoose') + $t('message.campsTemplate')" :options="agentCamsig" style="width:200px;margin-right: 10px;" />
                        </a-col>
                        <a-col :span='4' align="right">
                            <a-button @click="getAgents(agentSearch)">{{ $t('message.search') }}</a-button>
                        </a-col>
                    </a-row>
                </div>
                <div style="display: flex; justify-content: right;">
                    <a-button type="primary" @click="handleInspectOODA">
                        OODA检查
                    </a-button> 
                    <!-- <a-button type="primary" style="margin-left: 10px" @click="showServerTable">{{ $t('message.retrieveDataFromCentralServer') }}</a-button> -->
                    <a-button type="primary" :disabled="!hasSelected" style="margin-left: 10px;" :loading="batchCheckLoading" @click="batchCheck">{{ $t('message.BatchDataCheck') }}</a-button>
                    <a-button type="primary" :disabled="!hasSelected" :loading="state.loading" @click="downloadHandle" style="margin-left: 10px;">{{ $t('message.download') }}</a-button>
                    <a-upload v-model:file-list="fileList"
                        :multiple="false"
                        :beforeUpload="Uploadagent">
                        <a-button type="primary" :loading="loadingagent" style="margin-left: 10px;">
                            <upload-outlined></upload-outlined>
                            {{ $t('message.upload') }}
                        </a-button>
                    </a-upload>
                    <a-button @click="showAddDialog" style="margin-left: 10px;">{{ $t('message.add') }}</a-button>
                </div>
            </div>
        </div>
        <!-- <div style="padding: 5px;font-size: 12px;color: #999;"><span style="color: red;">*</span>导入导出会覆盖原Agent，建议复制后再导出复制后的Agent</div> -->
    </a-anchor>
    <a-table :columns="columns" :data-source="info" :locale="tableLocale"  :size="'small'" @change="handleChangeSortTable" :row-key="record => record.agentKey" 
        :row-selection="{
            selectedRowKeys: state.selectedRowKeys,
            onChange: onSelectChange,
            getCheckboxProps: record => ({
                disabled: record.audit ? record.audit.createdById != sessionUserName : false
            })
        }" class="table"  :loading="load" style="max-width: 100%;max-height: 100%;" :pagination="false">
      <template v-slot:bodyCell="{ column, record }">
        <template  v-if="column.key === 'operation'">
            <!-- <a-button @click="toAgentDetails(record,2)" type="link">{{ $t('message.lookOver') }}</a-button> -->
            <!-- <a-popconfirm title="发布时是否要提交合并请求？"
                ok-text="发布但不合并"
                cancel-text="发布并合并"
                @confirm="releaseResult(record,false)"
                @cancel="releaseResult(record,true)"
            >
                <a-button :loading="releaseLoading" type="link">{{ $t('message.release') }}</a-button>
            </a-popconfirm>
            <a-popconfirm title="确定要同步数据吗？" ok-text="确认同步" cancel-text="取消" @confirm="handleSync()">
                <a-button @click="handlesynchronous(record)" :loading="syncLoading" type="link">{{ $t('message.synchronous') }}</a-button>
            </a-popconfirm> -->
            <a-popconfirm title="复制该Agent并创建gitlab仓库吗？"
                ok-text="复制但不创建gitlab仓库"
                cancel-text="复制并创建gitlab仓库"
                @confirm="handleCopyAgent(record,false)"
                @cancel="handleCopyAgent(record,true)"
            >
                <a-button :loading="copyLoading" type="link">{{ $t('message.copy') }}</a-button>
            </a-popconfirm>
            <a-button @click="toAgentDetails(record,1)" :disabled="record.audit ? record.audit.createdById != sessionUserName : false"  type="link">{{ $t('message.edit') }}</a-button>
            <a-button danger @click="delAgents(record)" :disabled="record.audit ? record.audit.createdById != sessionUserName : false" type="link">{{ $t('message.delete') }}</a-button>
        </template>
        <!-- 如果key是agentName时，则对应点击查看功能 -->
        <template  v-if="column.key === 'agentName'">
            <a-button @click="toAgentDetails(record,2)" title="查看详情" type="link">{{record.agentName}}</a-button>
        </template>
        <!-- 创建人 -->
        <template  v-if="column.key === 'createdBy'">
            {{ record.audit ? record.audit.createdBy : '--' }}
        </template>
        <!-- 创建时间 -->
        <template  v-if="column.key === 'createdOn'">
            {{ record.audit ? record.audit.createdOn : '--' }}
        </template>
        <!-- 修改人 -->
        <template  v-if="column.key === 'updatedBy'">
            {{ record.audit ? record.audit.updatedBy : '--' }}
        </template>
        <!-- 修改时间 -->
        <template  v-if="column.key === 'updatedOn'">
            {{ record.audit ? record.audit.updatedOn : '--' }}
        </template>
      </template>
    </a-table> 
    <!-- <a-pagination show-size-changer v-model:current="current1" v-model:pageSize="pageSize" :total="500"/> -->
    <a-modal v-model:visible="showAdd" title="新增智能体" style="width: 800px" @cancel="handleCancel" @close="handleCancel">
        <a-form ref="formRef" :model="formState" :rules="rules" >
            <template v-if="currentPage === 1">
                <a-form-item ref="agentType" :label="$t('message.agentType')" name="agentType">
                    <a-select v-model:value="formState.agentType">
                        <a-select-option :value="'Instagent'">装备智能体</a-select-option>
                        <a-select-option :value="'Scene'">场景智能体</a-select-option>
                    </a-select>
                </a-form-item>
                <a-form-item v-if="formState.agentType == 'Instagent'">
                    <div style="width: 100%;height: 100%;">
                        <p style="text-indent: 2em;font-size: 12px;height: 30%;
                        margin-top: 20px;">装备智能体指的是飞机、潜艇、车辆等具备移动能力的实体。在体本系仿真平台中,对这些实体进行细致的建
                            模,旨在捕捉其独特的特性。建模内容包括但不限于单装备的通用配置、通信协议、大闭环任务功能、外接实
                            装通信内核、数理动力学模型、参数配置、兴趣点、感知范围集合和感知域或、动作、内含路径、行为OODA闭环、约束
                            围栏和子级实体等多个方面。

                        </p>
                        <div class="images-container">
                            <img src="/img/plain.png" alt="" style="margin-left: 0;">
                            <img src="/img/Boat.png" alt="">
                            <img src="/img/cat.png" alt="">
                        </div>
                    </div>
                </a-form-item>
                <a-form-item v-if="formState.agentType == 'Scene'">
                    <div style="width: 100%;height: 100%;">
                        <p style="text-indent: 2em;font-size: 12px;height: 30%;
                     margin-top: 20px;">场景智能体是指某个机场、某片海域、某个城市等不可移动的实体。在体系仿真平台中,场景智能体的建模关
                            注其独特特性的细致表达。建模内容包括单装备的通用配置、兴趣点、感知范围集合和感知域、内含路径、行为OODA
                            闭环、约束围栏等多个方面。
                        </p>
                        <div class="images-container">
                            <img src="/img/airport.png" alt="" style="margin-left: 0;">
                            <img src="/img/sea.png" alt="" >
                            <img src="/img/city.png" alt="" >
                        </div>
                    </div>
                </a-form-item>
            </template>
            <template v-if="currentPage === 2" >
                <!-- <a-form-item ref="agentKey" label="Agent Key" name="agentKey">
                    <a-input disabled v-model:value="formState.agentKey" />
                </a-form-item> -->
                <a-row>
                    <a-col :span="12">
                        <a-form-item ref="agentType" :label="$t('message.agentType')" name="agentType" :label-col="{span: 10}">
                            <a-select :disabled="true" v-model:value="formState.agentType">
                                <a-select-option :value="'Instagent'">装备智能体</a-select-option>
                                <a-select-option :value="'Scene'">场景智能体</a-select-option>
                            </a-select>
                        </a-form-item>
                    </a-col>
                    <a-col :span="12">
                        <a-form-item ref="agentFile" name="agentFile" v-if="formState.agentType == 'Instagent'" :label-col="{span: 10}">
                            <template #label>
                                <span v-if="formState.agentType == 'Instagent'" style="color: red;">*&nbsp;</span>
                                <span>{{ $t('message.threeDmodal') }}</span>
                                <a-tooltip>
                                    <template #title>选择三维模型库中已有的模型</template>
                                    <span style="cursor:pointer;margin-left: 5px"><InfoCircleTwoTone /></span>
                                </a-tooltip>
                            </template>
                            <div style="display:flex">
                                <a-select ref="select"  v-model:value="formState.modelUrlSlim" :filter-option="filterOption" placeholder="请选择三维模型" show-search @change="modelUrlClick">
                                    <a-select-option v-for="(item,index) in modelUrlList" :key="index" :value="item.sig">{{ item.modelName }}</a-select-option>
                                </a-select>
                            </div>
                        </a-form-item>
                    </a-col>
                </a-row>
                <a-row>
                    <a-col :span="12">
                        <a-form-item ref="agentKeyword" :label="$t('message.identifierName')" name="agentKeyword" :label-col="{span: 10}">
                            <a-input :placeholder="$t('message.pleaseEnter') + $t('message.identifierName')" v-model:value="formState.agentKeyword" />
                        </a-form-item>
                    </a-col>
                    <a-col :span="12">
                        <a-form-item ref="agentName" :label="$t('message.agentName')" name="agentName" :label-col="{span: 10}">
                            <a-input :placeholder="$t('message.pleaseEnter') + $t('message.agentName')" v-model:value="formState.agentName" />
                        </a-form-item>
                    </a-col>
                </a-row>
                <a-row>
                    <a-col :span="12">
                        <a-form-item ref="agentNamei18n" :label="$t('message.agentNameI18n')" name="agentNamei18n" :label-col="{span: 10}">
                            <a-input :placeholder="$t('message.pleaseEnter') + $t('message.agentNameI18n')" v-model:value="formState.agentNamei18n" />
                        </a-form-item>
                    </a-col>
                    <a-col :span="12">
                        <a-form-item ref="agentCamp" :label="$t('message.campsTemplate')" name="agentCamp" :label-col="{span: 10}">
                            <a-select allowClear :placeholder="$t('message.pleaseChoose') + $t('message.campsTemplate')"  v-model:value="formState.agentCamp" @change="agentCampChange">
                                <a-select-option v-for="item in campsList" :key="item.campSig" :value="item.campSig">{{ item.campName }}</a-select-option>
                            </a-select>
                        </a-form-item>
                    </a-col>
                </a-row>
                <!-- <a-form-item ref="agentType" :label="$t('message.agentType')" name="agentType">
                    <a-radio-group v-model:value="formState.agentType">
                        <a-radio :value="'Instagent'">Instagent</a-radio>
                        <a-radio :value="'Scene'">Scene</a-radio>
                    </a-radio-group>
                </a-form-item> -->
                <a-form-item name="agentJetdsCodes" :label-col="{span: 5}" label="装备分类">
                    <agentJetds :showAction="addHideAction" :jetdsList="formState.agentJetdsCodes" />
                </a-form-item>
                <!-- <a-form-item ref="agentPak" name="agentPak" :label-col="{span: 8}">
                    <template #label>
                        <span>{{ $t('message.visionModel') }}</span>
                    </template>
                    <a-upload v-model:file-list="filePakList" name="file" accept=".pak" :beforeUpload="checkPakFile">
                        <a-button>
                            <upload-outlined></upload-outlined>
                            {{ $t('message.upload') }}
                        </a-button>
                    </a-upload>
                </a-form-item> -->
                <a-form-item ref="agentDesc" :label="$t('message.agentDesc')" name="agentDesc" :label-col="{span: 5}">
                    <a-textarea v-model:value="formState.agentDesc" placeholder="Please Enter Input" :rows="4" />
                </a-form-item>
                <a-form-item :label-col="{span: 5}">
                    <template #label>
                        <span>{{ $t('message.isCreateGitLabStore') }}</span>
                    </template>
                    <a-switch v-model:checked="formState.gitLabStore" />
                </a-form-item>
            </template>
        </a-form>
        <template #footer>
            <!-- <a-button @click="handleCancel">{{ $t('message.cancel') }}</a-button> -->
            <a-button @click="prevPage" v-if="currentPage !== 1">上一步</a-button>
            <a-button @click="nextPage" v-if="currentPage !== totalPage">下一步</a-button>
            <a-button type="primary" v-if="currentPage === totalPage" :loading="loading" @click="addAgents">{{ $t('message.ok') }}</a-button>
        </template>
    </a-modal>
    <!-- 导入覆盖 -->
    <a-modal v-model:visible="open" title="导入" @ok="handleupload" cancelText="取消" okText="确定">
      <p>存在相同文件是否覆盖？</p>
    </a-modal>
    <a-modal v-model:visible="checkOpen" title="数据校验" @ok="handleOk" :maskClosable="false" width="70%" style="height:500px" >
            <a-row v-if="checkOpen">
                <a-col :span="12">
                    <a-button type="primary" style="margin-bottom: 10px" @click="handleFixAgent">校验修正</a-button>
                    <a-table :dataSource="dataSource" :columns="Codecolumns" style="width: 100%;height:100%" :pagination="paginationConfig">
                        <template v-slot:bodyCell="{ column, record,index }">
                            <template  v-if="column.key === 'detail'" >
                                <span @click="clickTableRow(record,index)">{{record.detail  }}</span>
                            </template>
                            <template  v-if="column.key === 'jsonPath'" >
                                <span @click="clickTableRow(record,index)">{{record.jsonPath  }}</span>
                            </template>
                        </template>
                    </a-table>
                </a-col>
                <a-col :span="12">
                    <Codemirror ref="codemirrorRef" :codeM="checkJson" :errorRules="checkError" :JsonContent="false"></Codemirror>
                </a-col>
            </a-row>
        <template #footer>
            <a-pagination v-if="checkTotal >= 2" v-model:current="current" :pageSize="1" :total="checkTotal" show-less-items @change="codeMirrorData"/>
        </template>
    </a-modal>
    <!-- 中央服务器列表 -->
    <a-modal v-model:visible="pullOpen" width="40%" :title="$t('message.centralServerTable')" :maskClosable="false">
        <a-input-search v-model:value="searchServerAgent" :placeholder="$t('message.pleaseEnter') + $t('message.agentName')" allowClear style="width: 350px;" enter-button @search="getServerAgent" />
        <a-table :columns="pullCloums" :pagination="false" :rowKey="record => record.agentKey" :row-selection="{ selectedRowKeys: selectServerKey, onChange: handleSelectServerData }" style="margin-top: 10px;" :data-source="pullServerData"></a-table>
        <template #footer>
            <a-button @click="closePullDialog" >{{ $t('message.cancel') }}</a-button>
            <a-button :loading="pullLoading" @click="handlePullingAgent" :disabled="selectServerKey.length == 0" type="primary">{{ $t('message.pulling') }}</a-button>
        </template>
    </a-modal>
    <!-- OODA检查 -->
    <oodaInpect :showOODAInspect="showOODAInspect" v-if="showOODAInspect" @close="showOODAInspect = false"></oodaInpect>
  </div>
</template>

<script setup>
import {ref,reactive,onMounted,createVNode,watch,computed,nextTick,onUnmounted } from "vue"
import { useRouter, useRoute } from 'vue-router';
import { useI18n } from "vue-i18n";
import { fixAgent,copyAgent,checkAgent,getCampByCampId,getAllAgents,uploadModel,tableDeleteAgent,saveAgent,selectAllModel,inputAgent,isAgentExist,getAllCamp,cloneAgent,getRemoteAgent,pushAgent,pullAgent,getUserByTendId } from "../../utils/api.js";
import { InfoCircleTwoTone,UploadOutlined,ExclamationCircleOutlined,PlusOutlined,CheckOutlined  } from '@ant-design/icons-vue';
import { Modal, message, } from 'ant-design-vue';
import agentJetds from './agentJetds.vue';//选择装备分类
import Codemirror from "./codeMIrror.vue";//代码编辑框组件
import oodaInpect from "./oodaInpect.vue";//OODA检查组件
import deepCopy from '/public/js/deepCopy.js';//深拷贝 
import store from '../../store/index'
// import {baseURL} from '/pulic/js/config.js'
const currentPage = ref(1)
const totalPage =ref(2)
const { t } = useI18n();
const router = useRouter()
const route = useRoute()
let info = ref([])
let load = ref(true)
let loadingagent = ref(false)
let showAdd = ref(false)
let open = ref(false)
let checkOpen = ref(false)  //编辑框
let checkJson = ref(null) //codemirror内容
let checkErrorData = ref([])  //codemirror全部报错内容
let checkError = ref([])   //codemirror当前报错内容
let checkJsonData = ref([])
let checkTotal = ref(0) //总页数
const current = ref(1);
let addHideAction = ref(false)
let releaseLoading = ref(false)
let copyLoading = ref(false)
let syncLoading = ref(false)
let showOODAInspect = ref(false)
let pullLoading = ref(false)
let filterUserData = ref([])
let tableLocale = ref({
    filterConfirm: '确定',
    filterReset: '重置',
})
//参与方赋值
let campsList = ref([])
let sessionUserName = sessionStorage.getItem('userId')
let userNameFileter = ref(sessionUserName)
let filterValue = ref([])
const columns = ref([
  {
    title: t('message.agentName'),
    width: '20%',
    dataIndex: "agentName",
    key: "agentName",
    align: "center",
    ellipsis: true,
  },
  {
    title: t('message.agentNameI18n'),
    width: '10%',
    dataIndex: "agentNameI18n",
    key: "agentNameI18n",
    align: "center"
  },
//   {
//     title: t('message.agentKeyword'),
//     width: '20%',
//     dataIndex: "agentKeyword",
//     key: "agentKeyword",
//     align: "center"
//   },
  {
    title: t('message.createdBy'),
    width: '10%',
    dataIndex: "createdBy",
    key: "createdBy",
    align: "center",
    filters: [],
    filteredValue: [sessionUserName],
    filterMultiple: false,
    filterResetToDefaultFilteredValue: true,
  },
  {
    title: t('message.createdOn'),
    width: '20%',
    dataIndex: "createdOn",
    key: "createdOn",
    align: "center"
  },
  {
    title: t('message.updatedBy'),
    width: '10%',
    dataIndex: "updatedBy",
    key: "updatedBy",
    align: "center"
  },
  {
    title: t('message.updatedOn'),
    width: '10%',
    dataIndex: "updatedOn",
    key: "updatedOn",
    align: "center"
  },
  {
    title: t('message.operation'),
    key: "operation",
    fixed: "right",
    width: '20%',
    align: "center",
    fixed: 'right'
  }
]);
const formRef = ref()
const fileList = ref([]);
let modelUrlList = ref([]);
let mergeModal = ref(false)
const formState = ref({
    agentKey: '',
    agentDesc: '',
    agentJetdsCodes: [],
    agentKeyword: '',
    agentName: '',
    agentNameI18n: '',
    modelUrlSlim: '',
    agentCamp: '',
    agentCampName: '',
    agentNamei18n: '',
    gitLabStore: false,
    agentType: 'Instagent',
})
let loading = ref(false)
let rules = {
    agentKeyword: [{  required: true, message: t('message.pleaseEnter') + t('message.identifierName'), trigger: 'blur',}],
    agentName: [{required: true,message: t('message.pleaseEnter') + t('message.agentName'),trigger: 'blur',}],
    agentNamei18n: [{ required: true,message: t('message.pleaseEnter') + t('message.agentNameI18n'),trigger: 'blur',}],
    agentType: [{required: true,message: t('message.pleaseChoose') + t('message.agentType'),trigger: 'change',}],
    agentCamp: [{required: true,message: t('message.pleaseChoose') + t('message.campsTemplate'),trigger: 'change',}],
    agentJetdsCodes: [{required: true,message: '请选择装备分类',trigger: 'change',}]
}
let files

const agentSearch = ref({
    agentKwd: '',
    campSigValue: '',
    campSig: null
})
const agentCamsig = ref([])
let pullOpen = ref(false)
let pullCloums = [
    {
        title: t('message.agentName'),
        dataIndex: 'agentName',
        key: 'agentName',
    },
    {
        title: t('message.agentKey'),
        dataIndex: 'agentKey',
        key: 'agentKey',
    },
    {
        title: t('message.createdBy'),
        dataIndex: 'createUser',
        key: 'createUser',
    },
]
let pullServerData = ref([])
let searchServerAgent = ref('')
let selectServerKey = ref([])
let pageNum = ref(1)
let pageSize = ref(10)

watch(route, () => {
    load.value = true
    getAgents(agentSearch.value)
})
let requestType = ref('')
onMounted(async ()=> {
    if(window.requestType === 'unified') {
        requestType.value = 'lavic-core'
    }else {
        requestType.value = 'lavic_model'
    }
    await getFileterUser()
    getCampsList()
    window.addEventListener("resize", handleResize);
})

onUnmounted(()=>{
    window.removeEventListener("resize", handleResize);
})

// 函数定义

//获取到所有用户，用于筛选
const getFileterUser = async () => {
    getUserByTendId({}).then(res => {
        if(res.code == 200) {
            filterUserData.value = res.data.map(item => {
                //添加判断roleName不能为超级管理员
                // if(item.roleName != '超级管理员'){
                    return {
                        text: item.name || '佚名',
                        value: item.id
                    }
                // }
            })
            for (const iterator of columns.value) {
                if(iterator.dataIndex == 'createdBy') {
                    iterator.filters = filterUserData.value
                }
            }
        }else{
            message.error(res.message)
        }
    })
}

//表格筛选或分页或排序时触发
const handleChangeSortTable = (pagination, filters) => {
    if(filters.createdBy) {
        userNameFileter.value = filters.createdBy[0]
        filterValue.value = filters.createdBy
        
    }else{
        userNameFileter.value = ''
        filterValue.value = []
    }
    columsDataSetValue()
    getAgents(agentSearch.value)
}

//改变columns的的筛选的值
const columsDataSetValue = () => {
    for (const iterator of columns.value) {
        if(iterator.dataIndex == 'createdBy') {
            iterator.filteredValue = filterValue.value
        }
    }
}

//点击查看OODA闭环检查  
const handleInspectOODA = () => {
    showOODAInspect.value = true
}

//确认拉取Agent
const handlePullingAgent = () => {
    //需要根据selectServerKey的key值在pullServerData中找到对应的createUser,用createUser和agentKey组成一个对象数组传给后端
    const tenantAgent = selectServerKey.value.map(key => {
        const agent = pullServerData.value.find(item => item.agentKey === key);
        return {
            agentKey: agent.agentKey,
            createUser: agent.createUser,
        };
    });
    pullLoading.value = true
    cloneAgent( tenantAgent
    ).then(res => {
        if(res.code == 200) {
            message.success('拉取成功！')
            pullOpen.value = false
            pullLoading.value = false
            getAgents(agentSearch.value)
        }else{
            message.error(res.message)
        }
    })
}

//关闭拉取弹窗
const closePullDialog = () => {
    pullOpen.value = false
    pullServerData.value = []
}


//点击搜索
const getServerAgent = () => {
    pullLoading.value = true
    getRemoteAgent({
        agentName: searchServerAgent.value,
    }).then(res => {
        if(res.code == 200) {
            pullServerData.value = res.data
            pullLoading.value = false
        }else{
            message.error(res.message)
            pullLoading.value = false
        }
    })
}

//点击拉取显示中央服务器数据列表
const showServerTable = () => {
    pullOpen.value = true
    getServerAgent()
}

//点击复制Agent
const handleCopyAgent = (record,type) => {
    copyLoading.value = true
    copyAgent({
        agentKey: record.agentKey,
        isGitLab: type
    }).then(res => {
        if(res.code == 200) {
            if(type) {
                message.success('复制并创建gitlab仓库成功！')
            }else{
                message.success('复制成功！')
            }
            copyLoading.value = false
            getAgents(agentSearch.value)
        }else{
            copyLoading.value = false
            message.error(res.message)
        }
    })
}

//订阅/同步Agent数据
const handlesynchronous = (record) => {
    syncLoading.value = true
    pullAgent({
        agentKey: record.agentKey,
    }).then(res => {
        if(res.code == 200) {
            message.success('同步成功！')
            syncLoading.value = false
        }else{
            syncLoading.value = false
            message.error(res.message)
        }
    })
}

//发布接口的接口请求
const releaseResult = (record,type) => {
    releaseLoading.value = true
    pushAgent({
        agentKey: record.agentKey,
        isMerge: type
    }).then(res => {
        if(res.code == 200) {
            if(type) {
                message.success('发布并合并成功！')
            }else{
                message.success('发布成功！')
            }
            releaseLoading.value = false
            mergeModal.value = false
        }else{
            message.error(res.message)
            releaseLoading.value = false
        }
    })
}

//点击下一步
const agentCampChange = async (data) =>{
    let res = await getCampByCampId({campSig: data})
    if(res.code ==200) {
        formState.value.agentCampName = res.data.campName
    }else {
        message.error(res.message)
    }
}

//获取到参与方列表
const getCampsList = () => {
    agentCamsig.value = []
    // getCampByUser().then(res => {
    getAllCamp().then(res => {
        if(res.code == 200) {
            campsList.value = res.data
            for (const iterator of res.data) {
                agentCamsig.value.push({label: iterator.campName,value: iterator.campSig})
                // if(iterator.isLeader){
                //     agentSearch.value.campSigValue = iterator.campSig
                //     agentSearch.value.campSig = iterator.campSig
                // }
            }
            getAgents(agentSearch.value)
        }else{
            message.error(res.message)
        }
    })
}

const filterOption = (input, option) => {
    return `${option.key}`.toLowerCase().includes(`${input || ''}`.toLowerCase())
};

//点击新增
const showAddDialog = () => {
    getModelUrlList()
    formState.value = {
        agentKey: '',
        agentDesc: '',
        agentKeyword: '',
        agentName: '',
        agentNameI18n: '',
        modelUrlSlim: '',
        agentJetdsCodes: [],
        gitLabStore: false,
        agentType: 'Instagent'
    }
    showAdd.value = true
}

//获取到三维模型库的数据
const getModelUrlList =() => {
  selectAllModel({
        pageNum: 1,
        pageSize: 9999,
    }).then(res => {
        if(res.code == 200) {
            modelUrlList.value = res.data.content
            for (const iterator of modelUrlList.value) {
                if (iterator.dimModelUrls && iterator.dimModelUrls.length > 0) { // 确保 dimModelUrls 存在且不是 null
                for (const item of iterator.dimModelUrls) {
                    if (item.selected) {
                    iterator.modelUrl = item.url;
                    break; // 找到选中的 url 后可以跳出循环
                    }
                }
                }
            }
        }else{
            message.error(res.message)
        }
    })
}

//点击添加Agents，需要验证文件是否上传成功
const addAgents =() => {
    if(formState.value.agentJetdsCodes.length == 0) {
        message.error('请选择装备分类！')
        return
    }else{
        for (const iterator of formState.value.agentJetdsCodes) {
            if(iterator.agentJetdsCode.length == 0) {
                message.error('请选择装备分类！')
                return
            }
        }
    }
    formRef.value.validate().then(() => {
        let modelSlim
        let iconUrl = ''
        if(formState.value.agentType == 'Instagent') {
            if(formState.value.modelUrlSlim == '') {
                message.error('请上传模型！')
                return
            }else{
                modelSlim = modelUrlList.value.filter(item => {
                    return item.sig === formState.value.modelUrlSlim;
                });
            }
            if(modelSlim[0].mapIconUrl) {
                iconUrl = modelSlim[0].mapIconUrl.url
            }
        }
        // 传递的参数类型需要是字符串，所以需要进行转换
        for (const jetd of formState.value.agentJetdsCodes) {
            let codeVal = ''
            for (const jetdCode of jetd.agentJetdsCode) {
            codeVal+=jetdCode
            }
            jetd.agentJetdsCode = codeVal
        }

        saveAgent({
            "agentCamp": formState.value.agentCamp,
            "agentCampName": formState.value.agentCampName,
            "agentDesc": formState.value.agentDesc,
            "agentKeyword": formState.value.agentKeyword,
            "agentName": formState.value.agentName,
            "agentJetdsCodes": formState.value.agentJetdsCodes,
            "agentNameI18n": formState.value.agentNamei18n,
            "agentType": formState.value.agentType,
            "freelanceable": false,
            "locatable": false,
            "gitLabStore": formState.value.gitLabStore,
            "missionable": false,
            "modelUrlPAK": formState.value.modelUrlPAK,
            "modelUrlFat": formState.value.modelUrlFat,
            "modelUrlSlim": formState.value.modelUrlSlim,
            "modelUrlSymbols": formState.value.modelUrlSymbols,
            "navigatable": false,
            "operatable": false,
            "useIb": true,
            "stopCond": {
                "stopCondType": 1,
                "vicinityDist": 1,
                "loopTimes": 0
            },
            }).then(res => {
            if(res.code == 200) {
                message.success('添加成功')
                let data = {
                    agentKey: res.data,
                    modelUrlSlim: formState.value.modelUrlSlim,
                    modelUrlPAK: formState.value.modelUrlPAK,
                    modelUrlFat: formState.value.modelUrlFat,
                    agentType: formState.value.agentType,
                    // showAirport: formState.value.showAirport,
                }
                currentPage.value = 1
                formRef.value.resetFields();
                toAgentDetails(data,1)
            }else{
                message.error(res.message)
                currentPage.value = 1
                formRef.value.resetFields();
            }
        })
    }).catch(error => {
        message.error(t('message.mandatoryPrompt'))
        // currentPage.value = 1
        // formRef.value.resetFields();
    });
}

//点击取消关闭
const handleCancel =() => {
    showAdd.value = false
    currentPage.value = 1
    formRef.value.resetFields();
}

//点击删除
const delAgents = (row) => {
    Modal.confirm({
        title: '删除',
        icon: createVNode(ExclamationCircleOutlined),
        content: '确定要删除该Agent吗？',
        okText: '确认',
        okType: 'danger',
        cancelText: '取消',
        onOk () {
            tableDeleteAgent({
                id: row.agentKey
            }).then(res => {
                if(res.code == 200) {
                    load.value = true
                    message.success('删除成功！')
                    getAgents(agentSearch.value)
                }else{
                    message.error(res.message)
                }
            })
        },
        onCancel () {
            console.log('Cancel');
        },
    });
    
}

//弹窗点击确认添加aents
const handleOk = (file,type) => {
    // formRef.value.validate()
    //     .then(() => {
            // if(!files){
                message.success('文件正在上传中，请稍后！')
            // }
            loading.value = true
            // formState.value
            uploadModel({
                file: file
            }).then(res => {
                if(res.code == 200) {
                    loading.value = false
                    if(type == 1) {
                        formState.value.modelUrlPAK= res.data
                    }else{
                        formState.value.modelUrlSlim= res.data
                    }
                    // toAgentDetails(res.data,2)
                }else{
                    loading.value = false
                    message.error(res.message)
                }
            })
        // })
        // .catch(error => {
        //     message.error(t('message.mandatoryPrompt'))
        // });
}
const checkPakFile = (file) => {
//   const extension = file.name.split('.').pop().toLowerCase();
//   const allowExtensions = ['glb', 'gltf'];
//   if (allowExtensions.indexOf(extension) === -1) {
//     message.error(`只允许上传 ${allowExtensions.join('/')} 格式文件!`);
//     return false;
//   }
  files = file
  handleOk(file,'1')
  return false
}
// 处理文件上传变化
const checkFormat = (file) => {
//   const extension = file.name.split('.').pop().toLowerCase();
//   const allowExtensions = ['glb', 'gltf'];
//   if (allowExtensions.indexOf(extension) === -1) {
//     message.error(`只允许上传 ${allowExtensions.join('/')} 格式文件!`);
//     return false;
//   }
  files = file
  if(formState.value.agentType == 'Instagent') {
    handleOk(file,2)
  }else{
    //读取geojson的文件内容
    const reader = new FileReader();
    reader.readAsText(file);
    reader.onload = function (e) {
        let data = JSON.parse(e.target.result)
        //需要把data.features在路由跳转到另一个跳页面时需要获取到

        data.features
    }
  }
  return false
}
//点击跳转详情
const toAgentDetails = (row,num) => {
    showAdd.value= false
    if(num == 1) {
        router.push({
            path: '/entityDefinition/agentManage',
            query: {
                page: 2,
                agentKey: row.agentKey,
                type: row.agentType,
                // airport: row.showAirport
                status: 'update'
            }
        })
    }else{
        router.push({
            path: '/entityDefinition/agentManage',
            query: {
                page: 2,
                agentKey: row.agentKey,
                type: row.agentType,
                status: 'details'
            }
        })
    }
}
//获取所有Agents
const getAgents = async (data,filters) => {
    if(data.campSig !== '') {data.campSigValue = data.campSig}
    getAllAgents({
        agentKwd: data.agentKwd,
        campSig: data.campSigValue,
        findUserId: userNameFileter.value,
        pageNum: 1,
        pageSize: 9999
    }).then(res => {
        if(res.code == 200) {
            info.value = res.data.content
            // totalPage.value = res.data.total
            load.value = false
        }else if(res.code == 502) {
            info.value = []
            load.value = false
        }else{
            message.error(res.message)
        }
    })
}

let AgentFile = ref()
//导入agentData.json
const Uploadagent = (file) =>{
    loadingagent.value = true
    message.info('正在上传请稍后！')
    isAgentExist({file: file}).then(res=>{
        if(res.code == 200) {
            if(Array.isArray(res.data)) {
                message.success('上传成功！')
                fileList.value = []
                loadingagent.value = false
                getAgents(agentSearch.value)
            }
        }else if(res.code == 402) {
            loadingagent.value = false
            AgentFile.value = file
            open.value = true
            message.error(res.message)
        }else{
            message.error(res.message)
            loadingagent.value = false
            fileList.value = []
        }
    })
    return;
}
//覆盖方法
const handleupload = () =>{
    // console.log(AgentFile.value)
    inputAgent({file: AgentFile.value}).then(res=>{
        if(res.code == 200) {
            message.success('覆盖成功！')
            open.value = false
            fileList.value = []
            getAgents(agentSearch.value)
        }else{
            fileList.value = []
            message.error(res.message)
        }
    })
}

const state = reactive({
  selectedRowKeys: [],
  loading: false,
});

const hasSelected = computed(() => state.selectedRowKeys.length > 0);

const handleSelectServerData =(selectedRowKeys) => {
    selectServerKey.value = selectedRowKeys
}

const onSelectChange = selectedRowKeys => {
  state.selectedRowKeys = selectedRowKeys;
};
//导出agent
const downloadHandle = () =>{
    state.loading = true;
    message.success('正在下载请稍后！')
    try{
        const xhr = new XMLHttpRequest();

        const queryString = state.selectedRowKeys.map(key => `agentKeys=${encodeURIComponent(key)}`).join('&');
        const url = `${window.BaseUrl}/${requestType.value}/exportAgent?${queryString}`;

        xhr.open('post', url);
        xhr.setRequestHeader('Content-Type', 'application/json'); 
        // 添加Authorization请求头
        const token = sessionStorage.getItem('token');
        xhr.setRequestHeader('Authorization', 'admin-Token=' + token);
        xhr.responseType = 'blob'; // 必须设置为blob才能获取文件内容

        xhr.onload = () => {
        if(xhr.status === 200) {
            state.loading = false
            state.selectedRowKeys = []
            const blob = xhr.response;
            let filename = 'agentData.json'; // 默认文件名
            const contentDisposition = xhr.getResponseHeader('Content-Disposition');
            const matches = /filename[^;=\n]*=((['"]).*?\2|[^;\n]*)/.exec(contentDisposition);
            if (matches !== null && matches[1]) {
                // 解码URL编码的文件名
                try {
                    filename = decodeURIComponent(matches[1].replace(/['"]/g, '')); // 去除引号并解码URL编码
                } catch (e) {
                    // 如果解码失败，使用原始值
                    filename = matches[1].replace(/['"]/g, '');
                    console.error('文件名解码失败:', e);
                }
            }
            const a = document.createElement('a');
            const url = window.URL.createObjectURL(blob);
            a.href = url;
            a.download = filename; // 你可以根据需要更改文件名
            a.click();
            window.URL.revokeObjectURL(url);
        } else {
            message.error('下载失败！请重试！');
            state.loading = false
            state.selectedRowKeys = []
        }
        } 
        xhr.send();

    }catch(err) {
        console.log(err)
    }finally{
    }
}

const batchCheckLoading = ref(false)
const batchCheck = async () =>{
    batchCheckLoading.value = true
    const queryString = state.selectedRowKeys.map(key => `agentKeys=${encodeURIComponent(key)}`).join('&');
    try{
        let res = await checkAgent(queryString)
        if(res.code == 200) {
            if(res.data.errors.length > 0) {
                //所有agent内容
                checkJsonData.value = res.data.agents
                //所有agent的error内容
                checkErrorData.value = res.data.errors
                //总条数
                checkTotal.value = res.data.agents.length
                //codemirror编辑框赋值
                await codeMirrorData(1)

                // 延迟加载表格和 codemirror 的数据，防止立即渲染触发多次重排
                await nextTick();

                //打开编辑框
                checkOpen.value = true

            }else{
                message.success("校验通过")
            }
        }else{
            message.error(res.message)
        }
        batchCheckLoading.value = false
        state.selectedRowKeys = []
    }catch(err) {
        console.log(err)
    }

}
const treeError = ref([]) //树形赋值错误
const codeMirrorData = async (data) =>{
    treeError.value = []  //树形赋值错误
    //将json转为字符赋值给codemirror
    checkJson.value = JSON.stringify(checkJsonData.value[Number(data) - 1], null, 2)
    checkError.value = checkErrorData.value
    .map(item => {
        // 检查 item 是否具有 jsonPath 属性
        if (item.jsonPath) {
            // 分割 jsonPath 以获取所需的 key 和 value
            const parts = item.jsonPath.split('/');
            // 检查第一部分是否是 '0'，并且是否有足够的部分来创建 key
            // if (Number(parts[2]) + 1 === data && parts.length > 2) {
            if (Number(parts[2]) + 1 === data && parts.length > 2) {
                treeError.value.push(item)
                let rule
                if(item.detail.includes('not found')) {
                    rule = {
                        key: item.detail.substring(item.detail.indexOf('[') + 1, item.detail.indexOf(']')),
                        message: item.detail,
                    };
                }else{
                    rule = {
                        key: parts[parts.length - 1],
                        message: item.detail,
                    };
                }
                // 根据错误信息中的描述确定 pattern 或 type
                if (item.detail.includes('match pattern')) {
                    // 提取正则表达式模式
                    const patternMatch = item.detail.match(/match pattern (.+)$/);
                    if (patternMatch) {
                        rule.pattern = new RegExp(patternMatch[1]);
                    }
                } else if (item.detail.includes('expected type')) {
                // 提取类型
                    const typeMatch = item.detail.match(/expected type: (.*?),/);
                    if (typeMatch) {
                        rule.type = typeMatch[1].toLowerCase();
                    }
                }
                return rule;
            }
        }
        // 如果不符合条件，则返回 null
        return null;
    }).filter(item => item !== null); // 过滤掉 null 项
    getTreeData(treeError.value)
    console.log(checkError.value,'错误内容')
    store.commit('SET_goToError', '');

}

//层级
const parseJsonPath = (jsonPath) => {
  const parts = jsonPath.split('/').filter(Boolean); // 去掉空值
  return parts;
};

const prevPage = () => {
    if (currentPage.value > 1) {
        currentPage.value--;
    }
}
const nextPage = () => {
    if (currentPage.value < totalPage.value) {
        currentPage.value++;
    }
}

const modelUrlClick = (event) =>{
    let modelSlim = modelUrlList.value.filter(item => {
        return item.sig === event;
    });
    formState.value.agentNamei18n = deepCopy(modelSlim[0].modelName)
    formState.value.agentName = deepCopy(modelSlim[0].modelName)
    formState.value.modelUrlSymbols = [{
        thumbnail: modelSlim[0].thumbnail.url,
    }]
}

const paginationConfig = ref({
    pageSize: 5,
    showSizeChanger: false,  // Hide the option to change the page size
    showQuickJumper: true,   // Allow users to quickly jump to a specific page
});
const dataSource = ref([])
const Codecolumns = [
    {
    title: '校验地址',
    dataIndex: 'jsonPath',
    key: 'jsonPath',
    width: 200
    },
    {
    title: '错误信息',
    dataIndex: 'detail',
    key: 'detail',
    width: 200
    },
]
const getTreeData = async (data) =>{
    let varData = deepCopy(data)
    if(varData.length > 0) {
        let n = 0
        dataSource.value = varData.map(item=>{
            item.id = n++
            item.jsonPath = item.jsonPath.replace(/\/(?!$)/g, '/ ');
        })
    }else{
        message.error('无错误信息!')
        // checkError.value = []
    }

    dataSource.value = varData
}

// 通过 ref 访问 Codemirror 组件的实例
const clickTableRow = (data,index) =>{
    store.commit('SET_goToError', index);
    console.log(store.getters.getGoToError)
}

const handleFixAgent = () =>{
    let agentsData = JSON.parse(deepCopy(checkJson.value))
    let agentsError = deepCopy(treeError.value)

    agentsError.forEach(item => {
        let detail = item.detail;
        const parts = item.jsonPath.split('/');
        // 修改 parts[2] 为 '0'
        if (parts.length > 2) {
            parts[2] = '0';  // 将第三个部分修改为 '0'
        }

        // 将修改后的路径重新组合回 jsonPath
        item.jsonPath = parts.join('/');
        if (detail.includes('not found')) {
            // 提取中括号内的缺失键名
            let missingKey = detail.substring(detail.indexOf('[') + 1, detail.indexOf(']'));
            // 替换 jsonPath 的值
            item.jsonPath = `/agents/0/subagents/0/${missingKey}`;
        }
    })

    let data = {
        agentKey: agentsData.agentKey,
        agents: [agentsData],
        errors: agentsError

    }

    fixAgent(data).then(async res=>{
        if(res.code == 200) {
            //刷新当前错误数据
            await checkData(agentsData.agentKey)
            message.success('校验修正成功，如若还有错误部分需要编辑agentdata手动修改！')

        }else {
            message.error(res.message)
        }
    })
}
//请求checkAgent接口拿到错误信息
const checkData = async (agentKey) =>{
    treeError.value = []
    try{
        let res = await checkAgent(`agentKeys=${agentKey}`)
        if(res.code == 200) {
            checkJson.value = JSON.stringify(res.data.agents[0],null,2)
            if(res.data.errors.length > 0) {
                checkError.value = res.data.errors.map(item=>{
                    treeError.value.push(item)
                    let rule
                    if(item.detail.includes('not found')) {
                        rule = {
                            key: item.detail.substring(item.detail.indexOf('[') + 1, item.detail.indexOf(']')),
                            message: item.detail,
                        };
                    }else{
                        rule = {
                            key: parts[parts.length - 1],
                            message: item.detail,
                        };
                    }
                    // 根据错误信息中的描述确定 pattern 或 type
                    if (item.detail.includes('match pattern')) {
                        // 提取正则表达式模式
                        const patternMatch = item.detail.match(/match pattern (.+)$/);
                        if (patternMatch) {
                            rule.pattern = new RegExp(patternMatch[1]);
                        }
                    } else if (item.detail.includes('expected type')) {
                    // 提取类型
                        const typeMatch = item.detail.match(/expected type: (.*?),/);
                        if (typeMatch) {
                            rule.type = typeMatch[1].toLowerCase();
                        }
                    }
                    return rule;
                }).filter(item => item !== null); // 过滤掉 null 项
                
                getTreeData(treeError.value)
                store.commit('SET_goToError', '');

            }else{
                checkError.value = []
                getTreeData(treeError.value)
            }
        }else{
            message.error(res.message)
        }
    }catch(err) {
        console.log(err)
    }
}

const anchorElement = ref()
const agentsTable = ref()
const handleResize = () =>{
    nextTick(()=>{
        const anchor = anchorElement.value;
        if (anchor && anchor.update) {
            anchor.update();
        } 
    })
}

</script>

<style lang="less">
.agentsTable{
    position: relative;
}
/* 图片容器样式 */
.images-container {
  display: flex;
  justify-content: center;
  align-items: center; /* 垂直居中图片 */
  flex-wrap: nowrap; /* 确保图片在一行显示，不换行 */
  margin-top: 20px;
  height: 70%;
}

/* 图片样式 */
.images-container img {
  max-width: 30%; /* 图片最大宽度不超过其容器宽度 */
  height: auto; /* 保持图片宽高比 */
  margin-left: 1rem; /* 所有图片左边距，除了第一张 */
  box-sizing: border-box; /* 确保margin包括在宽度内 */
}

/* 移除第一张图片的左边距 */
.images-container img:first-child {
  margin-left: 0;
}
// .ant-table-thead > tr > th, .ant-table-tbody > tr > td, .ant-table tfoot > tr > th, .ant-table tfoot > tr > td{
//     padding: 6px !important;
// }
</style>
