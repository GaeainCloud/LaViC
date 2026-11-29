<template>
    <!-- DoE新增 -->
    <div class="doesave-container">
        <a-modal 
            :maskClosable="false"
            v-model:open="open" 
            @ok="handleOk(formState)" 
            @cancel="handleCancel"
            @close="handleCancel"
            class="DoEAdd-container" 
            cancelText="取消" 
            okText="确认"
            >
            <template #title>
                <span style="font-size: 20px;">{{name}}DoE配置</span>
            </template>
            <a-form 
                ref="formRef" 
                :rules="rules" 
                :model="formState" 
                :label-col="{ span: 7 }" 
                :wrapper-col="{ span: 16 }" 
                style="margin-top: 20px;"
            >
                <a-form-item label="选择想定" name="attachedScenarioSig">
                    <a-select 
                        placeholder="请选择想定"
                        v-model:value="formState.attachedScenarioSig"
                        :options="agentOptions"
                        @focus="agentFocus"
                        :disabled="name == '编辑'" 
                    />
                </a-form-item>
                <a-form-item name="maxSample" label="最大样本量">
                    <a-input placeholder="请输入最大样本量" v-model:value="formState.maxSample" />
                </a-form-item>
                <a-form-item label="实验主题" name="topic">
                    <a-input placeholder="请输入实验主题" v-model:value="formState.topic" />
                </a-form-item>
                <a-form-item label="实验背景">
                    <a-input placeholder="请输入实验背景" v-model:value="formState.background" />
                </a-form-item>
                <a-form-item label="实验目的">
                    <a-input placeholder="请输入实验目的" v-model:value="formState.purpose"/>
                </a-form-item>
                <a-form-item label="分析因子设计" name="factorDesign">
                    <a-select placeholder="请选择分析因子设计" @change="changeFactor" v-model:value="formState.factorDesign">
                        <a-select-option value="均匀设计">均匀设计</a-select-option>
                        <a-select-option value="相对设计">相对设计</a-select-option>
                        <a-select-option value="自由设计">自由设计</a-select-option>
                    </a-select>
                </a-form-item>
                <a-form-item name="optimizationMethod" label="排优方法">
                    <a-select placeholder="请选择排优方法" v-model:value="formState.optimizationMethod">
                        <a-select-option :value="1">居中</a-select-option>
                        <a-select-option :value="2">上限</a-select-option>
                        <a-select-option :value="0">下限</a-select-option>
                    </a-select>
                </a-form-item>
                <a-form-item label="实验采样方法" v-if="formState.factorDesign == '均匀设计'" name="samplingMethod">
                    <a-select placeholder="请选择实验采样方法" v-model:value="formState.samplingMethod">
                        <a-select-option value="田口方法">田口方法</a-select-option>
                        <a-select-option value="二水平K因子方法">二水平K因子方法</a-select-option>
                        <a-select-option value="网格全因子方法">网格全因子方法</a-select-option>
                        <a-select-option value="正交试验方法">正交试验方法</a-select-option>
                        <a-select-option value="最优拉丁超立方设计方法">最优拉丁超立方设计方法</a-select-option>
                    </a-select>
                </a-form-item>
            </a-form>
        </a-modal>
        <a-modal v-model:open="isShowRelative" :maskClosable="false" width="50%" :closable="false" title="相对设计">
                <div style="color: #fff;">
                    <span>选择 </span>
                    <a-select
                        style="width: 20%;"
                        ref="select"
                        v-model:value="formState.param1"
                        placeholder="请选择智能体参数类型"
                        :options="typeOptions"
                        @change="changeType(1)"
                        @focus="typeVarFocus"
                        >
                    </a-select>
                    <span> 是 </span>
                    <a-select
                        style="width: 20%;"
                        ref="select"
                        v-model:value="formState.param2"
                        placeholder="请选择智能体参数类型"
                        :options="typeOptions"
                        @change="changeType(2)"
                        @focus="typeVarFocus"
                        >
                    </a-select>
                    <span> 的 </span>
                    <a-input-number :controls="false"  v-model:value="formState.multiple" style="width: 20%;position: relative;top: -4px;" placeholder="倍数" />
                    <span> 几倍</span>
                </div>
            <template #footer>
                <a-button key="back" @click="closeShowDialog(2)">取消</a-button>
                <a-button key="submit" type="primary" :loading="loading" @click="confirmRelative">确认</a-button>
            </template>
        </a-modal>
        <a-modal v-model:open="isShowFree" :maskClosable="false" width="50%" :closable="false" title="自由设计">
            <div >
                <a-button type="primary" style="margin-bottom: 20px;" @click="addNewParam" title="新增参数" >
                    新增参数
                </a-button>
                <a-row  v-for="(item,index) in formState.doEParams" :key="index">
                    <a-col :span="11">
                        <a-form-item label="参数名称" name="param1">
                            <a-select
                                ref="select"
                                v-model:value="item.param1"
                                placeholder="请选择智能体参数类型"
                                :options="typeOptions"
                                @focus="typeVarFocus"
                                >
                            </a-select>
                        </a-form-item>
                    </a-col>
                    <a-col style="margin-left: 10px" :span="12">
                        <a-form-item label="最大取值" name="value">
                            <a-input-number :controls="false" style="width: 90%;" placeholder="请输入最大取值" v-model:value="item.value" />
                        </a-form-item>
                    </a-col>
                </a-row>
            </div>
            <template #footer>
                <a-button key="back" @click="closeShowDialog(1)">取消</a-button>
                <a-button key="submit" type="primary" :loading="loading" @click="confirmFree">确认</a-button>
            </template>
        </a-modal>
    </div>
