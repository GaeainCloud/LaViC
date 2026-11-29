<template>
    <div class="customParam-container">
        <div v-if="dbLoading" class="spinLoading">
            <a-spin />
        </div>
        <div v-else style="height:100%">
            <a-flex style="height:100%">
                <!-- 实例选择区 -->
                <div class="paramExample" :style="{width: paramExampleWidth + '%' }">
                    <a-tree
                        v-model:expandedKeys="expandedKeys"
                        v-model:selectedKeys="selectedKeys"
                        v-model:checkedKeys="checkedKeys"
                        checkable
                        :tree-data="paramExampleData"
                        :key="treeKey"
                        @check="handleCheckedKeysChange"
                    >
                        <template #title="{ title, data }">
                            <span v-if="data.axnKeyword">{{ data.axnKeyword }}</span>
                            <span v-else>{{ title }}</span>
                        </template>
                    </a-tree>
                    <div class="dragLine" @mousedown="onMouseDown"></div>
                </div>
                <!-- 数据呈现区 -->
                <div class="paramData" :style="{width: paramDataWidth + '%' }" id="uplot-container">
                    <uplotDom
                        :type="ParaType"
                        :paramDataList="paramDataList"
                        :baseTimestamp="baseTimestamp"
                    />
                    <ActionUplotAttch 
                        v-if="actionAttachDetachDataStore.key" 
                        :data="actionAttachDetachDataStore"
                    />
                </div>
            </a-flex>
        </div>
    </div>
</template>

<script setup>
import { ref,onMounted,onBeforeUnmount,watch,defineProps,toRefs,nextTick } from "vue" 
import uplotDom from "./uplotDom.vue";
import { useStore } from 'vuex';
import {getDebugInstanceBySId} from '../../utils/cesium'
import { message } from "ant-design-vue";
import ActionUplotAttch from "./actionUplot-attch.vue";

const store = useStore(); // 获取 Vuex store 实例
let props = defineProps({
    agentpos: {  
        type: Array
    }
})
// 存储paramExample和paramData的宽度
const paramExampleWidth = ref(20);  // 默认20%
const paramDataWidth = ref(80);  // 默认80%
//复选节点
let checkedKeys = ref([])
//展开树节点
let expandedKeys = ref([])
//选中树节点
let selectedKeys = ref([])
let ParaType = 'agentpos'
let dbLoading = ref(false)
//参数列表
let agentposData = toRefs(props).agentpos
//实例列表
let paramExampleData = ref([])
// 用于刷新树
let treeKey = ref(0)
// 构建一个 Map 以存储 paramExampleData 的信息
const paramExampleDataMap = new Map();
// 用于存储 actionexec115-attach-detach 相关的节点
const actionAttachDetachDataStore = ref({});

// 数据存储呈现
let paramDataList = ref([])
// 数据存储呈现
let lastCheckedKeys = [];  // 用于存储上一次的 checkedKeys
const handleCheckedKeysChange = (newCheckedKeys) => {
    // 创建一个 key -> childNode 映射，避免多次循环
    const childNodeMap = {};
    paramExampleData.value.forEach(element => {
        childNodeMap[element.key] = element;
    });

    // 使用 Set 来存储 checkedKeys，提升查找性能
    const newCheckedKeysSet = new Set(newCheckedKeys);
    const lastCheckedKeysSet = new Set(lastCheckedKeys);

    // 1. 查找被移除的键（lastCheckedKeys 中但不在 newCheckedKeys 中）
    const removedKeys = [...lastCheckedKeysSet].filter(key => !newCheckedKeysSet.has(key));

    // 从 paramDataList 中移除对应的键
    if (removedKeys.length > 0) {
        const removedKeysSet = new Set(removedKeys);
        paramDataList.value = paramDataList.value.filter(param => !removedKeysSet.has(param.key));
    }

    // 2. 查找新增的键（newCheckedKeys 中但不在 lastCheckedKeys 中）
    const addedKeys = [...newCheckedKeysSet].filter(key => !lastCheckedKeysSet.has(key));

    // 将新增的子节点添加到 paramDataList
    if (addedKeys.length > 0) {
        addedKeys.forEach(item => {
            const childNode = childNodeMap[item];
            if (childNode) {
                paramDataList.value.push(childNode);
            }
        });
    }
    // 通过重新赋值数组来强制触发 Vue 的响应式
    paramDataList.value = [...paramDataList.value];  // 确保触发 watcher

    // 3. 更新 lastCheckedKeys 和 checkedKeys
    lastCheckedKeys = newCheckedKeys;
    checkedKeys.value = newCheckedKeys;
};

// 在组件挂载时读取 .db 文件
onMounted(async () => {
    dbLoading.value = true
    // loadParamHandle会通过watch自动调用
});

//加载当前想定的实例列表
const load = async () => {
    const openScenarios = store.getters.getopenScenarios;

    // 检查当前打开的想定
    if (!openScenarios) {
        message.error('当前打开想定为空！');
        return;
    }

    try {
        const res = await getDebugInstanceBySId({
            key: openScenarios
        });

        if (res.code === 200) {
            // 清空现有数据
            paramExampleData.value = [];
            // 将当前数据添加到 paramExampleDataMap 中
            Object.entries(res.data).forEach(([key, value]) => {
                paramExampleDataMap.set(key, {
                    key,
                    title: value.agentKeyword,
                    agentKeyword: value.agentKeyword
                });
            });
        }
    } catch (error) {
        // 处理请求错误
        console.error('请求实例数据时发生错误:', error);
        message.error('请求实例数据时发生错误!')
    }
};

