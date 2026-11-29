<template>
    <div class="dht-container" style="height: 100%;width:100%;">
        <div id="ganttContainer" style="width: 100%; height: 100%;"></div>
    </div>
</template>

<script setup>
import { ref, onMounted,onUnmounted, reactive,defineProps,watch,toRefs, watchEffect } from 'vue';
import 'dhtmlx-gantt';
import 'dhtmlx-gantt/codebase/dhtmlxgantt.css';
import processDataById from '/public/js/rootShow/index.js';
import axios from 'axios'


let currentData = new Date('2024-04-16 16:35').getTime();
// console.log(currentData)
const startDate = new Date(); // 从当前日期开始
startDate.setHours(startDate.getHours() - 24); // 减去一天
// "CJ" 
const tasks = ref([
    {
        id: 1,
        text: `空间确认`,
        start_date: new Date(startDate.getTime() + 1 * 60  * 1000), // 每个任务相隔一小时
        duration: 2, // 持续时间2小时
        status: "SX", // 交替状态
    },
    {
        id: 2,
        text: `1次警告`,
        start_date: new Date(startDate.getTime() + 2 * 60 *  1000), // 每个任务相隔一小时
        duration: 2, // 持续时间2小时
        status: "CJ", // 交替状态
    },
    {
        id: 3,
        text: `“密集阵”近放炮启动/防空系统戒备`,
        start_date: new Date(startDate.getTime() + 3 * 60 *  1000), // 每个任务相隔一小时
        duration: 5, // 持续时间2小时
        status: "CJ", // 交替状态
    },
    {
        id: 4,
        text: `2次警告`,
        start_date: new Date(startDate.getTime() + 4 * 60 *  1000), // 每个任务相隔一小时
        duration: 2, // 持续时间2小时
        status: "CJ", // 交替状态
    },
    {
        id: 5,
        text: `人员隐蔽警报`,
        start_date: new Date(startDate.getTime() + 4 * 60 *  1000), // 每个任务相隔一小时
        duration: 2, // 持续时间2小时
        status: "CJ", // 交替状态
    },
    {
        id: 5,
        text: `电子战启动`,
        start_date: new Date(startDate.getTime() + 4 * 60 *  1000), // 每个任务相隔一小时
        duration: 2, // 持续时间2小时
        status: "CJ", // 交替状态
    },
    {
        id: 6,
        text: `3次警告`,
        start_date: new Date(startDate.getTime() + 4 * 60 *  1000), // 每个任务相隔一小时
        duration: 2, // 持续时间2小时
        status: "CJ", // 交替状态
    },
    {
        id: 7,
        text: `照射器跟踪`,
        start_date: new Date(startDate.getTime() + 4 * 60 *  1000), // 每个任务相隔一小时
        duration: 2, // 持续时间2小时
        status: "CJ", // 交替状态
    },
    {
        id: 8,
        text: `请示指挥官`,
        start_date: new Date(startDate.getTime() + 4 * 60 *  1000), // 每个任务相隔一小时
        duration: 2, // 持续时间2小时
        status: "CJ", // 交替状态
    },
    {
        id: 9,
        text: `防空导弹指挥`,
        start_date: new Date(startDate.getTime() + 4 * 60 *  1000), // 每个任务相隔一小时
        duration: 2, // 持续时间2小时
        status: "CJ", // 交替状态
    },
    {
        id: 10,
        text: `释放诱饵`,
        start_date: new Date(startDate.getTime() + 4 * 60 *  1000), // 每个任务相隔一小时
        duration: 2, // 持续时间2小时
        status: "CJ", // 交替状态
    },
    {
        id: 11,
        text: `曳光弹射击/警告射击`,
        start_date: new Date(startDate.getTime() + 4 * 60 *  1000), // 每个任务相隔一小时
        duration: 2, // 持续时间2小时
        status: "CJ", // 交替状态
    },
])
const links = ref([]);
const props = defineProps({
    agentInsData: {
        type: Object
    },
})
let agentInsData = toRefs(props).agentInsData

const updateList = (data) =>{
    data.map(item =>{
        selectFilght(item)
    })
}
const selectFilght = (data) =>{
    tasks.value.forEach(item =>{
        if(item.id == data.flightid) {
            item.data.runway = data.target_runway
            item.data.seat = data.target_parkingpoint
        }
    })
}

onMounted(() => {
    load()
})


// 假数据生成函数
const generateMockTasks = () => {
    const mockTasks = [];
    const startDate = new Date(); // 从当前日期开始
    startDate.setHours(startDate.getHours() - 24); // 减去一天

    for (let i = 1; i <= 10; i++) { // 生成10个任务
        const task = {
            id: i,
            text: `空间确认`,
            start_date: new Date(startDate.getTime() + i * 60 * 60 * 1000), // 每个任务相隔一小时
            duration: 2, // 持续时间2小时
            status: i % 2 === 0 ? "CJ" : "SX", // 交替状态
        };
        mockTasks.push(task);
    }
    return mockTasks;
};

