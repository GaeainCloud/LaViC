<template>
  <div class="recycleBin">
    <div style="margin-bottom: 20px;text-align: right;">
        <a-button @click="handleBatchDelete" type="danger">{{ $t('message.batch') + $t('message.completelyDelete') }}</a-button>
    </div>
    <a-table :columns="columns" :data-source="info" :size="'small'" :row-key="record => record.agentKey" :row-selection="{ selectedRowKeys: state.selectedRowKeys, onChange: onSelectChange }" :loading="load" style="max-width: 100%;max-height: 100%;" :pagination="false">
      <template v-slot:bodyCell="{ column, record }">
        <template  v-if="column.key === 'operation'">
            <a-button type="link" :title="$t('message.completelyDelete')" @click="handleDelete(record)" danger>
                <DeleteOutlined />
            </a-button>
        </template>
      </template>
    </a-table> 
  </div>
</template>

<script setup>
import {ref,reactive,onMounted,createVNode,watch,computed,nextTick } from "vue"
import { useRouter, useRoute } from 'vue-router';
import { useI18n } from "vue-i18n";
import { getDeleteAgent,clearAgent } from "../../utils/api.js";
import { DeleteOutlined } from '@ant-design/icons-vue';
import { Modal, message, } from 'ant-design-vue';
import deepCopy from '/public/js/deepCopy.js';//深拷贝 
import store from '../../store/index'

const { t } = useI18n();
const router = useRouter()
const route = useRoute()
let info = ref([])
let load = ref(true)
let columns = [
    {
        title: 'agentKey',
        dataIndex: "agentKey",
        key: "agentKey"
    },{
        title: t('message.agentName'),
        dataIndex: "agentName",
        key: "agentName"
    },
    {
        title: t('message.agentNameI18n'),
        dataIndex: "agentNameI18n",
        key: "agentNameI18n"
    },
    {
        title: t('message.operation'),
        key: "operation",
        fixed: "right",
    }
]

const state = reactive({
  selectedRowKeys: [],
  loading: false,
});

onMounted(() => {
    getRecycleBinList()
})

//批量彻底删除
const handleBatchDelete =() => {
    if(state.selectedRowKeys.length == 0) {
        message.warning('请选择要删除的数据')
        return
    }
    Modal.confirm({
        title: '删除',
        content: '是否彻底删除选中的数据',
        onOk () {
            clearAgent(state.selectedRowKeys).then(res => {
                if(res.code == 200) {
                    message.success('删除成功')
                    getRecycleBinList()
                }else{
                    message.error(res.message)
                }
            })
        }
    })
}

//多选时触发
const onSelectChange = selectedRowKeys => {
  state.selectedRowKeys = selectedRowKeys;
};

// 点击彻底删除
const handleDelete = (record) => {
    Modal.confirm({
        title: '删除',
        content: '是否彻底删除该条数据',
        onOk () {
            clearAgent([record.agentKey]).then(res => {
                if(res.code == 200) {
                    message.success('删除成功')
                    getRecycleBinList()
                }else{
                    message.error(res.message)
                }
            })
        }
    })
}

// 获取回收站列表
const getRecycleBinList = () => {
    load.value = true
    getDeleteAgent().then(res => {
        if(res.code == 200) {
            info.value = res.data
            load.value = false
        }else{
            message.error(res.message)
        }
    })
}

</script>

<style lang="less">

</style>
