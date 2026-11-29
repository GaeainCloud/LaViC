<template>
  <!-- 新的前台选择实例绘制航路 -->
    <div v-if="showDropdown" class="webDrawSelect">
      <a-select @change="changeCheckValue(2)" style="min-width: 200px;" placeholder="请选择实例" v-model:value="entityForm.checkValue">
          <a-select-option v-for="(item,index) in selectEntityList" :value="item.agentKey">{{ item.agentName }}</a-select-option>
      </a-select>
    </div>

    <!-- <div :style="{ right: showDropEntity ? '20vw' : '2rem' }" class="operateModule">
      <div @click="showDrop">{{ showDropEntity ? '隐藏' : '显示' }}</div>
      <a-drawer :mask="false" width="20vw" :closable="false" style="height: 50vh !important; position: absolute !important;top: 50% !important;margin-top: -25vh !important;box-shadow: none !important;" :open="showDropEntity" @close="onClose">
          <a-form :label-col="{style: { width: '90px'}}" :model="entityForm" style="color: #fff;">
              <a-form-item >
                <template  #label>
                  <div>
                    <span style="color: red;">*</span>
                    实例/实体
                  </div>
                </template>
                  <a-radio-group v-model:value="entityForm.isExample" @change="changeExampleType" name="radioGroup">
                      <a-radio value="1">实例</a-radio>
                      <a-radio value="2">实体</a-radio>
                  </a-radio-group>
              </a-form-item>
              <a-form-item v-if="entityForm.isExample == 2" label="实体">
                  <a-select @change="changeCheckValue(2)" v-model:value="entityForm.checkValue">
                      <a-select-option v-for="(item,index) in selectEntityList" :value="item.agentKey">{{ item.agentName }}</a-select-option>
                  </a-select>
              </a-form-item>
              <a-form-item v-if="entityForm.isExample == 1" label="实例">
                  <a-select @change="changeCheckValue(1)" v-model:value="entityForm.checkValue">
                      <a-select-option v-for="(item,index) in selectExampleList" :value="item.agentId">{{ item.agentName }}</a-select-option>
                  </a-select>
              </a-form-item>
          </a-form>
          <a-table :columns="columns" :data-source="wayPoiintData.wps" class="table" :pagination="false">
            <template v-slot:bodyCell="{ column, record, index }">
              <template v-if="column.key === 'referenceHei'">
                <a-select @change="changeWayPointLine(4, record.pointReferenceHei, index)"
                  v-model:value="record.pointReferenceHei" style="width: 120px">
                  <a-select-option :value="0">参考海面</a-select-option>
                  <a-select-option :value="1">参考地面</a-select-option>
                </a-select>
              </template>
              <template v-else-if="column.key === 'latitude'">
                <a-input @blur="changeWayPointLine(2, record.latitude, index)" v-model:value="record.latitude" />
              </template>

              <template v-else-if="column.key === 'height'">
                <a-input @blur="changeWayPointLine(3, record.height, index)" v-model:value="record.height" />
              </template>

              <template v-else-if="column.key === 'longitude'">
                <a-input @blur="changeWayPointLine(1, record.longitude, index)" v-model:value="record.longitude" />
              </template>
            </template>
          </a-table>
          <div style="text-align: center;padding: 20px 0;">
            <a-button :disabled="isShowClear" @click="showCheckMap">绘制航线</a-button>
            <a-button @click="clearDraw" style="margin-left: 20px;" :disabled="!isShowClear">清除绘制</a-button>
          </div>
          <div style="text-align: center;padding: 20px 0;">
            <a-button @click="onClose">取消</a-button>
            <a-button type="primary" style="margin-left: 20px;" @click="submitRunStyle">确认</a-button>
          </div>
      </a-drawer>
    </div> -->
  </template>
  
  <script setup>
  import { ref,onMounted ,defineEmits,nextTick} from "vue"
  import { getAllInstance,getAllAgent,updateAgentPattern } from '../utils/cesium.js'
  import  Draw from '/public/js/drawMap.js'
  import { useStore } from 'vuex';

  const store = useStore(); // 获取 Vuex store 实例
  let viewer = ref(null)
  let showDropEntity = ref(false)
  let entityForm = ref({
      isExample: '1'
  })
  let selectEntityList = ref([])
  let selectExampleList = ref([])
  let draw
  let isShowClear = ref(false)
  const wayPoiintData = ref({
    wps: [],
  })
  const wayPointsEntityId = ref([])
  const wayLineEntityID = ref('')
  const columns = [
    {
      title: '经度',
      dataIndex: 'longitude',
      key: 'longitude'
    },
    {
      title: '纬度',
      dataIndex: 'latitude',
      key: 'latitude',
    },
    {
      title: '高度',
      dataIndex: 'height',
      key: 'height',
    },{
        title: '参考高',
        dataIndex: 'pointReferenceHei',
        key: 'pointReferenceHei',
    }
  ];
