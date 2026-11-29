<template>
    <div></div>
    <!-- <a-drawer v-model:open="showPointHeightEdit" :mask='false' class="configDrawer" width="600" placement="right">
        <a-table :columns="columns" :data-source="checkPatternWaypoint.waypoints[0].wps" class="table" :pagination="false">
            <template v-slot:bodyCell="{ column, record, index }">
                <template v-if="column.key === 'latitude'">
                    <a-input-number @blur="changeWayPointLine(2, record.wpsCore[1].toFixed(7), index)" :min="-90" :max="90" :controls="false" style="width: 90%;" v-model:value="record.wpsCore[1]" />
                    <span> °</span>
                </template>
<template v-else-if="column.key === 'height'">
                    <a-input-number  :min="-3000" @blur="changeWayPointLine(3, record.wpsCore[2], index)" style="width: 85%;" :controls="false" v-model:value="record.wpsCore[2]" />
                    <span> m</span>
                </template>
<template v-else-if="column.key === 'longitude'">
                    <a-input-number @blur="changeWayPointLine(1, record.wpsCore[0].toFixed(7), index)" :min="-180" :max="180" :controls="false" style="width: 90%;" v-model:value="record.wpsCore[0]" />
                    <span> °</span>
                </template>    
<template v-else-if="column.key === 'index'">
                    <span>{{ index+1 }}</span>
                </template>
</template>
</a-table>
</a-drawer> -->
    <div class="instanceDiv" v-show="isShowInstanceTree" ref="instanceTree">
        <CloseOutlined style="margin-bottom: 5px;cursor: pointer;" @click="closeInstance" />
        <a-tree v-model:expandedKeys="expandedKeys" :tree-data="instanceTreeList">
            <template #title="{ key: treeKey, title }">
                <div style="display: flex;align-items: center;">
                    <img :src="getChildCount(instanceTreeList, treeKey)" alt="icon" style="width: 20px; height: 20px;" />
                    <div style="padding-left: 5px;">{{ title }}</div>
                </div>
            </template>
        </a-tree>
    </div>
</template>

<script setup>
import { ref, onMounted, watch, toRefs, defineExpose, defineEmits } from "vue"
import Draw from '/public/js/drawMap.js';//地图绘制
import { getAgentByAgentId, getPatternByAgentId, updateWayPoint, getAgentInstByParentId } from '../../utils/cesium.js'
import { message } from 'ant-design-vue';
// import mapGeojsonTree from "../mapGeojsonTree.vue";
import { useStore } from 'vuex';
import deepCopy from '/public/js/deepCopy.js';
import { CloseOutlined } from '@ant-design/icons-vue';

const store = useStore(); // 获取 Vuex store 实例
watch(() => store.getters.getheartBeat, (newValue) => {
    // console.log(newValue,'心跳')
    newValue === 'OPEN' ? heartbeat.value = true : heartbeat.value = false
})

const props = defineProps({
    checkInitChildrenModel: {
        type: Array,
        default: () => []
    }
});
let draw
let isShowGeojsonData = ref([])
let runPatternData = ref({})
let checkPatternWaypoint = ref(null)
let selectEntityAgentId = ref('')
let pointLabelPrimitive
let instanceTree = ref(null)
let fllowDialog = {
    icon: '',
    insNum: '',
    label: ''
}
let agentId = ref('')
let checkWayPointData = ref({
    wpsCore: []
})
let checkLinePointIndex = ref('')
let checkInitChildrenModel = toRefs(props).checkInitChildrenModel
const emit = defineEmits('getDrawWayPointValue')
let isDraw = ref(false)
let primitiveModel = store.getters.getPrimitiveModel
let instanceTreeList = ref([])
let expandedKeys = ref([])
let isShowInstanceTree = ref(false)
let priCheckModelId = null

onMounted(() => {
    window.$viewer.scene.preRender.addEventListener(updateDivPosition);
    // watchCesiumClick()
})

const getChildCount = (data, key) => {
    let icon
    const traverse = (items) => {
        for (const item of items) {
            if (item.key === key) {
                icon = item.icon
            } else if (item.children) {
                traverse(item.children);
            }
        }
    };
    traverse(data);
    return icon;
}

