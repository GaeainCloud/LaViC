<template>
    <div class="ooda-inspect">
        <dialog id="ooda_inspect_modal" class="daisy-modal" :open="oodaInspectVisible">
          <div class="daisy-modal-box w-11/12 max-w-5xl">
            <h3 class="text-lg font-bold">OODA闭环检查</h3>
            <div class="py-4">
              <div class="grid grid-cols-12 gap-4">
                <div class="col-span-5">
                  <select v-model="oodaSelectinstance" class="daisy-select daisy-select-bordered w-full" @change="getSelectedInstanceName">
                    <option value="" disabled selected>请选择需要检查的智能体1</option>
                    <option v-for="item in oodaInstenceList1" 
                            :key="item.agentKey" 
                            :value="item.agentKey"
                            :disabled="oodaSelectinstance2 === item.agentKey">
                      {{ item.agentName }}
                    </option>
                  </select>
                </div>
                <div class="col-span-2"></div>
                <div class="col-span-5">
                  <select v-model="oodaSelectinstance2" class="daisy-select daisy-select-bordered w-full" @focus="initInsList2" @change="getSelectedInstance2Name">
                    <option value="" disabled selected>请选择需要检查的智能体2</option>
                    <option v-for="item in oodaInstenceList2" 
                            :key="item.agentKey" 
                            :value="item.agentKey"
                            :disabled="oodaSelectinstance === item.agentKey">
                      {{ item.agentName }}
                    </option>
                  </select>
                </div>
                
              </div>
              
              <!-- 检查结果区域 -->
              <div class="mt-6">
                <!-- 1指向2 -->
                <div class="grid grid-cols-12 gap-4 mb-6">
                  <div class="col-span-5">
                    <div class="daisy-card daisy-bg-base-100 shadow-md">
                      <div class="daisy-card-title p-3 daisy-bg-base-200 rounded-t-lg">
                        {{ oodaSelectinstanceName || '智能体1' }}
                      </div>
                      <div class="daisy-card-body p-0">
                        <ul class="daisy-menu bg-base-100">
                          <li v-for="(item, index) in instance1Smds" :key="index" class="px-4 py-2 border-b border-base-200">
                            <span>感知域{{ index + 1 }} (用途：{{ item.frqusageName }})</span>
                          </li>
                          <li v-if="instance1Smds.length === 0" class="px-4 py-2 text-gray-500">暂无数据</li>
                        </ul>
                      </div>
                    </div>
                  </div>
                  <div class="col-span-2 flex justify-center items-center">
                    <div class="text-2xl font-bold" :class="{'text-success': instance1Smds.length > 0 && instance2Oodas.length > 0, 'text-gray-400': !(instance1Smds.length > 0 && instance2Oodas.length > 0)}">
                      <svg xmlns="http://www.w3.org/2000/svg" class="h-8 w-8" fill="none" viewBox="0 0 24 24" stroke="currentColor">
                        <path stroke-linecap="round" stroke-linejoin="round" stroke-width="2" d="M13 7l5 5m0 0l-5 5m5-5H6" />
                      </svg>
                    </div>
                  </div>
                  <div class="col-span-5">
                    <div class="daisy-card daisy-bg-base-100 shadow-md">
                      <div class="daisy-card-title p-3 daisy-bg-base-200 rounded-t-lg">
                        {{ oodaSelectinstance2Name || '智能体2' }}
                      </div>
                      <div class="daisy-card-body p-0">
                        <ul class="daisy-menu bg-base-100">
                          <li v-for="(item, index) in instance2Oodas" :key="index" class="px-4 py-2 border-b border-base-200">
                            <span>{{ item.oodaName || 'OODA' + (index + 1) }}</span>
                          </li>
                          <li v-if="instance2Oodas.length === 0" class="px-4 py-2 text-gray-500">暂无数据</li>
                        </ul>
                      </div>
                    </div>
                  </div>
                </div>
                
                <!-- 2指向1 -->
                <div class="grid grid-cols-12 gap-4">
                  <div class="col-span-5">
                    <div class="daisy-card daisy-bg-base-100 shadow-md">
                      <div class="daisy-card-title p-3 daisy-bg-base-200 rounded-t-lg">
                        {{ oodaSelectinstanceName || '智能体1' }}
                      </div>
                      <div class="daisy-card-body p-0">
                        <ul class="daisy-menu bg-base-100">
                          <li v-for="(item, index) in instance1Oodas" :key="index" class="px-4 py-2 border-b border-base-200">
                            <span>{{ item.oodaName || 'OODA' + (index + 1) }}</span>
                          </li>
                          <li v-if="instance1Oodas.length === 0" class="px-4 py-2 text-gray-500">暂无数据</li>
                        </ul>
                      </div>
                    </div>
                  </div>
                  <div class="col-span-2 flex justify-center items-center">
                    <div class="text-2xl font-bold" :class="{'text-success': instance2Smds.length > 0 && instance1Oodas.length > 0, 'text-gray-400': !(instance2Smds.length > 0 && instance1Oodas.length > 0)}">
                      <svg xmlns="http://www.w3.org/2000/svg" class="h-8 w-8" fill="none" viewBox="0 0 24 24" stroke="currentColor">
                        <path stroke-linecap="round" stroke-linejoin="round" stroke-width="2" d="M11 17l-5-5m0 0l5-5m-5 5h12" />
                      </svg>
                    </div>
                  </div>
                  <div class="col-span-5">
                    <div class="daisy-card daisy-bg-base-100 shadow-md">
                      <div class="daisy-card-title p-3 daisy-bg-base-200 rounded-t-lg">
                        {{ oodaSelectinstance2Name || '智能体2' }}
                      </div>
                      <div class="daisy-card-body p-0">
                        <ul class="daisy-menu bg-base-100">
                          <li v-for="(item, index) in instance2Smds" :key="index" class="px-4 py-2 border-b border-base-200">
                            <span>感知域{{ index + 1 }} (用途：{{ item.frqusageName }})</span>
                          </li>
                          <li v-if="instance2Smds.length === 0" class="px-4 py-2 text-gray-500">暂无数据</li>
                        </ul>
                      </div>
                    </div>
                  </div>
                </div>
              </div>
            </div>
            
            <!-- 底部操作区 -->
            <div class="daisy-modal-action">
              <!-- <form method="dialog"> -->
                <button class="daisy-btn mr-2" @click="handleCancel">关闭</button>
                <button @click="handleSubmitInspect" class="daisy-btn daisy-btn-primary">
                    检查
                  </button>
              <!-- </form> -->
            </div>
          </div>
        </dialog>
    </div>
