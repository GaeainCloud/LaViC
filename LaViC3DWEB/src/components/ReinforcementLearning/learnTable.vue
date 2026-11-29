<template>
  <div class="flex flex-col w-full h-screen bg-base-100 p-6 overflow-hidden">
    <div class="container mx-auto">
        <!-- 统计卡片区域 -->
        <div class="grid grid-cols-1 md:grid-cols-2 lg:grid-cols-4 gap-4 mb-6">
          <!-- 总配置数 -->
          <div class="rounded-lg shadow-md p-6 border-t-4 border-purple-500 bg-base-100 relative transition-all duration-300 hover:-translate-y-1 hover:shadow-lg hover:rounded-b-xl">
            <div class="flex justify-between">
              <div>
                <h3 class="text-lg font-medium text-gray-500">总配置数</h3>
                <p class="text-3xl font-bold mt-2">{{ stats.total }}</p>
                <!-- <div class="text-success text-xs mt-1">
                  <i class="fas fa-arrow-up"></i> 比上周增加 12%
                </div> -->
              </div>
              <div class="bg-purple-100 rounded-full w-12 h-12 flex items-center justify-center">
                <i class="fas fa-layer-group text-purple-500"></i>
              </div>
            </div>
          </div>

          <!-- 训练中 -->
          <div class="rounded-lg shadow-md p-6 border-t-4 border-blue-500 bg-base-100 relative transition-all duration-300 hover:-translate-y-1 hover:shadow-lg hover:rounded-b-xl">
            <div class="flex justify-between">
              <div>
                <h3 class="text-lg font-medium text-gray-500">训练中</h3>
                <p class="text-3xl font-bold mt-2">{{ stats.training }}</p>
                <!-- <div class="text-warning text-xs mt-1">
                  <i class="fas fa-clock"></i> 耗时 4h 12m 30s
                </div> -->
              </div>
              <div class="bg-blue-100 rounded-full w-12 h-12 flex items-center justify-center">
                <i class="fas fa-running text-blue-500"></i>
              </div>
            </div>
          </div>

          <!-- 已完成 -->
          <div class="rounded-lg shadow-md p-6 border-t-4 border-green-500 bg-base-100 relative transition-all duration-300 hover:-translate-y-1 hover:shadow-lg hover:rounded-b-xl">
            <div class="flex justify-between">
              <div>
                <h3 class="text-lg font-medium text-gray-500">已完成</h3>
                <p class="text-3xl font-bold mt-2">{{ stats.completed }}</p>
                <!-- <div class="text-success text-xs mt-1">
                  <i class="fas fa-trophy"></i> 平均奖励 8.7
                </div> -->
              </div>
              <div class="bg-green-100 rounded-full w-12 h-12 flex items-center justify-center">
                <i class="fas fa-check-circle text-green-500"></i>
              </div>
            </div>
          </div>

          <!-- 待启动 -->
          <div class="rounded-lg shadow-md p-6 border-t-4 border-yellow-500 bg-base-100 relative transition-all duration-300 hover:-translate-y-1 hover:shadow-lg hover:rounded-b-xl">
            <div class="flex justify-between">
              <div>
                <h3 class="text-lg font-medium text-gray-500">待启动</h3>
                <p class="text-3xl font-bold mt-2">{{ stats.pending }}</p>
                <!-- <div class="text-warning text-xs mt-1">
                  <i class="fas fa-play-circle"></i> 准备就绪
                </div> -->
              </div>
              <div class="bg-yellow-100 rounded-full w-12 h-12 flex items-center justify-center">
                <i class="fas fa-hourglass-start text-yellow-500"></i>
              </div>
            </div>
          </div>
        </div>

        <!-- 统一操作栏 -->
        <div class="mb-6 bg-base-100 p-4 rounded-lg shadow-sm border border-base-200">
          <div class="flex justify-between items-end gap-4">
            <div class="flex items-center gap-4 flex-1">
              <div class="flex flex-wrap gap-4 items-end">
                <!-- 创建人筛选 -->
                <div class="w-48">
                  <label class="block font-medium text-sm mb-1 text-base-content/70">创建人</label>
                  <select 
                    class="daisy-select daisy-select-bordered w-full" 
                    v-model="createdBy" 
                    @change="handleFilterChange"
                  >
                    <option v-for="user in filterUserData" :key="user.value" :value="user.value">
                      {{ user.text }}
                    </option>
                  </select>
                </div>

                <!-- 状态筛选 -->
                <div class="w-40">
                  <label class="block font-medium text-sm mb-1 text-base-content/70">训练状态</label>
                  <select 
                    class="daisy-select daisy-select-bordered w-full" 
                    v-model="filterStatus" 
                    @change="handleFilterChange"
                  >
                    <option value="">全部状态</option>
                    <option :value="1">训练中</option>
                    <option :value="2">已完成</option>
                    <option :value="0">待启动</option>
                  </select>
                </div>

                <!-- 排序 -->
                <div class="w-36">
                  <label class="block font-medium text-sm mb-1 text-base-content/70">排序方式</label>
                  <select class="daisy-select daisy-select-bordered w-full" v-model="sortBy" @change="fetchRlConfigs">
                    <option value="updateTime">最近更新</option>
                    <option value="createTime">创建时间</option>
                  </select>
                </div>

                <!-- 搜索 -->
                <div class="min-w-[280px]">
                  <label class="block font-medium text-sm mb-1 text-base-content/70">搜索</label>
                  <div class="relative">
                    <input
                      type="text"
                      v-model="searchQuery"
                      @keyup.enter="handleFilterChange"
                      placeholder="搜索配置名称..."
                      class="daisy-input daisy-input-bordered w-full"
                    />
                  </div>
                </div>
              </div>
            </div>

            <div class="flex gap-3 mb-0.5">
              <!-- <button class="daisy-btn daisy-btn-error daisy-btn-outline daisy-btn-sm" :disabled="selectedIds.size === 0">
                <i class="fas fa-trash"></i> 批量删除
              </button> -->
              <button class="daisy-btn daisy-btn-primary" @click="openCreateModal">
                <i class="fas fa-plus"></i> 新建配置
              </button>
            </div>
          </div>
        </div>

        <!-- 主要内容区域：卡片网格 -->
        <div class="flex-1 overflow-y-auto min-h-0 pr-2" ref="mainContentRef">
          <div v-if="rlConfigs.length > 0" class="grid gap-6 pb-6" :class="gridCols">
            <div
              v-for="item in rlConfigs"
              :key="item.id"
              class="daisy-card daisy-card-compact bg-base-100 shadow-md hover:shadow-xl transition-all duration-300 border border-base-200 cursor-pointer group w-full"
              @click="handleEdit(item)"
            >
              <div class="daisy-card-body">
                <!-- 头部：图标 + 标题 + 状态 -->
                <div class="flex items-start justify-between gap-3">
                  <div class="flex items-center gap-3 flex-1 min-w-0">
                    <div 
                      class="w-10 h-10 rounded-lg flex items-center justify-center text-white shadow-sm flex-shrink-0"
                      :class="item.iconBg"
                    >
                      <i :class="item.icon" class="text-lg"></i>
                    </div>
                    <div class="min-w-0 flex-1">
                      <h2 class="card-title text-lg font-medium text-base-content truncate" :title="item.name">
                        {{ item.name }}
                      </h2>
                      <div class="flex items-center gap-2 text-xs text-gray-500">
                        <!-- <span class="truncate">{{ item.subStatus }}</span> -->
                        <span 
                          class="daisy-badge daisy-badge-xs gap-1 border-none"
                          :class="getStatusBadgeClass(item.status)"
                        >
                          <span class="w-1 h-1 rounded-full bg-current"></span>
                          {{ item.statusText }}
                        </span>
                      </div>
                    </div>
                  </div>
                </div>

                <!-- 描述 -->
                <p class="text-sm text-gray-500 line-clamp-2 mt-2 h-10">
                  {{ item.description }}
                </p>

                <!-- 统计数据 -->
                <div class="grid grid-cols-[0.8fr_0.8fr_0.8fr_0.8fr] gap-1 border-t border-base-100 text-center">
                  <div>
                    <div class="text-lg font-bold text-base-content">{{ item.stats.observations }}</div>
                    <div class="text-[10px] text-gray-400 uppercase">观测</div>
                  </div>
                  <div>
                    <div class="text-lg font-bold text-base-content">{{ item.stats.actions }}</div>
                    <div class="text-[10px] text-gray-400 uppercase">动作</div>
                  </div>
                  <div>
                    <div class="text-lg font-bold text-base-content truncate">1</div>
                    <div class="text-[10px] text-gray-400 uppercase">奖励</div>
                  </div>
                  <div>
                    <div class="text-lg font-bold text-base-content whitespace-nowrap tracking-tight">{{ item.stats.duration }}</div>
                    <div class="text-[10px] text-gray-400 uppercase">耗时</div>
                  </div>
                </div>

                <!-- 底部操作按钮 -->
                <div class="mt-3 flex flex-wrap gap-2 daisy-card-actions">
                  <div class="daisy-tooltip" data-tip="编辑配置">
                    <button class="daisy-btn daisy-btn-sm daisy-btn-primary daisy-btn-outline" @click.stop="handleEdit(item)">
                      <i class="fas fa-edit"></i>
                    </button>
                  </div>

                  <div class="daisy-tooltip" data-tip="删除配置">
                    <button class="daisy-btn daisy-btn-sm daisy-btn-error daisy-btn-outline" @click.stop="handleDelete(item)">
                      <i class="fas fa-trash-alt"></i>
                    </button>
                  </div>
                </div>
              </div>
            </div>
          </div>
          <div v-else class="flex flex-col items-center justify-center h-full text-base-content/50">
            <a-empty description="暂无配置数据" />
          </div>
        </div>

        <!-- 底部翻页 -->
        <div class="mt-auto pt-4 border-t border-base-200">
          <DataPagination
            v-model:current="currentPage"
            v-model:pageSize="pageSize"
            :total="total"
            :pageSizeOptions="[10, 20, 58]"
            @change="changePage"
          />
        </div>

        <!-- 删除确认模态框 -->
        <dialog id="delete_confirm_modal" class="daisy-modal">
          <div class="daisy-modal-box">
            <h3 class="text-lg font-bold">确认删除</h3>
            <p class="py-4">您确定要删除该配置吗？此操作不可撤销。</p>
            <div class="daisy-modal-action">
                <button class="daisy-btn daisy-btn-sm daisy-btn-outline mr-2" @click="hideDeleteConfirmDialog">取消</button>
                <button class="daisy-btn daisy-btn-sm daisy-btn-error" @click="confirmDelete">删除</button>
              </div>
          </div>
        </dialog>

        <!-- 创建配置模态框 -->
        <div v-if="showCreateModal" class="fixed inset-0 z-50 flex items-center justify-center bg-black/50 backdrop-blur-sm" @click.self="closeCreateModal">
          <div class="bg-base-100 rounded-2xl w-full max-w-4xl mx-4 shadow-2xl border border-base-200 max-h-[90vh] flex flex-col animate-fade-in-up">
            <!-- 模态框头部 -->
            <div class="p-6 border-b border-base-200">
              <div class="flex justify-between items-center">
                <h2 class="text-xl font-bold">创建新配置</h2>
                <button class="daisy-btn daisy-btn-ghost daisy-btn-sm daisy-circle" @click="closeCreateModal">
                  <i class="fas fa-times text-lg"></i>
                </button>
              </div>
              <p class="text-base-content/60 mt-1 text-sm">配置环境参数并选择想定模板</p>
            </div>
            
            <!-- 模态框内容 -->
            <div class="p-6 overflow-y-auto flex-1 space-y-8">
              <!-- 选择想定 (原第1步内容) -->
              <div>
                <div class="flex items-center justify-between mb-4">
                  <h3 class="text-lg font-bold">选择想定模板 <span class="text-error text-xs font-normal ml-1" v-if="errors.scenarioId">* 请选择一个想定</span></h3>
                </div>
                <div v-if="scenarios.length > 0" class="grid grid-cols-1 md:grid-cols-2 gap-4">
                  <div 
                    v-for="scenario in scenarios" 
                    :key="scenario.id"
                    class="border border-base-200 rounded-xl p-5 cursor-pointer transition-all duration-200 hover:shadow-md hover:border-primary/50 relative group"
                    :class="{'ring-2 ring-primary bg-primary/5 border-primary': createForm.scenarioId === scenario.id}"
                    @click="selectScenario(scenario)"
                  >
                    <div class="flex items-start gap-4">
                      <div 
                        class="w-12 h-12 rounded-lg flex items-center justify-center text-white text-xl shadow-sm overflow-hidden"
                        :class="scenario.iconUrl ? '' : scenario.color"
                      >
                        <img :src="scenario.iconUrl || '/img/sim.jpg'" class="w-full h-full object-cover" alt="icon">
                        <!-- <i v-else :class="['fas', 'fa-' + scenario.icon]"></i> -->
                      </div>
                      <div class="flex-1">
                        <h4 class="font-bold text-lg">{{ scenario.name }}</h4>
                        <p class="text-base-content/60 text-sm mt-1 line-clamp-2">{{ scenario.description }}</p>
                      </div>
                      <div v-if="createForm.scenarioId === scenario.id" class="absolute top-4 right-4 text-primary">
                        <i class="fas fa-check-circle text-xl"></i>
                      </div>
                    </div>
                  </div>
                </div>
                <div v-else class="flex flex-col items-center justify-center py-12 text-base-content/50 bg-base-200/20 rounded-xl border border-dashed border-base-300">
                  <a-empty description="暂无想定模板数据" />
                  <p class="text-xs mt-2">请先创建想定</p>
                </div>
              </div>
            </div>
            
            <!-- 模态框底部 -->
            <div class="p-6 border-t border-base-200 flex justify-end bg-base-100/50 gap-3">
              <button 
                class="daisy-btn daisy-btn-ghost" 
                @click="closeCreateModal"
              >
                取消
              </button>
              <button 
                class="daisy-btn daisy-btn-primary px-12" 
                @click="handleConfirmCreate"
              >
                确定
              </button>
            </div>
          </div>
        </div>
    </div>
    
  </div>
