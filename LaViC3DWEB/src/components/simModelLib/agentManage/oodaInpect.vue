<template>
    <div class="ooda-inspect">
        <a-modal v-model:visible="oodaInspectVisible" style="width: 60%;" @cancel="handleCancel" :footer="false" :maskClosable="false" title="OODA闭环检查" >
          <div>
            <div>
              <a-row>
                <a-col :span="10">
                  <a-select v-model:value="oodaSelectinstance" style="width: 100%;" allowClear placeholder="请选择需要检查的智能体1">
                    <a-select-option v-for="item in oodaInstenceList1" @click="getInstanceName(item)" :disabled="oodaSelectinstance2 == item.agentKey" :key="item.agentKey" :value="item.agentKey">{{ item.agentName }}</a-select-option>
                  </a-select>
                </a-col>
                <a-col :span="2"></a-col>
                <a-col :span="10">
                  <a-select v-model:value="oodaSelectinstance2" @focus="initInsList2" allowClear placeholder="请选择需要检查的智能体2" style="width: 100%;" >
                    <a-select-option v-for="item in oodaInstenceList2" @click="getInstanceName2(item)" :disabled="oodaSelectinstance == item.agentKey" :key="item.agentKey" :value="item.agentKey">{{ item.agentName }}</a-select-option>
                  </a-select>
                </a-col>
                <a-col :span="2">
                  <a-button title="检查" type="primary" style="margin-left: 10px;" @click="handleSubmitInspect">
                    <SwapOutlined />
                  </a-button>
                </a-col>
              </a-row>
            </div>
            <div style="margin-top: 20px;color: #fff !important;">
              <!-- 1指向2 -->
              <a-row>
                <a-col :span="10">
                  <a-list size="small" bordered :data-source="instance1Smds">
                    <template #renderItem="{ item,index }">
                      <a-list-item>{{ '感知域' + (index + 1) + ' ' + '(用途：'+ item.frqusageName  +')' }}</a-list-item>
                    </template>
                    <template #header>
                      <div>{{ oodaSelectinstanceName }}</div>
                    </template>
                  </a-list>
                </a-col>
                <a-col style="display: flex;align-items: center;justify-content: center;" :span="2">
                  <ArrowRightOutlined :style="arrowStyle" />
                </a-col>
                <a-col :span="10">
                  <a-list size="small" bordered :data-source="instance2Oodas">
                    <template #renderItem="{ item,index }">
                      <a-list-item>{{ 'OODA' + (index+1) }}</a-list-item>
                    </template>
                    <template #header>
                      <div>{{  oodaSelectinstance2Name }}</div>
                    </template>
                  </a-list>
                </a-col>
              </a-row>
              <a-row style="margin-top: 20px;">
                <a-col :span="10">
                  <a-list size="small" bordered :data-source="instance1Oodas">
                    <template #renderItem="{ item,index }">
                      <a-list-item>{{ 'OODA' + (index + 1) }}</a-list-item>
                    </template>
                    <template #header>
                      <div>{{ oodaSelectinstanceName }}</div>
                    </template>
                  </a-list>
                </a-col>
                <a-col style="display: flex;align-items: center;justify-content: center;" :span="2">
                  <ArrowLeftOutlined :style="arrow2Style" />
                </a-col>
                <a-col :span="10">
                  <a-list size="small" bordered :data-source="instance2Smds">
                    <template #renderItem="{ item,index }">
                      <a-list-item>{{ '感知域' + (index+1) + ' ' + '(用途：'+ item.frqusageName  +')' }}</a-list-item>
                    </template>
                    <template #header>
                      <div>{{ oodaSelectinstance2Name }}</div>
                    </template>
                  </a-list>
                </a-col>
              </a-row>
            </div>
          </div>
        </a-modal>
    </div>
</template>

<script setup>
import { ref,onMounted,computed,defineEmits,defineProps,toRefs } from 'vue';
import { getAgentOoda,getAllAgents } from "../../utils/api.js";
import { ArrowLeftOutlined,ArrowRightOutlined,SwapOutlined } from '@ant-design/icons-vue';
import deepCopy from '/public/js/deepCopy.js';//深拷贝 

//接受父组件传递过来的数据
const props = defineProps({
  showOODAInspect: Boolean
})
const emit = defineEmits(['close']);

let oodaInspectVisible = toRefs(props).showOODAInspect;
let oodaSelectinstance = ref(null);
let oodaSelectinstance2 = ref(null);
let oodaInstenceList1 = ref([]);
let oodaInstenceList2 = ref([]);
let oodaSelectinstanceName = ref('');
let oodaSelectinstance2Name = ref('');
let instance1Smds = ref([]);
let instance2Oodas = ref([]);
let instance1Oodas = ref([]);
let instance2Smds = ref([]);
const arrowStyle = computed(() => {
  return {
    fontSize: '24px',
    fontWeight: '600',
    color: instance1Smds.value.length > 0 && instance2Oodas.value.length > 0 ? 'green' : '#fff'
  };
});
const arrow2Style = computed(() => {
  return {
    fontSize: '24px',
    fontWeight: '600',
    color: instance2Smds.value.length > 0 && instance1Oodas.value.length > 0 ? 'green' : '#fff'
  };
});

onMounted(() => {
    initInstenceList()
});

//选中OODA后获取到实例的名称2
const getInstanceName2 = (item) => {
  oodaSelectinstance2Name.value = item.agentName
}

//选中OODA后获取到实例的名称
const getInstanceName = (item) => {
  oodaSelectinstanceName.value = item.agentName 
}

// 初始化实例列表2
const initInsList2 = () => {
  oodaInstenceList2.value = deepCopy(oodaInstenceList1.value)
}

// 初始化实例列表1
const initInstenceList = async () => {
    let res = await getAllAgents({
        agentKwd: '',
        campSig: null,
    })
    oodaInstenceList1.value = res.data.content
}

// 点击取消按钮关闭OODA检查弹窗
const handleCancel = () => {
  oodaInspectVisible.value = false;
  emit('close')
};

// 点击提交按钮，调用 getAgentOoda 接口，获取 OODA 闭环检查结果
const handleSubmitInspect = () => {
  instance1Smds.value = [];
  instance2Oodas.value = [];
  instance1Oodas.value = [];
  instance2Smds.value = [];
  getAgentOoda({
    agentKey1: oodaSelectinstance.value,
    agentKey2: oodaSelectinstance2.value
  }).then(res => {
    if (res.code === 200) {
      
      res.data.inst1ToInst2.forEach(item => {
        instance1Smds.value.push(...item.smds);
        instance2Oodas.value.push(...item.oodas);
      });
      res.data.inst2ToInst1.forEach(item => {
        instance2Smds.value.push(...item.smds);
        instance1Oodas.value.push(...item.oodas);
      });
      //循环smds数组，判断其中的mode值，根据参数值判断
      updateFrqusageNames(instance1Smds.value);
      updateFrqusageNames(instance2Smds.value);
      message.success('OODA检查完成！')
    }else {
      message.error(res.message)
    }
  })
}

//判断修改类型
const updateFrqusageNames = (array) => {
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
        item.frqusageName = '未知模式'; // 可选的默认情况
    }
  });
};

</script>

<style scoped>
</style>