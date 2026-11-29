<template>
  <div class="intelligenceList">
    <a-row style="padding-bottom: 20px">
        <a-col :span="10">
            <a-input v-model:value="searchVal" style="width: 80%;" placeholder="请输入" />
            <a-button style="margin-left: 20px;" type="primary" @click="seache(searchVal)">搜索</a-button>
        </a-col>
        <a-col align="right" :span="14">
            <a-button @click="save" type="primary">新建</a-button>
        </a-col>
    </a-row>
    <!-- 情报列表 -->
    <a-table :row-selection="{ selectedRowKeys: state.selectedRowKeys, onChange: onSelectChange }" :columns="columns" :data-source="data">
      <template v-slot:bodyCell="{ column, record, index }">
          <template v-if="column.key === 'operation'">

            <i class="iconfont" style="font-size: 18px;" :title="$t('message.edit')" @click="updateData(record)">&#xe620;</i>
            <i class="iconfont" style="font-size: 18px;margin-left: 5px;" :title="$t('message.delete')" @click="removeEntityFn(record)">&#xec7b;</i>
          </template>
        </template>
    </a-table>
    <!-- 新增情报弹窗 -->
    <a-modal v-model:open="addIntelli"  :keyboard="false" style="width: 70%">
        <template #title>
          <div >
            <span >新增情报</span>
            <!-- <a-button @click="toggleFullscreen" style="margin-left: 40px;" shape="circle">
              <template #icon>
                <FullscreenOutlined title="全屏" v-if="!fullScurenn" />
                <FullscreenExitOutlined title="取消全屏" v-else />
              </template>
            </a-button> -->
          </div>
        </template>
        <a-form ref="formRef" :model="formState" style="display: flex; margin-top: 20px;" :label-col="{ span: 6 }" >
          <div style="flex: 30%;">
            <a-form-item ref="iBriefLocation" label="位置摘要" name="iBriefLocation">
              <a-form>
                <a-form-item ref="lon" label="经度" name="lon">
                    <a-input v-model:value="formState.iBriefLocation.lon" />
                </a-form-item>
                <a-form-item ref="lat" label="纬度" name="lat">
                    <a-input v-model:value="formState.iBriefLocation.lat" />
                </a-form-item>
                <a-form-item ref="hgt" label="高度" name="hgt">
                    <a-input v-model:value="formState.iBriefLocation.hgt" />
                </a-form-item>
                <a-form-item ref="ref" label="高度参考" name="ref">
                    <a-select v-model:value="formState.iBriefLocation.ref" :options="refData"/>
                </a-form-item>
              </a-form>
            </a-form-item>
            <a-form-item ref="iDirHeading" label="进近方向" name="iDirHeading">
                <a-input v-model:value="formState.iDirHeading" />
            </a-form-item>
            <a-form-item ref="iDirHeadingNote" label="进近方向说明" name="iDirHeadingNote">
                <a-textarea v-model:value="formState.iDirHeadingNote" />
            </a-form-item>
            <a-form-item ref="iDirEgress" label="离开方向" name="iDirEgress">
                <a-input v-model:value="formState.iDirEgress" />
            </a-form-item>
            <a-form-item ref="iDirEgressNote" label="进近方向说明" name="iDirEgressNote">
                <a-textarea v-model:value="formState.iDirEgressNote" />
            </a-form-item>
            <!-- 生成时间戳： Math.floor((new Date().getTime()) / 1000); -->
            <!-- 发布人 -->
            <a-form-item ref="iPubMarker" label="情报标记码" name="iPubMarker">
                <a-input v-model:value="formState.iPubMarker" />
            </a-form-item>
          </div>
          <div style="flex: 70%;margin-left: 20px;">
              <a-form-item ref="iGeojson" label="" name="iGeojson">
                <p>几何精细结构:</p>
                <WayPoints @wayPointsLineData="wayPointsLineData" :isShowClear="isShowClear" :drawList="drawList" />
              </a-form-item>
          </div>
        </a-form>
        <template #footer>
            <a-button key="back" @click="handleCancel">取消</a-button>
            <a-button key="submit" type="primary" :loading="loading" @click="handleOk(formState)">确认</a-button>
        </template>
    </a-modal>
  </div>
</template>

<script setup>
import {ref,reactive,onMounted,computed,onUnmounted} from "vue"
import {useRouter,useRoute} from "vue-router"
import { Table } from 'ant-design-vue';
import WayPoints from '../addWaypoints.vue'
const interval = ref(null);
const route = useRoute()
const router = useRouter()
const addIntelli = ref(false)
const isShowClear = ref(false)
const loading = ref(false)
const state = reactive({
  selectedRowKeys: [],
  // Check here to configure the default column
  loading: false,
});
const formState = reactive({
  iBriefLocation: {
    lon: null,
    lat: null,
    hgt: null,
    ref: null
  },
  iGeojson: {
    type: "",
    geometry: {
        type: "",
        coordinates: []
    },
    properties: {}
  },
  
});
const drawList = ref([{
  name: '点',
  type: 'point'
},{
  name: '任务路径点',
  type: 'waypointPoint'
},{
  name: '线',
  type: 'line'
},{
  name: '面',
  type: 'polygon'
},{
  name: '圆',
  type: 'circle'
},
{
  name: '矩形',
  type: 'rectangle'
}
])
const searchVal = ref('')