</template>

<script setup>
import { ref, onMounted, computed, onUnmounted, reactive } from 'vue';
import { useRouter } from 'vue-router';
import { message } from 'ant-design-vue';
import DataPagination from '../Common/DataPagination.vue';
import { getAllRlConfig, getRlConfigCount, getAllSysOfSysStep, saveRlConfig, deleteRlConfig, findUserByTenant } from '../../utils/cesium';

const router = useRouter();
const deleteTarget = ref(null);
const selectedIds = ref(new Set());

// 创建配置相关状态
const showCreateModal = ref(false);
const currentStep = ref(1);
const errors = reactive({});

// 统计数据
const stats = reactive({
  total: 0,
  training: 0,
  completed: 0,
  pending: 0
});

const createForm = reactive({
  scenarioId: null,
  framework: null,
  mode: null
});

// 模拟数据 - 想定模板
const scenarios = ref([]);
let sessionUserId = sessionStorage.getItem("userId");

const colors = ['bg-blue-500', 'bg-indigo-500', 'bg-green-600', 'bg-purple-500', 'bg-orange-500', 'bg-teal-500'];
const getColorByIndex = (i) => colors[i % colors.length];

const fetchScenarios = async () => {
  try {
    const res = await getAllSysOfSysStep({
      pageNum: 1,
      pageSize: 100,
      // simulationTag: 1,
      findUserId: sessionUserId
    });
    if (res.code === 200 && res.data?.content) {
      scenarios.value = res.data.content.map((item, index) => ({
        id: item.simulationSig,
        name: item.simulationName,
        description: item.simulationNote || '暂无描述',
        iconUrl: item.iconUrl,
        icon: 'cube', 
        color: getColorByIndex(index),
        observations: '-', 
        actions: '-',
        rewards: '-'
      }));
    }
  } catch (e) {
    console.error('获取想定模板失败:', e);
  }
};

