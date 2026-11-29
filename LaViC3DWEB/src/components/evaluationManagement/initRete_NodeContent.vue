<template>
  <Button @pointerdown.stop="" @click="data.onClick" @dblclick.stop="">编辑</Button>
  
</template>

<script setup>

import { onMounted, ref,toRefs } from 'vue'
import { Button } from "ant-design-vue";
import { message, Modal } from 'ant-design-vue';

const props = defineProps({
    data: null
});

let data = toRefs(props).data;
onMounted(() => {

})

</script>

<style>

</style>