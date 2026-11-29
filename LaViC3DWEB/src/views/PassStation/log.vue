<template>
    <a-button @click="handleDownload" style="margin-bottom: 10px;">下载</a-button>
    <div style="overflow-x: auto;height: 80%;width: 50vw;;">
        <div v-for="(item,index) in data" style="color: #fff;">
            {{item}}
        </div>
    </div>
</template>

<script setup>
import { ref, onMounted, toRefs } from "vue" 
// import {Gaea90} from '/public/js/config/index.js'
const data = ref([
// {"flight":"[计划停机位：P306 计划跑道：1 使用停机位：P306 使用跑道：1 航班计划：[计划日期：20190102 航班号：AQ1027 起降标识：出发 机号：B1553 机型：73H 航班分类：国内 始发地：ZGGG 到达地：ZUGY 计划起飞：2019-01-02 06:05:00 计划落地：2019-01-02 07:50:00 机位：306 航站楼：T1 跑道：01]]","reson":"","timestamp":"2024-04-23 17:17:20","title":"仿真出港航班： "}
]);

onMounted(()=>{
    WebSocketTest(window.Gaea90)
    // WebSocketTest(window.GaeaFKFD)
})

function WebSocketTest (url) {
    if ("WebSocket" in window) {
        // 获取token
        const token = sessionStorage.getItem('token');
        let protocols = null;
        if (token) {
            protocols = ['admin-token', token];
        }

        // 打开一个 web socket
        var ws = protocols ? new WebSocket(url, protocols) : new WebSocket(url);
        ws.binaryType = 'arraybuffer';
        ws.onopen = function ()
        {
        // alert("连接已建立");
        ws.send("hello");
        };

        ws.onmessage = function (ev) {
            var received_msg = ev.data;
            // console.log("received websocket message: " + received_msg);
            data.value.push(received_msg);
        };

        ws.onclose = function () {
            // alert("连接已关闭");
        };
    }else{
        // alert("您的浏览器不支持 WebSocket!");
    }
}
/**
 * 1.接口数据
 *  2.数据存储data
 * 3.txt导出
 */

const download = () =>{
    // 将数组中的每个元素拼接成一个字符串，每个元素之间用换行符分隔
    const dataString = data.value.join('\n');

    // 创建一个Blob对象
    const blob = new Blob([dataString], { type: 'text/plain' });

    // 生成一个临时的URL
    const url = window.URL.createObjectURL(blob);

    // 创建一个下载链接
    const link = document.createElement('a');
    link.href = url;
    link.download = 'data.txt';

    // 将链接添加到页面中并模拟点击下载
    document.body.appendChild(link);
    link.click();

    // 释放URL对象
    window.URL.revokeObjectURL(url);
}

const { download: handleDownload } = toRefs({ download });
</script>

<style scoped>

</style>