//点击开始绘制
const showCheckMap = (type, name, direction,item) => {
    draw = null
    isDraw.value = true
    // isShowClear.value = true
    agentId.value = name
    if (type === 'point') {
        if (direction === 0) {
            draw = new Draw(window.$viewer, pointFunction, name)  //viewer 初始化的cesium对象
            // 传递完整的动作信息，包括动作的唯一标识符
            draw.drawPoint(name, 'action', item.varNameI18n, item.actionInfo || item)//绘制点
        } else {
            draw = new Draw(window.$viewer, drawPointCallback)  //viewer 初始化的cesium对象
            draw.drawPoint(name)//绘制点
        }
    } else if (type === 'line') {
        if (direction === 0) {
            draw = new Draw(window.$viewer, drawWaypointFunction)  //viewer 初始化的cesium对象
        } else {
            draw = new Draw(window.$viewer, drawCompleteCallback)  //viewer 初始化的cesium对象
        }
        draw.drawLine(name)//绘制线
    } else if (type === 'cricle') {
        draw.drawCircle() //圆形区域
    } else if (type === 'rectangle') {
        draw.drawRectangle()
    } else if (type === 'polygon') {
        draw.drawPlane()
    } else if (type === 'remove') {
        draw.removeEntity()//移除选区  鼠标移动到上面 点击清除
    } else if (type === 'arrow') {
        draw.drawArrow(name, direction)//绘制带方向的箭头
    }
}

const closeInstance = () => {
    isShowInstanceTree.value = false
    instanceTreeList.value = []
    priCheckModelId = null
}

//绘制单个点不做实例偏移的回调函数
const pointFunction = (lineData) => {
    emit('getDrawWayPointValue', lineData.point, 'point')
}

let heartbeat = ref(false)
// 定义节流函数
function throttle (func, delay) {
    let lastCall = 0;
    return function (...args) {
        const now = new Date().getTime();
        if (now - lastCall >= delay) {
            lastCall = now;
            return func(...args);
        }
    };
}
let colors = Cesium.Color.WHITE;
// 使用节流函数包装 message.info
const throttledMessageInfo = throttle(() => {
    message.info('双击后可拖拽移动位置');
}, 1000);

//初始化实例树详情
const initDialogInstance = (id) => {
    id = id.split('dialogPosition')[0]
    getAgentInstByParentId({
        agentParentId: id
    }).then(async res => {
        if (res.code === 200) {
            for (const item of res.data) {
                //如果instanceTreeList.value中没有这个实例的数据则添加进去
                let index = instanceTreeList.value[0].children.findIndex(ins => ins.key === item.agentId)
                if (index === -1) {
                    let icon = await getModelUrlForIconUrl(item.modelUrlSlim)
                    instanceTreeList.value[0].children.push({
                        title: item.agentName,
                        key: item.agentId,
                        data: item,
                        slot: 'icon',
                        icon: icon,
                    })
                }
            }
        } else {
            message.error(res.message)
        }
    })
}

// 从三维模型库中获取到JB
const getModelUrlForIconUrl = async (model) => {
    let modelSlim = store.getters.getModelUrlList.filter(item => {
        return item.sig === model;
    });
    if (modelSlim[0].mapIconUrl) {
        return modelSlim[0].mapIconUrl.url
    } else {
        return "/public/img/undefined.png"
    }
}

