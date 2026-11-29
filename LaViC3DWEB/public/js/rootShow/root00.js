import axios from 'axios';

// 定义一个函数来加载 Gantt 数据
async function loadGanttData00() {
    let tasks = [];
  try {
    const res = await axios.post('/proxy_url/EventsPageQuery', {
      "pageNum": 0,
      "eventPrePage": 0,
    });
    if (res.status === 200) {
        res.data.timelines.forEach(agent => {
            // 创建父任务（timeEventAgentId）
            const parentId = agent.timeEventAgentId;
            tasks.push({
                id: parentId,
                text: `${parentId}`,
                start_date: new Date(), // 父任务的开始日期
                duration: 1, // 父任务持续时间，单位为小时，这里设为 1 小时
                open: true // 父任务默认展开
            });
    
            // 创建子任务（timeEvents）
            agent.timeEvents.forEach(event => {
                const eventId = event.timeEventId;
                const start = new Date(parseInt(event.timeEventStart));
                const end = new Date(parseInt(event.timeEventEnd));
                const duration = (end - start) / (1000 * 60 * 60);
    
                tasks.push({
                    id: eventId,
                    text: event.timeEventName,
                    start_date: start,
                    duration: duration,
                    timeEventDependencies:event.timeEventDependencies,
                    axnsTimeOut: event.axnsTimeOut,
                    timeEventPayloads: event.timeEventPayloads,
                    parent: parentId // 子任务的父任务为父任务的 id
                });
            });
        });
      return tasks; // 返回获取到的数据
    } else {
      throw new Error('Failed to fetch Gantt data');
    }
  } catch (error) {
    console.error('Error fetching Gantt data:', error);
    return []; // 返回空数组表示获取数据失败
  }
}

export default loadGanttData00;
