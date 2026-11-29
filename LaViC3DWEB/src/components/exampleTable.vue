<template>
  <router-view v-if="route.query.page == '2'"></router-view>
  <div v-else style="height: 100vh;overflow-y: auto;" class="flex w-full bg-base-100 px-8" data-theme="gaea">
    <!-- 主要内容区域 -->
    <main class="main-content w-full">
      <!-- 标题 -->
      <!-- <div class="mt-4 mb-6 flex items-center">
        <h1 class="text-2xl font-bold daisy-text-base-content">我的实例</h1>
      </div> -->

      <!-- 筛选区域 -->
      <div class="mb-6 daisy-bg-base-100 p-6 rounded-lg shadow-sm daisy-border mt-6">
        <div class="flex flex-row items-end justify-between">
          <div class="flex flex-wrap gap-4 items-end">
            <div class="w-48">
              <label for="creator-filter" class="block font-medium daisy-text-base-content">创建人</label>
              <div class="pt-2">
                <select id="creator-filter" v-model="userNameFileter.val" @change="handleChangeSortTable" class="daisy-select">
                  <option value="">全部</option>
                  <option v-for="item in filterUserData" :key="item.value" :value="item.value">{{ item.text }}</option>
                </select>
              </div>
            </div>
            <div class="w-48">
              <label for="type-filter" class="block font-medium daisy-text-base-content">实例类型</label>
              <div class="pt-2">
                <select id="type-filter" v-model="searchType" @change="getInstanceTable" class="daisy-select">
                  <option value="">全部类型</option>
                  <option value="Instagent">装备智能体</option>
                  <option value="scene">场景智能体</option>
                </select>
              </div>
            </div>
            <div class="w-48">
              <label for="search" class="block font-medium daisy-text-base-content">搜索</label>
              <div class="relative pt-2">
                <input 
                  id="search"
                  type="text" 
                  placeholder="搜索实例..." 
                  v-model="searchValue" 
                  @input="getInstanceTable" 
                  class="daisy-input w-full" 
                />
              </div>
            </div>
            <!-- <div class="self-end mb-[2px]">
              <button class="daisy-btn daisy-btn-outline" @click="resetFilters">
                <i class="fas fa-sync-alt"></i> 重置
              </button>
            </div> -->
          </div>
          
          <div class="flex gap-2">
            <!-- <div class="daisy-btn-group">
              <button 
                class="daisy-btn daisy-btn-outline mr-2" 
                :class="{'daisy-btn-active': viewMode === 'card'}" 
                @click="viewMode = 'card'"
              >
                <i class="fas fa-th-large"></i>
              </button>
              <button 
                class="daisy-btn daisy-btn-outline" 
                :class="{'daisy-btn-active': viewMode === 'list'}" 
                @click="viewMode = 'list'"
              >
                <i class="fas fa-list"></i>
              </button>
            </div> -->
            
            <!-- 批量操作按钮 -->
            <button 
              class="daisy-btn daisy-btn-outline"
              :class="{'daisy-btn-active': batchMode}"
              @click="toggleBatchMode"
            >
              <i :class="batchMode ? 'fas fa-times' : 'fas fa-check-square'"></i>
              {{ batchMode ? '取消批量操作' : '批量操作' }}
            </button>
            
            <!-- 批量删除按钮 - 只在批量模式且有选中项时显示 -->
            <button 
              v-if="batchMode && selectedItems.length > 0" 
              class="daisy-btn daisy-btn-error"
              @click="confirmBatchDelete"
            >
              <i class="fas fa-trash-alt"></i> 批量删除 ({{ selectedItems.length }})
            </button>
            
            <button @click="openHandle" class="daisy-btn daisy-btn-primary">
              <i class="fas fa-plus"></i> 新建实例
            </button>
          </div>
        </div>
      </div>

      <!-- 实例卡片/列表展示区域 -->
      <div v-if="isLoading">
        <!-- Loading 指示器 -->
        <div class="flex flex-col items-center justify-center py-12 mb-6">
          <span class="daisy-loading daisy-loading-spinner daisy-loading-xl daisy-text-primary mb-4"></span>
          <p class="text-lg font-medium text-gray-600 gaea-dark:text-gray-300">正在加载实例数据...</p>
        </div>
        
        <!-- 卡片视图骨架屏 -->
        <div v-if="viewMode === 'card'" class="grid gap-6 mb-6" :class="gridCols">
          <div v-for="n in pageSize" :key="`loading-card-${n}`" class="daisy-card daisy-card-compact daisy-bg-base-100 shadow-md w-full max-w-sm daisy-border opacity-60">
            <!-- 图片骨架 -->
            <figure class="relative">
              <div class="skeleton w-full h-48"></div>
              <div class="absolute top-2 right-2">
                <div class="skeleton w-16 h-6 rounded-full"></div>
              </div>
            </figure>
            
            <!-- 内容骨架 -->
            <div class="daisy-card-body p-4 pt-2">
              <div class="flex justify-between items-center mb-2">
                <div class="skeleton h-6 w-3/4"></div>
                <div class="skeleton w-4 h-4 rounded"></div>
              </div>
              
              <div class="space-y-2 mt-2">
                <div class="skeleton h-4 w-full"></div>
                <div class="skeleton h-4 w-5/6"></div>
                <div class="skeleton h-4 w-4/5"></div>
              </div>
              
              <!-- 按钮骨架 -->
              <div class="mt-4 flex flex-wrap gap-1">
                <div class="skeleton w-8 h-8 rounded"></div>
                <div class="skeleton w-8 h-8 rounded"></div>
                <div class="skeleton w-8 h-8 rounded"></div>
              </div>
            </div>
          </div>
        </div>
        
        <!-- 列表视图骨架屏 -->
        <div v-else class="mb-6">
          <div class="overflow-x-auto">
            <table class="daisy-table w-full">
              <thead>
                <tr>
                  <th style="width: 50px">
                    <div class="skeleton w-4 h-4 rounded"></div>
                  </th>
                  <th style="width: 50px"></th>
                  <th><div class="skeleton h-4 w-16"></div></th>
                  <th><div class="skeleton h-4 w-16"></div></th>
                  <th><div class="skeleton h-4 w-16"></div></th>
                  <th><div class="skeleton h-4 w-16"></div></th>
                  <th><div class="skeleton h-4 w-20"></div></th>
                  <th><div class="skeleton h-4 w-16"></div></th>
                </tr>
              </thead>
              <tbody>
                <tr v-for="n in pageSize" :key="`loading-row-${n}`">
                  <td><div class="skeleton w-4 h-4 rounded"></div></td>
                  <td><div class="skeleton w-10 h-10 rounded-lg"></div></td>
                  <td><div class="skeleton h-4 w-32"></div></td>
                  <td><div class="skeleton h-4 w-40"></div></td>
                  <td><div class="skeleton h-6 w-20 rounded-full"></div></td>
                  <td><div class="skeleton h-4 w-16"></div></td>
                  <td><div class="skeleton h-4 w-24"></div></td>
                  <td>
                    <div class="flex gap-1">
                      <div class="skeleton w-8 h-8 rounded"></div>
                      <div class="skeleton w-8 h-8 rounded"></div>
                      <div class="skeleton w-8 h-8 rounded"></div>
                    </div>
                  </td>
                </tr>
              </tbody>
            </table>
          </div>
        </div>
      </div>
      
      <div v-else-if="!isLoading && tableData.length == 0" class="flex justify-center items-center py-12">
        <div class="text-center">
          <i class="fas fa-database text-4xl mb-4 opacity-30"></i>
          <p class="text-lg opacity-50">暂无数据</p>
        </div>
      </div>
      
      <!-- 卡片视图 -->
      <div v-else-if="!isLoading && viewMode === 'card'" class="grid gap-6 mb-6" :class="gridCols">
        <div 
          v-for="record in tableData" 
          :key="record.agentId" 
          class="daisy-card daisy-card-compact daisy-bg-base-100 shadow-md hover:shadow-xl transition-shadow duration-300 w-full max-w-sm daisy-border"
        >
          <!-- 实例预览图 -->
          <figure class="relative">
            <img 
              :src="record.thumbnailUrl || '/img/mineModelImg/city.png'" 
              :alt="record.agentName" 
              class="w-full h-48 object-cover"
            />
            <div class="absolute top-2 right-2">
              <span class="daisy-badge daisy-badge-soft" 
                :class="record.agentType == 'Instagent' ? 'daisy-badge-primary' : 'daisy-badge-success'">
                {{ record.agentType == 'Instagent' ? '装备智能体' : '场景智能体' }}
              </span>
            </div>
          </figure>
          
          <!-- 实例信息 -->
          <div class="daisy-card-body p-4 pt-2">
            <div class="flex justify-between items-center">
              <!-- 设置实例名称超出显示... -->
              <div class="text-lg font-medium" style="max-width: 95%; overflow: hidden; text-overflow: ellipsis; white-space: nowrap;" :title="record.agentName + '（'+ record.instanceName +'）'">
                {{ record.agentName + '（'+ record.instanceName +'）' }}
              </div>
              <!-- 多选框 - 只在批量模式下显示 -->
              <input 
                v-if="batchMode"
                type="checkbox" 
                :checked="selectedItems.includes(record.agentId)" 
                @change="handleCheckboxChange(record, $event)" 
                class="daisy-checkbox daisy-checkbox-sm daisy-checkbox-primary" 
              />
            </div>
            
            <div class="space-y-2 text-gray-500 mt-2">
              <p class="text-sm line-clamp-2 daisy-text-neutral-content">{{ record.agentDesc }}</p>
              <div class="flex items-center text-sm daisy-text-neutral-content">
                <i class="fas fa-user mr-2"></i> 
                <span>创建人：{{ record.audit ? record.audit.createdBy : '--' }}</span>
              </div>
              <div class="flex items-center text-sm daisy-text-neutral-content">
                <i class="fas fa-clock mr-2"></i> 
                <span>更新时间：{{ record.audit ? new Date(record.audit.updatedOn).toLocaleString() : '--' }}</span>
              </div>
            </div>
            
            <!-- 操作按钮 -->
            <div class="daisy-card-actions mt-4 flex flex-wrap gap-1">
              <div class="daisy-tooltip" data-tip="编辑">
                <button 
                  @click="upData(record)" 
                  class="daisy-btn daisy-btn-sm daisy-btn-primary daisy-btn-outline"
                  :disabled="record.audit ? record.audit.createdById != sessionUserId : false"
                >
                  <i class="fas fa-edit"></i>
                </button>
              </div>
              <div class="daisy-tooltip" data-tip="详情">
                <button @click="viewDetails(record)" class="daisy-btn daisy-btn-sm daisy-btn-outline">
                  <i class="fas fa-eye"></i>
                </button>
              </div>
              <div class="daisy-tooltip" data-tip="删除">
                <button 
                  @click="confirmDelete(record)" 
                  class="daisy-btn daisy-btn-sm daisy-btn-error daisy-btn-outline"
                  :disabled="record.audit ? record.audit.createdById != sessionUserId : false"
                >
                  <i class="fas fa-trash"></i>
                </button>
              </div>
            </div>
          </div>
        </div>
      </div>
      
      <!-- 列表视图 -->
      <div v-else-if="!isLoading" class="mb-6">
        <div class="overflow-x-auto">
          <table class="daisy-table w-full">
            <thead>
              <tr>
                <th style="width: 50px">
                  <!-- 全选框 - 只在批量模式下显示 -->
                  <input 
                    v-if="batchMode"
                    type="checkbox" 
                    :checked="isAllSelected" 
                    :indeterminate="isIndeterminate"
                    @change="handleSelectAll"
                    class="daisy-checkbox daisy-checkbox-primary" 
                  />
                </th>
                <th style="width: 50px"></th>
                <th>名称</th>
                <th>描述</th>
                <th>类型</th>
                <th>创建人</th>
                <th>更新时间</th>
                <th>操作</th>
              </tr>
            </thead>
            <tbody>
              <tr 
                v-for="item in tableData" 
                :key="item.agentId"
              >
                <td>
                  <!-- 列表视图的多选框 - 只在批量模式下显示 -->
                  <input 
                    v-if="batchMode"
                    type="checkbox" 
                    :checked="selectedItems.includes(item.agentId)" 
                    @change="handleCheckboxChange(item, $event)"
                    class="daisy-checkbox daisy-checkbox-primary" 
                  />
                </td>
                <td>
                  <div class="w-10 h-10 rounded-lg overflow-hidden bg-base-300">
                    <img v-if="item.thumbnailUrl" :src="item.thumbnailUrl" alt="缩略图" class="w-full h-full object-cover" />
                    <i v-else class="fas fa-file-alt flex items-center justify-center h-full text-lg"></i>
                  </div>
                </td>
                <td class="font-medium max-w-xs truncate">{{ item.agentName + '（'+ item.instanceName +'）' }}</td>
                <td class="max-w-xs truncate">{{ item.agentDesc }}</td>
                <td>
                  <div class="daisy-badge" :class="item.agentType == 'Instagent' ? 'daisy-badge-primary' : 'daisy-badge-success'">
                    {{ item.agentType == 'Instagent' ? '装备智能体' : '场景智能体' }}
                  </div>
                </td>
                <td>{{ item.audit ? item.audit.createdBy : '--' }}</td>
                <td>{{ item.audit ? new Date(item.audit.updatedOn).toLocaleString() : '--' }}</td>
                <td>
                  <div class="flex gap-1">
                    <div class="daisy-tooltip" data-tip="编辑">
                      <button 
                        class="daisy-btn daisy-btn-sm daisy-btn-primary" 
                        @click="upData(item)"
                        :disabled="item.audit ? item.audit.createdById != sessionUserId : false"
                      >
                      <i class="fas fa-edit"></i>
                      </button>
                    </div>
                    <div class="daisy-tooltip" data-tip="详情">
                      <button class="daisy-btn daisy-btn-sm daisy-btn" @click="viewDetails(item)">
                        <i class="fas fa-eye"></i>
                      </button>
                    </div>
                    <div class="daisy-tooltip" data-tip="删除">
                      <button class="daisy-btn daisy-btn-sm daisy-btn-error" @click="confirmDelete(item)"
                        :disabled="item.audit ? item.audit.createdById != sessionUserId : false" >
                      <i class="fas fa-trash"></i>
                      </button>
                    </div>
                  </div>
                </td>
              </tr>
            </tbody>
          </table>
        </div>
      </div>
      
      <!-- 分页组件 -->
      <div class="mb-6">
        <DataPagination 
          v-model:current="pageNum" 
          v-model:pageSize="pageSize" 
          :total="total" 
          :pageSizeOptions="[10, 20, 30, 50]" 
          @change="changeTable"
        />
      </div>
    </main>

    <!-- 添加实例模态框 -->
    <dialog id="add_instance_modal" class="daisy-modal">
      <div class="daisy-modal-box w-11/12 max-w-md">
        <h3 class="font-bold text-lg">新建实例</h3>
        <div class="py-4">
          <div class="daisy-form-control mb-4">
            <label class="daisy-label">
              <span class="daisy-label-text">创建人筛选</span>
            </label>
            <div class="flex gap-2">
              <label class="daisy-label cursor-pointer justify-start">
                <input type="radio" name="radio-filter" class="daisy-radio daisy-radio-primary mr-2" v-model="createFilterValue" value="1" @change="changeFilter" />
                <span class="daisy-label-text">筛选自己</span>
              </label>
              <label class="daisy-label cursor-pointer justify-start">
                <input type="radio" name="radio-filter" class="daisy-radio daisy-radio-primary mr-2" v-model="createFilterValue" value="2" @change="changeFilter" />
                <span class="daisy-label-text">筛选所有</span>
              </label>
            </div>
          </div>
          <div class="daisy-form-control mb-4">
            <label class="daisy-label">
              <span class="daisy-label-text">选择实体<span class="text-error">*</span></span>
            </label>
            <a-select class="daisy-select-bordered w-full" size="large" required
              v-model:value="agentIdData" show-search :filter-option="filterOption"
              @focus="getAgentKey"
              :getPopupContainer="getSelectPopupContainer"
              :class="{'daisy-select-error': agentIdError}">
              <a-select-option value="">请选择实体</a-select-option>
              <a-select-option v-for="item in agentKeyList" :key="item.agentKey" :value="item.agentKey">
                  {{ item.agentName }}
              </a-select-option>
          </a-select>
            <label v-if="agentIdError" class="daisy-label">
              <span class="daisy-label-text-alt text-error">请选择实体</span>
            </label>
          </div>
        </div>
        <div class="daisy-modal-action">
          <form method="dialog">
            <button class="daisy-btn mr-2">取消</button>
            <button type="button" class="daisy-btn daisy-btn-primary" @click="insertInstg(agentIdData)" :disabled="openInsLoading">
              <span v-if="openInsLoading">处理中...</span>
              <span v-else>确认</span>
            </button>
          </form>
        </div>
      </div>
      <form method="dialog" class="daisy-modal-backdrop">
        <button>关闭</button>
      </form>
    </dialog>

    <!-- 删除确认模态框 -->
    <dialog id="delete_modal" class="daisy-modal">
      <div class="daisy-modal-box">
        <h3 class="font-bold text-lg">确认删除</h3>
        <p class="py-4">您确定要删除该实例吗？此操作不可撤销！</p>
        <div class="daisy-modal-action">
          <form method="dialog">
            <button class="daisy-btn mr-2">取消</button>
            <button class="daisy-btn daisy-btn-error" @click="deleteThisIns(currentRecord)">确认删除</button>
          </form>
        </div>
      </div>
    </dialog>

    <!-- 批量删除确认模态框 -->
    <dialog id="batch_delete_modal" class="daisy-modal">
      <div class="daisy-modal-box">
        <h3 class="font-bold text-lg">批量删除确认</h3>
        <p class="py-4">您确定要删除选中的 {{ selectedItems.length }} 个实例吗？此操作不可撤销！</p>
        <div class="daisy-modal-action">
          <form method="dialog">
            <button class="daisy-btn mr-2">取消</button>
            <button class="daisy-btn daisy-btn-error" @click="batchDeleteInstances">确认删除</button>
          </form>
        </div>
      </div>
    </dialog>

    <!-- 添加详情模态框 -->
    <div class="daisy-modal" :class="{'daisy-modal-open': showDetailsModal}">
      <div class="daisy-modal-box max-w-4xl daisy-bg-base-100">
        <exampleTable_showDetails v-if="showDetailsModal" :exampleData="exampleData" @goBack="closeDetailsModal"></exampleTable_showDetails>
        <div class="daisy-modal-action">
          <button class="daisy-btn" @click="closeDetailsModal">关闭</button>
        </div>
      </div>
      <div class="daisy-modal-backdrop" @click="closeDetailsModal"></div>
    </div>
  </div>
