<template>
    <div class="code-editor">
      <div style="display: flex;
        justify-content: end;
        padding:5px">
            <a-button v-if="SettingsContent" style="margin-left: 5px" @click="handleOpen"><ExpandOutlined /></a-button>
            <!-- <a-button style="margin-left: 5px"><FullscreenExitOutlined /></a-button> -->
            <a-button v-if="JsonContent" style="margin-left: 5px" @click="codeBeauty"><FormatPainterOutlined /></a-button>
            <a-button v-if="JsonContent" style="margin-left: 5px"><CheckOutlined /></a-button>
        </div>
        <sql-code-edit ref="codeEdit" v-model="internalCodeM"  :editor-placeholder="ploceholder"
        :editor-height="'500'" :tab-size="4" @change="changeSqlCode" :errorRules="internalErrorRules"/>

        <a-modal v-model:visible="open" title="GaeaScript Editor" :maskClosable="false" width="50%" :footer="false" :style="modalTransformStyle" >
          <a-button @click="openMarkdownDrawer" style="margin-bottom: 20px">文档</a-button>
          <div>
            <div style="display: flex;
              justify-content: end;
              padding:5px">
                  <!-- <a-button style="margin-left: 5px" @click="open = true"><FullscreenOutlined /></a-button> -->
                  <a-button style="margin-left: 5px" @click="open = false"><CompressOutlined /></a-button>
                  <a-button style="margin-left: 5px" @click="codeBeauty"><FormatPainterOutlined /></a-button>
                  <a-button @click="handleCheckGaeaScript" title="脚本语法检查" style="margin-left: 5px"><CheckOutlined /></a-button>
              </div>
                <sql-code-edit style="flex: 1;" v-if="open" v-model="internalCodeM"  :editor-placeholder="ploceholder"
                :editor-height="'500'" :tab-size="4" @change="changeSqlCode" :errorRules="internalErrorRules"/>
                <a-collapse style="margin-top: 20px;" v-model:activeKey="activeKey">
                  <template #expandIcon>
                    <ExclamationOutlined v-if="scriptErrorsList[0] !== 'no errors'" style="color: red;font-size: 14px;" />
                    <CheckOutlined v-else style="color: green;font-size: 14px;" />
                  </template>
                  <a-collapse-panel v-if="scriptErrorsList.length > 0" key="1" style="color: red !important;">
                    <template #header>
                      <span v-if="scriptErrorsList[0] !== 'no errors'" style="color: red;">
                        语法错误详细信息
                        <a-tag style="margin-left: 10px;" color="error">
                          <template #icon>
                            <close-circle-outlined />
                          </template>
                          {{ errCount }}
                        </a-tag>
                      </span>
                      <span v-else style="color: green;">脚本语法正确</span>
                    </template>
                    <div v-for="(item,index) in scriptErrorsList" :style="[{ color: scriptErrorsList[0] == 'no errors' ? 'green' : 'red' }]" :key="index">
                      {{ item }}
                    </div>
                  </a-collapse-panel>
                </a-collapse>
                <a-drawer :mask="false" width="30%" title="GaeaScript Functions" placement="right" :visible="markdownVisible" @close="onClose">
                <div style="height: 100%;" v-if="htmlContent">
                  <!-- <a-button @click="htmlContent = null" style="margin-bottom: 20px">清除</a-button> -->
                  <!-- <div v-html="htmlContent" class="code-block"></div> -->
                  <iframe :src="scriptFunctionUrl" width="100%" style="height: 100%;"></iframe>
                  <!-- <div v-html="htmlContent" class="markdown-body"></div> -->
                </div>
                </a-drawer>
          </div>
          
        </a-modal>
    </div>
    <!-- <button @click="handleclick">确定</button> -->
</template>
   
<script setup>
import { ref,toRefs, onMounted,defineProps,watch,computed} from "vue";
import { FormatPainterOutlined,CheckOutlined,ExpandOutlined,CompressOutlined,ExclamationOutlined,CloseCircleOutlined } from '@ant-design/icons-vue';
import SqlCodeEdit from "./SqlCodeEdit.vue";
  import { checkActionScript, checkOODAScript } from '../../../utils/cesium.js'
import { marked } from 'marked';
import deepCopy from '/public/js/deepCopy.js';//深拷贝
import { message } from "ant-design-vue";

const emits = defineEmits(['codeValue']);

const props = defineProps({
  codeM: String,
  place: String,
  formData: {
    type: Object,
    default: () => {}
  },
  errorRules: {
    type: Array,
    default: () => []
  },
  SettingsContent: {type: Boolean},
  JsonContent: {type: Boolean}
});

