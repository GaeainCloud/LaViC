<template>
    <!-- 行为树 -->
    <div class="tree-container">
        <a-drawer width="40%" :mask="false" title="行为树配置" :visible="isOODAofAxns == 13" @close="closeDrawer">
            <template #extra>
                <a-button style="margin-right: 8px" @click="closeDrawer">取消</a-button>
                <a-button v-if="statusType != 'detail'" type="primary" @click="onSubmit">保存</a-button>
            </template>
            <a-form :model="treeConfig" ref="formRef" :rules="treeConfigRules" :label-col="{ style: { width: '160px', } }" name="basic"
                autocomplete="off">
                <a-form-item label="行为树是否被激活">
                    <a-switch v-model:checked="treeConfig.btActivated" />
                </a-form-item>
                <a-form-item label="行为树btKey">
                    <a-input disabled v-model:value="treeConfig.btKey" />
                </a-form-item>
                <a-form-item name="btName" label="行为树名称">
                    <a-input v-model:value="treeConfig.btName" />
                </a-form-item>
                <a-form-item name="btNameI18n" label="行为树名称I18n">
                    <a-input v-model:value="treeConfig.btNameI18n" />
                </a-form-item>
                <a-form-item label="根节点key">
                    <a-input disabled v-model:value="treeConfig.btndRootKey" />
                </a-form-item>
                <a-form-item>
                <a-directory-tree :expandedKeys="getTreeNodeKeys(BehaviorTreeData)" v-model:selectedKeys="selectedTreeKeys"
                    :tree-data="BehaviorTreeData" @select="clickTreeSelect" class="tree-directory-tree"></a-directory-tree>
                </a-form-item>
                <a-form-item v-if="treeBbtndsByIdVis">
                    <a-button @click="addBtnds" type="primary" style="margin-bottom:5px">添加子节点</a-button>
                    <treeBtndsVue :btndsData="treeConfig.btndsList" />
                </a-form-item>
            </a-form>
        </a-drawer>
    </div>
</template>

<script setup>
import { ref,onMounted,toRefs,defineProps,defineEmits,watch} from "vue" 
import { useI18n } from "vue-i18n";
import { useRouter, useRoute } from 'vue-router';
import deepCopy from '/public/js/deepCopy.js';//深拷贝
import { message,Modal } from 'ant-design-vue';
import { PlusOutlined, CloseOutlined } from '@ant-design/icons-vue';
import {saveBehaviorTree,updateBehaviorTree,getBehaviorTree,selectTreeNode } from '../../../utils/api'
import treeBtndsVue from './treeBtnds.vue';//行为树表单

const { t } = useI18n();
const formRef = ref()
const route = useRoute()
const router = useRouter()
let statusType = route.query.status
const emit = defineEmits(['closeDrawerForm','saveMenu'])
const props = defineProps({
    treeConfig: {
        type: Object,
        default: () => {}
    },
    isOODAofAxns: {type: Number}
});
const isOODAofAxns = toRefs(props).isOODAofAxns
let treeConfig = toRefs(props).treeConfig

watch(()=>treeConfig.value,(newValue)=>{
    BehaviorTreeData.value = [];  //树形数据重新赋值
    BehaviorTreeData.value[0] = {  //行为树目录
        title: treeConfig.value.btName,
        key: treeConfig.value.btKey,
        children: buildTree(treeConfig.value.btnds)
    }
    selectedTreeKeys.value = []
    // initVardefs()
},{deep: true})

const selectedTreeKeys = ref([]); //树形控件选择
const BehaviorTreeData = ref([])

let treeConfigRules = {
  btName: [{
    required: true,
    message: t('message.pleaseEnter') + '行为树名称',
    trigger: 'blur',
  }],
  btNameI18n: [{
    required: true,
    message: t('message.pleaseEnter') + '行为树名称',
    trigger: 'blur',
  }],
}

