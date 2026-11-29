<template>
  <div style="display: flex;gap: 10px;align-items: center;" class="cesium-edit-mode-button">
    <!-- 编辑按钮 -->
    <button 
      v-if="!isEditMode"
      @click="toggleEditMode" 
      class="daisy-btn daisy-btn-sm daisy-btn-circle daisy-btn-ghost" 
      title="编辑位置"
    >
      <i class="fa-solid fa-pencil"></i>
    </button>
    
    <!-- 使用DaisyUI tooltip而非dropdown，显示确认和取消按钮 -->
    <div v-if="isEditMode" class="edit-confirm-popup">
      <button class="daisy-btn daisy-btn-sm daisy-btn-circle daisy-btn-ghost">
        <i class="fa-solid fa-check"></i>
      </button>
      <div class="edit-confirm-content">
        <div class="p-2 text-sm font-medium">是否保存编辑的位置？</div>
        <div class="flex justify-between gap-2 p-2">
          <button @click="saveEdit" class="daisy-btn daisy-btn-sm daisy-btn-primary flex-1">保存</button>
          <button @click="cancelEdit" class="daisy-btn daisy-btn-sm daisy-btn-ghost flex-1">取消</button>
        </div>
      </div>
    </div>
    
    <!-- 删除按钮 -->
    <button 
      v-if="selectedPoint" 
      @click="deleteSelected" 
      class="daisy-btn daisy-btn-sm daisy-btn-circle daisy-btn-ghost daisy-btn-error" 
      style="margin-left: 5px;"
    >
      <i class="fa-solid fa-trash"></i>
    </button>
  </div>
</template>

<script setup>
import { ref, onUnmounted, watch } from 'vue';
import { message } from 'ant-design-vue';
import { useStore } from 'vuex';
import { createLabel, createPoint } from '../../assets/js/cesiumCreateAgent.js';
import { getPatternByAgentId, updateWayPoint } from '../../utils/cesium.js';
import deepCopy from '/public/js/deepCopy.js';

// 添加节流函数
function throttle (fn, delay) {
  let lastCall = 0;
  return function (...args) {
    const now = Date.now();
    if (now - lastCall < delay) {
      return;
    }
    lastCall = now;
    return fn.apply(this, args);
  }
}

const store = useStore();
const isEditMode = ref(false);
const selectedLine = ref(null);
const selectedPoint = ref(null);
const originalStyles = ref(new Map());
const originalPositions = ref(new Map());
const handler = ref(null);
const midPointEntities = ref([]);

const props = defineProps({
  simulationId: {
    type: String,
    required: true
  }
});

//监听是否在编辑模式下改变了路径
watch(() => store.getters.getEditIsChangeWayPointPath, (newVal) => {
  if(!store.getters.getIsEditMode) {
    return
  }
  if(newVal.length > 0) {
    const primitiveModels = store.getters.getPrimitiveModel;
    
    // 清除中点
    midPointEntities.value.forEach(entity => {
      if(entity.properties.lineId._value.includes(newVal[0])) {
        window.$viewer.entities.remove(entity);
      }
    });

    // 重置所有状态
    selectedPoint.value = null;
    checkPatternWaypoint.value = null;
    selectedLine.value = null;
    isDragging.value = false;
    isDraggingLine.value = false;
    draggedLine.value = null;
    initialMousePosition.value = null;
    initialLinePositions.value = null;
    originalPointHeight.value = 0; // 重置原始高度

    // 重置事件处理器
    if (handler.value) {
      handler.value.destroy();
      handler.value = null;
    }

    let id = newVal[0] + 'lineEntity'
    let line = primitiveModels.get(id);

    // 更新原始位置信息
    if (line && line.positions) {
      originalPositions.value.delete(id);
      originalPositions.value.set(id, [...line.positions]);
      
      originalStyles.value.set(id, {
        width: line.width,
        material: line.material
      });
    }

    // 重新设置样式
    line.material = Cesium.Material.fromType('PolylineDash', {
      color: Cesium.Color.fromCssColorString('#0033A0'),
      dashLength: 8.0
    });

    // 重新添加中点和设置事件处理器
    addMidPoints();
    setupEventHandlers();

    store.commit('SET_editIsChangeWayPointPath', []);
  }
}, {deep: true});

// 切换编辑模式
const toggleEditMode = () => {
  if (!isEditMode.value) {
    // 进入编辑模式
    enterEditMode();
  }
  // 如果已经在编辑模式，点击按钮不做任何操作
  // 用户需要点击确认按钮来保存或取消
};

// 进入编辑模式
const enterEditMode = () => {
  isEditMode.value = true;
  store.commit('SET_isEditMode', isEditMode.value);
  // 将所有线条变为虚线，隐藏模型
  const primitiveModels = store.getters.getPrimitiveModel;
  
  // 保存原始样式并应用编辑模式样式
  primitiveModels.forEach((model, id) => {
    //循环store.getters.getInitInstance找到id对应的instance
    const instance = store.getters.getInitInstance.get(id);
    if(id.includes('dialogPosition_deleteIcon')) {
      model.show = false;
    }
    // 隐藏标牌和标牌文字
    if(id.includes('dialogPosition')) {
      model.show = false;
    }
    if(id.includes('_canvasLabel') || id.includes('_icon')) {
      model.show = false;
    }
    // 在存储的所有的实例中查找有id对应的就证明是实例模型， 则隐藏
    if(instance) {
      model.show = false;
    }
    
    if (id.endsWith('lineEntity')) {
      // 保存原始样式
      if (!originalStyles.value.has(id)) {
        originalStyles.value.set(id, {
          width: model.width,
          material: model.material
        });
      }
      // 保存原始位置
      if (!originalPositions.value.has(id)) {
        originalPositions.value.set(id, [...model.positions]);
      }
      // 应用虚线样式
      model.material = Cesium.Material.fromType('PolylineDash', {
        color: Cesium.Color.fromCssColorString('#0033A0'),
        dashLength: 8.0
      });
    }
  });
  
  // 在每条线的中间添加可点击的大点
  addMidPoints();
  // 设置事件处理器
  setupEventHandlers();
  message.success('已进入编辑模式');
};

// 在线的中间添加可点击的点
const addMidPoints = () => {
  // 清除之前的中点
  clearMidPoints();
  const primitiveModels = store.getters.getPrimitiveModel;
  
  // 处理 primitive 线
  primitiveModels.forEach((model, id) => {
    if (id.endsWith('lineEntity') && model.positions) {
      for (let i = 0; i < model.positions.length - 1; i++) {
        const pos1 = model.positions[i];
        const pos2 = model.positions[i + 1];
        
        // 计算中点位置
        const midPoint = Cesium.Cartesian3.lerp(pos1, pos2, 0.5, new Cesium.Cartesian3());
        
        // 添加中点实体 - 使用加号图片
        const midPointEntity = window.$viewer.entities.add({
          position: midPoint,
          billboard: {
            image: '/img/add.png',
            width: 20,
            height: 20,
            pixelOffset: new Cesium.Cartesian2(0, 0),
            verticalOrigin: Cesium.VerticalOrigin.CENTER,
            horizontalOrigin: Cesium.HorizontalOrigin.CENTER,
            scale: 1.0
          },
          properties: {
            isAddPoint: true,
            lineId: id,
            segmentIndex: i,
            isPrimitive: true
          }
        });
        
        midPointEntities.value.push(midPointEntity);
      }
    }
  });
  
};

// 清除中点
const clearMidPoints = () => {
  midPointEntities.value.forEach(entity => {
    window.$viewer.entities.remove(entity);
  });
  midPointEntities.value = [];
};
// 鼠标移动事件，用于拖拽点
let isDragging = ref(false);
let isDraggingLine = ref(false);
let draggedLine = ref(null);
let initialMousePosition = ref(null);
let initialLinePositions = ref(null);
let originalPointHeight = ref(0); // 存储原始点的高度

const getPointObjectId = (point, isPrimitive) => {
  if (!point) return '';
  if (isPrimitive) {
    return typeof point.id === 'string' ? point.id : '';
  }
  if (typeof point.id === 'string') {
    return point.id;
  }
  if (point.id && typeof point.id.id === 'string') {
    return point.id.id;
  }
  return '';
};

