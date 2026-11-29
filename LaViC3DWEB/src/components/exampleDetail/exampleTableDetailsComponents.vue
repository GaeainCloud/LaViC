<template>
    <div class="instance-detail-container">
        <h3 class="text-xl font-bold mb-4">{{ exampleData.agentName || '实例详情' }}</h3>
        <div class="daisy-tabs daisy-tabs-lift shadow-sm mt-4">
            <!-- 基本信息标签 -->
            <input type="radio" class="daisy-tab" aria-label="基本信息" :checked="editInstanceTabs === '1'" @click="editInstanceTabs = '1'" />
            <div class="daisy-tab-content daisy-bg-base-100 daisy-border-base-300 p-6">
                <div class="mt-4">
                    <div class="daisy-form-control mb-4">
                        <label class="daisy-label">
                            <span class="daisy-label-text">实例名称</span>
                        </label>
                        <input type="text" v-model="exampleData.agentName" class="daisy-input daisy-input-bordered w-full" />
                    </div>
                    <div class="daisy-form-control mb-4">
                        <label class="daisy-label">
                            <span class="daisy-label-text">参与方</span>
                        </label>
                        <a-select v-model:value="exampleData.agentCamp" :getPopupContainer="triggerNode => triggerNode.parentNode" class="w-full" size="large">
                            <a-select-option v-for="(item) in selectcampList" :key="item.campSig" :value="item.campSig">
                                <div style="display:flex;align-items: center;">
                                    <img style="width:1rem;margin-right: 10px;" :src="item.campIcon" />
                                    <span>{{ item.campName }}</span>
                                </div>
                            </a-select-option>
                        </a-select>
                    </div>
                    <div class="daisy-form-control mb-4">
                        <label class="daisy-label">
                            <span class="daisy-label-text">装备分类</span>
                        </label>
                        <agentJetds :jetdsList="editAgentJetdsCodes" :axnList="jetdsAxnList" :showAction="true" />
                    </div>
                    <div class="daisy-form-control mb-4">
                        <label class="daisy-label">
                            <span class="daisy-label-text">实例描述</span>
                        </label>
                        <textarea type="text" v-model="exampleData.agentDesc" class="daisy-textarea daisy-textarea-bordered w-full" />
                    </div>
                    <div class="text-center mt-6">
                        <button class="daisy-btn daisy-btn-primary" @click="handleEditInstance()">确认</button>
                    </div>
                </div>
            </div>

            <!-- 编辑条令标签 -->
            <input type="radio" class="daisy-tab" aria-label="编辑条令" :checked="editInstanceTabs === '2'" @click="editInstanceTabs = '2'" />
            <div class="daisy-tab-content daisy-bg-base-100 daisy-border-base-300 p-6">
          <!-- 编辑条令标签页 -->
          <div class="mt-4">
            <div v-for="itemDoc in doctrineFormData" :key="itemDoc.doctSignature" class="mb-4">
              <div class="daisy-collapse daisy-collapse-arrow border border-gray-200">
                <input type="checkbox" :checked="checkDoct === itemDoc.doctSignature"
                  @change="checkDoct = itemDoc.doctSignature" />
                <div class="daisy-collapse-title font-medium">
                  {{ itemDoc.doctName }}
                </div>
                <div class="daisy-collapse-content">
                  <div class="daisy-form-control mb-4">
                    <label class="daisy-label">
                      <span class="daisy-label-text">条令关键字</span>
                    </label>
                    <input type="text" v-model="itemDoc.doctKeyword" class="daisy-input daisy-input-bordered w-full" />
                  </div>
                  <div class="daisy-form-control mb-4">
                    <label class="daisy-label">
                      <span class="daisy-label-text">条令名称</span>
                    </label>
                    <input type="text" v-model="itemDoc.doctName" class="daisy-input daisy-input-bordered w-full" />
                  </div>
                  <div class="daisy-form-control mb-4">
                    <label class="daisy-label">
                      <span class="daisy-label-text">条令名称国际化</span>
                    </label>
                    <input type="text" v-model="itemDoc.doctNameI18n" class="daisy-input daisy-input-bordered w-full" />
                  </div>
                  <div class="daisy-form-control mb-4">
                    <label class="daisy-label">
                      <span class="daisy-label-text">条令距离条件下限</span>
                    </label>
                    <input type="text" v-model="itemDoc.doctRangeCondition.rangeLowerLimit"
                      class="daisy-input daisy-input-bordered w-full" />
                  </div>
                  <div class="daisy-form-control mb-4">
                    <label class="daisy-label">
                      <span class="daisy-label-text">条令距离条件上限</span>
                    </label>
                    <input type="text" v-model="itemDoc.doctRangeCondition.rangeHigherLimit"
                      class="daisy-input daisy-input-bordered w-full" />
                  </div>
                  <div class="daisy-form-control mb-4">
                    <label class="daisy-label">
                      <span class="daisy-label-text">国际化数据块</span>
                    </label>
                    <input type="text" v-model="itemDoc.i18n" class="daisy-input daisy-input-bordered w-full" />
                  </div>
                  
                  <!-- 条令动作列表 -->
                  <div class="daisy-form-control mb-4">
                    <label class="daisy-label">
                      <span class="daisy-label-text">条令动作列表</span>
                    </label>
                    <div class="flex justify-between items-start">
                      <div class="w-[95%]">
                        <div v-for="(item, index) in itemDoc.doctActions" :key="index"
                          class="mb-4 p-3 daisy-bg-base-300 rounded-lg" :class="{ 'mt-4': index > 0 }">
                          <div class="grid grid-cols-3 gap-2">
                            <div>
                              <a-select v-model:value="item.handlingAgentFileters" :getPopupContainer="triggerNode => triggerNode.parentNode" class="daisy-select-bordered w-full" size="large" mode="multiple" @focus="getJetdSelect">
                                <a-select-option v-for="axnItem in agentJetdsCodes" :key="normalizeJetdCode(axnItem.agentJetdsCode)"
                                  :value="normalizeJetdCode(axnItem.agentJetdsCode)">
                                  {{ normalizeJetdCode(axnItem.agentJetdsCode) + '(' + axnItem.posDesc + axnItem.typeDesc + axnItem.usageDesc +')' }} 
                                </a-select-option>
                              </a-select>
                            </div>
                            <div>
                              <input type="text" v-model="item.handlingAgentSelectorVer"
                                class="daisy-input daisy-input-bordered w-full" placeholder="请输入逻辑的版本" />
                            </div>
                            <div>
                              <a-select v-model:value="item.handlingAgentSelector" multiple :getPopupContainer="triggerNode => triggerNode.parentNode" class="daisy-select-bordered w-full" size="large">
                                <a-select-option v-for="varItem in lingAgentList" :key="varItem.value" :value="varItem.value">
                                  {{ varItem.name }}
                                </a-select-option>
                              </a-select>
                            </div>
                          </div>

                          <!-- 动作关键字区域 -->
                          <div class="mt-4">
                            <div class="daisy-collapse  daisy-collapse-arrow border border-gray-200">
                              <input type="checkbox" :checked="activeKey === '1'"
                                @change="activeKey = activeKey === '1' ? '' : '1'" />
                              <div class="daisy-collapse-title font-medium">
                                动作关键字
                              </div>
                              <div class="daisy-collapse-content">
                                <div v-for="(varActionItem, actionIndex) in item.handlingAgentActions" :key="actionIndex"
                                  class="grid grid-cols-5 gap-2 mt-2">
                                  <div>
                                    <a-select v-model:value="varActionItem.subject" :getPopupContainer="triggerNode => triggerNode.parentNode" class="daisy-select-bordered w-full" size="large">
                                      <a-select-option v-for="axnItem in axnstList" :key="axnItem.value" :value="axnItem.value">
                                        {{ axnItem.name }}
                                      </a-select-option>
                                    </a-select>
                                  </div>
                                  <div>
                                    <a-select v-model:value="varActionItem.keyword" :getPopupContainer="triggerNode => triggerNode.parentNode" class="daisy-select-bordered w-full" size="large" @focus="getJetdAxnList(item, varActionItem.subject)">
                                      <a-select-option v-for="axnItem in selectJetdsAxns" :key="axnItem" :value="axnItem">
                                        {{ axnItem }}
                                      </a-select-option>
                                    </a-select>
                                  </div>
                                  <div>
                                    <input type="text" v-model="varActionItem.timeOffset"
                                      class="daisy-input daisy-input-bordered w-full" placeholder="请输入触发时间的偏移量" />
                                  </div>
                                  <div>
                                    <textarea v-model="varActionItem.inputVar"
                                      class="daisy-textarea daisy-textarea-bordered w-full" placeholder="请输入参数"></textarea>
                                  </div>
                                  <div>
                                    <button @click="deleteNewdoctTargetCgntv(item.handlingAgentActions, actionIndex)"
                                      class="daisy-btn daisy-btn-circle daisy-btn-error">
                                      <i class="fas fa-times"></i>
                                    </button>
                                  </div>
                                </div>
                                <div class="text-center mt-2">
                                  <button @click="addNewdoctTargetCgntv(item.handlingAgentActions, 3)"
                                    class="daisy-btn daisy-btn-circle">
                                    <i class="fas fa-plus"></i>
                                  </button>
                                </div>
                              </div>
                            </div>
                          </div>
                        </div>
                      </div>
                      <button @click="addNewdoctTargetCgntv(itemDoc.doctActions, 1)" class="daisy-btn daisy-btn-circle">
                        <i class="fas fa-plus"></i>
                      </button>
                    </div>
                  </div>

                  <!-- 目标识别电磁特征识别插件 -->
                  <div class="daisy-form-control mb-4">
                    <label class="daisy-label">
                      <span class="daisy-label-text">目标识别电磁特征识别插件</span>
                    </label>
                    <a-select v-model:value="itemDoc.doctTargetCgntvEMSigFeats" :getPopupContainer="triggerNode => triggerNode.parentNode" class="daisy-select-bordered w-full" size="large" mode="tags" @focus="EMSigFocus">
                      <a-select-option v-for="(item, index) in doctTargetCgntvEMSigFeatsDataList" :key="index" :value="item.value">
                        {{ item.label }}
                      </a-select-option>
                    </a-select>
                  </div>

                  <!-- 目标识别IFF敌我识别 -->
                  <div class="daisy-form-control mb-4">
                    <label class="daisy-label">
                      <span class="daisy-label-text">目标识别IFF敌我识别</span>
                    </label>
                    <a-select v-model:value="itemDoc.doctTargetCgntvIFFs" :getPopupContainer="triggerNode => triggerNode.parentNode" class="daisy-select-bordered w-full" size="large" mode="tags" @focus="IFFigFocus">
                      <a-select-option v-for="(item, index) in doctTargetCgntvIFFsDataList" :key="index" :value="item.value">
                        {{ item.label }}
                      </a-select-option>
                    </a-select>
                  </div>

                  <!-- 目标识别机械波特征识别插件 -->
                  <div class="daisy-form-control mb-4">
                    <label class="daisy-label">
                      <span class="daisy-label-text">目标识别机械波特征识别插件</span>
                    </label>
                    <a-select v-model:value="itemDoc.doctTargetCgntvSWSigFeats" :getPopupContainer="triggerNode => triggerNode.parentNode" class="daisy-select-bordered w-full" size="large" mode="tags" @focus="SWSigigFocus">
                      <a-select-option v-for="(item, index) in doctTargetCgntvSWSigFeatsDataList" :key="index" :value="item.value">
                        {{ item.label }}
                      </a-select-option>
                    </a-select>
                  </div>

                  <!-- 条令时间条件 -->
                  <div class="daisy-form-control mb-4">
                    <label class="daisy-label">
                      <span class="daisy-label-text">条令时间条件</span>
                    </label>
                    <div class="flex justify-between items-start">
                      <div class="w-[95%]">
                        <div v-for="(item, index) in itemDoc.doctTimeCondition" :key="index" class="flex gap-2 items-center"
                          :class="{ 'mt-2': index > 0 }">
                          <input type="text" v-model="itemDoc.doctTimeCondition[index]"
                            class="daisy-input daisy-input-bordered w-full" />
                          <button @click="deleteNewdoctTargetCgntv(itemDoc.doctTimeCondition, index)"
                            class="daisy-btn daisy-btn-circle daisy-btn-error">
                            <i class="fas fa-times"></i>
                          </button>
                        </div>
                      </div>
                      <button @click="addNewdoctTargetCgntv(itemDoc.doctTimeCondition, 2)"
                        class="daisy-btn daisy-btn-circle">
                        <i class="fas fa-plus"></i>
                      </button>
                    </div>
                  </div>

                  <!-- 条令距离条件判断表达式 -->
                  <div class="daisy-form-control mb-4">
                    <label class="daisy-label">
                      <span class="daisy-label-text">条令距离条件判断表达式</span>
                    </label>
                    <input type="text" v-model="itemDoc.doctRangeCondition.rangeExpression"
                      class="daisy-input daisy-input-bordered w-full" />
                  </div>

                  <div class="text-center mt-4">
                    <button class="daisy-btn daisy-btn-primary" @click="submitDoctData(itemDoc)">确认</button>
                  </div>
                </div>
              </div>
            </div>
          </div>
        </div>

            <!-- 编辑动力学标签 -->
            <input type="radio" class="daisy-tab" aria-label="编辑动力学" :checked="editInstanceTabs === '3'" @click="editInstanceTabs = '3'" />
            <div class="daisy-tab-content daisy-bg-base-100 daisy-border-base-300 p-6">
            <!-- 编辑动力学标签页 -->
            <div class="mt-4">
                <div v-for="(item, itemIndex) in dynamicList" :key="`dynamic-${itemIndex}`">
                <div class="daisy-collapse daisy-collapse-arrow border border-gray-200 mb-4">
                    <input type="checkbox" :checked="checkDynamicType === item.id" 
                    @change="checkDynamicType = checkDynamicType === item.id ? '' : item.id" />
                    <div class="daisy-collapse-title daisy-font-semibold">
                    {{ item.dynaicName }}
                    </div>
                    <div class="daisy-collapse-content daisy-text-sm">
                    <dynamicsPage v-for="(dynaData, index) in item.data" :key="`dynamic-${itemIndex}-${index}`" :dynamicsData="dynaData">
                    </dynamicsPage>
                    </div>
                </div>
                </div>
                <div class="text-center mt-4">
                <button class="daisy-btn daisy-btn-primary" @click="handleSubmitDynamic()">确认</button>
                </div>
            </div>
            </div>
        </div>
    </div>
