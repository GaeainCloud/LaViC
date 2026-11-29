<template>
  <div ref="uplotContainer" class="uplot-container">
    <div v-if="uplodTableLoading" class="spin"><a-spin /></div>
    
    <!-- 两列布局：左侧固定锚点，右侧滚动图表 -->
    <div class="layout-container">
      <!-- 左侧固定区域：显示agentName和锚点 -->
      <div class="left-sidebar">
        <a-button v-if="paramDataList.length > 0 && type == 'vardefs'" @click="toggleSync" class="sync-button">
          {{ syncEnabled ? '禁用同步' : '启用同步' }}
        </a-button>
        
        <!-- 按agentName分组显示锚点 -->
        <div v-for="(group, agentName) in groupedData" :key="agentName" class="agent-group-sidebar">
          <!-- 显示agentName作为组标题 -->
          <h2 class="agent-title" :title="agentName">{{ agentName }}</h2>
          
          <!-- 显示该agent下的所有锚点 -->
          <div class="anchor-container">
            <a-anchor :target-offset="targetOffset" :affix="false">
              <a-anchor-link 
                v-for="item in group" 
                :key="item.key"
                :href="'#' + item.key" 
                :title="getAnchorTitle(item)" 
                @click.prevent="scrollToChart(item.key)" 
              />
            </a-anchor>
          </div>
        </div>
      </div>
      
      <!-- 右侧滚动区域：显示图表 -->
      <div class="right-content">
        <div v-for="(group, agentName) in groupedData" :key="agentName" class="agent-group-content">
          <!-- 显示该agent下的所有图表 -->
          <div class="charts-container">
            <div v-for="item in group" :key="item.key" class="chart-item">
              <div class="chart-title">{{ getAnchorTitle(item) }}</div>
              <div v-if="item.key" :id="item.key"></div>
            </div>
          </div>
        </div>
      </div>
    </div>

    <a-modal v-model:open="uplotOpen" :title="uplotOpenTitle" width="60%" :footer="false">
      <modelList 
        :uplodTableData="uplodTableData"  
        :baseTimestamp="baseTimestamp" 
        :type="uplotType" 
        :uplotOpen="uplotOpen"
      />
    </a-modal>
  </div>
    
</template>
  
<script setup>
import { message } from 'ant-design-vue';
import uPlot from 'uplot'
import 'uplot/dist/uPlot.min.css';
import { onMounted,defineProps,watch, nextTick, defineEmits,ref,toRefs,computed } from 'vue'
import modelList from './modelList.vue';
import { useStore } from 'vuex';

const store = useStore(); // 获取 Vuex store 实例
const uplotContainer = ref(null); // 组件的 ref
let uplotOpen = ref(false)  //model
let uplotOpenTitle = ref('')
//uplot对象
let u
let uPlots = []
const { bars } = uPlot.paths;

const drawStyles = {
  bars: 1, // 只保留条形图
};

// 控制条形图宽度与间距
const _bars = bars({ size: [0.6, 100] });

// 只有条形图绘制
function paths (u, seriesIdx, idx0, idx1, extendGap, buildClip) {
  let s = u.series[seriesIdx];
  let style = s.drawStyle;

  let renderer = style === drawStyles.bars ? _bars : null;

  return renderer(u, seriesIdx, idx0, idx1, extendGap, buildClip);
}

//父组件数据
let props = defineProps({
  paramDataList: Array,  //父组件数组数据
  type: String,  //uplot类型
  baseTimestamp: Number, //基础时间
})

//父组件所有uplot
let paramDataList = toRefs(props).paramDataList
//基础时间
let baseTimestamp = toRefs(props).baseTimestamp
let emit = defineEmits(['uplotHandle','uplotInfo','uplotsArray'])

//获取uplot的tab类型
let uplotType = toRefs(props).type
//初始数据
let data = [
  [1, 2, 3, 4, 5], // X data
  [10, 20, 10, 50, 30], // Y data
];

