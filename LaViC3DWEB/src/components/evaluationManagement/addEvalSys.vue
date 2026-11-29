<template>
  <div class="addEvalSys">
    <div class="bottomAdd">
      <a-popover style="width: 500px;" placement="topLeft" trigger="click">
        <template #content>
          <div v-for="(item, index) in cardBtnList" style="margin-top: 10px;" :key="index">
            <div style="color: #f1f1f1;font-size: 16px;">{{ item.title }}</div>
            <a-row :gutter="20">
              <a-col v-for="child in item.children" style="margin-top: 10px;" :span="12" :key="child.type">
                <a-button style="width: 100%;" @click="handleAddBtnNode(item, child)">{{ child.componentName
                  }}</a-button>
              </a-col>
            </a-row>
          </div>
        </template>
        <a-button type="primary" :icon="h(PlusOutlined)">添加节点</a-button>
      </a-popover>
      <a-button type="primary" danger @click="showDeleteConfirm" style="margin-left: 10px;" :disabled="deleteId == ''"
        :icon="h(DeleteOutlined)">删除节点</a-button>
    </div>
    <div ref="container" class="rete-container"></div>
    <a-drawer v-model:open="open" :get-container="false" rootClassName="addEvalsDraw" :title="modalTitle" :mask="false" width="30%" :maskClosable="false">
      <addEvalSys_DrawerSource :evalDetailsInfo="evalDetailsInfo" :formState="formState" @sourceReturn="sourceReturn" />
    </a-drawer>
  </div>

</template>
<script setup>
import { nextTick, onMounted, ref, h, defineProps, toRefs,defineExpose } from 'vue'
import { PlusOutlined, DeleteOutlined } from '@ant-design/icons-vue';

import { message, Modal } from 'ant-design-vue';
import { createEditor } from './initRete.js';
// import deepCopy from '/public/js/deepCopy.js'; // 深拷贝
import { ClassicPreset } from 'rete'
// import InitReteNodeContent from './initRete_NodeContent.vue';
import addEvalSys_DrawerSource from './addEvalSys_DrawerSource.vue';
import {  getAllComponent, updateEvalProposal, getEvalProposalById } from '../../utils/cesium.js'

const props = defineProps({
  evalSig: {
    type: String,
    default: () => ('')
  }
})

let evalSig = toRefs(props).evalSig
let addNodeId = ref('')
let open = ref(false)
let cardBtnList = ref([])

let formState = ref({})
let evalDetailsInfo = ref({})

let isConfimDelete = ref('');
let deleteId = ref('')
let modalTitle = ref('')

let container = ref(null)
let retesConfig = null

onMounted(async () => {
  nextTick(() => {
    initReteContainer()
  })
})


//父组件调用的方法，传递运行后的数据
const runReturnResult = (data) => {
  evalDetailsInfo.value = data
}

//暴露runReturnResult给父组件调用
defineExpose({
  runReturnResult
})

//source子组件返回的数据
const sourceReturn  = (dirUrl,type) => {
  let item
  switch (type) {
    case 1:
        //找到evalDetailsInfo.value.evalSchemaDataSources比对esdsrcSig与formState.value.id
      item = evalDetailsInfo.value.evalSchemaDataSources.find(item => item.esdsrcSig === formState.value.id)
      item.esdsrcLocalDir = dirUrl
      break;
    case 2:
      item = evalDetailsInfo.value.evalSchemaDataSinks.find(item => item.esdsnkSig === formState.value.id)
      item.esdsnkNameI18n = dirUrl
      item.esdsnkOutputData = ""
      break;
    case 3:
      item = evalDetailsInfo.value.evalSchemaNodes.find(item => item.esNodeSig === formState.value.id)
      item.esNodePluginParams = dirUrl
      break;
    case 4:
      item = evalDetailsInfo.value.evalSchemaDataSources.find(item => item.esdsrcSig === formState.value.id)
      item.esdsrcNodeParams = dirUrl
      break;
  }
  updateNode()
}

//递归获取到节点数据
const findNodeById = (nodes, id) => {
  for (const node of nodes) {
    if (id.includes(node.evalComponentSig)) {
      return node;
    }
    if (node.children && node.children.length > 0) {
      const found = findNodeById(node.children, id);
      if (found) {
        return found;
      }
    }
  }
  return null;
};

// 处理节点并添加到 Rete 中
const processNodes = async (nodes, type, addRootNode) => {
  for (const item of nodes) {
    const foundNode = findNodeById(cardBtnList.value, item[type]);
    if (foundNode) {
      // 添加节点
      //循环cardBtnList.value找到value对应foundNode.componentType
      let pa = cardBtnList.value.find(item => item.value === foundNode.componentType)
      await addRootNode(item[type], foundNode.componentName, type === 'esdsrcSig' ? 2 : type === 'esNodeSig' ? 3 : 1, pa, foundNode);
    }
  }
};

