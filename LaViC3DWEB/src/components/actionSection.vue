<template>
    <div class="action">
        <div class="left">
            <div class="top">
                <div
                    style="padding: 10px 20px;display: flex;align-items: center;border-bottom-left-radius: 5px;border-left: 0;">
                    <img src="/goBack.svg" style="width: 20px;cursor: pointer;" @click="goBack" alt="" srcset="">
                </div>
                <!-- <div style="width: 100%;border-top: 0;line-height: 40px;padding: 10px 20px;">
                    状态栏
                </div> -->
            </div>
            <!-- <div class="equipment">
                <div v-for="item in agentExample" :key="item.agentId"
                    :style="{ backgroundColor: item.selected ? 'rgba(255,255,255,0.5)' : '' }"
                    @click="changeSelectStatus(item)" class="exampleList">
                    <a-tooltip>
                        <template #title>
                            <div>{{ item.agentName }}</div>
                            <div>{{ item.agentId }}</div>
                        </template>
                        <img :src="item.symbol" style="height: 30px;cursor: pointer;" :alt="item.agentName" srcset="">
                    </a-tooltip>
                </div>
            </div> -->
            <!-- 底部所有动作区域 -->
            <div class="bottom">
                <div v-for="(item, index) in exampleActionList" class="actionClass" :key="index"
                    @click="triggerAction(item, index)"
                    :style="{ backgroundColor: item.isSelected ? 'rgba(0,0,0,1)' : '', marginLeft: '10px', marginRight: '10px', borderRadius: '5px' }">
                    <a-tooltip>
                        <template #title>{{ item.axnNameI18n }}</template>
                        <a-button type="text">
                            <img :src="item.axnIcon" v-if="item.axnIcon" :alt="item.axnNameI18n" style="width: 1.2rem;height: 1.2rem;">
                            <img src="/img/defaultImg.svg" v-else :alt="item.axnNameI18n + '(默认图标)'"
                                style="width: 1.2rem;height: 1.2rem;">
                        </a-button>
                    </a-tooltip>
                </div>
            </div>
        </div>
        <!-- 右侧HUD显示区域 -->
        <div v-if="false" class="action-right">
            <div>
                <img src="/public/img-flight/HUD.png" style="width:20rem" />
            </div>
            <a-collapse v-model:activeKey="activeKey" accordion style="background: rgba(0, 0, 0, 0.3);">
                <a-collapse-panel key="1" header="雷达状态">
                    <div style="font-size: 18px;color:#B4FDFF">
                        <p>工作频率：<span>{{ radarData.frequency }}</span></p>
                        <p>发射功率：<span>{{ radarData.power }}</span></p>
                        <p>接收增益：<span>{{ radarData.gain }}</span></p>
                        <p>最大探测范围：<span>{{ radarData.maxProbe }}</span></p>
                        <p>当前探测范围：<span>{{ radarData.currentProbe }}</span></p>
                        <p>探测模式：<span>{{ radarData.probeModel }}</span></p>
                        <p>目标跟踪数量：<span>{{ radarData.trackNum }}</span></p>
                        <p>目标跟踪经度：<span>{{ radarData.trackAccuracy }}</span></p>
                    </div>
                </a-collapse-panel>
                <a-collapse-panel key="2" header="通信状态">
                    <p style="font-size: 18px;color:#B4FDFF">通信状态</p>
                </a-collapse-panel>
                <a-collapse-panel key="3" header="数据处理状态">
                    <p style="font-size: 18px;color:#B4FDFF">数据处理状态</p>
                </a-collapse-panel>
                <a-collapse-panel key="4" header="电子战状态信息">
                    <p style="font-size: 18px;color:#B4FDFF">电子战状态信息</p>
                </a-collapse-panel>
                <a-collapse-panel key="5" header="导航与定位">
                    <p style="font-size: 18px;color:#B4FDFF">导航与定位</p>
                </a-collapse-panel>
            </a-collapse>
        </div>
        <!-- 选择动作显示动作输入参数弹窗开始 -->
        <div class="actionVardefsDialog" v-if="showActionVardefs">
            <div class="actionVardefsTitle">动作参数设置</div>
            <!-- 动作参数内容 -->
            <div class="actionVardefsContent">
                <a-form :label-col="{ style: { width: '100px', } }">
                    <div v-for="(item, index) in actionVardefsListForm">
                        <a-form-item  :key="index" :label="item.varNameI18n">
                            <div v-if="item.varType == 'Location'">
                                <a-button danger v-if="item.varDefault.length > 0" @click="removePoint(item)"
                                    style="margin-left: 10px;">删除该点</a-button>
                                <a-button v-else @click="checkPointPostiion(item)">选择目标点</a-button>
                            </div>
                            <!-- position为xyz坐标先不处理 -->
                            <!-- <div v-else-if="item.varType == 'Position'">
                                <a-input @change="changeLocation(item)" v-model:value="item.XVal" />
                                <a-input @change="changeLocation(item)" style="margin-top: 10px;" v-model:value="item.YVal" />
                                <a-input @change="changeLocation(item)" style="margin-top: 10px;" v-model:value="item.ZVal" />
                            </div> -->
                            <div v-else-if="item.varType == 'Waypoints'">
                                <a-row :gutter="10">
                                    <a-col :span='12'>
                                        <a-select v-model:value="item.checkWayKey" placeholder="请选择路径"
                                            @focus="getAgentWaypoints(item)" @change="handleChangeWaypoint(item)">
                                            <a-select-option v-for="(itemWay, index) in actionWayList" :key="index"
                                                :value="itemWay.wpsKey">{{ '路径' + (index + 1) }}</a-select-option>
                                        </a-select>
                                    </a-col>
                                    <a-col :span="12">
                                        <a-select v-model:value="checkDrawLines" @change="addWayPoint(item,checkDrawLines)" placeholder="规划路径">
                                            <a-select-option :value="1">绘制路径</a-select-option>
                                            <a-select-option :value="2">绘制闭合路径</a-select-option>
                                        </a-select>
                                        <!-- <a-button title="添加任务路径">
                                            <PlusCircleOutlined />
                                        </a-button> -->
                                    </a-col>
                                </a-row>
                                
                            </div>
                            <a-input-number id="inputNumber" v-else-if="item.varType == 'Number'" placeholder="请输入参数"
                                :controls="false" v-model:value="item.varDefault[0]" style="width: 100%;" />
                            <a-input-number id="inputNumber" v-else-if="item.varType == 'Integer'" placeholder="请输入参数"
                                :precision="0" :controls="false" style="width: 100%;" v-model:value="item.varDefault[0]" />
                            <a-input @change="changeLocation(item)" v-else placeholder="请输入参数"
                                v-model:value="item.varDefault[0]" />
                        </a-form-item>
                        <a-table 
                            v-if="item.wayPointsDataSource?.length > 0" 
                            style="margin-top: 10px;"
                            :columns="wayColumns" 
                            :data-source="item.wayPointsDataSource"  
                            size="small" bordered
                            :pagination="{
                                pageSize: 3,
                                size: 'small',
                                showSizeChanger: false,
                                showQuickJumper: false,
                            }">
                            <template #bodyCell="{ column, record }">
                                <template v-if="['longitude', 'latitude', 'height'].includes(column.dataIndex)">
                                    <a-input-number
                                        v-model:value="record[column.dataIndex]"
                                        @change="(value) => handleWaypointChange(item, record, column.dataIndex, value)"
                                        :precision="6"
                                        :controls="false"
                                        style="width: 100%"
                                    />
                                </template>
                            </template>
                        </a-table>
                </div>
                </a-form>
            </div>
            <div class="actionVardefsFoot">
                <a-button key="submit" type="primary" :loading="handleActionLoading"
                    @click="handlExecuteAction">执行</a-button>
            </div>
        </div>
        <!-- 选择动作显示动作输入参数弹窗结束 -->
        <cesiumEditEntity :wayPointViewer="wayPointViewer" v-if="wayPointViewer" :openScenarios="openScenarios"
            @getDrawWayPointValue="getDrawWayPointValue" ref="editCesium">
        </cesiumEditEntity>
    </div>
