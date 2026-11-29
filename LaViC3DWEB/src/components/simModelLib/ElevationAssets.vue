<template>
  <div class="fade-in w-full" data-testid="elevation-assets-page">
    <div class="mb-6 rounded-lg bg-white pl-0 shadow-sm gaea-dark:bg-gray-800">
      <div class="flex flex-col items-start justify-between gap-4 p-6 xl:flex-row xl:items-end">
        <div class="flex w-full flex-grow flex-wrap items-center gap-3 xl:w-auto">
          <div class="w-full sm:w-40">
            <label for="elevation-creator-filter" class="mb-1 block text-xs font-medium text-base-content/60">创建人</label>
            <select
              id="elevation-creator-filter"
              v-model="createdById"
              class="daisy-select daisy-select-bordered w-full"
              @change="handleFilterChange"
            >
              <option v-for="user in filterUsers" :key="user.value" :value="user.value">{{ user.text }}</option>
            </select>
          </div>

          <div class="w-full sm:w-48">
            <label for="elevation-name-filter" class="mb-1 block text-xs font-medium text-base-content/60">搜索高程资产名称</label>
            <input
              id="elevation-name-filter"
              v-model="assetName"
              type="search"
              class="daisy-input daisy-input-bordered w-full"
              placeholder="搜索高程资产名称"
              @input="handleSearchInput"
            >
          </div>
        </div>

        <div class="flex w-full flex-wrap items-center gap-2 xl:w-auto xl:justify-end">
          <button type="button" class="daisy-btn daisy-btn-outline border-base-300 font-normal" :disabled="loading" @click="loadAssets()">
            <i class="fas fa-rotate-right mr-1"></i>刷新
          </button>
          <button type="button" class="daisy-btn daisy-btn-primary px-6" :disabled="uploading" @click="openUploadModal">
            <i class="fas fa-upload mr-1"></i>上传 HGT 文件
          </button>
        </div>
      </div>
    </div>

    <div class="mb-6 grid gap-6" :class="gridCols">
      <div
        v-show="loading"
        class="col-span-full mb-6 flex flex-col items-center justify-center py-12"
      >
        <span class="daisy-loading daisy-loading-spinner daisy-loading-xl daisy-text-primary mb-4"></span>
        <p class="text-lg font-medium text-gray-600 gaea-dark:text-gray-300">正在加载高程资产数据...</p>
      </div>

      <div class="contents" data-testid="elevation-asset-list">
        <article
          v-for="asset in assets"
          :key="asset._rowKey"
          class="daisy-card daisy-card-compact daisy-bg-base-100 daisy-border w-full max-w-sm cursor-pointer shadow-md transition-shadow duration-300 hover:shadow-xl"
          :class="selectedAssetKey === asset._rowKey ? 'ring-2 ring-primary' : ''"
          role="radio"
          :aria-checked="selectedAssetKey === asset._rowKey"
          tabindex="0"
          @click="selectAsset(asset)"
          @keydown.enter.prevent="selectAsset(asset)"
          @keydown.space.prevent="selectAsset(asset)"
        >
          <figure class="relative">
            <div class="group flex h-48 w-full flex-col items-center justify-center overflow-hidden bg-base-200 bg-gradient-to-br from-sky-50 via-emerald-50 to-amber-50 gaea-dark:from-slate-800 gaea-dark:via-slate-700 gaea-dark:to-slate-800">
              <input
                type="radio"
                name="elevation-asset-selection"
                class="daisy-radio daisy-radio-primary absolute left-3 top-3"
                :checked="selectedAssetKey === asset._rowKey"
                :aria-label="`选择 ${asset.assetName}`"
                @click.stop
                @change="selectAsset(asset)"
              >
              <i class="fas fa-mountain mb-3 text-7xl text-primary/20 transition-transform duration-500 group-hover:scale-110"></i>
              <span class="daisy-badge daisy-badge-outline">{{ asset.resolutionType || 'HGT' }}</span>
            </div>
          </figure>

          <div class="daisy-card-body p-4">
            <div class="flex items-start justify-between gap-2">
              <h3 class="min-w-0 flex-1 truncate text-lg font-medium" :title="asset.assetName">{{ asset.assetName }}</h3>
              <span class="daisy-badge daisy-badge-sm" :class="statusClass(asset.status)">{{ statusText(asset.status) }}</span>
            </div>
            <div class="mt-2 space-y-1">
              <p class="truncate text-sm text-gray-500 gaea-dark:text-gray-400" :title="asset.fileName"><i class="fas fa-file-alt mr-2 w-4"></i>文件：{{ asset.fileName || '--' }}</p>
              <p class="text-sm text-gray-500 gaea-dark:text-gray-400"><i class="fas fa-ruler-combined mr-2 w-4"></i>采样点：{{ asset.sampleCount || '--' }}</p>
              <p class="text-sm text-gray-500 gaea-dark:text-gray-400"><i class="fas fa-map-marker-alt mr-2 w-4"></i>左下角：{{ formatLocation(asset) }}</p>
              <p class="text-sm text-gray-500 gaea-dark:text-gray-400"><i class="fas fa-user mr-2 w-4"></i>创建人：{{ asset.audit?.createdBy || '系统' }}</p>
              <p class="text-sm text-gray-500 gaea-dark:text-gray-400"><i class="fas fa-clock mr-2 w-4"></i>创建时间：{{ asset.audit?.createdOn || '--' }}</p>
            </div>
            <div class="daisy-card-actions mt-3 flex flex-wrap gap-2">
              <button type="button" class="daisy-btn daisy-btn-sm daisy-btn-outline" :disabled="!asset.elevationSig" title="详情" @click.stop="openDetail(asset)">
                <i class="fas fa-eye"></i>
              </button>
              <button type="button" class="daisy-btn daisy-btn-sm daisy-btn-outline" :disabled="!asset.elevationSig" title="修改" @click.stop="openEdit(asset)">
                <i class="fas fa-edit"></i>
              </button>
              <button type="button" class="daisy-btn daisy-btn-sm daisy-btn-error daisy-btn-outline" :disabled="!asset.elevationSig" title="删除" @click.stop="openDelete(asset)">
                <i class="fas fa-trash"></i>
              </button>
            </div>
          </div>
        </article>
      </div>

      <div
        v-show="!loading && assets.length === 0"
        class="col-span-full flex flex-col items-center justify-center rounded-xl border border-dashed border-base-300 bg-base-200/20 py-20"
      >
        <i class="fas fa-mountain mb-4 text-5xl text-base-content/20"></i>
        <p class="font-medium">暂无高程资产数据</p>
        <p class="mt-2 text-xs text-base-content/50">可以调整搜索条件或上传 HGT 高程文件</p>
      </div>
    </div>

    <footer class="flex flex-col items-center justify-between gap-3 rounded-lg border-t border-gray-200 bg-white px-4 py-3 shadow sm:flex-row">
      <span class="text-sm text-gray-700">显示第 {{ totalItems ? (currentPage - 1) * pageSize + 1 : 0 }} 到 {{ Math.min(currentPage * pageSize, totalItems) }} 条，共 {{ totalItems }} 条</span>
      <div class="flex items-center space-x-2">
        <label for="elevation-page-size" class="daisy-label p-0">每页显示:</label>
        <select id="elevation-page-size" v-model.number="pageSize" class="daisy-select daisy-select-sm mr-2 cursor-pointer py-1" @change="handlePageSizeChange">
          <option :value="8">8</option>
          <option :value="12">12</option>
          <option :value="24">24</option>
          <option :value="48">48</option>
        </select>
        <button type="button" class="daisy-btn daisy-btn-sm" :class="currentPage <= 1 ? 'cursor-not-allowed opacity-50' : 'cursor-pointer'" :disabled="loading || currentPage <= 1" aria-label="上一页" @click="changePage(currentPage - 1)"><i class="fas fa-chevron-left"></i></button>
        <button type="button" class="daisy-btn daisy-btn-primary daisy-btn-sm min-w-10" disabled>{{ currentPage }}</button>
        <button type="button" class="daisy-btn daisy-btn-sm" :class="currentPage >= totalPages ? 'cursor-not-allowed opacity-50' : 'cursor-pointer'" :disabled="loading || currentPage >= totalPages" aria-label="下一页" @click="changePage(currentPage + 1)"><i class="fas fa-chevron-right"></i></button>
      </div>
    </footer>

    <div v-show="uploadModalOpen" class="fixed inset-0 z-[1000] flex items-center justify-center bg-black/50 p-4" role="dialog" aria-modal="true" aria-label="上传 HGT 文件" @click.self="closeUploadModal">
      <div class="max-h-[92vh] w-full max-w-4xl overflow-y-auto rounded-xl bg-base-100 p-6 shadow-2xl">
        <div class="mb-5 flex items-start justify-between gap-4">
          <div>
            <h2 class="text-lg font-bold">上传 HGT 文件</h2>
            <p class="mt-1 text-xs text-base-content/50">仅支持标准 SRTM HGT 文件（1201 × 1201 或 3601 × 3601 采样点）</p>
          </div>
          <button type="button" class="daisy-btn daisy-btn-circle daisy-btn-ghost daisy-btn-sm" :disabled="uploading" aria-label="关闭上传弹窗" @click="closeUploadModal">✕</button>
        </div>

        <div class="grid grid-cols-1 gap-5 lg:grid-cols-[minmax(0,0.8fr)_minmax(0,1.2fr)]">
          <div class="space-y-4">
            <div
              class="rounded-xl border-2 border-dashed p-6 text-center"
              :class="uploadDragging ? 'border-primary bg-primary/10' : 'border-base-300 bg-base-200/20'"
              @dragover.prevent="uploadDragging = true"
              @dragleave.prevent="uploadDragging = false"
              @drop.prevent="handleUploadDrop"
            >
              <i class="fas fa-file-arrow-up mb-3 text-4xl text-primary/70"></i>
              <p class="font-medium">选择或拖入 HGT 文件</p>
              <p class="mt-2 text-xs text-base-content/50">文件扩展名必须为 .hgt，且大小必须符合标准采样规格</p>
              <button type="button" class="daisy-btn daisy-btn-outline daisy-btn-primary mt-4" :disabled="uploading" @click="chooseUploadFile">
                <i class="fas fa-folder-open"></i>
                选择文件
              </button>
              <input ref="uploadInput" type="file" class="hidden" accept=".hgt" @change="handleUploadChange">
            </div>

            <div class="min-h-20 rounded-lg bg-base-200/50 p-3 text-sm">
              <div v-show="uploadFile" class="flex items-start gap-3">
                <i class="fas fa-file-lines mt-1 text-primary"></i>
                <div class="min-w-0 flex-1">
                  <p class="break-all font-medium">{{ uploadFile?.name || '' }}</p>
                  <p class="mt-1 text-xs text-base-content/50">{{ uploadFile ? formatFileSize(uploadFile.size) : '' }} · {{ uploadSampleCount }} × {{ uploadSampleCount }} 采样点</p>
                </div>
                <button type="button" class="daisy-btn daisy-btn-circle daisy-btn-ghost daisy-btn-xs" :disabled="uploading" aria-label="移除文件" @click="resetUploadFile">✕</button>
              </div>
              <p v-show="!uploadFile" class="py-5 text-center text-base-content/40">尚未选择文件</p>
            </div>
          </div>

          <HgtFilePreview :file="uploadFile" :sample-count="uploadSampleCount" :bounds="uploadBounds" />
        </div>

        <div class="mt-6 flex justify-end gap-2">
          <button type="button" class="daisy-btn daisy-btn-ghost" :disabled="uploading" @click="closeUploadModal">取消</button>
          <button type="button" class="daisy-btn daisy-btn-primary" :disabled="uploading || !uploadFile" @click="submitUpload">
            <span class="daisy-loading daisy-loading-spinner daisy-loading-sm" :class="uploading ? '' : 'invisible'"></span>
            {{ uploading ? '上传中...' : '上传' }}
          </button>
        </div>
      </div>
    </div>

    <div v-show="detailModalOpen" class="fixed inset-0 z-[1000] flex items-center justify-center bg-black/50 p-4" role="dialog" aria-modal="true" aria-label="高程资产详情" @click.self="detailModalOpen = false">
      <div class="max-h-[90vh] w-full max-w-3xl overflow-y-auto rounded-xl bg-base-100 p-6 shadow-2xl">
        <div class="mb-5 flex items-center justify-between gap-4">
          <h2 class="text-lg font-bold">高程资产详情</h2>
          <button type="button" class="daisy-btn daisy-btn-circle daisy-btn-ghost daisy-btn-sm" aria-label="关闭详情" @click="detailModalOpen = false">✕</button>
        </div>
        <div v-show="detailLoading" class="flex min-h-48 items-center justify-center"><span class="daisy-loading daisy-loading-spinner daisy-loading-lg"></span></div>
        <dl v-show="!detailLoading" class="grid grid-cols-1 gap-4 text-sm sm:grid-cols-2">
          <div v-for="item in detailItems" :key="item.label" class="rounded-lg bg-base-200/50 p-3">
            <dt class="text-xs text-base-content/50">{{ item.label }}</dt>
            <dd class="mt-1 break-all font-medium">{{ item.value }}</dd>
          </div>
        </dl>
      </div>
    </div>

    <div v-show="editModalOpen" class="fixed inset-0 z-[1000] flex items-center justify-center bg-black/50 p-4" role="dialog" aria-modal="true" aria-label="修改高程资产" @click.self="closeEditModal">
      <div class="max-h-[90vh] w-full max-w-2xl overflow-y-auto rounded-xl bg-base-100 p-6 shadow-2xl">
        <div class="mb-5 flex items-center justify-between gap-4">
          <h2 class="text-lg font-bold">修改高程资产</h2>
          <button type="button" class="daisy-btn daisy-btn-circle daisy-btn-ghost daisy-btn-sm" :disabled="saving" aria-label="关闭修改弹窗" @click="closeEditModal">✕</button>
        </div>
        <div v-show="editLoading" class="flex min-h-48 items-center justify-center"><span class="daisy-loading daisy-loading-spinner daisy-loading-lg"></span></div>
        <div v-show="!editLoading" class="grid grid-cols-1 gap-4 sm:grid-cols-2">
          <label class="daisy-form-control sm:col-span-2">
            <span class="daisy-label-text mb-1">资产名称</span>
            <input v-model="editForm.assetName" class="daisy-input daisy-input-bordered" maxlength="128">
            <span v-show="editNameError" class="mt-1 text-xs text-error">{{ editNameError }}</span>
          </label>
          <label class="daisy-form-control">
            <span class="daisy-label-text mb-1">坐标系</span>
            <input v-model="editForm.coordinateSystem" class="daisy-input daisy-input-bordered">
          </label>
          <label class="daisy-form-control">
            <span class="daisy-label-text mb-1">分辨率类型</span>
            <input v-model="editForm.resolutionType" class="daisy-input daisy-input-bordered">
          </label>
          <label class="daisy-form-control">
            <span class="daisy-label-text mb-1">状态</span>
            <select v-model="editForm.status" class="daisy-select daisy-select-bordered">
              <option value="READY">可用</option>
              <option value="DISABLED">已禁用</option>
              <option value="PROCESSING">同步中</option>
            </select>
          </label>
          <label class="daisy-form-control sm:col-span-2">
            <span class="daisy-label-text mb-1">描述</span>
            <textarea v-model="editForm.description" class="daisy-textarea daisy-textarea-bordered" rows="3"></textarea>
          </label>
        </div>
        <div class="mt-6 flex justify-end gap-2">
          <button type="button" class="daisy-btn daisy-btn-ghost" :disabled="saving" @click="closeEditModal">取消</button>
          <button type="button" class="daisy-btn daisy-btn-primary" :disabled="saving || editLoading" @click="submitEdit">{{ saving ? '保存中...' : '保存' }}</button>
        </div>
      </div>
    </div>

    <div v-show="deleteModalOpen" class="fixed inset-0 z-[1000] flex items-center justify-center bg-black/50 p-4" role="dialog" aria-modal="true" aria-label="删除高程资产" @click.self="closeDeleteModal">
      <div class="w-full max-w-md rounded-xl bg-base-100 p-6 shadow-2xl">
        <h2 class="text-lg font-bold">确认删除</h2>
        <p class="py-5 text-sm">确定要删除高程资产“{{ deleteAsset?.assetName || '' }}”吗？此操作不可撤销。</p>
        <div class="flex justify-end gap-2">
          <button type="button" class="daisy-btn daisy-btn-ghost" :disabled="deleting" @click="closeDeleteModal">取消</button>
          <button type="button" class="daisy-btn daisy-btn-error" :disabled="deleting" @click="confirmDelete">{{ deleting ? '删除中...' : '删除' }}</button>
        </div>
      </div>
    </div>

    <div v-show="drawerOpen" class="fixed inset-0 z-[900] bg-black/30" @click.self="closeDrawer">
      <aside class="absolute inset-y-0 right-0 flex w-[min(720px,92vw)] flex-col overflow-y-auto bg-base-100 p-6 shadow-2xl">
        <div class="mb-4 flex items-center justify-between gap-4">
          <div class="min-w-0">
            <h2 class="text-lg font-bold">HGT 覆盖区域</h2>
            <p class="truncate text-sm text-base-content/60">{{ drawerAsset?.assetName || '--' }}</p>
          </div>
          <button type="button" class="daisy-btn daisy-btn-circle daisy-btn-ghost daisy-btn-sm" aria-label="关闭地图抽屉" @click="closeDrawer">✕</button>
        </div>
        <div v-show="mapLoading" class="flex min-h-96 flex-1 items-center justify-center"><span class="daisy-loading daisy-loading-spinner daisy-loading-lg"></span></div>
        <div v-show="!mapLoading" class="min-h-96 flex-1">
          <ElevationRegionMap :asset-name="drawerAsset?.assetName || ''" :bounds="drawerBounds" />
        </div>
        <p class="mt-4 text-xs text-base-content/50"><i class="fas fa-square mr-2 text-amber-500"></i>橙色区域为该 HGT 文件覆盖的经纬范围</p>
      </aside>
    </div>
  </div>
