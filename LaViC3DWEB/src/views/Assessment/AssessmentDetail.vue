<template>
    <div class="assessDetail-container">
        <div class="header-container">
            <a-page-header 
                class="demo-page-header"
                title="评估方案"
                @back="handleBack"
                >
                <template #extra>
                    <a-button type="primary" size="middle" @click="handleRunEval">运行</a-button>
                </template>
            </a-page-header>
        </div>
        <EvalTemplate ref="EvalRef" :evalSig="evalSig"  />
    </div>
</template>

<script setup>
import { ref,onMounted,defineEmits,defineProps,watch, toRefs } from "vue" 
import { getEvalProposalById,runEvalProposal } from '../../utils/cesium'
import EvalTemplate from "../../components/evaluationManagement/addEvalSys.vue";
import { message, Modal } from 'ant-design-vue';

const props = defineProps({
    assesstRecord: {
        type: String,
        default: () => ('')
    }
})
const EvalRef = ref(null)
const emit = defineEmits(['goBack']);
let evalSig = toRefs(props).assesstRecord
watch(()=>props.assesstRecord,(newValue)=>{
    evalSig.value = newValue
})

onMounted(async ()=>{
    
})

//运行评估方案
const handleRunEval = () => {
    runEvalProposal({evalSchemaSig: evalSig.value}).then(res=>{
        if(res.code === 200) {
            message.success('运行成功');
            // 调用子组件的方法,并传递res.data
            EvalRef.value.runReturnResult(res.data)

        }else{
            message.error('运行失败')
        }
    })
}

const handleBack = () =>{  //回退
    emit('goBack');
}

</script>

<style lang="scss">
.assessDetail-container{
    color:#fff !important;
    width: calc(100vw - 170px) !important;
    // padding: 20px 10px;
}
.assessDetail-container .header-container{
    height: 7.5vh;
}
.assessDetail-container .ant-page-header{
    padding: 0 20px 0 0;
    position: relative;
    top: 3vh;
}
.assessDetail-container .ant-page-header .ant-page-header-back-button{
    color: #fff;
}
.assessDetail-container .ant-page-header .ant-page-header-heading-title{
    color: #fff;
}
</style>