</template>

<script setup>
import { ref, onMounted, defineEmits, watch, nextTick, onBeforeUnmount } from "vue"
// import { PlusCircleOutlined } from '@ant-design/icons-vue';
import { getActionByAgentId, getModelById, getPatternByAgentId, saveWayPoint,updateWayPoint,PoiCmd } from '../utils/cesium'
import { message } from 'ant-design-vue';
// import { useDraggable } from '@vueuse/core';
import deepCopy from '/public/js/deepCopy.js';//深拷贝
import cesiumEditEntity from './cesiumVue/cesiumEditEntity.vue';

//引入vuex
import { useStore } from 'vuex'

const store = useStore()
const emit = defineEmits(['goBack']);
let actionVardefsListForm = ref([])
const activeKey = ref(['1']);

let isSelectedExample = ref(false)
let exampleActionList = ref([])
let editCesium = ref(null)

let checkDrawLines = ref(null)
let wayPointViewer = ref(null)
let openScenarios = ref('')
let agentValueData = store.getters.getShowEntityType.id
let selectAgentId = ref('')
let selectAgentImg = ref('')
let agentExample = ref([])
let handleActionLoading = ref(false);
let showActionVardefs = ref(false);
let actionWayList = ref([])
let checkActionData = ref({})
const tooltipEntity = ref(null);
const handler = ref(null);
let drawType = ref(null)
let drawData = ref(null)
let runPatternData = ref(null)
let showEntityType = ref({
    type: 0,
    id: 0
})

