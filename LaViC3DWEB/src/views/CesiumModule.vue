<template>
  <div class="cesium">
    <div id="cesiumContainer" class="background-map"></div>
    <div style="position: absolute;z-index: 99;right: 5px;display: flex;top: 5px;gap: 6px;">
      <!-- 视口 -->
      <div @click="zoomtoModel" class="rightTop"  
      :style="{ pointerEvents: isDisabled  ? 'none' : 'auto' }">
        <AimOutlined  style="color: #fff;"/>
      </div>
      <!-- 放大 -->
      <div @click="zoomCamera(0.5)" class="rightTop">
        <PlusOutlined title="放大" style="color: #fff;"/>
      </div>
      <!-- 缩小 -->
      <div @click="zoomCamera(2.0)" class="rightTop">
        <MinusOutlined title="缩小" style="color: #fff;"/>
      </div>

      <!-- <div @click="toggleServerMonitor" class="rightTop">
        <CheckOutlined style="color: green;font-size: 24px;"  v-if="serviceStatus" title="运行中" />
        <ExclamationOutlined v-else title="服务状态异常" style="font-size: 24px;color: red;" />
      </div> -->
      <div @click="settingsShowDialog" class="rightTop">
        <SettingOutlined style="color: #fff;font-size: 24px;width: 100%;" />
      </div>
      <!-- <div v-if="!isPassStation" @click="to208Main(1)" class="rightTop">
        <HomeOutlined title="跳转到主页" style="color: #fff;font-size: 24px;width: 100%;" />
      </div> -->
      <!-- 挑战前台 -->
      <!-- <div v-if="!isPassStation" @click="to208Main(2)" class="rightTop">
        <img src="/img/headIcon/changeWebAdmin.svg" title="切换到中后台" alt="" srcset="">
      </div> -->
      <div v-if="!isPassStation">
        <a-select style="width: 100px;" @change="changeUserCheckCamp" v-model:value="userCheckCamp">
          <a-select-option v-for="item in userCampList" :key="item.campSig" :value="item.campSig">
            <div style="display:flex;align-items: center;">
              <img style="width:1rem;margin-right: 10px;" :src="item.campIcon" />
              <span>{{ item.campName }}</span>
            </div>
          </a-select-option>
        </a-select>
      </div>
    </div>
    <a-modal v-model:open="isShowSetting" :mask="false">
      <template #footer>
      </template>
      <settings @tooleGeoJson="tooleGeoJson" @tooleMapImage="tooleMapImage" />
    </a-modal>
  </div>
  <ServerMonitor v-if="loadOver" @closeServerDrawer="closeServerDrawer" @updateServiceStatus="updateServiceStatus" :loadOver="loadOver" ref="serverMonitorRef" />
  <!-- v-if="isShowGeojsonData.length > 0" -->
  <mapGeojsonTree v-if="loadOver" ref="geoJsonTree" />
  <!-- 服务器状态列表 -->
  <a-modal v-model:open="showService" :footer="null" destroyOnClose title="服务项检查">
    <cesiumServiceList :serviceListData="serviceListData" />
  </a-modal>
  <div style="position: absolute;bottom: 0;color: #fff;display: flex;align-items: center;justify-content: center;width: 100%;">
    Powered by
    <img src="/img/headIcon/gaeactor.png" style="height: 45px;position: relative;left: -10px;" />
  </div>
</template>

<script setup>
import { onMounted, ref, watch, provide, defineEmits, onUnmounted } from "vue"
import { getCampByUser, getSimulationById,getAllService } from "../utils/cesium";
import { AimOutlined,PlusOutlined, MinusOutlined, SettingOutlined,CheckOutlined, ExclamationOutlined } from "@ant-design/icons-vue";
import settings from "../components/settings.vue";
import mapGeojsonTree from "../components/mapGeojsonTree.vue";
import cesiumServiceList from "../components/cesiumVue/cesiumServiceList.vue";
import ServerMonitor from "../components/ServerMonitor.vue";
import { message } from 'ant-design-vue';
import { useStore } from 'vuex';
import { checkWebGLSupport, getRecommendedBrowsers } from '../assets/js/checkWebGL';

const isPassStation = window.mine
const store = useStore(); // 获取 Vuex store 实例
let geoJsonTree = ref(null)
const emits = defineEmits(['initMapViewer', 'disableJb', 'delCesium'])
let isShowSetting = ref(false)
let serviceStatus = ref(false)
let showService = ref(false)

