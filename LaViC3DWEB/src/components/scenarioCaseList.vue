<template>
  <!-- 想定案例库 -->
  <div style="height: 100vh;overflow-y: auto;" class="fade-in flex w-full bg-base-100 px-8">
    <!-- 主要内容区域 -->
    <main class="main-content w-full">
      <!-- 标题 -->
      <!-- <div class="mt-4 mb-6 flex items-center">
        <h1 class="text-2xl font-bold daisy-text-base-content">想定案例</h1>
      </div> -->

      <!-- 筛选区域 -->
      <div class="mb-6 daisy-bg-base-100 p-6 rounded-lg shadow-sm daisy-border mt-6">
        <div class="flex flex-row items-end justify-between">
          <div class="flex flex-wrap gap-4 items-end">
            <div class="w-72">
              <label class="block font-medium daisy-text-base-content">业务类型</label>
              <div class="pt-2">
                <select v-model="selectedType" @change="filterModels" class="daisy-select w-full">
                  <option value="">全部类型</option>
                  <option v-for="type in equipmentTypes" :key="type.value" :value="type.value">{{ type.label }}</option>
                </select>
              </div>
            </div>
            <div class="w-72">
              <label class="block font-medium daisy-text-base-content">搜索想定</label>
              <div class="pt-2">
                <input type="text" placeholder="搜索想定名称" v-model="searchTerm" @input="filterModels" class="daisy-input w-full" />
              </div>
            </div>
          </div>
          <div class="flex gap-2">
            <button :disabled="!isAdmin" @click="openScenarioModal" class="daisy-btn daisy-btn-primary">
              <i class="fas fa-plus"></i> 新增
            </button>
          </div>
        </div>
      </div>

      <!-- 想定卡片列表 -->
      <div class="grid gap-6 mb-6" :class="gridCols">
        <div v-for="model in models" :key="model.simulationSig || model.agentKey" class="daisy-card daisy-card-compact shadow-md hover:shadow-xl transition-shadow duration-300 w-full max-w-sm">
          <!-- 想定预览图 -->
          <figure class="relative">
            <img :src="model.iconUrl || '/img/sim.jpg'" alt="想定预览" class="w-full h-48 object-cover">
            <div class="absolute top-2 right-2">
              <span class="text-xs font-medium daisy-badge daisy-badge-soft"
                :class="{
                  ' daisy-badge-warning ': model.simulationStatus === 'Unstart',
                  ' daisy-badge-success ': model.simulationStatus === 'Running',
                  ' daisy-badge-error ': model.simulationStatus === 'Stopping',
                  ' daisy-badge-neutral': model.simulationStatus === 'Starting',
                  ' daisy-badge-warning': model.simulationStatus === 'Paused',
                }">
                <span v-if="model.simulationStatus === 'Unstart'">未启动</span>
                <span v-else-if="model.simulationStatus === 'Running'">运行中</span>
                <span v-else-if="model.simulationStatus === 'Stopping'">停止中</span>
                <span v-else-if="model.simulationStatus === 'Starting'">启动中</span>
                <span v-else-if="model.simulationStatus === 'Paused'">已暂停</span>
                <span v-else-if="model.simulationStatus === 'Finished'">已完成</span>
                <span v-else>未启动</span>
              </span>
            </div>
          </figure>

          <!-- 想定信息 -->
          <div class="daisy-card-body p-4 pt-2">
            <div class="flex justify-between items-center">
              <div class="text-lg font-medium"
                style="overflow: hidden; text-overflow: ellipsis; white-space: nowrap;"
                :title="model.simulationName">
                {{ model.simulationName }}
              </div>
            </div>

            <div class="space-y-2 text-gray-500 mt-2">
              <div class="flex items-center text-sm daisy-text-neutral-content">
                <i class="fas fa-user mr-2"></i> 
                <span>创建人：{{ model.audit?.createdBy }}</span>
              </div>
              <div class="flex items-center text-sm daisy-text-neutral-content">
                <i class="fas fa-play-circle mr-2"></i> 
                <span>启动人：{{ model.audit?.startBy }}</span>
              </div>
              <div class="flex items-center text-sm daisy-text-neutral-content">
                <i class="fas fa-clock mr-2"></i> 
                <span>启动时间：{{ model.audit?.startTime }}</span>
              </div>
              <div class="flex items-center text-sm daisy-text-neutral-content">
                <i class="fas fa-tag mr-2"></i> 
                <span>启动类型：{{ model.simulationRunType }}</span>
              </div>
            </div>

            <!-- 操作按钮，参考 scenarioTable.vue -->
            <div class="daisy-card-actions mt-4 flex flex-wrap gap-1">
              <div class="daisy-tooltip" data-tip="进入态势页">
                <button
                  @click="handleRowSelectionChange(model, 'run')"
                  class="daisy-btn daisy-btn-sm daisy-btn-primary"
                >
                  <i class="fas fa-sign-in-alt"></i>
                </button>
              </div>
              <div class="daisy-tooltip" data-tip="修改">
                <button
                  @click="handleRowSelectionChange(model, 'edit')"
                  :disabled="!isAdmin"
                  class="daisy-btn daisy-btn-sm daisy-btn daisy-btn-outline"
                >
                  <i class="fas fa-edit"></i>
                </button>
              </div>
              <!-- <div class="daisy-tooltip" data-tip="复制">
                <button
                  @click="copySimlationBySig(model)"
                  :disabled="model.simulationStatus !== 'Unstart'"
                  class="daisy-btn daisy-btn-sm daisy-btn daisy-btn-outline"
                >
                  <i class="fas fa-copy"></i>
                </button>
              </div> -->
              <div class="daisy-tooltip" data-tip="导出">
                <button
                  @click="downloadSimlationSig(model)"
                  :disabled=" !isAdmin || model.simulationStatus !== 'Unstart'"
                  class="daisy-btn daisy-btn-sm daisy-btn daisy-btn-outline"
                >
                  <i class="fas fa-file-export"></i>
                </button>
              </div>
              <div class="daisy-tooltip" data-tip="删除">
                <button
                  @click="handleDeleteAgent(model)"
                  :disabled="!isAdmin"
                  class="daisy-btn daisy-btn-sm daisy-btn-error daisy-btn-outline"
                >
                  <i class="fas fa-trash"></i>
                </button>
              </div>
            </div>
          </div>
        </div>
      </div>

      <!-- 空状态 -->
      <div v-if="models.length === 0" class="flex flex-col items-center justify-center py-12">
        <i class="fas fa-search text-5xl text-gray-300 mb-4"></i>
        <p class="text-lg text-gray-500 dark:text-gray-400">未找到符合条件的仿真模型</p>
      </div>

      <!-- 分页 -->
      <DataPagination 
        v-model:current="currentPage" 
        v-model:pageSize="pageSize" 
        :total="total" 
        :pageSizeOptions="[10, 20, 50]" 
        @change="changePage"
      />
    </main>

    <div v-if="scenarioModal" class="daisy-modal daisy-modal-open">
      <div class="daisy-modal-box max-w-4xl daisy-bg-base-100">
        <h3 class="text-lg font-medium daisy-text-base-content mb-4">
          {{ isEditMode ? '编辑想定' : '新增想定' }}
        </h3>

        <div class="daisy-tabs daisy-tabs-lift mb-4">
          <input
            type="radio"
            name="scenario_tabs"
            @click="editTabs = 'basic'"
            class="daisy-tab"
            :class="{ 'daisy-tab-active': editTabs === 'basic' }"
            aria-label="基本信息"
          />
          <input
            type="radio"
            name="scenario_tabs"
            @click="editTabs = 'exit'"
            class="daisy-tab"
            :class="{ 'daisy-tab-active': editTabs === 'exit' }"
            aria-label="退出判据"
          />
          <input
            type="radio"
            name="scenario_tabs"
            @click="editTabs = 'start'"
            class="daisy-tab"
            :class="{ 'daisy-tab-active': editTabs === 'start' }"
            aria-label="起始条件"
          />
          <input
            type="radio"
            name="scenario_tabs"
            @click="editTabs = 'end'"
            class="daisy-tab"
            :class="{ 'daisy-tab-active': editTabs === 'end' }"
            aria-label="终止条件"
          />
        </div>

        <div v-if="editTabs === 'basic'" class="py-4 space-y-4">
          <div class="daisy-form-control">
            <label class="daisy-label">
              <span class="daisy-label-text">想定名称</span>
              <span class="daisy-label-text-alt text-error">*</span>
            </label>
            <input
              type="text"
              v-model="scenarioForm.simulationName"
              @input="() => (formErrors.simulationName = false)"
              class="daisy-input daisy-input-bordered w-full"
              :class="{ 'daisy-input-error': formErrors.simulationName }"
              placeholder="请输入想定名称"
            />
            <label v-if="formErrors.simulationName" class="daisy-label">
              <span class="daisy-label-text-alt text-error">请输入想定名称</span>
            </label>
          </div>

          <div class="daisy-form-control">
            <label class="daisy-label">
              <span class="daisy-label-text">想定国际化名称</span>
              <span class="daisy-label-text-alt text-error">*</span>
            </label>
            <input
              type="text"
              v-model="scenarioForm.simulationNameI18n"
              @input="() => (formErrors.simulationNameI18n = false)"
              class="daisy-input daisy-input-bordered w-full"
              :class="{ 'daisy-input-error': formErrors.simulationNameI18n }"
              placeholder="请输入想定国际化名称"
            />
            <label v-if="formErrors.simulationNameI18n" class="daisy-label">
              <span class="daisy-label-text-alt text-error">请输入想定国际化名称</span>
            </label>
          </div>

          <div class="daisy-form-control">
            <label class="daisy-label">
              <span class="daisy-label-text">业务类型</span>
              <span class="daisy-label-text-alt text-error">*</span>
            </label>
            <a-select
              v-model:value="scenarioForm.businessType"
              style="width: 100%;"
              placeholder="请选择业务类型"
              @change="businessTypeChange"
              allow-clear
            >
              <a-select-option
                v-for="opt in businessTypeOptions"
                :key="String(opt.value)"
                :value="opt.value"
              >
                <div style="display:flex;align-items:center;justify-content:space-between;width:100%;">
                  <span>{{ opt.label }}</span>
                  <a-popconfirm
                    v-if="isAdmin"
                    class="option-delete-btn"
                    title="确认删除该类型？"
                    ok-text="删除"
                    cancel-text="取消"
                    @confirm="handleDeleteBusinessType(opt)"
                  >
                    <a-button type="text" danger size="small" @click.stop>删除</a-button>
                  </a-popconfirm>
                </div>
              </a-select-option>
              <template #dropdownRender="{ menuNode: menu }">
                <VNodes :vnodes="menu" />
                <a-divider style="margin: 4px 0" />
                <a-space style="padding: 4px 8px" v-if="isAdmin">
                  <a-input
                    ref="businessTypeInputRef"
                    v-model:value="newBusinessTypeName"
                    placeholder="请输入类型名称"
                  />
                  <a-button type="text" @click="handleAddBusinessType">
                    添加
                  </a-button>
                </a-space>
              </template>
            </a-select>
            <label v-if="formErrors.businessType" class="daisy-label">
              <span class="daisy-label-text-alt text-error">请选择业务类型</span>
            </label>
          </div>

          <div class="daisy-form-control">
            <label class="daisy-label">
              <span class="daisy-label-text">想定描述</span>
              <span class="daisy-label-text-alt text-error">*</span>
            </label>
            <textarea
              v-model="scenarioForm.simulationNote"
              @input="() => (formErrors.simulationNote = false)"
              class="daisy-textarea daisy-textarea-bordered w-full"
              :class="{ 'daisy-textarea-error': formErrors.simulationNote }"
              placeholder="请输入想定描述"
              rows="3"
            ></textarea>
            <label v-if="formErrors.simulationNote" class="daisy-label">
              <span class="daisy-label-text-alt text-error">请输入想定描述</span>
            </label>
          </div>

          <div class="daisy-form-control">
            <label class="daisy-label">
              <span class="daisy-label-text">评估体系</span>
            </label>
            <a-style-provider hash-priority="high">
              <a-select
                v-model:value="scenarioForm.evalSysPlanSigs"
                style="height: 100%; border: none"
                class="daisy-select w-full"
                mode="multiple"
                placeholder="请选择评估体系"
              >
                <a-select-option
                  v-for="item in evalSysList"
                  :key="item.evalSysPlanSig"
                  :value="item.evalSysPlanSig"
                >
                  {{ item.evalSysPlanNameI18n }}
                </a-select-option>
              </a-select>
            </a-style-provider>
          </div>

          <div class="daisy-form-control">
            <label class="daisy-label">
              <span class="daisy-label-text">想定预览图</span>
            </label>
            <div class="daisy-form-control pb-4">
              <a-upload
                v-model:file-list="fileList"
                list-type="picture-card"
                accept="image/*"
                :remove="handleRemove"
                :max-count="1"
                :customRequest="handleUploadPreview"
                :showUploadList="{
                  showPreviewIcon: false,
                  showRemoveIcon: true
                }"
              >
                <div v-if="fileList.length < 1">
                  <plus-outlined />
                  <div style="margin-top: 8px">上传</div>
                </div>
              </a-upload>
            </div>
          </div>
        </div>

        <div v-if="editTabs === 'exit'" class="py-4 space-y-4">
          <div class="daisy-form-control mb-4">
            <label class="daisy-label">
              <span class="daisy-label-text">想定退出判据列表结果汇总表达式</span>
            </label>
            <textarea
              v-model="exitingCriterionsSummary.criterionSummaryExpr"
              class="daisy-textarea daisy-textarea-bordered w-full"
              rows="6"
            ></textarea>
          </div>
        </div>

        <div v-if="editTabs === 'start'" class="py-4 space-y-4">
          <startScemarioConfig :showScenario="showScenarioSig"></startScemarioConfig>
        </div>

        <div v-if="editTabs === 'end'" class="py-4 space-y-4">
          <endScemarioConfig :showScenario="showScenarioSig"></endScemarioConfig>
        </div>

        <div class="daisy-modal-action">
          <button
            @click="submitScenarioForm"
            class="daisy-btn daisy-btn-primary daisy-btn-sm"
            :class="{ 'daisy-btn-disabled daisy-loading': submitLoading }"
          >
            保存
          </button>
          <button @click="closeScenarioModal" class="daisy-btn daisy-btn-ghost daisy-btn-sm">
            取消
          </button>
        </div>
      </div>
      <div class="daisy-modal-backdrop" @click="closeScenarioModal"></div>
    </div>

    <!-- 导出想定对话框，参考 scenarioTable.vue -->
    <div v-if="downloadScenario" class="daisy-modal daisy-modal-open">
      <div class="daisy-modal-box max-w-md bg-white gaea-dark:bg-gray-800">
        <h3 class="font-medium text-lg text-gray-900 gaea-dark:text-white mb-4">
          导出想定
        </h3>
        <div class="space-y-4">
          <div class="daisy-form-control">
            <label class="daisy-label">
              <span class="daisy-label-text text-gray-700 gaea-dark:text-gray-300">导出方式</span>
            </label>
            <select
              v-model="exportFormState.simulationSigType"
              class="daisy-select daisy-select-bordered w-full"
            >
              <option value="json">json</option>
              <option value="xml">xml</option>
              <option value="txt">txt</option>
            </select>
          </div>
        </div>
        <div class="daisy-modal-action">
          <button
            @click="exportOk()"
            class="daisy-btn daisy-btn-sm daisy-btn-primary"
            :class="{ 'daisy-btn-disabled daisy-loading': exportLoading }"
          >
            确定
          </button>
          <button
            @click="downloadScenario = false"
            class="daisy-btn daisy-btn-sm daisy-btn-ghost"
          >
            取消
          </button>
        </div>
      </div>
      <div class="daisy-modal-backdrop" @click="downloadScenario = false"></div>
    </div>

    <dialog id="delete_confirm_modal" class="daisy-modal">
      <div class="daisy-modal-box">
        <h3 class="text-lg font-bold">确认删除</h3>
        <p class="py-4">您确定要删除该想定吗？此操作不可撤销。</p>
        <div class="daisy-modal-action">
          <form method="dialog">
            <button class="daisy-btn daisy-btn-sm daisy-btn-outline mr-2" @click="hideDeleteConfirmDialog">取消</button>
            <button class="daisy-btn daisy-btn-sm daisy-btn-error" @click="confirmDelete">删除</button>
          </form>
        </div>
      </div>
    </dialog>
  </div>
