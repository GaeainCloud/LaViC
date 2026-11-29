<template>
  <div class="px-8 bg-white" style="overflow-y: auto;height: 100vh;" data-theme="gaea">
    <!-- <div class=""></div> -->
    <!-- 标题 -->
    <!-- <div class="mt-4 mb-6 flex items-center">
        <h1 class="text-2xl font-bold daisy-text-base-content">编队编成</h1>
    </div> -->

    <!-- 筛选和操作栏 -->
    <div class="mb-6 daisy-bg-base-100 p-6 rounded-lg shadow-sm daisy-border mt-6">
      <div class="flex flex-row items-end justify-between">
        <div class="flex flex-wrap gap-4 items-end">
          <div class="w-72">
            <label for="mode-filter" class="block font-medium daisy-text-base-content">编队模式</label>
            <div class="pt-2">
              <select id="mode-filter" v-model="filterValue.formationPattern" @change="applyFilters" class="daisy-select">
                <option value="">全部</option>
                <option :value="0">长僚模式</option>
                <option :value="1">对等模式</option>
              </select>
            </div>
          </div>
          <div class="w-72">
            <label for="search" class="block font-medium daisy-text-base-content">搜索</label>
            <div class="relative pt-2">
              <input type="text" placeholder="搜索编队名称" v-model="searchQuery" @input="applyFilters" class="daisy-input" />
            </div>
          </div>
        </div>
        <div>
          <button @click="showCreateFormModal()" class="daisy-btn daisy-btn-primary flex items-center">
            <i class="fas fa-plus"></i>
            <span>新建编队</span>
          </button>
        </div>
      </div>
    </div>

    <!-- 编队卡片列表 -->
    <div v-if="isLoading">
        <!-- Loading 指示器 -->
        <div class="flex flex-col items-center justify-center py-12 mb-6">
            <span class="daisy-loading daisy-loading-spinner daisy-loading-xl daisy-text-primary mb-4"></span>
            <p class="text-lg font-medium text-gray-600 gaea-dark:text-gray-300">正在加载编队数据...</p>
        </div>
        
        <!-- 骨架屏卡片 -->
        <div class="grid grid-cols-1 md:grid-cols-2 lg:grid-cols-3 xl:grid-cols-3 2xl:grid-cols-5 3xl:grid-cols-6 gap-6 mb-6">
            <div v-for="n in pageSize" :key="`loading-${n}`" class="daisy-card daisy-card-compact daisy-bg-base-100 shadow-md w-full max-w-sm daisy-border opacity-60">
                <!-- 图片骨架 -->
                <figure class="relative">
                    <div class="skeleton w-full h-48"></div>
                    <div class="absolute top-2 right-2">
                        <div class="skeleton w-20 h-6 rounded-full"></div>
                    </div>
                </figure>
                
                <!-- 内容骨架 -->
                <div class="daisy-card-body p-4 pt-2">
                    <div class="flex justify-between items-center mb-2">
                        <div class="skeleton h-6 w-3/4"></div>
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
                        <div class="skeleton w-8 h-8 rounded"></div>
                        <div class="skeleton w-8 h-8 rounded"></div>
                    </div>
                </div>
            </div>
        </div>
    </div>
    
    <!-- 正常显示的编队卡片列表 -->
    <div v-else-if="!isLoading && formationList.length > 0" class="grid grid-cols-1 md:grid-cols-2 lg:grid-cols-3 xl:grid-cols-3 2xl:grid-cols-5 3xl:grid-cols-6 gap-6 mb-6">
      <div v-for="(fleet, index) in formationList" :key="index" class="daisy-card daisy-card-compact daisy-bg-base-100 shadow-md hover:shadow-xl transition-shadow duration-300 w-full max-w-sm daisy-border cursor-pointer">
        <!-- 编队预览图 -->
        <figure class="relative h-48 bg-gray-100 dark:bg-gray-700">
          <img src="/img/sim.jpg" alt="编队预览" class="w-full h-full object-cover">
          <div class="absolute top-2 right-2">
            <span :class="{
              'daisy-badge daisy-badge-primary daisy-badge-soft': fleet.formationPattern === 0,
              'daisy-badge daisy-badge-secondary daisy-badge-soft': fleet.formationPattern === 1
            }">
              <i class="fas" :class="fleet.formationPattern === 0 ? 'fa-sitemap' : 'fa-network-wired'"></i>
              {{ fleet.formationPattern === 0 ? '长僚模式' : '对等模式' }}
            </span>
          </div>
        </figure>
        
        <!-- 编队信息 -->
        <div class="daisy-card-body p-4 pt-2">
          <div class="flex justify-between items-center">
            <!-- 设置编队名称超出显示... -->
            <div class="text-lg font-medium" style="max-width: 75%; overflow: hidden; text-overflow: ellipsis; white-space: nowrap;" :title="fleet.formationName">{{ fleet.formationName }}</div>
          </div>
          
          <div class="space-y-2 text-gray-500 mt-2">
            <div class="flex items-center text-sm daisy-text-neutral-content">
              <i class="fas fa-fingerprint mr-2"></i> 
              <span>编码：<span class="font-mono">{{ fleet.formationCode }}</span></span>
            </div>
            <div class="flex items-center text-sm daisy-text-neutral-content">
              <i class="fas fa-language mr-2"></i> 
              <span>国际化名称：{{ fleet.formationNameI18n }}</span>
            </div>
            <div class="flex items-center text-sm daisy-text-neutral-content">
              <i class="fas fa-tools mr-2"></i> 
              <span>装备数量：{{ fleet.formationMembers ? fleet.formationMembers.length : 0 }}</span>
            </div>
            <!-- <div class="flex items-center text-sm daisy-text-neutral-content">
              <i class="fas fa-layer-group mr-2"></i> 
              <span>子编队：{{ fleet.subfleets ? fleet.subfleets.length : 0 }}</span>
            </div> -->
          </div>
          
          <!-- 操作按钮 -->
          <div class="daisy-card-actions mt-4 flex flex-wrap gap-1">
            <div class="daisy-tooltip" data-tip="详情">
              <button @click="viewFleetDetails(fleet)" class="daisy-btn daisy-btn-sm daisy-btn daisy-btn-outline">
                <i class="fas fa-eye"></i>
              </button>
            </div>
            <div class="daisy-tooltip" data-tip="添加装备">
              <button @click="showAddEquipmentModal(fleet)" class="daisy-btn daisy-btn-sm daisy-btn daisy-btn-outline">
                <i class="fas fa-plus-circle"></i>
              </button>
            </div>
            <!-- <div class="daisy-tooltip" data-tip="添加子编队">
              <button @click="showAddSubfleetModal(fleet)" class="daisy-btn daisy-btn-sm daisy-btn daisy-btn-outline">
                <i class="fas fa-layer-group"></i>
              </button>
            </div> -->
            <div class="daisy-tooltip" data-tip="编辑">
              <button @click="showRenameModal(fleet)" class="daisy-btn daisy-btn-sm daisy-btn daisy-btn-outline">
                <i class="fas fa-edit"></i>
              </button>
            </div>
            <div class="daisy-tooltip" data-tip="删除">
              <button @click="confirmDeleteFleet(fleet)" class="daisy-btn daisy-btn-sm daisy-btn-error daisy-btn-outline">
                <i class="fas fa-trash"></i>
              </button>
            </div>
          </div>
        </div>
      </div>
    </div>

    <!-- 没有编队时显示的提示 -->
    <div v-else-if="!isLoading && formationList.length === 0" class="daisy-card daisy-card-bordered bg-base-100 shadow-lg" data-aos="fade-up">
      <div class="daisy-card-body items-center text-center">
        <div class="mb-6">
          <div class="w-24 h-24 rounded-full bg-primary-100 dark:bg-primary-900/50 flex items-center justify-center mx-auto">
            <i class="fas fa-layer-group text-5xl text-primary-400 dark:text-primary-600"></i>
          </div>
        </div>
        <h3 class="daisy-card-title text-xl font-semibold text-gray-800 dark:text-white mb-2">暂无编队数据</h3>
        <p class="text-gray-500 dark:text-gray-400 mb-6 max-w-md">
          创建您的第一个编队，开始组织装备和子编队
        </p>
        <div class="daisy-card-actions">
          <button @click="showCreateFormModal()" 
                  class="daisy-btn daisy-btn-primary">
            <i class="fas fa-plus mr-2"></i>创建第一个编队
          </button>
        </div>
      </div>
    </div>

    <!-- 分页 -->
    <DataPagination 
        v-if="formationList.length > 0"
        v-model:current="currentPage" 
        v-model:pageSize="pageSize" 
        :total="totalItems" 
        :pageSizeOptions="[10,20,30,50]" 
        @change="handlePageChange"
        />
    </div>
    <!-- 新建编队弹窗 -->
    <dialog id="addFormationModal" v-if="showAddFormationModal" class="daisy-modal daisy-modal-open">
        <div class="daisy-modal-box">
            <h3 class="text-lg font-bold">{{ formationType === 'add' ? '新建编队' : '编辑编队' }}</h3>
            <div class="pt-4">
                <div class="daisy-form-control mb-4">
                    <label class="daisy-label">
                    <span class="daisy-label-text">编队编码 <span class="text-error">*</span></span>
                    </label>
                    <input 
                      type="number" required
                      v-model="formationData.formationCode" 
                      placeholder="请输入编队编码" 
                      class="daisy-input daisy-input-bordered w-full" 
                      :class="{'daisy-input-error': errors.formationCode}"
                      :disabled="formationType === 'edit'" 
                    />
                    <label v-if="errors.formationCode" class="daisy-label">
                      <span class="daisy-label-text-alt text-error">请输入编队编码</span>
                    </label>
                </div>
                <div class="daisy-form-control mb-4">
                    <label class="daisy-label">
                    <span class="daisy-label-text">编队名称 <span class="text-error">*</span></span>
                    </label>
                    <input 
                      type="text" 
                      v-model="formationData.formationName" 
                      placeholder="请输入编队名称" 
                      class="daisy-input daisy-input-bordered w-full"
                      :class="{'daisy-input-error': errors.formationName}" 
                    />
                    <label v-if="errors.formationName" class="daisy-label">
                      <span class="daisy-label-text-alt text-error">请输入编队名称</span>
                    </label>
                </div>
                <div class="daisy-form-control mb-4">
                    <label class="daisy-label">
                    <span class="daisy-label-text">编队国际化名称（中文）<span class="text-error">*</span></span>
                    </label>
                    <input 
                      type="text" 
                      v-model="formationData.formationNameI18n" 
                      placeholder="请输入编队国际化名称（中文）" 
                      class="daisy-input daisy-input-bordered w-full"
                      :class="{'daisy-input-error': errors.formationNameI18n}"  
                    />
                    <label v-if="errors.formationNameI18n" class="daisy-label">
                      <span class="daisy-label-text-alt text-error">请输入编队国际化名称</span>
                    </label>
                </div>
                <div class="daisy-form-control mb-4">
                    <label class="daisy-label">
                    <span class="daisy-label-text">编队模式<span class="text-error">*</span></span>
                    </label>
                    <select 
                      v-model="formationData.formationPattern" 
                      :disabled="formationType === 'edit'" 
                      class="daisy-select daisy-select-bordered w-full"
                      :class="{'daisy-select-error': errors.formationPattern}"
                    >
                        <option value="0">长僚模式</option>
                        <option value="1">对等模式</option>
                    </select>
                    <label v-if="errors.formationPattern" class="daisy-label">
                      <span class="daisy-label-text-alt text-error">请选择编队模式</span>
                    </label>
                </div>
            </div>
            <div class="daisy-modal-action">
                <form method="dialog">
                    <button @click="cancelFormation" class="daisy-btn daisy-btn mr-2">取消</button>
                    <button @click="handleSubmitFormation" class="daisy-btn daisy-btn-primary">确定</button>
                </form>
            </div>
        </div>
    </dialog>
    <!-- 添加子装备 -->
    <dialog id="addEquipmentModal" class="daisy-modal">
      <div class="daisy-modal-box">
        <h3 class="text-lg font-bold">添加子装备</h3>
        <div class="pt-4">
            <div v-if="formationData.formationPattern === 0" class="daisy-form-control mb-4">
                <label class="daisy-label">
                    <span class="daisy-label-text">是否为长机<span class="text-error">*</span></span>
                </label>
                <div class="flex flex-row gap-4">
                    <!-- 单选按钮 -->
                    <div class="daisy-form-control">
                        <label class="daisy-label">
                            <input type="radio" class="daisy-radio" name="isLeader" :value="true" v-model="basicInfoForm.isMainRoot">
                            <span class="daisy-label-text">是</span>
                        </label>
                    </div>
                    <div class="daisy-form-control">
                        <label class="daisy-label">
                            <input type="radio" class="daisy-radio" name="isLeader" :value="false" v-model="basicInfoForm.isMainRoot">
                            <span class="daisy-label-text">否</span>
                        </label>
                    </div>
                </div>
            </div>
            <div class="daisy-form-control mb-4">
                <label class="daisy-label">
                    <span class="daisy-label-text">选择实例 <span class="text-error">*</span></span>
                </label>
                <select @popupScroll="handlePopupScroll" v-model="basicInfoForm.agentId" @change="handleAgentSelect" placeholder="请选择实例" class="daisy-select daisy-select-bordered w-full" :class="{'daisy-select-error': errors.agentId}">
                    <option value="" disabled>请选择实例</option>
                    <option v-for="item in agentList" :key="item.agentId" :value="item.agentId">{{ item.agentNameI18n + '('+ item.instanceName +')' }}</option>
                </select>
                <label v-if="errors.agentId" class="daisy-label">
                    <span class="daisy-label-text-alt text-error">请选择实例</span>
                </label>
            </div>
        </div>
        <div class="daisy-modal-action">
          <form method="dialog" class="flex gap-2">
            <button class="daisy-btn">取消</button>
            <button @click="handleSaveData" class="daisy-btn daisy-btn-error">确认</button>
          </form>
        </div>
      </div>
    </dialog>
    <!-- 添加删除确认对话框 -->
    <dialog id="deleteConfirmModal" class="daisy-modal">
      <div class="daisy-modal-box">
        <h3 class="text-lg font-bold">确认删除</h3>
        <p class="py-4">您确定要删除编队"{{ deleteTarget?.formationName || '' }}"吗？此操作无法撤销。</p>
        <div class="daisy-modal-action">
          <form method="dialog" class="flex gap-2">
            <button class="daisy-btn">取消</button>
            <button @click="handleDeleteConfirm" class="daisy-btn daisy-btn-error">确认删除</button>
          </form>
        </div>
      </div>
    </dialog>
