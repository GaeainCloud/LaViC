import axios from 'axios'
import { getSimulationById,getFlightScheduleById } from '../../../src/utils/cesium.js'
import {simulationData} from '../../../src/utils/agent89.js'
// import {Gaea90} from '../config/index.js'
import { useStore } from 'vuex';

const store = useStore(); // 获取 Vuex store 实例
// 定义一个函数来加载 Gantt 数据
async function loadInit() {
    try {
        const result = store.getters.getopenScenarios
        return result; // 返回SimulationById函数的结果
    } catch (error) {
        return []; // 返回空数组表示获取数据失败
    }
}

async function SimulationById(simulationSig) {
    let res = await getSimulationById({
        key: simulationSig
    })
    if (res.code == 200) {
        let name = res.data.simulationName;
        let url = res.data.simulationImport.supportData[0]
        let result = await simulationHandle(name, url)
        return result

    }
}

async function simulationHandle(name, url) {
    let simulationValue = {
        "airportcode": "",
        "arrrunway": [],
        "deprunway": [],
        "allowrunway": [],
        "simname": name,
        "url": url
    }
    let simula = await simulationData(simulationValue)
    if (simula.data) {
        let result = await WebSocketTest(window.Gaea90,name) // 返回WebSocketTest的调用结果
        return result
    }
}

// 单独调用WebSocketTest方法获取返回值
async function WebSocketTest(url,name) {
    return await new Promise(async (resolve, reject) => {
        if ("WebSocket" in window) {
            var ws = new WebSocket(url);
            ws.binaryType = 'arraybuffer';
            ws.onopen = function() {
                ws.send("hello");
            };
            ws.onmessage = function(ev) {
                var received_msg = ev.data;
                console.log(received_msg);

                let message = JSON.parse(received_msg.slice(0));
                try {
                    if (message.flight == 'analysis_succeed_finished') {
                        resolve(1);
                    }else if (message.flight == 'environment_init_succeed') {
                        resolve(2);
                    }
                } catch (error) {
                    reject("Error parsing message: " + error);
                }
                // try {
                //     let message = JSON.parse(received_msg.slice(0));
                //     if (message.flight === 'analysis_succeed_finished') {
                //         received = true; // 标记消息已接收
                //         resolve(1); // 解析成功，返回1
                //     } else if (message.flight === 'environment_init_succeed') {
                //         resolve(2);
                //     }
                // } catch (error) {
                //     reject("Error parsing message: " + error);
                // }
            };

            ws.onclose = function() {
                reject("WebSocket closed");
            };
        } else {
            reject("WebSocket not supported");
        }
    });
}

export { loadInit, SimulationById, WebSocketTest };