// 定义共享的光标配置
const cursorOpts = {
  points: {
    size: 10,
    stroke: '#fff',
  },
  sync: { key: 'mooSync' },
};

onMounted(() => {
})

//节点显示
let fmtVal = (u, raw, sidx, didx) => {
  if (didx === null) {
    let d = u.data[sidx]
    return `${d[d.length - 1]} (last)`
  }

  // 对于agentpos类型，显示位置信息
  if (props.type === 'agentpos' && didx !== null) {
    // 查找对应的数据项
    for (const element of paramDataList.value) {
      if (element.key === u.id) {
        // 找到对应时间点的数据
        const timeValue = u.data[0][didx];
        const matchedItem = element.Param.find(item => item.timestamp === timeValue);
        if (matchedItem) {
          // 返回经纬度信息
          return `${raw} (${matchedItem.longitude.toFixed(6)}°, ${matchedItem.latitude.toFixed(6)}°)`;
        }
      }
    }
  } else if (props.type === 'vardefs' && didx !== null) {
    // 为vardefs类型添加单位显示
    for (const element of paramDataList.value) {
      if (element.key === u.id && element.Param && element.Param.length > 0) {
        // 尝试从第一个数据项获取单位信息
        const firstItem = element.Param[0];
        let unit = '';
        
        // 根据数据类型获取单位
        if (firstItem.data_type === 'number' || firstItem.data_type === 'integer') {
          unit = firstItem.unit || '';
        } else if (firstItem.data_type === 'position') {
          unit = 'm'; // 位置单位默认为米
        } else if (firstItem.data_type === 'location') {
          unit = '°'; // 位置单位默认为度
        }
        
        // 如果有单位，添加到显示值中
        if (unit) {
          return `${raw} ${unit}`;
        }
      }
    }
  }

  return raw === null ? '' : raw
}
// 图表的配置
const getChartOptions = (varKeyword, width) => {
  const options = {
    width: width,
    height: 200,
    plugins: [wheelZoomPlugin({ factor: 0.75 })],
    cursor: cursorOpts,
    // title: optTitle,
    scales: {
      x: {
        time: false,
        auto: true, // 自动调整范围以适应所有数据
      },
    },
    axes: [
      {
        space: 200,
        stroke: '#fff',
        grid: {
          width: 1 / devicePixelRatio,
          stroke: 'rgba(255,255,255,0.5)',
        },
        ticks: {
          width: 1 / devicePixelRatio,
          stroke: 'rgba(255,255,255,0.5)',
          values: (u, vals) => {
            // 每隔100个数据点显示一个刻度
            return vals.filter((v, idx) => idx % 100 === 0);
          }
        },
        // 自定义X轴标签格式，显示为T+偏移时刻（单位秒）
        values: (u, vals) => vals.map(v => +v.toFixed(2)),
        label: "T+时间(秒)",
        labelSize: 14,
        labelFont: "bold 14px Arial",
        labelColor: "rgba(255,255,255,0.8)",
      },
      {
        stroke: '#fff',
        grid: {
          width: 1 / devicePixelRatio,
          stroke: 'rgba(255,255,255,0.5)',
        },
        ticks: {
          width: 1 / devicePixelRatio,
          stroke: 'rgba(255,255,255,0.5)',
        },
        // 根据图表类型决定是否显示Y轴刻度值
        values: (u, vals) => {
          // 只有vardefs类型显示Y轴刻度值，其他类型隐藏
          if (props.type === 'vardefs') {
            return vals.map(v => +v.toFixed(2));
          } else {
            return [];
          }
        },
        // 只有vardefs类型显示Y轴标签
        label: props.type === 'vardefs' ? "数值" : "",
        labelSize: 14,
        labelFont: "bold 14px Arial",
        labelColor: "rgba(255,255,255,0.8)",
      },
    ],
    series: [
      { 
        label: 'T',
        // 自定义X轴tooltip格式
        value: (u, v) => v === null ? '-' : `${v.toFixed(2)}s`
      },
      Object.assign(
        {
          label: varKeyword,
          paths
        },
        {
          drawStyle: drawStyles.bars,
          stroke: 'white',
          fill: 'rgba(255,255,255,0.2)',
          value: fmtVal,
        }
      )
    ],
  };
  
  // 对于agentpos类型，确保显示所有数据点
  if (props.type === 'agentpos') {
    options.scales.x.range = (self, min, max) => [min, max]; // 确保显示所有数据
  }
  
  return options;
}