const setPathPointStyle = (point, pixelSize, color) => {
  if (!point) return;
  if (point.point) {
    point.point.pixelSize = pixelSize;
    point.point.color = color;
    return;
  }
  point.pixelSize = pixelSize;
  point.color = color;
};
// 设置事件处理器
const setupEventHandlers = () => {

  // 移除之前的事件处理器
  if (handler.value) {
    handler.value.destroy();
    handler.value = null;
  }
  handler.value = new Cesium.ScreenSpaceEventHandler(window.$viewer.scene.canvas);
  
  // 点击事件
  handler.value.setInputAction((movement) => {
    if (!isEditMode.value) return;
    const pickedObject = window.$viewer.scene.pick(movement.position);
    if (!Cesium.defined(pickedObject)) return;

    // 处理点击中点添加新点
    if (pickedObject.id && pickedObject.id.properties && pickedObject.id.properties.isAddPoint) {
      addNewPoint(pickedObject.id);
      return;
    }
    
    // 处理点击线或点
    if (pickedObject.id) {
      // 点击的是 entity
      if (pickedObject.id.id && typeof pickedObject.id.id === 'string') {
        if (pickedObject.id.id.includes('linePointEntity')&& !pickedObject.id.id.includes('label')) {
          // 点击的是点
          selectPoint(pickedObject.id, false);
          return;
        } else if (pickedObject.id.id.includes('lineEntity')) {
          // 点击的是线
          selectLine(pickedObject.id, false);
          return;
        }
      } else if (typeof pickedObject.id === 'string') {
        // 直接是字符串ID的情况
        if (pickedObject.id.includes('linePointEntity') && !pickedObject.id.includes('label')) {
          // 点击的是点
          selectPoint(pickedObject, true);
          return;
        } else if (pickedObject.id.includes('lineEntity')) {
          // 点击的是线
          selectLine(pickedObject, true);
          return;
        }
      }
    } 
    
    // 处理 primitive
    if (pickedObject.primitive) {
      if (pickedObject.primitive.id && typeof pickedObject.primitive.id === 'string') {
        if (pickedObject.primitive.id.includes('linePointEntity') && !pickedObject.primitive.id.includes('label')) {
          // 点击的是点
          selectPoint(pickedObject.primitive, true);
          return;
        } else if (pickedObject.primitive.id.includes('lineEntity')) {
          // 点击的是线
          selectLine(pickedObject.primitive, true);
          return;
        }
      }
    }
    
    // 处理直接点击 polyline 的情况
    if (pickedObject.id && pickedObject.id.polyline) {
      selectLine(pickedObject.id, false);
      return;
    }
  }, Cesium.ScreenSpaceEventType.LEFT_CLICK);
  
  handler.value.setInputAction((movement) => {
    if (!isEditMode.value) return;
    
    // 检查是否点击在点上
    const pickedObject = window.$viewer.scene.pick(movement.position);
    if (!Cesium.defined(pickedObject)) return;
    
    let isPoint = false;
    let pointId = '';
    let isPrimitive = false;
    
    // 新增: 检查是否为线的变量
    let isLine = false;
    let lineId = '';
    let isLinePrimitive = false;
    
    if (pickedObject.id) {
      // Entity 点
      if (pickedObject.id.id && typeof pickedObject.id.id === 'string' && 
          pickedObject.id.id.includes('linePointEntity') && !pickedObject.id.id.includes('label')) {
        isPoint = true;
        pointId = pickedObject.id.id;
        isPrimitive = false;
      } else if (typeof pickedObject.id === 'string' && 
                pickedObject.id.includes('linePointEntity') && !pickedObject.id.includes('label')) {
        isPoint = true;
        pointId = pickedObject.id;
        isPrimitive = true;
      }
      // 新增: 检测线的代码
      else if (pickedObject.id.id && typeof pickedObject.id.id === 'string' && 
               pickedObject.id.id.includes('lineEntity')) {
        isLine = true;
        lineId = pickedObject.id.id;
        isLinePrimitive = false;
      } else if (typeof pickedObject.id === 'string' && 
                pickedObject.id.includes('lineEntity')) {
        isLine = true;
        lineId = pickedObject.id;
        isLinePrimitive = true;
      } else if (pickedObject.id.polyline) {
        isLine = true;
        lineId = pickedObject.id.id;
        isLinePrimitive = false;
      }
    } else if (pickedObject.primitive) {
      // Primitive 点
      if (pickedObject.primitive.id && typeof pickedObject.primitive.id === 'string' && 
          pickedObject.primitive.id.includes('linePointEntity') && !pickedObject.primitive.id.includes('label')) {
        isPoint = true;
        pointId = pickedObject.primitive.id;
        isPrimitive = true;
      } 
      // 新增: Primitive 线
      else if (pickedObject.primitive.id && typeof pickedObject.primitive.id === 'string' && 
               pickedObject.primitive.id.includes('lineEntity')) {
        isLine = true;
        lineId = pickedObject.primitive.id;
        isLinePrimitive = true;
      }
    }
    
    if (isPoint) {
      // 如果点击的是点，并且已经选中了这个点，则开始拖拽
      if (selectedPoint.value && selectedPoint.value.id === pointId) {
        // 记录原始点的高度
        if (isPrimitive) {
          const point = store.getters.getPrimitiveModel.get(pointId);
          if (point && point.position) {
            const cartographic = Cesium.Cartographic.fromCartesian(point.position);
            originalPointHeight.value = cartographic.height;
          }
        } else {
          const point = window.$viewer.entities.getById(pointId);
          if (point && point.position) {
            const position = point.position.getValue ? point.position.getValue(Cesium.JulianDate.now()) : point.position;
            const cartographic = Cesium.Cartographic.fromCartesian(position);
            originalPointHeight.value = cartographic.height;
          }
        }
        
        // 开始拖拽
        isDragging.value = true;
        // 改变鼠标样式为上下左右箭头的拖拽图标
        window.$viewer.scene.canvas.style.cursor = 'all-scroll';
        
        // 禁用地图拖拽
        window.$viewer.scene.screenSpaceCameraController.enableRotate = false;
        window.$viewer.scene.screenSpaceCameraController.enableTranslate = false;
        window.$viewer.scene.screenSpaceCameraController.enableZoom = false;
        window.$viewer.scene.screenSpaceCameraController.enableTilt = false;
        window.$viewer.scene.screenSpaceCameraController.enableLook = false;
      } else {
        // 如果点击的是点，但没有选中，则选中这个点
        selectPoint({id: pointId}, isPrimitive);
      }
    }else if (isLine) {
      // 如果点击的是线，并且已经选中了这个线，则开始拖拽
      if (selectedLine.value && selectedLine.value.id === lineId) {
        // 开始拖拽线
        isDraggingLine.value = true;
        draggedLine.value = {
          id: lineId,
          isPrimitive: isLinePrimitive
        };
        
        // 记录初始鼠标位置
        initialMousePosition.value = movement.position;
        
        // 记录线的初始位置
        if (isLinePrimitive) {
          const lineModel = store.getters.getPrimitiveModel.get(lineId);
          if (lineModel && lineModel.positions) {
            initialLinePositions.value = [...lineModel.positions];
          }
        } else {
          const lineEntity = window.$viewer.entities.getById(lineId);
          if (lineEntity && lineEntity.polyline) {
            initialLinePositions.value = lineEntity.polyline.positions.getValue(Cesium.JulianDate.now()).slice();
          }
        }
        
        // 改变鼠标样式为移动光标
        window.$viewer.scene.canvas.style.cursor = 'move';
        
        // 禁用地图拖拽
        window.$viewer.scene.screenSpaceCameraController.enableRotate = false;
        window.$viewer.scene.screenSpaceCameraController.enableTranslate = false;
        window.$viewer.scene.screenSpaceCameraController.enableZoom = false;
        window.$viewer.scene.screenSpaceCameraController.enableTilt = false;
        window.$viewer.scene.screenSpaceCameraController.enableLook = false;
      } else {
        // 如果点击的是线，但没有选中，则选中这个线
        selectLine({id: lineId}, isLinePrimitive);
      }
    }
  }, Cesium.ScreenSpaceEventType.LEFT_DOWN);
  
  handler.value.setInputAction((movement) => {
    if(isEditMode.value) {
      if(!isDragging.value && !isDraggingLine.value) {
        const pickedObject = window.$viewer.scene.pick(movement.endPosition);
        let isPoint = false;
        let isLine = false; // 变量检测是否悬停在线上
        if(!pickedObject) {
          window.$viewer.scene.canvas.style.cursor = 'auto';
        } else {
          if (pickedObject.primitive) {
            // Primitive 点
            if (pickedObject.primitive.id && typeof pickedObject.primitive.id === 'string' && 
                pickedObject.primitive.id.includes('linePointEntity') && !pickedObject.primitive.id.includes('label')) {
              isPoint = true;
            }
            // 新增: Primitive 线
            else if (pickedObject.primitive.id && typeof pickedObject.primitive.id === 'string' && 
                     pickedObject.primitive.id.includes('lineEntity')) {
              isLine = true;
            }
          } else if (pickedObject.id) {
            // Entity 点
            if ((pickedObject.id.id && typeof pickedObject.id.id === 'string' && 
                 pickedObject.id.id.includes('linePointEntity') && !pickedObject.id.id.includes('label')) ||
                (typeof pickedObject.id === 'string' && 
                 pickedObject.id.includes('linePointEntity') && !pickedObject.id.includes('label'))) {
              isPoint = true;
            }
            // 新增: Entity 线
            else if ((pickedObject.id.id && typeof pickedObject.id.id === 'string' && 
                     pickedObject.id.id.includes('lineEntity')) ||
                    (typeof pickedObject.id === 'string' && 
                     pickedObject.id.includes('lineEntity')) ||
                    (pickedObject.id.polyline)) {
              isLine = true;
            }
          }
          if (isPoint) {
            // 悬停在点上，显示上下左右箭头
            window.$viewer.scene.canvas.style.cursor = 'all-scroll';
          } else if (isLine) { // 新增: 悬停在线上显示移动光标
            // 悬停在线上，显示移动光标
            window.$viewer.scene.canvas.style.cursor = 'move';
          }
          else{
            // 不在点或线上，恢复默认样式
            window.$viewer.scene.canvas.style.cursor = 'auto';
          }
        }
      }
    }
    
    // 原有的点拖拽移动逻辑
    if (!isEditMode.value || !isDragging.value || !selectedPoint.value) {
      // 新增: 线拖拽移动逻辑 - 独立于点拖拽逻辑
      if (isEditMode.value && isDraggingLine.value && draggedLine.value && initialMousePosition.value && initialLinePositions.value) {
        // 计算鼠标移动的差值
        const currentMousePosition = movement.endPosition;
        
        // 获取初始点和当前点在地球表面的3D位置
        const startRay = window.$viewer.camera.getPickRay(initialMousePosition.value);
        const startPosition = window.$viewer.scene.globe.pick(startRay, window.$viewer.scene);
        
        const currentRay = window.$viewer.camera.getPickRay(currentMousePosition);
        const currentPosition = window.$viewer.scene.globe.pick(currentRay, window.$viewer.scene);
        
        if (!startPosition || !currentPosition) return;
        
        // 计算拖拽的偏移量
        const offset = Cesium.Cartesian3.subtract(currentPosition, startPosition, new Cesium.Cartesian3());
        
        // 获取线的基础ID
        const parts = draggedLine.value.id.split('lineEntity');
        if (!parts || parts.length < 1) return;
        const baseId = parts[0];
        
        if (draggedLine.value.isPrimitive) {
          // 处理 primitive 线
          const lineModel = store.getters.getPrimitiveModel.get(draggedLine.value.id);
          
          if (lineModel && lineModel.positions && initialLinePositions.value) {
            // 计算新的位置
            const newPositions = initialLinePositions.value.map(position => {
              return Cesium.Cartesian3.add(position, offset, new Cesium.Cartesian3());
            });
            
            // 更新线的位置
            lineModel.positions = newPositions;
            
            // 实时更新LeftPanel中的waypoint数据
            updateLeftPanelWaypoints(baseId, newPositions);
            
            // 更新所有相关的点和标签
            for (let i = 0; i < newPositions.length; i++) {
              const pointId = baseId + 'linePointEntity' + i;
              const labelId = pointId + 'label';
              
              const pointEntity = store.getters.getPrimitiveModel.get(pointId);
              const labelEntity = store.getters.getPrimitiveModel.get(labelId);
              
              if (pointEntity) {
                pointEntity.position = newPositions[i];
              }
              
              if (labelEntity) {
                labelEntity.position = newPositions[i];
              }
            }
            
            // 如果有第一个点，更新相关的对话框和模型
            const newFirstPosition = newPositions[0];
            if (newFirstPosition) {
              const dialogEntity = store.getters.getPrimitiveModel.get(baseId + 'dialogPosition');
              const iconEntity = store.getters.getPrimitiveModel.get(baseId + 'dialogPosition_icon');
              const numEntity = store.getters.getPrimitiveModel.get(baseId + 'dialogPosition_insNum');
              const modelEntity = store.getters.getPrimitiveModel.get(baseId);
              let modelRunPattern = runPatternDataMap.get(baseId);
              
              if (dialogEntity) dialogEntity.position = newFirstPosition;
              if (iconEntity) iconEntity.position = newFirstPosition;
              if (numEntity) numEntity.position = newFirstPosition;
              
              if (modelEntity) {
                // 设置模型朝向和位置
                const hpr = new Cesium.HeadingPitchRoll(40, Cesium.Math.toRadians(90), -80);
                const orientation = Cesium.Transforms.headingPitchRollToFixedFrame(newFirstPosition, hpr);
                modelEntity.modelMatrix = orientation;
                modelRunPattern.patternAgents.forEach(item => {
                  if(item.asmParentPath !== item.agentId) {
                    let childAgent = item.asmParentPath.split('/')[1]
                    let childAgentEntity = store.getters.getPrimitiveModel.get(childAgent)
                    if(childAgentEntity) {
                      childAgentEntity.modelMatrix = orientation;
                    }
                  }
                })
              }
            }
          }
        }
        // 更新中点
        clearMidPoints();
        addMidPoints();
      }
      return;
    }
    
    // 原有的点拖拽代码 - 修改为保持原始高度
    const ray = window.$viewer.camera.getPickRay(movement.endPosition);
    if (!ray) return;
    
    // 使用原始高度创建新位置，而不是使用地球表面位置
    const ellipsoid = window.$viewer.scene.globe.ellipsoid;
    // 创建指定高度的椭球面
    const scaledEllipsoid = Cesium.Ellipsoid.fromCartesian3(
      Cesium.Cartesian3.multiplyByScalar(ellipsoid.radii, 
        1.0 + (originalPointHeight.value / ellipsoid.maximumRadius), 
        new Cesium.Cartesian3()
      )
    );
    
    // 计算射线与指定高度椭球面的交点
    const intersection = Cesium.IntersectionTests.rayEllipsoid(ray, scaledEllipsoid);
    let newPosition;
    if (!intersection) {
      // 如果没有交点，使用地球表面位置然后调整高度
      const groundPosition = window.$viewer.scene.globe.pick(ray, window.$viewer.scene);
      if (!groundPosition) return;
      
      const cartographic = Cesium.Cartographic.fromCartesian(groundPosition);
      cartographic.height = originalPointHeight.value;
      newPosition = Cesium.Cartesian3.fromRadians(cartographic.longitude, cartographic.latitude, cartographic.height);
    } else {
      // 使用距离相机最近的交点
      const t = intersection.start > 0 ? intersection.start : intersection.stop;
      newPosition = Cesium.Ray.getPoint(ray, t);
    }
    
    // 保持鼠标样式为上下左右箭头的拖拽图标
    window.$viewer.scene.canvas.style.cursor = 'all-scroll';
    
    // 保留原有点拖拽位置更新逻辑
    // 更新点的位置
    if (selectedPoint.value.isPrimitive) {
      //判断选择的是不是第一个点，如果是第一个点就需要找到军牌的实体，在拖拽移动时同步移动军牌的位置
      let dialogId = selectedPoint.value.id.split('linePointEntity');
      if(dialogId[1] === '0') {
        //找到军牌的实体
        const dialogEntity = store.getters.getPrimitiveModel.get(dialogId[0] + 'dialogPosition');
        const iconEntity = store.getters.getPrimitiveModel.get(dialogId[0] + 'dialogPosition_icon');
        const numEntity = store.getters.getPrimitiveModel.get(dialogId[0] + 'dialogPosition_insNum');
        let modelEntity = store.getters.getPrimitiveModel.get(dialogId[0]);
        
        if(dialogEntity) {
          dialogEntity.position = newPosition;
          iconEntity.position = newPosition;
          if(numEntity) {
            numEntity.position = newPosition;
          }
          let modelRunPattern = runPatternDataMap.get(dialogId[0]);
          
          // 设置模型朝向和位置
          const hpr = new Cesium.HeadingPitchRoll(40, Cesium.Math.toRadians(90), -80); // 旋转90度
          if (newPosition) {
            const orientation = Cesium.Transforms.headingPitchRollToFixedFrame(newPosition, hpr);
            modelEntity.modelMatrix = orientation;
            modelRunPattern.patternAgents.forEach(item => {
              if(item.asmParentPath !== item.agentId) {
                let childAgent = item.asmParentPath.split('/')[1]
                let childAgentEntity = store.getters.getPrimitiveModel.get(childAgent)
                if(childAgentEntity) {
                  childAgentEntity.modelMatrix = orientation;
                }
              }
            })
          }
        }
      }
      // 更新 primitive 点
      const point = store.getters.getPrimitiveModel.get(selectedPoint.value.id);
      if (point) {
        point.position = newPosition;
      }
      
      // 更新标签位置
      const labelId = selectedPoint.value.id + 'label';
      let label = store.getters.getPrimitiveModel.get(labelId);
      if (label) {
        label.position = newPosition;
      }
      
      // 更新线的位置
      const parts = selectedPoint.value.id.split('linePointEntity');
      if (!parts || parts.length < 2) return;
      
      const baseId = parts[0];
      const lineId = baseId + 'lineEntity';
      const lineModel = store.getters.getPrimitiveModel.get(lineId);
      
      if (lineModel && lineModel.positions) {
        const pointIndex = parseInt(parts[1]);
        if (isNaN(pointIndex) || pointIndex >= lineModel.positions.length) return;
        
        // 更新线中对应点的位置
        lineModel.positions[pointIndex] = newPosition;
        
        // 强制线重新渲染
        const tempPositions = [...lineModel.positions];
        lineModel.positions = tempPositions;
        
        // 注释掉实时更新，避免拖拽过程中影响其他点的高度值
        // 拖拽结束时会有更完善的更新逻辑
        // updateLeftPanelWaypoints(baseId, lineModel.positions);
      }
    } else {
      // 更新 entity 点
      const point = window.$viewer.entities.getById(selectedPoint.value.id);
      if (point) {
        point.position = newPosition;
      }
      
      // 更新标签位置
      const labelId = selectedPoint.value.id + 'label';
      const label = window.$viewer.entities.getById(labelId);
      if (label) {
        label.position = newPosition;
      }
      
      // 更新线的位置
      const parts = selectedPoint.value.id.split('linePointEntity');
      if (!parts || parts.length < 2) return;
      
      const baseId = parts[0];
      const lineId = baseId + 'lineEntity';
      const lineModel = store.getters.getPrimitiveModel.get(lineId);
      
      if (lineModel && lineModel.positions) {
        const pointIndex = parseInt(parts[1]);
        if (isNaN(pointIndex) || pointIndex >= lineModel.positions.length) return;

        lineModel.positions[pointIndex] = newPosition;
        lineModel.positions = [...lineModel.positions];
      } else {
        const lineEntity = window.$viewer.entities.getById(lineId);
        if (!lineEntity || !lineEntity.polyline) return;
        const pointIndex = parseInt(parts[1]);
        if (isNaN(pointIndex)) return;
        
        const positions = lineEntity.polyline.positions.getValue(Cesium.JulianDate.now());
        if (!positions || pointIndex >= positions.length) return;
        
        // 更新线中对应点的位置
        positions[pointIndex] = newPosition;
        
        // 强制线重新渲染
        const newPositions = [...positions];
        lineEntity.polyline.positions = newPositions;
        
        // 注释掉实时更新，避免拖拽过程中影响其他点的高度值
        // 拖拽结束时会有更完善的更新逻辑
        updateLeftPanelWaypoints(baseId, newPositions);
      }
    }
    
    // 更新中点位置
    clearMidPoints();
    addMidPoints();
  }, Cesium.ScreenSpaceEventType.MOUSE_MOVE);
  
  handler.value.setInputAction((_movement) => {
    if (!isEditMode.value) return;
    
    // 原有的点拖拽结束逻辑
    if (isDragging.value) {
      // 计算新位置 - 保持原始高度
      const ray = window.$viewer.camera.getPickRay(_movement.position);
      if (!ray) return;
      
      // 使用原始高度创建最终位置
      const ellipsoid = window.$viewer.scene.globe.ellipsoid;
      const scaledEllipsoid = Cesium.Ellipsoid.fromCartesian3(
        Cesium.Cartesian3.multiplyByScalar(ellipsoid.radii, 
          1.0 + (originalPointHeight.value / ellipsoid.maximumRadius), 
          new Cesium.Cartesian3()
        )
      );
      
      const intersection = Cesium.IntersectionTests.rayEllipsoid(ray, scaledEllipsoid);
      let newPosition;
      if (!intersection) {
        const groundPosition = window.$viewer.scene.globe.pick(ray, window.$viewer.scene);
        if (!groundPosition) return;
        
        const cartographic = Cesium.Cartographic.fromCartesian(groundPosition);
        cartographic.height = originalPointHeight.value;
        newPosition = Cesium.Cartesian3.fromRadians(cartographic.longitude, cartographic.latitude, cartographic.height);
      } else {
        const t = intersection.start > 0 ? intersection.start : intersection.stop;
        newPosition = Cesium.Ray.getPoint(ray, t);
      }
      
      let dialogId = selectedPoint.value.id.split('linePointEntity');
      let lineId = dialogId[0] + 'lineEntity';
      let lineEntity = store.getters.getPrimitiveModel.get(lineId);
      let positions = lineEntity.positions
      //把Qex: -3004660.2195620076y: 4962637.797277041z: 2641559.3179433714转换为经纬度
      let lineWps = positions.map(position => {
        const cartographic = Cesium.Cartographic.fromCartesian(position);
        return[ 
          parseFloat(Cesium.Math.toDegrees(cartographic.longitude).toFixed(6)),
          parseFloat(Cesium.Math.toDegrees(cartographic.latitude).toFixed(6)),
          parseFloat(cartographic.height.toFixed(2))
        ]
      });
      let runPatternData = runPatternDataMap.get(dialogId[0]);
      for (const patternItem of runPatternData.patternAgents) {
        let newRunpatternWps = []
        if(patternItem.agentId === dialogId[0]) {
          // 保存原有的waypoint配置信息，避免所有点使用同一个高度
          const originalWps = patternItem.waypoints[patternItem.waypointsIndexActive].wps;
          
          lineWps.forEach((wps, index) => {
            // 确保保持每个点自己的原始高度、速度、偏航角配置
            let originalHeight, originalSpeed, originalYaw;
            
            if (originalWps[index] && originalWps[index].wpsCore) {
              // 使用原始保存的高度、速度、偏航角，不使用实时位置的高度
              originalHeight = originalWps[index].wpsCore[2];
              originalSpeed = originalWps[index].wpsCore[3];
              originalYaw = originalWps[index].wpsCore[4];
            } else {
              // 如果原始数据不存在，使用默认值
              originalHeight = 0;
              originalSpeed = 1;
              originalYaw = 0;
            }
            
            newRunpatternWps.push({
              pitch: 0,
              roll: 0,
              speed: 0,
              useExt: 0,
              wpsCore: [wps[0], wps[1], originalHeight, originalSpeed, originalYaw],
              yaw: 0,
              yawEx: 0
            })
          })
          patternItem.waypoints[patternItem.waypointsIndexActive].wps = newRunpatternWps
          const cartographic = Cesium.Cartographic.fromCartesian(newPosition);
          const pointIndex = Number(dialogId[1]);
          const currentWps = patternItem.waypoints[patternItem.waypointsIndexActive].wps[pointIndex];
          
          // 只更新经纬度，保持原有的高度、速度、偏航角
          currentWps.wpsCore[0] = parseFloat(Cesium.Math.toDegrees(cartographic.longitude).toFixed(6))
          currentWps.wpsCore[1] = parseFloat(Cesium.Math.toDegrees(cartographic.latitude).toFixed(6))
          // 注意：这里不更新高度，保持原有高度
          // currentWps.wpsCore[2] = cartographic.height // 删除这行，保持原有高度
          // 选中的对应的实例数据
          // checkPatternWaypoint.value = patternItem
          isShowGeojsonData.value = deepCopy(store.getters.getGeojsonData)
          // 查找 isShowGeojsonData.value 中 value 等于 3 的对象的索引
          const index = isShowGeojsonData.value.findIndex(item => item.value === '3');
          if (index !== -1) {
              // 如果找到了符合条件的对象，则替换其 wayTableData 属性
              isShowGeojsonData.value[index].wayTableData = patternItem;
              isShowGeojsonData.value[index].patternData = runPatternData;
              isShowGeojsonData.value[index].agentId = patternItem.agentId;
          }
          // 提交 mutation 更新 Vuex 中的数据
          store.commit('SET_GEOJSON_DATA', isShowGeojsonData.value);
          break
        }
      }
      runPatternDataMap.set(dialogId[0], runPatternData)

      isDragging.value = false;
      originalPointHeight.value = 0; // 重置原始高度
      
      // 重新启用地图拖拽
      window.$viewer.scene.screenSpaceCameraController.enableRotate = true;
      window.$viewer.scene.screenSpaceCameraController.enableTranslate = true;
      window.$viewer.scene.screenSpaceCameraController.enableZoom = true;
      window.$viewer.scene.screenSpaceCameraController.enableTilt = true;
      window.$viewer.scene.screenSpaceCameraController.enableLook = true;
      
      window.$viewer.scene.canvas.style.cursor = 'auto';
    }
    // 新增: 线拖拽结束处理
    else if (isDraggingLine.value) {
      // 计算最后的位置
      const ray = window.$viewer.camera.getPickRay(_movement.position);
      if (!ray) return;
      
      const finalPosition = window.$viewer.scene.globe.pick(ray, window.$viewer.scene);
      if (!finalPosition) return;
      
      // 获取线的基础ID
      const parts = draggedLine.value.id.split('lineEntity');
      if (!parts || parts.length < 1) return;
      const baseId = parts[0];
      
      // 获取线的当前位置
      let positions;
      if (draggedLine.value.isPrimitive) {
        const lineModel = store.getters.getPrimitiveModel.get(draggedLine.value.id);
        if (lineModel) positions = lineModel.positions;
      } else {
        const lineEntity = window.$viewer.entities.getById(draggedLine.value.id);
        if (lineEntity && lineEntity.polyline) {
          positions = lineEntity.polyline.positions.getValue(Cesium.JulianDate.now());
        }
      }
      
      if (positions) {
        // 更新 runPatternDataMap 中的位置
        let runPatternData = runPatternDataMap.get(baseId);
        if (runPatternData) {
          // 转换位置为经纬度
          const lineWps = positions.map(position => {
            const cartographic = Cesium.Cartographic.fromCartesian(position);
            return [
              parseFloat(Cesium.Math.toDegrees(cartographic.longitude).toFixed(6)),
              parseFloat(Cesium.Math.toDegrees(cartographic.latitude).toFixed(6)),
              parseFloat(cartographic.height.toFixed(2))
            ];
          });
          
          for (const patternItem of runPatternData.patternAgents) {
            if (patternItem.agentId === baseId) {
              let newRunpatternWps = [];
              
              lineWps.forEach((wps, index) => {
              // 保持每个点自己的原始高度
              const originalWaypoint = patternItem.waypoints[patternItem.waypointsIndexActive].wps[index];
              const originalHeight = originalWaypoint ? originalWaypoint.wpsCore[2] : 0;
              const originalSpeed = originalWaypoint ? originalWaypoint.wpsCore[3] : 1;
              const originalYaw = originalWaypoint ? originalWaypoint.wpsCore[4] : 0;
              
              newRunpatternWps.push({
                pitch: 0,
                roll: 0,
                speed: 0,
                useExt: 0,
                wpsCore: [
                  wps[0],
                  wps[1],
                  originalHeight, // 使用原始高度
                  originalSpeed,  // 使用原始速度
                  originalYaw     // 使用原始偏航角
                ],
                yaw: 0,
                yawEx: 0
              });
            });
              
              patternItem.waypoints[patternItem.waypointsIndexActive].wps = newRunpatternWps;
              
              // 更新 Vuex 中的数据 - 使用与点拖拽相同的逻辑
              isShowGeojsonData.value = deepCopy(store.getters.getGeojsonData);
              const index = isShowGeojsonData.value.findIndex(item => item.value === '3');
              
              if (index !== -1) {
                isShowGeojsonData.value[index].wayTableData = patternItem;
                isShowGeojsonData.value[index].patternData = runPatternData;
                isShowGeojsonData.value[index].agentId = patternItem.agentId;
              }
              
              store.commit('SET_GEOJSON_DATA', isShowGeojsonData.value);
              break;
            }
          }
          
          runPatternDataMap.set(baseId, runPatternData);
        }
      }
      
      isDraggingLine.value = false;
      draggedLine.value = null;
      initialMousePosition.value = null;
      initialLinePositions.value = null;
      
      // 重新启用地图拖拽
      window.$viewer.scene.screenSpaceCameraController.enableRotate = true;
      window.$viewer.scene.screenSpaceCameraController.enableTranslate = true;
      window.$viewer.scene.screenSpaceCameraController.enableZoom = true;
      window.$viewer.scene.screenSpaceCameraController.enableTilt = true;
      window.$viewer.scene.screenSpaceCameraController.enableLook = true;
      
      window.$viewer.scene.canvas.style.cursor = 'auto';
    }
  }, Cesium.ScreenSpaceEventType.LEFT_UP);
};