const internalCodeM = ref(''); // Renamed to avoid conflict with prop
const internalErrorRules = ref([]); // Renamed to avoid conflict with prop

let SettingsContent = toRefs(props).SettingsContent
let JsonContent = toRefs(props).JsonContent
let scriptFunctionUrl = window.gaeaText
let ploceholder = ref('')
const markdownVisible = ref(false)
// const resizeBar = ref() // unused
// const menuWrapper = ref() // unused
let activeKey = ref('')
let errCount = ref(0)
const codeEdit = ref(null);
let formData = toRefs(props).formData
let scriptErrorsList = ref([])
// const scrollToError = (index) => { // unused
//   codeEdit.value.goToError(index)
// };

const open = ref(false)

const codeBeauty = () => {
  try {
    const parsed = JSON.parse(internalCodeM.value);
    internalCodeM.value = JSON.stringify(parsed, null, 2);
    message.success('代码格式化成功！');
  } catch {
    message.error('代码格式化失败，请检查语法！');
  }
};

const checkLinkAvailable = async (url) => {
  try {
    const response = await fetch(url, {
      method: 'HEAD', // 使用 HEAD 请求只获取头信息，更轻量
      timeout: 5000   // 设置超时时间为 5 秒
    });
    
    if (response.ok) {
      console.log('链接可用');
      return true;
    } else {
      console.warn(`链接不可用，状态码: ${response.status}`);
      return false;
    }
  } catch (error) {
    console.error('检查链接出错:', error);
    return false;
  }
}

onMounted(async ()=>{
  if (window.gaeaText) {
    const isAvailable = await checkLinkAvailable(window.gaeaText);
    if (isAvailable) {
      scriptFunctionUrl = window.gaeaText;
    } else {
      // 可以设置一个备用链接
      scriptFunctionUrl = '/doc/gaea_script_functions_20240914(1).pdf';
    }
  }

  if(props.place) {
    ploceholder.value = props.place
  }else{
    ploceholder.value = '请输入gaeascript'
  }

    if (props.codeM) {
        internalCodeM.value = props.codeM;
    }
    if(props.errorRules) {
      if (props.errorRules.length > 0) {
        internalErrorRules.value = props.errorRules; // 初始化 errorRules
      }
    }
})

//点击调用服务检查接口
const handleCheckGaeaScript = () => {
  //需要把formData.value转换为json字符串
  let formValue = deepCopy(formData.value)
  if(formValue.vardefs) {
    //循环判断vardefs数组中的varDecoratorSettings如果是字符串则转换为json对象
    for (let i = 0; i < formValue.vardefs.length; i++) {
      if(typeof formValue.vardefs[i].varDecoratorSettings === 'string') {
        formValue.vardefs[i].varDecoratorSettings = JSON.parse(formValue.vardefs[i].varDecoratorSettings)
      }
    }
  }
  let checkType = ''
  if(formValue.oodaScriptList) {
    //需要把oodaScriptList字符串根据\n分割为数组
    formValue.oodaScript = formValue.oodaScriptList.split('\n')
    checkType = 'ooda'
  }else if(formValue.axnScriptList) {
    //需要把axnScriptList字符串根据\n分割为数组
    formValue.axnScript = formValue.axnScriptList.split('\n')
    checkType = 'axn'
  }else if(formValue.evalIndexScriptsList) {
    //需要把evalIndexScriptsList字符串根据\n分割
    formValue.evalIndexScripts = formValue.evalIndexScriptsList.split('\n')
  }
  if(checkType === 'axn') {
    axnCheckFun(formValue)
  }else if(checkType === 'ooda') {
    oodaCheckFun(formValue)
  }
}

const oodaCheckFun = (formValue) => {
  checkOODAScript(formValue).then(res => {
    if(res.errors[0] === 'no errors') {
      message.success('OODA语法检查通过！')
      scriptErrorsList.value = res.errors
    }else{
      message.error('OODA语法检查不通过！')
      scriptErrorsList.value = res.errors
      //循环scriptErrorsList.value数组，检查第0个元素是否是Expression开头，如果是则不显示该错误信息，还需要截取第二项是errors count开头的，如果是则不显示该错误信息
      for (let i = 0; i < scriptErrorsList.value.length; i++) {
        if(scriptErrorsList.value[0].startsWith('Expression')) {
          scriptErrorsList.value.splice(0,1)
        }
        if(scriptErrorsList.value[i].startsWith('errors count')) {
          //截取scriptErrorsList.value[i],:后面的内容
          let num = scriptErrorsList.value[i].split(':')[1].trim()
          errCount.value = Number(num)
          scriptErrorsList.value.splice(i,1)
        }
      }
      
    }
  }).catch(() => {
    message.error('语法检查失败！')
  })
}