//min，max缩放比例区间
function clamp (nRange, nMin, nMax, fRange, fMin, fMax) {
  if (nRange > fRange) {
    nMin = fMin
    nMax = fMax
  } else if (nMin < fMin) {
    nMin = fMin
    nMax = fMin + nRange
  } else if (nMax > fMax) {
    nMax = fMax
    nMin = fMax - nRange
  }

  return [nMin, nMax]
}

//对象事件触发(悬浮，滚轮缩放，节点点击)
function wheelZoomPlugin (opts) {
  let factor = opts.factor || 0.75
  let xMin, xMax, yMin, yMax, xRange, yRange

  return {
    hooks: {
      ready: (u) => {
        xMin = u.scales.x.min
        xMax = u.scales.x.max
        yMin = u.scales.y.min
        yMax = u.scales.y.max

        xRange = xMax - xMin
        yRange = yMax - yMin

        let over = u.over
        let rect = over.getBoundingClientRect()

        // 添加缩放同步函数
        function syncZoom (nxMin,nxMax,nyMin,nyMax) {
          uPlots.forEach((plot) => {
            if (plot !== u) {
              // console.log('y',nxMin,nxMax,nyMin,nyMax)
              // 同步其他图表的坐标轴
              plot.setScale('x', { min: nxMin, max: nxMax });
              plot.setScale('y', { min: nyMin, max: nyMax });
            }
          });
        }

        // 添加点击事件
        over.addEventListener('click', (e) => {
          // 获取鼠标点击时相对于图表区域的位置
          let { left, top } = u.cursor;

          // 将点击的像素坐标转换为数据的 x 和 y 值
          let xVal = u.posToVal(left, 'x');
          let yVal = u.posToVal(top, 'y');

          // 获取数据源 (u.data) 中的 x 和 y 数值
          let xData = u.data[0]; // x 数据，假设是第一列
          let yData = u.data[1]; // y 数据，假设是第二列

          // 查找最接近的 x 值
          let closestX = xData.reduce((prev, curr) => {
            return Math.abs(curr - xVal) < Math.abs(prev - xVal) ? curr : prev;
          });

          //处理信息显示方法
          modelDataHandle(closestX,u.id)
          
        });

        // 车轮拖动盘
        over.addEventListener('mousedown', (e) => {
          if (e.button === 1) {
            //	plot.style.cursor = "move";
            e.preventDefault()

            let left0 = e.clientX
            //	let top0 = e.clientY;

            let scXMin0 = u.scales.x.min
            let scXMax0 = u.scales.x.max

            let xUnitsPerPx = u.posToVal(1, 'x') - u.posToVal(0, 'x')

            function onmove (e) {
              e.preventDefault()

              let left1 = e.clientX
              //	let top1 = e.clientY;

              let dx = xUnitsPerPx * (left1 - left0)

              u.setScale('x', {
                min: scXMin0 - dx,
                max: scXMax0 - dx,
              })
            }

            function onup () {
              document.removeEventListener('mousemove', onmove)
              document.removeEventListener('mouseup', onup)
            }

            document.addEventListener('mousemove', onmove)
            document.addEventListener('mouseup', onup)
          }
        })

        // 滚轮滚动变焦
        over.addEventListener('wheel', (e) => {
          e.preventDefault()

          let { left, top } = u.cursor

          let leftPct = left / rect.width
          let btmPct = 1 - top / rect.height
          let xVal = u.posToVal(left, 'x')
          let yVal = u.posToVal(top, 'y')
          let oxRange = u.scales.x.max - u.scales.x.min
          let oyRange = u.scales.y.max - u.scales.y.min

          let nxRange = e.deltaY < 0 ? oxRange * factor : oxRange / factor
          let nxMin = xVal - leftPct * nxRange
          let nxMax = nxMin + nxRange
          ;[nxMin, nxMax] = clamp(nxRange, nxMin, nxMax, xRange, xMin, xMax)

          let nyRange = e.deltaY < 0 ? oyRange * factor : oyRange / factor
          let nyMin = yVal - btmPct * nyRange
          let nyMax = nyMin + nyRange
          ;[nyMin, nyMax] = clamp(nyRange, nyMin, nyMax, yRange, yMin, yMax)

          u.batch(() => {
            u.setScale('x', {
              min: nxMin,
              max: nxMax,
            })

            u.setScale('y', {
              min: nyMin,
              max: nyMax,
            })
            syncZoom(nxMin,nxMax,nyMin,nyMax)  //缩放
          })
        })
      },
    },
  }
}

