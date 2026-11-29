<template>
    <div v-if="!resolutionVisable" class="scenarioDetail-container">
        <div style="padding: 10px;display: flex;align-items: center;">
            <img src="/goBack.svg" style="width: 20px;cursor: pointer;" @click="handleBack" alt="" srcset="">
            <h2 style="margin-left: 20px;margin-top: 8px;">{{ scenarioData.simulationName }}</h2>
        </div>
        <a-tabs @change="handleChangeTbas" v-model:activeKey="activeKey">
            <a-tab-pane key="1" tab="通用信息">
                <a-form :label-col="{ style:{width: '120px'} }">
                    <a-form-item label="想定名称">
                        <span>{{ scenarioData.simulationName || '--' }}</span>
                    </a-form-item>
                    <a-form-item label="想定国际化名称">
                      <span>{{ scenarioData.simulationNameI18n || '--' }}</span>
                    </a-form-item>
                    <a-form-item label="想定描述">
                      <span>{{ scenarioData.simulationNote || '--' }}</span>
                    </a-form-item>
                    <!-- <a-form-item label="想定描述引文">
                      <span>{{ scenarioData.simulationNoteI18n || '--' }}</span>
                    </a-form-item> -->
                </a-form>
            </a-tab-pane>
            <a-tab-pane key="2" tab="实例样式">
                <!-- 导入实例 -->
                <importExample :importOpen="importOpen" v-if="importOpen" @closeForm="closeForm" />
                <div style="margin-bottom: 20px;text-align: right;">
                    <!-- <a-button @click="handleInspectOODA" title="OODA检查">
                      <DeploymentUnitOutlined />
                    </a-button> -->
                    <a-button title="路径冲突检查"  @click="resolutionVisable = true">
                      <CheckOutlined style="color: #fff;" />
                    </a-button>
                    <a-button :disabled="isDiabledImport" title="向想定中导入新的实例" style="margin-left: 10px;" @click="importOpen = true">
                        <PlusOutlined />
                    </a-button>
                </div>
                <scenarioParren ref="scenarioRef" :scenarioId="scenarioId" />
            </a-tab-pane>
            <a-tab-pane key="3" tab="编队编成列表">
              <a-tree v-model:expandedKeys="expandedKeys" blockNode :tree-data="treeData">
                <template #title="{ key, title }">
                  <a-dropdown :trigger="['contextmenu']">
                    <span>
                      <template v-if="getNodeByKey(key).isMainRoot">
                        <UserOutlined />
                      </template>
                      {{ title }}
                    </span>
                    <template #overlay>
                      <a-menu @click="({ key: menuKey }) => onContextMenuClick(key, menuKey)">
                        <a-menu-item v-if="getNodeByKey(key).formationPattern != null" key="1">增加装备</a-menu-item>
                        <a-menu-item v-if="getNodeByKey(key).formationPattern != null" key="3">删除编队</a-menu-item>
                        <!-- <a-menu-item v-if="getNodeByKey(key).formationPattern != null" key="4">编队重命名</a-menu-item> -->
                        <a-menu-item v-if="getNodeByKey(key).formationPattern == null" key="5">移出装备</a-menu-item>
                        <!-- <a-menu-item v-if="getNodeByKey(key).formationPattern == null" key="6">配置隶属关系</a-menu-item> -->
                      </a-menu>
                    </template>
                  </a-dropdown>
                </template>
              </a-tree>
            </a-tab-pane>
            <!-- <a-tab-pane key="4" tab="评估模板">
              <EvalTemplate :scenarioId="scenarioId" :evalFormData="evalFormData" />
            </a-tab-pane>
            <a-tab-pane key="5" tab="高级设置">
            </a-tab-pane> -->
        </a-tabs>
        <a-modal v-model:open="showAddEquip" title="增加装备">
            <a-form :model="basicInfoForm" ref="basicInfoFormRef" :rules="basicRules" :label-col="{ span: 5 }" :wrapper-col="{ span: 16 }" autocomplete="off">
                <a-form-item v-if="!isExistLeader" name="isMainRoot" label="是否为长机">
                    <a-radio-group v-model:value="basicInfoForm.isMainRoot" name="radioGroup">
                        <a-radio :value="true">是</a-radio>
                        <a-radio :value="false">否</a-radio>
                    </a-radio-group>
                </a-form-item>
                <a-form-item label="实例" name="agentId">
                    <a-select v-model:value="basicInfoForm.agentId" @click.stop>
                            <template v-if="loadingMore" #notFoundContent>
                                <a-spin size="small" />
                            </template>
                        <a-select-option v-for="item in agentList" :key="item.agentId" @click="handleSvaeData(item)" :value="item.agentId">{{ item.agentNameI18n + '('+ item.instanceName +')' }}</a-select-option>
                    </a-select>
                </a-form-item>
            </a-form>
            <template #footer>
                <a-button key="back" @click="closeBasicInfoForm">取消</a-button>
                <a-button key="submit" type="primary" :loading="editLoad" @click="handleAddEquip">确认</a-button>
            </template>
        </a-modal>
          <!-- OODA闭环检查弹窗，移动到了中后台页面，前台暂时不用，可以注释，现在注释了按钮 -->
        <a-modal v-model:visible="oodaInspectVisible" style="width: 60%;" @cancel="handleCancel" :footer="false" :maskClosable="false" title="OODA闭环检查" >
          <div>
            <div>
              <a-row>
                <a-col :span="10">
                  <a-select v-model:value="oodaSelectinstance" style="width: 100%;" allowClear placeholder="请选择需要检查的实例1" :size="size">
                    <a-select-option v-for="item in oodaInstenceList1" @click="getInstanceName(item)" :disabled="oodaSelectinstance2 == item.agentId" :key="item.agentId" :value="item.agentId">{{ item.agentName + '('+ item.instanceName +')' }}</a-select-option>
                  </a-select>
                </a-col>
                <a-col :span="2"></a-col>
                <a-col :span="10">
                  <a-select v-model:value="oodaSelectinstance2" @focus="initInsList2" allowClear placeholder="请选择需要检查的实例2" style="width: 100%;" :size="size" >
                    <a-select-option v-for="item in oodaInstenceList2" @click="getInstanceName2(item)" :disabled="oodaSelectinstance == item.agentId" :key="item.agentId" :value="item.agentId">{{ item.agentName + '('+ item.instanceName +')' }}</a-select-option>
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
    <waypointInspect v-else @closeInspect="closeInspect" :resolutionVisable="resolutionVisable" :scenarioId="scenarioId" :scenarioData="scenarioData"></waypointInspect>
