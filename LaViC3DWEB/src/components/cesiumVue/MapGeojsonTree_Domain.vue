<template>
  <div v-if="sceneList.length > 0" class="geojsonTreeDomainDiv">
    <select v-model="checkSceneId" class="daisy-select daisy-select-bordered w-full max-w-xs mb-4" 
      @change="handleChangeAgentInfoToGaeactor(checkSceneId)">
      <option disabled selected>请选择感知范围</option>
      <option v-for="(item, index) in sceneList" :key="item.sensingMediaModsig"
        :value="item.sensingMediaModsig">{{ '感知范围' + (index + 1) }}</option>
    </select>

    <div role="tablist" class="daisy-tabs daisy-tabs-lifted mb-4">
      <input type="radio" name="domain_tabs" @click="activeKey = '1'" class="daisy-tab" 
        :class="{ 'daisy-tab-active': activeKey === '1' }" aria-label="基本信息" />
      <input type="radio" name="domain_tabs" @click="activeKey = '2'" class="daisy-tab" 
        :class="{ 'daisy-tab-active': activeKey === '2' }" aria-label="雷达信息" v-if="isShow" />
      <input type="radio" name="domain_tabs" @click="activeKey = '3'" class="daisy-tab" 
        :class="{ 'daisy-tab-active': activeKey === '3' }" aria-label="SAR" v-if="sarRadarImg" />
      <input type="radio" name="domain_tabs" @click="activeKey = '4'" class="daisy-tab" 
        :class="{ 'daisy-tab-active': activeKey === '4' }" aria-label="侦察信息" v-if="isScoutShow" />
    </div>

    <!-- 基本信息 -->
    <div v-if="activeKey === '1'" class="py-4">
      <Domain_InfoTabs @MediaRefresh="handleRefresh" @MediaCoordinate="MediaCoordinate"/>
    </div>

    <!-- 雷达信息 -->
    <div v-if="activeKey === '2' && isShow" class="py-4 w-full">
      <div id="ppiContent" style="width: 660px;height: 300px;margin: 20px;"></div>
      <div>
        <div class="py-2">
          <select v-model="checkTargetId" class="daisy-select daisy-select-bordered w-full max-w-xs ml-5" 
            @change="handleChangeTarget(checkTargetId)">
            <option disabled selected>请选择目标</option>
            <option v-for="(item, index) in sceneTargetList" :key="item" :value="item">{{ '目标' + (index + 1) }}</option>
          </select>
        </div>
        <div class="w-full">
          <div v-for="(item) in chartsDomList" :key="item.id" :id="item.id" 
            style="width: 660px; height: 300px;margin-top: 20px;"></div>
        </div>
      </div>
    </div>

    <!-- SAR -->
    <div v-if="activeKey === '3' && sarRadarImg" class="py-4 w-full">
      <img :src="sarRadarImg" style="width: 100%;height: 400px;" alt="">
    </div>

    <!-- 侦察信息 -->
    <div v-if="activeKey === '4' && isScoutShow" class="py-4 w-full">
      <div class="flex items-center justify-between mb-4">
        <span class="text-lg font-semibold">侦察数据</span>
        <span>脉冲累积：{{pulseNumData}}</span>
      </div>
      <div id="scoutContent" style="width: 660px;height: 300px;margin: 20px;"></div>
    </div>
  </div>
</template>

<script setup>
import { ref, onMounted, nextTick, watch, onBeforeUnmount,defineEmits } from 'vue'
import { useStore } from 'vuex';
import * as echarts from 'echarts';
import { message } from 'ant-design-vue';
import simplify from 'simplify-js';
import deepCopy from '/public/js/deepCopy.js';//深拷贝
import {getResolutionHandle} from '/public/js/InitGaea/resolution'
import * as colorUtils from '/public/js/InitGaea/colorConvert'; // 导入colorUtils.js文件中的所有函数
import { Chart as G2Chart } from '@antv/g2';
import Domain_InfoTabs from "./Domain_InfoTabs.vue";
import { AgentQueryRunning,AgentInfoTrans,AgentInfoTransTarget,requestAgentSensingmediaInfo } from '../../utils/cesium'
import { useRoute } from 'vue-router'


