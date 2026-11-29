<template>
    <div v-if="false" class="rightBottom">
        <a-row>
            <!-- <a-button v-if="!isExpanded" type="primary" @click="toggleCommandBox"><LeftOutlined /></a-button> -->
            <!-- <a-col :span="0.5" v-show="isExpanded" style="border: 1px solid rgba(255, 255, 255, 0.5);
                border-radius: 8px 0px 0px 8px;
                background: rgba(0, 0, 0, 0.5);">
                <a-button style="border: none;padding: 0;"  @click="toggleCommandBox"><LeftOutlined /></a-button>
            </a-col> -->
            <a-col :span="22" :md="16" :lg="12" :xl="8"  class="commandBox">
                <div class="selectDiv">
                    <a-row align="middle">
                        <a-col :span="22">
                            <a-popover v-model:open="isShowCard" trigger="manual">
                                <template #content>
                                    <div v-for="(item, index) in instructList" :key="index"
                                        :style="index > 0 ? { marginTop: '0.5rem' } : {}">
                                        <a-button
                                            :disabled="(item.nameKeyword == 'close' || item.nameKeyword == 'execute' || item.nameKeyword == 'inst') && openScenarios == ''"
                                            ghost @click="checkAndNext(item, index)">{{ item.nameI18n }}</a-button>
                                    </div>
                                </template>
                                <img style="width: 1.7rem;cursor: pointer;" @click="isShowCard = !isShowCard"
                                    v-if="isShowSvg" src="/img/mouse-click.svg" />
                                <div style="display:flex;" v-else-if="!isShowSvg">
                                    <div v-for="(item, index) in showSelectedButton" style="display: inline-block;"
                                        :key="index" :style="index > 0 ? { marginLeft: '0.5rem' } : {}">
                                        <a-button ghost v-if="index == 0">
                                            <template #icon>
                                                <PlusOutlined style="color: #fff;" />
                                            </template>
                                            {{ item.nameI18n }}
                                        </a-button>
                                        <a-button ghost @click="addInput(item, index);" v-else-if="index == 1">
                                            <template #icon>
                                                <PlusOutlined style="color: #fff;" />
                                            </template>
                                            {{ item.nameI18n }}
                                        </a-button>
                                        <span v-else-if="item.value == 'input'" style="width: 200px;">
                                            <a-input-search v-if="item.nameI18n == 'Axn'" v-model:value="agentId"
                                                @search="clickQueryAxn" placeholder="input search text" @click.stop>
                                                <template #enterButton>
                                                    <a-button>
                                                        <CheckOutlined />
                                                    </a-button>
                                                </template>
                                            </a-input-search>
                                            <!-- 执行动作选择实例 -->
                                            <a-select v-if="item.nameI18n == 'selectAgent'"
                                                placeholder="select search text" v-model:value="agentId"
                                                style="width: 150px" :options="AgentOptions" @focus="getAgentIdList(1)"
                                                @change="clickQueryAxn" @click.stop>
                                                <!-- <template #suffixIcon>
                                                <a-button type="text" @click="clickQueryAxn" class="suff-container">
                                                    <CheckOutlined />
                                                </a-button>
                                            </template> -->
                                            </a-select>
                                            <!-- 执行动作选择DoE配置 -->
                                            <a-select v-else-if="item.nameI18n == 'selectDoE'"
                                                placeholder="select search text" v-model:value="agentId"
                                                style="width: 150px" :options="DoEOptions" @focus="getDoESelect"
                                                @click.stop>
                                            </a-select>
                                            <div v-else>
                                                <a-select 
                                                    v-if="isAddAgentId == 1" 
                                                    v-model:value="agentId"
                                                    style="width: 150px;"
                                                    @click.stop>
                                                    <a-select-option v-for="item in agentIdList" :key="item.agentId"
                                                        :value="item.agentId">{{
                                                            item.agentName }}</a-select-option>
                                                </a-select>
                                                <!-- 为导入实例时选择实例后选择点位然后加载相对路径 -->
                                                <a-select 
                                                    v-else-if="isAddAgentId == 7"
                                                    @popupScroll="handlePopupScroll"
                                                    @change="changeExamAgent(1)"
                                                    v-model:value="agentId" 
                                                    :options="agentListOption"
                                                    @focus="agetnListFocus"
                                                    style="width: 150px;" 
                                                    @click.stop>
                                                        <template v-if="loadingMore" #notFoundContent>
                                                            <a-spin size="small" />
                                                        </template>
                                                    <!-- <a-select-option v-for="item in agentListOption" :disabled="item.disabled" :key="item.agentId"
                                                        :value="item.agentId">{{ item.agentName }}</a-select-option> -->
                                                </a-select>
                                                <!-- 导入编队 -->
                                                <a-select v-else-if="isAddAgentId == 11" v-model:value="agentId" @focus="getFormationsTree" @change="changeExamAgent(2)" style="width: 150px;" @click.stop>
                                                    <a-select-option v-for="item in formactionList" :key="item.formationSig" :value="item.formationSig">{{ item.formationNameI18n }}</a-select-option>
                                                </a-select>
                                                <a-select v-else-if="isAddAgentId == 2" v-model:value="agentId"
                                                    @focus="getAgentKey" style="width: 150px;" @click.stop>
                                                    <a-select-option v-for="item in agentKeyList" :key="item.agentKey"
                                                        :value="item.agentKey">{{
                                                            item.agentName }}</a-select-option>
                                                </a-select>
                                                <a-select v-else-if="isAddAgentId == 4" v-model:value="agentId"
                                                    style="width: 150px;" @click.stop>
                                                    <a-select-option v-for="item in sostepList"
                                                        :key="item.simulationSig" :value="item.simulationSig">{{
                                                            item.simulationName }}</a-select-option>
                                                </a-select>
                                                <a-input v-else-if="isAddAgentId == 3" v-model:value="agentId"
                                                    @click.stop />
                                                <a-select v-else-if="isAddAgentId == 5 && !ImportValue" style="width: 200px" v-model:value="ImportValue">
                                                    <a-select-option value="航班时刻表">航班时刻表</a-select-option>
                                                    <!-- <a-select-option value="AFSim">AFSim</a-select-option> -->
                                                </a-select>
                                                <a-select v-if="ImportValue == '航班时刻表'" 
                                                    v-model:value="FlightScheduleId"
                                                    allowClear
                                                    placeholder="select search text"
                                                    style="width: 220px"
                                                    :options="FlightOptions"
                                                    @focus="FlightFocus"
                                                    @change="FlightChange"
                                                />
                                                <a-button v-if="ImportValue == 'AFSim'">AFSim</a-button>
                                                <!-- 导出想定 -->
                                                <div v-else-if="isAddAgentId == 8" compact style="display: flex;">
                                                    <a-input-group >
                                                        <a-select  
                                                            v-model:value="agentSimulationSigs"
                                                            mode="multiple"
                                                            placeholder="选择导出想定"
                                                            style="width: 200px;" @click.stop
                                                            :options="simulationSigsOptions"
                                                            @focus="simulationSigFocus">
                                                        </a-select>
                                                        <a-button @click="updataType"><CheckOutlined /></a-button>
                                                    </a-input-group>
                                                    <a-select
                                                        v-if="TypeVis"
                                                        placeholder="选择导出类型"
                                                        v-model:value="simulationSigType"
                                                        >
                                                        <a-select-option value="json">json</a-select-option>
                                                        <a-select-option value="xml">xml</a-select-option>
                                                        <a-select-option value="txt">txt</a-select-option>
                                                    </a-select>
                                                 </div>
                                                <a-upload v-if="isAddAgentId == 9" v-model:file-list="fileList"
                                                    :multiple="true" :before-upload="beforeUpload"
                                                    style="display: flex;">
                                                    <a-button>
                                                        <upload-outlined></upload-outlined>
                                                        想定
                                                    </a-button>
                                                </a-upload>
                                                <a-upload v-else-if="isAddAgentId == 10" v-model:file-list="fileListScenairo"
                                                    :multiple="false" :before-upload="beforeUploadFile"
                                                    style="display: flex;">
                                                    <a-button>
                                                        <upload-outlined></upload-outlined>
                                                        选择想定文件
                                                    </a-button>
                                                </a-upload>
                                                <!-- <a-button v-if="ImportValue == 'AFSim'">AFSim</a-button> -->
                                            </div>
                                            <!-- <a-input v-model:value="agentId" placeholder="input search text" @click.stop /> -->
                                        </span>
                                        <a-select v-model:value="checAxnVal" class="custom-select" allowClear
                                            placeholder="请选择动作" style="width:10rem;" v-else-if='item.value == "select"'
                                            size="default">
                                            <a-select-option v-for="item in selectAxn" :key="item.axnKeyword"
                                                :value="item.axnKeyword">{{ item.axnName +
                                                    '/' + item.axnNameI18n }}</a-select-option>
                                        </a-select>
                                       <a-input v-model:value="item.axnNumber" style="width: 80px;margin-left: 10px;" v-if='item.value == "select"' ></a-input>
                                    </div>
                                </div>
                            </a-popover>
                        </a-col>
                        <a-col :span="2" v-if="!isShowSvg" align="right">
                            <CloseOutlined @click="removeSelected" style="cursor: pointer;color: #fff;" />
                        </a-col>
                    </a-row>
                </div>
            </a-col>
            <a-col align="right" class="sendClass"  :span="2">
                <a-button style="border: none;padding: 0;" :disabled="isSubmitExample" v-if="!loading" :loading="loading" @click="agentIdAdd">
                    <img style="height: 90%;cursor: pointer;" src="/img/cc-plane1.svg" />
                </a-button>
                <sync-outlined v-else spin />
            </a-col>
        </a-row>
        
    </div>
    <cesiumEditEntity :checkInitChildrenModel="checkInitChildrenModel" :openScenarios="openScenarios" @getDrawWayPointValue="getDrawWayPointValue" ref="editCesium">
    </cesiumEditEntity>