let wayColumns = [
    {
        title: '经度',
        dataIndex: 'longitude',
        key: 'longitude',
    },
    {
        title: '纬度',
        dataIndex: 'latitude',
        key: 'latitude',
    },{
        title: '高度',
        dataIndex: 'height',
        key: 'height',
    }
]

// 监听显示的是否是情报板或者是动作版
watch(() => store.getters.getShowEntityType, (newVal) => {
    showEntityType.value = newVal
    agentValueData = newVal.id
     getInsOpenStatus()
    for (const iterator of newVal.id) {
        initAgent(iterator)
        selectAgentId.value = agentValueData[0]
    }
},{deep: true})


// 生命周期
onMounted(async () => {
    await getInsOpenStatus()
    for (const iterator of agentValueData) {
        initAgent(iterator)
        selectAgentId.value = iterator
    }
    
    nextTick(() => {
        wayPointViewer.value = window.$viewer
        handler.value = new Cesium.ScreenSpaceEventHandler(window.$viewer.canvas);
        handler.value.setInputAction(handleMouseMove, Cesium.ScreenSpaceEventType.MOUSE_MOVE);
    })

    // 添加键盘事件监听
    window.addEventListener('keydown', handleKeyDown);
})

// 在组件卸载时移除键盘事件监听
onBeforeUnmount(() => {
    // 移除键盘事件监听
    window.removeEventListener('keydown', handleKeyDown);
    
    // 确保清理所有绘制状态
    if (isDrawing.value) {
        cancelDrawing();
    }
})

//函数区域

// 修改后的数据处理函数
const handleWaypointChange = (item, record, field, value) => {
  // 找到当前选中的路径
  const currentWaypoint = actionWayList.value.find(
    w => w.wpsKey === item.checkWayKey
  );
  
  if (!currentWaypoint) return;
  
  // 找到对应的索引
  const index = item.wayPointsDataSource.findIndex(wp => wp === record);
  if (index === -1) return;
  
  // 更新数据源
  const wpsCore = [...currentWaypoint.wps[index].wpsCore];
  const fieldIndex = {
    longitude: 0,
    latitude: 1,
    height: 2
  }[field];
  
  wpsCore[fieldIndex] = Number(value);
  currentWaypoint.wps[index].wpsCore = wpsCore;
  
  // 同步到显示数据
  item.wayPointsDataSource[index][field] = value;

  // 更新地图上的实体
  updateMapEntities(index, wpsCore);
  
  // 重新绘制路径线
  redrawPathLine();

  // 使用updateWayPoint更新修改后的路径数据
  updateWaypointData(currentWaypoint.wps, currentWaypoint.wpsKey);
};

// 更新地图实体位置
const updateMapEntities = (index, wpsCore) => {
  const pointEntity = window.$viewer.entities.getById(selectAgentId.value + 'linePointEntity' + index);
  const labelEntity = window.$viewer.entities.getById(selectAgentId.value + 'linePointEntity' + index + 'label');
  
  if (pointEntity) {
    pointEntity.position = Cesium.Cartesian3.fromDegrees(
      wpsCore[0],
      wpsCore[1], 
      wpsCore[2] || 0
    );
  }
  
  if (labelEntity) {
    labelEntity.position = Cesium.Cartesian3.fromDegrees(
      wpsCore[0],
      wpsCore[1],
      wpsCore[2] || 0
    );
  }
};

