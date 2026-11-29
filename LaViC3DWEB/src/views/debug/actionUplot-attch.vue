<template>
    <div class="attch-container">
        <div ref="attchContainer" style="display: flex;height: 250px; width: 100%;align-items: center;justify-content: center;">
            <div style="    
                width: 100px;
                margin-right: 20px;
                white-space: nowrap;
                overflow: hidden;
                text-overflow: ellipsis;
                text-align: center;">
                <h2 :title="actioncallType.title">{{ actioncallType.title }}</h2>
            </div>
            <div id="chartContainer"></div>
        </div>
       
    </div>
</template>

<script setup>
import { onMounted, ref,watch,defineProps,toRefs, nextTick } from 'vue';
import uPlot from 'uplot';
import 'uplot/dist/uPlot.min.css';
import {message} from 'ant-design-vue'

let props = defineProps({
    data: Object,  //Uplot数据
})

let actioncallType = toRefs(props).data

let u
const attchContainer = ref(null);
const { bars } = uPlot.paths;

const drawStyles = {
  bars: 1, // 只保留条形图
};

// 只有条形图绘制
function paths (u, seriesIdx, idx0, idx1, extendGap, buildClip) {
  let s = u.series[seriesIdx];
  let style = s.drawStyle;

  let renderer = style === drawStyles.bars ? _bars : null;

  return renderer(u, seriesIdx, idx0, idx1, extendGap, buildClip);
}

// 控制条形图宽度与间距
const _bars = bars({ size: [0.6, 100] });

function getInite (width) {
    return  {
    width: width,
    height: 200,
    scales: {
        x: {
            time: false // x轴不显示时间
        }
    },
    series: [
        {}, // x轴的数据
        {
            stroke: 'red', // 红色条形
            fill: 'rgba(255,0,0,0.7)', // 红色填充
            type: 'bar', // 设置为条形图
            label: 'Attached' // 标签：Attached
        },
        {
            stroke: 'green', // 绿色条形
            fill: 'rgba(0,255,0,0.7)', // 绿色填充
            type: 'bar', // 设置为条形图
            label: 'Detached' // 标签：Detached
        }
    ]
}
}
  
onMounted(() => {
    if(actioncallType.value.key) {
        nextTick(()=>{
            UpdateHandle(actioncallType.value)
        })
    }
    
});

const UpdateHandle = (rawData) =>{
    let width = attchContainer.value.scrollWidth - 300

    if(rawData.Param.length < 0) {
        message.error('数据为空！')
        return;
    } 

    // 提取 x 和 y 数据
    let xs = rawData.Param.map((item) => item.timestamp); // 提取所有的 x
    let attachedYs = new Float32Array(xs.length).fill(null); // 创建一个与 xs 长度相同的数组
    let detachedYs = new Float32Array(xs.length).fill(null); // 创建一个与 xs 长度相同的数组

    // 遍历 fileData 并根据 x 来填充 attachedYs 和 detachedYs
    rawData.Param.forEach(item => {
        let index = xs.indexOf(item.timestamp); // 获取当前 item 的 x 在 xs 中的索引
        if (item.actioncall === 'attached') {
            attachedYs[index] = item.triggerValue; // 如果是 attached，填充 attachedYs
        } else if (item.actioncall === 'detached') {
            detachedYs[index] = item.triggerValue; // 如果是 detached，填充 detachedYs
        }
    });

    // 传递给 uPlot 的数据
    let data = [
        new Float32Array(xs),  // x 轴数据
        attachedYs,            // 红色条形图显示 attached 的数据
        detachedYs             // 绿色条形图显示 detached 的数据
    ];

    
    u = new uPlot(getInite(width), data, document.getElementById('chartContainer'));
}

watch(()=>props.data,(newVal)=>{
    // actioncallType.value = newVal
    // nextTick(()=>{
    //     UpdateHandle()
    // })
    
})

</script>

<style>
/* Add custom styles here if necessary */
.attch-container{
    width: 100%;
    height: 200px;
    /* overflow-y: auto; */
    /* display: flex; */
    /* align-items: center; */
    /* justify-content: center; */
}
</style>
  