</template>

<script setup>
import { ref, computed, onMounted, defineComponent, nextTick } from 'vue'
import DataPagination from './Common/DataPagination.vue'
import {
  getAllSysOfSysStep,
  getAllCamp,
  queryBusinessType,
  selectSim,
  deleteSimulation,
  copySimulation,
  saveSysOfSysStep,
  getAllEvalSys,
  uploadObject,
  saveBusinessType,
  deleteBusinessType
} from '../utils/cesium.js'
import { useStore } from 'vuex'
import { useRouter } from 'vue-router'
import { message } from 'ant-design-vue'
import { closeWebsocket } from '../assets/js/socket'
import { PlusOutlined } from '@ant-design/icons-vue'
import startScemarioConfig from './scenarioConfig/startScemarioConfig.vue'
import endScemarioConfig from './scenarioConfig/endScemarioConfig.vue'

const store = useStore()
const router = useRouter()
const sessionUserId = sessionStorage.getItem('userId')
// 容器宽度响应式计算
const containerWidth = ref(window.innerWidth);
const isAdmin = computed(() => {
  const rn = store.getters.getUserPermission
  return rn && ['管理员','超级管理员'].includes(String(rn).trim())
})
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
    const chatAssistantWidth = chatAssistantElement ? chatAssistantElement.offsetWidth : 0;
    const sidebarWidth = sidebarElement ? sidebarElement.offsetWidth : 0;
    containerWidth.value = window.innerWidth - chatAssistantWidth - sidebarWidth;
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

