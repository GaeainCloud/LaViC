<template>
    <div class="commProtocol-container">
        <!-- <div style="margin-bottom: 10px;display: flex;justify-content: space-between">
            <span>应用层</span>
        </div> -->
        <!-- accordion -->
        <div class="space-y-2">
            <!-- <div :class="{ 'daisy-collapse-open': activeLayer === 1 }" class="daisy-collapse bg-base-100 border border-base-300">
                <input type="checkbox" :checked="activeLayer === 1" @change="() => { activeLayer = activeLayer === 1 ? null : 1; changeShowLayer(); }" class=" collapse-checkbox" />
                <div class="daisy-collapse-title bg-gray-100 font-medium" @click.stop="() => { activeLayer = activeLayer === 1 ? null : 1; changeShowLayer(); }">
                    传输层
                </div>
                <div class="daisy-collapse-content">
                    <div class="pt-2 text-sm whitespace-pre-wrap">
                        <textarea v-model="transportLayer" class="daisy-textarea daisy-textarea-bordered w-full" rows="4"></textarea>
                    </div>
                </div>
            </div> -->
            <div :class="{ 'daisy-collapse-open': activeLayer === 2 }" class="daisy-collapse bg-base-100 border border-base-300">
                <input type="checkbox" :checked="activeLayer === 2" @change="() => { activeLayer = activeLayer === 2 ? null : 2; changeShowLayer(); }" class="collapse-checkbox" />
                <div class="daisy-collapse-title bg-gray-100 font-medium" @click.stop="() => { activeLayer = activeLayer === 2 ? null : 2; changeShowLayer(); }">
                    网络层
                </div>
                <div class="daisy-collapse-content">
                    <div class="pt-2 text-sm whitespace-pre-wrap">
                        <div id="netWorkLayer" style="width: 100%; height: 400px;"></div>
                    </div>
                </div>
            </div>
            <div :class="{ 'daisy-collapse-open': activeLayer === 3 }" class="daisy-collapse bg-base-100 border border-base-300">
                <input type="checkbox" :checked="activeLayer === 3" @change="() => { activeLayer = activeLayer === 3 ? null : 3; changeShowLayer(); }" class=" collapse-checkbox" />
                <div class="daisy-collapse-title bg-gray-100 font-medium" @click.stop="() => { activeLayer = activeLayer === 3 ? null : 3; changeShowLayer(); }">
                    数据链路层
                </div>
                <div class="daisy-collapse-content">
                    <div class="pt-2 text-sm whitespace-pre-wrap">
                        <div class="w-full overflow-x-auto" style="margin: 10px 0;">
                            <div class="daisy-join flex-nowrap">
                                <button v-for="item in snrDstAgentList" :key="item.agentId" class="daisy-join-item daisy-btn" style="max-width: 150px;"
                                :title="item.agentName"
                                :class="{ 'daisy-btn-active': checkSnrAgent === item.agentId }" @click="() => { checkSnrAgent = item.agentId; handleChangeSnrAgent(checkSnrAgent); }">
                                    <span class="truncate block">{{ item.agentName }}</span>
                                </button>
                            </div>
                        </div>
                        <div id="dataLinkLayer"></div>
                        <div id="dataLinkFERLayer"></div>
                    </div>
                </div>
            </div>
            <!-- <div :class="{ 'daisy-collapse-open': activeLayer === 4 }" class="daisy-collapse bg-base-100 border border-base-300">
                <input type="checkbox" :checked="activeLayer === 4" @change="() => { activeLayer = activeLayer === 4 ? null : 4; changeShowLayer(); }" class=" collapse-checkbox" />
                <div class="daisy-collapse-title bg-gray-100 font-medium" @click.stop="() => { activeLayer = activeLayer === 4 ? null : 4; changeShowLayer(); }">
                    物理层
                </div>
                <div class="daisy-collapse-content">
                    <div class="pt-2 text-sm whitespace-pre-wrap">
                        <div id="physicalLayer"></div>
                    </div>
                </div>
            </div> -->
        </div>
    </div>
