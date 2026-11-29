<template>
    <div>
        <!-- 运行样式 -->
        <!-- :expandedRowKeys="expandedRowKeys"
        @expand="handleExpand" -->
        <a-table :columns="columns" :defaultExpandAllRows="true" :data-source="patternTable">
            <template v-slot:bodyCell="{ column, record }">
                <!-- <template v-if="column.key === 'operation' && record.children">
                  <a-button type="link" :disabled="isDiabledDraw" @click="showWaypointEdit(record)" title="路径规划">
                    <svg t="1728356330819" class="icon" viewBox="0 0 1024 1024" version="1.1" xmlns="http://www.w3.org/2000/svg" p-id="7074" xmlns:xlink="http://www.w3.org/1999/xlink" width="20" height="20"><path d="M902.94 198.02c20.907 0.399 35.936 6.665 47.166 19.625 6.651 7.676 14.577 21.225 6.792 50.229-3.711 12.627-8.631 23.331-14.626 31.821l-0.067 0.096-0.066 0.096-25 36-0.399 0.575-0.372 0.592-7.907 12.602c-0.634-0.87-1.269-1.738-1.904-2.604l-39.222-61.774c-4.038-6.833-7.087-15.67-9.063-26.274-1.612-8.655-0.861-17.059 2.297-25.668 3.422-7.647 7.809-14.668 13.049-20.883 1.471-1.703 4.303-4.419 9.498-7.791 3.65-2.371 7.31-4.114 11.141-5.306l8.683-1.336M900.779 168l-13 2c-7.33 2-14.33 5.17-21 9.5s-12 8.83-16 13.5c-7.33 8.67-13.33 18.33-18 29-5.33 14-6.67 28.17-4 42.5s7 26.5 13 36.5l40 63a816.87 816.87 0 0 1 27 39l1 1 32-51 25-36c8-11.33 14.33-25 19-41 8.67-32 4.33-58-13-78s-41.33-30-72-30z" p-id="7075" fill="#fff"></path><path d="M905.779 210c28.67 3.33 43.33 17 44 41s-12 39.67-38 47a42.637 42.637 0 0 1-4.019 0.194c-12.196 0-22.358-5.565-30.481-16.694-9-12.33-11.5-25.83-7.5-40.5 2.67-9.33 7.17-16 13.5-20s13.83-7.67 22.5-11m-2.579-20.434l-4.592 1.764c-9.84 3.779-18.592 8.073-26.013 12.763-10.577 6.684-17.994 17.25-22.045 31.405l-0.034 0.121-0.033 0.121c-5.581 20.468-1.901 40.37 10.642 57.553 11.892 16.292 28.018 24.903 46.636 24.903 1.938 0 3.927-0.096 5.91-0.284l1.798-0.171 1.737-0.49c34.826-9.818 53.494-33.544 52.565-66.808-0.488-17.497-6.496-31.737-17.856-42.324-10.487-9.773-25.232-15.824-43.828-17.984l-4.887-0.569zM188.946 377.258c55.026 2.753 78.722 25.8 91.878 43.303 10.366 13.791 16.511 29.021 18.784 46.562 2.546 19.645 0.264 42.639-6.783 68.365-7.883 23.275-17.396 43.346-28.286 59.678-13.873 20.804-28.862 41.853-44.553 62.56l-1.146 1.512-1.062 1.572a1522.364 1522.364 0 0 0-26.512 40.627 2659.018 2659.018 0 0 1-88.604-136.683l-0.406-0.672-0.422-0.662c-9.002-14.146-15.44-31.865-19.135-52.664-3.118-17.546-1.313-35.504 5.518-54.861 3.459-8.478 7.355-16.041 11.59-22.496a338.736 338.736 0 0 1 18.273-25.22c4.64-5.551 10.879-10.863 18.551-15.795 7.829-5.033 15.976-8.84 24.845-11.608 0.708-0.114 1.935-0.27 3.761-0.36a143.47 143.47 0 0 0 23.709-3.158M180.779 307c-6 2-12.33 3.17-19 3.5s-12.67 1.17-18 2.5c-16 4.67-31 11.5-45 20.5s-25.67 19.17-35 30.5c-8 10-15.5 20.33-22.5 31s-13.17 22.67-18.5 36c-11.33 31.33-14.33 62-9 92s15 56 29 78c30.67 50.67 63 100.33 97 149l53 79 2 1 33-54c15.33-26 31.33-51.33 48-76 16.67-22 32.33-44 47-66s27-48 37-78c20-71.33 12.33-130.5-23-177.5s-87.331-70.83-156-71.5z" p-id="7076" fill="#fff"></path><path d="M188.779 402c32.67 0.67 58.67 13.67 78 39s23.33 55.67 12 91c-6.67 16.67-16.33 30.5-29 41.5s-29 18.17-49 21.5c-2.879 0.24-5.709 0.36-8.491 0.36-28.139 0-51.309-12.289-69.509-36.86-20-27-26-56.83-18-89.5 4.67-14.67 11.83-27.17 21.5-37.5s21.17-18.17 34.5-23.5c4.67-2 9.33-3.17 14-3.5s9.33-1.17 14-2.5m-5.183-40.115l-5.774 1.645c-2.059 0.586-3.977 0.937-5.863 1.07-8.934 0.631-17.832 2.794-26.457 6.431-18.567 7.493-34.857 18.64-48.425 33.134-13.711 14.647-23.944 32.379-30.414 52.703l-0.413 1.297-0.324 1.322c-5.388 22.005-6.015 43.63-1.863 64.277 4.154 20.651 13.094 40.35 26.573 58.545 25.708 34.707 60.859 53.052 101.651 53.052 3.875 0 7.851-0.168 11.817-0.499l1.63-0.136 1.613-0.269c27.285-4.543 50.383-14.89 68.654-30.752 17.457-15.156 30.886-34.282 39.914-56.846l0.522-1.306 0.43-1.339c19.318-60.24 0.716-102.574-18.291-127.481-13.351-17.494-29.469-31.039-47.908-40.258-18.287-9.144-38.834-14.011-61.071-14.467l-6.001-0.123zM1012.779 709l-262 45-185 33c-57.331 12.67-114.67 24.17-172 34.5s-114.33 21.83-171 34.5l101-169 33-5c11.33-2 22.83-3.67 34.5-5s23.83-2.67 36.5-4l61-3 304-19-1-2-126-98c-16.67-11.33-33.83-22-51.5-32s-35.17-20.67-52.5-32l-95-73 211-19c12-2 24.17-2.83 36.5-2.5s24.5-0.5 36.5-2.5l90-5 25-2c4 2 9 6.67 15 14l12 16-100 12c-32.67 4.67-65 8.5-97 11.5s-63.67 7.5-95 13.5h1a120.26 120.26 0 0 0 24 17l119 65 47 33c46 29.33 91.67 59 137 89l84 55z" p-id="7077" fill="#fff"></path><path d="M122.5 610.5h134v98h-134zM880.5 307h61.279v46H880.5z" p-id="7078" fill="#fff"></path></svg>
                  </a-button>
                </template> -->
                <template v-if="column.key === 'operation' && record.children">
                  <a-button type="link" :disabled="isDiabledDraw" @click="handleSettingStep(record)" title="样式下实例设置">
                      <SettingOutlined style="font-size: 18px;" />
                  </a-button>
                </template>
            </template>
        </a-table>
        <!-- 设置运行样式的仿真步长 -->
        <a-modal v-model:open="visableStep" title="样式下实例设置">
          <template #footer>
            <a-button key="back" @click="handleCancel">取消</a-button>
            <a-button key="submit" type="primary" :loading="loading" @click="handleOk">提交</a-button>
          </template>
          <a-form-item label="步长设置：">
            <a-input-number :controls="false" :precision="0" v-model:value="patternData.ncycles" style="width: 100%;" :min="0"  />
          </a-form-item>
          <a-form-item label="初始速度：">
            <a-input-number :controls="false" v-model:value="patternData.speed0" style="width: 100%;" :min="0" />
          </a-form-item>
        </a-modal>
    </div>
