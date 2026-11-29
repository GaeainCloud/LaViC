import axios from 'axios';
import {getAllFlight} from '../../../src/utils/flight.js';
import { useStore } from 'vuex';
const store = useStore(); // 获取 Vuex store 实例
let tasks = [];
let n = 1

// 定义一个函数来加载 Gantt 数据
async function loadGanttData03() {
  try {
    let simId = store.getters.getopenScenarios
    // load(current.value,pageSizeRef.value,resStep.data.content[0].simulationSig)
    await Flight(simId)
    return tasks

  } catch (error) {
    console.error('Error fetching Gantt data:', error);
    return []; // 返回空数组表示获取数据失败
  }
}

 async function Flight (simulationSig){
  await getAllFlight(simulationSig).then(async res=>{
    if (res.code === 200) {
      res.data.forEach(agent => {
      // 创建父任务（timeEventAgentId）
          // const parentId = n++;

          // const start = new Date(parseInt(agent.PlanDateTimeTakeOff_timestamp));
          // const end = new Date(parseInt(agent.PlanDateTimeLanding_timestamp));
          // const duration = (end - start) / (1000 * 60); // 转换为小时
          const start = new Date(agent.planDateTimeTakeOff);
          const end = new Date(agent.planDateTimeLanding);
          const duration = (end - start) / (1000 * 60);
          tasks.push({
              id: agent.flightId,
              text:agent.flightNumber,
              start_date: start,
              duration: duration, 
              data:{
                  planeNum:agent.planeNum,
                  planeType:agent.planeType,
                  flightClass:agent.flightClass,
                  flightLeg:agent.flightLeg,
                  flightStartPlace:agent.flightStartPlace,
                  flightEndPlace:agent.flightEndPlace,
                  seat:agent.seat,
                  terminal:agent.terminal,
                  runway:agent.runway,
                  depArrFlag: agent.depArrFlag
              }
            
          });
          
      });
      return tasks;
    // 返回获取到的数据
  } else {
    throw new Error('Failed to fetch Gantt data');
  }
});
}
export default loadGanttData03;
