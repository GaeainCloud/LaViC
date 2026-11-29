<template>
    <div>
        <a-tabs v-model:activeKey="activeKey">
            <a-tab-pane key="1" :tab="$t('message.communicationProtocol')">
                <a-form :model="commStackConfig" style="margin-top: 20px;" :label-col="{style: {width: '160px',}}"  name="basic" autocomplete="off">
                        <a-form-item :label="$t('message.commStacks')+ 'key'">
                            <a-input :placeholder="$t('message.pleaseEnter') +$t('message.commStacks')+ 'key'" disabled v-model:value="commStackConfig.commStackKey" />
                        </a-form-item>
                        <a-form-item :label="$t('message.usage')">
                            <a-input :placeholder="$t('message.pleaseEnter') + $t('message.usage')" v-model:value="commStackConfig.usage" />
                        </a-form-item>
                        <a-form-item :label="$t('message.physics')">
                            <a-select
                                ref="select"
                                v-model:value="commStackConfig.phyconf"
                                style="width: 120px"
                                @change="physicsChange"
                                >
                                <!-- <a-select-option :value="0">无设置</a-select-option> -->
                                <a-select-option :value="1">电磁波</a-select-option>
                                <a-select-option :value="0">机械波</a-select-option>
                            </a-select>
                        </a-form-item>
                        <a-button type="primary" @click="addRefFrame(commStackConfig.refFrameMappings)" style="margin-bottom: 20px;margin-left: 10px;">{{ $t('message.add') }}{{ $t('message.refFrameMapping') }}</a-button>
                        <div v-for="(refFrameItem,refFrameIndex) in commStackConfig.refFrameMappings" :key="refFrameIndex" style="border-bottom: 1px solid rgb(241, 241, 241);margin-left: 10px;border-left:1px solid rgb(241, 241, 241)">
                            <div style="text-align:right;padding-top:10px;">
                                <a-popconfirm title="确定要删除吗?" ok-text="确认" cancel-text="取消" @confirm="deleteProtocol(commStackConfig.refFrameMappings, refFrameIndex)">
                                        <CloseCircleOutlined style="cursor: pointer;font-size:20px;" />
                                </a-popconfirm>
                            </div>
                            <a-form-item :label="$t('message.refFrameEngine')">
                                <a-select
                                    v-model:value="refFrameItem.refFrameEngine"
                                    show-search
                                    :placeholder="$t('message.pleaseEnter') + $t('message.refFrameEngine')"
                                    :options="EngineOptions"
                                    @change="EngineChange(refFrameItem.refFrameEngine,1,refFrameItem)"
                                />
                            </a-form-item>
                            <a-form-item :label="$t('message.refFrameMsgkey')">
                                <a-select
                                 v-model:value="refFrameItem.refFrameMsgkey"
                                    show-search
                                    :placeholder="$t('message.pleaseEnter') + $t('message.refFrameMsgkey')"
                                    :options="MsgkeyOptions"
                                    @change="MsgkeyChange(refFrameItem.refFrameEngine,refFrameItem.refFrameMsgkey)"
                                />
                            </a-form-item>
                            <a-button type="primary" @click="addmappings(refFrameItem.mappings)" style="margin-bottom: 20px;margin-left: 40px;">{{ $t('message.add') }}{{ $t('message.MappingRelations') }}</a-button>
                            <div v-for="(mappginItem,mappginIndex) in refFrameItem.mappings" :key="mappginIndex" style="border-bottom: 1px solid rgb(241, 241, 241);margin-left: 40px;border-left:1px solid rgb(241, 241, 241)">
                                    <div style="text-align:right;padding-top:10px;">
                                        <a-popconfirm title="确定要删除吗?" ok-text="确认" cancel-text="取消" @confirm="deleteProtocol(refFrameItem.mappings, mappginIndex)">
                                            <CloseCircleOutlined style="cursor: pointer;font-size:20px;" />
                                        </a-popconfirm>
                                    </div>
                                <a-form-item :label="$t('message.varArrayIndex')">
                                    <a-input-number id="inputNumber" :precision="0" v-model:value="mappginItem.varArrayIndex" :min="0" />
                                </a-form-item>
                                <a-form-item :label="$t('message.frameParamName')">
                                    <a-select
                                        v-model:value="mappginItem.frameParamName"
                                        show-search
                                        :placeholder="$t('message.pleaseEnter') + $t('message.frameParamName')"
                                        :options="frameParamNameOptions"
                                    />
                                </a-form-item>
                                <a-form-item :label="$t('message.varKeyword')">
                                    <!-- <a-input :placeholder="$t('message.pleaseEnter') + $t('message.varKeyword')" v-model:value="mappginItem.varKeyword" /> -->
                                    <a-select
                                        v-model:value="mappginItem.varKeyword"
                                        show-search
                                        :placeholder="$t('message.pleaseEnter') + $t('message.varKeyword')"
                                        @focus="varKeywordEngineFocus"
                                        :options="varKeywordOptions"
                                    />
                                </a-form-item>
                            </div>
                        </div>
                    </a-form>
            </a-tab-pane>
            <a-tab-pane key="2" :tab="$t('message.physics')">
                <div>
                    <physicsConfig :phyconf="commStackConfig.phyconf" :domainConfig="commStackConfig.physics"></physicsConfig>
                </div>
            </a-tab-pane>
            <a-tab-pane key="3" :tab="$t('message.action')">
                <a-button type="primary" @click="addbindActions(commStackConfig.bindActions)" style="margin-bottom: 20px;margin-left: 10px;">{{ $t('message.add') }}{{ $t('message.BindAction') }}</a-button>
                <div v-for="(item,index) in commStackConfig.bindActions" :key="index" style="border-bottom: 1px solid rgb(241, 241, 241);margin-left: 10px;border-left: 1px solid rgb(241, 241, 241);">
                        <div style="text-align:right;padding-top:10px;">
                            <a-popconfirm title="确定要删除吗?" ok-text="确认" cancel-text="取消" @confirm="deleteProtocol(commStackConfig.bindActions, index)">
                                    <CloseCircleOutlined style="cursor: pointer;font-size:20px;" />
                            </a-popconfirm>
                        </div>
                    <a-form style="margin-top: 20px;" :label-col="{style: {width: '160px',}}"  name="basic" autocomplete="off">
                        
                        <a-form-item :label="$t('message.actionTriggerFrameEngine')">
                            <a-select
                                v-model:value="item.actionTriggerFrameEngine"
                                    show-search
                                    :placeholder="$t('message.pleaseEnter') + $t('message.actionTriggerFrameEngine')"
                                    :options="EngineOptions"
                                    @change="EngineChange(item.actionTriggerFrameEngine,2,item)"
                                />
                        </a-form-item>
                        <a-form-item :label="$t('message.actionTriggerMsgkey')">
                            <a-select
                                v-model:value="item.actionTriggerMsgkey"
                                    show-search
                                    :placeholder="$t('message.pleaseEnter') + $t('message.actionTriggerMsgkey')"
                                    :options="MsgkeyOptions"
                                    @focus="MsgkeyFocus(item.actionTriggerFrameEngine)"
                                    @change="MsgkeyChange(item.actionTriggerFrameEngine,item.actionTriggerMsgkey)"
                                />
                        </a-form-item>
                        <a-form-item :label="$t('message.actionTriggerCondition')">
                            <a-input :placeholder="$t('message.pleaseEnter') + $t('message.actionTriggerCondition')" v-model:value="item.actionTriggerCondition" />
                        </a-form-item>
                        <a-form-item :label="$t('message.actionKeyword')">
                            <a-input :placeholder="$t('message.pleaseEnter') + $t('message.actionKeyword')" v-model:value="item.actionKeyword" />
                        </a-form-item>
                    </a-form>
                </div>
            </a-tab-pane>
            <a-tab-pane key="4" :tab="$t('message.plugin')">
                <a-button type="primary" @click="addcomStackLayers(commStackConfig.comStackLayers)" style="margin-bottom: 20px;margin-left: 10px;">{{ $t('message.add') }}{{ $t('message.plugin') }}{{ $t('message.List') }}</a-button>
                <div v-for="(item,index) in commStackConfig.comStackLayers" :key="index" style="border-bottom: 1px solid rgb(241, 241, 241);margin-left: 10px;border-left: 1px solid rgb(241, 241, 241);">
                        <div style="text-align:right;padding-top:10px;">
                            <a-popconfirm title="确定要删除吗?" ok-text="确认" cancel-text="取消" @confirm="deleteProtocol(commStackConfig.comStackLayers, index)">
                                <CloseCircleOutlined style="cursor: pointer;font-size:20px;" />
                            </a-popconfirm>
                        </div>
                    <a-form :model="item" style="margin-top: 20px;" :label-col="{style: {width: '160px',}}"  name="basic" autocomplete="off">
                        <a-form-item :label="$t('message.layerSignature')">
                            <a-input disabled :placeholder="$t('message.pleaseEnter') + $t('message.layerSignature')" v-model:value="item.layerSignature" />
                        </a-form-item>
                        <a-form-item :label="$t('message.pluginName')">
                            <a-select
                                v-model:value="item.pluginName"
                                show-search
                                :placeholder="$t('message.pleaseEnter') + $t('message.pluginName')"
                                :options="pluginNameOptions"
                                @focus="pluginNameFocus"
                                @change="pluginNameChange(item.pluginName,item)"
                            />
                        </a-form-item>
                            <a-form-item :label="$t('message.pluginObjectSetting')">
                                <Codemirror ref="cm1" @codeValue="codeValueAxns(item,$event)" :codeM="item.pluginSettings" :SettingsContent="false"></Codemirror>
                            </a-form-item>
                        <!-- </a-form> -->
                    </a-form>
                </div>
            </a-tab-pane>
            <!-- <a-tab-pane key="5" :tab="$t('message.layerMetrics')">
                <a-form :label="$t('message.layerMetrics')" :label-col="{style: {width: '160px',}}">
                    <a-form-item :label="$t('message.layerMetrics')">
                        <a-input :placeholder="$t('message.pleaseEnter') + $t('message.layerMetrics')" v-model:value="commStackConfig.layerMetrics" />  
                    </a-form-item> 
                </a-form>
            </a-tab-pane> -->
        </a-tabs>
    </div>
