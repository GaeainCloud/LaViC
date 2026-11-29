<template>
  <div class="column">
      <div class="column-left">
          <div class="resize-bar"></div>
          <div class="resize-line"></div>
          <div class="resize-save" ref="tableContainer">
            <el-table
            ref="eltable-container"
            :data="Tabledata"
            class="table-container" 
            :columns="columns" 
            highlight-current-row
            @current-change="handleCurrentChange"
            :row-style="{ height: '36px' }"     
            default-expand-all

          >

          <el-table-column type="expand">
              <template #default="props">
                <el-table
                  :data="props.row.children"
                  style="width: 100%"
                  :show-header="false"
                >
                  <el-table-column prop="id" label="ID">
                    <template v-slot:default="scope">
                      <el-tooltip :content="scope.row.id" raw-content >
                        <div style="white-space: nowrap; overflow: hidden; text-overflow: ellipsis;">
                          {{ scope.row.id }}
                        </div>
                      </el-tooltip>
                    </template>
                  </el-table-column>
                  <el-table-column prop="name" label="Name">
                    <template v-slot:default="scope">
                      <el-tooltip :content="scope.row.name" raw-content >
                        <div style="white-space: nowrap; overflow: hidden; text-overflow: ellipsis;">
                          {{ scope.row.name }}
                        </div>
                      </el-tooltip>
                    </template>
                  </el-table-column>
                  <el-table-column prop="start" label="Start">
                    <template v-slot:default="scope">
                      <el-tooltip :content="scope.row.start" raw-content >
                        <div style="white-space: nowrap; overflow: hidden; text-overflow: ellipsis;">
                          {{ scope.row.start }}
                        </div>
                      </el-tooltip>
                    </template>
                  </el-table-column>
                  <el-table-column prop="start" label="duration">
                    <template v-slot:default="scope">
                      <el-tooltip :content="scope.row.duration" raw-content >
                        <div style="white-space: nowrap; overflow: hidden; text-overflow: ellipsis;">
                          {{ scope.row.duration }}
                        </div>
                      </el-tooltip>
                    </template>
                  </el-table-column>
                  <el-table-column prop="end" label="End">
                    <template v-slot:default="scope">
                      <el-tooltip :content="scope.row.end" raw-content >
                        <div style="white-space: nowrap; overflow: hidden; text-overflow: ellipsis;">
                          {{ scope.row.end }}
                        </div>
                      </el-tooltip>
                    </template>
                  </el-table-column>
                  <!-- 添加其他列 -->
                  
                </el-table>
              </template>
            </el-table-column>

          <el-table-column prop="id" label="实例名" >
            <template v-slot:default="scope">
              <el-tooltip :content="scope.row.id" raw-content >
                <div style="white-space: nowrap; overflow: hidden; text-overflow: ellipsis;">
                  {{ scope.row.id }}
                </div>
              </el-tooltip>
            </template>
          </el-table-column>
          <el-table-column prop="name" label="任务名称">
            <template v-slot:default="scope">
              <el-tooltip :content="scope.row.name" raw-content >
                <div style="white-space: nowrap; overflow: hidden; text-overflow: ellipsis;">
                  {{ scope.row.name }}
                </div>
              </el-tooltip>
            </template>
          </el-table-column>
          <el-table-column prop="start" label="起始时间">
            <template v-slot:default="scope">
              <el-tooltip :content="scope.row.startHover" raw-content >
                <div style="white-space: nowrap; overflow: hidden; text-overflow: ellipsis;">
                  {{ scope.row.start }}
                </div>
              </el-tooltip>
            </template>
          </el-table-column>
          <el-table-column prop="duration" label="持续时间(秒)" width="120">
            <template v-slot:default="scope">
              <el-tooltip :content="scope.row.duration" raw-content >
                <div style="white-space: nowrap; overflow: hidden; text-overflow: ellipsis;">
                  {{ scope.row.duration }}
                </div>
              </el-tooltip>
            </template>
          </el-table-column>
          <el-table-column prop="end" label="终止时间">
            <template v-slot:default="scope">
              <el-tooltip :content="scope.row.endHover" raw-content >
                <div style="white-space: nowrap; overflow: hidden; text-overflow: ellipsis;">
                  {{ scope.row.end }}
                </div>
              </el-tooltip>
            </template>
          </el-table-column>
        </el-table>
          </div>                                            
      </div>
      <div class="column-right">
        <svg id="gantt"  ref="ganttContainer" style="height: 100%;"></svg>
      </div>
  </div>
