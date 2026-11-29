<!-- 弹框-->
<template>
    <div class="followDetails">
        <a-collapse v-model:activeKey="activeLayer">
            <a-collapse-panel key="1" header="通用信息">
                <div style="display: flex;align-items: center;">
                    <img :src="agentShowData.icon" style="height: 120px; margin-right: 10px;" alt="">
                    <a-tooltip>
                        <template #title>{{ agentShowData.agentDesc }}</template>
                        <div class="text-ellipsis">{{ agentShowData.agentDesc }}</div>
                    </a-tooltip>
                </div>
            </a-collapse-panel>
            <a-collapse-panel key="2" header="基本信息">
                <a-form :label-col="{ style: { width: '70px'}}">
                    <a-form-item label="阵营：">
                        <div style="color:#fff;">
                            {{ (agentShowData.campName ? agentShowData.campName : '--') }}
                        </div>
                    </a-form-item>
                    <!-- <a-form-item label="编组：">
                        <a-button @click="clickFormationDialog">{{ showFormation ? '隐藏' : '查看兵力编成' }}</a-button>
                    </a-form-item> -->
                    <a-form-item label="装备分类：">
                        <div style="color:#fff;">
                            {{ agentShowData?.agentCode || '暂无数据' }}
                        </div>
                    </a-form-item>
                    <a-form-item label="状态：">
                        <div :style="{ color: agentShowData.isCrashed ? '#ff7875' : '#fff' }">
                            {{ agentShowData.isCrashed ? '坠毁' : (agentShowData.runtimeStatus || '正常') }}
                        </div>
                    </a-form-item>
                    <a-row>
                        <a-col :span="8">
                            <a-form-item label="俯仰：">
                                <div style="color:#fff;">
                                    {{ formatAngleDisplay(agentShowData.pitch) }}
                                </div>
                            </a-form-item>
                        </a-col>
                        <a-col :span="8">
                            <a-form-item label="航向：">
                                <div style="color:#fff;">
                                    {{ formatAngleDisplay(agentShowData.heading) }}
                                </div>
                            </a-form-item>
                        </a-col>
                        <a-col :span="8">
                            <a-form-item label="滚转：">
                                <div style="color:#fff;">
                                    {{ formatAngleDisplay(agentShowData.roll) }}
                                </div>
                            </a-form-item>
                        </a-col>
                    </a-row>
                </a-form>
            </a-collapse-panel>
            <a-collapse-panel key="3" header="状态信息">
                <a-form class="agentDetailsStatusForm" :label-col="{ style: { width: '70px'}}">
                    <a-form-item label="状态：">
                        <div :style="{ color: agentShowData.isCrashed ? '#ff4d4f' : '#fff', fontWeight: agentShowData.isCrashed ? 600 : 400 }">
                            {{ agentShowData.runtimeStatus || '正常' }}
                        </div>
                    </a-form-item>
                    <a-row>
                        <a-col :span="6">
                            <a-form-item label="经度：">
                                <div style="color:#fff;">
                                    {{ agentShowData.longitude || '0' + '°'}}
                                </div>
                            </a-form-item>
                        </a-col>
                        <a-col :span="5">
                            <a-form-item label="纬度：">
                                <div style="color:#fff;">
                                    {{ agentShowData.latitude || '0' + '°' }}
                                </div>
                            </a-form-item>
                        </a-col>
                        <a-col :span="4">
                            <a-form-item label="高度：">
                                <div style="color:#fff;">
                                    {{ agentShowData.height || '0' + 'm' }}
                                </div>
                            </a-form-item>
                        </a-col>
                        <a-col :span="4">
                            <a-form-item label="速度：">
                                <div style="color:#fff;">
                                    {{ agentShowData.speed ? agentShowData.speed + 'm/s' : '0 m/s' }}
                                </div>
                            </a-form-item>
                        </a-col>
                        <a-col :span="5">
                            <a-form-item label="航向：">
                                <div style="color:#fff;">
                                    {{ formatAngleDisplay(agentShowData.heading) }}
                                </div>
                            </a-form-item>
                        </a-col>
                    </a-row>
                    <a-row>
                        <a-col :span="6">
                            <a-form-item label="俯仰：">
                                <div style="color:#fff;">
                                    {{ formatAngleDisplay(agentShowData.pitch) }}
                                </div>
                            </a-form-item>
                        </a-col>
                        <a-col :span="6">
                            <a-form-item label="滚转：">
                                <div style="color:#fff;">
                                    {{ formatAngleDisplay(agentShowData.roll) }}
                                </div>
                            </a-form-item>
                        </a-col>
                    </a-row>
                    <!-- <a-form-item label="随动参数：">
                        <div style="color:#fff;">
                            {{ agentShowData.followParam ? agentShowData.followParam : '--' }}
                        </div>
                    </a-form-item> -->
                </a-form>
            </a-collapse-panel>
            <!-- <a-collapse-panel key="4" header="情报列表">
                <a-table :columns="columns" :data-source="dataSource" :pagination="pagination" @change="handleTableChange">
                    <template #bodyCell="{ column, text }">
                        <template v-if="column.dataIndex === 'name'">{{ text.first }} {{ text.last }}</template>
                    </template>
                </a-table>
                <div style="padding: 20px 0;text-align: right;padding-right: 10px;">
                    <a-button>查看详情</a-button>
                </div>
            </a-collapse-panel> -->
            <a-collapse-panel key="5" header="动作配置">
                <!-- <div class="fllowDetails">
                    <div style="padding-top: 10px;">
                        <span>速度调整</span><a-button style="margin-left: 20px">点击配置</a-button>
                    </div>
                    <div style="padding: 20px 0;"><span>路径规划</span><a-button style="margin-left: 20px">点击配置</a-button></div>
                    <div><span>等级调节</span><a-button style="margin-left: 20px">点击配置</a-button></div>
                </div> -->
                <div style="padding: 20px 0;text-align: right;padding-right: 10px;">
                    <a-button @click="handleToAction">打开动作版</a-button>
                </div>
            </a-collapse-panel>
            <!-- <a-collapse-panel key="6" header="日志信息">
            </a-collapse-panel> -->
        </a-collapse>
        <!-- 弹窗显示编组 -->
        <a-modal ref="modalRef" v-model:open="showFormation" :wrap-style="{ overflow: 'hidden' }" :footer="null" :mask="false">
            <div id="formationDialogTree">
                <a-tabs v-model:activeKey="activeFormationTab">
                    <a-tab-pane key="1" tab="兵力编成(编组)">
                        <a-tree v-model:expandedKeys="expandedKeys" blockNode :tree-data="formationTreeData">
                            <template #title="{ title }">
                            <a-dropdown :trigger="['contextmenu']">
                                <span>{{ title }}</span>
                            </a-dropdown>
                            </template>
                        </a-tree>
                    </a-tab-pane>
                    <a-tab-pane key="2" tab="兵力编成(使命/任务)" force-render>Content of Tab Pane 2</a-tab-pane>
                    <a-tab-pane key="3" tab="兵力编成(类型)">Content of Tab Pane 3</a-tab-pane>
                    <a-tab-pane key="4" tab="可疑目标">Content of Tab Pane 3</a-tab-pane>
                </a-tabs>
            </div>
            <template #title>
                <div ref="modalTitleRef" style="width: 100%; cursor: move">兵力编成+可疑目标</div>
            </template>
            <template #modalRender="{ originVNode }">
                <div :style="transformStyle">
                <component :is="originVNode" />
                </div>
            </template>
        </a-modal>
    </div>