</template>

<script setup>
import { ref,onMounted,defineProps,watch,defineEmits } from "vue" 
import {saveDoe,getAllSysOfSysStep,updateDoe,getDoeById} from '../../utils/cesium'
import {message} from 'ant-design-vue'
import { PlusOutlined } from '@ant-design/icons-vue';


const formRef = ref();
const emit = defineEmits(['handleClose']);
const open = ref(false)
const name = ref('')
const formState = ref({
    optimizationMethod: 1,
})
let isShowRelative = ref(false)
let isShowFree = ref(false)
const rules = {
    attachedScenarioSig: [{ required: true,message: '请选择想定！',trigger: 'blur',}],
    maxSample: [{ required: true,message: '请输入最大样本量！',trigger: 'blur',}],
    samplingMethod: [{ required: true,message: '请选择实验采样方法！',trigger: 'change',}],
    factorDesign: [{ required: true,message: '请选择分析因子设计！',trigger: 'change',}],
    optimizationMethod: [{ required: true,message: '请选择排忧方法！',trigger: 'change',}],
    topic: [{ required: true,message: '请输入实验主题！',trigger: 'blur',}],
}

const props = defineProps({
    open: { type: Boolean },
    name: { type: String },
    record: {type: Object}
})

onMounted(()=>{
    name.value = props.name
    open.value = props.open
    if(props.record.doeConfigSig) {
        DoeById(props.record.doeConfigSig)
    }
})

const typeOptions = ref([])
// 输入参数类型
const typeVarFocus = ()=>{
    typeOptions.value = [
        {label: '实体参数定义（AgentVar）',value: 'AgentVar',type: 'Agent'},
        {label: '实体动作参数定义（AgentActionVar）',value: 'AgentActionVar',type: 'Agent'},
        {label: '实体场域输入（AgentFieldInput）',value: 'AgentFieldInput',type: 'Agent'},
        {label: '实体感知域输入（AgentSmdInput）',value: 'AgentSmdInput',type: 'Agent'},
        // {label:'样式航点包选择（AgentWpk）',value:'AgentWpk'},
        {label: '样式基础设置（patternBasicSettings）',value: 'patternBasicSettings',type: 'patternAgents'}
    ]

}

//确认自由设计
const confirmFree = () => {
    //验证formState.doEParams数组中的所有的参数是否为空，还需要判断空字符串
    let flag = formState.value.doEParams.every(item=>{
        return item.param1 && item.value
    })
    if(flag) {
        isShowFree.value = false
    }else{
        message.error('请填写完整信息！')
    }

}

//改变输入参数时，给type赋值
const changeType = (type) => {
    if(type == 1) {
        formState.value.doEParams[0].param1Type = typeOptions.value.find(item=>item.value == formState.value.param1).type
    }else if(type == 2) {
        formState.value.doEParams[0].param2Type = typeOptions.value.find(item=>item.value == formState.value.param2).type
    }
}

//新增参数
const addNewParam = () => {
    formState.value.doEParams.push({
        param1: null,
        value: null
    })
}

//确认相对设计
const confirmRelative = () => {
    //验证formState.doEParams[0]中的参数是否为空，还需要判断空字符串
    if(formState.value.param1 && formState.value.param2 && formState.value.multiple) {
        isShowRelative.value = false
        formState.value.doEParams[0].param1 = formState.value.param1
        formState.value.doEParams[0].param2 = formState.value.param2
        formState.value.doEParams[0].multiple = formState.value.multiple
    }else{
        message.error('请填写完整信息！')
    }
}

