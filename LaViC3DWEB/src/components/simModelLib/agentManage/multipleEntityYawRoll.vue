<template>
    <div class="">
        <a-form :label-col="{style: {width: '100px',}}">
            <div v-for="(item,index) in alignEntityForm">
                <a-form-item  v-if='item.type != "average" && item.type != "expect"' @click="changeEntityP(item)" :label="item.offsetName + '(' + item.type +')'">
                    <a-input disabled  v-model:value="item.offsetValue" />
                </a-form-item>
                <a-form-item style="border-bottom: 1px solid #f0f0f0;padding-bottom: 20px;" v-else-if='item.type == "average"' :label="item.offsetName">
                    <a-input disabled v-model:value="item.offsetValue" />
                </a-form-item>
                <a-form-item v-else-if='item.type == "expect"' :label="item.offsetName + '('+ '°' +')'">
                  <a-row>
                    <a-col :span="20">
                      <a-input placeholder="默认为平均值" v-model:value="item.offsetValue" />
                    </a-col>
                    <a-col align="right" :span="4">
                      <a-button type="primary" @click="saveComData" html-type="submit">保存对齐值</a-button>
                    </a-col>
                  </a-row>
                </a-form-item>
            </div>
        </a-form>
    </div>
  </template>
  
  <script setup>
  import {ref,toRefs,onMounted,reactive,defineEmits,defineProps,watch,provide,defineExpose,nextTick} from "vue"
  import { useI18n } from "vue-i18n";
  import deepCopy from '/public/js/deepCopy.js';//深拷贝
  import { PlusOutlined,DownOutlined,ExclamationCircleOutlined } from '@ant-design/icons-vue';
  import { message,Modal } from 'ant-design-vue';
  import * as THREE from 'three';
  
  //参数区域
  const { t } = useI18n();
  
  //子组件调用父组件的方法
  const emits = defineEmits(['findItem'])
  const props = defineProps({
    alignEntityForm: {
        type: Object,
        default: () => {}
    },
    scene: {
        type: Object,
        default: () => null
    },
    agentConfigArray: {
        type: Array,
        default: () => []
    },
  });
  let scene = toRefs(props).scene
  let agentConfigArray = toRefs(props).agentConfigArray
  let alignEntityForm = toRefs(props).alignEntityForm

  // watch(props.vardefsData, (newValue, oldValue) => {
  //     vardefsConfig = newValue
  // },{
  //   deep: true // 启用深度监听
  // });
  //生命周期
  onMounted(() => {
  
  })
  
  //函数区域
  //根据传递的key查找对应的数据
  function findItem (children, key) {
    for (let i = 0; i < children.length; i++) {
      if (children[i]) {
        if (children[i].key === key) {
          return children[i];
        }
        if (children[i].children) {
          let result = findItem(children[i].children, key);
          if (result) {
            return result;
          }
        }
      }
      
    }
    return null;
  }
  //点击确认后修改实体中的数据以及树节点中的数值
  const saveComData = () => {
    //首先获取到alignEntityForm中的type是expect的数据
    let expectData
    for (const iterator of alignEntityForm.value) {
        if(iterator.type == 'expect') {
            expectData = iterator
            break
        }
    }
    //循环选中的实体，修改实体中的数据
    for (const item of alignEntityForm.value) {
        let entity,targetItem
        //如果是实体，那么就需要修改实体的位置
        if(item.key) {
            entity = scene.value.getObjectByProperty('uuid', item.entityUUID);
            targetItem = findItem(agentConfigArray.value, item.key)
        }
        //如果是期望值，那么就需要计算平均值
        if(item.type == 'average') {
            let average = ((alignEntityForm.value.length - 2) * expectData.offsetValue) / (alignEntityForm.value.length - 2)
            item.offsetValue = average
        }else{
            item.offsetValue = expectData.offsetValue
        }
        let x,y,z
        if(item.type == 'roll') {
            targetItem.parameters.offsetroll0 = expectData.offsetValue
            x = THREE.MathUtils.degToRad(expectData.offsetValue);
            //获取实体的旋转角度
            y = entity.rotation.y
            z = entity.rotation.z
            entity.rotation.set(x, y, z);
        }else if(item.type == 'yaw') {
            x = entity.rotation.x
            //获取实体的旋转角度
            y = entity.rotation.y
            z = THREE.MathUtils.degToRad(expectData.offsetValue);
            targetItem.parameters.offsetyaw0 = expectData.offsetValue
            entity.rotation.set(x, y, z);
        }else if(item.type == 'pitch') {
            x = entity.rotation.x
            //获取实体的旋转角度
            y = THREE.MathUtils.degToRad(expectData.offsetValue);
            z = entity.rotation.z
            targetItem.parameters.offsetpitch0 = expectData.offsetValue
            entity.rotation.set(x, y, z);
        }
    }
  }

  defineExpose({
    saveComData
    // 其他你想要暴露的方法
  });
  </script>
  
<style lang="scss">
.ant-input[disabled]{
  color: rgba(0, 0, 0, 1);
}
</style>
  