</template>
<script setup>
import { toRefs, watch,ref,onMounted,computed ,watchEffect,defineEmits } from 'vue'
import { useStore } from 'vuex';
import { getAllCamp,getFormationBySimAndAgentId,getAllInstallPosition,getAllEquipType,getAllEquipUsage,AgentFormationsQuery,FormationsAgentsQuery } from '../../utils/cesium.js'
import { useDraggable } from '@vueuse/core';
import { FormationsQuery ,FormationsAgentsSet} from '../../utils/agentModule'

const store = useStore(); // 获取 Vuex store 实例
let showDetails = ref(false)
let showFormation = ref(false)

const formatAngle = (value) => {
    const angle = Number(value);
    return Number.isFinite(angle) ? angle.toFixed(2) : '0.00';
};

const formatAngleDisplay = (value) => `${formatAngle(value)}°`;

const ENTITY_RESERVED_CRASHED = 5;

const numericValue = (value) => {
    if (value === undefined || value === null) {
        return undefined;
    }
    if (typeof value === 'number') {
        return Number.isFinite(value) ? value : undefined;
    }
    if (typeof value === 'bigint') {
        return Number(value);
    }
    if (typeof value === 'string') {
        const trimmed = value.trim();
        if (!trimmed) return undefined;
        const parsed = /^0x/i.test(trimmed) ? Number.parseInt(trimmed, 16) : Number(trimmed);
        return Number.isFinite(parsed) ? parsed : undefined;
    }
    if (typeof value === 'object') {
        if (typeof value.toNumber === 'function') {
            const parsed = value.toNumber();
            return Number.isFinite(parsed) ? parsed : undefined;
        }
        if ('low' in value || 'high' in value) {
            const low = Number(value.low) >>> 0;
            const high = Number(value.high) || 0;
            const parsed = high * 0x100000000 + low;
            return Number.isFinite(parsed) ? parsed : undefined;
        }
    }
    const parsed = Number(value);
    return Number.isFinite(parsed) ? parsed : undefined;
};