//点击取消关闭弹窗
const closeShowDialog = (type) => {
    if(type == 1) {
        isShowFree.value = false
    }else if(type == 2) {
        isShowRelative.value = false
    }
    formState.value.factorDesign = null
    formState.value.doEParams.lengrh = 0
}

// 改变分析因子设计
const changeFactor = (value) =>{
    if(formState.value.factorDesign === '相对设计') {
        formState.value.samplingMethod = ''
        isShowRelative.value = true
        formState.value.param1 = ''
        formState.value.param2 = ''
        formState.value.multiple = ''
        formState.value.doEParams = [{
            "multiple": 0,
            "param1": "string",
            "param1Type": "string",
            "param2": "string",
            "param2Type": "string",
            "value": 0
        }]
    }else if(formState.value.factorDesign === '自由设计') {
        formState.value.samplingMethod = ''
        isShowFree.value = true
        formState.value.doEParams = [{
            param1: null,
            value: null
        }]
    }
}

// 根据id获取DoE
const DoeById = async (id) =>{
    let res = await getDoeById({doeSig: id})
    if(res.code === 200) {
        formState.value = res.data
    }
}

const agentOptions = ref([])
const agentFocus = () =>{
    getAllSysOfSysStep({
        order: 'desc',
        pageNum: 1,
        pageSize: 9999
    }).then(res=>{
        if(res.code === 200) {
            agentOptions.value = res.data.content.map(item=>({
                label: item.simulationName,
                value: item.simulationSig
            }))
        }
    })
}
const handleOk =  async (data) =>{
    formRef.value.validate().then(async () => {
        if(!data.doeConfigSig) {
            let res = await saveDoe(data)
            if(res.code == 200) {
                message.success('新建成功！')
                open.value = false
                emit('handleClose')
            }else{
                message.error(res.data)
            }
        }else{
            let res = await updateDoe(data)
            if(res.code == 200) {
                message.success('修改成功！')
                open.value = false
                emit('handleClose',formState.value.doeConfigSig)
            }else{
                message.error(res.data)
            }
        }
    })
    .catch(error => {
      console.log('error', error);
    });
    
}
const handleCancel = ()=>{
    open.value = false
    emit('handleClose')
}


watch(()=>props.open,(newValue)=>{
    open.value = newValue
    if (newValue && props.record.doeConfigSig) {
        DoeById(props.record.doeConfigSig)
    } else {
        formState.value = {}
    }

    if(!open.value) {
        formRef.value.resetFields();
    }
})
watch(() => props.name, (newValue) => {
    name.value = newValue;
});


</script>

<style>
.doesave-container .ant-modal .ant-modal-header{
    color: #fff !important;
    background: rgba(0, 0, 0, 0) !important;
}
.doesave-container .ant-modal .ant-modal-title{
    color:#fff !important;
}
.doesave-container  .DoEAdd-container{
    color: #fff !important;
    background: rgba(0, 0, 0, 0) !important;
}
.doesave-container  .ant-modal .ant-modal-close{
    color: rgba(255, 255, 255, 0.45) !important;
}
:where(.css-dev-only-do-not-override-kqecok).ant-modal .ant-modal-title{
    color:#fff !important;
}
:where(.css-dev-only-do-not-override-kqecok).ant-modal .ant-modal-header{
    color: #fff !important;
    background: rgba(0, 0, 0, 0) !important;
}
:where(.css-dev-only-do-not-override-kqecok).ant-modal .ant-modal-close{
    color: rgba(255, 255, 255, 0.45) !important;
}
:where(.css-dev-only-do-not-override-16pw25h).ant-modal .ant-modal-title{
    color: rgba(255, 255, 255, 0.88) !important;
}
.doesave-container .ant-modal .ant-modal-title{
    color: rgba(255, 255, 255, 0.88) !important;
}
:where(.css-dev-only-do-not-override-16pw25h).ant-modal .ant-modal-header{
    background: rgba(0, 0, 0, 0) !important;
}
.doesave-container .ant-modal .ant-modal-header{
    background: rgba(0, 0, 0, 0) !important;
}
:where(.css-dev-only-do-not-override-16pw25h).ant-modal .ant-modal-close{
    color: rgba(255, 255, 255, 0.45) !important;
}
.doesave-container .ant-modal .ant-modal-close{
    color: rgba(255, 255, 255, 0.45) !important;
}

</style>