onMounted(()=>{
    if(treeConfig.value) {
        BehaviorTreeData.value = [];  //树形数据重新赋值
        BehaviorTreeData.value[0] = {  //行为树目录
            title: treeConfig.value.btName,
            key: treeConfig.value.btKey,
            children: buildTree(treeConfig.value.btnds)
        }
        selectedTreeKeys.value = []
        treeBbtndsByIdVis.value = false
    }
})

function buildTree (data) {
  const tree = [];

  // 辅助函数，根据 btndkey 查找节点
  function findNodeByKey (key, nodes) {
    return nodes.find(node => node.key === key);
  }

  // 遍历每个节点
  data.forEach(nodeData => {
    const node = {
      title: nodeData.btndName,
      key: nodeData.btndkey,
    };

    // 如果有子节点，则处理子节点
    if (nodeData.btndPath) {
      const parentPath = nodeData.btndPath.split('/'); // 获取父节点路径
      let parentNode = null;
      let currentLevel = tree; // 从根节点开始搜索

      // 遍历父节点路径，查找每一级父节点
      for (const key of parentPath) {
        parentNode = findNodeByKey(key, currentLevel); // 在当前级别中查找父节点
        if (parentNode) {
          // 如果当前节点有子节点，则更新当前级别为子节点数组
          if (!parentNode.children) parentNode.children = [];
          currentLevel = parentNode.children;
        } else {
          break; // 如果找不到父节点，跳出循环
        }
      }

      // 将当前节点添加到父节点的子节点数组中
      currentLevel.push(node);
    } else {
      // 如果没有父节点路径，则将当前节点作为根节点添加到树中
      tree.push(node);
    }
  });

  return tree;
}

//行为树
function getTreeNodeKeys (tree) {
  // 递归获取所有节点的键
  const keys = [];
  tree.forEach((node) => {
    keys.push(node.key);
    if (node.children) {
      keys.push(...getTreeNodeKeys(node.children));
    }
  });
  return keys;
}

const clickBtndByPath = ref({})
const clickTreeSelect = async (event) =>{
  if(event[0]) {
    let res = await selectBtnd(BehaviorTreeData.value[0].key,event[0])
    clickBtndByPath.value = res //获取btndkey data赋值path使用
    let btndScriptList
    if(res) {
      if (res.btndScript) {
        btndScriptList = res.btndScript.join('\n');
      }
      treeConfig.value.btndsList = res
      treeConfig.value.btndsList.btndScriptList = btndScriptList
      treeBbtndsByIdVis.value = true
    }else{
      treeBbtndsByIdVis.value = false
    }
  }else{
    message.info('请先保存父级行为树！')
  }
} 

const selectBtnd = async (nodeData, btndKey) => {
  if(nodeData == btndKey) {
    message.info('请选择子节点！')
    return
  }else{
    let res = await selectTreeNode(route.query.agentKey, nodeData, btndKey)
    if (res.code == 200) {
      return res.data
    } else {
      message.error(res.data);
    }
  }

}

const treeBbtndsByIdVis = ref(false)
//点击添加Treebtnds数组
const addBtnds = () => {
  treeConfig.value.btndsList = {
    btndkey: "",
    btndName: "",
    btndNameI18n: "",
    btndPath: "",
    btndType: 0,
    btndAxns: [
      {
        btndAxnKey: "",
        btndAxnInputObject: ""
      }
    ],
    btndScriptActivated: false,
    btndScript: [],
    btndScriptList: ''
  }
}

//随机码
const generateUniqueId = (prefix = '') => {
  const timestamp = new Date().getTime();
  const randomId = Math.random().toString(36).slice(2);
  return prefix + timestamp + randomId;
}

//得到所有agentKey行为树
const selectAllTree = (agentKey) => {
  getBehaviorTree(agentKey).then(res => {
    if (res.code == 200) {
      for (let index = 0; index < res.data.length; index++) {
        const element = res.data[index];
        //更新目录树
        // agentConfigArray[0].children[11].children = res.data.map(element => ({
        //   key: element.btKey,
        //   title: '行为树' + element.btName,
        //   parameters: reactive(element)
        // }));
      }
    }
  })
}