const explicitReservedStatus = (value) => {
    const parsed = numericValue(value);
    if (!Number.isFinite(parsed)) {
        return undefined;
    }
    const status = Math.trunc(parsed);
    return status >= 0 && status <= 7 ? status : undefined;
};

const sensorPropertyReservedStatus = (value) => {
    const parsed = numericValue(value);
    if (!Number.isFinite(parsed)) {
        return undefined;
    }
    return (Math.trunc(parsed) >>> 12) & 0x07;
};

const getReservedStatus = (posItem) => {
    const explicitStatuses = [
        explicitReservedStatus(posItem?.PARAM_reserved_status),
        explicitReservedStatus(posItem?.paramReservedStatus),
        explicitReservedStatus(posItem?.reservedStatus),
        explicitReservedStatus(posItem?.sensorPropertyBits),
        explicitReservedStatus(posItem?.PARAMSensorPropertyReserved),
    ].filter(status => status !== undefined);
    const propertyStatuses = [
        sensorPropertyReservedStatus(posItem?.PARAM_sensor_property),
        sensorPropertyReservedStatus(posItem?.PARAMSensorProperty),
        sensorPropertyReservedStatus(posItem?.sensorProperty),
        sensorPropertyReservedStatus(posItem?.sensorPropertyBits),
        sensorPropertyReservedStatus(posItem?.entityinfo?.PARAMSensorProperty),
    ].filter(status => status !== undefined);
    if (explicitStatuses.includes(ENTITY_RESERVED_CRASHED) || propertyStatuses.includes(ENTITY_RESERVED_CRASHED)) {
        return ENTITY_RESERVED_CRASHED;
    }
    return explicitStatuses[0] ?? propertyStatuses[0] ?? 0;
};

const isCrashedPosition = (posItem) => Boolean(posItem?.isCrashed) || getReservedStatus(posItem) === ENTITY_RESERVED_CRASHED;

const formatRuntimeStatus = (posItem) => isCrashedPosition(posItem) ? '坠毁' : '正常';

const columns = [
  {
    title: '批号',
    dataIndex: 'name',
    width: '15%',
  },
  {
    title: '目标类型',
    dataIndex: 'gender',
    width: '22%',
  },
  {
    title: '方位距离',
    dataIndex: 'email',
    width: '20%',

  },
  {
    title: '姿态/高度',
    dataIndex: 'email',
    width: '20%',
  },
  {
    title: '敌我识别标识',
    dataIndex: 'isIff',
    width: '23%',
  },
];
let activeLayer = ref('1')
let expandedKeys = ref([])
let formationTreeData = ref([])
let agentShowData = ref({})
let userCampList = ref([])
const emit = defineEmits(['changeType','defineEmits']);

//监听实例位置的变化
watch(() => store.getters.getAllAgentPosition, (newVal, oldVal) => {
    if(newVal) {
        for(let i = 0; i < newVal.length; i++) {
            if(newVal[i].uildsrc == agentShowData.value.agentId) {
                agentShowData.value.longitude = newVal[i].PARAM_longitude.toFixed(7)
                agentShowData.value.latitude = newVal[i].PARAM_latitude.toFixed(7)
                agentShowData.value.height = newVal[i].PARAM_amsl.toFixed(2)
                agentShowData.value.speed = newVal[i].PARAM_speed / 1000
                agentShowData.value.heading = formatAngle(newVal[i].PARAM_yaw)
                agentShowData.value.pitch = formatAngle(newVal[i].PARAM_pitch)
                agentShowData.value.roll = formatAngle(newVal[i].PARAM_roll)
                agentShowData.value.isCrashed = isCrashedPosition(newVal[i])
                agentShowData.value.runtimeStatus = formatRuntimeStatus(newVal[i])
                agentShowData.value.PARAM_reserved_status = newVal[i].PARAM_reserved_status ?? newVal[i].sensorPropertyBits
                break
            }
        }
    }
}, { deep: true })

