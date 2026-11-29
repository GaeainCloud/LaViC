<template>
    <div class="waypoint-inspect">
      <div style="padding: 10px;display: flex;align-items: center;">
            <img src="/goBack.svg" style="width: 20px;cursor: pointer;" @click="closeDialog" alt="" srcset="">
            <!-- <h2 style="margin-left: 20px;margin-top: 8px;">{{ scenarioData.simulationName }}</h2> -->
        </div>
        <!-- 路径冲突检查 -->
        <!-- <a-modal v-model:open="resolutionVisable" title="路径冲突检查" @cancel="closeDialog" :footer="null"> -->
            <a-row :gutter="20">
              <a-col :span="8">
                <a-form-item label="检查分辨率等级：">
                      <a-select v-model:value="resolution">
                        <a-select-option placeholder="请选择检查分辨率等级" v-for="item in resolutionList" :key="item.value" :value="item.id">
                          {{ item.name + '('+ item.sqrtValue.toFixed(0) +'m)' }}
                        </a-select-option>
                      </a-select>
                </a-form-item>
                <!-- <a-input-number id="inputNumber" placeholder="请输入检查分辨率等级（0-15）" style="width: 100%;" :controls="false" v-model:value="resolution" :precision="0" :min="0" :max="15" /> -->
              </a-col>
              <a-col :span="12">
                <a-form-item label="高度范围（m）：">
                  <a-input-number id="inputNumber" placeholder="请输入高度下限"  :controls="false" v-model:value="heightlimitdown" :precision="0" :min="0" />
                </a-form-item>
              </a-col>
              <a-col :span="7">
                <a-form-item label="高度上限（m）：">
                  <a-input-number id="inputNumber" placeholder="请输入高度上限" :controls="false" v-model:value="heightlimitup" :precision="0" :min="heightlimitdown" />
                </a-form-item>
              </a-col>
              <a-col :span="2">
                <a-button title="路径冲突检查"  @click="handlePathInspect">检查</a-button>
              </a-col>
            </a-row>
          <a-table :columns="columns" size="small" :data-source="conflictPoints">
              <template #bodyCell="{ column, record }">
                <template v-if="column.dataIndex === 'name'">
                  <span :style="{color: record.color}">{{ '冲突点' + record.name }}</span>
                </template>
                <template v-if="column.dataIndex === 'operation'">
                    <a-button @click="handleViewInspect(record)" type="link">查看</a-button>
                </template>
              </template>
              <template #title>
                冲突点列表
              </template>
        </a-table>
        <a-table :columns="columnsLine" size="small" style="margin-top: 20px;" :data-source="conflictLines">
              <template #bodyCell="{ column, record,index }">
                <template v-if="column.dataIndex === 'name'">
                  <span>{{ '冲突线' + index }}</span>
                </template>
                <template v-if="column.dataIndex === 'operation'">
                    <a-button @click="handleViewInspect(record)" type="link">查看</a-button>
                </template>
              </template>
              <template #title>
                冲突线列表
              </template>
        </a-table>
        <!-- </a-modal> -->
    </div>
</template>

<script setup>
import { ref, toRefs, onMounted, defineProps, defineEmits, watch,computed } from "vue"
import { message,Modal } from 'ant-design-vue'
import {  getAgentPatternById,checkRoutePath } from '../../utils/cesium.js'
import { ImportOutlined,PlusOutlined, DeploymentUnitOutlined,CheckOutlined,SwapOutlined,ArrowRightOutlined,ArrowLeftOutlined,UserOutlined } from '@ant-design/icons-vue';
import { useStore } from 'vuex';
import deepCopy from '/public/js/deepCopy.js';//深拷贝
import { color } from "echarts";
import { id } from "date-fns/locale";
import { set } from "lodash";