// 更新图标数据
const updateData = (rawData) => {
  uplodTableLoading.value = true
  if (rawData.length <= 0) {
    message.error('数据为空！')
    return;
  } 

  // 销毁所有现有的 uPlot 实例
  uPlots.forEach(uPlotInstance => {
    uPlotInstance.destroy();
  });

  // 清空 uPlots 数组
  uPlots = [];

  rawData.forEach(element => {
    // 检查Param数组是否存在且不为空
    if (!element.Param || element.Param.length <= 0) {
      console.log('element缺少Param数据:', element);
      return; // 跳过此元素，继续处理下一个
    }

    let optTitle = '';
    let xData = [];
    let yData = [];

    if(props.type === 'vardefs') {
      // 设置标题，确保使用正确的属性
      optTitle = element.varKeyword || element.varSig || '未命名参数';
      
      // 提取 X 和 Y 数据
      xData = element.Param.map(item => item.timestamp);
      
      // 根据数据类型提取正确的Y值
      yData = element.Param.map(item => {
        // 根据数据类型返回对应的值
        if (item.data_type === 'number') {
          return Number(item.content_number);
        } else if (item.data_type === 'integer') {
          return Number(item.content_integer);
        } else if (item.data_type === 'position') {
          // 对于位置类型，可以选择其中一个坐标分量
          return Number(item.content_position_x);
        } else if (item.data_type === 'location') {
          // 对于位置类型，可以选择其中一个坐标分量
          return Number(item.content_location_lon);
        } else if (item.data_type === 'strings') {
          // 字符串类型可能需要特殊处理
          return 0; // 或者其他默认值
        } else {
          // 默认情况
          return item.typeValue ? Number(item.typeValue) : 0;
        }
      });
    } else if(props.type === 'axtionexec') {
      optTitle = element.axnKeyword || '未命名动作';
      xData = element.Param.map(item => item.timestamp);
      yData = element.Param.map(item => Number(item.triggerValue || 0));
    } else if(props.type === 'ooda') {
      optTitle = element.title || '未命名OODA';
      xData = element.Param.map(item => item.timestamp);
      yData = element.Param.map(item => Number(item.triggerValue || 0));
    } else if(props.type === 'agentpos') {
      optTitle = element.agentKeyword || element.title || '未命名实例';
      
      // 确保所有数据都被包含，按时间戳排序
      element.Param.sort((a, b) => a.timestamp - b.timestamp);
      
      // 提取所有时间戳和触发值
      xData = element.Param.map(item => item.timestamp);
      yData = element.Param.map(item => Number(item.triggerValue || 0));
    }

    // 检查提取的数据是否有效
    if(!xData || !yData || xData.length === 0 || yData.length === 0) {
      console.log(`${optTitle || '未知项'}的数据无效`, element);
      return; // 跳过此元素
    }

    // 创建最终的 data 格式
    const data = [xData, yData];
    console.log(`创建图表: ${optTitle}`, data);

    let width = document.querySelector('.right-content').clientWidth - 50;
    
    // 创建图表配置，确保显示所有数据点
    const chartOptions = getChartOptions(optTitle, width);
    
    u = new uPlot(chartOptions, data, document.getElementById(element.key));
    u.id = element.key;

    // 将新创建的 uPlot 实例保存到数组中
    uPlots.push(u);
  });

  uplodTableLoading.value = false;
  // 初始同步光标
  syncCursor();
}

