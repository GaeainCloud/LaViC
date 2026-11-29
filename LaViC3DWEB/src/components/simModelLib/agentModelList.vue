<template>
  <!-- 模型案例 -->
  <div style="height: 100vh;overflow-y: auto;" class="fade-in flex w-full bg-base-100 px-8">
    <!-- 主要内容区域 -->
    <main class="main-content w-full">
      <!-- 标题 -->
      <!-- <div class="mt-4 mb-6 flex items-center">
        <h1 class="text-2xl font-bold daisy-text-base-content">模型案例</h1>
      </div> -->

      <!-- 筛选区域 -->
      <div class="mb-6 daisy-bg-base-100 p-6 rounded-lg shadow-sm daisy-border mt-6">
        <div class="flex flex-row items-end justify-between">
          <div class="flex flex-wrap gap-4 items-end">
            <div class="w-72">
              <label class="block font-medium daisy-text-base-content">装备类型</label>
              <div class="pt-2">
                <select v-model="selectedType" @change="filterModels" class="daisy-select w-full">
                  <option value="">全部类型</option>
                  <option v-for="type in equipmentTypes" :key="type.value" :value="type.value">{{ type.label }}</option>
                </select>
              </div>
            </div>
            <div class="w-72">
              <label class="block font-medium daisy-text-base-content">搜索智能体</label>
              <div class="pt-2">
                <input type="text" placeholder="搜索智能体名称" v-model="searchTerm" @input="filterModels" class="daisy-input w-full" />
              </div>
            </div>
          </div>
          <div class="flex gap-2">
            <!-- <button class="daisy-btn daisy-btn-outline">
              <i class="fas fa-file-import"></i> 导入
            </button> -->
            <button :disabled="!isAdmin" @click="showAddAgentDialog" class="daisy-btn daisy-btn-primary">
              <i class="fas fa-plus"></i> 新增
            </button>
          </div>
        </div>
      </div>

      <!-- 模型卡片列表 -->
      <div class="grid gap-6 mb-6" :class="gridCols">
        <div v-for="model in models" :key="model.agentKey" class="daisy-card daisy-card-compact daisy-bg-base-100 shadow-md hover:shadow-xl transition-shadow duration-300 w-full max-w-sm daisy-border">
          <!-- 模型预览图 -->
          <figure class="relative">
            <img :src="model.model?.thumbnail?.url || model.modelUrlSymbols?.[0]?.thumbnail || '/img/mineModelImg/city.png'" alt="模型预览" class="w-full h-48 object-cover">
            <div class="absolute top-2 right-2">
              <span class="daisy-badge daisy-badge-soft"
               :class="{
                'daisy-badge-error': model.agentCampName === '红方',
                'daisy-badge-primary': model.agentCampName === '蓝方',
                'daisy-badge-neutral': model.agentCampName === '导调方'
              }">
                {{ model.agentCampName }}
              </span>
            </div>
          </figure>

          <!-- 模型信息 -->
          <div class="daisy-card-body p-4 pt-2">
            <div class="text-lg font-medium" style="max-width: 75%; overflow: hidden; text-overflow: ellipsis; white-space: nowrap;" :title="model.agentName">{{ model.agentName }}</div>
            <!-- <p class="text-sm daisy-text-neutral-content overflow-hidden whitespace-nowrap" :title="model.nameEn">{{ model.nameEn }}</p> -->

            <div class="space-y-2 text-gray-500 mt-2">
              <div class="flex items-center text-sm text-gray-500 gaea-dark:text-gray-400">
                <i class="fas fa-cogs mr-2"></i> 
                类型：
                <span v-if="model.agentType === 'Instagent'" class="daisy-badge daisy-badge-primary daisy-badge-soft">装备智能体</span>
                <span v-else class='daisy-badge daisy-badge-secondary daisy-badge-soft'>场景智能体</span>
              </div>
              <!-- 使用次数 -->
              <div class="flex items-center text-sm text-gray-500 gaea-dark:text-gray-400">
                <i class="fas fa-chart-line mr-2"></i> 
                使用次数：
                <span>{{model.usageCount}}</span>
              </div>
              <div class="flex items-center text-sm daisy-text-neutral-content">
                <i class="fas fa-user mr-2"></i> 
                <span>创建人：{{ model.audit?.createdBy }}</span>
              </div>
              <div class="flex items-center text-sm daisy-text-neutral-content">
                <i class="fas fa-clock mr-2"></i> 
                <span>创建时间：{{ model.audit?.createdOn }}</span>
              </div>
              <div class="flex items-center text-sm daisy-text-neutral-content">
                <i class="fas fa-user-edit mr-2"></i> 
                <span>修改人：{{ model.audit?.updatedBy }}</span>
              </div>
              <div class="flex items-center text-sm daisy-text-neutral-content">
                <i class="fas fa-calendar-alt mr-2"></i> 
                <span>修改时间：{{ model.audit?.updatedOn }}</span>
              </div>
            </div>

            <!-- 操作按钮 -->
            <div class="daisy-card-actions mt-4 flex flex-wrap gap-1">
              <div class="daisy-tooltip" data-tip="修改">
                  <button @click="editAgent(model)" :disabled="!isAdmin" class="daisy-btn daisy-btn-sm daisy-btn-primary daisy-btn-outline">
                      <i class="fas fa-edit"></i>
                  </button>
                </div>
                <div class="daisy-tooltip" data-tip="预览">
                  <button @click="showAgentDetail(model)" class="daisy-btn daisy-btn-sm daisy-btn daisy-btn-outline">
                      <i class="fas fa-eye"></i>
                  </button>
                </div>
                <div class="daisy-tooltip" data-tip="详情">
                  <button @click="handleClickModelInfoDetails(model)" class="daisy-btn daisy-btn-sm daisy-btn daisy-btn-outline">
                      <i class="fas fa-info"></i>
                  </button>
                </div>
                <div class="daisy-tooltip" data-tip="删除">
                  <button @click="handleDeleteAgent(model)" :disabled="!isAdmin" class="daisy-btn daisy-btn-sm daisy-btn-error daisy-btn-outline">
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

    <!-- 详情对话框 -->
    <div v-if="showModal" class="daisy-modal daisy-modal-open">
      <div class="daisy-modal-box max-w-4xl daisy-bg-base-100">
        <h3 class="text-lg font-medium daisy-text-base-content mb-4">{{ modalTitle }}</h3>

        <!-- 标签切换 -->
        <div role="tablist" class="daisy-tabs daisy-tabs-lift mb-4">
          <input type="radio" name="model_tabs" @click="modalType = 'view'" class="daisy-tab" :class="{ 'daisy-tab-active': modalType === 'view' }" aria-label="基本信息" />
          <input type="radio" name="model_tabs" @click="modalType = 'details'" class="daisy-tab" :class="{ 'daisy-tab-active': modalType === 'details' }" aria-label="详细信息" />
        </div>

        <!-- 基本信息 -->
        <div v-if="modalType === 'view'" class="py-4 space-y-4">
          <div class="grid grid-cols-1 md:grid-cols-2 gap-4">
            <div>
              <h4 class="text-sm font-medium text-gray-500 gaea-dark:text-gray-400">中文名称</h4>
              <p class="mt-1 text-sm text-gray-900 gaea-dark:text-gray-200">{{ selectedModel.agentName }}</p>
            </div>
            <div>
              <h4 class="text-sm font-medium text-gray-500 gaea-dark:text-gray-400">英文名称</h4>
              <p class="mt-1 text-sm text-gray-900 gaea-dark:text-gray-200">{{ selectedModel.agentNameI18n }}</p>
            </div>
            <div>
              <h4 class="text-sm font-medium text-gray-500 gaea-dark:text-gray-400">装备类型</h4>
              <p class="mt-1 text-sm text-gray-900 gaea-dark:text-gray-200">{{ selectedModel.agentType }}</p>
            </div>
            <div>
              <h4 class="text-sm font-medium text-gray-500 gaea-dark:text-gray-400">使用次数</h4>
              <p class="mt-1 text-sm text-gray-900 gaea-dark:text-gray-200">{{ selectedModel.usageCount }}</p>
            </div>
            <div>
              <h4 class="text-sm font-medium text-gray-500 gaea-dark:text-gray-400">创建人</h4>
              <p class="mt-1 text-sm text-gray-900 gaea-dark:text-gray-200">{{ selectedModel.audit?.createdBy }}</p>
            </div>
            <div>
              <h4 class="text-sm font-medium text-gray-500 gaea-dark:text-gray-400">创建时间</h4>
              <p class="mt-1 text-sm text-gray-900 gaea-dark:text-gray-200">{{ selectedModel.audit?.createdOn }}</p>
            </div>
            <div>
              <h4 class="text-sm font-medium text-gray-500 gaea-dark:text-gray-400">修改人</h4>
              <p class="mt-1 text-sm text-gray-900 gaea-dark:text-gray-200">{{ selectedModel.audit?.updatedBy }}</p>
            </div>
            <div>
              <h4 class="text-sm font-medium text-gray-500 gaea-dark:text-gray-400">修改时间</h4>
              <p class="mt-1 text-sm text-gray-900 gaea-dark:text-gray-200">{{ selectedModel.audit?.updatedOn }}</p>
            </div>
          </div>
          <div>
            <h4 class="text-sm font-medium text-gray-500 gaea-dark:text-gray-400">预览</h4>
            <img :src="selectedModel.model?.thumbnail?.url || selectedModel.modelUrlSymbols?.[0]?.thumbnail || '/img/mineModelImg/city.png'" alt="模型预览" class="mt-2 w-full h-64 object-cover rounded-lg">
          </div>
        </div>

        <!-- 详细信息 -->
        <div v-if="modalType === 'details'" class="py-4">
          <div class="bg-gray-100 dark:bg-gray-700 p-4 rounded-lg mb-4">
            <h4 class="font-semibold mb-2">功能介绍</h4>
            <p class="text-sm">{{ selectedModel.agentDesc }}</p>
          </div>
          <div class="bg-gray-100 dark:bg-gray-700 p-4 rounded-lg mb-4">
            <h4 class="font-semibold mb-2">使用说明</h4>
            <p class="text-sm whitespace-pre-line">{{ selectedModel.agentUsage }}</p>
          </div>
          <div class="bg-gray-100 dark:bg-gray-700 p-4 rounded-lg">
            <h4 class="font-semibold mb-2">技术参数</h4>
            <div class="overflow-x-auto">
              <table class="daisy-table w-full">
                <thead>
                  <tr>
                    <th>参数名称</th>
                    <th>参数值</th>
                    <th>单位</th>
                  </tr>
                </thead>
                <tbody>
                  <tr v-for="(param, index) in (selectedModel.parameters || [])" :key="index">
                    <td>{{ param.name }}</td>
                    <td>{{ param.value }}</td>
                    <td>{{ param.unit }}</td>
                  </tr>
                </tbody>
              </table>
            </div>
          </div>
        </div>


        <div class="daisy-modal-action">
          <button @click="closeModal" class="daisy-btn daisy-btn-sm daisy-btn-ghost">关闭</button>
          <button v-if="modalType === 'view'" @click="useModel(selectedModel)" class="daisy-btn daisy-btn-sm daisy-btn-primary">使用</button>
        </div>
      </div>
      <div class="daisy-modal-backdrop" @click="closeModal"></div>
    </div>

    <dialog id="delete_confirm_modal" class="daisy-modal">
      <div class="daisy-modal-box">
        <h3 class="text-lg font-bold">确认删除</h3>
        <p class="py-4">您确定要删除该智能体吗？此操作不可撤销。</p>
        <div class="daisy-modal-action">
          <form method="dialog">
            <button class="daisy-btn daisy-btn-sm daisy-btn-outline mr-2" @click="hideDeleteConfirmDialog">取消</button>
            <button class="daisy-btn daisy-btn-sm daisy-btn-error" @click="confirmDelete">删除</button>
          </form>
        </div>
      </div>
    </dialog>
    <dialog id="add_agent_modal" class="daisy-modal">
      <div class="daisy-modal-box max-w-4xl">
        <h3 class="text-lg font-bold">新增智能体</h3>
        <ul class="daisy-steps daisy-steps-horizontal w-full mt-4 mb-6">
          <li class="daisy-step" :class="{'daisy-step-primary': addAgentStep >= 1}">选择类型</li>
          <li class="daisy-step" :class="{'daisy-step-primary': addAgentStep >= 2}">关键信息</li>
          <li class="daisy-step" :class="{'daisy-step-primary': addAgentStep >= 3}">基本信息</li>
          <li class="daisy-step" :class="{'daisy-step-primary': addAgentStep >= 4}">确认创建</li>
        </ul>
        <div v-if="addAgentStep === 1" class="py-4">
          <p class="mb-4">智能体类型</p>
          <div class="flex gap-4">
            <div class="daisy-form-control">
              <label class="daisy-label cursor-pointer justify-start gap-4">
                <input type="radio" v-model="addAgentForm.agentType" value="Instagent" class="daisy-radio daisy-radio-primary" />
                <span class="daisy-label-text">装备智能体</span>
              </label>
            </div>
            <div class="daisy-form-control">
              <label class="daisy-label cursor-pointer justify-start gap-4">
                <input type="radio" v-model="addAgentForm.agentType" value="Scene" class="daisy-radio daisy-radio-primary" />
                <span class="daisy-label-text">场景智能体</span>
              </label>
            </div>
          </div>
          <!-- 装备智能体说明 -->
          <div v-if="addAgentForm.agentType === 'Instagent'" class="mt-6 bg-base-200 p-4 rounded-lg">
            <p class="text-sm text-indent mb-4">
              装备智能体指的是飞机、潜艇、车辆等具备移动能力的实体。在体本系仿真平台中,对这些实体进行细致的建
              模,旨在捕捉其独特的特性。建模内容包括但不限于单装备的通用配置、通信协议、大闭环任务功能、外接实
              装通信内核、数理动力学模型、参数配置、兴趣点、感知范围集合和感知域或、动作、内含路径、行为OODA闭环、约束
              围栏和子级实体等多个方面。
            </p>
            <div class="flex justify-around items-center mt-4">
              <img src="/img/mineModelImg/plain.png" alt="飞机" class="h-30 object-contain" />
              <img src="/img/mineModelImg/Boat.png" alt="船只" class="h-30 object-contain" />
              <img src="/img/mineModelImg/cat.png" alt="车辆" class="h-30 object-contain" />
            </div>
          </div>
          
          <!-- 场景智能体说明 -->
          <div v-else-if="addAgentForm.agentType === 'Scene'" class="mt-6 bg-base-200 p-4 rounded-lg">
            <p class="text-sm text-indent mb-4">
              场景智能体是指某个机场、某片海域、某个城市等不可移动的实体。在体系仿真平台中,场景智能体的建模关
              注其独特特性的细致表达。建模内容包括单装备的通用配置、兴趣点、感知范围集合和感知域、内含路径、行为OODA
              闭环、约束围栏等多个方面。
            </p>
            <div class="flex justify-around items-center mt-4">
              <img src="/img/mineModelImg/sea.png" alt="海域" class="h-30 object-contain" />
              <img src="/img/mineModelImg/city.png" alt="城市" class="h-30 object-contain" />
            </div>
          </div>
        </div>
        <div v-if="addAgentStep === 2" class="py-4">
          <div class="daisy-form-control mb-4">
            <label class="daisy-label">
              <span class="daisy-label-text">智能体关键字 <span class="text-error">*</span></span>
            </label>
            <input type="text" v-model="addAgentForm.agentKeyword" @input="checkKeyword" placeholder="输入关键字(关键字只能输入大小写字母及_)" class="daisy-input daisy-input-bordered w-full" />
          </div>
          <div class="daisy-form-control mb-4 flex justify-start items-center gap-4" v-if="addAgentForm.agentType !== 'Scene'">
            <label class="daisy-label">
              <span class="daisy-label-text">是否自定义上传模型 <span class="text-error">*</span></span>
            </label>
            <label class="daisy-label cursor-pointer justify-start gap-4">
              <input type="radio" v-model="addAgentForm.isCustomModel" value="1" class="daisy-radio daisy-radio-primary" />
              <span class="daisy-label-text">是</span>
            </label>
            <label class="daisy-label cursor-pointer justify-start gap-4">
              <input type="radio" v-model="addAgentForm.isCustomModel" value="0" class="daisy-radio daisy-radio-primary" />
              <span class="daisy-label-text">否</span>
            </label>
          </div>
          <div class="daisy-form-control mb-4 mineDialogAddModel" v-if="addAgentForm.agentType !== 'Scene'">
            <div v-if="addAgentForm.isCustomModel === '0'">
              <label class="daisy-label">
                <span class="daisy-label-text">选择已有仿真模型 <span class="text-error">*</span></span>
              </label>
              <a-select 
                v-model:value="addAgentForm.agentModelKey" 
                placeholder="请选择仿真模型"
                show-search
                :getPopupContainer="triggerNode => triggerNode.parentNode"
                :filter-option="filterSimulationModels"
                class="w-full"
                style="width: 100%;"
              >
                <a-select-option v-for="model in simulationModels" :key="model.agentKey" :value="model.agentKey">
                  {{ model.agentName }}
                </a-select-option>
              </a-select>
            </div>
            <div v-else>
              <CustomUpload 
                ref="customUploadRef"
                :initial-data="uploadData"
                @change="handleUploadChange"
              />
            </div>
          </div>
        </div>
        <div v-if="addAgentStep === 3" class="py-4">
          <div class="daisy-form-control mb-4">
            <label class="daisy-label">
              <span class="daisy-label-text">智能体名称 <span class="text-error">*</span></span>
            </label>
            <input type="text" v-model="addAgentForm.agentName" placeholder="输入智能体名称" class="daisy-input daisy-input-bordered w-full" />
          </div>
          <div class="daisy-form-control mb-4">
            <label class="daisy-label">
              <span class="daisy-label-text">智能体国际化名称 <span class="text-error">*</span></span>
            </label>
            <input type="text" v-model="addAgentForm.agentNameI18n" placeholder="输入国际化名称" class="daisy-input daisy-input-bordered w-full" />
          </div>
          <div class="daisy-form-control mb-4">
            <label class="daisy-label">
              <span class="daisy-label-text">智能体描述</span>
            </label>
            <textarea v-model="addAgentForm.agentDesc" placeholder="输入智能体描述" class="daisy-textarea daisy-textarea-bordered w-full" rows="3"></textarea>
          </div>
          <div class="daisy-form-control mb-4">
            <label class="daisy-label">
              <span class="daisy-label-text">参与方 <span class="text-error">*</span></span>
            </label>
            <select v-model="addAgentForm.agentCamp" class="daisy-select daisy-select-bordered w-full">
              <option value="" disabled>请选择参与方</option>
              <option v-for="camp in campList" :key="camp.campSig" :value="camp.campSig">{{ camp.campName }}</option>
            </select>
          </div>
          <div v-if="addAgentForm.agentType === 'Instagent'" class="daisy-form-control mb-4">
            <label class="daisy-label">
              <span class="daisy-label-text">装备类型 <span class="text-error">*</span></span>
            </label>
            <agentJetds :jetdsList="addAgentForm.agentJetdsCodes" :showAction="false" @changeJetdsCodes="handleChangeJetdsCodes" />
          </div>
        </div>
        <div v-if="addAgentStep === 4" class="py-4">
          <h4 class="font-semibold mb-2">请确认以下信息</h4>
          <div class="bg-gray-100 gaea-dark:bg-gray-700 p-4 rounded-lg mb-4">
            <div class="mb-2"><span class="font-semibold">智能体类型:</span> {{ addAgentForm.agentType === 'Instagent' ? '装备智能体' : '场景智能体' }}</div>
            <div class="mb-2"><span class="font-semibold">关键字:</span> {{ addAgentForm.agentKeyword }}</div>
            <div class="mb-2" v-if="addAgentForm.agentType !== 'Scene' && addAgentForm.isCustomModel === '0'"><span class="font-semibold">仿真模型:</span> {{ getModelName(addAgentForm.agentModelKey) }}</div>
            <div class="mb-2"><span class="font-semibold">智能体名称:</span> {{ addAgentForm.agentName }}</div>
            <div class="mb-2"><span class="font-semibold">国际化名称:</span> {{ addAgentForm.agentNameI18n }}</div>
            <div class="mb-2"><span class="font-semibold">参与方:</span> {{ getParticipantName(addAgentForm.agentCamp) }}</div>
          </div>
        </div>
        <div class="daisy-modal-action">
          <button class="daisy-btn daisy-btn-sm" @click="prevStep" v-if="addAgentStep > 1">上一步</button>
          <button class="daisy-btn daisy-btn-sm daisy-btn-primary" @click="nextStep" v-if="addAgentStep < 4">下一步</button>
          <button class="daisy-btn daisy-btn-sm daisy-btn-primary" @click.prevent="createNewAgent" v-if="addAgentStep === 4">创建</button>
          <button class="daisy-btn daisy-btn-sm daisy-btn-ghost" @click="hideAddAgentDialog">取消</button>
        </div>
      </div>
    </dialog>
  </div>