</template>

<script setup>
import { computed, onBeforeUnmount, onMounted, ref } from 'vue';
import { message } from 'ant-design-vue';
import ElevationRegionMap from './ElevationRegionMap.vue';
import HgtFilePreview from './HgtFilePreview.vue';
import { extractElevationPage, isSuccessfulResponse, unwrapResponseData } from './elevationAssetResponse.js';
import { getElevationAssetBounds, parseHgtBoundsFromFileName } from './elevationAssetBounds.js';
import {
  deleteElevationAssetById,
  findUserByTenant,
  getAllElevationAsset,
  getElevationAssetById,
  saveElevationAsset,
  updateElevationAsset
} from '../../utils/cesium.js';

const HGT_SAMPLE_COUNTS = new Set([1201, 3601]);

const assets = ref([]);
const totalItems = ref(0);
const loading = ref(false);
const currentPage = ref(1);
const pageSize = ref(12);
const assetName = ref('');
const createdById = ref('');
const filterUsers = ref([{ text: '全部', value: '' }]);
const containerWidth = ref(window.innerWidth);

const uploadModalOpen = ref(false);
const uploadInput = ref(null);
const uploadFile = ref(null);
const uploadSampleCount = ref(0);
const uploadBounds = ref(null);
const uploadDragging = ref(false);
const uploading = ref(false);

