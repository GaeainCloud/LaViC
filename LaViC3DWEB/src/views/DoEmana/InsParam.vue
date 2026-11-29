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
                    <a-button  @click="edirInsParam('编辑',record)" type="link">编辑</a-button>
                    <a-popconfirm
                        title="你确定删除该数据吗?"
                        ok-text="是"
                        cancel-text="否"
                        @confirm="delInsParam(record)"
                    >
                        <a-button type='link' danger>删除</a-button>
                    </a-popconfirm>
                </template>
            </template>
        </a-table>
        <!-- 对话框 -->
        <a-modal 
            class="insParam-container"
            v-model:open="open" 
            :title="`${titleData.fun}${titleData.type === 'input' ? '输入' : '输出'}参数`" cancelText="取消" 
            okText="确认"
            @ok="handleOk(formState)" 
            @cancel="handleCancel"
            @close="handleCancel"
            >
            <a-form  ref="formRef" :rules="rules" :model="formState" :label-col="{ span: 6 }" :wrapper-col="{ span: 16 }" style="margin-top: 20px;" >
                <a-form-item label="智能体参数类型" name="agentVarType">
                    <!-- <a-input placeholder="请输入智能体参数类型" v-model:value="formState.agentVarType" /> -->
                    <a-select
                        ref="select"
                        v-model:value="formState.agentVarType"
                        placeholder="请选择智能体参数类型"
                        :options="typeOptions"
                        @focus="typeVarFocus"
                        @change="handleChange(formState.agentVarType,formState)"
                        >
                    </a-select>
                </a-form-item>
                <a-form-item label="参数名称" name="paramName">
                    <!-- <a-input v-model:value="formState.paramName" /> -->
                    <a-select
                        ref="select"
                        v-model:value="formState.paramName"
                        :options="paramNameOptions"
                        placeholder="请选择参数名称"
                        @focus="paramFocus(formState.paramName)"
                        @change="handleNameChange"
                    />
                </a-form-item>
                <a-form-item label="参数路径" name="paramPath">
                    <a-input :disabled="true" v-model:value="formState.paramPath"/>
                </a-form-item>
                <a-form-item label="是否激活">
                    <!-- <a-input placeholder="请输入是否激活" v-model:value="formState.isActive"/> -->
                    <a-switch v-model:checked="formState.active" checked-children="开" un-checked-children="关" />
                </a-form-item>
                <a-form-item label="采样下限" name="samplingBottom">
                    <a-input placeholder="请输入采样下限" v-model:value="formState.samplingBottom"/>
                </a-form-item>
                <a-form-item label="采样上限" name="samplingTop">
                    <a-input placeholder="请输入采样上限" v-model:value="formState.samplingTop"/>
                </a-form-item>
                <a-form-item label="采样分布">
                    <!-- <a-input placeholder="请输入采样分布" v-model:value="formState.samplingDist"/> -->
                    <a-select
                        ref="select"
                        v-model:value="formState.samplingDist"
                        placeholder="请选择采样分布"
                        >
                        <a-select-option value="BySamplingMethod">BySamplingMethod</a-select-option>
                        <a-select-option value="ByUniformDist">ByUniformDist</a-select-option>
                        <a-select-option value="ByNormalDist">ByNormalDist</a-select-option>
                    </a-select>
                </a-form-item>
            </a-form>
        </a-modal>
    </div>
</template>

