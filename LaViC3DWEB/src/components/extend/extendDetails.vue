<template>
  <div class="bg-white text-base-content" style="overflow-y: auto; height: 100vh;">
    <!-- 主内容区 -->
    <!-- max-w-5xl -->
    <div class="container mx-auto px-6 py-6">
      <!-- 返回导航和标题 -->
      <div class="mb-8">
        <div class="daisy-breadcrumbs text-sm mb-2">
          <ul>
            <li><a @click="goBack" class="hover:text-primary transition-colors duration-200 flex items-center gap-1">
              <i class="fas fa-arrow-left text-xs"></i>插件列表
            </a></li>
            <li class="font-medium">{{ pluginData.pluginObjectSetting?.pluginNoteI18n || '插件详情' }}</li>
          </ul>
        </div>
        <div class="flex flex-col md:flex-row md:items-center justify-between">
          <div>
            <h1 class="text-2xl font-bold text-primary flex items-center">
              <i class="fas fa-plug mr-3 text-primary"></i>
              {{ pluginData.pluginObjectSetting?.pluginNoteI18n || '插件详情' }}
            </h1>
          </div>
        </div>
      </div>

      <!-- 插件内容卡片网格 -->
      <div class="grid grid-cols-1 gap-6">
        <!-- 简介部分 -->
        <div class="daisy-card bg-base-100 shadow-xl hover:shadow-2xl transition-shadow duration-300 border border-base-200">
          <div class="daisy-card-body">
            <h2 class="daisy-card-title text-xl text-primary">
              <i class="fas fa-info-circle mr-2"></i>简介
            </h2>
            <div class="divider my-2"></div>
            <p class="text-base-content leading-relaxed">{{ pluginData.pluginObjectSetting?.pluginDescription?.introduction }}</p>
          </div>
        </div>

        <!-- 核心功能部分 -->
        <div class="daisy-card bg-base-100 shadow-xl hover:shadow-2xl transition-shadow duration-300 border border-base-200">
          <div class="daisy-card-body">
            <h2 class="daisy-card-title text-xl text-primary">
              <i class="fas fa-cogs mr-2"></i>核心功能
            </h2>
            <div class="divider my-2"></div>
            <div class="grid grid-cols-1 md:grid-cols-3 gap-4">
              <div v-for="(item, index) in pluginData.pluginObjectSetting?.pluginDescription?.coreFunctions" :key="index" 
                   class="flex items-center p-4 transition-all hover:bg-base-200 rounded-lg border border-base-200">
                <div class="daisy-badge daisy-badge-primary text-white mr-3 h-8 w-8 flex items-center justify-center rounded-full">
                  <i class="fas fa-star"></i>
                </div>
                <span class="font-medium">{{ item }}</span>
              </div>
            </div>
          </div>
        </div>

        <!-- 支持的功能列表 -->
        <div class="daisy-card bg-base-100 shadow-xl hover:shadow-2xl transition-shadow duration-300 border border-base-200">
          <div class="daisy-card-body">
            <h2 class="daisy-card-title text-xl text-primary">
              <i class="fas fa-list-check mr-2"></i>支持的功能列表
            </h2>
            <div class="divider my-2"></div>
            <div class="grid grid-cols-1 md:grid-cols-3 gap-4">
              <div v-for="(item, index) in pluginData.pluginObjectSetting?.pluginDescription?.functions" :key="index" 
                   class="flex items-center p-4 hover:bg-base-200 rounded-lg border border-base-200 transition-colors duration-200">
                <div class="daisy-badge daisy-badge-success mr-3">
                  <i class="fas fa-check"></i>
                </div>
                <span>{{ item }}</span>
              </div>
            </div>
          </div>
        </div>

        <!-- 应用场景部分 -->
        <div class="daisy-card bg-base-100 shadow-xl hover:shadow-2xl transition-shadow duration-300 border border-base-200">
          <div class="daisy-card-body">
            <h2 class="daisy-card-title text-xl text-primary">
              <i class="fas fa-sitemap mr-2"></i>应用场景
            </h2>
            <div class="divider my-2"></div>
            <div class="grid grid-cols-1 md:grid-cols-3 gap-6">
              <div v-for="(item, index) in pluginData.pluginObjectSetting?.pluginDescription?.applicationScenarios" :key="index" 
                   class="daisy-card bg-base-200 shadow-sm hover:shadow-md transition-all border border-base-300">
                <div class="daisy-card-body p-5">
                  <div class="text-primary text-xl">
                    <i class="fas fa-globe"></i>
                  </div>
                  <h3 class="font-bold text-lg">{{ item }}</h3>
                </div>
              </div>
            </div>
          </div>
        </div>

        <!-- 典型应用部分 -->
        <div class="daisy-card bg-base-100 shadow-xl hover:shadow-2xl transition-shadow duration-300 border border-base-200">
          <div class="daisy-card-body">
            <h2 class="daisy-card-title text-xl text-primary">
              <i class="fas fa-rocket mr-2"></i>典型应用
            </h2>
            <div class="divider my-2"></div>
            <div class="grid grid-cols-1 md:grid-cols-3 gap-6">
              <div v-for="(item, index) in pluginData.pluginObjectSetting?.pluginDescription?.application" :key="index" 
                   class="daisy-card bg-base-200 shadow-sm hover:shadow-md transition-all border border-base-300 hover:border-primary">
                <div class="daisy-card-body p-5">
                  <div class="text-secondary text-xl">
                    <i class="fas fa-lightbulb"></i>
                  </div>
                  <h3 class="font-bold text-lg">{{ item }}</h3>
                </div>
              </div>
            </div>
          </div>
        </div>

        <!-- 技术参数部分 -->
        <div class="daisy-card bg-base-100 shadow-xl hover:shadow-2xl transition-shadow duration-300 border border-base-200">
          <div class="daisy-card-body">
            <h2 class="daisy-card-title text-xl text-primary">
              <i class="fas fa-microchip mr-2"></i>技术参数
            </h2>
            <div class="divider my-2"></div>
            <div class="overflow-x-auto">
              <div class="grid grid-cols-1 md:grid-cols-2 lg:grid-cols-3 gap-4">
                <div v-for="(item, index) in pluginData.pluginObjectSetting?.pluginDescription?.parameters" :key="index"
                     class="p-4 rounded-lg border border-base-200 hover:border-primary transition-colors duration-200 bg-base-100 flex flex-col">
                  <div class="font-medium text-lg text-primary-focus">
                    {{ item.name || '-- ' }}
                  </div>
                  <div class="divider my-1"></div>
                  <div class="bg-base-200 text-base-content rounded-lg p-3 font-mono text-sm">
                    {{ item.value || '--' }}
                  </div>
                </div>
              </div>
            </div>
          </div>
        </div>

        <!-- 使用步骤部分 -->
        <div class="daisy-card bg-base-100 shadow-xl hover:shadow-2xl transition-shadow duration-300 border border-base-200">
          <div class="daisy-card-body">
            <h2 class="daisy-card-title text-xl text-primary">
              <i class="fas fa-list-ol mr-2"></i>快速启动步骤
            </h2>
            <div class="divider my-2"></div>
            <ul class="daisy-steps daisy-steps-vertical">
              <li v-for="(item, index) in pluginData.pluginObjectSetting?.pluginDescription?.callSteps" :key="index" 
                  :data-content="index + 1" class="daisy-step daisy-step-primary">
                <div class="ml-4 p-4 border-l-2 border-primary">
                  {{ item }}
                </div>
              </li>
            </ul>
          </div>
        </div>

        <!-- 常见问题部分 -->
        <div class="daisy-card bg-base-100 shadow-xl hover:shadow-2xl transition-shadow duration-300 border border-base-200">
          <div class="daisy-card-body">
            <h2 class="daisy-card-title text-xl text-primary">
              <i class="fas fa-circle-question mr-2"></i>常见问题
            </h2>
            <div class="divider my-2"></div>
            <div class="space-y-4">
              <div v-for="(item, index) in pluginData.pluginObjectSetting?.pluginDescription?.faq" :tabindex="index" :key="index" 
                   class="daisy-collapse daisy-collapse-arrow border border-base-200 bg-base-100 rounded-box hover:border-primary transition-colors duration-200">
                <input type="checkbox" class="peer" /> 
                <div class="daisy-collapse-title text-base font-medium flex items-center">
                  <i class="fas fa-question-circle text-primary mr-3"></i>
                  {{ item.question }}
                </div>
                <div class="daisy-collapse-content"> 
                  <p class="pl-7 py-3">{{ item.solution }}</p>
                </div>
              </div>
            </div>
          </div>
        </div>
      </div>

      <!-- 下载按钮 -->
      <div class="flex justify-center mt-12 mb-8">
        <button @click="downloadPlugin" class="daisy-btn daisy-btn-primary daisy-btn-lg gap-3 px-8">
          <i class="fas fa-download"></i>
          下载完整工程模板
        </button>
      </div>
    </div>
  </div>
