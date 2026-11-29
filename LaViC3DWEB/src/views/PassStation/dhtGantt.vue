<template>
    <div class="dht-container" style="height: calc(100vh - 200px);width: calc(100vw - 150px)">
        <div style="text-align: right;margin-bottom: 10px;">
            <a-button style="border-radius: 1px;" @click="changeClick('minute')">分钟</a-button>
            <a-button style="border-radius: 1px;" @click="changeClick('hour')">小时</a-button>
            <a-button style="border-radius: 1px;" @click="changeClick('day')">日</a-button>
            <a-button style="border-radius: 1px;" @click="changeClick('month')">月</a-button>
        </div>
        <div id="ganttContainer" style="width: 100%; height: 100%;"></div>
    </div>
</template>

<script setup>
import { ref, onMounted,onUnmounted, reactive,defineProps,watch,toRef, watchEffect } from 'vue';
import 'dhtmlx-gantt';
import 'dhtmlx-gantt/codebase/dhtmlxgantt.css';
import processDataById from '/public/js/rootShow/index.js';
import axios from 'axios'
import {getFlightByParentId, FlightQuery} from '../../utils/cesium.js'


let currentData = new Date('2024-04-16 16:35').getTime();
console.log(currentData)
const tasks = ref([])
const links = ref([]);
const props = defineProps({
    flightArray: {
        type: Array
    },
    flights: {
        type: String
    }
})

// watch(() => props.flightArray, (newValue, oldValue) => {
//     setTimeout(async()=>{
//         if (newValue.length > 0) {
//             // await axios.post('/proxy_StartGaeactor/FlightQuery',
//             let res = await axios.post('/proxy_StartGaeactor/FlightQuery',{
//                         "flightsId": newValue
//                     })
//         if(res.status == 200){
//             updateList(res.data.flightInfos)
//         }
//     }
//     },2000)
    
// }, { deep: true });

// const updateList = (data) =>{
//     data.map(item =>{
//         selectFilght(item)
//     })
// }
// const selectFilght = (data) =>{
//     tasks.value.forEach(item =>{
//         if(item.id == data.flightid){
//             item.data.runway = data.target_runway
//             // item.data.depArrFlag = data.depArrFlag
//             item.data.seat = data.target_parkingpoint
//             // gantt.render();
//         }
//     })
// }