<script setup>
import { ref,onMounted,defineProps,watch } from "vue" 
import {getOutputVarPath,getInputVarPath,saveInputParam,saveOutputParam,getInputVar,getInputVarById,getOutputVar,getOutputVarById,updateInputVar,updateOutputVar,deleteInputVar,deleteOutputVar} from '../../utils/cesium'
import {message} from 'ant-design-vue'
const loading = ref(false)
const titleData = ref({})
const open = ref(false)
const formRef = ref();
const formState = ref({})
const paramSelection = ref({})
const dataSource = ref([
    // {
    //     varSelectionSig : "varsel_123456789",
    //     agentVarType : "AgentWpkIndex",
    //     paramName : "标准III初始路径",
    //     paramPath : "",
    //     isActive : true,
    //     samplingBottom : "0",
    //     samplingTop : "2",
    //     samplingDist : "BySamplingMethod"
    // }
])
const columns = [
    // {
    //     title: '参数选择指纹',
    //     dataIndex: 'varSelectionSig',
    //     key: 'varSelectionSig',
    //     align: "center",

    // },
    {
        title: '智能体参数类型',
        dataIndex: 'agentVarType',
        key: 'agentVarType',
        align: "center",
    },
    {
        title: '参数名称',
        dataIndex: 'paramName',
        key: 'paramName',
        align: "center",
    },
    {
        title: '参数路径',
        dataIndex: 'paramPath',
        key: 'paramPath',
        align: "center",
    },
    {
        title: '是否激活',
        dataIndex: 'active',
        key: 'active',
        align: "center",
    },
    {
        title: '采样下限',
        dataIndex: 'samplingBottom',
        key: 'samplingBottom',
        align: "center",
    },
    {
        title: '采样上限',
        dataIndex: 'samplingTop',
        key: 'samplingTop',
        align: "center",
    },
    {
        title: '采样分布',
        dataIndex: 'samplingDist',
        key: 'samplingDist',
        align: "center",
    },
    {
        title: '操作',
        dataIndex: 'operation',
        key: 'operation',
        align: "center",
    },
]

const rules = {
    agentVarType: [{ required: true,message: '请选择智能体参数类型！',trigger: 'blur',}],
    paramName: [{ required: true,message: '请选择参数名称！',trigger: 'blur',}],
    paramPath: [{ required: true,message: '参数路径为空，请更换参数！',trigger: 'blur',}],
    samplingBottom: [{ required: true,message: '请输入采样下限！',trigger: 'blur',}],
    samplingTop: [{ required: true,message: '请输入采样上限！',trigger: 'blur',}],
}
const props = defineProps({
    titleName: {
        type: String,
        default: () => ('')
    },
    paramSelection: {
        type: Object,
        default: () => ({})
    }
})

onMounted(()=>{
    console.log(props.titleName)
    if(props.titleName) {titleData.value.type = props.titleName}
    if(props.paramSelection) {paramSelection.value = props.paramSelection}
    load()
})

const load = async () =>{
    if(titleData.value.type == 'input') {
        let res = await getInputVar({agentId: paramSelection.value.agentId,doeSig: paramSelection.value.doeSig})
        if(res.code == 200) {
            dataSource.value = res.data
        }else{
            dataSource.value = res.data
            message.error(res.message)
        }
    }else{
        let res = await getOutputVar({agentId: paramSelection.value.agentId,doeSig: paramSelection.value.doeSig})
        if(res.code == 200) {
            dataSource.value = res.data
        }else{
            dataSource.value = res.data
            message.error(res.message)
        }
    }
}

const handleOk = async (data) =>{
    formRef.value.validate().then(async () => {
      data.doeSig = paramSelection.value.doeSig
        data.agentId = paramSelection.value.agentId
        data.samplingBottom = Number(data.samplingBottom)
        data.samplingTop = Number(data.samplingTop)
        if(titleData.value.type == 'input') {
            if(!data.varSelectionSig) {
                let res = await saveInputParam(data)
                if(res.code == 200) {
                    message.success('操作成功')
                    open.value = false
                    load()
                }else{
                    message.error(res.data)
                }
            }else{
                let res = await updateInputVar(data)
                if(res.code == 200) {
                    message.success('操作成功')
                    open.value = false
                    load()
                }else{
                    message.error(res.data)
                }
            }
        }else{
            if(!data.varSelectionSig) {
                let res = await saveOutputParam(data)
                if(res.code == 200) {
                    message.success('操作成功')
                    open.value = false
                    load()
                }else{
                    message.error(res.data)
                }
            }else{
                let res = await updateOutputVar(data)
                if(res.code == 200) {
                    message.success('操作成功')
                    open.value = false
                    load()
                }else{
                    message.error(res.data)
                }
            }
        }
    })
    .catch(error => {
      console.log('error', error);
    });
    
}