const selectedAssetKey = ref('');
const drawerOpen = ref(false);
const drawerAsset = ref(null);
const mapLoading = ref(false);
const mapRequestId = ref(0);

const detailModalOpen = ref(false);
const detailLoading = ref(false);
const detailAsset = ref(null);

const editModalOpen = ref(false);
const editLoading = ref(false);
const saving = ref(false);
const editSnapshot = ref(null);
const editNameError = ref('');
const editForm = ref(emptyEditForm());

const deleteModalOpen = ref(false);
const deleteAsset = ref(null);
const deleting = ref(false);

let listRequestId = 0;
let searchTimer = null;
let uploadResetTimer = null;

const gridCols = computed(() => {
  if (containerWidth.value < 640) return 'grid-cols-1';
  if (containerWidth.value < 768) return 'grid-cols-2';
  if (containerWidth.value < 1024) return 'grid-cols-3';
  if (containerWidth.value < 1280) return 'grid-cols-4';
  return 'grid-cols-5';
});

const totalPages = computed(() => Math.max(1, Math.ceil(totalItems.value / pageSize.value)));
const drawerBounds = computed(() => getElevationAssetBounds(drawerAsset.value));
const detailItems = computed(() => {
  const asset = detailAsset.value || {};
  return [
    { label: '资产名称', value: asset.assetName || '--' },
    { label: '文件名称', value: asset.fileName || '--' },
    { label: '文件大小', value: formatFileSize(asset.fileSize) },
    { label: '采样点', value: asset.sampleCount || '--' },
    { label: '分辨率类型', value: asset.resolutionType || '--' },
    { label: '坐标系', value: asset.coordinateSystem || '--' },
    { label: '状态', value: statusText(asset.status) },
    { label: '覆盖范围', value: formatBounds(getElevationAssetBounds(asset)) },
    { label: '描述', value: asset.description || '--' }
  ];
});

