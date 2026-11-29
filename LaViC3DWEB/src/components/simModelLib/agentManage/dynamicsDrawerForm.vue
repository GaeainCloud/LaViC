<template>
    <div class="dynamics-drawer-form">
        <a-drawer width="40%" :mask="false" :title="title" :visible="isOODAofAxns == 9 || isOODAofAxns == 18" @close="closeDrawer">
            <template v-if="statusType == 'update'" #extra>
                <a-button style="margin-right: 8px" @click="closeDrawer">取消</a-button>
                <a-button type="primary" @click="onSubmit">保存</a-button>
            </template>
            <a-form :model="agentConfig" :label-col="{ style: { width: '160px', } }" v-if="isOODAofAxns == 9" name="basic" autocomplete="off">
                <a-form-item label="是否可以发送操作指令">
                <a-switch v-model:checked="agentConfig.operatable" checked-children="是" un-checked-children="否" />
                </a-form-item>
                <!-- <a-form-item label="初始动力学">
                    <a-input :placeholder="$t('message.pleaseEnter') + $t('message.initDynamics')" v-model:value="agentConfig.initDynamics" />
                    </a-form-item> -->
                <a-form-item label="停止类型">
                <a-select ref="select" v-model:value="agentConfig.stopCond.stopCondType" style="width: 300px">
                    <a-select-option :value="0">航路最终点抵达后停止</a-select-option>
                    <a-select-option :value="1">附着到其他实体后停止</a-select-option>
                    <a-select-option :value="2">爆炸停止</a-select-option>
                </a-select>
                </a-form-item>
                <!-- <a-form-item label="是否已经停止推演">
                    <a-switch v-model:checked="agentConfig.stopCond.stopped" checked-children="是" un-checked-children="否"  />
                    </a-form-item> -->
            </a-form>
            <dynamicsPage 
            v-show="isOODAofAxns == 18 && dynamicsData" 
            :dynamicsData="dynamicsData" 
            />
        </a-drawer>
    </div>
</template>

<script setup>
import { ref, toRefs, onMounted, reactive, defineEmits, defineProps, watch, provide, defineExpose, nextTick } from "vue"
import { useI18n } from "vue-i18n";
import { useRouter, useRoute } from 'vue-router';
import deepCopy from '/public/js/deepCopy.js';//深拷贝
import { PlusOutlined, DownOutlined, ExclamationCircleOutlined } from '@ant-design/icons-vue';
import { message, Modal } from 'ant-design-vue';
import { getAllVariable, getVariableById, saveVariable, updateVariable,getPluginByType } from '../../../utils/api'
import dynamicsPage from './dynamicsPage.vue';//动力学
const formRef = ref()
const route = useRoute()
const router = useRouter()
let statusType = ref(route.query.status || 'update')
const emit = defineEmits(['closeDrawerForm', 'saveMenu','dynamicSubmit'])
//参数区域
const { t } = useI18n();
//想要暴露的方法
defineExpose({
});

const props = defineProps({
    agentConfig: {
        type: Object,
        default: () => { }
    },
    isOODAofAxns: { type: Number },
    selectedKeys: { type: Array },
    agentTreeData: { type: Object },
});
let agentConfig = toRefs(props).agentConfig
let selectedKeys = ref([])
let agentTreeData = toRefs(props).agentTreeData
const isOODAofAxns = toRefs(props).isOODAofAxns
let dynamicsData = ref({})
let title = ref('动力学通用配置')
//生命周期
onMounted(() => {
    if (props.isOODAofAxns == 18) {
      title.value = '动力学配置'
      const selectedId = props.selectedKeys[0]
      const node = findNodeById(agentTreeData.value.children, selectedId)
      if (node) {
        if (!node.dynamics) {
          node.dynamics = {
            dynKeyword: '',
            dynPluginName: '',
            dynAsDefault: false,
            dynSettings: '{}'
          }
        }
        dynamicsData.value = node.dynamics
      }
    } else if (props.isOODAofAxns == 9) {
      title.value = '动力学通用配置'
    }
  })

//点击子组件中的取消按钮后，要去调用父组件中的取消按钮
const closeDrawer = () => {
    isOODAofAxns.value = 0
    emit('closeDrawerForm')
}

// 保存的校验
const validateDynamics = (nodes) => {
    const keywords = new Set();
    const errors = [];
    const validateNode = (node) => {
        if (node.dynamics) {
            if (!node.dynamics.dynKeyword) {
                errors.push(`请填写必填项`);
            } else if (keywords.has(node.dynamics.dynKeyword)) {
                errors.push(`动力学关键字重复: ${node.dynamics.dynKeyword}！`);
            } else {
                keywords.add(node.dynamics.dynKeyword);
            }
        }
        if (node.children) {
            node.children.forEach(validateNode);
        }
    };
    nodes.forEach(validateNode);
    return errors;
};

// 点击保存，调用父组件的总体保存，并需要把修改的数据同步给父组件
const onSubmit = () => {
    const selectedId = props.selectedKeys[0];
    const node = findNodeById(agentTreeData.value.children, selectedId);
    if (node) {
        node.dynamics = dynamicsData.value;
    }
    const errors = validateDynamics(agentTreeData.value.children);
    if (errors.length > 0) {
        errors.forEach(error => message.error(error));
        return;
    }
    emit('dynamicSubmit', agentTreeData.value.children)
}

// 递归查找树节点
const findNodeById = (nodes, id) => {
  for (const node of nodes) {
    if (node.key === id) {
      return node;
    }
    if (node.children) {
      const found = findNodeById(node.children, id);
      if (found) {
        return found;
      }
    }
  }
  return null;
};

watch(() => props.isOODAofAxns, (newValue) => {
    isOODAofAxns.value = newValue
    if (newValue == 18) {
        title.value = '动力学配置'
        const selectedId = props.selectedKeys[0]
        const node = findNodeById(agentTreeData.value.children, selectedId)
        if (node) {
          if (!node.dynamics) {
            node.dynamics = {
              dynKeyword: '',
              dynPluginName: '',
              dynAsDefault: false,
              dynSettings: '{}'
            }
          }
          dynamicsData.value = node.dynamics
        }
    } else if (newValue == 9) {
      title.value = '动力学通用配置'
    }
}, { immediate: true })
</script>

<style lang="scss" scoped></style>