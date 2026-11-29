<template>
    <div style="padding: 10px 0;">
        <a-form :model="patternInsData" :label-col="{ span: 3 }">
            <a-form-item label="步长设置：">
                <a-input-number :controls="false" :precision="0" v-model:value="patternInsData.ncycles" style="width: 100%;" :min="0"  />
            </a-form-item>
            <a-form-item label="初始速度：">
                <a-input-number :controls="false" v-model:value="patternInsData.speed0" style="width: 90%;" :min="0" /><span style="color: #fff;">  m/s</span>
            </a-form-item>
        </a-form>
        <div style="text-align: center;">
            <a-button key="back" style="margin-right: 10px;" @click="handleCancel">取消</a-button>
            <a-button key="submit" type="primary" :loading="loading" @click="handleOk">提交</a-button>
        </div>
    </div>
</template>

<script setup>
import { onMounted, ref,watch,defineProps, toRefs } from "vue"
import { ConsoleSqlOutlined,UserOutlined,SettingOutlined } from "@ant-design/icons-vue";
import { useStore } from 'vuex';
import {getSimulationById,getAgentPatternById,getInstanceByAgentId,getInstByPatternId,updateInstInPattern,updateAgentPattern} from '../utils/cesium.js'
import {message} from 'ant-design-vue'


const store = useStore(); // 获取 Vuex store 实例

//接受父组件传递的参数
const props = defineProps({
    patternInsData: {
        type: Object,
        default: () => null
    },
});

let patternInsData = toRefs(props).patternInsData
let loading = ref(false)

//点击提交
const handleOk = async () => {
  loading.value = true
  let runPatternData = await getAgentPatternById({id: patternInsData.value.patternSigRef})
  runPatternData.data.patternAgents = runPatternData.data.patternAgents.map(agent => {
    if (agent.agentId === patternInsData.value.agentId) {
      return patternInsData.value;
    }
    return agent;
  });
  updateAgentPattern(runPatternData.data).then(res=>{
    if(res.code === 200) {
      message.success('设置成功！下次启动仿真时生效！')
      loading.value = false
    }else{
      message.error(res.message)
      loading.value = false
    }
  })
}

</script>

<style>

</style>