const store = useStore();
const route = useRoute()
let activeKey = ref('1')
let chartsDomList = ref([
])
let sarRadarImg = ref('')
let option = {
  animation: false,
  grid: {
    top: 40,
    left: 50,
    right: 40,
    bottom: 50
  },
  xAxis: {
    name: 'Range/km',
    minorTick: {
      show: true
    },
    minorSplitLine: {
      show: true
    },
    scale: true,
  },
  yAxis: {
    name: 'Amplitude/V',
    type: 'value',
    scale: true,
  },
  dataZoom: [
    {
      show: true,
      type: 'inside',
      filterMode: 'none',
      xAxisIndex: [0],
      // startValue: -20,
      // endValue: 20
    },
    {
      show: true,
      type: 'inside',
      filterMode: 'none',
      yAxisIndex: [0],
      // startValue: -20,
      // endValue: 20
    }
  ],
  series: [
    {
      type: 'line',
      showSymbol: false,
      clip: true,
      data: []
    }
  ]
};
let option1 = {
  xAxis: {
    name: 'Time/s',
    scale: true,
  },
  yAxis: {
    name: '',
    scale: true,
  },
  series: [
    {
      symbolSize: 14,
      data: [],
      type: 'scatter'
    }
  ]
};
//侦察信息
let _option2 = {
  xAxis: {
    // name: 'Time/s',
    scale: true,
  },
  yAxis: {
    // name:'',
    scale: true,
  },
  series: [
    {
      symbolSize: 14,
      data: [],
      type: 'scatter'
    }
  ]
}

let checkSceneId = ref('')
let closeSceneId = ref('')
let sensingMediaId = ref('')
let sceneList = ref([])
let sceneTargetList = ref([])
let transswitch = ref(true)
let checkAgentId = ref('')
let checkTargetId = ref(null)
let ppiData = []
let ppiChart = null
let isShow = ref(false)
let isScoutShow = ref(false) //侦察显示
const emit = defineEmits('getWayPointData','runningRrror')


// 监听sar图片的变化
watch(() => store.getters.getSarRadaImg, async (newVal) => {
  if (newVal) {
    sarRadarImg.value = window.sarRadaImgUrl + newVal
  }
})

// 监听选中的实例变化
watch(() => store.getters.getCheckCommInsAgentId, async (newVal) => {
  if (newVal) {
    handleRefresh()
    activeKey.value = '1'
  }
})

//监听vuex中存储的时域与频域信息
watch(() => store.getters.getScenePhasedRadarData, (newVal) => {
  if (newVal) {
    if(!isShow.value) {
      isShow.value = true
    }
    nextTick(() => {
      initDomainChart(newVal);
    })
  }
}, { deep: true })

//监听vuex中存储的侦察信息
watch(()=> store.getters.getScoutData, (newVal) =>{
  if(newVal) {
    handleScout(newVal);
  }
}, { deep: true })


//生命周期销毁前
onBeforeUnmount(async () => {
  checkSceneId.value = '';
  //销毁当前折线图实例
  chartsDomList.value.map((item) => {
    if (item.myChart) {
      item.myChart.dispose();
    }
  })
  //销毁前关闭当前感知域传输数据的开关
  await handleCloseScene();
})

onMounted(() => {
  nextTick(async () => {
    if(store.getters.getSarRadaImg) {
      sarRadarImg.value = window.sarRadaImgUrl + store.getters.getSarRadaImg
    }
    if (store.getters.getCheckCommInsAgentId) {
      handleRefresh()
      watchCesiumHover()
    }
  });
})