</template>

<script setup>
import { ref,onMounted, nextTick,defineEmits,defineProps,watch } from "vue"
import {runSimulation,getAgentPatternById,getAllAgentPattern,updateAgentPattern,EventsPageQuery } from '../../utils/cesium.js'
import Gantt from 'frappe-gantt'
import {message} from 'ant-design-vue'
import axios from 'axios'
import { useStore } from 'vuex'

const current = ref(2);
const currentTime = ref(new Date());
let gantt
let ganttContainer = ref(null)
let tableContainer = ref(null)
const store = useStore()
let simulatId = ref('')
const props = defineProps({
  simulatId: String
});



// const emits = defineEmits(['TableGantt'])

//时间转换
let formatter = new Intl.DateTimeFormat('zh-CN', {
  year: 'numeric',
  month: '2-digit',
  day: '2-digit',
  hour: '2-digit',
  minute: '2-digit',
  second: '2-digit',
  hour12: false
});

const columns = ref([
  {
    label: '实例名',
    prop: 'id',
  },
  {
    label: '任务名称',
    prop: 'name',
  },
  {
    label: '起始时间',
    prop: 'start',
  },
  {
    label: '持续时间(秒)',
    prop: 'duration',
  },
  {
    label: '终止时间',
    prop: 'end',
  },
])

const Tabledata = ref([]);

const tasks = ref([])

const ganttData = ref([])

let now = new Date();
let today = new Date(now.getFullYear(), now.getMonth(), now.getDate());
const dataToTable = (data) => {
  data.value.forEach(dataItem => {
    let timeEvents = dataItem.timeEvents;

    let start =''
    let end = ''

    // 计算 start 和 end
    start = Math.max(...timeEvents.map(event => Number(event.timeEventStart) ));

    end = Math.min(...timeEvents.map(event => Number(event.timeEventEnd) ));

    // 转换为日期
    start = new Date(start);
    end = new Date(end);

    // 添加主任务
    tasks.value.push({
      id: dataItem.timeEventAgentId,
      name: dataItem.timeEventAgentId,
      // start: start,
      // end: end,
      progress: 20,
    });

    // 添加子任务
    timeEvents.forEach(event => {
      let start = new Date(Number(event.timeEventStart))
      let end = new Date(Number(event.timeEventEnd))
      tasks.value.push({
        id: event.timeEventId,
        name: event.timeEventName,
        start: start,
        end: end,
        progress: 20,
        dependencies: dataItem.timeEventAgentId,
      });
    });
  });

  Tabledata.value = data.value.map(dataItem => {
    let children = dataItem.timeEvents.map(event => {

    let startFormatted = formatter.format(event.timeEventStart);
    let startHover = startFormatted;
   

    //终止时间
    let endFormatted = formatter.format(event.timeEventEnd);
    let endHover = startFormatted;

    let startEventDate = new Date(formatter.format(event.timeEventStart));
    let endEventDate = new Date(formatter.format(event.timeEventEnd));

    if (startEventDate.getFullYear() === today.getFullYear() && startEventDate.getMonth() === today.getMonth() && startEventDate.getDate() === today.getDate()) {
      // 如果 start 是当前的年月日，start 的值为时分秒
      startFormatted = startFormatted.split(' ')[1];
    }
    if (endEventDate.getFullYear() === today.getFullYear() && endEventDate.getMonth() === today.getMonth() && endEventDate.getDate() === today.getDate()) {
      // 如果 end 是当前的年月日，end 的值为时分秒
      endFormatted = endFormatted.split(' ')[1];
    }

    return {
      id: event.timeEventId,
      name: event.timeEventName,
      start: startFormatted,
      startHover: startHover, // 鼠标悬停时显示的时间
      end: endFormatted,
      duration: (event.timeEventEnd - event.timeEventStart) / 1000,
      endHover: endHover, // 鼠标悬停时显示的时间
    };
  });



    let timeEvents = dataItem.timeEvents;

    let start = ''
    let end = ''
    // 计算 start 和 end
    start = Math.min(...timeEvents.map(event => Number(event.timeEventStart) / 1000));
    end = Math.max(...timeEvents.map(event => Number(event.timeEventEnd) / 1000));

    // 转换为日期
    start = new Date(start * 1000);
    end = new Date(end * 1000);

    let startFormatted = formatter.format(start);
    //终止时间
    let endFormatted = formatter.format(end);

    let startEventDate = new Date(formatter.format(start));
    let endEventDate = new Date(formatter.format(end));

    if (startEventDate.getFullYear() === today.getFullYear() && startEventDate.getMonth() === today.getMonth() && startEventDate.getDate() === today.getDate()) {
      // 如果 start 是当前的年月日，start 的值为时分秒
      startFormatted = startFormatted.split(' ')[1];
    }
    if (endEventDate.getFullYear() === today.getFullYear() && endEventDate.getMonth() === today.getMonth() && endEventDate.getDate() === today.getDate()) {
      // 如果 end 是当前的年月日，end 的值为时分秒
      endFormatted = endFormatted.split(' ')[1];
    }

    return {
      id: dataItem.timeEventAgentId,
      timeEventAgentId: dataItem.timeEventAgentId,
      timeEventAgentInfo: dataItem.timeEventAgentInfo,
      timeEvents: dataItem.timeEvents,
      // start: startFormatted,
      // startHover: formatter.format(start),
      // end: endFormatted,
      // endHover: formatter.format(end),
      // duration: (end - start) / 1000,
      children: children

    };
  });
}