const frameworks = [
  { id: 'sb3', name: 'Stable-Baselines3', desc: '最流行的RL库', icon: 'fa-brain', iconColor: 'text-blue-500', iconBg: 'bg-blue-100' },
  { id: 'gymnasium', name: 'Gymnasium', desc: 'OpenAI Gym 标准', icon: 'fa-dumbbell', iconColor: 'text-purple-500', iconBg: 'bg-purple-100' },
  { id: 'rllib', name: 'Ray RLlib', desc: '分布式强化学习', icon: 'fa-project-diagram', iconColor: 'text-green-500', iconBg: 'bg-green-100' }
];

const trainingModes = [
  { id: 'single', name: '单机训练', desc: '本地训练，适合调试', icon: 'fa-desktop' },
  { id: 'distributed', name: '分布式训练', desc: '多节点并行训练', icon: 'fa-server' }
];

// 创建配置方法
const openCreateModal = () => {
  showCreateModal.value = true;
  currentStep.value = 1;
  fetchScenarios(); // 获取想定列表
  // 重置表单
  createForm.scenarioId = null;
  createForm.framework = null;
  createForm.mode = null;
  Object.keys(errors).forEach(key => delete errors[key]);
};

const closeCreateModal = () => {
  showCreateModal.value = false;
};

