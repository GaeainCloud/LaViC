<template>
  <!-- 条令 -->
  <div class="doctrineForm">
    <a-drawer width="40%" :mask="false" title="条令配置" :visible="isOODAofAxns == 14" @close="closeDrawer">
      <template #extra>
        <a-button style="margin-right: 8px" @click="closeDrawer">取消</a-button>
        <a-button v-if="statusType != 'detail'" type="primary" @click="onSubmit">保存</a-button>
      </template>
      <a-form ref="formRef" v-show="!isShowDetails" :model="doctrineFormData" :rules="docRules" :label-col="{ style: { width: '195px', } }" name="basic" autocomplete="off">
        <a-tabs v-model:activeKey="docTabsActive">
          <a-tab-pane key="1" tab="通用配置">
            <a-form-item>
              <template #label>
                <span style="color:red;">* </span>
                <span>条令指纹</span>
              </template>
              <a-input disabled v-model:value="doctrineFormData.doctSignature" />
            </a-form-item>
            <!-- <a-form-item label="条令所属Agent实例">
              <a-input disabled v-model:value="doctrineFormData.doctOwnerAgentId" />
            </a-form-item> -->
            <a-form-item name="doctKeyword" label="条令关键字">
              <a-input @input="validatedoctKeyword" v-model:value="doctrineFormData.doctKeyword" />
            </a-form-item>
            <a-form-item name="doctName" label="条令名称">
              <a-input v-model:value="doctrineFormData.doctName" />
            </a-form-item>
            <a-form-item name="doctNameI18n" label="条令名称国际化(中文)">
              <a-input v-model:value="doctrineFormData.doctNameI18n" />
            </a-form-item>
            <a-form-item name="doctRangeCondition.rangeLowerLimit" label="条令距离条件下限">
              <a-input v-model:value="doctrineFormData.doctRangeCondition.rangeLowerLimit" />
            </a-form-item>
            <a-form-item name="doctRangeCondition.rangeHigherLimit" label="条令距离条件上限">
              <a-input v-model:value="doctrineFormData.doctRangeCondition.rangeHigherLimit" />
            </a-form-item>
            <a-form-item label="国际化数据块(中文)">
              <a-input v-model:value="doctrineFormData.i18n" />
            </a-form-item>
          </a-tab-pane>
          <a-tab-pane key="2" tab="条令动作">
            <a-button @click="addNewdoctTargetCgntv(doctrineFormData.doctActions, 1)" style="margin-bottom: 5px;" type="primary">
              <template #icon>
                <PlusOutlined />
              </template>
              添加条令动作
            </a-button>
            <a-table :columns="columns" bordered :pagination="false" style="overflow-x: auto;" :data-source="doctrineFormData.doctActions">
              <template #bodyCell="{ column, record,index }">
                <template v-if="column.dataIndex === 'handlingAgentFileters'">
                  <a-select v-model:value="record.handlingAgentFileters" mode="multiple" @focus="getJetdSelect" style="width: 100%;min-width: 100px;"
                       placeholder="选择装备分类">
                      <a-select-option v-for="(axnItem) in agentJetdsCodes" 
                        :title="axnItem.agentJetdsCode + '(' + axnItem.posDesc + axnItem.typeDesc + axnItem.usageDesc + ')'"
                        :key="axnItem.agentJetdsCode" :value="axnItem.agentJetdsCode">
                        <!-- + '(' +axnItem.posDesc + axnItem.typeDesc + axnItem.usageDesc + ')' -->
                        {{ axnItem.agentJetdsCode  }}
                      </a-select-option>
                    </a-select>
                </template>
                <template v-if="column.dataIndex === 'handlingAgentSelectorVer'">
                  <a-input v-model:value="record.handlingAgentSelectorVer"  placeholder="请输入逻辑的版本" />
                </template>
                <template v-if="column.dataIndex === 'handlingAgentSelector'">
                  <a-select v-model:value="record.handlingAgentSelector" mode="multiple" style="width: 100%" placeholder="选择动作选择器">
                    <a-select-option v-for="(varItem) in lingAgentList" :key="varItem.value" :value="varItem.value">
                      {{ varItem.name }}
                    </a-select-option>
                  </a-select>
                </template>
                <template v-if="column.dataIndex === 'repeatStatus'">
                  <a-select v-model:value="record.repeatStatus" placeholder="请选择执行周期">
                    <a-select-option value="once">单次 执行成功一次后停止</a-select-option>
                    <a-select-option value="period">周期 执行成功一次 周期执行</a-select-option>
                  </a-select>
                </template>
                <template v-if="column.dataIndex === 'action'">
                  <a-button title="查看条令动作详情" @click="clickShowDetails(record)" type="link">
                    <template #icon>
                      <FileTextOutlined />
                    </template>
                  </a-button>
                  <a-button @click="deleteNewdoctTargetCgntv(doctrineFormData.doctActions, index)" title="删除该条动作" danger  type="link">
                    <template #icon>
                      <DeleteOutlined />
                    </template>
                  </a-button>
                </template>
              </template>
            </a-table>
          </a-tab-pane>
          <a-tab-pane key="3" tab="目标识别">
            <a-form-item name="doctTargetCgntvEMSigFeats" label="目标识别电磁特征识别插件">
              <a-select v-model:value="doctrineFormData.doctTargetCgntvEMSigFeats" mode="tags" style="width: 100%"
                @focus="EMSigFocus" placeholder="选择目标识别电磁特征识别插件">
                <a-select-option v-for="(item, index) in doctTargetCgntvEMSigFeatsDataList" :key="index"
                  :value="item.value">{{ item.label }}</a-select-option>
              </a-select>
            </a-form-item>
            <a-form-item name="doctTargetCgntvIFFs" label="目标识别IFF敌我识别">
              <a-select v-model:value="doctrineFormData.doctTargetCgntvIFFs" mode="tags" style="width: 100%"
                @focus="IFFigFocus" placeholder="选择目标识别IFF敌我识别">
                <a-select-option v-for="(item, index) in doctTargetCgntvIFFsDataList" :key="index"
                  :value="item.value">{{
                    item.label }}</a-select-option>
              </a-select>
            </a-form-item>
            <a-form-item name="doctTargetCgntvSWSigFeats" label="目标识别机械波特征识别插件">
              <a-select v-model:value="doctrineFormData.doctTargetCgntvSWSigFeats" mode="tags" style="width: 100%"
                @focus="SWSigigFocus" placeholder="选择目标识别机械波特征识别插件">
                <a-select-option v-for="(item, index) in doctTargetCgntvSWSigFeatsDataList" :key="index"
                  :value="item.value">{{
                    item.label }}</a-select-option>
              </a-select>
            </a-form-item>
            <a-form-item>
              <template #label>
                <span style="color:red;">*</span>
                <span>条令时间条件</span>
              </template>
              <div style="display: flex;justify-content: space-between;">
                <div style="width:90%;">
                  <a-row v-for="(item, index) in doctrineFormData.doctTimeCondition" :key="index"
                    :style="{ marginTop: index > 0 ? '20px' : '0' }">
                    <a-col :span="22">
                      <a-input v-model:value="doctrineFormData.doctTimeCondition[index]" />
                    </a-col>
                    <a-col :span="2">
                      <a-button @click="deleteNewdoctTargetCgntv(doctrineFormData.doctTimeCondition, index)" danger
                        style="margin-left: 2%;" shape="circle">
                        <template #icon>
                          <CloseOutlined />
                        </template>
                      </a-button>
                    </a-col>
                  </a-row>
                </div>
                <a-button @click="addNewdoctTargetCgntv(doctrineFormData.doctTimeCondition, 2)" shape="circle">
                  <template #icon>
                    <PlusOutlined />
                  </template>
                </a-button>
              </div>
            </a-form-item>
            <a-form-item name="doctRangeCondition.rangeExpression" label="条令距离条件判断表达式">
              <a-input v-model:value="doctrineFormData.doctRangeCondition.rangeExpression" />
            </a-form-item>
          </a-tab-pane>
        </a-tabs>
      </a-form>
      <doctrineActionDetails v-show="isShowDetails" :agentJetdsCodes="agentJetdsCodes" :campId="campId" @goBack="goBack" :docAction="docAction"></doctrineActionDetails>
    </a-drawer>
  </div>