//动作脚本检查
const axnCheckFun = (formValue) => {
  checkActionScript(formValue).then(res => {
    if(res.errors[0] === 'no errors') {
      message.success('语法检查通过！')
      scriptErrorsList.value = res.errors
    }else{
      message.error('语法检查不通过！')
      scriptErrorsList.value = res.errors
      //循环scriptErrorsList.value数组，检查第0个元素是否是Expression开头，如果是则不显示该错误信息，还需要截取第二项是errors count开头的，如果是则不显示该错误信息
      for (let i = 0; i < scriptErrorsList.value.length; i++) {
        if(scriptErrorsList.value[0].startsWith('Expression')) {
          scriptErrorsList.value.splice(0,1)
        }
        if(scriptErrorsList.value[i].startsWith('errors count')) {
          //截取scriptErrorsList.value[i],:后面的内容
          let num = scriptErrorsList.value[i].split(':')[1].trim()
          errCount.value = Number(num)
          scriptErrorsList.value.splice(i,1)
        }
      }
      
    }
  }).catch(() => {
    message.error('语法检查失败！')
  })
}

const handleOpen = async () =>{
  open.value = true
  readMarkDonw()
}

//实时获取sql语句 
const changeSqlCode = (val) => {
    internalCodeM.value = val
    emits('codeValue',internalCodeM.value)
}

// const handleclick = () =>{ // unused
//     //codeValue的emit方法
//     console.log(internalCodeM.value)
// }

watch(() => props.codeM, (newValue) => {
  if (newValue !== internalCodeM.value) {
    internalCodeM.value = props.codeM;
  }
});

// 监听 props.errorRules 的变化
watch(() => props.errorRules, (newRules) => {
  // 当 props.errorRules 更新时，更新 errorRules
  if(newRules) {
    if(newRules.length > 0) {
      internalErrorRules.value = newRules;
    }else{
      internalErrorRules.value = [];
    }
  }
  // 这里可以添加其他逻辑，例如通知子组件 SqlCodeEdit 更新其验证规则
}, { deep: true }); // 使用 deep 选项以深度监听数组内部的变化

const onClose = () => {
  markdownVisible.value = false;
  if(markdownVisible.value) {
    moveModalLeft();
  }else{
    moveModalRight();
  }
};
const transformX = ref(0);
const openMarkdownDrawer = (_event) =>{
  markdownVisible.value = !markdownVisible.value;
  if(markdownVisible.value) {
    moveModalLeft();
  }else{
    moveModalRight();
  }
}

const moveModalLeft = () => {
  transformX.value -= 100; // 将modal左移200px
};

const moveModalRight = () => {
  transformX.value += 100; // 将modal左移200px
};

const modalTransformStyle = computed(() => {
  return {
    transform: `translateX(${transformX.value}px)`,
  };
});

const htmlContent = ref(null)
const readMarkDonw = async () =>{
  try {
    const response = await fetch('/doc/gaea_script_functions_20240914(1).pdf');
    const data = await response.text();
    htmlContent.value = marked(data)
  } catch (error) {
    console.error('读取Markdown文件时发生错误:', error);
  }
}

</script>
   
<style lang="scss">
.code-editor {
    border: 1px solid #b3b3b3;
    border-radius: 10px;
    overflow: hidden;
    margin-bottom: 10px;
}
.code-editor .code-block pre {
  background-color: #f5f5f5;
  padding: 20px;
  border-radius: 5px;
  overflow-x: auto;
  white-space: pre-wrap; /* 允许换行 */
  font-family: monospace;
}

.markdown-body {
  padding: 20px;
  background-color: #f5f5f5;
  border-radius: 5px;
  font-family: Arial, sans-serif;
  line-height: 1.6;
}
.markdown-body pre {
  background-color: #eaeaea;
  padding: 15px;
  border-radius: 5px;
  overflow-x: auto;
  white-space: pre-wrap;
  font-family: monospace;
}
.markdown-body code {
  background-color: #f5f5f5;
  padding: 2px 4px;
  border-radius: 3px;
}
.markdown-body h1, .markdown-body h2, .markdown-body h3 {
  border-bottom: 1px solid #ddd;
  padding-bottom: 10px;
  margin-bottom: 20px;
}
.markdown-body a {
  color: #0366d6;
  text-decoration: none;
}
.markdown-body a:hover {
  text-decoration: underline;
}
.code-editor .ant-collapse > .ant-collapse-item > .ant-collapse-header{
  color: red !important;
}
</style>
