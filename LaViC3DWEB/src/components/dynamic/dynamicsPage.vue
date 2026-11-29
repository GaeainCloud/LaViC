<template>
  <div class="w-full">
    <div class="daisy-form mt-5" name="basic" autocomplete="off">
        <div class="daisy-form-control mb-4">
            <label class="daisy-label">
                <span class="daisy-label-text">动力学关键字</span>
            </label>
            <input type="text" placeholder="请输入动力学关键字" v-model="dynamicsConfig.dynKeyword" class="daisy-input daisy-input-bordered w-full" />
        </div>
        <div class="daisy-form-control mb-4">
            <label class="daisy-label">
                <span class="daisy-label-text">动力学插件名称</span>
            </label>
            <select 
                v-model="dynamicsConfig.dynPluginName"
                class="daisy-select daisy-select-bordered w-full"
                @focus="dynPluginFocus"
                @change="dynPluginChange(dynamicsConfig.dynPluginName,dynamicsConfig)"
            >
                <option value="" disabled>请选择动力学插件名称</option>
                <option v-for="item in dynPluginOptions" :key="item.value" :value="item.value">
                    {{ item.label }}
                </option>
            </select>
        </div>
        <div class="daisy-form-control mb-4">
            <label class="daisy-label">
                <span class="daisy-label-text">动力学是否为默认</span>
            </label>
            <div class="daisy-form-control">
                <label class="daisy-label cursor-pointer">
                    <span class="daisy-label-text mr-2">否</span> 
                    <input type="checkbox" v-model="dynamicsConfig.dynAsDefault" class="daisy-toggle daisy-toggle-primary" /> 
                    <span class="daisy-label-text ml-2">是</span>
                </label>
            </div>
        </div>
        <div class="daisy-form-control mb-4">
            <label class="daisy-label">
                <span class="daisy-label-text">动力学配置（pluginSettings）</span>
            </label>
            <textarea placeholder="请输入动力学配置" rows="6" v-model="dynamicsConfig.dynSettings" class="daisy-textarea daisy-textarea-bordered w-full"></textarea>
        </div>
    </div>
  </div>
</template>

<script setup>
import {ref, reactive, watch, onMounted, defineProps, defineExpose} from "vue"
import {getPluginByType} from '../../utils/cesium.js'

const props = defineProps({
    dynamicsData: {
        type: Object,
        default: () => {}
    },
});

// 创建本地响应式副本，避免直接使用props
const dynamicsConfig = reactive({
    dynKeyword: props.dynamicsData.dynKeyword || '',
    dynPluginName: props.dynamicsData.dynPluginName || '',
    dynAsDefault: props.dynamicsData.dynAsDefault || false,
    // dynSettings 以字符串形式存储，直接显示选中插件的 pluginSettings
    dynSettings: (() => {
        const raw = props.dynamicsData.dynSettings;
        if (raw === undefined || raw === null) return '';
        if (typeof raw === 'string') return raw;
        try {
            return JSON.stringify(raw, null, 2);
        } catch (e) {
            return '';
        }
    })()
})

// 监听本地数据变化，同步到原始数据
watch(dynamicsConfig, (newVal) => {
    // 将 dynSettings 作为字符串同步到原始数据，便于存储与回显
    const cloned = { ...newVal };
    Object.assign(props.dynamicsData, cloned)
}, { deep: true })

//想要暴露的方法
defineExpose({});

//生命周期
onMounted(() => {
  // 初始化加载插件选项，避免下拉未聚焦时列表为空导致无法回显
  dynPluginFocus();
})

//函数区域

