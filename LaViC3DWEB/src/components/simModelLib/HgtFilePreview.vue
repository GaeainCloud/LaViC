<template>
  <div class="rounded-xl border border-base-300 bg-base-200/30 overflow-hidden">
    <div class="flex items-center justify-between gap-3 px-4 py-3 border-b border-base-300">
      <div class="min-w-0">
        <p class="font-medium text-sm">高程区域预览</p>
        <p class="text-xs text-base-content/50 truncate" :title="file?.name || ''">
          {{ file?.name || '尚未选择 HGT 文件' }}
        </p>
      </div>
      <span v-if="file" class="daisy-badge daisy-badge-outline shrink-0">{{ formatFileSize(file.size) }}</span>
    </div>

    <div v-if="file" class="relative">
      <ElevationRegionMap
        :asset-name="file.name.replace(/\.hgt$/i, '')"
        :bounds="bounds"
        compact
      />
      <span class="absolute top-3 left-3 z-10 daisy-badge daisy-badge-neutral pointer-events-none">
        {{ sampleCount }} × {{ sampleCount }} 采样点
      </span>
    </div>

    <div v-else class="min-h-64 flex flex-col items-center justify-center px-6 text-center bg-slate-950 text-white/60">
      <i class="fas fa-earth-asia text-5xl mb-3"></i>
      <p class="text-sm">选择文件后将在 Cesium 地球中显示覆盖区域</p>
    </div>
  </div>
</template>

<script setup>
import ElevationRegionMap from './ElevationRegionMap.vue';

defineProps({
  file: { type: Object, default: null },
  sampleCount: { type: Number, default: 0 },
  bounds: { type: Object, default: null }
});

const formatFileSize = (value) => {
  const bytes = Number(value);
  if (!Number.isFinite(bytes) || bytes < 0) return '--';
  if (bytes < 1024 ** 2) return `${(bytes / 1024).toFixed(2)} KB`;
  return `${(bytes / 1024 ** 2).toFixed(2)} MB`;
};
</script>