// 状态管理
const isDarkMode = ref(false)
const showModal = ref(false)
const modalType = ref('view')
const modalTitle = ref('')
const selectedModel = ref(null)
const selectedType = ref('')
const searchTerm = ref('')

const scenarioModal = ref(false)
const isEditMode = ref(false)
const submitLoading = ref(false)
const editTabs = ref('basic')
const scenarioForm = ref({
  i18nLabels: {
    transtgt: '',
    uuid: ''
  },
  runningPatterns: [],
  simulationName: '',
  simulationNameI18n: '',
  simulationNote: '',
  evalSysPlanSigs: [],
  businessType: null,
  simulationUpdateStatus: true
})
const formErrors = ref({
  simulationName: false,
  simulationNameI18n: false,
  simulationNote: false,
  businessType: false
})
const showScenarioSig = ref('')
const exitingCriterionsSummary = ref('')

// 分页数据
const currentPage = ref(1)
const pageSize = ref(10)
const total = ref(0) // 总条数

// 数据
const equipmentTypes = ref([])
const models = ref([])
let lastFetchId = 0
const deleteTarget = ref(null)
const campList = ref([])
const evalSysList = ref([])
const businessTypeOptions = ref([])
const newBusinessTypeName = ref('')
const businessTypeInputRef = ref(null)
const fileList = ref([
  {
    uid: '-1',
    name: '已有图片',
    status: 'done',
    url: '/img/sim.jpg'
  }
])

