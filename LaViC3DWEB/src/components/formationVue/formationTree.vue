<template>
  <div id="formationTree">
    <a-tree v-model:expandedKeys="expandedKeys" blockNode show-icon :tree-data="treeData">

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
                    <!-- <a-menu-item v-if="getNodeByKey(key).formationPattern != null" key="2">增加下级编队</a-menu-item> -->
                    <a-menu-item v-if="getNodeByKey(key).formationPattern != null" key="3">删除编队</a-menu-item>
                    <a-menu-item v-if="getNodeByKey(key).formationPattern != null" key="4">编队重命名</a-menu-item>
                    <a-menu-item v-if="getNodeByKey(key).formationPattern == null" key="5">移出装备</a-menu-item>
                    <!-- <a-menu-item v-if="getNodeByKey(key).formationPattern == null" key="6">配置隶属关系</a-menu-item> -->
                </a-menu>
            </template>
        </a-dropdown>
        </template>
    </a-tree>
    <a-modal v-model:open="showEditForm" title="重命名">
        <a-form :model="editFormData" :label-col="{ span: 9 }" :rules="reNameRules" :wrapper-col="{ span: 16 }" autocomplete="off">
            <a-form-item label="编队名称" name="formationName">
                <a-input v-model:value="editFormData.formationName"></a-input>
            </a-form-item>
            <a-form-item label="编队国际化名称（中文）" name="formationNameI18n">
                <a-input v-model:value="editFormData.formationNameI18n"></a-input>
            </a-form-item>
        </a-form>
        <template #footer>
            <a-button key="back" @click="showEditForm = false">取消</a-button>
            <a-button key="submit" type="primary" :loading="editLoad" @click="handleEditFormation">确认</a-button>
        </template>
    </a-modal>
    <a-modal v-model:open="showAddEquip" title="增加装备">
        <a-form :model="basicInfoForm" ref="basicInfoFormRef" :rules="basicRules" :label-col="{ span: 5 }" :wrapper-col="{ span: 16 }" autocomplete="off">
            <a-form-item v-if="basicInfoForm.formationPattern == 0" name="isMainRoot" label="是否为长机">
                <a-radio-group v-model:value="basicInfoForm.isMainRoot" name="radioGroup">
                    <a-radio :value="true">是</a-radio>
                    <a-radio :value="false">否</a-radio>
                </a-radio-group>
            </a-form-item>
            <a-form-item label="实例" name="agentId">
                <a-select
                    @popupScroll="handlePopupScroll"
                    v-model:value="basicInfoForm.agentId"
                    @click.stop>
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
  </div>
</template>

<script setup>
import { ref,onMounted,reactive,nextTick } from 'vue';
import { getAllFormation,deleteFormation,getFormationById,updateFormation,getAllInstance,saveMember,deleteMember } from '../../utils/cesium.js'
import { message,Modal } from "ant-design-vue";
import deepCopy from '/public/js/deepCopy.js';//深拷贝
import { useStore } from 'vuex';
import { UserOutlined,PlusOutlined } from '@ant-design/icons-vue';
import { tr } from 'date-fns/locale';

const store = useStore(); // 获取 Vuex store 实例
let expandedKeys = ref([]);
let treeData = ref([
]);
let showEditForm = ref(false);
let editFormData = ref({});
let showAddEquip = ref(false);
let editLoad = ref(false)
const reNameRules = {
    formationName: [
        {
        required: true,
        message: '请输入编队名称',
        trigger: 'blur',
        },
    ],
    formationNameI18n: [
        {
        required: true,
        message: '请输入编队国际化名称（中文）',
        trigger: 'blur',
        },
    ]
};
const basicRules = {
    agentId: [
        {
            required: true,
            message: '请选择实例',
            trigger: 'change',
        },
    ],
    isMainRoot: [
        {
            required: true,
            message: '请选择是否是长机',
            trigger: 'change',
        },
    ]
};

let basicInfoForm = ref({
    isMainRoot: false,
});
let loadingMore = ref(false)
let instancePageNum = ref(1)
let agentList = ref([])
let scrollPosition
let checFormationSig = ref('')
let basicInfoFormRef = ref(null)
onMounted(() => {
    getFormationsTree();
});

// 关闭增加装备弹窗
const closeBasicInfoForm = () => {
    showAddEquip.value = false;
    basicInfoFormRef.value.resetFields();
}

//选中实例时保留name和别名数据
const handleSvaeData =(item) => {
    basicInfoForm.value.agentName = item.agentName;
    basicInfoForm.value.instanceName = item.instanceName;
}

// 生成 10 到 1000 范围内的随机数,用来生成偏移参数
const getRandomNumber = (min = 10, max = 1000) => {
  return Math.floor(Math.random() * (max - min + 1)) + min;
};