// 重新绘制路径线
const redrawPathLine = () => {
  const lineEntity = window.$viewer.entities.getById(selectAgentId.value + 'lineEntity');
  if (!lineEntity) return;

  // 从 actionVardefsListForm 中找到当前正在编辑的 Waypoints 项
  const currentWaypointItem = actionVardefsListForm.value.find(item => 
    item.varType === 'Waypoints' && item.checkWayKey
  );

  if (!currentWaypointItem) return;

  // 获取当前选中路径的所有点位置
  const positions = actionWayList.value
    .find(w => w.wpsKey === currentWaypointItem.checkWayKey)?.wps
    .map(wp => Cesium.Cartesian3.fromDegrees(
      wp.wpsCore[0],
      wp.wpsCore[1],
      wp.wpsCore[2] || 0
    )) || [];

  // 更新路径线
  if (positions.length > 0) {
    lineEntity.polyline.positions = positions;
  }
};

//选择时获取到路径，并绘制
const handleChangeWaypoint = async (item) => {
    item.wayPointsDataSource = []
    //删除window.$viewer.entities中包含selectAgentId.value + 'linePointEntity'的实体
    for (let nn = 0; nn < 999; nn++) {
        if(window.$viewer.entities.getById(selectAgentId.value + 'linePointEntity' + nn)) {
            window.$viewer.entities.removeById(selectAgentId.value + 'linePointEntity' + nn);
            window.$viewer.entities.removeById(selectAgentId.value + 'linePointEntity' + nn + 'label');
        }else {
            break
        }
    }
    for (const iterator of actionWayList.value) {
        if (iterator.wpsKey === item.checkWayKey) {
            item.varDefault = iterator.wps
            let pointList = []
            //先判断是否有之前的路径，有的话先删除
            if (window.$viewer.entities.getById(selectAgentId.value + 'lineEntity')) {
                window.$viewer.entities.removeById(selectAgentId.value + 'lineEntity');
            }
            //循环iterator.wps，获取到经纬度值，然后绘制点
            for (let num = 0; num < iterator.wps.length; num++) {
                const posItem = iterator.wps[num];
                item.wayPointsDataSource.push({
                    longitude: posItem.wpsCore[0],
                    latitude: posItem.wpsCore[1],
                    height: posItem.wpsCore[2],
                    original: posItem // 保存原始数据引用
                })
                let point = window.$viewer.entities.add({
                    position: Cesium.Cartesian3.fromDegrees(posItem.wpsCore[0], posItem.wpsCore[1], posItem.wpsCore[2]),
                    point: {
                        pixelSize: 10,
                        color: Cesium.Color.BLUE,
                    },
                    id: selectAgentId.value + 'linePointEntity' + num
                });
                window.$viewer.entities.add({
                    position: Cesium.Cartesian3.fromDegrees(posItem.wpsCore[0], posItem.wpsCore[1], posItem.wpsCore[2]),
                    label: {
                        text: num + 1 + '',
                        font: '14pt monospace',
                        style: Cesium.LabelStyle.FILL_AND_OUTLINE,
                        outlineWidth: 2,
                        verticalOrigin: Cesium.VerticalOrigin.BOTTOM,
                        pixelOffset: new Cesium.Cartesian2(0, -20),
                    },
                    id: selectAgentId.value + 'linePointEntity' + num + 'label'
                });
                pointList.push(point.position._value)
            }
            //循环pointList，获取到位置，然后绘制线
            window.$viewer.entities.add({
                polyline: {
                    positions: pointList,
                    width: 2,
                },
                id: selectAgentId.value + 'lineEntity'
            });
            return
        }
    }
}