</template>
<script setup>
import { ref, onMounted, watch, nextTick, onUnmounted,defineEmits } from "vue"
import { Chart } from '@antv/g2';
import { useStore } from 'vuex';
import * as echarts from 'echarts';
import { getInstanceByAgentId,getEdgeInfos } from '../utils/cesium'

const emit = defineEmits('runningRrror','goBack')
const store = useStore(); // 获取 Vuex store 实例
// 
// const dataLinkDomEchar = echarts.init(dataLinkDom);//数据链路层
// const physicalLayerDomEchar = echarts.init(physicalLayerDom);//物理层加载
let activeLayer = ref();
// 初始化图表实例,数据链路层中的SNR和SINR
let dataLinkLayerDom
//数据链路层中的FER和BER
let dataLinkFERDom

let getSNRMapData = ref([])
let getFERMapData = ref([])
let commVerList = ref()
let commFERList = ref()
commFERList.value = store.getters.getFerBerMap
commVerList.value = store.getters.getSnrSinrMap
const transportLayer = ref('')
let chartsOption = ref(null);//网络层图表数据
let netWorkChart = ref(null);//网络层图表
let netWorkEcharsInterval = ref(null);
let snrInterval = ref(null);
//选中agent对应的不同的agent的snr、sinr数据
let snrDstAgentList = ref([]);
let checkSnrAgent = ref();
//三维模型库数据
let modelIconList = ref(store.getters.getModelUrlList);
// 监听得到的commFERList.value
// watch(() => store.getters.getFerBerMap, (newValue, oldValue) => {
//     // 当FER的map数据或其内部属性发生变化时，此回调将被调用
//     if (newValue) {
//         getFERMapData.value = newValue.get(store.getters.getCheckCommInsAgentId)
//         if (getFERMapData.value && activeLayer.value == 3) {
//             getFERBERMapArray(getFERMapData.value)
//         }
//     }
// }, { deep: true });

// 监听选中的agentId是否又变化
watch(() => store.getters.getCheckCommInsAgentId, async (newValue) => {
    if (activeLayer.value === 3) {
        // 当选中的agentId发生变化时，此回调将被调用
        if (dataLinkLayerDom) {
            dataLinkLayerDom.destroy()
        }
        if (dataLinkFERDom) {
            dataLinkFERDom.destroy()
        }
        transportLayer.value = ''
        setTimeout(() => {
            dataLinkLayerDom = null
            dataLinkFERDom = null
        }, 100);
        if (newValue.length > 0) {
            if (commVerList.value) {
                await findSelectListByKey(newValue)
                getSNRMapData.value = findDataByKey(checkSnrAgent.value)
                if (commVerList.value) {
                    getSNRMapArray(getSNRMapData.value)
                }
            }
            if (commFERList.value) {
                getFERMapData.value = commFERList.value.get(newValue)
                if (commFERList.value) {
                    getFERBERMapArray(getFERMapData.value)
                }
            }

        }
    }
});

// 监听getSNRMapData.value
// watch(() => store.getters.getSnrSinrMap, (newValue, oldValue) => {
//     if (newValue) {
//         getSNRMapData.value = newValue.get(store.getters.getCheckCommInsAgentId)
//         if (getSNRMapData.value && activeLayer.value == 3) {
//             getSNRMapArray(getSNRMapData.value)
//         }
//     }
// }, { deep: true });

//生命周期
onMounted(() => {
    snrInterval.value = setInterval(async () => {
        try {
            if (activeLayer.value === 3) {
                getFERMapData.value = findFerBerDataByKey(store.getters.getCheckCommInsAgentId);
                if (getFERMapData.value) {
                    getFERBERMapArray(getFERMapData.value);
                }
                await findSelectListByKey(store.getters.getCheckCommInsAgentId);
                getSNRMapData.value = findDataByKey(checkSnrAgent.value);
                if (getSNRMapData.value) {
                getSNRMapArray(getSNRMapData.value);
                }
            }
        } catch (error) {
            emit('runningRrror',2)
            console.error("Error in snrInterval execution:", error);
        }
    }, 5000);
})

