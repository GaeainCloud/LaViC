<template>
  <a-form :model="fldmdsConfig" :label-col="{ style: { width: '220px', } }" name="basic"
    :rules="fldmRules" autocomplete="off">
    <div style="text-align: center;">
    </div>
    <a-form-item>
      <template #label>
        <span style="color: red;">*</span>
        <span>感知范围集合Id</span>
      </template>
      <a-input disabled v-model:value="fldmdsConfig.fldmdkey" />
    </a-form-item>
    <a-form-item name="fldmdName" label="感知范围集合名称">
      <a-input v-model:value="fldmdsConfig.fldmdName" />
    </a-form-item>
    <a-form-item name="fldmdNameI18n" label="感知范围集合国际化名称(中文)">
      <a-input v-model:value="fldmdsConfig.fldmdNameI18n" />
    </a-form-item>
    <a-form-item name="fldmdkwd" label="感知范围集合关键字">
      <a-input @input="validatefldmdkwd()" v-model:value="fldmdsConfig.fldmdkwd" />
    </a-form-item>
    <a-form-item label="x轴偏移（m）">
      <a-input @change="changeFldmdPosition(fldmdsConfig.offsetx, fldmdsConfig.offsety, fldmdsConfig.offsetz)"
        v-model:value="fldmdsConfig.offsetx" />
    </a-form-item>
    <a-form-item label="y轴偏移（m）">
      <a-input @change="changeFldmdPosition(fldmdsConfig.offsetx, fldmdsConfig.offsety, fldmdsConfig.offsetz)"
        v-model:value="fldmdsConfig.offsety" />
    </a-form-item>
    <a-form-item label="z轴偏移（m）">
      <a-input @change="changeFldmdPosition(fldmdsConfig.offsetx, fldmdsConfig.offsety, fldmdsConfig.offsetz)"
        v-model:value="fldmdsConfig.offsetz" />
    </a-form-item>
    <a-form-item label="朝向">
      <a-select ref="select" v-model:value="fldmdsConfig.orient" style="width: 300px">
        <a-select-option :value="1">向上</a-select-option>
        <a-select-option :value="0">水平</a-select-option>
        <a-select-option :value="-1">向下</a-select-option>
        <a-select-option :value="2">沿路径</a-select-option>
      </a-select>
    </a-form-item>
    <a-form-item>
      <template #label>
        <span>是否为主动场</span>
        <a-tooltip>
          <template #title>标识感知域主体是否处于主动状态，"是"表示主动发起行为，"否"表示被动响应。</template>
          <span style="cursor:pointer;margin-left: 5px">
            <InfoCircleTwoTone />
          </span>
        </a-tooltip>
      </template>
      <a-radio-group v-model:value="fldmdsConfig.passive">
        <a-radio :value="true">是</a-radio>
        <a-radio :value="false">否</a-radio>
      </a-radio-group>
    </a-form-item>
    <a-form-item label="传感融合单元插件名称">
      <a-select v-model:value="fldmdsConfig.sensorFusionUnit" show-search allowClear placeholder="请选择传感单元"
        :options="fldmdsOptions" @focus="fldmdsFocus"
        @change="fldmdsChange(fldmdsConfig.sensorFusionUnit, fldmdsConfig)" />
    </a-form-item>
    <a-form-item label="传感融合单元插件配置">
      <GaeaScript2Editor
        v-model="fldmdsConfig.sensorFusionUnitSettings"
        :form-data="fldmdsConfig"
        :check-type="'gaeascript'"
        :height="'400px'"
        :show-fullscreen="false"
        @change="codeValuefldmdsConfigSettings"
      />
    </a-form-item>
  </a-form>
</template>

<script setup>
import { InfoCircleTwoTone } from '@ant-design/icons-vue'
import GaeaScript2Editor from '../../GS2/GaeaScript2Editor.vue'

defineProps({
  fldmdsConfig: { type: Object, required: true },
  fldmRules: { type: Object, default: () => ({}) },
  fldmdsOptions: { type: Array, default: () => [] },
  validatefldmdkwd: { type: Function, required: true },
  changeFldmdPosition: { type: Function, required: true },
  fldmdsFocus: { type: Function, required: true },
  fldmdsChange: { type: Function, required: true },
  codeValuefldmdsConfigSettings: { type: Function, required: true }
})
</script>