// 初始化图表或更新图表
const initDomainChart = (newVal) => {
  // 循环 newVal 数组，组装数据
  newVal.map((item) => {
    if (item.arraycontent.twoDimensionalArray) {
      item.arraycontent.twoDimensionalArray.twoDimensionalArray.map((dimens, dimensIndex) => {
        // 初始化每个图表的数据数组
        let data = [];
        // 循环 dimens.values 数组，组装数据
        dimens.values.forEach((chartItem) => {
          chartItem.values.forEach((val, i) => {
            // 如果 data 数组中没有对应的子数组，则初始化
            if (!data[i]) {
              data[i] = [];
            }
            // 将 x 轴和 y 轴的数据推入对应的子数组
            data[i].push([chartItem.key, val]);
          });
        });

        // 使用唯一标识符来管理图表实例
        dimens.msg_Trans_One_Dimensional_ArrayValuesDesc.forEach((descItem, descIndex) => {
          const uniqueId = `netWork_${dimensIndex}_${descIndex}`;
          // 查找或创建图表实例
          let chartInstance = chartsDomList.value.find(chart => chart.id === uniqueId);
          if (!chartInstance) {
            if (chartsDomList.value.length >= 10) {
              // 如果图表实例数量已经达到或超过10，继续下一个循环
              return;
            }
            chartInstance = {
              id: uniqueId,
              chartDom: null,
              myChart: null,
              value: descItem,
              data: [] // 初始化数据数组
              
            };
            chartsDomList.value.push(chartInstance);
          }

          // 检查 descItem 是否包含 RouteFusion
          let newOption;
          if (descItem.includes('RouteFusion')) {
            // 使用 option1 并积累数据
            chartInstance.data = chartInstance.data.concat(data[descIndex]);
            newOption = deepCopy(option1);
            newOption.series = [{
              type: 'scatter',
              symbolSize: 14,
              data: chartInstance.data // 使用积累的数据
            }];
          } else {
            // 使用默认 option
            chartInstance.data = data[descIndex];
            newOption = deepCopy(option);
            newOption.series = [{
              type: 'line',
              showSymbol: false,
              clip: true,
              data: chartInstance.data // 使用积累的数据
            }];
          }

          // 添加标题到图表
          // 根据dimensIndex和descIndex的值设置标题文本
          let titleText = ''

          // 根据dimensIndex和descIndex的值设置标题文本
          switch (dimensIndex) {
            case 0:
              switch (descIndex) {
                case 0:
                  titleText = '极化域';
                  break;
                case 1:
                  titleText = '调制域';
                  break;
                case 2:
                  titleText = '频域';
                  break;
                case 3:
                  titleText = '时域';
                  break;
              }
              break;
            case 1: {
              const yAxisNameMap = {
                0: 'Range Error/m',
                1: 'RElevation Error',
                2: 'Elevation Error/',
                3: 'Position RMSE/m',
                4: 'Velocity RMSE/m/s',
                5: 'Usage'
              };
              newOption.yAxis.name = yAxisNameMap[descIndex] || '';
              break;
            }
          }

          newOption.title = {
            text: titleText, // 使用条件判断后的结果作为标题
            left: 'center', // 标题居中
            top: '10px',
            textStyle: {
              fontSize: 18,
              fontWeight: 'bold',
              color: '#ffffff'
            }
          };

          // 更新或创建图表实例
          if (!chartInstance.myChart) {
            nextTick(() => {
              let dom = document.getElementById(uniqueId);
              chartInstance.chartDom = dom;
              chartInstance.myChart = echarts.init(dom, 'dark');
              chartInstance.value = descItem;
              chartInstance.myChart.setOption(newOption);
            });
          } else {
            nextTick(() => {
              chartInstance.myChart.setOption(newOption);
            });
          }
        });
      });
    } else if (item.arraycontent.ppiValues) {
      console.log(item.arraycontent.ppiValues,'item.arraycontent.ppiValues数据')
      item.arraycontent.ppiValues.msgTargets.forEach(target => {
        const xValues = target.xValues;
        const yValues = target.yValues;
        let newData = xValues.map((x, index) => ({
          xVal: (x / 1.0e3),
          yVal: (yValues[index] / 1.0e3),
        }));
        // 使用RDP算法对newData数据进行简化
        newData = simplify(newData, 0.1, true);
        // 检查数据是否有变化
        const isDataChanged = JSON.stringify(newData) !== JSON.stringify(ppiData);
        if (isDataChanged) {
          ppiData = ppiData.concat(newData);
          // 获取 y 轴的最大值
          const yMax = Math.max(...ppiData.map(d => d.yVal));
          // 如果已经存在图表实例，直接更新数据
          if (ppiChart) {
            ppiChart.changeData(ppiData);
            ppiChart.scale({
              xVal: { min: -yMax, max: yMax, nice: true },
              yVal: { max: yMax, nice: true },
            });
          } else {
            // 如果不存在实例，创建实例图表
            ppiChart = new G2Chart({
              container: 'ppiContent',
              autoFit: true,
              width: '100%',
              height: 200,
            });
            ppiChart.data(ppiData);
            ppiChart.point().position('xVal*yVal').shape('circle').animate({
              appear: {
                animation: 'fade-in',
                duration: 200,
                easing: 'easeLinear',
              },
            });
            ppiChart.scale({
              xVal: { min: -yMax, max: yMax, nice: true },
              yVal: { max: yMax, nice: true },
            });
            // 设置 x 轴和 y 轴的名称
            ppiChart.axis('xVal', {
              title: {
                text: 'X(km)',
                style: {
                  fontSize: 14,
                  fontWeight: 'bold',
                  fill: '#fff',
                },
              },
            });
            ppiChart.axis('yVal', {
              title: {
                text: 'Y(km)',
                style: {
                  fontSize: 14,
                  fontWeight: 'bold',
                  fill: '#fff',
                },
              },
            });

            ppiChart.annotation().text({
              position: ['50%', '5%'],
              text: '123',
              content: 'ppi融合轨迹',
              style: {
                fontSize: 16,
                fontWeight: 'bold',
                textAlign: 'center',
              },
            });

            ppiChart.render();
          }
        }
      });
    }
  });
};