//卸载
onUnmounted(() => {
    if (netWorkEcharsInterval.value) {
        clearInterval(netWorkEcharsInterval.value)
    }
    if(snrInterval.value) {
        clearInterval(snrInterval.value)
    }
})

//获取到key中包含newValue的数据
const findFerBerDataByKey = (newValue) => {
    let ferList = store.getters.getFerBerMap
    for (let [key, value] of ferList.entries()) {
        const parts = key.split('/');
        if (parts[1] === newValue) {
            return value;
        }
    }
    return null;
};

//获取到key中包含newValue的数据
const findDataByKey = (newValue) => {
  for (let [key, value] of commVerList.value.entries()) {
    const parts = key.split('/');
    if (parts[1] === newValue) {
        return value;
    }
  }
  return null;
};

//根据选中的agentid获取到所有与其有关联的信干比信噪比的agent的数据
const findSelectListByKey = async (newValue) => {
  snrDstAgentList.value = []; // 初始化为空数组
  const keysContainingNewValue = [];

  // 找到所有包含 newValue 的键
  for (let [key, _value] of commVerList.value.entries()) {
    const parts = key.split('/');
    if (parts[0] === newValue) {
      keysContainingNewValue.push(key);
    }
  }
  // 循环这个数组，根据 / 切割，使用切割的最后一个值调用接口
  for (let key of keysContainingNewValue) {
    const parts = key.split('/');
    const lastPart = parts[1];
    const res = await getInstanceByAgentId({ agentId: lastPart });
    if (res.code === 200) {
      snrDstAgentList.value.push(res.data);
    }
  }
  if(snrDstAgentList.value.length > 0 || checkSnrAgent.value) {
    //默认选中第一个
    checkSnrAgent.value = checkSnrAgent.value ? checkSnrAgent.value : snrDstAgentList.value[0].agentId;
  }
};


// 获取到map中的对应agentId的数组
const getSNRMapArray = (getSNRMapData) => {
    if (!getSNRMapData) {
        return
    }
    nextTick(() => {
        // 转换数据结构
        const transformedData = getSNRMapData.reduce((acc, item) => {
            const existingItemIndex = acc.findIndex(
                dataItem => dataItem.freqHzB === (item.freqHzB / 1000000)
            );
            if (existingItemIndex !== -1) {
                // 如果已存在相同的 freqHzB 值，则更新对应的 sinr 或 snr 值
                if (item.sinr !== undefined) {
                    acc[existingItemIndex].value = item.sinr;
                }
                if (item.snr !== undefined) {
                    acc[existingItemIndex + 1].value = item.snr;
                }
            } else {
                // 如果不存在相同的 freqHzB 值，则添加新的数据项
                acc.push({
                    freqHzB: item.freqHzB / 1000000,
                    value: item.sinr || 0,
                    name: 'SINR'
                });
                acc.push({
                    freqHzB: item.freqHzB / 1000000,
                    value: item.snr || 0,
                    name: 'SNR'
                });
            }
            return acc;
        }, []);
        // 假设 initDataLinkLayer 是一个处理转换后数据的函数
        initDataLinkLayer(transformedData);
    });
}

// 获取到map中的对应agentId的数组
const getFERBERMapArray = (getFERMapData) => {
    if (!getFERMapData) {
        return
    }
    nextTick(() => {
        // 转换数据结构，并根据 packindex 更新数据
        const transFERData = getFERMapData.reduce((acc, item) => {
            if(item.framehextext) {
                transportLayer.value += item.framehextext
            }
            // 转换时间戳为日期格式
            const dateStr = convertTimestampToDate(item.packindex);
            // 查找是否存在相同的 packindex
            const existingItem = acc.findIndex(dataItem => dataItem.packindex === dateStr);
            if (existingItem !== -1) {
                if (item.ber !== undefined) {
                    acc[existingItem].value = item.ber;
                }
                if (item.fer !== undefined) {
                    acc[existingItem + 1].value = item.fer;
                }
                // if (item.ftr !== undefined) {
                //     acc[existingItem + 2].value = item.ftr;
                // }
            } else {
                // 如果不存在相同的 packindex，则添加新的数据项
                acc.push({ name: 'BER', value: item.ber || 0, packindex: dateStr });
                acc.push({ name: 'FER', value: item.fer || 0, packindex: dateStr });
                // acc.push({name: 'FTR', value: item.ftr || 0, packindex: dateStr});
            }
            return acc;
        }, []);
        initDataFERLayer(transFERData);
    });
}