const selectScenario = (scenario) => {
  createForm.scenarioId = scenario.id;
  // 清除错误
  if (errors.scenarioId) delete errors.scenarioId;
};

const handleConfirmCreate = async () => {
  // 验证表单
  if (!createForm.scenarioId) {
    errors.scenarioId = true;
    message.warning('请选择一个想定模板');
    return;
  }
  
  delete errors.scenarioId;

  // 提交配置
  try {
    const params = {
      simulationSig: createForm.scenarioId
    };
    
    const res = await saveRlConfig(params);
    
    if (res.code === 200) {
      // message.success('创建配置成功');
      closeCreateModal();
      
      // 如果返回了新配置的签名，直接跳转
      if (res.data) {
        router.push({ path: '/learnDetails', query: { rlConfigSig: res.data.rlConfigSig } });
      } else {
        // 否则刷新列表
        fetchRlConfigs();
        fetchRlConfigStats();
      }
    } else {
      message.error(res.msg || '创建配置失败');
    }
  } catch (error) {
    console.error('创建配置失败:', error);
    message.error('创建配置失败');
  }
};


// 辅助获取名称
const getScenarioName = (id) => scenarios.value.find(s => s.id === id)?.name || id;

// 选择相关
const toggleSelection = (id) => {
  if (selectedIds.value.has(id)) {
    selectedIds.value.delete(id);
  } else {
    selectedIds.value.add(id);
  }
};