const columns = [
  {
    title: '位置摘要',
    dataIndex: 'iBriefLocation',
  },
  // {
  //   title: '几何精细结构',
  //   dataIndex: 'iGeojson',
  // },
  {
    title: '情报来源',
    dataIndex: 'iPubSource',
  },
  {
    title: '情报标记码',
    dataIndex: 'iPubMarker',
  },
  {
    title: '进近方向',
    dataIndex: 'iDirHeading',
  },
  {
    title: '进近方向说明',
    dataIndex: 'iDirHeadingNote',
  },
  {
    title: '离开方向',
    dataIndex: 'iDirEgress',
  },
  {
    title: '离开方向说明',
    dataIndex: 'iDirEgressNote',
  },
  {
    title: 'UNIX时间戳',
    dataIndex: 'iPubTimeEpoch',
  },
  {
    title: '情报发布来源',
    dataIndex: 'iPubSource',
  },
  {
    title: '情报标记码',
    dataIndex: 'iPubMarker',
  },
  {
    title: '情报数据包',
    dataIndex: 'iPackage',
  },
  {
    title: '用途',
    dataIndex: 'iUsage',
  },
  {
    title: '补丁字段',
    dataIndex: 'iPatchObjects',
  },
  {
    title: '多媒体对象',
    dataIndex: 'iMultimediaObjects',
  },
  {
    title: '多媒体对象类型',
    dataIndex: 'immdType',
  },
  {
    title: '多媒体对象类型拓展',
    dataIndex: 'immdTypeSpec',
  },
  {
    title: '多媒体对象OSS存储服务Url',
    dataIndex: 'immdOssUrl',
  },
  {
    title: '多媒体对象OSS存储指纹',
    dataIndex: 'immdOssSig',
  },
  {
    title: '多媒体对象OSS存储桶名称',
    dataIndex: 'immdOssBucket',
  },
  {
    title: '多媒体对象说明',
    dataIndex: 'immdNote',
  },
  {
    title: '多媒体对象本地路径',
    dataIndex: 'immdLocalPath',
  },
  {
    title: '操作',
    dataIndex: 'operation',
  }
];
const data = ref([
  {
    iBriefLocation: "位置摘要",
  }
]);

// 生命周期
onMounted(() => {
    load()
    // 设置定时器，每隔十几秒执行一次load函数
    // interval.value = setInterval(load, 15000); // 15000毫秒等于15
    interval.value = setInterval(load, 15000);
})
//加载
const load = () =>{

}
//搜索
const seache = (data) =>{

}

const refData = ref([
  { value: 0,label: '绝对高度',},
  { value: 1,label: '相对高度',},
])
//弹窗打开事件
const save = () =>{
  addIntelli.value = true 
  isShowClear.value = true
}
//弹窗关闭事件
const handleCancel = () => {
  addIntelli.value = false
  formState.value = {}
}
//新增确认
const handleOk = (data) =>{
}

//列表多选事件
const onSelectChange = selectedRowKeys => {
  console.log('selectedRowKeys changed: ', selectedRowKeys);
  state.selectedRowKeys = selectedRowKeys;
};
//精细结构geojson数据
const wayPointsLineData = (e, pointEntity, lineEntity, pointInfo) =>{
  // formState.iGeojson = infoDetail
  if (e.point[0]) {  //点
    // 检查是否是任务路径点（包含详细信息）
    if (pointInfo && pointInfo.longitude !== undefined) {
      // 任务路径点，包含经纬高信息
      formState.iGeojson = {
        type: "Feature",
        geometry: {
            type: "Point",
            coordinates: [pointInfo.longitude, pointInfo.latitude, pointInfo.height]
        },
        properties: {
          pointType: "waypointPoint",
          longitude: pointInfo.longitude,
          latitude: pointInfo.latitude,
          height: pointInfo.height
        }
      }
      // 在控制台显示任务路径点信息
      console.log('任务路径点绘制完成:', {
        经度: pointInfo.longitude.toFixed(7),
        纬度: pointInfo.latitude.toFixed(7),
        高度: pointInfo.height.toFixed(2) + 'm'
      })
    } else {
      // 普通点
      formState.iGeojson = {
        type: "Feature",
        geometry: {
            type: "Point",
            coordinates: e.point[0].position
        },
        properties: {
          pointType: "normal"
        }
      }
    }
  } else if (e.line[0]) { //线
    formState.iGeojson = {
      type: "Feature",
      geometry: {
          type: "Line",
          coordinates: e.line[0].positions 
      },
      properties: {}
    }
  } else if (e.planeSelf[0]) { //面
    formState.iGeojson = {
      type: "Feature",
      geometry: {
          type: "Polygon",
          coordinates: e.planeSelf[0].positions
      },
      properties: {}
    }
    
  }
}



// 组件销毁时清除定时器
onUnmounted(() => {
  clearInterval(interval.value);
});

</script>

<style scoped>
.intelligenceList{
    padding: 20px;
    /* font-size: 20px !important;  */

}
.ant-modal-header {
    padding: 16px 24px;
    color: rgba(0,0,0,.85);
    background: #fff;
    border-bottom: 1px solid #f0f0f0;
    border-radius: 2px 2px 0 0;
    margin-bottom: 20px;
}
</style>