</template>

<script setup>
import { ref, toRefs, onMounted, defineProps, defineEmits, watch,computed } from "vue"
import { getSimulationById, getAgentPatternById,getInstOoda,getInstanceByAgentId,deleteFormationInSim,deleteInstFromFormation,getUnrepeatedAgentInst,saveAgentInstToFormation,getMainRootInSimulation } from '../../utils/cesium.js'
import { checkRoutePath } from '../../utils/agent89Model.js'
import { useStore } from 'vuex';
import { message,Modal } from 'ant-design-vue'
import importExample from '../importExample.vue'
import scenarioParren from './scenarioParren.vue'
import waypointInspect from './waypointInspect.vue'
import EvalTemplate from './EvalTemplate.vue'
import { ImportOutlined,PlusOutlined, DeploymentUnitOutlined,CheckOutlined,SwapOutlined,ArrowRightOutlined,ArrowLeftOutlined,UserOutlined } from '@ant-design/icons-vue';

import deepCopy from '/public/js/deepCopy.js';//深拷贝

const store = useStore(); // 获取 Vuex store 实例
const emit = defineEmits(['goBack', 'closeRefreash']);
const props = defineProps({
    scenarioId: {
        type: String,
        default: () => ({})
    },
    selectedKeys: {
        type: Array
    }
})
let resolutionVisable = ref(false)
const scenarioId = toRefs(props).scenarioId
const scenarioRef = ref(null)
const activeKey = ref('1');
const scenarioData = ref({})
let importOpen = ref(false)
let isDiabledImport = ref(false)