const delInsParam = async (data) =>{
    if(titleData.value.type == 'input') {
        let res = await deleteInputVar({agentId: paramSelection.value.agentId,doeSig: paramSelection.value.doeSig,inputVarSig: data.varSelectionSig})
        if(res.code == 200) {
            message.success('操作成功')
            load()
        }
    }else{
        let res = await deleteOutputVar({agentId: paramSelection.value.agentId,doeSig: paramSelection.value.doeSig,outputVarSig: data.varSelectionSig})
        if(res.code == 200) {
            message.success('操作成功')
            load()
        }
    }
}

const saveInsParam = (title) =>{
    titleData.value.fun = title
    open.value = true
    formState.value = {}
}
const edirInsParam = async (title,data) =>{
    titleData.value.fun = title
    open.value = true
    if(titleData.value.type == 'input') {
        let res = await getInputVarById({agentId: paramSelection.value.agentId,doeSig: paramSelection.value.doeSig,inputVarSig: data.varSelectionSig})
        if(res.code == 200) {
            formState.value = res.data
        }
    }else{
        let res = await getOutputVarById({agentId: paramSelection.value.agentId,doeSig: paramSelection.value.doeSig,outputVarSig: data.varSelectionSig})
        if(res.code == 200) {
            formState.value = res.data
        }
    }
}
const typeOptions = ref([])
const typeVarFocus = ()=>{
    if(titleData.value.type == 'input') {
        typeOptions.value = [
            {label: '实体参数定义（AgentVar）',value: 'AgentVar'},
            {label: '实体动作参数定义（AgentActionVar）',value: 'AgentActionVar'},
            {label: '实体场域输入（AgentFieldInput）',value: 'AgentFieldInput'},
            {label: '实体感知域输入（AgentSmdInput）',value: 'AgentSmdInput'},
            {label: '样式航点包选择（AgentWpk）',value: 'AgentWpk'},
            {label: '样式基础设置（patternBasicSettings）',value: 'patternBasicSettings'}
        ]
    }else{
        typeOptions.value = [
            {label: '实体参数定义（AgentVar）',value: 'AgentVar'},
            {label: '实体动力学输出（AgentDynOutput）',value: 'AgentDynOutput'},
            {label: '实体场域输出（AgentFieldOutput）',value: 'AgentFieldOutput'},
            {label: '实体感知域输出（AgentSmdOutput）',value: 'AgentSmdOutput'},
        ]
    }
}

// getOutputVarPath
const paramNameOptions = ref([])
const handleChange = async (value,data) =>{
    if(titleData.value.type == 'input') {
        let res= await getInputVarPath({agentId: paramSelection.value.agentId,simulationId: paramSelection.value.simulationId,varType: value})
        if(res.code == 200) {
            paramNameOptions.value = res.data.map(item=>({
                label: item.path,
                value: item.path,
                path: item.path
            }))
        }else{
            message.error(res.data)
        }
    }else{
        let res= await getOutputVarPath({agentId: paramSelection.value.agentId,simulationId: paramSelection.value.simulationId,varType: value})
        if(res.code == 200) {
            paramNameOptions.value = res.data.map(item=>({
                label: item.path,
                value: item.path,
                path: item.path
            }))
        }else{
            message.error(res.data)
        }
        
    }
}
const paramFocus = ()=>{
    if(!formState.value.agentVarType) {
        message.warning('请选择参数类型！')
    }
}
const handleNameChange = (value)=>{
    console.log(paramNameOptions.value,'paramNameOptions信息')
    const selectedItem = paramNameOptions.value.find(obj => obj.label === value);
    formState.value.paramPath = selectedItem.path
}
//open为false
const handleCancel = ()=>{
    formRef.value.resetFields();
}


watch(()=>props.titleName,(newValue)=>{
    if(newValue) {
        titleData.value.type = newValue
        load()
    }
})
watch(()=>props.paramSelection,(newValue)=>{
    paramSelection.value = newValue
    console.log(newValue,'insParam')
    load()
}, { deep: true })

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
    background-color: rgba(0, 0, 0,9.5) !important;
}
.insParam-container .ant-table-wrapper .ant-modal .ant-modal-content{
    background-color: rgba(0, 0, 0,0.5) !important;
}
.insParam-container .ant-modal .ant-modal-header{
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
</style>