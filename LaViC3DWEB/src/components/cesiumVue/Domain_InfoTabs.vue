<template>
  <div class="domainInfoClass">
    <div class="text-right mb-4">
      <div class="space-x-2">
        <button class="daisy-btn daisy-btn-sm daisy-btn-outline" title="增益" @click="handleCoordinate('_gain')">
          <RiseOutlined />
        </button>
        <button class="daisy-btn daisy-btn-sm daisy-btn-outline" title="损失增益" @click="handleCoordinate('_loss')">
          <FallOutlined />
        </button>
        <button class="daisy-btn daisy-btn-sm daisy-btn-outline" title="损失后功率" @click="handleCoordinate('_power')">
          <FundOutlined />
        </button>
        <button class="daisy-btn daisy-btn-sm daisy-btn-outline" title="刷新" @click="handleRefresh">
          <SyncOutlined />
        </button>
        <button class="daisy-btn daisy-btn-sm daisy-btn-error daisy-btn-outline" title="清除">
          <DeleteOutlined />
        </button>
      </div>
    </div>
    
    <div class="space-y-4">
      <div class="grid grid-cols-3 gap-4 items-center">
        <div class="flex items-center space-x-2">
          <span class="text-sm font-medium">频率</span>
          <InfoCircleOutlined title="感知波动频率" class="iconClasss" />
        </div>
        <div class="col-span-2">
          <div class="infosTabData">{{ (sceneData.PARAM_wave_freq_mean_sgnfcnt / 1e6).toFixed(2) + ' MHz' }}</div>
        </div>
      </div>
      
      <div class="grid grid-cols-3 gap-4 items-center">
        <div class="flex items-center space-x-2">
          <span class="text-sm font-medium">功率</span>
          <InfoCircleOutlined title="感知波动功率" class="iconClasss" />
        </div>
        <div class="col-span-2">
          <div class="infosTabData">
            <div>{{ sceneData.PARAM_wave_power_in_watts + ' W' }}</div>
          </div>
        </div>
      </div>
      
      <div class="grid grid-cols-3 gap-4 items-center">
        <div class="flex items-center space-x-2">
          <span class="text-sm font-medium">类型/用途</span>
          <InfoCircleOutlined title="感知类型/用途" class="iconClasss" />
        </div>
        <div class="col-span-2">
          <div class="infosTabData">
            <div>{{ PARAM_WAVE_USAGE_MAP[sceneData.PARAM_wave_usage] }}</div>
          </div>
        </div>
      </div>
      
      <div class="grid grid-cols-3 gap-4 items-center">
        <div class="flex items-center space-x-2">
          <span class="text-sm font-medium">感知半径</span>
          <InfoCircleOutlined title="感知最大半径" class="iconClasss" />
        </div>
        <div class="col-span-2">
          <div class="infosTabData">
            <div>{{ sceneData.PARAM_wave_direction_radius + ' m' }}</div>
          </div>
        </div>
      </div>
    </div>
  </div>
</template>

<script setup>
import { ref, onMounted, watch, defineEmits } from 'vue'
import { useStore } from 'vuex';
import { InfoCircleOutlined, SyncOutlined, DeleteOutlined,RiseOutlined,FallOutlined,FundOutlined } from "@ant-design/icons-vue";

const store = useStore();
let emit = defineEmits(['MediaRefresh','MediaCoordinate'])
const PARAM_WAVE_USAGE_MAP = {
  0: '未定义',
  1: '回波感知',
  2: '干扰',
  3: '压制',
  4: '激光烧蚀',
  5: '振动',
  6: '微波烧蚀',
  7: '激波',
  8: '感知',
  9: '爆炸',
  254: '通信',
  255: '红外辐射'
};
let sceneData = ref({})

watch(() => store.getters.getCheckSensorInfoData, (newValue) => {
  sceneData.value = newValue
  // newValue.PARAM_wave_freq_distbtn

}, { deep: true })

onMounted(() => {
  sceneData.value = store.getters.getCheckSensorInfoData
})

//刷新
const handleRefresh = () =>{
  emit('MediaRefresh')
}

//增益
const handleCoordinate = (data) =>{
  emit('MediaCoordinate',data)
}

</script>

<style>

</style>