//所有的primitive信息
const modelList = store.getters.getPrimitiveModel;
let activeFormationTab = ref('1')
// 动态可拖动弹窗开始所需参数
 // 引用 modalTitle 元素
let modalTitleRef = ref(null);
 // 使用 useDraggable 钩子获取拖动状态和位置
const { x, y, isDragging } = useDraggable(modalTitleRef);
// 拖动开始时的 X 坐标
const startX = ref(0);
// 拖动开始时的 Y 坐标
const startY = ref(0); 
 // 是否开始拖动的标志
const startedDrag = ref(false);
 // X 轴上的平移量
const transformX = ref(0);
 // Y 轴上的平移量
const transformY = ref(0);
 // 拖动开始前的 X 轴平移量
const preTransformX = ref(0);
 // 拖动开始前的 Y 轴平移量
const preTransformY = ref(0);
// 拖动区域的边界
const dragRect = ref({
  left: 130,
  right: 0,
  top: 0,
  bottom: 0,
});


// 监听 x 和 y 的变化
watch([x, y], () => {
  if (!startedDrag.value) {
    // 如果还没有开始拖动，记录初始位置
    startX.value = x.value;
    startY.value = y.value;
    // 获取 body 和 modalTitle 的边界矩形
    const bodyRect = document.body.getBoundingClientRect();
    const titleRect = modalTitleRef.value.getBoundingClientRect();
    // 计算拖动区域的右边界和下边界
    dragRect.value.right = bodyRect.width - titleRect.width;
    dragRect.value.bottom = bodyRect.height - titleRect.height;
    // 记录拖动开始前的平移量
    preTransformX.value = transformX.value;
    preTransformY.value = transformY.value;
  }
  startedDrag.value = true; // 标记为已开始拖动
});

// 监听 isDragging 的变化
watch(isDragging, () => {
  if (!isDragging.value) {
    startedDrag.value = false; // 拖动结束时，标记为未开始拖动
  }
});

// 监听拖动状态的变化
watchEffect(() => {
  if (startedDrag.value) {
    // 计算新的平移量，确保在拖动区域内
    transformX.value =
      preTransformX.value +
      Math.min(Math.max(dragRect.value.left, x.value), dragRect.value.right) -
      startX.value;
    transformY.value =
      preTransformY.value +
      Math.min(Math.max(dragRect.value.top, y.value), dragRect.value.bottom) -
      startY.value;
  }
});

// 计算平移样式
const transformStyle = computed(() => {
  return {
    transform: `translate(${transformX.value}px, ${transformY.value}px)`, // 应用平移样式
  };
});
// 动态可拖动弹窗结束

//接收父组件传递的参数
const props = defineProps({
})

// 三位模型库数据
let modelUrlList = ref([])

// 监听是否选择了树节点
watch(() => store.getters.getCheckCommInsAgentId, (newVal, oldVal) => {
    if (newVal) {
        if(newVal.length > 0) {
            getDialogDetailsData(newVal)
        }
    }
})

onMounted(() => {
    getDialogDetailsData(store.getters.getCheckCommInsAgentId)
    modelUrlList.value = store.getters.getModelUrlList
})


//点击跳转到该agent的动作配置页面
const handleToAction = () => {
    // emit('changeType', 2, [agentShowData.value.agentId])
    store.commit('SET_showEntityType', {
        type: 2,
        id: [agentShowData.value.agentId]
    })
}

//点击查看或隐藏兵力编成
const clickFormationDialog = () => {
    showFormation.value = !showFormation.value
    if(showFormation.value) {
        getFormationBySimAndAgentId({
            instKey: agentShowData.value.agentId,
            key: store.getters.getopenScenarios
        }).then(res => {
            if(res.code == 200) {
                formationTreeData.value = [res.data];
                //循环把数组中的formationSig赋值给key
                formationTreeData.value = transformData(formationTreeData.value);
            }
        })
    }
}

