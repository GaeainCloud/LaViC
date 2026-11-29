<template>
    <!-- 动作/指令 -->
    <div>
        <a-drawer width="40%" :mask="false" title="动作指令配置" :visible="isOODAofAxns == 1" @close="closeDrawer">
            <template #extra>
                <a-button style="margin-right: 8px" @click="closeDrawer">取消</a-button>
                <a-button v-if="statusType != 'detail'" type="primary" @click="onSubmit">保存</a-button>
            </template>
            <a-tabs>
              <a-tab-pane key="1" tab="通用参数">
                <a-form ref="formRef" :rules="axnsRules" :model="agentAxnsConfig" :label-col="{ style: { width: '160px', } }" name="basic" autocomplete="off">
                  <a-form-item name='axnActivated' label="动作是否激活">
                    <a-switch v-model:checked="agentAxnsConfig.axnActivated" />
                  </a-form-item>
                  <a-form-item>
                    <template #label>
                      <span style="color: red;">*</span>
                      <span>scriptId</span>
                    </template>
                    <a-input disabled v-model:value="agentAxnsConfig.scriptId" />
                  </a-form-item>
                  <a-form-item name="axnKeyword" label="动作关键字">
                    <a-input @input="validateInput1" v-model:value="agentAxnsConfig.axnKeyword" />
                  </a-form-item>
                  <a-form-item name="axnName" label="动作名称">
                    <a-input v-model:value="agentAxnsConfig.axnName" />
                  </a-form-item>
                  <a-form-item name="axnNameI18n" label="动作名称（翻译）">
                    <a-input v-model:value="agentAxnsConfig.axnNameI18n" />
                  </a-form-item>
                  <a-form-item label="OODA动作类型">
                    <a-select ref="select" v-model:value="agentAxnsConfig.actionTypeOODA" placeholder="请选择OODA动作类型"
                      style="width: 100%;">
                      <a-select-option value="LifeEnd">[A/LifeEnd]生命周期结束</a-select-option>
                      <a-select-option value="Explode">[A/Explode]爆炸</a-select-option>
                      <a-select-option value="Launch">[A/Launch]发射</a-select-option>
                      <a-select-option value="Intercept">[A/Intercept]拦截</a-select-option>
                      <a-select-option value="Suppress">[A/Suppress]压制</a-select-option>
                      <a-select-option value="Interfere">[A/Interfere]干扰</a-select-option>
                    </a-select>
                  </a-form-item>
                  <a-form-item label="界面访问标志位">
                    <a-switch v-model:checked="agentAxnsConfig.access" :checkedValue="1" :unCheckedValue="0" checked-children="是" un-checked-children="否" />
                  </a-form-item>
                  <a-form-item label="动作描述">
                    <a-textarea v-model:value="agentAxnsConfig.axnDesc" placeholder="请输入动作描述" />
                  </a-form-item>
                  <a-form-item label="动作图标">
                    <a-upload list-type="picture-card" v-model:file-list="fileList" accept="image/svg+xml"
                      :before-upload="beforeIconUpload" class="uploadIcon">
                      <div>
                        <plus-outlined />
                        <div class="ant-upload-text">Upload</div>
                      </div>
                    </a-upload>
                  </a-form-item>
                </a-form>
              </a-tab-pane>
              <a-tab-pane key="3" tab="动作参数" force-render>
                <a-button @click="addVardefs(agentAxnsConfig.vardefs)" type="primary">添加参数</a-button>
                <div style="border-bottom: 1px solid #f1f1f1;" :key="item" v-for="(item, index) in agentAxnsConfig.vardefs">
                  
                    <div style="text-align:right;padding-top:10px;">
                      <a-popconfirm title="确定要删除吗?" ok-text="确认" cancel-text="取消"
                        @confirm="deleteVardefs(agentAxnsConfig.vardefs, index)">
                          <CloseCircleOutlined style="cursor: pointer;font-size:20px;" />
                      </a-popconfirm>

                    </div>
                  <vardefsVue :vardefsConfig="item" />
                </div>
              </a-tab-pane>
              <a-tab-pane key="2" tab="动作脚本">
                <a-form :model="agentAxnsConfig" :rules="axnsRules" :label-col="{ style: { width: '160px', } }" name="basic" autocomplete="off">
                  <a-form-item name="scriptLang" label="动作执行脚本语言">
                    <a-select ref="select" v-model:value="agentAxnsConfig.scriptLang" style="width: 300px"
                      @change="handleChange">
                      <a-select-option :value="0">GaeaScript</a-select-option>
                      <!-- <a-select-option :value="1">lua</a-select-option>
                      <a-select-option :value="2">python</a-select-option> -->
                    </a-select>
                  </a-form-item>
                  <a-form-item name="checkRunningPlan" label="动作执行计划">
                    <a-select ref="select" v-model:value="agentAxnsConfig.checkRunningPlan" style="width: 100%"
                      @change="changeAxnRunningPlan">
                      <a-select-option :value="0">PerfOnce人在环手动调用，将会显示在操作界面上</a-select-option>
                      <a-select-option :value="1">PerfAsPreplan是作为目标动作预案呈现的动作，将会出现在装备目标动作预案列表中</a-select-option>
                      <a-select-option :value="-1">PerfByStep每次指定到当前Agent之后调用</a-select-option>
                      <a-select-option :value="100">PerfByTimer按照一定的调用间隔触发定时器调用</a-select-option>
                    </a-select>
                  </a-form-item>
                  <a-form-item v-if="agentAxnsConfig.checkRunningPlan == 100" label="调用间隔">
                    <a-input-number v-model:value="agentAxnsConfig.axnRunningPlan" :min="1" /> ms
                  </a-form-item>
                  <!-- <a-form-item label="是否为异步执行">
                    <a-switch v-model:checked="agentAxnsConfig.axnAsync" />
                  </a-form-item> -->
                  <a-form-item label="动作执行条件">
                    <a-textarea v-model:value="agentAxnsConfig.axnRunningConds" placeholder="请输入动作执行条件" />
                  </a-form-item>
                  <!-- <a-form-item label="动作版本">
                    <a-input v-model:value="agentAxnsConfig.axnVersion" />
                  </a-form-item> -->
                  <a-form-item label="动作执行脚本">
                    <!-- <blocklyCode /> -->
                     <!-- 编辑器组件 -->
                  <GaeaScript2Editor
                    ref="editorComponentRef"
                    v-model="gaeaScript2Code"
                    :readonly="isReadonly"
                    height="500px"
                    @change="handleCodeChange"
                    @ready="handleEditorReady"
                    @error="handleEditorError"
                    class="my-editor"
                  />
    
                    <!-- <Codemirror ref="cm1" @codeValue="codeValueAxns" :formData="agentAxnsConfig" :codeM="agentAxnsConfig.axnScriptList" :SettingsContent="true"></Codemirror> -->
                  </a-form-item>
                  <a-form-item style="text-align: right;">
                    <a-button type="primary" @click="decoratorVis = !decoratorVis">高级设置</a-button>
                  </a-form-item>
                  <div v-if="decoratorVis">
                    <a-form-item label="是否为异步执行">
                      <a-switch v-model:checked="agentAxnsConfig.axnAsync" />
                    </a-form-item>
                    <a-form-item label="动作版本">
                      <a-input v-model:value="agentAxnsConfig.axnVersion" />
                    </a-form-item>
                  </div>
                </a-form>
              </a-tab-pane>
              <a-tab-pane key="4" tab="视图参数">
                <div style="display:flex;">
                  <div style="flex:10;">
                    <a-row :gutter="10" v-for="(item) in agentAxnsConfig.axnViewDetails" :key="item.axnViewKeyword">
                      <a-col :span='22'>
                        <a-form-item :label-col="{ style: { width: '160px', } }" label="动作视图名称">
                          <a-input placeholder="Please Enter input" v-model:value="item.axnViewName" />
                        </a-form-item>
                        <a-form-item :label-col="{ style: { width: '160px', } }" label="动作视图关键字">
                          <a-input placeholder="Please Enter input" v-model:value="item.axnViewKeyword" />
                        </a-form-item>
                      </a-col>
                      <a-col :span="2">
                        <a-popconfirm title="确认删除吗？" ok-text="Yes" cancel-text="No" @confirm="deleteAxnView">
                          <a-button danger shape="circle">

                            <template #icon>
                              <MinusOutlined />
                            </template>
                          </a-button>
                        </a-popconfirm>
                      </a-col>
                    </a-row>
                  </div>
                  <div style="flex:1;margin-bottom:20px;">
                    <a-button type="primary" @click="addAxnView" shape="circle">
                      <template #icon>
                        <PlusOutlined />
                      </template>
                    </a-button>
                  </div>
                </div>
              </a-tab-pane>
              <a-tab-pane key="5" tab="自然语言描述">
                <a-form :model="agentAxnsConfig" :label-col="{ style: { width: '160px', } }" name="basic" autocomplete="off">
                  <a-form-item label="动作自然语言描述">
                    <a-input v-model:value="agentAxnsConfig.scriptTalk" />
                  </a-form-item>
                </a-form>
              </a-tab-pane>
            </a-tabs>
        </a-drawer>
    </div>
