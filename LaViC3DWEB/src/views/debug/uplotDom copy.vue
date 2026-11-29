<template>
  <div ref="uplotContainer" class="uplot-container">
    <div v-if="loading" class="spin"><a-spin /></div>
    <a-button v-if="showSyncButton" @click="toggleSync" type="primary">
      {{ syncEnabled ? '禁用同步' : '启用同步' }}
    </a-button>

    <div v-for="(item, index) in paramDataList" :key="item.key || index" class="chart-item">
      <div class="chart-header">
        <h2 :title="getTitle(item)">{{ getDisplayName(item) }}</h2>
        <div v-if="item.key" :id="item.key" class="chart-container"></div>
      </div>
    </div>

    <a-modal v-model:open="modalVisible" :title="modalTitle" width="60%" :footer="null">
      <modelList 
        :data="modalData" 
        :timestamp="baseTimestamp" 
        :type="chartType" 
        :visible="modalVisible"
      />
    </a-modal>
  </div>
</template>

<script setup>
import { ref, computed, onMounted, onBeforeUnmount } from 'vue';
import { message } from 'ant-design-vue';
import uPlot from 'uplot';
import { CHART_CONFIG } from './config';
import { useChartStore } from './chartStore';
import { debounce } from 'lodash-es';

// Props & Emits
const props = defineProps({
  paramDataList: { type: Array, default: () => [] },
  type: { type: String, required: true },
  baseTimestamp: { type: Number, required: true }
});

const emit = defineEmits(['uplotHandle', 'uplotInfo', 'uplotsArray']);

// Refs & Reactive States
const uplotContainer = ref(null);
const loading = ref(false);
const modalVisible = ref(false);
const modalData = ref([]);
const syncEnabled = ref(true);
const charts = ref([]);

// Computed
const showSyncButton = computed(() => 
  props.paramDataList.length > 0 && props.type === 'vardefs'
);

const modalTitle = computed(() => 
  props.type === 'vardefs' ? '自定义参数' : '动作指令'  
);

const chartType = computed(() => props.type);

// Methods
const getDisplayName = {
  'vardefs': (item) => `${item.agentName}.${item.varSig}`,
  'axtionexec': (item) => `${item.agentName}.${item.axnKeyword}`,
  // 其他类型可以继续添加...
};

const getTitle = (item) => getDisplayName(item);

const initChart = (element, container) => {
  try {
    const { xData, yData } = prepareChartData(element);
    const options = getChartOptions(getDisplayName(element), container.clientWidth - 50);
    const chart = new uPlot(options, [xData, yData], container);
    charts.value.push(chart);
    return chart;
  } catch (error) {
    console.error('Chart initialization failed:', error);
    message.error('图表初始化失败');
  }
};

const prepareChartData = (element) => {
  if (!element.Param?.length) {
    throw new Error('Invalid param data');
  }
  return {
    xData: element.Param.map(item => item.timestamp),
    yData: element.Param.map(item => item.sim_time)
  };
};

const updateCharts = debounce(async (data) => {
  try {
    loading.value = true;

    // Cleanup old charts
    charts.value.forEach(chart => chart.destroy());
    charts.value = [];

    if (!data.length) {
      throw new Error('No data available');
    }

    // Create new charts
    await Promise.all(data.map(element => {
      const container = document.getElementById(element.key);
      if (container) {
        return initChart(element, container);
      }
    }));

    syncCursor();
  } catch (error) {
    console.error('Failed to update charts:', error);
    message.error('更新图表失败');
  } finally {
    loading.value = false;
  }
}, 200);

const handleChartClick = async (timestamp) => {
  try {
    loading.value = true;
    modalData.value = await processChartData(timestamp);
    modalVisible.value = true;
  } catch (error) {
    console.error('Failed to handle chart click:', error);
    message.error('处理图表点击失败');
  } finally {
    loading.value = false;
  }
};

const processChartData = async (timestamp) => {
  const paramMap = new Map();
  props.paramDataList.forEach(item => {
    item.Param?.forEach(param => {
      paramMap.set(param.timestamp, param);
    });
  });

  return props.paramDataList
    .filter(item => {
      const matchedItem = paramMap.get(timestamp);
      if (matchedItem) {
        item.paramExample = matchedItem;
        return true;
      }
      return false;
    });
};

// Lifecycle
onMounted(() => {
  if (props.paramDataList.length) {
    updateCharts(props.paramDataList);
  }
});

onBeforeUnmount(() => {
  charts.value.forEach(chart => chart.destroy());
});

// Watch
watch(() => props.paramDataList, (newData) => {
  if (newData.length) {
    updateCharts(newData);
  }
});
</script>

<style scoped>
.uplot-container {
  height: 100%;
  width: 100%;
  overflow-y: auto;
  padding: 16px;
}

.chart-item {
  margin-bottom: 24px;
}

.chart-header {
  display: flex;
  align-items: center;
  margin-bottom: 16px;
}

.chart-header h2 {
  width: 250px;
  margin-right: 20px;
  white-space: nowrap;
  overflow: hidden;
  text-overflow: ellipsis;
}

.chart-container {
  flex: 1;
  min-height: 200px;
}

.spin {
  @apply flex items-center justify-center w-full h-full;
}

:deep(.ant-modal-body) {
  color: #fff !important;
}
</style>