onMounted(() => {
    // load()
    if(props.flights) {
        loadFlights(props.flights)
    }
})
//数据接口加载
const listValue = ref({})
const loadGanttData = async () =>{

    listValue.value = await  processDataById(sessionStorage.getItem('tenantId'),'gantt')

    if(listValue.value) {
        tasks.value = listValue.value.ganttArray
    }else{
        tasks.value = []
    }
    // tasks.value[0] = {
    //           id: 1,
    //           text:"2",
    //           start_date: "2019-01-02 09:30:00",
    //           duration: "2", 
    //         //   data:{
    //         //       PlaneNum:agent.planeNum,
    //         //       PlaneType:agent.planeType,
    //         //       FlightClass:agent.flightClass,
    //         //       FlightLeg:agent.flightLeg,
    //         //       FlightStartPlace:agent.flightStartPlace,
    //         //       FlightEndPlace:agent.flightEndPlace,
    //         //       Seat:agent.seat,
    //         //       Terminal:agent.terminal,
    //         //       Runway:agent.runway,
    //         //   }
            
    //       }

        //   tasks.value = axios.post('/proxy_StartGaeactor/FlightQuery',data).then(res=>{
        //         res.data.data.map(item =>{
        //             const data = {
        //                 data:item.date,
        //                 depArrFlag:item.depArrFlag,
        //                 planeNum:item.planeNum,
        //                 planeType:item.planeType,
        //                 flightClass:item.flightClass,
        //                 flightLeg:item.flightLeg,
        //                 flightStartPlace:item.flightStartPlace,
        //                 flightEndPlace:item.flightEndPlace,
        //                 seat:item.seat,
        //                 terminal:item.terminal,
        //                 runway:item.runway
        //             }
        //             let startTime = new Date("2019-01-02 09:30:00").getTime();
        //             let endTime = new Date("2019-01-02 12:50:00").getTime();

        //             // 计算时间间隔（单位：秒）
        //             const timeDiffInSeconds = (endTime - startTime) / 1000;
        //             return{
        //                 id: item.flightid,
        //                 text: item.filghtNumber,
        //                 start_date: item.planDateTimeTakeOff,
        //                 duration: timeDiffInSeconds,
        //                 data: data

        //             }
        //         })
        //     })
}
//data转换
const load = async () =>{
    await loadGanttData()
    setBarColor()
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

    gantt.config.scale_unit = "hour"; // 设置时间单位为分钟
    gantt.config.scale_height = 50;
    gantt.config.date_scale = "%m-%d %H:%i"; // 设置时间刻度的格式，包括年-月-日 时:分
    gantt.config.xml_date = '%Y-%m-%d %H:%i:%s'; // 格式化日期匹配格式

    // 显示到任务上的文本
    gantt.templates.task_text = function (start, end, task) {
        return "" + "<span style='margin-right:20px; color: #000'>"+ task.text + "</span>" 
    };

    gantt.templates.tooltip_text = function (start, end, task) {
        return `
        <div style='width:300px;'>
            <div style='width: 60%;line-height: 18px;'>航班号：${task.text}</div>
            
            <div style='width: 40%;line-height: 18px;'>开始时间：${task.start_date}</div>
            <div style='width: 60%;line-height: 18px;'>结束时间：${task.end_date}</div>
        </div>
        `;
    };

    gantt.config.columns = [
		{name: "text", label: "Task name", tree: true, width: '*',resize: true},
		{name: "start_date", label: "Start time", align: "center",resize: true},
		{name: "duration", label: "Duration", align: "center",resize: true},
    ]
    
    gantt.clearAll(); //  清除缓存
    gantt.init('ganttContainer')  //初始化
    gantt.parse({
        data: tasks.value,
        links: links.value
    });

    todayMaker()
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

const changeClick = (event) =>{
    switch(event) {
        case 'minute':
            console.log('minute')  
            gantt.config.scale_unit = 'minute';
            gantt.config.date_scale = '%m/%d %H:%i';
            gantt.config.scale_height = 50;
            gantt.config.duration_unit = "minute";
            gantt.render();
            
            break;
        case 'hour':
            gantt.config.scale_unit = 'hour';
            gantt.config.date_scale = '%m/%d %H:00';
            gantt.config.scale_height = 50;
            gantt.config.duration_unit = "hour";
            gantt.render();
            break;
        case 'day':
            console.log('day')
            gantt.config.scale_unit = 'day';
            gantt.config.date_scale = '%m/%d';
            gantt.config.scale_height = 50;
            gantt.config.duration_unit = "hour";
            gantt.render();
            
            break;
        default:
            console.log('month')
            gantt.config.scale_unit = 'week';
            gantt.config.date_scale = '%F';
            gantt.config.scale_height = 50;
            gantt.config.duration_unit = "week";
            gantt.config.duration_step = 1;
            gantt.render();

            break;
    }
}

const loadFlights = async (data)=>{
    let res = await getFlightByParentId({parentId: data})
    if(res.code == 200) {
        res.data.forEach(agent => {
            const start = new Date(agent.planDateTimeTakeOff);
            const end = new Date(agent.planDateTimeLanding);
            const duration = (end - start) / (1000 * 60);
            tasks.value.push({
                id: agent.flightId,
                text: agent.flightNumber,
                start_date: start,
                duration: duration, 
                data: {
                    planeNum: agent.planeNum,
                    planeType: agent.planeType,
                    flightClass: agent.flightClass,
                    flightLeg: agent.flightLeg,
                    flightStartPlace: agent.flightStartPlace,
                    flightEndPlace: agent.flightEndPlace,
                    seat: agent.seat,
                    terminal: agent.terminal,
                    runway: agent.runway,
                    depArrFlag: agent.depArrFlag
                }
            
            });
            
        });
    }
    
    setBarColor()
    // 在此之后，你可以使用tasks和links作为甘特图的数据，并显示在你的应用程序中。
    initGantt()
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