// 方法
const filterModels = () => {
  currentPage.value = 1
  getSimulationList()
}

const changePage = ({ page, pageSize: size }) => {
  currentPage.value = page
  pageSize.value = size
  getSimulationList()
}

const handleDeleteAgent = (agent) => {
  deleteTarget.value = agent
  document.getElementById('delete_confirm_modal').showModal()
}

const hideDeleteConfirmDialog = () => {
  document.getElementById('delete_confirm_modal').close()
  deleteTarget.value = null
}

const confirmDelete = () => {
  if (!deleteTarget.value || !deleteTarget.value.simulationSig) return
  deleteSimulation(deleteTarget.value.simulationSig).then(res => {
    if (res.code === 200) {
      message.success('删除成功')
      hideDeleteConfirmDialog()
      getSimulationList()
    } else {
      message.error(res.message || '正在运行该想定，不可删除')
    }
  })
}

const getCampList = async () => {
  const res = await getAllCamp()
  if (res.code === 200) {
    campList.value = res.data || []
  } else {
    message.error(res.message)
  }
}

//关闭弹窗
const closeModal = () => {
  showModal.value = false
}

const VNodes = defineComponent({
  name: 'VNodes',
  props: { vnodes: { type: Object, required: true } },
  render () {
    return this.vnodes
  }
})