//添加新路径
const addWayPoint = (item, type) => {
    isDrawing.value = true; // 设置为绘制状态
    drawType.value = type
    drawData.value = item
    editCesium.value.showCheckMap('line', selectAgentId.value, 0)
    message.info('左击地图选择路径点！按ESC取消绘制')
    showTooltip('鼠标左击绘制航路，右击结束绘制');
    //先判断是否有之前的路径，有的话先删除
    if (window.$viewer.entities.getById(selectAgentId.value + 'lineEntity')) {
        window.$viewer.entities.removeById(selectAgentId.value + 'lineEntity');
    }
    let num = 0
     //循环iterator.wps，获取到经纬度值，然后绘制点
     for (const iterator of actionWayList.value) {
        if (iterator.wpsKey === item.checkWayKey) {
            for (const posItem of iterator.wps) {
                //判断是否有之前的点，有的话先删除
                let entity = window.$viewer.entities.getById(selectAgentId.value + 'linePointEntity' + num)
                if (entity) {
                    window.$viewer.entities.remove(entity);
                    window.$viewer.entities.removeById(selectAgentId.value + 'linePointEntity' + num + 'label');
                }
                num++
            }
            item.checkWayKey = null
            return
        }
    }
}

//删除点
const removePoint = (item) => {
    item.varDefault = []
    window.$viewer.entities.removeById(selectAgentId.value + 'actionPoint');
    window.$viewer.entities.removeById(selectAgentId.value + 'actionPoint' + 'label');
}

//绘制完成后子组件调用该父组件函数传递参数
const getDrawWayPointValue = async (pos, type) => {
    isDrawing.value = false; // 重置绘制状态
    if (type === 'point') {
        drawType.value = null
        // 012经纬高，3参考高，4仿真时间戳
        drawData.value.varDefault = [pos[0].position[0], pos[0].position[1], 0, 0, 0]
    } else {
        drawData.value.varDefault = pos[0].positions
        let id = pos[0].id
        if (drawType.value === 2) {
            let actionLines = window.$viewer.entities.getById(id)
            //获取到actionLines的positions，然后需要把这个实体线变为闭合路径，所以需要在最后添加一个和第一个相同的点
            let positions = actionLines.polyline.positions.getValue(Cesium.JulianDate.now())
            positions.push(positions[0])
            pos[0].positions.push(pos[0].positions[0])
            actionLines.polyline.positions = positions
        }
        
        drawType.value = null
        let wps = []
        //循环pos[0].position，向wps中添加数据，postion的经纬度值为wpsCore
        for (const iterator of pos[0].positions) {
            let obj = {
                "pitch": 0,
                "roll": 0,
                "speed": 0,
                "useExt": 0,
                "wpsCore": iterator,
                "yaw": 0,
                "yawEx": 0
            }
            wps.push(obj)
        }
        drawEndAddWaypoint(wps)
    }
    if (tooltipEntity.value) {
        window.$viewer.entities.remove(tooltipEntity.value);
        tooltipEntity.value = null;
    }
}

//绘制结束后向运行样式中添加路径
const drawEndAddWaypoint = (wps) => {
    saveWayPoint({
        "agentId": selectAgentId.value,
        "patternSig": runPatternData.value.patternSig,
        "wps": wps
    }).then(async res => {
        if (res.code === 200) {
            message.success('添加路径成功！');
            // 刷新路径列表数据
            await getAgentWaypoints();
            drawData.value.checkWayKey = actionWayList.value[actionWayList.value.length - 1].wpsKey
        } else {
            message.error('添加路径失败!');
        }
    }).catch(err => {
        console.error('添加路径出错:', err);
        message.error('添加路径出错!');
    });
}

// 更新路径数据
const updateWaypointData = (wps, wpsKey) => {
    updateWayPoint({
        "agentId": selectAgentId.value,
        "patternSig": runPatternData.value.patternSig,
        "wpsKey": wpsKey,
        "wps": wps
    }).then(res => {
        if (res.code === 200) {
            // 不需要每次修改都提示成功
            // message.success('更新成功！')
            
            // 刷新路径列表数据
            getAgentWaypoints();
        } else {
            message.error('更新路径失败!');
        }
    }).catch(err => {
        console.error('更新路径出错:', err);
        message.error('更新路径出错!');
    });
}

//绘制目标点
const checkPointPostiion = (item) => {
    isDrawing.value = true; // 设置为绘制状态
    drawData.value = item
    drawType.value = 0
    editCesium.value.showCheckMap('point', selectAgentId.value, 0)
    message.info('左击地图选择目标点！按ESC取消绘制')
    showTooltip('鼠标左击选择位置点，双击后移动鼠标修改位置');
}