const store = useStore(); // 获取 Vuex store 实例
const props = defineProps({
    resolutionVisable: {
        type: Boolean
    },
    scenarioData: {
        type: Object
    },
    scenarioId: {
        type: String
    }
})
const emit = defineEmits(['closeInspect']);
const scenarioId = toRefs(props).scenarioId
let resolutionVisable = toRefs(props).resolutionVisable
let columns = [
    {
        title: '冲突点名称',
        dataIndex: 'name',
        key: 'name'
    },{
        title: '操作',
        dataIndex: 'operation',
        key: 'operation'
    }
]
let columnsLine = [
    {
        title: '冲突线名称',
        dataIndex: 'name',
        key: 'name'
    },{
        title: '操作',
        dataIndex: 'operation',
        key: 'operation'
    }
]
let conflictPoints = ref([])
let conflictLines = ref([])
let isDiabledImport = ref(true)
let scenarioData = toRefs(props).scenarioData
let wayPointViewer = store.getters.getMapViewer
let resolution = ref(11);
let resolutionList = ref([
  // {
  //   name: '0级分辨率',
  //   value: 4357449416078.392,
  //   sqrtValue: Math.sqrt(4357449416078.392)
  // },{
  //   name: '1级分辨率',
  //   value: 609788441794.134,
  //   sqrtValue: Math.sqrt(609788441794.134)
  // },{
  //   name: '2级分辨率',
  //   value: 86801780398.997,
  //   sqrtValue: Math.sqrt(86801780398.997)
  // },{
  //   name: '3级分辨率',
  //   value: 12393434655.088,
  //   id:3,
  //   sqrtValue: Math.sqrt(12393434655.088)
  // },{
  //   name: '4级分辨率',
  //   value: 1770347654.491,
  //   id:4,
  //   sqrtValue: Math.sqrt(1770347654.491)
  // },{
  //   name: '5级分辨率',
  //   value: 252903858.182,
  //   id:5,
  //   sqrtValue: Math.sqrt(252903858.182)
  // },{
  //   name: '6级分辨率',
  //   value: 36129062.164,
  //   id:6,
  //   sqrtValue: Math.sqrt(36129062.164)
  // },
  {
    name: '7级分辨率',
    value: 5161293.360,
    id: 7,
    sqrtValue: Math.sqrt(5161293.360 / Math.PI)
  },{
    name: '8级分辨率',
    value: 737327.598,
    id: 8,
    sqrtValue: Math.sqrt(737327.598 / Math.PI)
  },{
    name: '9级分辨率',
    value: 105332.513,
    id: 9,
    sqrtValue: Math.sqrt(105332.513 / Math.PI)
  },{
    name: '10级分辨率',
    value: 15047.502,
    id: 10,
    sqrtValue: Math.sqrt(15047.502 / Math.PI)
  },{
    name: '11级分辨率',
    value: 2149.643,
    id: 11,
    sqrtValue: Math.sqrt(2149.643 / Math.PI)
  },{
    name: '12级分辨率',
    value: 307.092,
    id: 12,
    sqrtValue: Math.sqrt(307.092 / Math.PI)
  },{
    name: '13级分辨率',
    value: 43.870,
    id: 13,
    sqrtValue: Math.sqrt(43.870 / Math.PI)
  },{
    name: '14级分辨率',
    value: 6.267,
    id: 14,
    sqrtValue: Math.sqrt(6.267 / Math.PI)
  },{
    name: '15级分辨率',
    value: 0.895,
    id: 15,
    sqrtValue: Math.sqrt(0.895 / Math.PI)
  }
])
let heightlimitdown = ref(50.0)
let heightlimitup = ref(50.0)
// 定义 GeoJSON 变量
const geoJsonData = ref({
  type: "FeatureCollection",
  resolution: 11,
  features: []
});

onMounted(() => {
    if (scenarioId.value) {
        // 判断当前想定是否为打开的想定，如果是则可以导入实例
        if (scenarioId.value == store.getters.getopenScenarios) {
            isDiabledImport.value = false
        } else {
            isDiabledImport.value = true
        }
    }
})

const closeDialog = () => {
    emit('closeInspect')
}

//点击查看按钮，让地图跳转到该冲突点的位置
const handleViewInspect = (record) => {
    // 获取到当前冲突点的位置，然后让地图跳转到该位置
    wayPointViewer.camera.flyTo({
        destination: Cesium.Cartesian3.fromDegrees(record.lon, record.lat, 100)
    });
}

