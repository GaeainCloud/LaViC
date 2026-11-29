<template>
    <!-- 参数选择 -->
    <div class="insParam-container">
        <a-button type="primary" @click="saveInsParam('新增')">新增</a-button>
        <a-table :loading="loading" :dataSource="dataSource" :columns="columns"  :pagination="false" >
            <template v-slot:bodyCell="{ column, record }">
                <template v-if="column.key === 'active'">
                    <a-switch v-model:checked="record.active" checked-children="开" un-checked-children="关" @change="handleOk(record)"/>
                </template>
                <template  v-if="column.key === 'operation'">
                    <a-button  @click="edirInsParam(record)" type="link">编辑</a-button>
                    <a-popconfirm title="你确定删除该数据吗?" ok-text="是" cancel-text="否" @confirm="delInsParam(record)">
                        <a-button type='link' danger>删除</a-button>
                    </a-popconfirm>
                </template>
            </template>
        </a-table>
        <!-- 对话框 -->
        <a-modal v-model:open="open" title="起始条件配置" class="insParam-container" cancelText="取消" okText="确认" @ok="handleOk(formState)"  @cancel="handleCancel" @close="handleCancel">
            <a-form  ref="formRef" :rules="rules" :model="formState" :label-col="{ span: 6 }" :wrapper-col="{ span: 16 }" style="margin-top: 20px;" >
                <a-form-item label="判据关键字" name="criterionKeyword">
                    <a-input @input="validateInput3" v-model:value="formState.criterionKeyword"/>
                </a-form-item>
                <a-form-item label="判据针对的实例" name="criterionAgentId">
                    <a-select v-model:value="formState.criterionAgentId" placeholder="请选择实例">
                        <a-select-option v-for="item in instanceDataList" :key="item.agentId" :value="item.agentId">{{ item.agentName }}</a-select-option>
                    </a-select>
                </a-form-item>
                <a-form-item label="判据类型" name="criterionType">
                    <a-select ref="select" v-model:value="formState.criterionType" @change="changeType" :options="paramNameOptions" placeholder="请选择判据类型" />
                </a-form-item>
                <a-form-item label="判据计算参数值" name="criterionVariables">
                    <a-select v-model:value="formState.criterionVariables" v-if="formState.criterionType == 'AgentVarValue'" mode="multiple" @focus="getSelectData" placeholder="请选择参数">
                        <a-select-option v-for="item in vardefsSelectList" :key="item.varSig" :value="item.varSig">{{ item.varName }}</a-select-option>
                    </a-select>
                    <a-select v-model:value="formState.criterionVariables" v-else mode="multiple" @focus="getSelectData" placeholder="请选择参数">
                        <a-select-option v-for="item in vardefsSelectList" :key="item.wpsKey" :value="item.wpsKey">{{ item.wpsKeyword }}</a-select-option>
                    </a-select>
                </a-form-item>
                <a-form-item label="判据返回值" name="criterionExpr">
                    <a-input v-model:value="formState.criterionExpr"/>
                </a-form-item>
            </a-form>
        </a-modal>
    </div>
</template>

<script setup>
import { ref,onMounted,defineProps,watch } from "vue" 
import { getEnterDoe,getAllInstance,getAgentByAgentId,saveEnterDoe,updateEnterDoe,deleteEnterDoe } from '../../utils/cesium'
import {message} from 'ant-design-vue'
import { useStore } from 'vuex';
import deepCopy from '/public/js/deepCopy.js';//深拷贝

const store = useStore(); // 获取 Vuex store 实例
const loading = ref(false)
const titleData = ref({})
const open = ref(false)
const formRef = ref();
const formState = ref({})
const paramSelection = ref({})
const dataSource = ref([])
const paramNameOptions = ref([{
    name: 'AgentVarValue',
    value: 'AgentVarValue',
},{
    name: 'AgentLocationStatus',
    value: 'AgentLocationStatus',
}]);//起始条件类型
const columns = [
    {
        title: '判据关键字',
        dataIndex: 'criterionKeyword',
        key: 'criterionKeyword',
        align: "center",
    },
    {
        title: '判据针对的实例',
        dataIndex: 'criterionAgentId',
        key: 'criterionAgentId',
        align: "center",
    },
    {
        title: '判据类型',
        dataIndex: 'criterionType',
        key: 'criterionType',
        align: "center",
    },
    {
        title: '判据返回值',
        dataIndex: 'criterionExpr',
        key: 'criterionExpr',
        align: "center",
    },
    {
        title: '操作',
        dataIndex: 'operation',
        key: 'operation',
        align: "center",
    },
]
let vardefsSelectList = ref([])
let instanceDataList = ref([])
const rules = {
    criterionKeyword: [{ required: true,message: '请输入关键字！',trigger: 'blur',}],
    criterionAgentId: [{ required: true,message: '请选择实例！',trigger: 'change',}],
    criterionType: [{ required: true,message: '请选择判据类型！',trigger: 'change',}],
    criterionVariables: [{ required: true,message: '请选择参数！',trigger: 'change',}],
    criterionExpr: [{ required: true,message: '请输入判据返回值！',trigger: 'blur',}],
}
let doeDetails = ref()
let isEdit = ref(0)
let attachedScenarioSig = ref()
const props = defineProps({
    paramSelection: {
        type: Object,
        default: () => ({})
    },
    formstate: {
        type: Object,
        default: () => ({})
    },
    attachedScenarioSig: {
        type: String,
        default: () => ''
    }
})