const handleMouseMove = (movement) => {
    const cartesian = window.$viewer.camera.pickEllipsoid(movement.endPosition, window.$viewer.scene.globe.ellipsoid);
    if (cartesian && tooltipEntity.value) {
        tooltipEntity.value.position = cartesian;
    }
};

// 显示提示
const showTooltip = (text) => {
    if (!tooltipEntity.value) {
        tooltipEntity.value = window.$viewer.entities.add({
            position: Cesium.Cartesian3.fromDegrees(0, 0), // 初始位置
            label: {
                text: text,
                font: '14pt monospace',
                style: Cesium.LabelStyle.FILL_AND_OUTLINE,
                outlineWidth: 2,
                verticalOrigin: Cesium.VerticalOrigin.BOTTOM,
                // pixelOffset: new Cartesian2(0, -20),
            },
        });
    } else {
        tooltipEntity.value.label.text = text;
    }
};

//获取到运行样式中该实例的路径
const getAgentWaypoints = async () => {
    let reqData = {
        agentId: selectAgentId.value,
        simulationId: openScenarios.value
    }
    await getPatternByAgentId(reqData).then(res => {
        if (res.code === 200) {
            if(!res.data.patternAgents) {
                return
            }
            runPatternData.value = res.data
            //循环res.data.patternAgents，找到agentId为selectAgentId.value的数据，然后将waypoints赋值给actionWayList
            for (const iterator of res.data.patternAgents) {
                if (iterator.agentId === selectAgentId.value) {
                    actionWayList.value = iterator.waypoints
                    // if(item){
                    //     item.checkWayKey = iterator.waypoints[0].wpsKey
                    // }
                    return
                }
            }
        }
    })
}

//获取到模型库中的详情
const getModelDetails = (id) => {
    getModelById({ id: id }).then(res => {
        if (res.code === 200) {
            selectAgentImg.value = res.data.thumbnail.url
        }
    })
}

//点击动作
const triggerAction = (item) => {
    for (const iterator of exampleActionList.value) {
        if (iterator.isSelected) {
            iterator.isSelected = false
        }
    }
    item.isSelected = true
    // 假设数据中对象的键名为 vardefs
    //过滤item.vardefs，其中access为1的才添加到actionVardefsListForm中
    let copyVar = deepCopy(item.vardefs)
    actionVardefsListForm.value = copyVar.filter(item => item.access === 1);
    checkActionData.value = item
    // if(item.vardefs){
    //     for (const vardef of item.vardefs) {
    //         let obj = {};
    //         obj[vardef.varKeyword] = vardef.varDefault[0];
    //         axnVars.push(JSON.stringify(obj));
    //     }
    // }
    showActionVardefs.value = true
    //循环actionVardefsListForm，判断varType为Location的话，则取出varDefault中的经纬度值，然后绘制点
    for (const iterator of actionVardefsListForm.value) {
        if (iterator.varType === 'Location') {
            if (iterator.varDefault.length > 0) {
                if (window.$viewer.entities.getById(selectAgentId.value + 'actionPoint')) {
                    return
                }
                let pointEntity = window.$viewer.entities.add({
                    position: Cesium.Cartesian3.fromDegrees(Number(iterator.varDefault[0]), Number(iterator.varDefault[1]), Number(iterator.varDefault[2]) || 0),
                    id: selectAgentId.value + 'actionPoint',
                    point: {
                        pixelSize: 10,
                        color: Cesium.Color.BLUE,
                        heightReference: Cesium.HeightReference.CLAMP_TO_GROUND
                    }
                });
                // 添加标签显示编号
                let label = window.$viewer.entities.add({
                    position: pointEntity.position.getValue(Cesium.JulianDate.now()),
                    name: 'agentKeyModel',
                    id: selectAgentId.value + 'actionPoint' + 'label',
                    label: {
                        text: '1', // 使用索引作为编号
                        fillColor: Cesium.Color.WHITE,
                        backgroundColor: Cesium.Color.BLACK,
                        font: '24px sans-serif',
                        style: Cesium.LabelStyle.FILL_AND_OUTLINE,
                        outlineWidth: 2,
                        pixelOffset: new Cesium.Cartesian2(15, 0) // 调整标签位置
                    }
                });
                // 使用 CallbackProperty 动态更新标签位置
                label.position = new Cesium.CallbackProperty(() => {
                    return pointEntity.position.getValue(Cesium.JulianDate.now());
                }, false);
            }
        }
    }
}

