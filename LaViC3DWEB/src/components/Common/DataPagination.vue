<template>
  <div class="flex items-center justify-between border-t border-gray-200 px-4 py-3 bg-white shadow rounded-lg">
    <div class="text-sm text-gray-700">
      显示第 {{ (current - 1) * pageSize + 1 }} 到 {{ Math.min(current * pageSize, total) }} 条，共 {{ total }} 条
    </div>
    <div class="flex items-center space-x-2">
      <span class="daisy-label" style="padding: 0;">每页显示:</span>
      <select v-model="innerPageSize" @change="handlePageSizeChange" class="daisy-select daisy-select-sm py-1 mr-2 cursor-pointer">
        <option v-for="size in pageSizeOptions" :key="size" :value="size">{{ size }}</option>
      </select>
      
      <button @click="prevPage" :disabled="current === 1" class="daisy-btn daisy-btn-sm" :class="{'opacity-50': current === 1, 'cursor-not-allowed': current === 1, 'cursor-pointer': current !== 1}">
        <i class="fas fa-chevron-left"></i>
      </button>
      
      <template v-for="(item, index) in displayedPages" :key="index">
        <button 
          v-if="item !== '...'" 
          @click="goToPage(item)" 
          class="daisy-btn daisy-btn-sm" 
          :class="current === item ? 'daisy-btn-primary' : 'daisy-btn'"
        >
          {{ item }}
        </button>
        <span v-else class="text-gray-600 mx-0.5">...</span>
      </template>
      
      <button @click="nextPage" :disabled="current === totalPages" class="daisy-btn daisy-btn-sm" :class="{'opacity-50': current === totalPages, 'cursor-not-allowed': current === totalPages, 'cursor-pointer': current !== totalPages}">
        <i class="fas fa-chevron-right"></i>
      </button>
    </div>
  </div>
</template>

<script>
// 声明组件名称
export default {
  name: 'DataPagination'
}
</script>

<script setup>
import { ref, computed, watch } from 'vue';

// 组件接收的属性
const props = defineProps({
  // 当前页码
  current: {
    type: Number,
    default: 1
  },
  // 总条目数
  total: {
    type: Number,
    default: 0
  },
  // 每页显示条数
  pageSize: {
    type: Number,
    default: 10
  },
  // 可选择的每页条数
  pageSizeOptions: {
    type: Array,
    default: () => [10, 20, 50, 100]
  },
  // 最大显示的页码按钮数量
  maxPagesToShow: {
    type: Number,
    default: 5
  }
});

// 组件触发的事件
const emit = defineEmits(['update:current', 'update:pageSize', 'change']);

// 本地状态
const innerPageSize = ref(props.pageSize);

// 监听props变化更新本地状态
watch(() => props.pageSize, (newVal) => {
  innerPageSize.value = newVal;
});

// 计算总页数
const totalPages = computed(() => {
  return Math.ceil(props.total / innerPageSize.value);
});

// 计算要显示的页码
const displayedPages = computed(() => {
  const pages = [];
  const maxPages = props.maxPagesToShow;
  
  if (totalPages.value <= maxPages) {
    // 如果总页数小于等于要显示的最大页数，则显示所有页码
    for (let i = 1; i <= totalPages.value; i++) {
      pages.push(i);
    }
  } else {
    // 总是显示第一页
    pages.push(1);
    
    let startPage = Math.max(2, props.current - Math.floor(maxPages / 2) + 1);
    let endPage = Math.min(totalPages.value - 1, startPage + maxPages - 3);
    
    if (startPage > 2) {
      pages.push('...');
    }
    
    for (let i = startPage; i <= endPage; i++) {
      pages.push(i);
    }
    
    if (endPage < totalPages.value - 1) {
      pages.push('...');
    }
    
    // 总是显示最后一页
    if (totalPages.value > 1) {
      pages.push(totalPages.value);
    }
  }
  
  return pages;
});

// 前一页
const prevPage = () => {
  if (props.current > 1) {
    updateCurrent(props.current - 1);
  }
};

// 后一页
const nextPage = () => {
  if (props.current < totalPages.value) {
    updateCurrent(props.current + 1);
  }
};

// 跳转到指定页
const goToPage = (page) => {
  if (typeof page === 'number') {
    updateCurrent(page);
  }
};

// 更新当前页码并触发事件
const updateCurrent = (page) => {
  emit('update:current', page);
  emit('change', { page, pageSize: innerPageSize.value });
};

// 每页条数变化
const handlePageSizeChange = () => {
  emit('update:pageSize', innerPageSize.value);
  // 更改每页条数时重置为第一页
  updateCurrent(1);
};
</script>

<style scoped>
/* 可以添加额外的样式覆盖 */
</style>