// 递归转换数据
const transformData = (data, isParent = true) => {
  return data.map(node => {
    const transformedNode = {
      key: node.formationSig || node.agentId,
      title: node.agentName ? `${node.agentName} (${node.instanceName})` : node.formationNameI18n,
      children: node.formationMembers ? transformData(node.formationMembers, false) : []
    };
    // 仅为父级节点添加 formationPattern 字段
    if (isParent) {
      transformedNode.formationPattern = node.formationPattern;
    }else{
        transformedNode.memberLevelPath = node.memberLevelPath;
    }
    return transformedNode;
  });
};

//gaeactor中的对编队的操作接口
const formationFunction = () => {
    // AgentFormationsQuery({
        //     agentids:[agentShowData.value.agentId]
        // }).then(res => {
        //     if(res.status == 200){
                // FormationsAgentsSet({
                //     "formationagents": [
                //         {
                //             "formationstr": res.data.agentsformations[0].formation.formationSig,
                //             "formationcode": "",
                //             "agentid": agentShowData.value.agentId,
                //             "operate": "removefrom_sig",
                //             "benableautocreatefromation": true,
                //             "status": 0
                //         }
                //     ]
                //     // res.data.agentsformations[0].formation.formationSig
                // }).then(formRef => {
                //     if(formRef.status == 200){
                //         console.log('设置成功')
                //         FormationsAgentsQuery({
                //             formationsigs:[{
                //                 formationqueryinfo:res.data.agentsformations[0].formation.formationSig,
                //                 formationquerytype: 'sig'
                //             }]
                //         }).then(formAgentRef => {
                //         })
                //     }
                // })
                // FormationsAgentsQuery({
                //     formationsigs:[{
                //         formationqueryinfo:res.data.agentsformations[0].formation.formationSig,
                //         formationquerytype: 'sig'
                //     }]
                // }).then(formRef => {
                // })
            // }
        // })
}

const getJetdsCodeString = async () => {
    if (!agentShowData.value?.agentJetdsCodes?.length) return '';
    
    let result = [];
    
    for (const element of agentShowData.value.agentJetdsCodes) {
        if (!element.agentJetdsCode) continue;
        
        const code = element.agentJetdsCode.split('');
        
        try {
            // 第0位与 getAllInstallPosition 匹配
            const installPositions = await getAllInstallPosition();
            const positionMatch = installPositions.data.content?.find(item => 
                item.code === code[0]
            )?.description;
            // 第1位与 getAllEquipType 匹配
            const equipTypes = await getAllEquipType();
            const typeMatch = equipTypes.data.content?.find(item => 
                item.code === code[1]
            )?.description;
            
            // 第2位与 getAllEquipUsage 匹配
            const equipUsages = await getAllEquipUsage();
            const usageMatch = equipUsages.data.content?.find(item => 
                item.code === code[2]
            )?.description;
            result.push(`${positionMatch}-${typeMatch}-${usageMatch}`);
        } catch (error) {
            console.error('获取JETDS代码解析失败:', error);
            result.push(element.agentJetdsCode);
        }
    }
    agentShowData.value.agentCode = result.join(', ');
};
//当获取到选中的实体ID时，获取实体的详细信息
const getDialogDetailsData = async (agentId) => {
  try {
    // 获取到所有的实例信息
    let insList = store.getters.getInitInstance;
    agentShowData.value = insList.get(agentId);
    if (agentShowData.value) {
      agentShowData.value.isCrashed = false;
      agentShowData.value.runtimeStatus = agentShowData.value.runtimeStatus || '正常';
    }
    let insPosition = store.getters.getAllAgentPosition;
    // 循环数组，获取到实时的经纬度和高度以及速度和航向
    for (let i = 0; i < insPosition.length; i++) {
      if (insPosition[i].uildsrc == agentShowData.value.agentId) {
        agentShowData.value.longitude = insPosition[i].PARAM_longitude.toFixed(7);
        agentShowData.value.latitude = insPosition[i].PARAM_latitude.toFixed(7);
        agentShowData.value.height = insPosition[i].PARAM_amsl.toFixed(2);
        agentShowData.value.speed = insPosition[i].PARAM_speed / 1000;
        agentShowData.value.heading = formatAngle(insPosition[i].PARAM_yaw);
        agentShowData.value.pitch = formatAngle(insPosition[i].PARAM_pitch);
        agentShowData.value.roll = formatAngle(insPosition[i].PARAM_roll);
        agentShowData.value.isCrashed = isCrashedPosition(insPosition[i]);
        agentShowData.value.runtimeStatus = formatRuntimeStatus(insPosition[i]);
        agentShowData.value.PARAM_reserved_status = insPosition[i].PARAM_reserved_status ?? insPosition[i].sensorPropertyBits;
        // agentShowData.value.followParam = insPosition[i].followParam;
        break;
      }
    }
    getJetdsCodeString()
    // 获取到用户的阵营列表
    let campData = await getAllCamp();
    // 循环 campData.data 比对 agentShowData.value 中的 iffcode，获取到对应的 campName
    for (let i = 0; i < campData.data.length; i++) {
      if (agentShowData.value.iffcode == campData.data[i].iffCode) {
        agentShowData.value.campName = campData.data[i].campName;
        break;
      }
    }

    getModelUrlForIconUrl(agentShowData.value.modelUrlSlim);
  } catch (error) {
    emit('runningRrror',4)
  }
};

