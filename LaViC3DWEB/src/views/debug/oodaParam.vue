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
                        :tree-data="oodaParamData"
                        @check="handleCheckedKeysChange"
                    >
                        <template #title="{ title }">
                            <!-- <span v-if="data.axnKeyword">{{ data.axnKeyword }}</span>
                            <span v-else>{{ title }}</span> -->
                            <span>{{ title }}</span>
                        </template>
                    </a-tree>
                    <div class="dragLine" @mousedown="onMouseDown"></div>
                </div>
                <!-- 数据呈现区 -->
                <div class="paramData" :style="{width: paramDataWidth + '%' }" id="uplot-container">
                    <uplotDom
                    :type="ParaType"
                    :paramDataList="oodaParamDataList"
                    :baseTimestamp="baseTimestamp"
                    />
                </div>
            </a-flex>
        </div>
    </div>
</template>

<script setup>
import { ref,onMounted,watch,defineProps,toRefs,nextTick } from "vue" 
import {getDebugInstanceBySId} from '../../utils/cesium'
import { message } from "ant-design-vue";
import { useStore } from 'vuex';
import uplotDom from './uplotDom.vue'

const store = useStore(); // 获取 Vuex store 实例
let props = defineProps({
    ooda: {  
        type: Array
    }
})
// 存储paramExample和paramData的宽度
const paramExampleWidth = ref(20);  // 默认20%
const paramDataWidth = ref(80);  // 默认80%
let ParaType = 'ooda'
let dbLoading = ref(false)
//参数列表
let oodaData = toRefs(props).ooda
//实例列表
let oodaParamData = ref([])
// 构建一个 Map 以存储 paramExampleData 的信息
let paramExampleDataMap = new Map();
//复选节点
let checkedKeys = ref([])
//展开树节点
let expandedKeys = ref([])
//选中树节点
let selectedKeys = ref([])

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
            // 使用 Map 存储数据
            paramExampleDataMap = new Map(
                Object.entries(res.data).map(([key, value]) => {
                    // 直接操作 vardefs 引用，避免创建多余对象
                    const children = value.oodas;
                    return [
                        key,
                        {
                            key,
                            title: value.agentKeyword,
                            children,
                        }
                    ];
                })
            );
        }
    } catch (error) {
        // 处理请求错误
        console.error('请求实例数据时发生错误:', error);
        message.error('ooda请求实例数据时发生错误!');
    }
};

/**
 * 
 * 分析db文件，agentid相同时添加到对象中
 */
 let baseTimestamp = ref()
 const loadParamHandle = async (data) => {
    // 等待实例列表加载完成
    await load();

    // 新的数据格式是对象数组，直接使用
    const values = data; // 数据值数组
   
    // 设置基准时间戳为第一条记录的时间戳
    baseTimestamp.value = values[0]?.ooda_sim_timestamp || 0;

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
                processBatch(batch, baseTimestamp.value);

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

    // 所有逻辑完成后，更新加载状态
    dbLoading.value = false;
};

// 定义处理单批次数据的函数
const processBatch = (batch, baseTimestamp) => {
    batch.forEach((value) => {
        // 直接从对象中获取属性
        const srcAgentId = value.src_agentid;
        const dstAgentId = value.dst_agentid;
        const srcAgentIdName = paramExampleDataMap.get(srcAgentId)?.title || '';
        const dstAgentIdName = paramExampleDataMap.get(dstAgentId)?.title || '';
        const key = `${srcAgentId}-${dstAgentId}`;

        // 创建行数据对象
        let rowData = {
            ...value, // 复制所有属性
            srcAgentIdName,
            dstAgentIdName,
        };

        // 计算并设置 timestamp 的差值
        if (value.ooda_sim_timestamp !== undefined) {
            rowData.timestamp = value.ooda_sim_timestamp - baseTimestamp;
        }
        
        rowData.triggerValue = 1;

        const generatedId = generateUniqueId(8);
        const oodaParamIndex = `${generatedId}-${srcAgentId}-${dstAgentId}`;
        rowData.key = oodaParamIndex;
        rowData.title = `${rowData.ooda_type}(${rowData.srcAgentIdName}---${rowData.dstAgentIdName})`;

        // 格式化位置数据并添加到 rowData
        rowData.srcPosition = `${formatPosition(rowData.src_lon, rowData.src_lat)},${rowData.src_hgt},${rowData.src_ref}`;
        rowData.dstPosition = `${formatPosition(rowData.dst_lon, rowData.dst_lat)},${rowData.dst_hgt},${rowData.dst_ref}`;

        // 检查是否已经有该 key 或反向 key
        let existingEntry = oodaParamData.value.find(entry => 
            entry.key === key || entry.key === `${dstAgentId}-${srcAgentId}`
        );

        if (existingEntry) {
            // 如果已经存在，检查 children 中是否已有相同 key
            let existingChild = existingEntry.children.find(child => 
                child.key === `${srcAgentId}-${dstAgentId}-${rowData.ooda_type}`
            );

            if (existingChild) {
                // 如果有相同 key，添加到该条数据的 Param 中
                existingChild.Param.push(rowData);
            } else {
                // 如果没有相同 key，添加新的对象到 children
                existingEntry.children.push({
                    key: `${srcAgentId}-${dstAgentId}-${rowData.ooda_type}`,
                    title: `${srcAgentIdName}---${dstAgentIdName}---${rowData.ooda_type}`,
                    Param: [rowData]
                });
            }
        } else {
            // 如果不存在，创建新条目并添加到 oodaParamData.value
            oodaParamData.value.push({
                key,
                title: `${srcAgentIdName}---${dstAgentIdName}`,
                srcAgentIdIndex: srcAgentId,
                dstAgentIdIndex: dstAgentId,
                srcAgentIdName,
                dstAgentIdName,
                children: [{
                    key: `${srcAgentId}-${dstAgentId}-${rowData.ooda_type}`,
                    title: `${srcAgentIdName}---${dstAgentIdName}---${rowData.ooda_type}`,
                    Param: [rowData]
                }]
            });
        }
    });
};