onMounted(() => {
  setTimeout(()=>{
    load()
  },100)
});
 let timelinesArray = ref([]);
//simulateid想定数据
const simulatIdData = async (data) => {
  const res = await runSimulation({ key: data });
  if (res.code === 200) {
    const promises = res.data.map(item => {
      let patternKey = item.patternKey;
      return getAgentPatternById({id: patternKey}).then(res => {
        if (res.code === 200) {
          timelinesArray.value = res.data.timelines;
          for (const iterator of timelinesArray.value) {
            ganttData.value.push(iterator)
          }
        }
      });
    });
    await Promise.all(promises);
  }
  dataToTable(ganttData);
}

const ganttCurrent = () =>{
  gantt = new Gantt("#gantt", tasks.value, {
    header_height: 50,
    column_width: 30,
    step: 1,
    view_modes: ['Quarter Day', 'Half Day', 'Day', 'Week', 'Month'],
    bar_height: 20,
    bar_corner_radius: 3,
    arrow_curve: 5,
    padding: 18,
    view_mode: 'Quarter Day',
    date_format: 'YYYY-MM-DD HH:mm',
    language: 'en',
    on_progress_change: function (task, progress) {
      handleViewChange(task, progress);
	},
    custom_popup_html: function (task) {
      return `
      <div class="details-container" onchange="handleDivClick('${task.id}','${task.dependencies}', document.getElementById('endButton').value)">
        <div class="details-time">
          <p>开始时间:${formatter.format(task.start)}</p>
           <p>结束时间:${formatter.format(task.end)}</p>
        </div>
        分钟：<select id="endButton" style="width: 100px;background:rgba(0,0,0,0.3);color: rgba(255,255,255,0.7)">
          <option value="1" style="background: rgba(0,0,0,0.2);">+1</option>
          <option value="3" style="background: rgba(0,0,0,0.2);">+3</option>
          <option value="5" style="background: rgba(0,0,0,0.2);">+5</option>
          <option value="10" style="background: rgba(0,0,0,0.2);">+10</option>
          <option value="15" style="background: rgba(0,0,0,0.2);">+15</option>
          <option value="30" style="background: rgba(0,0,0,0.2);">+30</option>
          <option value="60" style="background: rgba(0,0,0,0.2);">+60</option>
        </select>
      </div>
        `;}
    });
}



const load = async () =>{
  if (props.simulatId) {
    await simulatIdData(props.simulatId)
  }else{
    await EventsPageQuery({
        "pageNum": 0,
        "eventPrePage": 0,
        "recordSig": store.getters.getCurrentRecordSigMap?.[props.simulatId] || ''
      }).then((res) => {
        if (res.code === 200) {
          let eventData = JSON.parse(res.data)
          ganttData.value = eventData.timelines   //获取数据
          dataToTable(ganttData)
          // total.value = res.data.timelines.length  //获取总数
          // 使用 generatePageSizeOptions 函数来设置 pageSizeOptions
          // pageSizeOptions.value = generatePageSizeOptions(total.value);
        }
    })
  }

  //加载gantt
    ganttCurrent()
    
  let svg = document.querySelector('#gantt svg');
  if (svg) {
    svg.style.height = `${tasks.value.length * 37}px`; 
  }

  //gantt滚动
  const elements = document.querySelectorAll('.gantt-container');
    elements.forEach(element => {
    element.addEventListener('scroll', () => {
      tableContainer.value.scrollTop = element.scrollTop;
    });
  });
  //table滚动
  const elementT = document.querySelectorAll('.resize-save');
    elementT.forEach(aa => {
      aa.addEventListener('scroll', () => {
        elements.forEach(element => {
          element.scrollTop = aa.scrollTop;// 设置滚动位置
        });
      });
  });
}

