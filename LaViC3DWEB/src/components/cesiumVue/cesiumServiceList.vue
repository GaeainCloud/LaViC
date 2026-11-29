<template>
    <a-table :pagination="false" :dataSource="dataSource" :columns="columns">
        <template v-slot:bodyCell="{ column, record }">
            <template v-if="column.key === 'operation'">
                <a-button v-if="record.State == 'exited'" @click="clickRunService(record)" type="link">启动</a-button>
                <a-button v-else @click="clickRunService(record)" type="link">重启</a-button>
                <a-button @click="getServiceLogs(record)" type="link">检查</a-button>
            </template>
            <template v-if="column.key === 'State'">
                <span style="color: green;"  v-if="record.State === 'running'">运行中</span>
                <span style="color: red;" v-else-if="record.State ===  'exited'">未启动</span>
                <span v-else-if="record.State ===  'none'">无服务</span>
                <span style="color: yellow;" v-else-if="record.State ===  'portMismatch'">端口不一致</span>
                <!-- -if="record.State ===  'pendding'" -->
                <span v-else>准备中</span>
            </template>
        </template>
    </a-table>
    <a-modal v-model:open="showLogs" title="日志信息" width="80%" :footer="null">
        <div ref="logsContainer" style="color: #fff;font-size: 18px; max-height: 400px; overflow-y: auto;" v-html="logsData"></div>
        <div style="text-align: center;margin-top: 20px;">
            <a-button v-if="showLogs && (currentPage - 1) * pageSize < allLogs.length" @click="loadMoreLogs">加载更多</a-button>
            <a-button style="margin-left: 10px;" @click="toggleScroll">{{ scrollButtonText }}</a-button>
        </div>
    </a-modal>
</template>

<script setup>
import { onMounted, ref, watch, watchEffect, defineProps, onBeforeUnmount, provide, defineEmits, toRefs, reactive, computed, nextTick } from "vue";
import { getAllService, startService, getServiceLog } from "../../utils/cesium";
import { CheckSquareOutlined, CloseSquareOutlined } from "@ant-design/icons-vue";
import { useStore } from 'vuex';
import { useRouter } from 'vue-router';
import { message } from "ant-design-vue";

const store = useStore(); // 获取 Vuex store 实例
const prop = defineProps({
    serviceListData: Array
});

const dataSource = toRefs(prop).serviceListData;

const columns = ref([
    {
        title: '服务项名称',
        dataIndex: 'serviceName',
        key: 'serviceName',
        align: "center"
    },
    {
        title: '状态',
        dataIndex: 'State',
        key: 'State',
        align: "center"
    },
    {
        title: '操作',
        dataIndex: 'operation',
        key: 'operation',
        align: "center"
    },
]);

const logsData = ref("");
const showLogs = ref(false);
const pageSize = 100; // 每页显示的条数
let currentPage = 1; // 当前页码
let allLogs = ref([]); // 存储所有日志数据
const logsContainer = ref(null); // 引用日志容器
const isAtBottom = ref(false); // 按钮状态变量

const scrollButtonText = computed(() => isAtBottom.value ? '返回顶部' : '跳转到底部');

onMounted(() => {});

// 获取到服务日志
const getServiceLogs = (record) => {
    getServiceLog({
        serviceName: record.serviceName
    }).then(res => {
        // 清空 logsData 和 allLogs
        logsData.value = "";
        allLogs.value = res.data;
        currentPage = 1; // 重置当前页码
        // 加载第一页数据
        loadMoreLogs();
        showLogs.value = true;
        isAtBottom.value = false; // 重置按钮状态
    });
};

const loadMoreLogs = () => {
    const start = (currentPage - 1) * pageSize;
    const end = currentPage * pageSize;
    const logsToLoad = allLogs.value.slice(start, end);
    logsToLoad.forEach(item => {
        // 初始化颜色
        let color = "white";
        // 检查关键字并设置颜色
        if (item.includes("ERROR")) {
            color = "red";
        } else if (item.includes("Exception")) {
            color = "purple";
        } else if (item.includes("WARN")) {
            color = "yellow";
        } else if (item.includes("INFO") || item.includes("info")) {
            color = "green";
        }
        // 创建 div 并设置内容和颜色
        logsData.value += `<div style="color: ${color};">${item}</div>`;
    });
    currentPage++; // 增加页码
};

// 加载所有日志并滚动到底部
const loadAllLogsAndScrollToBottom = () => {
    logsData.value = ""; // 清空当前日志数据
    allLogs.value.forEach(item => {
        // 初始化颜色
        let color = "white";
        // 检查关键字并设置颜色
        if (item.includes("ERROR")) {
            color = "red";
        } else if (item.includes("Exception")) {
            color = "purple";
        } else if (item.includes("WARN")) {
            color = "yellow";
        } else if (item.includes("INFO") || item.includes("info")) {
            color = "green";
        }
        // 创建 div 并设置内容和颜色
        logsData.value += `<div style="color: ${color};">${item}</div>`;
    });
    // 更新分页状态
    currentPage = Math.ceil(allLogs.value.length / pageSize) + 1;
    // 滚动到底部
    nextTick(() => {
        if (logsContainer.value) {
            logsContainer.value.scrollTop = logsContainer.value.scrollHeight;
        }
    });
};

// 切换滚动状态
const toggleScroll = () => {
    if (isAtBottom.value) {
        // 滚动到顶部
        if (logsContainer.value) {
            logsContainer.value.scrollTop = 0;
        }
    } else {
        // 加载所有日志并滚动到底部
        loadAllLogsAndScrollToBottom();
    }
    isAtBottom.value = !isAtBottom.value;
};

// 点击启动服务
const clickRunService = (record) => {
    message.loading("启动中", 3);
    startService({
        serviceName: record.serviceName
    }).then(res => {
        if (res.code == 200) {
            message.success("启动成功");
            getServiceStatus();
        }
    });
};
</script>

<style>
</style>