</template>

<script setup>
import { ref, onMounted, computed } from "vue"
import { saveInst,getAllInstance,getAllAgent, findUserByTenant,deleteInstanceById,selectAllModel,getCampByUser} from '../utils/cesium.js'
import { message } from "ant-design-vue";
import { useStore } from 'vuex';
import exampleTable_showDetails from "./exampleDetail/exampleTable_showDetails.vue";
import DataPagination from './Common/DataPagination.vue';
import { useRouter,useRoute } from 'vue-router';

const router = useRouter();
const route = useRoute();
const store = useStore();
let searchValue = ref('');
let load = ref(true)
let tableData = ref([])
let pageNum = ref(1)
let pageSize = ref(10)
let total = ref(0)
let agentIdData = ref('')
let exampleData = ref(null)
let sessionUserName = sessionStorage.getItem('userName')
let sessionUserId = sessionStorage.getItem('userId')
let filterUserData = ref([]);
let searchType = ref('')
let createFilterValue = ref('1')
let scenarioInstance = ref([])
let viewMode = ref('card')
let selectedItems = ref([])
let selectedItemsData = ref([]) // 存储选中实例的完整数据
// 添加批量操作模式控制
let batchMode = ref(false)
// Loading状态
const isLoading = ref(false);

// 添加模态框控制变量
let showDetailsModal = ref(false)

