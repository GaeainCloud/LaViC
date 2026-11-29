<template>
    <!-- 导入实例 -->
    <div>
        <a-modal v-model:open="importOpen" title="导入实例" width="30%" :maskClosable="false" @cancel="formClose">
            <template #footer>
                <a-button @click="formClose">取消</a-button>
                <a-button type="primary" v-if="importType == 2" @click="importSubmit">确认</a-button>
                <a-button type="primary" v-else @click="importSubmit(1)">确认</a-button>
            </template>
            <a-form  :label-col="{span: 6,}">
                <a-form-item>
                    <template #label>
                        <span style="color: red;">*</span>
                        <span>创建人筛选</span>
                    </template>
                    <a-radio-group v-model:value="createFilterValue" @change="changeFilter" name="radioGroup">
                        <a-radio value="1">筛选自己</a-radio>
                        <a-radio value="2">筛选所有</a-radio>
                    </a-radio-group>
                </a-form-item>
                <a-form-item>
                    <template #label>
                        <span style="color: red;">*</span>
                        <span>实例</span>
                    </template>
                    <a-select show-search
                        @search="handleSearchAgent"
                        @popupScroll="handlePopupScroll"
                        @change="changeExamAgent"
                        v-model:value="importData.agentId"
                        :filter-option="false"
                        :options="agentListOption"
                        @focus="agetnListFocus"
                        @click.stop>
                            <template v-if="loadingMore" #notFoundContent>
                                <a-spin size="small" />
                            </template>
                    </a-select>
                </a-form-item>
                <div v-if="!isRunningImport">
                    <a-form-item v-if="formationList.length > 0">
                        <template #label>
                            <span style="color: red;">*</span>
                            <span>导入方式</span>
                        </template>
                        <a-radio-group v-model:value="importType" @change="handleChangeImportType">
                            <a-radio :value="2">仅当前实例</a-radio>
                            <a-radio :value="1">导入整个编队</a-radio>
                            </a-radio-group>
                    </a-form-item>
                    <a-form-item v-if="importType == 1">
                        <template #label>
                            <span style="color: red;">*</span>
                            <span>编队</span>
                        </template>
                        <a-select v-model:value="checkFormation" allowClear @clear="handleClear">
                            <!-- @click="changeFormAtion(item.formationSig)" -->
                            <a-select-option v-for="item in formationList" :key="item.formationSig" :value="item.formationSig">
                                <div style="display: flex; justify-content: space-between; align-items: center;">
                                    <span>{{ item.formationNameI18n }}</span>
                                    <a-button size="small" @click.stop>查看编队详情</a-button>
                                </div>
                            </a-select-option>
                        </a-select>
                    </a-form-item>
                </div>
                <!-- <a-form-item v-if="isRepeatFormation">
                    <template #label>
                        <span style="color: red;">*</span>
                        <span>想定中已存在的实例</span>
                    </template>
                    <a-table :dataSource="repeatAgentList" :showHeader="false" :pagination="false" size="small" :columns="columns">
                        <template #bodyCell="{ column, record }">
                            <template v-if="column.key === 'agentName'">
                                <span>{{ record.agentName + '('+ record.instanceName +')' }}</span>
                            </template>
                        </template>
                    </a-table>
                </a-form-item> -->
            </a-form>
        </a-modal>
    </div>
</template>

<script setup>
import { ref,onMounted,defineEmits,defineProps,watch,toRefs,nextTick } from "vue" 
import { message } from "ant-design-vue";
import { useStore } from 'vuex';
import {saveSysOfSysStep,setAgentIdWithWps,
    getAgentPatternById,getSimulationById,saveAgentPattern,getFormationByAgentId,inputFormationWithWps,getFormationById,getInstanceByAgentId,
    getAllInstance,getAgentByAgentId,getAgentById,selectAllModel,getAgentInstByParentId,appendAgentInstRunning } from '../utils/cesium.js'
import deepCopy from '/public/js/deepCopy.js';//深拷贝
import { createAgent, createPoint,createLabel, createPrimitiveLine, createFllowDialog } from '../assets/js/cesiumCreateAgent.js';