</template>

<script setup>
import { ref,toRefs,onMounted,defineEmits,defineProps} from "vue" 
import { useI18n } from "vue-i18n";
import { useRoute, useRouter } from 'vue-router';
import deepCopy from '/public/js/deepCopy.js';//深拷贝
import { message } from 'ant-design-vue';
// import blocklyCode from './blocklyCode.vue'
import axios from 'axios'
import {saveAction,updateAction,getActionById} from '../../../utils/api'
import {PlusOutlined,CloseCircleOutlined,MinusOutlined} from '@ant-design/icons-vue'
import vardefsVue from './vardefs.vue';//参数表单
import GaeaScript2Editor from '@/components/GS2/GaeaScript2Editor.vue'
let collapseActive = ref(1)
const { t } = useI18n();
const formRef = ref()
const route = useRoute()
let statusType = route.query.status
let fileList = ref([])
let decoratorVis = ref(false)

// GaeaScript2Editor 相关变量
const editorComponentRef = ref(null)
const gaeaScript2Code = ref('')
const isReadonly = ref(false)

// GaeaScript2Editor 事件处理函数
const handleCodeChange = (code) => {
  agentAxnsConfig.value.axnScriptList = code
}

const handleEditorReady = (editor) => {
  console.log('Editor ready:', editor)
  // 编辑器就绪后，重新设置代码内容
  initializeEditorCode()
}

