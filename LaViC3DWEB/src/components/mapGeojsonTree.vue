<template>
  <div class="geojsonTree">
    <a-collapse :destroyInactivePanel="true" v-model:activeKey="checkShowGeoJson">
      <a-collapse-panel :key="itemColl.value" v-for="itemColl in isShowGeojsonData" :header="itemColl.name">
        <agentDetailsDialog v-if="itemColl.value == 4" @runningRrror="runningRrror"></agentDetailsDialog>
        <div v-else-if="itemColl.value == 1">
          <div v-for="(item, index) in geoJsonTreeData" :key="index">
            <a-checkbox @change="changeShowGeoJson(item)" v-model:checked="item.isShow"></a-checkbox>
            <span style="display: inline-block;margin-left: 10px;cursor: pointer;">{{
              item.name }}</span>
          </div>
        </div>
        <CommVersion v-else-if="itemColl.value == 2" @runningRrror="runningRrror"></CommVersion>
        <mapEditColl :linePointPatternData="itemColl" v-else-if="itemColl.value == 3" @runningRrror="runningRrror"/>
        <editPatternIns v-else-if="itemColl.value == 5" :patternInsData="itemColl.patternInsData" />
        <div v-else-if="itemColl.value == 6">
          <a-textarea v-model:value="subscribeData" disabled :rows="15" />
        </div>
        <MapGeojsonTree_Domain @isShowDomain="isShowDomain" v-else-if="itemColl.value == 7" @runningRrror="runningRrror"></MapGeojsonTree_Domain>
        <template #extra><CloseOutlined @click.stop="closeGeoJson(itemColl)" /></template>
      </a-collapse-panel>
    </a-collapse>
  </div>
</template>

<script setup>
import { onMounted, ref, defineProps, defineEmits, defineExpose } from "vue"
import { CloseOutlined } from "@ant-design/icons-vue";
import { findTenantById } from '../utils/cesium.js'
import CommVersion from "./CommVersion.vue";
import mapEditColl from "./mapEditColl.vue";
import agentDetailsDialog from "./cesiumVue/agentDetailsDialog.vue";
import MapGeojsonTree_Domain from "./cesiumVue/MapGeojsonTree_Domain.vue";
import editPatternIns from "./editPatternIns.vue";

import { useStore } from 'vuex';

const store = useStore(); // 获取 Vuex store 实例
import JSZip from 'jszip';

let checkShowGeoJson = ref([])
let geoJsonTreeData = ref([])
const props = defineProps({
  commVerList: {
    type: Array,
    default: () => []
  },
  commFERList: {
    type: Array,
    default: () => []
  },
  mapDataEdit: {
    type: String,
    default: () => ''
  }
});

let isShow = ref(false)
const emit = defineEmits('getWayPointData')
const isShowGeojsonData = ref([])
let subscribeData = ref('')
store.watch(() => store.getters.getGeojsonData, (newData) => {
  isShowGeojsonData.value = newData;
  if(isShowGeojsonData.value.length > 0) {
    checkShowGeoJson.value = isShowGeojsonData.value.map(item=> item.value)
  }
  //判断其中是否有value为5的数据
  let checkData = newData.filter(item => item.value === 5)
  //如果有那么先把isShow设置为false，然后再设置为true
  if (checkData.length > 0) {
    isShow.value = false
    setTimeout(() => {
      isShow.value = true
    }, 100);
  }
},{deep: true});

//监听subscribeData的变化
store.watch(() => store.getters.getSubscribeData, (newData) => {
  subscribeData.value = newData
})


onMounted(() => {
  getGeoJsonZip()
  subscribeData.value = store.getters.getSubscribeData
})

//点击关闭折叠面板
const closeGeoJson = (record) => {
  //从isShowGeojsonData中删除
  isShowGeojsonData.value = isShowGeojsonData.value.filter(item => item.value !== record.value);
  //从checkShowGeoJson中删除
  checkShowGeoJson.value = checkShowGeoJson.value.filter(item => item !== record.value);
}


const isShowDomain = (value) => {
  if (value) {
    isShowDomain.value = value
  }
}

//点击跳转到当前的geojson数据位置
const toGeoJsonPosition = (item) => {
  if (item.isShow) {
    let positionFly = Cesium.Cartesian3.fromDegrees(item.positionFlyTo[0][0], item.positionFlyTo[0][1], (7000))
    window.$viewer.camera.flyTo({
      destination: positionFly,
      orientation: {
        heading: Cesium.Math.toRadians(0.0),
        pitch: Cesium.Math.toRadians(-40.0),
        roll: 0.0
      }
    });
  }
}