//点击显示对应的甘特条
const handleCurrentChange = (data) => {
  if (data.id !== -1) {
    const taskElement = ganttContainer.value.querySelector(`.bar-wrapper[data-id="${data.id}"]`);
    if (taskElement) {
      taskElement.scrollIntoView();
    }
  }else{
    message.error('没有找到对应的任务')
}
}

//拖动手柄改变值
const handleViewChange = () =>{
  // let itemStart = Math.floor(start.getTime());
  // let itemEnd = Math.floor(end.getTime());
}

window.handleDivClick = function (taskId,id, selectedValue) {
  let timestamp = selectedValue * 60 * 1000;

  let current = ref({})

  let timeEventsCurrent = ref({})
  for (let item of Tabledata.value) {
    if (item.timeEventAgentId === id) {
      for (let event of item.timeEvents) {
        if (event.timeEventId === taskId) {
          event.timeEventStart = (parseInt(event.timeEventStart) + timestamp).toString();
          event.timeEventEnd = (parseInt(event.timeEventEnd) + timestamp).toString();
          current.value.start = event.timeEventStart
          current.value.end = event.timeEventEnd
          timeEventsCurrent.value = item
          // let Tabledata = {id:event.timeEventId, start:event.timeEventStart, end:event.timeEventEnd}
          // emits('TableGantt', Tabledata)
          break;
        }
      }
    }
  }

  dataToTable(Tabledata)
  getAgentTimeEventAgentId(id,timeEventsCurrent)


  // innerHTML: "\n        <p>开始时间:2024/01/30 13:52:32</p>\n        <p>结束时间:2024/01/30 13:53:52</p>\n        分钟：<select id=\"endButton\" style=\"width: 100px;background:rgba(0,0,0,0.3);color: rgba(255,255,255,0.7)\">\n          <option value=\"1\" style=\"background: rgba(0,0,0,0.2);\">+1</option>\n          <option value=\"3\" style=\"background: rgba(0,0,0,0.2);\">+3</option>\n          <option value=\"5\" style=\"background: rgba(0,0,0,0.2);\">+5</option>\n          <option value=\"10\" style=\"background: rgba(0,0,0,0.2);\">+10</option>\n          <option value=\"15\" style=\"background: rgba(0,0,0,0.2);\">+15</option>\n          <option value=\"30\" style=\"background: rgba(0,0,0,0.2);\">+30</option>\n          <option value=\"60\" style=\"background: rgba(0,0,0,0.2);\">+60</option>\n        </select>\n      "
 // innerText: "开始时间:2024/01/30 13:52:32\n\n结束时间:2024/01/30 13:53:52\n\n分钟：\n+1\n+3\n+5\n+10\n+15\n+30\n+60"

  let elements =  document.getElementsByClassName('details-time');
    if (elements.length > 0) {
      Array.from(elements).forEach(element => {
        // 如果是输入元素，可以修改 value
        if (element.value !== undefined) {
          element.value = '新的值';
        }
        else {
          element.innerText = `开始时间:${formatter.format(current.value.start)}\n\n结束时间:${formatter.format(current.value.end)}\n\n`;
        }
      });
    } else {
      console.log('没有找到任何元素');
    }

};


const getAgentTimeEventAgentId = (id, timeEventsCurrent) => {
  getAllAgentPattern().then(res => {
    if (res.code == 200) {
      res.data.forEach(item => {
        item.timelines.forEach(timeline => {
          if (timeline.timeEventAgentId === id) {
            timeline = timeEventsCurrent.value;
            updateAgentPatternById(item)
          }
        });
      });
      // console.log(res.data);
    }
  });
}


const updateAgentPatternById = (data) =>{
  updateAgentPattern(data).then(res=>{
    if (res.code == 200) {
      message.success('修改成功')
    }
  })
}

</script>

