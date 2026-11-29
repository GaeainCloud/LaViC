import loadGanttData00 from './root00';
import loadGanttData03 from './root03';

async function processDataById(id, vueData) {
    // 根据不同的 ID 设置不同的数组和返回值
    let dataArray = [];
    let returnValue = 0;
    let ganttArray = [];

    // 判断传递的 ID，并设置相应的数组和返回值
    switch (id) {
        case "000000":
            dataArray = [
                {name: '仿真模型', value: '12'},
                { name: '想定', value: '1' },
                { name: '实例', value: '2' },
                { name: '编队构成', value: '11' },
                // { name: '计划', value: '4' },
                // { name: '日志', value: '6' },
                { name: '实验设计运行', value: '7'  },
                // { name: 'OODA网', value: '8'  },
                { name: '评估', value: '9'  },
                { name: '扩展', value: '13'},
                { name: 'AI商店', value: '10'  },
                // { name: '回放', value: '3' },
                // { name: '问答', value: '5'  },

            ];
            returnValue = 0;
            if (vueData == 'gantt') {
                ganttArray = await loadGanttData00();
            }
            break;
        case "000001":
            dataArray = [
                { name: '计划', value: '4' }
            ];
            returnValue = 1;
            break;
        case "000002":
            dataArray = [
                { name: '想定', value: '1' },
                { name: '实例', value: '2' },
                { name: '回放', value: '3' },
            ];
            returnValue = 2;
            break;
        case "000003":
            dataArray = [
                { name: '想定', value: '1' },
                // { name: '回放', value: '3' },
                { name: '计划', value: '4' },
                // { name: '日志', value: '6' },
                { name: 'DoE', value: '7'  },

            ];
            returnValue = 3;
            if (vueData == 'gantt') {
                ganttArray = await loadGanttData03();
            }
            break;
            case "000004":
                dataArray = [
                    { name: '想定', value: '1' },
                    { name: '实例', value: '2' },
                    { name: '回放', value: '3' },
                    // { name: '计划', value: '4' },
                    // { name: '图谱', value: '5'  },
                    // { name: '日志', value: '6' },
                    { name: '实验设计运行', value: '7'  },
                    // { name: 'OODA网', value: '8'  },
                    { name: '评估', value: '9'  },
                    { name: 'AI', value: '10'  },
    
                ];
                returnValue = 0;
                break;
        case "000005":
            dataArray = [
                { name: '想定', value: '1' },
                { name: '实例', value: '2' },
                { name: 'DoE', value: '7'  },
                // { name: 'OODA网', value: '8'  },

            ];
            returnValue = 5;
            break;
        default:
            dataArray = [
                { name: '仿真模型库', value: '12' },
                { name: '想定', value: '1' },
                { name: '实例', value: '2' },
                { name: '编队构成', value: '11' },
                // { name: '计划', value: '4' },
                // { name: '日志', value: '6' },
                { name: 'DoE', value: '7'  },
                // { name: 'OODA网', value: '8'  },
                { name: '评估', value: '9'  },
                { name: 'AI', value: '10'  },
                { name: '回放', value: '3' },
            ];
            returnValue = 0;
            if (vueData == 'gantt') {
                ganttArray = await loadGanttData00();
            }
            break;
    }

    // 返回数组和数值
    return { dataArray, returnValue, ganttArray };
}

export default processDataById;