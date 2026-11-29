<template>
  <div>
    <div style="text-align: center;">
    </div>
    <a-tabs>
      <a-tab-pane key="1" tab="通用配置">
        <a-form :rules="domainRules" ref="flmdsRef" :model="domainConfig"
          :label-col="{ style: { width: '190px', } }" name="basic" autocomplete="off">
          <a-form-item name="phyconf" label="物理配置">
            <a-select v-model:value="domainConfig.phyconf" @change="changeEmgwptyOrsndwpty">
              <a-select-option :value="1">电磁波</a-select-option>
              <a-select-option :value="0">机械波</a-select-option>
            </a-select>
          </a-form-item>
          <a-form-item name="mode" label="初始工作模式">
            <a-select v-model:value="domainConfig.mode">
              <a-select-option :value="-999">休眠</a-select-option>
              <a-select-option :value="0">搜索</a-select-option>
              <a-select-option :value="10">粗跟踪</a-select-option>
              <a-select-option :value="11">精跟踪</a-select-option>
              <a-select-option :value="20">失跟处理</a-select-option>
              <a-select-option :value="999">反射回波</a-select-option>
            </a-select>
          </a-form-item>
          <a-form-item name="sensorCorePlugin" label="感知插件名称">
            <a-select v-model:value="domainConfig.sensorCorePlugin" show-search allowClear placeholder="请选择感知插件名称"
              :options="EngineOptions" @focus="EngineFocus"
              @change="sensorPluginChange(domainConfig.sensorCorePlugin, domainConfig)" />
          </a-form-item>
          <a-form-item label="感知插件配置">
            <GaeaScript2Editor
              v-model="domainConfig.sensorCorePluginSettings"
              :form-data="domainConfig"
              :check-type="'gaeascript'"
              :height="'100%'"
              :show-fullscreen="false"
              @change="codeValuedomainSettings"
            />
          </a-form-item>
          <a-form-item>
            <template #label>
              <span>场景放置偏转方位角（°）</span>
              <a-tooltip>
                <template #title>具体的场景配置俯仰方位取值，与具体动力学配置有关</template>
                <span style="cursor:pointer;margin-left: 5px">
                  <InfoCircleTwoTone />
                </span>
              </a-tooltip>
            </template>
            <a-input v-model:value="domainConfig.azimuth" />
          </a-form-item>
          <a-form-item>
            <template #label>
              <span>场景放置偏转俯仰角（°）</span>
              <a-tooltip>
                <template #title>具体的场景配置俯仰方位取值，与具体动力学配置有关</template>
                <span style="cursor:pointer;margin-left: 5px">
                  <InfoCircleTwoTone />
                </span>
              </a-tooltip>
            </template>
            <a-input v-model:value="domainConfig.pitch" />
          </a-form-item>
          <a-form-item label="俯仰张角（°）">
            <a-input-number @blur="changeCirclePitch(domainConfig.dpch, selectedKey)" :min="0" :max="180"
              :step="0.0000001" style="width: 100%;" v-model:value="domainConfig.dpch" />
          </a-form-item>
          <a-form-item label="方位张角（°）">
            <a-input-number :min="0" :max="360" @blur="changeCircleDazm(domainConfig.dazm, selectedKey)"
              :step="0.0000001" style="width: 100%;" v-model:value="domainConfig.dazm" />
          </a-form-item>
          <a-form-item label="感知范围半径（m）">
            <a-input v-model:value="domainConfig.radius" />
          </a-form-item>
          <a-form-item label="感知范围集合ID">
            <a-input disabled v-model:value="domainConfig.fldid" />
          </a-form-item>
          <a-form-item label="调制指纹ID">
            <a-input disabled v-model:value="domainConfig.modsig" />
          </a-form-item>
          <a-form-item style="text-align: right;">
            <a-button type="primary" @click="decoratorVisible = !decoratorVisible">高级设置</a-button>
          </a-form-item>
          <div v-if="decoratorVisible">
            <a-form-item label="感知范围高度差模型">
              <a-select v-model:value="domainConfig.wave_hgtdiff_model">
                <a-select-option :value="1">海拔大于0以上目标域感知范围干涉</a-select-option>
                <a-select-option :value="0">不区分海拔高于0还是低于0，全部干涉</a-select-option>
                <a-select-option :value="-1">海拔小于0以下目标感知范围干涉</a-select-option>
              </a-select>
            </a-form-item>
            <a-form-item label="感知范围高度差函数参数1">
              <a-input v-model:value="domainConfig.wave_hgtdiff_param1" />
            </a-form-item>
            <a-form-item label="感知范围高度差函数参数2">
              <a-input v-model:value="domainConfig.wave_hgtdiff_param2" />
            </a-form-item>
            <a-form-item label="epsln">
              <a-input v-model:value="domainConfig.epsln" />
            </a-form-item>
            <a-form-item label="多少毫秒内停止感知（ms）">
              <a-input v-model:value="domainConfig.stopSensingIn" />
            </a-form-item>
            <a-form-item label="感知范围可复制最大数量">
              <a-input v-model:value="domainConfig.multiplier" />
            </a-form-item>
            <a-form-item label="功率（W）">
              <a-input v-model:value="domainConfig.pwr_watts" />
            </a-form-item>
            <a-form-item label="传播模型">
              <a-select v-model:value="domainConfig.ppgt_mdl" show-search allowClear placeholder="请选择传播模型"
                :options="ppgtOptions" @focus="ppgtFocus" />
            </a-form-item>
            <a-form-item label="增益图">
              <a-select v-model:value="domainConfig.gaingraph" show-search allowClear placeholder="请选择增益图"
                :options="gaingraphOptions" @focus="gaingraphFocus" />
            </a-form-item>
          </div>
        </a-form>
      </a-tab-pane>
      <a-tab-pane key="2" tab="物理配置">
        <physicsConfig :domainConfig="domainConfig"></physicsConfig>
      </a-tab-pane>
    </a-tabs>
  </div>
</template>

<script setup>
import { computed } from 'vue'
import { InfoCircleTwoTone } from '@ant-design/icons-vue'
import GaeaScript2Editor from '../../GS2/GaeaScript2Editor.vue'
import physicsConfig from './physicsConfig.vue'

const props = defineProps({
  domainConfig: { type: Object, required: true },
  domainRules: { type: Object, default: () => ({}) },
  selectedKey: { type: String, default: '' },
  EngineOptions: { type: Array, default: () => [] },
  ppgtOptions: { type: Array, default: () => [] },
  gaingraphOptions: { type: Array, default: () => [] },
  decoratorVis: { type: Boolean, default: false },
  changeEmgwptyOrsndwpty: { type: Function, required: true },
  EngineFocus: { type: Function, required: true },
  sensorPluginChange: { type: Function, required: true },
  codeValuedomainSettings: { type: Function, required: true },
  changeCirclePitch: { type: Function, required: true },
  changeCircleDazm: { type: Function, required: true },
  ppgtFocus: { type: Function, required: true },
  gaingraphFocus: { type: Function, required: true }
})

const emit = defineEmits(['update:decoratorVis'])

const decoratorVisible = computed({
  get: () => props.decoratorVis,
  set: (v) => emit('update:decoratorVis', v)
})
</script>