let isShowGeojsonData = ref([])
//导入cesium
let userCampList = ref()
let loadOver = ref(false)
let serviceListData = ref([])
let userCheckCamp = ref()
let serverMonitorRef = ref(null)


watch(() => store.getters.getshowMJBIcon, (newVal) => {
    setTimeout(() => {
      let isShow = newVal !== '0';
      //获取到vuex中存储的getPrimitiveModel的所有的primitive对象,从中找到name为followDialog的primitive对象
      let primitiveModel = store.getters.getPrimitiveModel
      // primitiveModel为map,遍历map,找到所有id中包含dialogPosition的
      for (let [key, value] of primitiveModel) {
          if (key.includes('dialogPosition')|| key.includes('_icon')) {
            //且showMJBIcon为1，则显示，否则隐藏
            value.show = isShow
            store.commit('SET_PrimitiveModel', { key, value });
          }
      }
    }, 100);

})

//加载cesium
onMounted(async () => {
  getUserCampList()
  load()
  updateToolbarPosition()
})

onUnmounted(() => {
  //销毁viewer
  window.$viewer.destroy();
})

const closeServerDrawer = () => {
  loadOver.value = false
  const drawerToggle = document.getElementById('my-drawer-4');
  if (drawerToggle) {
    drawerToggle.checked = false;
  }
}

//获取到所有的服务状态
const getServiceStatus = () => {
    getAllService().then(res => {
        //循环遍历数据，如果数组中所有的state全部为running，serviceStatus则为true，否则为false
        serviceStatus.value = res.data.every(item => item.State === 'running')
        serviceListData.value = res.data
        //循环遍历数据，将数据中的Names取出来，Names是一个数组，取第0个，然后根据/分割，取最后一个，就是服务的名称，并赋值给serviceName
        serviceListData.value.forEach(item => {
            item.serviceName = item.Names[0].split("/").pop()
        })
        
        // 将服务状态数据传递给ServerMonitor组件
        if (serverMonitorRef.value) {
          serverMonitorRef.value.setServiceData(res.data);
        }
    })
}

//点击显示服务状态列表
const toggleServerMonitor = () => {
  loadOver.value = true  // 先设置为true，确保组件渲染
  setTimeout(() => {  // 使用setTimeout确保组件已渲染
    if (serverMonitorRef.value) {
      const drawerToggle = document.getElementById('my-drawer-4');
      if (drawerToggle) {
        drawerToggle.checked = !drawerToggle.checked;
      }
      getServiceStatus();
    }
  }, 0);
}

const updateToolbarPosition = () => {
  // 获取工具栏元素
  const toolbar = document.querySelector('.cesium-viewer-toolbar');
  if (toolbar) {
    const rightValue = isPassStation ? '170px' : '298px';
    toolbar.style.setProperty('right', rightValue, 'important');
  }
}

//用户切换参与方
const changeUserCheckCamp = async () => {
  for (const iterator of userCampList.value) {
    if (iterator.campSig === userCheckCamp.value) {
      store.commit('SET_userCheckCamp', iterator);
      emits('delCesium')
      let checkVal = await getSimulationById({
        key: store.getters.getopenScenarios
      })
      emits('loadRunPattern', checkVal.data.runningPatterns, store.getters.getopenScenarios)
      //切换参与方时改变JB的显示的值，用来触发监听
      let showMJBIcon = store.getters.getshowMJBIcon
      store.commit('SET_showMJBIcon', '0');
      setTimeout(() => {
        store.commit('SET_showMJBIcon', showMJBIcon);
      }, 10);
      return
    }
  }
}

//根据用户获取当前用户的参与方，可切换参与方
const getUserCampList = () => {
  try {
    getCampByUser().then(res =>{
      if(res.code === 200) {
        userCampList.value = res.data.filter(item => item !== null)
        for (const iterator of userCampList.value) {
            if(iterator.isLeader) {
              //如果是上帝视角
              userCheckCamp.value = iterator.campSig
              store.commit('SET_userCheckCamp', iterator);
              return
            }else{
              userCheckCamp.value = userCampList.value[0].campSig
              store.commit('SET_userCheckCamp', userCampList.value[0]);
            }
        }
      } else {
        message.error(res.message)
      }
    })
  } catch (error) {
    console.log(error,'error')
    message.error('获取参与方失败！')
  }
}

