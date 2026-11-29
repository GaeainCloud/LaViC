<template>
    <div class="rightBottom">
        <socketRequest @movePosition0d="movePosition0d" @polygon="polygon" :socketUrl="socketUrl"></socketRequest>
        <a-row>
            <a-col :span="22">
                <div class="selectDiv">
                    <a-row align="middle">
                        <a-col :span="22">
                            <a-popover v-model:open="isShowCard" trigger="manual">
                                <template #content>
                                    <div v-for="(item, index) in instructList" :key="index"
                                        :style="index > 0 ? { marginTop: '0.5rem' } : {}">
                                        <a-button :disabled="item.nameKeyword == 'close' && openScenarios == ''" ghost
                                            @click="checkAndNext(item, index)">{{ item.nameI18n }}</a-button>
                                    </div>
                                </template>
                                <img style="width: 1.7rem;cursor: pointer;" @click="isShowCard = !isShowCard"
                                    v-if="isShowSvg" src="/img/mouse-click.svg" />
                                <div v-for="(item, index) in showSelectedButton" :key="index" style="display: inline-block;"
                                    :style="index > 0 ? { marginLeft: '0.5rem' } : {}" v-else-if="!isShowSvg">
                                    <a-button ghost @click="addInput(item, index);" v-if="item.name">
                                        <template #icon>
                                            <PlusOutlined style="color: #fff;" />
                                        </template>
                                        {{ item.nameI18n }}
                                    </a-button>
                                    <!-- <div v-if="Array.isArray(item)">
                                    <div v-for="(subItem, subIndex) in item">
                                        <a-input v-if="subItem.type == 'input'" @change="handleSelectInput(subItem.varName, $event.target.value)" :placeholder="subItem.varName" @click.stop></a-input>
                                        <a-select 
                                            style="width: 15em;" 
                                            @focus.self.stop="itemFocus(subItem,subIndex)" 
                                            v-if="subItem.type == 'select'" 
                                            :options="subItem.options" 
                                            :placeholder="subItem.nameI18n" 
                                            @change="handleSelectChange"
                                            @click.stop 
                                            >
                                        </a-select>
                                        
                                    </div>
                                </div> -->
                                </div>
                            </a-popover>
                            <!-- 按钮布局 -->
                            <div v-if="isVisAction" v-for="(item, index) in selectButtonData"
                                style="display: flex; margin-bottom: 5px; width: 600px;">
                                <div style="flex: 1; display: flex; flex-direction: column;">
                                    <a-button style="margin-bottom: 5px;">
                                        <template #icon>
                                            <PlusOutlined style="color: #fff;" />
                                        </template>
                                        {{ item.nameI18n }}
                                    </a-button>
                                </div>
                                <div style="flex: 10; display: flex; flex-direction: column;">
                                    <div style="margin-bottom: 5px;">
                                        <a-row v-for="(varItem, itemIndex) in item.vardefs" style="display: flex;">
                                            <a-col :span="4"><a-input style="flex: 1;">{{ varItem.varName
                                                    }}</a-input></a-col>
                                            <a-col :span="20"><a-input style="width: 100%; flex: 8;"
                                                    @change="handleSelectInput(varItem.varName, $event.target.value)"
                                                    :placeholder="varItem.varName" @click.stop></a-input></a-col>
                                        </a-row>
                                        <a-row v-for="(subItem, subIndex) in item.subUris" style="display: flex;">
                                            <a-col :span="4"><a-input style="flex: 1;"
                                                    :placeholder="subItem.pathParams[0].pathParam">{{
                                                    }}</a-input></a-col>
                                            <a-col :span="20"><a-select style="width: 100%; flex: 8;"
                                                    :options="subItem.options"
                                                    @focus.self.stop="itemFocus(subItem, subIndex)"
                                                    @change="handleSelectChange" :placeholder="subItem.nameI18n"
                                                    @click.stop></a-select></a-col>
                                        </a-row>
                                    </div>
                                </div>
                            </div>
                        </a-col>
                        <a-col :span="2" v-if="!isShowSvg" align="right">
                            <a-popconfirm title="确认清除当前已选中的指令吗？" ok-text="是" cancel-text="否" @confirm="removeSelected">
                                <CloseOutlined style="cursor: pointer;color: #fff;" />
                            </a-popconfirm>
                        </a-col>
                    </a-row>
                </div>
            </a-col>
            <a-col align="right" class="sendClass" :span="2">
                <img style="width: 70%;cursor: pointer;" @click="agentIdAdd" src="/img/cc-plane1.svg" />
            </a-col>
        </a-row>
    </div>
</template>

<script setup>
import { ref, onMounted, reactive, nextTick, watch, watchEffect, defineEmits } from "vue"
import { PlusOutlined, CloseOutlined } from '@ant-design/icons-vue';
import {
    saveInst, saveAgentPattern, getRootInstruct, getAllAgentPattern, getAgentPatternById, getAgentPatternByIdSendToGaeaActor, sendAgentToGaeactor, getAgentInstByParentId,
    getAgentById, getInstanceByAgentId, updateState, saveSysOfSysStep, getAllSysOfSysStep, getSimulationById, runSimulation, updateAgentPattern, setAgentId, getAgentByAgentId,
    getInstructByParentId, getInstructById, getInstructByParam,PoiCmd
} from '../utils/cesium.js'
import deepCopy from '/public/js/deepCopy.js';//深拷贝