//监听cesium中的点击事件
const watchCesiumClick = () => {
    let selectedPoint = null;
    let isEditing = false;
    let modelEntity
    let childEntity = []
    let moveMouse
    let primitiveLinePointIndex
    const handler = new Cesium.ScreenSpaceEventHandler(window.$viewer.scene.canvas);
    handler.setInputAction(async (movement) => {
        const pickedObject = window.$viewer.scene.pick(movement.position);
        if (!pickedObject) {
            return
        }
        if(pickedObject.id.id) {
            return
        }
        if (pickedObject.id.endsWith('insNum')) {
            selectedPoint = pickedObject.primitive
        }
        if (heartbeat.value) {
            // message.warning('仿真运行中，无法编辑！')
            return
        }
        if (isDraw.value) {
            return
        }
        if (isEditing) {
            return
        }

        if (Cesium.defined(pickedObject) && Cesium.defined(pickedObject.id) && (pickedObject.primitive.id || pickedObject.id.point)) {
            let id
            let modelPrimitveEntity
            if (pickedObject.id.id) {
                id = pickedObject.id.id
                modelPrimitveEntity = pickedObject.id
            } else {
                id = pickedObject.id
                modelPrimitveEntity = pickedObject.primitive
            }
            selectedPoint = modelPrimitveEntity;
            //如果selectedPoint.id包含linePointEntity则为航路点则继续，否则return
            if (selectedPoint.id.indexOf('linePointEntity') === -1) {
                return
            } else if (selectedPoint.id.endsWith('label')) {
                //判断selectedPoint.id的结尾是否为label
                return
            }
            throttledMessageInfo();
            let isFirstId = id.split('linePointEntity')
            primitiveLinePointIndex = isFirstId[1]
            selectEntityAgentId.value = isFirstId[0]
            pointLabelPrimitive = primitiveModel.get(id + 'label')
            fllowDialog.icon = primitiveModel.get(isFirstId[0] + 'dialogPosition' + '_icon')
            fllowDialog.insNum = primitiveModel.get(isFirstId[0] + 'dialogPosition' + '_insNum')
            fllowDialog.label = primitiveModel.get(isFirstId[0] + 'dialogPosition')
            if (isFirstId[1] === 0) {
                let modelList = store.getters.getPrimitiveModel
                modelEntity = modelList.get(isFirstId[0])
                let res = await getAgentInstByParentId({ agentParentId: isFirstId[0] })
                //循环res.data获取agentId，并存储进childEntity
                res.data.forEach(item => {
                    let childE = modelList.get(item.agentId)
                    childEntity.push(childE)
                });
            } else {
                modelEntity = null
            }
            let index = id.indexOf('linePointEntity');
            if (index !== -1) {
                agentId.value = id.substring(0, index);
                checkLinePointIndex.value = id.substring(index + "linePointEntity".length);
            }
            throttledGetRunStyleByAgentId();
            let _position
            if (selectedPoint.position) {
                if (selectedPoint._collection) {
                    _position = selectedPoint.position;
                } else {
                    _position = selectedPoint.position.getValue(Cesium.JulianDate.now());
                }
            } else {
                // 获取模型的世界坐标矩阵
                const modelMatrix = selectedPoint.modelMatrix;
                // 获取模型的世界坐标
                _position = Cesium.Matrix4.getTranslation(modelMatrix, new Cesium.Cartesian3());
            }
        }
    }, Cesium.ScreenSpaceEventType.LEFT_CLICK);
    // 双击事件
    handler.setInputAction(async (movement) => {
        if (!selectedPoint) {
            return
        }
        if (!selectedPoint.position) {
            return
        }
        if (isDraw.value) {
            return
        }
        const pickedObject = window.$viewer.scene.pick(movement.position);
        if (!pickedObject) {
            return
        }
        //判断selectedPoint.id包含linePointEntity则为航路点
        if (selectedPoint.id.indexOf('linePointEntity') === -1) {
            //如果selectedPoint.id以insNum结尾则为数量则显示详情
            if (selectedPoint.id.endsWith('insNum')) {
                instanceTreeList.value = []
                expandedKeys.value = []
                let insList = store.getters.getInitInstance
                let insId = selectedPoint.id.split('dialogPosition')[0]
                let insDetails = insList.get(insId)
                priCheckModelId = insId
                //如果instanceTreeList.value中没有这个实例的数据则添加进去
                let index = instanceTreeList.value.findIndex(item => item.key === insId)
                if (index === -1) {
                    let icon = await getModelUrlForIconUrl(insDetails.modelUrlSlim)
                    instanceTreeList.value.push({
                        title: insDetails.agentName,
                        key: insId,
                        data: insDetails,
                        icon: icon,
                        children: [],
                        slot: 'icon'
                    })
                }
                expandedKeys.value = [insId]
                initDialogInstance(selectedPoint.id);
                isShowInstanceTree.value = true
                //获取到鼠标位置，并且把instanceTree这个div的位置设置为鼠标位置
                let x = movement.position.x
                let y = movement.position.y
                instanceTree.value.style.left = x + 'px'
                instanceTree.value.style.top = y - 130 + 'px'
                instanceTree.value.style.color = 'white'
            } else {
                return
            }
        } else {
            if (Cesium.defined(pickedObject) && Cesium.defined(pickedObject.id)) {
                // 自定义鼠标图标
                const customCursorImageUrl = '/public/img/icon/mouseEdit.svg';
                const customCursor = `url(${customCursorImageUrl}) 2 2, auto`;
                const canvas = window.$viewer.scene.canvas;
                canvas.style.cursor = customCursor; // 设置自定义鼠标图标
                if (moveMouse) {
                    window.$viewer.entities.remove(moveMouse);
                }
                moveMouse = window.$viewer.entities.add({
                    position: pickedObject.id.position,
                    label: {
                        text: '双击编辑，右键结束并保存',
                        font: "14px 微软雅黑",
                        color: Cesium.Color.AZURE,
                        outline: true,
                        outlineColor: Cesium.Color.BLACK,
                        outlineWidth: 3,
                        showBackground: true,
                        horizontalOrigin: Cesium.HorizontalOrigin.CENTER,
                        verticalOrigin: Cesium.VerticalOrigin.BOTTOM,
                        pixelOffset: new Cesium.Cartesian2(-10, -10), // 偏移量
                        disableDepthTestDistance: Number.POSITIVE_INFINITY
                    }
                });
                isEditing = true;
                // 保存被选中的面
                // selectedPolygon = pickedObject.id;
            }
        }
    }, Cesium.ScreenSpaceEventType.LEFT_DOUBLE_CLICK);
    //移动事件
    handler.setInputAction(async (movement) => {
        if (isDraw.value) {
            return
        }
        if (isEditing) {
            // 计算鼠标移动的距离
            const ray = window.$viewer.camera.getPickRay(movement.endPosition);
            const cartesian = window.$viewer.scene.globe.pick(ray, window.$viewer.scene);
            const pickedObject = window.$viewer.scene.pick(movement.endPosition);
            // let lineData
            // let isFirstId
            if (pickedObject) {
                if (!pickedObject.id) {
                    return
                }
                // if (pickedObject.id.id) {
                //     isFirstId = pickedObject.id.id.split('linePointEntity')
                // } else {
                //     isFirstId = pickedObject.id.split('linePointEntity')
                // }
                // lineData = window.$viewer.entities.getById(isFirstId[0] + 'lineEntity')
            }
            if (cartesian) {
                if (!selectedPoint.position) {
                    return
                }
                // 获取选中点的原始高度
                // selectedPolygon.position = cartesian;
                let position
                if (selectedPoint._collection) {
                    position = selectedPoint.position;
                } else {
                    position = selectedPoint.position.getValue(Cesium.JulianDate.now());
                }
                const newCartographic = Cesium.Cartographic.fromCartesian(cartesian);
                const positionCartographic = Cesium.Cartographic.fromCartesian(position);
                const longitude = Cesium.Math.toDegrees(positionCartographic.longitude);
                const latitude = Cesium.Math.toDegrees(positionCartographic.latitude);
                let positionHeight = 0;
                if (positionCartographic.height > 50) {
                    positionHeight = positionCartographic.height;
                }
                // let height = positionHeight.toFixed(2);
                // 使用原始高度创建新的位置
                const newPointPosition = Cesium.Cartesian3.fromRadians(newCartographic.longitude, newCartographic.latitude, positionHeight);
                selectedPoint.position = newPointPosition;
                if (selectedPoint._collection) {
                    pointLabelPrimitive.position = newPointPosition;
                    const lineID = selectEntityAgentId.value + 'lineEntity'
                    let lineEntityPrimitive = await primitiveModel.get(lineID);
                    if(!lineEntityPrimitive) return
                    // 删除原lineEntity，并创建新的
                    let primitveLinePosition = lineEntityPrimitive.positions
                    let index = Number(primitiveLinePointIndex)
                    primitveLinePosition[index] = newPointPosition
                    await linePrimitveGroup.remove(lineEntityPrimitive);
                    primitiveModel.delete(lineID);

                    store.commit('REMOVE_PrimitiveModel', lineID);
                    store.commit('REMOVE_ModelCampColor', lineID);
                    // setTimeout(() => {
                        // 创建新的 Primitive 实例
                        let polyline = linePrimitveGroup.add({
                            positions: primitveLinePosition,
                            width: 2.0,
                            material: Cesium.Material.fromType('Color', {
                                color: colors
                            }),
                            id: lineID
                        });
                        store.commit('SET_PrimitiveModel', { key: lineID, value: polyline });
                    // }, 100);
                }
                // 如果模型实体存在那么也需要更新模型的位置
                if (modelEntity) {
                    let hpr = new Cesium.HeadingPitchRoll(40, Cesium.Math.toRadians(90), 0); // 旋转90度
                    const orientation = Cesium.Transforms.headingPitchRollToFixedFrame(newPointPosition, hpr);
                    modelEntity.modelMatrix = orientation;
                    fllowDialog.icon.position = newPointPosition
                    fllowDialog.label.position = newPointPosition
                    if(fllowDialog.insNum) {
                        fllowDialog.insNum.position = newPointPosition
                    }
                    if (childEntity.length > 0) {
                        childEntity.forEach((child) => {
                            child.modelMatrix = orientation;
                            // let icon = primitiveModel.get(child.id + 'dialogPosition' + '_icon')
                            // let label = primitiveModel.get(child.id + 'dialogPosition')
                            // if(icon){
                            //     icon.position = newPointPosition
                            //     label.position = newPointPosition
                            // }
                        });
                    }
                }

                checkWayPointData.value.wpsCore[0] = longitude
                checkWayPointData.value.wpsCore[1] = latitude
                checkWayPointData.value.wpsCore[2] = 0
                // 更新 Polyline 的位置
                // lineEntity.polyline.positions = new Cesium.CallbackProperty(() => {
                //     return [Cesium.Cartesian3.fromRadians(newCartographic.longitude, newCartographic.latitude, 0), linPos];
                // }, false);
                if (moveMouse) {
                    moveMouse.position = newPointPosition
                } else {
                    moveMouse = window.$viewer.entities.add({
                        position: newPointPosition,
                        label: {
                            text: '双击编辑，右键结束并保存',
                            font: "14px 微软雅黑",
                            color: Cesium.Color.AZURE,
                            outline: true,
                            outlineColor: Cesium.Color.BLACK,
                            outlineWidth: 3,
                            showBackground: true,
                            horizontalOrigin: Cesium.HorizontalOrigin.CENTER,
                            verticalOrigin: Cesium.VerticalOrigin.BOTTOM,
                            pixelOffset: new Cesium.Cartesian2(-10, -10), // 偏移量
                            disableDepthTestDistance: Number.POSITIVE_INFINITY
                        }
                    });
                }
            }
        }
        // else{
        //   const pickedObject =  window.$viewer.scene.pick(movement.endPosition);
        //   if (Cesium.defined(pickedObject) && Cesium.defined(pickedObject.id)) {
        //     // 当实体是 Entity 并且具有 point 属性时显示手型光标
        //     window.$viewer.scene.canvas.style.cursor = "pointer";
        //   } else {
        //       // 恢复默认光标
        //       window.$viewer.scene.canvas.style.cursor = "auto";
        //   }
        // }
    }, Cesium.ScreenSpaceEventType.MOUSE_MOVE);

    // 结束编辑
    handler.setInputAction(() => {
        if (isDraw.value) {
            return
        }
        // if (!showDropdown.value) return;
        // window.$viewer.entities.remove(ellipseEntity);
        // window.$viewer.entities.remove(lineEntity);
        window.$viewer.entities.remove(moveMouse);
        moveMouse = null
        editRunPattern()
        isEditing = false;
        selectedPoint = null
        // 清除自定义鼠标样式及文本提示
        const canvas = window.$viewer.scene.canvas;
        canvas.style.cursor = 'auto';
    }, Cesium.ScreenSpaceEventType.RIGHT_CLICK);

}
let linePrimitveGroup = store.getters.getLinePrimitiveColl
// let primitveLinePosition 

