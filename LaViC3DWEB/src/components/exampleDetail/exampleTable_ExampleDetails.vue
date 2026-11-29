<template>
  <div class="bg-white p-4 min-h-screen ">
    <div class="container mx-auto">
      <div class="daisy-breadcrumbs text-sm">
        <ul>
          <li><a @click="handleBack">实例列表</a></li>
          <li>{{ exampleData?.agentName + '（' +  exampleData?.instanceName +'）' }}</li>
        </ul>
      </div>
      <!-- 使用daisy的tabs组件 -->
      <div class="daisy-tabs daisy-tabs-lift shadow-sm mt-4">
        <input type="radio" class="daisy-tab" aria-label="基本信息" :checked="editInstanceTabs === '1'" @click="editInstanceTabs = '1'" />
        <div class="daisy-tab-content daisy-bg-base-100 daisy-border-base-300 p-6">
          <!-- 基本信息标签页 -->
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
              <a-select v-model:value="exampleData.agentCamp" style="width: 100%;">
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
        <input type="radio" class="daisy-tab" aria-label="编辑条令" :checked="editInstanceTabs === '2'" @click="editInstanceTabs = '2'" />
        <div class="daisy-tab-content daisy-bg-base-100 daisy-border-base-300 p-6">
          <!-- 编辑条令标签页 -->
          <div class="mt-4">
            <div v-for="itemDoc in doctrineFormData" :key="itemDoc.doctSignature" class="mb-4">
              <div class="daisy-collapse daisy-bg-base-200">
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
                              <a-select v-model:value="item.handlingAgentFileters" mode="multiple"
                                class="w-full" @focus="getJetdSelect">
                                <a-select-option v-for="axnItem in agentJetdsCodes" :key="normalizeJetdCode(axnItem.agentJetdsCode)"
                                  :value="normalizeJetdCode(axnItem.agentJetdsCode)">
                                  {{ normalizeJetdCode(axnItem.agentJetdsCode) + '(' + axnItem.posDesc + axnItem.typeDesc + axnItem.usageDesc +
                                  ')' }}
                                </a-select-option>
                              </a-select>
                            </div>
                            <div>
                              <a-input v-model:value="item.handlingAgentSelectorVer"
                                class="w-full" placeholder="请输入逻辑的版本" />
                            </div>
                            <div>
                              <a-select v-model:value="item.handlingAgentSelector" mode="multiple"
                                class="w-full">
                                <a-select-option v-for="varItem in lingAgentList" :key="varItem.value" :value="varItem.value">
                                  {{ varItem.name }}
                                </a-select-option>
                              </a-select>
                            </div>
                          </div>

                          <!-- 动作关键字区域 -->
                          <div class="mt-4">
                            <div class="daisy-collapse daisy-bg-base-200">
                              <input type="checkbox" :checked="activeKey === '1'"
                                @change="activeKey = activeKey === '1' ? '' : '1'" />
                              <div class="daisy-collapse-title font-medium border-b">
                                动作关键字
                              </div>
                              <div class="daisy-collapse-content">
                                <div v-for="(varActionItem, actionIndex) in item.handlingAgentActions" :key="actionIndex"
                                  class="grid grid-cols-5 gap-2 mt-2">
                                  <div>
                                    <select v-model="varActionItem.subject"
                                      class="daisy-select daisy-select-bordered w-full">
                                      <option v-for="axnItem in axnstList" :key="axnItem.value" :value="axnItem.value">
                                        {{ axnItem.name }}
                                      </option>
                                    </select>
                                  </div>
                                  <div>
                                    <select v-model="varActionItem.keyword"
                                      class="daisy-select daisy-select-bordered w-full"
                                      @focus="getJetdAxnList(item, varActionItem.subject)">
                                      <option v-for="axnItem in selectJetdsAxns" :key="axnItem" :value="axnItem">
                                        {{ axnItem }}
                                      </option>
                                    </select>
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
                    <a-select v-model:value="itemDoc.doctTargetCgntvEMSigFeats" mode="multiple"
                      class="w-full" @focus="EMSigFocus">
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
                    <a-select v-model:value="itemDoc.doctTargetCgntvIFFs" mode="multiple" class="w-full"
                      @focus="IFFigFocus">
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
                    <a-select v-model:value="itemDoc.doctTargetCgntvSWSigFeats" mode="multiple"
                      class="w-full" @focus="SWSigigFocus">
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

        <input type="radio" class="daisy-tab" aria-label="编辑动力学" :checked="editInstanceTabs === '3'" @click="editInstanceTabs = '3'" />
        <div class="daisy-tab-content daisy-bg-base-100 daisy-border-base-300 p-6">
          <!-- 编辑动力学标签页 -->
          <div class="mt-4">
            <div v-for="item in dynamicList" :key="item.id">
              <div class="daisy-collapse daisy-bg-base-100  shadow-sm mb-4">
                <input type="checkbox" :checked="checkDynamicType === item.id" 
                  @change="checkDynamicType = checkDynamicType === item.id ? '' : item.id" />
                <div class="daisy-collapse-title daisy-font-semibold">
                  {{ item.dynaicName }}
                </div>
                <div class="daisy-collapse-content daisy-text-sm">
                  <dynamicsPage v-for="dynaData in item.data" :key="dynaData.dynKeyword" :dynamicsData="dynaData">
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
  </div>
