<template>
    <div class="d3js-container">
        <!-- d3 -->
        <!-- <a-upload
            v-model:file-list="fileList"
            name="file"
            :action="`${urlUpload}/uploadfile`"
            :headers="headers"
            @change="fileChange"
        >
            <a-button>
            <upload-outlined></upload-outlined>
            资料上传
            </a-button>
        </a-upload> -->

        <!-- <svg id="svg" class="my-svg ggraph" style="flex: 2;"></svg> -->
        <div class="search-container" style="flex: 1">
          <LLM class="LLM-container" :llmNodeData = "llmNodeData"  @myEvent = "handleEvent"></LLM>
        </div>
    </div>
    
</template>

<script setup>
import { ref,onMounted } from "vue" 
import {message} from 'ant-design-vue'
import LLM from './LLM.vue'
import {getInstNode} from '../../utils/cesium.js'
import * as d3 from 'd3'
import $ from 'jquery'
const height = ref(0)
const width = ref(0)
const currentNodesNumber = ref(1)
const currentLinksNumber = ref(1)
const simulation = ref(null)
const linkText = ref([])
const nodeText = ref([])

const formData = ref({})  //显示文字
const llmNodeData = ref()

// 模拟数据
const data = ref({
  nodes: [],
  links: []
});

onMounted(()=>{
    // 调用初始化函数渲染图表
    load()
    // initGraph(data.value);
})

const load = async () =>{
    let res = await getInstNode()
    if (res.code === 200) {
        // data.value.nodes = res.data.instances
        // data.value.links = res.data.relations
        data.value.nodes = res.data.instances.map(item => {
           // 将除了 id、name 和 group 外的所有字段放入 data 对象中
            const dataFields = {
                agentKey: item.agentKey,
                asmParentPath: item.asmParentPath,
                agentInstId: item.agentInstId,
                agentOffsetKey: item.agentOffsetKey,
                agentKeyword: item.agentKeyword,
                asmKey: item.asmKey,
                modelUrlSlim: item.modelUrlSlim,
                modelUrlFat: item.modelUrlFat,
                modelUrlPAK: item.modelUrlPAK,
                modelUrlMedium: item.modelUrlMedium,
                modelUrlSymbols: item.modelUrlSymbols,
                subAgentInstances: item.subAgentInstances
            };

            return {
                id: item.agentId,
                name: item.agentName,
                group: item.agentType,
                data: dataFields,
            };
        })

        data.value.links = res.data.relations.map(item =>{
            return{
                source: item.startNodeId,
                target: item.endNodeId,
                relation: item.type
            }
        })

        initGraph(data.value)
    }
}