// 容器宽度响应式计算
const containerWidth = ref(window.innerWidth);

// 监听窗口大小变化和聊天助手宽度变化
const updateContainerWidth = () => {
  // 获取主内容区域的实际宽度
  const mainContent = document.querySelector('.main-content');
  if (mainContent) {
    containerWidth.value = mainContent.offsetWidth;
  } else {
    // 备用计算方法
    const chatAssistantElement = document.querySelector('.Layout_scenarioCaseDetails');
    const sidebarElement = document.querySelector('.layout-container-leftSilde');
    
    const chatAssistantWidth = chatAssistantElement?.offsetWidth || 0;
    const sidebarWidth = sidebarElement?.offsetWidth || 0;
    
    // 减去一些padding和margin的估算值
    containerWidth.value = window.innerWidth - chatAssistantWidth - sidebarWidth - 64; // 64px for padding
  }
};

// 动态计算网格列数
const gridCols = computed(() => {
  const width = containerWidth.value;
  
  // 根据实际可用宽度计算列数
  if (width < 640) {
    return 'grid-cols-1'; // 手机
  } else if (width < 768) {
    return 'grid-cols-2'; // 小平板
  } else if (width < 1024) {
    return 'grid-cols-2'; // 平板
  } else if (width < 1280) {
    return 'grid-cols-3'; // 小桌面
  } else if (width < 1536) {
    return 'grid-cols-4'; // 中等桌面
  } else if (width < 1920) {
    return 'grid-cols-5'; // 大桌面
  } else {
    return 'grid-cols-5'; // 超大桌面
  }
});