</template>

<script setup>
import { ref, onMounted, computed } from "vue"
import {
  getPluginByType, updateInst, getAllInstallPosition, getAllEquipType, getAllEquipUsage,
  updateDoctrineFromInst, getActionByCampAndJetd, getJetdsCodeByCamp, getAgentById, getInstanceByAgentId, getAllCamp
} from '../../utils/cesium.js'
import { message } from "ant-design-vue";
import { useStore } from 'vuex';
import dynamicsPage from "../dynamic/dynamicsPage.vue";
import agentJetds from "../simModelLib/agentManage/agentJetds.vue";
import { useRoute,useRouter } from 'vue-router';

const route = useRoute();
const router = useRouter();
const _store = useStore(); // 获取 Vuex store 实例
let doctrineFormData = ref([])
let openTable = ref(false)
let checkDoct = ref('')
let activeKey = ref('')
let dynamicList = ref([]);//动力学列表
let checkDynamicType = ref('');//选择的动力学类型
let editInstanceTabs = ref('1')
let agentJetdsCodes = ref([]);//装备分类列表
let editAgentJetdsCodes = ref([]) // 基本信息中可编辑的装备分类
let doctTargetCgntvEMSigFeatsDataList = ref([]);//目标识别电磁特征识别插件的数组
let doctTargetCgntvIFFsDataList = ref([]);//目标识别IFF敌我识别
let doctTargetCgntvSWSigFeatsDataList = ref([]);//目标识别机械波特征识别插件
let instPostiion = ref([])
let instEnqutype = ref([])
let instEnquUsage = ref([])
let selectJetdsAxns = ref([])
let agentData = ref(null)
let selectcampList = ref([]) // 参与方列表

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

//获取到参与方列表
const getCampList = () => {
  getAllCamp().then(res => {
    if (res.code === 200) {
      selectcampList.value = res.data
    } else {
      message.error(res.message)
    }
  })
}

let exampleData = ref({})
let axnstList = ref([
  {
    value: '$$Self',
    name: '$$Self'
  },
  {
    value: '$$SelectedAgentId',
    name: '$$SelectedAgentId'
  }
])
let lingAgentList = ref([{
  name: 'RandomAvailableSelect',
  value: 'RandomAvailableSelect',
}])

const jetdsAxnList = computed(() => ({
  children: (agentData.value?.axns || []).map((axn, index) => ({
    key: axn.axnKey || `${index}`,
    title: axn.axnName || axn.axnKeyword || '',
    parameters: {
      axnKeyword: axn.axnKeyword || ''
    }
  })).filter((item) => item.parameters.axnKeyword)
}))
// watch(() => prop.exampleData, (val) => {
//   exampleData.value = val
//   upData(val)
// })

onMounted(() => {
  getAgentData()
  getAllInstall();
  getCampList()
})

const getAgentData = () => {
  getInstanceByAgentId({ agentId: route.query.id }).then(res => {
    if (res.code === 200) {
      exampleData.value = {
        ...res.data,
        agentJetdsCodes: res.data?.agentJetdsCodes || []
      }
      upData(exampleData.value)
    }
  })
}

// 格式化动力学数据以符合后端要求
const formatDynamicsForBackend = (dynamicsArray) => {
  if (!dynamicsArray || !Array.isArray(dynamicsArray)) return [];
  return dynamicsArray.map(dynamicItem => {
    // 深拷贝对象以避免修改原始引用
    const newItem = JSON.parse(JSON.stringify(dynamicItem));
    
    // 如果 dynSettings 是字符串，尝试解析它
    if (typeof newItem.dynSettings === 'string') {
      try {
        newItem.dynSettings = JSON.parse(newItem.dynSettings);
      } catch (e) {
        console.error('Failed to parse dynSettings:', e);
      }
    }
    
    // 确保 pluginDefaultSettings 是字符串
    if (newItem.dynSettings && typeof newItem.dynSettings.pluginDefaultSettings !== 'string') {
      newItem.dynSettings.pluginDefaultSettings = JSON.stringify(newItem.dynSettings.pluginDefaultSettings);
    }
    
    return newItem;
  });
}

//修改实例
const handleEditInstance = () => {
  agentData.value.agentName = exampleData.value.agentName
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
      message.success('修改成功！');
    } else {
      message.error(res.message);
    }
  })
}

// 返回
const handleBack = () => {
  router.push('/exampleTable')
}

