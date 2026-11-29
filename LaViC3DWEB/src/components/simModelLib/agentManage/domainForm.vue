<template>
  <div class="domain">
    
  </div>
</template>

<script setup>
import { ref,onMounted,reactive,defineEmits,defineProps,watch,provide,defineExpose,nextTick,toRefs } from "vue"
import { useI18n } from "vue-i18n";
import deepCopy from '/public/js/deepCopy.js';//深拷贝
import { message,Modal } from 'ant-design-vue';

const { t } = useI18n();

const props = defineProps({
    domainConfig: {
        type: Object,
        default: () => {}
    },
});
let domainConfig = toRefs(props).domainConfig

</script>

<style lang="scss">

</style>