let lineEntity = null;
let ellipseEntity = null;
let checkAgentKey = ref('')
  
  const props = defineProps({
      wayPointViewer: {
          type: Object,
          default: () => null
      }
  });
  const emit = defineEmits(['webAddAgent','webExample']);
  nextTick(() => {
    viewer.value = props.wayPointViewer
  })
  
  //生命周期
  onMounted(() => {
    
  })
  
  //函数

  //点击提交运行样式，向运行样式中添加实例和航线
  const submitRunStyle =() => {
    let AId,AKey
    if(entityForm.value.isExample == 1) {
      //实例
      AId = entityForm.value.checkValue
      AKey = checkAgentKey.value
    }else {
      //实体
      AId = ''
      AKey =entityForm.value.checkValue
    }
    
    updateAgentPattern( {
    "patternAgents": [
      {
        "agentEntityId": "string",
        "agentIcon": "string",
        "agentId": AId,
        "agentInstId": "string",
        "agentKey": AKey,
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
        "clusterCodes": [
          "string"
        ],
        "iffcode": "string",
        "speed0": 0,
        "waypoints": [
          {
            "wps": wayPoiintData.value.wps,
            "wpsFrame": 0,
            "wpsGenFences": [
              {}
            ],
            "wpsGenPOIs": [
              {}
            ],
            "wpsGenTimeConsumed": 0,
            "wpsKeyword": "string",
            "wpsPathPlanner": "string",
            "wpsTalk": [
              "string"
            ],
            "wpsUsage": "string"
          }
        ]
      }
    ],
    "patternName": "string",
    "patternNameI18n": "string",
    "patternNote": "string",
    // "timelines": [
    //   {
    //     "timeEventAgentId": "string",
    //     "timeEventAgentInfo": {},
    //     "timeEvents": [
    //       {
    //         "axnsTimeOut": [
    //           {
    //             "axnCondGate": [
    //               "string"
    //             ],
    //             "axnDefaultParams": {},
    //             "axnDefaultParamsExt": [
    //               "string"
    //             ],
    //             "axnKeyword": "string",
    //             "axnQueryDialog": true,
    //             "axnTimingOffset": 0
    //           }
    //         ],
    //         "baseEventType": "string",
    //         "timeEventDependencies": [
    //           "string"
    //         ],
    //         "timeEventEnd": "string",
    //         "timeEventId": "string",
    //         "timeEventName": "string",
    //         "timeEventPayloads": [
    //           "string"
    //         ],
    //         "timeEventStart": "string"
    //       }
    //     ]
    //   }
    // ]
  }).then(res => {
      if(res.code == 200) {
        emit('webAddAgent',)
        agentkey,patternKey
      }
    })
  }

  //点击清除绘制
  const clearDraw =() => {
    viewer.value.entities.removeById(wayLineEntityID.value);
    for (const way of wayPointsEntityId.value) {
        viewer.value.entities.removeById(way);
    }
    isShowClear.value = false
    wayPoiintData.value.wps = []
  }
 
  //改变选中的实体或实例时
  const changeCheckValue = (num) => {
    if(num == 1) {
        //实例
        for (const iterator of selectExampleList.value) {
            if(iterator.agentId == entityForm.value.checkValue) {
                checkAgentKey.value = iterator.agentKey
                if(wayPoiintData.value.wps.length > 0) {
                  let wayPointsEntity = viewer.value.entities.add({
                      position: Cesium.Cartesian3.fromDegrees(Number(wayPoiintData.value.wps[0].longitude), Number(wayPoiintData.value.wps[0].latitude), Number(wayPoiintData.value.wps[0].height)),
                      model: {
                          uri: iterator.modelUrlSlim, // 你的箭头模型的路径
                          color: Cesium.Color.WHITE.withAlpha(0.5), // 添加这行使模型半透明
                          scale: 1.0, // 初始大小
                          maximumScale: 20000,
                      },
                      label: { // 添加标签
                          text: iterator.agentName, // 文字内容
                          show: true, // 是否显示
                          font: '20px sans-serif', // 字体和大小
                          fillColor: Cesium.Color.WHITE, // 文字颜色
                          outlineColor: Cesium.Color.BLACK, // 文字轮廓颜色
                          outlineWidth: 2, // 文字轮廓宽度
                          style: Cesium.LabelStyle.FILL_AND_OUTLINE, // 文字样式
                          verticalOrigin: Cesium.VerticalOrigin.BOTTOM, // 垂直对齐方式
                          pixelOffset: new Cesium.Cartesian2(0, -20) // 偏移量，使标签显示在模型的上方
                      }
                  });
                  wayPoiintData.value.modelEntity = wayPointsEntity.id
                }else{
                  wayPoiintData.value.modelEntity = ''
                  wayPoiintData.value.modelUrlSlim = iterator.modelUrlSlim
                  wayPoiintData.value.agentName = iterator.agentName
                }
                return
            }
        }
    }else{
        //实体
        for (const iterator of selectEntityList.value) {
            if(iterator.agentKey == entityForm.value.checkValue) {
              if(wayPoiintData.value.wps.length > 0) {
                let wayPointsEntity = viewer.value.entities.add({
                    position: Cesium.Cartesian3.fromDegrees(Number(wayPoiintData.value.wps[0].longitude), Number(wayPoiintData.value.wps[0].latitude), Number(wayPoiintData.value.wps[0].height)),
                    model: {
                        uri: iterator.modelUrlSlim, // 你的箭头模型的路径
                        color: Cesium.Color.WHITE.withAlpha(0.5), // 添加这行使模型半透明
                        scale: 1.0, // 初始大小
                        maximumScale: 20000,
                    },
                    label: { // 添加标签
                        text: iterator.agentName, // 文字内容
                        show: true, // 是否显示
                        font: '20px sans-serif', // 字体和大小
                        fillColor: Cesium.Color.WHITE, // 文字颜色
                        outlineColor: Cesium.Color.BLACK, // 文字轮廓颜色
                        outlineWidth: 2, // 文字轮廓宽度
                        style: Cesium.LabelStyle.FILL_AND_OUTLINE, // 文字样式
                        verticalOrigin: Cesium.VerticalOrigin.BOTTOM, // 垂直对齐方式
                        pixelOffset: new Cesium.Cartesian2(0, -20) // 偏移量，使标签显示在模型的上方
                    }
                });
                wayPoiintData.value.modelEntity = wayPointsEntity.id
              }else{
                wayPoiintData.value.modelEntity = ''
                wayPoiintData.value.modelUrlSlim = iterator.modelUrlSlim
                wayPoiintData.value.agentName = iterator.agentName
              }
              return
            }
        }
    }
  }

  //改变实例或实体时
  const changeExampleType = () => {
    if(entityForm.value.checkValue != '') {
        entityForm.value.checkValue = ''
        viewer.value.entities.removeById(wayPoiintData.value.modelEntity);
    }
  }

  //获取到所有的实体
  const getAllAgentData = () => {
    getAllAgent({
      campSig: store.getters.getUserCheckCampSig.campSig,
      agentKwd: "",
      pageNum: 1,
      pageSize: 9999
    }).then(res => {
        if(res.code === 200) {
            selectEntityList.value = res.data.content
        }
    })
  }

  //获取到所有实例
    const getAllIns = () => {
        getAllInstance({
            campSig: store.getters.getUserCheckCampSig.campSig,
            pageNum: 1,
            pageSize: 9999
        }).then(res => {
            if(res.code == 200) {
                selectExampleList.value = res.data.content
            }
        })
    }

  //输入结束后光标离开输入框时触发改变任务路径位置和poi的修改
    const changeWayPointLine = (num, value, index) => {
        if (num == 1) {
        wayPoiintData.value.wps[index].wpsCore[0] = value
        } else if (num == 2) {
        wayPoiintData.value.wps[index].wpsCore[1] = value
        } else if (num == 3) {
        wayPoiintData.value.wps[index].wpsCore[2] = value
        } else if (num == 4) {
        wayPoiintData.value.wps[index].wpsCore[3] = value
        } else if (num == 5) {
        wayPoiintData.value.wps[index].wpsCore[4] = value
        }
        let pos = Cesium.Cartesian3.fromDegrees(Number(wayPoiintData.value.wps[index].longitude), Number(wayPoiintData.value.wps[index].latitude), wayPoiintData.value.wps[index].height)
        let entity = viewer.value.entities.getById(wayPointsEntityId.value[index])
        entity.position = pos //改变点的位置
        const positions = wayPoiintData.value.wps.map(coord => {
        return Cesium.Cartesian3.fromDegrees(coord[0], coord[1], coord[2])
        })
        if (index == 0 && wayPoiintData.value.modelEntity) {
            let model = viewer.value.entities.getById(wayPoiintData.value.modelEntity)
            model.position = pos //改变点的位置
        }
        if (lineEntity) {
            const longitude = Cesium.Math.toRadians(wayPoiintData.value.wps[index].wpsCore[0]);
            const latitude = Cesium.Math.toRadians(wayPoiintData.value.wps[index].wpsCore[1]);
            const height = Number(wayPoiintData.value.wps[index].wpsCore[2]);
            lineEntity.polyline.positions = [
                Cesium.Cartesian3.fromRadians(longitude, latitude, 0),
                Cesium.Cartesian3.fromRadians(longitude, latitude, height)
            ];
        }
    }
   // 定义绘制完成回调函数
   const drawCompleteCallback = (lineData,pointsE,lineE) => {
        // 在这里处理绘制完成的信息，可以将信息存储到组件的数据中，或者执行其他操作
        // 这里可以添加你的逻辑，例如保存数据到组件的数据对象或向父组件传递数据
        if (pointsE.length > 0) {
            wayPointsEntityId.value = []
            for (const itemPoint of pointsE) {
            wayPointsEntityId.value.push(itemPoint.id)
            }
        }
        if (lineE) {
            wayLineEntityID.value = lineE.id
        }
        if (lineData.line.length > 0) {
            for (const lineItem of lineData.line[0].positions) {
                wayPoiintData.value.wps.push({
                    "wpsCore": lineItem,
                    "pitch": 0,
                    "roll": 0,
                    "speed": 0,
                    "useExt": 0,
                    "yaw": 0,
                    "yawEx": 0
                })
            }
            for (let index = 0; index < wayPoiintData.value.wps.length; index++) {
                const element = wayPoiintData.value.wps[index];
                element.longitude = element.wpsCore[0].toFixed(7)
                element.latitude = element.wpsCore[1].toFixed(7)
                element.height = element.wpsCore[2]
                element.pointReferenceHei = 1
                if (index == 0) {
                element.number = 0
                } else {
                element.number = wayPoiintData.value.wps[index - 1].number + 10
                }
            }
            if(entityForm.value.checkValue) {
              let pos = Cesium.Cartesian3.fromDegrees(Number(wayPoiintData.value.wps[0].longitude), Number(wayPoiintData.value.wps[0].latitude), wayPoiintData.value.wps[0].height)
              if(wayPoiintData.value.modelEntity) {
                let model = viewer.value.entities.getById(wayPoiintData.value.modelEntity)
                model.position = pos //改变点的位置
              }else{
                let wayPointsEntity = viewer.value.entities.add({
                      position: pos,
                      model: {
                          uri: wayPoiintData.value.modelUrlSlim, // 你的箭头模型的路径
                          color: Cesium.Color.WHITE.withAlpha(0.5), // 添加这行使模型半透明
                          scale: 1.0, // 初始大小
                          maximumScale: 20000,
                      },
                      label: { // 添加标签
                          text: wayPoiintData.value.agentName, // 文字内容
                          show: true, // 是否显示
                          font: '20px sans-serif', // 字体和大小
                          fillColor: Cesium.Color.WHITE, // 文字颜色
                          outlineColor: Cesium.Color.BLACK, // 文字轮廓颜色
                          outlineWidth: 2, // 文字轮廓宽度
                          style: Cesium.LabelStyle.FILL_AND_OUTLINE, // 文字样式
                          verticalOrigin: Cesium.VerticalOrigin.BOTTOM, // 垂直对齐方式
                          pixelOffset: new Cesium.Cartesian2(0, -20) // 偏移量，使标签显示在模型的上方
                      }
                  });
                  wayPoiintData.value.modelEntity = wayPointsEntity.id
              }
            }
           
            // canvasAddModel()
        }

        let selectedPoint = null;
        let isEditing = false;
        let originalPosition
        let selectedPolygon
        const handler = new Cesium.ScreenSpaceEventHandler(viewer.value.scene.canvas);
        handler.setInputAction((movement) => {
            const pickedObject = viewer.value.scene.pick(movement.position);
            if (!pickedObject) {
                return
            }
            if (wayPointsEntityId.value.includes(pickedObject.id.id)) {
            if (Cesium.defined(pickedObject) && Cesium.defined(pickedObject.id) && pickedObject.id.point) {
                // 如果已经选中了一个点，那么删除之前创建的椭圆和线
                if (selectedPoint) {
                    viewer.value.entities.remove(ellipseEntity);
                    viewer.value.entities.remove(lineEntity);
                }
                selectedPoint = pickedObject.id;
                const position = selectedPoint.position.getValue(Cesium.JulianDate.now());
                const cartographic = Cesium.Cartographic.fromCartesian(position);
                const longitude = Cesium.Math.toDegrees(cartographic.longitude);
                const latitude = Cesium.Math.toDegrees(cartographic.latitude);
                // 创建一个椭圆实体
                ellipseEntity = viewer.value.entities.add({
                position: Cesium.Cartesian3.fromDegrees(longitude, latitude, 0),
                ellipse: {
                    semiMinorAxis: 20.0,
                    semiMajorAxis: 20.0,
                    height: 0,
                    material: Cesium.Color.GREEN.withAlpha(0.5),
                    outline: true,
                    outlineColor: Cesium.Color.BLACK,
                    distanceDisplayCondition: new Cesium.DistanceDisplayCondition(0, 20000)
                }
                });
                // 创建一条线连接选中的点和椭圆
                lineEntity = viewer.value.entities.add({
                polyline: {
                    positions: [position, Cesium.Cartesian3.fromDegrees(longitude, latitude, 0)],
                    width: 1,
                    material: Cesium.Color.WHITE
                }
                });
            } else {
                // 如果点击的不是一个点，那么删除椭圆和线
                if (selectedPoint) {
                    viewer.value.entities.remove(ellipseEntity);
                    viewer.value.entities.remove(lineEntity);
                    selectedPoint = null;
                }
            }
            }
        }, Cesium.ScreenSpaceEventType.LEFT_CLICK);
        handler.setInputAction((movement) => {
            const pickedObject = viewer.value.scene.pick(movement.position);
            if (!pickedObject) {
            return
            }
            if(!ellipseEntity) {
            return
            }
            if (Cesium.defined(pickedObject) && Cesium.defined(pickedObject.id) && ellipseEntity.id == pickedObject.id.id) {
            // 开始编辑
            isEditing = true;
            // 保存被选中的面
            selectedPolygon = pickedObject.id;
            // // 保存面的原始位置
            // originalPosition = selectedPolygon.position.getValue(Cesium.JulianDate.now());
            }
        }, Cesium.ScreenSpaceEventType.LEFT_DOUBLE_CLICK);

        handler.setInputAction((movement) => {
            if (isEditing) { 
            // 计算鼠标移动的距离
            const ray = viewer.value.camera.getPickRay(movement.endPosition);
            const cartesian = viewer.value.scene.globe.pick(ray, viewer.value.scene);
            if (cartesian) {
                // 获取选中点的原始高度
                selectedPolygon.position = cartesian;
                const position = selectedPoint.position.getValue(Cesium.JulianDate.now());
                const newCartographic = Cesium.Cartographic.fromCartesian(cartesian);
                const positionCartographic = Cesium.Cartographic.fromCartesian(position);
                const longitude = Cesium.Math.toDegrees(positionCartographic.longitude);
                const latitude = Cesium.Math.toDegrees(positionCartographic.latitude);

                const positionHeight = positionCartographic.height;
                // 使用原始高度创建新的位置
                const newPointPosition = Cesium.Cartesian3.fromRadians(newCartographic.longitude, newCartographic.latitude, positionHeight);
                selectedPoint.position = newPointPosition;
                wayPoiintData.value.wps[0].longitude = longitude.toFixed(7)
                wayPoiintData.value.wps[0].latitude = latitude.toFixed(7)
                wayPoiintData.value.wps[0].height = positionHeight
                wayPoiintData.value.wps[0].wpsCore[0] = longitude
                wayPoiintData.value.wps[0].wpsCore[1] = latitude
                wayPoiintData.value.wps[0].wpsCore[2]= positionHeight
                // 更新 Polyline 的位置
                let polylinePositions = new Cesium.CallbackProperty(() => {
                return [Cesium.Cartesian3.fromRadians(newCartographic.longitude, newCartographic.latitude, 0), selectedPoint.position.getValue(Cesium.JulianDate.now())];
                }, false);
                lineEntity.polyline.positions = polylinePositions;
                // 仅更新经纬度而不更新高度
            }
            }
        }, Cesium.ScreenSpaceEventType.MOUSE_MOVE);

        handler.setInputAction(() => {
            // 结束编辑
            isEditing = false;
        }, Cesium.ScreenSpaceEventType.RIGHT_CLICK);
    };
    //点击开始绘制
    const showCheckMap = () => {
        draw = null
        isShowClear.value = true
        draw = new Draw(viewer.value,drawCompleteCallback)  //viewer 初始化的cesium对象
        draw.drawLine()//绘制线
    }
  //把模型添加到第一个点