//点击调用路径检查，首先需要获取到该想定下所有运行样式的路径，组合成数组，然后调用路径检查接口，等待返回数据后把数据绘制在地图中
const handlePathInspect = async () => {
  if(isDiabledImport.value) {
    message.info('请先打开该想定！')
    return
  }
  let routeIdCounter = 0; // 定义 routeid 计数器
  // 循环 scenarioData.value.runningPatterns，使用每一项的 patternSigRef 调用 getAgentPatternById 接口，获取到每个样式的路径
  if (scenarioData.value.runningPatterns) {
    const promises = scenarioData.value.runningPatterns.map(async item => {
      // 调用接口获取路径
      const res = await getAgentPatternById({ id: item.patternSigRef });
      if (res.code === 200 && res.data) {
        res.data.patternAgents.forEach(agent => {
          // 判断是否为根节点
          if (agent.asmParentPath.indexOf('/') === -1) {
            // 循环 agent.waypoints 数组
            agent.waypoints.forEach((waypoint, index) => {
              // 将路径数据格式化为 GeoJSON 格式并添加到 features 中
              const feature = {
                type: "Feature",
                properties: {
                  agentrouteid: {
                    agentid: agent.agentId,
                    routeid: routeIdCounter++
                  },
                  "heightlimitup": heightlimitup.value,
                  "heightlimitdown": heightlimitdown.value,
                },
                geometry: {
                  type: "LineString",
                  coordinates: waypoint.wps.map(point => [point.wpsCore[0], point.wpsCore[1], point.wpsCore[2]])
                }
              };
              geoJsonData.value.features.push(feature);
            });
          }
        });
      }
    });
    await Promise.all(promises);
    respactPath(geoJsonData.value); // 在所有异步操作完成后调用 respactPath
  }
};
//调用路径检查的接口并且进行绘制
const respactPath = () => {
    let reso = resolution.value
    geoJsonData.value.resolution = Number(reso)
    conflictPoints.value = []
    conflictLines.value = []
    geoJsonData.value.recordSig = store.getters.getCurrentRecordSigMap?.[scenarioId.value] || ''
    checkRoutePath(geoJsonData.value).then(res => {
      let routeData = JSON.parse(res.data)
      geoJsonData.value = {
          type: "FeatureCollection",
          resolution: reso,
          features: []
      }
      let lineTypeList = store.getters.getLineTypesShowList
      let isShow
      //如果找到为18的值则显示路径冲突线
      let lineType = lineTypeList.find(item => item == 18);
      isShow = lineType ? true : false;
      // 获取到存储的所有primitive对象的map
      const primitive = store.getters.getPrimitiveModel;
      // 获取cesium的其他集合
      let circlePrimitive = store.getters.getPrimitiveColl;
      // 获取到点集合
      const pointPrimitives = store.getters.getPointPrimitiveColl;
      // 获取到label集合
      const labelPrimitives = store.getters.getLabelPrimitiveColl;
      // 获取到线集合
      let linePrimitive = store.getters.getLinePrimitiveColl;
      //要在这个map中找到所有包含传入的idString的primitive，设置其visible属性为visible
      for (const [key, value] of primitive) {
        if (key.includes('_conflictCircle')) {
          circlePrimitive.remove(value)
        }else if(key.includes('_conflictPoint')) {
          pointPrimitives.remove(value)
        }else if(key.includes('_conflictLabel')) {
          labelPrimitives.remove(value)
        }else if(key.includes('_conflictLine')) {
          linePrimitive.remove(value)
        }

        store.commit('REMOVE_PrimitiveModel', key)
        store.commit('REMOVE_ModelCampColor', key);
      }
      handleDrawLine(routeData.routes,isShow);
      handleDrawPoint(routeData.points,isShow);
      //循环冲突点列表，将冲突点添加到冲突点列表中
      conflictPoints.value = routeData.points.features.map((item,index) => {
          return {
              // id为循环item.properties.agentrouteids的每一项的agentid以/分割，然后拼接上item.properties.pointid
              id: item.properties.agentrouteids.map(agentrouteid => agentrouteid.agentid).join('/') + item.properties.pointid,
              name: item.properties.pointid,
              color: item.properties.color,
              lon: item.geometry.coordinates[0],
              lat: item.geometry.coordinates[1],
          }
      })
      conflictLines.value = routeData.routes.features.map((item,index) => {
          return {
              id: item.properties.agentid,
              lon: item.geometry.coordinates[0][0],
              lat: item.geometry.coordinates[0][1],
          }
      })
      //绘制路径
      message.success('路径检查完成！')
    })
}

// 绘制冲突点
const handleDrawPoint = (points, isShow) => {
  // 获取到存储的所有的primitive的对象map
    let primitiveModel = store.getters.getPrimitiveModel;
    // 循环冲突点数据
    points.features.forEach(async (feature,index) => {
      const [longitude, latitude, minHeight,maxHeight] = feature.geometry.coordinates;
      //获取到minheight和maxHeight的平均值
      let height = (minHeight + maxHeight) / 2
      const position = Cesium.Cartesian3.fromDegrees(longitude, latitude, height);
      let color = Cesium.Color.fromCssColorString(feature.properties.color);
      let radius
      //根据选择的分辨率等级，查询半径，循环resolutionList，找到对应resolution.value的半径赋值给radius
      resolutionList.value.forEach(item => {
          if(item.id == resolution.value) {
              radius = item.sqrtValue
          }
      })
      if (radius) {
          let circleId = feature.properties.agentrouteids[0].agentid + '_conflictCircle' + (index + 1)
          // 调用创建圆形面的函数
          createCylinderPrimitive(circleId, {longitude,latitude,minHeight,maxHeight }, radius, color,isShow);
      } else {
          let pointId = feature.properties.agentrouteids[0].agentid + feature.properties.pointid + '_conflictPoint'
          createPoint(position, pointId, color, isShow);
      }
      let labelId = feature.properties.agentrouteids[0].agentid + '_conflictLabel' + (index + 1)
      createFllowDialog('冲突点' + (index + 1), position, labelId, isShow);
    });
};

