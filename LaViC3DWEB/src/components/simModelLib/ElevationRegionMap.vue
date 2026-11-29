<template>
  <div
    ref="rootRef"
    class="relative w-full h-full overflow-hidden rounded-xl bg-slate-900 border border-base-300"
    :class="compact ? 'min-h-64' : 'min-h-96'"
  >
    <CommonMap
      v-if="normalizedBounds"
      ref="commonMapRef"
      class="absolute inset-0"
      :init-position="cameraPosition"
      :show-toolbar="false"
      :enable-clear="false"
      :auto-fly-to="false"
      base-layer="dark"
      @map-loaded="handleMapLoaded"
    />

    <div
      v-if="!normalizedBounds"
      class="absolute inset-0 z-10 flex flex-col items-center justify-center px-8 text-center bg-slate-900 text-white/70"
    >
      <i class="fas fa-earth-asia text-5xl mb-4"></i>
      <p class="font-medium">暂无可用的地理范围</p>
      <p class="text-xs mt-2">HGT 文件名需包含标准经纬度编号，例如 N39E075.hgt</p>
    </div>

    <div
      v-else-if="mapError"
      class="absolute inset-0 z-20 flex flex-col items-center justify-center px-8 text-center bg-slate-900 text-white/70"
    >
      <i class="fas fa-triangle-exclamation text-5xl mb-4"></i>
      <p class="font-medium">Cesium 地球初始化失败</p>
      <p class="text-xs mt-2">{{ mapError }}</p>
    </div>

    <div
      v-if="normalizedBounds && !mapError"
      class="absolute left-3 right-3 bottom-3 z-10 rounded-lg bg-slate-950/80 backdrop-blur px-3 py-2 text-xs text-white shadow-lg pointer-events-none"
    >
      <p class="font-medium truncate" :title="assetName">{{ assetName || 'HGT 覆盖区域' }}</p>
      <p class="text-white/70 mt-1">{{ boundsText }}</p>
    </div>
  </div>
</template>

<script setup>
import { computed, nextTick, onBeforeUnmount, ref, watch } from 'vue';
import CommonMap from '../Common/CommonMap.vue';

const props = defineProps({
  bounds: { type: Object, default: null },
  assetName: { type: String, default: '' },
  compact: { type: Boolean, default: false }
});

const rootRef = ref(null);
const commonMapRef = ref(null);
const mapError = ref('');
let viewer = null;
let regionEntity = null;
let resizeObserver = null;

const normalizedBounds = computed(() => {
  const bounds = props.bounds;
  if (!bounds) return null;
  const west = Number(bounds.minLongitude ?? bounds.west);
  const south = Number(bounds.minLatitude ?? bounds.south);
  const east = Number(bounds.maxLongitude ?? bounds.east);
  const north = Number(bounds.maxLatitude ?? bounds.north);
  if (![west, south, east, north].every(Number.isFinite)) return null;
  if (west < -180 || east > 180 || south < -90 || north > 90 || west >= east || south >= north) return null;
  return { west, south, east, north };
});

const cameraPosition = computed(() => {
  const bounds = normalizedBounds.value;
  if (!bounds) return [105, 35, 12000000];
  return [
    (bounds.west + bounds.east) / 2,
    (bounds.south + bounds.north) / 2,
    500000
  ];
});

const boundsText = computed(() => {
  const bounds = normalizedBounds.value;
  if (!bounds) return '';
  return `${bounds.west.toFixed(4)}°, ${bounds.south.toFixed(4)}° 至 ${bounds.east.toFixed(4)}°, ${bounds.north.toFixed(4)}°`;
});

const updateRegion = async () => {
  const bounds = normalizedBounds.value;
  const Cesium = window.Cesium;
  if (!viewer || !bounds || !Cesium) return;

  if (regionEntity) viewer.entities.remove(regionEntity);
  const coordinates = Cesium.Rectangle.fromDegrees(bounds.west, bounds.south, bounds.east, bounds.north);
  regionEntity = viewer.entities.add({
    name: props.assetName || 'HGT 覆盖区域',
    rectangle: {
      coordinates,
      material: Cesium.Color.ORANGE.withAlpha(0.35),
      outline: true,
      outlineColor: Cesium.Color.YELLOW,
      outlineWidth: 4,
      height: 0
    }
  });

  const centerLongitude = (bounds.west + bounds.east) / 2;
  const centerLatitude = (bounds.south + bounds.north) / 2;
  const longitudeSpan = Math.max(bounds.east - bounds.west, 0.01);
  const latitudeSpan = Math.max(bounds.north - bounds.south, 0.01);
  const cameraHeight = Math.max(350000, Math.min(2500000, Math.max(longitudeSpan, latitudeSpan) * 500000));
  viewer.camera.flyTo({
    destination: Cesium.Cartesian3.fromDegrees(centerLongitude, centerLatitude, cameraHeight),
    orientation: {
      heading: 0,
      pitch: Cesium.Math.toRadians(-90),
      roll: 0
    },
    duration: 0
  });
  await nextTick();
  viewer.resize();
  viewer.scene.requestRender();
};

const handleMapLoaded = async (viewerInstance) => {
  try {
    if (!window.Cesium) throw new Error('Cesium 资源未加载');
    mapError.value = '';
    viewer = viewerInstance;
    viewer.scene.globe.depthTestAgainstTerrain = false;
    viewer.scene.globe.enableLighting = false;
    viewer.scene.screenSpaceCameraController.enableTilt = true;
    await updateRegion();

    resizeObserver?.disconnect();
    resizeObserver = new ResizeObserver(() => {
      viewer?.resize();
      viewer?.scene?.requestRender();
    });
    if (rootRef.value) resizeObserver.observe(rootRef.value);
  } catch (error) {
    console.error('HGT Cesium 区域地图初始化失败:', error);
    mapError.value = error.message || '无法初始化 Cesium 地球';
  }
};

watch(normalizedBounds, () => updateRegion());
watch(() => props.assetName, () => {
  if (regionEntity) regionEntity.name = props.assetName || 'HGT 覆盖区域';
});

onBeforeUnmount(() => {
  resizeObserver?.disconnect();
  resizeObserver = null;
  viewer = null;
  regionEntity = null;
});
</script>

<style scoped>
:deep(.common-map-container),
:deep(.cesium-viewer),
:deep(.cesium-viewer-cesiumWidgetContainer),
:deep(.cesium-widget),
:deep(.cesium-widget canvas) {
  width: 100%;
  height: 100%;
}
</style>