const resetFormErrors = () => {
  formErrors.value = {
    simulationName: false,
    simulationNameI18n: false,
    simulationNote: false,
    businessType: false
  }
}

const openScenarioModal = () => {
  resetFormErrors()
  isEditMode.value = false
  scenarioForm.value = {
    i18nLabels: {
      transtgt: '',
      uuid: ''
    },
    runningPatterns: [],
    simulationName: '',
    simulationNameI18n: '',
    simulationNote: '',
    evalSysPlanSigs: [],
    businessType: null,
    simulationUpdateStatus: true
  }
  fileList.value = [
    {
      uid: '-1',
      name: '已有图片',
      status: 'done',
      url: '/img/sim.jpg'
    }
  ]
  scenarioModal.value = true
}

const closeScenarioModal = () => {
  scenarioModal.value = false
  resetFormErrors()
  fileList.value = []
}

const validateForm = () => {
  let isValid = true

  if (!scenarioForm.value.simulationName) {
    formErrors.value.simulationName = true
    isValid = false
  } else {
    formErrors.value.simulationName = false
  }

  if (!scenarioForm.value.simulationNameI18n) {
    formErrors.value.simulationNameI18n = true
    isValid = false
  } else {
    formErrors.value.simulationNameI18n = false
  }

  if (!scenarioForm.value.simulationNote) {
    formErrors.value.simulationNote = true
    isValid = false
  } else {
    formErrors.value.simulationNote = false
  }

  if (!scenarioForm.value.businessType) {
    formErrors.value.businessType = true
    isValid = false
  } else {
    formErrors.value.businessType = false
  }

  return isValid
}

