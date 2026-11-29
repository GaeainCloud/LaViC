<template>
  <div class="">
    <a-tabs>
        <a-tab-pane key="1" tab="通用参数">
            <a-form  :model="subagentsConfig" :rules="subagentsConfigRules" :label-col="{ style: { width: '130px', }}">
                <a-form-item label="asmKey">
                    <a-input disabled v-model:value="subagentsConfig.asmKey" />
                </a-form-item>
                <a-form-item name="asmName" label="组装关系名称">
                    <a-input placeholder="Please Enter Input" @blur="changeName(subagentsConfig.asmName)" v-model:value="subagentsConfig.asmName" />
                </a-form-item>
                <a-form-item label="组装关系名称翻译">
                    <a-input placeholder="Please Enter Input" v-model:value="subagentsConfig.asmNameI18n" />
                </a-form-item>
                <a-form-item label="组装关系父级">
                    <a-input disabled v-model:value="subagentsConfig.agentParent" />
                </a-form-item>
                <a-form-item label="组装关系子级" name="agentChild">
                    <a-select placeholder="Please Select" v-model:value="subagentsConfig.agentChild" @change="selectAgentChildModelUrl" >
                        <a-select-option v-for="item in subAgentSelectChildAgent" :value="item.agentKey">{{ item.agentName }}</a-select-option>
                    </a-select>
                </a-form-item>
                <a-form-item label="是否可以分离">
                    <a-switch v-model:checked="subagentsConfig.detachable" checked-children="是" un-checked-children="否" />
                </a-form-item>
                <a-form-item label="是否可以结合">
                    <a-switch v-model:checked="subagentsConfig.attachable" checked-children="是" un-checked-children="否" />
                </a-form-item>
                <a-form-item label="是否是组装关系">
                    <a-switch v-model:checked="subagentsConfig.byAssembled" checked-children="是" un-checked-children="否" />
                </a-form-item>
                <a-form-item label="子项实例数量" name="childVolume">
                    <a-input-search 
                        :disabled="isDisabledVolume" 
                        v-model:value="subagentsConfig.childVolume">
                        <template #enterButton>
                            <a-button :disabled="isDisabledVolume" type="primary" @click="addChildModel">确定</a-button>
                        </template>
                    </a-input-search>
                    
                </a-form-item>
            </a-form>
        </a-tab-pane>
        <!-- <a-tab-pane key="2" tab="子项设置">
            <a-collapse accordion>
                <a-collapse-panel :key="item.offsetKey" v-for="(item,index) in subagentsConfig.childVolumeOffsets" :header="item.offsetName  +'（' + item.offsetNameI18n +'）'">
                    <a-form-item label="offsetKey">
                        <a-input disabled v-model:value="item.offsetKey" />
                    </a-form-item>
                    <a-form-item label="子级实体的关键字">
                        <a-input placeholder="以字母开头" v-model:value="item.subagentKeyword" />
                    </a-form-item>
                    <a-form-item label="偏移量名称">
                        <a-input placeholder="Please Enter Input" v-model:value="item.offsetName" />
                    </a-form-item>
                    <a-form-item label="偏移量名称英文">
                        <a-input placeholder="Please Enter Input" v-model:value="item.offsetNameI18n" />
                    </a-form-item>
                    <a-form-item label="x偏移量">
                        <a-input-number placeholder="Please Enter Input" style="width:100%;" v-model:value="item.offsetx0" />
                    </a-form-item>
                    <a-form-item label="y偏移量">
                        <a-input-number placeholder="Please Enter Input" style="width:100%;" v-model:value="item.offsety0" />
                    </a-form-item>
                    <a-form-item label="z偏移量">
                        <a-input-number placeholder="Please Enter Input" style="width:100%;" v-model:value="item.offsetz0" />
                    </a-form-item>
                    <a-form-item label="滚转轴偏转量">
                        <a-input-number placeholder="Please Enter Input" style="width:100%;" v-model:value="item.offsetroll0" />
                    </a-form-item>
                    <a-form-item label="俯仰轴偏转量">
                        <a-input-number placeholder="Please Enter Input" style="width:100%;" v-model:value="item.offsetpitch0" />
                    </a-form-item>
                    <a-form-item label="方位轴偏转量">
                        <a-input-number placeholder="Please Enter Input" style="width:100%;" v-model:value="item.offsetyaw0" />
                    </a-form-item>
                    <a-form-item label="一对多的外键">
                        <a-input placeholder="Please Enter Input" v-model:value="item.movaxes" />
                    </a-form-item>
                </a-collapse-panel>
            </a-collapse>
        </a-tab-pane> -->
    </a-tabs>
    <!-- <div style="text-align: center;">
        <a-button style="margin-right: 20px;" @click="closeDrawer" >取消</a-button>
        <a-button type="primary" @click="saveComData" html-type="submit">保存</a-button>
    </div> -->
  </div>