</template>

<script setup>
import { ref, onMounted, reactive, defineEmits, defineProps, watch, provide, defineExpose, nextTick, toRefs } from "vue"
import { useI18n } from "vue-i18n";
import { useRouter, useRoute } from 'vue-router';
import deepCopy from '/public/js/deepCopy.js';//深拷贝
import { message, Modal } from 'ant-design-vue';
import { PlusOutlined, CloseOutlined,DeleteOutlined,FileTextOutlined } from '@ant-design/icons-vue';
import { getDoctrineById, getPluginByType, getAgentById, getAllInstallPosition, getAllEquipType, 
  getAllEquipUsage, saveDoctrine, updateDoctrine, getActionByCampAndJetd,getJetdsCodeByCamp } from '../../../utils/api'
import doctrineActionDetails from './doctrineActionDetails.vue'

const { t } = useI18n();
const formRef = ref()
const route = useRoute()
const router = useRouter()
let statusType = route.query.status
const emit = defineEmits(['closeDrawerForm', 'saveMenu'])
const props = defineProps({
  doctrineFormData: {
    type: Object,
    default: () => { }
  },
  agentJetdsCodes: {
    type: Array,
    default: () => []
  },
  subagentsData: {
    type: Array,
    default: () => []
  },
  campId: {
    type: String,
    default: ''
  },
  isOODAofAxns: { type: Number }
});
const isOODAofAxns = toRefs(props).isOODAofAxns
let docTabsActive = ref('1')
let doctTargetCgntvEMSigFeatsDataList = ref([]);//目标识别电磁特征识别插件的数组
let doctTargetCgntvIFFsDataList = ref([]);//目标识别IFF敌我识别
let doctTargetCgntvSWSigFeatsDataList = ref([]);//目标识别机械波特征识别插件
let instPostiion = ref([])
let instEnqutype = ref([])
let instEnquUsage = ref([])
let doctrineFormData = toRefs(props).doctrineFormData
let agentJetdsCodes = ref([])
let subagentsData = toRefs(props).subagentsData
let campId = toRefs(props).campId
let childAgentKey = ref([])
let selectJetdsAxns = ref([]);//选择装备分类后,装备分类中对应的动作
let lingAgentList = ref([{
  name: 'RandomAvailableSelect',
  value: 'RandomAvailableSelect',
}])
let isShowDetails = ref(false)
//选中的动作关键字列表
let docAction = ref([])

