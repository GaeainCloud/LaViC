<template>
  <div v-if="visible" class="fixed inset-0 z-50 flex items-center justify-center bg-black/50">
    <div class="bg-base-100 rounded-2xl w-full max-w-4xl mx-4 border border-base-300 max-h-[80vh] overflow-hidden shadow-2xl flex flex-col">
      <div class="p-6 border-b border-base-200 shrink-0">
        <h2 class="text-xl font-bold text-base-content">{{ modalTitle }}</h2>
        <p class="text-gray-500 mt-2 text-sm">{{ modalSubtitle }}</p>
      </div>

      <div class="flex-1 overflow-hidden flex">
        <!-- <div class="w-48 border-r border-base-200 bg-base-50 p-4 space-y-2 shrink-0">
          <button
            class="w-full text-left px-4 py-3 rounded-lg transition-colors flex items-center gap-3 bg-primary/10 text-primary font-bold"
          >
            <i class="fas fa-sitemap"></i>
            从实例选择
          </button>
        </div> -->

        <div class="flex-1 overflow-hidden flex flex-col">
          <div class="flex-1 flex overflow-hidden">
            <div class="w-1/3 border-r border-base-200 overflow-y-auto p-4">
              <h3 class="font-bold text-sm text-gray-500 mb-3 uppercase">仿真实例</h3>
              <a-tree
                :tree-data="instanceTree"
                :field-names="{ title: 'name', key: 'id', children: 'children' }"
                v-model:expandedKeys="expandedKeys"
                block-node
                @expand="handleTreeExpand"
                @select="onTreeSelect"
              >
                <template #title="{ name, data }">
                  <span v-if="data.isCamp" class="font-bold flex items-center gap-1" :style="{ color: data.color || '#333' }">
                    <img v-if="data.icon" :src="data.icon" class="w-4 h-4 object-contain" @error="$event.target.style.display='none'" />
                    <i v-else class="fas fa-flag text-info"></i>
                    {{ name }}
                  </span>
                  <span v-else :class="{'font-bold': data.level === 1, 'text-base-content': true}">
                    <i v-if="data.children && data.children.length > 0" class="fas fa-sitemap text-gray-400 mr-1"></i>
                    <i v-else class="fas fa-plane mr-1"></i>
                    {{ name }}
                  </span>
                </template>
              </a-tree>
            </div>

            <div class="flex-1 overflow-hidden flex flex-col p-4 bg-base-100">
              <h3 class="font-bold text-sm text-gray-500 mb-3 uppercase">
                {{ selectedInstance ? `${selectedInstance.name} 的可用${type === 'observation' ? '变量' : '指令'}` : '请选择一个实例' }}
              </h3>

              <div v-if="selectedInstance" class="flex flex-col h-full overflow-hidden p-2">
                <!-- 搜索栏 -->
                <div v-if="type === 'observation'"  class="mb-2 flex items-center gap-2 w-full">
                   <select 
                     v-if="type === 'observation'" 
                     v-model="selectedProto" 
                     placeholder="请选择"
                     class="daisy-select daisy-select-bordered daisy-select-sm w-40 shrink-0" 
                     @change="handleProtoChange"
                   >
                     <option v-for="opt in protoOptions" :key="opt.value" :value="opt.value">{{ opt.name + ' (' + opt.value + ')' }}</option>
                   </select>
                   <div class="join flex-1 flex">
                     <input 
                       :disabled="type === 'observation' && selectedProto === CUSTOM_PROTO_VALUE"
                       v-model="searchKeyword" 
                       @keyup.enter="handleSearch" 
                       type="text" 
                       :placeholder="type === 'observation' ? '搜索变量名...' : '搜索动作...'" 
                       class="daisy-input daisy-input-bordered daisy-input-sm join-item flex-1 min-w-0" 
                     />
                     <button class="daisy-btn daisy-btn-sm daisy-btn-square join-item shrink-0" @click="handleSearch">
                       <i class="fas fa-search"></i>
                     </button>
                   </div>
                </div>

                <div v-if="type === 'observation' && selectedProto === CUSTOM_PROTO_VALUE" class="mt-2 flex-1 flex flex-col min-h-0">
                  <div class="text-xs text-gray-500 mb-2">自定义观测脚本</div>
                  <div class="flex-1 relative min-h-0">
                    <GaeaScript2Editor
                      v-model="customScriptCode"
                      :check-type="'python'"
                      height="100%"
                      :show-fullscreen="false"
                      :enable-intelli-sense="true"
                    />
                  </div>
                  
                </div>

                <!-- 列表 -->
                <div v-if="!(type === 'observation' && selectedProto === CUSTOM_PROTO_VALUE)" class="flex-1 overflow-y-auto pr-2 flex flex-col">
                  <!-- 已选数量提示条 -->
                  <div v-if="selectedVariables.length > 0" class="bg-primary/10 px-3 py-2 rounded-lg mb-2 text-sm flex flex-col gap-2 shrink-0">
                    <div class="flex items-center justify-between">
                       <span class="font-bold text-primary">已选择 {{ selectedVariables.length }} 项</span>
                       <button class="btn btn-xs btn-ghost text-primary hover:bg-primary/20" @click="selectedVariables = []">清空</button>
                    </div>
                    <div class="flex flex-wrap gap-2 max-h-24 overflow-y-auto custom-scrollbar p-1">
                       <div v-for="(v, k) in selectedVariables" :key="v.selectionKey || k" class="inline-flex items-center gap-1 bg-base-100 border border-base-300 px-2 py-1 rounded text-xs text-base-content shadow-sm">
                          <span class="truncate max-w-[140px] font-medium" :title="v.name">{{ v.name }}</span>
                          <span class="cursor-pointer flex items-center justify-center w-4 h-4 rounded-full hover:bg-base-200 text-base-content/40 hover:text-error transition-colors" @click.stop="removeSelection(v)">
                              <i class="fas fa-times text-[10px]"></i>
                          </span>
                       </div>
                    </div>
                  </div>

                  <div class="grid grid-cols-1 gap-2 flex-1 overflow-y-auto content-start">
                    <div
                      v-for="(item, idx) in availableItems"
                      :key="idx"
                      class="flex items-center justify-between p-3 rounded-lg border border-base-200 cursor-pointer transition-all hover:shadow-md h-fit"
                      :class="{'border-primary bg-primary/5': isSelected(item)}"
                      @click="toggleSelection(item)"
                    >
                      <div>
                        <div class="font-bold text-sm">{{ item.name }}</div>
                        <div class="text-xs text-gray-500">{{ item.type }} • {{ item.desc }}</div>
                      </div>
                      <div v-if="isSelected(item)" class="text-primary">
                        <i class="fas fa-check-circle"></i>
                      </div>
                    </div>
                    <div v-if="availableItems.length === 0" class="text-center py-8 text-gray-400 text-sm">
                      暂无数据
                    </div>
                  </div>
                </div>

                <!-- 分页 (仅 Observation 显示) -->
                <div v-if="type === 'observation' && total > 0" class="mt-2 flex justify-center shrink-0">
                   <div class="daisy-join">
                     <button class="daisy-join-item daisy-btn daisy-btn-xs" :disabled="currentPage === 1" @click="handlePageChange(currentPage - 1)">«</button>
                     <button class="daisy-join-item daisy-btn daisy-btn-xs bg-base-100 no-animation">第 {{ currentPage }} 页</button>
                     <button class="daisy-join-item daisy-btn daisy-btn-xs" :disabled="currentPage * pageSize >= total" @click="handlePageChange(currentPage + 1)">»</button>
                   </div>
                </div>
              </div>
              <div v-else class="flex flex-col items-center justify-center h-64 text-gray-400">
                <i class="fas fa-arrow-left text-2xl mb-2">
                </i>
                <span>请先从左侧选择一个仿真实例</span>
              </div>
            </div>
          </div>
        </div>
      </div>

      <div class="p-6 border-t border-base-200 flex justify-end space-x-4 bg-base-50 shrink-0">
        <button class="daisy-btn daisy-btn-ghost" @click="closeModal">取消</button>
        <button class="daisy-btn daisy-btn-primary px-8" @click="confirmTreeAdd()" :disabled="!canConfirm">
          确认添加
        </button>
      </div>
    </div>
  </div>