// 添加实体选择错误状态变量
let agentIdError = ref(false)

onMounted(() => {
  // 添加一个更长的延迟，确保DOM元素完全渲染
  setTimeout(() => {
    getCampList();
    getModelUrlList();
    getFiltersUser();
    getInstanceTable();
    
    // 初始化容器宽度
    updateContainerWidth();
    
    // 监听窗口大小变化
    window.addEventListener('resize', updateContainerWidth);
    
    // 监听DOM变化（聊天助手显示/隐藏）
    const observer = new MutationObserver((mutations) => {
      // 只在特定变化时更新，避免频繁计算
      let shouldUpdate = false;
      mutations.forEach(mutation => {
        if (mutation.target.classList.contains('Layout_scenarioCaseDetails') ||
            mutation.target.classList.contains('layout-container-leftSilde') ||
            (mutation.type === 'attributes' && mutation.attributeName === 'style')) {
          shouldUpdate = true;
        }
      });
      if (shouldUpdate) {
        setTimeout(updateContainerWidth, 100); // 延迟执行，避免过于频繁
      }
    });
    
    // 监听特定元素
    const layoutContainer = document.querySelector('.layout-container');
    if (layoutContainer) {
      observer.observe(layoutContainer, {
        childList: true,
        subtree: true,
        attributes: true,
        attributeFilter: ['style', 'class']
      });
    }
    
    // 保存observer引用以便清理
    window._layoutObserver = observer;
  }, 300);
})

