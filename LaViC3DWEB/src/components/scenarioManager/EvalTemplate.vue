<template>
  <div class="evalTemplate">
    <a-form ref="evalFormRef" :model="evalFormData" :rules="rules" :label-col="labelCol"  :wrapper-col="wrapperCol">
        <!-- <a-form-item label="评估模板指纹" name="evalTemplateSig">
            <a-input disabled v-model:value="evalFormData.evalTemplateSig" />
        </a-form-item> -->
        <a-form-item label="评估模板英文名称" name="evalTemplateName">
            <a-input placeholder="请输入评估模板英文名称" v-model:value="evalFormData.evalTemplateName" />
        </a-form-item>
        <a-form-item label="评估模板中文名称" name="evalTemplateNameI18n">
            <a-input v-model:value="evalFormData.evalTemplateNameI18n" placeholder="请输入评估模板中文名称" />
        </a-form-item>
        <a-collapse v-model:activeKey="activeKey" style="margin-bottom: 20px;" :bordered="false">
            <a-collapse-panel key="2" header="想定指标列表">
                <template #extra>
                    <a-button type="primary" size="small" @click.stop="handleAddScenaEval" title="新增指标" shape="circle" :icon="h(PlusOutlined)" />
                </template>
                <a-result status="warning" v-if="evalFormData.scenarioEvalIndexes.length == 0" title="暂无指标列表数据"></a-result>
                <div v-for="(item,index) in evalFormData.scenarioEvalIndexes" class="scenarioEvalClass" :key="index">
                    <a-tabs @click.stop v-model:activeKey="evalActiveKey">
                        <a-tab-pane key="1" tab="基本设置">
                            <!-- <a-form-item  label="评估指标指纹" name="scenarioEvalIndexSig">
                                <a-input disabled v-model:value="item.scenarioEvalIndexSig" />
                            </a-form-item> -->
                            <a-form-item>
                                <template #label>
                                    <span style="color: red;">*</span>
                                    <span>评估指标英文名称</span>
                                </template>
                                <a-input v-model:value="item.scenarioEvalIndexName" placeholder="请输入评估指标英文名称" />
                            </a-form-item>
                            <a-form-item>
                                <template #label>
                                    <span style="color: red;">*</span>
                                    <span>评估指标中文名称</span>
                                </template>
                                <a-input v-model:value="item.scenarioEvalIndexNameI18n" placeholder="请输入评估指标中文名称" />
                            </a-form-item>
                            <!-- <a-form-item label="评估指标参数列表" name="scenarioEvalIndexVars">
                                <vardefs :vardefsConfig="item.scenarioEvalIndexVars" />
                            </a-form-item> -->
                            <a-form-item label="评估指标脚本" name="scenarioEvalIndexesScript">
                                <a-textarea v-model:value="item.scenarioEvalIndexesScript" placeholder="请输入脚本" :rows="4" />
                            </a-form-item>
                        </a-tab-pane>
                        <a-tab-pane key="2" tab="评估指标参数列表" force-render>
                            <vardefs :vardefsConfig="item.scenarioEvalIndexVars" />
                        </a-tab-pane>
                    </a-tabs>
                    <div style="position: absolute;right: 10px;top: 10px;">
                        <a-popconfirm title="确定要删除该指标吗？" ok-text="删除" cancel-text="取消" @confirm="handleDeleteEvalIndex(evalFormData.scenarioEvalIndexes,index)">
                            <a-button type="primary" danger title="删除该指标" shape="circle" :icon="h(CloseOutlined)" />
                        </a-popconfirm>
                    </div>
                </div>
            </a-collapse-panel>
            <a-collapse-panel key="1"  header="高级设置">
                <a-form-item  style="margin-top: 10px;" label="特定实例列表">
                    <a-button type="primary" @click="handleAddspecificAgentInstances" shape="circle" :icon="h(PlusOutlined)" />
                </a-form-item>
                <div v-for="(item,index) in evalFormData.specificAgentInstances" class="scenarioEvalClass" :key="index">
                    <a-form-item label="特定Agent实例" name="agentId">
                        <a-select v-model:value="item.agentId">
                            <a-select-option v-for="(itemIns) in AgentInstances" :disabled="isAgentIdSelected(itemIns.agentId, index)" :key="itemIns.agentId" :value="itemIns.agentId">{{ itemIns.agentNameI18n + '(' + itemIns.instanceName +')' }}</a-select-option>
                        </a-select>
                    </a-form-item>
                    <a-form-item  label="代理身份描述" name="deputyDescriptor">
                        <a-textarea v-model:value="item.deputyDescriptor" placeholder="请输入代理身份描述" :rows="4" />
                    </a-form-item>
                    <div style="position: absolute;right: 10px;top: 10px;">
                        <a-popconfirm title="确定要删除该特定实例吗？" ok-text="删除" cancel-text="取消" @confirm="handleDeleteEvalIndex(evalFormData.specificAgentInstances,index)">
                            <a-button type="primary" danger title="删除特定实例" shape="circle" :icon="h(CloseOutlined)" />
                        </a-popconfirm>
                    </div>
                </div>
            </a-collapse-panel>
        </a-collapse>
    </a-form>
    <div style="text-align: center;">
        <a-button type="primary" @click="handleonSubmit">保存</a-button>
    </div>
  </div>