// 递归转换数据
const transformData = (data, isParent = true) => {
  return data.map(node => {
    const transformedNode = {
      key: node.formationSig || node.agentId + '/' + node.memberLevelPath,
      title: node.agentName ? `${node.agentName} (${node.instanceName})` : node.formationNameI18n,
      isMainRoot: node.isMainRoot,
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

//点击提交增加装备
const handleAddEquip = () => {
    basicInfoFormRef.value.validate().then(() => {
        let memberData = {
            "agentOffsetx": getRandomNumber(),
            "agentOffsety": getRandomNumber(),
            "agentOffsetz": getRandomNumber(),
        }
        //暂时写checFormationSig.value,后续如果存在编队中的编队，需要修改
        memberData.memberLevelPath = checFormationSig.value;
        memberData.formationSig = checFormationSig.value;
        memberData.agentId = basicInfoForm.value.agentId;
        memberData.mainRoot = basicInfoForm.value.isMainRoot
        memberData.agentName = basicInfoForm.value.agentName
        memberData.instanceName = basicInfoForm.value.instanceName
        saveMember(memberData).then(res => {
            if(res.code == 200) {
                message.success('添加装备成功');
                //重新获取编队编成
                getFormationsTree();
                closeBasicInfoForm()
            }else{
                message.error('添加失败');
            }
        })
    }).catch(() => {
        message.error('请填写完整信息');
    });
}

// 分页获取实例列表
const handlePopupScroll = (e) => {
    const { target } = e;
    const { scrollHeight, scrollTop, clientHeight } = target;
    if (scrollHeight - scrollTop === clientHeight) {
        instancePageNum.value += 1;
        loadingMore.value = true;
        scrollPosition = scrollTop; // 记录当前滚动位置
        // 已经到达底部，触发分页逻辑
        getAgentIdList();
    }
};

//点击获取到实例的列表
const getAgentIdList = () => {
    getAllInstance({
        campSig: store.getters.getUserCheckCampSig.campSig,
        pageNum: instancePageNum.value,
        pageSize: 100,
    }).then(res => {
        if (res.code === 200) {
            loadingMore.value = false;
            if (res.data.content.length === 0) {
                return
            } else {
                agentList.value = agentList.value.concat(res.data.content)
            }
            // 使用 nextTick 确保数据更新后再刷新下拉列表
            nextTick(() => {
                const dropdown = document.querySelector('.ant-select-dropdown');
                if (dropdown) {
                    dropdown.scrollTop = scrollPosition;
                }
            });
        }
    })
}

//编辑编队编成
const handleEditFormation = () => {
    editLoad.value = true;
    updateFormation(editFormData.value).then(res => {
        if(res.code ==200) {
            //重新获取编队编成
            getFormationsTree();
            showEditForm.value = false;
            editLoad.value = false;
            message.error('修改成功!');
            
        }else{
            message.error('修改失败!');
        }
    })
}

//获取到全部的编队树数据
const getFormationsTree = () => {
    getAllFormation().then(res => {
        if(res.code == 200) {
            treeData.value = res.data.formations;
            //循环把数组中的formationSig赋值给key
            treeData.value = transformData(treeData.value);
        }else{
            message.error(res.message);
        }
    })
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
            deleteFormation({
                formationSig: formationSig
            }).then(res => {
                if(res.code == 200) {
                    message.success('删除成功');
                    //重新获取编队编成
                    getFormationsTree();
                }else{
                    message.error(res.message);
                }
            })
        }
    });
}

//根据id获取编队编成
const getFormationDataById = (formationSig) => {
    getFormationById({
        formationSig
    }).then(res => {
        if(res.code == 200) {
            editFormData.value = res.data;
            showEditForm.value = true;
        }else{
            message.error('获取编队信息失败');
        }
    })
}

//移除装备
const handleConfimrDelete = (memberId) => {
    Modal.confirm({
        title: '确定移除该装备吗？',
        okText: '是',
        okType: 'danger',
        cancelText: '否',
        onOk () {
            let key = memberId.split('/')[0]
            deleteMember({
                // 暂时直接赋值,后面层级多了后需要截取修改
                formationSig: getNodeByKey(memberId).memberLevelPath,
                memberId: key,
            }).then(res => {
                if(res.code == 200) {
                    message.success('删除成功');
                    //重新获取编队编成
                    getFormationsTree();
                }else{
                    message.error(res.message);
                }
            })
        }
    });
}

//右键菜单点击事件
const onContextMenuClick = (treeKey,menuKey) => {
    if(menuKey == '3') {
        // 删除编队
        deleteFormations(treeKey)
    }else if(menuKey == '4') {
        // 重命名编队，打开重命名弹窗（可扩展为编辑）
        getFormationDataById(treeKey);
    }else if(menuKey == '1') {
        let formationData = getNodeByKey(treeKey)
        // 根据这个值来判断是否是长僚模式
        basicInfoForm.value.formationPattern = formationData.formationPattern
        checFormationSig.value = treeKey
        getAgentIdList();
        // 增加装备
        showAddEquip.value = true;
    }else if(menuKey == '5') {
        // 移出装备
        handleConfimrDelete(treeKey)
    }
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
};


</script>

<style>
#formationTree .ant-tree{
    background: #000;
    color: #fff;
}
#formationTree .ant-tree-node-selected{
    background: #333 !important;
}
</style>