// 过滤选项
const filterOption = (input, option) => {
    if (!input) return true;
    
    // 根据 option.value (agentKey) 在 agentKeyList 中找到对应的实体
    const agent = agentKeyList.value.find(item => item.agentKey === option.value);
    
    if (!agent) return false;
    
    // 在实体名称中搜索输入内容
    return agent.agentName.toLowerCase().indexOf(input.toLowerCase()) >= 0;
};

// 获取下拉框的弹出容器
const getSelectPopupContainer = (triggerNode) => {
    // 优先使用弹窗容器
    const modalBox = document.querySelector('#add_instance_modal .daisy-modal-box');
    if (modalBox) {
        return modalBox;
    }
    
    // 如果弹窗容器不存在，使用父容器
    if (triggerNode && triggerNode.parentNode) {
        return triggerNode.parentNode;
    }
    
    // 最后使用 body
    return document.body;
};

// 处理列表项点击（已弃用，保留以避免错误）
const _handleItemClick = (item) => {
  // 如果项目不可拖拽（已添加），则不允许选择
  if (!item.draggable) return;
  
  // 如果已经选中，则取消选中
  if (selectedItems.value.includes(item.agentId)) {
    selectedItems.value = selectedItems.value.filter(id => id !== item.agentId);
    selectedItemsData.value = selectedItemsData.value.filter(data => data.agentId !== item.agentId);
  } else {
    // 否则添加到选中项
    selectedItems.value.push(item.agentId);
    // 同时保存完整的实例数据
    selectedItemsData.value.push(JSON.parse(JSON.stringify(item)));
  }
};