</template>

<script setup>
import { ref, computed, onMounted } from 'vue'
import DataPagination from '../Common/DataPagination.vue';
import { getAllAgent, deleteAgent, getAllCamp, saveAgent, copyAgentModel, queryBusinessType } from '../../utils/cesium.js'
import { useStore } from 'vuex'
import { useRouter } from 'vue-router'
import { message } from 'ant-design-vue'
import agentJetds from './agentJetds.vue'
import CustomUpload from './CustomUpload.vue'

const store = useStore()
const router = useRouter()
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

// 分页数据
const currentPage = ref(1)
const pageSize = ref(10)
const total = ref(0) // 总条数

// 数据
const equipmentTypes = ref([])
const models = ref([])
let lastFetchId = 0
const deleteTarget = ref(null)
const addAgentStep = ref(1)
const simulationModels = ref([])
const campList = ref([])
const customUploadRef = ref(null)
const uploadData = ref({ thumbnailData: null, mapIconData: null, modelUrlData: null })
const addAgentForm = ref({
  agentType: 'Instagent',
  agentJetdsCodes: [],
  isCustomModel: '0',
  agentKeyword: '',
  agentModelKey: '',
  agentName: '',
  agentNameI18n: '',
  agentDesc: '',
  agentCamp: '',
  thumbnailData: null,
  mapIconData: null,
  modelUrlData: null
})