//获取到感知域的列表
const handleGetAgentScene = async () => {
  try {
    const res = await AgentQueryRunning({
      agentsId: [store.getters.getCheckCommInsAgentId],
      recordSig: store.getters.getCurrentRecordSigMap?.[store.getters.getopenScenarios] || ''
    });

    if (res && res.data && res.data.agentsStatus) {
      sceneList.value = res.data.agentsStatus[0].agentsSeningMediasStatus;
      if(sceneList.value) {
        if(sceneList.value.length > 0) {
          checkSceneId.value = sceneList.value[0].sensingMediaModsig;
          checkAgentId.value = res.data.agentsStatus[0].agentId;
          closeSceneId.value = deepCopy(sceneList.value[0].sensingMediaModsig);
          sensingMediaId.value = sceneList.value[0].sensingMediaId;
          handleChangeAgentInfoToGaeactor();
        }
      }else{
        sceneList.value = []
        return
      }
      // 衰减绘制
      if (res.data.agentsStatus[0].agentsSeningMediasStatus.length > 0) {
        handleMediasStatus(res.data.agentsStatus[0].agentsSeningMediasStatus[0], isShow);
      }
    } else {
      emit('runningRrror',7)
      console.error("数据格式不正确或 agentsStatus 为空");
    }
  } catch (error) {
    emit('runningRrror',7)
    console.error("AgentQueryRunning 请求错误:", error);
    // 在这里处理错误，比如显示错误消息或执行其他逻辑
  }
};

//关闭当前感知域传输数据的开关
const handleCloseScene = async () => {
  await AgentInfoTrans({
    agentId: checkAgentId.value,
    sensingmediamodsig: closeSceneId.value,
    transswitch: false,
    bset: true,
    recordSig: store.getters.getCurrentRecordSigMap?.[store.getters.getopenScenarios] || ''
  })
}
let _domainModel = null;
let _checkColor = ref('')
//根据agentId和选中的感知域id设置gaeactor发送这个感知域的时域与频域信息
const handleChangeAgentInfoToGaeactor = async (check) => {
  //根据checkSceneId.value在sceneList.value中找到对应的sensingMediaId
  for (let i = 0; i < sceneList.value.length; i++) {
    if (sceneList.value[i].sensingMediaModsig === checkSceneId.value) {
      sensingMediaId.value = sceneList.value[i].sensingMediaId;
      break;
    }
  }
  store.commit('SET_sensorId', sensingMediaId.value);
  // if (domainModel) {
  //   const color = Cesium.Color.fromBytes(255, 255, 255);
  //   domainModel.material.uniforms.color = color;
  // }
  // let primitveModel = store.getters.getPrimitiveModel;
  // // 从primitveModel这个map中找到包含checkSceneId.value的value
  // for (let [key, value] of primitveModel) {
  //   if (key.indexOf(checkSceneId.value) != -1) {
  //     domainModel = value;
  //     break;
  //   }
  // }
  //如果感知域存在，改变感知域线段的颜色
  // if (domainModel) {
  //   checkColor.value = deepCopy(domainModel.material.uniforms.color);
  //   const color = Cesium.Color.fromBytes(144, 238, 144);
  //   domainModel.material.uniforms.color = color;
  // }
  await handleCloseScene();
  // bset为true表示为设置，为false表示为查询该实例下该感知域的目标列表
  AgentInfoTrans({
    agentId: checkAgentId.value,
    sensingmediamodsig: checkSceneId.value,
    transswitch: transswitch.value,
    bset: true,
    recordSig: store.getters.getCurrentRecordSigMap?.[store.getters.getopenScenarios] || ''
  }).then(_res => {
    closeSceneId.value = deepCopy(checkSceneId.value);
    getSceneTargetList();
    if (check) {
      message.success('切换成功！');
    }
  })
}