// 转换时间戳到日期格式
const convertTimestampToDate = (timestamp) => {
    const date = new Date(timestamp * 1000); // 将秒级时间戳转换为毫秒
    return date.toISOString().substr(0, 19).replace('T', ' '); // 格式化为 'YYYY-MM-DD HH:MM:SS'
};

//切换选中展开的是哪个层面的
const changeShowLayer = () => {
    if (activeLayer.value === 3) {
        nextTick(() => {
            // 转换数据结构信噪比
            if (store.getters.getSnrSinrMap) {
                getSNRMapData.value = store.getters.getSnrSinrMap.get(store.getters.getCheckCommInsAgentId)
                if (getSNRMapData.value) {
                    getSNRMapArray(getSNRMapData.value)
                }
            }

            //构建误码率、误帧率
            if (store.getters.getFerBerMap) {
                getFERMapData.value = store.getters.getFerBerMap.get(store.getters.getCheckCommInsAgentId)
                if (getFERMapData.value) {
                    getFERBERMapArray(getFERMapData.value)
                }
            }

        })
    } else if (activeLayer.value === 1) {
        // 转换数据结构，并根据 packindex 更新数据
        if (store.getters.getFerBerMap) {
            getFERMapData.value = store.getters.getFerBerMap.get(store.getters.getCheckCommInsAgentId)
            const _transFERData = getFERMapData.value.reduce((acc, item) => {
                transportLayer.value += item.framehextext
                return acc;
            }, []);
        }

    } else if (activeLayer.value === 2) {
        nextTick(() => {
            let chartDom = document.getElementById('netWorkLayer');
            netWorkChart.value = echarts.init(chartDom);
            getNetWorkData()
            if(!netWorkEcharsInterval.value) {
                netWorkEcharsInterval.value = setInterval(() => {
                    getNetWorkData()
                }, 5000)
            }
        })
    }
};

// 从三维模型库中获取到JB
const getModelUrlForIconUrl = async (model) => {
  let modelSlim = modelIconList.value.filter(item => {
    return item.sig === model;
  });
  if (modelSlim[0]) {
    return modelSlim[0].mapIconUrl.url;
  } else {
    return "";
  }
};

// 网络层数据，需要从gaeactor中获取到数据后，再去agent中获取到图标
const getNetWorkData = async () => {
  const res = await getEdgeInfos({
    recordSig: store.getters.getCurrentRecordSigMap?.[store.getters.getopenScenarios] || ''
  });
  if (res.code === 200) {
    let edgeData = JSON.parse(res.data)
    const nodePromises = edgeData.nodes.map(async (item) => {
      const agentInfo = await getInstanceByAgentId({ agentId: item.nodeSig });
      if (agentInfo.code === 200) {
        let url
        if(agentInfo.data.model) {
            if(agentInfo.data.model.mapIconUrl) {
                url = agentInfo.data.model.mapIconUrl.url
            }
        }
        if(!url) {
            url = await getModelUrlForIconUrl(agentInfo.data.modelUrlSlim);
        }
        item.nodeUrl = url;
        item.nodeName = agentInfo.data.agentNameI18n + '(' + agentInfo.data.instanceName + ')';
      }
    });
    // 使用 Promise.all 等待所有异步操作完成
    await Promise.all(nodePromises);
    initNetWorkEchars(edgeData);
  }
};