/**
 * 
 * 分析db文件，agentid相同时添加到对象中
 */
 let baseTimestamp = ref()
// 加载参数处理方法
const loadParamHandle = async (data) => {
    // 等待实例列表加载完成
    await load();

    // 新的数据格式是对象数组，直接使用
    const values = data; // 数据值数组
   
    // 设置基准时间戳为第一条记录的时间戳
    baseTimestamp.value = values[0]?.timestamp || 0;

    // 按照agentid对数据进行分组
    const agentGroups = {};
    
    // 遍历数据，按agentid分组
    values.forEach(value => {
        const agentId = value.agentid;
        if (!agentGroups[agentId]) {
            agentGroups[agentId] = [];
        }
        agentGroups[agentId].push(value);
    });
    
    // 为每个agent创建一个节点
    Object.entries(agentGroups).forEach(([agentId, agentData]) => {
        // 获取agent信息
        const agentInfo = paramExampleDataMap.get(agentId);
        const agentKeyword = agentInfo?.agentKeyword || agentData[0].agentkeyword || `Agent_${agentId}`;
        
        // 创建节点
        const node = {
            key: agentId,
            title: agentKeyword,
            agentKeyword: agentKeyword,
            Param: []
        };
        
        // 处理每条数据
        agentData.forEach(value => {
            // 创建行数据对象
            const rowData = { ...value }; // 复制所有属性
            
            // 计算并设置 timestamp 的差值
            if (value.timestamp !== undefined) {
                rowData.timestamp = (value.sim_time !== undefined) ? value.sim_time : (value.timestamp - baseTimestamp.value) / 1000;
            }
            
            // 设置triggerValue为1，用于在图表中显示
            rowData.triggerValue = 1;
            
            // 格式化位置信息
            rowData.position = formatPosition(value.longitude, value.latitude, value.amsl, value.ref);
            
            // 添加到Param数组
            node.Param.push(rowData);
        });
        
        // 添加到paramExampleData
        paramExampleData.value.push(node);
    });
    
    // 刷新树
    treeKey.value += 1;

    // 所有逻辑完成后，更新加载状态
    dbLoading.value = false;
};

// 格式化位置（经度、纬度、高度、参考系）
const formatPosition = (lon, lat, amsl, ref) => {
    const latSign = lat >= 0 ? 'N' : 'S';
    const lonSign = lon >= 0 ? 'E' : 'W';
    return `${Math.abs(lon)}°${lonSign}, ${Math.abs(lat)}°${latSign}, ${amsl}m, Ref:${ref}`;
};

watch(()=>props.agentpos,(newValue)=>{
    nextTick(()=>{
        if(newValue && newValue.length > 0) {
            loadParamHandle(agentposData.value)
        }else{
            message.error('当前debug数据为空！')
        }
    })
},{immediate: true, deep: true})

/**
 * 处理调试框拖拽
 */
const onMouseDown = (e) => {
    e.preventDefault()     
    e.stopPropagation()
    document.addEventListener('mousemove', onMouseMove);
    document.addEventListener('mouseup', onMouseUp);
};

// 鼠标按下时的事件
const onMouseMove = (e) => {
    const newWidth = (e.clientX / window.innerWidth) * 100;

    // 限制宽度的最小和最大值
    if (newWidth < 10) {
        paramExampleWidth.value = 10; // 最小宽度10%
        paramDataWidth.value = 90; // 剩余宽度
    } else if (newWidth > 90) {
        paramExampleWidth.value = 90; // 最大宽度90%
        paramDataWidth.value = 10; // 剩余宽度
    } else {
        paramExampleWidth.value = newWidth;
        paramDataWidth.value = 100 - newWidth;
    }
};

const onMouseUp = () => {
  document.removeEventListener('mousemove', onMouseMove);
  document.removeEventListener('mouseup', onMouseUp);
};

// 在组件销毁前清除地图上的实例位置图标
onBeforeUnmount(() => {
  // 清除地图上的所有调试位置图标
  const viewer = window.$viewer;
  if (viewer) {
    // 查找并移除所有以_debuggerPos结尾的实体
    const entitiesToRemove = [];
    viewer.entities.values.forEach(entity => {
      if (entity.id && entity.id.endsWith('_debuggerPos')) {
        entitiesToRemove.push(entity);
      }
    });
    
    // 移除找到的实体
    entitiesToRemove.forEach(entity => {
      viewer.entities.remove(entity);
    });
    
    console.log(`已清除${entitiesToRemove.length}个调试位置图标`);
  }
});

</script>

<style>
.customParam-container{
    /* height:100% */
}

.customParam-container .paramExample{
    /* height: 100%; */
    padding: 5px;
    overflow-y: auto;
    border: 1px solid #fff;
    position: relative;
    box-shadow: 2px 0px 5px rgba(255, 255, 255, 0.3); /* 设置阴影效果 */
}

.customParam-container .paramData{
    /* height: 100%; */
    padding: 5px;
    overflow-y: auto;
    border: 1px solid #fff;
}

.customParam-container .dragLine{
    position: absolute;
    top: 0;
    right: 0;
    width: 5px;
    height: 100%;
    cursor: ew-resize;
    z-index: 99;
}

.customParam-container .spinLoading{
    width: 100%;
    /* height: 100%; */
    display: flex;
    justify-content: center;
    align-items: center;
}
</style>