<template>
    <div class="mapEditColl">
        <!-- <div style="padding: 10px 0;">
            <a-button @click="addNewPolyLine" type="primary">增加新路径</a-button>
            <a-upload v-model:file-list="fileList" accept=".geojson" style="margin-left: 10px;" :showUploadList="false" :before-upload="handleBeforeUpload" :remove="handleRemove" name="file" :multiple="true">
                <a-button title="导入文件添加新路径" type="primary">
                    <UploadOutlined />
                </a-button>
            </a-upload>
        </div> -->
        <a-collapse v-model:activeKey="activeLayer" :expand-icon-position="'end'" accordion ghost>
            <a-collapse-panel :key="item.wpsKey" v-for="(item,index) in linePointPatternData.wayTableData.waypoints" >
                <template #header>
                    <a-radio @change="changeActiveWay(item,index)" v-model:checked="activeWaypoints[index]">
                        <span>{{ item.wpsKeyword }}</span>
                    </a-radio>
                </template>
                <template #extra>
                    <a-button @click.stop="deleteThisWayPoint(item,index)" title="删除该条路径" :disabled="linePointPatternData.wayTableData.waypoints.length <= 1" danger>
                        <DeleteOutlined />
                    </a-button>
                    <a-button @click.stop="handleClosedWaypoints(item,index)" style="margin: 0 20px;" title="闭合该路径"  type="primary" :disabled="item.wps.length <= 2">
                        <BorderOutlined />
                    </a-button>
                    <a-upload v-model:file-list="fileList" accept=".geojson" :showUploadList="false" :before-upload="handleBeforeUpload" @click.stop :remove="handleRemove" name="file" :multiple="true">
                        <a-button title="导入文件覆盖该路径" type="primary">
                            <UploadOutlined />
                        </a-button>
                    </a-upload>
                    <!-- <a-button @click.stop="addWayPoint(item)" title="新增路径点" :disabled="!activeWaypoints[index]" type="primary">
                        <PlusOutlined />
                    </a-button> -->
                </template>
                <div style="text-align: center;">
                    <a-table :columns="columns" :data-source="item.wps" class="configDrawer" :pagination="false" :key="item.wps.length + '_' + item.wpsKey">
                        <template v-slot:bodyCell="{ column, record, index }">
                            <template v-if="column.key === 'latitude'">
                                <a-input-number @blur="changeWayPointLine(item,2, Number(record.wpsCore[1]).toFixed(7), index)" :min="-90" :max="90" :controls="false" style="width: 90%;" v-model:value="record.wpsCore[1]" />
                                <!-- <span> °</span> -->
                            </template>
                            <template v-else-if="column.key === 'height'">
                                <a-input-number  :min="-3000" @blur="changeWayPointLine(item,3, record.wpsCore[2], index)" style="width: 85%;" :controls="false" v-model:value="record.wpsCore[2]" />
                                <!-- <span> m</span> -->
                            </template>
                            <template v-else-if="column.key === 'longitude'">
                                <a-input-number @blur="changeWayPointLine(item,1, Number(record.wpsCore[0]).toFixed(7), index)" :min="-180" :max="180" :controls="false" style="width: 90%;" v-model:value="record.wpsCore[0]" />
                                <!-- <span> °</span> -->
                            </template>
                            <template v-else-if="column.key === 'index'">
                                <span>{{ index+1 }}</span>
                            </template>
                            <template v-else-if="column.key === 'operation'">
                                <a-button danger :disabled="item.wps.length <= 1" @click="deleteWaypoint(item,record,index)" type="link">删除</a-button>
                            </template>
                        </template>
                    </a-table>
                </div>
            </a-collapse-panel>
        </a-collapse>
    </div>
</template>
<script setup>
import { ref,onMounted,watch,toRefs ,computed,defineEmits} from "vue" 
import { useStore } from 'vuex';
import deepCopy from '/public/js/deepCopy.js';
import { message,Modal } from 'ant-design-vue';
import { DeleteOutlined,BorderOutlined,UploadOutlined } from '@ant-design/icons-vue';
import  Draw from '/public/js/drawMap.js';//地图绘制
import { createLabel,createPoint,createPrimitiveLine,createAgent,createFllowDialog } from '../assets/js/cesiumCreateAgent.js'
import { updateWayPoint,updateWpsActivate,saveWayPoint,deleteWayPoint,getAgentByAgentId,selectAllModel } from '../utils/cesium.js'
const store = useStore(); // 获取 Vuex store 实例
const emit = defineEmits('runningRrror')
let activeLayer = ref();
let draw
let fileList
const props = defineProps({
    linePointPatternData: {
        type: Object
    }
})
const columns = [
    {
        title: '编号',
        dataIndex: 'index',
        key: 'index',
        width: 70
    },
    {
        title: '经度（°）',
        dataIndex: 'longitude',
        key: 'longitude'
    },
    {
        title: '纬度（°）',
        dataIndex: 'latitude',
        key: 'latitude',
    },
    {
        title: '高度（m）',
        dataIndex: 'height',
        key: 'height',
        width: 120
    },
    // {
    //     title: '操作',
    //     dataIndex: 'operation',
    //     key: 'operation',
    //     align: 'center'
    // }
];
let modelUrlList = ref()
let checkWayPointLine = ref(null)
let linePointPatternData = toRefs(props).linePointPatternData
let modelAgentId = ref([])