// 添加连接线
const addConnections = async (nodes, sourceKey, targetKey) => {
  for (const item of nodes) {
    if (item[sourceKey].length > 0) {
      let node = retesConfig.editor.getNode(item[sourceKey]);
      for (const target of item[targetKey]) {
        let targetNode = retesConfig.editor.getNode(target);
        if (node && targetNode) {
          // 创建连接线
          await retesConfig.editor.addConnection(new ClassicPreset.Connection(node, "out", targetNode, "int"));
        }
      }
    }
  }
};

//获取评估方案
const getEvalById = () => {
  getEvalProposalById({
    id: evalSig.value
  }).then(async res => {
    if (res.code === 200) {
      evalDetailsInfo.value = res.data;

      evalDetailsInfo.value.evalSchemaDataSources = evalDetailsInfo.value.evalSchemaDataSources || [];
      evalDetailsInfo.value.evalSchemaNodes = evalDetailsInfo.value.evalSchemaNodes || [];
      evalDetailsInfo.value.evalSchemaDataSinks = evalDetailsInfo.value.evalSchemaDataSinks || [];

      // 处理数据源节点
      await processNodes(evalDetailsInfo.value.evalSchemaDataSources, 'esdsrcSig', addRootNode);
      // 处理数据预处理节点
      await processNodes(evalDetailsInfo.value.evalSchemaNodes, 'esNodeSig', addRootNode);
      // 处理评估结果展示节点
      await processNodes(evalDetailsInfo.value.evalSchemaDataSinks, 'esdsnkSig', addRootNode);

      // 添加连接线
      await addConnections(evalDetailsInfo.value.evalSchemaDataSources, 'esdsrcSig', 'esdsrcDownNodeIds');
      // await addConnections(evalDetailsInfo.value.evalSchemaNodes, 'esNodeSig', 'esNodeUpstream');
      await addConnections(evalDetailsInfo.value.evalSchemaNodes, 'esNodeSig', 'esNodeDownstream');
      // await addConnections(evalDetailsInfo.value.evalSchemaDataSinks, 'esdsnkSig', 'esdsnkUpIds');
      // 调用自动排列
      await retesConfig.layout(true);
    } else {
      message.error(res.message)
    }
  });
};

// 连接建立时的回调函数
const handleConnectionMade = ({ source, target }) => {
  const sourceNode = retesConfig.editor.getNode(source.id);
  const targetNode = retesConfig.editor.getNode(target.id);

  // 定义节点类型与对应处理信息的映射
  const typeMap = {
    '数据预处理': {
      list: evalDetailsInfo.value.evalSchemaNodes,
      key: 'esNodeSig',
      upKey: 'esNodeUpstream',
      downKey: 'esNodeDownstream',
    },
    '数据源': {
      list: evalDetailsInfo.value.evalSchemaDataSources,
      key: 'esdsrcSig',
      downKey: 'esdsrcDownNodeIds',
    },
    '评估结果展示': {
      list: evalDetailsInfo.value.evalSchemaDataSinks,
      key: 'esdsnkSig',
      upKey: 'esdsnkUpIds',
    },
  };

  // 更新目标节点的数据
  const targetTypeInfo = typeMap[targetNode.child.componentType];
  if (targetTypeInfo) {
    const targetList = targetTypeInfo.list;
    const targetKey = targetTypeInfo.key;

    targetList.forEach(item => {
      if (item[targetKey] === targetNode.id && targetTypeInfo.upKey) {
        if (!item[targetTypeInfo.upKey].includes(sourceNode.id)) {
          item[targetTypeInfo.upKey].push(sourceNode.id);
        }
      }
    });
  }

  // 更新源节点的数据
  const sourceTypeInfo = typeMap[sourceNode.child.componentType];
  if (sourceTypeInfo) {
    const sourceList = sourceTypeInfo.list;
    const sourceKey = sourceTypeInfo.key;

    sourceList.forEach(item => {
      if (item[sourceKey] === sourceNode.id) {
        if (sourceTypeInfo.downKey && !item[sourceTypeInfo.downKey].includes(targetNode.id)) {
          item[sourceTypeInfo.downKey].push(targetNode.id);
        }
        if (sourceTypeInfo.upKey && item[sourceKey] === targetNode.id && !item[sourceTypeInfo.upKey].includes(sourceNode.id)) {
          item[sourceTypeInfo.upKey].push(sourceNode.id);
        }
      }
    });
  }

  // 调用更新函数
  updateNode();
};