//表格表头设置
const columns = [
  {
    key: 'handlingAgentFileters',
    dataIndex: 'handlingAgentFileters',
    title: '装备分类',
    align: 'center',
    width: 100
  },
  {
    key: 'handlingAgentSelectorVer',
    dataIndex: 'handlingAgentSelectorVer',
    title: '逻辑版本',
    align: 'center',
    width: 100

  },
  {
    key: 'handlingAgentSelector',
    dataIndex: 'handlingAgentSelector',
    title: '动作选择器',
    align: 'center',
    width: 120
  },
  {
    key: 'repeatStatus',
    dataIndex: 'repeatStatus',
    title: '执行周期',
    align: 'center',
    width: 120
  },
  {
    key: 'action',
    dataIndex: 'action',
    title: '操作',
    align: 'center',
    fixed: 'right',
    width: 120
  }
]

let docRules = {
  doctKeyword: [
    { required: true, message: '请输入条令关键字', trigger: 'blur' }
  ],
  doctNameI18n: [
    { required: true, message: '请输入条令名称国际化(中文)', trigger: 'blur' }
  ],
  doctName: [
    { required: true, message: '请输入条令名称', trigger: 'blur' }
  ],
  // doctRangeCondition: [
  //   { 
  //     validator: (rule, value, callback) => {
  //       if (!value.rangeLowerLimit) {
  //         callback(new Error('请输入条令距离条件下限'));
  //       } else if (!value.rangeHigherLimit) {
  //         callback(new Error('请输入条令距离条件上限'));
  //       } else if (value.rangeLowerLimit >= value.rangeHigherLimit) {
  //         callback(new Error('距离条件下限必须小于上限'));
  //       }else if(!value.rangeExpression){
  //         callback(new Error('请输入条令距离条件判断表达式'));
  //       }else {
  //         callback();
  //       }
  //     },
  //     trigger: 'blur'
  //   }
  // ],
  doctTargetCgntvEMSigFeats: [
    { required: true, message: '请选择目标识别电磁特征识别插件', trigger: 'change' }
  ],
  doctTargetCgntvIFFs: [
    { required: true, message: '请选择目标识别IFF敌我识别', trigger: 'change' }
  ],
  doctTargetCgntvSWSigFeats: [
    { required: true, message: '请选择目标识别机械波特征识别插件', trigger: 'change' }
  ],
}