import { message, Modal } from 'ant-design-vue';
import socketRequest from '../views/socketRequest.vue';
import { useStore } from 'vuex'

import axios from 'axios'
//select值
const selectById = ref([])
const store = useStore()

//res.data数据
const ResData = ref({})
const ResDataIndex = ref(0)
const ResDataUrl = ref('')

//布局显示
const isVisAction = ref(false)

//selectButton数据
const selectButtonData = ref([])

//父级glb

const agentInput = ref({})
//参数定义
const instructList = ref([
    //     {
    //     nameI18n:'打开',
    //     value: 1,
    //     isRoot:true,
    // },{
    //     nameI18n:'新建',
    //     value: 2,
    //     isRoot:true,
    // },{
    //     nameI18n:'关闭',
    //     value: 3,
    //     nameKeyword:'close',
    //     isRoot:true,
    // },{
    //     nameI18n:'执行',
    //     value: 4,
    //     isRoot:true,

    // }
]);//选择的指令列表
const isShowSvg = ref(true);//是否显示开始选择的图标
let isShowCard = ref(false);//是否显示选择的指令列表
let showSelectedButton = ref([]);//显示已选中的指令
let agentId = ref('');//输入框的值
let wayPointViewer = ref(null)
let socketUrl = ref('')
let wayPonintsDataConfig = reactive([])
let dataListPoly = [] //感知域数组
let openScenarios = ref('')//打开的想定
// let checkAndNextBtn = ref([])//点击选择的指令
//生命周期和监听
// const emits = defineEmits(['initSocket'])
onMounted(() => {
    // nextTick(() => {
    getRootList()
    // getAgentStyleById()
    // getAgentById()
    // })
    getInsOpenStatus()
    //加载指令根节点
    // loadRootInstruct()
})

const props = defineProps({
    wayPointViewer: {
        type: Object,
        default: () => null
    },
    selectedKeys: {
        type: Array,
        default: () => []
    }
});
const emit = defineEmits(['update:selectedKeys']);
const selectedKeysRef = ref(props.selectedKeys);
nextTick(() => {
    wayPointViewer.value = props.wayPointViewer
    // watchEffect(() => {
    //     if (props.wayPointViewer) {
    //         // 使用props.wayPointViewer
    //         wayPointViewer.value = props.wayPointViewer
    //     }
    // });
})

//函数定义

//获取状态为打开的想定的key
const getInsOpenStatus = (() => {
    getAllSysOfSysStep({
        pageNum: 1,
        pageSize: 10,
        status: 1
    }).then(res => {
        if (res.code == 200) {
            if (res.data.content.length > 0) {
                openScenarios.value = res.data.content[0].simulationSig
            }
        }
    })

    // console.log(openScenarios.value)
})

// 接收动态的感知域坐标改变感知域位置
const polygon = (arrayPros) => {
    let isIDTrue = -1
    if (dataListPoly.length > 0) {
        for (let index = 0; index < dataListPoly.length; index++) {
            const element = dataListPoly[index];
            // 
            let uild = arrayPros.PARAM_source_sensingmediaid + ''
            if (uild != element) {
                isIDTrue = -1
            } else {
                isIDTrue = element
                break
            }
        }
        if (isIDTrue == -1) {
            dataListPolyArray(arrayPros)
        } else {
            let entityPolygon = wayPointViewer.value.entities.getById(isIDTrue);
            let cartesianArray = arrayPros.polygonArray.map(coords => {
                const cartesian = Cesium.Cartesian3.fromDegrees(coords.polygon_PARAM_longitude, coords.polygon_PARAM_latitude, coords.polygon_PARAM_amsl);
                return cartesian;
            });
            entityPolygon.polygon.hierarchy = new Cesium.CallbackProperty(function () {
                return new Cesium.PolygonHierarchy(cartesianArray);
            }, false);
        }
    } else {
        dataListPolyArray(arrayPros)
    }
}

//创建感知域
const dataListPolyArray = (posP) => {
    let cartesianArray = posP.polygonArray.map(coords => {
        const cartesian = Cesium.Cartesian3.fromDegrees(coords.polygon_PARAM_longitude, coords.polygon_PARAM_latitude, coords.polygon_PARAM_amsl);
        return cartesian;
    });
    let uild = posP.PARAM_source_sensingmediaid + ''
    dataListPoly.push(uild)
    let polygonArr = wayPointViewer.value.entities.add({
        id: uild,
        polygon: {
            hierarchy: new Cesium.CallbackProperty(function () {
                let arrPoint = new Cesium.PolygonHierarchy(cartesianArray);
                return arrPoint;
            }, false),
            material: Cesium.Color.fromCssColorString('#00ffff').withAlpha(0.5), // 使用16进制颜色字符串
            outline: false, // 是否显示多边形面的轮廓
            height: 2,
            outlineColor: Cesium.Color.BLUE, // 多边形面的轮廓颜色
            outlineWidth: 2, // 多边形面的轮廓宽度
        }
    })
    // 0x00ffff
    console.log(polygonArr)
}

//坐标轴不同，所以导致滚转和偏航在传递过来是进行转换
const rollPitchYaw = (roll, pitch, yaw) => {
    pitch = -pitch + 90
    yaw += 180
    return [roll, pitch, yaw];
}