const handleEditorError = (error) => {
  console.error('Editor error:', error)
  if (error && error.message) {
    message.error('编辑器错误: ' + error.message)
  } else {
    message.error('编辑器发生未知错误')
  }
}
const emit = defineEmits(['closeDrawerForm','saveMenu'])
const props = defineProps({
    agentAxnsConfig: {
        type: Object,
        default: () => {}
    },
    isOODAofAxns: {type: Number}
});
const isOODAofAxns = toRefs(props).isOODAofAxns
let agentAxnsConfig = toRefs(props).agentAxnsConfig
//动作rules
let axnsRules = {
  axnActivated: [
    {
      required: true,
      message: t('message.pleaseEnter') + t('message.axnActivated'),
      trigger: 'blur',
    },
  ],
  axnKeyword: [{
    required: true,
    message: t('message.pleaseEnter') + '动作关键字',
    trigger: 'blur',
  }],
  axnNameI18n: [{
    required: true,
    message: t('message.pleaseEnter') + '动作名称i18n',
    trigger: 'blur',
  }],
  axnName: [{
    required: true,
    message: t('message.pleaseEnter') + '动作名称',
    trigger: 'blur',
  }],
  scriptLang: [{
    required: true,
    message: t('message.pleaseEnter') + '脚本语言',
    trigger: 'change',
  }],
  checkRunningPlan: [{
    required: true,
    message: t('message.pleaseEnter') + '动作执行计划',
    trigger: 'change',
  }],
}