const store = useStore(); // 获取 Vuex store 实例

const props = defineProps({
  importOpen: {
    type: Boolean,
  },
  isRunningImport: {
    type: Boolean,
    default: false
  }
})
let isRunningImport = toRefs(props).isRunningImport
let importType = ref(2)
let checkFormation = ref('')
let isRepeatFormation = ref(false)
let repeatAgentList = ref([])
let createFilterValue = ref('1')

let isAsmParentPath = ref(false)
let emit = defineEmits(['closeForm'])
let formationList = ref([])
let runInsList = ref([])
const importOpen = toRefs(props).importOpen
const importData = ref({})
let openScenarios = ref('')//打开的想定

//监听vuex中实例树数据的变化
watch(()=> store.getters.getRunningTreeAgentData,(newValue)=>{
    runInsList.value = newValue
})

onMounted(()=>{
    runInsList.value = store.getters.getRunningTreeAgentData
    getAgentIdList()
    getInsOpenStatus()
    getModelUrlList()
})

//改变筛选方式
const changeFilter = () => {
    agentListOption.value = []
    agentIdList.value = []
    getAgentIdList()
}

//改变导入的方式触发查询实例的组装关系
const handleChangeImportType = () => {
    // 如果导入的是单个实例时就要在这时去查询实例的组装关系
    if(importType.value === 2) {
        for (const element of agentIdList.value) {
            if(element.agentId === importData.value.agentId) {
                //判断element.asmParentPath中是否包含/，如果不包含则是单个实例
                if(element.asmParentPath.indexOf('/') === -1) {
                    isAsmParentPath.value = false
                    break
                }else{
                    isAsmParentPath.value = true
                }
                break
            }
        }
    }
}
// let sessionUserName = sessionStorage.getItem('userName')
let sessionUserId = sessionStorage.getItem('userId')

//搜索实例
const handleSearchAgent = (val) => {
    getAllInstance({
        agentInstName: val,
        campSig: store.getters.getUserCheckCampSig.campSig,
        pageNum: 1,
        pageSize: 99999,
        findUserId: createFilterValue.value === '1' ? sessionUserId : ''
    }).then(res => {
        if (res.code === 200) {
            agentIdList.value = res.data.content
            agetnListFocus()
        }
    })
}

//清除选中的编队
const handleClear = () => {
    checkFormation.value = ''
    repeatAgentList.value = []
    isRepeatFormation.value = false
}

//获取状态为打开的想定的key
const getInsOpenStatus = (() => {
    let simId = store.getters.getopenScenarios
    if (simId) {
        openScenarios.value = simId
        store.commit('SET_openScenarios', openScenarios.value);
    }

})

let scrollPosition = 0;
let loadingMore = ref(false)

//点击导入的编队获取到编队中已经存在在想定中的实例
const changeFormAtion = async (sig) => {
    await getFormationById({
        formationSig: sig
    }).then(async res => {
        if(res.code === 200) {
            for (const element of res.data.formationMembers) {
                //如果agtentId不等于当前导入的实例则去查询实例的数据
                if(element.agentId !== importData.value.agentId) {
                    //获取到实例的数据
                    let resAgent = await getAgentByAgentId({ agentId: element.agentId });
                    let childRes = await getInstanceByAgentId({ agentId: element.agentId });
                    if(childRes.data.asmParentPath === element.agentId) {
                        //id相同代表是父级
                        let childAgent = await getAgentInstByParentId({ agentParentId: element.agentId });
                        if(childAgent.data) {
                            if(childAgent.data.length > 0) {
                                let list = []
                                for (const item of childAgent.data) {
                                    //获取到AgentData拿到子级实体
                                    list.push({
                                        agentId: item.agentId,
                                        modelUrl: getModelUrlFormodelUrlSlim(item.modelUrlSlim)
                                    })
                                    if(childRes.data.agentType === 'Instagent') {

                                    }else{
                                        const pos = Cesium.Cartesian3.fromDegrees(resAgent.data.waypoints[0].wps[0].wpsCore[0], resAgent.data.waypoints[0].wps[0].wpsCore[1], resAgent.data.waypoints[0].wps[0].wpsCore[2]);
                                        initModel(list,pos)
                                    }
                                }
                            }
                        }
                    }
                    //判断Agent是场景实体还是常规实体
                    if(childRes.data.agentType === 'Instagent') {
                        //获取到AgentData拿到子级实体
                        let list = []
                        for (const item of childRes) {
                            list.push({
                                agentId: item.agentId,
                                modelUrl: getModelUrlFormodelUrlSlim(item.modelUrlSlim)
                            })
                        }
                        
                        // let modelUrl = getModelUrlFormodelUrlSlim(childRes.data.modelUrlSlim);
                    }else{
                        initLoadSence(resAgent.data)
                    }
                }
            }
        }else{
            message.error(res.messgae)
        }
    })
}