</template>

<script setup>
import { ref,onMounted,defineProps,toRefs } from "vue" 
import { useRoute,useRouter } from "vue-router";
import {CloseCircleOutlined} from '@ant-design/icons-vue'
import {getAllEngine,getEngineByKey,getEngineParamByKey,getEngineTemplateByKey,getAllVariable,getPluginByType} from '../../../utils/api.js'
import { useI18n } from "vue-i18n";
import {message} from 'ant-design-vue'
import Codemirror from './codeMIrror.vue'
import physicsConfig from './physicsConfig.vue' //物理配置

const { t } = useI18n();
const activeKey = ref('1');
const EngineOptions = ref([]) //协议帧引擎列表
const MsgkeyOptions = ref([]) //消息键
const varKeywordOptions = ref([]) //参考关键字
const frameParamNameOptions = ref([]) //引擎参数名
const pluginNameOptions = ref([]) //协议插件sdk

const router = useRouter()
const route = useRoute()

const props = defineProps({
    protocolConfig: {
        type: Object,
        default: () => {}
    },
    commStackConfig: {
        type: Object,
        default: () => {}
    }
});
let commStackConfig = toRefs(props).commStackConfig
let protocolConfig = toRefs(props).protocolConfig

onMounted( async ()=>{
    pluginNameFocus()
    await EngineFocus()
    await initializeEngineChange()
})
const initializeEngineChange = async () =>{
    if(commStackConfig.value.refFrameMappings.length > 0) {
        commStackConfig.value.refFrameMappings.forEach(refFrameItem => {
            if (refFrameItem.refFrameEngine) {
                EngineChange(refFrameItem.refFrameEngine, 0, refFrameItem)
            }
            if(refFrameItem.refFrameEngine && refFrameItem.refFrameMsgkey) {
                MsgkeyChange(refFrameItem.refFrameEngine,refFrameItem.refFrameMsgkey)
            }
        });
    }
}

