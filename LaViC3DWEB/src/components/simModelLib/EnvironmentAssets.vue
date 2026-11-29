<template>
  <div class="fade-in w-full">
    <!-- 操作栏 -->
    <div class="bg-white gaea-dark:bg-gray-800 rounded-lg shadow-sm mb-6 pl-0">
      <div class="flex flex-col xl:flex-row gap-4 items-start xl:items-end justify-between p-6">
        <!-- 搜索和筛选区域 -->
        <div class="flex flex-wrap items-center gap-3 flex-grow w-full xl:w-auto">
          <div class="w-full sm:w-40">
              <label for="creator-filter" class="block font-medium text-xs text-base-content/60 mb-1">创建人</label>
              <select id="creator-filter" v-model="createdBy" @change="handleFilterChange" class="daisy-select daisy-select-bordered w-full">
                  <option v-for="item in filterUserData" :key="item.value" :value="item.value">{{ item.text }}</option>
              </select>
          </div>
          <!-- 资产类型筛选 -->
          <div class="w-full sm:w-40">
              <label for="type-filter" class="block font-medium text-xs text-base-content/60 mb-1">资产类型</label>
              <select id="type-filter" v-model="typeFilter" @change="handleFilterChange" class="daisy-select daisy-select-bordered w-full">
                  <option value="">全部</option>
                  <option value="建筑地">建筑地</option>
                  <option value="植被">植被</option>
                  <option value="道具">道具</option>
              </select>
          </div>
		          <!-- 搜索框 -->
		          <div class="w-full sm:w-48">
		              <label class="block font-medium text-xs text-base-content/60 mb-1">搜索环境资产名称</label>
		              <input type="text" @input="onSearchInput" v-model="searchQuery" class="daisy-input daisy-input-bordered w-full" placeholder="搜索环境资产名称">
	          </div>
        </div>

        <!-- 操作按钮区域 -->
        <div class="flex flex-wrap items-center gap-2 w-full xl:w-auto xl:justify-end">
          <!-- <button class="daisy-btn daisy-btn-outline border-base-300 font-normal">
            <i class="fas fa-list-ul mr-1"></i> 批量操作
          </button> -->
	          <!-- <button class="daisy-btn daisy-btn-outline border-base-300 font-normal">
	            <i class="fas fa-file-export mr-1"></i> 导出
	          </button> -->
	          <button
	            @click="triggerUpload"
	            :disabled="uploading"
	            class="daisy-btn daisy-btn-outline border-base-300 font-normal"
	          >
	            <i class="fas fa-upload mr-1"></i> {{ uploading ? '上传中...' : '上传' }}
	          </button>
	          <button @click="handleAdd" class="daisy-btn daisy-btn-primary px-6">
	            <i class="fas fa-plus mr-1"></i> 新增
	          </button>
	          <button
	            @click="triggerGeoJsonUpload"
	            :disabled="geoJsonUploading"
	            class="daisy-btn bg-indigo-600 hover:bg-indigo-700 text-white border-none px-4"
	          >
	            <i class="fas fa-globe mr-1"></i> {{ geoJsonUploading ? 'GIS导入中...' : 'GIS导入' }}
	          </button>
	        </div>
        
      </div>
    </div>
    
    <!-- 资产列表 -->
    <div class="grid gap-6 mb-6" :class="gridCols">
      <!-- Loading 骨架屏 -->
      <template v-if="isLoading">
        <div class="col-span-full flex flex-col items-center justify-center py-12 mb-6">
          <span class="daisy-loading daisy-loading-spinner daisy-loading-xl daisy-text-primary mb-4"></span>
          <p class="text-lg font-medium text-gray-600 gaea-dark:text-gray-300">正在加载环境资产数据...</p>
        </div>
      </template>

      <!-- 资产卡片 -->
      <template v-else>
        <div v-for="model in modelList" :key="model.id" class="daisy-card daisy-card-compact daisy-bg-base-100 shadow-md hover:shadow-xl transition-shadow duration-300 w-full max-w-sm daisy-border">
          <!-- 预览图 -->
          <figure class="relative">
            <div class="w-full h-48 bg-base-200 flex items-center justify-center group overflow-hidden">
              <img v-if="model.thumbnailUrl" :src="model.thumbnailUrl" alt="资产图片" class="w-full h-full object-cover transition-transform duration-500 group-hover:scale-110">
              <div v-else class="text-primary/20">
                 <i v-if="model.type.includes('植被')" class="fas fa-tree text-7xl"></i>
                 <i v-else-if="model.type.includes('建筑')" class="far fa-building text-7xl"></i>
                 <i v-else class="fas fa-cube text-7xl"></i>
              </div>
            </div>
	          </figure>
          
          <!-- 信息 -->
          <div class="p-4 daisy-card-body">
            <div class="flex justify-between items-start">
              <div class="text-lg font-medium truncate w-full" :title="model.modelName">{{ model.modelName }}</div>
            </div>
            
            <div class="mt-2 space-y-1">
              <div class="flex items-center text-sm text-gray-500 gaea-dark:text-gray-400">
                <i class="fas fa-layer-group mr-2"></i> 
                类型：<span class="daisy-badge daisy-badge-primary daisy-badge-soft">{{ model.type }}</span>
              </div>
              
	              <div class="flex items-center text-sm text-gray-500 gaea-dark:text-gray-400">
	                <i class="fas fa-user mr-2"></i> 
	                <span>创建人：{{ model.createdBy || '系统' }}</span>
              </div>

              <div class="flex items-center text-sm text-gray-500 gaea-dark:text-gray-400">
                <i class="fas fa-clock mr-2"></i> 
                <span>创建时间：{{ model.createTime }}</span>
              </div>
            </div>
            
            <!-- 操作按钮 -->
            <div class="mt-3 flex flex-wrap gap-2 daisy-card-actions">
              <div class="daisy-tooltip" data-tip="修改">
                <button @click="handleEdit(model)" class="daisy-btn daisy-btn-sm daisy-btn daisy-btn-outline">
                  <i class="fas fa-edit"></i>
                </button>
              </div>
              <div class="daisy-tooltip" data-tip="复制">
                <button @click="handleCopy(model)" class="daisy-btn daisy-btn-sm daisy-btn daisy-btn-outline">
                  <i class="fas fa-copy"></i>
                </button>
              </div>
              <div class="daisy-tooltip" data-tip="下载">
                <button @click="handleDownload(model)" class="daisy-btn daisy-btn-sm daisy-btn daisy-btn-outline">
                  <i class="fas fa-download"></i>
                </button>
              </div>
              <div class="daisy-tooltip" data-tip="删除">
                <button @click="handleDelete(model)" class="daisy-btn daisy-btn-sm daisy-btn-error daisy-btn-outline">
                  <i class="fas fa-trash"></i>
                </button>
              </div>
            </div>
          </div>
        </div>
      </template>
      
      <!-- 无数据提示 -->
      <div v-if="!isLoading && modelList.length === 0" class="col-span-full py-20 flex flex-col items-center justify-center bg-base-200/20 rounded-xl border border-dashed border-base-300">
        <a-empty description="暂无环境资产数据" />
        <p class="text-xs text-base-content/50 mt-2">您可以尝试调整搜索条件或上传新资产</p>
      </div>
    </div>
    
	    <!-- 分页控件 -->
	    <DataPagination 
	        v-model:current="currentPage" 
	        v-model:pageSize="itemsPerPage" 
	        :total="totalItems" 
	        :pageSizeOptions="[8, 12, 24, 48]" 
	        @change="changePage"
	      />
      <input
        ref="uploadInputRef"
        type="file"
        class="hidden"
        accept=".zip,application/zip,application/x-zip-compressed"
        @change="handleUploadChange"
      >
      <input
        ref="geoJsonUploadInputRef"
        type="file"
        class="hidden"
        accept=".geojson,application/geo+json,application/json"
        @change="handleGeoJsonUploadChange"
      >
		  </div>