//下拉列表滚动事件
const handlePopupScroll = (e) => {
    const { target } = e;
    const { scrollHeight, scrollTop, clientHeight } = target;
    if (scrollHeight - scrollTop === clientHeight) {
      instancePageNum.value += 1;
      loadingMore.value = true;
      scrollPosition = scrollTop; // 记录当前滚动位置
      // 已经到达底部，触发分页逻辑
      getAgentIdList();
    }
};

const agentListOption = ref([]) //导入实例
const agetnListFocus = () =>{
    agentListOption.value = agentIdList.value.map(item => {
        // const isDisabled = runInsList.value.some(runItem => runItem.key === item.agentId);
        return {
            value: item.agentId,
            label: item.agentName + '(' + item.instanceName + ')',
        };
    });
}

let instancePageNum = ref(1)
let agentIdList = ref([])
//点击获取到实例的列表
const getAgentIdList = () => {
    getAllInstance({
        campSig: store.getters.getUserCheckCampSig.campSig,
        pageNum: instancePageNum.value,
        pageSize: 100,
        findUserId: createFilterValue.value === '1' ? sessionUserId : ''
    }).then(res => {
        if (res.code === 200) {
            loadingMore.value = false;
            if (res.data.content.length === 0) {
                return
            } else {
                agentIdList.value = agentIdList.value.concat(res.data.content)
            }
            agetnListFocus()
            // 使用 nextTick 确保数据更新后再刷新下拉列表
            nextTick(() => {
                const dropdown = document.querySelector('.ant-select-dropdown');
                if (dropdown) {
                    dropdown.scrollTop = scrollPosition;
                }
            });
        }
    })
}

//根据agentId获取到agentData
const fetchAgentById = (agentId) => {
    return new Promise((resolve, reject) => {
        getAgentByAgentId({ agentId: agentId })
            .then(res => {
                if (res.code === 200) {
                    resolve(res.data);
                } else {
                    reject(new Error('查询失败'));
                }
            })
            .catch(error => {
                reject(error);
            });
    });
};