//接受socketRequest值修改模型位置
const movePosition0d = (pos) => {
    // 遍历 pos 数组
    for (const posItem of pos) {
        let uildsrcValue = posItem.uildsrc;
        uildsrcValue = uildsrcValue + ''

        let primitiveModel = ref(store.getters.getPrimitiveModel)
        let entity = primitiveModel.value.get(uildsrcValue)
        
        // 遍历 EntityMap 数组
        if (entity) {
            //改变模型位置
             let newPosition = Cesium.Cartesian3.fromDegrees(posItem.PARAM_longitude, posItem.PARAM_latitude, posItem.PARAM_amsl);
             let yaw = posItem.PARAM_yaw + 180;
             let pitch = posItem.PARAM_pitch + 90;
            let roll = posItem.PARAM_roll;
            let hpr = new Cesium.HeadingPitchRoll(
                Cesium.Math.toRadians(yaw),
                Cesium.Math.toRadians(pitch),
                Cesium.Math.toRadians(roll)
            );
            if(!newPosition) {
                return
            }
            const orientation = Cesium.Transforms.headingPitchRollToFixedFrame(newPosition, hpr);
            entity.modelMatrix = orientation;
        }
    }
}

//根据Agent运行样式id查询Agent数据,并把数据传给Gaeactor
const getAgent = (id) => {
    sendAgentToGaeactor({
        // agentPatternId: 'pttn_223409954046574592'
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
                socketUrl.value = window.Gaea
            }
            // agentsId.value = res.data.agentRuntime[0].agentsId
            // emits('initSocket', socketUrl.value);
        }
    })
}
// let modelId = []
let modelUrl
let start
//获取运行样式详情后初始化任务路径
const initWayLine =async (data, modelId) => {
    let pointList = []
    for (let index = 0; index < data.waypoints[0].wps.length; index++) {
        const element = data.waypoints[0].wps[index];
        let pointWay = wayPointViewer.value.entities.add({
            position: Cesium.Cartesian3.fromDegrees(element[0], element[1], element[2]),
            point: {
                pixelSize: 8,
                color: Cesium.Color.BLUE,
            }
        })
        pointList.push(pointWay);
    }
    wayPointViewer.value.entities.add({
        polyline: {
            positions: new Cesium.CallbackProperty(() => {
                return pointList.map(point => point.position.getValue(Cesium.JulianDate.now()));
            }, false),
            width: 2,
            material: Cesium.Color.RED,
            clampToGround: false,
        }
    });
    start = new Cesium.JulianDate.fromDate(new Date()); //设置具体时间
    start = Cesium.JulianDate.addHours(start, 8, new Cesium.JulianDate());  // 添加八小时，得到东八区的北京时间
    stop = Cesium.JulianDate.addSeconds(start, 360, new Cesium.JulianDate());  // 设置一个结束时间，意思是360秒之后时间结束
    wayPointViewer.value.clock.startTime = start.clone();   // 给cesium时间轴设置开始的时间
    wayPointViewer.value.clock.stopTime = stop.clone();     // 设置cesium时间轴设置结束的时间
    wayPointViewer.value.clock.currentTime = start.clone(); // 设置cesium时间轴设置当前的时间
    wayPointViewer.value.clock.clockRange = Cesium.ClockRange.LOOP_STOP;  // 时间结束了，再继续重复来一遍
    //时间变化来控制速度 
    wayPointViewer.value.clock.multiplier = 4;// 时间速率，数字越大时间过的越快
    //给时间线设置边界
    // wayPointViewer.value.timeline.zoomTo(start, stop);
    let modelEntity
    let position = Cesium.Cartesian3.fromDegrees(data.waypoints[0].wps[0][0], data.waypoints[0].wps[0][1], data.waypoints[0].wps[0][2])
    let positionFly = Cesium.Cartesian3.fromDegrees(data.waypoints[0].wps[0][0], data.waypoints[0].wps[0][1], (data.waypoints[0].wps[0][2] + 10000))
    //把模型添加到第一个点
    if(!position) {
        return
    }
    let hpr = new Cesium.HeadingPitchRoll(40, Cesium.Math.toRadians(90), 0); // 旋转90度
    let orientation = Cesium.Transforms.headingPitchRollToFixedFrame(position, hpr);
    const model = wayPointViewer.value.scene.primitives.add(
        await Cesium.Model.fromGltfAsync({
            url: data.modelUrlSlim,
            id: modelId,
            name: 'agentKeyModel',
            modelMatrix: orientation,
            minimumPixelSize: 12,
            maximumScale: 20000,
        })
    );
    store.commit('SET_PrimitiveModel', { key: modelId, value: model })
    // modelEntity = wayPointViewer.value.entities.add({
    //     position: position,
    //     id: modelId,
    //     name: 'fatherModel',
    //     model: {
    //         uri: data.modelUrlSlim,
    //         minimumPixelSize: 1,
    //         maximumScale: 20000,
    //     }
    // });

    // 添加标签
    let labelEntity = wayPointViewer.value.entities.add({
        position: position,
        label: {
            text: data.agentName,
            font: '14px sans-serif',
            fillColor: Cesium.Color.RED,
            outlineColor: Cesium.Color.BLACK,
            outlineWidth: 2,
            style: Cesium.LabelStyle.FILL_AND_OUTLINE,
            pixelOffset: new Cesium.Cartesian2(0, -50),  // 调整标签的位置，这里设置在模型上方
            verticalOrigin: Cesium.VerticalOrigin.BOTTOM,  // 标签的垂直对齐方式，BOTTOM表示标签底部对齐位置
            pixelOffsetScaleByDistance: new Cesium.NearFarScalar(1.5e2, 2.0, 1.5e6, 0.5)  // 根据距离调整标签的大小
        }
    });
    // 绑定标签与模型的位置关系，使标签能够跟随模型位置改变
    // labelEntity.position = new Cesium.CallbackProperty(function () {
    //     return modelEntity.position.getValue(wayPointViewer.value.clock.currentTime);
    // }, false);
    // modelId.push(modelEntity.id)
    // // 设置相机的新位置，将相机飞到模型的新位置
    wayPointViewer.value.camera.flyTo({
        destination: positionFly,
        orientation: {
            heading: Cesium.Math.toRadians(-90), // 设置相机的方向（航向）
            pitch: Cesium.Math.toRadians(-60), // 设置相机的仰角
            roll: 0 // 设置相机的旋转角度
        }
    });
    // 创建X轴


    // 将视图定位到坐标轴的原点
    // modelEntity.orientation = Cesium.Transforms.headingPitchRollQuaternion(Cesium.Cartesian3.fromDegrees(iterator.waypoints[0][0], iterator.waypoints[0][1], 12), 0.0, 0.0, -Math.PI / 2);
    // 创建一个表示旋转的四元数
    // let hpr = new Cesium.HeadingPitchRoll(Cesium.Math.toRadians(180 + 19),  Cesium.Math.toRadians(90),0); // 旋转90度
    // let orientation = Cesium.Transforms.headingPitchRollQuaternion(position, hpr);
    // // 设置模型的朝向
    // modelEntity.orientation = orientation;
    // }
    // setTimeout(() => {
    //   resolve();  // 异步操作完成
    // }, 1000);
    // 创建一个表示北向上，东向右的四元数
    // let hpr = new Cesium.HeadingPitchRoll(0, 70, 0); // 朝北，无俯仰，无滚动
    // let orientation = Cesium.Transforms.headingPitchRollQuaternion(position, hpr);
    // 设置模型的朝向
    // modelEntity.orientation = orientation;
    // const entityPath = wayPointViewer.value.entities.add({
    //     position: position,
    //     name: "path",
    //     path: {
    //         show: true,
    //         leadTime: 0,
    //         trailTime: 20,
    //         width: 6,
    //         resolution: 1,
    //         material: new Cesium.PolylineGlowMaterialProperty({
    //             glowPower: 0.3,
    //             taperPower: 0.3,
    //             color: "RED",
    //         }),
    //     },
    // })
    // let particleSystem = wayPointViewer.value.scene.primitives.add(new Cesium.ParticleSystem({
    //   image: '/img/bl.png',   // 波浪图片
    //   startColor: Cesium.Color.fromCssColorString('rgba(255, 255, 255, 0.8)'),  
    //   endColor: Cesium.Color.WHITE.withAlpha(0.0),
    //   startScale: 3.0,
    //   endScale: 70.0,
    //   minimumParticleLife: 1,
    //   maximumParticleLife: 6,
    //   speed: 20.0,
    //   emissionRate: 50.0,
    //   emitter: new Cesium.CircleEmitter(2),
    //   // imageSize: new Cesium.Cartesian2(2, 2),
    //   minimumImageSize: new Cesium.Cartesian2(0, 0),
    //   maximumImageSize: new Cesium.Cartesian2(2, 2),
    //   //主模型参数(位置)
    //   modelMatrix: computeModelMatrix(modelEntity, Cesium.JulianDate.now()),
    //   emitterModelMatrix: computeEmitterModelMatrix(),
    //   updateCallback: applyGravity,
    // }));

    // wayPointViewer.value.scene.preRender.addEventListener((scene, time) => {
    //   particleSystem.modelMatrix = computeModelMatrix(modelEntity, time);  // 粒子系统和模型绑定，让他跟着模型跑
    // });
    // getAgent(id)
    // 在创建玩模型之后创建一个例子系统
    // socketUrl.value = 'ws://192.168.31.5:31679' 
}

