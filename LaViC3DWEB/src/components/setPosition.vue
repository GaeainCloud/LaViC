<template>
  <div></div>
</template>

<script setup>
import { ref, watchEffect,defineEmits,defineProps,onMounted  } from 'vue';

let isEntityFound = ref(false)
let wayPointViewer = ref(null)
const emit = defineEmits(['positionVis'])
const props = defineProps({
  viewer: {
    type: Object,
    default: null
  }
});

onMounted(()=>{
    wayPointViewer.value = props.viewer
})

let selectedPoint = null;
// 处理左键点击事件
wayPointViewer.value.screenSpaceEventHandler.setInputAction((event) => {
  // 获取点击位置的屏幕坐标
  let screenPosition = event.position;

  // 如果 props.viewer 存在，则继续处理点击事件
  if (wayPointViewer.value) {
    // 将屏幕坐标转换为世界坐标
    let pickedObject = wayPointViewer.value.scene.pick(screenPosition);
    const entities = wayPointViewer.value.entities.values;
    // 检查点击的实体是否在 entities 中
    isEntityFound.value = entities.some(entity => entity.id === pickedObject.id.id);
    if(isEntityFound.value) {
        // if (Cesium.defined(pickedObject) && Cesium.defined(pickedObject.id) && pickedObject.id.point) {
        //     if (selectedPoint) {
        //         wayPointViewer.value.entities.remove(ellipseEntity);
        //         wayPointViewer.value.entities.remove(lineEntity);
        //     }
        // }
    }else{

    }
  }
})

</script>

<style scoped>
/* 添加样式 */
</style>
