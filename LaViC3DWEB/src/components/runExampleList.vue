<template>
    <div class="runList" :style="{ width: !isShowRightBtn ? '100%' : 'auto', maxHeight: '95%' }"
        v-if="runExampleListData.length > 0 && !isPassStation">
        <div style="color: #fff;cursor: pointer;padding: 5px;"
            :style="{ backgroundColor: checkCampSig.isSelect ? 'rgba(0,0,0,0.2)' : '' }" @click="changeShowGeoDetail"
            v-if="checkCampSig">{{ checkCampSig.campName }}({{ totalCount }})</div>
        <!-- 己方实例树 -->
        <a-tree v-model:expandedKeys="expandedKeys" blockNode v-model:selectedKeys="selectedAgentId"
            :fieldNames="{ children: 'children', title: 'title', key: 'key' }" @select="selectIntelToMap"
            :tree-data="runExampleListData">
            <template #title="{ key: treeKey, title, healthPoint }">
                <a-dropdown :trigger="['contextmenu']" @contextmenu="e => onContextMenu(treeKey, e)">
                    <div style="display: flex;justify-content: space-between;height: 20px;">
                        <p>
                            {{ title }}
                            <span v-if="getChildCount(runExampleListData, treeKey) > 0">&nbsp;({{
                                getChildCount(runExampleListData, treeKey) + 1}})</span>
                            <span v-else>&nbsp;(1)</span>
                        </p>
                        <div v-if="!isShowRightBtn">

                            <svg t="1715681533191" v-if="healthPoint != 0" class="icon" viewBox="0 0 1024 1024"
                                version="1.1" xmlns="http://www.w3.org/2000/svg" p-id="4321" width="15" height="15">
                                <path
                                    d="M0 704h208v192H0zM272 512h208v384H272zM544 288h208v608H544zM816 128h208v768H816z"
                                    p-id="4322" fill="#1afa29"></path>
                            </svg>
                            <svg t="1715683810311" v-else class="icon" viewBox="0 0 1024 1024" version="1.1"
                                xmlns="http://www.w3.org/2000/svg" p-id="2741" width="15" height="15">
                                <path
                                    d="M0 704h208v192H0zM272 512h208v384H272zM544 288h208v608H544zM816 128h208v768H816z"
                                    p-id="2742" fill="#dbdbdb"></path>
                            </svg>
                        </div>
                    </div>
                    <template v-if="isShowRightBtn && !heartbeat" #overlay>
                        <a-menu>
                            <a-menu-item key="1">
                                <a-button :disabled="heartbeat" @click="handleRemoveIns(treeKey)"
                                    style="color: #000 !important;" title="从想定中删除该该实例" type="link">删除</a-button>
                            </a-menu-item>
                        </a-menu>
                    </template>
                </a-dropdown>
            </template>
        </a-tree>
    </div>
</template>

<script setup>
import { ref, onMounted, defineEmits, defineProps, watch, nextTick, toRefs } from "vue"
import { message } from 'ant-design-vue';
import {
    getAgentInstByParentId, getInstanceBySId, getOodaAgentInst, deleteInstInSimulation, findUserByToken
} from '../utils/cesium'
import { useStore } from 'vuex';
import deepCopy from '/public/js/deepCopy.js';//深拷贝
import { getAgentRuntimeState, getAttachAgents } from '../utils/agentModule.js';
import {
    buildConfiguredAgentTree,
    countAgentTreeNodes,
    flattenRuntimeAgentTree,
    promoteSeparatedAgents,
    reconcileRuntimeAgentTree
} from '../utils/runtimeAgentTree.js';

