<template>
  <a-tabs>
    <a-tab-pane key="1" tab="通用参数">
      <a-form ref="formRef" :model="pois" :label-col="{ style: { width: '180px', } }" :rules="poisRule" name="basic"
        autocomplete="off">
        <a-form-item>
          <template #label>
            <span style="color: red;">*</span>
            <span>{{ $t('message.poiKey') }}</span>
          </template>
          <a-input disabled v-model:value="pois.poiKey" />
        </a-form-item>
        <a-form-item name="poiKeyword" :label="$t('message.poiKeyWord')">
          <a-input :placeholder="$t('message.pleaseEnter') + $t('message.poiKeyWord')"
            v-model:value="pois.poiKeyword" @input="validatePOIKeyWord()" />
        </a-form-item>
        <a-form-item name="poiName" :label="$t('message.poiName')">
          <a-input :placeholder="$t('message.pleaseEnter') + $t('message.poiName')"
            @blur="formNameChangeTreeName(pois.poiName)" v-model:value="pois.poiName" />
        </a-form-item>
        <a-form-item name="poiNameI18n" :label="$t('message.poiNameI18n')">
          <a-input :placeholder="$t('message.pleaseEnter') + $t('message.poiNameI18n')" v-model:value="pois.poiName"
            @blur="formNameChangeTreeName(pois.poiName)" />
        </a-form-item>
        <a-form-item :label="$t('message.poiFrame')">
          <a-select ref="select" v-model:value="pois.poiFrame" style="width: 300px">
            <a-select-option :value="1">{{ $t('message.relativeCoordinate') + '(相对于实体中心点的坐标)' }}</a-select-option>
            <a-select-option :value="0">{{ $t('message.absoluteCoordinate') + '(经纬度高)' }}</a-select-option>
          </a-select>
        </a-form-item>
        <a-form-item :label="$t('message.poiLabels')">
          <a-input v-model:value="pois.poiLabels"
            :placeholder="$t('message.pleaseEnter') + $t('message.poiLabels')" />
        </a-form-item>
        <a-form-item label="是否为向量：">
          <a-switch @change="changeDirection" v-model:checked="pois.isPoiDirection" />
        </a-form-item>
        <a-form-item v-if="pois.isPoiDirection" :label="$t('message.poiDirection')">
          <a-input-number :placeholder="$t('message.pleaseEnter') + $t('message.poiDirection')"
            @change="isDirection" style="width:100%;" v-model:value="pois.poiDirection" :min="-1" :max="360" />
        </a-form-item>
        <a-form-item>
          <template #label>
            <span v-if="pois.poiFrame == 1">X</span>
            <span v-else>{{ $t('message.longitude') }}</span>
            <span v-if="pois && pois.longitude !== undefined">{{ pois.longitude >= 0 ? '(°E)' : '(°W)' }}</span>
          </template>
          <a-input-number v-model:value="pois.longitude" @blur="changeWayPointLine(1)" style="width: 100%"
            :min="-180" :max="180" />
        </a-form-item>
        <a-form-item>
          <template #label>
            <span v-if="pois.poiFrame == 1">Y</span>
            <span v-else>{{ $t('message.latitude') }}</span>
            <span v-if="pois && pois.latitude !== undefined">{{ pois.latitude >= 0 ? '(°N)' : '(°S)' }}</span>
          </template>
          <a-input-number v-model:value="pois.latitude" @blur="changeWayPointLine(1)" style="width: 100%" :min="-90"
            :max="90" />
        </a-form-item>
        <a-form-item>
          <template #label>
            <span v-if="pois.poiFrame == 1">Z</span>
            <span v-else>{{ $t('message.height') }}</span>
            <span v-if="pois && pois.height">(m)</span>
          </template>
          <a-input-number v-model:value="pois.height" @blur="changeWayPointLine(1)" style="width: 100%" />
        </a-form-item>
        <div v-if="isCheckPolygenPoint">
          <a-form-item label="选中点经度">
            <a-input @blur="changeWayPointLine(1)" v-model:value="pois.pointLon" />
          </a-form-item>
          <a-form-item label="选中点维度">
            <a-input @blur="changeWayPointLine(2)" v-model:value="pois.pointLat" />
          </a-form-item>
          <a-form-item label="选中点高度">
            <a-input @blur="changeWayPointLine(3)" v-model:value="pois.pointHei" />
          </a-form-item>
        </div>
        <div style="text-align:center;padding-bottom:20px;">
          <a-button @click="clearDraw" style="margin-right:20px;" v-if="pois.isShowClearPOI">清除绘制</a-button>
          <a-button type="primary" @click="drawPoint" v-if="pois.poiDirection < 0"
            :disabled="pois.isShowClearPOI">绘制POI点</a-button>
          <a-button type="primary" @click="drawPoiArrow" v-else-if="pois.poiDirection >= 0"
            :disabled="pois.isShowClearPOI">绘制POI</a-button>
        </div>
      </a-form>
    </a-tab-pane>
    <a-tab-pane key="2" tab="POI参数" force-render>
      <a-button @click="addVardefs(pois.poiVarDefs)" type="primary">添加参数</a-button>
      <div style="border-bottom: 1px solid #f1f1f1;" v-for="(item, index) in pois.poiVarDefs" :key="index">
        <div style="text-align:right;padding-top:10px;">
          <a-popconfirm title="确定要删除吗?" ok-text="确认" cancel-text="取消"
            @confirm="deleteVardefs(pois.poiVarDefs, index)">
            <CloseCircleOutlined style="cursor: pointer;font-size:20px;" />
          </a-popconfirm>
        </div>
        <vardefsVue :vardefsConfig="item" />
      </div>
    </a-tab-pane>
    <a-tab-pane key="3" tab="点或区域">
      <a-upload v-model:file-list="geoJsonListModel" :showUploadList="false" name="file" accept=".geojson"
        :beforeUpload="uploadgeoJsonBefore">
        <a-button type="primary">
          <UploadOutlined></UploadOutlined>
          {{ $t('message.upload') }}
        </a-button>
      </a-upload>
      <a-button v-if="pois.poiGeoJSON.features && pois.poiGeoJSON.features.length > 0"
        @click="cliReomoveGeoJsonData" danger style="margin-left:20px;">清除</a-button>
      <div v-if="pois.poiGeoJSON.features && pois.poiGeoJSON.features.length > 0">
        <a-row style="margin-top: 20px;"
          v-for="(item, index) in poiCoordinateList" :key="index" :gutter="10">
          <a-col :span="8">
            <a-input-number style="width:100%;" v-model:value="item[0]" />
          </a-col>
          <a-col :span="8">
            <a-input-number style="width:100%;" v-model:value="item[1]" />
          </a-col>
          <a-col :span="8">
            <a-input-number style="width:100%;" v-model:value="item[2]" />
          </a-col>
        </a-row>
      </div>
    </a-tab-pane>
  </a-tabs>