onMounted(()=>{
    if(props.paramSelection) {paramSelection.value = props.paramSelection}
    doeDetails.value = props.formstate
    attachedScenarioSig.value = props.attachedScenarioSig
    load()
    getInstanceData()
})

//切换类型
const changeType = () => {
    formState.value.criterionVariables = []
}

//获取到选择的参数列表
const getSelectData =async () => {
    if(!formState.value.criterionType) {
        message.error('请先选择类型')
        vardefsSelectList.value = []
        formState.value.criterionVariables = []
        return
    }
    if(!formState.value.criterionAgentId) {
        message.error('请先选择实例')
        formState.value.criterionVariables = []
        vardefsSelectList.value = []
        return
    }
    if(formState.value.criterionType == 'AgentVarValue') {
        for (const iterator of instanceDataList.value) {
            if(iterator.agentId == formState.value.criterionAgentId) {
                let agentData = await getAgentByAgentId({agentId: iterator.agentId})
                vardefsSelectList.value = agentData.data.vardefs
                return
            }
        }
    }else{
        for (const iterator of instanceDataList.value) {
            if(iterator.agentId == formState.value.criterionAgentId) {
                let agentData = await getAgentByAgentId({agentId: iterator.agentId})
                vardefsSelectList.value = agentData.data.waypoints
                return
            }
        }
    }
   
}

//获取到所有实例
const getInstanceData = () => {
    getAllInstance({
        campSig: store.getters.getUserCheckCampSig.campSig,
        pageNum: 1,
        pageSize: 9999
    }).then(res => {
        if(res.code == 200) {
            instanceDataList.value = res.data.content
        }
    })
}

//关键字限制输入
const validateInput3 = () => {
  let inputValue = formState.value.criterionKeyword;
  // 去除非法字符，只保留字母、数字和下划线
  inputValue = inputValue.replace(/[\W]/g, '');
  // 检查是否以字母开头
  if (/^[a-zA-Z]/.test(inputValue)) {
    formState.value.criterionKeyword = inputValue;
  } else {
    // 如果不是以字母开头，清空输入
    formState.value.criterionKeyword = '';
  }
}

//加载起始条件配置列表
const load = async () =>{
    getEnterDoe({
        doeSig: doeDetails.value.doeConfigSig,
    }).then(res => {
        if(res.code === 200) {
            if(res.data === '判定依据为空') {
                dataSource.value = []
            }else{
                dataSource.value = res.data
            }
        }
    })
}

//保存起始条件
const handleOk = async () =>{
    formState.value.doeConfigSig = doeDetails.value.doeConfigSig
    formState.value.simulationSig = attachedScenarioSig.value
    formRef.value.validate().then(async () => {
        if(isEdit.value == 0) {
            saveEnterDoe(formState.value).then(res => {
                if(res.code == 200) {
                    message.success('保存成功！')
                    open.value = false
                    load()
                }
            })
        }else{
            // 修改起始条件配置
            updateEnterDoe(formState.value).then(res => {
                if(res.code === 200) {
                    open.value = false
                    load()
                    message.success('修改成功！')
                }
            })
        }
    })
}

const delInsParam = async (data) =>{
    deleteEnterDoe({
        criterionKey: data.criterionKeyword,
        doeSig: doeDetails.value.doeConfigSig,
    }).then(res => {
        if(res.code == 200) {
            message.success('删除成功！')
            load()
        }
    })

}

const saveInsParam = (title) =>{
    open.value = true
    isEdit.value = 0
    formState.value = {}
}
const edirInsParam = async (data) =>{
    isEdit.value = 1
    open.value = true
    formState.value = deepCopy(data)
    getSelectData()
}

//open为false
const handleCancel = ()=>{
    formRef.value.resetFields();
}

</script>

<style>
.insParam-container .ant-table-wrapper .ant-table-thead > tr > th, .ant-table-wrapper .ant-table-thead > tr > td{
    /* background-color: rgb(250,250,250) !important; */
    color: #000 !important;
}
.insParam-container .ant-table-wrapper .ant-table-thead > tr > th, .ant-table-wrapper .ant-table-thead > tr > td{
        background: rgba(250, 250, 250, 0.4)  !important;
        color: #000 !important;
}
.insParam-container .ant-table-row:hover{
    background-color: rgba(255, 255, 255, 0.1) !important;
}
.insParam-container .ant-modal .ant-modal-content{
    background-color: rgba(0, 0, 0,0.5) !important;
}
.insParam-container .ant-table-wrapper .ant-modal .ant-modal-content{
    background-color: rgba(0, 0, 0,0.5) !important;
}
.ant-modal .ant-modal-header{
    color: #ccc !important;
}
.insParam-container .ant-table-wrapper .ant-modal .ant-modal-header{
    color: #ccc !important;
}
.insParam-container .ant-form-item .ant-form-item-label > label {
    color: #ccc !important;
}
.insParam-container .ant-table-wrapper .ant-form-item .ant-form-item-label > label {
    color: #ccc !important;
}
.insParam-container .ant-input {
    color: #ccc !important;
}
.insParam-container .ant-table-wrapper .ant-input {
    color: #ccc !important;
}
.insParam-container .ant-select::placeholder {
      color: #ccc !important;
  }
.insParam-container  .ant-select .ant-select-selection-placeholder {
    color: #ccc !important;
}
.ant-select .ant-select-selection-placeholder {
    color: #ccc !important;
}
.ant-select{
    color: #ccc;
}
.ant-select-multiple .ant-select-selection-item{
    border: 1px solid rgba(255,255,255, 1);
}
.ant-select-multiple .ant-select-selection-item-remove{
    color: #fff;
}
</style>