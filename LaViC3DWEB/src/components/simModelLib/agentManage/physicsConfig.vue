<template>
    <a-form :model="domainConfig" :label-col="{ style: { width: '160px', } }" name="basic" autocomplete="off">
        <a-form-item name="frqusage" >
            <template #label>
                <span style="color: red;">*</span>
                <span>波动用途</span>
            </template>
            <a-select ref="select" v-model:value="domainConfig.frqusage">
                <!-- <a-select-option :value="0">[0](UNDEFINED)未定义</a-select-option> -->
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
        <a-form-item v-if="domainConfig?.phyconf === 0" label="声波属性">
            <a-select v-model:value="domainConfig.sndwpty">
                <a-select-option :value="0">非机械波</a-select-option>
                <a-select-option :value="16">次声波</a-select-option>
                <a-select-option :value="32">可听声波</a-select-option>
                <a-select-option :value="48">超声波</a-select-option>
            </a-select>
        </a-form-item>
        <a-form-item v-else label="电磁波属性">
        <a-select v-model:value="domainConfig.emgwpty">
            <a-select-option :value="0">非电磁波</a-select-option>
            <a-select-option :value="16">γ射线</a-select-option>
            <a-select-option :value="32">X射线</a-select-option>
            <a-select-option :value="48">紫外线</a-select-option>
            <a-select-option :value="64">可见光</a-select-option>
            <a-select-option :value="96">红外线</a-select-option>
            <a-select-option :value="112">微波</a-select-option>
            <a-select-option :value="128">工业电波</a-select-option>
        </a-select>
        </a-form-item>
        <div v-if="domainConfig.emgwpty != 0 || domainConfig.sndwpty != 0">
        <a-form-item label="频率分布">
            <a-select v-model:value="domainConfig.frqdist" show-search allowClear :options="frqdistOptions"
            @focus="frqdistFocus" @change="frqdistChange">
            </a-select>
        </a-form-item>
        <a-form-item label="频率分布设置">
            <GaeaScript2Editor 
                ref="frqDistEditorRef" 
                v-model="domainConfig.frqdistcfg" 
                :form-data="domainConfig" 
                :check-type="'gaeascript'"
                :height="'100%'"
                :show-fullscreen="false"
                @change="codeValueAxns"
            />
        </a-form-item>
        <a-form-item label="频率均值">
            <a-input v-model:value="domainConfig.frqmean" />
        </a-form-item>
        <a-form-item label="频率标差">
            <a-input-number :min="0" :step="0.0000001" style="width: 100%;" v-model:value="domainConfig.frqvarn"
             />
        </a-form-item>
        <a-form-item label="波动量级">
            <a-select v-model:value="domainConfig.wavescale" >
            <a-select-option :value="0">Hz</a-select-option>
            <a-select-option :value="1">kHz</a-select-option>
            <a-select-option :value="2">MHz</a-select-option>
            <a-select-option :value="3">GHz</a-select-option>
            <a-select-option :value="4">THz</a-select-option>
            <a-select-option :value="5">PHz</a-select-option>
            </a-select>
        </a-form-item>
        
        <a-form-item label="波动收发特性">
            <a-select v-model:value="domainConfig.wavesndrcv">
            <a-select-option :value="0">未定义</a-select-option>
            <a-select-option :value="1">发射接收</a-select-option>
            <a-select-option :value="2">只发射</a-select-option>
            <a-select-option :value="3">只接收</a-select-option>
            <a-select-option :value="254">二次回波</a-select-option>
            <a-select-option :value="255">一次回波</a-select-option>
            </a-select>
        </a-form-item>
        <a-form-item label="静默时隙">
            <a-input v-model:value="domainConfig.silencegap" />
        </a-form-item>
        </div>
    </a-form>
</template>

<script setup>
import { ref,onMounted,defineProps,toRefs} from "vue"
import {getPluginByType} from '../../../utils/api'
import GaeaScript2Editor from '../../GS2/GaeaScript2Editor.vue'

//接受父组件传递的参数
const props = defineProps({
    domainConfig: Object,
    phyconf: Number
});

let domainConfig = toRefs(props).domainConfig
let _phyconf = toRefs(props).phyconf
onMounted(() => {
    frqdistFocus()
})

//跳频
const frqdistOptions = ref([])
const frqdistFocus = () => {
  getPluginByType({ pluginType: 'freqhopping' }).then(res => {
    if (res.code === 200) {
      frqdistOptions.value = res.data.content
        .filter(e => !e.pluginName.startsWith('lib') && !e.pluginName.endsWith('foo')) // 过滤掉以 lib 开头或以 foo 结尾的项
        .map(e => {
          // 安全地访问 item.pluginObjectSetting.pluginNote
          const pluginNote = e.pluginObjectSetting?.pluginNote;
          const pluginNoteI18n = e.pluginObjectSetting?.pluginNoteI18n;

          let label = '[' + e.pluginObjectSetting.pluginIndex + ']';
          if (pluginNote) {
            label += ` (${pluginNote})`; // 如果 pluginNote 存在，则也添加到 label
          }
          if (pluginNoteI18n) {
            label += `(${pluginNoteI18n})`; // 如果 pluginNoteI18n 存在，则添加到 label
          }
          label += e.pluginName;
          // 假设如果 item.pluginObjectSetting 不存在则使用空对象 {}
          return {
            value: e.pluginObjectSetting.pluginIndex,
            label: label,
            data: e.pluginObjectSetting
          }
        });
    }
  });
}

const  frqdistChange = (value) =>{
    const selectedItem = frqdistOptions.value.find(item => item.value === value);
    domainConfig.value.frqdistcfg = JSON.stringify(selectedItem.data,null,2)
}
const codeValueAxns = (e) =>{
    domainConfig.value.frqdistcfg = e
}
</script>

<style>

</style>