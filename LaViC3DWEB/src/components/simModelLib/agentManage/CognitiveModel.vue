<template>
    <div>
        <a-drawer width="40%" :mask="false" title="认知模型" :visible="isOODAofAxns == 16" @close="closeDrawer">
            <template v-if="statusType == 'update'" #extra>
                <a-button style="margin-right: 8px" @click="closeDrawer">取消</a-button>
                <a-button type="primary" @click="onSubmit">保存</a-button>
            </template>
            <a-tabs v-model:activeKey="activeKey">
                <a-tab-pane key="1" tab="插件列表">
                    <a-button type="primary" @click="addcogntive(cognitiveConfig)" style="margin-bottom: 20px;margin-left: 10px;">{{ $t('message.add') }}认知域插件</a-button>
                    <a-form :model="cognitiveConfig" style="margin-top: 20px;" :label-col="{style: {width: '160px',}}"  name="basic" autocomplete="off">
                        <div v-for="(item,index) in cognitiveConfig" :key="index" style="border-bottom: 1px solid rgb(241, 241, 241);margin-left: 10px;border-left:1px solid rgb(241, 241, 241)">
                            
                                <div style="text-align:right;padding-top:10px;">
                                    <a-popconfirm title="确定要删除吗?" ok-text="确认" cancel-text="取消" @confirm="deletecogntive(cognitiveConfig, index)">
                                        <CloseCircleOutlined style="cursor: pointer;font-size:20px;" />
                                    </a-popconfirm>
                                </div>
                            <a-form-item label="认知关键字">
                                <!--  @input="validatecgntvKeyword(item)" -->
                                <a-input v-model:value="item.cgntvKeyword" placeholder='认知关键字'></a-input>
                            </a-form-item>
                            
                            <a-form-item label="插件">
                                <!-- <a-input placeholder='插件key'></a-input> -->
                                <a-select
                                    v-model:value="item.pluginKey"
                                    show-search
                                    allowClear
                                    placeholder="请选择插件"
                                    @change="pluginChange(item)"
                                    :options="pluginKeyOptions"
                                    @focus="pluginKeyFocus"
                                />
                            </a-form-item>
                            <a-form-item label="插件名称">
                                <a-input v-model:value="item.pluginName" disabled placeholder='插件名称' ></a-input>
                            </a-form-item>
                            <a-form-item label="运行时间间隔">
                                <a-input v-model:value="item.runningInterval" placeholder='运行时间间隔'></a-input>
                            </a-form-item>
                        </div>
                    </a-form>
                </a-tab-pane>
            </a-tabs>
        </a-drawer>
 
    </div>
</template>

<script setup>
import { ref,onMounted,defineProps,toRefs,watch,defineEmits} from "vue" 
import { useRouter, useRoute } from 'vue-router';
import { useI18n } from "vue-i18n";
import {CloseCircleOutlined} from '@ant-design/icons-vue'
import {getPluginByType,getAllCognitive,saveCognitive,updateCognitive} from '../../../utils/api'
import {message} from 'ant-design-vue'
const { t } = useI18n();
const route = useRoute()
const router = useRouter()
const activeKey = ref('1');
const pluginKeyOptions = ref([])

let statusType = route.query.status
const emit = defineEmits(['closeDrawerForm','saveMenu'])

const props = defineProps({
    isOODAofAxns: {type: Number},
    cognitiveConfig: {
        type: Array,
        default: ()=>[]
    }
});
const isOODAofAxns = toRefs(props).isOODAofAxns
let cognitiveConfig = toRefs(props.cognitiveConfig).plugins
onMounted(()=>{
    // load()
    if(cognitiveConfig.value.length == 0) {
        cognitiveConfig.value.push({
            cgntvKeyword: '',
            pluginKey: "",
            pluginName: "",
            runningInterval: 0
        })
    }
    pluginKeyFocus()
})

const pluginChange = (item) =>{
    let plugin = pluginKeyOptions.value.find(e=>e.value == item.pluginKey)
    item.pluginName = plugin.name
}

//关键字限制
const validatecgntvKeyword = (item) => {
  let inputValue = item.cgntvKeyword;
  // 去除非法字符，只保留字母、数字和下划线
  inputValue = inputValue.replace(/[^a-zA-Z0-9_]/g, '');
  // 检查是否以字母开头
  if (/^[a-zA-Z]/.test(inputValue)) {
    item.cgntvKeyword = inputValue;
  } else {
    // 不是以字母开头，清空输入
    item.cgntvKeyword = '';
  }
}
//添加协议帧映射列表
const addcogntive = (data) =>{
    if (!data) {
        data = []
    }
    data.push({
        pluginKey: "",
        pluginName: "",
        cgntvKeyword: "",
        runningInterval: 0
    })
}
const deletecogntive = (dataList, index) =>{
    dataList.splice(index, 1)
}
const pluginKeyFocus = () =>{
    getPluginByType({pluginType: 'cognitivecluster'}).then(res=>{
        if(res.code == 200) {
            pluginKeyOptions.value  = res.data.content
                .filter(e => !e.pluginName.startsWith('lib') && !e.pluginName.endsWith('foo')) // 过滤掉以 lib 开头或以 foo 结尾的项
                .map(e => {
                    // 安全地访问 item.pluginObjectSetting.pluginNote
                    const pluginNote = e.pluginObjectSetting?.pluginNote;
                    const pluginNoteI18n = e.pluginObjectSetting?.pluginNoteI18n;
                    let keys = e.pluginObjectSetting?.pluginSignature;
                    if(!keys) {
                        keys = e.pluginName
                    }
                    let label = '';
                    if (pluginNote) {
                        label += ` (${pluginNote})`; // 如果 pluginNote 存在，则也添加到 label
                    }
                    if (pluginNoteI18n) {
                        label += `(${pluginNoteI18n})`; // 如果 pluginNoteI18n 存在，则添加到 label
                    }
                    label += e.pluginName;
                    // 假设如果 item.pluginObjectSetting 不存在则使用空对象 {}
                    return {
                        value: keys,
                        label: label,
                        name: e.pluginName
                    }
                });
        }
    })
}

const load = async () =>{
 let res = await getAllCognitive({agentKey: route.query.agentKey})
 if(res.code == 200) {
    if(res.data) {
        cognitiveConfig.value = res.data.plugins
    }else{
        cognitiveConfig.value.push({
            cgntvKeyword: '',
            pluginKey: "",
            pluginName: "",
            runningInterval: 0
        })
    }
 }
}

const onSubmit = async () =>{
  let res = await updateCognitive({
    agentKey: route.query.agentKey,
    plugins: cognitiveConfig.value
  })

  if(res.code == 200) {
    message.success('操作成功！')
    // load()
    // emit('saveMenu','14')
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
}

const closeDrawer = () =>{
    isOODAofAxns.value = 0
    emit('closeDrawerForm',0)
}

watch(()=>props.isOODAofAxns,(newValue)=>{
    isOODAofAxns.value = newValue
    // load()
})


</script>

<style scoped>

</style>