// 使用计算属性来派生新的数组，其中包含每个waypoint的activeWaypoint值
const activeWaypoints = computed(() => {
  return linePointPatternData.value.wayTableData.waypoints.map(waypoint => waypoint.activeWaypoint);
});

watch(() => props.linePointPatternData.agentId, async () => {
    setAgentModelList()
})
watch(() => props.linePointPatternData.wayTableData, async () => {
    for (let index = 0; index < linePointPatternData.value.wayTableData.waypoints.length; index++) {
        const element = linePointPatternData.value.wayTableData.waypoints[index];
        if(index === linePointPatternData.value.wayTableData.waypointsIndexActive) {
            element.activeWaypoint = true
        }else{
            element.activeWaypoint = false
        }
    }
},{deep: true,immediate: true})
onMounted(() => {
    getModelUrlList()
})

const handleRemove = (file) => {
    fileList = fileList.filter(item => item.uid !== file.uid)
}

//闭合该条路径
const handleClosedWaypoints =(item,index) => {
    let line = window.$viewer.entities.getById(linePointPatternData.value.agentId + 'lineEntity')
    if(!line) {
        let getModel = store.getters.getPrimitiveModel
        line = getModel.get(linePointPatternData.value.agentId + 'lineEntity')
        //给primitive的line添加一个闭合的点
        let pos = Cesium.Cartesian3.fromDegrees(item.wps[0].wpsCore[0], item.wps[0].wpsCore[1], item.wps[0].wpsCore[2])
        let positions = line.positions
        positions.push(pos)
        line.positions = positions
    }
    
    // let length = linePointPatternData.value.wayTableData.waypoints[index].wps.length
    let way = linePointPatternData.value.wayTableData.waypoints[index]
    let first = way.wps[0]
    let last = way.wps[way.wps.length - 1]
    if(first.wpsCore[0] !== last.wpsCore[0] || first.wpsCore[1] !== last.wpsCore[1]) {
        way.wps.push({
            "wpsCore": first.wpsCore,
            "pitch": 0,
            "roll": 0,
            "speed": 0,
            "useExt": 0,
            "yaw": 0,
            "yawEx": 0
        })
        editRunPattern(way)
    }
}

//加载常规实体的函数
const instagentInitLoad = async (element) => {
    let agentData = await fetchAgentById(element.agentId)
    let modelUrl = getModelUrlFormodelUrlSlim(agentData.modelUrlSlim);//获取到的该实例的模型url
    if(!modelUrl) {
        if(agentData.model.dimModelUrls && agentData.model.dimModelUrls.length > 0) {
            modelUrl = agentData.model.dimModelUrls[0].url
        }else {
            modelUrl = 'public/img/agent/arrow.glb'
        }
    }
    modelAgentId.value.push({
        agentId: element.agentId,
        modelUrl
    })
}

//获取到父级实例和子级实例的模型的数据
const setAgentModelList = async () => {
    await parentAgent(props.linePointPatternData.patternData.patternAgents)
    props.linePointPatternData.patternData.patternAgents.forEach(element => {
        if(element.asmParentPath !== element.agentId) {
            fetchAgentById(element.agentId).then(() => {
                instagentInitLoad(element,'child')
            })
        }
    });
}

//查找父级
const parentAgent = async (data) =>{
  let parentNodeLoad = []
  parentNodeLoad = data.filter(agent => !agent.asmParentPath.includes('/'));
  if(parentNodeLoad) {
    instagentInitLoad(parentNodeLoad[0],'parent')
  }
}

//获取到三维模型库的数据
const getModelUrlList =() => {
    try {
        selectAllModel({
                pageNum: 1,
                pageSize: 9999,
            }).then(res => {
                if(res.code === 200) {
                    modelUrlList.value = res.data.content
                    // for (const iterator of modelUrlList.value) {
                        for (const iterator of modelUrlList.value) {
                            if (iterator.dimModelUrls && iterator.dimModelUrls.length > 0) { // 确保 dimModelUrls 存在且不是 null
                            for (const item of iterator.dimModelUrls) {
                                if (item.selected) {
                                iterator.modelUrl = item.url;
                                break; // 找到选中的 url 后可以跳出循环
                                }
                            }
                            }
                        }
                    // }
                    setAgentModelList()
                }
            })
    } catch (error) {
        emit('runningRrror',3)
        console.error("AgentQueryRunning 请求错误:", error);
        // 在这里处理错误，比如显示错误消息或执行其他逻辑
    }
}

//传入sig找到对应的模型的url
const getModelUrlFormodelUrlSlim = (model) => {
  let modelSlim = modelUrlList.value.filter(item => {
    return item.sig === model;
  });
  return modelSlim[0].modelUrl
}

