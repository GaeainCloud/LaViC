<template>
    <div class="cesiumWaypoint-container" >
        <a-table :loading="loading" :dataSource="dataSource" :columns="columns"  :pagination="false" >
            <template v-slot:bodyCell="{ column, record }">
                <template v-if="column.key === 'active'">
                    <a-switch v-model:checked="record.active" checked-children="开" un-checked-children="关" @change="handleOk(record)"/>
                </template>
                <template  v-if="column.key === 'operation'">
                    <a-button @click="edirInsParam('编辑',record)" type="link">编辑</a-button>
                </template>
            </template>
        </a-table>
        <div id="waypointContainer" class="cesium-container">
            <a-tree
                class="cesiumTree"
                v-model:selectedKeys="selectedKeys"
                show-line
                :tree-data="treeData"
                @select="CesiumWaypointSelect"
            >
                <template #switcherIcon="{ switcherCls }"><down-outlined :class="switcherCls" /></template>
            </a-tree>
        </div>
        <a-modal v-model:open="showWayLine" title="路径参数" @ok="handleOk">
          <a-form  ref="formRef" :rules="rules" :model="formState" :label-col="{ span: 6 }" :wrapper-col="{ span: 16 }" style="margin-top: 20px;" >
                <a-form-item label="是否激活">
                    <a-switch v-model:checked="formState.active" checked-children="开" un-checked-children="关" />
                </a-form-item>
                <a-form-item label="采样分布">
                    <a-select
                        ref="select"
                        v-model:value="formState.samplingDist"
                        placeholder="请选择采样分布"
                        >
                        <a-select-option value="BySamplingMethod">BySamplingMethod</a-select-option>
                        <a-select-option value="ByUniformDist">ByUniformDist</a-select-option>
                        <a-select-option value="ByNormalDist">ByNormalDist</a-select-option>
                    </a-select>
                </a-form-item>
            </a-form>
        </a-modal>
    </div>
</template>

<script setup>
import { ref,onMounted,defineProps, watch,onUnmounted, toRefs } from "vue" 
import {DownOutlined} from '@ant-design/icons-vue'
import {updateInputVar,getWpkIndex} from '../../utils/cesium'
import { message } from 'ant-design-vue'
const viewer = ref()
const loading = ref(false)
const dataSource = ref([])
const selectedKeys = ref([]);
const treeData = ref([])
const showWayLine = ref(false)
const props = defineProps({
  waypoints: {
    type: Array,
    default: () => []
  },
  paramSelection: {
    type: Object,
    default: () => {}
  }
});
const paramSelection = toRefs(props).paramSelection
const columns = [
    {
        title: '智能体参数类型',
        dataIndex: 'agentVarType',
        key: 'agentVarType',
        align: "center",
    },
    // {
    //     title: '参数名称',
    //     dataIndex: 'paramName',
    //     key: 'paramName',
    //     align: "center",
    // },
    // {
    //     title: '参数路径',
    //     dataIndex: 'paramPath',
    //     key: 'paramPath',
    //     align: "center",
    // },
    {
        title: '是否激活',
        dataIndex: 'active',
        key: 'active',
        align: "center",
    },
    {
        title: '采样下限',
        dataIndex: 'samplingBottom',
        key: 'samplingBottom',
        align: "center",
    },
    {
        title: '采样上限',
        dataIndex: 'samplingTop',
        key: 'samplingTop',
        align: "center",
    },
    {
        title: '采样分布',
        dataIndex: 'samplingDist',
        key: 'samplingDist',
        align: "center",
    },
    {
        title: '操作',
        dataIndex: 'operation',
        key: 'operation',
        align: "center",
    },
]

const formState = ref({
  active: false,
  samplingDist: ''
})

onMounted(()=>{
    load()
    getWayPonintInputVal()
})

const getWayPonintInputVal = () => {
  getWpkIndex({
    agentId: paramSelection.value.agentId,
    doeSig: paramSelection.value.doeSig
  }).then(res => {
    if(res.data) {
      dataSource.value[0] = res.data
    }
  })
}

//点击打开路径编辑弹窗
const edirInsParam = async (type,record) => {
  showWayLine.value = true
  formState.value = record
}

const handleOk = async (record) => {
  if(record.varSelectionSig) {
    formState.value = record
  }
  formState.value.agentId = paramSelection.value.agentId
  formState.value.doeSig = paramSelection.value.doeSig
  let res = await updateInputVar(formState.value)
  if(res.code === 200) {
      message.success('操作成功')
      // load()
  }else{
      message.error(res.data)
  }
}