// 获取当前相机经纬度和高度
const getCameraPosition = () => {
    const camera = window.$viewer.scene.camera;
    const cartographicPosition = Cesium.Cartographic.fromCartesian(camera.position);
    return {
        longitude: Cesium.Math.toDegrees(cartographicPosition.longitude),
        latitude: Cesium.Math.toDegrees(cartographicPosition.latitude),
        height: cartographicPosition.height,
    };
};

// 视口缩放通用函数
const zoomCamera = (scale) => {
    const { longitude, latitude, height } = getCameraPosition();
    window.$viewer.scene.camera.flyTo({
        destination: Cesium.Cartesian3.fromDegrees(longitude, latitude, height * scale),
        duration: 1.5, // 飞行时间，单位为秒
    });
};

let isDisabled = ref(true)
const zoomtoModel = async () =>{
  let primitiveModel = store.getters.getPrimitiveModel;
  let RunningTreeAgentData = store.getters.getRunningTreeAgentData;
  let model = []
  // 使用异步操作逐个填充 model 数组
  for (let item of RunningTreeAgentData) {
    let modelData = await primitiveModel.get(item.key);  // 确保模型数据获取完成
    if (modelData) {
      model.push(modelData);
    }
  }

  // 在所有模型数据被填充后，执行 zoomToModels
  zoomToModels(model, window.$viewer);
}
//到达实例位置
const zoomToModels = (models, viewer) => {
  const locations = getModelsLongitudeLatitude(models);  // 直接获取经纬度坐标
  console.log(locations,'locations')
  zoomTo(locations, viewer);  // 执行 zoomTo 方法
};

//flyto，计算height
const zoomTo = (locations, viewer) => {
  if (!locations || locations.length === 0) {
      console.error("经纬度列表为空，无法计算视角");
      return;
  }

  // 获取最小和最大经纬度
  const { minLongitude, maxLongitude, minLatitude, maxLatitude } = locations.reduce(
      (acc, { longitude, latitude }) => {
          acc.minLongitude = Math.min(acc.minLongitude, longitude);
          acc.maxLongitude = Math.max(acc.maxLongitude, longitude);
          acc.minLatitude = Math.min(acc.minLatitude, latitude);
          acc.maxLatitude = Math.max(acc.maxLatitude, latitude);
          return acc;
      },
      {
          minLongitude: locations[0].longitude,
          maxLongitude: locations[0].longitude,
          minLatitude: locations[0].latitude,
          maxLatitude: locations[0].latitude
      }
  );

  // 计算包围盒中心点的经纬度
  const centerLongitude = (minLongitude + maxLongitude) / 2;
  const centerLatitude = (minLatitude + maxLatitude) / 2;

  // 计算经纬度之间的最大距离，用于估算相机的高度
  const maxDistance = Cesium.Cartesian3.distance(
      Cesium.Cartesian3.fromDegrees(minLongitude, minLatitude),
      Cesium.Cartesian3.fromDegrees(maxLongitude, maxLatitude)
  );

  // 通过最大距离来估算相机的高度，确保模型全部显示
  const height = maxDistance * 2; // 设置相机高度为最大距离的1.5倍，确保所有模型都可以看到

  // 设置相机飞行到包围盒中心，并调整视角
  viewer.camera.flyTo({
      destination: Cesium.Cartesian3.fromDegrees(centerLongitude, centerLatitude, height),
      orientation: {
          heading: Cesium.Math.toRadians(0),  // 朝向东
          pitch: Cesium.Math.toRadians(-90),  // 俯视
          roll: 0,
      },
      duration: 2, // 飞行时间
  });
};

//获取所有的经纬度
const getModelsLongitudeLatitude = (models) => {
    return models.map(model => {
        // 获取模型的包围球中心点
        const boundingSphere = model.boundingSphere;
        const center = boundingSphere.center;

        // 将笛卡尔坐标转换为经纬度坐标
        const cartographic = Cesium.Cartographic.fromCartesian(center);

        // 转换为经纬度并返回
        return {
            longitude: Cesium.Math.toDegrees(cartographic.longitude),
            latitude: Cesium.Math.toDegrees(cartographic.latitude)
        };
    });
};

//设置
const settingsShowDialog = () => {
  isShowSetting.value = true
}

//切换显示geojson的列表
const tooleGeoJson = (value) => {
  if (!value) {
    geoJsonTree.value.removeAllGeoJson()
  }
  isShowGeojsonData.value = value
}

//切换显示图层
const tooleMapImage = (value) => {
  if (value) {
    // 显示图层
    window.$viewer.imageryLayers.get(0).show = true;
  } else {
    window.$viewer.imageryLayers.get(0).show = false;
  }
}