// 原始的selectPoint函数实现
const _selectPoint = (point, isPrimitive) => {
  if (!point) return;
  
  // 清除之前的选中状态
  if (selectedLine.value) {
    unselectLine();
  }
  
  if (selectedPoint.value) {
    unselectPoint();
  }
  
  // 设置新的选中状态
  let pointId = getPointObjectId(point, isPrimitive);
  if (!pointId) return;
  
  selectedPoint.value = {
    id: pointId,
    isPrimitive: isPrimitive
  };
  
  // 获取当前点所属的线ID
  const parts = pointId.split('linePointEntity');
  if (!parts || parts.length < 1) return;
  
  const baseId = parts[0];
  const lineId = baseId + 'lineEntity';
  if(!runPatternDataMap.has(baseId)) {
    getAgentPath(baseId);
  }else {
    let modelRunPattern = runPatternDataMap.get(baseId);
    for (const patternItem of modelRunPattern.patternAgents) {
        if (patternItem.agentId === baseId) {
            // 选中的对应的实例数据
            checkPatternWaypoint.value = patternItem
            isShowGeojsonData.value = deepCopy(store.getters.getGeojsonData)
            // 查找 isShowGeojsonData.value 中 value 等于 3 的对象的索引
            const index = isShowGeojsonData.value.findIndex(item => item.value === '3');
            if (index !== -1) {
                // 如果找到了符合条件的对象，则替换其 wayTableData 属性
                isShowGeojsonData.value[index].wayTableData = checkPatternWaypoint.value;
                isShowGeojsonData.value[index].patternData = modelRunPattern;
                isShowGeojsonData.value[index].agentId = patternItem.agentId;
            } else {
                // 如果没有找到符合条件的对象，则添加新的对象到 isShowGeojsonData.value 中
                isShowGeojsonData.value.push({
                    name: '路径设置',
                    value: '3',
                    agentId: baseId,
                    wayTableData: checkPatternWaypoint.value,
                    patternData: modelRunPattern
                });
            }
            // 提交 mutation 更新 Vuex 中的数据
            store.commit('SET_GEOJSON_DATA', isShowGeojsonData.value);
            break
        }
    }
  }
  // 高亮显示选中点所在的线，其他线变为浅蓝色实线
  const primitiveModels = store.getters.getPrimitiveModel;
  
  // 将所有点恢复到默认大小，并将选中的点放大
  primitiveModels.forEach((model, id) => {
    // 处理线条
    if (id.endsWith('lineEntity')) {
      if (id === lineId) {
        // 选中点所在的线保持为虚线
        model.material = Cesium.Material.fromType('PolylineDash', {
          color: Cesium.Color.fromCssColorString('#0033A0'),
          dashLength: 8.0
        });
      } else {
        model.width = 2.0;
        // 其他线变为浅蓝色实线
        model.material = Cesium.Material.fromType('Color', {
          color: Cesium.Color.fromCssColorString('#87CEEB')
        });
      }
    }
    // 处理点大小
    else if (id.includes('linePointEntity') && !id.includes('label')) {
      // 查找是否为primitive点
      const pointModel = store.getters.getPrimitiveModel.get(id);
      if (pointModel) {
        if (id === pointId) {
          // 选中的点放大
          setPathPointStyle(pointModel, 40, Cesium.Color.GREEN);
        } else {
          // 其他点恢复默认大小
          setPathPointStyle(pointModel, 8, Cesium.Color.BLUE);
        }
      }
    }
  });
  
  // 改变鼠标样式为上下左右箭头的拖拽图标
  window.$viewer.scene.canvas.style.cursor = 'all-scroll';
  
  message.info('已选中点，可拖拽移动位置');
};

