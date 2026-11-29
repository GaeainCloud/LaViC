<template>
    <div>
         <div style="position: relative;">
        <div style="position: absolute; top: 10px; left: 10px; z-index: 1;">
            <a-button type="primary" class="buttonIcon" @click="DrawPoint" ><img src="/public/img/icon/drop.png" alt="标记点" style="height: 100%;" /></a-button>
            <a-button type="primary" class="buttonIcon" @click="DrawLine"><img src="/public/img/icon/line.png" alt="绘制线" style="height: 100%;" /></a-button>
            <a-button type="primary" class="buttonIcon" @click="DrawRectangle"><img src="/public/img/icon/rect.png" alt="绘制矩形" style="height: 100%;" /></a-button>
            <a-button type="primary" class="buttonIcon" @click="DrawCircle"><img src="/public/img/icon/circle.png" alt="绘制圆" style="height: 100%;" /></a-button>
            <a-button type="primary" danger class="buttonIcon" @click="removeDraw"><img src="/public/img/icon/broom.png" alt="清除" style="height: 100%;" /></a-button>
        </div>
        </div>
        <div>
            <div id="cesiumMap" style="position: absolute; top: 0; left: 0; width: 100%; height: 100%;"></div>

        </div>
    </div>
   
</template>

<script setup>
import { ref,onMounted } from "vue" 
import * as Cesium from "cesium"
import Draw from '/public/js/drawMap.js'
let draw
let viewer
onMounted(()=>{
    initMap()
})

const initMap = () =>{
    Cesium.Ion.defaultAccessToken = window.cesiumIonGeoRegionToken || ''
    viewer = new Cesium.Viewer("cesiumMap",{
        baseLayerPicker: false, // 隐藏底图切换选项
        sceneModePicker: false, // 隐藏场景模式切换选项
        timeline: false, // 隐藏时间线
        animation: false, // 隐藏动画控件
        geocoder: false, // 隐藏地理编码搜索框
        navigationHelpButton: false, // 隐藏导航帮助按钮
        homeButton: false, // 隐藏"View Home"按钮
        fullscreenButton: false,
        baseLayerPicker: false, // 隐藏底图切换选项
        creditContainer: null,   // 禁用底部文字和图标
    });

    // 设置相机视角
    viewer.camera.flyTo({  
        destination: Cesium.Cartesian3.fromDegrees(104.06662721587038,30.665120307771712, 10000.0),
    });
}

//标记点
const DrawPoint = () => {
    draw = new Draw(viewer)  
    draw.drawPoint()
}
//标记线
const DrawLine = () => {
    draw = new Draw(viewer)  
    draw.drawLine()
}
//标记矩形
const DrawRectangle = () => {
    draw = new Draw(viewer)  
    draw.drawRectangle()
}
//标记圆
const DrawCircle = () => {
    draw = new Draw(viewer)  
    draw.drawCircle()
}

//清除绘制
const removeDraw = () => {
    viewer.entities.removeAll()

}


</script>

<style scoped>
.buttonIcon{
    margin-right: 10px;
}
</style>