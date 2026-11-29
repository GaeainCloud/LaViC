<template>
  <section class="h-full flex flex-col bg-base-100">
    <header class="flex items-center justify-between gap-4 px-5 py-3 border-b border-base-300">
      <div>
        <h3 class="font-semibold">高程数据</h3>
        <p class="text-xs text-base-content/60 mt-1">勾选“我的模型”中的 HGT 高程资产，可在想定地图中预览覆盖区域</p>
      </div>
      <div class="flex items-center gap-2">
        <span class="daisy-badge daisy-badge-outline">已选 {{ selectedAssets.length }}</span>
        <button class="daisy-btn daisy-btn-sm daisy-btn-ghost" :disabled="loading" @click="loadAssets">
          <i class="fas fa-rotate-right"></i>
          刷新
        </button>
        <button
          class="daisy-btn daisy-btn-sm daisy-btn-primary"
          :disabled="disabled || saving || selectedAssets.length === 0"
          @click="confirmSelection"
        >
          <span v-if="saving" class="daisy-loading daisy-loading-spinner daisy-loading-xs"></span>
          {{ saving ? '添加中...' : '确认添加' }}
        </button>
      </div>
    </header>

    <div v-if="loading" class="flex-1 flex items-center justify-center">
      <span class="daisy-loading daisy-loading-spinner daisy-loading-lg text-primary"></span>
    </div>
    <div v-else-if="assets.length === 0" class="flex-1 flex flex-col items-center justify-center text-base-content/50">
      <i class="fas fa-mountain text-4xl mb-3"></i>
      <p>暂无可用高程资产</p>
      <p class="text-xs mt-1">请先在“我的模型 > 高程数据”中上传 HGT 文件</p>
    </div>
    <div v-else class="flex-1 overflow-auto p-4">
      <div class="grid grid-cols-1 md:grid-cols-2 xl:grid-cols-3 2xl:grid-cols-4 gap-3">
        <label
          v-for="asset in assets"
          :key="getElevationAssetSig(asset)"
          class="rounded-lg border p-3 flex items-start gap-3 transition-colors"
          :class="isAttached(asset)
            ? 'border-success/40 bg-success/5 cursor-not-allowed opacity-70'
            : (isSelected(asset) ? 'border-primary bg-primary/10 cursor-pointer' : 'border-base-300 hover:border-primary/50 cursor-pointer')"
        >
          <input
            type="checkbox"
            class="daisy-checkbox daisy-checkbox-primary daisy-checkbox-sm mt-0.5"
            :checked="isAttached(asset) || isSelected(asset)"
            :disabled="disabled || isAttached(asset)"
            @change="toggleAsset(asset)"
          >
          <span class="min-w-0 flex-1">
            <span class="flex items-center justify-between gap-2">
              <span class="font-medium truncate" :title="asset.assetName || asset.fileName">{{ asset.assetName || asset.fileName || '未命名高程' }}</span>
              <span v-if="isAttached(asset)" class="daisy-badge daisy-badge-success daisy-badge-sm shrink-0">已添加</span>
            </span>
            <span class="block text-xs text-base-content/60 mt-1 truncate" :title="asset.fileName">{{ asset.fileName || 'HGT 高程数据' }}</span>
            <span class="block text-xs text-base-content/50 mt-2">{{ formatBounds(asset) }}</span>
          </span>
        </label>
      </div>
    </div>
  </section>
</template>

<script setup>
import { computed, onBeforeUnmount, onMounted, ref, watch } from 'vue';
import { message } from 'ant-design-vue';
import {
  getAllElevationAsset,
  getElevationAssetById,
  saveSimulationElevationAsset
} from '../../utils/cesium.js';
import {
  extractElevationPage,
  isSuccessfulResponse,
  unwrapResponseData
} from '../simModelLib/elevationAssetResponse.js';
import {
  getElevationAssetBounds,
  getElevationAssetSig,
  unwrapElevationAsset
} from '../simModelLib/elevationAssetBounds.js';

const props = defineProps({
  simulationSig: { type: String, default: '' },
  simulationAssets: { type: Array, default: () => [] },
  disabled: { type: Boolean, default: false }
});