// 清除所有选择
const clearSelection = () => {
  selectedItems.value = [];
  selectedItemsData.value = [];
};


let CampList = new Map()
const getCampList = async () =>{
  getCampByUser().then(res =>{
    if (res.code === 200) {
      res.data.map(item=>{
        if( !(item === null)) {
          CampList.set(item.campSig,item)
        }
      })
    }
  })
}

let modelUrlList = ref([])
//获取到三维模型库的数据
const getModelUrlList = async () => {
  await selectAllModel({
    pageNum: 1,
    pageSize: 9999,
  }).then(async res => {
    if (res.code === 200) {
      modelUrlList.value = res.data.content
      for (const iterator of modelUrlList.value) {
        if (iterator.dimModelUrls && iterator.dimModelUrls.length > 0) { // 确保 dimModelUrls 存在且不是 null
          for (const item of iterator.dimModelUrls) {
              if (item.selected) {
              iterator.modelUrl = item.url;
              break; // 找到选中的 url 后可以跳出循环
            }
          }
        }
      }
      //把模型库的数据存储到vuex中
      store.commit('SET_modelUrlList', modelUrlList.value);
    }
  })
}

let userNameFileter = ref({
  text: sessionUserName,
  val: sessionUserId
})
//表格筛选或分页或排序时触发
const handleChangeSortTable = () => {
  getInstanceTable()
}

//获取到筛选的用户的数据
const getFiltersUser = () => {
  findUserByTenant().then(res => {
    if(res.code === 200) {
        filterUserData.value = res.data.map(item => {
          return {
            text: item.name || '佚名',
            value: item.id
          }
        })
        filterUserData.value.forEach(item => {
          if(item.value === sessionUserId) {
            userNameFileter.value.text = item.text
            userNameFileter.value.val = item.value
          }
        })
    }else{
      message.error(res.message)
    }
    })
}


//点击删除该实例
const deleteThisIns = (record) => {
  deleteInstanceById({
    instId: record.instanceId || record.agentId
  }).then(res => {
    if (res.code === 200) {
      message.success('删除成功');
      // 关闭对话框
      document.getElementById('delete_modal').close();
      // 重新加载数据
      getInstanceTable();
    } else {
      message.error('删除失败: ' + res.message);
    }
  });
}

