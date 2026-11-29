<template>
    <div class="debug-container">
        <div v-if="debugRootdir" class="divLogStatus">
            <!-- 仿真未暂停时无法查看此页面 -->
            <a-spin />
        </div>
        <div v-else style="height: 98%;">
            <div style="display: flex;justify-content: center;padding: 5px;">
                <a-button @click="loadDir" type="link"><UndoOutlined /></a-button>
            </div>
            <a-tabs v-model:activeKey="activeKey" :tab-position="'left'" class="activeKey-container">
                <a-tab-pane key="1">
                    <template #tab>
                        <span>采样调试</span>
                    </template>
                    <a-tabs v-model:activeKey="agentActive" :tab-position="'left'" @change="changeActiveDebugType" style="height: 100%;">
                        <a-tab-pane key="userdef" tab="自定义参数" style="height: 100%">
                            <customParam :userdef="debugList.userdef"/>
                        </a-tab-pane>
                        <a-tab-pane key="actionexec" tab="动作指令" style="height: 100%;">
                            <ActionexecParam :actionexec="debugList.actionexec"/>
                        </a-tab-pane>
                        <a-tab-pane key="ooda" tab="感知行为事件" style="height: 100%;">
                            <OodaParam :ooda="debugList.ooda"/>
                        </a-tab-pane>
                        <a-tab-pane key="agentpos" tab="实例位置" style="height: 100%;">
                            <agentPosParam :agentpos="debugList.agentpos"/>
                        </a-tab-pane>
                    </a-tabs>
                </a-tab-pane>
            </a-tabs>
        </div>
    </div>
</template>

<script setup>
import { ref,onMounted, watch } from "vue"
import customParam from './customParam.vue'  //自定义参数
import { message } from "ant-design-vue";
// import {getlogdir} from '../../utils/agent89Model.js'
import { useStore } from 'vuex';
import ActionexecParam from "./actionexecParam.vue"; //动作指令
import OodaParam from "./oodaParam.vue";  //感知行为
import agentPosParam from "./agentPosParam.vue";  //实例位置
import {UndoOutlined} from '@ant-design/icons-vue';
import { getDebugData } from '../../utils/cesium.js'

const store = useStore(); // 获取 Vuex store 实例
let activeKey = ref('1');
let agentActive = ref('userdef')
let debugList = ref([])  //db数据集合
onMounted(()=>{
    loadDir()
})

//获取对应地址
const loadDir =  () =>{
    debugRootdir.value = true
    getDebugData({
        simulationSig: store.getters.getopenScenarios,
        doeInstSig: store.getters.getOperaFunCheckDoeInsId,
        dbName: agentActive.value
    }).then(res=>{
        if(res.code === 200) {
            debugList.value[agentActive.value] = res.data
            debugRootdir.value = false
            if(agentActive.value === 'ooda') {
                // 如果是ooda时，需要再获取intervalvar表数据
                getDebugData({
                    simulationSig: store.getters.getopenScenarios,
                    doeInstSig: store.getters.getOperaFunCheckDoeInsId,
                    dbName: 'intervalvar'
                }).then(res=>{
                    if(res.code === 200) {
                        store.commit('SET_intervalvarData', res.data)
                    }else {
                        message.error(res.message);
                        debugRootdir.value = false
                    }
                })
            }
        }else{
            message.error(res.message);
            debugRootdir.value = false
        }
    })
}

const changeActiveDebugType = () => {
    debugRootdir.value = true
    loadDir()
}

/**
 * 1.判断是否为暂停状态
 * 2.暂停状态请求getlogdir，加载数据
 * 3.其他状态设置spin为true
 */
let debugRootdir = ref(true)
watch(()=>store.getters.getopenScenarios,(newVal)=>{
    if(newVal) {
        debugRootdir.value = false
        loadDir()
    }else{
        debugRootdir.value = true
    }
})

</script>

<style>
.debug-container{
    height: 100%;
    color: #fff !important;
    position: relative;
    
}
.debug-container .ant-tabs-tabpane{
    padding-left: 5px !important;
}
.activeKey-container{
    height: calc(100% - 36px);
}

.debug-container .ant-tabs .ant-tabs-content{
    height: 100%;
}

.debug-container .divLogStatus{
    width: 100%;
    height: 100%;
    display: flex;
    justify-content: center;
    align-items: center;
}

</style>