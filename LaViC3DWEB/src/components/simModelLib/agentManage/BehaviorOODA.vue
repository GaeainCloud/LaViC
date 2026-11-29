<template>
    <!-- 感知行为行为OODA -->
    <div>
        <a-drawer width="40%" :mask="false" title="OODA配置" :visible="isOODAofAxns == 2" @close="closeDrawer">
            <template #extra>
                <a-button style="margin-right: 8px" @click="closeDrawer">取消</a-button>
                <a-button v-if="statusType != 'detail'" type="primary" @click="onSubmit">保存</a-button>
            </template>
            <div style="text-align: center;">
                <!-- <img src="/img/ooda.gif" v-if="oodaConfig.oodaUsageFilter != 253" style="height: 200px;" alt="" srcset="">
                <img src="/img/domain253.gif" v-else style="height: 200px;" alt="" srcset=""> -->
            </div>
            <a-form ref="formRef" :model="oodaConfig" :rules="oodaConfigRules" :label-col="{ style: { width: '160px', } }" name="basic" autocomplete="off">
                <a-form-item name="oodaActivated" label="感知行为是否激活">
                <a-switch v-model:checked="oodaConfig.oodaActivated" />
                </a-form-item>
                <a-form-item>
                    <template #label>
                        <span style="color: red;">*</span>
                        <span>scriptId</span>
                    </template>
                    <a-input disabled v-model:value="oodaConfig.scriptId" />
                </a-form-item>
                <a-form-item name="oodaName" label="感知行为名称">
                    <a-input v-model:value="oodaConfig.oodaName" />
                </a-form-item>
                <a-form-item name="oodaNameI18n" label="感知行为名称（中文）">
                    <a-input v-model:value="oodaConfig.oodaNameI18n" />
                </a-form-item>
                <a-form-item name="oodaUsageFilter" label="感知行为过滤">
                    <a-select ref="select" v-model:value="oodaConfig.oodaUsageFilter" style="width: 300px">
                        <a-select-option :value="0">[0](UNDEFINED)未定义</a-select-option>
                        <a-select-option :value="1">[1](ECHOSENSE)回波</a-select-option>
                        <a-select-option :value="2">[2](INTFERNCE)干扰</a-select-option>
                        <a-select-option :value="3">[3](SUPRESSOR)压制</a-select-option>
                        <a-select-option :value="4">[4](LASERBURN)激光烧蚀</a-select-option>
                        <a-select-option :value="5">[5](VIBRATION)振动</a-select-option>
                        <a-select-option :value="6">[6](MCRWVBURN)微波烧蚀</a-select-option>
                        <a-select-option :value="7">[7](SHOCKWAVE)激波</a-select-option>
                        <a-select-option :value="8">[8](DETECTION)感知</a-select-option>
                        <a-select-option :value="9">[9](EXPLOSION)爆炸</a-select-option>
                        <a-select-option :value="253">[253](SPACEOVLP)空间覆盖</a-select-option>
                        <a-select-option :value="254">[254](__COMM___)通信</a-select-option>
                        <a-select-option :value="255">[255](_INFRARED)红外辐射</a-select-option>
                    </a-select>
                </a-form-item>
                <a-form-item name="scriptLang" label="感知行为执行脚本语言">
                    <a-select ref="select" v-model:value="oodaConfig.scriptLang" style="width: 300px" @change="handleChange">
                        <a-select-option :value="0">GaeaScript</a-select-option>
                        <!-- <a-select-option :value="1">lua</a-select-option>
                        <a-select-option :value="2">python</a-select-option> -->
                    </a-select>
                </a-form-item>
                <a-form-item label="感知行为描述">
                    <a-textarea v-model:value="oodaConfig.oodaDesc" placeholder="请输入感知行为描述" />
                </a-form-item>
                <a-form-item label="感知行为版本">
                <a-input v-model:value="oodaConfig.oodaVersion" />
                </a-form-item>
                <a-form-item label="感知行为执行脚本">
                    <GaeaScript2Editor 
                        ref="editorRef" 
                        v-model="oodaConfig.oodaScriptList" 
                        :form-data="oodaConfig" 
                        :check-type="'ooda'"
                        :height="'400px'"
                        @change="codeValue"
                    />
                </a-form-item>
            </a-form>
        </a-drawer>
    </div>