function emptyEditForm () {
  return {
    elevationSig: '',
    assetName: '',
    coordinateSystem: '',
    resolutionType: '',
    status: 'READY',
    description: ''
  };
}

const clonePlain = (value) => {
  if (value === null || value === undefined) return value;
  try {
    return structuredClone(value);
  } catch {
    return JSON.parse(JSON.stringify(value));
  }
};

const normalizeAsset = (item = {}, index = 0) => {
  const elevationSig = item.elevationSig || item.id || '';
  const identity = elevationSig || item.fileName || item.assetName || `asset-${currentPage.value}-${index}`;
  return {
    ...item,
    elevationSig,
    assetName: item.assetName || item.fileName || `高程资产_${currentPage.value}_${index + 1}`,
    bindTenants: Array.isArray(item.bindTenants) ? item.bindTenants : [],
    audit: item.audit || {},
    _rowKey: `${identity}-${index}`
  };
};

const showFeedback = (type, text) => {
  const notify = message[type] || message.info;
  notify(text);
};

const updateContainerWidth = () => {
  const mainContent = document.querySelector('.main-content');
  containerWidth.value = mainContent?.offsetWidth || window.innerWidth;
};

const loadAssets = async ({ quiet = false } = {}) => {
  const requestId = ++listRequestId;
  if (!quiet) loading.value = true;
  try {
    const response = await getAllElevationAsset({
      pageNum: currentPage.value,
      pageSize: pageSize.value,
      assetName: assetName.value.trim(),
      createdById: createdById.value
    });
    if (requestId !== listRequestId) return false;
    if (!isSuccessfulResponse(response)) {
      showFeedback('error', response?.message || '获取高程资产失败');
      return false;
    }
    const page = extractElevationPage(response);
    assets.value = page.content.map(normalizeAsset);
    totalItems.value = page.total;
    return true;
  } catch (error) {
    if (requestId === listRequestId) {
      console.error('获取高程资产失败:', error);
      showFeedback('error', '获取高程资产失败，请稍后重试');
    }
    return false;
  } finally {
    if (!quiet && requestId === listRequestId) loading.value = false;
  }
};