//删除该条路径
const deleteThisWayPoint = (item) => {
    deleteWayPoint({
        agentId: linePointPatternData.value.agentId,
        patternSig: linePointPatternData.value.patternData.patternSig,
        wpsKey: item.wpsKey
    }).then(res => {
        if(res.code === 200) {
            linePointPatternData.value.patternData = res.data
            const matchingAgent = linePointPatternData.value.patternData.patternAgents.find(agent => {
                return agent.agentId === linePointPatternData.value.agentId;
            });
            // let usedIndexKey = linePointPatternData.value.wayTableData.waypoints[linePointPatternData.value.wayTableData.waypointsIndexActive].wpsKey
            linePointPatternData.value.wayTableData.waypoints = matchingAgent.waypoints
            changeActiveWay(matchingAgent.waypoints[matchingAgent.waypointsIndexActive],matchingAgent.waypointsIndexActive,1)
        }else{
            message.error(res.message)
        }
        
    })
}

//修改选中使用的路径
const changeActiveWay = (item,index,status) => {
    // if(store.getters.getIsEditMode) {
    //     //如果在编辑模式中则弹出确认框是否进行改变路径
    //     Modal.confirm({
    //         title: '确定要切换路径吗',
    //         onOk () {
    //             console.log('OK');
    //         },
    //         onCancel () {
    //             console.log('Cancel');
    //         },
    //         okText: '确定',
    //     });
    // }

    linePointPatternData.value.wayTableData.waypointsIndexActive = index
    for (const iterator of linePointPatternData.value.wayTableData.waypoints) {
        if(item.wpsKey === iterator.wpsKey) {
            iterator.activeWaypoint = true
        }else{
            iterator.activeWaypoint = false
        }
    }
    if(!status) {
        updateWpsActivate({
            agentId: linePointPatternData.value.agentId,
            patternSig: linePointPatternData.value.patternData.patternSig,
            wpsIndex: index
        }).then(res => {
            if(res.code === 200) {
                    //如果没有entity的话，就从store中获取到primitive
                    let linePrimitive = store.getters.getLinePrimitiveColl
                    let labelPrimitive = store.getters.getLabelPrimitiveColl
                    let pointPrimitive = store.getters.getPointPrimitiveColl
                    let primitive = store.getters.getPrimitiveModel
                    let line = primitive.get(linePointPatternData.value.agentId + 'lineEntity');

                    let linePositions = line.positions.length
                    if(line) {
                        linePrimitive.remove(line)
                        store.commit('REMOVE_PrimitiveModel', linePointPatternData.value.agentId + 'lineEntity')
                    }
                    for (let i = 0; i < linePositions; i++) {
                        labelPrimitive.remove(primitive.get(linePointPatternData.value.agentId + 'linePointEntity' + i + 'label'));
                        pointPrimitive.remove(primitive.get(linePointPatternData.value.agentId + 'linePointEntity' + i));
                        store.commit('REMOVE_PrimitiveModel', linePointPatternData.value.agentId + 'linePointEntity' + i)
                        store.commit('REMOVE_PrimitiveModel', linePointPatternData.value.agentId + 'linePointEntity' + i + 'label')
                    }

                linePointPatternData.value.patternData = res.data
                linePointPatternData.value.patternData.patternAgents.forEach(async (element) => {
                    if(element.agentId === linePointPatternData.value.agentId) {
                       await drawLinePointLabelModel(element.waypoints[element.waypointsIndexActive].wps)
                    }
                });
                //存储改变了路径的agentId
                let editIsChangeWayPointPath = store.getters.getEditIsChangeWayPointPath
                editIsChangeWayPointPath = editIsChangeWayPointPath.filter(item => item !== linePointPatternData.value.agentId)
                editIsChangeWayPointPath.push(linePointPatternData.value.agentId);
                store.commit('SET_editIsChangeWayPointPath', editIsChangeWayPointPath)
            }else{
                message.error(res.message)
            }
        })
    }
}

//根据agentId获取到agentData
const fetchAgentById = (agentId) => {
    return new Promise((resolve, reject) => {
        getAgentByAgentId({ agentId: agentId }).then(res => {
            if (res.code === 200) {
                resolve(res.data);
            } else {
                reject(new Error('查询失败'));
            }
        }).catch(error => {
            reject(error);
        });
    });
};