const handleEdit = (item) => {
  console.log('Edit config:', item.name);
  router.push({ path: '/learnDetails', query: { rlConfigSig: item.id } });
};

const handleDelete = (item) => {
  deleteTarget.value = item;
  document.getElementById('delete_confirm_modal').showModal();
};

const hideDeleteConfirmDialog = () => {
  document.getElementById('delete_confirm_modal').close();
  deleteTarget.value = null;
};

const confirmDelete = async () => {
  if (deleteTarget.value) {
    try {
      const res = await deleteRlConfig({ configSig: deleteTarget.value.id });
      if (res.code === 200) {
        message.success('删除成功');
        hideDeleteConfirmDialog();
        fetchRlConfigs();
        fetchRlConfigStats();
      } else {
        message.error(res.msg || '删除失败');
      }
    } catch (error) {
      console.error('删除失败:', error);
      message.error('删除失败');
    }
  }
};

// 布局响应式相关
const mainContentRef = ref(null);
const containerWidth = ref(window.innerWidth);

const updateContainerWidth = () => {
  if (mainContentRef.value) {
    containerWidth.value = mainContentRef.value.offsetWidth;
  } else {
    containerWidth.value = window.innerWidth;
  }
};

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
    return 'grid-cols-4'; // 大桌面
  } else {
    return 'grid-cols-5'; // 超大桌面
  }
});