const loadFilterUsers = async () => {
  try {
    const response = await findUserByTenant();
    const users = unwrapResponseData(response);
    if (isSuccessfulResponse(response) && Array.isArray(users)) {
      filterUsers.value = [
        { text: '全部', value: '' },
        ...users.map(user => ({ text: user.name || '佚名', value: user.id }))
      ];
      const currentUserId = sessionStorage.getItem('userId') || '';
      if (currentUserId) createdById.value = currentUserId;
    }
  } catch (error) {
    console.error('获取创建人列表失败:', error);
  }
  await loadAssets();
};

const handleFilterChange = () => {
  currentPage.value = 1;
  loadAssets();
};

const handleSearchInput = () => {
  if (searchTimer) clearTimeout(searchTimer);
  searchTimer = setTimeout(() => {
    currentPage.value = 1;
    loadAssets();
  }, 300);
};

const handlePageSizeChange = () => {
  currentPage.value = 1;
  loadAssets();
};

const changePage = (page) => {
  if (page < 1 || page > totalPages.value || page === currentPage.value) return;
  currentPage.value = page;
  loadAssets();
};

const validateHgtFile = (file) => {
  if (!file?.name?.toLowerCase().endsWith('.hgt')) return { valid: false, message: '仅支持 .hgt 格式文件' };
  if (!Number.isFinite(file.size) || file.size <= 0 || file.size % 2 !== 0) {
    return { valid: false, message: 'HGT 文件大小无效，采样数据必须为 16 位整数' };
  }
  const sampleCount = Math.sqrt(file.size / 2);
  if (!Number.isInteger(sampleCount) || !HGT_SAMPLE_COUNTS.has(sampleCount)) {
    return { valid: false, message: '仅支持 1201 × 1201 或 3601 × 3601 采样点的标准 HGT 文件' };
  }
  return { valid: true, sampleCount };
};