//数据接口加载
const listValue = ref({})
//获取到实例下条令，并把数据加载到甘特图中
const loadGanttData = async () =>{
    listValue.value = await  processDataById(sessionStorage.getItem('tenantId'),'gantt')

    
}


//data转换
const load = async () =>{
    // await loadGanttData()
  setBarColor()
//   tasks.value = generateMockTasks();
// 在此之后，你可以使用tasks和links作为甘特图的数据，并显示在你的应用程序中。
    initGantt()
}
//gantt配置
const initGantt = () => {
    gantt.config.grid_width = 300
    gantt.config.add_column = false //添加符号
    //时间轴图表中，如果不设置，只有行边框，区分上下的任务，设置之后带有列的边框，整个时间轴变成格子状。
    gantt.config.autofit = false
    gantt.i18n.setLocale('cn'); // 汉化-默认是英文
    gantt.plugins({
        tooltip: true, // 启用tooltip悬浮框
        marker: true, // 时间标记
        // drag_timeline: true, // 拖动图
    });

    gantt.config.row_height = 60
    gantt.config.bar_height = 34
    gantt.config.show_progress = false; //隐藏进度拖动按钮
    gantt.config.fit_tasks = true //自动延长时间刻度，以适应所有显示的任务
    gantt.config.auto_types = true //将包含子任务的任务转换为项目，将没有子任务的项目转换回任务
    gantt.config.readonly = true //是否只读
    gantt.i18n.setLocale('cn') //设置语言
    gantt.config.duration_unit = "minute";//持续时间单位

    gantt.config.scale_unit = "minute"; // 设置时间单位为分钟
    gantt.config.scale_height = 50;
    gantt.config.date_scale = "%m-%d %H:%i"; // 设置时间刻度的格式，包括年-月-日 时:分
    gantt.config.xml_date = '%Y-%m-%d %H:%i:%s'; // 格式化日期匹配格式
    // 显示到任务上的文本
    gantt.templates.task_text = function (start, end, task) {
        return "" + "<span style='margin-right:20px; color: #000'>"+ task.text + "</span>" 
    };
    // gantt.templates.tooltip_text = function (start, end, task) {
    //     return `
    //     <div style='width:300px;'>
    //         <div style='width: 60%;line-height: 18px;'>航班号：${task.text}</div>
    //         <div style='width: 40%;line-height: 18px;'>开始时间：${task.start_date}</div>
    //         <div style='width: 60%;line-height: 18px;'>结束时间：${task.end_date}</div>
    //     </div>
    //     `;
    // };
    gantt.config.columns = [
		{name: "text", label: "Task name", tree: true, width: '*',resize: true},
		{name: "start_date", label: "Start time", align: "center",resize: true},
		{name: "duration", label: "Duration", align: "center",resize: true},
    ]
    //是否显示左侧树表格
    gantt.config.show_grid = false;
    
    gantt.clearAll(); //  清除缓存
    gantt.init('ganttContainer')  //初始化
    gantt.parse({
        data: tasks.value,
        links: links.value
    });

    // todayMaker()
}
//当前时间
const todayMaker = ()=> {
    let date_to_str = gantt.date.date_to_str('%Y/%m/%d');
    let today = new Date();
    gantt.addMarker({
        start_date: today,
        css: 'today',
        text: '今天',
        title: "今天: " + date_to_str(today)
    });
}

function setBarColor () {
    tasks.value.map(v => {
        let newObj = {};
        if (v.status === "CJ") {
        newObj = Object.assign(v, {
            'color': '#fff'
        });
        } else if (v.status === "SX") {
        newObj = Object.assign(v, {
            'color': '#fff'
        });
        } else if (v.status === "KG") {
        newObj = Object.assign(v, {
            'color': '#fff'
        });
        } else {
        // 暂停
        newObj = Object.assign(v, {
            'color': '#fff'
        });
        }
        return newObj;
    });
}

</script>

<style>
.gantt_grid_scale, .gantt_task_scale, .gantt_task_vscroll{
    background-color: rgba(0,0,0,0.4) !important; 
    font-family: Arial
}
.gantt_container, .gantt_tooltip {
    background-color: rgba(0,0,0,0.4) !important;
}
.gantt_task_cell {
    border-right: 1px solid #fff !important;
}
.gantt_row, .gantt_task_row {
    border-bottom: 1px solid #fff !important;
    background-color: rgba(0, 0, 0, 0) !important;
}
.gantt_row.odd, .gantt_task_row.odd {
    background-color: rgba(0, 0, 0, 0) !important;
}
.gantt_grid_data .gantt_cell {
    color: #fff !important;
}
.gantt_task .gantt_task_scale .gantt_scale_cell {
    color: #fff !important;
}
.gantt_grid_scale .gantt_grid_head_cell {
    color: #fff !important;
}
.gantt_tooltip{
    z-index: 9999;
    color: #fff;
}

</style>