onMounted(()=>{
  if (agentAxnsConfig.value.axnIcon) {
    fileList.value = [{
      uid: agentAxnsConfig.value.axnIcon,
      name: 'image.png',
      status: 'done',
      url: agentAxnsConfig.value.axnIcon,
    }]
  }
  
  // 初始化编辑器代码
  initializeEditorCode()
})

// 初始化编辑器代码的独立函数
const initializeEditorCode = () => {
  if (agentAxnsConfig.value.axnScriptList) {
    gaeaScript2Code.value = Array.isArray(agentAxnsConfig.value.axnScriptList) 
      ? agentAxnsConfig.value.axnScriptList.join('\n') 
      : agentAxnsConfig.value.axnScriptList
  } else {
    // 提供默认代码
    gaeaScript2Code.value = ``
  }
}

// 已由GaeaScript2Editor的handleCodeChange替代

//点击添加向vardefs数组中添加一条
const addVardefs = (dataList) => {
  if (!dataList) {
    dataList = []
  }
  collapseActive.value = 1
  dataList.push({
    varKeyword: "",
    varName: "",
    varNameI18n: "",
    i18nLabels: [],
    varType: "",
    stdCode: "",
    varSchema: '',
    varDecoratorSettings: '{}',
    varDecorator: '',
    varDefault: [],
    access: ''
  })
}

//点击删除vardefs中的
const deleteVardefs = (dataList, index) => {
  // console.log(dataList,index)
  dataList.splice(index, 1)
}
//改变执行计划时触发
const changeAxnRunningPlan = () => {
  agentAxnsConfig.value.axnRunningPlan = deepCopy(agentAxnsConfig.value.checkRunningPlan)
}

// 新增：脚本语言切换处理（修复 Vue warn: handleChange 未定义）
const handleChange = (value) => {
  agentAxnsConfig.value.scriptLang = value
}

// 点击删除动作中的视图list中的数据
const deleteAxnView = (index) => {
  agentAxnsConfig.value.axnViewDetails.splice(index, 1)
}

//点击添加动作中的动作视图
const addAxnView = () => {
  agentAxnsConfig.value.axnViewDetails.push({
    axnViewName: '',
    axnViewKeyword: ''
  })
}

//动作关键字限制
const validateInput1 = () => {
  let inputValue = agentAxnsConfig.value.axnKeyword;
  // 去除非法字符，只保留字母、数字和下划线
  inputValue = inputValue.replace(/[^a-zA-Z0-9_]/g, '');
  // 检查是否以字母开头
  if (/^[a-zA-Z]/.test(inputValue)) {
    agentAxnsConfig.value.axnKeyword = inputValue;
  } else {
    // 不是以字母开头，清空输入
    agentAxnsConfig.value.axnKeyword = '';
  }
}

// 暂时注释掉未使用的函数
// const changTreeNodeName = (name, type) => {
//     let iName = agentAxnsConfig.value.axnName
//     // 正则表达式，匹配大小写字母和数字，但不以数字开头
//     const regex = /^[0-9]*$/;
//     if (!regex.test(agentAxnsConfig.value.axnName)) {
//       // 如果输入不符合规则，清空输入框或者进行其他操作
//       agentAxnsConfig.value.axnName = '';
//       return
//     }
//     //更新目录名
//     // for (const iterator of agentConfigArray[0].children) {
//     //   if (iterator.key == '9-1') {
//     //     for (let index = 0; index < iterator.children.length; index++) {
//     //       const element = iterator.children[index];
//     //       if (element.key == selectAxnsKey.value) {
//     //         element.title = name
//     //       }
//     //     }
//     //   }
//     // }
// }

