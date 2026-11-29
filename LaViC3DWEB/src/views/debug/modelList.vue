<template>
    <div>
        <!-- 参数table -->
        <VardefsTable v-if="type === 'vardefs'" :uplodTableData="TableData" :baseTimestamp="baseTimestamp" :uplotOpen="uplotOpen"/>
        <ActionexecTable v-else-if="type === 'axtionexec'"  :uplodTableData="TableData" :baseTimestamp="baseTimestamp" :uplotOpen="uplotOpen"/>
        <oodasTable v-else-if="type === 'ooda'"  :uplodTableData="TableData" :baseTimestamp="baseTimestamp" :uplotOpen="uplotOpen"/>
    </div>
</template>

<script setup>
import { ref,onMounted,defineProps,toRefs,watch } from "vue" 
import VardefsTable from "./vardefsTable.vue"
import ActionexecTable from "./actionexecTable.vue"
import oodasTable from "./oodasTable.vue"

let props = defineProps({
    uplotOpen: Boolean,  //model是否打开
    type: String,  //表格类型
    uplodTableData: Array, //父组件点击数据
    baseTimestamp: Number, //基础时间
})
//表格类型
let uplotOpen = toRefs(props).uplotOpen
let baseTimestamp = toRefs(props).baseTimestamp
let TableData = ref([])
let type = toRefs(props).type

onMounted(()=>{
    // if(props.TableData.length > 0) {
    //     TableData.value = props.uplodTableData
    // }
    
})

//参数列表数据
watch(()=> props.uplodTableData,(newValue)=>{
    TableData.value = newValue
},{immediate: true})


</script>

<style scoped>

</style>