</template>

<script setup>
import { ref, onMounted, reactive, nextTick, watch, watchEffect, defineEmits, toRefs, defineExpose } from "vue"
import { PlusOutlined, CloseOutlined, CheckOutlined, UploadOutlined, SyncOutlined,LeftOutlined } from '@ant-design/icons-vue';
import { exportSimulation,inputSimulation,getAllFormation,inputFormationWithWps,getFormationById,
    getFlightScheduleList,getFlightScheduleById,uploadObject,saveInst, saveAgentPattern, getRootInstruct, getAllAgentPattern, getAgentPatternById, getAgentPatternByIdSendToGaeaActor, sendAgentToGaeactor, getAgentInstByParentId, getAllInstance, setAgentIdWithWps, startSimulation,
    getAgentById, selectAllModel, updateState, saveSysOfSysStep, getAllSysOfSysStep, getSimulationById, runSimulation, updateAgentPattern, setAgentId, getAgentByAgentId, getActionByAgentId, getAllAgent, deleteSimulation, updateSysOfSysStep,PoiCmd
} from '../utils/cesium.js'
import { saveFlight } from '../utils/flight'
import deepCopy from '/public/js/deepCopy.js';//深拷贝
import Draw from '/public/js/drawMap.js';//地图绘制
import { message, Modal } from 'ant-design-vue';
// import {Gaea90,Gaea} from '/public/js/config/index.js'
import axios from "axios";
import * as XLSX from 'xlsx';
import axiosInstance from '../utils/http';
import cesiumEditEntity from './cesiumVue/cesiumEditEntity.vue';
import { useStore } from 'vuex';
import instance from "../utils/http";

const store = useStore(); // 获取 Vuex store 实例
const ImportValue = ref('')
const baseURL = axiosInstance.defaults.baseURL;
const AgentOptions = ref([])
let loading = ref(false)
let editCesium = ref(null)
//参数定义
const instructList = ref([]);//选择的指令列表

var Gaea = window.Gaea

let isSubmitExample = ref(false)
const selectAxn = ref([]);//动作的列表
const checAxnVal = ref('');//选中的动作
const isShowSvg = ref(true);//是否显示开始选择的图标
let isShowCard = ref(false);//是否显示选择的指令列表
let isExpanded = ref(false) // 控制指令框的展开与否
let showSelectedButton = ref([]);//显示已选中的指令
let agentId = ref('');//输入框的值
let selectAgentType = ref('');//选择的实例是场景实体还是常规实体去执行不同的添加运行样式的接口
let selectAgentKey = ref('');//选择的实例时获取到agentKey
let wayPointViewer = ref(null)
let socketUrl = ref('')
let openScenarios = ref('')//打开的想定
let axnParttenId = ref('');//当执行动作时需要的运行样式id
let modelUrlList = ref([])
let agentIdList = ref([])
let agentKeyList = ref([])
let sostepList = ref([])
let draw
let wayPointsEntityId = ref([])
let wayLineEntityID = ref('')
let checkInitModelUrl = ref('')
let checkInitChildrenModel = ref([])
let ellipseEntity = null;
let lineEntity = null;
let wayPoiintData = ref({
    wps: []
})
let checkAgentKey = ref('')
let isWayPoint = ref(false);//导入的实例是否包含任务路径
let instancePageNum = ref(1)
let loadingMore = ref(false)
// let checkAndNextBtn = ref([])//点击选择的指令
//生命周期和监听
onMounted(() => {
    getInsOpenStatus()
    getModelUrlList()
    // getAgentKey()
    getSysOfList()
})

// watch(() => store.getters.getopenScenarios, async (newVal, oldVal) => {
//     if(!newVal){
//         openScenarios.value = newVal
//         // store.commit('SET_openScenarios', openScenarios.value);
//         setSelectBtn()
//     }else{
//         getInsOpenStatus()
//     }
// })

const props = defineProps({
    wayPointViewer: {
        type: Object,
        default: () => null
    },
    selectedKeys: {
        type: Array,
        default: () => []
    },
    runInsList: {
        type: Array,
        default: () => []
    }
});
const emit = defineEmits(['update:selectedKeys', 'initSocket', 'delSys', 'delLoadSim','openSimlationSig']);
const selectedKeysRef = ref(props.selectedKeys);
const runInsList = toRefs(props).runInsList
let scrollPosition = 0;

nextTick(() => {
    wayPointViewer.value = props.wayPointViewer
})

//函数定义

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

//选择实例后获取到实例和子级实例的模型
const drawExample = async () => {
    checkInitChildrenModel.value = []
    for (const iterator of agentIdList.value) {
        if (iterator.agentId == agentId.value) {
            selectAgentType.value = iterator.agentType
            checkAgentKey.value = iterator.agentKey
            if (selectAgentType.value == 'Instagent') {
                //获取到AgentData拿到子级实体
                const res = await getAgentById({ id: iterator.agentKey });
                if (res.code == 200) {
                    if (res.data.waypoints.length > 0) {
                        isWayPoint.value = false
                    } else {
                        isWayPoint.value = true;
                    }
                    // checkInitModelUrl.value = getModelUrlFormodelUrlSlim(iterator.modelUrlSlim)
                    // 构建要加载的模型数据
                    checkInitChildrenModel.value = [{
                        modelUrl: getModelUrlFormodelUrlSlim(iterator.modelUrlSlim),
                        agentId: iterator.agentId,
                    }]
                    if (res.data.subagents.length > 0) {
                        // 获取到自己实体的详情主要需要模型路径
                        getAgentIdByParentId(iterator.agentId).then(childRes => {
                            childRes.forEach(element => {
                                //从三维模型库中获取到模型路径
                                let url = getModelUrlFormodelUrlSlim(element.modelUrlSlim)
                                checkInitChildrenModel.value.push({
                                    modelUrl: url,
                                    agentId: element.agentId,
                                })
                            });
                        })
                    }
                }
            }
            break
        }
    }
}

//获取到编队中的实例（暂时获取到编队中第0个）
const getFormationDraw = async () => {
    let id = ''
    await getFormationById({
        formationSig: agentId.value
    }).then(res => {
        if(res.code == 200) {
            id = res.data.formationMembers[0].agentId
        }else{
            message.error('获取编队失败！')
        }
    })
    return id
}