const handleUploadPreview = (e) => {
  const file = e.file
  const params = new FormData()
  params.append('file', file)
  uploadObject(params)
    .then((res) => {
      if (res.code === 200) {
        scenarioForm.value.iconUrl = res.data
        fileList.value = [
          {
            uid: '-1',
            name: file.name,
            status: 'done',
            url: res.data
          }
        ]
        e.onSuccess(res, file)
      } else {
        e.onError(new Error(res.message || '上传失败'), file)
      }
    })
    .catch((error) => {
      e.onError(error, file)
    })
}

const handleRemove = (file) => {
  fileList.value = fileList.value.filter((item) => item.uid !== file.uid)
  scenarioForm.value.iconUrl = ''
  return true
}

const businessTypeChange = (val) => {
  scenarioForm.value.businessType = val
  formErrors.value.businessType = false
}

const handleAddBusinessType = async () => {
  const name = (newBusinessTypeName.value || '').trim()
  if (!name) {
    message.error('请输入类型名称')
    return
  }
  try {
    const res = await saveBusinessType({ typeName: name, typeTag: 'Simulation' })
    if (res.code === 200) {
      message.success('添加成功')
      newBusinessTypeName.value = ''
      await loadBusinessTypeOptions()
      nextTick(() => {
        if (businessTypeInputRef.value?.focus) businessTypeInputRef.value.focus()
      })
    } else {
      message.error(res.message || '添加失败')
    }
  } catch (err) {
    message.error('添加失败')
  }
}