</template>

<script setup>
import { ref, onMounted, computed, defineEmits, defineProps, watch } from 'vue';
import { getAgentOoda, getAllAgent } from '../../utils/cesium.js';
import deepCopy from '/public/js/deepCopy.js';//深拷贝 
import { message } from 'ant-design-vue';

//接受父组件传递过来的数据
const props = defineProps({
  showOODAInspect: Boolean
})
const emit = defineEmits(['close']);

const oodaInspectVisible = computed(() => props.showOODAInspect);

// 监听modal的打开状态，当为true时初始化数据
watch(() => props.showOODAInspect, (newVal) => {
  if (newVal) {
    initInstenceList();
  }
});

let oodaSelectinstance = ref('');
let oodaSelectinstance2 = ref('');
let oodaInstenceList1 = ref([]);
let oodaInstenceList2 = ref([]);
let oodaSelectinstanceName = ref('');
let oodaSelectinstance2Name = ref('');
let instance1Smds = ref([]);
let instance2Oodas = ref([]);
let instance1Oodas = ref([]);
let instance2Smds = ref([]);

onMounted(() => {
  initInstenceList();
});

// 当选择智能体1时获取名称
const getSelectedInstanceName = () => {
  const selectedItem = oodaInstenceList1.value.find(item => item.agentKey === oodaSelectinstance.value);
  if (selectedItem) {
    oodaSelectinstanceName.value = selectedItem.agentName;
  }
};