// 使用节流包装selectPoint函数，设置300毫秒的节流时间
const selectPoint = throttle(_selectPoint, 300);
let runPatternDataMap = new Map();
let checkPatternWaypoint = ref(null);
let isShowGeojsonData = ref(null);
//获取到选中点对应实例的运行样式
const getAgentPath = async (agentId) => {
  await getPatternByAgentId({ agentId: agentId, simulationId: props.simulationId }).then(res => {
    if (res.code === 200) {
      if (res.data === '没有查到数据') {
        return
      }
      // 整个运行样式的数据
      let runPatternData = res.data
      runPatternDataMap.set(agentId, runPatternData)
      for (const patternItem of res.data.patternAgents) {
          if (patternItem.agentId === agentId) {
              // 选中的对应的实例数据
              checkPatternWaypoint.value = patternItem
              isShowGeojsonData.value = deepCopy(store.getters.getGeojsonData)
              // 查找 isShowGeojsonData.value 中 value 等于 3 的对象的索引
              const index = isShowGeojsonData.value.findIndex(item => item.value === '3');
              if (index !== -1) {
                  // 如果找到了符合条件的对象，则替换其 wayTableData 属性
                  isShowGeojsonData.value[index].wayTableData = checkPatternWaypoint.value;
                  isShowGeojsonData.value[index].patternData = runPatternData;
                  isShowGeojsonData.value[index].agentId = patternItem.agentId;
              } else {
                  // 如果没有找到符合条件的对象，则添加新的对象到 isShowGeojsonData.value 中
                  isShowGeojsonData.value.push({
                      name: '路径设置',
                      value: '3',
                      agentId: agentId,
                      wayTableData: checkPatternWaypoint.value,
                      patternData: runPatternData
                  });
              }
              // 提交 mutation 更新 Vuex 中的数据
              store.commit('SET_GEOJSON_DATA', isShowGeojsonData.value);
              return
          }
      }
    }else{
      message.error(res.message);
    }
  })
}