</template>

<script setup>
import { ref, onMounted } from 'vue';
import DataPagination from '../Common/DataPagination.vue';
import { getAllFormation, saveFormation,updateFormation,deleteFormation,getAllInstance,saveMember } from '../../utils/cesium.js';
import { message } from 'ant-design-vue';
import { useRouter } from 'vue-router';
import { useStore } from 'vuex';

const store = useStore(); // 获取 Vuex store 实例
const router = useRouter();

// 分页相关
const currentPage = ref(1);
const pageSize = ref(10);
const searchQuery = ref('');
const filterValue = ref({
    formationPattern: ''
});
// Loading状态
const isLoading = ref(false);

// 表单相关
let formationData = ref({
  formationCode: '',
  formationName: '',
  formationNameI18n: '',
  formationPattern: '0'
});
let formationType = ref('add');
let showAddFormationModal = ref(false);
let errors = ref({
  formationCode: false,
  formationName: false,
  formationNameI18n: false,
  formationPattern: false,
  agentId: false
});
const basicInfoForm = ref({
    isMainRoot: true,
    agentId: ''
});

// 添加删除相关变量
const deleteTarget = ref(null);

// 编队列表
const formationList = ref([]);
const totalItems = ref(0);

let agentList = ref([]);

onMounted(() => {
  getALlFormationData();
  getAgentIdList()
});


