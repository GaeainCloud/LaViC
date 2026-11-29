<template>
    <div class="oodaTabs">
        <div id="dataLinkLayer"></div>
        <div class="chartInfo">
            <p v-for="item in campKillRadio" :key="item.value"><span>{{ item.name }}</span>战损比：{{ ( item.value * 100).toFixed(2) }}%</p>
            <p>命中率：{{ (SystemEvalu.hitRate * 100).toFixed(2) }}%</p>
        </div>
    </div>
</template>

<script setup>
import { ref, onMounted, nextTick, onUnmounted, defineEmits, defineProps, toRefs, watch } from 'vue';
import { Chart } from '@antv/g2';
import { getAllCamp } from '../../utils/cesium'
// 初始化饼图
let dataLinkLayerDom
//战技指标柱状图
let dataLinkCombatDom
let activeKey = ref('1')
let checkCamp = sessionStorage.getItem('checkCamp')
let campKillRadio = ref([])
const props = defineProps({
    SystemEvalu: {
        type: Object
    },
    showMapDataN: {
        type: Array
    },
})
let campList = ref([])
let SystemEvalu = toRefs(props).SystemEvalu
let showMapDataN = toRefs(props).showMapDataN

watch(() => SystemEvalu.value, async (newVal) => {
    if (newVal) {
        if(campList.value.length == 0) {
            campList.value = await getAllCamp()
        }
        campKillRadio.value = []
        Object.entries(newVal.killRadio).map(([key, value]) => {
            //获取到key,去campList中比对iffcode,如果相同则把campList中的name添加到campKillRadio中，value也添加到campKillRadio中
            let match = campList.value.data.find(data => data.iffCode == key)
            if (match) {
                campKillRadio.value.push({
                    name: match.campName,
                    value: value
                })
            }
        })
        // 假设 newVal 是一个对象，我们需要将它转换为数组
        const data = Object.entries(newVal.ratioMap).map(([key, value]) => {
            // 查找showMapDataN中与key匹配的identity
            const match = showMapDataN.value.find(data => data.identity == key);
            if (match.properties.name != 'unKnown') {
                return {
                    item: match.properties.name + '(' + match.properties.oodaId.slice(-3) + ')', // 如果找到匹配项，则使用showMapDataN中的name，否则使用key
                    percent: value
                };
            } else {
                return {
                    item: match.properties.name,
                    percent: value
                };
            }
        });
        // 使用转换后的数组更新图表
        if (dataLinkLayerDom) {
            dataLinkLayerDom.changeData(data);
        }
    }
}, { deep: true });

onMounted(() => {
    nextTick(() => {
        initContributionEvaluation()
    });
});