//设置感知域针对目标的数据传输
const handleChangeTarget = () => {
  AgentInfoTransTarget({
    agentId: checkAgentId.value,
    sensingmediamodsig: checkSceneId.value,
    selecttargetid: checkTargetId.value,
    recordSig: store.getters.getCurrentRecordSigMap?.[store.getters.getopenScenarios] || ''
  })
}

//获取到当前感知域的目标列表
const getSceneTargetList = () => {
  AgentInfoTrans({
    agentId: checkAgentId.value,
    sensingmediamodsig: checkSceneId.value,
    transswitch: transswitch.value,
    bset: false,
    recordSig: store.getters.getCurrentRecordSigMap?.[store.getters.getopenScenarios] || ''
  }).then(res => {
    if (res.status === 200) {
      //当前选中的目标
      // if(res.data.curselectTargetId != -1){
      //   checkTargetId.value = res.data.curselectTargetId;
      // }
      //目标列表
      sceneTargetList.value = res.data.detectedTargetIds;
      if (sceneTargetList.value.length > 0) {
        checkTargetId.value = sceneTargetList.value[0];
      }
      handleChangeTarget();
    } else {
      message.error('获取目标列表失败！');
    }

  })
}

/**
 * 1.onMounted加载
 * 2.AgentQueryRunning获取MediaStatus数组
 * 3.遍历通过mediaIdcha查找mediaInfo数据
 * 4.传递coordinateFreqs和res绘制
 * 5.判断coordinateFreqs中点的ght，如果>0，绘制
 */

//coordinateFreqs数据存储
let CoordinateData = ref({})
//衰减数据循环
const handleMediasStatus = async (data,_isShow) => {
  // for (let item of data) {
    try {
      const res = await requestAgentSensingmediaInfo({
        agentId: store.getters.getCheckCommInsAgentId,
        sensingmediaId: data.sensingMediaId,
        requestRes: 9,
        recordSig: store.getters.getCurrentRecordSigMap?.[store.getters.getopenScenarios] || ''
      });
      if(res.status === 200) {
        if (res.data.res > 0) {
          // 等待 handleCoordinate 完成
          CoordinateData.value = res.data
          if(!CoordinateData.value.coordinateFreqs) {
            return
          }
          // await handleCoordinate(res.data.coordinateFreqs, res.data.res,res.data.sensingmediaId,isShow);
          // 初始化最大值和最小值
          let max_gain = -Infinity, min_gain = Infinity;
          let max_loss = -Infinity, min_loss = Infinity;
          let max_power = -Infinity, min_power = Infinity;

          // 第一步：一次遍历，找出全局的最大值和最小值
          CoordinateData.value.coordinateFreqs.forEach(item => {
            // 更新 gain, loss, power 的最大值和最小值
            max_gain = Math.max(max_gain, item.gain);
            min_gain = Math.min(min_gain, item.gain);
            
            max_loss = Math.max(max_loss, item.loss);
            min_loss = Math.min(min_loss, item.loss);
            
            max_power = Math.max(max_power, item.powergained);
            min_power = Math.min(min_power, item.powergained);
          });

          // 第二步：按比例映射到 0 到 255 范围，避免重复计算
          CoordinateData.value.coordinateFreqs.forEach(item => {
            item.mappingGain = Math.round(((item.gain - min_gain) / (max_gain - min_gain)) * 255);
            item.mappingLoss = Math.round(((item.loss - min_loss) / (max_loss - min_loss)) * 255);
            item.mappingPower = Math.round(((item.powergained - min_power) / (max_power - min_power)) * 255);
          });

          if(mediaValue.value) {
            MediaCoordinate(mediaValue.value)
          }
        }
      }
      
    } catch (error) {
      console.error("Error processing sensing media:", error);
    }
  // }
};