// 状态变量
const searchQuery = ref('');
const sortBy = ref('updateTime');
const filterStatus = ref('');
const createdBy = ref(sessionUserId);
const filterUserData = ref([]);

//获取到筛选的用户的数据
const getFiltersUser = () => {
  findUserByTenant().then((res) => {
    if (res.code === 200) {
      filterUserData.value = res.data.map((item) => {
        return {
          text: item.name || "佚名",
          value: item.id,
        };
      });
      //插入全部
      filterUserData.value.unshift({
        text: "全部人员",
        value: "",
      });
    } else {
      message.error(res.message);
    }
  });
};

const handleFilterChange = () => {
  currentPage.value = 1;
  fetchRlConfigs();
  fetchRlConfigStats(); // 重新获取统计数据
};
const currentPage = ref(1);
const pageSize = ref(10);
const total = ref(0);

// 模拟数据
const rlConfigs = ref([
  // ... (保留之前的模拟数据作为默认值或加载前的占位)
]);

// 获取配置列表
const fetchRlConfigs = async () => {
  try {
    const params = {
      configName: searchQuery.value,
      pageNum: currentPage.value,
      pageSize: pageSize.value,
      userId: createdBy.value
    };

    // 排序
    if (sortBy.value === 'updateTime') {
      params.order = 'audit.updatedOn';
    } else if (sortBy.value === 'createTime') {
      params.order = 'audit.createdOn';
    }

    // 筛选
    if (filterStatus.value !== '') {
      params.status = filterStatus.value;
    }
    
    const res = await getAllRlConfig(params);
    if (res.data && res.code === 200) {
       // 假设后端返回的数据结构包含 list 和 total
       // 需要根据实际接口返回结构调整
       const data = res.data;
       if (data && Array.isArray(data.content)) {
          // 这里可能需要做数据映射，将后端字段映射为前端使用的字段
          rlConfigs.value = data.content.map(item => {
             // 状态映射
             let statusStr = 'pending';
             if (item.status === 1) statusStr = 'training';
             if (item.status === 2) statusStr = 'completed';
             // if (item.status === 3 || item.status === -1) statusStr = 'error';
             
             return {
               id: item.rlConfigSig,
               name: item.rlConfigName,
               description: item.rlConfigDesc || '暂无描述',
               status: statusStr,
               statusText: getStatusText(statusStr),
               subStatus: getScenarioName(item.simulationSig) || item.simulationSig,
               progress: item.epoch && item.maxStep ? Math.min(Math.round((item.epoch / item.maxStep) * 100), 100) : 0, // 估算进度
               icon: getScenarioIcon(item.simulationSig),
               iconBg: getScenarioColor(item.simulationSig),
               tags: [item.algorithmName, item.trainMode === 0 ? '单机' : '分布式'].filter(Boolean),
               stats: {
                 observations: item.observationSpaceDimension,
                 actions: item.actionSpaceDimension,
                 rewards: item.rewardScript ? '自定义' : '-',
                 duration: formatDuration(item.estimatedTime)
               }
            };
          });
          total.value = data.totalElements;
       }
    }
  } catch (error) {
    console.error('获取配置列表失败:', error);
    message.error('获取配置列表失败');
  }
};