// 取消选中点
const unselectPoint = () => {
  if (!selectedPoint.value) return;
  
  // 恢复点的样式
  if (selectedPoint.value.isPrimitive) {
    const point = store.getters.getPrimitiveModel.get(selectedPoint.value.id);
    if (point) {
      point.pixelSize = 8;
      point.color = Cesium.Color.BLUE;
    }
  } else {
    const point = window.$viewer.entities.getById(selectedPoint.value.id);
    if (point && point.point) {
      point.point.pixelSize = 8;
      point.point.color = Cesium.Color.BLUE;
    }
  }
  
  // 恢复所有线的样式为虚线
  const primitiveModels = store.getters.getPrimitiveModel;
  const entities = window.$viewer.entities.values;
  
  primitiveModels.forEach((model, id) => {
    if (id.endsWith('lineEntity')) {
      model.material = Cesium.Material.fromType('PolylineDash', {
        color: Cesium.Color.fromCssColorString('#0033A0'),
        dashLength: 8.0
      });
    }
  });
  
  for (let i = 0; i < entities.length; i++) {
    const entity = entities[i];
    if (entity.polyline) {
      entity.polyline.material = new Cesium.PolylineDashMaterialProperty({
        color: Cesium.Color.fromCssColorString('#0033A0'),
        dashLength: 8.0
      });
    }
  }
  
  selectedPoint.value = null;
  originalPointHeight.value = 0; // 重置原始高度
  window.$viewer.scene.canvas.style.cursor = 'auto';
  
  // 重新启用地图拖拽
  window.$viewer.scene.screenSpaceCameraController.enableRotate = true;
  window.$viewer.scene.screenSpaceCameraController.enableTranslate = true;
  window.$viewer.scene.screenSpaceCameraController.enableZoom = true;
  window.$viewer.scene.screenSpaceCameraController.enableTilt = true;
  window.$viewer.scene.screenSpaceCameraController.enableLook = true;
};

// 选中线
const selectLine = (line, isPrimitive) => {
  if (!line) return;
  console.log('选中线:', line, '是否为primitive:', isPrimitive);
  
  // 清除之前的选中状态
  if (selectedLine.value) {
    unselectLine();
  }
  
  if (selectedPoint.value) {
    unselectPoint();
  }
  
  // 设置新的选中状态
  let lineId = '';
  if (isPrimitive) {
    if (!line.id || typeof line.id !== 'string') return;
    lineId = line.id;
  } else {
    if (line.id && typeof line.id === 'string') {
      lineId = line.id;
    } else if (line.id && line.id.id && typeof line.id.id === 'string') {
      lineId = line.id.id;
    } else {
      console.error('无法获取线ID:', line);
      return;
    }
  }
    
  selectedLine.value = {
    id: lineId,
    isPrimitive: isPrimitive
  };
  let baseId = selectedLine.value.id.split('lineEntity')[0];
  if(!runPatternDataMap.has(baseId)) {
    getAgentPath(baseId);
  }else {
    updateGeojsonData(baseId);
  }
  // 高亮显示选中的线，其他线变为浅蓝色实线
  const primitiveModels = store.getters.getPrimitiveModel;
  primitiveModels.forEach((model, id) => {
    if (id.endsWith('lineEntity')) {
      if (id === selectedLine.value.id) {
        // 选中的线保持为虚线
        model.material = Cesium.Material.fromType('PolylineDash', {
          color: Cesium.Color.fromCssColorString('#0033A0'),
          dashLength: 8.0
        });
      } else {
        model.width = 2.0;
        // 其他线变为浅蓝色实线
        model.material = Cesium.Material.fromType('Color', {
          color: Cesium.Color.fromCssColorString('#87CEEB')
        });
      }
    }
  });
  
};

//修改geojosn_data中路径设置的数据函数
const  updateGeojsonData = (baseId) => {
  let modelRunPattern = runPatternDataMap.get(baseId);
    for (const patternItem of modelRunPattern.patternAgents) {
        if (patternItem.agentId === baseId) {
            // 选中的对应的实例数据
            checkPatternWaypoint.value = patternItem
            isShowGeojsonData.value = deepCopy(store.getters.getGeojsonData)
            // 查找 isShowGeojsonData.value 中 value 等于 3 的对象的索引
            const index = isShowGeojsonData.value.findIndex(item => item.value === '3');
            if (index !== -1) {
                // 如果找到了符合条件的对象，则替换其 wayTableData 属性
                isShowGeojsonData.value[index].wayTableData = checkPatternWaypoint.value;
                isShowGeojsonData.value[index].patternData = modelRunPattern;
                isShowGeojsonData.value[index].agentId = patternItem.agentId;
            } else {
                // 如果没有找到符合条件的对象，则添加新的对象到 isShowGeojsonData.value 中
                isShowGeojsonData.value.push({
                    name: '路径设置',
                    value: '3',
                    agentId: baseId,
                    wayTableData: checkPatternWaypoint.value,
                    patternData: modelRunPattern
                });
            }
            // 提交 mutation 更新 Vuex 中的数据
            store.commit('SET_GEOJSON_DATA', isShowGeojsonData.value);
            break
        }
    }
}
// 取消选中线
const unselectLine = () => {
  if (!selectedLine.value) return;
  
  console.log('取消选中线:', selectedLine.value.id);
  
  // 恢复所有线的样式为虚线
  const primitiveModels = store.getters.getPrimitiveModel;
  const entities = window.$viewer.entities.values;
  
  primitiveModels.forEach((model, id) => {
    if (id.endsWith('lineEntity')) {
      model.material = Cesium.Material.fromType('PolylineDash', {
        color: Cesium.Color.fromCssColorString('#0033A0'),
        dashLength: 8.0
      });
    }
  });
  
  for (let i = 0; i < entities.length; i++) {
    const entity = entities[i];
    if (entity.polyline) {
      entity.polyline.material = new Cesium.PolylineDashMaterialProperty({
        color: Cesium.Color.fromCssColorString('#0033A0'),
        dashLength: 8.0
      });
    }
  }
  
  selectedLine.value = null;
};
let deleteLineIdList = ref([])

// 实时更新LeftPanel中的waypoint数据
const updateLeftPanelWaypoints = (baseId, positions) => {
  if (!positions || positions.length === 0) return;
  
  // 将positions转换为经纬度
  const lineWps = positions.map(position => {
    const cartographic = Cesium.Cartographic.fromCartesian(position);
    return [
      parseFloat(Cesium.Math.toDegrees(cartographic.longitude).toFixed(6)),
      parseFloat(Cesium.Math.toDegrees(cartographic.latitude).toFixed(6)),
      parseFloat(cartographic.height.toFixed(2))
    ];
  });
  
  // 更新runPatternDataMap中的数据
  const runPatternData = runPatternDataMap.get(baseId);
  if (runPatternData) {
    for (const patternItem of runPatternData.patternAgents) {
      if (patternItem.agentId === baseId) {
        // 保存原有的waypoint配置信息
        const originalWps = patternItem.waypoints[patternItem.waypointsIndexActive].wps;
        const newRunpatternWps = [];
        
        lineWps.forEach((wps, index) => {
          // 确保保持每个点自己的原始高度、速度、偏航角配置
          let originalHeight, originalSpeed, originalYaw;
          
          if (originalWps[index] && originalWps[index].wpsCore) {
            // 使用原始保存的高度、速度、偏航角，不使用实时位置的高度
            originalHeight = originalWps[index].wpsCore[2];
            originalSpeed = originalWps[index].wpsCore[3];
            originalYaw = originalWps[index].wpsCore[4];
          } else {
            // 如果原始数据不存在，使用默认值
            originalHeight = 0;
            originalSpeed = 1;
            originalYaw = 0;
          }
          
          newRunpatternWps.push({
            pitch: 0,
            roll: 0,
            speed: 0,
            useExt: 0,
            wpsCore: [wps[0], wps[1], originalHeight, originalSpeed, originalYaw],
            yaw: 0,
            yawEx: 0
          });
        });
        
        // 更新waypoint数据
        patternItem.waypoints[patternItem.waypointsIndexActive].wps = newRunpatternWps;
        
        // 更新Vuex store中的数据，触发LeftPanel的响应式更新
        let isShowGeojsonData = deepCopy(store.getters.getGeojsonData);
        const index = isShowGeojsonData.findIndex(item => item.value === '3');
        
        if (index !== -1) {
          isShowGeojsonData[index].wayTableData = patternItem;
          isShowGeojsonData[index].patternData = runPatternData;
          isShowGeojsonData[index].agentId = patternItem.agentId;
          
          // 提交更新到store
          store.commit('SET_GEOJSON_DATA', isShowGeojsonData);
        }
        
        break;
      }
    }
    
    // 更新runPatternDataMap
    runPatternDataMap.set(baseId, runPatternData);
  }
};