//只绘制航路不显示实体的回调函数
const drawWaypointFunction = (lineData) => {
    emit('getDrawWayPointValue', lineData.line, 'line')
}

//获取到运行样式并且修改样式中的路径后调用修改运行样式的接口
// 原函数已被节流函数替代

// 使用节流函数包装 getRunStyleByAgentId
const throttledGetRunStyleByAgentId = throttle(function () {
    getPatternByAgentId({ agentId: agentId.value, simulationId: store.getters.getopenScenarios }).then(res => {
        if (res.code === 200) {
            if (res.data === '没有查到数据') {
                return
            }
            // 整个运行样式的数据
            runPatternData.value = res.data
            for (const patternItem of res.data.patternAgents) {
                if (patternItem.agentId === agentId.value) {
                    // 选中的对应的实例数据
                    checkPatternWaypoint.value = patternItem
                    isShowGeojsonData.value = deepCopy(store.getters.getGeojsonData)
                    // 查找 isShowGeojsonData.value 中 value 等于 3 的对象的索引
                    const index = isShowGeojsonData.value.findIndex(item => item.value === '3');
                    if (index !== -1) {
                        // 如果找到了符合条件的对象，则替换其 wayTableData 属性
                        isShowGeojsonData.value[index].wayTableData = checkPatternWaypoint.value;
                        isShowGeojsonData.value[index].patternData = runPatternData.value;
                        isShowGeojsonData.value[index].agentId = patternItem.agentId;
                    } else {
                        // 如果没有找到符合条件的对象，则添加新的对象到 isShowGeojsonData.value 中
                        isShowGeojsonData.value.push({
                            name: '路径设置',
                            value: '3',
                            agentId: agentId.value,
                            // viewer: window.$viewer,
                            wayTableData: checkPatternWaypoint.value,
                            patternData: runPatternData.value
                        });
                    }
                    // 提交 mutation 更新 Vuex 中的数据
                    store.commit('SET_GEOJSON_DATA', isShowGeojsonData.value);
                    return
                }
            }
        }
    })
}, 1000); // 500毫秒的节流时间

