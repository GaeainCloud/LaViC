<template>
  <div class="formationCreate">
    <a-tabs v-model:activeKey="activeKey">
      <a-tab-pane key="1" tab="编队构成">
        <formationTree></formationTree>
      </a-tab-pane>
      <template #rightExtra>
        <a-button type="link" @click="showFormationModal = true" title="新建编队">
          <PartitionOutlined style="font-size: 20px;" />
        </a-button>
      </template>
    </a-tabs>

    <a-modal v-model:open="showFormationModal" :maskClosable="false" title="新建编队">
      <a-form :model="formAtionForm" ref="formAtionFormRef" :rules="rules" :label-col="{ span: 9 }" :wrapper-col="{ span: 16 }" style="padding-top: 10px;" autocomplete="off">
        <a-form-item label="编队编码" name="formationCode">
          <a-input-number placeholder="请输入编队编码" style="width: 100%;" :controls="false" :min="0" :precision="0" v-model:value="formAtionForm.formationCode" />
        </a-form-item>
        <a-form-item label="编队名称" name="formationName">
          <a-input placeholder="请输入编队名称" v-model:value="formAtionForm.formationName" />
        </a-form-item>
        <a-form-item label="编队国际化名称（中文）" name="formationNameI18n">
          <a-input placeholder="请输入编队国际化名称（中文）" v-model:value="formAtionForm.formationNameI18n" />
        </a-form-item>
        <a-form-item label="编队模式" name="formationPattern">
          <a-select placeholder="请选择编队模式" v-model:value="formAtionForm.formationPattern">
            <a-select-option value="0">长僚模式</a-select-option>
            <a-select-option value="1">对等模式</a-select-option>
          </a-select>
        </a-form-item>
      </a-form>
      <template #footer>
        <a-button @click="closeFormationsForm">取消</a-button>
        <a-button type="primary" :loading="formationLoading" @click="handleSubmitFormation">确定</a-button>
      </template>
    </a-modal>
  </div>
</template>

<script setup>
import { ref } from 'vue'
import { message } from 'ant-design-vue'
import { saveFormation } from '../../utils/cesium.js'
import { PartitionOutlined } from '@ant-design/icons-vue'
import formationTree from "./formationTree.vue"
import deepCopy from '/public/js/deepCopy.js'

const activeKey = ref('1')
const showFormationModal = ref(false)
const formAtionFormRef = ref()
const formationLoading = ref(false)

const formAtionForm = ref({
  "formationCode": "",
  "formationName": "",
  "formationNameI18n": "",
  "formationPattern": '0',
  "formationPatternParams": "",
  "formationMembers": []
})

const rules = {
  formationCode: [{ required: true, message: '请输入编队编码', trigger: 'blur' }],
  formationName: [{ required: true, message: '请输入编队名称', trigger: 'blur' }],
  formationNameI18n: [{ required: true, message: '请输入国际化编队名称（中文）', trigger: 'blur' }],
  formationPattern: [{ required: true, message: '请选择编队模式', trigger: 'change' }]
}

const closeFormationsForm = () => {
  showFormationModal.value = false
  formAtionFormRef.value.resetFields()
}

const handleSubmitFormation = () => {
  formAtionFormRef.value.validate().then(() => {
    formationLoading.value = true
    saveFormation(formAtionForm.value).then(res => {
      if (res.code === 200) {
        message.success('新建成功！')
        showFormationModal.value = false
        // 刷新编队树
        const currentKey = deepCopy(activeKey.value)
        activeKey.value = null
        setTimeout(() => {
          activeKey.value = currentKey
        }, 10)
        formationLoading.value = false
        formAtionFormRef.value.resetFields()
      } else {
        message.error(res.message)
      }
    })
  }).catch(() => {
    message.error('请填写完整信息！')
  })
}
</script>

<style lang="scss" scoped>
.ant-tabs {
  :deep(.ant-tabs-nav) {
    margin-bottom: 16px;
  }
}
.formationCreate{
  padding-top: 40px;
}
</style> 