// 绘制冲突线
const handleDrawLine = (routes, isShow) => {
  let pointPrimitives = store.getters.getPrimitiveModel;
  routes.features.forEach(feature => {
    let lineId = '_conflictLine' + feature.properties.agentrouteid.agentid;
    const coordinates = feature.geometry.coordinates.flat();
    // 使用 fromDegreesArrayHeights 方法来处理包含高度的坐标数组
    const positions = Cesium.Cartesian3.fromDegreesArrayHeights(coordinates);
    createPrimitive(lineId, positions, Cesium.Color.RED, isShow);
  });
};

// 创建文字军牌的函数
const createFllowDialog = async (labelText, position, key, isShow) => {
  const labelPrimitives = store.getters.getLabelPrimitiveColl;
  const label = labelPrimitives.add({
    position: position,
    text: `${ labelText }`,
    fillColor: Cesium.Color.WHITE,
    outlineWidth: 1.0,
    showBackground: false,
    font: '16px sans-serif',
    id: key,
    outlineWidth: 2,
    pixelOffset: new Cesium.Cartesian2(1, 1), // 调整标签位置
    show: isShow, // 根据 showLabel 的值控制显示/隐藏
  });
  store.commit('SET_PrimitiveModel', { key, value: label });
};

// 使用primitive创建冲突的圆形面
const createCylinderPrimitive = (key, center, radius, color, isShow) => {
  if (radius < 300) {
    radius = 300;
  }
  let cylinderPrimitive = store.getters.getPrimitiveColl;
  // 创建圆柱几何体
  const cylinderGeometry = new Cesium.CylinderGeometry({
    length: center.maxHeight - center.minHeight,
    topRadius: radius,
    bottomRadius: radius,
    vertexFormat: Cesium.PerInstanceColorAppearance.VERTEX_FORMAT
  });

  // 创建几何体实例
  const geometryInstance = new Cesium.GeometryInstance({
    geometry: cylinderGeometry,
    modelMatrix: Cesium.Matrix4.multiplyByTranslation(
      Cesium.Transforms.eastNorthUpToFixedFrame(
        Cesium.Cartesian3.fromDegrees(center.longitude, center.latitude, center.minHeight)
      ),
      new Cesium.Cartesian3(0.0, 0.0, (center.maxHeight - center.minHeight) / 2),
      new Cesium.Matrix4()
    ),
    id: key,
    attributes: {
      color: Cesium.ColorGeometryInstanceAttribute.fromColor(color.withAlpha(0.5))
    }
  });

  // 创建并添加 Primitive
  const primitive = new Cesium.Primitive({
    geometryInstances: geometryInstance,
    show: isShow,
    appearance: new Cesium.PerInstanceColorAppearance({
      flat: true,
      renderState: {
        depthTest: {
          enabled: true
        }
      }
    })
  });
  // 将 Primitive 添加到 PrimitiveCollection
  cylinderPrimitive.add(primitive);
  store.commit('SET_PrimitiveModel', { key, value: primitive });
};

// 使用primitive创建线段
const createPrimitive = (key, newpositions, color,isShow) => {
  let colorData = deepCopy(color);
  let linePrimitive = store.getters.getLinePrimitiveColl;
  if (!linePrimitive) {
    linePrimitive = new Cesium.PolylineCollection();
    store.commit('SET_linePrimitiveColl', linePrimitive);
  }
  // 创建线段
  const polyline = linePrimitive.add({
    positions: newpositions,
    width: 4.0,
    material: Cesium.Material.fromType('Color', {
      color: colorData
    }),
    id: key,
    show: isShow
  });
  // 将 polyline 存储到 Vuex
  store.commit('SET_PrimitiveModel', { key, value: polyline });
};

// 创建点的函数
const createPoint = (position, id,color,isShow) => {
  const pointPrimitives = store.getters.getPointPrimitiveColl;
  const pointWay = pointPrimitives.add({
    id: id,
    name: "agentPoint",
    position: position,
    pixelSize: 12,
    color: color,
    show: isShow
  });
  store.commit('SET_PrimitiveModel', { key: id, value: pointWay });
//   return pointWay;
};


</script>

<style scoped>
.waypoint-inspect {
    padding: 20px;
}
</style>