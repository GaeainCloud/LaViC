<template>
  <div class="dynamicsPage">
    <a-form :model="dynamicsConfig" :rules="dynamicsRules" style="margin-top: 20px;" :label-col="{style: {width: '160px',}}" name="basic" autocomplete="off">
        <a-form-item name="dynKeyword" :label="$t('message.dynKeyword')">
            <a-input :placeholder="$t('message.pleaseEnter') + $t('message.dynKeyword')" v-model:value="dynamicsConfig.dynKeyword" />
        </a-form-item>
        <a-form-item name="dynPluginName" :label=" $t('message.dynPluginName')">
            <!-- <a-input :placeholder="$t('message.pleaseEnter') + $t('message.dynPluginName')" v-model:value="dynamicsConfig.dynPluginName" /> -->
            <a-select
                v-model:value="dynamicsConfig.dynPluginName"
                show-search
                allowClear
                :placeholder="$t('message.pleaseEnter') + $t('message.dynPluginName')"
                :options="dynPluginOptions"
                @focus="dynPluginFocus"
                @change="dynPluginChange(dynamicsConfig.dynPluginName)"
            />
        </a-form-item>
        <a-form-item name="dynAsDefault" :label="$t('message.dynAsDefault')">
            <a-switch v-model:checked="dynamicsConfig.dynAsDefault" checked-children="是" un-checked-children="否" />
        </a-form-item>
        <a-form-item :label="$t('message.dynSettings')">
            <!-- <a-textarea :placeholder="$t('message.pleaseEnter') + $t('message.dynSettings')" :rows="4" v-model:value="dynamicsConfig.dynSettings" /> -->
            <GaeaScript2Editor 
                ref="editorRef" 
                v-model="dynamicsConfig.dynSettings" 
                :form-data="dynamicsConfig" 
                :check-type="'gaeascript'"
                :height="'400px'"
                :show-fullscreen="false"
                @change="codeValueAxns"
            />
        </a-form-item>
    </a-form>
  </div>
</template>

<script setup>
import {ref,toRefs,onMounted,defineProps,defineExpose,watch} from "vue"
import { useI18n } from "vue-i18n";
// import { message } from 'ant-design-vue';
import {getPluginByType} from '../../../utils/api'
import GaeaScript2Editor from '../../GS2/GaeaScript2Editor.vue'


//参数区域
const { t } = useI18n();

//想要暴露的方法
defineExpose({
});
const props = defineProps({
    dynamicsData: {
        type: Object,
        default: () => {}
    },
});
let dynamicsConfig = toRefs(props).dynamicsData
let dynamicsRules = {
    dynKeyword: [
        {
        required: true,
        message: t('message.pleaseEnter') + t('message.dynKeyword'),
        trigger: 'blur',
        },
    ],
    dynPluginName: [{
        required: true,
        message: t('message.pleaseEnter') + t('message.dynPluginName'),
        trigger: 'change',
    }],
    dynAsDefault: [{
        required: true,
        message: t('message.dynAsDefault'),
        trigger: 'change',
    }]
}

//生命周期
onMounted(() => {
})

//函数区域

const dynPluginOptions = ref([])
// 获取动态插件，lib开头或foo结尾的都不显示
const dynPluginFocus = () => {
    getPluginByType({ pluginType: 'dynamics',pageNum: 1,pageSize: 999,pluginName: ''}).then(res => {
        if (res.code === 200) {
            dynPluginOptions.value = res.data.content
                .filter(e => !e.pluginName.startsWith('lib') && !e.pluginName.endsWith('foo'))
                .map(e => {
                    // 安全地访问 item.pluginObjectSetting.pluginNote
                    const pluginNote = e.pluginObjectSetting?.pluginNote;
                    const pluginNoteI18n = e.pluginObjectSetting?.pluginNoteI18n;

                    let label = '';
                    if (pluginNote) {
                        label += ` (${pluginNote})`; // 如果 pluginNote 存在，则也添加到 label
                    }
                    if (pluginNoteI18n) {
                        label += `(${pluginNoteI18n})`; // 如果 pluginNoteI18n 存在，则添加到 label
                    }
                    label += e.pluginName;
                    // 假设如果 item.pluginObjectSetting 不存在则使用空对象 {}
                    return {
                        value: e.pluginName,
                        label: label,
                        data: e.pluginObjectSetting || {}
                    }
                });
        }
    });
}
// 动态插件改变
const dynPluginChange = (value) => {
    if (!value) {
        dynamicsConfig.value.dynSettings = '{}'
        return
    }
    const selectedItem = dynPluginOptions.value.find(item => item.value === value)
    dynamicsConfig.value.dynSettings = JSON.stringify(selectedItem?.data || {}, null, 2)
}
// 动态设置
const codeValueAxns = (e) => {
    dynamicsConfig.value.dynSettings = e
}


// 监听 dynSettings，仅在类型为对象时转换为字符串；不强制默认 '{}'
watch(() => dynamicsConfig.value && dynamicsConfig.value.dynSettings, (ds) => {
  if (ds === undefined || ds === null) return
  if (typeof ds !== 'string') {
    try {
      dynamicsConfig.value.dynSettings = JSON.stringify(ds, null, 2)
    } catch (err) {
      /* 保持原值，避免误覆盖 */
    }
  }
}, { immediate: true })
</script>

<style lang="scss" scoped></style>
