<template>
    <div>
      <a-table :dataSource="tableData" :columns="columns" >
        <template #bodyCell="{ column, record }">
          <template v-if="column.dataIndex === 'timestamp'">
            {{ formatTimestamp(record.timestamp) }}
          </template>
          <template v-if="column.dataIndex === 'ooda_sim_timestamp'">
            {{ record.ooda_sim_timestamp }}
          </template>
          <template v-if="column.dataIndex === 'fbb_event_type'">
            <span v-show="record.fbb_event_type === 1">添加</span>
            <span v-show="record.fbb_event_type === 2">删除</span>
            <span v-show="record.fbb_event_type === 3">更新</span>
          </template>
          <template v-if="column.dataIndex === 'fbb_usage'">
            <span v-show="record.fbb_usage == 1">回波</span>
            <span v-show="record.fbb_usage == 2">干扰</span>
            <span v-show="record.fbb_usage == 3">压制</span>
            <span v-show="record.fbb_usage == 4">激光烧蚀</span>
            <span v-show="record.fbb_usage == 5">振动</span>
            <span v-show="record.fbb_usage == 6">微波烧蚀</span>
            <span v-show="record.fbb_usage == 7">激波</span>
            <span v-show="record.fbb_usage == 8">感知</span>
            <span v-show="record.fbb_usage == 9">爆炸</span>
            <span v-show="record.fbb_usage == 253">空间覆盖</span>
            <span v-show="record.fbb_usage == 254">通信</span>
            <span v-show="record.fbb_usage == 255">红外辐射</span>
          </template>
        </template>
      </a-table>
    </div>
  </template>
  
  <script setup>
  import { ref, onMounted, toRefs, watch, defineProps,nextTick } from "vue";
  
  let props = defineProps({
    uplodTableData: Array, // 父组件点击数据
    baseTimestamp: Number, // 基础时间
  });
  //基础时间
  let baseTimestamp = toRefs(props).baseTimestamp;
  //table数据
  let uplodTableDataList = ref(null);
  let tableData = ref([]);
// 原始列配置，用于还原 columns
const columns = [
  {
    title: '发起实例名称',
    dataIndex: 'srcAgentIdName',
    key: 'srcAgentIdName',
  },
  {
    title: '目标实例名称',
    dataIndex: 'dstAgentIdName',
    key: 'dstAgentIdName',
  },
  {
    title: '时间',
    dataIndex: 'timestamp',
    key: 'timestamp',
  },
  {
    title: 'OODA类型',
    dataIndex: 'ooda_type',
    key: 'ooda_type',
  },
  {
    title: '事件双方距离（m）',
    dataIndex: 'fbb_abdist',
    key: 'fbb_abdist',
  },
  {
    title: '感知事件类型',
    dataIndex: 'fbb_event_type',
    key: 'fbb_event_type',
  },
  {
    title: '感知事件生成时间',
    dataIndex: 'fbb_event_timestamp',
    key: 'fbb_event_timestamp',
  },
  {
    title: '感知波动用途',
    dataIndex: 'fbb_usage',
    key: 'fbb_usage',
  }
];
  
  onMounted(() => {
  });
  
  // ooda列表数据变化时重新判断列显示
  watch(() => props.uplodTableData, (newValue) => {
    tableData.value = []
    nextTick(() => {
      uplodTableDataList.value = newValue;
      concatOodaIntervalvar();
    });
  },{immediate: true,deep: true});  


//ooda表格显示ooda表和Intervalvar两个表的数据，所以需要组合为一个新的数据结构给表格使用
const concatOodaIntervalvar = () => {
  uplodTableDataList.value.map(item => {
    //截取title中的---，第一个为src，第二个为dst,第三个为ooda_type
    const title = item.title;
    const src = title.split('---')[0];
    const dst = title.split('---')[1];
    const ooda_type = title.split('---')[2];
    item.intervalvarData.forEach(intervalvar => {
      intervalvar.srcAgentIdName = src;
      intervalvar.dstAgentIdName = dst;
      intervalvar.ooda_type = ooda_type;
      intervalvar.ooda_sim_timestamp = item.ooda_sim_timestamp
      tableData.value.push(intervalvar);
    });
  });
}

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


</script>

<style scoped>

</style>