const openUploadModal = () => {
  if (uploadResetTimer) clearTimeout(uploadResetTimer);
  resetUploadFile();
  uploadModalOpen.value = true;
};

const closeUploadModal = () => {
  if (uploading.value) return;
  uploadModalOpen.value = false;
  uploadDragging.value = false;
  resetUploadFile();
};

const chooseUploadFile = () => uploadInput.value?.click();

const setUploadFile = (file) => {
  const validation = validateHgtFile(file);
  if (!validation.valid) {
    showFeedback('warning', validation.message);
    resetUploadFile();
    return;
  }
  uploadFile.value = file;
  uploadSampleCount.value = validation.sampleCount;
  uploadBounds.value = parseHgtBoundsFromFileName(file.name);
};

const resetUploadFile = () => {
  uploadFile.value = null;
  uploadSampleCount.value = 0;
  uploadBounds.value = null;
  if (uploadInput.value) uploadInput.value.value = '';
};

const handleUploadChange = (event) => {
  const file = event?.target?.files?.[0];
  if (file) setUploadFile(file);
};

const handleUploadDrop = (event) => {
  uploadDragging.value = false;
  if (uploading.value) return;
  const files = Array.from(event?.dataTransfer?.files || []);
  if (files.length !== 1) {
    showFeedback('warning', '每次只能上传一个 HGT 文件');
    return;
  }
  setUploadFile(files[0]);
};