//关闭抽屉
const closeDrawer = () =>{
    isOODAofAxns.value = 0
    emit('closeDrawerForm')
}
let requestType = ref('')
if(window.requestType === 'unified') {
    requestType.value = 'lavic-core'
  }else {
    requestType.value = 'lavic_model'
  }
//动作图标上传
const beforeIconUpload = async (file) => {
  message.info('上传中，请等待...')
  let params = new FormData();
  params.append("file", file);
  // 发送请求
  axios.post((window.BaseUrl + '/' + requestType.value + '/uploadModel'), params, {
    headers: {
      // 添加Authorization头部
      'Authorization': 'admin-Token=' + sessionStorage.getItem('token'),
      // 如果有其他headers，也可以在这里添加
    },
  }).then(res => {
    if (res.data.code === 200) {
      message.success('上传成功')
      agentAxnsConfig.value.axnIcon = res.data.data
      return
    }
  })

}

//保存
const onSubmit = () =>{
  let axnData = deepCopy(agentAxnsConfig.value)
  axnData.agentKey = route.query.agentKey
  if (axnData.axnScriptList !== '') {
    axnData.axnScript = axnData.axnScriptList.split("\n")
  }else{
    axnData.axnScript = []
  }
  if (axnData.vardefs) {
    for (const iterator of axnData.vardefs) {
      iterator.varSig = iterator.varKeyword
      // if(iterator.varSchema == ''){
      iterator.varSchema = {}
      // }else{
      //   iterator.varSchema = JSON.parse(iterator.varSchema)
      // }
      // iterator.varDecoratorSettings = {}
      if (iterator.varDecoratorSettings) {
        iterator.varDecoratorSettings = JSON.parse(iterator.varDecoratorSettings)
      } else {
        iterator.varDecoratorSettings = {}
      }
    }
  }
  if(!axnData.axnKeyword) {
    message.error('请输入动作关键字!')
    return
  }
  if(!axnData.axnName) {
    message.error('请输入动作名称!')
    return
  }
  if(!axnData.axnNameI18n) {
    message.error('请输入动作名称I18n!')
    return
  }
  formRef.value.validate().then(() => {
      if (axnData.scriptId === '') {
          delete axnData.scriptId
          saveAction(axnData).then(res => {
          if (res.code === 200) {
              message.success('保存成功')
              actionbyId(res.data.scriptId)
              emit('saveMenu','9',res.data.scriptId)
          }else{
            if(res.data) {
              if (res.data.errors) {
                const resultString = res.data.errors
                  .map(item => JSON.stringify(item)) // 或者使用模板字符串：`${item.name}, ${item.property1}, ${item.property2}`
                  .join('\n'); // 每个对象的字符串用换行符分隔

                message.error(resultString)
              } else {
                message.error(res.message)
              }
            }else{
              message.error(res.message)
            }
          }
          })
      } else {
          updateAction(axnData).then(res => {
          if (res.code === 200) {
              message.success('修改成功')
              emit('saveMenu','9')
          }else{
            if(res.data) {
              if (res.data.errors) {
                const resultString = res.data.errors
                  .map(item => JSON.stringify(item)) // 或者使用模板字符串：`${item.name}, ${item.property1}, ${item.property2}`
                  .join('\n'); // 每个对象的字符串用换行符分隔

                message.error(resultString)
              } else {
                message.error(res.message)
              }
            }else{
              message.error(res.message)
            }
          }
          })
      }
  })
  .catch(() => {
      message.error('请检查必填项!')
  });
  }

  const actionbyId = async (id) =>{
    let res= await getActionById({agentKey: route.query.agentKey,scriptId: id})
    if(res.code === 200) {
      agentAxnsConfig.value.scriptId = res.data.scriptId
    }
}

</script>

<style scoped>

</style>