</template>

<script setup>
import {ref,toRefs,onMounted,reactive,defineEmits,defineProps,watch,provide,defineExpose,nextTick} from "vue"
import { useI18n } from "vue-i18n";
import deepCopy from '/public/js/deepCopy.js';//深拷贝
import { PlusOutlined,DownOutlined,ExclamationCircleOutlined } from '@ant-design/icons-vue';
import { message,Modal } from 'ant-design-vue';
import { getAllAgents } from "../../../utils/api.js";

//参数区域
const { t } = useI18n();

//子组件调用父组件的方法
const emits = defineEmits(['formNameChangeTreeName', 'changeChildAgentVol', 'getChildAgentModelUrl'])
const subAgentSelectChildAgent = ref([])
let isBlur = ref(true)

let subagentsConfigRules = {
  asmName: [{
    required: true,
    message: t('message.pleaseEnter') + '组装关系名称',
    trigger: 'blur',
  }],
  agentChild: [{
    required: true,
    message: t('message.pleaseEnter') + '组装关系子级',
    trigger: 'blur',
  }],
  childVolume: [{
    required: true,
    message: t('message.pleaseEnter') + '子项实例数量',
    trigger: 'blur',
  }]
}

//想要暴露的方法
defineExpose({
});
const props = defineProps({
    subagentsData: {
        type: Object,
        default: () => {}
    },
});
let subagentsConfig = toRefs(props).subagentsData
let isDisabledVolume = ref(false)
watch(() => subagentsConfig.value.childVolume, (newValue, oldValue) => {
    //这个判断不要影响要blur事件
    if (newValue != '' && newValue != 0 && newValue != null && !isBlur.value) {
        isDisabledVolume.value = true;
    }else{
        isDisabledVolume.value = false;
    }
});
//生命周期
onMounted(() => {
    if (subagentsConfig.value.childVolume != '' && subagentsConfig.value.childVolume != 0 && subagentsConfig.value.childVolume != null) {
        isDisabledVolume.value = true;
    }
    getAgents()
})

//函数区域
//同步修改树节点的name
const changeName = (name) => {
    emits('formNameChangeTreeName', name);
}

//当改变子项实例数量时改变场景中的数量
const addChildModel =() => {
    if(Number(subagentsConfig.value.childVolume) <= 0) {
        message.error('请填写正确的数量！');
        return
    }
    isBlur.value = false
    if (subagentsConfig.value.childVolume != '' && subagentsConfig.value.childVolume != 0 && subagentsConfig.value.childVolume != null) {
        isDisabledVolume.value = true;
    }
    emits('changeChildAgentVol', subagentsConfig.value.childVolume);
    isBlur.value = true
}

const getSelectedDimModelUrl = (agent) => {
    const dimModelUrls = agent?.model?.dimModelUrls;
    if (!Array.isArray(dimModelUrls) || dimModelUrls.length === 0) return '';
    const selectedModel = dimModelUrls.find(item => item?.selected && item?.url);
    return selectedModel?.url || dimModelUrls[0]?.url || '';
}

const getChildModelUrl = (agent) => {
    const selectedUrl = getSelectedDimModelUrl(agent);
    if (selectedUrl) return selectedUrl;
    return agent?.modelUrlSlim || '';
}

//当改变组装关系子级实体时，要修改添加到场景中的子级实体模型
const selectAgentChildModelUrl =() => {
    for (const iterator of subAgentSelectChildAgent.value) {
        if(subagentsConfig.value.agentChild === iterator.agentKey) {
            emits('getChildAgentModelUrl', getChildModelUrl(iterator));
            break;
        }
    }
}

//获取所有Agents
const getAgents = () => {
    getAllAgents({
        pageNum: 1,
        pageSize: 10000
    }).then(res => {
        if(res.code === 200) {
            subAgentSelectChildAgent.value = res.data.content
            for (const iterator of subAgentSelectChildAgent.value) {
                if(iterator.agentKey === subagentsConfig.value.agentChild) {
                    emits('getChildAgentModelUrl', getChildModelUrl(iterator));
                    break;
                }
            }
        }else if(res.code === 502) {
            subAgentSelectChildAgent.value = []
        }
    })
}

//点击确定后向父组件中传递参数，并且父组件中同步调用父组件的保存函数
const saveComData =() => {

}
</script>

<style lang="scss" scoped></style>