// 切换显示当前的geojson的数据图层
const changeShowGeoJson = (item) => {
  if (item.isShow) {
    // const transformedGeoJson = transformGeoJson(item.value);
    const dataSourcePromise = Cesium.GeoJsonDataSource.load(item.value);

    dataSourcePromise.then(dataSource => {
      item.loadedDataSources = dataSource
      window.$viewer.dataSources.add(dataSource);
    }).catch(error => {
      console.error('Error loading GeoJSON:', error);
    });
  } else {
    window.$viewer.dataSources.removeAll(item.loadedDataSources);
    item.loadedDataSources = null;
  }
};

//获取到租户下的geojson文件包
const getGeoJsonZip = () => {
  findTenantById({
    id: sessionStorage.getItem('tenantId')
  }).then(res => {
    if (res.code === 200) {
      if(res.data) {
        if (res.data.geoJsonUrl) {
          processZipFile(res.data.geoJsonUrl[0]);
        }
      }
    }
  })
}

//隐藏加载的geojson(父组件会调用)
const removeAllGeoJson = () => {
  // 遍历数组并从地图中移除每个数据源
  geoJsonTreeData.value.forEach(dataSource => {
    if (dataSource.loadedDataSources) {
      window.$viewer.dataSources.remove(dataSource.loadedDataSources[0]);
    }
  });
}

//下载文件并解析
const processZipFile = async (fileUrl) => {
  try {
    const response = await fetch(fileUrl); // 使用 fetch API 下载文件
    const arrayBuffer = await response.arrayBuffer(); // 转换成 ArrayBuffer
    const zip = new JSZip();
    const zipContents = await zip.loadAsync(arrayBuffer);
    const names = await findMatchingAirportNames(zipContents);
    geoJsonTreeData.value = names;
  } catch (error) {
    console.error('Error processing ZIP file:', error);
  }
};

//解析zip获取内容组装列表
const findMatchingAirportNames = async (zip) => {
  const nameList = [];
  // 解析geosjson文件
  const airportJson = await getAirportJson(zip);
  //循环map
  for (const [key, value] of airportJson) {
    let name = key.split('/')[1]
    let names = name.split('.')[0]
    let valueFile = createTempFile(value);
    const airport = {
      name: names,
      geoJsonTemp: valueFile,
      value: value,
      isShow: false,
      positionFlyTo: value.features[0].geometry.coordinates[0]
    };
    nameList.push(airport);
    // await loadGeoJsonFiles(airport,zip, key);
  }
  return nameList;
};


// 创建临时文件并写入内容
const createTempFile = (content) => {
  // 创建一个 Blob 对象
  const blob = new Blob([content], { type: 'application/json' });

  // 创建一个临时 URL
  const tempUrl = URL.createObjectURL(blob);

  return tempUrl;
};

//解析json文件比对出name
const getAirportJson = async (zip) => {
  let geoList = new Map();
  // 从根目录开始查找
  for (const folderName in zip.files) {
    const folder = zip.files[folderName];
    if (!folder.dir) {
      const jsonFile = zip.files[folderName];
      const jsonContent = await jsonFile.async('text');
      geoList.set(folderName, JSON.parse(jsonContent));
    }
  }
  return geoList;
};
defineExpose({
  removeAllGeoJson,
})

const runningRrror = (value) =>{
  // isShowGeojsonData.value
  isShowGeojsonData.value = isShowGeojsonData.value.filter(item => item.value !== value);
}
</script>

<style lang="scss">
.geojsonTree {
  position: absolute;
  right: 20px;
  top: 60px;
  width: 700px;
  z-index: 20;
  overflow-y: auto;
  max-height: calc(100% - 150px);
}

.geojsonTree .ant-collapse {
  background-color: rgba($color: #000000, $alpha: 0.3) !important;
}

.geojsonTree .ant-collapse-header {
  color: #fff !important;
}

.geojsonTree .ant-collapse-content {
  background-color: rgba($color: #000000, $alpha: 0.3) !important;
}

.geojsonTree .ant-collapse-content-box {
  color: #fff !important;
}

.configDrawer .ant-input-number-input {
  color: #fff !important;
  background-color: rgba(0, 0, 0, 0.3) !important;
}

.configDrawer .ant-input-number {
  background-color: rgba(0, 0, 0, 0.3) !important;
}

.configDrawer .ant-btn-link.ant-btn-dangerous:disabled {
  color: #ccc !important;
}
</style>