let selectAgentType = ref('');//选择的实例是场景实体还是常规实体去执行不同的添加运行样式的接口
let backAgentId = ref('');//上一次选择的实例
//点击自定义实例路径，切换实例时
const changeExamAgent = async () => {
    if(backAgentId.value) {
        removeInsEntity(backAgentId.value)
    }
    backAgentId.value = importData.value.agentId;
    let agentData = await fetchAgentById(importData.value.agentId);
    // let drawId = importData.value.agentId;
    // 等待 drawExample 执行完成
    await drawExample();

    if (selectAgentType.value === 'Instagent') {
        if (isWayPoint.value) {
            // draw = new Draw(window.$viewer,drawCompleteCallback)  //viewer 初始化的cesium对象画线的返回
            // draw.drawLine()//绘制起始点

            // editCesium.value.showCheckMap('line',drawId)
            // message.info('左击地图选择自定义实例路径，右键结束绘制！')
            //没有路径
            wayPoiintData.value.wps = [];
        } else {
            wayPoiintData.value.wps = [];
            let position = [];
            let positions = [];
            for (let index = 0; index < agentData.waypoints[0].wps.length; index++) {
                const wayEle = agentData.waypoints[0].wps[index];
                const pos = Cesium.Cartesian3.fromDegrees(wayEle.wpsCore[0], wayEle.wpsCore[1], wayEle.wpsCore[2]);
                createPoint(pos, importData.value.agentId + 'linePointEntity' + index, true);
                // 添加标签显示编号
                createLabel(pos, index, importData.value.agentId + 'linePointEntity' + index + 'label', 'linePointLabelNum', true);
                positions.push(wayEle);
                position.push(pos);
            }
            wayPoiintData.value = {...agentData.waypoints[0]}
            wayPoiintData.value.wps = positions;
            // 创建线段
            createPrimitiveLine(importData.value.agentId + 'lineEntity', position, Cesium.Color.WHITE, true);
            if (!position[0]) {
                return;
            }
            initModel(position[0]);
        }
    }
    getAgentFormation();
};

//加载模型
const initModel = (pos,list) => {
    let modelList = store.getters.getPrimitiveModel
    let initList = list ? list : checkInitChildrenModel.value
    initList.forEach(async childModel => {
        if(!modelList.get(childModel.agentId)) {
            await createAgent(childModel.agentId, childModel.modelUrl, pos);
            let data = await getInstanceByAgentId({
                agentId: childModel.agentId
            });
            if(data.data.asmParentPath === childModel.agentId) {
                //id相同代表是父级
                //data.subagents数组中的childVolume相加
                let childVolume = 0;
                if (data.data.subagents) {
                    for (const iterator of data.data.subagents) {
                        childVolume += iterator.childVolume;
                    }
                }
                let isShow = false
                if(store.getters.getshowMJBIcon === '0') {
                    isShow = false
                }else{
                    isShow = true
                }
                let imgUrl = await getModelUrlForIconUrl(data.data.modelUrlSlim);
                createFllowDialog(data.data, pos, childModel.agentId + 'dialogPosition', 'followDialog', childVolume, imgUrl, isShow);
            }
        }
    });
}