/**
 * 处理model显示信息
 */
//table数据
let uplodTableData = ref([])
//table的loading
let uplodTableLoading = ref(false)
const modelDataHandle = async (closestX, plotId) => {
  uplodTableLoading.value = true;
  // 清空表格数据
  uplodTableData.value = [];
  
  // 使用 Promise.all 处理所有异步操作
  const processPromises = [];
  
  // 找到与点击的图表ID匹配的数据
  let matchedElement = null;
  for (const element of paramDataList.value) {
    if (element.key === plotId) {
      matchedElement = element;
      element.paramExample = {};
      if (element.Param && element.Param.length > 0) {
        const matchedItem = element.Param.find(item => item.timestamp === closestX);
        if (matchedItem) {
          element.paramExample = matchedItem;
          if (props.type !== 'ooda') {
            // 将匹配到的数据存入 uplodTableData
            uplodTableData.value.push(element);
          } else {
            // 处理OODA类型数据 - 创建一个Promise并添加到数组
            const promise = (async () => {
              element.paramExample.timestampValue = element.paramExample.timestamp + baseTimestamp.value;
              // 从store获取已存储的intervalvar数据
              const intervalvarData = store.getters.getIntervalvarData;
              if (intervalvarData && intervalvarData.length > 0) {
                // 处理intervalvar数据
                const processedData = await processIntervalvarData(intervalvarData, element.paramExample);
                if (processedData) {
                  element.intervalvarData = processedData;
                  uplodTableData.value.push(element);
                }
              }
            })();
            processPromises.push(promise);
          }
        }
      }
      break; // 找到匹配的元素后退出循环
    }
  }
  
  // 等待所有Promise完成
  await Promise.all(processPromises);
  
  // 所有异步操作完成后设置标题
  if (props.type === 'vardefs') {
    uplotOpenTitle.value = '自定义参数';
  } else if (props.type === 'axtionexec') {
    uplotOpenTitle.value = '动作指令';
  } else if (props.type === 'ooda') {
    uplotOpenTitle.value = '感知行为';
  } else if (props.type === 'agentpos') {
    uplotOpenTitle.value = '实例位置';
  }
  uplodTableLoading.value = false;
  if(props.type !== 'agentpos') {
    uplotOpen.value = true;
  } else if (matchedElement) {
    //如果是点击的实例位置的图表的位置，则需要获取到经纬度以及实例名称
    // 获取实例名称和ID
    const instanceData = uplodTableData.value[0];
    if (!instanceData) {
      console.error('未找到匹配的实例数据');
      return;
    }
    
    const instanceId = instanceData.key; // 实例ID
    const instanceName = instanceData.agentKeyword || instanceData.title || '未命名实例';
    // 获取经纬度
    const longitude = instanceData.paramExample.longitude;
    const latitude = instanceData.paramExample.latitude;
    const height = instanceData.paramExample.amsl || 0;
    
    //在cesium地图中绘制一个圆点和label，label显示实例名称以及经纬度，window.$viewer是cesium地图实例
    const viewer = window.$viewer;
    
    if (!viewer) {
      console.error('Cesium viewer not found');
      return;
    }
    
    // 为实体创建唯一ID
    const entityId = `${instanceId}_debuggerPos`;
    
    // 先检查并移除该实例之前的点
    const existingEntity = viewer.entities.getById(entityId);
    if (existingEntity) {
      viewer.entities.remove(existingEntity);
    }
    
    // 添加新的实体
    viewer.entities.add({
      id: entityId,
      name: instanceName,
      position: Cesium.Cartesian3.fromDegrees(longitude, latitude, height),
      billboard: {
        image: '/img/posIcon.png',
        width: 32,
        height: 32,
        verticalOrigin: Cesium.VerticalOrigin.BOTTOM,
        heightReference: Cesium.HeightReference.RELATIVE_TO_GROUND
      },
      label: {
        text: `${instanceName} (${longitude.toFixed(6)}°, ${latitude.toFixed(6)}°)`,
        font: '14px Arial',
        fillColor: Cesium.Color.WHITE,
        backgroundColor: Cesium.Color.BLACK.withAlpha(0.7),
        showBackground: true,
        horizontalOrigin: Cesium.HorizontalOrigin.LEFT,
        verticalOrigin: Cesium.VerticalOrigin.TOP,
        pixelOffset: new Cesium.Cartesian2(5, 5),
        padding: new Cesium.Cartesian2(5, 5)
      } 
    });
    
    // 飞行到该位置
    viewer.camera.flyTo({
      destination: Cesium.Cartesian3.fromDegrees(longitude, latitude, height + 1000),
      duration: 1.5
    });
  }
};