const store = useStore(); // 获取 Vuex store 实例
const runExampleListData = ref([])
const expandedKeys = ref([''])
const emit = defineEmits(['changeType', 'agentIdData', 'agentValueChange', 'getRunIns']);
const props = defineProps({
    agentValue: {
        type: Number
    },
    openScenarios: {
        type: String,
        defatult: () => ''
    },
    campSig: {
        type: String,
        defatult: () => ''
    },
    isShowRightBtn: {
        type: Boolean,
        default: () => false
    },
    getInsTree: {
        type: Object,
        default: () => null
    },
})
let getInsTree = toRefs(props).getInsTree
let isShowRightBtn = toRefs(props).isShowRightBtn
const agentValueData = ref(props.agentValue)
let openScenarios = toRefs(props).openScenarios
let checkInsList = ref([]);//路径列表
let checkCampSig = ref(null)
let logsInsList = ref(null)
let selectedAgentId = ref([])
let campSig = props.campSig ? toRefs(props).campSig : ref(store.getters.getUserCheckCampSig.campSig)
const isPassStation = sessionStorage.getItem('isPassStation') === 'false' ? false : true
watch(() => store.getters.getopenScenarios, (newVal) => {
    if (isShowRightBtn.value) {
        openScenarios.value = newVal
        getRunExample()
    }
})

watch(() => store.getters.getUserCheckCampSig, (newVal) => {
    checkCampSig.value = newVal
    checkCampSig.value.isSelect = false
})

//监听getCheckCommInsAgentId的变化
watch(() => store.getters.getCheckCommInsAgentId, (newVal) => {
    if (newVal) {
        selectedAgentId.value = [newVal]
    }
    if (!newVal) {
        // 获取到存储的所有primitive对象的map
        const primitive = store.getters.getPrimitiveModel;
        // 获取cesium的其他集合
        let circlePrimitive = store.getters.getPrimitiveColl;
        // 获取到label集合
        const labelPrimitives = store.getters.getLabelPrimitiveColl;
        for (const [key, value] of primitive) {
            if (key.includes('_gainCircle') || key.includes('_lossCircle') || key.includes('_powerCircle') || key.includes('_gainLabel') || key.includes('_lossLabel') || key.includes('_powerLabel')) {
                circlePrimitive.remove(value)
                labelPrimitives.remove(value)
                store.commit('REMOVE_PrimitiveModel', key)
            } 
        }
    }
})

//监听分离实例树的变化
watch(() => store.getters.getSeparateInstanceList, async (newVal) => {
    if (!isShowRightBtn.value || !heartbeat.value || !Array.isArray(newVal)) return;
    const nextTree = promoteSeparatedAgents(runExampleListData.value, newVal);
    if (nextTree === runExampleListData.value) return;
    runExampleListData.value = nextTree;
    agentValueData.value = countAgentTreeNodes(nextTree);
    store.commit('SET_runningInsList', nextTree);
    getRunExampleMapIcon();
    await nextTick(() => onTreeLoaded(nextTree));
}, { deep: true });

const isRunningStatus = (status) => Boolean(status && status !== 'Unstart');
const heartbeat = ref(isRunningStatus(store.getters.getSimulationStatus))
watch(() => store.getters.getSimulationStatus, (newValue) => {
    const wasRunning = heartbeat.value;
    heartbeat.value = isRunningStatus(newValue);
    if (wasRunning !== heartbeat.value && isShowRightBtn.value) {
        getRunExample();
    }
})

watch(() => store.getters.getRunningInsList, (newValue) => {
    runExampleListData.value = newValue
})

watch(() => store.getters.getUpdateInstanceTree, () => {
    getRunExample()
})

//点击跳转到情报版
const clickToIntelligence = (num, treeKey) => {
    emit('changeType', num, treeKey)
    // emit('agentIdData',agentIdData.value)
}

onMounted(async () => {
    if (isShowRightBtn.value) {
        checkCampSig.value = store.getters.getUserCheckCampSig
        checkCampSig.value.isSelect = false
    }
    await getRunExample()

})

const changeShowGeoDetail = () => {
    checkCampSig.value.isSelect = !checkCampSig.value.isSelect
    let showDrawList = deepCopy(store.getters.getGeojsonData)
    if (checkCampSig.value.isSelect) {
        showDrawList.push({
            name: 'GeoJSON图层',
            value: 1
        });

    } else {
        showDrawList = deepCopy(store.getters.getGeojsonData)
        const index = showDrawList.findIndex(item => item.value === 1);
        // 如果包含 value 等于 1 的项，则删除
        if (index !== -1) {
            showDrawList.splice(index, 1);
        }
    }
    // 提交 mutation 更新 Vuex 中的数据
    store.commit('SET_GEOJSON_DATA', showDrawList);
}