</template>

<script setup>
import { ref, toRefs, onMounted, defineProps, defineEmits, watch } from "vue";
import {getSimulationById,getAgentPatternById,getInstanceByAgentId,getInstByPatternId,updateInstInPattern,updateAgentPattern,getInstanceBySId } from '../../utils/cesium.js'
import { useStore } from 'vuex';
// import cesiumEditEntity from '../cesiumVue/cesiumEditEntity.vue';
import { SettingOutlined } from '@ant-design/icons-vue';
import deepCopy from '/public/js/deepCopy.js';//深拷贝
const store = useStore(); // 获取 Vuex store 实例
import {message} from 'ant-design-vue'
import { id } from "date-fns/locale";

const emit = defineEmits(['goBack']);
const props = defineProps({
    scenarioId: {
        type: String,
        default: () => ({})
    }
})
const scenarioId = toRefs(props).scenarioId
let isDiabledDraw = ref(false)
let visableStep = ref(false)
let loading = ref(false)
let patternData = ref({})
const columns =  ref([
  {
    title: 'AgentKey',
    dataIndex: 'agentKey',
    key: 'agentKey'
  },
  {
    title: '实例id',
    dataIndex: 'key',
    key: 'key',
  },
  {
    title: '实例名称',
    dataIndex: 'agentName',
    width: '30%',
    key: 'agentName'
  },
  
  // {
  //   title: '实例类型',
  //   dataIndex: 'agentType',
  //   width: '30%',
  //   key: 'agentType'
  // },
  {
    title: '操作',
    dataIndex: 'operation',
    width: '30%',
    key: 'operation',
  }
])