/**
 * 处理intervalvar数据
 * @param {Object} intervalvarData - store中存储的intervalvar表数据
 * @param {Object} oodaItem - 当前点击的OODA项
 * @returns {Object|null} 处理后的intervalvar数据
 */
const processIntervalvarData = async (intervalvarData, oodaItem) => {
  try {
    if (!intervalvarData || !Array.isArray(intervalvarData) || intervalvarData.length === 0) {
      console.log('intervalvarData格式不正确或为空');
      return null;
    }

    // 设置时间范围，timestamp ± 0.2，与原始查询相同
    const minTime = oodaItem.timestampValue - 0.2;
    const maxTime = oodaItem.timestampValue + 0.2;
    
    // 新的数据格式是对象数组，直接按属性名过滤
    const filteredData = intervalvarData.filter(row => {
      // 确保类型比较一致，使用String()处理可能的类型差异
      return row.fbb_bid === oodaItem.src_agentid && 
             row.fbb_aid === oodaItem.dst_agentid && 
             row.sim_time === oodaItem.ooda_sim_timestamp&&
             row.agentid === oodaItem.src_agentid
    });
    
    if (filteredData.length === 0) {
      console.log(`没有符合条件的数据: fbb_bid="${oodaItem.src_agentid}", fbb_aid="${oodaItem.dst_agentid}", 时间范围: ${minTime}-${maxTime}`);
      return null;
    }
    
    console.log(`找到${filteredData.length}条符合条件的数据`);
    
    // 数据已经是对象数组格式，直接返回
    return filteredData;
  } catch (error) {
    console.error('处理intervalvar数据时发生错误:', error);
    return null;
  }
};
/**
 * 设置是否联动
 */
let syncEnabled = ref(true)
const toggleSync = () =>{
  syncEnabled.value = !syncEnabled.value
  syncCursor()
}

function syncCursor () {
  const mooSync = uPlot.sync('mooSync')
  if (syncEnabled.value && props.type !== 'axtionexec') {
    uPlots.forEach(uPlotInstance => {
      mooSync.sub(uPlotInstance)
    });
  } else {
    uPlots.forEach(uPlotInstance => {
      mooSync.unsub(uPlotInstance)
    });
  }
}

/**
 * 监听paramDataList
 */
watch(()=>props.paramDataList,(newVal)=>{
  if(newVal.length > 0) {
    paramDataList.value = newVal
    nextTick(()=>{
      updateData(paramDataList.value)
    })
    
  }
})

/**
 * 监听intervalvar点击数据结果
 */
// watch(()=>)

// 添加锚点偏移量设置
const targetOffset = ref(80);

// 添加滚动到指定图表的方法
const scrollToChart = (chartId) => {
  const element = document.getElementById(chartId);
  if (element) {
    element.scrollIntoView({ behavior: 'smooth', block: 'start' });
  }
};