const handleDeleteBusinessType = async (opt) => {
  if (!opt?.value) return
  try {
    const res = await deleteBusinessType({ businessTypeSig: opt.value })
    if (res.code === 200) {
      message.success('删除成功')
      if (scenarioForm.value.businessType === opt.value) {
        scenarioForm.value.businessType = null
      }
      await loadBusinessTypeOptions()
    } else {
      message.error(res.message || '删除失败')
    }
  } catch (err) {
    message.error('删除失败')
  }
}

const submitScenarioForm = () => {
  if (!validateForm()) {
    message.error('请填写完整信息！')
    return
  }

  submitLoading.value = true
  scenarioForm.value.simulationTag = 1
  saveSysOfSysStep(scenarioForm.value)
    .then((res) => {
      submitLoading.value = false
      if (res.code === 200) {
        message.success('想定新建成功！')
        closeScenarioModal()
        getSimulationList()
      } else {
        message.error(res.message || '新建失败')
      }
    })
    .catch((err) => {
      submitLoading.value = false
      message.error('新建失败：' + err.message)
    })
}

const getEvalSysList = () => {
  getAllEvalSys().then((res) => {
    if (res.code === 200) {
      evalSysList.value = res.data || []
    } else {
      message.error(res.message)
    }
  })
}

const loadBusinessTypeOptions = async () => {
  try {
    const res = await queryBusinessType({ typeTag: 'Simulation' })
    if (res.code === 200) {
      const list = res.data || []
      businessTypeOptions.value = list.map(it => ({
        value: it.typeSig,
        label: it.typeName
      }))
    } else {
      message.error(res.message || '获取装备类型失败')
    }
  } catch (err) {
    message.error('获取装备类型失败')
  }
}

const handleRowSelectionChange = (scenario, type) => {
  if (!scenario || !scenario.simulationSig) {
    message.error('想定信息不完整，无法进入态势页')
    return
  }
  if (scenario.simulationSig === window.to939SimulationSig) {
    const token = sessionStorage.getItem('token')
    const tenantId = sessionStorage.getItem('tenantId')
    const userName = sessionStorage.getItem('userName')
    window.location.href = `${window.toMainUrl}?token=${token}&simulationSig=${scenario.simulationSig}&tenantId=${tenantId}&userName=${userName}`
    return
  }
  store.commit('SET_GEOJSON_DATA', [])
  //进入想定时调用选中想定的接口
  selectSim({
    SmiSig: scenario.simulationSig
  }).then(res => {
    if (res.code === 200) {
      sessionStorage.setItem('navigationSource', 'scenarioCaseList')
      router.push({
        path: '/situationPage',
        query: {
          name: scenario.simulationName,
          simulationSig: scenario.simulationSig,
          startType: 'simulation',
          type,
          simulationStatus: scenario.simulationStatus,
          isMineScenario: scenario.audit ? scenario.audit.createdById === sessionUserId : false,
          simulationTag: scenario.simulationTag
        }
      })
      closeWebsocket()
      store.commit('SET_selectReviewDataId', '')
      store.commit('SET_reviewData', '')
      store.commit('SET_openScenarios', scenario.simulationSig)
    } else {
      message.error(res.message)
    }
  })
}

const copySimlationBySig = (data) => {
  if (!data || !data.simulationSig) return
  copySimulation({
    simulationSig: data.simulationSig
  }).then(res => {
    if (res.code === 200) {
      message.success('复制成功')
      getSimulationList()
    } else {
      message.error(res.message || '复制失败')
    }
  }).catch(err => {
    message.error('复制失败：' + (err.message || '未知错误'))
  })
}

const downloadScenario = ref(false)
const exportLoading = ref(false)
const exportFormState = ref({
  SimulationSigs: '',
  simulationSigType: 'json'
})