</template>

<script setup>
import { ref, computed, watch, onMounted } from 'vue';
import { useStore } from 'vuex';
import { getInstanceBySId, getAllCamp, getAllProtoField, getActionById } from '../../utils/cesium';
import {message} from 'ant-design-vue'
import GaeaScript2Editor from '../GS2/GaeaScript2Editor.vue'
import { observationScriptTemplate } from './learnCodeTemplates.js'

const props = defineProps({
  visible: {
    type: Boolean,
    default: false
  },
  type: {
    type: String,
    default: 'observation' // 'observation' | 'action'
  },
  simulationSig: {
    type: String,
    default: ''
  }
});

const emit = defineEmits(['update:visible', 'add']);
const store = useStore();

// 内部状态
const instanceTree = ref([]); // 仿真实例树
const expandedKeys = ref([]);
const userExpandedTouched = ref(false);
const selectedInstance = ref(null); // 树中选中的实例
const selectedVariables = ref([]); // 实例中选中的变量/动作 (多选)
const availableItems = ref([]); // 可选变量/动作列表
const searchKeyword = ref('');
const selectedProto = ref(null);
const currentPage = ref(1);
const pageSize = ref(10);
const total = ref(0);
const customScriptCode = ref('');

const CUSTOM_PROTO_VALUE = '__custom__';