// 定义生成唯一标识符的函数
const generateUniqueId = (length) => {
    const characters = 'ABCDEFGHIJKLMNOPQRSTUVWXYZabcdefghijklmnopqrstuvwxyz0123456789';
    let result = '';
    for (let i = 0; i < length; i++) {
        result += characters.charAt(Math.floor(Math.random() * characters.length));
    }
    return result;
};

// 格式化位置（经度、纬度）
const formatPosition = (lon, lat) => {
    const latSign = lat >= 0 ? 'N' : 'S';
    const lonSign = lon >= 0 ? 'E' : 'W';
    return `${Math.abs(lon)}°${lonSign},${Math.abs(lat)}°${latSign}`;
};

/**
 * 处理勾选
 */
// 数据存储呈现
let oodaParamDataList = ref([])
// 数据存储呈现
let lastCheckedKeys = [];  // 用于存储上一次的 checkedKeys
const handleCheckedKeysChange = (newCheckedKeys) =>{
    // 创建一个 key -> childNode 映射，避免多次循环
    const childNodeMap = {};
    oodaParamData.value.forEach(element => {
        element.children.forEach(childNode => {
            childNodeMap[childNode.key] = childNode;
        });
    });

    // 使用 Set 来存储 checkedKeys，提升查找性能
    const newCheckedKeysSet = new Set(newCheckedKeys);
    const lastCheckedKeysSet = new Set(lastCheckedKeys);

    // 1. 查找被移除的键（lastCheckedKeys 中但不在 newCheckedKeys 中）
    const removedKeys = [...lastCheckedKeysSet].filter(key => !newCheckedKeysSet.has(key));

    // 从 paramDataList 中移除对应的键
    if (removedKeys.length > 0) {
        const removedKeysSet = new Set(removedKeys);
        oodaParamDataList.value = oodaParamDataList.value.filter(param => !removedKeysSet.has(param.key));
        // DelUplots()
    }

    // 2. 查找新增的键（newCheckedKeys 中但不在 lastCheckedKeys 中）
    const addedKeys = [...newCheckedKeysSet].filter(key => !lastCheckedKeysSet.has(key));

    // 将新增的子节点添加到 paramDataList
    if (addedKeys.length > 0) {
        addedKeys.forEach(item => {
            const childNode = childNodeMap[item];
            if (childNode) {
                oodaParamDataList.value.push(childNode);
            }
        });
    }
    // 通过重新赋值数组来强制触发 Vue 的响应式
    oodaParamDataList.value = [...oodaParamDataList.value];  // 确保触发 watcher

    // 3. 更新 lastCheckedKeys 和 checkedKeys
    lastCheckedKeys = newCheckedKeys;
    checkedKeys.value = newCheckedKeys;
}

watch(()=>props.ooda,(newValue)=>{
    nextTick(()=>{
        if(newValue && newValue.length > 0) {
            loadParamHandle(oodaData.value)
        }else{
            message.error('当前debug数据为空！')
        }
    })
}, { immediate: true, deep: true })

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
    height:100%
}

.customParam-container .paramExample{
    height: 100%;
    padding: 5px;
    overflow-y: auto;
    border: 1px solid #fff;
    position: relative;
    box-shadow: 2px 0px 5px rgba(255, 255, 255, 0.3); /* 设置阴影效果 */
}

.customParam-container .paramData{
    height: 100%;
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
    height: 100%;
    display: flex;
    justify-content: center;
    align-items: center;
}

</style>