// 根据不同类型获取锚点标题
const getAnchorTitle = (item) => {
  if (props.type === 'vardefs') {
    return item.varSig;
  } else if (props.type === 'axtionexec') {
    return item.axnKeyword;
  } else if (props.type === 'ooda') {
    return item.title;
  } else if (props.type === 'agentpos') {
    return item.agentKeyword || item.title;
  }
  return '';
};

// 计算属性：按agentName分组的数据
const groupedData = computed(() => {
  const result = {};
  
  if (paramDataList.value && paramDataList.value.length > 0) {
    paramDataList.value.forEach(item => {
      if (item.Param && item.Param.length > 0) {
        const agentName = item.title || item.agentName;
        if (!result[agentName]) {
          result[agentName] = [];
        }
        
        result[agentName].push(item);
      }
    });
  }
  
  return result;
});

</script>
<style>
/* *{
  background-color: rgba(0,0,0,0);
  color: #fff;
}
#chart .u-axis{
  background-color: rgba(0,0,0,0);
}
#chart .u-over, .u-under{
  background: rgba(0, 0, 0, 0);
} */
 .uplot-container{
  width: 100%;
  height: 100%;
  overflow: hidden;
 }
 .uplot-container .spin{
  width: 100%;
  display: flex;
  align-items: center;
  justify-content: center;
 }
.uplot-container .ant-modal .ant-modal-body{
  color: #fff !important;
}
.ant-anchor-wrapper .ant-anchor .ant-anchor-link-title{
  color: #fff;
}
.ant-modal .ant-modal-body{
  color: #fff !important;
}

/* 两列布局样式 */
.layout-container {
  display: flex;
  height: 100%;
  width: 100%;
}

/* 左侧固定区域样式 */
.left-sidebar {
  width: 250px;
  height: 100%;
  overflow-y: auto;
  padding: 15px;
  border-right: 1px solid rgba(255, 255, 255, 0.1);
  background-color: rgba(0, 0, 0, 0.2);
  position: sticky;
  top: 0;
}

/* 右侧滚动区域样式 */
.right-content {
  flex: 1;
  height: 100%;
  overflow-y: auto;
  padding: 15px;
}

/* 同步按钮样式 */
.sync-button {
  margin-bottom: 15px;
  width: 100%;
}

/* 左侧Agent组样式 */
.agent-group-sidebar {
  margin-bottom: 20px;
}

/* 右侧Agent组样式 */
.agent-group-content {
  margin-bottom: 30px;
}

/* 标题样式 */
.agent-title {
  margin-bottom: 10px;
  color: #fff;
  font-size: 18px;
  border-bottom: 1px solid rgba(255, 255, 255, 0.2);
  padding-bottom: 5px;
  white-space: nowrap;
  overflow: hidden;
  text-overflow: ellipsis;
  max-width: 100%;
}

/* 锚点容器样式 */
.anchor-container {
  margin-bottom: 15px;
}

/* 锚点样式 */
.uplot-container .ant-anchor {
  background: transparent;
}
.uplot-container .ant-anchor-wrapper {
  margin-left: 0;
  padding-left: 0;
}
.uplot-container .ant-anchor-link {
  padding-left: 0;
  margin-bottom: 8px;
  display: block;
}
.uplot-container .ant-anchor-link-title {
  color: #1890ff;
  cursor: pointer;
  font-size: 14px;
}
.uplot-container .ant-anchor-link-title:hover {
  color: #40a9ff;
}

/* 图表容器样式 */
.charts-container {
  display: flex;
  flex-direction: column;
}

/* 单个图表项样式 */
.chart-item {
  margin-bottom: 25px;
  padding-bottom: 15px;
  border-bottom: 1px dashed rgba(255, 255, 255, 0.1);
}

/* 图表标题样式 */
.chart-title {
  margin-bottom: 10px;
  font-size: 16px;
  color: #fff;
  font-weight: bold;
  text-align: center;
}
</style>