// 从动作参数定义（vardefs）推导出一份“默认 axnVars”对象。
// 目的：新增动作时尽量携带后端给出的默认参数，减少保存时出现空参数占位（例如 ['{}']）的风险。
// 注意：这里仅用于“默认值推导”，用户在 learnDetails 里编辑过 axnVarsRaw 后，以 learnDetails 的保存优先级为准。
const buildAxnVarsObjectFromVardefs = (vardefs) => {
  const result = {};
  if (!Array.isArray(vardefs) || vardefs.length === 0) return result;

  vardefs.forEach(vardef => {
    const varKeyword = vardef?.varKeyword || vardef?.varSig || vardef?.keyword || vardef?.name;
    if (!varKeyword) return;

    const varType = vardef?.varType;
    const valuesRaw = vardef?.varDefault ?? vardef?.defaultValue ?? [];
    const values = Array.isArray(valuesRaw) ? valuesRaw : [valuesRaw];

    if (varType === 'Location') {
      result[varKeyword] = values.map(v => String(v));
    } else if (varType === 'Waypoints') {
      result[varKeyword] = values.map(obj => (typeof obj === 'string' ? obj : JSON.stringify(obj)));
    } else if (['Number', 'Double', 'Float', 'Int', 'Integer', 'Long'].includes(varType)) {
      result[varKeyword] = values.length > 0 ? Number(values[0]) : 0;
    } else {
      result[varKeyword] = values.length > 0 ? values[0] : '';
    }
  });

  return result;
};

const protoOptions = [
  { name: '自定义', value: CUSTOM_PROTO_VALUE },
  { name: '过程数据', value: 'ProcessTransInfo.proto' },
  { name: '调试信息', value: 'DebugInfo.proto' },
  { name: 'MPAR帧', value: 'MparFrame.proto' },
  { name: 'MPAR运动信息', value: 'MPARMotionInfo.proto' },
  { name: 'SAR运动信息', value: 'SARMotionInfo.proto' },
  { name: '想定参数', value: 'SimParamsInfo.proto' },
  { name: '通信信干比信噪比', value: 'AgentCommSnrInfo.proto' },
  { name: '智能体及感知域信息', value: 'AgentPositionInfo.proto' },
  { name: '智能体关系信息', value: 'AgentRelationInfo.proto' },
  { name: '通信栈帧元素', value: 'CommStackFrameElement.proto' },
  { name: '通信栈结果', value: 'CommStackFrameResultElement.proto' },
  { name: '智能体自定义参数', value: 'CustomTransInfo.proto' }
];