// 添加新点
const addNewPoint = async (midPointEntity) => {
  if (!midPointEntity || !midPointEntity.properties) return;
  
  const lineIdProp = midPointEntity.properties.lineId;
  const segmentIndexProp = midPointEntity.properties.segmentIndex;
  const isPrimitiveProp = midPointEntity.properties.isPrimitive;
  
  if (!lineIdProp || !segmentIndexProp || !isPrimitiveProp) return;
  
  const lineId = lineIdProp.getValue();
  //segmentIndex为获取添加的点在lineEntity中的索引
  const segmentIndex = segmentIndexProp.getValue();
  const isPrimitive = isPrimitiveProp.getValue();
  
  
  if (!lineId || typeof lineId !== 'string' || segmentIndex === undefined) return;
  
  const position = midPointEntity.position.getValue(Cesium.JulianDate.now());
  if (!position) return;
  const cartographic = Cesium.Cartographic.fromCartesian(position);
  const newRunpatternWps = {
    pitch: 0,
    roll: 0,
    speed: 0,
    useExt: 0,
    wpsCore: [
      parseFloat(Cesium.Math.toDegrees(cartographic.longitude).toFixed(6)),
      parseFloat(Cesium.Math.toDegrees(cartographic.latitude).toFixed(6)),
      0, // 新添加的点使用默认高度0，而不是当前位置的高度
      1, // 默认速度
      0  // 默认偏航角
    ],
    yaw: 0,
    yawEx: 0
  }
  if (isPrimitive) {
    // 处理 primitive 线
    const lineModel = store.getters.getPrimitiveModel.get(lineId);
    
    if (lineModel && lineModel.positions) {
      // 获取线的基础ID（去掉"lineEntity"部分）
      const parts = lineId.split('lineEntity');
      if (!parts || parts.length < 1) return;
      const baseId = parts[0];
      
      // 在指定位置插入新点
      const newPositions = [...lineModel.positions];
      newPositions.splice(segmentIndex + 1, 0, position);
      
      // 更新线的位置
      lineModel.positions = newPositions;
      // 收集所有现有的点和标签
      for (let i = 0; i < newPositions.length; i++) {
        const pointId = baseId + 'linePointEntity' + i;
        const labelId = pointId + 'label';
        
        let pointEntity = store.getters.getPrimitiveModel.get(pointId);
        let labelEntity = store.getters.getPrimitiveModel.get(labelId);
        store.getters.getPointPrimitiveColl.remove(pointEntity);
        store.getters.getLabelPrimitiveColl.remove(labelEntity);
      // 重新创建所有点和标签，确保ID连续
        const pos = newPositions[i];
        // 添加点
        const midPointEntity = createPoint(pos, pointId, true);
        store.commit('SET_PrimitiveModel', { key: pointId, value: midPointEntity });
        
        const midLabelEntity = createLabel(pos,i, labelId, 'linePointLabelNum', true);
        store.commit('SET_PrimitiveModel', { key: labelId, value: midLabelEntity });
      }
      let runPatternData = runPatternDataMap.get(baseId);
      if(runPatternData) {
          for (const patternItem of runPatternData.patternAgents) {
            if(patternItem.agentId === baseId) {
              // 从相邻的点获取合适的高度设置
              const currentWps = patternItem.waypoints[patternItem.waypointsIndexActive].wps;
              let referenceHeight = 0;
              
              // 尝试从前一个点获取高度
              if (segmentIndex < currentWps.length && currentWps[segmentIndex]) {
                referenceHeight = currentWps[segmentIndex].wpsCore[2];
              } 
              // 如果前一个点不存在，尝试从后一个点获取高度
              else if (segmentIndex + 1 < currentWps.length && currentWps[segmentIndex + 1]) {
                referenceHeight = currentWps[segmentIndex + 1].wpsCore[2];
              }
              // 如果都不存在，使用第一个点的高度
              else if (currentWps.length > 0 && currentWps[0]) {
                referenceHeight = currentWps[0].wpsCore[2];
              }
              
              newRunpatternWps.wpsCore[2] = parseFloat(referenceHeight.toFixed(2)); // 使用推断的高度，保留2位小数
              newRunpatternWps.wpsCore[3] = 1; // 默认速度
              newRunpatternWps.wpsCore[4] = 0; // 默认偏航角
              patternItem.waypoints[patternItem.waypointsIndexActive].wps.splice(segmentIndex + 1, 0, newRunpatternWps)
              // 选中的对应的实例数据
              isShowGeojsonData.value = deepCopy(store.getters.getGeojsonData)
              // 查找 isShowGeojsonData.value 中 value 等于 3 的对象的索引
              const index = isShowGeojsonData.value.findIndex(item => item.value === '3');
              if (index !== -1) {
                  // 如果找到了符合条件的对象，则替换其 wayTableData 属性
                  isShowGeojsonData.value[index].wayTableData = patternItem;
                  isShowGeojsonData.value[index].patternData = runPatternData;
                  isShowGeojsonData.value[index].agentId = patternItem.agentId;
              }
              // 提交 mutation 更新 Vuex 中的数据
              store.commit('SET_GEOJSON_DATA', isShowGeojsonData.value);
              break
            }
          }
        }else {
          await getAgentPath(baseId)
          runPatternData = runPatternDataMap.get(baseId);
          for (const patternItem of runPatternData.patternAgents) {
            if(patternItem.agentId === baseId) {
              // 从相邻的点获取合适的高度设置
              const currentWps = patternItem.waypoints[patternItem.waypointsIndexActive].wps;
              let referenceHeight = 0;
              
              // 尝试从前一个点获取高度
              if (segmentIndex < currentWps.length && currentWps[segmentIndex]) {
                referenceHeight = currentWps[segmentIndex].wpsCore[2];
              } 
              // 如果前一个点不存在，尝试从后一个点获取高度
              else if (segmentIndex + 1 < currentWps.length && currentWps[segmentIndex + 1]) {
                referenceHeight = currentWps[segmentIndex + 1].wpsCore[2];
              }
              // 如果都不存在，使用第一个点的高度
              else if (currentWps.length > 0 && currentWps[0]) {
                referenceHeight = currentWps[0].wpsCore[2];
              }
              
              newRunpatternWps.wpsCore[2] = parseFloat(referenceHeight.toFixed(2)); // 使用推断的高度，保留2位小数
              newRunpatternWps.wpsCore[3] = 1; // 默认速度
              newRunpatternWps.wpsCore[4] = 0; // 默认偏航角
              patternItem.waypoints[patternItem.waypointsIndexActive].wps.splice(segmentIndex + 1, 0, newRunpatternWps)
              // 选中的对应的实例数据
              isShowGeojsonData.value = deepCopy(store.getters.getGeojsonData)
              // 查找 isShowGeojsonData.value 中 value 等于 3 的对象的索引
              const index = isShowGeojsonData.value.findIndex(item => item.value === '3');
              if (index !== -1) {
                  // 如果找到了符合条件的对象，则替换其 wayTableData 属性
                  isShowGeojsonData.value[index].wayTableData = patternItem;
                  isShowGeojsonData.value[index].patternData = runPatternData;
                  isShowGeojsonData.value[index].agentId = patternItem.agentId;
              }
              // 提交 mutation 更新 Vuex 中的数据
              store.commit('SET_GEOJSON_DATA', isShowGeojsonData.value);
              break
            }
          }
        }
      runPatternDataMap.set(baseId, runPatternData)
    }
  }
  
  // 重新生成中点
  clearMidPoints();
  addMidPoints();
  
  message.success('已添加新的路径点');
};