// 生成 10 到 1000 范围内的随机数,用来生成偏移参数
const getRandomNumber = (min = 10, max = 1000) => {
  return Math.floor(Math.random() * (max - min + 1)) + min;
};

// 处理实例选择
const handleAgentSelect = () => {
    // 选择实例后，记录实例信息并移除错误状态
    agentList.value.forEach(item => {
        if(item.agentId === basicInfoForm.value.agentId) {
            basicInfoForm.value.agentName = item.agentNameI18n;
            basicInfoForm.value.instanceName = item.instanceName;
        }
    })
    errors.value.agentId = false;
};

// 验证添加装备表单
const validateEquipmentForm = () => {
    let isValid = true;
    
    // 检查是否已选择实例
    if (!basicInfoForm.value.agentId) {
        errors.value.agentId = true;
        isValid = false;
    } else {
        errors.value.agentId = false;
    }
    
    return isValid;
};

//确认添加子装备
const handleSaveData = () => {
    if (!validateEquipmentForm()) {
        message.error('请选择实例！');
        return;
    }
    
    let memberData = {
        "agentOffsetx": getRandomNumber(),
        "agentOffsety": getRandomNumber(),
        "agentOffsetz": getRandomNumber(),
    }
    //暂时写checFormationSig.value,后续如果存在编队中的编队，需要修改
    memberData.memberLevelPath = formationData.value.formationSig;
    memberData.formationSig = formationData.value.formationSig;
    memberData.agentId = basicInfoForm.value.agentId;
    memberData.mainRoot = basicInfoForm.value.isMainRoot;
    memberData.agentName = basicInfoForm.value.agentName;
    memberData.instanceName = basicInfoForm.value.instanceName;
    
    saveMember(memberData).then(res => {
        if(res.code === 200) {
            message.success('添加装备成功');
            // 关闭弹窗
            document.getElementById('addEquipmentModal').close();
            // 重置表单
            basicInfoForm.value = {
                isMainRoot: true,
                agentId: ''
            };
            errors.value.agentId = false;
            // 刷新列表
            getALlFormationData();
        }else{
            message.error(res.message || '添加失败');
        }
    }).catch(err => {
        message.error('添加装备失败：' + (err.message || '未知错误'));
    });
}