//点击编辑实例中的条令
const upData = (item) => {
  exampleData.value = item
  router.push({
    path: '/exampleTable_ExampleDetails',
    query: {
      id: item.agentId,
      page: '2'
    }
  })
}

//切换分页
const changeTable = ((page) => {
  pageNum.value = page.page
  pageSize.value = page.pageSize
  getInstanceTable()
})

//获取到实例列表
const getInstanceTable = () => {
  isLoading.value = true; // 开始加载
  load.value = true
  tableData.value = []
  getAllInstance({
    campSig: store.getters.getUserCheckCampSig.campSig,
    pageNum: pageNum.value,
    pageSize: pageSize.value,
    findUserId: userNameFileter.value.val,
    agentInstName: searchValue.value,
    agentType: searchType.value
  }).then(res => {
    if(res.code === 200) {
      // 判断实例是否可拖拽
      res.data.content.forEach(item => {
        // 检查实例本身是否已添加到地图中
        const isInstanceAdded = scenarioInstance.value.some(instance => instance.agentId === item.agentId);
        // 检查实例是否是已添加实例的子实例
        let isSubInstance = false;
        // 遍历所有已添加的实例
        for (const instance of scenarioInstance.value) {
          // 检查已添加实例是否有子实例数组
          if (instance.subAgentInstances && instance.subAgentInstances.length > 0) {
            // 检查当前实例是否在子实例数组中
            if (instance.subAgentInstances.some(subInstance => subInstance.agentId === item.agentId)) {
              isSubInstance = true;
            }
          }
        }
        
        // 如果实例本身已添加或者是已添加实例的子实例，则设置为不可拖拽
        if (isInstanceAdded || isSubInstance) {
          item.draggable = false;
          
          // 同时更新selectedItemsData中的状态
          const index = selectedItemsData.value.findIndex(selected => selected.agentId === item.agentId);
          if (index !== -1) {
            selectedItemsData.value[index].draggable = false;
          }
        } else {
          item.draggable = true;
        }
      });
      
      tableData.value = res.data.content;
      for (const item of tableData.value) {
        if(item.model) {
          if(item.model.thumbnail) {
            item.thumbnailUrl = item.model.thumbnail.url;
          }
        }else{
          if(item.modelUrlSymbols.length > 0) {
            item.thumbnailUrl = item.modelUrlSymbols[0].thumbnail;
          }
        }
        
        
        // 同步当前页面实例与已选中实例的状态
        if (selectedItems.value.includes(item.agentId)) {
          const index = selectedItemsData.value.findIndex(selected => selected.agentId === item.agentId);
          if (index !== -1) {
            // 更新已选中实例的最新数据
            selectedItemsData.value[index] = JSON.parse(JSON.stringify(item));
          }
        }
      }
      total.value = res.data.totalElements;
    } else {
      message.error(res.message);
    }
    load.value = false;
    // 添加小延迟让loading效果更明显
    setTimeout(() => {
      isLoading.value = false; // 结束加载
    }, 500);
  }).catch(error => {
    console.error('获取实例列表失败:', error);
    message.error('获取实例列表失败');
    load.value = false;
    setTimeout(() => {
      isLoading.value = false; // 结束加载
    }, 500);
  });
}

const openHandle = () => {
  agentIdData.value = '';
  agentIdError.value = false; // 重置错误状态
  document.getElementById('add_instance_modal').showModal();
}

//改变筛选方式
const changeFilter = () => {
  agentKeyList.value = []
  agentkeyAll.value = []
  getAgentKey()
}

//查询
let agentkeyAll = ref([])
const onSearch = (input) =>{
  if(!input) {
    // 如果查询为空
    agentKeyList.value = agentkeyAll.value
  }else{
    agentKeyList.value = agentkeyAll.value.filter((item) =>
      item.agentName.toLowerCase().includes(input.toLowerCase())
    );
  }
}

let agentKeyList = ref([])
//点击获取到实体列表进行添加实例
const getAgentKey = async () => {
    let campSigValue = '';
    //判断是否为导调方
    if (!store.getters.getUserCheckCampSig.isLeader) {
        campSigValue = store.getters.getUserCheckCampSig.campSig;
    }
    try {
        let res;
        if (campSigValue !== '') {
            res = await getAllAgent({ campSig: campSigValue,
                    agentKwd: "",
                    findUserId: createFilterValue.value === '1' ? sessionUserId : '',
                    pageNum: 1,
                    pageSize: 9999
                  });
        } else {
            res = await getAllAgent({agentKwd: "",
                    findUserId: createFilterValue.value === '1' ? sessionUserId : '',
                    pageNum: 1,
                    pageSize: 9999
                  });
        }
        if (res.code === 200) {
            agentKeyList.value = res.data.content;
            agentkeyAll.value = res.data.content;
        } else {
            console.error('Error: Unexpected response code:', res.code);
        }
    } catch (error) {
        console.error('Error fetching agent data:', error);
    }
}