//上传文件导入新路径
const handleBeforeUpload = (file) => {
    //上传的文件为geojson格式，解析文件内容，并判断是否为有效的路径数据，如果不符合提示格式或者数据错误
    const reader = new FileReader();
    reader.readAsText(file);
    reader.onload = (e) => {
        const data = JSON.parse(e.target.result);
        if (data.type === 'FeatureCollection') {
            if (data.features.length > 0) {
                const feature = data.features[0];
                if (feature.geometry.type === 'LineString') {
                    const coordinates = feature.geometry.coordinates;
                    if (coordinates.length > 1) {
                        let wayPoiintData = {};
                        //上传覆盖当前路径
                        linePointPatternData.value.wayTableData.waypoints.map(waypoint => {
                            if(waypoint.activeWaypoint) {
                                wayPoiintData = waypoint
                                wayPoiintData.wps = []
                            }
                        });
                        
                        coordinates.forEach((coords, index) => {
                            const wps = [
                                Number(coords[0].toFixed(7)),
                                Number(coords[1].toFixed(7)),
                                coords[2] || 0,
                                1,
                                index * 10,
                            ];
                            wayPoiintData.wps.push({
                                wpsCore: wps,
                                pitch: 0,
                                roll: 0,
                                speed: 0,
                                useExt: 0,
                                yaw: 0,
                                yawEx: 0,
                            });
                        });
                        //调用保存新路径的接口
                        // saveWayPointFunction(wayPoiintData);
                        // 覆盖当前路径接口
                        editRunPattern(wayPoiintData);
                        //绘制前删除之前的路径以及点和label
                        let line = window.$viewer.entities.getById(linePointPatternData.value.agentId + 'lineEntity');
                        let getModel = store.getters.getPrimitiveModel
                        if (line) {
                            window.$viewer.entities.remove(line);
                            window.$viewer.entities.removeById(linePointPatternData.value.agentId + 'greenCircle');
                            window.$viewer.entities.removeById(linePointPatternData.value.agentId + 'greenLineToPoint');
                            for (const iterator of modelAgentId.value) {
                                let modelList = store.getters.getPrimitiveModel
                                let primitive = modelList.get(iterator.agentId)
                                window.$viewer.scene.primitives.remove(primitive);
                                
                            }
                            for (let i = 0; i < linePointPatternData.value.wayTableData.waypoints.length; i++) {
                                const element = linePointPatternData.value.wayTableData.waypoints[i];
                                for (let j = 0; j < element.wps.length; j++) {
                                    window.$viewer.entities.removeById(linePointPatternData.value.agentId + 'linePointEntity' + j);
                                    window.$viewer.entities.removeById(linePointPatternData.value.agentId + 'linePointEntity' + j + 'label');
                                }
                            }
                        }else{
                            let linePrimitive = store.getters.getLinePrimitiveColl
                            let labelPrimitive = store.getters.getLabelPrimitiveColl
                            let pointPrimitive = store.getters.getPointPrimitiveColl
                            line = getModel.get(linePointPatternData.value.agentId + 'lineEntity')
                            if(line) {
                                linePrimitive.remove(line)
                                store.commit('REMOVE_PrimitiveModel', linePointPatternData.value.agentId + 'lineEntity')
                            }
                            for (let i = 0; i < linePointPatternData.value.wayTableData.waypoints.length; i++) {
                                const element = linePointPatternData.value.wayTableData.waypoints[i];
                                for (let j = 0; j < element.wps.length; j++) {
                                    let point = getModel.get(linePointPatternData.value.agentId + 'linePointEntity' + j)
                                    let label = getModel.get(linePointPatternData.value.agentId + 'linePointEntity' + j + 'label')
                                    pointPrimitive.remove(point)
                                    labelPrimitive.remove(label)
                                    store.commit('REMOVE_PrimitiveModel', linePointPatternData.value.agentId + 'linePointEntity' + j)
                                    store.commit('REMOVE_PrimitiveModel', linePointPatternData.value.agentId + 'linePointEntity' + j + 'label')
                                }
                            }
                        }
                        message.success('路径导入成功！');
                        //还需要获取到模型，然后把模型移动到新的路径的第一个点
                        let modelPrimitve = getModel.get(linePointPatternData.value.agentId)
                        let newPosition = Cesium.Cartesian3.fromDegrees(wayPoiintData.wps[0].wpsCore[0], wayPoiintData.wps[0].wpsCore[1], wayPoiintData.wps[0].wpsCore[2]);
                        let hpr = new Cesium.HeadingPitchRoll(40, Cesium.Math.toRadians(90), 0); // 旋转90度
                        const orientation = Cesium.Transforms.headingPitchRollToFixedFrame(newPosition, hpr);
                        modelPrimitve.modelMatrix = orientation;
                        //地图中绘制路径
                        drawLinePointLabelModel(wayPoiintData.wps);
                    } else {
                        message.error('路径数据至少需要两个点。');
                    }
                } else {
                    message.error('路径数据必须是LineString类型。');
                }
            } else {
                message.error('路径数据不能为空。');
            }
        } else {
            message.error('数据类型必须是FeatureCollection。');
        }
    };
    return false;
}

//点击添加新的航路
const addNewPolyLine = async () => {
    message.info('左击地图选择路径！') 
    let index = linePointPatternData.value.wayTableData.waypointsIndexActive
    let length
    if(linePointPatternData.value.wayTableData.waypoints.length > 0) {
        length = linePointPatternData.value.wayTableData.waypoints[index].wps.length
    }
    let agentData = await fetchAgentById(linePointPatternData.value.wayTableData.agentId)
    if(agentData.waypoints.length > 0) {
        let line = window.$viewer.entities.getById(linePointPatternData.value.agentId + 'lineEntity')
        // if(!line){
        //     let getModel = store.getters.getPrimitiveModel
        //     line = getModel.get(linePointPatternData.value.agentId + 'lineEntity')
        // }
        if(line) {
            for (const iterator of modelAgentId.value) {
                let modelList = store.getters.getPrimitiveModel
                let primitive = modelList.get(iterator.agentId)
                window.$viewer.scene.primitives.remove(primitive);
                store.commit('REMOVE_PrimitiveModel', iterator.agentId)
                store.commit('REMOVE_ModelCampColor', iterator.agentId);
            }
            window.$viewer.entities.removeById(linePointPatternData.value.agentId + 'greenCircle');
            window.$viewer.entities.removeById(linePointPatternData.value.agentId + 'greenLineToPoint');
            window.$viewer.entities.remove(line);
            for (let i = 0; i < length; i++) {
                window.$viewer.entities.removeById(linePointPatternData.value.agentId + 'linePointEntity'+ i);
                window.$viewer.entities.removeById(linePointPatternData.value.agentId + 'linePointEntity'+ i + 'label');
            }
        }
        draw = new Draw(window.$viewer,drawLIneCallback)  //viewer 初始化的cesium对象
        draw.drawLine(linePointPatternData.value.agentId)//绘制自定义线
    }else{
        draw = new Draw(window.$viewer,drawLIneCallback)  //viewer 初始化的cesium对象
        draw.drawLine(linePointPatternData.value.agentId)//绘制自定义线
    }
    
}