function applyGravity (p, dt) {
    const position = p.position;
    Cesium.Cartesian3.normalize(position, gravityScratch);
    Cesium.Cartesian3.multiplyByScalar(
        gravityScratch,
        0 * dt,
        gravityScratch
    );
    p.velocity = Cesium.Cartesian3.add(
        p.velocity,
        gravityScratch,
        p.velocity
    );
}
var gravityScratch = new Cesium.Cartesian3();

function computeEmitterModelMatrix () {
    //方向
    let hpr = Cesium.HeadingPitchRoll.fromDegrees(0, 0, -90, new Cesium.HeadingPitchRoll());
    var trs = new Cesium.TranslationRotationScale();
    //以modelMatrix(飞机)中心为原点的坐标系的xyz轴位置偏移
    trs.translation = Cesium.Cartesian3.fromElements(0, 70, 0, new Cesium.Cartesian3());
    trs.rotation = Cesium.Quaternion.fromHeadingPitchRoll(hpr, new Cesium.Quaternion());
    return Cesium.Matrix4.fromTranslationRotationScale(trs, new Cesium.Matrix4());
}

// 计算当前时间点飞机模型的位置矩阵
function computeModelMatrix (entity, time) {
    // //获取位置
    let position = Cesium.Property.getValueOrUndefined(entity.position, time, new Cesium.Cartesian3());
    if (!Cesium.defined(position)) {
        return undefined;
    }
    //获取方向
    let modelMatrix;
    let orientation = Cesium.Property.getValueOrUndefined(entity.orientation, time, new Cesium.Quaternion());
    if (!Cesium.defined(orientation)) {
        modelMatrix = Cesium.Transforms.eastNorthUpToFixedFrame(position, undefined, new Cesium.Matrix4());
    } else {
        modelMatrix = Cesium.Matrix4.fromRotationTranslation(Cesium.Matrix3.fromQuaternion(orientation, new Cesium.Matrix3()), position, new Cesium.Matrix4());
    }
    return modelMatrix;
}


