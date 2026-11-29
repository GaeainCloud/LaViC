<template>
    <div>
        <a-form ref="formRef" :model="vardefsConfig" style="margin-top: 20px;" :rules="rules" :label-col="{style: {width: '160px',}}" name="basic" autocomplete="off">
            <a-form-item name="varKeyword" :label=" $t('message.vardefsKeyWord')">
                <a-input :placeholder="$t('message.pleaseEnter') + $t('message.vardefsKeyWord')" @input="validatevarKeyword" v-model:value="vardefsConfig.varKeyword" />
            </a-form-item>
            <a-form-item name="varName" :label="$t('message.parameter')+ $t('message.name')">
                <a-input :placeholder="$t('message.pleaseEnter') + $t('message.parameter')+ $t('message.name')" v-model:value="vardefsConfig.varName" />
            </a-form-item>
            <a-form-item name="varNameI18n" :label="$t('message.parameter')+ $t('message.nameTranslation')">
                <a-input :placeholder="$t('message.pleaseEnter') + $t('message.parameter')+ $t('message.nameTranslation')" v-model:value="vardefsConfig.varNameI18n" />
            </a-form-item>
            <a-form-item name="varType" :label="$t('message.parameter')+ $t('message.type')">
                <a-select @change="changeVarType" ref="select" v-model:value="vardefsConfig.varType" style="width: 300px">
                    <a-select-option v-for="item in vardefsTypeList" :key="item.value" :value="item.value">{{ item.name }}</a-select-option>
                </a-select>
            </a-form-item>
            <a-form-item :label="$t('message.default')+ $t('message.parameter')">
                <div v-if="vardefsConfig.varType == 'Location'">
                    <a-input @change="changeLocation" :placeholder="$t('message.pleaseEnter') + $t('message.longitude')" v-model:value="vardefsConfig.lonVal" />
                    <a-input @change="changeLocation" :placeholder="$t('message.pleaseEnter') + $t('message.latitude')" style="margin-top: 10px;" v-model:value="vardefsConfig.latVal" />
                    <a-input-number @change="changeLocation" :placeholder="$t('message.pleaseEnter') + $t('message.height')"  style="margin-top: 10px;width: 100%;" v-model:value="vardefsConfig.heiVal" />
                    <a-select @change="changeLocation" style="margin-top: 10px;" v-model:value="vardefsConfig.heiRefer">
                        <a-select-option :value="0">参考海面</a-select-option>
                        <a-select-option :value="1">参考地面</a-select-option>
                    </a-select>
                    <a-input :placeholder="$t('message.pleaseEnter') + '仿真时间戳'" @change="changeLocation" style="margin-top: 10px;" v-model:value="vardefsConfig.timeStamp" />
                </div>
                <div v-else-if="vardefsConfig.varType == 'Position'">
                    <a-input @change="changeLocation" :placeholder="$t('message.pleaseEnter') + 'X'" v-model:value="vardefsConfig.XVal" />
                    <a-input @change="changeLocation" :placeholder="$t('message.pleaseEnter') + 'Y'" style="margin-top: 10px;" v-model:value="vardefsConfig.YVal" />
                    <a-input @change="changeLocation" :placeholder="$t('message.pleaseEnter') + 'Z'"  style="margin-top: 10px;" v-model:value="vardefsConfig.ZVal" />
                </div>
                <a-input v-else @change="changeLocation" :placeholder="$t('message.pleaseEnter') + $t('message.default')+ $t('message.parameter')" v-model:value="vardefsConfig.defaultVal" />
            </a-form-item>
            <a-form-item label="标准变量编码">
                <a-input :placeholder="$t('message.pleaseEnter') + $t('message.standardVariableEncoding')" v-model:value="vardefsConfig.stdCode" />
            </a-form-item>
            <a-form-item label="参数计量单位">
                <a-input :placeholder="$t('message.pleaseEnter') + $t('message.paramMeasurementUnit')" v-model:value="vardefsConfig.varUnit" />
            </a-form-item>
            <a-form-item label="Schema">
                <a-textarea v-model:value="vardefsConfig.varSchema" :placeholder="$t('message.pleaseEnter') + 'Schema'" :rows="4" />
            </a-form-item>
            <a-form-item label="界面访问标志位">
                <a-switch v-model:checked="vardefsConfig.access" :checkedValue="1" :unCheckedValue="0" checked-children="是" un-checked-children="否" />
            </a-form-item>
            <a-form-item style="text-align: right;">
                <a-button type="primary" @click="decoratorVis = !decoratorVis">高级设置</a-button>
            </a-form-item>
            <div v-if="decoratorVis">
                <a-form-item label="修饰器插件名称">
                    <!-- <a-input :placeholder="$t('message.pleaseEnter') + $t('message.default')+ '修饰器插件名称'" v-model:value="vardefsConfig.varDecorator" /> -->
                    <a-select
                        v-model:value="vardefsConfig.varDecorator"
                        show-search
                        allowClear
                        :placeholder="$t('message.pleaseEnter') + $t('message.default')+ '修饰器插件名称'"
                        :options="varDecoratorOptions"
                        @focus="varDecoratorFocus"
                        @change="varDecoratorChange(vardefsConfig.varDecorator,vardefsConfig)"
                    />
                </a-form-item>
                <a-form-item label="修饰器插件配置JSON">
                    <!-- <a-textarea :placeholder="$t('message.pleaseEnter') + $t('message.default')+ '修饰器插件配置JSON'" :rows="4" v-model:value="vardefsConfig.varDecoratorSettings" /> -->
                    <Codemirror v-if="vardefsConfig.varDecoratorSettings" ref="cm1" @codeValue="codeValueAxns" :codeM="vardefsConfig.varDecoratorSettings" :SettingsContent="false"></Codemirror>
                </a-form-item>
            </div>
        </a-form>
    </div>
  </template>
  
  <script setup>
  import {ref,toRefs,onMounted,reactive,defineEmits,defineProps,watch,provide,defineExpose,nextTick} from "vue"
  import { useI18n } from "vue-i18n";
  import { useRouter, useRoute } from 'vue-router';
  import deepCopy from '/public/js/deepCopy.js';//深拷贝
  import { PlusOutlined,DownOutlined,ExclamationCircleOutlined,CheckOutlined } from '@ant-design/icons-vue';
  import { message,Modal } from 'ant-design-vue';
  import Codemirror from './codeMIrror.vue'
  import {getAllVariable,getVariableById,saveVariable,updateVariable,getPluginByType} from '../../../utils/api'
  
  const formRef = ref()
  const route = useRoute()
  const router = useRouter()
  const emit = defineEmits(['closeDrawerForm'])
  let decoratorVis = ref(false)
  //参数区域
  const { t } = useI18n();
  const vardefsTypeList = ref([
    {
      name: '(数字)Number',
      value: 'Number',
  },
  {
      name: '(整数)Integer',
      value: 'Integer',
  },{
      name: '(字符串)String',
      value: 'String',
  },{
      name: '(字符串数组)Strings',
      value: 'Strings',
  },{
      name: '(字节)Bytes',
      value: 'Bytes',
  },{
      name: '(坐标)Position',
      value: 'Position',
  },{
      name: '(经纬度)Location',
      value: 'Location',
  },{
      name: '(路径点)Waypoints',
      value: 'Waypoints',
  }])
  
  let rules = {
      varKeyword: [{  required: true, message: t('message.pleaseEnter') + t('message.vardefsKeyWord'), trigger: 'blur',}],
      varName: [{  required: true, message: t('message.pleaseEnter') + t('message.name'), trigger: 'blur',}],
      varNameI18n: [{  required: true, message: t('message.pleaseEnter') + t('message.nameTranslation'), trigger: 'blur',}],
      varType: [{  required: true, message: t('message.pleaseEnter') + t('message.varType'), trigger: 'change',}],
  }
  
  //想要暴露的方法
  defineExpose({
  });
  
  const props = defineProps({
    vardefsConfig: {
          type: Object,
          default: () => {}
      },
  });
  let vardefsConfig = toRefs(props).vardefsConfig
  const isOODAofAxns = toRefs(props).isOODAofAxns

  watch(()=>vardefsConfig.value,(newValue)=>{
    // initVardefs()
  },{deep: true})
  

  //生命周期
  onMounted(() => {
    initVardefs()
  })

  const initVardefs = () => {
    // vardefsConfig.value.varSig = vardefsConfig.value.varKeyword
    //判断varType是否是数组
    if(Array.isArray(vardefsConfig.value.varDefault)) {
        if(vardefsConfig.value.varType == 'Position') {
            //如果varDefault为空，则XVal,YVal,ZVal为空
            if(vardefsConfig.value.varDefault.length === 0) {
                vardefsConfig.value.XVal = ''
                vardefsConfig.value.YVal = ''
                vardefsConfig.value.ZVal = ''
            }else{
                vardefsConfig.value.XVal = Number(vardefsConfig.value.varDefault[0])
                vardefsConfig.value.YVal = Number(vardefsConfig.value.varDefault[1])
                vardefsConfig.value.ZVal = Number(vardefsConfig.value.varDefault[2])
            }
        }else if(vardefsConfig.value.varType == 'Location') {
            if(vardefsConfig.value.varDefault.length > 0) {
                vardefsConfig.value.lonVal = Number(vardefsConfig.value.varDefault[0])
                vardefsConfig.value.latVal = Number(vardefsConfig.value.varDefault[1])
                vardefsConfig.value.heiVal = Number(vardefsConfig.value.varDefault[2])
                if(isNaN(Number(vardefsConfig.value.varDefault[3]))) {
                    vardefsConfig.value.heiRefer = ''
                }else{
                    vardefsConfig.value.heiRefer = Number(vardefsConfig.value.varDefault[3])
                }
                if(isNaN(Number(vardefsConfig.value.varDefault[4]))) {
                    vardefsConfig.value.timeStamp = ''
                }else{
                    vardefsConfig.value.timeStamp = Number(vardefsConfig.value.varDefault[4])
                }
            }else{
                vardefsConfig.value.lonVal = ''
                vardefsConfig.value.latVal = ''
                vardefsConfig.value.heiVal = ''
                vardefsConfig.value.heiRefer = 1
                vardefsConfig.value.timeStamp = ''
            }
        }else{
            vardefsConfig.value.defaultVal = vardefsConfig.value.varDefault[0]
        }
    }
  }
  
  //参数关键字限制
  const validatevarKeyword = () => {
    let inputValue = vardefsConfig.value.varKeyword;
    // 去除非法字符，只保留字母、数字和下划线
    inputValue = inputValue.replace(/[^a-zA-Z0-9_]/g, '');
    // 检查是否以字母开头
    if (/^[a-zA-Z]/.test(inputValue)) {
      vardefsConfig.value.varKeyword = inputValue;
    } else {
      // 不是以字母开头，清空输入
      vardefsConfig.value.varKeyword = '';
    }
  }
  
  const changeVarType = () => {
    //   vardefsConfig.value.varDefault = [vardefsConfig.value.varType]
    if(vardefsConfig.value.varType == 'String') {
        vardefsConfig.value.defaultVal = ''
    }else if(vardefsConfig.value.varType == 'Number') {
        vardefsConfig.value.defaultVal = 1
    }else if(vardefsConfig.value.varType == 'Integer') {
        vardefsConfig.value.defaultVal = 1
    }else if(vardefsConfig.value.varType == 'Bytes') {
        vardefsConfig.value.defaultVal = ''
    }else if (vardefsConfig.value.varType == "Position") {
        vardefsConfig.value.XVal = '';
        vardefsConfig.value.YVal = '';
        vardefsConfig.value.ZVal = '';
        vardefsConfig.value.varDefault = [];
    }else if (vardefsConfig.value.varType == "Location") {
        vardefsConfig.value.lonVal = '';
        vardefsConfig.value.latVal = '';
        vardefsConfig.value.heiVal = '';
        vardefsConfig.value.heiRefer = '';
        vardefsConfig.value.timeStamp = '';
        vardefsConfig.value.varDefault = [];
    }
  }
  
  function isValidCoordinate (value) {
    // 正则表达式匹配整数、小数或负数
    const regex = /^-?\d+(\.\d+)?$/;
    return regex.test(value);
  }

  //选中参数为AGENT_VARDEF_POSITION和AGENT_VARDEF_LOCATION时，输入的值为经纬高参考高或XYZ
  
  const changeLocation =() => {
      if(vardefsConfig.value.varType === 'Position') {
          if(!isValidCoordinate(vardefsConfig.value.XVal)) {
            vardefsConfig.value.XVal = ''
          }
          if(!isValidCoordinate(vardefsConfig.value.YVal)) {
            vardefsConfig.value.YVal = ''
          }
          if(!isValidCoordinate(vardefsConfig.value.ZVal)) {
            vardefsConfig.value.ZVal = ''
          }
          //如果XVal,YVal,ZVal都为空，则varDefault为空
          if(vardefsConfig.value.XVal === '' && vardefsConfig.value.YVal === '' && vardefsConfig.value.ZVal === '') {
            vardefsConfig.value.varDefault = []
          }else{
            vardefsConfig.value.varDefault = [Number(vardefsConfig.value.XVal),Number(vardefsConfig.value.YVal),Number(vardefsConfig.value.ZVal)]
          }
      }else if(vardefsConfig.value.varType === 'Location') {
          if(!isValidCoordinate(vardefsConfig.value.lonVal)) {
            vardefsConfig.value.lonVal = ''
          }
          if(!isValidCoordinate(vardefsConfig.value.latVal)) {
            vardefsConfig.value.latVal = ''
          }
          if(!isValidCoordinate(vardefsConfig.value.heiVal)) {
            vardefsConfig.value.heiVal = ''
          }
          vardefsConfig.value.varDefault = [Number(vardefsConfig.value.lonVal),Number(vardefsConfig.value.latVal),Number(vardefsConfig.value.heiVal),Number(vardefsConfig.value.heiRefer),Number(vardefsConfig.value.timeStamp)]
      }else if(vardefsConfig.value.varType == 'Number' || vardefsConfig.value.varType == 'Integer') {
          vardefsConfig.value.varDefault = [Number(vardefsConfig.value.defaultVal)]
      }else{
          vardefsConfig.value.varDefault = [vardefsConfig.value.defaultVal]
      }
  }
  
  //点击子组件中的取消按钮后，要去调用父组件中的取消按钮
  const closeDrawer = () =>{
      isOODAofAxns.value = 0
      emit('closeDrawerForm')
  }
  
  const varDecoratorOptions = ref([])
  const varDecoratorFocus = () =>{
      getPluginByType({pluginType: 'vardecorator'}).then(res=>{
          if(res.code == 200) {
              varDecoratorOptions.value = res.data.content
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
  const varDecoratorChange = (value,data) =>{
      if(!value) {
          data.varDecoratorSettings = '{}'
          return
      }
      const selectedItem = varDecoratorOptions.value.find(item => item.value === value);
      data.varDecoratorSettings = JSON.stringify(selectedItem.data,null,2)
  }
  
  const codeValueAxns = (e) => {
      vardefsConfig.value.varDecoratorSettings = e
  }

  watch(()=>props.isOODAofAxns,(newValue)=>{
      isOODAofAxns.value = newValue
      // load()
  })
  </script>
  
  <style lang="scss" scoped></style>
  