// 删除选中的线或点
const deleteSelected = () => {
  if (selectedLine.value) {
    // 删除整条线
    if (selectedLine.value.isPrimitive) {
      const primitiveModels = store.getters.getPrimitiveModel;
      const model = primitiveModels.get(selectedLine.value.id);
      let linePosition = model.positions
      if (model) {
        deleteLineIdList.value.push(selectedLine.value.id)
        // 移除线及其相关点
        const linePrimitiveGroup = store.getters.getLinePrimitiveColl;
        if (linePrimitiveGroup) {
          linePrimitiveGroup.remove(model);
        }
        // primitiveModels.delete(selectedLine.value.id);
        store.commit('REMOVE_PrimitiveModel', selectedLine.value.id);
        store.commit('REMOVE_ModelCampColor', selectedLine.value.id);
        
        const parts = selectedLine.value.id.split('lineEntity');
        //删除lineEntity的primitive模型
        let delModel = primitiveModels.get(parts[0]);
        if(delModel) {
          delModel.show = false;
        }

        if (parts && parts.length > 0) {
          const baseId = parts[0];
          for (let i = 0; i < linePosition.length; i++) {
            let pointEntity = primitiveModels.get(baseId + 'linePointEntity' + i);
            let labelEntity = primitiveModels.get(baseId + 'linePointEntity' + i + 'label');
            if (pointEntity) {
              store.getters.getPointPrimitiveColl.remove(pointEntity);
              store.getters.getLabelPrimitiveColl.remove(labelEntity);
            }
          }
        }
        //删除该实例的dialog相关，以及中点
        const dialogId = parts[0] + 'dialogPosition';
        const iconEntity = primitiveModels.get(parts[0] + 'dialogPosition_icon');
        const numEntity = primitiveModels.get(parts[0] + 'dialogPosition_insNum');
        const dialogEntity = primitiveModels.get(dialogId);
        if (dialogEntity) {
          dialogEntity.show = false;
          iconEntity.show = false;
          if(numEntity) {
            numEntity.show = false;
          }
        }
        //在midPointEntities获取到对应实体的所有的虚线中间的添加的中点图标
        midPointEntities.value.forEach(midPointEntity => {
          if(midPointEntity.properties.lineId._value.includes(parts[0])) {
            window.$viewer.entities.remove(midPointEntity);
          }
        })
      }
    } else {
      // 删除 entity 线
      window.$viewer.entities.removeById(selectedLine.value.id);
      
      // 移除相关的点实体
      const entities = window.$viewer.entities.values.slice();
      const parts = selectedLine.value.id.split('lineEntity');
      if (parts && parts.length > 0) {
        const baseId = parts[0];
        for (let i = 0; i < entities.length; i++) {
          if (entities[i].id && typeof entities[i].id === 'string' && entities[i].id.includes(baseId)) {
            window.$viewer.entities.remove(entities[i]);
          }
        }
      }
    selectedLine.value = null;
    message.success('已删除选中的线');
    }
  } else if (selectedPoint.value) {
    // 删除单个点
    if (selectedPoint.value.isPrimitive) {
      // 处理 primitive 点
      const primitiveModels = store.getters.getPrimitiveModel;
      const parts = selectedPoint.value.id.split('linePointEntity');
      if (!parts || parts.length < 2) return;
      
      const baseId = parts[0];
      const pointIndex = parseInt(parts[1]);
      if (isNaN(pointIndex)) return;
      
      const lineId = baseId + 'lineEntity';
      const lineModel = primitiveModels.get(lineId);
      
      if (lineModel && lineModel.positions) {
        // 如果线只有1个点，则不允许删除
        if (lineModel.positions.length <= 2) {
          message.warning('至少保留两个点');
          return;
        }
        // 存储是否是第一个点
        const isFirstPoint = (pointIndex === 0);
        
        // 删除所有现有的点和标签的primitive和entity
        // 1. 先清理primitive模型中的点和标签
        for (let i = 0; i < lineModel.positions.length; i++) {
          const pointId = baseId + 'linePointEntity' + i;
          const labelId = pointId + 'label';
          
          const pointEntity = primitiveModels.get(pointId);
          const labelEntity = primitiveModels.get(labelId);
          
          if (pointEntity) {
            store.getters.getPointPrimitiveColl.remove(pointEntity);
            primitiveModels.delete(pointId);
          }
          
          if (labelEntity) {
            store.getters.getLabelPrimitiveColl.remove(labelEntity);
            primitiveModels.delete(labelId);
          }
        }
        
        // 2. 清理entity中的点和标签
        const entities = window.$viewer.entities.values.slice();
        for (let i = 0; i < entities.length; i++) {
          if (entities[i].id && 
              typeof entities[i].id === 'string' && 
              entities[i].id.includes(baseId + 'linePointEntity')) {
            window.$viewer.entities.remove(entities[i]);
          }
        }
        
        // 创建新的位置数组，排除要删除的点
        const newPositions = [...lineModel.positions];
        newPositions.splice(pointIndex, 1);
        
        // 更新线的位置
        lineModel.positions = newPositions;

        // 获取baseId的runPatternData,把修改后的经纬度同步给右侧折叠面板
        const runPatternData = runPatternDataMap.get(baseId);
        if(runPatternData) {
          for (const patternItem of runPatternData.patternAgents) {
            if(patternItem.agentId === baseId) {
              patternItem.waypoints[patternItem.waypointsIndexActive].wps.splice(pointIndex, 1);
              // 选中的对应的实例数据
              let jsonData = deepCopy(store.getters.getGeojsonData)
              // 查找 isShowGeojsonData.value 中 value 等于 3 的对象的索引
              const index = jsonData.findIndex(item => item.value === '3');
              if (index !== -1) {
                  // 如果找到了符合条件的对象，则替换其 wayTableData 属性
                  jsonData[index].wayTableData = patternItem;
                  jsonData[index].patternData = runPatternData;
                  jsonData[index].agentId = patternItem.agentId;
              }
              // 提交 mutation 更新 Vuex 中的数据
              store.commit('SET_GEOJSON_DATA', jsonData);
              break
            }
          }
        }
        runPatternDataMap.set(baseId, runPatternData)
        // 如果删除的是第一个点，需要更新模型和对话框的位置
        if (isFirstPoint && newPositions.length > 0) {
          const newFirstPosition = newPositions[0];
          
          // 更新对话框位置
          const dialogEntity = primitiveModels.get(baseId + 'dialogPosition');
          const iconEntity = primitiveModels.get(baseId + 'dialogPosition_icon');
          const numEntity = primitiveModels.get(baseId + 'dialogPosition_insNum');
          const modelEntity = primitiveModels.get(baseId);
          
          if (dialogEntity) {
            dialogEntity.position = newFirstPosition;
          }
          
          if (iconEntity) {
            iconEntity.position = newFirstPosition;
          }
          
          if (numEntity) {
            numEntity.position = newFirstPosition;
          }
          
          // 更新标牌文字位置
          const canvasLabelEntity = primitiveModels.get(baseId + 'dialogPosition_canvasLabel');
          if (canvasLabelEntity) {
            canvasLabelEntity.position = newFirstPosition;
          }
          
          // 更新标牌图标位置（注意：使用正确的ID格式）
          const labelIconEntity = primitiveModels.get(baseId + 'dialogPosition_icon');
          if (labelIconEntity && labelIconEntity !== iconEntity) {
            labelIconEntity.position = newFirstPosition;
          }
          let modelRunPattern = runPatternDataMap.get(baseId);
          if (modelEntity) {
            // 设置模型朝向和位置
            const hpr = new Cesium.HeadingPitchRoll(40, Cesium.Math.toRadians(90), -80);
            const orientation = Cesium.Transforms.headingPitchRollToFixedFrame(newFirstPosition, hpr);
            modelEntity.modelMatrix = orientation;
            modelRunPattern.patternAgents.forEach(item => {
              if(item.asmParentPath !== item.agentId) {
                let childAgent = item.asmParentPath.split('/')[1]
                let childAgentEntity = store.getters.getPrimitiveModel.get(childAgent)
                if(childAgentEntity) {
                  childAgentEntity.modelMatrix = orientation;
                }
              }
            })
          }
        }
        
        // 重新创建所有点和标签，确保ID连续
        for (let i = 0; i < newPositions.length; i++) {
          const pos = newPositions[i];
          const pointId = baseId + 'linePointEntity' + i;
          // 添加点
          const pointEntity = createPoint(pos, pointId, true);
          store.commit('SET_PrimitiveModel', { key: pointId, value: pointEntity });
          
          // 添加标签
          const labelId = pointId + 'label';
          const labelEntity = createLabel(pos, i, labelId, 'linePointLabelNum', true);
          store.commit('SET_PrimitiveModel', { key: labelId, value: labelEntity });
        }
      }
    }
    // 清除选中状态
    selectedPoint.value = null;
    
    // 重新生成中点
    clearMidPoints();
    addMidPoints();
    
    message.success('已删除选中的点');
  } else {
    message.warning('请先选中线或点');
  }
};

// 取消编辑
const cancelEdit = () => {
  deleteLineIdList.value = []
  exitEditMode(false);
};

// 保存编辑
const saveEdit = () => {
  exitEditMode(true);
  
  // 调用保存位置的接口
  // 这里可以调用 cesiumEditEntity 组件中的 editRunPattern 方法
  // 或者发送请求到后端保存修改
  
  message.success('已保存编辑的位置');
};

// 退出编辑模式
const exitEditMode = async (save) => {
  isEditMode.value = false;
  store.commit('SET_isEditMode', isEditMode.value);
  // 恢复原始样式
  const primitiveModels = store.getters.getPrimitiveModel;
  const entities = window.$viewer.entities.values;
  let jsonData = deepCopy(store.getters.getGeojsonData)
  //删除jsonData中value等于3的元素
  jsonData.splice(jsonData.findIndex(item => item.value === '3'), 1);
  store.commit('SET_GEOJSON_DATA', jsonData);
  if (!save) {
    //如果不保存就清空runPatternDataMap
    // 如果不保存，恢复原始样式和位置
    primitiveModels.forEach((model, id) => {
      if (originalStyles.value.has(id)) {
        setTimeout(() => {
          // 恢复原始样式
          if (id.endsWith('lineEntity')) {
            model.material = Cesium.Material.fromType('Color', {
              color: Cesium.Color.fromCssColorString('#0033A0')
            });
            // createPrimitiveLine(id,model.positions,Cesium.Color.WHITE,true);
            let modelId = id.split('lineEntity')[0]
            let modelEntity = primitiveModels.get(modelId);
            modelEntity.show = true;
            let deleteIconEntity = primitiveModels.get(modelId + 'dialogPosition_deleteIcon');
            
            let dialogEntity = primitiveModels.get(modelId + 'dialogPosition');
            if(dialogEntity) {
              dialogEntity.show = true;
            }
            if(deleteIconEntity) {
              deleteIconEntity.show = true;
              deleteIconEntity.position = dialogEntity.position;
            }
            let iconEntity = primitiveModels.get(modelId + 'dialogPosition_icon');
            if(iconEntity) {
              iconEntity.show = true;
            }
            let numEntity = primitiveModels.get(modelId + 'dialogPosition_insNum');
            if(numEntity) {
              numEntity.show = true;
            }
            // 恢复标牌文字显示
            let canvasLabelEntity = primitiveModels.get(modelId + 'dialogPosition_canvasLabel');
            if(canvasLabelEntity) {
              canvasLabelEntity.show = true;
            }
            // 恢复标牌图标显示
            let iconLabelEntity = primitiveModels.get(modelId + 'dialogPosition_icon');
            if(iconLabelEntity) {
              iconLabelEntity.show = true;
            }
          }
        },200)
      }
      
      // 恢复原始位置
      if (originalPositions.value.has(id) && id.endsWith('lineEntity')) {
        const originalPositionsArray = [...originalPositions.value.get(id)];
        
        // 更新点的位置以匹配线的位置
        const parts = id.split('lineEntity');
        if (parts && parts.length > 0) {
          const baseId = parts[0];
          
          // 先获取当前所有可能的点（包括添加的点）进行清理
          // 使用当前模型的长度来确保清理所有现有的点
          const currentPositionsLength = model.positions.length;
          
          // 先清除所有现有的点和标签
          // 1. 清理primitive模型中的点和标签 - 使用当前长度确保清理完整
          for (let i = 0; i < currentPositionsLength; i++) {
            const pointId = baseId + 'linePointEntity' + i;
            const labelId = pointId + 'label';
            
            const pointEntity = primitiveModels.get(pointId);
            const labelEntity = primitiveModels.get(labelId);
            
            if (pointEntity) {
              store.getters.getPointPrimitiveColl.remove(pointEntity);
              primitiveModels.delete(pointId);
            }
            
            if (labelEntity) {
              store.getters.getLabelPrimitiveColl.remove(labelEntity);
              primitiveModels.delete(labelId);
            }
          }
          
          // 2. 清理entity中的点和标签
          const entitiesToRemove = [];
          for (let i = 0; i < entities.length; i++) {
            if (entities[i].id && 
                typeof entities[i].id === 'string' && 
                (entities[i].id.includes(baseId + 'linePointEntity'))) {
              entitiesToRemove.push(entities[i]);
            }
          }
          
          entitiesToRemove.forEach(entity => {
            window.$viewer.entities.remove(entity);
          });
          
          // 先恢复线的原始位置
          model.positions = originalPositionsArray;
          
          // 重新创建所有点和标签 - 基于原始位置数组长度
          for (let i = 0; i < originalPositionsArray.length; i++) {
            const pos = originalPositionsArray[i];
            const pointId = baseId + 'linePointEntity' + i;
            
            // 添加点
            const pointEntity = createPoint(pos, pointId, true);
            store.commit('SET_PrimitiveModel', { key: pointId, value: pointEntity });
            
            // 添加标签
            const labelId = pointId + 'label';
            const labelEntity = createLabel(pos, i, labelId, 'linePointLabelNum', true);
            store.commit('SET_PrimitiveModel', { key: labelId, value: labelEntity });
          }
          
          // 更新相关实体的位置
          if (originalPositionsArray.length > 0) {
            const firstPosition = originalPositionsArray[0];
            const dialogEntity = primitiveModels.get(baseId + 'dialogPosition');
            const iconEntity = primitiveModels.get(baseId + 'dialogPosition_icon');
            const numEntity = primitiveModels.get(baseId + 'dialogPosition_insNum');
            const modelEntity = primitiveModels.get(baseId);
            
            if (dialogEntity) {
              dialogEntity.position = firstPosition;
            }
            
            if (iconEntity) {
              iconEntity.position = firstPosition;
            }
            
            if (numEntity) {
              numEntity.position = firstPosition;
            }
            
            if (modelEntity) {
              // 设置模型朝向和位置
              const hpr = new Cesium.HeadingPitchRoll(40, Cesium.Math.toRadians(90), -80);
              const orientation = Cesium.Transforms.headingPitchRollToFixedFrame(firstPosition, hpr);
              modelEntity.modelMatrix = orientation;
              let modelRunPattern = runPatternDataMap.get(baseId);
              if(modelRunPattern) {
                modelRunPattern.patternAgents.forEach(item => {
                  if(item.asmParentPath !== item.agentId) {
                    let childAgent = item.asmParentPath.split('/')[1]
                    let childAgentEntity = store.getters.getPrimitiveModel.get(childAgent)
                    if(childAgentEntity) {
                      childAgentEntity.modelMatrix = orientation;
                    }
                  }
                })
              }
            }
          }
        }
        runPatternDataMap.clear();
      }
      
      // 显示模型
      const instance = store.getters.getInitInstance.get(id);
      if(instance) {
        model.show = true;
      }
      if(id.includes('dialogPosition_deleteIcon')) {
        model.show = true;
      }
    });
    
  } else {
    
    // 如果保存，应用新样式
    primitiveModels.forEach((model, id) => {
      setTimeout(() => {
        if (id.endsWith('lineEntity')) {
          // 应用实线样式
          model.material = Cesium.Material.fromType('Color', {
            color: Cesium.Color.fromCssColorString('#0033A0')
          });
        }
      },200)
      let instance = store.getters.getInitInstance.get(id);
      if(instance) {
        model.show = true;
      }
      let deleteIconEntity = primitiveModels.get(id + 'dialogPosition_deleteIcon');
      if(deleteIconEntity) {
        let dialogEntity = primitiveModels.get(id + 'dialogPosition');
        deleteIconEntity.position = dialogEntity.position;
        deleteIconEntity.show = true;
      }
      // 恢复标牌文字显示
      let canvasLabelEntity = primitiveModels.get(id + 'dialogPosition_canvasLabel');
      if(canvasLabelEntity) {
        canvasLabelEntity.show = true;
      }
      // 恢复标牌图标显示
      let iconLabelEntity = primitiveModels.get(id + 'dialogPosition_icon');
      if(iconLabelEntity) {
        iconLabelEntity.show = true;
      }
    });
    
    // 应用 entities 新样式
    for (let i = 0; i < entities.length; i++) {
      const entity = entities[i];
      if (entity.polyline) {
        entity.polyline.width = 2.0;
        entity.polyline.material = Cesium.Color.fromCssColorString('#0033A0');
      }
    }
    saveAgentInstancePattern();
  }
  // 清除中点
  clearMidPoints();
  // 清除选中状态
  if (selectedLine.value) {
    unselectLine();
  }
  
  if (selectedPoint.value) {
    unselectPoint();
  }
  
  // 清除事件处理器
  if (handler.value) {
    handler.value.destroy();
    handler.value = null;
  }
  
  // 确保重新启用地图拖拽
  window.$viewer.scene.screenSpaceCameraController.enableRotate = true;
  window.$viewer.scene.screenSpaceCameraController.enableTranslate = true;
  window.$viewer.scene.screenSpaceCameraController.enableZoom = true;
  window.$viewer.scene.screenSpaceCameraController.enableTilt = true;
  window.$viewer.scene.screenSpaceCameraController.enableLook = true;
  
  // 清除存储的原始样式和位置
  originalStyles.value.clear();
  originalPositions.value.clear();
  
  if (!save) {
    message.info('已取消编辑，恢复原始位置');
  } else {
    message.success('已保存编辑的位置');
  }
};