const emit = defineEmits(['preview-change', 'assets-changed']);
const assets = ref([]);
const selectedAssetSigs = ref([]);
const assetDetails = ref(new Map());
const loading = ref(false);
const saving = ref(false);

const attachedSigs = computed(() => new Set(props.simulationAssets.map(getElevationAssetSig).filter(Boolean)));
const selectedAssets = computed(() => selectedAssetSigs.value
  .map(sig => assetDetails.value.get(sig) || assets.value.find(asset => getElevationAssetSig(asset) === sig))
  .filter(Boolean));

const isAttached = asset => attachedSigs.value.has(getElevationAssetSig(asset));
const isSelected = asset => selectedAssetSigs.value.includes(getElevationAssetSig(asset));

const loadAssets = async () => {
  loading.value = true;
  try {
    const res = await getAllElevationAsset({ pageNum: 1, pageSize: 1000 });
    if (!isSuccessfulResponse(res)) throw new Error(res?.message || '获取高程资产失败');
    assets.value = extractElevationPage(res).content.map(unwrapElevationAsset);
  } catch (error) {
    console.error('获取高程资产失败:', error);
    message.error(error.message || '获取高程资产失败');
  } finally {
    loading.value = false;
  }
};

const emitPreview = () => emit('preview-change', selectedAssets.value);

const loadAssetDetail = async (asset) => {
  const elevationSig = getElevationAssetSig(asset);
  if (!elevationSig) return;
  try {
    const res = await getElevationAssetById({ elevationSig });
    if (!isSuccessfulResponse(res)) return;
    const detail = unwrapElevationAsset({ ...asset, ...(unwrapResponseData(res) || {}) });
    const nextDetails = new Map(assetDetails.value);
    nextDetails.set(elevationSig, detail);
    assetDetails.value = nextDetails;
    emitPreview();
  } catch (error) {
    console.warn('获取高程资产详情失败，使用列表数据预览:', error);
  }
};

const toggleAsset = (asset) => {
  const elevationSig = getElevationAssetSig(asset);
  if (!elevationSig || isAttached(asset)) return;
  if (selectedAssetSigs.value.includes(elevationSig)) {
    selectedAssetSigs.value = selectedAssetSigs.value.filter(sig => sig !== elevationSig);
  } else {
    selectedAssetSigs.value = [...selectedAssetSigs.value, elevationSig];
    loadAssetDetail(asset);
  }
  emitPreview();
};

const confirmSelection = async () => {
  if (!props.simulationSig) {
    message.warning('缺少想定 ID，无法添加高程数据');
    return;
  }
  saving.value = true;
  let successCount = 0;
  try {
    for (const elevationSig of selectedAssetSigs.value) {
      const res = await saveSimulationElevationAsset({
        simulationSig: props.simulationSig,
        elevationSig
      });
      if (!isSuccessfulResponse(res)) throw new Error(res?.message || '添加高程资产失败');
      successCount += 1;
    }
    message.success(`已添加 ${successCount} 个高程资产`);
    selectedAssetSigs.value = [];
    assetDetails.value = new Map();
    emitPreview();
    emit('assets-changed');
  } catch (error) {
    console.error('添加想定高程资产失败:', error);
    if (successCount > 0) emit('assets-changed');
    message.error(successCount > 0 ? `已添加 ${successCount} 个，其余添加失败` : (error.message || '添加高程资产失败'));
  } finally {
    saving.value = false;
  }
};

const formatBounds = (asset) => {
  const bounds = getElevationAssetBounds(asset);
  if (!bounds) return '暂未解析地理范围';
  return `${bounds.minLongitude.toFixed(3)}°, ${bounds.minLatitude.toFixed(3)}° — ${bounds.maxLongitude.toFixed(3)}°, ${bounds.maxLatitude.toFixed(3)}°`;
};

watch(() => props.simulationAssets, () => {
  selectedAssetSigs.value = selectedAssetSigs.value.filter(sig => !attachedSigs.value.has(sig));
  emitPreview();
}, { deep: true });

onMounted(loadAssets);
onBeforeUnmount(() => emit('preview-change', []));
</script>