const closeDrawer = () =>{
      isOODAofAxns.value = 0
      emit('closeDrawerForm')
  }
const onSubmit = () =>{
    if (treeConfig.value.btndsList) {
        treeConfig.value.btndsList.btndScript = treeConfig.value.btndsList.btndScriptList.split('\n');
        let exists = treeConfig.value.btnds.some(item => item.btndkey === treeConfig.value.btndsList.btndkey);
        // 匹配显示数据
        if (exists) {
        treeConfig.value.btnds.forEach((item, index) => {
            if (item.btndkey === treeConfig.value.btndsList.btndkey) {
            // 当 btndkey 匹配时，更新对应元素的值为 btndsList
            treeConfig.value.btnds[index] = deepCopy(treeConfig.value.btndsList);
            }
        });
        } else {
        treeConfig.value.btnds.push(deepCopy(treeConfig.value.btndsList));
        }
    }

    let treeConfigBtkey = treeConfig.value.btKey
    //遍历key随机赋值
    if (!treeConfig.value.btKey) {
        treeConfig.value.btKey = generateUniqueId()
        treeConfig.value.btnds[0].btndkey = generateUniqueId()
        treeConfig.value.btnds[0].btndType = 4
    } else {
        if (treeConfig.value.btnds) {
        treeConfig.value.btnds.forEach(chilItem => {
            if (!chilItem.btndkey) {
            chilItem.btndkey = generateUniqueId()
            }
        })
        }
    }

    if (treeConfig.value.btnds) {
        if (treeConfig.value.btnds.length <= 1) {
        treeConfig.value.btndRootKey = treeConfig.value.btnds[0].btndkey
        treeConfig.value.btnds[0].btndPath = treeConfig.value.btnds[0].btndkey
        } else {
        treeConfig.value.btnds.forEach(item => {
            if (!item.btndPath) {
            item.btndPath = clickBtndByPath.value.btndPath + '/' + item.btndkey
            }
        })
        }
    }
    
    let varData = deepCopy(treeConfig.value)
    varData.agentKey = route.query.agentKey

    formRef.value.validate().then(async () => {
      if (treeConfigBtkey) {//修改
          updateBehaviorTree(varData).then(res => {
          if (res.code == 200) {
              message.success('修改成功')
              // selectAllTree(route.query.agentKey)
              //目录更新
              updateBehavior(varData) //更新树目录
              emit('saveMenu','11',varData.btKey)
          }else{
              if(res.data.errors) {
              const resultString = res.data.errors
              .map(item => JSON.stringify(item)) // 或者使用模板字符串：`${item.name}, ${item.property1}, ${item.property2}`
              .join('\n'); // 每个对象的字符串用换行符分隔

              message.error(resultString)
              }else{
              message.error(res.message)
              }
          }
          })
      } else { //保存
          saveBehaviorTree(varData).then(res => {
          if (res.code == 200) {
              message.success('保存成功')
              // selectAllTree(route.query.agentKey)
              updateBehavior(varData)  //更新树目录
              emit('saveMenu',11)
          }else{
              if(res.data.errors) {
              const resultString = res.data.errors
              .map(item => JSON.stringify(item)) // 或者使用模板字符串：`${item.name}, ${item.property1}, ${item.property2}`
              .join('\n'); // 每个对象的字符串用换行符分隔

                message.error(resultString)
              }else{
                message.error(res.message)
              }
          }
          })
      }
    }).catch(error => {
      console.log('error', error);
    });

}

const updateBehavior = (data) =>{
  BehaviorTreeData.value = [];  //树形数据重新赋值
  BehaviorTreeData.value[0] = {
    title: data.btName,
    key: data.btKey,
    children: buildTree(data.btnds)
  }
}


</script>

<style scoped>

</style>