// 方法
const filterModels = () => {
  currentPage.value = 1
  getAgentList()
}

const changePage = ({ page, pageSize: size }) => {
  currentPage.value = page
  pageSize.value = size
  getAgentList()
}


const editAgent = (agent) => {
  router.push({
    path: '/agentEditPage',
    query: {
      agentKey: agent.agentKey,
      page: 2,
      type: agent.agentType,
      status: 'update',
      simPage: 1
    }
  })
}

const showAgentDetail = (agent) => {
  router.push({
    path: '/agentEditPage',
    query: {
      agentKey: agent.agentKey,
      page: 2,
      type: agent.agentType,
      status: 'detail',
      simPage: 1
    }
  })
}

const handleClickModelInfoDetails = (agent) => {
  sessionStorage.setItem('navigationSource', 'agentModelList')
  router.push({
    path: '/mineModelList_ModelInfoDetails',
    query: {
      agentKey: agent.agentKey,
      agentName: agent.agentName
    }
  })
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
  if (!deleteTarget.value) return
  deleteAgent({ id: deleteTarget.value.agentKey }).then(res => {
    if (res.code === 200) {
      message.success('删除成功！')
      hideDeleteConfirmDialog()
      getAgentList()
    } else {
      message.error(res.message)
    }
  })
}

