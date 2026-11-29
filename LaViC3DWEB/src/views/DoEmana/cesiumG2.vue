<template>
  <div class="waypointG2-container">
    <div id="container"></div>
  </div>
</template>

<script setup>
import { onMounted,ref,defineProps, watch } from 'vue';
import { Chart } from '@antv/g2';

const props = defineProps({
  waypoints: {
    type: Array,
    default: () => []
  }
});


const convertToG2Data = (waypoints) => {
  const g2Data = [];
  waypoints.forEach((pointSet,index) => {
    if(pointSet.wps) {
      pointSet.wps.forEach((point) => {
        const [lon, lat, height] = point.wpsCore;
        const longitude = lon !== null ? lon : 0;
        const latitude = lat !== null ? lat : 0;
        const altitude = height !== null ? height : 0;

        g2Data.push({
          x: longitude,
          y: latitude,
          name: `pointLine`+index
        });
      });
    }
    
  });
  return g2Data;
};

let chart
onMounted(() => {
  if (props.waypoints) {
    const convertedData = convertToG2Data(props.waypoints);
    if (convertedData) {
      initG2(convertedData);
    }
  }
  // initG2(convertToG2Data(data.value))
});

const initG2 = (data) =>{
  if (!chart) {
    chart = new Chart({
      container: 'container',
      autoFit: true,
      theme: 'classicDark',
      height: 600, // 设置高度
    });

    chart
      .data(data)
      .encode('x', 'x')
      .encode('y', 'y')
      .encode('color', 'name')
      .scale('x', { alias: '经度' })
      .scale('y', { nice: true, alias: '纬度' })
      .axis('x', { title: '经度', labelFormatter: (d) => d + '°' })
      .axis('y', { title: '纬度',labelFormatter: (d) => d + '°' });

      chart.line().tooltip(false)
      chart.point().encode('fill', 'white').tooltip({
        title: '经纬信息', // 设置悬浮提示标题
      })
      .tooltip(
        (d) => (
          { name: '线', value: d.name }
        )
      )
      .tooltip(
        (d) => (
          { name: '经度', value: d.x }
        )
      )
      .tooltip(
        (d) => (
          { name: '纬度', value: d.y }
        )
      );
  }else{
    chart.changeData(data);
  }

    chart.render();
}

watch(() => props.waypoints, (newValue) => {
  if (newValue) {
    console.log(newValue,'原始数据')
    const convertedData = convertToG2Data(newValue);
    console.log(convertedData,'处理数据')
    if (convertedData) {
      initG2(convertedData);
    }
  }
});
</script>

<style scoped>
#container {
  width: 100%;
  height: 400px; /* Adjust height as needed */
}
.waypointG2-container .ant-form-item .ant-form-item-label > label{
  color: #ccc !important;
}
.ant-form-item .ant-form-item-label > label{
  color: #ccc !important;
}
</style>