const submitUpload = async () => {
  const validation = validateHgtFile(uploadFile.value);
  if (!validation.valid) {
    showFeedback('warning', validation.message);
    return;
  }
  uploading.value = true;
  try {
    const formData = new FormData();
    formData.append('file', uploadFile.value);
    const response = await saveElevationAsset(formData);
    if (!isSuccessfulResponse(response)) {
      showFeedback('error', response?.message || 'HGT 文件上传失败');
      return;
    }
    currentPage.value = 1;
    assetName.value = '';
    const refreshed = await loadAssets({ quiet: true });
    uploadModalOpen.value = false;
    // 将 Cesium 预览卸载放到列表 patch 完成后的独立任务，避免两棵 DOM 子树在同一轮更新。
    uploadResetTimer = setTimeout(() => {
      uploadResetTimer = null;
      resetUploadFile();
    }, 0);
    showFeedback(refreshed ? 'success' : 'warning', refreshed ? 'HGT 文件上传成功，列表已刷新' : 'HGT 文件上传成功，但列表刷新失败，请点击刷新');
  } catch (error) {
    console.error('上传 HGT 文件失败:', error);
    showFeedback('error', 'HGT 文件上传失败，请稍后重试');
  } finally {
    uploading.value = false;
  }
};

const fetchAssetDetail = async (elevationSig) => {
  if (!elevationSig) throw new Error('高程资产 ID 无效');
  const response = await getElevationAssetById({ elevationSig });
  if (!isSuccessfulResponse(response)) throw new Error(response?.message || '获取高程资产详情失败');
  return unwrapResponseData(response) || {};
};

const selectAsset = async (asset) => {
  const requestId = ++mapRequestId.value;
  selectedAssetKey.value = asset._rowKey;
  drawerAsset.value = normalizeAsset(asset);
  drawerOpen.value = true;
  if (!asset.elevationSig) return;
  mapLoading.value = true;
  try {
    const detail = await fetchAssetDetail(asset.elevationSig);
    if (requestId === mapRequestId.value) drawerAsset.value = normalizeAsset({ ...asset, ...detail });
  } catch (error) {
    if (requestId === mapRequestId.value && !drawerBounds.value) showFeedback('error', error.message || '查询覆盖区域失败');
  } finally {
    if (requestId === mapRequestId.value) mapLoading.value = false;
  }
};

const closeDrawer = () => {
  mapRequestId.value++;
  mapLoading.value = false;
  drawerOpen.value = false;
};

const openDetail = async (asset) => {
  detailAsset.value = normalizeAsset(asset);
  detailModalOpen.value = true;
  detailLoading.value = true;
  try {
    detailAsset.value = normalizeAsset({ ...asset, ...await fetchAssetDetail(asset.elevationSig) });
  } catch (error) {
    showFeedback('error', error.message || '查询高程资产详情失败');
  } finally {
    detailLoading.value = false;
  }
};

const openEdit = async (asset) => {
  editNameError.value = '';
  editModalOpen.value = true;
  editLoading.value = true;
  try {
    const detail = await fetchAssetDetail(asset.elevationSig);
    editSnapshot.value = clonePlain(detail);
    editForm.value = {
      elevationSig: detail.elevationSig || asset.elevationSig,
      assetName: detail.assetName || asset.assetName || '',
      coordinateSystem: detail.coordinateSystem || '',
      resolutionType: detail.resolutionType || '',
      status: detail.status || 'READY',
      description: detail.description || ''
    };
  } catch (error) {
    editModalOpen.value = false;
    showFeedback('error', error.message || '查询高程资产详情失败');
  } finally {
    editLoading.value = false;
  }
};