const showAddAgentDialog = () => {
  addAgentStep.value = 1
  addAgentForm.value = {
    agentType: 'Instagent',
    agentJetdsCodes: [],
    isCustomModel: '0',
    agentKeyword: '',
    agentModelKey: '',
    agentName: '',
    agentNameI18n: '',
    agentDesc: '',
    agentCamp: '',
    thumbnailData: null,
    mapIconData: null,
    modelUrlData: null
  }
  uploadData.value = { thumbnailData: null, mapIconData: null, modelUrlData: null }
  if (!simulationModels.value || simulationModels.value.length === 0) {
    getModelUrlList()
  }
  if (!campList.value || campList.value.length === 0) {
    getCampList()
  }
  document.getElementById('add_agent_modal').showModal()
}

const hideAddAgentDialog = () => {
  document.getElementById('add_agent_modal').close()
  if (customUploadRef.value) {
    customUploadRef.value.clearAll()
  }
}

const filterSimulationModels = (input, option) => {
  if (!input) return true
  const model = simulationModels.value.find(m => m.agentKey === option.value)
  if (!model) return false
  return model.agentName.toLowerCase().indexOf(input.toLowerCase()) >= 0
}

const handleUploadChange = (data) => {
  uploadData.value = data
  addAgentForm.value.thumbnailData = data.thumbnailData
  addAgentForm.value.mapIconData = data.mapIconData
  addAgentForm.value.modelUrlData = data.modelUrlData
}

