<template>
  <a-form ref="formRef" :model="agentConfig" :label-col="{ style: { width: '160px', } }" name="basic"
    :rules="agentRules" autocomplete="off">
    <a-form-item>
      <template #label>
        <span style="color: red;">*</span>
        <span>{{ $t('message.agentKey') }}</span>
      </template>
      <a-input disabled v-model:value="agentConfig.agentKey" />
    </a-form-item>
    <a-form-item name="agentKeyword" label="标识符名称">
      <a-input @input="validateInput3" placeholder="以字母开头" v-model:value="agentConfig.agentKeyword" />
    </a-form-item>
    <a-form-item name="agentName" :label="$t('message.agentName')">
      <a-input @input="changTreeNodeName(agentConfig.agentName)" v-model:value="agentConfig.agentName" />
    </a-form-item>
    <a-form-item name="agentNameI18n" :label="$t('message.agentNameI18n')">
      <a-input v-model:value="agentConfig.agentNameI18n" />
    </a-form-item>
    <a-form-item>
      <template #label>
        <span style="color: red;">*</span>
        <span>{{ $t('message.agentType') }}</span>
      </template>
      <a-radio-group disabled v-model:value="agentConfig.agentType">
        <a-radio :value="'Instagent'">装备智能体</a-radio>
        <a-radio :value="'Scene'">场景智能体</a-radio>
      </a-radio-group>
    </a-form-item>

    <a-form-item name="agentCamp" label="参与方">
      <a-select v-model:value="agentConfig.agentCamp" style="width: 100%;" @change="agentCampChange">
        <a-select-option v-for="(item) in selectcampList" :key="item.campSig" :value="item.campSig">
          <div style="display:flex;align-items: center;">
            <img style="width:1rem;margin-right: 10px;" :src="item.campIcon" />
            <span>{{ item.campName }}</span>
          </div>
        </a-select-option>
      </a-select>
    </a-form-item>

    <a-form-item name="businessType" v-if="simPage == 1" label="装备类型">
      <a-select
        v-model:value="agentConfig.businessType"
        style="width: 100%;"
        placeholder="请选择或添加装备类型"
        @change="businessTypeChange"
      >
        <a-select-option
          v-for="opt in businessTypeOptions"
          :key="String(opt.value)"
          :value="opt.value"
        >
          <div style="display:flex;align-items:center;justify-content:space-between;width:100%;">
            <span>{{ opt.label }}</span>
            <a-popconfirm
              v-if="isUpdate"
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
          <a-space style="padding: 4px 8px" v-if="isUpdate">
            <a-input ref="businessTypeInputRef" v-model:value="newBusinessTypeNameModel" placeholder="请输入类型名称" />
            <a-button type="text" @click="handleAddBusinessTypeInner">
              添加
            </a-button>
          </a-space>
        </template>
      </a-select>
    </a-form-item>

    <a-form-item>
      <template #label>
        <span style="color: red;">*</span>
        <span>装备分类</span>
      </template>
      <agentJetds :jetdsList="agentConfig.agentJetdsCodes" :axnList="filteredAxnList" />
    </a-form-item>
    <a-form-item label="是否自定义上传模型" required v-if="agentConfig.agentType !== 'Scene'">
      <a-radio-group v-model:value="agentConfig.isCustomModel">
        <a-radio value="1">是</a-radio>
        <a-radio value="0">否</a-radio>
      </a-radio-group>
    </a-form-item>
    <div v-if="agentConfig.agentType !== 'Scene'">
      <a-form-item label="选择已有仿真模型" required v-if="agentConfig.isCustomModel === '0'">
        <a-select
          v-model:value="agentConfig.agentModelKey"
          placeholder="请选择仿真模型"
          show-search
          :filter-option="filterSimulationModels"
        >
          <a-select-option v-for="model in simulationModels" :key="model.agentKey" :value="model.agentKey">
            {{ model.agentName }}
          </a-select-option>
        </a-select>
      </a-form-item>

      <a-form-item label="自定义上传模型" v-if="agentConfig.isCustomModel === '1'">
        <CustomUpload
          :initialData="uploadData"
          @change="handleUploadChange"
        />
      </a-form-item>
    </div>

    <a-form-item label="进近距离">
      <a-row>
        <a-col :span="23">
          <a-input-number style="width:100%;" v-model:value="agentConfig.stopCond.vicinityDist" />
        </a-col>
        <a-col :span="1">
          &nbsp;m
        </a-col>
      </a-row>
    </a-form-item>
    <a-form-item label="是否使用情报板">
      <a-switch v-model:checked="agentConfig.useIb" checked-children="是" un-checked-children="否" />
    </a-form-item>
    <a-form-item label="智能体描述">
      <a-textarea v-model:value="agentConfig.agentDesc" placeholder="please input text" :rows="4" />
    </a-form-item>
  </a-form>
</template>

<script setup>
import { computed, defineComponent, nextTick, ref } from 'vue'
import agentJetds from './agentJetds.vue'
import CustomUpload from '../CustomUpload.vue'

const props = defineProps({
  agentConfig: { type: Object, required: true },
  agentRules: { type: Object, default: () => ({}) },
  simPage: { type: [Number, String], default: null },
  selectcampList: { type: Array, default: () => [] },
  filteredAxnList: { type: Array, default: () => [] },
  businessTypeOptions: { type: Array, default: () => [] },
  newBusinessTypeName: { type: [String, Object], default: '' },
  isUpdate: { type: Boolean, default: false },
  simulationModels: { type: Array, default: () => [] },
  uploadData: { type: Object, default: () => ({}) },
  validateInput3: { type: Function, required: true },
  changTreeNodeName: { type: Function, required: true },
  agentCampChange: { type: Function, required: true },
  businessTypeChange: { type: Function, required: true },
  handleDeleteBusinessType: { type: Function, required: true },
  filterSimulationModels: { type: Function, required: true },
  handleAddBusinessType: { type: Function, required: true },
  handleUploadChange: { type: Function, required: true }
})

const emit = defineEmits(['update:newBusinessTypeName'])

const formRef = ref(null)
const businessTypeInputRef = ref(null)

const newBusinessTypeNameModel = computed({
  get: () => props.newBusinessTypeName,
  set: (v) => emit('update:newBusinessTypeName', v)
})

const VNodes = defineComponent({
  name: 'VNodes',
  props: { vnodes: { type: Object, required: true } },
  render () { return this.vnodes }
})

const handleAddBusinessTypeInner = async () => {
  await props.handleAddBusinessType()
  await nextTick()
  if (businessTypeInputRef.value?.focus) businessTypeInputRef.value.focus()
}

defineExpose({
  validateFields: (names) => formRef.value?.validateFields(names)
})
</script>