//获取并加载网络层的echarts图表
const initNetWorkEchars = (data) => {
    let echartOption = {
        title: {
            text: ''
        },
        tooltip: {
            formatter: function (params) {
                if (params.dataType === 'node') {
                    return params.data.nodeName; // 显示 nodeName
                } else if (params.dataType === 'edge') {
                    return `${params.data.sourceName} -> ${params.data.targetName}`; // 显示 sourceName 和 targetName
                }
                return params.name;
            },
            position: function (point, params, dom, rect, size) {
                // 自定义提示框位置
                const [x, y] = point;
                const { contentSize, viewSize } = size;
                const [boxWidth, boxHeight] = contentSize;
                const [viewWidth, viewHeight] = viewSize;

                let posX = x; // 左侧对齐鼠标位置
                let posY = y + 10; // 默认在鼠标下方 10 像素

                // 如果提示框超出视图范围，则调整位置
                if (posX + boxWidth > viewWidth) {
                    posX = viewWidth - boxWidth - 10;
                }
                if (posY + boxHeight > viewHeight) {
                    posY = y - boxHeight - 10;
                }

                return [posX, posY];
            }
        },
        
        animationDurationUpdate: 1500,
        animationEasingUpdate: 'quinticInOut',
        series: [
            {
                type: 'graph',
                layout: 'force',
                roam: true,
                label: {
                    show: false
                },
                symbolSize: 20,
                edgeSymbol: ['circle', 'arrow'],
                edgeSymbolSize: [4, 10],
                edgeLabel: {
                    show: true,
                    formatter: function (params) {
                        if (params.dataType === 'edge') {
                            const snr = params.data.snr ? params.data.snr.map(value => parseFloat(value).toFixed(2)).join(', ') : '0.00';
                            const sinr = params.data.sinr ? params.data.sinr.map(value => parseFloat(value).toFixed(2)).join(', ') : '0.00';
                            return `信干比: ${snr}\n信噪比: ${sinr}`;
                        }
                        return '';
                    },
                    fontSize: 14,
                    position: 'middle',
                    color: '#000'
                },
                data: data.nodes.map(node => ({
                    name: node.nodeSig, // 使用 nodeSig 进行匹配
                    nodeName: node.nodeName, // 保留 nodeName 用于显示
                    symbol: 'image://' + node.nodeUrl,
                })),
                links: data.edges.map(edge => {
                    const sourceNode = data.nodes.find(node => node.nodeSig === edge.n1);
                    const targetNode = data.nodes.find(node => node.nodeSig === edge.n2);
                    if(!edge.negative) {
                        edge.negative = {
                            snr: 0,
                            sinr: 0
                        }
                    }
                    return {
                        source: edge.n1,
                        target: edge.n2,
                        sourceName: sourceNode ? sourceNode.nodeName : edge.n1,
                        targetName: targetNode ? targetNode.nodeName : edge.n2,
                        snr: edge.negative.snr ? edge.negative.snr : 0, // 添加 snr 数据
                        sinr: edge.negative.sinr ? edge.negative.sinr : 0, // 添加 sinr 数据
                        lineStyle: {
                            opacity: 1,
                            width: 2,
                            curveness: 0
                        }
                    };
                }),
                lineStyle: {
                    opacity: 1,
                    width: 2,
                    curveness: 0
                }
            }
        ]
    };
    if(!chartsOption.value) {
        echartOption.series[0].zoom = 6
        // 添加双击事件监听器
        netWorkChart.value.on('dblclick', (params) => {
            if (params.dataType === 'node') {
                handleNodeDblClick(params.data.name); // 传递 nodeSig
            }
        });
    }
    // 使用 setOption 方法加载数据
    netWorkChart.value.setOption(echartOption);
    chartsOption.value = data;
    
}

// 双击节点时，执行的操作
const handleNodeDblClick = (nodeSig) => {
    let checkAgentSig = store.getters.getCheckCommInsAgentId
    if(checkAgentSig === nodeSig) {
        return
    }else{
        //修改实例树中选中的节点
        store.commit('SET_checkCommInsAgentId', nodeSig)
    }
};