const patternTable = ref([])

onMounted(()=>{
    if(scenarioId.value) {
      if(scenarioId.value === store.getters.getopenScenarios) {
        isDiabledDraw.value = false
      }else{
        isDiabledDraw.value = true
      }
      load(scenarioId.value)
    }
})


//点击提交
const handleOk = async () => {
  loading.value = true
  let runPatternData = await getAgentPatternById({id: selectPatterSigRef.value})
  runPatternData.data.patternAgents = runPatternData.data.patternAgents.map(agent => {
    if (agent.agentId === patternData.value.agentId) {
      return patternData.value;
    }
    return agent;
  });
  updateAgentPattern(runPatternData.data).then(res=>{
    if(res.code === 200) {
      message.success('设置成功！下次启动仿真时生效！')
      visableStep.value = false
      loading.value = false
    }else{
      message.error(res.message)
      loading.value = false
    }
  })
}

//点击取消
const handleCancel = () => {
  visableStep.value = false
}

let selectPatterSigRef = ref('')

//点击获取到运行样式详情并且，显示设置步长的弹窗
const handleSettingStep = async (record) => {
  selectPatterSigRef.value = record.patternSigRef
  let instanceData = await getInstanceByAgentId({agentId: record.key})
  let patternInsData = await getInstByPatternId({patternId: record.patternSigRef,agentId: record.key})
  if(instanceData.code === 200) {

    let showDrawList = deepCopy(store.getters.getGeojsonData);
    let selectedItem = showDrawList.find(item => item.value === 4);
    if (selectedItem) {
        selectedItem.name = instanceData.data.agentName + '('+ instanceData.data.instanceName +')';
    } else {
        showDrawList.unshift({
            name: instanceData.data.agentName + '('+ instanceData.data.instanceName +')',
            value: 4
        });
    }
    patternInsData.data.patternSigRef = record.patternSigRef
    //判断showDrawList中是否存在value为5的，如果存在则删除
    const index = showDrawList.findIndex(item => item.value === '5');
    if (index !== -1) {
        showDrawList.splice(index, 1);
        showDrawList.push({
          name: '实例设置',
          patternInsData: patternInsData.data,
          value: 5
        });
    }else{
      showDrawList.push({
        name: '实例设置',
        patternInsData: patternInsData.data,
        value: 5
      });
    }
    //判断如果是父级实例的话则显示路径规划，否则不显示
    if(instanceData.data.asmParentPath === instanceData.data.agentId) {
      showWaypointEdit(record)
    }else{
      // 判断showDrawList是否存在value为3的，如果存在则删除
      const index = showDrawList.findIndex(item => item.value === '3');
      if (index !== -1) {
          showDrawList.splice(index, 1);
      }
    }
    // 更新 Vuex 中的折叠面板的数据
    store.commit('SET_GEOJSON_DATA', showDrawList);
    // 更新 Vuex 中的当前实例树选中的实例 ID
    store.commit('SET_checkCommInsAgentId', instanceData.data.agentId);
    // patternData.value = instanceData.data
    // visableStep.value = true
  }
}