</template>

<script setup>
import { ref, watch, onMounted, computed } from 'vue'
import { message } from 'ant-design-vue'
import { 
    updateInst, 
    updateDoctrineFromInst, 
    getAgentById, 
    getJetdsCodeByCamp,
    getAllCamp,
    getAllInstallPosition,
    getAllEquipType,
    getAllEquipUsage,
    getActionByCampAndJetd,
    getPluginByType
} from '../../utils/cesium'
import dynamicsPage from "../dynamic/dynamicsPage.vue";
import agentJetds from "../simModelLib/agentManage/agentJetds.vue";

// 定义 props
const props = defineProps({
    // 实例ID或实例数据
    instanceId: {
        type: String,
        default: ''
    },
    instanceData: {
        type: Object,
        default: () => ({})
    }
})

// 定义 emits
const emit = defineEmits(['update-instance', 'close'])

// 当前选中的标签页
const editInstanceTabs = ref('1')

// 实例基本数据
const exampleData = ref({
    agentName: '',
    instanceName: '',
    agentDesc: '',
    agentId: '',
    agentCamp: '',
    agentJetdsCodes: []
})

// 条令数据
const doctrineFormData = ref([])
const checkDoct = ref('')

// 动力学数据
const dynamicList = ref([])
const checkDynamicType = ref('')