//获取到实例的列表
const getAgentIdList = () => {
    getAllInstance({
        campSig: store.getters.getUserCheckCampSig.campSig,
        pageNum: 1,
        pageSize: 9999,
    }).then(res => {
        if (res.code === 200) {
            if (res.data.content.length === 0) {
                return
            } else {
                agentList.value = res.data.content
            }
            // 使用 nextTick 确保数据更新后再刷新下拉列表
            // nextTick(() => {
            //     const dropdown = document.querySelector('.ant-select-dropdown');
            //     if (dropdown) {
            //         dropdown.scrollTop = scrollPosition;
            //     }
            // });
        }
    })
}

// 取消表单
const cancelFormation = () => {
  showAddFormationModal.value = false;
  resetForm();
};

// 重置表单
const resetForm = () => {
  formationData.value = {
    formationCode: '',
    formationName: '',
    formationNameI18n: '',
    formationPattern: '0'
  };
  // 重置错误提示
  errors.value = {
    formationCode: false,
    formationName: false,
    formationNameI18n: false,
    formationPattern: false,
    agentId: false
  };
};

// 验证表单
const validateForm = () => {
  let isValid = true;
  
  // 重置所有错误
  errors.value = {
    formationCode: false,
    formationName: false,
    formationNameI18n: false,
    formationPattern: false,
    agentId: false
  };
  
  // 验证编码
  if (!formationData.value.formationCode) {
    errors.value.formationCode = true;
    isValid = false;
  }
  
  // 验证名称
  if (!formationData.value.formationName) {
    errors.value.formationName = true;
    isValid = false;
  }
  
  // 验证国际化名称
  if (!formationData.value.formationNameI18n) {
    errors.value.formationNameI18n = true;
    isValid = false;
  }
  
  // 验证模式
  if (!formationData.value.formationPattern && formationData.value.formationPattern !== 0) {
    errors.value.formationPattern = true;
    isValid = false;
  }
  
  return isValid;
};