/**
 * 1.清除对应数据
 * 2.isShow
 * 3.加载circle
 * 4.加载Label
 * 5.清除(清除所有)
 * 6.初始加载
 */

//分解coordinateFreqs数据和res进行解析绘制
const handleCoordinate = async (coordinateText, isShow, color) => {
  let radius = await getResolutionHandle(CoordinateData.value.res)
  if(!CoordinateData.value.coordinateFreqs) {
    return 
  }
  // 可以在这里处理 coordinateFreqs 数据
  CoordinateData.value.coordinateFreqs.forEach((item, index) => {
    let instData = ''
    let colorConvert
    if (coordinateText === '_gain') {
      instData = `增益：${Number(item.gain).toFixed(7) || '未知'}dB`;
      colorConvert = adjustBrightness(color,(item.mappingGain / 255) * 100)
    } else if (coordinateText === '_loss') {
      instData = `损失增益：${Number(item.loss).toFixed(7) || '未知'}dB`;
      colorConvert = adjustBrightness(color,(item.mappingLoss / 255) * 100)
    } else if (coordinateText === '_power') {
      instData = `损失后功率：${Number(item.powergained).toFixed(7)  || '未知'}Watts`;
      colorConvert = adjustBrightness(color,(item.mappingPower / 255) * 100)
    }
    let labelId = CoordinateData.value.sensingmediaId + coordinateText + 'Label' + (index + 1)
    let position =  Cesium.Cartesian3.fromDegrees(item.lng, item.lat, 0)
    //创建圆面
    let coordinateId = CoordinateData.value.sensingmediaId + coordinateText + 'Circle' + (index + 1)
    let colorCircle =  Cesium.Color.fromCssColorString(colorConvert)
    createCylinderPrimitive(coordinateId,item,radius,colorCircle,isShow)
    //创建label提示
    createFllowDialog(instData, position, labelId, false);
  });
};

// 创建文字军牌的函数
const createFllowDialog = async (insData, position, key, isShow) => {
  const labelPrimitives = store.getters.getLabelPrimitiveColl;
  const label = labelPrimitives.add({
    position: position,
    text: insData,
    fillColor: Cesium.Color.WHITE,
    showBackground: false,
    font: '16px sans-serif',
    id: key,
    outlineWidth: 2,
    pixelOffset: new Cesium.Cartesian2(1, 1), // 调整标签位置
    show: isShow, // 根据 showLabel 的值控制显示/隐藏
  });
  store.commit('SET_PrimitiveModel', { key, value: label });
};

// 使用primitive创建冲突的圆形面
const createCylinderPrimitive = (key, item, radius, color, isShow) => {
  const hgt = item.hgt > 0 ? item.hgt : 1;
  let cylinderPrimitive = store.getters.getPrimitiveColl;
  // 创建圆柱几何体
  const cylinderGeometry = new Cesium.CylinderGeometry({
    length: hgt,
    topRadius: Number(radius),
    bottomRadius: Number(radius),
    vertexFormat: Cesium.PerInstanceColorAppearance.VERTEX_FORMAT
  });

  // 创建几何体实例
  const geometryInstance = new Cesium.GeometryInstance({
    geometry: cylinderGeometry,
    modelMatrix: Cesium.Matrix4.multiplyByTranslation(
      Cesium.Transforms.eastNorthUpToFixedFrame(
        Cesium.Cartesian3.fromDegrees(item.lng, item.lat, 0)
      ),
      new Cesium.Cartesian3(0.0, 0.0, item.hgt / 2),
      new Cesium.Matrix4()
    ),
    id: key,
    attributes: {
      color: Cesium.ColorGeometryInstanceAttribute.fromColor(color.withAlpha(0.5))
    }
  });

  // 创建并添加 Primitive
  const primitive = new Cesium.Primitive({
    geometryInstances: geometryInstance,
    show: isShow,
    appearance: new Cesium.PerInstanceColorAppearance({
      flat: true,
      renderState: {
        depthTest: {
          enabled: true
        }
      }
    })
  });
  // 将 Primitive 添加到 PrimitiveCollection
  cylinderPrimitive.add(primitive);
  store.commit('SET_PrimitiveModel', { key, value: primitive });
};