</template>

<script setup>
import { CloseCircleOutlined, UploadOutlined } from '@ant-design/icons-vue'
import vardefsVue from './vardefs.vue'
import { computed, ref } from 'vue'

const props = defineProps({
  pois: { type: Object, required: true },
  poisRule: { type: Object, default: () => ({}) },
  isCheckPolygenPoint: { type: Boolean, default: false },
  geoJsonList: { type: Array, default: () => [] },
  poiCoordinateList: { type: Array, default: () => [] },
  validatePOIKeyWord: { type: Function, required: true },
  formNameChangeTreeName: { type: Function, required: true },
  changeDirection: { type: Function, required: true },
  isDirection: { type: Function, required: true },
  changeWayPointLine: { type: Function, required: true },
  clearDraw: { type: Function, required: true },
  drawPoint: { type: Function, required: true },
  drawPoiArrow: { type: Function, required: true },
  addVardefs: { type: Function, required: true },
  deleteVardefs: { type: Function, required: true },
  uploadgeoJsonBefore: { type: Function, required: true },
  cliReomoveGeoJsonData: { type: Function, required: true }
})

const emit = defineEmits(['update:geoJsonList'])

const formRef = ref(null)

const geoJsonListModel = computed({
  get: () => props.geoJsonList,
  set: (v) => emit('update:geoJsonList', v)
})

defineExpose({
  validateFields: (names) => formRef.value?.validateFields(names)
})
</script>
