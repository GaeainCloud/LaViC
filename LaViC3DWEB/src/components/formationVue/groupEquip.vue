<template>
  <div id="groupEquip">
    <a-drawer v-model:open="showEquip" class="groupEquip" :mask="false" :closable="false" title="阿利伯克驱逐舰" placement="right">
        <div style="color: #fff;">
            <div class="equipTitle">
                <!-- <div >阿利伯克驱逐舰</div> -->
                <div>
                    <div></div>
                    <img src="" alt="">
                </div>
            </div>
            <div class="basicInfo">
                <div class="fllowTitle">基本信息</div>
                <a-form :model="basicInfoForm" :label-col="{ span: 5 }" :wrapper-col="{ span: 16 }" autocomplete="off">
                    <a-form-item label="阵营">
                       
                    </a-form-item>
                    <a-form-item label="编组">
                        <a-button>查看兵力编成</a-button>
                    </a-form-item>
                    <a-form-item label="装备分类">
                        
                    </a-form-item>
                </a-form>
            </div>
            <div class="statusInfo">
                <div class="fllowTitle"></div>
            </div>
        </div>
    </a-drawer>
    <div v-if="isShowFormationDialog">
        <a-card title="编组编成" style="width: 300px">
            <!-- <template #extra><a href="#">more</a></template> -->
            <a-tabs v-model:activeKey="activeKey" :tab-position="'left'" @tabScroll="callback">
                <a-tab-pane v-for="i in 30" :key="i" :tab="`Tab-${i}`">Content of tab {{ i }}</a-tab-pane>
            </a-tabs>
        </a-card>
    </div>
  </div>
</template>

<script setup>
import { ref,onMounted,reactive } from 'vue';
let isShowFormationDialog = ref(false);
let showEquip = ref(false);
let basicInfoForm = ref({
    camp: '美国',
    formation: '阿利伯克驱逐舰',
    equipType: '驱逐舰',
});
let treeData = ref([
    {
        title: '定远舰队',
        key: '0-0',
        isEquipNode: true,
        children: [
            { title: '定远号', key: '0-0-0', children: [],isEquipNode: false },
            { title: '扬威号', key: '0-0-1', children: [],isEquipNode: false },
            { title: '左一号', key: '0-0-2', children: [],isEquipNode: false },
            { title: '右一号', key: '0-0-3', children: [],isEquipNode: false },
        ],
    },
    {
        title: '致远舰队',
        key: '0-1',
        isEquipNode: true,
        children: [
            { title: '致远号', key: '0-1-0', children: [],isEquipNode: false  },
            { title: '靖远号', key: '0-1-1', children: [],isEquipNode: false },
            { title: '经远号', key: '0-1-2', children: [],isEquipNode: false },
            { title: '来远号', key: '0-1-3', children: [],isEquipNode: false },
        ],
    },
    {
        title: '平远舰队',
        key: '0-2',
        isEquipNode: true,
        children: [
            { title: '平远号', key: '0-1-0', children: [],isEquipNode: false  },
            { title: '广甲号', key: '0-1-1', children: [],isEquipNode: false  },
            { title: '福龙号', key: '0-1-2', children: [],isEquipNode: false  },
            { title: '策电号', key: '0-1-3', children: [],isEquipNode: false  },
        ],
    },
    {
        title: '镇远舰队',
        key: '0-3',
        isEquipNode: true,
        children: [
            { title: '镇远号', key: '0-1-0', children: [],isEquipNode: false  },
            { title: '镇边号', key: '0-1-1', children: [],isEquipNode: false  },
            { title: '镇中号', key: '0-1-2', children: [],isEquipNode: false  },
            { title: '镇东号', key: '0-1-3', children: [],isEquipNode: false  },
            { title: '镇南号', key: '0-1-4', children: [],isEquipNode: false  },
            { title: '镇西号', key: '0-1-5', children: [],isEquipNode: false  },
            { title: '镇北号', key: '0-1-6', children: [],isEquipNode: false  },
        ],
    },
]);

//获取到全部的编组树数据
const getFormationsTree = () => {
    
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

</script>

<style>
#groupEquip .ant-tree{
    background: #000;
    color: #fff;
}
#groupEquip .ant-tree-node-selected{
    background: #333 !important;
}
.statusInfo{
    padding-top: 10px;
}
.basicInfo{
    padding-top: 10px;
}
.groupEquip .ant-drawer-title{
    color: #fff !important;
}
.groupEquip .ant-drawer-body{
    padding: 10px;
}
</style>