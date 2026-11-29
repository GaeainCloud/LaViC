<template>
    <div class="">
        <a-drawer width="40%" :mask="false" title="参数配置" :visible="isOODAofAxns == 7" @close="closeDrawer">
            <template #extra>
                <a-button style="margin-right: 8px" @click="closeDrawer">取消</a-button>
                <a-button v-if="statusType != 'detail'" type="primary" @click="onSubmit">保存</a-button>
            </template>
            <vardefs :vardefsConfig="vardefsConfig"></vardefs>
        </a-drawer>
    </div>
</template>

<script setup>
import { ref, toRefs, onMounted, reactive, defineEmits, defineProps, watch, provide, defineExpose, nextTick } from "vue"
import { useI18n } from "vue-i18n";
import { useRouter, useRoute } from 'vue-router';
import deepCopy from '/public/js/deepCopy.js';//深拷贝
import { PlusOutlined, DownOutlined, ExclamationCircleOutlined } from '@ant-design/icons-vue';
import { message, Modal } from 'ant-design-vue';
import Codemirror from './codeMIrror.vue'
import { getAllVariable, getVariableById, saveVariable, updateVariable,getPluginByType } from '../../../utils/api'
import vardefs from './vardefs.vue'

const route = useRoute()
const router = useRouter()
let statusType = route.query.status
const emit = defineEmits(['closeDrawerForm', 'saveMenu'])
//参数区域
const { t } = useI18n();
//想要暴露的方法
defineExpose({
});

const props = defineProps({
    vardefsData: {
        type: Object,
        default: () => { }
    },
    isOODAofAxns: { type: Number }
});
let vardefsConfig = toRefs(props).vardefsData
const isOODAofAxns = toRefs(props).isOODAofAxns

//生命周期
onMounted(() => {

})

//点击子组件中的取消按钮后，要去调用父组件中的取消按钮
const closeDrawer = () => {
    isOODAofAxns.value = 0
    emit('closeDrawerForm')
}

//点击保存
const onSubmit = () => {
    let varData = deepCopy(vardefsConfig.value)
    varData.agentKey = route.query.agentKey
    if (typeof varData.varSchema === 'string' && varData.varSchema.trim() !== '') {
        try {
            varData.varSchema = JSON.parse(varData.varSchema);
        } catch (e) {
            console.error('JSON解析失败:', e);
            // 处理错误，例如设置为默认对象
            varData.varSchema = {};
        }
    } else if (typeof varData.varSchema !== 'object' || varData.varSchema === null) {
        varData.varSchema = {};
    }
    //判断值是否存在，并且要判断是否是对象，如果是对象判断是否为空对象
    if (varData.varDecoratorSettings && typeof varData.varDecoratorSettings === 'string' && varData.varDecoratorSettings.trim() !== '') {
        try {
            varData.varDecoratorSettings = JSON.parse(varData.varDecoratorSettings);
        } catch (e) {
            varData.varDecoratorSettings = {};
        }
    } else if (typeof varData.varDecoratorSettings !== 'object' || varData.varDecoratorSettings === null) {
        varData.varDecoratorSettings = {};
    }
    if (varData.stdCode == null) {
        varData.stdCode = ''
    }
    if (varData.varSig == '' || !varData.varSig) {
        varData.varSig = varData.varKeyword
        vardefsConfig.value.varSig = varData.varSig
        saveVariable(varData).then(res => {
            if (res.code == 200) {
                message.success('保存成功')
                // loadById(varData.varSig)
                emit('saveMenu', '8',varData.varSig)
                // closeDrawer()
            } else {
                if (res.data.errors) {
                    const resultString = res.data.errors
                        .map(item => JSON.stringify(item)) // 或者使用模板字符串：`${item.name}, ${item.property1}, ${item.property2}`
                        .join('\n'); // 每个对象的字符串用换行符分隔
                    message.error(resultString)
                } else {
                    message.error(res.message)
                }
            }
        })
    } else {
        updateVariable(varData).then(res => {
            if (res.code == 200) {
                message.success('修改成功')
                // loadById(varData.varSig)
                emit('saveMenu', '8')
            } else {
                if (res.data.errors) {
                    const resultString = res.data.errors
                        .map(item => JSON.stringify(item)) // 或者使用模板字符串：`${item.name}, ${item.property1}, ${item.property2}`
                        .join('\n'); // 每个对象的字符串用换行符分隔

                    message.error(resultString)
                } else {
                    message.error(res.message)
                }
            }
        })
    }
}

const loadById = async (keyword) => {
    let res = await getVariableById({ agentKey: route.query.agentKey, varSig: keyword })
    if (res.code == 200) {
        vardefsConfig.value = res.data
    }
}

watch(() => props.isOODAofAxns, (newValue) => {
    isOODAofAxns.value = newValue
    // load()
})
</script>

<style lang="scss" scoped></style>