const downloadSimlationSig = (data) => {
  downloadScenario.value = true
  exportFormState.value.SimulationSigs = data.simulationSig
}

const requestType = ref(window.requestType === 'unified' ? 'lavic-core' : 'lavic_agent')

const exportOk = () => {
  message.success('正在下载请稍后！')
  exportLoading.value = true
  try {
    const xhr = new XMLHttpRequest()
    const url = `${window.BaseUrl}/${requestType.value}/exportSimulation`
    const data = JSON.stringify({
      exportType: exportFormState.value.simulationSigType,
      simulationSigs: exportFormState.value.SimulationSigs
    })
    xhr.open('post', url)
    xhr.setRequestHeader('Content-Type', 'application/json')
    const token = sessionStorage.getItem('token')
    xhr.setRequestHeader('Authorization', 'admin-Token=' + token)
    xhr.responseType = 'blob'
    xhr.onload = () => {
      if (xhr.status === 200) {
        exportLoading.value = false
        downloadScenario.value = false
        const blob = xhr.response
        let filename = 'agentData.zip'
        const contentDisposition = xhr.getResponseHeader('Content-Disposition')
        const matches = /filename[^;=\n]*=((['"]).*?\2|[^;\n]*)/.exec(contentDisposition)
        if (matches !== null && matches[1]) {
          try {
            filename = decodeURIComponent(matches[1].replace(/['"]/g, ''))
          } catch (e) {
            filename = matches[1].replace(/['"]/g, '')
            console.error('文件名解码失败:', e)
          }
        }
        const a = document.createElement('a')
        const url2 = window.URL.createObjectURL(blob)
        a.href = url2
        a.download = filename
        a.click()
        window.URL.revokeObjectURL(url2)
      } else {
        message.error('下载失败！请重试！')
        exportLoading.value = false
      }
    }
    xhr.send(data)
  } catch (err) {
    console.log(err)
    exportLoading.value = false
    message.error('导出发生错误，请重试！')
  }
}

//获取到列表数据
const getSimulationList = async () => {
  const fetchId = ++lastFetchId
  const params = {
    pageNum: currentPage.value,
    pageSize: pageSize.value,
    simulationName: searchTerm.value,
    simulationTag: 1,
    businessType: selectedType.value,
  }
  if (selectedType.value) {
    params.businessType = selectedType.value
  }
  const res = await getAllSysOfSysStep(params)
  if (fetchId !== lastFetchId) {
    return
  }
  if (res.code === 200) {
    models.value = Array.isArray(res.data?.content) ? res.data.content : []
    total.value = res.data?.totalElements || 0
  }
}

const loadEquipmentTypes = async () => {
  const res = await queryBusinessType({ typeTag: 'Simulation' })
  if (res.code === 200) {
    const list = Array.isArray(res.data) ? res.data : []
    equipmentTypes.value = list.map(it => ({
      value: it.typeSig,
      label: it.typeName
    }))
  }
}

// 生命周期钩子
onMounted(() => {
  getSimulationList()
  loadEquipmentTypes()
  getEvalSysList()
  loadBusinessTypeOptions()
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
      updateContainerWidth();
    }
  });
  
  observer.observe(document.body, {
    childList: true,
    subtree: true,
    attributes: true,
    attributeFilter: ['style', 'class']
  });
  
  // 保存observer引用以便清理
  window._agentModelLayoutObserver = observer;
  
  // 检查系统深色模式
  const darkModeMediaQuery = window.matchMedia('(prefers-color-scheme: dark)')
  isDarkMode.value = darkModeMediaQuery.matches

  // 设置初始主题
  document.documentElement.setAttribute('data-theme', isDarkMode.value ? 'gaea-dark' : 'gaea')

  // 监听系统主题变化
  darkModeMediaQuery.addEventListener('change', e => {
    isDarkMode.value = e.matches
    document.documentElement.setAttribute('data-theme', isDarkMode.value ? 'gaea-dark' : 'gaea')
  })
  getCampList()
})
</script>

<style>

</style>