// 计算属性
const modalTitle = computed(() => props.type === 'observation' ? '添加观测变量' : '添加动作');
const modalSubtitle = computed(() => props.type === 'observation' ? '选择仿真环境中的变量作为观测空间' : '选择仿真环境中的指令作为动作空间');
const canConfirm = computed(() => {
  if (!selectedInstance.value) return false;
  if (props.type === 'observation' && selectedProto.value === CUSTOM_PROTO_VALUE) {
    return Boolean(customScriptCode.value && customScriptCode.value.trim());
  }
  return selectedVariables.value.length > 0;
});

const collectTreeKeys = (nodes) => {
  const keys = [];
  const stack = Array.isArray(nodes) ? [...nodes] : [];
  while (stack.length) {
    const node = stack.pop();
    if (!node) continue;
    if (node.id != null) keys.push(node.id);
    if (Array.isArray(node.children) && node.children.length > 0) {
      stack.push(...node.children);
    }
  }
  return keys;
};

watch(instanceTree, (val) => {
  if (userExpandedTouched.value) return;
  expandedKeys.value = collectTreeKeys(val);
}, { deep: true });

const handleTreeExpand = (keys) => {
  userExpandedTouched.value = true;
  expandedKeys.value = keys;
};

// 监听弹窗关闭，重置状态
watch(() => props.visible, async (newVal) => {
  if (newVal) {
    userExpandedTouched.value = false;
    if (instanceTree.value.length === 0 && props.simulationSig) {
      await fetchInstanceTree();
    } else {
      expandedKeys.value = collectTreeKeys(instanceTree.value);
    }
  } else {
    // 重置状态
    setTimeout(() => {
      selectedInstance.value = null;
      selectedVariables.value = [];
      customScriptCode.value = '';
    }, 200);
  }
});

watch(() => props.simulationSig, async (newVal) => {
  if (newVal && props.visible) {
    await fetchInstanceTree();
  }
});

onMounted(async () => {
  if (props.simulationSig) {
    await fetchInstanceTree();
  }
})

const fetchInstanceTree = async () => {
  const campSig = store.getters.getUserCheckCampSig?.campSig;
  if (!props.simulationSig) return;

  try {
    // 1. 获取所有参与方 (Camps)
    let campList = [];
    const storeCamps = store.getters.getAllCampList;
    if (storeCamps && storeCamps.size > 0) {
      campList = Array.from(storeCamps.values());
    } else {
      try {
        const campRes = await getAllCamp();
        if (campRes.code === 200 && campRes.data) {
          campList = campRes.data.filter(c => c !== null);
        }
      } catch (err) {
        console.error('Failed to fetch camps:', err);
      }
    }

    // 2. 获取实例数据
    const instRes = await getInstanceBySId({ key: props.simulationSig, campSig });
    
    if (instRes.code === 200 && instRes.data) {
      const rawInstances = Array.isArray(instRes.data) ? instRes.data : [];
      
      const mapInstance = (inst, level = 1) => ({
        ...inst,
        id: inst.agentId || inst.id,
        name: inst.instanceName + '('+ inst.agentName +')',
        children: inst.subAgentInstances ? inst.subAgentInstances.map(child => mapInstance(child, level + 1)) : [],
        isInstance: true, // 标记为实例节点
        level
      });

      // 3. 构建带参与方层级的树
      if (campList.length > 0) {
        const treeData = [];
        
        campList.forEach(camp => {
          const campInstances = rawInstances.filter(inst => inst.agentCamp === camp.campSig);
          
          if (campInstances.length > 0) {
            treeData.push({
              id: camp.campSig,
              name: camp.campName,
              isCamp: true,
              children: campInstances.map(inst => mapInstance(inst, 1)),
              icon: camp.campIcon,
              color: camp.campColor
            });
          }
        });
        
        const unmatchedInstances = rawInstances.filter(inst => {
          return !treeData.some(c => c.children.some(child => child.id === (inst.agentId || inst.id)));
        });

        if (unmatchedInstances.length > 0) {
          treeData.push({
            id: 'other_camp',
            name: '其他',
            isCamp: true,
            children: unmatchedInstances.map(inst => mapInstance(inst, 1))
          });
        }
        
        instanceTree.value = treeData;
      } else {
        instanceTree.value = rawInstances.map(inst => mapInstance(inst, 1));
      }
    }
  } catch (e) {
    console.error('Failed to fetch instance tree:', e);
  }
};

