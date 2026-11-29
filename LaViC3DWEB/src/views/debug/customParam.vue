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
                        @check="handleCheckedKeysChange"
                    >
                        <template #title="{ title, data }">
                            <span v-if="data.varKeyword">{{ data.varKeyword }}</span>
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
                </div>
            </a-flex>
        </div>
    </div>
</template>

<script setup>
import { ref,onMounted,watch,defineProps,toRefs,nextTick } from "vue" 
import uplotDom from "./uplotDom.vue";
import { useStore } from 'vuex';
import { getDebugInstanceBySId } from '../../utils/cesium'
import { message } from "ant-design-vue";

const store = useStore(); // 获取 Vuex store 实例
let props = defineProps({
    userdef: {  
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
let ParaType = 'vardefs'
let dbLoading = ref(false)
//参数列表
let userdefData = toRefs(props).userdef
//实例列表
let paramExampleData = ref([])
// 构建一个 Map 以存储 paramExampleData 的信息
const paramExampleDataMap = new Map();

// 数据存储呈现
let paramDataList = ref([])
// 数据存储呈现
let lastCheckedKeys = [];  // 用于存储上一次的 checkedKeys
const handleCheckedKeysChange = (newCheckedKeys) => {
    // 创建一个 key -> childNode 映射，避免多次循环
    const childNodeMap = {};
    paramExampleData.value.forEach(element => {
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
        paramDataList.value = paramDataList.value.filter(param => !removedKeysSet.has(param.key));
        // DelUplots()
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
    // await load()
    dbLoading.value = true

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
                const children = value.vardefs;
                if (Array.isArray(children)) {
                    for (let i = 0; i < children.length; i++) {
                        children[i].agentId = key
                        children[i].agentName = value.agentKeyword
                        children[i].Param = []; // 直接为每个 child 添加 Param 属性
                        // 设置子节点的 key 为 varSig
                        children[i].key = key + '_' + children[i].varSig;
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

    // 所有数据处理完成后，将 Map 转换回数组，并更新响应式数据
    paramExampleData.value = Array.from(paramExampleMap.values());

    // 所有逻辑完成后，更新加载状态
    dbLoading.value = false;
};

// 定义处理单批次数据的函数
const processBatch = (batch, paramExampleMap, baseTimestamp) => {
    // 遍历批次数据
    batch.forEach((value) => {
        // 注意：属性名可能是agentId或agentid，varName或varname，根据实际数据调整
        const agentId = value.agentid;
        const varname = value.varname;
        if (!agentId || !varname) {
            console.warn('数据缺少agentId或varName:', value);
            return;
        }
        
        // 遍历paramExampleMap中的所有条目
        for (const [mapKey, paramExample] of paramExampleMap.entries()) {
            // 检查是否是我们要找的agentId
            if (mapKey === agentId && paramExample && paramExample.children && paramExample.children.length > 0) {
                paramExample.children.forEach(item => {
                    //原对比的是item.sig，但因为有的sig与varKeyword不同，所以使用item.varKeyword
                    if (varname === item.varKeyword) {
                        const rowData = { ...value }; // 复制所有属性

                        // 计算并设置 timestamp 的差值
                        if (value.timestamp !== undefined) {
                            rowData["timestamp"] = value.timestamp - baseTimestamp; // 设置为 timestamp - baseTimestamp
                        }

                        // 合成 position 字段
                        if (value.content_position_x !== undefined && 
                            value.content_position_y !== undefined && 
                            value.content_position_z !== undefined) {
                            rowData["position"] = `${value.content_position_x},${value.content_position_y},${value.content_position_z}`;
                        }

                        // 合成 location 字段
                        if (value.content_location_lon !== undefined && 
                            value.content_location_lat !== undefined && 
                            value.content_location_hgt !== undefined && 
                            value.content_location_ref !== undefined) {
                            
                            const lon = value.content_location_lon;
                            const lat = value.content_location_lat;
                            const hgt = value.content_location_hgt;
                            const ref = value.content_location_ref;

                            // 判断纬度方向
                            const latDirection = lat >= 0 ? 'N' : 'S';  // 纬度大于等于0为北纬，反之为南纬
                            const formattedLat = Math.abs(lat);  // 获取纬度的绝对值

                            // 判断经度方向
                            const lonDirection = lon >= 0 ? 'E' : 'W';  // 经度大于等于0为东经，反之为西经
                            const formattedLon = Math.abs(lon);  // 获取经度的绝对值

                            // 合成带有方向的 location 字段
                            rowData["location"] = `${formattedLon}°${lonDirection}, ${formattedLat}°${latDirection}, ${hgt}, ${ref}`;
                        }

                        // 根据数据类型设置 typeValue
                        const type = value.data_type;
                        if (type === 'position') {
                            rowData["typeValue"] = rowData["position"];
                            // 确保数值型字段可用于图表
                            rowData["content_position_x"] = parseFloat(value.content_position_x);
                            rowData["content_position_y"] = parseFloat(value.content_position_y);
                            rowData["content_position_z"] = parseFloat(value.content_position_z);
                        } else if (type === 'location') {
                            rowData["typeValue"] = rowData["location"];
                            // 确保数值型字段可用于图表
                            rowData["content_location_lon"] = parseFloat(value.content_location_lon);
                            rowData["content_location_lat"] = parseFloat(value.content_location_lat);
                            rowData["content_location_hgt"] = parseFloat(value.content_location_hgt);
                        } else if (type === 'number') {
                            rowData["typeValue"] = parseFloat(value.content_number);
                            rowData["content_number"] = parseFloat(value.content_number);
                        } else if (type === 'strings') {
                            rowData["typeValue"] = value.content_string;
                        } else if (type === 'integer') {
                            rowData["typeValue"] = parseInt(value.content_integer);
                            rowData["content_integer"] = parseInt(value.content_integer);
                        }
                        
                        // 将合成后的 rowData 添加到 item.Param
                        item.Param.push(rowData);
                        
                        // 确保varKeyword字段存在，用于图表标题
                        if (!item.varKeyword) {
                            item.varKeyword = item.varSig;
                        }
                    }
                });
            }
        }
    });
};

/**
 * 1.判断是否为暂停状态
 * 2.请求接口获取OriginalData后地址
 * 3.请求想定的实例列表
 * 4.读取debugdata下actionexec通过agentId进行分类
 */
watch(()=>props.userdef,(newValue)=>{
    nextTick(()=>{
        if(newValue.length > 0) {
            loadParamHandle(userdefData.value)
        }else{
            message.error('当前debug数据为空！')
        }
    })
},{immediate: true,deep: true})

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