let oodaInspectVisible = ref(false)
let oodaInstenceList1 = ref([])
let oodaInstenceList2 = ref([])
let oodaSelectinstance2 = ref(null)
let oodaSelectinstance = ref(null)
let oodaSelectinstance2Name = ref(null)
let oodaSelectinstanceName = ref(null)
let instance1Smds = ref([])
let instance2Oodas = ref([])
let instance1Oodas = ref([])
let instance2Smds = ref([])
let basicInfoFormRef = ref(null)
let basicInfoForm = ref({
    isMainRoot: false,
});
let agentList = ref([])
let showAddEquip = ref(false)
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

//评估模板
let evalFormData = ref({})

onMounted(() => {
    if (scenarioId.value) {
        // 判断当前想定是否为打开的想定，如果是则可以导入实例
        if (scenarioId.value == store.getters.getopenScenarios) {
            isDiabledImport.value = false
        } else {
            isDiabledImport.value = true
        }
        load(scenarioId.value)
    }
})

const closeInspect = () => {
  resolutionVisable.value = false
  // emit('closeRefreash','wayInspect')
}

// 判断是否是装备节点
const getNodeByKey = (key) => {
    // 递归查找节点
    const findNode = (nodes, key) => {
    for (let node of nodes) {
        if (node.key === key) {
        return node;
        }
        if (node.children) {
        const found = findNode(node.children, key);
        if (found) {
            return found;
        }
        }
    }
    return null;
    };
    return findNode(treeData.value, key);
}

//向想定下编队添加实例
const handleAddEquip = () => {
  let memberData = {
      "agentOffsetx": 0,
      "agentOffsety": 0,
      "agentOffsetz": 0,
  }
  memberData.memberLevelPath = checFormationSig.value;
  memberData.formationSig = checFormationSig.value;
  memberData.agentId = basicInfoForm.value.agentId;
  memberData.mainRoot = basicInfoForm.value.isMainRoot
  memberData.agentName = basicInfoForm.value.agentName;
  memberData.instanceName = basicInfoForm.value.instanceName;
  memberData.scenarioId = scenarioId.value;
  saveAgentInstToFormation(memberData).then(res => {
    if(res.code == 200) {
      message.success('添加成功')
      closeBasicInfoForm()
      load(scenarioId.value)
    }else{
      message.error(res.message)
    }
  })
}

//选中实例时保留name和别名数据
const handleSvaeData =(item) => {
    basicInfoForm.value.agentName = item.agentName;
    basicInfoForm.value.instanceName = item.instanceName;
}

// 关闭增加装备弹窗
const closeBasicInfoForm = () => {
    showAddEquip.value = false;
    basicInfoFormRef.value.resetFields();
}
let isExistLeader = ref(false)
let checFormationSig = ref('')
//右键菜单点击事件
const onContextMenuClick = (treeKey,menuKey) => {
    if(menuKey === '3') {
        // 删除编队
        deleteFormations(treeKey)
    }else if(menuKey === '5') {
        // 移出装备
        handleConfimrDelete(treeKey)
    }else if(menuKey === '1') {
      checFormationSig.value = treeKey
      getUnrepeatedAgentInst({
        // formationId: treeKey,
        simulationId: scenarioId.value
      }).then(res => {
        if(res.code === 200) {
          agentList.value = res.data
          getMainRootInSimulation({
            formationId: treeKey,
            simulationId: scenarioId.value
          }).then(res => {
            if(res.code === 200) {
              isExistLeader.value = res.data
              showAddEquip.value = true
            }
          })
        }
      })
    }
}

//删除编队编成函数
const deleteFormations = (formationSig) => {
    //删除编队编成
    Modal.confirm({
        title: '确定删除该编队吗？',
        okText: '是',
        okType: 'danger',
        cancelText: '否',
        onOk () {
          deleteFormationInSim({
            formationId: formationSig,//编队id
            key: scenarioId.value,//想定id
            }).then(res => {
                if(res.code == 200) {
                    message.success('删除成功');
                    load(scenarioId.value)
                }else{
                    message.error(res.message);
                }
            })
        }
    });
}