const deleteProtocol = (dataList, index) =>{
    dataList.splice(index, 1)
}

const codeValueAxns = (item,e) => {
    item.pluginSettings = e
}

//添加协议帧映射列表
const addRefFrame = (data) =>{
    if (!data) {
        data = []
    }
    data.push({
        refFrameEngine: "",
        mappings: [
            {
                varKeyword: "",
                frameParamName: ""
            }
        ]
    })
}

//添加协议帧与状态池参数的映射关系
const addmappings = (data) =>{
    if (!data) {
        data = []
    }
    data.push({
        varKeyword: "",
        frameParamName: ""
    })
}
//添加绑定动作列表
const addbindActions = (data) =>{
    if (!data) {
        data = []
    }
    data.push({
        actionTriggerMsgkey: "",
        actionTriggerCondition: "",
        actionKeyword: ""
    })
}
//添加插件列表
const addcomStackLayers = (data) =>{
    if (!data) {
        data = []
    }
    data.push({
        // layerSignature:"",
        pluginName: "",
        pluginObjectSetting: {}
    })
}
//协议帧引擎选择
const EngineFocus = async () =>{
    getAllEngine(1,10).then(res=>{
        if(res.code == 200) {
            EngineOptions.value = res.data.content.map(item =>({
                value: item.keyedName,
                label: item.keyedName + item.note
            }))
            EngineOptions.value.push({
                value: "IFF_REQUEST",
                label: 'IFF_REQUEST'
            },{
                value: "RESPONSE",
                label: 'RESPONSE'
            })
        }
    })
}
//通过协议帧选择消息键
const EngineChange = (data,value,itemData) =>{
    // 如果是IFF_REQUEST || RESPONSE 不请求
    if(data == 'IFF_REQUEST' || data == 'RESPONSE') {
        return
    }
    getEngineTemplateByKey(data).then(res=>{
        if(res.code == 200) {
            MsgkeyOptions.value = res.data.map(item=>({
                value: item.msgkey,
                label: item.msgkey + "(" + item.msgkeyNote + ")"
            }))
        }
    })
    if(value == 1) {
        itemData.refFrameMsgkey = ''
        if(itemData.mappings.length > 0) {
            itemData.mappings.map(item=>{
                item.varArrayIndex = ''
                item.frameParamName = ''
                item.varKeyword = ''
            })
        }
    }else{
        itemData.actionTriggerMsgkey = ''
    }
}