//加载饼状图
const initContributionEvaluation = () => {
    dataLinkLayerDom = document.getElementById('dataLinkLayer');
    const jsonConfig = '{"padding":"auto","margin":16,"size":1,"color":"#1783FF","category10":["#1783FF","#00C9C9","#F0884D","#D580FF","#7863FF","#60C42D","#BD8F24","#FF80CA","#2491B3","#17C76F"],"category20":["#1783FF","#00C9C9","#F0884D","#D580FF","#7863FF","#60C42D","#BD8F24","#FF80CA","#2491B3","#17C76F","#AABA01","#BC7CFC","#237CBC","#2DE379","#CE8032","#FF7AF4","#545FD3","#AFE410","#D8C608","#FFA1E0"],"enter":{"duration":300,"fill":"both","delay":0},"update":{"duration":300,"fill":"both","delay":0},"exit":{"duration":300,"fill":"both","delay":0},"view":{"viewFill":"transparent","plotFill":"transparent","mainFill":"transparent","contentFill":"transparent"},"line":{"line":{"fill":"","strokeOpacity":1,"lineWidth":1,"lineCap":"round"}},"point":{"point":{"r":3,"fillOpacity":0.95,"lineWidth":0},"hollow":{"r":3,"strokeOpacity":0.95,"lineWidth":1},"plus":{"r":3,"strokeOpacity":0.95,"lineWidth":3},"diamond":{"r":3,"strokeOpacity":0.95,"lineWidth":1}},"interval":{"rect":{"fillOpacity":0.95},"hollow":{"fill":"","strokeOpacity":1,"lineWidth":2}},"area":{"area":{"fillOpacity":0.85,"lineWidth":0}},"polygon":{"polygon":{"fillOpacity":0.95}},"cell":{"cell":{"fillOpacity":0.95},"hollow":{"fill":"","strokeOpacity":1,"lineWidth":2}},"rect":{"rect":{"fillOpacity":0.95},"hollow":{"fill":"","strokeOpacity":1,"lineWidth":2}},"link":{"link":{"fill":"","strokeOpacity":1}},"vector":{"vector":{"fillOpacity":1}},"box":{"box":{"fillOpacity":0.95,"stroke":"#fff","lineWidth":1}},"text":{"text":{"fill":"#1D2129","fontSize":12,"lineWidth":0,"connectorStroke":"#416180","connectorStrokeOpacity":0.45,"connectorLineWidth":1,"backgroundFill":"#416180","backgroundFillOpacity":0.15,"backgroundPadding":[2,4],"startMarkerSymbol":"circle","startMarkerSize":4,"endMarkerSymbol":"circle","endMarkerSize":4},"badge":{"fill":"#1D2129","fillOpacity":0.65,"lineWidth":0,"fontSize":10,"textAlign":"center","textBaseline":"middle","markerFill":"#416180","markerFillOpacity":0.25,"markerStrokeOpacity":0}},"lineX":{"line":{"stroke":"#416180","strokeOpacity":0.45,"lineWidth":1}},"lineY":{"line":{"stroke":"#416180","strokeOpacity":0.45,"lineWidth":1}},"rangeX":{"range":{"fill":"#416180","fillOpacity":0.15,"lineWidth":0}},"rangeY":{"range":{"fill":"#416180","fillOpacity":0.15,"lineWidth":0}},"connector":{"connector":{"stroke":"#416180","strokeOpacity":0.45,"lineWidth":1,"connectLength1":12,"endMarker":true,"endMarkerSize":6,"endMarkerFill":"#416180","endMarkerFillOpacity":0.95}},"axis":{"arrow":false,"gridLineDash":[3,4],"gridLineWidth":0.5,"gridStroke":"#fff","gridStrokeOpacity":0.25,"labelAlign":"horizontal","labelFill":"#fff","labelOpacity":0.45,"labelFontSize":12,"labelFontWeight":"normal","labelSpacing":8,"line":false,"lineLineWidth":0.5,"lineStroke":"#fff","lineStrokeOpacity":0.45,"tickLength":4,"tickLineWidth":1,"tickStroke":"#fff","tickOpacity":0.45,"titleFill":"#fff","titleOpacity":0.9,"titleFontSize":12,"titleFontWeight":"normal","titleSpacing":12,"titleTransformOrigin":"center","lineArrowOffset":6,"lineArrowSize":6},"axisTop":{"gridDirection":"positive","labelDirection":"negative","tickDirection":"negative","titlePosition":"top","titleSpacing":12,"labelSpacing":4,"titleTextBaseline":"middle"},"axisBottom":{"gridDirection":"negative","labelDirection":"positive","tickDirection":"positive","titlePosition":"bottom","titleSpacing":12,"labelSpacing":4,"titleTextBaseline":"bottom","titleTransform":"translate(0, 8)"},"axisLeft":{"gridDirection":"positive","labelDirection":"negative","labelSpacing":4,"tickDirection":"negative","titlePosition":"left","titleSpacing":12,"titleTextBaseline":"middle","titleDirection":"vertical","titleTransform":"rotate(-90) translate(0, -8)","titleTransformOrigin":"center"},"axisRight":{"gridDirection":"negative","labelDirection":"positive","labelSpacing":4,"tickDirection":"positive","titlePosition":"right","titleSpacing":12,"titleTextBaseline":"top","titleDirection":"vertical","titleTransformOrigin":"center"},"axisLinear":{"girdClosed":true,"gridConnect":"arc","gridDirection":"negative","gridType":"surround","titlePosition":"top","titleSpacing":0},"axisArc":{"title":false,"titlePosition":"inner","line":false,"tick":true,"labelSpacing":4},"axisRadar":{"girdClosed":true,"gridStrokeOpacity":0.3,"gridType":"surround","label":false,"tick":false,"titlePosition":"start"},"legendCategory":{"backgroundFill":"transparent","itemBackgroundFill":"transparent","itemLabelFill":"#fff","itemLabelFillOpacity":0.9,"itemLabelFontSize":12,"itemLabelFontWeight":"normal","itemMarkerFillOpacity":1,"itemMarkerSize":8,"itemSpacing":[8,8],"itemValueFill":"#fff","itemValueFillOpacity":0.65,"itemValueFontSize":12,"itemValueFontWeight":"normal","navButtonFill":"#fff","navButtonFillOpacity":0.65,"navPageNumFill":"#fff","navPageNumFillOpacity":0.45,"navPageNumFontSize":12,"padding":8,"title":false,"titleFill":"#fff","titleFillOpacity":0.65,"titleFontSize":12,"titleFontWeight":"normal","titleSpacing":4,"tickStroke":"#fff","tickStrokeOpacity":0.25,"rowPadding":8,"colPadding":12,"maxRows":3,"maxCols":3},"legendContinuous":{"handleHeight":12,"handleLabelFill":"#fff","handleLabelFillOpacity":0.45,"handleLabelFontSize":12,"handleLabelFontWeight":"normal","handleMarkerFill":"#fff","handleMarkerFillOpacity":0.6,"handleMarkerLineWidth":1,"handleMarkerStroke":"#fff","handleMarkerStrokeOpacity":0.25,"handleWidth":10,"labelFill":"#fff","labelFillOpacity":0.45,"labelFontSize":12,"labelFontWeight":"normal","labelSpacing":3,"tick":true,"tickLength":12,"ribbonSize":12,"ribbonFill":"#aaa","handle":true,"handleLabel":false,"handleShape":"slider","handleIconSize":6.666666666666666,"indicator":false,"titleFontSize":12,"titleSpacing":4,"titleFontWeight":"normal","titleFillOpacity":0.9,"tickStroke":"#fff","tickStrokeOpacity":0.45},"label":{"fill":"#fff","fillOpacity":0.65,"fontSize":12,"fontWeight":"normal","offset":12,"connectorStroke":"#fff","connectorStrokeOpacity":0.45,"connectorLineWidth":1,"connectorLength":12,"connectorLength2":8,"connectorDistance":4},"innerLabel":{"fill":"#000","fontSize":12,"fillOpacity":0.85,"fontWeight":"normal","offset":0},"htmlLabel":{"fontSize":12,"opacity":0.65,"color":"#fff","fontWeight":"normal"},"slider":{"trackSize":16,"trackFill":"#416180","trackFillOpacity":1,"selectionFill":"#1783FF","selectionFillOpacity":0.15,"handleIconSize":10,"handleIconFill":"#f7f7f7","handleIconFillOpacity":1,"handleIconStroke":"#fff","handleIconStrokeOpacity":0.25,"handleIconLineWidth":1,"handleIconRadius":2,"handleLabelFill":"#fff","handleLabelFillOpacity":0.45,"handleLabelFontSize":12,"handleLabelFontWeight":"normal"},"scrollbar":{"padding":[0,0,0,0],"trackSize":6,"isRound":true,"slidable":true,"scrollable":true,"trackFill":"#e5e5e5","trackFillOpacity":0,"thumbFill":"#000","thumbFillOpacity":0.15,"thumbHighlightedFillOpacity":0.2},"title":{"spacing":8,"titleFill":"#fff","titleFillOpacity":0.9,"titleFontSize":16,"titleFontWeight":"bold","titleTextBaseline":"top","subtitleFill":"#fff","subtitleFillOpacity":0.65,"subtitleFontSize":12,"subtitleFontWeight":"normal","subtitleTextBaseline":"top"},"tooltip":{"css":{".g2-tooltip":{"font-family":"sans-serif","background":"#1f1f1f","opacity":0.95},".g2-tooltip-title":{"color":"#A6A6A6"},".g2-tooltip-list-item-name-label":{"color":"#A6A6A6"},".g2-tooltip-list-item-value":{"color":"#A6A6A6"}},"crosshairsStroke":"#fff","crosshairsLineWidth":1,"crosshairsStrokeOpacity":0.25}}'; // 这里省略了部分配置以简化示例
    // 解析 JSON 配置为 JavaScript 对象
    const config = JSON.parse(jsonConfig);
    //获取到oodaTabs的宽高
    let oodaTabsWidth = dataLinkLayerDom.offsetWidth;
    let oodaTabsHeight = 400;
    dataLinkLayerDom = new Chart({
        container: 'dataLinkLayer',
        ...config,
        width: oodaTabsWidth,
        height: oodaTabsHeight,
        autoFit: true,
        theme: 'classicDark',
    });
    dataLinkLayerDom.coordinate({ type: 'theta', outerRadius: 0.8 });
    // 转换为饼状图所需的数组格式，需要使用key去showMapDataN中比对identity，如果相同则该项showMapDataN的name为item,showMapDataN的value为percent
    const transformedData = Object.entries(SystemEvalu.value.ratioMap).map(([key, value]) => {
        // 查找showMapDataN中与key匹配的identity
        const match = showMapDataN.value.find(data => data.identity == key);
        //判断match.properties.name如果不为unKnown则使用match.properties.name + (match.properties.oodaId)的最后三位
        if (match.properties.name != 'unKnown') {
            return {
                item: match.properties.name + '(' + match.properties.oodaId.slice(-3) + ')', // 如果找到匹配项，则使用showMapDataN中的name，否则使用key
                percent: value
            };
        } else {
            return {
                item: match.properties.name,
                percent: value
            };
        }
    });

    dataLinkLayerDom.interval()
        .data(transformedData)
        .transform({ type: 'stackY' })
        .encode('y', 'percent')
        .encode('color', 'item')
        .label({
            position: 'outside',
            text: (data) => `${data.item}: ${(data.percent * 100).toFixed(2)}%`,
        })
        .legend('color', { position: 'top' })
        .tooltip((data) => ({
            name: data.item,
            value: `${(data.percent * 100).toFixed(2)}%`,
        }));
    dataLinkLayerDom.render();
}


</script>

<style scoped>
* {
    -webkit-user-select: none;
    /* Safari */
    -moz-user-select: none;
    /* Firefox */
    -ms-user-select: none;
    /* IE/Edge */
    user-select: none;
    /* 标准语法 */
}

.oodaTabs {
    display: flex;
    height: 50vh;
}

.oodaTabs .ant-tabs-nav .ant-tabs-tab-active {
    background: rgba(255, 255, 255, 0.3);
}

.oodaTabs .ant-tabs .ant-tabs-tab-btn {
    color: #fff;
}

.oodaTabs .ant-tabs-nav .ant-tabs-tab {
    border: 1px solid rgba(255, 255, 255, 0.06);
}

.oodaTabs .ant-tabs .ant-tabs-tab-btn:hover {
    color: #1677ff;
}

.oodaTabs #dataLinkLayer {
    min-height: 300px;
}

#dataLinkLayer {
    width: 73%;
    min-height: 300px;
}

.chartInfo {
    width: 27%;
    height: 400px;
    padding: 20px;
    display: flex;
    flex-direction: column;
    justify-content: left;
    position: relative;
    background: rgb(20, 20, 20);
    color: #fff;
}
</style>