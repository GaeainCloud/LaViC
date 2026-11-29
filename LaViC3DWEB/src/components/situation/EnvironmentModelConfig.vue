<template>
  <div class="h-full p-6 overflow-y-auto main-content-env">

    <div class="grid gap-4 mb-6" :class="gridCols">
      <div v-if="loading" class="col-span-full flex items-center justify-center py-10">
        <span class="daisy-loading daisy-loading-spinner daisy-loading-lg text-primary"></span>
      </div>
      <div v-else-if="modelList.length === 0" class="col-span-full text-center text-gray-500 py-10">
        暂无环境模型
      </div>
      <template v-else>
        <div
          v-for="model in modelList"
          :key="model.id"
          class="flex bg-white dark:bg-base-100 rounded-lg shadow-sm border border-gray-200 hover:shadow-md transition-all duration-300 w-full overflow-hidden h-32"
        >
          <div class="w-24 bg-gray-100 dark:bg-base-200 flex-none flex items-center justify-center border-r border-gray-100 dark:border-gray-700">
            <img
              v-if="model.thumbnailUrl"
              :src="model.thumbnailUrl"
              alt="缩略图"
              class="w-full h-full object-cover"
            >
            <i v-else :class="[getModelIcon(model.type), 'text-4xl text-gray-400']"></i>
          </div>
          <div class="flex-1 p-3 flex flex-col justify-between min-w-0">
            <div>
              <div class="font-bold text-sm text-gray-800 dark:text-gray-100 truncate" :title="model.modelName">{{ model.modelName }}</div>
              <div class="text-xs text-gray-500 mt-1 leading-relaxed">
                <div>创建人: {{ model.createdBy }}</div>
                <div>创建时间: {{ model.createTime }}</div>
              </div>
            </div>
            <div class="flex justify-end gap-2 mt-1">
              <button
                :class="[
                  'daisy-btn daisy-btn-xs daisy-btn-outline font-normal px-2',
                  props.isFormDisabled
                    ? 'border-gray-200 text-gray-400 bg-gray-100 cursor-not-allowed hover:bg-gray-100 hover:border-gray-200'
                    : 'border-blue-400 text-blue-500 hover:bg-blue-50 hover:border-blue-500 bg-transparent'
                ]"
                :disabled="props.isFormDisabled"
                @click="handleAction('edit', model)"
              >
                编辑
              </button>
              <button
                :class="[
                  'daisy-btn daisy-btn-xs border-none font-normal px-3',
                  (props.isFormDisabled || isBuildAdded(model))
                    ? 'bg-gray-300 text-white cursor-not-allowed hover:bg-gray-300'
                    : 'bg-blue-500 hover:bg-blue-600 text-white'
                ]"
                :disabled="props.isFormDisabled || joiningBuildIds.includes(model.id) || isBuildAdded(model)"
                @click="handleAction('add', model)"
              >
                {{ joiningBuildIds.includes(model.id) ? '加入中...' : (isBuildAdded(model) ? '已添加' : '加入') }}
              </button>
            </div>
          </div>
        </div>
      </template>
    </div>
    <DataPagination
      v-model:current="currentPage"
      v-model:pageSize="pageSize"
      :total="total"
      :pageSizeOptions="[6, 12, 24, 48]"
      @change="handlePageChange"
    />
  </div>
</template>

<script setup>
import { ref, computed, onMounted, onBeforeUnmount, watch } from 'vue';
import { message } from 'ant-design-vue';
import DataPagination from '../Common/DataPagination.vue';
import { getAllBuild, saveSimulationBuild } from '../../utils/cesium.js';
import { useRouter } from 'vue-router';

const props = defineProps({
  isFormDisabled: {
    type: Boolean,
    default: false
  },
  simulationSig: {
    type: String,
    default: ''
  },
  simulationBuildings: {
    type: Array,
    default: () => []
  }
});
const emit = defineEmits(['build-added']);
const router = useRouter();

// 容器宽度响应式计算
const containerWidth = ref(window.innerWidth);

// 监听窗口大小变化和侧边栏变化
const updateContainerWidth = () => {
  const mainContent = document.querySelector('.main-content-env');
  if (mainContent) {
    containerWidth.value = mainContent.offsetWidth;
  }
};

// 动态计算网格列数 (参考 mineModelList.vue)
const gridCols = computed(() => {
  const width = containerWidth.value;
  if (width < 640) {
    return 'grid-cols-1';
  } else if (width < 1024) {
    return 'grid-cols-2';
  } else if (width < 1536) {
    return 'grid-cols-3';
  } else {
    return 'grid-cols-5';
  }
});

const modelList = ref([]);
const total = ref(0);
const currentPage = ref(1);
const pageSize = ref(12);
const loading = ref(false);
const currentUserId = ref(sessionStorage.getItem('userId') || '');
const joiningBuildIds = ref([]);
const localAddedBuildSigs = ref([]);

const normalizeBuildSig = (value) => {
  if (value === null || value === undefined) return '';
  return String(value).trim();
};

const extractBuildSig = (build) => {
  return normalizeBuildSig(
    build?.buildAgentKey
    || build?.buildSig
    || build?.id
    || build?.key
  );
};