//绘制自定义线的回调函数
const drawLIneCallback = async (lineData,pointsE) => {
    let wayPoiintData = {
        wps: []
    }
    lineData.line[0].positions.forEach((coords,index) => {
        let wps = [
            Number(coords[0].toFixed(7)),
            Number(coords[1].toFixed(7)),
            coords[2],
            1,
            index * 10,
        ]
        wayPoiintData.wps.push({
            "wpsCore": wps,
            "pitch": 0,
            "roll": 0,
            "speed": 0,
            "useExt": 0,
            "yaw": 0,
            "yawEx": 0
        })
    });
    // 获取到的路径点位数据
    if (pointsE) {
        let firstPointPosition = pointsE[0].position.getValue(Cesium.JulianDate.now());
        let hpr = new Cesium.HeadingPitchRoll(Cesium.Math.toRadians(120),  Cesium.Math.toRadians(90),0); // 旋转90度
        let orientation = Cesium.Transforms.headingPitchRollToFixedFrame(firstPointPosition, hpr);
        //循环modelAgentId.value添加模型
        for (const iterator of modelAgentId.value) {
            const model = window.$viewer.scene.primitives.add(
                await Cesium.Model.fromGltfAsync({
                    url: iterator.modelUrl,
                    id: iterator.agentId,
                    name: 'agentKeyModel',
                    modelMatrix: orientation,
                    minimumPixelSize: 64,
                    maximumScale: 20000,
                })
            );
            let agentData = await fetchAgentById(iterator.agentId)
            let isShow = false
            if(store.getters.getshowMJBIcon === '0') {
                isShow = false
            }else{
                isShow = true
            }
            let imgUrl =await getModelUrlForIconUrl(agentData.modelUrlSlim);
            createFllowDialog(agentData, firstPointPosition,iterator.agentId + 'dialogPosition', 'followDialog',imgUrl,isShow);
            store.commit('SET_PrimitiveModel', { key: iterator.agentId, value: model })
        }
    }
    saveWayPointFunction(wayPoiintData)
}

// 从三维模型库中获取到JB
const getModelUrlForIconUrl = async (model) => {
  let modelSlim = modelUrlList.value.filter(item => {
    return item.sig === model;
  });
  if(modelSlim[0].mapIconUrl) {
    return modelSlim[0].mapIconUrl.url
  }else{
    return "/public/img/undefined.png"
  }
}

//新增路径的接口
const saveWayPointFunction = (way) => {
    let saveData = {
        "agentId": linePointPatternData.value.agentId,
        "patternSig": linePointPatternData.value.patternData.patternSig,
        "wps": way.wps,
        "wpsFrame": 0,
        "wpsGenFences": [],
        "wpsGenPOIs": [],
        "wpsGenTimeConsumed": 0,
        "wpsKeyword": "",
        "wpsPathPlanner": "",
        "wpsTalk": [],
        "wpsUsage": ""
    }
    saveWayPoint(saveData).then(res => {
        if(res.code === 200) {
            linePointPatternData.value.patternData = res.data
            const matchingAgent = linePointPatternData.value.patternData.patternAgents.find(agent => {
                return agent.agentId === linePointPatternData.value.agentId;
            });
            // const matchingAgentIndex = linePointPatternData.value.patternData.patternAgents.findIndex(agent => {
            //     return agent.agentId === linePointPatternData.value.agentId;
            // });
            linePointPatternData.value.wayTableData.waypoints = matchingAgent.waypoints
            changeActiveWay(matchingAgent.waypoints[matchingAgent.waypointsIndexActive],matchingAgent.waypointsIndexActive,1)
            message.success('路径新增成功！')
        }else{
            message.error(res.message)
        }
    })
}