//初始加载地图
const load = () =>{
    Cesium.Ion.defaultAccessToken = window.cesiumIonToken || ''
    viewer.value = new Cesium.Viewer("waypointContainer", {
        orderIndependentTranslucency: false,
        infoBox: false, //Disable InfoBox widget
        selectionIndicator: false, //Disable selection indicator
        shouldAnimate: true, // Enable animations
        terrain: Cesium.Terrain.fromWorldTerrain(),
        timeline: false, // 隐藏时间轴
        fullscreenButton: false,
        navigationHelpButton: false, // Hide navigation help button
        animation: false,
        geocoder: false,
        homeButton: false,
        sceneModePicker: false,
        baseLayerPicker: false
    });
}

const addWaypoints = (waypointsArray) => {
  // 清除所有实体
  viewer.value.entities.removeAll();
  waypointsArray.forEach((waypoints, index) => {
    if (waypoints.wps) {
      // 将每个点的经纬度转换为 Cesium.Cartesian3
      const positions = waypoints.wps.map(point => {
        const [lon, lat] = point.wpsCore;
        return Cesium.Cartesian3.fromDegrees(lon, lat);
      });

      // 确定线和点的颜色
      const lineColor = index === 0 ? Cesium.Color.RED : Cesium.Color.BLUE;
      const pointColor = index === 0 ? Cesium.Color.YELLOW : Cesium.Color.WHITE;

      // 添加线
      viewer.value.entities.add({
        id: waypoints.wpsKey,
        polyline: {
          positions: positions,
          width: 2,
          material: lineColor
        }
      });

      // 添加点
      waypoints.wps.forEach(point => {
        const [lon, lat] = point.wpsCore;
        viewer.value.entities.add({
          position: Cesium.Cartesian3.fromDegrees(lon, lat),
          name: waypoints.wpsKey,
          point: {
            pixelSize: 5,
            color: pointColor
          }
        });
      });

      // 相机飞到第一条线的第一个点
      if (index === 0 && positions.length > 0) {
        flyToPosition(positions[0]);
      }
    }
  });
};

const flyToPosition = (cartesian) => {
  const cartographic = Cesium.Cartographic.fromCartesian(cartesian);
  viewer.value.camera.flyTo({
    destination: Cesium.Cartesian3.fromRadians(
      cartographic.longitude,
      cartographic.latitude,
      100000 // 高度
    ),
    orientation: {
      heading: Cesium.Math.toRadians(0),
      pitch: Cesium.Math.toRadians(-90),
      roll: Cesium.Math.toRadians(0)
    }
  });
};

const CesiumWaypointSelect = (event) => {
  const selectedEntity = viewer.value.entities.values.find(entity => entity.id === event[0] || entity.name === event[0]);

  if (selectedEntity && selectedEntity.polyline && selectedEntity.polyline.positions) {
    const positions = selectedEntity.polyline.positions.getValue(Cesium.JulianDate.now());
    if (positions.length > 0) {
      flyToPosition(positions[0]); // 飞到第一个点
    }
  }

  viewer.value.entities.values.forEach(entity => {
    const isSelected = entity.id === event[0] || entity.name === event[0];
    const lineColor = isSelected ? Cesium.Color.RED : Cesium.Color.BLUE;
    const pointColor = isSelected ? Cesium.Color.YELLOW : Cesium.Color.WHITE;
    setEntityColor(entity, lineColor, pointColor);
  });
};

const setEntityColor = (entity, lineColor, pointColor) => {
  if (entity.polyline) {
    entity.polyline.material = lineColor;
  }
  if (entity.point) {
    entity.point.color = pointColor;
  }
};


onUnmounted(()=>{
    if (viewer.value) {
        viewer.value.destroy();
    }
})


watch(() => props.waypoints, (newValue) => {
  if (newValue) {
    console.log(newValue)
    if(newValue) {
        
        if(newValue) {
            treeData.value = newValue.map((item, index) => ({
                title: 'waypoint' + index,
                key: item.wpsKey
            }));
        }
        selectedKeys.value = [treeData.value[0].key]
        addWaypoints(newValue)
    } 
  }
});


</script>

<style>
.cesiumWaypoint-container .cesium-container{
    position: relative;
}
.cesiumWaypoint-container .cesium-container .cesiumTree{
    position: absolute;
    z-index: 2;
}
.cesiumWaypoint-container .cesium-container .cesiumTree .ant-tree {
    color: rgba(255, 255, 255, 0.88) !important;
    background: rgba(0, 0, 0, 0) !important;
}
</style>