</template>

<script setup>
import { ref, computed, onMounted, createVNode } from 'vue';
import { useRouter } from 'vue-router';
import DataPagination from '../Common/DataPagination.vue';
import { getAllBuild, findUserByTenant, deleteBuildById, exportBuild, importBuild, importGeoJsonBuild } from '../../utils/cesium.js';
import { message, Modal } from 'ant-design-vue';
import { ExclamationCircleOutlined } from '@ant-design/icons-vue';

const router = useRouter();

// 容器宽度响应式计算
const containerWidth = ref(window.innerWidth);

// 监听窗口大小变化
const updateContainerWidth = () => {
  const mainContent = document.querySelector('.main-content');
  if (mainContent) {
    containerWidth.value = mainContent.offsetWidth;
  } else {
    containerWidth.value = window.innerWidth - 300; // 默认减去侧边栏宽度
  }
};

// 动态计算网格列数
const gridCols = computed(() => {
  const width = containerWidth.value;
  if (width < 640) return 'grid-cols-1';
  else if (width < 768) return 'grid-cols-2';
  else if (width < 1024) return 'grid-cols-3';
  else if (width < 1280) return 'grid-cols-4';
  else if (width < 1536) return 'grid-cols-5';
  else return 'grid-cols-5';
});

// 数据状态
const modelList = ref([]);
const totalItems = ref(0);
const isLoading = ref(false);
const currentPage = ref(1);
const itemsPerPage = ref(12);