</template>

<script setup>
import { ref, onMounted, computed } from 'vue';
import { useRouter, useRoute } from 'vue-router';
import { getPluginByTypeAndName } from '../../utils/cesium';
import { message } from 'ant-design-vue';

const router = useRouter();
const route = useRoute();

// 主题切换
const currentTheme = ref('gaea');
// 插件数据
const pluginData = ref({});
// 插件类型
const pluginType = computed(() => {
  return route.query.type || '';
});

const downloadPlugin = () => {
  console.log('下载插件');
};

// 从本地存储获取插件数据
const getPluginData = () => {
  try {
    getPluginByTypeAndName({
      pluginName: route.query.pluginName,
      pluginType: route.query.type
    }).then(res => {
      if(res.code === 200) {
        pluginData.value = res.data;
      } else {
        message.error(res.message);
      }
    })
  } catch (error) {
    console.error('获取插件数据失败:', error);
  }
};

// 返回上一页
const goBack = () => {
  router.push('/extendStory');
};

// 格式化日期
const formatDate = (timestamp) => {
  if (!timestamp) return '-';
  const date = new Date(timestamp);
  return date.toLocaleString();
};

onMounted(() => {
  // 获取插件数据
  getPluginData();

  // 初始化主题切换按钮
  const themeToggleDesktop = document.getElementById('theme-toggle-desktop');
  if (themeToggleDesktop) {
    themeToggleDesktop.addEventListener('click', toggleTheme);
  }
  
  // 检查本地存储中的主题设置
  const savedTheme = localStorage.getItem('theme');
  if (savedTheme) {
    document.documentElement.setAttribute('data-theme', savedTheme);
    currentTheme.value = savedTheme;
    updateThemeIcons();
  }
});