// 绘制点线label和模型的
const drawLinePointLabelModel = async (newLineCoords) => {
    let pointList = []
    let position0Pos
    // 循环获取到的路径点位数据，添加点和标签
    newLineCoords.forEach(async (coords,index) => {
        let positionPoint = Cesium.Cartesian3.fromDegrees(coords.wpsCore[0], coords.wpsCore[1], coords.wpsCore[2])
        if(index === 0) {
            position0Pos = positionPoint
        }
        let pointE = createPoint(positionPoint, linePointPatternData.value.agentId + 'linePointEntity' + index, true)
        pointList.push(pointE)
        // 添加标签显示编号
        createLabel(positionPoint, index, linePointPatternData.value.agentId + 'linePointEntity' + index + 'label', 'linePointLabelNum', true)
    });

    for (const iterator of modelAgentId.value) {
        let hpr = new Cesium.HeadingPitchRoll(Cesium.Math.toRadians(120),  Cesium.Math.toRadians(90),0); // 旋转90度
        let orientation = Cesium.Transforms.headingPitchRollToFixedFrame(position0Pos, hpr);
        //不重新创建模型。改变模型位置
        let model = store.getters.getPrimitiveModel.get(iterator.agentId)
        model.modelMatrix = orientation
    }
    //同样也不重新创建dialogPosition相关，也是修改位置
    let primitive = store.getters.getPrimitiveModel
    let dialogId = linePointPatternData.value.agentId + 'dialogPosition'
    let icon = primitive.get(dialogId + '_icon');
    let delIcon = primitive.get(dialogId + '_deleteIcon');
    let dialogLabel = primitive.get(dialogId);
    let dialogLabelNum = primitive.get(dialogId + '_insNum');
    if(icon) {
        icon.position = position0Pos
    }
    if(delIcon) {
        delIcon.position = position0Pos
    }
    if(dialogLabel) {
        dialogLabel.position = position0Pos
    }
    if(dialogLabelNum) {
        dialogLabelNum.position = position0Pos
    }
    // 重新加载线段
    createPrimitiveLine(linePointPatternData.value.agentId + 'lineEntity', pointList.map(point => point.position), Cesium.Color.WHITE,true)
}


// 删除路径中的点位
const deleteWaypoint = async (item, record, index) => {
    const lineEntityId = linePointPatternData.value.agentId + 'lineEntity';
    const pointEntityId = linePointPatternData.value.agentId + 'linePointEntity';
    const pointLabelEntityId = linePointPatternData.value.agentId + 'linePointEntity';

    // 获取到存储的所有primitive对象的map
    const primitive = store.getters.getPrimitiveModel;
    let entityPrimitive
    for (const [key, value] of primitive) {
        if (key.includes(lineEntityId)) {
            entityPrimitive = value
        }
    }

    // 获取线实体
    const entity = window.$viewer.entities.getById(lineEntityId);
    // 检查实体是否存在
    if (entity && entity.polyline) {
        // 检查索引是否在有效范围内
        if (index >= 0) {
            // 删除后续的点和标签
            for (let i = 0; i < item.wps.length; i++) {
                const pointEntity = window.$viewer.entities.getById(pointEntityId + i);
                const pointLabelEntity = window.$viewer.entities.getById(pointLabelEntityId + i + 'label');
                window.$viewer.entities.remove(pointEntity);
                window.$viewer.entities.remove(pointLabelEntity);
            }
            // 删除数据数组中的点
            item.wps.splice(index, 1);
            let pointList = []
            // 重新生成后续的点和标签
            for (let i = 0; i < item.wps.length; i++) {
                // 创建新的点实体
                const newPointEntity = window.$viewer.entities.add({
                    id: pointEntityId + i,
                    name: 'agentKeyModel',
                    position: Cesium.Cartesian3.fromDegrees(Number(item.wps[i].wpsCore[0]), Number(item.wps[i].wpsCore[1])),
                    point: {
                        pixelSize: 8,
                        color: Cesium.Color.BLUE,
                    },
                    // 设置父实体为线实体
                    parent: entity
                });
                // 创建新的标签实体
                const newPointLabelEntity = window.$viewer.entities.add({
                    id: pointLabelEntityId + i + 'label',
                    position: Cesium.Cartesian3.fromDegrees(Number(item.wps[i].wpsCore[0]), Number(item.wps[i].wpsCore[1])),
                    name: 'agentKeyModel',
                    label: {
                        text: `${i + 1}`,
                        font: '24px sans-serif',
                        fillColor: Cesium.Color.WHITE,
                        style: Cesium.LabelStyle.FILL_AND_OUTLINE,
                        verticalOrigin: Cesium.VerticalOrigin.BOTTOM,
                        pixelOffset: new Cesium.Cartesian2(0, -10)
                    }
                });
                pointList.push(newPointEntity)
                // 使用 CallbackProperty 动态更新标签位置
                newPointLabelEntity.position = new Cesium.CallbackProperty(() => {
                    return newPointEntity.position.getValue(Cesium.JulianDate.now());
                }, false);
            }
            entity.polyline.positions = new Cesium.CallbackProperty(() => {
                return pointList.map(point => point.position.getValue(Cesium.JulianDate.now()));
            }, false);
            // 调用修改运行样式路径的接口
            editRunPattern(item, index);
        } else {
            console.error('索引超出了点数组的范围。');
        }
    }else if(entityPrimitive) {
        // primitive.remove(lineEntityId)
        // store.commit('REMOVE_PrimitiveModel', lineEntityId)
        /**
         * 1.删除点
         * 2.删除线
         * 3.绘制点
         * 4.绘制线
         */
        //获取line集合
        const linePrimitives = store.getters.getLinePrimitiveColl
        // 获取到point集合
        const pointPrimitives = store.getters.getPointPrimitiveColl;
        // 获取到pointLabel集合
        const labelPrimitives = store.getters.getLabelPrimitiveColl;

        //删除当前点
        // const pointEntity = pointEntityId + index;
        //删除当前点label
        const pointLabelEntity = pointLabelEntityId + index + 'label';

        if (index >= 0) {
            //删除
            for (const [key, value] of primitive) {
                if (key.includes(lineEntityId)) {
                    linePrimitives.remove(value)
                    window.$viewer.scene.primitives.remove(value);
                }
                if (key.includes(pointEntityId)) {
                    pointPrimitives.remove(value)
                    window.$viewer.scene.primitives.remove(value);
                }
                if (key.includes(pointLabelEntity)) {
                    labelPrimitives.remove(value)
                    window.$viewer.scene.primitives.remove(value);
                }
                store.commit('REMOVE_PrimitiveModel', key)
            }

            //绘制
            // 删除数据数组中的点
            item.wps.splice(index, 1);
            let pointList = []
            // 重新生成后续的点和标签
            for (let i = 0; i < item.wps.length; i++) {
                const wayEle = item.wps[i];
                const pos = Cesium.Cartesian3.fromDegrees(Number(wayEle.wpsCore[0]),Number(wayEle.wpsCore[1]));
                //创建点
                createPoint(pos, linePointPatternData.value.agentId + 'linePointEntity' + index,true);
                // 添加标签显示编号
                createLabel(pos, index, linePointPatternData.value.agentId + 'linePointEntity' + index + 'label', 'linePointLabelNum',true);
                pointList.push(pos)
            }
            // 创建线段
            createPrimitiveLine(linePointPatternData.value.agentId + 'lineEntity', pointList, Cesium.Color.WHITE,true)
            // 调用修改运行样式路径的接口
            editRunPattern(item, index);
            } else {
                console.error('索引超出了点数组的范围。');
            }
        }
     else {
        console.error('未找到具有指定 agentId 的实体。');
    }
}