// 新建编队
const handleSubmitFormation = () => {
  if (!validateForm()) {
    message.error('请填写完整信息！');
    return;
  }
  if(formationType.value === 'add') {
    saveFormation(formationData.value).then(res => {
        if (res.code === 200) {
            message.success('操作成功！');
        showAddFormationModal.value = false;
        resetForm();
        // 刷新列表
        getALlFormationData();
        } else {
        message.error(res.message || '操作失败');
        }
    })
  } else {
    // 修改编队
    updateFormation(formationData.value).then(res => {
      if (res.code === 200) {
        message.success('操作成功！');
        showAddFormationModal.value = false;
        resetForm();
        // 刷新列表
        getALlFormationData();
      }else{
        message.error(res.message || '操作失败');
      }
    });
  }
};

// 点击新建编队
const showCreateFormModal = () => {
  showAddFormationModal.value = true;
  formationType.value = 'add';
  resetForm();
};

// 查看编队详情
const viewFleetDetails = (fleet) => {
  router.push({
    path: '/formationDetails',
    query: {
      id: fleet.formationSig
    }
  });
};

// 添加子装备
const showAddEquipmentModal = (_fleet) => {
    formationData.value = _fleet;
    // 重置表单
    basicInfoForm.value = {
        isMainRoot: true,
        agentId: ''
    };
    errors.value.agentId = false;
    // 显示添加子装备弹窗
    document.getElementById('addEquipmentModal').showModal();
};

