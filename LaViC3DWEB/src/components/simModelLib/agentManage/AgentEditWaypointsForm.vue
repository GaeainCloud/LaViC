<template>
  <a-tabs>
    <a-tab-pane key="1" tab="通用参数">
      <a-form :model="wayPonintsDataConfig" ref="waypointsRef" :rules="wayPonintsDataConfigRules"
        style="margin-top: 20px;" :label-col="{ style: { width: '170px', } }" name="basic" autocomplete="off">
        <a-form-item label="任务路径key">
          <a-input disabled v-model:value="wayPonintsDataConfig.wpsKey" />
        </a-form-item>

        <a-form-item name="wpsKeyword" label="任务路径点关键字">
          <a-input @input="validatewpsKeyword()" v-model:value="wayPonintsDataConfig.wpsKeyword" />
        </a-form-item>
        <a-form-item label="任务路径来源AgentId">
          <a-input disabled v-model:value="wayPonintsDataConfig.wpsSourceAgentId" />
        </a-form-item>
        <a-form-item>
          <a-button type="primary" @click="waypointsAdvancedVisible = !waypointsAdvancedVisible">高级设置</a-button>
        </a-form-item>
        <div v-if="waypointsAdvancedVisible">
          <a-form-item label="任务路径点序列用途">
            <a-input v-model:value="wayPonintsDataConfig.wpsUsage" />
          </a-form-item>
          <a-form-item label="生成任务路径消耗的时间">
            <a-input v-model:value="wayPonintsDataConfig.wpsGenTimeConsumed" />
          </a-form-item>
          <a-form-item label="任务路径点坐标参考">
            <a-select v-model:value="wayPonintsDataConfig.wpsFrame" style="width: 120px">
              <a-select-option :value="0">经纬度数据</a-select-option>
              <a-select-option :value="1">笛卡尔坐标数据</a-select-option>
            </a-select>
          </a-form-item>
        </div>
      </a-form>
    </a-tab-pane>
    <a-tab-pane key="2" tab="路径点设置">
      <div style="margin-bottom: 16px; padding: 12px; background-color: #f6ffed; border: 1px solid #b7eb8f; border-radius: 4px;">
        <span style="color: #52c41a; font-weight: 500;">
          <i class="fas fa-info-circle" style="margin-right: 8px;"></i>
          此处显示默认路径。如需修改任务路径点，请在对应的想定中点击某个实例进行路径的修改。
        </span>
      </div>
      <a-table :columns="wayPointClounms" :data-source="wayPonintsDataConfig.wps" class="table" :pagination="false">
        <template v-slot:bodyCell="{ column, record, index }">
          <template v-if="column.key === 'referenceHei'">
            <a-select @change="changeWayPointLine(4, record.pointReferenceHei, index)"
              v-model:value="record.pointReferenceHei" style="width: 120px" :disabled="wayPonintsDataConfig.isFormDisabled">
              <a-select-option :value="0">参考海面</a-select-option>
              <a-select-option :value="1">参考地面</a-select-option>
            </a-select>
          </template>

          <template v-else-if="column.key === 'latitude'">
            <a-input @blur="changeWayPointLine(2, record.latitude, index)" v-model:value="record.latitude" :disabled="wayPonintsDataConfig.isFormDisabled" />
          </template>

          <template v-else-if="column.key === 'height'">
            <a-input @blur="changeWayPointLine(3, record.height, index)" v-model:value="record.height" :disabled="wayPonintsDataConfig.isFormDisabled" />
          </template>

          <template v-else-if="column.key === 'longitude'">
            <a-input @blur="changeWayPointLine(1, record.longitude, index)" v-model:value="record.longitude" :disabled="wayPonintsDataConfig.isFormDisabled" />
          </template>
        </template>
      </a-table>
      <div style="text-align:center;padding:20px 0;position:relative">
        <a-button type="primary" @click="drawLine" :disabled="wayPonintsDataConfig.isShowClear || wayPonintsDataConfig.isFormDisabled"
          style="margin-right:20px;">绘制任务路径</a-button>
        <a-button type="primary" @click="drawPoint(1)" :disabled="wayPonintsDataConfig.isShowClear || wayPonintsDataConfig.isFormDisabled"
          style="margin-right:20px;">绘制不动点</a-button>
      </div>
    </a-tab-pane>
    <a-tab-pane key="3" tab="路径生成">
      <a-form :model="wayPonintsDataConfig" :rules="wayPonintsDataConfigRules" style="margin-top: 20px;"
        :label-col="{ style: { width: '150px', } }" name="basic" autocomplete="off">
        <a-form-item label="约束POIs">
          <a-input v-model:value="wayPonintsDataConfig.wpsGenPOIs" />
        </a-form-item>
        <a-form-item label="约束围栏">
          <a-input v-model:value="wayPonintsDataConfig.wpsGenFences" />
        </a-form-item>
        <a-form-item label="路径生成器">
          <a-select v-model:value="wayPonintsDataConfig.wpsPathPlanner" show-search allowClear
            placeholder="请选择路径生成器" :options="pathOptions" @focus="pathFocus"
            @change="wayPonintsChange(wayPonintsDataConfig.wpsPathPlanner, wayPonintsDataConfig)" />
        </a-form-item>
        <a-form-item label="路径生成配置">
          <GaeaScript2Editor
            v-model="wayPonintsDataConfig.wpsPathPlannerSettings"
            :form-data="wayPonintsDataConfig"
            :check-type="'gaeascript'"
            :height="'400px'"
            :show-fullscreen="false"
            @change="codeValuewayPonintsSettings"
          />
        </a-form-item>
      </a-form>
    </a-tab-pane>
    <a-tab-pane tab="自然语言描述">
      <a-form :model="wayPonintsDataConfig" :rules="wayPonintsDataConfigRules" style="margin-top: 20px;"
        :label-col="{ style: { width: '170px', } }">
        <a-form-item label="任务路径点自然语言描述">
          <a-input v-model:value="wayPonintsDataConfig.wpsTalk" />
        </a-form-item>
      </a-form>
    </a-tab-pane>
  </a-tabs>
</template>

<script setup>
import { computed, ref } from 'vue'
import GaeaScript2Editor from '../../GS2/GaeaScript2Editor.vue'

const props = defineProps({
  wayPonintsDataConfig: { type: Object, required: true },
  wayPonintsDataConfigRules: { type: Object, default: () => ({}) },
  wayPonintVis: { type: Boolean, default: false },
  wayPointClounms: { type: Array, default: () => [] },
  validatewpsKeyword: { type: Function, required: true },
  changeWayPointLine: { type: Function, required: true },
  drawLine: { type: Function, required: true },
  drawPoint: { type: Function, required: true },
  pathOptions: { type: Array, default: () => [] },
  pathFocus: { type: Function, required: true },
  wayPonintsChange: { type: Function, required: true },
  codeValuewayPonintsSettings: { type: Function, required: true }
})

const emit = defineEmits(['update:wayPonintVis'])

const waypointsRef = ref(null)

const waypointsAdvancedVisible = computed({
  get: () => props.wayPonintVis,
  set: (v) => emit('update:wayPonintVis', v)
})

defineExpose({
  validateFields: (names) => waypointsRef.value?.validateFields(names)
})
</script>