const handleChangeJetdsCodes = (item) => {
  addAgentForm.value.agentJetdsCodes = item
}

const getModelUrlList = () => {
  getAllAgent({ pageNum: 1, findUserId: '', pageSize: 9999 }).then(res => {
    if (res.code === 200) {
      simulationModels.value = res.data.content || []
      simulationModels.value = simulationModels.value.filter(item => item.agentType === 'Instagent')
    } else {
      message.error(res.message)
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

const getModelName = (modelKey) => {
  if (!modelKey) return '未选择'
  const model = simulationModels.value.find(m => m.agentKey === modelKey)
  return model ? (model.agentName || model.modelName || '未知模型') : '未知模型'
}

const checkKeyword = () => {
  if (!/^[a-zA-Z_]+$/.test(addAgentForm.value.agentKeyword)) {
    addAgentForm.value.agentKeyword = addAgentForm.value.agentKeyword.replace(/[^a-zA-Z_]/g, '')
  }
}

const canProceedToNextStep = computed(() => {
  switch (addAgentStep.value) {
    case 1:
      return addAgentForm.value.agentType
    case 2:
      if (addAgentForm.value.agentType === 'Scene') {
        return addAgentForm.value.agentKeyword
      } else {
        if (!addAgentForm.value.agentKeyword) return false
        if (addAgentForm.value.isCustomModel === '0') {
          return addAgentForm.value.agentModelKey
        } else {
          return uploadData.value.modelUrlData !== null
        }
      }
    case 3:
      return addAgentForm.value.agentName && addAgentForm.value.agentNameI18n && addAgentForm.value.agentCamp && (addAgentForm.value.agentType !== 'Instagent' || (addAgentForm.value.agentJetdsCodes && addAgentForm.value.agentJetdsCodes.length > 0))
    default:
      return true
  }
})

const nextStep = () => {
  if (canProceedToNextStep.value) {
    addAgentStep.value = Math.min(4, addAgentStep.value + 1)
  } else {
    message.error('请完善必填项')
  }
}

const prevStep = () => {
  addAgentStep.value = Math.max(1, addAgentStep.value - 1)
}

const getParticipantName = (agentCamp) => {
  for (const item of campList.value) {
    if (item.campSig === agentCamp) {
      return item.campName
    }
  }
  return ''
}

const copyAgentModelSuccess = (key) => {
  message.success('创建成功！')
  getAgentList()
  hideAddAgentDialog()
  router.push({
    path: '/agentEditPage',
    query: { agentKey: key, page: 2, type: addAgentForm.value.agentType, status: 'update',simPage: 1 }
  })
}

const createNewAgent = () => {
  let data = {
    ...addAgentForm.value,
    freelanceable: false,
    gitLabStore: false,
    locatable: false,
    missionable: false,
    useIb: true,
    operatable: false,
    navigatable: false,
    agentCampName: getParticipantName(addAgentForm.value.agentCamp),
    stopCond: { stopCondType: 1, vicinityDist: 1, loopTimes: 0 }
  }
  if (data.agentJetdsCodes && data.agentJetdsCodes.length > 0) {
    data.agentJetdsCodes.forEach(item => {
      let codeVal = ''
      for (const jetdCode of item.agentJetdsCode) {
        codeVal += jetdCode
      }
      item.agentJetdsCode = codeVal
    })
  }
  if (addAgentForm.value.isCustomModel === '1') {
    data.model = { modelName: addAgentForm.value.agentName, introduction: addAgentForm.value.agentDesc || '', description: { labels: [], previews: [] } }
    if (addAgentForm.value.thumbnailData) {
      data.model.thumbnail = { url: addAgentForm.value.thumbnailData.url, selected: addAgentForm.value.thumbnailData.selected || true, mutexType: addAgentForm.value.thumbnailData.mutexType, fileSize: addAgentForm.value.thumbnailData.fileSize, bucket: addAgentForm.value.thumbnailData.bucket, ossSig: addAgentForm.value.thumbnailData.ossSig }
    }
    if (addAgentForm.value.mapIconData) {
      data.model.mapIconUrl = { url: addAgentForm.value.mapIconData.url, selected: addAgentForm.value.mapIconData.selected || true, mutexType: addAgentForm.value.mapIconData.mutexType, fileSize: addAgentForm.value.mapIconData.fileSize, bucket: addAgentForm.value.mapIconData.bucket, ossSig: addAgentForm.value.mapIconData.ossSig }
    }
    if (addAgentForm.value.modelUrlData) {
      data.model.dimModelUrls = [{ url: addAgentForm.value.modelUrlData.url, selected: addAgentForm.value.modelUrlData.selected || true, mutexType: addAgentForm.value.modelUrlData.mutexType, fileSize: addAgentForm.value.modelUrlData.fileSize, bucket: addAgentForm.value.modelUrlData.bucket, ossSig: addAgentForm.value.modelUrlData.ossSig }]
    }
  }
  data.agentTag = 1
  saveAgent(data).then(res => {
    if (res.code === 200) {
      if (addAgentForm.value.agentType === 'Instagent') {
        if (addAgentForm.value.isCustomModel === '0') {
          copyAgentModel({ agentKey: res.data, agentModelKey: addAgentForm.value.agentModelKey }).then(copyRes => {
            if (copyRes.code === 200) {
              copyAgentModelSuccess(res.data)
            } else {
              message.error(copyRes.message)
            }
          })
        } else {
          copyAgentModelSuccess(res.data)
        }
      } else {
        copyAgentModelSuccess(res.data)
      }
    } else {
      message.error(res.message)
    }
  })
}
//关闭弹窗
const closeModal = () => {
  showModal.value = false
}

//获取到列表数据
const getAgentList = async () => {
  const fetchId = ++lastFetchId
  const params = {
    pageNum: currentPage.value,
    pageSize: pageSize.value,
    agentKwd: searchTerm.value,
    agentTag: 1
  }
  if (selectedType.value) {
    params.businessType = selectedType.value
  }
  const res = await getAllAgent(params)
  if (fetchId !== lastFetchId) {
    return
  }
  if (res.code === 200) {
    models.value = Array.isArray(res.data?.content) ? res.data.content : []
    total.value = res.data?.totalElements || 0
  }
}

const loadEquipmentTypes = async () => {
  const res = await queryBusinessType({ typeTag: 'Agent' })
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
  getAgentList()
  loadEquipmentTypes()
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