const MsgkeyFocus = (data) =>{
    if(!data) {
        message.info(t('message.pleaseEnter') + t('message.actionTriggerFrameEngine'))
        return
    }
}

//消息键change
const MsgkeyChange = (data,event) =>{
    if(!data) {
        message.info(t('message.pleaseEnter') + t('message.actionTriggerFrameEngine'))
        return
    }
    getEngineParamByKey(data,event).then(res=>{
       if(res.code == 200) {
        frameParamNameOptions.value = res.data.map(item =>({
            value: item.name,
            label: item.param ? `${item.name} (${item.param.note})` : item.name
        }))
       }
    })
}
//参数关键字加载
const varKeywordEngineFocus = () =>{
    // varKeywordOptions
    getAllVariable(route.query.agentKey).then(res=>{
        if(res.code == 200) {
            varKeywordOptions.value = res.data.map(item =>({
                value: item.varSig,
                label: item.varName 
            }))
        }
    })
}
//协议插件sdk  Focus  pluginNameOptions
const pluginNameFocus = () =>{
    getPluginByType({pluginType: "commcluster"}).then(res=>{
        if(res.code == 200) {
            pluginNameOptions.value = res.data.content
                .filter(e => !e.pluginName.startsWith('lib') && !e.pluginName.endsWith('foo')) // 过滤掉以 lib 开头或以 foo 结尾的项
                .map(e => {
                // 安全地访问 item.pluginObjectSetting.pluginNote
                const pluginNote = e.pluginObjectSetting?.pluginNote;
                const pluginNoteI18n = e.pluginObjectSetting?.pluginNoteI18n;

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
                    value: e.pluginName,
                    label: label,
                    data: e.pluginObjectSetting || {}
                }
            });

        }
    })
}

//change sdk
const pluginNameChange = (value,item) =>{
    const selectedItem = pluginNameOptions.value.find(item => item.value === value);
    item.pluginObjectSetting  = selectedItem.data;
    item.pluginSettings = JSON.stringify(selectedItem.data, null, 2)
}

//跳频
const frqdistOptions = ref([])
const frqdistFocus = () =>{
  getPluginByType({pluginType: 'freqhopping'}).then(res=>{
    if(res.code == 200) {
      frqdistOptions.value = res.data.content
        .filter(e => !e.pluginName.startsWith('lib') && !e.pluginName.endsWith('foo')) // 过滤掉以 lib 开头或以 foo 结尾的项
        .map(e => {
          // 安全地访问 item.pluginObjectSetting.pluginNote
          const pluginNote = e.pluginObjectSetting?.pluginNote;
          const pluginNoteI18n = e.pluginObjectSetting?.pluginNoteI18n;

          let label = '[' + e.pluginObjectSetting.pluginIndex + ']';
          if (pluginNote) {
            label += ` (${pluginNote})`; // 如果 pluginNote 存在，则也添加到 label
          }
          if (pluginNoteI18n) {
            label += `(${pluginNoteI18n})`; // 如果 pluginNoteI18n 存在，则添加到 label
          }
          label += e.pluginName;
          // 假设如果 item.pluginObjectSetting 不存在则使用空对象 {}
          return {
            value: e.pluginObjectSetting.pluginIndex,
            label: label,
          }
        });
    }
  })
}

//物理配置修改
const physicsChange = (data) =>{
    commStackConfig.value.physics.emgwpty = 0
    commStackConfig.value.physics.sndwpty = 0
}

</script>

<style scoped>

</style>