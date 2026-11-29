<template>
  <div class="map-drop-wrapper" @drop="handleDrop" @dragover.prevent style="height:calc(99% + 50px)">
    <addWaypoints
      ref="innerRef"
      :initPosition="initPosition"
      :isShowLabels="isShowLabels"
      @wayPointsLineData="handleWayPointsLineData"
      @initMapViewer="handleInitMapViewer"
      @linePointData="handleLinePointData"
    />
  </div>
</template>

<script setup>
import { ref } from 'vue'
import addWaypoints from './addWaypoints.vue'

defineProps({
  initPosition: {
    type: Array,
    default: () => []
  },
  isShowLabels: {
    type: Boolean,
    default: true
  }
})

const emit = defineEmits(['wayPointsLineData', 'initMapViewer', 'linePointData', 'drop'])

const innerRef = ref(null)

const handleWayPointsLineData = (...args) => emit('wayPointsLineData', ...args)
const handleInitMapViewer = (...args) => emit('initMapViewer', ...args)
const handleLinePointData = (...args) => emit('linePointData', ...args)

const handleDrop = (event) => emit('drop', event)

const loadWayPoint = (...args) => innerRef.value?.loadWayPoint?.(...args)
const showCheckMap = (...args) => innerRef.value?.showCheckMap?.(...args)

defineExpose({
  loadWayPoint,
  showCheckMap
})
</script>