// 获取实例的编队
const getAgentFormation = () => {
    formationList.value = []
    getFormationByAgentId({
        agentId: importData.value.agentId,
        simulationSig: openScenarios.value
    }).then(res => {
        if(res.code === 200) {
            formationList.value = res.data
            if(formationList.value.length > 0) {
                //初始选择的为单个实例，所以要去查询实例的组装关系
                handleChangeImportType()
            }
        }else{
            message.error(res.messgae)
        }
    })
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

let isWayPoint = ref(false);//导入的实例是否包含任务路径
let checkInitChildrenModel = ref([])
let checkAgentKey = ref('')
//选择实例后获取到实例和子级实例的模型
const drawExample = async () => {
    checkInitChildrenModel.value = [];
    for (const iterator of agentIdList.value) {
        if (iterator.agentId === importData.value.agentId) {
            selectAgentType.value = iterator.agentType;
            checkAgentKey.value = iterator.agentKey;
            if (selectAgentType.value === 'Instagent') {
                // 获取到AgentData拿到子级实体
                const res = await getAgentById({ id: iterator.agentKey });
                if (res.code === 200) {
                    if (res.data.waypoints.length === 0) {
                        isWayPoint.value = true;
                    } else {
                        isWayPoint.value = false;
                    }
                    let modelUrl = getModelUrlFormodelUrlSlim(iterator.modelUrlSlim)
                    if(!modelUrl) {
                        if(res.data.model.dimModelUrls && res.data.model.dimModelUrls.length > 0) {
                            modelUrl = res.data.model.dimModelUrls[0].url
                        }else {
                            modelUrl = 'public/img/agent/arrow.glb'
                        }
                    }
                    // 构建要加载的模型数据
                    checkInitChildrenModel.value = [{
                        modelUrl: modelUrl,
                        agentId: iterator.agentId,
                    }];
                    if (res.data.subagents.length > 0) {
                        // 获取到自己实体的详情主要需要模型路径
                        const childRes = await getAgentIdByParentId(iterator.agentId);
                        childRes.forEach(element => {
                            // 从三维模型库中获取到模型路径
                            let url = getModelUrlFormodelUrlSlim(element.modelUrlSlim);
                            if(!url) {
                                if(element.model.dimModelUrls && element.model.dimModelUrls.length > 0) {
                                    url = element.model.dimModelUrls[0].url
                                }else {
                                    url = 'public/img/agent/arrow.glb'
                                }
                            }
                            checkInitChildrenModel.value.push({
                                modelUrl: url,
                                agentId: element.agentId,
                            });
                        });
                    }
                }
            }
            break;
        }
    }
};

//根据modelUrlSilm查询模型路径
const getModelUrlFormodelUrlSlim = (model) => {
    let modelSlim = modelUrlList.value.filter(item => {
        return item.sig === model;
    });
    return modelSlim[0].modelUrl
}

let modelUrlList = ref([])
//获取到三维模型库的数据
const getModelUrlList = () => {
    selectAllModel({
        pageNum: 1,
        pageSize: 9999,
    }).then(res => {
        if (res.code === 200) {
            modelUrlList.value = res.data.content
            for (const iterator of modelUrlList.value) {
                if(iterator.dimModelUrls && iterator.dimModelUrls.length > 0) {
                    for (const item of iterator.dimModelUrls) {
                        if (item.selected) {
                            iterator.modelUrl = item.url
                        }
                    }
                }
            }
        }
    })
}

//根据父级AgentId查询实例
const getAgentIdByParentId = (agentId) => {
    return new Promise((resolve, reject) => {
        getAgentInstByParentId({ agentParentId: agentId })
            .then(res => {
                if (res.code === 200) {
                    resolve(res.data);
                } else {
                    reject(new Error('查询失败'));
                }
            })
            .catch(error => {
                reject(error);
            });
    });
};

//加载场景实体的函数
const initLoadSence = (data) => {
    if(data.pois.length === 0) {
        return
    }
    //geojson不标准所以循环加载后续可以直接使用cesium加载geojson的方法
    let flyToPOs = Cesium.Cartesian3.fromDegrees(data.pois[0].poiGeoJSON.features[0].geometry.coordinates[0][0][0], data.pois[0].poiGeoJSON.features[0].geometry.coordinates[0][0][1], 10000)
    for (const iterator of data.pois) {
        let pointList = iterator.poiGeoJSON.features[0].geometry.coordinates[0]

        window.$viewer.entities.add({ // 重新添加多边形
            name: 'agentKeyModel',
            polygon: {
                hierarchy: Cesium.Cartesian3.fromDegreesArray(pointList.flat()),
                material: Cesium.Color.RED.withAlpha(0.5)
            }
        });

        for (const itme of pointList) {
            let pos = Cesium.Cartesian3.fromDegrees(itme[0], itme[1]);
            window.$viewer.entities.add({
                position: pos,
                name: 'agentKeyModel',
                point: {
                    pixelSize: 10,
                    color: Cesium.Color.YELLOW,
                    outlineColor: Cesium.Color.BLACK,
                    outlineWidth: 2
                }
            })
        }
    }
    window.$viewer.camera.flyTo({
        destination: flyToPOs,
        orientation: {
            heading: Cesium.Math.toRadians(0.0), // 方向
            pitch: Cesium.Math.toRadians(-90.0), // 俯仰角
            roll: 0.0 // 旋转角
        },
        duration: 1 // 飞行持续时间，单位为秒
    });
}

//添加实例时向打开的想定中添加运行样式,向想定中添加实例时首先要获取到现在的想定下的实例数组(想定详情)
const getInsRunStyleList = async (id) => {
    // 获取到想定详情
   await getSimulationById({
        key: openScenarios.value
    }).then(async res => {
        if (res.code === 200) {
            let data = res.data
            // 获取到运行样式
           await getAgentPatternById({
                id
            }).then( async resA => {
                if (resA.code === 200) {
                    if (data.runningPatterns) {
                        data.runningPatterns.push({
                            "patternAgentUpdates": [],
                            "patternSigRef": id
                        })
                    } else {
                        data.runningPatterns = []
                        data.runningPatterns.push({
                            "patternAgentUpdates": [],
                            "patternSigRef": id
                        })
                    }
                    for (const item of resA.data.patternAgents) {
                        for (const i of data.runningPatterns) {
                            // 判断只向当前新增运行样式中添加实例Id
                            if (i.patternSigRef === resA.data.patternSig) {
                                i.patternAgentUpdates.push({
                                    "patternAgentAzimuth": 0,
                                    "patternAgentInstId": item.agentId,
                                    "patternAgentInstWaypoints": []
                                })
                                break
                            }
                        }
                    }
                    await saveSys(data, 'edit')
                }
            })
        }
    })
}

//点击保存想定
const saveSys = async (data) => {
    await saveSysOfSysStep(data).then(res => {
        if (res.code !== 200) {
            message.error(res.messgae)
        } 
    })
}

//保存添加运行样式
const saveAgentPatternSence = (agentId, agentKey) => {
    return new Promise((resolve, reject) => {
        saveAgentPattern({
            "patternAgents": [
                {
                    "agentEntityId": "string",
                    "agentIcon": "string",
                    "agentId": agentId,
                    "agentInstId": "string",
                    "agentKey": agentKey,
                    "agentLabel": "string",
                    "agentNote": "string",
                    "asmOffsets": {
                        "offsetpitch0": 0,
                        "offsetroll0": 0,
                        "offsetx0": 0,
                        "offsety0": 0,
                        "offsetyaw0": 0,
                        "offsetz0": 0
                    },
                    "asmParentPath": "string",
                    "azimuth": 0,
                    "clusterCodes": [],
                    "speed0": 0,
                    "waypoints": []
                }
            ],
            "inputSimInfo": []
        }).then(res => {
            if (res.code === 200) {
                message.success('执行成功！')
                resolve(res.data);
            } else {
                reject(new Error('查询失败'));
            }
        })
            .catch(error => {
                reject(error);
            });
    });
};

let wayPoiintData = ref({
    wps: []
})

//提交导入编队
const handleSubFormation = () => {
    inputFormationWithWps({
        formationSig: checkFormation.value,
        simulationSig: openScenarios.value,
    }).then(async res => {
        if(res.code === 200) {
            message.success('编队导入成功！')
            formClose(1)
        }else{
            message.error(res.messgae)
        }
    })
}

//提交导入
const importSubmit = async (type) =>{
    if(isRunningImport.value) {
        appendAgentInstRunning({
            agentId: importData.value.agentId,
            simulationSig: openScenarios.value
        }).then(async res => {
            if(res.code === 200) {
                backAgentId.value = ''
                let runningTree = store.getters.getRunningInsList
                let parent = {
                    key: '',
                    title: '',
                    waypoints: {},
                    children: []
                }
                for (const element of checkInitChildrenModel.value) {
                    const agentData = await getAgentByAgentId({ agentId: element.agentId });
                    if(element.id === importData.value.agentId) {
                        parent = {
                            key: element.agentId,
                            title: agentData.data.agentName,
                            waypoints: wayPoiintData.value,
                            children: []
                        }
                        runningTree.push(parent)
                    }else{
                        parent.children.push({
                            key: element.agentId,
                            title: agentData.data.agentName,
                            waypoints: agentData.data.waypoints[0],
                            // children: []
                        })
                    }
                }
                importOpen.value = false
                wayPoiintData.value.wps = []
                store.commit('SET_runningInsList',runningTree)
                emit('closeForm')
                message.success('导入成功')
            }else{
                message.error(res.messgae)
            }
        })
    }else{
        if(type === 1) {
            //导入编队
            handleSubFormation()
        }else{
            if(selectAgentType.value === 'Instagent') {
                const isDisabled = runInsList.value.some(runItem => runItem.key === importData.value.agentId);
                if(isDisabled) {
                    message.error('该实例已经在想定中！')
                    return
                }
                setAgent()
            }else{
                saveAgentPatternSence(importData.value.agentId, checkAgentKey.value).then(async resData => {
                    const res = await getAgentByAgentId({ agentId: importData.value.agentId });
                    initLoadSence(res.data)
                    getInsRunStyleList(resData, importData.value.agentId)
                })
            }
        }
    }
}

//添加实例
const setAgent = () => {
    setAgentIdWithWps({
        agentId: importData.value.agentId,
        simulationSig: openScenarios.value,
        latOffset: 0,
        lonOffset: 0,
        patternWayPoint: wayPoiintData.value
    }).then(async response => {
        if (response.code === 200) {
             //导入实例后向vuex中存储实例
            const AgentData = await getInstanceByAgentId({ agentId: importData.value.agentId });
            let childAgent = await getAgentInstByParentId({ agentParentId: importData.value.agentId });
            if(childAgent.data) {
                if(childAgent.data.length > 0) {
                    for (const item of childAgent.data) {
                        store.commit('SET_initInstance', {key: item.agentId, value: item})
                    }
                }
            }
            store.commit('SET_initInstance', {key: importData.value.agentId, value: AgentData.data})
            // 添加实例时向打开的想定中添加运行样式
            // getInsRunStyleList(response.data, importData.value.agentId)
            wayPoiintData.value.wps = []
            message.success('导入成功')
            formClose(1)
        } else {
            message.error('添加失败')
        }
    })
}

// watch(()=>importOpen.value,(newValue)=>{
//     if(newValue){
//         getAgentIdList()
//     }
// })

//删除模型及线等
const removeInsEntity = () => {
    //从地图中以及vuex中删除实例
    let modelList = store.getters.getPrimitiveModel
    //删除地图中绘制的点线以及标签
    let pointPrimitives = store.getters.getPointPrimitiveColl
    let labelPrimitives = store.getters.getLabelPrimitiveColl
    let linePrimitive = store.getters.getLinePrimitiveColl
    const billboardCollection = store.getters.getBillboardCollection;
    let primitives = window.$viewer.scene.primitives
    //在modelList的map中找到包含agentId的key删除
    for (const item of checkInitChildrenModel.value) {
        //遍历map获取到key和value
        for (const [key, value] of modelList) {
            if(key) {
                if(key === item.agentId) {
                    const foundPrimitive = primitives._primitives.find(p => p.id === item.agentId);
                    primitives.remove(foundPrimitive)
                    // 查询该实例是否有子实例
                    getAgentInstByParentId({ agentParentId: item.agentId }).then(res => {
                        // 检查接口返回的状态码是否为200，表示成功
                        if (res.code === 200) {
                            // 如果有数据，即有代理信息需要删除
                            if (res.data.length > 0) {
                                // 遍历结果，删除每个代理
                                res.data.forEach(insItem => {
                                    let delModel = modelList.get(insItem.agentId);
                                    if(delModel) {
                                        const foundPrimitive = primitives._primitives.find(p => p.id === delModel.id);
                                        if (foundPrimitive) {
                                            // 找到了具有相同 id 的 Primitive 对象
                                            primitives.remove(foundPrimitive);
                                        }
                                    }
                                });
                            }
                        }
                    });
                }else if(key.indexOf(item.agentId) !== -1) {
                    pointPrimitives.remove(value)
                    labelPrimitives.remove(value)
                    linePrimitive.remove(value)
                    billboardCollection.remove(value)
                }
                // modelList.delete(key)

                store.commit('REMOVE_PrimitiveModel', key);
            }
        }
    }
}

const formClose = (type) =>{
    importOpen.value = false
    if(type === 1) {
        emit('closeForm',type)
    }else{
        removeInsEntity()
        emit('closeForm')
    }
}

</script>

<style>
.ant-select .ant-select-arrow{
    color: #fff;
}
</style>