// 添加子编队
const _showAddSubfleetModal = (_fleet) => {
  // 待实现
  message.info('添加子编队功能待实现');
};

// 重命名
const showRenameModal = (_fleet) => {
    formationData.value = {..._fleet};
    formationType.value = 'edit';
    showAddFormationModal.value = true;
};

// 删除
const confirmDeleteFleet = (fleet) => {
    deleteTarget.value = fleet;
    document.getElementById('deleteConfirmModal').showModal();
};

// 处理删除确认
const handleDeleteConfirm = () => {
    if (!deleteTarget.value) return;
    
    deleteFormation({
        formationSig: deleteTarget.value.formationSig
    }).then(res => {
        if (res.code === 200) {
            message.success('删除成功！');
            getALlFormationData();
        } else {
            message.error(res.message || '删除失败');
        }
    });
};

// 获取到编队列表
const getALlFormationData = () => {
  isLoading.value = true; // 开始加载
  getAllFormation({
    formationPattern: filterValue.value.formationPattern,
    formationName: searchQuery.value,
    pageNum: currentPage.value,
    pageSize: pageSize.value,
    // 可以添加其他查询参数
  }).then(res => {
    if(res.code === 200) {
      formationList.value = res.data.content;
      totalItems.value = res.data.totalElements;
    } else {
      message.error(res.message || '获取编队列表失败');
    }
  }).catch(err => {
    message.error('获取编队列表失败：' + (err.message || '未知错误'));
  }).finally(() => {
    // 添加小延迟让loading效果更明显
    setTimeout(() => {
      isLoading.value = false; // 结束加载
    }, 500);
  });
};

// 分页变化处理
const handlePageChange = ({ page }) => {
  currentPage.value = page;
  getALlFormationData();
};

// 筛选应用
const applyFilters = () => {
  currentPage.value = 1; // 重置为第一页
  getALlFormationData();
};
</script>

<style>
</style>