// 方法
const closeModal = () => {
  emit('update:visible', false);
};

// 树选择逻辑
const onTreeSelect = async (selectedKeys, { selected, node }) => {
  const data = node.dataRef || node;
  if (selected && !data.isCamp) {
    selectedInstance.value = data;
    selectedVariables.value = [];
    availableItems.value = [];
    customScriptCode.value = '';
    
    // 重置搜索和分页
    searchKeyword.value = '';
    selectedProto.value = null;
    currentPage.value = 1;
    
    await fetchAvailableItems();
  } else {
     selectedInstance.value = null;
     selectedVariables.value = [];
     availableItems.value = [];
  }
};

const fetchAvailableItems = async () => {
  if (!selectedInstance.value) return;
  availableItems.value = [];
  
  try {
    if (props.type === 'observation') {
      if (selectedProto.value === CUSTOM_PROTO_VALUE) {
        total.value = 0;
        return;
      }
      const params = {
        fieldName: searchKeyword.value,
        pageNum: currentPage.value,
        pageSize: pageSize.value,
        protoName: selectedProto.value || selectedInstance.value.agentType || '' 
      };
      const res = await getAllProtoField(params);
      if (res.code === 200 && res.data) {
         // 适配返回结构，假设 standard pagination: { records: [], total: 0 } 或 { list: [], total: 0 }
         // 如果直接返回数组，则不做分页处理(视后端而定)
         const list = res.data.content
         total.value = res.data.totalElements
         
         availableItems.value = list.map(item => ({
           ...item,
           name: item.field || item.name,
           type: item.fieldType || item.type || 'float',
           desc: item.desc || item.fieldI18n || item.proto
         }));
      }
    } else {
      const res = await getActionById({ agentId: selectedInstance.value.id });
      if (res.code === 200 && res.data) {
         let list = res.data.map(item => ({
           ...item,
           name: item.axnName || item.axnKeyword,
           type: 'action',
           desc: item.axnDesc || item.axnNameI18n || item.axnKeyword,
           axnKeyword: item.axnKeyword,
           // 不同后端/版本可能对“参数定义列表”字段命名不同，这里做兼容兜底。
           vardefs: item.vardefs || item.varDefs || item.var_defs || item.vardefList || item.varDefList || []
         }));
         
         // 客户端搜索
         if (searchKeyword.value) {
           list = list.filter(item => item.name.toLowerCase().includes(searchKeyword.value.toLowerCase()));
         }
         
         // 动作列表通常较少，前端分页可选，这里简单全部展示
         availableItems.value = list;
         total.value = list.length;
      }else {
        message.error(res.message)
      }
    }
  } catch(e) {
    console.error('Failed to fetch available items:', e);
  }
};

const handleSearch = () => {
  currentPage.value = 1;
  fetchAvailableItems();
};

const handleProtoChange = () => {
  // 切换协议时不应清空已选变量，因为用户可能需要跨协议选择
  // selectedVariables.value = []; 
  availableItems.value = [];
  total.value = 0;
  currentPage.value = 1;
  if (selectedProto.value === CUSTOM_PROTO_VALUE) {
    if (!customScriptCode.value || !customScriptCode.value.trim()) {
      customScriptCode.value = observationScriptTemplate
    }
    return
  }
  fetchAvailableItems();
};

const handlePageChange = (page) => {
  if (page < 1) return;
  const maxPage = Math.ceil(total.value / pageSize.value) || 1;
  if (page > maxPage) return;
  
  currentPage.value = page;
  fetchAvailableItems();
};

const buildSelectionKey = (item) => {
  if (!item) return '';

  const agentId = item.agentId || selectedInstance.value?.id || '';
  if (props.type === 'action') {
    const actionKeyword = item.axnKeyword || item.keyword || item.axnSig || item.name || '';
    return ['action', agentId, actionKeyword, item.name || ''].join('::');
  }

  const proto = item.proto || selectedProto.value || selectedInstance.value?.agentType || '';
  const name = item.name || item.field || '';
  return ['observation', agentId, proto, name].join('::');
};