//移除装备
const handleConfimrDelete = (memberId) => {
    Modal.confirm({
        title: '确定移除该装备吗？',
        okText: '是',
        okType: 'danger',
        cancelText: '否',
        onOk () {
            deleteInstFromFormation({
                // 暂时直接赋值,后面层级多了后需要截取修改
                formationId: getNodeByKey(memberId).memberLevelPath,//编队id
                instKey: memberId,//实例id
                key: scenarioId.value,//想定id
            }).then(res => {
                if(res.code == 200) {
                    message.success('删除成功');
                    load(scenarioId.value)
                }else{
                    message.error(res.message);
                }
            })
        }
    });
}

//选中OODA后获取到实例的名称2
const getInstanceName2 = (item) => {
  oodaSelectinstance2Name.value = item.agentName + '(' + item.instanceName + ')'
}

//选中OODA后获取到实例的名称
const getInstanceName = (item) => {
  oodaSelectinstanceName.value = item.agentName + '(' + item.instanceName + ')'
}

// 初始化实例列表2
const initInsList2 = () => {
  oodaInstenceList2.value = deepCopy(oodaInstenceList1.value)
}

// 初始化实例列表1
const initInstenceList = () => {
  if(scenarioData.value.runningPatterns) {
    scenarioData.value.runningPatterns.forEach(async item => {
      for(let i = 0; i < item.patternAgentUpdates.length; i++) {
       let res = await getInstanceByAgentId({
          agentId: item.patternAgentUpdates[i].patternAgentInstId
        })
        oodaInstenceList1.value.push(res.data)
      }
    })
  }
}

// 点击取消按钮关闭OODA检查弹窗
const handleCancel = () => {
  oodaInspectVisible.value = false;
};

//点击显示检查OODA
const handleInspectOODA = () => {
  oodaInspectVisible.value = true;
  initInstenceList()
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

// 点击提交按钮，调用 getInstOoda 接口，获取 OODA 闭环检查结果
const handleSubmitInspect = () => {
  instance1Smds.value = [];
  instance2Oodas.value = [];
  instance1Oodas.value = [];
  instance2Smds.value = [];
  getInstOoda({
    instId1: oodaSelectinstance.value,
    instId2: oodaSelectinstance2.value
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

// 切换tab
const handleChangeTbas = (key) => {
    if (key == '3') {
        load(scenarioId.value)
    }
}

// 返回
const handleBack = () => {
    emit('goBack');
}

// 关闭导入实例弹窗
const closeForm = (type) => {
    importOpen.value = false
    if (type == 1) {
        //调用scenarioRef子组件的load方法
        if (scenarioRef.value) {
            scenarioRef.value.load(scenarioId.value)
        }
        emit('closeRefreash')
    }
}

// 加载想定数据
const load = async (id) => {
    let res = await getSimulationById({ key: id })
    if (res.code === 200) {
        scenarioData.value = res.data
        if (activeKey.value === '3') {
            if (res.data.formations) {
                if (res.data.formations.length > 0) {
                    treeData.value = transformData(res.data.formations);
                } else {
                    treeData.value = []
                    message.info('无编队数据！')
                }
            }
        }
    }
}

let expandedKeys = ref([]);
let treeData = ref([]);

// 递归转换数据(编队)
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
        } else {
            transformedNode.memberLevelPath = node.memberLevelPath;
        }
        return transformedNode;
    });
};

</script>

<style>
.scenarioDetail-container {
    padding: 20px 10px;
    color: #fff;
    max-width: 51vw;
}

.scenarioDetail-container .ant-tabs {
    background: rgba(0, 0, 0, 0);
}

.scenarioDetail-container .ant-tree {
    color: #fff;
    background: rgba(0, 0, 0, 0);
}

.scenarioDetail-container .ant-tree .ant-tree-node-content-wrapper.ant-tree-node-selected,
:where(.css-dev-only-do-not-override-16pw25h).ant-tree .ant-tree-checkbox+span.ant-tree-node-selected {
    background-color: rgba(255, 255, 255, 0.2);
}

.scenarioDetail-container .ant-form-item {
    color: #fff;
    margin-bottom: 10px;
}

.ant-list-header{
  color: #fff !important;
}
.ant-list-item{
  color: #fff !important;
}

</style>