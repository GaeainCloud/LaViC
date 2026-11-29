<template>
    <div>

    </div>
</template>

<script setup>
import { ref,onMounted } from "vue" 
import '/public/js/web_rtc/dataChannel.js'

const isDataChannelOpen = ref(false);
const receivedMessages = ref([]);

onMounted(()=>{
    // 这里可以考虑添加一些额外逻辑，比如与信令服务器交互获取对端SDP信息的具体操作等
    // 假设已经获取到了对端SDP信息，存储在remoteSDP变量中（实际项目中需完善此部分逻辑）
    const remoteSDP = {}; 
    // 由于在main.js中已经对WebRTC相关操作进行了整合，这里主要是对后续数据接收后的处理以及状态更新等
    // 可以通过合适的方式监听数据通道接收消息的事件，来更新组件内的数据和状态
    const onDataReceived = (event) => {
        console.log('Received data in component:', event.data);
        receivedMessages.value.push(event.data);
    };
    // 模拟将onDataReceived函数传递给main.js中相应的数据通道的onmessage处理逻辑（实际可能需要更合理的方式来关联）
    window.onDataReceived = onDataReceived;
})

</script>

<style scoped>

</style>