//保存编辑的实例的运行样式
const saveAgentInstancePattern = async () => {
  //循环runPatternDataMap
  await runPatternDataMap.forEach(async (runPatternData, agentId) => {
    //找到agentId对应的线转换为经纬度，替换runPatternData.patternData.patternAgents.wpsCore
    let lineId = agentId + 'lineEntity';
    let lineEntity = store.getters.getPrimitiveModel.get(lineId);
    let positions = lineEntity.positions
    //把Qex: -3004660.2195620076y: 4962637.797277041z: 2641559.3179433714转换为经纬度
    let lineWps = positions.map(position => {
      const cartographic = Cesium.Cartographic.fromCartesian(position);
      return[ 
        parseFloat(Cesium.Math.toDegrees(cartographic.longitude).toFixed(6)),
        parseFloat(Cesium.Math.toDegrees(cartographic.latitude).toFixed(6)),
        parseFloat(cartographic.height.toFixed(2))
      ]
    });
    let newRunPatternData
    runPatternData.patternAgents.forEach(agent => {
      let newRunpatternWps = []
      if(agent.agentId === agentId) {
        // 保存原有的所有waypoint的高度信息，确保每个点保持自己的高度
        const originalWps = agent.waypoints[agent.waypointsIndexActive].wps;
        lineWps.forEach((wps, index) => {
          // 确保使用每个waypoint自己的原始高度，不使用实时位置的高度
          let originalHeight, originalSpeed, originalYaw;
          
          if (originalWps[index] && originalWps[index].wpsCore) {
            // 使用原始保存的高度、速度、偏航角
            originalHeight = originalWps[index].wpsCore[2];
            originalSpeed = originalWps[index].wpsCore[3];
            originalYaw = originalWps[index].wpsCore[4];
          } else {
            // 如果原始数据不存在，使用默认值，但不使用其他点的高度
            originalHeight = 0;
            originalSpeed = 1;
            originalYaw = 0;
          }
          
          newRunpatternWps.push({
            pitch: 0,
            roll: 0,
            speed: 0,
            useExt: 0,
            wpsCore: [wps[0], wps[1], originalHeight, originalSpeed, originalYaw],
            yaw: 0,
            yawEx: 0
          })
        })
        agent.waypoints[agent.waypointsIndexActive].wps = newRunpatternWps
        newRunPatternData = agent.waypoints[agent.waypointsIndexActive]
        
        // 更新模型、标牌、军标的位置
        if (positions.length > 0) {
          const firstPosition = positions[0];
          const primitiveModels = store.getters.getPrimitiveModel;
          
          // 更新模型位置
          const modelEntity = primitiveModels.get(agentId);
          if (modelEntity) {
            const hpr = new Cesium.HeadingPitchRoll(40, Cesium.Math.toRadians(90), -80);
            const orientation = Cesium.Transforms.headingPitchRollToFixedFrame(firstPosition, hpr);
            modelEntity.modelMatrix = orientation;
          }
          
          // 更新标牌位置
          const dialogEntity = primitiveModels.get(agentId + 'dialogPosition');
          if (dialogEntity) {
            dialogEntity.position = firstPosition;
          }
          
          // 更新图标位置
          const iconEntity = primitiveModels.get(agentId + 'dialogPosition_icon');
          if (iconEntity) {
            iconEntity.position = firstPosition;
          }
          
          // 更新军标位置
          const numEntity = primitiveModels.get(agentId + 'dialogPosition_insNum');
          if (numEntity) {
            numEntity.position = firstPosition;
          }
          
          // 更新删除图标位置
          const deleteIconEntity = primitiveModels.get(agentId + 'dialogPosition_deleteIcon');
          if (deleteIconEntity) {
            deleteIconEntity.position = firstPosition;
          }
          
          // 更新标牌文字位置
          const canvasLabelEntity = primitiveModels.get(agentId + 'dialogPosition_canvasLabel');
          if (canvasLabelEntity) {
            canvasLabelEntity.position = firstPosition;
          }
          
          // 更新标牌图标位置
          const iconLabelEntity = primitiveModels.get(agentId + 'dialogPosition_icon');
          if (iconLabelEntity) {
            iconLabelEntity.position = firstPosition;
          }
        }
      }
      if(agent.asmParentPath !== agentId) {
        //如果agentId不等于asmParentPath，则说明是子实例
        let parentPath = agent.asmParentPath.split('/')
        //如果是子实例，那么就获取到父级实例的id找到父级模型的位置，然后把父级实例的位置赋值给子实例
        let parentId = parentPath[0]
        let parentModel = store.getters.getPrimitiveModel.get(parentId)
        let parentPositions = parentModel.modelMatrix;
        let childId = parentPath[parentPath.length - 1]
        let childModel = store.getters.getPrimitiveModel.get(childId)
        if(childModel) {
          childModel.modelMatrix = parentPositions
        }
      }
    });
    updateWayPoint({
      patternSig: runPatternData.patternSig,
      agentId: agentId,
      ...newRunPatternData
    }).then(res => {
      if(res.code !== 200) {
        message.error(res.message)
      }
    })
  })
  runPatternDataMap.clear();
}

// 在组件卸载时清理
onUnmounted(() => {
  // if (isEditMode.value) {
    // exitEditMode(false);
  // }
  
  if (handler.value) {
    handler.value.destroy();
    handler.value = null;
  }
});

// 导出方法供父组件调用
defineExpose({
  toggleEditMode,
  saveEdit,
  cancelEdit
});

</script>

<style>
.cesium-edit-mode-button {
  position: relative;
  z-index: 100;
}

/* 设置下拉菜单样式 */
.cesium-edit-mode-button .daisy-dropdown-content {
  position: absolute;
  z-index: 1000;
  visibility: visible !important;
  opacity: 1 !important;
  display: block !important;
  min-width: 200px;
  /* 确保在右侧显示 */
  left: auto;
  right: 0;
  margin-right: -10px;
}

/* 确保下拉框始终显示 */
.cesium-edit-mode-button .daisy-dropdown-open .daisy-dropdown-content {
  visibility: visible !important;
  opacity: 1 !important;
  display: block !important;
}

/* 编辑确认弹窗样式 */
.edit-confirm-popup {
  position: relative;
  display: inline-block;
}

.edit-confirm-content {
  position: absolute;
  background: var(--b1, #ffffff);
  border: 1px solid rgba(0,0,0,0.1);
  box-shadow: 0 4px 8px rgba(0,0,0,0.1);
  border-radius: 0.5rem;
  width: 200px;
  right: auto;
  top: 30px;
  right: 0;
  z-index: 1000;
}

/* 暗色主题适配 */
[data-theme="dark"] .edit-confirm-content {
  background: var(--b1, #1d232a);
  border-color: rgba(255,255,255,0.1);
}

/* 移动设备适配 */
@media (max-width: 640px) {
  .edit-confirm-content {
    width: 180px;
    margin-left: -150px;
  }
}
</style>