const addedBuildSigSet = computed(() => {
  const sigs = new Set();
  (props.simulationBuildings || []).forEach((item) => {
    const sig = extractBuildSig(item);
    if (sig) sigs.add(sig);
  });
  (localAddedBuildSigs.value || []).forEach((item) => {
    const sig = normalizeBuildSig(item);
    if (sig) sigs.add(sig);
  });
  return sigs;
});

const isBuildAdded = (target) => {
  const sig = normalizeBuildSig(target?.buildSig || target?.id);
  if (!sig) return false;
  return addedBuildSigSet.value.has(sig);
};

const mapBuildItem = (item, index) => {
  const firstFeature = Array.isArray(item.features) ? item.features[0] : null;
  const featureProps = firstFeature?.properties || {};
  const props = item.properties || featureProps || {};
  const audit = item.audit || {};
  const assetId = item.id || item.buildAgentKey || props.id || featureProps.id || `${currentPage.value}_${index + 1}`;
  const source = props.source || props.sources?.[0]?.dataset || '未知来源';
  const type = props.type || (source === 'osm' ? '建筑 (OSM)' : '建筑');
  const thumbnailUrl = item.thumbnailUrl
    || (typeof item.thumbnail === 'string' ? item.thumbnail : item.thumbnail?.url)
    || (typeof props.thumbnail === 'string' ? props.thumbnail : props.thumbnail?.url)
    || '';

  return {
    id: assetId,
    buildSig: normalizeBuildSig(item.buildAgentKey || item.id || props.id || featureProps.id || ''),
    modelName: item.name || props.name || `建筑_${String(assetId).slice(-6)}`,
    type,
    thumbnailUrl,
    createdBy: audit.createdBy || '--',
    createTime: audit.createdOn || '--'
  };
};

const getModelIcon = (type = '') => {
  if (type.includes('植被')) return 'fa-solid fa-tree';
  if (type.includes('塔') || type.includes('基站')) return 'fa-solid fa-tower-broadcast';
  if (type.includes('建筑')) return 'fa-regular fa-building';
  return 'fa-solid fa-cube';
};

const fetchModelList = async () => {
  loading.value = true;
  try {
    const res = await getAllBuild({
      pageNum: currentPage.value,
      pageSize: pageSize.value,
      createdById: currentUserId.value
    });
    if (res.code === 200) {
      const content = res?.data?.content || [];
      total.value = res?.data?.totalElements || 0;
      modelList.value = content.map(mapBuildItem);
    } else {
      message.error(res.message || '获取环境模型失败');
    }
  } catch (error) {
    console.error('获取环境模型出错:', error);
    message.error('获取环境模型失败');
  } finally {
    loading.value = false;
  }
};

const handlePageChange = ({ page, pageSize: size }) => {
  currentPage.value = page;
  pageSize.value = size;
  fetchModelList();
};

const handleAction = (action, target) => {
  if (props.isFormDisabled) {
    message.warning('当前处于运行模式，无法执行该操作');
    return;
  }
  if (action === 'edit') {
    if (!target?.id) {
      message.error('缺少模型ID，无法编辑');
      return;
    }
    router.push({
      path: '/environmentAssetDetail',
      query: { id: target.id }
    });
    return;
  }
  if (action === 'add') {
    if (!props.simulationSig) {
      message.warning('缺少想定标识，无法加入建筑');
      return;
    }
    if (!target?.buildSig) {
      message.error('缺少建筑标识，无法加入');
      return;
    }
    if (isBuildAdded(target)) {
      return;
    }
    if (joiningBuildIds.value.includes(target.id)) {
      return;
    }

    joiningBuildIds.value.push(target.id);
    saveSimulationBuild({
      buildSig: target.buildSig,
      simulationSig: props.simulationSig
    }).then((res) => {
      if (res?.code === 200) {
        localAddedBuildSigs.value.push(target.buildSig);
        message.success('加入成功');
        emit('build-added', {
          buildSig: target.buildSig,
          simulationSig: props.simulationSig
        });
      } else {
        message.error(res?.message || '加入失败');
      }
    }).catch((error) => {
      console.error('加入建筑失败:', error);
      message.error('加入失败，请稍后重试');
    }).finally(() => {
      joiningBuildIds.value = joiningBuildIds.value.filter(id => id !== target.id);
    });
    return;
  }
  const targetName = typeof target === 'string' ? target : (target?.modelName || '建筑模型');
  console.log(`Action: ${action}, Target: ${targetName}`);
  message.info(`${action === 'add' ? '添加' : action === 'config' ? '配置' : '编辑'}功能开发中...`);
};

let resizeObserver = null;

watch(() => props.simulationSig, () => {
  localAddedBuildSigs.value = [];
});

onMounted(() => {
  updateContainerWidth();
  fetchModelList();
  window.addEventListener('resize', updateContainerWidth);
  
  // 使用 MutationObserver 或 ResizeObserver 监听容器变化
  const mainContent = document.querySelector('.main-content-env');
  if (mainContent && window.ResizeObserver) {
    resizeObserver = new ResizeObserver(() => {
      updateContainerWidth();
    });
    resizeObserver.observe(mainContent);
  }
});

onBeforeUnmount(() => {
  window.removeEventListener('resize', updateContainerWidth);
  if (resizeObserver) {
    resizeObserver.disconnect();
  }
});
</script>

<style scoped>
/* 保持与 mineModelList.vue 一致的样式 */
.daisy-card-compact .daisy-card-body {
  padding: 1rem;
}
</style>