//生命周期
onMounted(() => {
  agentJetdsCodes.value = deepCopy(props.agentJetdsCodes)
  getChildJetd()
  getAllInstall()
  // doctrineFormData.value.doctActions
})

const goBack = () => {
  isShowDetails.value = false
}

//获取到子级实体的装备分类
const getChildJetd = () => {
  getJetdsCodeByCamp({ campKey: campId.value }).then(res => {
    if (res.code == 200) {
      //循环res.data判断是否有重复的装备分类
      for (const item of res.data) {
        let flag = true
        for (const iterator of agentJetdsCodes.value) {
          if (item.agentJetdsCode == iterator.agentJetdsCode) {
            flag = false
            break
          }
        }
        if (flag) {
          agentJetdsCodes.value.push(item)
        }
      }
    }else{
      message.error(res.message)
    }
  })
  if(subagentsData.value.length > 0) {
    for (const iterator of subagentsData.value) {
      getAgentById({ id: iterator.parameters.agentChild }).then(res => {
        if (res.code == 200) {
          agentJetdsCodes.value.push(...res.data.agentJetdsCodes)
        }
      })
    }
    
  }
}

//点击查看动作关键字列表
const clickShowDetails = (record) => {
  isShowDetails.value = true
  docAction.value = record
}

//点击子组件中的取消按钮后，要去调用父组件中的取消按钮
const closeDrawer = () => {
  isOODAofAxns.value = 0
  emit('closeDrawerForm')
}


//条令关键字限制
const validatedoctKeyword = () => {
  let inputValue = doctrineFormData.value.doctKeyword;
  // 去除非法字符，只保留字母、数字和下划线
  inputValue = inputValue.replace(/[^a-zA-Z0-9_]/g, '');
  // 检查是否以字母开头
  if (/^[a-zA-Z]/.test(inputValue)) {
    doctrineFormData.value.doctKeyword = inputValue;
  } else {
    // 不是以字母开头，清空输入
    doctrineFormData.value.doctKeyword = '';
  }
}