//清除+加载
const handleRefresh = async () =>{
  await MediaRefresh()
  handleGetAgentScene()
}

//清除标牌和圆形
const MediaRefresh = async () =>{
  // 获取到存储的所有primitive对象的map
  const primitive = store.getters.getPrimitiveModel;
  // 获取cesium的其他集合
  let circlePrimitive = store.getters.getPrimitiveColl;
  // 获取到label集合
  const labelPrimitives = store.getters.getLabelPrimitiveColl;
  for (const [key, value] of primitive) {
    if(key.includes(mediaValue.value + 'Circle') || key.includes(mediaValue.value + 'Label')) {
      circlePrimitive.remove(value)
      labelPrimitives.remove(value)
      store.commit('REMOVE_PrimitiveModel', key)
    }
  }
}

//上次加载media
let mediaValue = ref('')
//显示哪种 增益 or 损失增益 or 损失后功率
const MediaCoordinate = async (data) =>{
  await MediaRefresh()
  mediaValue.value = data
  let lineTypeList = store.getters.getLineTypesShowList
  let isShow
  let value
  let color
  if(data === '_gain') {
    value = '19'
    color = '#e67e22'
  }else if(data === '_loss') {
    value = '20'
    color = '#8e44ad'
  }else if(data === '_power') {
    value = '21'
    color = '#17a589'
  }
  //如果找到为18的值则显示路径冲突线
  let lineType = lineTypeList.find(item => item === value);
  isShow = lineType ? true : false;
  handleCoordinate(data, isShow,color)
}

// 颜色调整函数
function adjustBrightness (hex, brightness) {
  // 将 Hex 转为 RGB
  const rgb = colorUtils.hexToRgb(hex);
  
  // 将 RGB 转为 HSL
  let hsl = colorUtils.rgbToHsl(rgb.r, rgb.g, rgb.b);
  
  // 调整亮度（L）值
  hsl.l = brightness;  // 亮度值范围 0-100
  
  // 将调整后的 HSL 转回 RGB
  const adjustedRgb = colorUtils.hslToRgb(hsl.h, hsl.s, hsl.l);
  
  // 将 RGB 转回 Hex
  return colorUtils.rgbToHex(adjustedRgb.r, adjustedRgb.g, adjustedRgb.b);
}

//替换Circle为Label
function getLabelIdentifier (originalString) {
    // 检查字符串中是否包含"_lossCircle", "_gainCircle", "_powerCircle"
    if (originalString.includes("_lossCircle")) {
        return originalString.replace("_lossCircle", "_lossLabel");
    } else if (originalString.includes("_gainCircle")) {
        return originalString.replace("_gainCircle", "_gainLabel");
    } else if (originalString.includes("_powerCircle")) {
        return originalString.replace("_powerCircle", "_powerLabel");
    } else {
        // 如果没有匹配的后缀，返回原始字符串或进行其他处理
        return originalString;
    }
}

//上一个监听的model
let upModelLable = ref()

//鼠标悬浮监听
const watchCesiumHover = () => {
  const handler = new Cesium.ScreenSpaceEventHandler(window.$viewer.scene.canvas);
  handler.setInputAction((movement) => {
    const pickedObject = window.$viewer.scene.pick(movement.endPosition);
    if(pickedObject) {
      let id = pickedObject.id
      if(!id) {
        return
      }
      if(id.id) {
        return
      }
      if (!id.includes('_gainLabel') || !id.includes('_lossLabel') || !id.includes('_powerLabel')) {
        return
      }
    }
    // 如果没有拾取到对象，隐藏所有label并返回
    if (!pickedObject) {
      if(upModelLable.value) {
        // 清除上一次显示的label
        upModelLable.value.show = false
      }
      return;
    }

    // 清除上一次显示的label
    if (upModelLable.value) {
      upModelLable.value.show = false;
    }    

    // 确保 pickedObject 有 id 属性，防止 undefined 错误
    if (pickedObject.id) {
      let labelPrimitive = getLabelIdentifier(pickedObject.id);
      if (labelPrimitive) {
        let modelEntity = store.getters.getPrimitiveModel.get(labelPrimitive);
        if (modelEntity) {
          upModelLable.value = modelEntity;
          modelEntity.show = true;
        } 
      }
    } 
  }, Cesium.ScreenSpaceEventType.MOUSE_MOVE);
};