// 从三维模型库中获取到JB
const getModelUrlForIconUrl = async (model) => {
  let modelSlim = modelUrlList.value.filter(item => {
    return item.sig === model;
  });
  if(modelSlim[0]) {
    // return modelSlim[0].mapIconUrl.url
        agentShowData.value.icon = modelSlim[0].icon.url,
        agentShowData.value.agentDesc = modelSlim[0].introduction
  }else{
    return "";
  }
}

// 功能托盘组件切换显示图标或模型
const changeImgOfModel = async (isModel) => {
    const isShowLabel = isModel !== '0'; // 控制图表的显示
    const initInstanceMap = store.getters.getInitInstance;
    for (const [key, value] of initInstanceMap.entries()) {
        // allEntities.values.forEach(entity => {
            const divId = value.agentId + '_position';
            const divElement = document.getElementById(divId);
            if (divElement) {
                divElement.style.display = isShowLabel ? 'block' : 'none';
            }
        // });
        if (value.agentType === 'Instagent') {
            const primitive = modelList.get(key);
            if (primitive && isShowLabel) {
                const entityPosition = Cesium.Matrix4.getTranslation(primitive.modelMatrix, new Cesium.Cartesian3());
                // 根据当前状态选择添加模型或图标
                let url = await getModelUrlForIconUrl(value.modelUrlSlim)
                value.modelUrlSymbols[0].symbolName = url[0].mapIconUrl.url
                isShowIcon(value, key, entityPosition);
            }
        }
    }
};

