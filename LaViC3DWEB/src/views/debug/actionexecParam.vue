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
import { ref,onMounted,watch,defineProps,toRefs,nextTick } from "vue" 
import uplotDom from "./uplotDom.vue";
import { useStore } from 'vuex';
import {getDebugInstanceBySId} from '../../utils/cesium'
import { message } from "ant-design-vue";
import ActionUplotAttch from "./actionUplot-attch.vue";

const store = useStore(); // 获取 Vuex store 实例
let props = defineProps({
    actionexec: {  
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
let ParaType = 'axtionexec'
let dbLoading = ref(false)
//参数列表
let actionexecData = toRefs(props).actionexec
//实例列表
let paramExampleData = ref([])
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
        if(element.children && element.children.length > 0) {
            element.children.forEach(childNode => {
                childNodeMap[childNode.key] = childNode;
            });
        }else if(element.Param) {
            // element.Param.forEach(childNode => {
            //     childNodeMap[childNode.key] = childNode;
            // });
            childNodeMap[element.key] = element;
        }
    });

    // 使用 Set 来存储 checkedKeys，提升查找性能
    const newCheckedKeysSet = new Set(newCheckedKeys);
    const lastCheckedKeysSet = new Set(lastCheckedKeys);

    // 用于存储 actionexec115-attach-detach 相关的节点
    const actionAttachDetachData = {};

    // 1. 查找被移除的键（lastCheckedKeys 中但不在 newCheckedKeys 中）
    const removedKeys = [...lastCheckedKeysSet].filter(key => !newCheckedKeysSet.has(key));

    // 从 paramDataList 中移除对应的键
    if (removedKeys.length > 0) {
        const removedKeysSet = new Set(removedKeys);
        paramDataList.value = paramDataList.value.filter(param => !removedKeysSet.has(param.key));

        // 如果移除了 'actionexec115-attach-detach'，清空相关数据
        if (removedKeysSet.has('actionexec115-attach-detach')) {
            actionAttachDetachDataStore.value = {};
        }
        // DelUplots()
    }

    // 2. 查找新增的键（newCheckedKeys 中但不在 lastCheckedKeys 中）
    const addedKeys = [...newCheckedKeysSet].filter(key => !lastCheckedKeysSet.has(key));

    // 将新增的子节点添加到 paramDataList
    if (addedKeys.length > 0) {
        addedKeys.forEach(item => {
            const childNode = childNodeMap[item];
            if(item === "actionexec115-attach-detach") {
                actionAttachDetachData.value = childNode;
            }else if (childNode) {
                paramDataList.value.push(childNode);
            }
        });
    }
    // 通过重新赋值数组来强制触发 Vue 的响应式
    paramDataList.value = [...paramDataList.value];  // 确保触发 watcher

     // 存储 actionexec115-attach-detach 数据，供渲染 ActionUplotAttch 使用
     if (actionAttachDetachData.value && actionAttachDetachData.value.key) {
        // 在这里可以通过 Vue 的方式存储 actionAttachDetachData
        actionAttachDetachDataStore.value = actionAttachDetachData.value;
    }else{
        actionAttachDetachDataStore.value = {}
    }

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
            paramExampleData.value = Object.entries(res.data).map(([key, value]) => {
                // 直接操作 vardefs 引用，避免创建多余对象
                const children = value.axns;
                if (Array.isArray(children)) {
                    for (let i = 0; i < children.length; i++) {
                        children[i].agentId = key
                        children[i].agentName = value.agentName
                        children[i].Param = []; // 直接为每个 child 添加 Param 属性
                        // 设置子节点的 key 为 varSig
                        children[i].key = key + '_' + children[i].scriptId;
                    }
                }
                // 将当前数据添加到 paramExampleDataMap 中
                if (!paramExampleDataMap.has(key)) {
                    paramExampleDataMap.set(key, new Map());
                }

                const childrenMap = paramExampleDataMap.get(key);

                children.forEach(child => {
                    childrenMap.set(child.key, child);  // 通过子节点的 key 存储子节点
                });

                return {
                    key,
                    title: value.agentKeyword,
                    children,
                };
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

    // 将 paramExampleData.value 转为 Map 结构（键为 agentId，值为 paramExample 对象）
    const paramExampleMap = new Map();
    
    // 正确构建paramExampleMap
    paramExampleData.value.forEach(item => {
        paramExampleMap.set(item.key, item);
    });

    // 批次大小：每次处理的记录数
    const batchSize = 1000;
    let index = 0; // 当前处理的起始位置

    // 定义分批处理函数为 Promise，确保可以等待处理完成
    const processNextBatch = () => {
        return new Promise((resolve) => {
            const process = () => {
                // 从 values 中取出当前批次的数据
                const batch = values.slice(index, index + batchSize);

                // 调用独立的批处理函数处理当前批次数据
                processBatch(batch, paramExampleMap, baseTimestamp.value);

                // 更新起始位置，准备下一批次
                index += batchSize;

                // 如果还有未处理的数据，延迟处理下一批次
                if (index < values.length) {
                    setTimeout(process, 0); // 避免阻塞主线程
                } else {
                    resolve(); // 当前所有批次处理完成
                }
            };

            process(); // 开始处理第一批数据
        });
    };

    // 等待所有批次处理完成
    await processNextBatch();

    // 所有数据处理完成后，更新 paramExampleData.value
    // 从 paramExampleMap 中提取最新的数据
    paramExampleData.value = Array.from(paramExampleMap.values());

    // 所有逻辑完成后，更新加载状态
    dbLoading.value = false;
};

// 定义处理单批次数据的函数
const processBatch = (batch, paramExampleMap, baseTimestamp) => {
    // 遍历批次数据
    batch.forEach((value) => {
        // 注意：属性名可能是agentId或agentid，actionKeyword或actionkeyword，根据实际数据调整
        const agentId = value.agentid;
        const actionkeyword = value.actionkeyword;
        
        if (!actionkeyword) {
            // 获取 childagentid 和 parentagentid 的值
            const childagentId = value.childagentid;
            const parentAgentId = value.parentagentid;

            // 从 paramExampleMap 中获取相关数据
            const childExample = paramExampleMap.get(childagentId);
            const parentExample = paramExampleMap.get(parentAgentId);
            const paramExample = paramExampleMap.get(agentId);

            // 查找是否已存在 key 为 'actionexec115-attach-detach' 的项
            let attachDetachItem = paramExampleMap.get('actionexec115-attach-detach');

            // 生成 rowData
            const rowData = { ...value }; // 复制所有属性
            
            // 计算并设置 timestamp 的差值
            if (value.timestamp !== undefined) {
                rowData.timestamp = value.timestamp - baseTimestamp;
            }
            
            rowData.triggerValue = 1;
            rowData.key = `${rowData.agentid}-${rowData.actioncalltype}`;
            rowData.agentName = paramExample ? paramExample.title : rowData.key;
            rowData.childName = childExample ? childExample.title : childagentId;
            rowData.ParentName = parentExample ? parentExample.title : parentAgentId;

            if (attachDetachItem) {
                // 如果已存在，直接添加 rowData 到该 Param
                attachDetachItem.Param.push(rowData);
            } else {
                // 如果不存在，推送新的项到 paramExampleMap 中
                paramExampleMap.set('actionexec115-attach-detach', {
                    key: 'actionexec115-attach-detach',
                    title: '结合/分离',
                    Param: [rowData]
                });
            }
        } else {
            // 如果 paramExample 存在且有 children
            const paramExample = paramExampleMap.get(agentId);
            if (paramExample && paramExample.children && paramExample.children.length > 0) {
                paramExample.children.forEach(item => {
                    if (actionkeyword === item.axnKeyword) {
                        // 生成 rowData
                        const rowData = { ...value }; // 复制所有属性
                        
                        // 计算并设置 timestamp 的差值
                        if (value.timestamp !== undefined) {
                            rowData.timestamp = value.timestamp - baseTimestamp;
                        }
                        
                        rowData.triggerValue = 1;
                        item.Param.push(rowData);
                    }
                });
            }
        }
    });
};



// watch(()=>store.getters.getStartSimlitionStatus,(newVal)=>{
    //
    /**
     * 1.判断是否为暂停状态
     * 2.请求接口获取OriginalData后地址
     * 3.请求想定的实例列表
     * 4.读取debugdata下actionexec通过agentId进行分类
     */
    // readFile('/debugDB/gaeactor_data.db');
// })
watch(()=>props.actionexec,(newValue)=>{
    nextTick(()=>{
        if(newValue && newValue.length > 0) {
            loadParamHandle(actionexecData.value)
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