// 获取组件列表
const getNodeList = () => {
  getAllComponent()
    .then(res => {
      if (res.code === 200) {
        const data = res.data;
        // 将 data 对象转换为数组，并创建 list
        const list = Object.keys(data).map(key => ({
          title: key,
          value: key,
          children: data[key]
        }));
        // 将 '数据源' 放到数组的最前面
        list.sort((a, b) => (a.value === '数据源' ? -1 : b.value === '数据源' ? 1 : 0));
        cardBtnList.value = list;
        getEvalById();
      } else {
        message.error(res.message);
      }
    })
    .catch(err => {
      message.error(err);
    });
};

//选择数据类型
const selectedNodeType = (label) => {
  const acceptMap = {
    'XML': '.xml',
    'Excel': '.xlsx',
    'TXT': '.txt',
    'SQLITE': '.db', // 如需支持 SQLITE，可取消注释
    '仿真运行结果': '.json',
  };
  formState.value.selectAccept = acceptMap[label] || '';
}

// 添加节点按钮的处理函数
const handleAddBtnNode = async (item, child) => {
  // 使用映射关系减少 if else 语句
  const typeMap = {
    "数据源": 2,
    "数据预处理": 3,
  };
  const type = typeMap[item.value] || 1; // 默认类型为 1
  let id = child.evalComponentSig + '_' + new Date().getTime();
  await addRootNode(id, child.componentName, type, item, child);
  await handleUpdateEval(item, child,id);
};

// 修改评估方案函数
const handleUpdateEval = async (item, child,id) => {
  message.success('添加成功！');
  // 定义数据映射，减少 if else 语句
  const dataMap = {
    "数据源": () => {
      evalDetailsInfo.value.evalSchemaDataSources.push({
        esdsrcDownNodeIds: [],
        esdsrcLocalDir: "",
        esdsrcNodeName: child.componentName,
        esdsrcNodeNameI18n: child.componentNameI18n,
        esdsrcSig: id,
        esdsrcType: item.value,
      });
    },
    "数据预处理": () => {
      evalDetailsInfo.value.evalSchemaNodes.push({
        esNodeDownstream: [],
        esNodePluginName: child.componentName,
        esNodePluginNameI18n: child.componentNameI18n,
        esNodeSig: id,
        esNodeType: item.value,
        esNodeUpstream: [],
      });
    },
    "评估结果展示": () => {
      evalDetailsInfo.value.evalSchemaDataSinks.push({
        esdsnkNameI18n: child.componentNameI18n,
        esdsnkName: child.componentName,
        esdsnkSig: id,
        esdsnkUpIds: [],
      });
    },
  };
  // 根据 item.value 执行对应的函数
  const updateFunc = dataMap[item.value];
  if (updateFunc) {
    updateFunc();
  }
  await updateNode();
};

// 更新节点信息函数
const updateNode = async () => {
  // 删除不必要的属性
  if (evalDetailsInfo.value.audit) {
    delete evalDetailsInfo.value.audit;
  }
  // 调用接口更新评估方案
  try {
    const res = await updateEvalProposal({ ...evalDetailsInfo.value });
    if (res.code !== 200) {
      message.error(res.message);
      return false;
    }
    return true;
  } catch (error) {
    message.error(error.message);
    return false;
  }
};

// 初始化加载 Rete
const initReteContainer = async () => {
  retesConfig = await createEditor(container.value, handleConnectionMade)
  getNodeList()
  retesConfig.area.addPipe(context => {
    if (context.type === 'nodepicked') {
      // 监听到节点的点击事件
      const node = retesConfig.editor.getNode(context.data.id)
      addNodeId.value = node.id;
      deleteId.value = node.id;
      open.value = true
      formState.value.itemData = node.item
      formState.value.childData = node.child
      formState.value.id = node.id
      modalTitle.value = node.label
      selectedNodeType(node.label)
      isConfimDelete.value = '是否删除' + node.label + '?'
    }
    return context
  })
  // 调用自动排列
  await retesConfig.layout(true);
}

// 定义节点类
class Node extends ClassicPreset.Node {
  constructor (label) {
    super(label);
    this.width = 180;
    this.height = 140;
  }
}

class ButtonControl extends ClassicPreset.Control {
  constructor (node, label, onClick) {
    super();
    this.node = node; // 保存节点实例
    this.label = label;
    this.onClick = () => {
      onClick(node); // 在点击事件中传递节点 ID
    };
  }

  // 渲染按钮控件
  render () {
    const button = document.createElement('button');
    button.innerText = this.label;
    button.addEventListener('click', this.onClick);
    return button;
  }
}