// 获取统计信息
const fetchRlConfigStats = async () => {
  try {
    const res = await getRlConfigCount({ userId: createdBy.value });
    if (res.data && res.code === 200) {
      const data = res.data;
      
      // 初始化统计数据
      let training = 0;
      let completed = 0;
      let pending = 0;
      
      // 遍历数组进行统计
      if (Array.isArray(data)) {
        data.forEach(item => {
          if (item.status === 1) training += item.count;
          if (item.status === 2) completed += item.count;
          if (item.status === 0) pending += item.count;
          stats.total = item.totalCount
        });
      } else {
        // 兼容旧格式（如果是对象）
        training = data.training || 0;
        completed = data.completed || 0;
        pending = data.pending || 0;
      }
      
      stats.training = training;
      stats.completed = completed;
      stats.pending = pending;
    } else {
      message.error('获取统计信息失败！');
    }
  } catch (error) {
    console.error('获取统计信息失败:', error);
  }
};

// 辅助函数
const getStatusText = (status) => {
   const map = {
     'training': '训练中',
     'completed': '已完成',
     'pending': '待启动',
     'error': '错误'
   };
   return map[status] || '未知';
};

const getScenarioIcon = (id) => {
   // 简单映射，实际可能需要更复杂的逻辑
   if (id && id.includes('air')) return 'fas fa-plane';
   if (id && id.includes('naval')) return 'fas fa-ship';
   return 'fas fa-cube';
};

const getScenarioColor = (id) => {
   if (id && id.includes('air')) return 'bg-blue-500';
   if (id && id.includes('naval')) return 'bg-indigo-600';
   return 'bg-gray-500';
};

const formatDuration = (seconds) => {
   if (!seconds) return '0s';
   const h = Math.floor(seconds / 3600);
   const m = Math.floor((seconds % 3600) / 60);
   const s = seconds % 60;
   return `${h}h ${m}m ${s}s`;
};


// 辅助函数
const getStatusBadgeClass = (status) => {
  switch (status) {
    case 'training': return 'daisy-badge-primary daisy-badge-soft';
    case 'completed': return 'daisy-badge-success daisy-badge-soft';
    case 'pending': return 'daisy-badge-warning daisy-badge-soft';
    case 'error': return 'daisy-badge-error daisy-badge-soft';
    default: return 'daisy-badge-ghost';
  }
};

const changePage = ({ page, pageSize: size }) => {
  console.log(`Page changed to ${page}, size ${size}`);
  currentPage.value = page;
  pageSize.value = size;
  fetchRlConfigs();
};

onMounted(() => {
  // 初始化逻辑
  updateContainerWidth();
  window.addEventListener('resize', updateContainerWidth);
  
  // 获取数据
  getFiltersUser();
  fetchRlConfigs();
  fetchRlConfigStats();
  
  // 监听DOM变化（侧边栏收缩等可能影响宽度的操作）
  const observer = new MutationObserver((mutations) => {
    updateContainerWidth();
  });
  
  observer.observe(document.body, {
    childList: true,
    subtree: true,
    attributes: true,
    attributeFilter: ['style', 'class']
  });
  
  window._learnTableLayoutObserver = observer;
});

onUnmounted(() => {
  window.removeEventListener('resize', updateContainerWidth);
  if (window._learnTableLayoutObserver) {
    window._learnTableLayoutObserver.disconnect();
    window._learnTableLayoutObserver = null;
  }
});
</script>

<style scoped>
/* 自定义滚动条样式，使其更符合现代UI */
::-webkit-scrollbar {
  width: 6px;
  height: 6px;
}

::-webkit-scrollbar-track {
  background: transparent;
}

::-webkit-scrollbar-thumb {
  background: rgba(156, 163, 175, 0.3);
  border-radius: 3px;
}

::-webkit-scrollbar-thumb:hover {
  background: rgba(156, 163, 175, 0.5);
}
</style>