//点击从想定中删除该实例
const handleRemoveIns = (key) => {
    deleteInstInSimulation({
        instKey: key,
        key: openScenarios.value
    }).then(res => {
        if(res.code === 200) {
            message.success('删除成功')
            getRunExample()
            //删除路径 标牌 实体
            delPrimitiveModel(key);
            // 判断选中的实例是否是删除的实例，如果是把selectedAgentId设置为空
            if(selectedAgentId.value[0] === key) {
                selectedAgentId.value = []
                store.commit('SET_checkCommInsAgentId', '')
                //把SET_GEOJSON_DATA设置为空
                store.commit('SET_GEOJSON_DATA', [])
            }
        }else{
            message.error(res.message)
        }
    }).catch(err => {
        message.error('删除失败');
        console.log(err)
    })
}

// 定义递归函数更新 healthPoint
const updateHealthPoint = (data, agentId, healthPoint) => {
    data.forEach(item => {
        if (item.key === agentId) {
            item.healthPoint = healthPoint;
        } else {
            item.healthPoint = 0;
        }
        if (item.children && item.children.length > 0) {
            updateHealthPoint(item.children, agentId, healthPoint);
        }
    });
};

//当为评估模块时，获取实例列表数据
const getLosIns = () => {
    getOodaAgentInst({
        copyNo: getInsTree.value.copyNo,
        doeInstSig: getInsTree.value.doeInstSig,
        iffcode: getInsTree.value.iffcode,
        isLeader: getInsTree.value.isLeader,
    }).then(res => {
        logsInsList.value = 'logs'
        res.data.map(async item => {
            // 检查是否存在 children，如果存在，则动态创建 children 数组
            if (item.subAgentInstances) {
                // 使用 Promise.all 等待所有的子项异步操作完成
                const childPromises = item.subAgentInstances.map(async child => {
                    // 调用递归函数更新 healthPoint
                    updateHealthPoint(runExampleListData.value, child.agentId, child.healthPoint);
                });
                // 等待所有 childPromises 完成
                await Promise.all(childPromises);
            }
            // 此处，children 已经填充完成
            for (const iterator of runExampleListData.value) {
                if (iterator.key === item.agentId) {
                    iterator.healthPoint = item.healthPoint;
                } else {
                    iterator.healthPoint = 0;
                }
            }
        });
    })
}

//点击树节点跳转到地图中对应的位置
const selectIntelToMap = async (selectedKeys, seleted) => {
    if (selectedKeys.length > 0) {
        
        // 需要使用深拷贝，不然不会更新列表
        let showDrawList = deepCopy(store.getters.getGeojsonData);
        let res = await findUserByToken();
        if (res.data.showProtocolStack) {
            let protocolStackItem = showDrawList.find(item => item.value === 2);
            // && store.getters.getheartBeat == 'OPEN'
            if (!protocolStackItem) {
                showDrawList.push({
                    name: '通信协议栈',
                    value: 2
                });
            }
        }
        let selectedScene = showDrawList.find(item => item.value === 7);
        if (!selectedScene) {
            showDrawList.push({
                name: '感知域信息',
                value: 7
            });
        }
        let selectedItem = showDrawList.find(item => item.value === 4);
        if (selectedItem) {
            selectedItem.name = seleted.node.title;
        } else {
            showDrawList.unshift({
                name: seleted.node.title,
                value: 4
            });
        }
        // 提交 mutation 更新 Vuex 中的数据
        store.commit('SET_GEOJSON_DATA', showDrawList);
        store.commit('SET_checkCommInsAgentId', selectedKeys[0]);
        checkInsList.value = seleted.node.waypoints;
        let modelList = store.getters.getPrimitiveModel;
        let primitive = modelList.get(selectedKeys[0]);
        if (primitive) {
            // 获取模型的世界坐标矩阵
            const modelMatrix = primitive.modelMatrix;
            // 获取模型的世界坐标
            const position = Cesium.Matrix4.getTranslation(modelMatrix, new Cesium.Cartesian3());
            // 将世界坐标转换为地理坐标（经纬度）
            const cartographic = Cesium.Cartographic.fromCartesian(position);
            const longitude = Cesium.Math.toDegrees(cartographic.longitude);
            const latitude = Cesium.Math.toDegrees(cartographic.latitude);
            const height = cartographic.height;
            let destination = Cesium.Cartesian3.fromDegrees(longitude, latitude, height + 5000);
            // 设置相机视角跟随primitive实体
            window.$viewer.camera.flyTo({
                destination: destination,
                orientation: {
                    heading: Cesium.Math.toRadians(0.0),
                    pitch: Cesium.Math.toRadians(-90.0),
                    roll: 0.0
                }
            });
        }
        if(store.getters.getShowEntityType !== 0) {
            if(store.getters.getShowEntityType.type === 2) {
                store.commit('SET_showEntityType', {
                    type: 2,
                    id: selectedKeys
                })
            }
        }
    } else {
        store.commit('SET_checkCommInsAgentId', '');
        let showDrawList = deepCopy(store.getters.getGeojsonData);
        showDrawList = showDrawList.filter(item => item.value !== 2 && item.value !== 4 && item.value !== 7);
        store.commit('SET_GEOJSON_DATA', showDrawList);
        // 取消相机跟随
        // window.$viewer.scene.preRender.removeEventListener(updateCamera);
    }
};

