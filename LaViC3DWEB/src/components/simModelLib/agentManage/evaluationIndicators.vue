<template>
    <div>
        <a-drawer width="40%" :mask="false" title="评估指标配置" :visible="isOODAofAxns == 19" @close="closeDrawer">
      <template #extra>
        <a-button style="margin-right: 8px" @click="closeDrawer">取消</a-button>
        <a-button v-if="statusType != 'detail'" type="primary" @click="onSubmit">保存</a-button>
      </template>
            <a-tabs v-model:activeKey="activeKey">
                <a-tab-pane key="1" tab="评估指标">
                    <a-form ref="formRef" :rules="evalIndexesRules" :model="evalIndexesConfig" style="margin-top: 20px;" :label-col="{style: {width: '150px',}}"  name="basic" autocomplete="off">
                        <a-form-item>
                            <template #label>
                                <span style="color: red;">*</span>
                                <span>评估指标指纹</span>
                            </template>
                            <a-input v-model:value="evalIndexesConfig.evalIndexSig" :disabled="true"></a-input>
                        </a-form-item>
                        <a-form-item label="评估指标关键字" name="evalIndexKeyword">
                            <a-input v-model:value="evalIndexesConfig.evalIndexKeyword" @input="validateKeyword(evalIndexesConfig.evalIndexKeyword)" placeholder='请输入评估指标关键字' ></a-input>
                        </a-form-item>
                        <a-form-item label="评估指标名称" name="evalIndexName">
                            <a-input v-model:value="evalIndexesConfig.evalIndexName" placeholder='请输入评估指标名称' ></a-input>
                        </a-form-item>
                        <a-form-item label="评估指标名称(中文)" name="evalIndexNameI18n">
                            <a-input v-model:value="evalIndexesConfig.evalIndexNameI18n" placeholder='请输入评估指标名称(中文)' ></a-input>
                        </a-form-item>
                        <a-form-item :label="$t('message.conparam')" name="evalIndexLabels">
                            <a-select v-model:value="evalIndexesConfig.evalIndexLabels" :placeholder="$t('message.pleaseChoose') + $t('message.conparam')" mode="multiple">
                                <a-select-option v-for="item in paramsList" :key="item.consensusParamKey" :value="item.consensusParamKey">{{ item.consensusParamI8n }}</a-select-option>
                            </a-select>
                        </a-form-item>
                        <a-form-item label="评估指标单位" name="evalIndexUnit">
                            <a-input v-model:value="evalIndexesConfig.evalIndexUnit" placeholder='请输入评估指标单位' ></a-input>
                        </a-form-item>
                        <a-form-item label="评估指标需求值" name="evalIndexExpectedValue">
                            <a-input v-model:value="evalIndexesConfig.evalIndexExpectedValue" placeholder='请输入评估指标需求值' ></a-input>
                        </a-form-item>
                        <a-form-item label="评估指标计算脚本">
                            <GaeaScript2Editor 
                                ref="evalScriptEditorRef" 
                                v-model="evalIndexesConfig.evalIndexScriptsList" 
                                :form-data="evalIndexesConfig" 
                                :check-type="'gaeascript'"
                                :height="'400px'"
                                :show-fullscreen="false"
                                @change="codeValueAxns"
                            />
                        </a-form-item>
                    </a-form>
                </a-tab-pane>
                <a-tab-pane key="2" tab="自然语言描述">
                    <a-form :model="evalIndexesConfig" style="margin-top: 20px;" :label-col="{style: {width: '160px',}}"  name="basic" autocomplete="off">
                        <a-form-item label="评估自然语言描述">
                            <a-textarea v-model:value="evalIndexesConfig.evalIndexTalks" placeholder="自然语言描述" :rows="4" />
                        </a-form-item>
                    </a-form>
                </a-tab-pane>
            </a-tabs>
        </a-drawer>
    </div>
</template>

<script setup>
import { ref,onMounted,defineProps,toRefs,defineEmits} from "vue" 
import { useRoute } from 'vue-router';
import { useI18n } from "vue-i18n";
import deepCopy from '/public/js/deepCopy.js';//深拷贝
import { updateEval,saveEval,getEvalById,getCsParam } from '../../../utils/api'
import {message} from 'ant-design-vue'
import GaeaScript2Editor from '../../GS2/GaeaScript2Editor.vue'

const { t } = useI18n();
const route = useRoute();
let statusType = route.query.status
const activeKey = ref('1');

const emit = defineEmits(['closeDrawerForm','saveMenu'])
const props = defineProps({
    evalIndexesConfig: {
        type: Object,
        default: () => {}
    },
    isOODAofAxns: {type: Number}
});
let paramsList = ref([]);
let evalIndexesConfig = toRefs(props).evalIndexesConfig
const isOODAofAxns = toRefs(props).isOODAofAxns
let evalIndexesRules = {
    evalIndexKeyword: [{ required: true, message: t('message.pleaseEnter') + '评估指标关键字',trigger: 'blur'},],
    evalIndexName: [{ required: true, message: t('message.pleaseEnter') + '评估指标名称',trigger: 'blur'}],
    evalIndexNameI18n: [{ required: true, message: t('message.pleaseEnter') + '评估指标名称（中文）',trigger: 'blur'}],
    evalIndexLabels: [{ required: true, message: t('message.pleaseChoose') + '评估指标标签体系',trigger: 'change'}],
    evalIndexUnit: [{ required: true, message: t('message.pleaseChoose') + '评估指标单位',trigger: 'blur'}],
    evalIndexExpectedValue: [{ required: true, message: t('message.pleaseChoose') + '评估指标需求值',trigger: 'blur'}],
  
}

onMounted(()=>{
    getConparamList()
})

const getConparamList = async () =>{
    let res = await getCsParam({csName: ''})
    if(res.code == 200) {
        paramsList.value = res.data
    }
}

//关闭抽屉
const closeDrawer = () =>{
    isOODAofAxns.value = 0
    emit('closeDrawerForm')
}

// 评估指标计算脚本
const codeValueAxns = (e) => {
    evalIndexesConfig.value.evalIndexScriptsList = e
}

// 定义验证规则
const validateKeyword = (keyword) => {
    // 正则表达式：以 "tsmark_" 开头，后面跟最多 20 位数字，总长度不超过 64 位
    const regex = /^tsmark_\d{20}$/;
    return regex.test(keyword) && keyword.length <= 64;
};
const formRef = ref(null)
const onSubmit = async () =>{
    let varData = deepCopy(evalIndexesConfig.value)
    varData.agentKey = route.query.agentKey
    if (varData.evalIndexScriptsList) {
        varData.evalIndexScripts = varData.evalIndexScriptsList.split("\n")
    }
    formRef.value.validate().then(async () => {
        if(varData.evalIndexSig) {
            let res = await updateEval(varData)
            if(res.code == 200) {
                message.success('保存成功')
                emit('saveMenu','16')
            }
        }else{
            let res = await saveEval(varData)
            if(res.code == 200) {
                message.success('保存成功')
                EvalById(res.data.evalIndexSig)
                emit('saveMenu','16')
            }
        }
    }).catch(error => {
      console.log('error', error);
    });
}

const EvalById = async (id) =>{
    let res = await getEvalById({agentKey: route.query.agentKey,evalId: id})
    if(res.code == 200) {
        evalIndexesConfig.value.evalIndexSig = res.data.evalIndexSig
    }
}

</script>

<style scoped>

</style>