// 切换主题函数
const toggleTheme = () => {
  currentTheme.value = currentTheme.value === 'gaea' ? 'gaea-dark' : 'gaea';
  document.documentElement.setAttribute('data-theme', currentTheme.value);
  localStorage.setItem('theme', currentTheme.value);
  updateThemeIcons();
};

// 更新主题图标显示
const updateThemeIcons = () => {
  const isDark = currentTheme.value === 'gaea-dark';
  const lightIcons = document.querySelectorAll('.theme-icon-light');
  const darkIcons = document.querySelectorAll('.theme-icon-dark');
  
  lightIcons.forEach(icon => {
    icon.classList.toggle('hidden', isDark);
  });
  
  darkIcons.forEach(icon => {
    icon.classList.toggle('hidden', !isDark);
  });
  
  const themeTexts = document.querySelectorAll('.theme-text');
  themeTexts.forEach(text => {
    text.textContent = isDark ? '切换到亮色' : '切换到暗色';
  });
};
</script>

<style>
/* 导入外部CSS */
@import url('https://cdnjs.cloudflare.com/ajax/libs/font-awesome/6.4.0/css/all.min.css');

/* 自定义主题颜色 */
:root[data-theme="gaea"] {
  --primary: #4a6c6f;
  --primary-focus: #395657;
  --primary-content: #ffffff;
  
  --secondary: #6d8c8e;
  --secondary-focus: #5a7476;
  --secondary-content: #ffffff;
  
  --accent: #8db0b3;
  --accent-focus: #7a9b9e;
  --accent-content: #ffffff;
  
  --base-100: #ffffff;
  --base-200: #f2f7f7;
  --base-300: #e5eded;
  --base-content: #1f3335;
}

:root[data-theme="gaea-dark"] {
  --primary: #5a8589;
  --primary-focus: #476a6d;
  --primary-content: #ffffff;
  
  --secondary: #78a0a3;
  --secondary-focus: #658789;
  --secondary-content: #ffffff;
  
  --accent: #9bbec1;
  --accent-focus: #88a9ac;
  --accent-content: #ffffff;
  
  --base-100: #1a2627;
  --base-200: #243536;
  --base-300: #304446;
  --base-content: #e0e9ea;
}

/* 添加过渡效果 */
.daisy-card {
  transition: all 0.3s ease;
}

/* 滚动条样式优化 */
::-webkit-scrollbar {
  width: 8px;
  height: 8px;
}

::-webkit-scrollbar-track {
  background: var(--base-200);
}

::-webkit-scrollbar-thumb {
  background: var(--primary);
  border-radius: 4px;
}

::-webkit-scrollbar-thumb:hover {
  background: var(--primary-focus);
}

/* 添加阴影悬停效果 */
.hover-shadow {
  transition: box-shadow 0.3s ease;
}

.hover-shadow:hover {
  box-shadow: 0 10px 25px -5px rgba(0, 0, 0, 0.1), 0 10px 10px -5px rgba(0, 0, 0, 0.04);
}

/* 面包屑导航 */
.daisy-breadcrumbs li:not(:last-child):after {
  content: '›';
  opacity: 0.5;
  margin-left: 0.5rem;
  margin-right: 0.5rem;
}

/* 分隔线样式 */
.divider {
  height: 1px;
  background-color: var(--base-200);
  margin: 0.75rem 0;
}
</style>