const loadWorldGeojson = () => {
  // 加载 GeoJSON 文件
  Cesium.GeoJsonDataSource.load('/world.zh.json').then(dataSource => {
    // 添加到 Viewer 中
    window.$viewer.dataSources.add(dataSource);
    // 缩放到数据范围
    // window.$viewer.flyTo(dataSource);
  })
}

//加载地图
const load = async () => {
  // 在初始化Cesium之前检查WebGL支持
  const webglSupport = checkWebGLSupport();
  if (!webglSupport.isSupported) {
    message.error({
      content: webglSupport.message + '\n\n' + getRecommendedBrowsers(),
      duration: 10,
      key: 'webglError'
    });
    return;
  }

  // WebGL支持检查通过，继续加载Cesium
  if (window.isOutLine) {
    //离线地图
    window.$viewer = new Cesium.Viewer("cesiumContainer", {
      imageryProvider: false, // 不提供默认图像
      navigationHelpButton: false, // 不显示导航帮助按钮
      infoBox: false, // 不显示信息框
      animation: false, // 不显示动画控件
      baseLayerPicker: false, // 显示底图选择器
      geocoder: true,  // 显示搜索按钮
      timeline: false,  // 不显示时间轴
      sceneModePicker: false,  // 显示场景模式选择器
      contextOptions: {
        webgl: {
          preserveDrawingBuffer: true
        },
        requestWebGL: true
      },
      msaaSamples: 4,
    });
    // 添加本地地图数据
    window.$viewer.imageryLayers.addImageryProvider(
      new Cesium.WebMapTileServiceImageryProvider({
          url: window.offLineMap + '/geoserver/ne/gwc/service/wmts', // 修改为 WMTS 服务的 URL
          layer: 'ne:world', // 根据提供的 URL 修改 layer 参数
          style: '', // 保持不变
          tileMatrixSetID: 'EPSG:900913', // 根据提供的 URL 修改 tileMatrixSetID
          format: 'image/jpeg', // 根据提供的 URL 修改 format
          tileMatrixLabels: [
              'EPSG:900913:0', 'EPSG:900913:1', 'EPSG:900913:2', 'EPSG:900913:3', 
              'EPSG:900913:4', 'EPSG:900913:5', 'EPSG:900913:6', 'EPSG:900913:7', 
              'EPSG:900913:8', 'EPSG:900913:9', 'EPSG:900913:10'
          ], // 根据 tileMatrixSetID 修改标签
          maximumLevel: 10, // 根据数据的最大缩放级别进行设置，如果不确定可以保持或修改为实际最大级别
      })
    );
  } else {
    Cesium.Ion.defaultAccessToken = window.cesiumIonToken || ''
    window.$viewer = new Cesium.Viewer("cesiumContainer", {
      orderIndependentTranslucency: false,
      infoBox: false, // 禁用信息框
      selectionIndicator: false, // 禁用选择指示器
      shouldAnimate: true, // 启用动画
      timeline: false, // 隐藏时间轴
      fullscreenButton: false,
      navigationHelpButton: false, // 隐藏导航帮助按钮
      baseLayerPicker: false,
      animation: false,
      sceneModePicker: false,
      contextOptions: {
        webgl: {
          preserveDrawingBuffer: true
        },
        requestWebGL: true
      },
      msaaSamples: 4,
    });
  }
  loadOver.value = true
  window.$viewer.scene.postProcessStages.fxaa.enabled = true
  // window.$viewer.scene.globe.depthTestAgainstTerrain = true;
  // window.$viewer.scene.requestRenderMode = true;
  // window.$viewer.scene.maximumRenderTimeChange = Infinity; // 只在需要时渲染
  store.commit('SET_mapViewer', window.$viewer);
  provide('wayPointViewer', window.$viewer);
  // if(!window.isOutLine) {
  //   // 在线3dtiles楼型建筑数据
  //   let tileset = await Cesium.Cesium3DTileset.fromIonAssetId(2521176);
  //   window.$viewer.scene.primitives.add(tileset);
  //   let heightStyle = new Cesium.Cesium3DTileStyle({
  //     color: {
  //       conditions: [
  //         ["${Height} >= 300", "rgba(45, 0, 75, 0.5)"],
  //         ["${Height} >= 200", "rgb(102, 71, 151)"],
  //         ["${Height} >= 100", "rgb(170, 162, 204)"],
  //         ["${Height} >= 50", "rgb(224, 226, 238)"],
  //         ["${Height} >= 25", "rgb(252, 230, 200)"],
  //         ["${Height} >= 10", "rgb(248, 176, 87)"],
  //         ["${Height} >= 5", "rgb(198, 106, 11)"],
  //         ["true", "rgba(145,183,205, 0.5)"],
  //       ],
  //     },
  //     defines: {
  //       Height: "(${Height} !== undefined && ${Height} !== null) ? Number(${Height}) : 0"
  //     }
  //   });
  //   tileset.style = heightStyle;
  // }
  // 通用错误处理
  window.addEventListener('error', function (event) {
    console.error('捕获到错误:', event.error);
    // 阻止默认的错误处理（例如弹窗）
    event.preventDefault();
  });

  // 覆盖 Cesium 的默认错误处理函数
  Cesium.CesiumWidget.prototype.showErrorPanel = function (title, message, error) {
    console.error('捕获到错误:', title, message, error);
  };
  // setTimeout(() => {
  //   //需要监听当鼠标放在圆点上时，鼠标变为手型
  //   let handler = new Cesium.ScreenSpaceEventHandler(window.$viewer.scene.canvas);
  //   handler.setInputAction((movement) => {
  //     const pickedObject = window.$viewer.scene.pick(movement.endPosition);
  //     if (Cesium.defined(pickedObject)) {
  //       // 判断pickedObject.id是否为字符串
  //       if(typeof pickedObject.id === 'string') {
  //         //判断pickedObject.id是为包含linePointEntity并且不以label为结尾
  //         if(pickedObject.id.indexOf('linePointEntity') !== -1 && pickedObject.id.indexOf('label') === -1) {
  //           window.$viewer.scene.canvas.style.cursor = "pointer";
  //         }else{
  //           window.$viewer.scene.canvas.style.cursor = "default";
  //         }
  //       }else{
  //         if(pickedObject.id) {
  //           if(!pickedObject.id.id) {
  //             window.$viewer.scene.canvas.style.cursor = "default";
  //           }else {
  //               //判断pickedObject.id.id是为包含linePointEntity并且不以label为结尾
  //             if(pickedObject.id.id) {
  //               window.$viewer.scene.canvas.style.cursor = "pointer";
  //             }else{
  //               window.$viewer.scene.canvas.style.cursor = "default";
  //             }
  //           }
            
  //         }
          
  //       }
  //     } else {
  //       window.$viewer.scene.canvas.style.cursor = "default";
  //     }
  //   }, Cesium.ScreenSpaceEventType.MOUSE_MOVE);
  // }, 3000);

  window.$viewer.terrainProvider = new Cesium.EllipsoidTerrainProvider({});
  window.$viewer.cesiumWidget.screenSpaceEventHandler.removeInputAction(
    Cesium.ScreenSpaceEventType.LEFT_DOUBLE_CLICK
  );
  window.$viewer.scene.globe.depthTestAgainstTerrain = false;
  emits('initMapViewer', window.$viewer);
}