<style>
.column {
  overflow: hidden;
}
.column .column-left {
  height: 50vh;
  /* background-color: #fff; */
  position: relative;
  float: left;
}
.column .column-right {
  height: 50vh;
  /* background-color: #eee; */
  box-sizing: border-box;
  overflow: hidden;
}
.column .resize-save {
  position: absolute;
  top: 0; right: 5px; bottom: 0; left: 0;
  overflow-x: hidden;
}
.column .resize-bar {
  width: 200px; height: inherit;
  resize: horizontal;
  cursor: ew-resize; 
  opacity: 0;
  overflow: scroll;
}
/* 拖拽线 */
.column .resize-line {
  position: absolute;
  right: 0; top: 0; bottom: 0;
  border-right: 1px solid #eee;
  border-left: 1px solid #bbb;
  pointer-events: none;
}
.column .resize-bar:hover ~ .resize-line,
.column .resize-bar:active ~ .resize-line {
  border-left: 1px dashed skyblue;
}
.column .resize-bar::-webkit-scrollbar {
  width: 200px; height: inherit;
}

/* Firefox只有下面一小块区域可以拉伸 */
@supports (-moz-user-select: none) {
  .resize-bar:hover ~ .resize-line,
  .resize-bar:active ~ .resize-line {
      border-left: 1px solid #bbb;
  }
  .resize-bar:hover ~ .resize-line::after,
  .resize-bar:active ~ .resize-line::after {
      content: '';
      position: absolute;
      width: 16px; height: 16px;
      bottom: 0; right: -8px;
      /* background: url(./resize.svg); */
      background-size: 100% 100%;
  }
}

.column .el-table thead tr {
  background-color: var(--el-table-tr-bg-color);
  height: 60px !important;
}

.column .el-table {
  --el-table-border-color: rgba(255,255,255,0.5) !important;
  --el-table-border: 1px solid var(--el-table-border-color);
  --el-table-text-color: #fff !important;
  --el-table-header-text-color: #fff !important;
  --el-table-row-hover-bg-color: var(--el-fill-color-light);
  --el-table-current-row-bg-color: var(--el-color-primary-light-9);
  --el-table-header-bg-color: rgba(0,0,0,0.1) !important;
  --el-table-fixed-box-shadow: var(--el-box-shadow-light);
  --el-table-bg-color: rgba(0,0,0,0.2) !important;
  --el-table-tr-bg-color: rgba(0,0,0,0.2) !important;
  --el-table-expanded-cell-bg-color: rgba(0,0,0,0.3) !important;
  --el-table-fixed-left-column: inset 10px 0 10px -10px rgba(0, 0, 0, 0.15);
  --el-table-fixed-right-column: inset -10px 0 10px -10px rgba(0, 0, 0, 0.15);
  --el-table-index: var(--el-index-normal);
}
.column .el-table--enable-row-hover .el-table__body tr:hover>td.el-table__cell {
    background-color: rgba(0,0,0,0.2) !important;
}
.column .el-table__body tr.current-row>td.el-table__cell {
    background-color: rgba(0,0,0,0.3) !important;
}
.column .el-table .el-table__cell {
    padding: 0px 0 !important;
    min-width: 0;
    box-sizing: border-box;
    text-overflow: ellipsis;
    vertical-align: middle;
    position: relative;
    text-align: left;
    z-index: var(--el-table-index);
}
.column .gantt .grid-row{
  fill: rgba(0, 0, 0, 0.3) !important;
}
.column .gantt .bar-label.big{
  fill: #fff !important;
}
.column .gantt .grid-header {
    fill: rgba(0,0,0,0.3) !important;
    stroke: #fff !important;
    stroke-width: 1.4 !important;
}
.column .gantt .upper-text {
    fill: #fff !important;
}
.column .gantt .lower-text {
    fill: #fff !important;
}
.gantt-container {
    height: 100%;
}
.column .gantt-container::-webkit-scrollbar {
  width: 5px;
  height: 5px;
}
.column .gantt-container::-webkit-scrollbar-thumb {
  background: rgba(255, 255, 255, 0.6);
}
.column .gantt-container::-webkit-scrollbar-track {
  background: rgba(0, 0, 0, 0.8);
}
.column .gantt .bar-wrapper.active .bar-progress {
    fill: #ccc !important;
}
.column .gantt .bar-wrapper.active .bar-progress {
    fill: #ccc !important;
}
.column .gantt .bar-progress {
    fill: #ccc !important;
}
.column .gantt-container .popup-wrapper .title {
    border-bottom: 3px solid #ccc;
}
.column .gantt .bar-wrapper.active .bar {
    fill: #ccc !important;
}
.details-container{
  width: 200px;
  padding: 20px
}
.column .el-table__row{
  height: 37.5px !important;
}
.column .gantt {
  height: auto !important;
}
.column .gantt .bar-invalid ~ .bar-label {
    fill: #B9D3EE !important;
}

</style>