/**
 * 处理侦察数据
 */
 let scoutData = []  //侦察chartData
 let scoutChart = null  //侦察Chart
 let pulseNumData = ref(null)  //脉冲数
const handleScout = (newValue) =>{
  if(newValue.elements.length > 0) {
    if(newValue.elements[0].detectionTargetList.targets.length > 0) {
      newValue.elements[0].detectionTargetList.targets.forEach(item=>{
        if(item.targetId === store.getters.getCheckCommInsAgentId) {
          if(!isScoutShow.value) {
            isScoutShow.value = true
          }
            nextTick(()=>{
            if (scoutChart) {
              scoutChart.destroy();
              scoutChart = null;
            }
            initScoutChart(newValue.elements);
          })
        }else{
          isScoutShow.value = false
        }
        
      })
    }
  }
}

const initScoutChart = (newValue) =>{
  newValue.map(item=>{
    if(item.detectionTargetList) {
      item.detectionTargetList.targets.forEach(target =>{
        //如果载频为0,不修改脉冲
        // if(){

        // }
        //脉冲数
        pulseNumData.value = target.pulseNum
        // 检查数据是否有变化d
        const isDataChanged = JSON.stringify(target) !== JSON.stringify(scoutData);
        if(isDataChanged) {
          scoutData = scoutData.concat(target)
          // 如果已经存在图表实例，直接更新数据
           // 计算方向的最小值和最大值
            const minDirectionPth = Math.min(...scoutData.map((d) => d.freqTrun)) || 0;
            const maxDirectionPth = Math.max(...scoutData.map((d) => d.freqTrun)) || 1;
            const minDirectionAzh = Math.min(...scoutData.map((d) => d.azhTrun)) || 0;
            const maxDirectionAzh = Math.max(...scoutData.map((d) => d.azhTrun)) || 1;

            // 为单个点设置适当的范围扩展
            const padding = 5; // 设置范围的扩展值
            const adjustedMinDirectionPth = minDirectionPth - 1;
            const adjustedMaxDirectionPth = maxDirectionPth + padding;
            const adjustedMinDirectionAzh = minDirectionAzh - 1;
            const adjustedMaxDirectionAzh = maxDirectionAzh + padding;
          if (scoutChart) {
            scoutChart.changeData(scoutData);
            scoutChart.scale({
              freqTrun: { min: adjustedMinDirectionPth, max: adjustedMaxDirectionPth, nice: true },
              azhTrun: { min: adjustedMinDirectionAzh, max: adjustedMaxDirectionAzh, nice: true },
            });
          } else {
            // 如果不存在实例，创建实例图表
            scoutChart = new G2Chart({
              container: 'scoutContent',
              autoFit: true,
              width: '100%',
              height: 200,
            });
            scoutChart.data(scoutData);
            scoutChart.point().position('freqTrun*azhTrun').shape('circle').animate({
              appear: {
                animation: 'fade-in',
                duration: 200,
                easing: 'easeLinear',
              },
            });
            scoutChart.scale({
              freqTrun: { min: adjustedMinDirectionPth, max: adjustedMaxDirectionPth, nice: true },
              azhTrun: { min: adjustedMinDirectionAzh, max: adjustedMaxDirectionAzh, nice: true },
            });
            // 设置 x 轴和 y 轴的名称
            scoutChart.axis('freqTrun', {
              title: {
                text: '载频',
                style: {
                  fontSize: 14,
                  fontWeight: 'bold',
                  fill: '#fff',
                },
              },
            });
            scoutChart.axis('azhTrun', {
              title: {
                text: '方位',
                style: {
                  fontSize: 14,
                  fontWeight: 'bold',
                  fill: '#fff',
                },
              },
            });

            // scoutChart.annotation().text({
            //   position: ['50%', '5%'],
            //   text:'123',
            //   content: '侦察数据',
            //   style: {
            //     fontSize: 16,
            //     fontWeight: 'bold',
            //     textAlign: 'center',
            //   },
            // });

            scoutChart.render();
          }
        }

      })
    }
  })
}

</script>

<style>
.geojsonTreeDomainDiv canvas {
  width: 640px;
}
</style>