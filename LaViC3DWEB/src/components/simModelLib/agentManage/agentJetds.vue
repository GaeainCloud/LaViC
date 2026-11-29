<template>
    <div style="display:flex;align-items: flex-start;">
        <div style="flex:10;">
            <a-row :gutter="10" v-for="(item,index) in jetdsList" :key="item.jetdsSelectList" align="middle" style="margin-bottom: 10px;">
                <a-col :span='22' style="display: flex; align-items: center;">
                     <a-cascader v-model:value="item.agentJetdsCode" :options="jetdsSelectList" :fieldNames="{ label: 'codeLabel', value: 'code', children: 'children' }"
                     style="margin-right: 2%;" :style="{width: addHideAction ? '30%' : '100%' }" :placeholder="$t('message.pleaseChoose') + $t('message.equipmentClassification')"  />
                    <a-input :placeholder="$t('message.pleaseEnter')" v-if="addHideAction" @input="validateInput3(item)" style="width: 30%;margin-right: 2%;" v-model:value="item.agentJetdsCodeEx" />
                    <a-select v-model:value="item.relatedActions" v-if="addHideAction" mode="multiple" style="width: 30%;" :placeholder="$t('message.pleaseChoose')" class="jetds-select" popupClassName="jetds-select-popup">
                        <a-select-option v-for="(item) in axnList" :key="item.key"  :value="item.parameters.axnKeyword">{{ item.title }}</a-select-option>
                    </a-select>
                </a-col>
                <a-col :span="2" style="text-align: center;">
                    <a-popconfirm :title="$t('message.isDelConfirm')" ok-text="Yes" cancel-text="No" @confirm="deleteJetdList(index)">
                        <a-button danger shape="circle" class="jetds-action-btn">
                            <template #icon>
                                <MinusOutlined class="jetds-action-icon" />
                            </template>
                        </a-button>
                    </a-popconfirm>
                </a-col>
            </a-row>
        </div>
        <div style="flex:1; display: flex; justify-content: center; align-items: center; height: 32px;">
            <a-button type="primary" @click="addJetdList" shape="circle" class="jetds-action-btn">
            <template #icon>
                <PlusOutlined class="jetds-action-icon" />
            </template>
            </a-button>
        </div>
    </div>
</template>

<script setup>
import { ref, onMounted, computed, reactive, watch, toRefs, defineProps, nextTick, watchEffect } from 'vue';
import deepCopy from '/public/js/deepCopy.js';//深拷贝
import axios from 'axios'
import { message, Modal } from 'ant-design-vue';
import { PlusOutlined, MinusOutlined, CloseCircleOutlined, CloseOutlined } from '@ant-design/icons-vue';
import { getAllInstallPosition,saveInstallPosition,updateInstallPosition,getAllEquipType,saveEquipType,updateEquipType,getAllEquipUsage,updateEquipUsage,saveEquipUsage } from '../../../utils/api.js'
import { useI18n } from "vue-i18n";
const { t } = useI18n();
const props = defineProps({
    jetdsList: {
        type: Array,
        default: () => []
    },
    axnList: {
        type: Array,
        default: () => []
    },
    showAction: {
        type: Boolean,
        default: true
    },
});

let jetdsList = ref()
let axnList = ref(props.axnList.children)
let jetdsSelectList = ref([]);//装备分类选择的list
let addHideAction = toRefs(props).showAction

onMounted(() => {
    jetdsList.value = props.jetdsList
    getAllInstall()
})

  //获取到安装位置的数据
const getAllInstall =() => {
    getAllInstallPosition({
        pageNum: 1,
        pageSize: 9999,
    }).then(res => {
        if(res.code === 200) {
            jetdsSelectList.value = res.data.content
            getAllEquipTypeData()
        }
    })
}

//获取到装备类型
const getAllEquipTypeData =() => {
    getAllEquipType({
        pageNum: 1,
        pageSize: 9999,
    }).then(res => {
        if(res.code === 200) {
            for (const iterator of jetdsSelectList.value) {
                iterator.codeLabel = iterator.code + '('+ iterator.description  +')'
                iterator.children = res.data.content
            }
            getAllEquipUsageData()
        }
    })
}

//获取到装备用途
const getAllEquipUsageData =() => {
    getAllEquipUsage({
        pageNum: 1,
        pageSize: 9999,
    }).then(res => {
        if(res.code === 200) {
            for (const iterator of jetdsSelectList.value) {
                for (const item of iterator.children) {
                    item.codeLabel = item.code + '('+ item.description  +')'
                    for (const itemlabel of res.data.content) {
                        itemlabel.codeLabel = itemlabel.code + '('+ itemlabel.description  +')'
                    }
                    item.children = res.data.content
                }
            }
        }
    })
}
  //限制数字输入
const validateInput3 = (item) => {
  let inputValue = item.agentJetdsCodeEx;
  // 去除非法字符，只保留字母和数字
  inputValue = inputValue.replace(/[^a-zA-Z0-9]/g, '');
  // 直接更新项，不再需要检查开头字符
  item.agentJetdsCodeEx = inputValue;
}

//删除该项装备分类
const deleteJetdList = (index) => {
    jetdsList.value.splice(index, 1)
}

//添加装备分类
const addJetdList =() => {

    if(jetdsList.value == null) {
        jetdsList.value = []
    }
    jetdsList.value.push({
        "agentJetdsCode": "",
        "agentJetdsCodeEx": "",
        "relatedActions": []
    })
}

</script>

<style>
.jetds-action-btn {
    display: inline-flex;
    align-items: center;
    justify-content: center;
    line-height: 1;
    padding: 0 !important;
    width: 32px;
    height: 32px;
}

.jetds-action-btn .ant-btn-icon {
    display: inline-flex;
    align-items: center;
    justify-content: center;
    line-height: 1;
}

.jetds-action-icon {
    display: block;
    vertical-align: middle;
}

/* Select component alignment fixes */
.jetds-select .ant-select-selection-item {
    display: inline-flex !important;
    align-items: center !important;
}

.jetds-select .ant-select-selection-item-remove {
    display: inline-flex !important;
    align-items: center !important;
    justify-content: center !important;
    top: auto !important;
    margin-top: 0 !important;
    line-height: 1 !important;
}

/* Dropdown alignment fixes */
.jetds-select-popup .ant-select-item-option-content {
    display: flex !important;
    align-items: center !important;
}

.jetds-select-popup .ant-select-item-option-state {
    display: flex !important;
    align-items: center !important;
}
</style>