//输入结束后光标离开输入框时触发改变任务路径位置和poi的修改
const changeWayPointLine = (item, num, value, index) => {
    if (sessionStorage.getItem('isEmits') === 1) return;
    
    // 更新数据
    if (num === 1) {
        item.wps[index].wpsCore[0] = Number(value)
    } else if (num === 2) {
        item.wps[index].wpsCore[1] = Number(value)
    } else if (num === 3) {
        item.wps[index].wpsCore[2] = Number(value)
    } else if (num === 4) {
        item.wpsCore[3] = Number(value)
    } else if (num === 5) {
        item.wpsCore[4] = Number(value)
    }
    
    const pos = Cesium.Cartesian3.fromDegrees(
        Number(item.wps[index].wpsCore[0]), 
        Number(item.wps[index].wpsCore[1]), 
        Number(item.wps[index].wpsCore[2])
    );
    
    const agentId = linePointPatternData.value.agentId;
    const pointId = agentId + 'linePointEntity' + index;
    const labelId = pointId + 'label';
    const lineId = agentId + 'lineEntity';
    
    // 更新点位置
    let pointEntity = window.$viewer.entities.getById(pointId);
    if (pointEntity) {
        pointEntity.position = pos; // 改变点的位置
    } else {
        // 如果不是entity，尝试从primitive中获取
        pointEntity = store.getters.getPrimitiveModel.get(pointId);
        if (pointEntity) {
            pointEntity.position = pos;
        }
    }
    
    // 更新标签位置
    let labelEntity = window.$viewer.entities.getById(labelId);
    if (labelEntity) {
        labelEntity.position = pos;
    } else {
        labelEntity = store.getters.getPrimitiveModel.get(labelId);
        if (labelEntity) {
            labelEntity.position = pos;
        }
    }
    
    // 更新线位置
    let lineEntity = window.$viewer.entities.getById(lineId);
    if (lineEntity && lineEntity.polyline) {
        // 获取当前线的位置数组
        const positions = lineEntity.polyline.positions.getValue(Cesium.JulianDate.now());
        if (positions && index < positions.length) {
            // 更新对应索引的位置
            positions[index] = pos;
            // 强制线重新渲染
            lineEntity.polyline.positions = [...positions];
        }
    } else {
        // 如果不是entity，尝试从primitive中获取
        lineEntity = store.getters.getPrimitiveModel.get(lineId);
        if (lineEntity && lineEntity.positions) {
            if (index < lineEntity.positions.length) {
                lineEntity.positions[index] = pos;
                // 强制线重新渲染
                const tempPositions = [...lineEntity.positions];
                lineEntity.positions = tempPositions;
            }
        }
    }
    
    // 如果是第一个点，还需要更新模型和对话框等相关实体的位置
    if (index === 0) {
        // 更新模型位置和朝向
        const modelEntity = store.getters.getPrimitiveModel.get(agentId);
        if (modelEntity) {
            const hpr = new Cesium.HeadingPitchRoll(40, Cesium.Math.toRadians(90), -80);
            const orientation = Cesium.Transforms.headingPitchRollToFixedFrame(pos, hpr);
            modelEntity.modelMatrix = orientation;
        }
        
        // 更新对话框位置
        const dialogEntity = store.getters.getPrimitiveModel.get(agentId + 'dialogPosition');
        if (dialogEntity) {
            dialogEntity.position = pos;
        }
        
        // 更新图标位置
        const iconEntity = store.getters.getPrimitiveModel.get(agentId + 'dialogPosition_icon');
        if (iconEntity) {
            iconEntity.position = pos;
        }
        
        // 更新编号位置
        const numEntity = store.getters.getPrimitiveModel.get(agentId + 'dialogPosition_insNum');
        if (numEntity) {
            numEntity.position = pos;
        }
        
        // 对于entity类型，也需要检查并更新
        const modelEntityE = window.$viewer.entities.getById(agentId);
        if (modelEntityE) {
            modelEntityE.position = pos;
        }
        
        const dialogEntityE = window.$viewer.entities.getById(agentId + 'dialogPosition');
        if (dialogEntityE) {
            dialogEntityE.position = pos;
        }
        
        const iconEntityE = window.$viewer.entities.getById(agentId + 'dialogPosition_icon');
        if (iconEntityE) {
            iconEntityE.position = pos;
        }
        
        const numEntityE = window.$viewer.entities.getById(agentId + '_insNum');
        if (numEntityE) {
            numEntityE.position = pos;
        }
    }
    
    // 检查是否在编辑模式中
    if (store.getters.getIsEditMode) {
        // 清除现有中点
        updateMidPoints();
    }
    
    // 保存更改到后端
    editRunPattern(item, index);
}

