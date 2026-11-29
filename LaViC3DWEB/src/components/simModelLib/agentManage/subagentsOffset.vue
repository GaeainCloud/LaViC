<template>
    <div class="">
        <!-- <a-collapse accordion>
            <a-collapse-panel> -->
                <a-form :label-col="{ style: { width: '130px', }}">
                    <a-form-item label="offsetKey">
                        <a-input disabled v-model:value="childVolumeOffsets.offsetKey" />
                    </a-form-item>
                    <a-form-item label="子级实体的关键字">
                        <a-input placeholder="以字母开头" v-model:value="childVolumeOffsets.subagentKeyword" />
                    </a-form-item>
                    <a-form-item label="偏移量名称">
                        <a-input placeholder="Please Enter Input" @blur="changeName(childVolumeOffsets.offsetName)" v-model:value="childVolumeOffsets.offsetName" />
                    </a-form-item>
                    <a-form-item label="偏移量名称英文">
                        <a-input placeholder="Please Enter Input" v-model:value="childVolumeOffsets.offsetNameI18n" />
                    </a-form-item>
                    <a-form-item label="X偏移量(m)">
                        <a-input-number placeholder="Please Enter Input" @blur="changePosition(childVolumeOffsets,1)" style="width:100%;" v-model:value="childVolumeOffsets.offsetx0" />
                    </a-form-item>
                    <a-form-item label="Y偏移量(m)">
                        <a-input-number placeholder="Please Enter Input" @blur="changePosition(childVolumeOffsets,1)" style="width:100%;" v-model:value="childVolumeOffsets.offsety0" />
                    </a-form-item>
                    <a-form-item label="Z偏移量(m)">
                        <a-input-number placeholder="Please Enter Input" @blur="changePosition(childVolumeOffsets,1)" style="width:100%;" v-model:value="childVolumeOffsets.offsetz0" />
                    </a-form-item>
                    <a-form-item label="滚转轴偏转量(°)">
                        <a-input-number placeholder="Please Enter Input" @blur="changePosition(childVolumeOffsets,2)" style="width:100%;" v-model:value="childVolumeOffsets.offsetroll0" />
                    </a-form-item>
                    <a-form-item label="俯仰轴偏转量(°)">
                        <a-input-number placeholder="Please Enter Input" @blur="changePosition(childVolumeOffsets,2)" style="width:100%;" v-model:value="childVolumeOffsets.offsetpitch0" />
                    </a-form-item>
                    <a-form-item label="方位轴偏转量(°)">
                        <a-input-number placeholder="Please Enter Input" @blur="changePosition(childVolumeOffsets,2)" style="width:100%;" v-model:value="childVolumeOffsets.offsetyaw0" />
                    </a-form-item>
                    <!-- <a-form-item label="一对多的外键">
                        <a-input placeholder="Please Enter Input" v-model:value="childVolumeOffsets.movaxes" />
                    </a-form-item> -->
                </a-form>
            <!-- </a-collapse-panel>
        </a-collapse> -->
    </div>
  </template>
  
  <script setup>
  import {ref,toRefs,onMounted,reactive,defineEmits,defineProps,watch,provide,defineExpose,nextTick} from "vue"
  import { useI18n } from "vue-i18n";
  import deepCopy from '/public/js/deepCopy.js';//深拷贝
  import { PlusOutlined,DownOutlined,ExclamationCircleOutlined } from '@ant-design/icons-vue';
  import { message,Modal } from 'ant-design-vue';
  
  //参数区域
  const { t } = useI18n();
  
  //子组件调用父组件的方法
  const emits = defineEmits(['formNameChangeTreeName','changeSonEntityPosition'])
  //想要暴露的方法
  defineExpose({
  });
  const props = defineProps({
    childVolumeOffsets: {
        type: Object,
        default: () => {}
    },
  });
  let childVolumeOffsets = toRefs(props).childVolumeOffsets
  // watch(props.vardefsData, (newValue, oldValue) => {
  //     vardefsConfig = newValue
  // },{
  //   deep: true // 启用深度监听
  // });
  //生命周期
  onMounted(() => {
  
  })
  
  //函数区域
  //输入后修改父组件中子实体的位置和角度
const changePosition = ((childVolumeOffsets,index) => {
    emits('changeSonEntityPosition', childVolumeOffsets,index);
})

//同步修改树节点的name
  const changeName = (name) => {
    emits('formNameChangeTreeName', name);
  }
  //点击确定后向父组件中传递参数，并且父组件中同步调用父组件的保存函数
  const saveComData =() => {
  
  }
  </script>
  
  <style lang="scss" scoped></style>
  