// 修改路径的接口
const editRunPattern = async () => {
    let pointLineData
    if (runPatternData.value) {
        if (runPatternData.value.patternAgents) {
            for (const patternItem of runPatternData.value.patternAgents) {
                if (patternItem.agentId === agentId.value) {
                    if (checkWayPointData.value.wpsCore.length === 0) {
                        return
                    }
                    patternItem.waypoints[patternItem.waypointsIndexActive].wps[checkLinePointIndex.value].wpsCore[0] = checkWayPointData.value.wpsCore[0].toFixed(7)
                    patternItem.waypoints[patternItem.waypointsIndexActive].wps[checkLinePointIndex.value].wpsCore[1] = checkWayPointData.value.wpsCore[1].toFixed(7)
                    patternItem.waypoints[patternItem.waypointsIndexActive].wps[checkLinePointIndex.value].wpsCore[2] = checkWayPointData.value.wpsCore[2].toFixed(7)
                    pointLineData = {
                        patternSig: runPatternData.value.patternSig,
                        agentId: agentId.value,
                        ...patternItem.waypoints[patternItem.waypointsIndexActive]
                    }
                    break
                }
            }
            await updateWayPoint(pointLineData).then(res => {
                if (res.code === 200) {
                    message.success('修改成功！')
                    // checkWayPointData.value.wpsCore = []
                    // checkLinePointIndex.value = ''
                }
            })
        }

    }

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
// 导入实例选点后的回调函数
const drawPointCallback = (lineData, pointsE) => {
    isDraw.value = false
    if (pointsE) {
        let wayPoiintData = {
            wps: []
        }
        fetchAgentById(agentId.value).then(data => {
            let deltaX = lineData.point[0].position[0] - data.waypoints[0].wps[0].wpsCore[0];
            let deltaY = lineData.point[0].position[1] - data.waypoints[0].wps[0].wpsCore[1];
            store.commit('SET_initInstance', { key: agentId.value, value: data })
            //获取到store.getters.getshowMJBIcon的值，并暂时存储，并赋值为0，10毫秒后再赋值为原来的值
            let showMJBIcon = store.getters.getshowMJBIcon
            store.commit('SET_showMJBIcon', '0');
            setTimeout(() => {
                store.commit('SET_showMJBIcon', showMJBIcon);
            }, 10);
            // 应用偏移量到整条线的每个点
            let num = 0
            let pointELine = [pointsE]
            let newLineCoords = data.waypoints[0].wps.map(point => {
                let wps = [
                    point.wpsCore[0] + deltaX,
                    point.wpsCore[1] + deltaY,
                    point.wpsCore[2],
                    1,
                    num,
                ]
                num += 10
                wayPoiintData.wps.push({
                    "wpsCore": wps,
                    "pitch": 0,
                    "roll": 0,
                    "speed": 0,
                    "useExt": 0,
                    "yaw": 0,
                    "yawEx": 0
                })
                return wps;
            });

            // let cartesianArray = newLineCoords.map(coords => {
            //     return Cesium.Cartesian3.fromDegrees(coords[0], coords[1], coords[2]);
            // });
            let pos = Cesium.Cartesian3.fromDegrees(newLineCoords[0][0], newLineCoords[0][1], newLineCoords[0][2])
            pointsE.position = pos
            checkInitChildrenModel.value.forEach(async childModel => {
                // let hpr = new Cesium.HeadingPitchRoll(Cesium.Math.toRadians(120),  Cesium.Math.toRadians(90),0); // 旋转90度
                let hpr = new Cesium.HeadingPitchRoll(40, Cesium.Math.toRadians(90), 0); // 旋转90度
                // let orientation = Cesium.Transforms.headingPitchRollQuaternion(pos, hpr);
                let orientation = Cesium.Transforms.headingPitchRollToFixedFrame(pos, hpr);
                const model = window.$viewer.scene.primitives.add(
                    await Cesium.Model.fromGltfAsync({
                        url: childModel.modelUrl,
                        id: childModel.agentId,
                        name: 'agentKeyModel',
                        modelMatrix: orientation,
                        minimumPixelSize: 12,
                        maximumScale: 20000,
                    })
                );
                store.commit('SET_PrimitiveModel', { key: childModel.agentId, value: model })
            });

            // 为每个点添加一个点实体
            newLineCoords.slice(1).forEach((coords, index) => {
                let pointE = window.$viewer.entities.add({
                    name: 'agentKeyModel',
                    id: agentId.value + 'linePointEntity' + (index + 1),
                    position: Cesium.Cartesian3.fromDegrees(coords[0], coords[1], coords[2]),
                    point: {
                        pixelSize: 8,
                        color: Cesium.Color.BLUE
                    }
                });
                // 添加标签显示编号
                let label = window.$viewer.entities.add({
                    position: pointE.position.getValue(Cesium.JulianDate.now()),
                    name: 'agentKeyModel',
                    id: agentId.value + 'linePointEntity' + (index + 1) + 'label',
                    label: {
                        text: (index + 2) + '', // 使用索引作为编号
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
                    return pointE.position.getValue(Cesium.JulianDate.now());
                }, false);
                pointELine.push(pointE)
            });

            // 添加新的线条
            window.$viewer.entities.add({
                name: 'agentKeyModel',
                id: agentId.value + 'lineEntity',
                polyline: {
                    positions: new Cesium.CallbackProperty(() => {
                        return pointELine.map(point => point.position.getValue(Cesium.JulianDate.now()));
                    }, false),
                    width: 2,
                    material: Cesium.Color.WHITE
                }
            });
            emit('getDrawWayPointValue', wayPoiintData)
        })
    }
}

// 定义绘制线完成回调函数
const drawCompleteCallback = (lineData) => {
    isDraw.value = false
    if (lineData.line.length > 0) {
        let wayPoiintData = {
            wps: []
        }
        for (const lineItem of lineData.line[0].positions) {
            wayPoiintData.wps.push({
                "wpsCore": lineItem,
                "pitch": 0,
                "roll": 0,
                "speed": 0,
                "useExt": 0,
                "yaw": 0,
                "yawEx": 0
            })
        }
        for (let index = 0; index < wayPoiintData.wps.length; index++) {
            const element = wayPoiintData.wps[index];
            element.longitude = element.wpsCore[0].toFixed(7)
            element.latitude = element.wpsCore[1].toFixed(7)
            element.height = element.wpsCore[2]
            element.pointReferenceHei = 1
            if (index === 0) {
                element.number = 0
            } else {
                element.number = wayPoiintData.wps[index - 1].number + 10
            }
        }
        let pos = Cesium.Cartesian3.fromDegrees(Number(wayPoiintData.wps[0].longitude), Number(wayPoiintData.wps[0].latitude), wayPoiintData.wps[0].height);
        checkInitChildrenModel.value.forEach(async childModel => {
            let hpr = new Cesium.HeadingPitchRoll(Cesium.Math.toRadians(120), Cesium.Math.toRadians(90), 0); // 旋转90度
            let orientation = Cesium.Transforms.headingPitchRollToFixedFrame(pos, hpr);
            const model = window.$viewer.scene.primitives.add(
                await Cesium.Model.fromGltfAsync({
                    url: childModel.modelUrl,
                    id: childModel.agentId,
                    name: 'agentKeyModel',
                    modelMatrix: orientation,
                    minimumPixelSize: 12,
                    maximumScale: 20000,
                })
            );
            store.commit('SET_PrimitiveModel', { key: childModel.agentId, value: model })
        });
        emit('getDrawWayPointValue', wayPoiintData)
        // }
    }

};

//让instanceDiv在拖拽地图时跟随对应的实例改变位置
const updateDivPosition = () => {
  if (!priCheckModelId || !instanceTree.value) return;

  // 获取模型的世界坐标矩阵
  const priCheckModel = primitiveModel.get(priCheckModelId);
  const modelMatrix = priCheckModel.modelMatrix;

  // 获取模型的世界坐标
  const position = Cesium.Matrix4.getTranslation(modelMatrix, new Cesium.Cartesian3());

  // 将世界坐标转换为地理坐标（经纬度）
  const canvasPosition = window.$viewer.scene.cartesianToCanvasCoordinates(position);

  if (Cesium.defined(canvasPosition)) {
    const canvasWidth = window.$viewer.canvas.clientWidth;
    const canvasHeight = window.$viewer.canvas.clientHeight;

    // 检查是否超出地图边界
    const isOutOfBounds = (
      canvasPosition.x < 0 ||
      canvasPosition.x > canvasWidth ||
      canvasPosition.y < 0 ||
      canvasPosition.y > canvasHeight
    );

    if (isOutOfBounds) {
      isShowInstanceTree.value = false;
    } else {
      isShowInstanceTree.value = true;
      instanceTree.value.style.left = `${canvasPosition.x + 45}px`;
      instanceTree.value.style.top = `${canvasPosition.y - 125}px`;
    }
  }
};

defineExpose({
    showCheckMap,
    // 其他你想要暴露的方法
});
</script>

<style>
.default-cursor {
    cursor: default;
}

.custom-cursor {
    cursor: url('/public/img/icon/mouseEdit.svg')2 2, auto;
}

.ant-tree {
    color: white;
    background: none;
}

.instanceDiv {
    padding: 10px;
    position: absolute;
    max-height: 200px;
    background-color: rgba(0, 0, 0, 0.5);
    border-radius: 5px;
    text-align: right;
}
</style>