//点击自定义实例路径，切换实例时
const changeExamAgent = async (type) => {
    let res
    let drawId
    if(type == 1) {
        res = await fetchAgentById(agentId.value)
        drawId = agentId.value
    }else{
        //获取到编队中的实例（暂时获取到编队中第0个）
        let id = await getFormationDraw()
        res = await fetchAgentById(id)
        selectAgentType.value = res.agentType
        drawId = id
    }
    await drawExample()
    if(res.agentType == "Scene") {
        isSubmitExample.value = false
        return
    }
    if (selectAgentType.value == 'Instagent') {
        if (isWayPoint.value || type == 2) {
            editCesium.value.showCheckMap('line',drawId)
            message.info('左击地图选择自定义实例路径，右键结束绘制！')
        } else {
            editCesium.value.showCheckMap('point', drawId)
            message.info('左击地图选择实例起始点！')
        }
    } else {
        isSubmitExample.value = false
    }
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

//绘制完成后子组件调用该父组件函数传递参数
const getDrawWayPointValue = async (dataList) => {
    isSubmitExample.value = false
    wayPoiintData.value.wps = dataList.wps
    let agentData = await getAgentByAgentId({
        agentId: agentId.value,
    })
    let position = Cesium.Cartesian3.fromDegrees(dataList.wps[0].wpsCore[0], dataList.wps[0].wpsCore[1], dataList.wps[0].wpsCore[2]);
    // 创建文字军牌
    await createFllowDialog(agentData.data, position,agentId.value + 'dialogPosition', 'followDialog');
}

// 创建文字军牌的函数
const createFllowDialog = async (insData,position, id,name) => {
  let isShow = false
  if(store.getters.getshowMJBIcon == '0') {
    isShow = false
  }else{
    isShow = true
  }
  const billboardCollection = store.getters.getBillboardCollection;
  let imgUrl =await getModelUrlForIconUrl(insData.modelUrlSlim);
  let imgId= id + '_icon'
  // 添加图标
  const icon = billboardCollection.add({
    position: position,
    image: imgUrl, // 图标的路径
    scale: 0.5, // 调整图标的大小
    pixelOffset: new Cesium.Cartesian2(-40, -50), // 调整图标的位置，使其位于标签的左边
    id: imgId, // 图标的唯一标识
    show: isShow // 根据 showLabel 的值控制显示/隐藏
  });

  const labelPrimitives = store.getters.getLabelPrimitiveColl;
  let positionData = `${insData.agentName + '\n'}`
  const label = labelPrimitives.add({
    position: position,
    text: positionData,
    fillColor: Cesium.Color.WHITE,
    outlineColor: Cesium.Color.BLACK,
    outlineWidth: 1.0,
    showBackground: true,
    backgroundColor: new Cesium.Color(0,0,0,0.3),
    backgroundPadding: new Cesium.Cartesian2(7, 5),
    font: '16px sans-serif',
    id: id,
    name: name,
    style: Cesium.LabelStyle.FILL_AND_OUTLINE,
    outlineWidth: 2,
    pixelOffset: new Cesium.Cartesian2(5, 10), // 调整标签位置
    show: isShow, // 根据 showLabel 的值控制显示/隐藏
  });
  store.commit('SET_PrimitiveModel', { key: id, value: label });
  store.commit('SET_PrimitiveModel', { key: imgId, value: icon });
//   return label;
};

//点击获取到想定的列表
const getSysOfList = () => {
    getAllSysOfSysStep({
        pageNum: 1,
        pageSize: 999,
    }).then(res => {
        if (res.code == 200) {
            sostepList.value = res.data.content
        }
    })
}

//点击获取到实例的列表
const getAgentIdList = (type) => {
    getAllInstance({
        campSig: store.getters.getUserCheckCampSig.campSig,
        pageNum: instancePageNum.value,
        pageSize: 100,
    }).then(res => {
        if (res.code == 200) {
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
            if (type == 1) {
                AgentOptions.value = res.data.content.map(item => ({
                    value: item.agentId,
                    label: item.agentName,
                }));
            }
        }
    })
}

//点击获取到实体列表进行添加实例
const getAgentKey = async () => {
    let campSigValue = '';

    //判断是否为导调方
    if (!store.getters.getUserCheckCampSig.isLeader) {
        campSigValue = store.getters.getUserCheckCampSig.campSig;
    }

    try {
        let res;
        if (campSigValue !== '') {
            res = await getAllAgent({ campSig: campSigValue,agentKwd: "" });
        } else {
            res = await getAllAgent({agentKwd: ""});
        }

        if (res.code === 200) {
            agentKeyList.value = res.data.content;
        } else {
            console.error('Error: Unexpected response code:', res.code);
        }
    } catch (error) {
        console.error('Error fetching agent data:', error);
    }
}

//获取到三维模型库的数据
const getModelUrlList = () => {
    selectAllModel({
        pageNum: 1,
        pageSize: 9999,
    }).then(res => {
        if (res.code == 200) {
            modelUrlList.value = res.data.content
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
        }
    })
}

//点击给gaeactor发送指令
const sendInstruct = () => {
    let axnVars = []
    for (const iterator of selectAxn.value) {
        // 假设数据中每个对象的键名为 vardefs
        if (iterator.vardefs) {
            for (const vardef of iterator.vardefs) {
                let obj = {};
                obj[vardef.varKeyword] = vardef.varDefault[0];
                axnVars.push(JSON.stringify(obj));
            }
        }
    }
    // 发射参数
    let reqData = {
        "patternId": axnParttenId.value,
        "agentId": agentId.value,
        "parameters": [{
            "axnKeyword": checAxnVal.value,
            "axnVars": axnVars
        }],
        "recordSig": store.getters.getCurrentRecordSigMap?.[openScenarios.value] || ''
    }
    // 发射接口
    PoiCmd(reqData).then(res => {
        if (res.code === 200) {
            message.success('发射成功！')
        }
    })
}

//当选择动作时，输入AgentId后查询对应的动作
const clickQueryAxn = () => {
    getActionByAgentId({
        agentId: agentId.value,
        simulationId: openScenarios.value
    }).then(res => {
        if (res.code === 200) {
            selectAxn.value = res.data.action
            axnParttenId.value = 'asfasfa';//先自定义写死的
            if (showSelectedButton.value[showSelectedButton.value.length - 1].value != 'select') {
                showSelectedButton.value.push({
                    nameI18n: '',
                    value: 'select'
                })
            }
        }
    })
}

//获取状态为打开的想定的key
const getInsOpenStatus = (() => {
    let simId = store.getters.getopenScenarios
    if (simId) {
        openScenarios.value = simId
        store.commit('SET_openScenarios', openScenarios.value);
    }
    setSelectBtn()
})

//根据Agent运行样式id查询Agent数据,并把数据传给Gaeactor
const getAgent = (id) => {
    sendAgentToGaeactor({
        agentPatternId: id
    }).then(res => {
        if (res.code == 200) {
            getAgentDataByloadToGaeactor(id)
        }
    })
}

let lastSuccessMessageTime = 0;
//传递任务路径id，调用webSocket把实体动起来
const getAgentDataByloadToGaeactor = (id) => {
    getAgentPatternByIdSendToGaeaActor({
        id
    }).then(res => {
        if (res.code == 200 && res.data != null) {
            const currentTime = new Date().getTime();
            if (currentTime - lastSuccessMessageTime > 1000) { // 1秒内只提示一次
                message.success("连接成功");
                lastSuccessMessageTime = currentTime;
                emit('initSocket', window.Gaea);
            }
        } else {
            message.error('请先启动客户端！')
        }
    })
}

//根据modelUrlSilm查询模型路径
const getModelUrlFormodelUrlSlim = (model) => {
    let modelSlim = modelUrlList.value.filter(item => {
        return item.sig === model;
    });
    return modelSlim[0].modelUrl
}

let start
//获取运行样式详情后初始化任务路径
const initWayLine =async (data, modelId) => {
    let pointList = []
    for (let index = 0; index < data.waypoints[0].wps.length; index++) {
        const element = data.waypoints[0].wps[index];
        let pointWay = wayPointViewer.value.entities.add({
            name: 'agentKeyModel',
            position: Cesium.Cartesian3.fromDegrees(element.wpsCore[0], element.wpsCore[1], element.wpsCore[2]),
            point: {
                pixelSize: 8,
                color: Cesium.Color.BLUE,
            }
        })
        pointList.push(pointWay);
    }
    wayPointViewer.value.entities.add({
        name: 'agentKeyModel',
        polyline: {
            positions: new Cesium.CallbackProperty(() => {
                return pointList.map(point => point.position.getValue(Cesium.JulianDate.now()));
            }, false),
            width: 2,
            material: Cesium.Color.WHITE,
            clampToGround: false,
        }
    });
    //设置具体时间
    start = new Cesium.JulianDate.fromDate(new Date());
    // 添加八小时，得到东八区的北京时间
    start = Cesium.JulianDate.addHours(start, 8, new Cesium.JulianDate());
    // 设置一个结束时间，意思是360秒之后时间结束
    stop = Cesium.JulianDate.addSeconds(start, 360, new Cesium.JulianDate());
    // 给cesium时间轴设置开始的时间
    wayPointViewer.value.clock.startTime = start.clone();
    // 设置cesium时间轴设置结束的时间
    wayPointViewer.value.clock.stopTime = stop.clone();
    // 设置cesium时间轴设置当前的时间
    wayPointViewer.value.clock.currentTime = start.clone();
    // 时间结束了，再继续重复来一遍
    wayPointViewer.value.clock.clockRange = Cesium.ClockRange.LOOP_STOP;
    //时间变化来控制速度 ,时间速率，数字越大时间过的越快
    wayPointViewer.value.clock.multiplier = 4;
    //给时间线设置边界
    // wayPointViewer.value.timeline.zoomTo(start, stop);
    let modelEntity
    let position = Cesium.Cartesian3.fromDegrees(data.waypoints[0].wps[0].wpsCore[0], data.waypoints[0].wps[0].wpsCore[1], data.waypoints[0].wps[0].wpsCore[2])
    let positionFly = Cesium.Cartesian3.fromDegrees((data.waypoints[0].wps[0].wpsCore[0] + 0.03), (data.waypoints[0].wps[0].wpsCore[1]), (data.waypoints[0].wps[0].wpsCore[2] + 5000))
    //把模型添加到第一个点
    let modelUrl = getModelUrlFormodelUrlSlim(data.modelUrlSlim)
    //循环primitiveModel中的实体并删除getPrimitiveModel
    let getModel = store.getters.getPrimitiveModel
    let modelData = getModel.get(modelId)
    wayPointViewer.value.scene.primitives.remove(modelData);
    store.commit('REMOVE_PrimitiveModel', modelId)
    //设置模型的方向
    let hpr = new Cesium.HeadingPitchRoll(0, Cesium.Math.toRadians(90), 0); // 旋转90度
    let orientation = Cesium.Transforms.headingPitchRollToFixedFrame(position, hpr);
    modelEntity = wayPointViewer.value.scene.primitives.add(
        await Cesium.Model.fromGltfAsync({
            url: modelUrl,
            id: modelId,
            name: 'agentKeyModel',
            modelMatrix: orientation,
            minimumPixelSize: 12,
            maximumScale: 20000,
        })
    );
    store.commit('SET_PrimitiveModel', { key: element.agentId, value: modelEntity })
    // // 设置相机的新位置，将相机飞到模型的新位置
    wayPointViewer.value.camera.flyTo({
        destination: positionFly,
        orientation: {
            // 设置相机的方向（航向）
            heading: Cesium.Math.toRadians(-90),
            // 设置相机的仰角
            pitch: Cesium.Math.toRadians(-60),
            // 设置相机的旋转角度
            roll: 0
        }
    });
}

//点击执行时获取Agent的详情
const clickRunGetAgent = (item, data) => {
    getAgentById({
        id: item.agentKey[0]
    }).then(res => {
        if (res.code == 200) {
            // 应该需要打开想定时就加载想定中存在的运行样式的实例及路径
            // initWayLine(res.data,data.patternAgents[0].agentId)
            getAgent(item.patternKey)
        }
    })
}
//点击执行时首先要改变运行样式中的时间
const editRunStyleTimeLine = (item, data) => {
    let nowDate = new Date().getTime()
    //endDate为date时间戳加100秒
    let endDate = nowDate + 100 * 1000; // 100秒需要转换为毫秒
    nowDate = (nowDate + 20 * 1000) + ''
    endDate = endDate + ''
    // if(data.inputSimInfo == null){
    //     data.inputSimInfo = [{
    //         timeEvents:[]
    //     }]
    // }
    // if(data.inputSimInfo[0].timeEvents.length > 0){
    //     data.inputSimInfo[0].timeEvents[0].timeEventStart = nowDate
    //     data.inputSimInfo[0].timeEvents[0].timeEventEnd = endDate
    // }
    // 运行样式中的时间线不确定暂时去掉时间线参数
    // updateAgentPattern(data).then(res => {
    //     if(res.code == 200){
    clickRunGetAgent(item, data)
    //     }
    // })
}

//获取agent详情并且添加运行样式，也创建路径
const getRunStyle = async (item) => {
    getAgentPatternById({
        id: item.patternKey
    }).then(res => {
        if (res.code == 200) {
            let runData = res.data
            editRunStyleTimeLine(item, runData)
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

//当添加实例时调用获取agentData生成航路和添加运行样式
const clickAddExample = async (agent) => {
    fetchAgentById(agent)
        .then(data => {
            if (data.agentType == "Instagent") {
                getAgentIdByParentId(agent).then(async resp => {
                    let position
                    if (data.waypoints) {
                        if (data.waypoints.length > 0) {
                            position = Cesium.Cartesian3.fromDegrees(data.waypoints[0].wps[0].wpsCore[0], data.waypoints[0].wps[0].wpsCore[1], data.waypoints[0].wps[0].wpsCore[2])
                        } else {
                            position = Cesium.Cartesian3.fromDegrees(0, 0, 0)
                        }
                    }
                    if (resp.length > 0) {
                        for (const iterator of resp) {
                            let modelUrl = getModelUrlFormodelUrlSlim(iterator.modelUrlSlim)
                            let getModel = store.getters.getPrimitiveModel
                            let modelData = getModel.get(iterator.agentId)
                            wayPointViewer.value.scene.primitives.remove(modelData);
                            store.commit('REMOVE_PrimitiveModel', iterator.agentId)
                            let hpr = new Cesium.HeadingPitchRoll(40, Cesium.Math.toRadians(90), 0); // 旋转90度
                            let orientation = Cesium.Transforms.headingPitchRollToFixedFrame(position, hpr);
                            const model = wayPointViewer.value.scene.primitives.add(
                                await Cesium.Model.fromGltfAsync({
                                    url: modelUrl,
                                    id: iterator.agentId,
                                    name: 'agentKeyModel',
                                    modelMatrix: orientation,
                                    minimumPixelSize: 12,
                                    maximumScale: 20000,
                                })
                            );
                            store.commit('SET_PrimitiveModel', { key: iterator.agentId, value: model })
                        }
                    }
                })
            } else {
                //geojson不标准所以循环加载后续可以直接使用cesium加载geojson的方法
                let flyToPOs = Cesium.Cartesian3.fromDegrees(data.pois[0].poiGeoJSON.features[0].geometry.coordinates[0][0][0], data.pois[0].poiGeoJSON.features[0].geometry.coordinates[0][0][1], 10000)
                for (const iterator of data.pois) {
                    let pointList = iterator.poiGeoJSON.features[0].geometry.coordinates[0]
                    for (const itme of pointList) {
                        let pos = Cesium.Cartesian3.fromDegrees(itme[0], itme[1]);
                        let pointEntity = wayPointViewer.value.entities.add({
                            position: pos,
                            name: 'agentKeyModel',
                            point: {
                                pixelSize: 8,
                                color: Cesium.Color.YELLOW,
                            }
                        })
                    }
                }
                wayPointViewer.value.camera.flyTo({
                    destination: flyToPOs,
                    orientation: {
                        heading: Cesium.Math.toRadians(0.0), // 方向
                        pitch: Cesium.Math.toRadians(-90.0), // 俯仰角
                        roll: 0.0 // 旋转角
                    },
                    duration: 1 // 飞行持续时间，单位为秒
                });
            }
            addExampleRequest(data, agent)
            return
        }).catch(error => {
            message.error('查询失败');
            console.error(error);
        });
}

//新建实例的添加运行样式的接口
const addExampleRequest = (data, agent) => {
    let date = new Date().getTime()
    //endDate为date时间戳加100秒
    date = date + 10 * 1000;
    let endDate = date + 100 * 1000; // 100秒需要转换为毫秒
    date = date + ''
    endDate = endDate + ''
    if (data.agentType == "Instagent") {
        initWayLine(data, agent)
        setAgentId({
            "agentId": agent,
            // "inputSimInfo": [{
            //     "timeEventAgentId": agent,
            //     "timeEventAgentInfo": {},
            //     "timeEvents": [{
            //         "axnsTimeOut": [{
            //             "axnCondGate": [],
            //             "axnDefaultParams": {},
            //             "axnDefaultParamsExt": [],
            //             "axnKeyword": "",
            //             "axnQueryDialog": true,
            //             "axnTimingOffset": 0
            //         }],
            //         "timeEventEnd": endDate,
            //         "timeEventStart": date
            //     }]
            // }]
        }).then(response => {
            if (response.code == 200) {
                getInsRunStyleList(response.data, agent)
                getAgent(response.data)
            }
        })
    } else {
        saveAgentPatternSence(data.agentId, data.agentKey).then(resData => {
            getInsRunStyleList(resData, agent)
            getAgent(resData)
        })
    }
}

//根据agentId获取到agentData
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

//添加实例时向打开的想定中添加运行样式,向想定中添加实例时首先要获取到现在的想定下的实例数组(想定详情)
const getInsRunStyleList = (id, agent,type) => {
    getSimulationById({
        key: openScenarios.value
    }).then(res => {
        if (res.code == 200) {
            let data = res.data
            // 判断是否为编队
            if(type == 'formation') {
                //循环id数组调用接口
                const promises = [];
                for (const iterator of id) {
                const promise = getAgentPatternById({ id: iterator }).then(resA => {
                    if (resA.code == 200) {
                    if (data.runningPatterns) {
                        data.runningPatterns.push({
                        "patternAgentUpdates": [],
                        "patternSigRef": iterator
                        });
                    } else {
                        data.runningPatterns = [];
                        data.runningPatterns.push({
                        "patternAgentUpdates": [],
                        "patternSigRef": iterator
                        });
                    }
                    for (const item of resA.data.patternAgents) {
                        for (const i of data.runningPatterns) {
                        // 判断只向当前新增运行样式中添加实例Id
                        if (i.patternSigRef == resA.data.patternSig) {
                            i.patternAgentUpdates.push({
                            "patternAgentAzimuth": 0,
                            "patternAgentInstId": item.agentId,
                            "patternAgentInstWaypoints": []
                            });
                            break;
                        }
                        }
                    }
                    }
                });
                promises.push(promise);
                }
                Promise.all(promises).then(() => {
                    saveSys(data, 2, 'edit', 'formation');
                });
            }else{
                getAgentPatternById({
                    id
                }).then(resA => {
                    if (resA.code == 200) {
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
                                if (i.patternSigRef == resA.data.patternSig) {
                                    i.patternAgentUpdates.push({
                                        "patternAgentAzimuth": 0,
                                        "patternAgentInstId": item.agentId,
                                        "patternAgentInstWaypoints": []
                                    })
                                    break
                                }
                            }
                        }
                        saveSys(data, 2, 'edit')
                    }
                })
            }
        }
    })
}

//点击获取下级指令
const getChildrenList = async (item) => {
    instructList.value = []
    if (item.value == 1 || item.value == 6) {
        instructList.value = [{
            nameI18n: '想定',
            value: '1-1',
        }]
        return
    }
    // 选择打开
    if ((openScenarios.value == '' && item.value != 4)) {
        if(sessionStorage.getItem('isPassStation')  === 'false' ? false : true) {
            instructList.value = [{
                nameI18n: '想定',
                value: '1-2-1',
                nameKeyword: 'selectSys',
            }]
        }else{
            instructList.value = [{
                nameI18n: '想定',
                value: '1-1',
                nameKeyword: 'selectSys',
            }]
        }
        
    }
    // 选择新建
    if (item.isRoot && item.value == 2) {
        instructList.value.push({
            nameI18n: '实例',
            value: '1-2',
        },
        // {
        //     nameI18n:'实体',
        //     value: '1-4',
        // }
        )
        return
    }
    // 选择执行
    if (item.value == 4) {
        if (window.mine) {
            instructList.value.push({
                nameI18n: '评估',
                value: '1-3',
            }, {
                nameI18n: '想定',
                value: '1-1',
            }, {
                nameI18n: '实例',
                value: '1-5',
            }, {
                nameI18n: '实例动作',
                value: '1-6',
            },
                // {
                //     nameI18n:'DoE配置',
                //     value: '1-7',
                // }
            )
        } else {
            instructList.value.push({
                nameI18n: '评估',
                value: '1-3',
            }, {
                nameI18n: '想定',
                value: '1-1',
            }, {
                nameI18n: '实例',
                value: '1-5',
            }, {
                nameI18n: '实例动作',
                value: '1-6',
            },
            {
                nameI18n: 'DoE配置',
                value: '1-7',
            })
        }

    }
    // 选择导入
    if (item.value == 5) {
        if (window.mine) {
            instructList.value = [
                {
                    nameI18n: '实例',
                    value: '5-2',
                    nameKeyword: 'inst',
                }
            ]
        } else {
            instructList.value = [
                {
                    nameI18n: '想定',
                    value: '5-1',
                },
                {
                    nameI18n: '实例',
                    value: '5-2',
                    nameKeyword: 'inst',
                },
                {
                    nameI18n: '编队',
                    value: '5-3',
                    nameKeyword: 'formation',
                }
            ]
        }
    }
    // 选择导出
    if(item.value == 7) {
        instructList.value = [
            {
                nameI18n: '想定',
                value: '7-1',
            }
        ]
    }
    // 选择删除
    if(item.value == 8) {
        instructList.value = [
            {
                nameI18n: '想定',
                value: '8-1',
            }
        ]
    }
}

const setSelectBtn = () => {
    instructList.value = []
    if (openScenarios.value == '') {
        instructList.value = [{
            nameI18n: '打开',
            value: 1,
            isRoot: true,
        }, {
            nameI18n: '新建',
            value: 2,
            isRoot: true,
        },
        {
            nameI18n: '删除',
            value: 6,
            nameKeyword: 'del',
            isRoot: true,
        },{
            nameI18n: '导入',
            nameKeyword: 'export',
            value: 5,
            isRoot: true,
        },
        {
            nameI18n: '导出',
            nameKeyword: 'import',
            value: 7,
            isRoot: true,
        }]
    } else {
        instructList.value = [{
            nameI18n: '新建',
            value: 2,
            isRoot: true,
        }, {
            nameI18n: '关闭',
            value: 3,
            nameKeyword: 'close',
            isRoot: true,
        }, {
            nameI18n: '执行',
            nameKeyword: 'execute',
            value: 4,
            isRoot: true,
        },{
            nameI18n: '导入',
            nameKeyword: 'export',
            value: 5,
            isRoot: true,
        },
        {
            nameI18n: '导出',
            nameKeyword: 'import',
            value: 7,
            isRoot: true,
        },
        {
            nameI18n: '删除',
            value: 6,
            nameKeyword: 'del',
            isRoot: true,
        }]
    }
    // // 根据条件添加不同的指令
    // if (!window.isPassStation) {
    //     instructList.value.push({
    //         nameI18n: '导入',
    //         nameKeyword: 'export',
    //         value: 8,
    //         isRoot: true,
    //     });
    // } else {
    //     instructList.value.push({
    //         nameI18n: '导入',
    //         nameKeyword: 'export',
    //         value: 5,
    //         isRoot: true,
    //     });
    // }

}

//点击打开/关闭想定,改变对应想定的状态并存储想定的id
const changeSysOfSysStatus = (data, status, close, newData) => {
    updateState({
        key: data,
        simulationOpStatus: status,
    }).then(res => {
        if (res.code == 200) {
            if (close) {
                changeSysOfSysStatus(newData, 1)
            }
            if (status == 1) {
                openScenarios.value = data
                store.commit('SET_openScenarios', openScenarios.value);
                message.success('打开成功')
                emit('delSys', 1, data)
            } else {
                openScenarios.value = ''
                store.commit('SET_openScenarios', openScenarios.value);
                message.success('关闭成功')
                emit('delSys', 0)
            }
            setSelectBtn()
            selectedKeysRef.value = []
            emit('update:selectedKeys', selectedKeysRef.value);
            setTimeout(() => {
                selectedKeysRef.value = ['1']
                emit('update:selectedKeys', selectedKeysRef.value);
            }, 0);
        } else {
            message.error(res.message)
        }
    })
}

//点击运行想定
const runSimulationById = (id) => {
    runSimulation({
        key: id
    }).then(res => {
        if (res.code == 200) {
            for (const iterator of res.data) {
                getRunStyle(iterator)
            }
        } else {
            message.error('运行失败')
        }
    }).catch(err => {
        message.error('输入id错误！')
    })
}

//点击保存想定
const saveSys = (data, type, isEdit,isFormation) => {
    if (type == 2) {
        if(isFormation == 'formation') {
            if(data.formations) {
                //判断data.formations中是否有相同的agentId
                let isHave = data.formations.some(item => {
                    return item.formationSig == agentId.value
                })
                if(isHave) {
                    message.error('想定中已存在该编队！')
                    return
                }else{
                    data.formations.push({formationSig: agentId.value})
                }
            }
        }
        updateSysOfSysStep(data).then(res => {
            if (res.code == 200) {
                loading.value = false
                // selectedKeysRef.value = []
                // emit('update:selectedKeys', selectedKeysRef.value);
                emit('delSys', 3, openScenarios.value)
                message.success('执行成功！')
                // setTimeout(() => {
                //     selectedKeysRef.value = ['2']
                //     emit('update:selectedKeys', selectedKeysRef.value);
                // }, 0);
            } else {
                message.error('修改失败！')
            }
        })
    } else {
        saveSysOfSysStep(data).then(res => {
            if (res.code == 200) {
                selectedKeysRef.value = []
                emit('update:selectedKeys', selectedKeysRef.value);
                message.success('想定新建成功！')
                setTimeout(() => {
                    selectedKeysRef.value = ['1']
                    emit('update:selectedKeys', selectedKeysRef.value);
                }, 0);
            } else {
                message.error(res.messgae)
            }
        })
    }

}

//加载场景实体的函数
const initLoadSence = (data) => {
    //geojson不标准所以循环加载后续可以直接使用cesium加载geojson的方法
    let flyToPOs = Cesium.Cartesian3.fromDegrees(data.pois[0].poiGeoJSON.features[0].geometry.coordinates[0][0][0], data.pois[0].poiGeoJSON.features[0].geometry.coordinates[0][0][1], 10000)
    for (const iterator of data.pois) {
        let pointList = iterator.poiGeoJSON.features[0].geometry.coordinates[0]

        let polygonEntity = wayPointViewer.value.entities.add({ // 重新添加多边形
            name: 'agentKeyModel',
            polygon: {
                hierarchy: Cesium.Cartesian3.fromDegreesArray(pointList.flat()),
                material: Cesium.Color.RED.withAlpha(0.5)
            }
        });

        for (const itme of pointList) {
            let pos = Cesium.Cartesian3.fromDegrees(itme[0], itme[1]);
            let pointEntity = wayPointViewer.value.entities.add({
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
    wayPointViewer.value.camera.flyTo({
        destination: flyToPOs,
        orientation: {
            heading: Cesium.Math.toRadians(0.0), // 方向
            pitch: Cesium.Math.toRadians(-90.0), // 俯仰角
            roll: 0.0 // 旋转角
        },
        duration: 1 // 飞行持续时间，单位为秒
    });
}

//新的执行想定函数，调用新的接口
const runSimulationUseSerId = () => {
    message.success('正在启动，请稍后！')
    startSimulation({
        simulationId: agentId.value,
        startType: 'simulation'
    }).then(res => {
        if (res.code == 200) {
            message.success('启动成功！')
            store.commit('SET_startSimlitionStatus', 'doe001');
        } else {
            message.error(res.message || '启动仿真失败')
        }
    }).catch(error => {
        const errorMessage = error?.response?.data?.message || error?.message || '启动仿真失败'
        message.error(errorMessage)
    })
}

//点击发送指令
const agentIdAdd = async () => {
    if (showSelectedButton.value[1].value == '1-3') {
        window.location.href = `http://${Gaea}:8501/`;
        return
    }
    //判断agentId.value输入的值是否为空
    if (((agentId.value == '' && showSelectedButton.value[0].value != 5) && FlightScheduleId.value == '') && agentSimulationSigs.value.length == 0) {
        message.error('请输入内容！')
        return
    }

    //选择打开想定
    if (showSelectedButton.value[0].value == 1) {
        changeSysOfSysStatus(agentId.value, 1)
        removeSelected()
        emit('openSimlationSig',agentId.value)
        return
    } else if (showSelectedButton.value[0].value == 2) {
        //选择添加的是想定
        if (showSelectedButton.value[1].value == '1-1') {
            let data = {
                "i18nLabels": {
                    "transtgt": "",
                    "uuid": ""
                },
                "simulationOpStatus": 0,
                "runningPatterns": [],
                "simulationName": agentId.value,
                "simulationNameI18n": "",
                "simulationNote": "",
                "simulationNoteI18n": ""
            }
            saveSys(data, 1)
            removeSelected()
        }else if(showSelectedButton.value[1].value == '1-2-1') {
            let data = {
                simulationImport: {
                    importerConfig: {
                        importerName: ImportValue.value,  //航班时刻表 / AFSim
                    },
                    supportData: filghtObject.value  //url
                },
                simulationName: filghtName.value  //想定名称
            }

            saveSys(data,1)  //新建想定
            removeSelected()
        }else if(showSelectedButton.value[1].value == '1-2') {
            //选择添加的是实例
            // if (!openScenarios.value) {
            //     message.error('请先打开想定')
            // } else {
            saveInst({
                agentKey: agentId.value
            }).then(res => {
                if (res.code == 200) {
                    selectedKeysRef.value = []
                    emit('update:selectedKeys', selectedKeysRef.value);
                    message.success('实例新建成功！')
                    setTimeout(() => {
                        selectedKeysRef.value = ['2']
                        // emit('update:selectedKeys', selectedKeysRef.value);
                    }, 0);
                } else {
                    message.error('添加失败')
                }
            })
            // }
        } else if (showSelectedButton.value[1].value == '1-4') {
            //选择添加的是实体
            if (!openScenarios.value) {
                message.error('请先打开想定')
            } else {
                //判断agentId.value的值是否包含AGENTKEY，如果存在就调用saveInst接口
                saveInst({
                    agentKey: agentId.value
                }).then(res => {
                    if (res.code == 200) {
                        selectedKeysRef.value = []
                        emit('update:selectedKeys', selectedKeysRef.value);
                        message.success('实例新建成功！')
                        setTimeout(() => {
                            selectedKeysRef.value = ['2']
                            emit('update:selectedKeys', selectedKeysRef.value);
                        }, 0);
                    } else {
                        message.error('添加失败')
                    }
                })
            }
        } 
        //新建FKFD想定
        //新建939想定
    } else if (showSelectedButton.value[0].value == 4) {
        //选择执行想定
        if (showSelectedButton.value[1].value == '1-1') {
            runSimulationUseSerId()
            // \原执行想定
            // runSimulationById(agentId.value)
            // removeSelected()
        } else if (showSelectedButton.value[1].value == '1-5') {
            //选择添加的是实例
            if (!openScenarios.value) {
                message.error('请先打开想定')
            } else {
                clickAddExample(agentId.value)
            }
        } else if (showSelectedButton.value[1].value == '1-6') {
            //选择添加的是实例动作
            if (!openScenarios.value) {
                message.error('请先打开想定')
            } else {
                sendInstruct()
            }
        }
    } else if (showSelectedButton.value[0].value == 5) {
        if (showSelectedButton.value[1].value == '5-2') {
            //选择导入实例
            if (!openScenarios.value) {
                message.error('请先打开想定')
            } else {
                loading.value = true
                let date = new Date().getTime()
                //endDate为date时间戳加100秒
                date = date + 10 * 1000;
                let endDate = date + 100 * 1000; // 100秒需要转换为毫秒
                date = date + ''
                endDate = endDate + ''
                if (selectAgentType.value == 'Instagent') {
                    setAgentIdWithWps({
                        agentId: agentId.value,
                        wps: wayPoiintData.value.wps,
                        // "inputSimInfo": [{
                        //     "timeEventAgentId": agent,
                        //     "timeEvents": [{
                        //         "timeEventStart":  date,
                        //         "timeEventEnd": endDate,
                        //     }]
                        // }]
                    }).then(response => {
                        if (response.code == 200) {
                            // message.success('添加成功')
                            // 添加实例时向打开的想定中添加运行样式
                            getInsRunStyleList(response.data, agentId.value)
                            wayPoiintData.value.wps = []
                            checkAgentKey.value = '';
                            ellipseEntity = null
                            lineEntity = null
                            instructList.value.length = 0
                            // 清空数组
                            wayPointsEntityId.value = [];
                            wayLineEntityID.value = ''
                        } else {
                            message.error('添加失败')
                        }
                    })
                } else {
                    saveAgentPatternSence(agentId.value, checkAgentKey.value).then(async resData => {
                        const res = await getAgentByAgentId({ agentId: agentId.value });
                        initLoadSence(res.data)
                        getInsRunStyleList(resData, agentId.value)
                        // getAgent(resData)
                    })
                }
            }
        } else if (showSelectedButton.value[1].value == '5-1') {
            // let data = {
            //     simulationImport: {
            //         importerConfig: {
            //             importerName: ImportValue.value,
            //         },
            //         supportData: filghtObject.value
            //     },
            //     simulationName: filghtName.value
            // }
            // //新建想定
            // let res = await saveSysOfSysStep(data)
            // if (res.code == 200) {
            //     message.success('想定新建成功!')
            //     setTimeout(() => {
            //         selectedKeysRef.value = ['1']
            //         emit('update:selectedKeys', selectedKeysRef.value);
            //     }, 0);
            //     //打开想定
            //     if (openScenarios.value) {
            //         changeSysOfSysStatus(openScenarios.value, 0, 'close', res.data.simulationSig)
            //     } else {
            //         changeSysOfSysStatus(res.data.simulationSig, 1)
            //     }
            //     filghtObject.value = []
            //     removeSelected()
            // }
            // //Gaea传递url
            // let sysJs = await loadInit()
            // //保存航班数据
            // flightData.value.simulationKey = res.data.simulationSig
            // let resflight = await saveFlight(flightData.value)
            // if (resflight.code == 200) {
            //     flightData.value = {
            //         flights: [],
            //     }
            // }
            let params = new FormData();
            params.append("file", scenairoFile.value);
            let res = await inputSimulation(params)
            if(res.code == 200) {
                message.success('导入成功!')
                removeSelected()
            }
        }else if (showSelectedButton.value[1].value == '5-3') {
            //选择导入实例
            if (!openScenarios.value) {
                message.error('请先打开想定')
            } else {
                let date = new Date().getTime()
                //endDate为date时间戳加100秒
                date = date + 10 * 1000;
                let endDate = date + 100 * 1000; // 100秒需要转换为毫秒
                date = date + ''
                endDate = endDate + ''
                inputFormationWithWps({
                    formationSig: agentId.value,
                    wps: wayPoiintData.value.wps,
                    // "inputSimInfo": [{
                    //     "timeEventAgentId": agent,
                    //     "timeEvents": [{
                    //         "timeEventStart":  date,
                    //         "timeEventEnd": endDate,
                    //     }]
                    // }]
                }).then(response => {
                    if (response.code == 200) {
                        // 添加编队时向打开的想定中添加运行样式
                        getInsRunStyleList(response.data, agentId.value,'formation')
                        wayPoiintData.value.wps = []
                        checkAgentKey.value = '';
                        ellipseEntity = null
                        lineEntity = null
                        instructList.value.length = 0
                        // 清空数组
                        wayPointsEntityId.value = [];
                        wayLineEntityID.value = ''
                    } else {
                        message.error('添加失败')
                    }
                })
            }
        }
    } else if (showSelectedButton.value[0].value == 6) {
        deleteSimulation(agentId.value).then(res => {
            if (res.code === 200) {
                message.success('删除成功')
                emit('delLoadSim')
                removeSelected()
            } else {
                message.error('正在运行该想定，不可删除')
            }
        })
    }else if(showSelectedButton.value[0].value == 7) {
        message.success('正在下载请稍后！')
        try{
            const xhr = new XMLHttpRequest();
            let requestType = ref('')
            if(window.requestType === 'unified') {
                requestType.value = 'lavic-core'
            }else {
                requestType.value = 'lavic_agent'
            }
            // const queryString = state.selectedRowKeys.map(key => `agentKeys=${encodeURIComponent(key)}`).join('&');
            const url = `${window.BaseUrl}/${requestType.value}/exportSimulation`;
            const data = JSON.stringify({
                exportType: simulationSigType.value,
                simulationSigs: agentSimulationSigs.value
            });
            xhr.open('post', url);
            xhr.setRequestHeader('Content-Type', 'application/json'); 
            // 添加Authorization请求头
            const token = sessionStorage.getItem('token');
            xhr.setRequestHeader('Authorization', 'admin-Token=' + token);
            xhr.responseType = 'blob'; // 必须设置为blob才能获取文件内容

            xhr.onload = () => {
            if(xhr.status === 200) {
                const blob = xhr.response;
                let filename = 'agentData.zip'; // 默认文件名
                const contentDisposition = xhr.getResponseHeader('Content-Disposition');
                const matches = /filename[^;=\n]*=((['"]).*?\2|[^;\n]*)/.exec(contentDisposition);
                if (matches != null && matches[1]) {
                    filename = matches[1].replace(/['"]/g, ''); // 去除引号
                }
                const a = document.createElement('a');
                const url = window.URL.createObjectURL(blob);
                a.href = url;
                a.download = filename; // 你可以根据需要更改文件名
                a.click();
                window.URL.revokeObjectURL(url);
            } else {
                message.error('下载失败！请重试！');
            }
            } 
            xhr.send(data);

        }catch(err) {
            console.log(err)
        }finally{
        }
    }
}

const agentSimulationSigs= ref([])
const simulationSigsOptions = ref([])
const simulationSigFocus = () =>{
    simulationSigsOptions.value = sostepList.value.map(item=>({
        value: item.simulationSig,
        label: item.simulationName
    }))

}
const simulationSigType = ref('json')
const TypeVis = ref(false)
const updataType = () =>{
    if(agentSimulationSigs.value.length > 0) {
        TypeVis.value = true
    }else{
        message.warning('请选择想定！')
    }
}

let formactionList = ref([]);//编队列表
//获取到全部的编队树数据
const getFormationsTree = () => {
    getAllFormation().then(res => {
        if(res.code == 200) {
            formactionList.value = res.data.formations;
        }else{
            message.error(res.message);
        }
    })
}

let isAddAgentId = ref(1)
//点击添加选择框
const addInput = (items, index) => {
    getSysOfList()
    if (items.value == '1-5') {
        isAddAgentId.value = 1
        getAgentIdList()
    }
    if (items.value == '5-2') {
        isSubmitExample.value = true
        isAddAgentId.value = 7
        getAgentIdList()
    }
    if (items.value == '5-3') {
        isSubmitExample.value = true
        isAddAgentId.value = 11
        // 获取编队列表
        // getFormationsTree()
    }
    if (items.value == '1-2') {
        isAddAgentId.value = 2
    }
    if (items.value == '1-1' || items.value == '7-1') {
        if (items.nameKeyword == "selectSys") {
            isAddAgentId.value = 3
        } else {
            isAddAgentId.value = 4
        }
    }
    if (items.value == '1-3') {
        message('请点击发送！')
        return
    }
    if(items.value == '1-2-1') {
        isAddAgentId.value = 5
        ImportValue.value ='',
        FlightScheduleId.value = []  //数据清空
    }
    if (items.value == '5-1') {
        isAddAgentId.value = 10
        ImportValue.value = '',
        fileList.value = []
        fileListScenairo.value = []  //导入想定
    }
    if (items.value == '7-1') {
        isAddAgentId.value = 8
        TypeVis.value = false
        agentSimulationSigs.value =[]
    }
    if(items.value == '8-1') {
        isAddAgentId.value = 9
        // showSelectedButton.value = [{
        //     isRoot: true,
        //     nameI18n: "导入想定",
        //     nameKeyword:"export",
        //     value: 8
        // }]
    }
    //判断点击的index等于1时，并且判断没有输入框时允许添加
    if (!showSelectedButton.value.some(item => item.nameI18n === '')) {
        if (items.value == '1-6') {
            // showSelectedButton.value.push({
            //     nameI18n:'Axn',
            //     value: 'input'
            // })
            showSelectedButton.value.push({
                nameI18n: 'selectAgent',
                value: 'input'
            })
        } else if (items.value == '1-7') {
            showSelectedButton.value.push({
                nameI18n: 'selectDoE',
                value: 'input'
            })
        }
        else {
            showSelectedButton.value.push({
                nameI18n: '',
                value: 'input'
            })
        }
        setTimeout(() => {
            isShowCard.value = false
        }, 0)
    }

}

//删除已选中的指令
const removeSelected = () => {
    showSelectedButton.value.length = 0
    isSubmitExample.value = false
    isShowSvg.value = true
    isShowCard.value = false
    wayPoiintData.value = {
        wps: []
    }
    checkAgentKey.value = '';
    if (ellipseEntity) {
        wayPointViewer.value.entities.remove(ellipseEntity);
    }
    ellipseEntity = null
    if (lineEntity) {
        wayPointViewer.value.entities.remove(lineEntity);
    }
    lineEntity = null
    instructList.value.length = 0
    // 遍历数组中的所有实体 ID 并删除它们
    wayPointsEntityId.value.forEach(id => {
        wayPointViewer.value.entities.removeById(id);
    });
    // 清空数组
    wayPointsEntityId.value = [];
    wayPointViewer.value.entities.removeById(wayLineEntityID.value);
    wayLineEntityID.value = ''
    agentId.value = ''
    setSelectBtn()
    //导入想定制空
    ImportValue.value = ''
}

//输入框选择事件
const checkAndNext = async (item, index) => {
    if (item.value == 1 && openScenarios.value) {
        message.error('已存在打开的想定！请先关闭想定！')
        isShowCard.value = false
        return
    }
    if (item.value == 3) {
        if (sessionStorage.getItem('isEmits') == 1) {
            Modal.confirm({
                title: () => '  请先重置想定!',
                onOk () {
                    removeSelected()
                    return
                },
                onCancel () { },
            });
        } else {
            Modal.confirm({
                title: () => '  确认要关闭当前想定吗?',
                okText: '确定',      // 设置“确定”按钮的文本
                cancelText: '取消',
                onOk () {
                    changeSysOfSysStatus(openScenarios.value, 0)
                    removeSelected()
                    store.commit('SET_updateSimlition', "0");
                    return
                },
                onCancel () { },
            });
        }

    } else {
        await getChildrenList(item)
        showSelectedButton.value.push(item)
        if (showSelectedButton.value.length == 2) {
            isShowCard.value = false
        }
        isShowSvg.value = false
    }
}

const FlightScheduleId = ref('')  //计划表id
const FlightOptions = ref([])  //下拉框集合
let filghtName = ref('')  //想定名称
const filghtObject = ref([]) //urld
const airportName = ref('')  //机场

// let data = {
//     simulationImport: {
//         importerConfig: {
//             importerName: ImportValue.value,  //航班时刻表 / AFSim
//         },
//         supportData: filghtObject.value  //url
//     },
//     simulationName: filghtName.value  //想定名称
// }


const FlightFocus = async () =>{
    let res = await getFlightScheduleList({
        pageNum: 1,
        pageSize: 9999
    })
    if(res.code == 200) {
        FlightOptions.value = res.data.content.map(item=>({
            value: item.flightScheduleId,
            label: item.flightScheduleName,
        }))
        console.log(FlightOptions.value,'FlightOptions.value')
    }
}

const FlightChange =  async (data) =>{
    let res = await getFlightScheduleById({id: data})
    if(res.code == 200) {
        filghtObject.value = [res.data.urlExcel]
        filghtName.value = res.data.flightScheduleId
        airportName.value = res.data.airportName
    }

}

const fileListScenairo = ref([])  //导入想定
const scenairoFile = ref(null)
const beforeUploadFile = (files) =>{
    scenairoFile.value = files
    return false;
}


const DoEOptions = ref([])
const getDoESelect = () => { }
defineExpose({
    runSimulationById,
})

const agentListOption = ref([]) //导入实例
const agetnListFocus = () =>{
    agentListOption.value = agentIdList.value.map(item => {
        const isDisabled = runInsList.value.some(runItem => runItem.key === item.agentId);
        return {
            value: item.agentId,
            label: item.agentName,
            disabled: isDisabled
        };
    });
}

// const toggleCommandBox = () =>{
//     isExpanded.value = !isExpanded.value
// }
</script>

<style lang="scss">
* {
    box-sizing: border-box;
}

.rightBottom {
    position: absolute;
    bottom: 1.25rem;
    right: 2rem;
    user-select: none;
}

.selectDiv {
    width: 45rem;
    // width:100%;
    padding: 5px;
    border: 1px solid rgba(255, 255, 255, 0.6);
    background-color: rgba(0, 0, 0, 0.5);
    border-radius: 8px 0 0 8px;
    color: #fff;
    margin-right: 12px;
}

.selectDiv .ant-input {
    background-color: rgba(0, 0, 0, 0.4);
    color: #fff !important;
}

.selectDiv .ant-input::placeholder {
    color: #ccc;
}

.selectDiv .ant-btn-default {
    background-color: rgba(0, 0, 0, 0.4) !important;
    color: #fff !important;
    border: 1px solid rgba(255, 255, 255, 0.6);
}

.selectDiv .ant-popover .ant-popover-inner {
    background-color: rgba(0, 0, 0, 0.4);
}

// .selectDiv .ant-popconfirm .ant-popconfirm-message {
//     color: #fff !important;
// }

.sendClass {
    display: flex;
    align-items: center;
    justify-content: center !important;
    border: 1px solid rgba(255, 255, 255, 0.5);
    border-left: 0;
    padding: 0 1rem 0 0.7rem;
    border-radius: 0 8px 8px 0;
    background: rgba(0, 0, 0, 0.5);
    margin-left: -3px;
}

// .ant-popconfirm .ant-popconfirm-message-title {
//     color: #fff !important;
// }
// .ant-popconfirm .ant-popconfirm-message {
//     color: #fff !important;
// }


.ant-table-wrapper .ant-table-thead>tr>th:not(:last-child):not(.ant-table-selection-column):not(.ant-table-row-expand-icon-cell):not([colspan])::before,
.ant-table-wrapper .ant-table-thead>tr>td:not(:last-child):not(.ant-table-selection-column):not(.ant-table-row-expand-icon-cell):not([colspan])::before {
    background: none !important;
}

.ant-select .ant-select-clear {
    background: #000 !important;
}

.ant-select .ant-select-selection-placeholder {
    color: #fff !important;
}

.ant-upload-wrapper .ant-upload-list .ant-upload-list-item .ant-upload-list-item-name {
    color: #fff !important;
}

.selectDiv .suff-container:hover {
    background: rgba(241, 241, 241, 0.3)
}

.sendClass .ant-btn-default {
    background-color: rgba(0, 0, 0, 0);
}

.configDrawer .ant-drawer-close {
    color: #fff !important;
}

.rightBottom .commandBox {
  transition: all 0.3s ease;
}
</style>