//选择装备分类获取焦点时，获取到要选择的装备分类数组
const getJetdSelect = () => {
  for (const iterator of agentJetdsCodes.value) {
    let typeData = iterator.agentJetdsCode.split('')
    for (const item of instPostiion.value) {
      if (typeData[0] == item.code) {
        iterator.posDesc = item.description
        break
      }
    }
    for (const item of instEnqutype.value) {
      if (typeData[1] == item.code) {
        iterator.typeDesc = item.description
        break
      }
    }
    for (const item of instEnquUsage.value) {
      if (typeData[2] == item.code) {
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
    if (res.code == 200) {
      instPostiion.value = res.data.content
      getAllEquipTypeData()
    }
  })
}

//获取到装备类型
const getAllEquipTypeData = () => {
  getAllEquipType({
    pageNum: 1,
    pageSize: 9999,
  }).then(res => {
    if (res.code == 200) {
      instEnqutype.value = res.data.content
      getAllEquipUsageData()
    }
  })
}

//获取到装备用途
const getAllEquipUsageData = () => {
  getAllEquipUsage({
    pageNum: 1,
    pageSize: 9999,
  }).then(res => {
    if (res.code == 200) {
      instEnquUsage.value = res.data.content
    }
  })
}


//获取到动作关键字
const getJetdAxnList = (item, varActionItem) => {
  if (!varActionItem) {
    message.error('请选择动作主体!')
    return
  } else {
    if (varActionItem == '$$Self') {
      if (item.handlingAgentFileters == 0) {
        message.info('请选择动作选择器和装备分类！')
      }
      selectJetdsAxns.value.length = 0
      for (const iterator of agentJetdsCodes.value) {
        for (const fileters of item.handlingAgentFileters) {
          if (iterator.agentJetdsCode == fileters) {
            if (iterator.relatedActions.length === 0) {
              message.info('请选择添加装备分类动作！')
              return
            } else {
              selectJetdsAxns.value.push(...iterator.relatedActions)
            }
          }
        }
      }
    } else {
      //选择的$$selectedAgentId
      selectJetdsAxns.value.length = 0
      selectJetdsAxns.value = []
      getActionByCamp()
    }
  }
}

//查询到同阵营的动作
const getActionByCamp = () => {
  getActionByCampAndJetd({
    campId: campId.value,
    agentKey: route.query.agentKey
    // jetdSig: agentJetdsCodes.value[0].agentJetdsCode
  }).then(res => {
    if (res.code == 200) {
      for (const items of res.data) {
        selectJetdsAxns.value.push(items.axnKeyword);
      }
    }
  })
}

//点击删除一条插件
const deleteNewdoctTargetCgntv = (list, index) => {
  list.splice(index, 1)
}

//点击添加一个新的插件
const addNewdoctTargetCgntv = (list, type) => {
  if (type == 2) {
    doctrineFormData.value.doctTimeCondition.push('')
  } else if (type == 1) {
    doctrineFormData.value.doctActions.push(
      {
        "handlingAgentFileters": [],
        "handlingAgentSelectorVer": "",
        "handlingAgentSelector": [],
        "handlingAgentActions": []
      })
  } else if (type == 3) {
    list.push({
      subject: null,
      "keyword": null,
      "timeOffset": 0,
      "inputVar": ""
    })
  }
}

//获取到目标识别的插件
const EMSigFocus = () => {
  getPluginByType({ pluginType: 'cognitivecluster' }).then(res => {
    if (res.code == 200) {
      doctTargetCgntvEMSigFeatsDataList.value = res.data.content
      .filter(e => e.pluginName.includes('emsigf') && !e.pluginName.startsWith('lib') && !e.pluginName.endsWith('foo')) // 先过滤包含 'emsigf' 的插件
        .map((e) => {
            // 安全地访问 item.pluginObjectSetting.pluginNote
            const pluginNote = e.pluginObjectSetting?.pluginNote;
            const pluginNoteI18n = e.pluginObjectSetting?.pluginNoteI18n;

            let label = '';
            if (pluginNote) {
              label += ` (${pluginNote})`; // 如果 pluginNote 存在，则也添加到 label
            }
            if (pluginNoteI18n) {
              label += `(${pluginNoteI18n})`; // 如果 pluginNoteI18n 存在，则添加到 label
            }
            label += e.pluginName;
            // 假设如果 item.pluginObjectSetting 不存在则使用空对象 {}
            return {
              value: e.pluginName,
              label: label,
              data: e.pluginObjectSetting || {}
            };
          });
    }
  });
};
//获取到目标识别的插件
const IFFigFocus = () => {
  getPluginByType({ pluginType: 'cognitivecluster' }).then(res => {
    if (res.code == 200) {
      doctTargetCgntvIFFsDataList.value = res.data.content
        // && !e.pluginName.startsWith('lib') && !e.pluginName.endsWith('foo')
        .filter(e => e.pluginName.includes('iff') && !e.pluginName.startsWith('lib') && !e.pluginName.endsWith('foo')) // 先过滤包含 'emsigf' 的插件
        .map((e) => {
          // 安全地访问 item.pluginObjectSetting.pluginNote
          const pluginNote = e.pluginObjectSetting?.pluginNote;
          const pluginNoteI18n = e.pluginObjectSetting?.pluginNoteI18n;

          let label = '';
          if (pluginNote) {
            label += ` (${pluginNote})`; // 如果 pluginNote 存在，则也添加到 label
          }
          if (pluginNoteI18n) {
            label += `(${pluginNoteI18n})`; // 如果 pluginNoteI18n 存在，则添加到 label
          }
          label += e.pluginName;

          // 假设如果 item.pluginObjectSetting 不存在则使用空对象 {}
          return {
            value: e.pluginName,
            label: label,
            data: e.pluginObjectSetting || {}
          };
        });
    }
  });
}
//获取到目标识别的插件
const SWSigigFocus = () => {
  getPluginByType({ pluginType: 'cognitivecluster' }).then(res => {
    if (res.code == 200) {
      doctTargetCgntvSWSigFeatsDataList.value = res.data.content
        .filter(e => e.pluginName.includes('swsigf') && !e.pluginName.startsWith('lib') && !e.pluginName.endsWith('foo')) // 先过滤包含 'emsigf' 的插件
        .map((e) => {
          const pluginNote = e.pluginObjectSetting?.pluginNote;
          const pluginNoteI18n = e.pluginObjectSetting?.pluginNoteI18n;

          let label = '';
          if (pluginNote) {
            label += ` (${pluginNote})`; // 如果 pluginNote 存在，则也添加到 label
          }
          if (pluginNoteI18n) {
            label += `(${pluginNoteI18n})`; // 如果 pluginNoteI18n 存在，则添加到 label
          }
          label += e.pluginName;

          // 假设如果 item.pluginObjectSetting 不存在则使用空对象 {}
          return {
            value: e.pluginName,
            label: label,
            data: e.pluginObjectSetting || {}
          };
        });
    }
  });
}

const onSubmit = () => {
  //循环doctrineFormData.doctActions判断每一项的数据是否为空
  for (const item of doctrineFormData.value.doctActions) {
    if (item.handlingAgentFileters.length == 0) {
      message.error('请选择装备分类')
      return
    }
    if (item.handlingAgentSelector.length == 0) {
      message.error('请选择动作选择器')
      return
    }
    if (item.handlingAgentSelectorVer == '') {
      message.error('请输入逻辑版本')
      return
    }
    if (!item.repeatStatus) {
      message.error('请选择执行周期')
      return
    }
    //判断handlingAgentActions的长度是否为0
    if (item.handlingAgentActions.length > 0) {
      //循环handlingAgentActions判断每一项的数据是否为空
      for (const actionItem of item.handlingAgentActions) {
        if (!actionItem.keyword) {
          message.error('请选择动作关键字')
          return
        }
        if(!actionItem.subject) {
          message.error('请选择动作主体')
          return
        }
        if(actionItem.inputVar == '') {
          message.error('请输入输入变量')
          return
        }
      }
    }
  }

  doctrineFormData.value.agentKey = route.query.agentKey
  doctrineFormData.value.i18n = {}
  // doctrineFormData.value.doctTargetCgntvSWSigFeats =  ['*']

  // if (doctrineFormData.value.doctRangeCondition.rangeLowerLimit === '') {
  //   message.error('请输入条令距离条件下限')
  //   return
  // }

  // if (doctrineFormData.value.doctRangeCondition.rangeHigherLimit === '') {
  //   message.error('请输入条令距离条件上限')
  //   return
  // }
  const lowerRaw = doctrineFormData.value.doctRangeCondition.rangeLowerLimit
  const higherRaw = doctrineFormData.value.doctRangeCondition.rangeHigherLimit
  if (lowerRaw !== undefined && higherRaw !== undefined && lowerRaw !== '' && higherRaw !== '') {
    const lower = Number(lowerRaw)
    const higher = Number(higherRaw)
    if (!Number.isFinite(lower) || !Number.isFinite(higher)) {
      message.error('请输入有效的条令距离条件上下限')
      return
    }
    if (lower >= higher) {
      message.error('请输入条令距离条件下限必须小于上限')
      return
    }
  }
  // if (doctrineFormData.value.doctRangeCondition.rangeExpression === '') {
  //   message.error('请输入条令距离条件判断表达式')
  //   return
  // }

  formRef.value.validate().then(() => {
    if (doctrineFormData.value.doctSignature == '') {
      delete doctrineFormData.value.doctSignature
      saveDoctrine(doctrineFormData.value).then(res => {
        if (res.code == 200) {
          message.success('保存成功！')
          doctrineById(res.data.doctSignature)
          emit('saveMenu', '12', res.data.doctSignature)
        } else {
          if (res.data.errors) {
            const resultString = res.data.errors
              .map(item => JSON.stringify(item)) // 或者使用模板字符串：`${item.name}, ${item.property1}, ${item.property2}`
              .join('\n'); // 每个对象的字符串用换行符分隔

            message.error(resultString)
          } else {
            message.error(res.message)
          }
        }
      })
    } else {
      updateDoctrine(doctrineFormData.value).then(res => {
        if (res.code == 200) {
          message.success('修改成功！')
          emit('saveMenu', '12')
        } else {
          if (res.data.errors) {
            const resultString = res.data.errors
              .map(item => JSON.stringify(item)) // 或者使用模板字符串：`${item.name}, ${item.property1}, ${item.property2}`
              .join('\n'); // 每个对象的字符串用换行符分隔

            message.error(resultString)
          } else {
            message.error(res.message)
          }
        }
      })
    }
  })


}

const doctrineById = async (id) => {
  let res = await getDoctrineById({ agentKey: route.query.agentKey, doctrineId: id })
  if (res.code == 200) {
    doctrineFormData.value.doctSignature = res.data.doctSignature
  }
}

</script>

<style lang="scss"></style>
