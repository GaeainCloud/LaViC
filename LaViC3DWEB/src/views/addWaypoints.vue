<template>
  <div class="addWaypoints">
    <div id='cesiumContainer'>
        <div  style="position: absolute;top: 20px;right: 20px;z-index: 99;">
            <a-button v-if="isShowClear && drawList.length > 0" style="margin-right: 20px;" @click="clearDraw" danger>重新绘制</a-button>
            <a-button style="margin-left: 10px;" @click="showCheckMap(item.type)" v-for="item in drawList" :disabled="isreset" >{{ item.name }}</a-button>
        </div>
    </div>
  </div>    
</template>

<script setup>
import {onMounted,ref,reactive,defineEmits,defineProps,watch,provide,defineExpose,nextTick } from "vue"
import { Viewer } from 'cesium';
import  Draw from '/public/js/drawMap.js'
import { useRouter, useRoute } from 'vue-router';
import { message,Modal  } from 'ant-design-vue';

    const route = useRoute()
    var viewer
    let fenceId = sessionStorage.getItem('fenceId') || false
    let draw
    let isreset = ref(false)
    let isShowClear = ref(false)
    let drawList = ref([])
    
    const emits = defineEmits(['wayPointsLineData','linePointData','clearWaypoint','initMapViewer'])
    const props = defineProps({
        isShowClear: {
            type: Boolean,
        },
        drawList: {
            type: Array,
            default: () => []
        }
    });
    drawList.value = props.drawList
    watch(props.isShowClear, (newValue, oldValue) => {
        isShowClear.value = newValue
    });
    onMounted(() => {
        nextTick(() => {
            initMap()
        })
    })
    //点击重新绘制
    const clearDraw = () => {
        viewer.entities.removeAll()
        // draw.removeEntity()
        isShowClear.value = false
        isreset.value = false
        draw = null
        emits('clearWaypoint');
    }
    // 定义绘制完成回调函数
  const drawCompleteCallback = (infoDetail,pEntity,lineEntity) => {
    // 在这里处理绘制完成的信息，可以将信息存储到组件的数据中，或者执行其他操作
    console.log('绘制完成:', infoDetail);
    // 这里可以添加你的逻辑，例如保存数据到组件的数据对象或向父组件传递数据
    // 例如，将信息传递给父组件：
    emits('wayPointsLineData', infoDetail,pEntity,lineEntity);
  };
    //点击开始绘制
    const showCheckMap = (type) => {
        if(draw) {
            isreset.value = true
            return
        }
        isShowClear.value = true
        draw = new Draw(viewer,drawCompleteCallback)  //viewer 初始化的cesium对象
        if(type == 'point') {
            draw.drawPoint()//绘制点
        }else if(type == 'line') {
            draw.drawLine()//绘制线
        }else if(type == 'circle') {
            draw.drawCircle() //圆形区域
        }else if(type == 'rectangle') {
            draw.drawRectangle()  //矩形
        }else if(type == 'polygon') {
            draw.drawPlane() //面
        }
        isreset.value = true
        // draw.removeEntity()//移除选区  鼠标移动到上面 点击清除
    }
    
    //初始化地图
    const initMap =async () => {
        Cesium.Ion.defaultAccessToken = window.cesiumIonToken || ''
        viewer = new Cesium.Viewer('cesiumContainer',{
            baseLayerPicker: false, // 隐藏底图切换选项
            sceneModePicker: false, // 隐藏场景模式切换选项
            timeline: false, // 隐藏时间线
            animation: false, // 隐藏动画控件
            geocoder: false, // 隐藏地理编码搜索框
            navigationHelpButton: false, // 隐藏导航帮助按钮
            homeButton: false, // 隐藏"View Home"按钮
            fullscreenButton: false,
            creditContainer: null,   // 禁用底部文字和图标
            // terrainProvider: Cesium.createWorldTerrain(),

        })
        // const tileset = viewer.scene.primitives.add(
        //     await Cesium.Cesium3DTileset.fromIonAssetId(2275207)
        // );
        // 将相机视图设置为查看地区
        viewer.camera.setView({
            destination: Cesium.Cartesian3.fromDegrees(104.404203,41.591988, 5000),
            orientation: {
            heading: Cesium.Math.toRadians(90),
            pitch: Cesium.Math.toRadians(-50), // 调整俯仰角
            roll: 0.0,
            },
        });
        // viewer.scene.screenSpaceCameraController.maximumZoomDistance = 1500000;
        // 添加事件处理器以在鼠标移动到点上时显示手型光标
        let handler = new Cesium.ScreenSpaceEventHandler(viewer.scene.canvas);
        handler.setInputAction((movement) => {
            const pickedObject = viewer.scene.pick(movement.endPosition);
            if (Cesium.defined(pickedObject) && Cesium.defined(pickedObject.id) && pickedObject.id instanceof Cesium.Entity) {
                const entity = pickedObject.id;
                if (Cesium.defined(entity.point)) {
                    // 当实体是 Entity 并且具有 point 属性时显示手型光标
                    viewer.scene.canvas.style.cursor = "pointer";
                } else {
                    // 恢复默认光标
                    viewer.scene.canvas.style.cursor = "auto";
                }
            } else {
                // 恢复默认光标
                viewer.scene.canvas.style.cursor = "auto";
            }
        }, Cesium.ScreenSpaceEventType.MOUSE_MOVE);

        // 添加事件处理器以在点击点时获取坐标信息
        handler.setInputAction((movement) => {
            const pickedObject = viewer.scene.pick(movement.position);
            if (Cesium.defined(pickedObject) && Cesium.defined(pickedObject.id) && pickedObject.id instanceof Cesium.Entity) {
            // 点击到了一个 Entity
            const entity = pickedObject.id;
            if (entity.position) {
                const position = entity.position.getValue(viewer.clock.currentTime);
                const cartographic = Cesium.Cartographic.fromCartesian(position);
                const lng = Cesium.Math.toDegrees(cartographic.longitude);
                const lat = Cesium.Math.toDegrees(cartographic.latitude);
                const height = cartographic.height;

                // 在这里可以处理获取到的坐标信息，例如显示在页面上
                emits('linePointData', {lng, lat, height});
                // console.log("坐标信息：", lng, lat, height);
                // 这里你可以将坐标信息保存到组件的数据对象，或者执行其他操作
            }
            }
        }, Cesium.ScreenSpaceEventType.LEFT_CLICK);
      
    }
    //父组件回显
    const loadWayPoint = (type) => {
        emits('initMapViewer', viewer,type);
    }
    defineExpose({
        clearDraw,
        showCheckMap,
        loadWayPoint
        // 其他你想要暴露的方法
    });
</script>

<style>
.cesium-viewer-bottom{
    display: none !important;
}
.addWaypoints{
    width:100%;
    height:100%;
}
#cesiumContainer{
    width:100%;
    height: 100%;
    position: relative;
}
</style>