const canvasAddModel = () => {
  let modelEntity
  if (wayPoiintData.value.modelEntity) {
    viewer.value.entities.removeById(wayPoiintData.value.modelEntity);
    wayPoiintData.value.modelEntity = null
    modelEntity = modelEntity = viewer.value.entities.add({
      position: Cesium.Cartesian3.fromDegrees(wayPoiintData.value.wps[0].longitude, wayPoiintData.value.wps[0].latitude, wayPoiintData.value.wps[0].height),
      model: {
        uri: AgentModelUrl.value,
        scale: 1.0,
        minimumPixelSize: 128,
        maximumScale: 20000
      }
    });
    wayPoiintData.value.modelEntity = modelEntity.id
  } else {
    modelEntity = viewer.value.entities.add({
      position: Cesium.Cartesian3.fromDegrees(wayPoiintData.value.wps[0].longitude, wayPoiintData.value.wps[0].latitude, wayPoiintData.value.wps[0].height),
      model: {
        uri: AgentModelUrl.value,
        scale: 1.0,
        minimumPixelSize: 128,
        maximumScale: 20000
      }
    });
    wayPoiintData.value.modelEntity = modelEntity.id
  }
  // 获取线段的第一个点和第二个点
  let point1 = Cesium.Cartesian3.fromDegrees(wayPoiintData.value.wps[0].longitude, wayPoiintData.value.wps[0].latitude, wayPoiintData.value.wps[0].height);
  let point2 = Cesium.Cartesian3.fromDegrees(wayPoiintData.value.wps[1].longitude, wayPoiintData.value.wps[1].latitude, wayPoiintData.value.wps[1].height);

  // 计算从模型的当前位置到线段的下一个点的四元数
  let direction = Cesium.Cartesian3.subtract(point1, point2, new Cesium.Cartesian3()); // 取反方向
  direction = Cesium.Cartesian3.normalize(direction, new Cesium.Cartesian3());
  let right = Cesium.Cartesian3.cross(direction, Cesium.Cartesian3.UNIT_Z, new Cesium.Cartesian3());
  right = Cesium.Cartesian3.normalize(right, right);
  let up = Cesium.Cartesian3.cross(right, direction, new Cesium.Cartesian3());
  let rotationMatrix = new Cesium.Matrix3();
  Cesium.Matrix3.setColumn(rotationMatrix, 0, right, rotationMatrix);
  Cesium.Matrix3.setColumn(rotationMatrix, 1, direction, rotationMatrix);
  Cesium.Matrix3.setColumn(rotationMatrix, 2, up, rotationMatrix);
  let orientation = Cesium.Quaternion.fromRotationMatrix(rotationMatrix);

  // 添加俯仰角
  let pitch = Cesium.Math.toRadians(25);
  let hpr = new Cesium.HeadingPitchRoll(0, pitch, 0);
  let pitchQuaternion = Cesium.Quaternion.fromHeadingPitchRoll(hpr);
  orientation = Cesium.Quaternion.multiply(orientation, pitchQuaternion, new Cesium.Quaternion());
  // 设置模型的朝向
  modelEntity.orientation = orientation;
}
  //关闭弹窗
  const onClose = () => {
      showDropEntity.value = false
  }
  
  const showDrop =() => {
      showDropEntity.value = !showDropEntity.value
      if(showDropEntity.value) {
        getAllIns()
        getAllAgentData()
      }
  }
  
  
  
  </script>
  
  <style lang="scss">
  .operateModule{
      position: fixed;
      top: 50vh;
      right: 2rem;
      user-select: none;
      color: #fff;
      padding: 5px 15px;
      border-radius: 5px;
      cursor: pointer;
      background-color: rgba($color: #000000, $alpha: 0.5);
      margin-top: -15px;
  }
  // .ant-drawer .ant-drawer-content{
  // background: rgba($color: #000000, $alpha: 0.5) !important;
  // }
  .operateModule .drawOpera{
      
  }

  .webDrawSelect{
    position: absolute;
    top: 100px;
  }
  </style>
  