//触发弹窗中的执行按钮
const handlExecuteAction = () => {
    let axnVars = {}
    // handleActionLoading.value = true;
    if (actionVardefsListForm.value.length > 0) {
        for (const vardef of actionVardefsListForm.value) {
            if (vardef.varType === 'Location') {
                axnVars[vardef.varKeyword] = vardef.varDefault.map(item => item.toString());
            } else if (vardef.varType === 'Waypoints') {
                // 确保使用最新的路径数据
                const currentWaypoint = actionWayList.value.find(w => w.wpsKey === vardef.checkWayKey);
                if (currentWaypoint) {
                  vardef.varDefault = currentWaypoint.wps;
                  const stringifiedObjects = vardef.varDefault.map(obj => JSON.stringify(obj));
                  axnVars[vardef.varKeyword] = stringifiedObjects;
                }
            } else {
                axnVars[vardef.varKeyword] = vardef.varDefault[0];
            }
        }
    }
    let reqData = {
        "patternId": 'test', // 暂时写死的
        "agentId": selectAgentId.value,
        "parameters": [{
            "axnKeyword": checkActionData.value.axnKeyword,
            "axnVars": []
        }]
    }
    reqData.parameters[0].axnVars.push(JSON.stringify(axnVars));
    reqData.recordSig = openScenarios.value
    PoiCmd(reqData).then(res => {
        if (res.code === 200) {
            handleActionLoading.value = false;
            let entity = window.$viewer.entities.getById(selectAgentId.value);
            if(entity) {
                window.$viewer.trackedEntity = entity;
            }
            message.success('执行成功！')
        } else {
            handleActionLoading.value = false;
            message.error('请求错误！')
        }
    }).catch(error => {
        handleActionLoading.value = false;
        console.error('PoiCmd error:', error); // 捕获并记录错误
        message.error('请求错误！')
    });
}

//获取到装订目标的所有动作
const getAction = (id) => {
    getActionByAgentId({
        simulationId: openScenarios.value,
        agentId: id
    }).then(res => {
        if (res.code === 200) {
            getAgentWaypoints()
            //为每个action添加一个isSelected属性
            for (const iterator of res.data.action) {
                iterator.isSelected = false
            }
            exampleActionList.value = res.data.action
        }
    })
}

//获取状态为打开的想定的key
const getInsOpenStatus = (async () => {
    let simId = store.getters.getopenScenarios
    if (simId) {
        openScenarios.value = simId
    }
})

//点击改变装订目标的显示状态
const changeSelectStatus = (item) => {
    if (item.selected) {
        item.selected = false
        isSelectedExample.value = false
    } else {
        isSelectedExample.value = true
        item.selected = true
        selectAgentId.value = item.agentId
        getModelDetails(item.modelUrlSlim)
        getAction(item.agentId)
    }
    for (const iterator of agentExample.value) {
        if (iterator.agentId != item.agentId) {
            iterator.selected = false
        }
    }
}

//查询实例详情
const initAgent = (id) => {
    getAction(id)
    // getAgentByAgentId({
    //     agentId: id
    // }).then(async res => {
    //     if (res.code == 200) {
    //         agentExample.value.push({
    //             agentKey: res.data.agentKey,
    //             agentId: id,
    //             agentName: res.data.agentName,
    //             modelUrlSlim: res.data.modelUrlSlim,
    //             selected: false,
    //             symbol: await getModelUrlForIconUrl(res.data.modelUrlSlim)
    //         })
    //     }
    // })
}

let axnKeywordData = ref('')

//点击返回
const goBack = () => {
    window.$viewer.trackedEntity = undefined;
    emit('goBack', 0)
}

//雷达状态
const radarData = ref({
    frequency: '10GHz',
    power: 'q1100KW',
    gain: '45dB',
    maxProbe: '400km',
    currentProbe: '250km',
    probeModel: '空中目标',
    trackNum: 1,
    trackAccuracy: '±100m'
})

// 添加一个变量来跟踪是否处于绘制状态
let isDrawing = ref(false);

