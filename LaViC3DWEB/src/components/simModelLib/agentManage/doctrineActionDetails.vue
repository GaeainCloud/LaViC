<template>
    <div class="doctrine-action-details">
        <a-page-header
            title="返回条令动作列表"
            style="padding:0;padding-bottom:10px;"
            @back="goBack"
        />

        <a-button @click="addNewdoctTargetCgntv(docAction.handlingAgentActions, 3)" style="margin-bottom: 5px;" type="primary">
            <template #icon>
                <PlusOutlined />
            </template>
            添加动作
        </a-button>
        <a-table :columns="columns" bordered :pagination="false" :data-source="docAction.handlingAgentActions">
            <template #bodyCell="{ column, record,index }">
            <template v-if="column.dataIndex === 'subject'">
                <a-select v-model:value="record.subject" style="width: 100%" allowClear placeholder="请选择动作主体">
                    <a-select-option v-for="(axnItem) in axnstList" :key="axnItem.value"
                        :value="axnItem.value">{{ axnItem.name }}
                    </a-select-option>
                </a-select>
            </template>
            <template v-if="column.dataIndex === 'keyword'">
                <a-select v-model:value="record.keyword" style="width: 100%" allowClear @focus="getJetdAxnList(docAction, record.subject)"
                placeholder="请选择当前动作的关键字">
                    <a-select-option v-for="(axnItem) in selectJetdsAxns" :key="axnItem" :value="axnItem">
                        {{ axnItem }}
                    </a-select-option>
                </a-select>
            </template>
            <template v-if="column.dataIndex === 'timeOffset'">
                <a-input v-model:value="record.timeOffset"  placeholder="请输入触发时间的偏移量" />
            </template>
            <template v-if="column.dataIndex === 'inputVar'">
                <a-textarea v-model:value="record.inputVar" style="width: 90%;" :rows="3" placeholder="请输入参数" />
            </template>
            <template v-if="column.dataIndex === 'action'">
                <a-button @click="deleteNewdoctTargetCgntv(docAction.handlingAgentActions, index)" title="删除该动作" type="link" danger>
                    <template #icon>
                        <DeleteOutlined />
                    </template>
                </a-button>
            </template>
            </template>
        </a-table>
    </div>
</template>

<script setup>
import { ref, onMounted, reactive, defineEmits, defineProps, watch, provide, defineExpose, nextTick, toRefs } from "vue"
import { message, Modal } from 'ant-design-vue';
import { getDoctrineById, getPluginByType, getAction, getAllInstallPosition, getAllEquipType, getAllEquipUsage, saveDoctrine, updateDoctrine, getActionByCampAndJetd } from '../../../utils/api'
import { PlusOutlined, CloseOutlined,DeleteOutlined,FileTextOutlined } from '@ant-design/icons-vue';
import { useRouter, useRoute } from 'vue-router';


const route = useRoute()
//动作主体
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
//选择装备分类后,装备分类中对应的动作关键字
let selectJetdsAxns = ref([]);

let prop = defineProps({
    docAction: {
        type: Object,
        default: {}
    },
    agentJetdsCodes: {
        type: Array,
        default: []
    },
    campId: {
        type: String,
        default: ''
    }
})
//动作关键字列表
let docAction = toRefs(prop).docAction
let campId = toRefs(prop).campId
const emit = defineEmits(['goBack'])
//装备分类
let agentJetdsCodes = toRefs(prop).agentJetdsCodes
//表格表头设置
const columns = [
  {
    key: 'subject',
    dataIndex: 'subject',
    title: '动作主体',
    align: 'center',
    width: 100
  },
  {
    key: 'keyword',
    dataIndex: 'keyword',
    title: '动作关键字',
    align: 'center',
    width: 100
  },
  {
    key: 'timeOffset',
    dataIndex: 'timeOffset',
    title: '时间偏移量',
    align: 'center',
    width: 120
  },
  {
    key: 'inputVar',
    dataIndex: 'inputVar',
    title: '参数',
    align: 'center',
  },
  {
    key: 'action',
    dataIndex: 'action',
    title: '操作',
    align: 'center',
    width: 100
  }
]

onMounted(() => {
    
})

const goBack = () => {
    emit('goBack')
}

//点击删除一条插件
const deleteNewdoctTargetCgntv = (list, index) => {
  list.splice(index, 1)
}

//新增动作关键字
const addNewdoctTargetCgntv = (list, type) => {
  if (type == 3) {
    list.push({
      subject: null,
      "keyword": null,
      "timeOffset": 0,
      "inputVar": ""
    })
  }
}

//获取到动作关键字
const getJetdAxnList = (item, varActionItem) => {
  if (!varActionItem) {
    message.error('请选择动作主体!')
    return
  } else {
    if (varActionItem == '$$Self') {
      // 暂时隐藏判断对应的装备分类
      // if (item.handlingAgentFileters == 0) {
      //   message.info('请选择动作选择器和装备分类！')
      // }
      selectJetdsAxns.value.length = 0
      for (const iterator of agentJetdsCodes.value) {
        // for (const fileters of item.handlingAgentFileters) {
        //   if (iterator.agentJetdsCode == fileters) {
            if (iterator.relatedActions.length === 0) {
              message.info('请选择添加装备分类动作！')
              return
            } else {
              selectJetdsAxns.value.push(...iterator.relatedActions)
            }
        //   }
        // }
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

</script>

<style scoped>

</style>