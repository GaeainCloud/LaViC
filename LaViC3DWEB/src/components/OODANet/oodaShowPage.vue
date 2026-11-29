<template>
    
        <div class="container">
            <div id="mapBox" ref="map"></div>
            <canvas id="deck-canvas" ref="deckCanvas"></canvas>
            <div style="width: 24vw;max-height: 100vh;padding-left: 20px;">
                <div style="position: relative;height: 50vh;width: 100%;">
                    <runExampleList v-if="campSig && getInsTree" :campSig="campSig" :getInsTree="getInsTree" :isShowRightBtn="false" :openScenarios="$route.query.ScenarioSig">
                    </runExampleList>
                </div>
                <oodaLeftTabs v-if="SystemEvalu && showMapDataN.length >0" :showMapDataN="showMapDataN" :SystemEvalu="SystemEvalu"></oodaLeftTabs>
            </div>
            <div>
                <oodaRightLogs v-if="mapBox" :mapBox="mapBox" :deckgl="deck" :showMapDataN="showMapDataN" :showMapDataR="showMapDataR"></oodaRightLogs>
            </div>
        </div>
</template>

<script setup>
import { ref, onMounted, nextTick, onUnmounted } from 'vue';
import mapboxgl from "mapbox-gl";
import { Deck } from '@deck.gl/core';
import { IconLayer, PathLayer, TextLayer } from '@deck.gl/layers';
import 'mapbox-gl/dist/mapbox-gl.css';
import { getOODAByDoEAndCopy, getOODARateByDoEAndCopy } from '../../utils/cesium.js';
import { useRoute } from 'vue-router';
import runExampleList from "../runExampleList.vue";
import oodaLeftTabs from './oodaLeftTabs.vue'
import oodaRightLogs from './oodaRightLogs.vue'

const $route = useRoute()
const mapBox = ref(null);
const deck = ref(null);
const deckCanvas = ref(null);
const loadDataInterval = ref(null);
//neo4j节点数据
const showMapDataN = ref([]);
const showMapDataR = ref([]);
let campSig = $route.query.campSig
let recordSig = $route.query.recordSig || $route.query.instanceId || $route.query.doeInstSig
let SystemEvalu = ref(null);//体系贡献率饼状图数据
let getInsTree = ref(null)
const shouldPollOodaData = () => {
    const isRunning = $route.query.isRunning;
    return !!recordSig && isRunning !== false && isRunning !== 'false' && isRunning !== '0';
}
onMounted(() => {
    nextTick(() => {
        initMapBox();
    });
});

onUnmounted(() => {
    clearInterval(loadDataInterval.value);
});

//加载显示地图
const initMapBox = () => {
    if (window.mapboxOodaAccessToken) {
        mapBox.value = new mapboxgl.Map({
            container: 'mapBox',//容器的id
            accessToken: window.mapboxOodaAccessToken,
            style: 'mapbox://styles/mapbox/dark-v11',
            center: [121, 31.5],//地图中心
            zoom: 4,//高度
            pitch: 0,//上下倾斜度
            bearing: 0,//左右倾斜度
        });
    }
    deck.value = new Deck({
        canvas: deckCanvas.value,
        width: "100%",
        height: "100%",
        initialViewState: {
            latitude: 31.5,
            longitude: 121,
            zoom: 12,
            pitch: 0,
            bearing: 0
        },
        controller: true,
        getTooltip: ({ object }) => {
            if (object) {
                if (object.type) {
                    return { html: `<div>${object.type}</div>` };
                } else {
                    return { html: `<div>${object.properties.name}</div>` };
                }
            }
            return null;
        },
        onViewStateChange: ({ viewState }) => {
            mapBox.value?.jumpTo({
                center: [viewState.longitude, viewState.latitude],
                zoom: viewState.zoom,
                bearing: viewState.bearing,
                pitch: viewState.pitch,
            });
        },
    });
    getInsTree.value = {
        copyNo: $route.query.batchId,
        iffcode: $route.query.iffcode,
        isLeader: $route.query.isLeader,
        doeInstSig: $route.query.instanceId,
    }
    loadNeo4jData();
    getSystemEvaluation()
    if(shouldPollOodaData()) {
        loadDataInterval.value = setInterval(() => {
            loadNeo4jData();
            getSystemEvaluation()
        }, 5000);
    }
};