// 动力学类型映射表
const DYNAMICS_TYPE_MAP = {
  missionableDynamics: { name: '任务动力学', id: 'taskDynamics' },
  locatableDynamics: { name: '位置动力学', id: 'positionDynamics' },
  navigatableDynamics: { name: '制导动力学', id: 'guidanceDynamics' },
  freelanceableDynamics: { name: '抛体动力学', id: 'projectileDynamics' }
}

// 装备分类相关数据
const agentJetdsCodes = ref([])
const editAgentJetdsCodes = ref([])
const instPostiion = ref([])
const instEnqutype = ref([])
const instEnquUsage = ref([])
const selectJetdsAxns = ref([])
const selectcampList = ref([])
const activeKey = ref('')
const axnstList = ref([
  {
    value: '$$Self',
    name: '$$Self'
  },
  {
    value: '$$SelectedAgentId',
    name: '$$SelectedAgentId'
  }
])
const lingAgentList = ref([{
  name: 'RandomAvailableSelect',
  value: 'RandomAvailableSelect',
}])

// 插件相关数据
const doctTargetCgntvEMSigFeatsDataList = ref([])
const doctTargetCgntvIFFsDataList = ref([])
const doctTargetCgntvSWSigFeatsDataList = ref([])

// 当前实例的完整数据
const agentData = ref({
  agentName: '',
  instanceName: '',
  agentDesc: '',
  agentId: '',
  agentKey: '',
  agentCamp: '',
  doctrines: [],
  agentJetdsCodes: [],
  missionableDynamics: [],
  locatableDynamics: [],
  navigatableDynamics: [],
  freelanceableDynamics: []
})