// 更新中点位置
const updateMidPoints = () => {
    // 重新添加中点
    const agentId = linePointPatternData.value.agentId;
    const lineId = agentId + 'lineEntity';
    // 清除已有的中点
    const midPointEntities = window.$viewer.entities.values.filter(entity => 
        entity.properties && 
        entity.properties.isAddPoint && 
        entity.properties.isAddPoint.getValue() && 
        entity.properties.lineId._value === lineId
    );
    
    midPointEntities.forEach(entity => {
        window.$viewer.entities.remove(entity);
    });
    
    
    // 检查线是否为primitive
    const primitiveModel = store.getters.getPrimitiveModel.get(lineId);
    if (primitiveModel && primitiveModel.positions && primitiveModel.positions.length > 1) {
        // 对每个线段添加中点
        for (let i = 0; i < primitiveModel.positions.length - 1; i++) {
            const pos1 = primitiveModel.positions[i];
            const pos2 = primitiveModel.positions[i + 1];
            
            // 计算中点位置
            const midPoint = Cesium.Cartesian3.lerp(pos1, pos2, 0.5, new Cesium.Cartesian3());
            
            // 添加中点实体 - 使用加号图片而不是点
            window.$viewer.entities.add({
                position: midPoint,
                billboard: {
                    image: '/src/assets/image/add.png',
                    width: 20,
                    height: 20,
                    pixelOffset: new Cesium.Cartesian2(0, 0),
                    verticalOrigin: Cesium.VerticalOrigin.CENTER,
                    horizontalOrigin: Cesium.HorizontalOrigin.CENTER,
                    scale: 1.0
                },
                properties: {
                    isAddPoint: true,
                    lineId: lineId,
                    segmentIndex: i,
                    isPrimitive: true
                }
            });
        }
    }
}

//路径修改面板中的修改运行样式事件
const editRunPattern = async (item) => {
    let updatePointData = {
        agentId: linePointPatternData.value.agentId,
        patternSig: linePointPatternData.value.patternData.patternSig,
        ...item
    }
   await updateWayPoint(updatePointData).then(res => {
        if(res.code === 200) {
            message.success('修改成功！')
        }else{
            message.error(res.message)
        }
        
    })
}

</script>

<style>
.mapEditColl{
    color:#fff !important
}
.mapEditColl .ant-drawer .ant-drawer-body{
    padding:0;
}
.mapEditColl .ant-drawer .ant-collapse-header{
    text-align: right
}

.mapEditColl .ant-collapse-content-box{
  padding: 0;
}
.CommPro-container{
    color: #fff;   
}
.collapse-container{
    color: #fff;
    /* text-align: right */
}
.ant-collapse{
    border:0px !important
}
.ant-collapse>.ant-collapse-item{
    border-bottom:0px !important
}
.ant-collapse-header{
    border-block: 1px solid #d9d9d9;
}
.ant-collapse-header{
    border-radius:0px !important;
    color: #fff
}
.ant-collapse .ant-collapse-content{
    color: #fff !important;
    background-color: rgba(0,0,0,0) !important;
    border-top: 0px !important;
}
.ant-collapse-header{
    color: #fff !important;
}
#dataLinkLayer{
    width: 100%;
    min-height: 300px;
}

.ant-collapse-content-box{
    padding: 4px !important;
}
.ant-collapse-header{
    align-items: center !important;
}
.ant-btn-dangerous:disabled{
    color: #c9c9c9 !important;
}
.ant-btn-primary:disabled{
    color: #c9c9c9 !important;
}
</style>