// 筛选状态
const createdBy = ref('');
const typeFilter = ref('');
const searchQuery = ref('');
const filterUserData = ref([]);
let searchTimer = null;
const uploadInputRef = ref(null);
const uploading = ref(false);
const geoJsonUploadInputRef = ref(null);
const geoJsonUploading = ref(false);

// 获取筛选用户数据
const getFiltersUser = () => {
  findUserByTenant().then(res => {
    if(res.code === 200) {
        filterUserData.value = res.data.map(item => ({
            text: item.name || '佚名',
            value: item.id
        }));
        filterUserData.value.unshift({ text: '全部', value: '' });
        
        // 默认选中当前用户
        const sessionUserId = sessionStorage.getItem('userId');
        if (!createdBy.value && sessionUserId) {
          createdBy.value = sessionUserId;
        }
        
        getModelList();
    }
  });
};

// 获取模型列表
const getModelList = async () => {
    isLoading.value = true;
    try {
        const queryParams = {
            pageNum: currentPage.value,
            pageSize: itemsPerPage.value,
            modelName: searchQuery.value,
            createdById: createdBy.value
        };
        if (typeFilter.value) {
            queryParams.type = typeFilter.value;
        }

        // 使用 getAllBuild 接口获取环境资产数据
        const res = await getAllBuild(queryParams);

        if (res.code === 200) {
            totalItems.value = res.data.totalElements || 0;
            let content = res.data.content || [];
            
            // 数据映射：兼容旧结构与 getAllBuild 新结构
            modelList.value = content.map((item, index) => {
                const firstFeature = Array.isArray(item.features) ? item.features[0] : null;
                const featureProps = firstFeature?.properties || {};
                const props = item.properties || featureProps || {};
                const audit = item.audit || {};
                const assetId = item.buildAgentKey || props.id || featureProps.id || '';
                const source = props.source || props.sources?.[0]?.dataset || '未知';
                
                // 确定类型（如果没有，则根据 source 猜测或设为默认）
                let type = props.type || '建筑';
                if (source === 'osm') {
                    type = '建筑 (OSM)';
                }

                const fallbackName = assetId
                    ? `资产_${assetId.slice(-6)}`
                    : `资产_${currentPage.value}_${index + 1}`;

                return {
                    id: assetId || `${currentPage.value}_${index + 1}`,
                    modelName: item.name || props.name || fallbackName,
                    thumbnailUrl: item.thumbnailUrl || item.thumbnail || null,
                    createTime: audit.createdOn || '--',
                    createdBy: audit.createdBy || '',
                    updatedBy: audit.updatedBy || '',
                    updatedOn: audit.updatedOn || '',
                    type: type,
                    // 业务属性
                    height: Number.isFinite(Number(props.height)) ? `${Number(props.height).toFixed(2)}m` : '未知',
                    region: props.region || '未知',
                    source: source,
                    audit: audit,
                    properties: props
                };
            });
            
            // 客户端筛选 (如果后端不支持某些字段筛选)
            if (typeFilter.value) {
                modelList.value = modelList.value.filter(m => m.type.includes(typeFilter.value));
            }
            
        } else {
            message.error(res.message || '获取数据失败');
        }
    } catch (error) {
        console.error(error);
        message.error('网络错误');
    } finally {
        isLoading.value = false;
    }
};

const handleFilterChange = () => {
  currentPage.value = 1;
  getModelList();
};

const onSearchInput = () => {
  if (searchTimer) clearTimeout(searchTimer);
  searchTimer = setTimeout(() => {
    currentPage.value = 1;
    getModelList();
  }, 300);
};