</template>

<script setup>
import { ref, toRefs, onMounted, defineProps, defineEmits, watch,computed,h, } from "vue"
import { message,Modal } from 'ant-design-vue';
import { SearchOutlined,PlusOutlined,CloseOutlined } from '@ant-design/icons-vue';
import { getInstanceBySId,getScenarioEval,saveScenarioEval } from '../../utils/cesium.js'
import { useStore } from 'vuex';
import vardefs from './vardefs.vue'


const store = useStore(); // 获取 Vuex store 实例
let evalActiveKey = ref('1')
const props = defineProps({
    // evalFormData: {
    //     type: Object,
    //     default: () => ({})
    // },
    scenarioId: {
        type: String,
        default: ''
    }
})
const labelCol = {
  span: 4,
};
const wrapperCol = {
  span: 13,
};
let evalFormData = ref({})
let emit = defineEmits(['goBack'])
let evalFormRef = ref(null)
let rules = ref({
    evalTemplateName: [
        { required: true, message: '请输入评估模板英文名称', trigger: 'blur' }
    ],
    evalTemplateNameI18n: [
        { required: true, message: '请输入评估模板中文名称', trigger: 'blur' }
    ]
})
let activeKey = ref([])
let AgentInstances = ref([])
let campSig = ref(store.getters.getUserCheckCampSig.campSig)
let scenarioId = toRefs(props).scenarioId

const selectedAgentIds = computed(() => {
  return evalFormData.value.specificAgentInstances.map(instance => instance.agentId);
});

const isAgentIdSelected = (agentId, currentIndex) => {
  return selectedAgentIds.value.some((id, index) => id === agentId && index !== currentIndex);
};

onMounted(( ) => {
    if(evalFormData.value.scenarioEvalIndexes == null || !evalFormData.value.scenarioEvalIndexes) {
        evalFormData.value.scenarioEvalIndexes = []
    }
    if(evalFormData.value.specificAgentInstances == null || !evalFormData.value.specificAgentInstances) {
        evalFormData.value.specificAgentInstances = []
    }
    getInstanceByScenarioSig()
    initGetScenarioEval()
})

//点击保存
const handleonSubmit = () => {
    evalFormRef.value.validate().then(() => {
        evalFormData.value.scenarioSig = scenarioId.value
        if(evalFormData.value.scenarioEvalIndexes.length > 0) {
            for (const element of evalFormData.value.scenarioEvalIndexes) {
                if(element.scenarioEvalIndexName == '' || element.scenarioEvalIndexNameI18n == '') {
                    message.error('请填写必填项！')
                    return
                }
            }
        }
        //判断scenarioEvalIndexesScript是否为字符串，如果为字符串则改为数组
        if(evalFormData.value.scenarioEvalIndexes.length > 0) {
            for (const element of evalFormData.value.scenarioEvalIndexes) {
                if(typeof element.scenarioEvalIndexesScript === 'string') {
                    if(element.scenarioEvalIndexesScript == '') {
                        element.scenarioEvalIndexesScript = []
                    }else{
                        //根据\n分割字符串
                        element.scenarioEvalIndexesScript = element.scenarioEvalIndexesScript.split('\n')
                    }
                }
            }
        }
        saveScenarioEval(evalFormData.value).then(res => {
            if(res.code == 200) {
                message.success('保存成功！')
            }else{
                message.error(res.message)
            }
        })
    })
    .catch(error => {
        message.error('请检查表单是否填写完整！')
    });
    
}

//初始获取到想定中存在的评估模板
const initGetScenarioEval = async () => {
    await getScenarioEval({
        scenarioSig: scenarioId.value
    }).then(res => {
        if(res.code == 200) {
            // 如果没有保存过评估模板则获取到的为null
            if(res.data) {
                evalFormData.value = res.data
            }else{
                evalFormData.value = {
                    evalTemplateName: '',
                    evalTemplateNameI18n: '',
                    scenarioEvalIndexes: [],
                    specificAgentInstances: []
                }
            }
        }else{
            message.error(res.message)
        }
    })
}

//获取到想定下的实例
const getInstanceByScenarioSig = async () => {
   await getInstanceBySId({
        campSig: campSig.value,
        key: scenarioId.value
    }).then(res => {
        if(res.code == 200) {
            AgentInstances.value = res.data
        }else{
            message.error(res.message)
        }
    })
}

//点击删除想定指标列表下的指标
const handleDeleteEvalIndex = (list,index) => {
    list.splice(index,1)
    message.success('删除成功！')
}

//点击添加想定指标
const handleAddScenaEval = () => {
    evalFormData.value.scenarioEvalIndexes.push({
        scenarioEvalIndexName: '',
        scenarioEvalIndexNameI18n: '',
        scenarioEvalIndexVars: [],
        scenarioEvalIndexesScript: ''
    })
}

const handleAddspecificAgentInstances = () => {
    evalFormData.value.specificAgentInstances.push({
        agentId: '',
        deputyDescriptor: ''
    })
}

</script>

<style>
.scenarioEvalClass{
    padding: 20px;
    border: 1px solid #fff;
    border-radius: 5px;
    margin-bottom: 10px;
    position: relative;
    margin: 10px;
}
 .ant-result-title{
    color: #fff !important;
 }
</style>