// 点击显示图标
const isShowIcon = (insData, id, position) => {
    const url = insData.isShowModelJB === '1' ? '/img/unknow.png' : insData.modelUrlSymbols[0].symbolName;
    const name = insData.isShowModelJB === '1' ? '暂无信息' : insData.agentName;

    const longitude = position.longitude || '未知';
    const latitude = position.latitude || '未知';
    const altitude = position.altitude || '未知';
    let lon = (longitude >= 0) ? 'E' : 'W';
    let lat = (latitude >= 0) ? 'N' : 'S';
    const divId = id + '_position';
    let popup = document.getElementById(divId);
    const viewer = store.getters.getMapViewer;
    if (!popup) {
        popup = document.createElement('div');
        popup.className = 'agentKeyModel'; // 设置className
        popup.id = divId;
        popup.innerHTML = `
            <div class="followDiaHead">${name}</div>
            <div style="padding-top:10px;" class="followDiaContent">
                <div>
                    <img src="${url}" style="width: 80px;user-select: none;margin-right: 5px;" alt="${name}" />
                </div>
                <div class="followDiaRight">
                    <div style='color:#fff;user-select: none;'>lon(°): ${lon+' '+longitude}</div>
                    <div style='color:#fff;user-select: none;'>lat(°): ${lat+' '+latitude}</div>
                    <div style='color:#fff;user-select: none;'>高度(MSL)(m): ${altitude} </div>
                </div>
            </div>
        `;
        popup.style.position = 'absolute';
        popup.style.zIndex = '10';
        viewer.container.appendChild(popup);
        // 添加滚轮事件监听器
        popup.addEventListener('wheel', (event) => {
            // 阻止默认行为和事件冒泡
            event.preventDefault();
            event.stopPropagation();

            console.log('Wheel event detected:', event.deltaY);
            if (event.deltaY < 0) {
                viewer.scene.camera.zoomIn(Math.abs(event.deltaY) * 100);
            } else {
                viewer.scene.camera.zoomOut(event.deltaY * 100);
            }
        });
    } else {
        const followDiaRight = popup.querySelector('.followDiaRight');
        followDiaRight.innerHTML = `
            <div style='color:#fff;user-select: none;'>lon(°): ${longitude}</div>
            <div style='color:#fff;user-select: none;'>lat(°): ${latitude}</div>
            <div style='color:#fff;user-select: none;'>高度（MSL）(m): ${altitude} </div>
        `;
    }
    // 使用节流函数包装 updatePopupPosition
    const throttledUpdatePopupPosition = throttle(updatePopupPosition, 10);
    // 监听实体位置的变化，并更新气泡框的位置
    store.getters.getMapViewer.scene.postRender.addEventListener(() => throttledUpdatePopupPosition(popup, position));
};
// 更新气泡框位置（不包含实体运动时的移动）
const updatePopupPosition = (popup, position) => {
    if (!popup.innerHTML.includes('未知') && sessionStorage.getItem('isEmits') == '1') {
        return;
    }
    const positionOnScreen = Cesium.SceneTransforms.wgs84ToWindowCoordinates(store.getters.getMapViewer.scene, position);
    if (positionOnScreen && isVisibleOnScreen(positionOnScreen)) {
        popup.style.display = 'block';
        popup.style.left = positionOnScreen.x + 'px';
        popup.style.top = positionOnScreen.y - 200 + 'px';
    } else {
        popup.style.display = 'none';
    }
};
const throttle = (func, limit) => {
    let lastFunc;
    let lastRan;
    return function () {
        const context = this;
        const args = arguments;
        if (!lastRan) {
            func.apply(context, args);
            lastRan = Date.now();
        } else {
            clearTimeout(lastFunc);
            lastFunc = setTimeout(function () {
                if ((Date.now() - lastRan) >= limit) {
                    func.apply(context, args);
                    lastRan = Date.now();
                }
            }, limit - (Date.now() - lastRan));
        }
    }
};
// 检查气泡框位置是否在屏幕内
function isVisibleOnScreen (positionOnScreen) {
  return (
    positionOnScreen.x >= 10 &&
    positionOnScreen.x <= window.innerWidth &&
    positionOnScreen.y >= 10 &&
    positionOnScreen.y <= window.innerHeight
  );
}


</script>

<style>
.followDiaHead {
  color: white;
  background-color: rgba(0, 0, 0, 0.7); /* 半透明的黑色 */
  padding: 10px;
  font-size: 14px;
  color:#fff;
  user-select: none;
  border-bottom:1px solid #333;
  padding-bottom: 10px;
}

.followDiaRight{
    font-size: 15px;
    padding-right: 10px;
    line-height: 25px;
}

.followDiaContent {
  display: flex;
  background-color: rgba(0, 0, 0, 0.4); /* 透明度为0.3的黑色 */
  padding: 10px;
  align-items: center;
}
.followDetails .ant-drawer-close{
    color: red !important;
}
.followDetails .ant-drawer-body{
    padding: 0 !important;
}
.fllowTitle{
    font-size: 16px;
    font-weight: 600;
    padding: 8px 5px;
    background-color: rgba(0, 0, 0, 0.8);
    /* 添加阴影和其他的效果，看起来有层级感 */
    box-shadow: 0 2px 4px rgba(255,255,255, 0.1);
    border: 1px solid #e8e8e8;
    color: #fff;
}
.fllowDetails{
    padding: 10px;color: #fff;
    line-height: 35px;
    font-size: 14px;
}
.fllowDetails .ant-form-item{
    margin-bottom: 10px;
}
.followDetails .ant-drawer-title{
    color: #fff;
}
.text-ellipsis {
  margin-bottom: 5px;
  line-height: 23px;
  text-indent: 2rem;
  display: -webkit-box;
  -webkit-line-clamp: 5; /* 限制显示3行 */
  -webkit-box-orient: vertical;
  overflow: hidden;
  text-overflow: ellipsis;
}
#formationDialogTree .ant-tree{
    background: #000;
    color: #fff;
}
#formationDialogTree .ant-tree-node-selected{
    background: #333 !important;
}
.agentDetailsStatusForm .ant-form-item{
    margin-bottom: 5px;
}
</style>