//点击执行时获取Agent的详情
const clickRunGetAgent = (item, data) => {
    getAgentById({
        id: item.agentKey[0]
    }).then(res => {
        if (res.code == 200) {
            initWayLine(res.data, data.patternAgents[0].agentId)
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
    data.timelines[0].timeEvents[0].timeEventStart = nowDate
    data.timelines[0].timeEvents[0].timeEventEnd = endDate
    updateAgentPattern(data).then(res => {
        if (res.code == 200) {
            clickRunGetAgent(item, data)
        }
    })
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

//当添加实例时调用获取agentData生成航路和添加运行样式
const clickAddExample = async (agent) => {
    getAgentByAgentId({
        agentId: agent
    }).then(res => {
        if (res.code == 200) {
            getAgentInstByParentId({
                agentParentId: agent
            }).then(resp => {
                if (resp.code == 200) {
                    if (resp.data) {
                        if (resp.data.length > 0) {
                            let position = Cesium.Cartesian3.fromDegrees(res.data.waypoints[0].wps[0][0], res.data.waypoints[0].wps[0][1], res.data.waypoints[0].wps[0][2])
                            for (const iterator of resp.data) {
                                let childAgent = wayPointViewer.value.entities.add({
                                    position: position,
                                    id: iterator.agentId,
                                    model: {
                                        uri: iterator.modelUrlSlim,
                                        scale: 1,
                                        minimumPixelSize: 1,
                                        maximumScale: 20000,
                                    }
                                });
                                // 添加标签
                                let labelEntity = wayPointViewer.value.entities.add({
                                    position: position,
                                    label: {
                                        text: iterator.agentName,
                                        font: '14px sans-serif',
                                        fillColor: Cesium.Color.RED,
                                        outlineColor: Cesium.Color.BLACK,
                                        outlineWidth: 2,
                                        style: Cesium.LabelStyle.FILL_AND_OUTLINE,
                                        pixelOffset: new Cesium.Cartesian2(0, -50),  // 调整标签的位置，这里设置在模型上方
                                        verticalOrigin: Cesium.VerticalOrigin.BOTTOM,  // 标签的垂直对齐方式，BOTTOM表示标签底部对齐位置
                                        pixelOffsetScaleByDistance: new Cesium.NearFarScalar(1.5e2, 2.0, 1.5e6, 0.5)  // 根据距离调整标签的大小
                                    }
                                });
                                // 绑定标签与模型的位置关系，使标签能够跟随模型位置改变
                                labelEntity.position = new Cesium.CallbackProperty(function () {
                                    return childAgent.position.getValue(wayPointViewer.value.clock.currentTime);
                                }, false);
                                // 创建一个表示旋转的四元数
                                // let hpr = new Cesium.HeadingPitchRoll(Cesium.Math.toRadians(180 + 19),  Cesium.Math.toRadians(90),0); // 旋转90度
                                // let orientation = Cesium.Transforms.headingPitchRollQuaternion(position, hpr);
                                // // 设置模型的朝向
                                // childAgent.orientation = orientation;
                            }
                            setTimeout(() => {
                                initWayLine(res.data, agent)
                                let date = new Date().getTime()
                                //endDate为date时间戳加100秒
                                date = date + 10 * 1000;
                                let endDate = date + 100 * 1000; // 100秒需要转换为毫秒
                                date = date + ''
                                endDate = endDate + ''
                                setAgentId({
                                    "agentId": agent,
                                    // "timelines": [{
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
                            }, 100);
                        }
                    }
                }
            })
            return
        } else {
            message.error('查询失败')
        }
    })
}

//获取agent的详情,点击添加实体时会调用
const getAgentStyleById = async (id, agent) => {
    //此函数为根据agentKey创建实例和运行样式的
    getAgentById({
        id: id
    }).then(resP => {
        initWayLine(resP.data, agent)
        let date = new Date().getTime()
        //endDate为date时间戳加100秒
        date = date + 10 * 1000;
        let endDate = date + 100 * 1000; // 100秒需要转换为毫秒
        date = date + ''
        endDate = endDate + ''
        saveAgentPattern({
            "patternAgents": [{
                "agentEntityId": null,
                "agentIcon": null,
                "agentId": agent,
                "agentInstId": null,
                "agentKey": id,
                "agentLabel": null,
                "agentNote": null,
                "azimuth": 140,
                "clusterCodes": null,
                "iffcode": null,
                "speed0": 8,
                "waypoints": resP.data.waypoints[0].wps   //航路点
            }],
            "patternName": null,
            "patternNameI18n": null,
            "patternNote": null,
            //   "timelines": [{
            //       "timeEventAgentId": agent,
            //       "timeEvents": [{
            //           "timeEventStart":  date,
            //           "timeEventEnd": endDate,
            //       }]
            //   }]
        }).then(response => {
            if (response.code == 200) {
                message.success('添加成功')
                // 添加实例时向打开的想定中添加运行样式
                getInsRunStyleList(response.data, agent)
                getAgent(response.data)

            } else {
                message.error('添加失败')
            }
        })
        // setTimeout(() => {
        // }, 10);
    })
}

//添加实例时向打开的想定中添加运行样式,向想定中添加实例时首先要获取到现在的想定下的实例数组(想定详情)
//   const getInsRunStyleList = (id,agent) => {
//       getSimulationById({
//           key: openScenarios.value
//       }).then(res => {
//           if(res.code == 200){
//               let data = res.data
//               data.runningPatterns.push({
//                   "patternAgentUpdates": [
//                       {
//                       "patternAgentAzimuth": 0,
//                       "patternAgentInstId": agent,
//                       "patternAgentInstWaypoints": []
//                       }
//                   ],
//                   "patternSigRef": id
//               })
//               saveSys(data,2)
//           }
//       })
//   }

const getInsRunStyleList = (id, agent) => {
    getSimulationById({
        key: openScenarios.value
    }).then(res => {
        if (res.code == 200) {
            let data = res.data
            getAgentPatternById({
                id
            }).then(resA => {
                if (resA.code == 200) {
                    data.runningPatterns.push({
                        "patternAgentUpdates": [],
                        "patternSigRef": id
                    })
                    for (const item of resA.data.patternAgents) {
                        for (const i of data.runningPatterns) {
                            i.patternAgentUpdates.push({
                                "patternAgentAzimuth": 0,
                                "patternAgentInstId": item.agentId,
                                "patternAgentInstWaypoints": []
                            })
                        }
                    }
                    saveSys(data, 2)
                }
            })
        }
    })
}

//获取根节点的指令
const getRootList = () => {
    getRootInstruct().then(res => {
        if (res.code == 200) {
            // instructList.value = res.data
            instructList.value = res.data.map(item => {
                return {
                    name: item.name,
                    nameI18n: item.nameI18n,
                    value: item.signature,
                }
            })
            // console.log(res.data)
        } else {
            message.error('获取指令失败')
        }
    })

}

//获取点击节点param
const paramItem = ref([])
//点击获取下级指令
const getChildrenList = async (item) => {
    instructList.value = []
    //   console.log(item.value,'点击节点')
    paramItem.value.push(item.value)
    // console.log(paramItem.value)

    try {
        let res = await getInstructByParentId(item.value)
        if (res.code == 200) {
            instructList.value = res.data.map(item => {
                return {
                    name: item.name,
                    nameI18n: item.nameI18n,
                    value: item.signature,
                }
            })
        } else {
            message.error('获取指令失败')
        }
    } catch (err) {
        message.error('获取指令失败')
    }
}

//点击打开/关闭想定,改变对应想定的状态并存储想定的id
const changeSysOfSysStatus = (data, status) => {
    updateState({
        key: data,
        simulationOpStatus: status,
    }).then(res => {
        if (res.code == 200) {
            if (status == 1) {
                openScenarios.value = data
                message.success('打开成功')
            } else {
                openScenarios.value = ''
                message.success('关闭成功')
            }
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
const saveSys = (data, type) => {
    saveSysOfSysStep(data).then(res => {
        if (res.code == 200) {
            selectedKeysRef.value = []
            emit('update:selectedKeys', selectedKeysRef.value);
            if (type == 1) {
                message.success('想定新建成功！')
                setTimeout(() => {
                    selectedKeysRef.value = ['1']
                    emit('update:selectedKeys', selectedKeysRef.value);
                }, 0);
            } else {
                message.success('实例新建成功！')
                setTimeout(() => {
                    selectedKeysRef.value = ['2']
                    emit('update:selectedKeys', selectedKeysRef.value);
                }, 0);
            }

        } else {
            message.error(res.messgae)
        }
    })
}

//点击发送指令
const agentIdAdd = async () => {

    //判断agentId.value输入的值是否为空
    if (selectButton.value == '') {
        message.error('请输入内容！')
        return
    }


    let SelectName = selectButton.value[selectButton.value.length - 1]

    if (SelectName.name == "OpenScenario") {
        //打开想定
        try {
            // 遍历请求
            for (let call of ParamResponse.value.apiCalls) {

                let res = await axios({
                    method: call.httpType,
                    url: call.apiUri,
                    timeout: call.syncDelay,
                    params: call.objParam
                })

                // 判断返回码
                if (res.data.code === 200) {
                    message.success('打开成功')
                    emit('update:selectedKeys', selectedKeysRef.value);
                    setTimeout(() => {
                        selectedKeysRef.value = ['1']
                        emit('update:selectedKeys', selectedKeysRef.value);
                    }, 0);
                    removeSelected()
                } else {
                    message.error('操作失败')
                    removeSelected()
                }


            }

        } catch (err) {
            console.log(err)
        }

    } else if (SelectName.name == "Action") {
        //运行动作
        // ResData.value
        // ResDataIndex.value
        // ResDataUrl.value
        let axnVars = []
        for (const iterator of ResData.value.action) {
            // 假设数据中每个对象的键名为 vardefs
            for (const vardef of iterator.vardefs) {
                let obj = {};
                obj[vardef.varKeyword] = vardef.varDefault[0];
                axnVars.push(JSON.stringify(obj));
            }
        }
        let reqData = {
            "patternId": ResData.value.patternId,
            "agentId": ResDataUrl.value.match(/agentId=([^&]*)/)[1],
            "parameters": [{
                "axnKeyword": ResData.value.action[ResDataIndex.value].axnKeyword,
                "axnVars": axnVars
            }],
            "recordSig": store.getters.getCurrentRecordSigMap?.[openScenarios.value] || ''
        }
        PoiCmd(reqData).then(res => {
            if (res.code === 200) {
                message.success('发射成功！')
            }
        })
    }
    else {
        if (!openScenarios.value) {
            message.error('请先打开想定')
        } else {
            try {
                // 遍历请求
                for (let call of ParamResponse.value.apiCalls) {

                    let config = {
                        method: call.httpType,
                        url: call.apiUri,
                        timeout: call.syncDelay,
                    };

                    if (call.objParam) {
                        config.data = call.objParam;
                    }

                    let res = await axios(config);

                    // 判断返回码
                    if (res.data.code === 200) {
                        message.success('操作成功')
                        emit('update:selectedKeys', selectedKeysRef.value);
                        removeSelected()
                        if (typeof res.data.data === 'object' && res.data.data instanceof Array) {
                            let agentKey = Object.fromEntries(new URLSearchParams(call.apiUri.split('?')[1])).agentKey
                            // 新建实体
                            test(res.data.data, agentKey)

                        }

                    } else {
                        message.error('操作失败')
                        removeSelected()
                    }

                }

            } catch (err) {
                console.log(err)
            }
        }
    }


}
const agentKeyID = ref('')
const test = async (data, agentKey) => {
    for (const item of data) {
        // let id,key
        await getAgentByAgentId({
            agentId: item
        }).then(res => {
            if (res.data.agentKey == agentKey) {
                //父级id
                agentKeyID.value = item
            }
        })

    }
    clickAddExample(agentKeyID.value)

}

//信息框值
let div = ref([])

//指令信息
const selectButton = ref([])
//点击添加输入框
const addInput = async (item, index) => {
    if (instructList.value) {
        selectButton.value = showSelectedButton.value
        //输入框置空替换值
        showSelectedButton.value = []
        isVisAction.value = true
        //刷新值
        selectButtonData.value = []
        for (const element of selectButton.value) {
            const res = await getInstructById(element.value);
            if (res.code == 200) {
                selectButtonData.value.push({
                    name: res.data.name,
                    nameI18n: res.data.nameI18n,
                    vardefs: res.data.vardefs,  //input
                    subUris: res.data.subUris,  //selet
                });
            }
        }
    }
}

//删除已选中的指令
const removeSelected = () => {
    showSelectedButton.value.length = 0
    selectButton.value.length = 0
    selectButtonData.value.length = 0
    isShowSvg.value = true
    isShowCard.value = false
    instructList.value.length = 0
    agentId.value = ''
    paramItem.value = []
    getRootList()
}

//输入框选择事件
const checkAndNext = async (item, index) => {
    if (item.value == 1 && openScenarios.value) {
        message.error('已存在打开的想定！请先关闭想定！')
        isShowCard.value = false
        return
    }

    if (item.name == "Close") {
        Modal.confirm({
            title: () => '确认要关闭当前想定吗?',
            onOk () {
                changeSysOfSysStatus(openScenarios.value, 0)
                //   changeSysOfSysStatus("sostep_223722024464908288",0)
                removeSelected()
                return
            },
            onCancel () { },
        });
    }
    else {
        await getChildrenList(item)
        showSelectedButton.value.push(item)
        if (showSelectedButton.value.length == 3) {
            isShowCard.value = false
        }
        isShowSvg.value = false
    }
}

//jsonParams数据
let jsonParams = ref([])
//请求的所有数据
let ContentData = ref([])
//select获取焦点加载url
const itemFocus = async (data, index) => {
    jsonParams.value = []

    // 遍历 jsonParams 中的每个对象
    for (let index = 0; index < data.pathParams.length; index++) {
        const item = data.pathParams[index];
        // 获取对象的键
        const key = item.pathParam;
        // 获取对象的值
        const value = item.pathParamPointer;
        // 构造新的对象，并添加到 convertedData 数组中
        jsonParams.value.push({ key, value });
    }
    jsonParams.value.push({
        key: 'simulationId',
        value: openScenarios.value
    })
    let prefix = getPrefix(data.pathParams[0].pathParamPointer)
    prefix = prefix.split('.');
    //判断url是否存在$
    const regex = /\$/g;
    const hasVariable = regex.test(data.subUri);
    if (hasVariable) {
        data.subUri = replaceTemplate(data.subUri, selectById.value)
    }
    // 发送请求
    const res = await axios({
        method: data.httpType,
        url: data.subUri,
    });
    const dataValue = prefix.reduce((obj, key) => obj[key], res.data);
    if (res.data.code == 200) {
        ContentData.value = res.data

        //目的:存储res.data数据
        ResData.value = res.data.data
        //请求地址
        ResDataUrl.value = data.subUri

        data.options = dataValue.map((item, index) => {
            // console.log(jsonParams.value)
            const lastSegment = jsonParams.value[0].value.split('/').pop().replace(/"/g, '');

            // 使用动态属性访问获取item对象中lastSegment对应的值
            const labelValue = item[lastSegment];
            //添加当前想定id

            return {
                label: labelValue,
                value: index,
                name: item
            };
        });

    }



}

//res路径拼接
function getPrefix (path) {
    const parts = path.split('/');

    let prefix = ''; // 添加一个 . 在最前面
    for (let i = 0; i < parts.length; i++) {
        if (parts[i].includes('$')) {
            break;
        }
        prefix += parts[i] + '.';
    }

    return prefix.slice(0, -1);
}

//data.subUri路径拼接
function replaceTemplate (template, data) {
    //   let url = JSON.stringify(template);
    let url = template
    data.forEach(item => {
        item.forEach(event => {
            const regexp = new RegExp(`\\$${event.key}`, 'g');
            url = url.replace(regexp, event.value);

        })

    });

    return url;
}



// 选择框改变时调用的函数
const handleSelectChange = async (event) => {

    //选择res.data中的值
    ResDataIndex.value = event

    jsonParams.value = jsonParams.value.map(paramObj => {
        // 只修改 value 值
        const key = paramObj.key;
        // const key = Object.keys(paramObj)[0];
        const value = paramObj.value;
        const newValue = value.replace(/\$i/g, event);
        console.log({ key, value: newValue })
        return { key, value: newValue };
    });

    // console.log(ContentData.value, 'ContentData.value')
    // console.log(jsonParams.value, 'jsonParams.value')


    let res = await getInstructByParam(paramItem.value)
    if (res.code == 200) {
        //请求数据拼接参数
        // let response =  res.data

        jsonParams.value.forEach(param => {
            if (param.key != 'simulationId') {
                const key = param.key;
                const pathArr = param.value.split('/');
                const result = getNestedObject(ContentData.value, pathArr);
                param.value = result;
            }

        });

        try {
            let res = await getInstructByParam(paramItem.value)
            if (res.code == 200) {
                //请求数据拼接参数
                dataAplicInput(res.data, jsonParams.value)
                selectById.value.push(jsonParams.value)
            }
        } catch (e) {
            message.error(e)
        }


    } else {
        message.error("操作失败")
    }

};

//替换对应k的value数据
function getNestedObject (nestedObj, pathArr) {
    return pathArr.reduce((obj, key) =>
        (obj && obj[key] !== 'undefined') ? obj[key] : undefined, nestedObj);
}

//select参数替换后
const ParamResponse = ref({})

//用于存储输入值的数组
const inputValues = ref([])
//input参数替换
const handleSelectInput = async (key, value) => {
    const existingItemIndex = inputValues.value.findIndex(item => item.key === key);
    if (existingItemIndex !== -1) {
        // 如果已存在，更新值
        inputValues.value[existingItemIndex].value = value;
    } else {
        // 否则添加新项
        inputValues.value.push({ key, value });
    }

    try {
        let res = await getInstructByParam(paramItem.value)
        if (res.code == 200) {
            //请求数据拼接参数
            dataAplicInput(res.data, inputValues.value)
        }
    } catch (e) {
        message.error(e)
    }

}

const dataAplicInput = (response, data) => {
    ParamResponse.value = {}
    response.apiCalls.forEach(call => {
        if (call.apiUri) {
            let uri = JSON.stringify(call.apiUri);
            data.forEach(item => {
                const regex = new RegExp(`\\$${item.key}`, 'g');
                uri = uri.replace(regex, item.value);
            });
            call.apiUri = JSON.parse(uri);
        }
        if (call.objParam) {
            // 将 objParam 转换为字符串
            let objParamString = JSON.stringify(call.objParam);
            // 遍历数据，替换匹配的键值

            data.forEach(item => {
                const regex = new RegExp(`\\$${item.key}`, 'g');
                objParamString = objParamString.replace(regex, item.value);

            });

            // 将替换后的字符串转换回 JSON 格式，并更新 objParam
            call.objParam = JSON.parse(objParamString);
            if (call.objParam.simulationOpStatus == 0) {
                call.objParam.simulationOpStatus = 1
            }

        }
    });

    ParamResponse.value = response
}


</script>

<style lang="scss">
* {
    box-sizing: border-box;
}

// .rightBottom {
//     position: absolute;
//     bottom: 1.25rem;
//     right: 2rem;
//     user-select: none;
// }

// .selectDiv {
//     width: 45rem;
//     padding: 5px;
//     border: 1px solid rgba(255, 255, 255, 0.6);
//     background-color: rgba(0, 0, 0, 0.5);
//     border-radius: 8px 0 0 8px;
//     color: #fff;
//     margin-right: 12px;
// }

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

.selectDiv .ant-popconfirm .ant-popconfirm-message {
    color: #fff !important;
}

.sendClass {
    display: flex;
    align-items: center;
    justify-content: end;
    border: 1px solid rgba(255, 255, 255, 0.5);
    border-left: 0;
    padding-right: 0.5625rem;
    border-radius: 0 8px 8px 0;
    background: rgba(0, 0, 0, 0.5);
}

.ant-popconfirm .ant-popconfirm-message-title {
    color: #fff !important;
}


//   .ant-input::placeholder{
//       color: #ccc !important;
//   }
// .ant-popconfirm .ant-popconfirm-message {
//     color: #fff !important;
// }


.ant-table-wrapper .ant-table-thead>tr>th:not(:last-child):not(.ant-table-selection-column):not(.ant-table-row-expand-icon-cell):not([colspan])::before,
.ant-table-wrapper .ant-table-thead>tr>td:not(:last-child):not(.ant-table-selection-column):not(.ant-table-row-expand-icon-cell):not([colspan])::before {
    background: none !important;
}

.selectDiv .vertical-align {
    display: flex;
    flex-direction: column;
    align-items: flex-start;
}

.ant-col-22 {
    display: block;
    flex: 0 0 91.66666666666666%;
    // flex: 0 !important;
    max-width: 91.66666666666666%;
}
</style>