const changePage = ({ page, pageSize }) => {
  currentPage.value = page;
  itemsPerPage.value = pageSize;
  getModelList();
};

const triggerUpload = () => {
  uploadInputRef.value?.click();
};

const handleUploadChange = async (event) => {
  const file = event?.target?.files?.[0];
  if (!file) return;

  if (!file.name?.toLowerCase().endsWith('.zip')) {
    message.warning('请选择zip文件');
    event.target.value = '';
    return;
  }

  try {
    uploading.value = true;
    const formData = new FormData();
    formData.append('file', file);
    const res = await importBuild(formData);

    if (res?.code === 200) {
      message.success('上传成功');
      currentPage.value = 1;
      getModelList();
    } else {
      message.error(res?.message || '上传失败');
    }
  } catch (error) {
    console.error('上传资产出错:', error);
    message.error('上传失败，请稍后重试');
  } finally {
    uploading.value = false;
    event.target.value = '';
  }
};

const triggerGeoJsonUpload = () => {
  geoJsonUploadInputRef.value?.click();
};

const handleGeoJsonUploadChange = async (event) => {
  const file = event?.target?.files?.[0];
  if (!file) return;

  if (!file.name?.toLowerCase().endsWith('.geojson')) {
    message.warning('请选择geojson文件');
    event.target.value = '';
    return;
  }

  try {
    geoJsonUploading.value = true;
    const formData = new FormData();
    formData.append('file', file);
    const res = await importGeoJsonBuild(formData);

    if (res?.code === 200) {
      message.success('GIS导入成功');
      currentPage.value = 1;
      getModelList();
    } else {
      message.error(res?.message || 'GIS导入失败');
    }
  } catch (error) {
    console.error('GIS导入出错:', error);
    message.error('GIS导入失败，请稍后重试');
  } finally {
    geoJsonUploading.value = false;
    event.target.value = '';
  }
};

const handleDownload = async (model) => {
  if (!model?.id) {
    message.error('资产ID无效，无法导出');
    return;
  }

  try {
    const buildId = Number(model.id);
    const payloadId = Number.isNaN(buildId) ? model.id : buildId;
    const queryString = [payloadId].map(key => `buildIds=${encodeURIComponent(key)}`).join('&');
    const res = await exportBuild(queryString);

    if (res instanceof Blob) {
      // 有些后端失败时会返回 json blob，先尝试解析错误消息
      if (res.type?.includes('application/json')) {
        const text = await res.text();
        const json = JSON.parse(text);
        message.error(json?.message || '导出失败');
        return;
      }

      const blobUrl = window.URL.createObjectURL(res);
      const a = document.createElement('a');
      a.href = blobUrl;
      a.download = `${model.modelName || 'environment_asset'}.zip`;
      a.click();
      window.URL.revokeObjectURL(blobUrl);
      message.success('导出成功');
      return;
    }

    message.error('导出失败');
  } catch (error) {
    console.error('导出资产出错:', error);
    message.error('导出失败，请稍后重试');
  }
};

// 删除资产
const handleDelete = (model) => {
  Modal.confirm({
    title: '确认删除',
    icon: createVNode(ExclamationCircleOutlined),
    content: `确定要删除环境资产 "${model.modelName}" 吗？此操作不可撤销。`,
    okText: '确定',
    okType: 'danger',
    cancelText: '取消',
    async onOk () {
      try {
        if (!model?.id) {
          message.error('资产ID无效，无法删除');
          return;
        }
        const res = await deleteBuildById({ id: model.id });
        if (res.code === 200) {
          message.success('删除成功');
          getModelList();
        } else {
          message.error(res.message || '删除失败');
        }
      } catch (error) {
        console.error('删除资产出错:', error);
        message.error('删除失败，请稍后重试');
      }
    },
  });
};

// 新增资产
const handleAdd = () => {
    router.push({
        path: '/environmentAssetDetail'
    });
};

// 编辑资产
const handleEdit = (model) => {
    router.push({
        path: '/environmentAssetDetail',
        query: {
            id: model.id
        }
    });
};

// 复制资产
const handleCopy = (model) => {
    router.push({
        path: '/environmentAssetDetail',
        query: {
            copyId: model.id
        }
    });
};

onMounted(() => {
    getFiltersUser();
    updateContainerWidth();
    window.addEventListener('resize', updateContainerWidth);
});
</script>

<style scoped>
/* 针对不同屏幕尺寸的网格控制 */
</style>
