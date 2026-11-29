<template>
    <div class="">
        <a-form :model="btndsConfig" style="margin-top: 20px;" :label-col="{style: {width: '160px',}}" name="basic" autocomplete="off">
            <a-form-item :label=" $t('message.treeNodeKey')">
                <a-input disabled :placeholder="$t('message.pleaseEnter') + $t('message.treeNodeKey')" v-model:value="btndsConfig.btndkey" />
            </a-form-item>
            <a-form-item :label=" $t('message.treeNodeName')">
                <a-input :placeholder="$t('message.pleaseEnter') + $t('message.treeNodeName')" v-model:value="btndsConfig.btndName" />
            </a-form-item>
            <a-form-item :label=" $t('message.treeNodeNameI18n')">
                <a-input :placeholder="$t('message.pleaseEnter') + $t('message.treeNodeNameI18n')" v-model:value="btndsConfig.btndNameI18n" />
            </a-form-item>
            <!-- <a-form-item :label=" $t('message.treeNodebtndPath')">
                <a-input :placeholder="$t('message.pleaseEnter') + $t('message.treeNodebtndPath')" v-model:value="btndsConfig.btndPath" />
            </a-form-item> -->
            <a-form-item :label=" $t('message.treeNodebtndType')">
                <!-- <a-input :placeholder="$t('message.pleaseEnter') + $t('message.treeNodebtndType')" v-model:value="btndsConfig.btndType" /> -->
                <a-select ref="select" v-model:value="btndsConfig.btndType" style="width: 300px">
                    <a-select-option :value="-1">未定义节点</a-select-option>
                    <a-select-option :value="0">动作节点</a-select-option>
                    <a-select-option :value="1">条件节点</a-select-option>
                    <a-select-option :value="2">顺序节点</a-select-option>
                    <a-select-option :value="3">选择节点</a-select-option>
                    <a-select-option :value="4">组合逻辑节点</a-select-option>
                </a-select>
            </a-form-item>
            <a-form-item>
                <a-button type="primary" @click="addBtndAxns(btndsConfig.btndAxns)">添加节点表达式</a-button>
                <!-- <div  style="border-bottom: 1px solid #f1f1f1;" v-for="(item, index) in btndsConfig.btndAxns">
                    <a-popconfirm title="确定要删除吗?" ok-text="确认" cancel-text="取消"
                        @confirm="deleteBtndAxns(btndsConfig.btndAxns, index)">
                        <div style="text-align:right;padding-top:10px;">
                            <CloseCircleOutlined style="cursor: pointer;font-size:20px;" />
                        </div>
                    </a-popconfirm>
                    <a-form :model="btndsConfig.btndAxns" style="margin-top: 20px;" :label-col="{style: {width: '160px',}}" name="basic" autocomplete="off">
                        <a-form-item :label= " $t('message.BehaviorTreeActionkey')">
                            <a-input :placeholder="$t('message.pleaseEnter') + $t('message.BehaviorTreeActionkey')" v-model:value="item.btndAxnKey"/>
                        </a-form-item>
                        <a-form-item :label= " $t('message.BehaviorTreeActionObject')">
                            <a-input :placeholder="$t('message.pleaseEnter') + $t('message.BehaviorTreeActionObject')" v-model:value="item.btndAxnInputObject"/>
                        </a-form-item>
                    </a-form>
                </div> -->
                <a-table :columns="columns" :data-source="btndsConfig.btndAxns" :pagination="false">
                    <template v-slot:bodyCell="{ column, record,index  }">
                        <template v-if="column.key === 'operation'">
                            <i class="iconfont" @click="delbtndAxns(index)" style="font-size: 17px;margin-left: 5px; cursor:pointer" :title="$t('message.delete')">&#xec7b;</i>
                        </template>
                        <template v-else>
                            <a-input v-model:value="record[column.dataIndex]"/>
                        </template>
                    </template>
                </a-table>

            </a-form-item>
            <a-form-item :label=" $t('message.treeNodebtndScriptActivated')">
                <a-switch v-model:checked="btndsConfig.btndScriptActivated" />
            </a-form-item>
            <a-form-item v-if="btndsConfig.btndScriptActivated" :label=" $t('message.treeNodebtndScript')">
                <Codemirror ref="cm" @codeValue="codeValue" :codeM="btndsConfig.btndScriptList"></Codemirror>
                <!-- <a-input :placeholder="$t('message.pleaseEnter') + $t('message.BehaviorTreeActionObject')" v-model:value="btndsConfig.btndScriptList"/> -->
            </a-form-item>
        </a-form>
    </div>
</template>

<script setup>
import { ref,onMounted,toRefs,defineProps,watch, nextTick } from "vue" 
import { useI18n } from "vue-i18n";
import {CloseCircleOutlined,PlusOutlined,CheckOutlined} from '@ant-design/icons-vue'
import Codemirror from "./codeMIrror.vue";//代码编辑框组件

const { t } = useI18n();
const columns = [
  {
    title: t('message.BehaviorTreeActionkey'),
    dataIndex: 'btndAxnKey',
    key: 'btndAxnKey'
  },
  {
    title: t('message.BehaviorTreeActionObject'),
    dataIndex: 'btndAxnInputObject',
    key: 'btndAxnInputObject'
  },{
    title: t('message.operation'),
    dataIndex: 'operation',
    key: 'operation',
  }
]

const props = defineProps({
    btndsData: {
        type: Object,
        default: () => {}
    },
});
let btndsConfig = toRefs(props).btndsData
// const btndsConfig = ref(props.btndsData);

onMounted(()=>{
})

watch(()=>btndsConfig.value,(newValue)=>{
    console.log(newValue)
},{deep: true})

const codeValue = (e) => {
    btndsConfig.btndScriptList = e
}

const addBtndAxns = (dataList) =>{
    if (!dataList) {
        dataList = []
    }
    dataList.push({
        btndAxnKey: "",
        btndAxnInputObject: ""
    })
}
// const deleteBtndAxns = (dataList, index) => {
//   dataList.splice(index, 1)
// }

const delbtndAxns = (index)=>{
    btndsConfig.value.btndAxns.splice(index, 1);
}

const updateBtndsConfig = (index, key, value) => {
    // this.btndsConfig.btndAxns[index][key] = value;
}

</script>

<style scoped>

</style>