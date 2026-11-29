<template>
    <div>
      <a-table :dataSource="uplodTableData" :columns="columns" :pagination="false">
        <template v-slot:bodyCell="{ column, record }">
          <!-- 针对 '实例id' 和 '实例名称' 直接显示数据 -->
          <template v-if="['agentId', 'agentName'].includes(column.key)">
            {{ record[column.key] }}
          </template>
  
          <!-- 针对时间戳字段 -->
          <template v-else-if="column.key === 'timestamp'">
            {{ formatTimestamp(record.paramExample.timestamp) }}
          </template>
          <template v-else>
            {{ record.paramExample[column.key] }}
          </template>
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
    title: '动作名称',
    dataIndex: 'actionkeyword',
    key: 'actionkeyword',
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
    title: '回调类型',
    dataIndex: 'actioncalltype',
    key: 'actioncalltype',
  },
  {
    title: '内容',
    dataIndex: 'actioncontent',
    key: 'actioncontent',
  },
  {
    title: '激活',
    dataIndex: 'actived',
    key: 'actived',
  },
  {
    title: '运行计划',
    dataIndex: 'axnRunningPlan',
    key: 'axnRunningPlan',
  },
  {
    title: '子级实例',
    dataIndex: 'childagentid',
    key: 'childagentid',
  },
  {
    title: '父级实例',
    dataIndex: 'parentagentid',
    key: 'parentagentid',
  },
  {
    title: '附加状态',
    dataIndex: 'attachstatus',
    key: 'attachstatus',
  },

];
  
  onMounted(() => {
  });
  
  // 参数列表数据变化时重新判断列显示
  watch(() => props.uplodTableData, (newValue) => {
    uplodTableData.value = newValue;
  },{immediate: true,deep: true});  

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