const toggleSelection = (v) => {
  const selectionKey = buildSelectionKey(v);
  const index = selectedVariables.value.findIndex(item => (item.selectionKey || buildSelectionKey(item)) === selectionKey);
  if (index > -1) {
    selectedVariables.value.splice(index, 1);
  } else {
    // 存储选中项的完整信息，包括当前的 proto 上下文
    // 注意：如果是动作，没有 proto 字段，而是 axnKeyword
    const itemToSave = { ...v };
    itemToSave.agentId = itemToSave.agentId || selectedInstance.value?.id;
    if (props.type === 'observation' && selectedProto.value && selectedProto.value !== CUSTOM_PROTO_VALUE) {
        itemToSave.proto = itemToSave.proto || selectedProto.value;
    }
    itemToSave.selectionKey = buildSelectionKey(itemToSave);
    selectedVariables.value.push(itemToSave);
  }
};

const removeSelection = (v) => {
  const selectionKey = v.selectionKey || buildSelectionKey(v);
  const index = selectedVariables.value.findIndex(item => (item.selectionKey || buildSelectionKey(item)) === selectionKey);
  if (index > -1) {
    selectedVariables.value.splice(index, 1);
  }
};

const isSelected = (v) => {
  const selectionKey = buildSelectionKey(v);
  return selectedVariables.value.some(item => (item.selectionKey || buildSelectionKey(item)) === selectionKey);
};

// 确认添加 (从树选择)
const confirmTreeAdd = () => {
  if (!selectedInstance.value) return;
  if (props.type === 'observation' && selectedProto.value === CUSTOM_PROTO_VALUE) {
    if (!customScriptCode.value || !customScriptCode.value.trim()) return;
    const newItem = {
      id: Date.now(),
      name: `${selectedInstance.value.name}.自定义观测`,
      desc: '自定义脚本',
      enabled: true,
      source: 'custom_script',
      type: 'script',
      agentId: selectedInstance.value.id,
      scriptCode: customScriptCode.value
    };
    emit('add', newItem);
    closeModal();
    return;
  }
  
  if (selectedVariables.value.length === 0) return;

  selectedVariables.value.forEach(selectedItem => {
      const newItem = {
        id: Date.now() + Math.random(), // 确保ID唯一
        name: `${selectedInstance.value.name}.${selectedItem.name}`,
        desc: `${selectedItem.type} • ${selectedItem.desc}`,
        enabled: true,
        source: 'preset',
        
        // 保存原始信息，用于后续构建数据
        agentId: selectedInstance.value.id,
        protoName: selectedItem.proto, // 从选择的变量中获取 proto 文件名
        varName: selectedItem.name,
        varType: selectedItem.type,
        varDesc: selectedItem.desc,
        type: selectedItem.type, // 显式添加 type 字段，确保列表展示时能读取到
        
        // 保存动作相关信息
        axnKeyword: selectedItem.axnKeyword,
        vardefs: selectedItem.vardefs
      };
      
      if (props.type === 'action') {
        const defaults = buildAxnVarsObjectFromVardefs(selectedItem.vardefs);
        if (Object.keys(defaults).length > 0) {
          // 仅在确实推导出“非空默认参数”时才写入，避免把空对象当成显式参数提交。
          newItem.axnVarsObj = defaults;
          newItem.axnVarsRaw = JSON.stringify(defaults);
        }
      }
      
      if (props.type === 'observation') {
        newItem.is3D = false; 
      } else {
        newItem.range = '-1.0-1.0';
      }
      
      emit('add', newItem);
  });
  
  closeModal();
};
</script>

<style scoped>
/* 滚动条样式适配 */
::-webkit-scrollbar {
  width: 8px;
  height: 8px;
}

::-webkit-scrollbar-track {
  background: transparent;
}

::-webkit-scrollbar-thumb {
  background: #cbd5e1;
  border-radius: 4px;
}

::-webkit-scrollbar-thumb:hover {
  background: #94a3b8;
}
</style>