const closeEditModal = () => {
  if (!saving.value) editModalOpen.value = false;
};

const submitEdit = async () => {
  const normalizedName = editForm.value.assetName.trim();
  editNameError.value = normalizedName ? '' : '请输入资产名称';
  if (!normalizedName) return;
  saving.value = true;
  try {
    const response = await updateElevationAsset({
      ...(clonePlain(editSnapshot.value) || {}),
      ...editForm.value,
      assetName: normalizedName,
      coordinateSystem: editForm.value.coordinateSystem.trim(),
      resolutionType: editForm.value.resolutionType.trim(),
      description: editForm.value.description.trim()
    });
    if (!isSuccessfulResponse(response)) {
      showFeedback('error', response?.message || '高程资产修改失败');
      return;
    }
    editModalOpen.value = false;
    await loadAssets({ quiet: true });
    showFeedback('success', '高程资产修改成功');
  } catch (error) {
    console.error('修改高程资产失败:', error);
    showFeedback('error', '高程资产修改失败，请稍后重试');
  } finally {
    saving.value = false;
  }
};

const openDelete = (asset) => {
  deleteAsset.value = asset;
  deleteModalOpen.value = true;
};

const closeDeleteModal = () => {
  if (!deleting.value) deleteModalOpen.value = false;
};

const confirmDelete = async () => {
  if (!deleteAsset.value?.elevationSig) return;
  deleting.value = true;
  try {
    const response = await deleteElevationAssetById({ elevationSig: deleteAsset.value.elevationSig });
    if (!isSuccessfulResponse(response)) {
      showFeedback('error', response?.message || '高程资产删除失败');
      return;
    }
    if (assets.value.length === 1 && currentPage.value > 1) currentPage.value--;
    deleteModalOpen.value = false;
    await loadAssets({ quiet: true });
    showFeedback('success', '高程资产删除成功');
  } catch (error) {
    console.error('删除高程资产失败:', error);
    showFeedback('error', '高程资产删除失败，请稍后重试');
  } finally {
    deleting.value = false;
  }
};

const statusText = (status) => {
  if (status === 'DISABLED') return '已禁用';
  if (status === 'READY') return '可用';
  if (status === 'PROCESSING') return '同步中';
  return status || '--';
};

const statusClass = (status) => {
  if (status === 'DISABLED') return 'daisy-badge-error daisy-badge-soft';
  if (status === 'READY') return 'daisy-badge-success daisy-badge-soft';
  if (status === 'PROCESSING') return 'daisy-badge-warning daisy-badge-soft';
  return 'daisy-badge-ghost';
};

const formatLocation = (asset) => {
  const latitude = Number(asset?.latitude);
  const longitude = Number(asset?.longitude);
  if (!Number.isFinite(latitude) || !Number.isFinite(longitude)) return '--';
  return `${longitude.toFixed(4)}, ${latitude.toFixed(4)}`;
};

const formatBounds = (bounds) => {
  if (!bounds) return '--';
  const values = [bounds.minLongitude, bounds.minLatitude, bounds.maxLongitude, bounds.maxLatitude].map(Number);
  if (values.some(value => !Number.isFinite(value))) return '--';
  return `[${values[0].toFixed(4)}, ${values[1].toFixed(4)}] - [${values[2].toFixed(4)}, ${values[3].toFixed(4)}]`;
};

const formatFileSize = (value) => {
  const bytes = Number(value);
  if (!Number.isFinite(bytes) || bytes < 0) return '--';
  if (bytes < 1024) return `${bytes} B`;
  if (bytes < 1024 ** 2) return `${(bytes / 1024).toFixed(2)} KB`;
  if (bytes < 1024 ** 3) return `${(bytes / 1024 ** 2).toFixed(2)} MB`;
  return `${(bytes / 1024 ** 3).toFixed(2)} GB`;
};

onMounted(() => {
  updateContainerWidth();
  window.addEventListener('resize', updateContainerWidth);
  loadFilterUsers();
});

onBeforeUnmount(() => {
  listRequestId++;
  mapRequestId.value++;
  if (searchTimer) clearTimeout(searchTimer);
  if (uploadResetTimer) clearTimeout(uploadResetTimer);
  window.removeEventListener('resize', updateContainerWidth);
});
</script>