const normalizeJetdCode = (code) => {
  if (Array.isArray(code)) return code.join('')
  if (typeof code === 'string') return code.replace(/\//g, '')
  return ''
}

const toJetdCodePath = (code) => {
  if (Array.isArray(code)) return [...code]
  if (typeof code === 'string') {
    if (code.includes('/')) return code.split('/').filter(Boolean)
    return code.split('')
  }
  return []
}

const dedupeJetdCodes = (list = []) => (
  list.filter((item, index, self) => (
    index === self.findIndex((target) => (
      normalizeJetdCode(target.agentJetdsCode) === normalizeJetdCode(item.agentJetdsCode)
    ))
  ))
)

const createEmptyJetdItem = () => ({
  agentJetdsCode: [],
  agentJetdsCodeEx: '',
  relatedActions: []
})

const ensureDefaultJetdRow = (list = []) => (
  list.length > 0 ? list : [createEmptyJetdItem()]
)

const formatJetdCodesForSubmit = (list = []) => (
  list
    .map((item) => ({
      ...item,
      agentJetdsCode: normalizeJetdCode(item.agentJetdsCode)
    }))
    .filter((item) => item.agentJetdsCode)
)

const replaceRefArray = (targetRef, nextList = []) => {
  targetRef.value.splice(0, targetRef.value.length, ...nextList)
}

const formatDynamicsForBackend = (dynamicsArray) => {
  if (!dynamicsArray || !Array.isArray(dynamicsArray)) return []
  return dynamicsArray.map(dynamicItem => {
    const newItem = JSON.parse(JSON.stringify(dynamicItem))
    if (typeof newItem.dynSettings === 'string') {
      try {
        newItem.dynSettings = JSON.parse(newItem.dynSettings)
      } catch (e) {
        console.error('Failed to parse dynSettings:', e)
      }
    }
    if (newItem.dynSettings && typeof newItem.dynSettings.pluginDefaultSettings !== 'string') {
      newItem.dynSettings.pluginDefaultSettings = JSON.stringify(newItem.dynSettings.pluginDefaultSettings)
    }
    return newItem
  })
}

const jetdsAxnList = computed(() => ({
  children: (agentData.value?.axns || []).map((axn, index) => ({
    key: axn.axnKey || `${index}`,
    title: axn.axnName || axn.axnKeyword || '',
    parameters: {
      axnKeyword: axn.axnKeyword || ''
    }
  })).filter((item) => item.parameters.axnKeyword)
}))

const getMessageContainer = () => (
  document.querySelector('#instance_edit_modal .daisy-modal-box') || document.body
)

const ensurePopupMessageConfig = () => {
  message.config({
    top: '16px',
    getContainer: getMessageContainer
  })
}

const getCampList = () => {
  getAllCamp().then(res => {
    if (res.code === 200) {
      selectcampList.value = res.data
    } else {
      message.error(res.message)
    }
  })
}

// 加载实例详情
const loadInstanceDetail = () => {
  if (props.instanceData && Object.keys(props.instanceData).length > 0) {
    // 更新完整的实例数据
    agentData.value = {
      ...props.instanceData,
      agentJetdsCodes: props.instanceData.agentJetdsCodes || []
    }

    // 更新基本信息显示
    exampleData.value = {
      agentName: props.instanceData.agentName || props.instanceData.instanceName || '',
      instanceName: props.instanceData.instanceName || '',
      agentDesc: props.instanceData.agentDesc || '',
      agentId: props.instanceData.agentId || '',
      agentCamp: props.instanceData.agentCamp || '',
      agentJetdsCodes: props.instanceData.agentJetdsCodes || []
    }

    // 加载条令数据
    doctrineFormData.value = props.instanceData.doctrines || []

    // 处理各类动力学数据
    dynamicList.value = []
    Object.entries(DYNAMICS_TYPE_MAP).forEach(([key, value]) => {
      if (props.instanceData[key]?.length > 0) {
        dynamicList.value.push({
          dynaicName: value.name,
          id: value.id,
          data: props.instanceData[key]
        })
      }
    })

    // 设置装备分类：基本信息编辑列表（级联路径）与条令选择列表（字符串编码）
    const editJetds = ensureDefaultJetdRow(
      dedupeJetdCodes(props.instanceData.agentJetdsCodes || []).map((jetd) => ({
        ...jetd,
        agentJetdsCode: toJetdCodePath(jetd.agentJetdsCode)
      }))
    )
    replaceRefArray(editAgentJetdsCodes, editJetds)

    const doctrineJetds = dedupeJetdCodes(props.instanceData.agentJetdsCodes || []).map((jetd) => ({
      ...jetd,
      agentJetdsCode: normalizeJetdCode(jetd.agentJetdsCode)
    }))
    replaceRefArray(agentJetdsCodes, doctrineJetds)

    // 获取子级装备分类
    getChildJetd()

    // 初始化装备与参与方数据
    getAllInstall()
    getCampList()

    // 初始化插件数据
    EMSigFocus()
    IFFigFocus()
    SWSigigFocus()
  } else if (props.instanceId) {
    // 如果只传递了ID，需要调用API获取详情
    fetchInstanceDetail(props.instanceId)
  }
}

// 获取实例详情的API调用
const fetchInstanceDetail = async (instanceId) => {
    try {
        // 这里应该调用实际的API来获取实例详情
        // const response = await getInstanceDetail(instanceId)
        // 暂时使用模拟数据
        console.log('获取实例详情:', instanceId)
        
        // 模拟加载数据
        exampleData.value = {
            agentName: '示例实例名称',
            instanceName: '示例实例名称',
            agentDesc: '示例实例描述',
            agentId: instanceId,
            agentCamp: '',
            agentJetdsCodes: []
        }
        
        // 模拟条令数据
        doctrineFormData.value = []
        
        // 模拟动力学数据  
        dynamicList.value = []
        replaceRefArray(editAgentJetdsCodes, ensureDefaultJetdRow([]))
        replaceRefArray(agentJetdsCodes, [])
        
    } catch (error) {
        console.error('获取实例详情失败:', error)
        message.error('获取实例详情失败')
    }
}

// 处理基本信息编辑
const handleEditInstance = () => {
    ensurePopupMessageConfig()
    agentData.value.agentName = exampleData.value.agentName
    agentData.value.instanceName = exampleData.value.instanceName || exampleData.value.agentName
    agentData.value.agentDesc = exampleData.value.agentDesc
    agentData.value.agentCamp = exampleData.value.agentCamp
    agentData.value.agentJetdsCodes = formatJetdCodesForSubmit(editAgentJetdsCodes.value)
    exampleData.value.agentJetdsCodes = agentData.value.agentJetdsCodes

    // 格式化动力学数据
    agentData.value.missionableDynamics = formatDynamicsForBackend(agentData.value.missionableDynamics)
    agentData.value.locatableDynamics = formatDynamicsForBackend(agentData.value.locatableDynamics)
    agentData.value.navigatableDynamics = formatDynamicsForBackend(agentData.value.navigatableDynamics)
    agentData.value.freelanceableDynamics = formatDynamicsForBackend(agentData.value.freelanceableDynamics)

    updateInst(agentData.value).then(res => {
        if (res.code === 200) {
            message.success('基本信息保存成功')
            emit('update-instance', {
                type: 'basic',
                data: agentData.value
            })
        } else {
            message.error(res.message)
        }
    })
}

// 处理条令数据提交
const submitDoctData = (itemDoc) => {
    ensurePopupMessageConfig()
    let data = itemDoc
    data.agentId = agentData.value.agentId
    data.i18n = {}
    data.agentKey = agentData.value.agentKey
    
    updateDoctrineFromInst(data).then(res => {
        if (res.code === 200) {
            message.success('修改成功！')
            // 触发更新事件
            emit('update-instance', {
                type: 'doctrine',
                data: data
            })
        } else {
            message.error(res.message)
        }
    })
}

// 处理动力学数据提交
const handleSubmitDynamic = () => {
    ensurePopupMessageConfig()
    // 循环 dynamicList.value，根据不同的id来替换agentData.value中对应的数组数据
  for (const item of dynamicList.value) {
    const processedData = formatDynamicsForBackend(item.data)
    if (item.id === 'taskDynamics') {
      agentData.value.missionableDynamics = processedData
    } else if (item.id === 'positionDynamics') {
      agentData.value.locatableDynamics = processedData
    } else if (item.id === 'guidanceDynamics') {
      agentData.value.navigatableDynamics = processedData
    } else if (item.id === 'projectileDynamics') {
      agentData.value.freelanceableDynamics = processedData
    }
  }
    
    updateInst(agentData.value).then(res => {
        if (res.code === 200) {
            message.success('修改成功！')
            // 触发更新事件
            emit('update-instance', {
                type: 'dynamic',
                data: agentData.value
            })
        } else {
            message.error(res.message)
        }
    })
}

// 监听props变化
watch(() => [props.instanceId, props.instanceData], () => {
    loadInstanceDetail()
}, { immediate: true, deep: true })

/**
 * 获取子级实体的装备分类
 * 包括通过阵营获取和递归获取子实体的装备分类
 */
const getChildJetd = async () => {
    try {
        if (!agentData.value.agentCamp || !agentData.value.agentKey) return
        
        // 获取阵营相关的装备分类
        const campRes = await getJetdsCodeByCamp({ campKey: agentData.value.agentCamp })
        if (campRes.code === 200) {
            // 添加不重复的装备分类
            campRes.data.forEach(item => {
                const isDuplicate = agentJetdsCodes.value.some(
                    code => normalizeJetdCode(code.agentJetdsCode) === normalizeJetdCode(item.agentJetdsCode)
                )
                if (!isDuplicate) {
                    agentJetdsCodes.value.push(item)
                }
            })
        }

        // 获取当前实体详情
        const agentRes = await getAgentById({ id: agentData.value.agentKey })
        if (agentRes.code === 200 && agentRes.data.subagents.length > 0) {
            await fetchSubagents(agentRes.data.subagents)
        }
    } catch (error) {
        console.log(error, '获取装备分类失败')
        message.error('获取装备分类失败')
    }
}

/**
 * 递归获取子级实体的装备分类
 * @param {Array} subagents - 子实体数组
 */
const fetchSubagents = async (subagents) => {
    if (!subagents?.length) return
    for (const agent of subagents) {
        try {
            const res = await getAgentById({ id: agent.agentChild })
            if (res.code === 200) {
                // 添加不重复的装备分类
                res.data.agentJetdsCodes.forEach(code => {
                    const isDuplicate = agentJetdsCodes.value.some(
                        item => normalizeJetdCode(item.agentJetdsCode) === normalizeJetdCode(code.agentJetdsCode)
                    )
                    if (!isDuplicate) {
                        agentJetdsCodes.value.push(code)
                    }
                })
                // 递归处理子实体
                if (res.data.subagents?.length) {
                    await fetchSubagents(res.data.subagents)
                }
            }
        } catch (error) {
            console.log(error)
            message.error(`获取子实体(${agent.agentChild})失败`)
        }
    }
}

// 获取到安装位置的数据
const getAllInstall = () => {
    getAllInstallPosition({
        pageNum: 1,
        pageSize: 9999,
    }).then(res => {
        if (res.code === 200) {
            instPostiion.value = res.data.content
            getAllEquipTypeData()
        } else {
            message.error(res.message)
        }
    })
}

// 获取到装备类型
const getAllEquipTypeData = () => {
    getAllEquipType({
        pageNum: 1,
        pageSize: 9999,
    }).then(res => {
        if (res.code === 200) {
            instEnqutype.value = res.data.content
            getAllEquipUsageData()
        } else {
            message.error(res.message)
        }
    })
}

// 获取到装备用途
const getAllEquipUsageData = () => {
    getAllEquipUsage({
        pageNum: 1,
        pageSize: 9999,
    }).then(res => {
        if (res.code === 200) {
            instEnquUsage.value = res.data.content
        } else {
            message.error(res.message)
        }
    })
}

// 选择装备分类获取焦点时，获取到要选择的装备分类数组
const getJetdSelect = () => {
  for (const iterator of agentJetdsCodes.value) {
    let typeData = normalizeJetdCode(iterator.agentJetdsCode).split('')
    for (const item of instPostiion.value) {
      if (typeData[0] === item.code) {
        iterator.posDesc = item.description
        break
      }
    }
    for (const item of instEnqutype.value) {
      if (typeData[1] === item.code) {
        iterator.typeDesc = item.description
        break
      }
    }
    for (const item of instEnquUsage.value) {
      if (typeData[2] === item.code) {
        iterator.usageDesc = item.description
        break
      }
    }
  }
}

// 点击向数组添加一条新数据
const addNewdoctTargetCgntv = (list, type) => {
  if (type === 2) {
    list.push('')
  } else if (type === 1) {
    list.push({
      handlingAgentFileters: [],
      handlingAgentSelectorVer: '',
      handlingAgentSelector: [],
      handlingAgentActions: []
    })
  } else if (type === 3) {
    list.push({
      subject: null,
      keyword: '',
      timeOffset: 0,
      inputVar: ''
    })
  }
}

// 点击删除一条数据
const deleteNewdoctTargetCgntv = (list, index) => {
  list.splice(index, 1)
}

const getPluginListFromResponse = (res) => {
  if (Array.isArray(res?.data)) return res.data
  if (Array.isArray(res?.data?.content)) return res.data.content
  return []
}

// 获取到目标识别电磁特征识别插件的数组
const EMSigFocus = () => {
    getPluginByType({ pluginType: 'cognitivecluster' }).then(res => {
        if (res.code === 200) {
            const pluginList = getPluginListFromResponse(res)
            doctTargetCgntvEMSigFeatsDataList.value = pluginList
                .filter(e => e.pluginName.includes('emsigf'))
                .map(e => ({
                    value: e.pluginName,
                    label: e.pluginName,
                    data: e.pluginSettings
                }));
        }
    });
};

// 获取到敌我识别插件
const IFFigFocus = () => {
    getPluginByType({ pluginType: 'cognitivecluster' }).then(res => {
        if (res.code === 200) {
            const pluginList = getPluginListFromResponse(res)
            doctTargetCgntvIFFsDataList.value = pluginList
                .filter(e => e.pluginName.includes('iff'))
                .map(e => ({
                    value: e.pluginName,
                    label: e.pluginName,
                    data: e.pluginSettings
                }));
        }
    });
}

// 获取到目标识别机械波特征识别插件
const SWSigigFocus = () => {
    getPluginByType({ pluginType: 'cognitivecluster' }).then(res => {
        if (res.code === 200) {
            const pluginList = getPluginListFromResponse(res)
            doctTargetCgntvSWSigFeatsDataList.value = pluginList
                .filter(e => e.pluginName.includes('swsigf'))
                .map(e => ({
                    value: e.pluginName,
                    label: e.pluginName,
                    data: e.pluginSettings
                }));
        }
    });
}

// 获取到动作关键字
const getJetdAxnList = async (item, varActionItem) => {
    if (!varActionItem) {
        message.error('请选择动作主体!')
        return
    } else {
        if (varActionItem === '$$Self') {
            selectJetdsAxns.value.length = 0
            for (const iterator of agentJetdsCodes.value) {
                for (const fileters of item.handlingAgentFileters) {
                    if (normalizeJetdCode(iterator.agentJetdsCode) === normalizeJetdCode(fileters)) {
                        selectJetdsAxns.value.push(...iterator.relatedActions)
                    }
                }
            }
        } else {
            // 选择的$$selectedAgentId
            selectJetdsAxns.value.length = 0
            await getActionByCampAndJetd({
                campId: agentData.value.agentCamp,
                agentKey: agentData.value.agentKey
            }).then(async res => {
                if (res.code === 200) {
                    for (const items of res.data) {
                        selectJetdsAxns.value.push(items.axnKeyword)
                    }
                } else {
                    message.error(res.message)
                }
            })
        }
    }
}

// 组件挂载时加载数据
onMounted(() => {
    ensurePopupMessageConfig()
    getAllInstall()
    getCampList()
    loadInstanceDetail()
})

// 暴露方法给父组件
defineExpose({
    loadData: loadInstanceDetail,
    resetTabs: () => {
        editInstanceTabs.value = '1'
    }
})
</script>

<style scoped>
.instance-detail-container {
    max-width: 100%;
    min-height: 500px;
}

.daisy-tabs {
    width: 100%;
}

.daisy-tab-content {
    min-height: 400px;
    max-height: 600px;
    overflow-y: auto;
}

/* 暗色主题适配 */
[data-theme="gaea_dark"] .instance-detail-container {
    background-color: rgba(24, 24, 27, 0.95);
}
</style>