//点击路径规划显示路径编辑的组件
const showWaypointEdit = async (record) => {
  let runPatternData = await getAgentPatternById({id: record.patternSigRef})
  //循环runPatternData.data.patternAgents的数据找到其中asmParentPath不包含'/'的数据
  let checkPatternWaypoint = runPatternData.data.patternAgents.filter(item => item.asmParentPath.indexOf('/') == -1)
  //需要数据,agentId,运行样式详情，实例详情
  let isShowGeojsonData = deepCopy(store.getters.getGeojsonData)
  // 查找 isShowGeojsonData 中 value 等于 3 的对象的索引
  const index = isShowGeojsonData.findIndex(item => item.value == '3');
  if (index !== -1) {
      // 如果找到了符合条件的对象，则替换其 wayTableData 属性
      isShowGeojsonData[index].wayTableData = checkPatternWaypoint[0];
      isShowGeojsonData[index].patternData = runPatternData.data;
      isShowGeojsonData[index].agentId = checkPatternWaypoint[0].agentId;
  } else {
      // 如果没有找到符合条件的对象，则添加新的对象到 isShowGeojsonData 中
      isShowGeojsonData.push({
          name: '路径设置',
          value: '3',
          agentId: checkPatternWaypoint[0].agentId,
          // viewer: wayPointViewer.value,
          wayTableData: checkPatternWaypoint[0],
          patternData: runPatternData.data
      });
  }
  // 提交 mutation 更新 Vuex 中的数据
  store.commit('SET_GEOJSON_DATA', isShowGeojsonData);
}

let campSig = ref(store.getters.getUserCheckCampSig.campSig)

// 定义load方法加载数据
const load = async (id) => {
  let res = await getSimulationById({ key: id });
  if (res.code == 200) {
    if (res.data.runningPatterns.length > 0) {
      let simIns =  await getInstanceBySId({ campSig: campSig.value, key: scenarioId.value })
      patternTable.value = await transParrent(res.data.runningPatterns,simIns.data);
    } else {
      patternTable.value = [];
      message.info('无运行样式！');
    }
  }
};

/**
 * 将数据转换为树状结构，其中每个父节点包含其子节点的详细信息。
 * @param {Array} data - 包含父节点和子节点信息的数组。
 * @returns {Array} - 转换后的树状结构数组。
 */
async function transParrent (data,simIns) {
  const result = [];
  const parentMap = new Map();

  for (const item of data) {
    if (!item.patternAgentUpdates) {
      continue;
    }
    for (const agent of item.patternAgentUpdates) {
      if (agent.patternAgentInstId) {
        //循环想定中所有的实例
        for (const element of simIns) {
          if(agent.patternAgentInstId == element.agentId) {
            // 父级节点
            const parent = {
              key: element.agentId,
              agentName: element.agentName + '(' + element.instanceName + ')',
              patternSigRef: item.patternSigRef,
              children: [],
              agentKey: element.agentKey,
            };
            if(element.subAgentInstances) {
              for (const child of element.subAgentInstances) {
                parent.children.push({
                  key: child.agentId,
                  agentName: child.agentName + '(' + child.instanceName + ')',
                  patternSigRef: item.patternSigRef,
                  agentKey: child.agentKey,
                });
              }
            }
            parentMap.set(element.agentId, parent);
          }
        }
      }
    }
  }
  // 将父级节点添加到结果数组中
  parentMap.forEach((parent) => {
    result.push(parent);
  });

  return result;
}

//只能展开一行
const expandedRowKeys = ref([]);
const handleExpand = (expanded, record) => {
    if (expanded) {
        // If a row is expanded, set its key as the only expanded row
        expandedRowKeys.value = [record.key];
    } else {
        // If a row is collapsed, clear the expanded keys
        expandedRowKeys.value = [];
    }
};

watch(()=>props.scenarioId,(newValue)=>{
    scenarioId.value = newValue
    load(newValue)
})
// 使用 defineExpose 暴露方法
defineExpose({
  load
});
</script>

<style scoped>

</style>