const onContextMenu = (treeKey, event) => {
    // 阻止默认的右击菜单弹出
    event.preventDefault();
    // 保存当前选中的树节点关键信息
    // agentIdData.value = treeKey
}

let runExampleRequestVersion = 0;

const resolveRuntimeTree = async (configuredAgents) => {
    let tree = buildConfiguredAgentTree(configuredAgents);
    if (isShowRightBtn.value && heartbeat.value) {
        try {
            const [runtimeResponse, attachResponse] = await Promise.all([
                getAgentRuntimeState({
                    recordSig: store.getters.getCurrentRecordSigMap?.[openScenarios.value] || ''
                }),
                getAttachAgents()
            ]);
            const runtimeAgents = runtimeResponse?.data?.agents;
            if (Array.isArray(runtimeAgents)) {
                tree = reconcileRuntimeAgentTree(
                    configuredAgents,
                    runtimeAgents,
                    attachResponse?.data?.attachagents
                );
            }
        } catch (error) {
            console.warn('运行态实例树校准失败，暂用想定配置树:', error);
        }
    }
    return promoteSeparatedAgents(tree, store.getters.getSeparateInstanceList);
};

// 获取到运行实例列表
const getRunExample = async () => {
    const requestVersion = ++runExampleRequestVersion;
    runExampleListData.value = [];
    try {
        const res = await getInstanceBySId({ campSig: campSig.value, key: openScenarios.value });
        const configuredAgents = Array.isArray(res?.data) ? res.data : [];
        const nextTree = await resolveRuntimeTree(configuredAgents);
        if (requestVersion !== runExampleRequestVersion) return;
        runExampleListData.value = nextTree;
        agentValueData.value = countAgentTreeNodes(nextTree);
        // 返回实例数量给父组件
        emit('agentValueChange', agentValueData.value);
        const flatTree = flattenRuntimeAgentTree(nextTree);
        store.commit('SET_runningInsList', nextTree);
        store.commit('SET_runningTreeAgentData', flatTree);
        emit('getRunIns', flatTree);
        if (!isShowRightBtn.value && getInsTree.value) {
            getLosIns();
            // if (logsInsList.value == null) {
            //     logsInsList.value = setInterval(() => {
            //         getRunExample();
            //     }, 5000);
            // }
        }
    } catch (error) {
        if (requestVersion !== runExampleRequestVersion) return;
        console.error('Error fetching run examples:', error);
    }

    // 调用 onTreeLoaded 函数
    onTreeLoaded(runExampleListData.value);
};

//获取运行样式下运行的实例并变为同级以便于其他地方的使用
const getRunExampleMapIcon = () => {
    const runExampleListDatas = flattenRuntimeAgentTree(runExampleListData.value).map(item => {
        return {
            title: item.key,
            key: item.key,
        }
    })
    store.commit('SET_runningTreeAgentData', runExampleListDatas)
    emit('getRunIns', runExampleListDatas)
}

