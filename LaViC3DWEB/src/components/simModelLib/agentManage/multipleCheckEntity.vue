<template>
    <div class="">
        <a-form :label-col="{style: {width: '100px',}}">
            <div v-for="(item,index) in alignEntityForm">
                <a-form-item  v-if='item.type == "X" || item.type == "Y" || item.type == "Z"' @click="changeEntityP(item)" :label="item.offsetName + '(' + item.type +')'">
                    <a-input disabled  v-model:value="item.offsetValue" />
                </a-form-item>
                <a-form-item style="border-bottom: 1px solid #f0f0f0;padding-bottom: 20px;"  v-else-if='item.type == "average"' :label="item.offsetName">
                    <a-input disabled v-model:value="item.offsetValue" />
                </a-form-item>
                <a-form-item  v-else-if='item.type == "expect"' :label="item.offsetName + '('+ 'm' +')'">
                    <a-row>
                      <a-col :span="20">
                        <a-input placeholder="默认为平均值" v-model:value="item.offsetValue" />
                      </a-col>
                      <a-col align="right" :span="4">
                        <a-button type="primary" @click="saveComData" html-type="submit">保存对齐值</a-button>
                      </a-col>
                    </a-row>
                </a-form-item>
                <a-form-item  v-else-if='item.type == "disperse"' :label="item.offsetName + '('+ 'm' +')'">
                  <a-row>
                    <a-col :span="20">
                      <a-input placeholder="请输入" v-model:value="item.offsetValue" />
                    </a-col>
                    <a-col align="right" :span="4">
                      <a-button type="primary" @click="saveEntityDispVal" html-type="submit">保存分散值</a-button>
                    </a-col>
                  </a-row>
                </a-form-item>
                <a-form-item  v-else-if='item.type == "shift"' :label="item.offsetName + '('+ 'm' +')'">
                  <a-row>
                    <a-col :span="20">
                      <a-input placeholder="请输入" v-model:value="item.offsetValue" />
                    </a-col>
                    <a-col align="right" :span="4">
                      <a-button type="primary" @click="moveEntity" html-type="submit">保存偏移值</a-button>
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

  //在实体位置的基础上，把每个实体的位置+输入的值
  const moveEntity = () => {
    //首先获取到alignEntityForm中输入的偏移值
    let shiftData
    for (const iterator of alignEntityForm.value) {
        if(iterator.type == 'shift') {
            if(!iterator.offsetValue) {
                message.error('请输入偏移值')
                return
            }
            shiftData = iterator
            break
        }
    }
    //循环选中的实体，修改实体中的数据
    for (let index = 0; index < alignEntityForm.value.length; index++) {
      const item = alignEntityForm.value[index];
      let entity
      let targetItem
      if(item.key) {
          entity = scene.value.getObjectByProperty('uuid', item.entityUUID);
          targetItem = findItem(agentConfigArray.value, item.key)
      }
      let offset = Number(item.offsetValue) + Number(shiftData.offsetValue)
      if(item.type == 'X') {
        targetItem.parameters.offsetx0 = offset
        entity.position.set(offset, entity.position.y, entity.position.z);
        item.offsetValue = offset
      }else if(item.type == 'Y') {
        entity.position.set(entity.position.x, offset, entity.position.z);
        targetItem.parameters.offsety0 = offset
        item.offsetValue = offset
      }else if(item.type == 'Z') {
        entity.position.set(entity.position.x, entity.position.y, offset);
        targetItem.parameters.offsetz0 = offset
        item.offsetValue = offset
      }
    }
  }
  //修改实体的分散值（每个实体的间隔距离为输入的值）
  const saveEntityDispVal = () => {
    //首先获取到alignEntityForm中输入的分散值
    let dispData
    for (const iterator of alignEntityForm.value) {
        if(iterator.type == 'disperse') {
            if(!iterator.offsetValue) {
                message.error('请输入分散值')
                return
            }
            dispData = iterator
            break
        }
    }
    //循环选中的实体，修改实体中的数据
    for (let index = 0; index < alignEntityForm.value.length; index++) {
      const item = alignEntityForm.value[index];
      let entity
      let targetItem
      if(item.key) {
          entity = scene.value.getObjectByProperty('uuid', item.entityUUID);
          targetItem = findItem(agentConfigArray.value, item.key)
      }
      if(index > 0) {
        //如果不是第一个实体，那么就需要修改实体的位置
        let offset = (Number(dispData.offsetValue) * Number(index)) + Number(alignEntityForm.value[0].offsetValue)
        
        if(item.type == 'X') {
            targetItem.parameters.offsetx0 = offset
            entity.position.set(offset, entity.position.y, entity.position.z);
            item.offsetValue = offset
        }else if(item.type == 'Y') {
            entity.position.set(entity.position.x, offset, entity.position.z);
            targetItem.parameters.offsety0 = offset
            item.offsetValue = offset
        }else if(item.type == 'Z') {
            entity.position.set(entity.position.x, entity.position.y, offset);
            targetItem.parameters.offsetz0 = offset
            item.offsetValue = offset
        }
      }
    }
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
        let entity
        let targetItem
        if(item.key) {
            entity = scene.value.getObjectByProperty('uuid', item.entityUUID);
            targetItem = findItem(agentConfigArray.value, item.key)
        }
        if(item.type == 'average') {
            let average = ((alignEntityForm.value.length - 2) * expectData.offsetValue) / (alignEntityForm.value.length - 2)
            item.offsetValue = average
        }else if(item.type == 'X' || item.type == 'Y' || item.type == 'Z') {
            item.offsetValue = expectData.offsetValue
        }
        if(item.type == 'X') {
            targetItem.parameters.offsetx0 = expectData.offsetValue
            entity.position.set(expectData.offsetValue, entity.position.y, entity.position.z);
        }else if(item.type == 'Y') {
            entity.position.set(entity.position.x, expectData.offsetValue, entity.position.z);
            targetItem.parameters.offsety0 = expectData.offsetValue
        }else if(item.type == 'Z') {
            entity.position.set(entity.position.x, entity.position.y, expectData.offsetValue);
            targetItem.parameters.offsetz0 = expectData.offsetValue
        }
    }
  }

  defineExpose({
    saveComData
    // 其他你想要暴露的方法
  });
  </script>
  
  <style lang="scss" scoped></style>
  