//获取到体系贡献率评估
const getSystemEvaluation = () => {
    getOODARateByDoEAndCopy({
        recordSig,
        iffcode: $route.query.iffcode,
        isLeader: $route.query.isLeader,
    }).then(res => {
        if (res.code === 200) {
            SystemEvalu.value = res.data
        }
    });
}

//调用获取到OODA环的数据
function loadNeo4jData () {
    getOODAByDoEAndCopy({
        recordSig
    }).then(async res => {
        if (res.code === 200) {
            await getDataHandleData(res.data)
            //数据处理后渲染数据到地图上
            renderDataOnMap();
        }
    });
}

//处理数据
const getDataHandleData = async (oodaListData) => {
    showMapDataN.value = [];
    showMapDataR.value = [];
    for (const oodaItem of oodaListData) {
        // 获取到snapshot中最后一项的数据并转换为json对象
        const keys = Object.keys(oodaItem.snapshot);
        if (keys.length > 0) {
            // 暂无可拖拽查看回放功能，所以暂时显示最后时刻的数据
            const lastKey = keys.reduce((latestKey, currentKey) => {
                const latestTime = Number(String(latestKey).replace(/\//g, '.'));
                const currentTime = Number(String(currentKey).replace(/\//g, '.'));
                return currentTime > latestTime ? currentKey : latestKey;
            }, keys[0]);
            if (Object.hasOwnProperty.call(oodaItem.snapshot, lastKey)) {
                const element = oodaItem.snapshot[lastKey];
                // 将字符串转换为json对象
                let jsonData = JSON.parse(element);
                // 获取到关系数据
                let relationShips = (jsonData.relationShips || []).filter(
                    relationShip => !relationShip.properties || relationShip.properties.activate !== false
                );
                if (relationShips.length === 0) {
                    continue;
                }
                const activeNodeIds = new Set(
                    relationShips.flatMap(relationShip => [
                        String(relationShip.start),
                        String(relationShip.end)
                    ])
                );
                // 只保留活跃关系关联的节点，避免关系已断开后节点残留在地图上。
                let nodes = (jsonData.nodes || []).filter(node => activeNodeIds.has(String(node.identity)));
                // 过滤出showMapDataN中不存在的节点
                const newNodes = nodes.filter(node => !showMapDataN.value.some(n => n.identity === node.identity));
                // 添加新节点到showMapDataN
                showMapDataN.value.push(...newNodes);
                // 过滤出showMapDataR中不存在的关系，并且需要把筛选出的数据的每一项添加jsonData.simTime
                const newRelationShips = relationShips.filter(relationShip => !showMapDataR.value.some(r => r.identity === relationShip.identity)).map(relationShip => {
                    relationShip.simTime = jsonData.simTime;
                    return relationShip;
                });
                // 添加新关系到showMapDataR
                showMapDataR.value.push(...newRelationShips);
            }
        }
    }
}

//渲染数据到地图上
const renderDataOnMap = () => {
    const iconLayer = new IconLayer({
        id: 'nodes',
        data: showMapDataN.value,
        pickable: true,
        getIcon: d => ({
            url: d.properties.icon === "unknown" ? '/public/img/unknow.png' : d.properties.icon,
            width: 128,
            height: 128
        }),
        sizeScale: 15,
        getPosition: d => [d.properties.lon, d.properties.lat],
        getSize: 5,
    });

    const pathLayer = new PathLayer({
        id: 'path-layer',
        data: showMapDataR.value,
        pickable: true,
        getPath: d => {
            // 根据关系数据找到起始节点和结束节点
            const startNode = showMapDataN.value.find(node => node.identity === d.start);
            const endNode = showMapDataN.value.find(node => node.identity === d.end);
            if (!startNode || !endNode) return null;
            // 返回两个节点的位置组成的路径
            return [[startNode.properties.lon, startNode.properties.lat], [endNode.properties.lon, endNode.properties.lat]];
        },
        //显示不同的颜色
        getColor: d => {
            switch (d.type) {
                case 'o1_senseby':
                    return [0, 100, 0]
                case 'o1_sampledby':
                    return [65, 105, 225]
                case 'o2_commstacktargeting':
                    return [60, 179, 113]
                case 'o2_iffrequest':
                    return [238, 232, 170]
                case 'o2_iffreponse':
                    return [255, 165, 0]
                case 'o2_iffgeneral':
                    return [178, 34, 34]
                case 'd_handletarget':
                    return [221, 160, 221]
                case 'a_lifeend':
                return [255, 69, 0]
                case 'a_explode':
                    return [0, 0, 139]
                case 'a_launch':
                    return [255, 182, 193]
                case 'a_intercept':
                    return [139, 0, 139]
                case 'a_suppress':
                    return [238, 232, 170]
                case 'a_interfere':
                    return [127, 255, 170]
                default:
                    break;
            }
        },
        getWidth: 10,
    });

    // 添加文本图层
    const textLayer = new TextLayer({
        id: 'text-layer',
        data: showMapDataR.value,
        pickable: true,
        getPosition: d => {
            // 查找起始和结束节点
            const startNode = showMapDataN.value.find(node => node.identity === d.start);
            const endNode = showMapDataN.value.find(node => node.identity === d.end);
            if (!startNode || !endNode) return null;

            // 生成一个0到1之间的随机数作为比例
            const randomRatio = Math.random();

            // 使用随机比例计算文本的位置
            const randomPoint = [
                startNode.properties.lon + (endNode.properties.lon - startNode.properties.lon) * randomRatio,
                startNode.properties.lat + (endNode.properties.lat - startNode.properties.lat) * randomRatio
            ];

            return randomPoint;
        },
        getText: d => {
            // 返回你想要显示的文本
            return d.type || '';
        },
        getSize: 32,
        getColor: d => {
            switch (d.type) {
                case 'o1_senseby':
                    return [0, 100, 0]
                case 'o1_sampledby':
                    return [65, 105, 225]
                case 'o2_commstacktargeting':
                    return [60, 179, 113]
                case 'o2_iffrequest':
                    return [238, 232, 170]
                case 'o2_iffreponse':
                    return [255, 165, 0]
                case 'o2_iffgeneral':
                    return [178, 34, 34]
                case 'd_handletarget':
                    return [221, 160, 221]
                case 'a_lifeend':
                    return [255, 255, 255]
                case 'a_explode':
                    return [0, 0, 139]
                case 'a_launch':
                    return [255, 182, 193]
                case 'a_intercept':
                    return [139, 0, 139]
                case 'a_suppress':
                    return [238, 232, 170]
                case 'a_interfere':
                    return [127, 255, 170]
                default:
                    break;
            }
        },
        getTextAnchor: 'middle',
        getAlignmentBaseline: 'center'
    });
    setTimeout(() => {
        deck.value.setProps({ layers: [iconLayer, pathLayer, textLayer] });
    }, 10);
};

</script>

<style>
.container {
    width: 100vw;
    height: 100vh;
    overflow: hidden;
    position: relative;
}

.mapboxgl-control-container {
    display: none;
}

#mapBox {
    position: absolute;
    top: 0;
    left: 0;
    width: 100%;
    height: 100%;
    overflow: hidden;
}

#deck-canvas {
    position: absolute;
    top: 0;
    left: 0;
    width: 100%;
    height: 100%;
}

#deckgl-overlay {
    position: absolute;
    top: 0;
    left: 0;
    width: 100%;
    height: 100%;
}
</style>
