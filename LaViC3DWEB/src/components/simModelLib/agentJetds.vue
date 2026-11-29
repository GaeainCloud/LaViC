<template>
    <div class="w-full" ref="agentJetdsContainer">
        <div class="w-full">
            <div class="grid grid-cols-12 gap-4 mb-4" v-for="(item,index) in jetdsDataList" :key="index">
                <div class="col-span-11">
                     <a-cascader v-model:value="item.agentJetdsCode" 
                        :options="jetdsSelectList"
                        @change="handleChange(item)"
                        style="width: 100%;"
                        :fieldNames="{ label: 'codeLabel', value: 'code', children: 'children' }"
                        :getPopupContainer="() => popupContainer"
                        :popupClassName="'cascader-popup-in-modal'"
                        placeholder="请选择" />
                    <input type="text" v-if="addHideAction" @input="validateInput3(item)" class="daisy-input daisy-input-bordered ml-2" :style="{width: '30%'}" v-model="item.agentJetdsCodeEx" />
                    <select v-if="addHideAction" v-model="item.relatedActions" multiple class="daisy-select daisy-select-bordered" :style="{width: '30%'}" placeholder="请选择">
                        <option v-for="(item) in axnList" :key="item.key" :value="item.parameters.axnKeyword">
                            {{ item.title }}
                        </option>
                    </select>
                </div>
                <div class="col-span-1">
                    <div class="daisy-tooltip" data-tip="确认删除?">
                        <button class="daisy-btn daisy-btn-error daisy-btn-circle daisy-btn-sm" @click="deleteJetdList(index)">
                            <svg xmlns="http://www.w3.org/2000/svg" class="h-5 w-5" fill="none" viewBox="0 0 24 24" stroke="currentColor">
                                <path stroke-linecap="round" stroke-linejoin="round" stroke-width="2" d="M6 18L18 6M6 6l12 12" />
                            </svg>
                        </button>
                    </div>
                </div>
            </div>
        </div>
        <div class="mt-2">
            <button class="daisy-btn daisy-btn-primary daisy-btn-circle daisy-btn-sm" @click="addJetdList">
                <svg xmlns="http://www.w3.org/2000/svg" class="h-5 w-5" fill="none" viewBox="0 0 24 24" stroke="currentColor">
                    <path stroke-linecap="round" stroke-linejoin="round" stroke-width="2" d="M12 4v16m8-8H4" />
                </svg>
            </button>
        </div>
    </div>
</template>

<script setup>
import { ref, onMounted, toRefs, defineProps, defineEmits } from 'vue';
// import deepCopy from '/public/js/deepCopy.js';//深拷贝
import { getAllInstallPosition,getAllEquipType,getAllEquipUsage } from '../../utils/cesium.js';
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

let jetdsDataList = ref()
let axnList = ref(props.axnList.children)
let jetdsSelectList = ref([]);//装备分类选择的list
let addHideAction = toRefs(props).showAction
const agentJetdsContainer = ref(null);
// 获取容器参考
const popupContainer = ref(document.body);

onMounted(() => {
    jetdsDataList.value = props.jetdsList
    getAllInstall()
    // 设置弹出容器为当前组件容器或document.body
    popupContainer.value = agentJetdsContainer.value || document.body;
})

// 选择后回传给父组件
const handleChange = () => {
    emit('changeJetdsCodes', jetdsDataList.value)
}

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
    jetdsDataList.value.splice(index, 1)
}

//添加装备分类
const addJetdList =() => {
    if(!jetdsDataList.value) {
        jetdsDataList.value = []
    }
    jetdsDataList.value.push({
        "agentJetdsCode": "",
        "agentJetdsCodeEx": "",
        "relatedActions": []
    })
}
const emit = defineEmits(['changeJetdsCodes'])

</script>

<style>
.ant-select-selection-item{
    color: #333 !important;
}
</style>