</template>

<script setup>
import { ref,toRefs,onMounted,defineEmits,defineProps} from "vue" 
import { useI18n } from "vue-i18n";
import { useRoute } from 'vue-router';
import deepCopy from '/public/js/deepCopy.js';//深拷贝
import { message } from 'ant-design-vue';
import GaeaScript2Editor from '../../GS2/GaeaScript2Editor.vue'
import {updateOODAData,saveOODAData,getOODAById} from '../../../utils/api'
const { t } = useI18n();
const formRef = ref()
const route = useRoute()
let statusType = route.query.status
const emit = defineEmits(['closeDrawerForm','saveMenu'])
const props = defineProps({
    oodaConfig: {
        type: Object,
        default: () => {}
    },
    isOODAofAxns: {type: Number}
});
let oodaConfig = toRefs(props).oodaConfig
const isOODAofAxns = toRefs(props).isOODAofAxns

//ooda表单rules
let oodaConfigRules = {
  oodaActivated: [
    {
      required: true,
      message: t('message.pleaseEnter') + '感知行为是否激活',
      trigger: 'blur',
    },
  ],
  oodaUsageFilter: [
    {
      required: true,
      message: t('message.pleaseChoose') + '感知行为用途过滤',
      trigger: 'change',
    },
  ],
  scriptLang: [
    {
      required: true,
      message: t('message.pleaseEnter') + '感知行为脚本语言',
      trigger: 'change',
    },
  ],
  oodaNameI18n: [
    {
      required: true,
      message: t('message.pleaseEnter') + '感知行为名称（中文）',
      trigger: 'blur',
    },
  ],
  oodaName: [
    {
      required: true,
      message: t('message.pleaseEnter') + '感知行为名称',
      trigger: 'blur',
    },
  ]
}
onMounted(()=>{

})
//关闭抽屉
const closeDrawer = () =>{
    isOODAofAxns.value = 0
    emit('closeDrawerForm')
}
const codeValue = (e) => {
    oodaConfig.value.oodaScriptList = e
}
//保存
const onSubmit = () =>{
    let varData = deepCopy(oodaConfig.value)
    varData.agentKey = route.query.agentKey
    if (varData.oodaScriptList) {
        // 根据\n分割oodaScriptList为数组
        varData.oodaScript = varData.oodaScriptList.split('\n')
    } else {
        varData.oodaScriptList = {}
    }

    formRef.value.validate().then(() => {
        if (varData.scriptId == '' || !varData.scriptId) {
            saveOODAData(varData).then(res => {
            if (res.code == 200) {
                message.success('保存成功')
                OODAbyId(res.data.scriptId)
                emit('saveMenu','10')                
                
            }else{
                if(res.data.errors) {
                    const resultString = res.data.errors
                    .map(item => JSON.stringify(item)) // 或者使用模板字符串：`${item.name}, ${item.property1}, ${item.property2}`
                    .join('\n'); // 每个对象的字符串用换行符分隔

                    message.error(resultString)
                }else{
                    message.error(res.message)
                }
            }
            })
        } else {
            updateOODAData(varData).then(res => {
            if (res.code == 200) {
                message.success('修改成功')
                emit('saveMenu','10')
            }else{
                if(res.data.errors) {
                    const resultString = res.data.errors
                    .map(item => JSON.stringify(item)) // 或者使用模板字符串：`${item.name}, ${item.property1}, ${item.property2}`
                    .join('\n'); // 每个对象的字符串用换行符分隔

                    message.error(resultString)
                }else{
                    message.error(res.message)
                }
            }
            })
        }
    })
    .catch(error => {
        message.error('请检查必填项!')
    });
}

const OODAbyId = async (id) =>{
    let res= await getOODAById({agentKey: route.query.agentKey,oodaId: id})
    if(res.code == 200) {
        oodaConfig.value.scriptId = res.data.scriptId
    }
}


</script>

<style scoped>

</style>