const  initGraph = (data) =>{
    // let that = this

    d3.select('.my-svg').selectAll('*').remove();

    width.value = $('#svg').width();
    height.value = $('#svg').height();

    let links = data.links
    let nodes = data.nodes

    currentNodesNumber.value = nodes.length;
    currentLinksNumber.value = links.length;


    simulation.value = d3.forceSimulation(nodes)
        .force("link", d3.forceLink(links).id(d => d.id).distance(150))
        .force("charge", d3.forceManyBody().strength(-200))
        .force('collide',d3.forceCollide().strength(-30))
        .force("center", d3.forceCenter(width.value / 2, height.value / 2));

    const svg = d3.select(".my-svg")
        .attr("viewBox", [0, 0, width.value, height.value])
        // .attr("viewBox", [0, 0, 1300, height.value])
        // .attr("viewBox", [0, 0, 1305, 1305])

    const colorScale = d3.scaleOrdinal()
        .domain(data.nodes.map(node => node.group))
        .range(['#FE0302', '#71d075', '#1699c1', '#0be09d', '#00CD00', '#89D5FF', '#FF7204', '#019899', '#c46bc6', '#d72c2c', '#1d3093']);

    //箭头
    const positiveMarker = svg
        .append('marker')
        .attr('id', 'positiveMarker')
        .attr('markerUnits', 'strokeWidth')
        .attr('markerUnits', 'userSpaceOnUse')
        .attr('markerWidth', '12') //
        .attr('markerHeight', '12')
        .attr('viewBox', '0 -5 10 10')// 坐标系的区域
        .attr('refX', '35')
        .attr('refY', '0')
        .attr('orient', 'auto')// 绘制方向，可设定为：auto（自动确认方向）和 角度值
        .append('path')
        .attr('d','M 0 -5 L 10 0 L 0 5')
        .attr('fill','#e5e5e5')

    const g = svg.append('g')
        .on('dblclick',function (d) {
        // console.log("画布双击"+d)
        d.event.preventDefault()
        })
    //缩放
    svg.call(d3.zoom().on('zoom',function (event) {
    g.attr('transform',event.transform)
    }))

    //节点连线
    links.value = g.append("g")
        .attr("stroke", "#999")
        .attr("stroke-opacity", 1)
        .attr('marker-end','url(#positiveMarker') // 箭头
        .selectAll("path")
        .data(links)
        .join("path")
        //.attr("stroke-width", d => Math.sqrt(d.value));
        .attr("stroke-width", 2.0)
        .attr('class','link')
        .attr('id',function (d) {
        if(d.source instanceof Object) {
            return d.source.id+'_'+d.relation+'_'+d.target.id
        }
        else{
            return d.source+'_'+d.relation+'_'+d.target
        }
        })
    //连线文字
    linkText.value = g.append('g')
        .selectAll('text')
        .data(links)
        .join('text')
        .style('fill','#999')
        .style('font-size', 8)
        .style('font-weight','bold')
        // .style('text-anchor','middle')
        .style('cursor', 'pointer')
        // .attr('fill-opacity', 0)
        .attr('class', 'linktext')
        .text(function (d) {
        // console.log(d.relation,'relation');
        return d.relation
        })
    //节点元素
    nodes.value = g.append("g")
        .attr("stroke", "#fff")
        .attr("stroke-width", 1.5)
        .selectAll("circle")
        .data(nodes)
        .join("circle")
        .style('cursor', 'pointer')
        .attr("r", 30)
        .attr("fill",function (d) {
        // return colorList.value[d.group]
            return colorScale(d.group);
        })
        .on('click',function singleClick (d) {
            // 执行单击事件的操作，比如获取节点数据或执行其他交互操作
            llmNodeData.value = d
            console.log("单击节点元素：" + d.name);
            // 执行其他操作...
        })
        .on('mouseenter',function (d) {
            // console.log('鼠标移入'+ d.name + d.data)
            formData.value.data = d.name + d.data+ d.age
            d3.select(this).style('stroke-width',6)
        })
        .on('dblclick',function (d) {
            // console.log("节点双击"+d)
            d.event.preventDefault()
        })
        .on('mouseleave', function () {
            // console.log('鼠标移出')
            formData.value = {}
            d3.select(this).style('stroke-width', 2)
        })
        .call(drag(simulation.value)); // 传入仿真器对象

    //鼠标移动到节点时显示的文字
    nodes.value.append("title")
        .text(d => d.name);

    //节点文字
    nodeText.value = g.append('g')
        .selectAll('text')
        .data(nodes)
        .join('text')
        .attr('class','nodetext')
        .attr('font-family','宋体')
        .attr('font-size',14)
        .attr('text-anchor','middle')
        .attr('fill','#ffffff')
        .style('cursor', 'pointer')
        .text(function (d) {
            return d.name
        })
        // .attr('dy','0.2em')
        // .attr('y',-20)
        // .attr('dy',10)

        // // .attr('x',function ({id}) {
        // //   return that.textBreaking(d3.select(this),id)
        // // })

        .on('click',function singleClick (d) {
            // 执行单击事件的操作，比如获取节点数据或执行其他交互操作
            llmNodeData.value = d
            console.log("单击节点文字：" + d.name);

            // 执行其他操作...
        })
        .call(drag(simulation.value)); // 传入仿真器对象

    //仿真
    simulation.value.on("tick", () => {
    links.value
        .attr('d',d=>'M '+d.source.x+' '+d.source.y+'L '+d.target.x+' '+d.target.y)

    nodes.value
        .attr("cx", d => d.x)
        .attr("cy", d => d.y);

    nodeText.value
        .attr("x", d => d.x)
        .attr("y", d => d.y);

    // that.linkText
    //     .attr("x", d => d.x)
    //     .attr("y", d => d.y);
    linkText.value
        .attr('x', function (d) { return (d.source.x + d.target.x) / 2 })
        .attr('y', function (d) { return (d.source.y + d.target.y) / 2 })

    });

}

// 定义拖拽行为
const drag = (simulation) => {
    function dragstarted (event,d) {
        if (!event.active) simulation.alphaTarget(0.3).restart();
        d.fx = d.x;
        d.fy = d.y;
    }

    function dragged (event,d) {
        // d3.event
        d.fx = event.x;
        d.fy = event.y;
    }

    function dragended (event,d) {
        if (!event.active) simulation.alphaTarget(0);
        d.fx = null;
        d.fy = null;
    }

    return d3.drag()
        .on("start", dragstarted)
        .on("drag", dragged)
        .on("end", dragended);
};

//滚轮 
const handleScroll =(event) => {  //滚轮滑动
    if (event) {
    const { scrollTop, scrollHeight, clientHeight } = event;
    const isBottom = scrollHeight - scrollTop === clientHeight;

    if (!isBottom) {
        // 如果没有到达底部，设置滚动条到底部
        event.scrollTop = scrollHeight - clientHeight;
        console.log('设置到底部');
    } else {
        // 到达底部，执行相关操作
        console.log('已经到达底部');
    }
    }
}

const handleEvent = () =>{
    handleScroll(document.getElementById('scrollContainer'))
}

const fileChange = info => {
  const status = info.file.status;
  if (status !== 'uploading') {
    console.log(info.file, info.fileList);
  }
  if (status === 'done') {
    message.success(`${info.file.name} file uploaded successfully.`);
  } else if (status === 'error') {
    message.error(`${info.file.name} file upload failed.`);
  }
};

</script>

<style >
.d3js-container{
    padding: 40px 10px;
    display: flex; 
    height: 100vh; 
    width: 51vw;
    background-color: rgba(0,0,0,0.3);
}
.d3js-container .search-container{
  height: 100%;
  background: rgba(0,0,0,0.0);
  margin-bottom: 10px;
  display: flex;
  flex-direction: column;
  justify-content: center;
  padding: 10px;
  border: solid 1px rgba(255, 255, 255, 0.5);
}

.d3js-container .LLM-container{
  /* border: solid 1px rgba(255,255,255,0.5); */
  /* border-radius: 1px; */
  padding: 5px;
  margin-top: 1.5rem;
  overflow-y: auto;
  height: 100%;
}

</style>