const dynPluginOptions = ref([])
// 规范化已保存的插件名称，确保能正确匹配和回显
const normalizeDynPluginName = () => {
    if (!dynamicsConfig.dynPluginName || dynPluginOptions.value.length === 0) {
        console.log('No dynPluginName or empty options, skipping normalization');
        return;
    }

    console.log('Normalizing dynPluginName:', dynamicsConfig.dynPluginName);
    console.log('Available options:', dynPluginOptions.value);

    // 1) 直接匹配 value
    const exactMatch = dynPluginOptions.value.find(o => o.value === dynamicsConfig.dynPluginName);
    if (exactMatch) {
        console.log('Found exact match:', exactMatch);
        dynamicsConfig.dynSettings = JSON.stringify(exactMatch.data || {}, null, 2);
        return;
    }

    // 2) 尝试解析已保存的 dynSettings 来获取更多匹配信息
    let savedCfg = {};
    try {
        if (dynamicsConfig.dynSettings) {
            savedCfg = JSON.parse(dynamicsConfig.dynSettings);
        }
    } catch (e) {
        console.warn('Failed to parse dynSettings:', e);
    }

    // 构建候选匹配值列表
    const candidates = [
        dynamicsConfig.dynPluginName,
        savedCfg.pluginName,
        savedCfg.pluginNote,
        savedCfg.pluginNoteI18n
    ].filter(Boolean);

    console.log('Matching candidates:', candidates);

    // 3) 按插件名称匹配（包括data中的pluginName）
    const byPluginName = dynPluginOptions.value.find(o => {
        const dataPluginName = o.data?.pluginName;
        return candidates.includes(dataPluginName) || candidates.includes(o.value);
    });
    if (byPluginName) {
        console.log('Found match by plugin name:', byPluginName);
        dynamicsConfig.dynPluginName = byPluginName.value;
        dynamicsConfig.dynSettings = JSON.stringify(byPluginName.data || {}, null, 2);
        return;
    }

    // 4) 按签名匹配
    if (savedCfg.pluginSignature) {
        const bySig = dynPluginOptions.value.find(o => o.signature === savedCfg.pluginSignature);
        if (bySig) {
            console.log('Found match by signature:', bySig);
            dynamicsConfig.dynPluginName = bySig.value;
            dynamicsConfig.dynSettings = JSON.stringify(bySig.data || {}, null, 2);
            return;
        }
    }

    // 5) 按注释匹配
    const byNote = dynPluginOptions.value.find(o => {
        const note = o.data?.pluginNote;
        const noteI18n = o.data?.pluginNoteI18n;
        return candidates.includes(note) || candidates.includes(noteI18n);
    });
    if (byNote) {
        console.log('Found match by note:', byNote);
        dynamicsConfig.dynPluginName = byNote.value;
        dynamicsConfig.dynSettings = JSON.stringify(byNote.data || {}, null, 2);
        return;
    }

    // 6) 模糊匹配：label包含
    const byLabel = dynPluginOptions.value.find(o => 
        candidates.some(c => c && o.label && o.label.includes(c))
    );
    if (byLabel) {
        console.log('Found fuzzy match by label:', byLabel);
        dynamicsConfig.dynPluginName = byLabel.value;
        dynamicsConfig.dynSettings = JSON.stringify(byLabel.data || {}, null, 2);
        return;
    }

    console.warn('No match found for dynPluginName:', dynamicsConfig.dynPluginName);
    console.warn('Consider checking if the plugin still exists or if the name has changed');
}
// 获取动态插件，lib开头或foo结尾的都不显示
const dynPluginFocus = () => {
    getPluginByType({ pluginType: 'dynamics', pageNum: 1, pageSize: 999, pluginName: '' }).then(res => {
        if (res.code === 200) {
            console.log('getPluginByType response:', res.data); // 调试日志
            const pluginList = res.data?.content || res.data || [];
            dynPluginOptions.value = pluginList
                // 过滤内部插件，但保留当前已选中的插件以确保能正确回显
                .filter(e => (!e.pluginName?.startsWith('lib') && !e.pluginName?.endsWith('foo')) || e.pluginName === dynamicsConfig.dynPluginName)
                .map(e => {
                    // 安全地访问插件配置信息，优先使用pluginObjectSetting
                    const pluginNote = e.pluginObjectSetting?.pluginNote || e.pluginSettings?.pluginNote;
                    const pluginNoteI18n = e.pluginObjectSetting?.pluginNoteI18n || e.pluginSettings?.pluginNoteI18n;
                    const pluginSignature = e.pluginObjectSetting?.pluginSignature || e.pluginSettings?.pluginSignature;

                    // 构建显示标签
                    let label = e.pluginName || '';
                    if (pluginNote) {
                        label += ` (${pluginNote})`;
                    }
                    if (pluginNoteI18n) {
                        label += ` [${pluginNoteI18n}]`;
                    }
                    
                    // 如果没有pluginName，使用备用显示
                    if (!e.pluginName) {
                        label = pluginNote || pluginNoteI18n || (pluginSignature ? `[${pluginSignature}]` : 'Unknown Plugin');
                    }

                    return {
                        value: e.pluginName || pluginSignature || pluginNote || `plugin_${Date.now()}`,
                        label: label,
                        data: e.pluginObjectSetting || e.pluginSettings || {},
                        signature: pluginSignature,
                        originalPlugin: e // 保存原始插件数据用于调试
                    };
                });
            
            console.log('Processed dynPluginOptions:', dynPluginOptions.value); // 调试日志
            
            // 在选项加载完成后，尝试规范化已保存的插件名称
            normalizeDynPluginName();
        }
    }).catch(err => {
        console.error('Failed to load dynamics plugins:', err);
    });
}
// 动态插件改变
const dynPluginChange = (value,data) =>{
    if(!value) {
        data.dynSettings = ''
        return
    }
    const selectedItem = dynPluginOptions.value.find(item => item.value === value);
    data.dynSettings = JSON.stringify(selectedItem?.data || {},null,2)
}
</script>

<style lang="scss" scoped></style>
