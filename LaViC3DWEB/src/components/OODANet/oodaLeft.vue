<template>
    <div class="oodarunList" v-if="runExampleListData.length > 0">
        <!-- <runExampleList ></runExampleList> -->
    </div>
</template>

<script setup>
import { ref, onMounted, nextTick, onUnmounted } from 'vue';
import runExampleList from "../runExampleList.vue";




</script>

<style>
.oodarunList{
    overflow-y: auto;
    height: 50vh;
    padding-top:20px;
}
.oodarunList .ant-tree{
    background: linear-gradient(to right, rgba(0,0,0,0.3) 0%, rgba(0,0,0,0) 60%);
    margin-left: -10px;
    color: #fff;
}
.oodarunList .ant-tree .ant-tree-node-content-wrapper.ant-tree-node-selected, .ant-tree .ant-tree-checkbox+span.ant-tree-node-selected{
    background-color: rgba(255,255,255,0.3);
}
.oodarunList .ant-dropdown .ant-dropdown-menu, .ant-dropdown-menu-submenu .ant-dropdown-menu{
    background-color: rgba(0,0,0,0.5);
}
.oodarunList .ant-btn-link:not(:disabled):hover{
    background-color: rgba(255,255,255,0.3);
}
</style>