// 添加节点
const addRootNode = async (id, name, type, item, child) => {
  const socket = new ClassicPreset.Socket("socket");
  const rootNode = new Node(name); // 使用自定义的 Node 类
  rootNode.id = id; // 设置节点的 ID
  rootNode.item = item;
  rootNode.child = child;

  // 根据节点类型添加输入输出
  switch (type) {
    case 1:
      rootNode.addInput("int", new ClassicPreset.Input(socket, '', true));
      break;
    case 2:
      rootNode.addOutput("out", new ClassicPreset.Output(socket));
      break;
    default:
      rootNode.addInput("int", new ClassicPreset.Input(socket,'', true));
      rootNode.addOutput("out", new ClassicPreset.Output(socket));
      break;
  }

  // 如果类型不是 1，添加按钮控件
  if (type !== 1) {
    rootNode.addControl(
      "button",
      new ButtonControl(rootNode, "edit", (node) => {
        addNodeId.value = node.id;
        open.value = true;
        // formState.value = getNodeData(evalIdxSysList.value, node.id);
        modalTitle.value = '';
      })
    );
  }

  await retesConfig.editor.addNode(rootNode);
};

// 删除确认
const showDeleteConfirm = () => {
  Modal.confirm({
    title: isConfimDelete.value,
    okText: '删除',
    okType: 'danger',
    cancelText: '取消',
    onOk () {
      removeOneNode()
    },
    onCancel () { },
  });
};

const removeNodeById = (nodes, idKey, deleteId) => {
  return nodes.filter(item => item[idKey] !== deleteId);
};

const removeIdFromConnections = (nodes, connectionKeys, deleteId) => {
  nodes.forEach(item => {
    connectionKeys.forEach(key => {
      item[key] = item[key].filter(id => id !== deleteId);
    });
  });
};

// 删除节点
function removeOneNode () {
  const node = retesConfig.editor.getNode(deleteId.value);
  // 删除节点
  retesConfig.editor.removeNode(deleteId.value)
  // 删除连接
  const connections = retesConfig.editor.getConnections().filter(conn => conn.source === deleteId.value || conn.target === deleteId.value);
  connections.forEach(conn => retesConfig.editor.removeConnection(conn.id));
  //判断后循环删除对应的节点数据
  if (node.child.componentType === '数据源') {
    evalDetailsInfo.value.evalSchemaDataSources = removeNodeById(evalDetailsInfo.value.evalSchemaDataSources, 'esdsrcSig', deleteId.value);
  } else if (node.child.componentType === '数据预处理') {
    evalDetailsInfo.value.evalSchemaNodes = removeNodeById(evalDetailsInfo.value.evalSchemaNodes, 'esNodeSig', deleteId.value);
  } else {
    evalDetailsInfo.value.evalSchemaDataSinks = removeNodeById(evalDetailsInfo.value.evalSchemaDataSinks, 'esdsnkSig', deleteId.value);
  }
  // 还需要删除数据的up和down中对应id的数据
  removeIdFromConnections(evalDetailsInfo.value.evalSchemaDataSources, ['esdsrcDownNodeIds'], deleteId.value);
  removeIdFromConnections(evalDetailsInfo.value.evalSchemaNodes, ['esNodeDownstream', 'esNodeUpstream'], deleteId.value);
  removeIdFromConnections(evalDetailsInfo.value.evalSchemaDataSinks, ['esdsnkUpIds'], deleteId.value);
  deleteId.value = ""
  open.value = false
  message.success('删除成功！')
  // 修改接口
  updateNode()
}

</script>

<style>
.addEvalSys {
  width: 100%;
  height: calc(94vh - 20px);
}

.rete-container {
  width: 100%;
  height: 100%;
}

.bottomAdd {
  position: absolute;
  bottom: 20px;
  left: 20px;
  z-index: 99;
}

.ant-popover-inner {
  max-width: 400px !important;
}

.addEvalsDraw .ant-drawer-content {
  background: rgba(0, 0, 0, 0.7);
}

.addEvalsDraw .ant-drawer-content-wrapper {
  height: calc(94vh - 20px);
  margin-top: 7.5vh;
}

.addEvalsDraw .ant-drawer-close {
  color: #fff;
}

.addEvalsDraw .ant-drawer-title {
  color: #fff;
}

.addEvalsDraw .ant-upload-text {
  color: #fff !important;
}

.addEvalsDraw .ant-drawer-body {
  padding: 15px;
}

.addEvalsDraw .ant-upload-wrapper .ant-upload-list .ant-upload-list-item .ant-upload-list-item-actions .ant-upload-list-item-action.ant-btn-sm>span {
  color: red;
}
</style>