// 获取指定节点的子实例数
const getChildCount = (data, key) => {
    let count = 0;
    // 优化为通用递归方法
    const traverse = (items) => {
        for (const item of items) {
            if (item.key === key) {
                if (item.children && item.children.length > 0) {
                    count += item.children.length;  // 累加子节点数
                }
            } else if (item.children) {
                traverse(item.children);  // 递归遍历子节点
            }
        }
    };

    traverse(data);
    return count;
};


//删除模型 label和标牌
const delPrimitiveModel = async (agentId) => {
    // 获取到存储的所有primitive对象的map
    const primitive = store.getters.getPrimitiveModel;
    // 获取到label集合
    const labelPrimitives = store.getters.getLabelPrimitiveColl;
    // 获取到point集合
    const pointPrimitives = store.getters.getPointPrimitiveColl;
    //获取line集合
    const linePrimitives = store.getters.getLinePrimitiveColl
    //获取图标集合
    const boardPrimitives = store.getters.getBillboardCollection

    for (const [key, value] of primitive) {
       if (key.includes(agentId)) {
            labelPrimitives.remove(value);
            pointPrimitives.remove(value);
            linePrimitives.remove(value);
            boardPrimitives.remove(value);
            if(key !== agentId) {
              store.commit('REMOVE_PrimitiveModel', key)
            }
        }
    }
    const primitives = window.$viewer.scene.primitives;
    // 查询该实例是否有子实例
    getAgentInstByParentId({ agentParentId: agentId }).then(res => {
        // 检查接口返回的状态码是否为200，表示成功
        if (res.code === 200) {
            // 如果有数据，即有代理信息需要删除
            if (res.data.length > 0) {
                // 遍历结果，删除每个代理
                res.data.forEach(item => {
                    const foundPrimitive = primitives._primitives.find(p => p.id === item.agentId);
                    if (foundPrimitive) {
                        // 找到了具有相同 id 的 Primitive 对象
                        primitives.remove(foundPrimitive);
                    }
                });
            }
        }
        // 无论接口请求的结果如何，都执行删除delModel的操作
        let delModel = primitive.get(agentId);
        if(delModel) {
            const foundPrimitive = primitives._primitives.find(p => p.id === delModel.id);
            if (foundPrimitive) {
                // 找到了具有相同 id 的 Primitive 对象
                primitives.remove(foundPrimitive);
            }
        }

    });
}

// 全局变量用于保存实例总数
let totalCount = ref(0);

// 优化树加载后计算总数
const onTreeLoaded = async (data) => {
    let count = 0;
    // 使用递归方法计算总实例数
    const traverse = (items) => {
        items.forEach(item => {
            count++;  // 每个节点+1
            if (item.children && item.children.length > 0) {
                traverse(item.children);  // 递归遍历子节点
            }
        });
    };

    // 等待 DOM 更新后再执行遍历
    await nextTick(() => {
        traverse(data);  // 传入树数据
        totalCount.value = count;  // 更新实例总数
    });
};


</script>

<style lang="scss">
.runList {
    position: absolute;
    top: 2.7rem;
    left: 10px;
    overflow-y: auto;
    max-height: calc(100vh - 2rem);
}

.runList .ant-tree { background: linear-gradient(to right, rgba(0, 0, 0, 0.3) 0%, rgba(0, 0, 0, 0) 60%);
    padding: 10px 20px 10px 10px;
    color: #fff;
}

.runList .ant-tree .ant-tree-node-content-wrapper.ant-tree-node-selected,
.ant-tree .ant-tree-checkbox+span.ant-tree-node-selected {
    background-color: rgba(255, 255, 255, 0.3);
}

.runList .ant-dropdown .ant-dropdown-menu,
.ant-dropdown-menu-submenu .ant-dropdown-menu {
    background-color: rgba(0, 0, 0, 0.5);
}

.runList .ant-btn-link:not(:disabled):hover {
    background-color: rgba(255, 255, 255, 0.3);
}

// .ant-popover-inner {
//     background-color: rgba(0, 0, 0, 0.4) !important;
// }

.ant-popover-title {
    color: #fff !important;
}

// .ant-popover-arrow:before {
//     background: rgba(0, 0, 0, 0.4) !important;
// }
</style>