// 添加键盘事件监听函数
const handleKeyDown = (event) => {
  if (event.key === 'Escape' && isDrawing.value) {
    cancelDrawing();
  }
};

// 取消绘制的函数
const cancelDrawing = () => {
  if (!isDrawing.value) return;
  
  isDrawing.value = false;
  
  // 清除路径绘制
  if (window.$viewer.entities.getById(selectAgentId.value + 'lineEntity')) {
    window.$viewer.entities.removeById(selectAgentId.value + 'lineEntity');
  }
  
  // 清除点位绘制
  if (window.$viewer.entities.getById(selectAgentId.value + 'actionPoint')) {
    window.$viewer.entities.removeById(selectAgentId.value + 'actionPoint');
    window.$viewer.entities.removeById(selectAgentId.value + 'actionPoint' + 'label');
  }
  
  // 清除临时点位
  const entities = window.$viewer.entities.values;
  for (let i = 0; i < entities.length; i++) {
    const entity = entities[i];
    if (entity.id.includes(selectAgentId.value + 'linePointEntity')) {
      window.$viewer.entities.remove(entity);
    }
  }
  
  // 移除提示信息
  if (tooltipEntity.value) {
    window.$viewer.entities.remove(tooltipEntity.value);
    tooltipEntity.value = null;
  }
  
  // 重置绘制相关变量
  drawType.value = null;
  drawData.value = null;
  checkDrawLines.value = null;
  
  // 通知子组件取消绘制
  if (editCesium.value) {
    editCesium.value.cancelDrawing();
  }
  
  message.info('已取消绘制');
};
</script>

<style>
.action {
    position: absolute;
    top: 0;
    left: 0;
    color: #fff;
    display: flex;
    width: 100vw;
}

.action .equipment {
    max-width: 30vw;
    overflow-x: auto;
    background-color: rgba(0, 0, 0, 0.3);
    border-radius: 5px;
    /* height: 50px; */
    /* border:1px solid; */
    border-top: 0;
    border-left: 0;
    position: fixed;
    left: 20px;
    top: 60px;
    padding: 5px 10px;
    line-height: 30px;
    display: flex;
}

.action .left {
    width: 70vw;
    height: 50px;
}

.action .right {
    height: 100vh;
    position: fixed;
    right: 0;
    top: 0;
    z-index: 100;
}

.action .top {
    display: flex;
    width: 100%;
    height: 60px;
}

.action .ant-drawer-header {
    display: none !important;
}

.action .bottom {
    position: fixed;
    /* border: 1px solid; */
    padding: 5px 0;
    /* padding-right: 20px; */
    /* border-radius: 5px; */
    overflow-x: auto;
    bottom: 35px;
    right: 33vw;
    display: flex;
    width: 40vw;
    background-color: rgba(0, 0, 0, 0.5);
    align-items: center;
}

.ant-btn-text:not(:disabled):hover {
    color: rgba(255, 255, 255, 0.5) !important;
}

.action .exampleList {
    text-align: center;
    margin: 0 10px;
    padding: 5px;
    border-radius: 5px
}

.action .ant-btn {
    padding: 2px 10px 2px 10px;
}

.actionClass:hover {
    background-color: rgba(255, 255, 255, 0.3);
}

.action .bottomLeft {
    position: fixed;
    bottom: 20px;
    z-index: 99;
    left: 20px;
}

/* 典型装备 */
.action .action-right {
    height: 80vh;
    position: fixed;
    right: 0px;
    top: 10rem;
    z-index: 100;
    width: 20rem;
    overflow-y: auto
}

.action .ant-collapse>.ant-collapse-item>.ant-collapse-header .ant-collapse-header-text {
    font-size: 20px;
}

.actionVardefsFoot {
    text-align: right;

}

.actionVardefsDialog {
    position: fixed;
    bottom: 80px;
    left: 0;
    background-color: rgba(0, 0, 0, 0.5);
    border-radius: 5px;
    padding: 20px;
    display: flex;
    flex-direction: column;
    min-width: 30rem;
    max-width: 30rem;
}

.actionVardefsTitle {
    font-size: 18px;
    font-weight: bold;
    color: #fff;
    text-align: left;
}

.actionVardefsContent {
    padding: 20px 0;
}
</style>