//点击提交修改实例动力学
const handleSubmitDynamic = () => {
  //循环 dynamicList.value，根据不同的id来替换agentData.value中对应的数组数据
  for (const item of dynamicList.value) {
    // 使用 formatDynamicsForBackend 处理数据
    const processedData = formatDynamicsForBackend(item.data);

    if (item.id === 'taskDynamics') {
      agentData.value.missionableDynamics = processedData
    } else if (item.id === 'positionDynamics') {
      agentData.value.locatableDynamics = processedData
    } else if (item.id === 'guidanceDynamics') {
      agentData.value.navigatableDynamics = processedData
    } else if (item.id === 'rojectileDynamics') {
      agentData.value.freelanceableDynamics = processedData
    }
  }
  updateInst(agentData.value).then(res => {
    if (res.code === 200) {
      message.success('修改成功！')
      openTable.value = false
    } else {
      message.error(res.message)
    }
  })
}

// 动力学类型映射表
const DYNAMICS_TYPE_MAP = {
  missionableDynamics: { name: '任务动力学', id: 'taskDynamics' },
  locatableDynamics: { name: '位置动力学', id: 'positionDynamics' },
  navigatableDynamics: { name: '制导动力学', id: 'guidanceDynamics' },
  freelanceableDynamics: { name: '抛体动力学', id: 'rojectileDynamics' }
}

/**
 * 点击编辑实例中的条令
 * @param {Object} item - 实例数据
 */
const upData = (item) => {
  // 更新当前选中的实例数据
  agentData.value = item
  dynamicList.value = []

  // 处理各类动力学数据
  Object.entries(DYNAMICS_TYPE_MAP).forEach(([key, value]) => {
    if (item[key]?.length > 0) {
      dynamicList.value.push({
        dynaicName: value.name,
        id: value.id,
        data: item[key]
      })
    }
  })

  // 设置条令数据
  doctrineFormData.value = item.doctrines
  // 设置装备分类：基本信息编辑列表（级联路径）与条令选择列表（字符串编码）
  const editJetds = ensureDefaultJetdRow(
    dedupeJetdCodes(item.agentJetdsCodes || []).map((jetd) => ({
      ...jetd,
      agentJetdsCode: toJetdCodePath(jetd.agentJetdsCode)
    }))
  )
  replaceRefArray(editAgentJetdsCodes, editJetds)

  const doctrineJetds = dedupeJetdCodes(item.agentJetdsCodes || []).map((jetd) => ({
    ...jetd,
    agentJetdsCode: normalizeJetdCode(jetd.agentJetdsCode)
  }))
  replaceRefArray(agentJetdsCodes, doctrineJetds)
  // 获取子级装备分类
  getChildJetd()
  // 打开表格
  openTable.value = true
}

/**
 * 获取子级实体的装备分类
 * 包括通过阵营获取和递归获取子实体的装备分类
 */
const getChildJetd = async () => {
  try {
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


//提交修改条令中的数据
const submitDoctData = (itemDoc) => {
  let data = itemDoc
  data.agentId = agentData.value.agentId
  data.i18n = {}
  data.agentKey = agentData.value.agentKey
  // data.doctTargetCgntvSWSigFeats =  ['*']

  updateDoctrineFromInst(data).then(res => {
    if (res.code === 200) {
      openTable.value = false
      message.success('修改成功！')
    } else {
      message.error(res.message)
    }
  })
}

//选择装备分类获取焦点时，获取到要选择的装备分类数组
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

//获取到安装位置的数据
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

//获取到装备类型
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

//获取到装备用途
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

//点击向数组添加一条新数据
const addNewdoctTargetCgntv = (list, type) => {
  if (type === 2) {
    list.push('')
  } else if (type === 1) {
    list.push(
      {
          "handlingAgentFileters": [],
          "handlingAgentSelectorVer": "",
          "handlingAgentSelector": [],
          "handlingAgentActions": []
    })
  } else if (type === 3) {
    list.push({
        subject: null,
        "keyword": "",
        "timeOffset": 0,
        "inputVar": ""
    })
  }
}

//获取到动作关键字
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
      //选择的$$selectedAgentId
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

//点击删除一条插件
const deleteNewdoctTargetCgntv = (list, index) => {
  list.splice(index, 1)
}
//获取到目标识别电磁特征识别插件的数组
const EMSigFocus = () => {
  getPluginByType({ pluginType: 'cognitivecluster' }).then(res => {
    if (res.code === 200) {
      doctTargetCgntvEMSigFeatsDataList.value = res.data
        .filter(e => e.pluginName.includes('emsigf')) // 先过滤包含 'emsigf' 的插件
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
      doctTargetCgntvIFFsDataList.value = res.data
        .filter(e => e.pluginName.includes('iff')) // 先过滤包含 'emsigf' 的插件
        .map(e => ({
          value: e.pluginName,
          label: e.pluginName,
          data: e.pluginSettings
        }));
    }
  });
}
//获取到目标识别机械波特征识别插件
const SWSigigFocus = () => {
  getPluginByType({ pluginType: 'cognitivecluster' }).then(res => {
    if (res.code === 200) {
      doctTargetCgntvSWSigFeatsDataList.value = res.data
        .filter(e => e.pluginName.includes('swsigf')) // 先过滤包含 'emsigf' 的插件
        .map(e => ({
          value: e.pluginName,
          label: e.pluginName,
          data: e.pluginSettings
        }));
    }
  });
}

</script>

<style lang="scss"></style>