// 当选择智能体2时获取名称
const getSelectedInstance2Name = () => {
  const selectedItem = oodaInstenceList2.value.find(item => item.agentKey === oodaSelectinstance2.value);
  if (selectedItem) {
    oodaSelectinstance2Name.value = selectedItem.agentName;
  }
};

// 初始化实例列表2
const initInsList2 = () => {
  oodaInstenceList2.value = deepCopy(oodaInstenceList1.value);
};

// 初始化实例列表1
const initInstenceList = async () => {
  try {
    let res = await getAllAgent({
      agentKwd: '',
      campSig: null,
      pageNum: 1,
      pageSize: 9999
    });
    
    if (res && res.data) {
      oodaInstenceList1.value = res.data.content;
      oodaInstenceList2.value = deepCopy(oodaInstenceList1.value);

    } else {
      message.error('获取智能体列表失败');
    }
  } catch (error) {
    console.error('获取智能体列表出错:', error);
    message.error('获取智能体列表出错');
  }
};

// 点击取消按钮关闭OODA检查弹窗
const handleCancel = () => {
  document.getElementById('ooda_inspect_modal').close();
  emit('close');
};

// 点击提交按钮，调用 getAgentOoda 接口，获取 OODA 闭环检查结果
const handleSubmitInspect = () => {
  // 检查是否选择了两个智能体
  if (!oodaSelectinstance.value || !oodaSelectinstance2.value) {
    message.warning('请选择两个不同的智能体进行检查');
    return;
  }

  // 清空上次的检查结果
  instance1Smds.value = [];
  instance2Oodas.value = [];
  instance1Oodas.value = [];
  instance2Smds.value = [];
  
  // 调用API获取检查结果
  getAgentOoda({
    agentKey1: oodaSelectinstance.value,
    agentKey2: oodaSelectinstance2.value
  }).then(res => {
    if (res.code === 200) {
      // 处理检查结果
      if (res.data.inst1ToInst2) {
        res.data.inst1ToInst2.forEach(item => {
          instance1Smds.value.push(...(item.smds || []));
          instance2Oodas.value.push(...(item.oodas || []));
        });
      }
      
      if (res.data.inst2ToInst1) {
        res.data.inst2ToInst1.forEach(item => {
          instance2Smds.value.push(...(item.smds || []));
          instance1Oodas.value.push(...(item.oodas || []));
        });
      }
      
      // 更新频率用途名称
      updateFrqusageNames(instance1Smds.value);
      updateFrqusageNames(instance2Smds.value);
      
      message.success('OODA检查完成！');
    } else {
      message.error(res.message || 'OODA检查失败');
    }
  }).catch(error => {
    console.error('OODA检查出错:', error);
    message.error('OODA检查出错');
  });
};

// 更新频率用途名称
const updateFrqusageNames = (array) => {
  if (!array || !array.length) return;
  
  array.forEach(item => {
    switch (item.frqusage) {
      case 0:
        item.frqusageName = '未定义';
        break;
      case 1:
        item.frqusageName = '回波';
        break;
      case 2:
        item.frqusageName = '干扰';
        break;
      case 3:
        item.frqusageName = '压制';
        break;
      case 5:
        item.frqusageName = '振动';
        break;
      case 6:
        item.frqusageName = '微波烧蚀';
        break;
      case 7:
        item.frqusageName = '激波';
        break;
      case 8:
        item.frqusageName = '感知';
        break;
      case 9:
        item.frqusageName = '爆炸';
        break;
      case 253:
        item.frqusageName = '空间覆盖';
        break;
      case 254:
        item.frqusageName = '通信';
        break;
      case 255:
        item.frqusageName = '红外辐射';
        break;
      default:
        item.frqusageName = '未知模式';
    }
  });
};
</script>

<style scoped>
</style>