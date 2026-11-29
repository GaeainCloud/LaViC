<template>
    <div>
      <a-table :dataSource="uplodTableData" :columns="columns" :pagination="false">
        <template v-slot:bodyCell="{ column, record }">
          <!-- 针对 '实例id' 和 '实例名称' 直接显示数据 -->
          <template v-if="['agentId', 'agentName'].includes(column.key)">
            {{ record[column.key] }}
          </template>

          <template v-else>
            {{ record.paramExample[column.key] }}
          </template>
        </template>
        <!-- 子表 -->
        <template #expandedRowRender>
            <a-table :columns="innerColumns" :data-source="uplodTableData.intervalvarData" :pagination="false">
                <!-- 子表显示 -->
            </a-table>
        </template>
      </a-table>
    </div>
  </template>
  
  <script setup>
  import { ref, onMounted, toRefs, watch, defineProps } from "vue";
  
  let props = defineProps({
    uplotOpen: Boolean,  //是否打开model状态
    uplodTableData: Array, // 父组件点击数据
    baseTimestamp: Number, // 基础时间
  });
  //打开状态
  let uplotOpen = toRefs(props).uplotOpen
  //基础时间
  let baseTimestamp = toRefs(props).baseTimestamp;
  //table数据
  let uplodTableData = toRefs(props).uplodTableData;
  
// 原始列配置，用于还原 columns
const columns = [
  {
    title: '实例id',
    dataIndex: 'agentId',
    key: 'agentId',
  },
  {
    title: '发送方',
    dataIndex: 'src_agentid',
    key: 'src_agentid',
  },
  {
    title: '接收方',
    dataIndex: 'dst_agentid',
    key: 'dst_agentid',
  },
  {
    title: 'ooda类型',
    dataIndex: 'ooda_type',
    key: 'ooda_type',
  },
  {
    title: '仿真时间',
    dataIndex: 'ooda_sim_timestamp',
    key: 'ooda_sim_timestamp',
  },
  {
    title: '发送方仿真时间',
    dataIndex: 'src_sim_timestamp',
    key: 'src_sim_timestamp',
  },
  {
    title: '接收方仿真时间',
    dataIndex: 'dst_sim_timestamp',
    key: 'dst_sim_timestamp',
  },
  {
    title: '发送方位置',
    dataIndex: 'axnRunningPlan',
    key: 'axnRunningPlan',
  },
  {
    title: '接收方位置',
    dataIndex: 'childagentid',
    key: 'childagentid',
  }
];

const innerColumns = [
  {
    title: '实例id',
    dataIndex: 'agentid',
    key: 'agentid',
  },
  {
    title: '时间',
    dataIndex: 'timestamp',
    key: 'timestamp',
  },
  {
    title: '仿真时间',
    dataIndex: 'sim_time',
    key: 'sim_time',
  },
  {
    title: '事件类型',
    dataIndex: 'fbb_event_type',
    key: 'fbb_event_type',
  },
  {
    title: '事件时间戳',
    dataIndex: 'fbb_event_timestamp',
    key: 'fbb_event_timestamp',
  },
  {
    title: '传感器类型',
    dataIndex: 'fbb_sensorulidType',
    key: 'fbb_sensorulidType',
  },
  {
    title: '实体ID类型',
    dataIndex: 'fbb_entityulidType',
    key: 'fbb_entityulidType',
  },
  {
    title: '实体ID类型',
    dataIndex: 'fbb_entityulidType',
    key: 'fbb_entityulidType',
  },
  {
    title: '用法',
    dataIndex: 'fbb_usage',
    key: 'fbb_usage',
  },
  {
    title: '场地',
    dataIndex: 'fbb_field',
    key: 'fbb_field',
  },
  {
    title: '调制指纹',
    dataIndex: 'fbb_modsig',
    key: 'fbb_modsig',
  },
  {
    title: '兴趣点',
    dataIndex: 'fbb_poi_key',
    key: 'fbb_poi_key',
  },
  {
    title: '感知发送方id',
    dataIndex: 'fbb_aid',
    key: 'fbb_aid',
  },
  {
    title: '感知发送方位置',
    dataIndex: 'fbb_aPosition',
    key: 'fbb_aPosition',
  },
  {
    title: '感知发送方仿真时间',
    dataIndex: 'fbb_asimtime',
    key: 'fbb_asimtime',
  },
  {
    title: '感知发送方仿真时间',
    dataIndex: 'fbb_asimtime',
    key: 'fbb_asimtime',
  },
  {
    title: '感知发送方阵营',
    dataIndex: 'fbb_a_iffcode',
    key: 'fbb_a_iffcode',
  },
  {
    title: '被感知id',
    dataIndex: 'fbb_bid',
    key: 'fbb_bid',
  },
  {
    title: '被感知位置',
    dataIndex: 'fbb_bPosition',
    key: 'fbb_bPosition',
  },
  {
    title: '被感知仿真时间',
    dataIndex: 'fbb_bsimtime',
    key: 'fbb_bsimtime',
  },
  {
    title: '被感知仿真时间',
    dataIndex: 'fbb_bsimtime',
    key: 'fbb_bsimtime',
  },
  {
    title: '被感知阵营',
    dataIndex: 'fbb_b_iffcode',
    key: 'fbb_b_iffcode',
  },
];
  
onMounted(() => {
    if (props.uplodTableData.length > 0) {
        uplodTableData.value = props.uplodTableData;
    }

});

/**
 * 将时间戳转换为自定义格式的日期字符串
 * @param {number} timestamp - 毫秒级时间戳
 * @param {string} [format='YYYY-MM-DD HH:mm:ss'] - 格式化模板（可选）
 * @returns {string} 格式化日期字符串
 */
function formatTimestamp (times, format = 'YYYY-MM-DD HH:mm:ss') {
    let timestamp = times + baseTimestamp.value
    const date = new Date(timestamp);

    // 获取日期各部分
    const year = date.getFullYear();
    const month = String(date.getMonth() + 1).padStart(2, '0'); // 月份从 0 开始，需加 1
    const day = String(date.getDate()).padStart(2, '0');
    const hours = String(date.getHours()).padStart(2, '0');
    const minutes = String(date.getMinutes()).padStart(2, '0');
    const seconds = String(date.getSeconds()).padStart(2, '0');

    // 替换模板中的占位符
    return format
        .replace('YYYY', year)
        .replace('MM', month)
        .replace('DD', day)
        .replace('HH', hours)
        .replace('mm', minutes)
        .replace('ss', seconds);
}
  
  // 参数列表数据变化时重新判断列显示
  watch(() => props.uplodTableData, (newValue) => {
    uplodTableData.value = newValue;
  });  

</script>

<style scoped>

</style>