const openInsLoading = ref(false)
//新建实例
const insertInstg = async (data) => {
  // 添加必填校验
  if(!agentIdData.value) {
    agentIdError.value = true; // 设置错误状态
    return;
  }
  
  // 重置错误状态
  agentIdError.value = false;
  
  openInsLoading.value = true;
  try {
    let res = await saveInst({
        agentKey: data
    });
    
    if (res.code === 200) {
        message.success('实例新建成功！');
        document.getElementById('add_instance_modal').close();
        openInsLoading.value = false;
        getInstanceTable();
    } else {
        message.error(res.message || '添加失败');
        openInsLoading.value = false;
    }
  } catch (error) {
    message.error('添加失败：' + (error.message || '未知错误'));
    openInsLoading.value = false;
  }
}

// 查看详情
const viewDetails = (record) => {
  exampleData.value = record
  showDetailsModal.value = true
}

// 关闭详情模态框
const closeDetailsModal = () => {
  showDetailsModal.value = false
}

// 添加重置筛选方法
const _resetFilters = () => {
  searchValue.value = '';
  searchType.value = '';
  userNameFileter.value = {
    text: '',
    val: ''
  }
  getInstanceTable();
}

// 添加删除确认的模态框方法
const currentRecord = ref(null);

const confirmDelete = (record) => {
  currentRecord.value = record;
  document.getElementById('delete_modal').showModal();
}

// 批量删除确认
const confirmBatchDelete = () => {
  document.getElementById('batch_delete_modal').showModal();
}

// 执行批量删除
const batchDeleteInstances = async () => {
  if (selectedItems.value.length === 0) return;
  
  let successCount = 0;
  let failCount = 0;
  
  // 显示加载中消息
  message.loading(`正在删除 ${selectedItems.value.length} 个实例...`, 0);
  
  // 构建并行删除的Promise数组
  const deletePromises = selectedItems.value.map(instanceId => {
    const instance = selectedItemsData.value.find(item => item.agentId === instanceId);
    if (!instance) return Promise.resolve();
    
    return deleteInstanceById({
      instId: instance.instanceId || instance.agentId
    })
    .then(res => {
      if (res.code === 200) {
        successCount++;
        return true;
      } else {
        failCount++;
        return false;
      }
    })
    .catch(error => {
      console.error('删除实例错误:', error);
      failCount++;
      return false;
    });
  });
  
  // 等待所有删除操作完成
  await Promise.all(deletePromises);
  
  // 关闭加载消息
  message.destroy();
  
  // 显示结果消息
  if (successCount > 0) {
    message.success(`成功删除 ${successCount} 个实例`);
  }
  if (failCount > 0) {
    message.error(`${failCount} 个实例删除失败`);
  }
  
  // 清空选择
  clearSelection();
  
  // 关闭对话框
  document.getElementById('batch_delete_modal').close();
  
  // 刷新数据
  getInstanceTable();
}

// 添加多选框控制逻辑
const handleCheckboxChange = (record, event) => {
  if (event.target.checked) {
    selectedItems.value.push(record.agentId);
    selectedItemsData.value.push(JSON.parse(JSON.stringify(record)));
  } else {
    selectedItems.value = selectedItems.value.filter(id => id !== record.agentId);
    selectedItemsData.value = selectedItemsData.value.filter(data => data.agentId !== record.agentId);
  }
};

// 添加全选控制逻辑
const isAllSelected = computed(() => {
  return selectedItems.value.length === tableData.value.length;
});

const isIndeterminate = computed(() => {
  return selectedItems.value.length > 0 && selectedItems.value.length < tableData.value.length;
});

const handleSelectAll = (event) => {
  if (event.target.checked) {
    selectedItems.value = tableData.value.map(item => item.agentId);
    selectedItemsData.value = tableData.value.map(item => JSON.parse(JSON.stringify(item)));
  } else {
    selectedItems.value = [];
    selectedItemsData.value = [];
  }
};

// 切换批量操作模式
const toggleBatchMode = () => {
  batchMode.value = !batchMode.value;
  
  // 如果退出批量模式，清除所有选择
  if (!batchMode.value) {
    clearSelection();
  }
};
</script>

<style lang="scss">

</style>