//加载FER、BER、FBR的柱状图
const initDataFERLayer = (data) => {
    // 检查图表实例是否已经创建
    if (!dataLinkFERDom) {
        dataLinkFERDom = new Chart({
            container: 'dataLinkFERLayer',
            autoFit: true,
            height: 300,
            theme: {
                defaultColor: '#000000',
                backgroundColor: 'transparent',
                subColor: '#666666',
                semanticRed: '#FF4D4F',
                semanticGreen: '#52C41A',
                padding: [16, 16, 16, 16]
            },
        });
        dataLinkFERDom
            .interval()
            .data(data) // Replace 0 values with EPSILON
            .encode('x', 'packindex')
            .encode('y', 'value')
            .encode('color', 'name')
            .tooltip((data) => {
                // data 是一个包含当前鼠标悬浮的图形元素的数组
                return {
                    name: data.name, // 直接显示 name 字段
                    value: `${data.value}`, // 自定义显示内容
                };
            })
            .scale('color', {
                domain: ['BER', 'FER'], // 数据字段的可能值
                // domain: ['BER', 'FER','FTR'], // 数据字段的可能值
                // range: ['#FF8080', '#1677FF','#809019'], // 对应的颜色
                range: ['#FF8080', '#1677FF'], // 对应的颜色
            })
            .axis('x', { 
                title: '时间',
                titleFill: '#000000',
                labelFill: '#000000',
                line: true,
                lineStroke: '#000000'
            })
            .axis('y', { 
                title: 'FER/BER',
                titleFill: '#000000',
                labelFill: '#000000',
                line: true,
                lineStroke: '#000000'
            })
            .transform({ type: 'dodgeX' }).interaction('elementHighlight', { background: true });
    } else {
        // 如果图表已经存在，使用新数据更新图表
        dataLinkFERDom.changeData(data);
    }
    dataLinkFERDom.render();
}

//处理选中SNR Agent的变化
const handleChangeSnrAgent = (agentId) => {
    checkSnrAgent.value = agentId;
    getSNRMapData.value = findDataByKey(agentId);
    if (getSNRMapData.value) {
        getSNRMapArray(getSNRMapData.value);
    }
};

//加载信干比、信噪比柱状图
const initDataLinkLayer = (data) => {
    // 检查图表实例是否已经创建
    if (!dataLinkLayerDom) {
        dataLinkLayerDom = new Chart({
            container: 'dataLinkLayer',
            autoFit: true,
            height: 300,
            theme: {
                defaultColor: '#000000',
                backgroundColor: 'transparent',
                subColor: '#666666',
                semanticRed: '#FF4D4F',
                semanticGreen: '#52C41A',
                padding: [16, 16, 16, 16]
            },
        });
        dataLinkLayerDom
            .interval()
            .data(data) // Replace 0 values with EPSILON
            .encode('x', 'freqHzB')
            .encode('y', 'value')
            .encode('color', 'name')
            .tooltip((data) => {
                // data 是一个包含当前鼠标悬浮的图形元素的数组
                return {
                    name: data.name, // 直接显示 name 字段
                    value: `${data.value} dB`, // 自定义显示内容
                };
            })
            .scale('color', {
                domain: ['SINR', 'SNR'], // 数据字段的可能值
                range: ['#FF8080', '#1677FF'], // 对应的颜色
            })
            .axis('x', { 
                title: '频率(MHZ)',
                titleFill: '#000000',
                labelFill: '#000000',
                line: true,
                lineStroke: '#000000'
            })
            .axis('y', { 
                title: 'SINR/SNR(dB)',
                titleFill: '#000000',
                labelFill: '#000000',
                line: true,
                lineStroke: '#000000'
            })
            .transform({ type: 'dodgeX' }).interaction('elementHighlight', { background: true });
    } else {
        // 如果图表已经存在，使用新数据更新图表
        dataLinkLayerDom.changeData(data);
    }
    dataLinkLayerDom.render();
}
</script>

<style>
#dataLinkLayer {
    width: 100%;
    min-height: 300px;
}

#dataLinkFERLayer {
    width: 100%;
    min-height: 300px;
}

#netWorkLayer {
    width: 100%;
    min-height: 400px;
}


</style>