watch(()=>store.getters.getRunningTreeAgentData,(newVal)=>{
   //从primitiveModel中找到id中带有dialogPosition的实体
   if(newVal.length > 0 ) isDisabled.value = false
})

// 更新服务状态
const updateServiceStatus = (status) => {
  // status为true表示异常，false表示正常
  serviceStatus.value = !status; // 取反，因为serviceStatus为true表示正常
};
</script>

<style>
.cesium {
  height: 100%;
  height: 100%;
}

.cesium-viewer-bottom {
  display: none !important;
}

/* .cesium-viewer-toolbar{
  right: 313px !important;
} */
.rightTop {
  background-color: #303336;
  width: 32px;
  height: 32px;
  display: flex;
  align-items: center;
  justify-content: center;
  padding: 1px 3px;
  border-radius: 5px;
  text-align: center;
  cursor: pointer;
  border: 1px solid #444;
}

.rightTop:hover {
  color: #fff;
  fill: #fff;
  background: #48b;
  border-color: #aef;
  box-shadow: 0 0 8px #fff;
}

#cesiumContainer {
  width: 100%;
  height: 100%;
}

.ant-modal-content {
  background-color: rgba(0, 0, 0,1) !important;
}

/* .anticon svg{
color: #fff;
} */
.cesium-viewer-geocoderContainer .search-results {
  z-index: 999;
}

.cesium-home-button {
  display: none;
}
.cesium-viewer-geocoderContainer .cesium-geocoder-input{
border-radius: 5px;
}
</style>
