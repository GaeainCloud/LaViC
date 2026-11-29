<template>
    <div class="evaluation-system">
        <div style="text-align: right;">
            <a-button type="primary" style="margin-bottom: 20px;" @click="addEvalSys">{{ $t('message.add') }}</a-button>
        </div>
        <!-- <a-table :columns="columns" :data-source="tableData" bordered>
            <template #bodyCell="{ column,record }">
                <template v-if="column.key === 'operation'">
                    <a-button @click="editEvalSys(record)" type="link">{{ $t('message.edit') }}</a-button>
                    <a-button type="link" @click="handleDeleteEvalSys(record)" danger>{{ $t('message.delete') }}</a-button>
                </template>
            </template>
        </a-table> -->
        <a-modal v-model:visible="open" :title="modalTitle" :maskClosable="false" >
          <a-form :label-col="labelCol" :rules="rules" :model="formState">
            <a-form-item ref="evalSysKeyword" :label="$t('message.evalSysKeyword')" name="evalSysKeyword">
              <a-input @input="validateInput1" v-model:value="formState.evalSysKeyword" />
            </a-form-item>
            <a-form-item ref="evalSysName" :label="$t('message.evalSysName')" name="evalSysName">
              <a-input v-model:value="formState.evalSysName" />
            </a-form-item>
            <a-form-item ref="evalSysNameI18n" :label="$t('message.evalSysNameI18n')" name="evalSysNameI18n">
              <a-input v-model:value="formState.evalSysNameI18n" />
            </a-form-item>
          </a-form>
          <template #footer>
            <a-button key="submit" type="primary" @click="handleOk">确认</a-button>
          </template>
        </a-modal>
    </div>
</template>

<script setup>
import { ref,onMounted,createVNode } from 'vue';
import { useRouter, useRoute } from 'vue-router';
import { getAllEvalSys,saveEvalSys,deleteEvalSys } from '../../utils/api.js'
import { ExclamationCircleOutlined } from '@ant-design/icons-vue';
import { message, Modal } from 'ant-design-vue';
import { keymap } from '@codemirror/view';

const $router = useRouter()
const $route = useRoute()
const { t,locale } = useI18n();
const columns = [
  {
    title: t('message.evalSysNameI18n'),
    dataIndex: 'evalSysNameI18n',
    key: 'evaluationSystem',
  },
  {
    title: t('message.evalSysName'),
    dataIndex: 'evalSysName',
  },
  // {
  //   title: t('message.numberOfIndicators'),
  //   dataIndex: 'evalSysIndices',

  // },
  {
    title: t('message.operation'),
    dataIndex: 'operation',
    key: 'operation',
  },
];
const labelCol = {
  style: {
    width: '150px',
  },
};
const rules = {
  evalSysKeyword: [
    {
      required: true,
      message: t('message.evalSysKeyword') + t('message.required'),
      trigger: 'blur',
    }
  ],
  evalSysName: [
    {
      required: true,
      message: t('message.evalSysName') + t('message.required'),
      trigger: 'blur',
    }],
  evalSysNameI18n: [
    {
      required: true,
      message: t('message.evalSysNameI18n') + t('message.required'),
      trigger: 'blur',
    }
  ],
}
let tableData = ref([])
let open = ref(false)
let formState = ref({
    evalSysKeyword: '',
    evalSysName: '',
    evalSysNameI18n: '',
})
let modalTitle = ref('编辑体系')

onMounted(() => {
    initTableData()
})

//删除评估体系
const handleDeleteEvalSys = (record) => {
  Modal.confirm({
    title: '确定删除吗？',
    icon: createVNode(ExclamationCircleOutlined),
    content: '该体系下所有指标将会同步删除，确认要删除吗？',
    okText: '删除',
    okType: 'danger',
    cancelText: '取消',
    onOk () {
      deleteEvalSys({
        evalSysSig: record.evalSysSig
      }).then(res => {
        if(res.code == 200) {
          message.success('删除成功')
          initTableData()
        }else{
          message.error(res.message)
        }
      })
    },
    onCancel () {
    },
  });
  
}

//关键字限制
const validateInput1 = () => {
  let inputValue = formState.value.evalSysKeyword;
  // 去除非法字符，只保留字母、数字和下划线
  inputValue = inputValue.replace(/[^a-zA-Z0-9_]/g, '');
  // 检查是否以字母开头
  if (/^[a-zA-Z]/.test(inputValue)) {
    formState.value.evalSysKeyword = inputValue;
  } else {
    // 不是以字母开头，清空输入
    formState.value.evalSysKeyword = '';
  }
}

const editEvalSys = (record) => {
  modalTitle.value = '编辑体系'
  $router.push({
      path: '/addEvalSys',
      query: {
        id: record.evalSysSig,
        name: record.evalSysNameI18n
      }
    })
}

//保存确认
const handleOk  = () => {
  if(modalTitle.value === '新增体系') {
    saveEvalSys(formState.value).then(res => {
      if(res.code === 200) {
        message.success('保存成功')
        $router.push({
          path: '/addEvalSys',
          query: {
            id: res.data.evalSysSig,
            name: formState.value.evalSysNameI18n
          }
        })
      }else{
        message.error('保存失败')
      }
    }).catch(err => {
      message.error(err)
    })
  }else{
    $router.push({
      path: '/addEvalSys',
      query: {
        id: formState.value.evalSysSig
      }
    })
  }
}

//新增
const addEvalSys = () => {
  modalTitle.value = '新增体系'
  open.value = true
}

const initTableData = () => {
    getAllEvalSys().then(res => {
        if(res.code === 200) {
            tableData.value = res.data
        }else{
            message.error('获取数据失败')
        }
    }).catch(err => {
        message.error(err)
    })
}

</script>

<style scoped>

</style> 