<template>
  <div class="situation-view-container" :class="{ 'assistant-expanded': assistantExpanded }">
    <div class="main-content-wrapper">
      <TopControlBar 
        :current-mode="currentMode" 
        @modeChange="handleModeChange" 
      />
      
      <LeftPanel 
        @collapseChange="handleLeftPanelCollapseChange" 
        ref="leftPanelRef"
      />
      
      <BottomPanel 
        :current-mode="currentMode"
        :left-panel-collapsed="leftPanelCollapsed"
        @heightChange="handleBottomPanelHeightChange"
        ref="bottomPanelRef"
      />
    </div>
    
    <AIAssistant 
      :current-mode="currentMode"
      :bottom-panel-height="bottomPanelHeight"
      :bottom-panel-collapsed="bottomPanelCollapsed"
      @panelChange="handleAIAssistantChange"
      ref="aiAssistantRef"
    />
  </div>
</template>

<script setup>
import { ref, watch, onMounted, nextTick } from 'vue';
import TopControlBar from './TopControlBar.vue';
import LeftPanel from './LeftPanel.vue';
import BottomPanel from './BottomPanel.vue';
import AIAssistant from './AIAssistant.vue';

// 状态管理
const currentMode = ref('edit');
const leftPanelCollapsed = ref(false);
const assistantExpanded = ref(false);
const leftPanelRef = ref(null);
const bottomPanelRef = ref(null);
const aiAssistantRef = ref(null);
const bottomPanelHeight = ref(250);
const bottomPanelCollapsed = ref(false);

// 处理模式变更
const handleModeChange = (mode) => {
  currentMode.value = mode;
};

// 处理左侧面板折叠状态变更
const handleLeftPanelCollapseChange = (collapsed) => {
  console.log('左侧面板折叠状态变化 (situationView):', collapsed);
  leftPanelCollapsed.value = collapsed;
  
  // 强制进行界面更新
  nextTick(() => {
    // 在nextTick中再次确认状态已经正确更新
    console.log('状态已更新，当前左侧面板状态:', leftPanelCollapsed.value ? '收起' : '展开');
    
    // 手动触发一个resize事件，以便所有组件可以响应布局变化
    window.dispatchEvent(new Event('resize'));
  });
};

// 处理底部面板高度变化
const handleBottomPanelHeightChange = (height) => {
  console.log('底部面板高度变化:', height);
  bottomPanelHeight.value = height;
  bottomPanelCollapsed.value = height <= 40;
  
  // 更新CSS变量以供AI助手按钮使用
  document.documentElement.style.setProperty('--bottom-panel-height', `${height}px`);
  
  // 强制进行界面更新
  nextTick(() => {
    window.dispatchEvent(new Event('resize'));
  });
};

// 处理AI助手面板变化
const handleAIAssistantChange = (expanded) => {
  console.log('AI助手面板状态变化:', expanded ? '展开' : '收起');
  assistantExpanded.value = expanded;
  
  // 添加更多的调试信息
  console.log('当前容器类名:', expanded ? '添加assistant-expanded' : '移除assistant-expanded');
  
  // 强制进行界面更新
  nextTick(() => {
    console.log('AI助手状态更新后的界面宽度:', document.querySelector('.main-content-wrapper')?.offsetWidth);
    window.dispatchEvent(new Event('resize'));
  });
};

// 监听左侧面板折叠状态变化，确保所有依赖组件都能正确响应
watch(leftPanelCollapsed, (newValue) => {
  console.log('监听到左侧面板折叠状态变化:', newValue ? '收起' : '展开');
  
  // 确保DOM已更新后再触发resize事件
  nextTick(() => {
    // 手动触发一个window resize事件，以便其他组件可以响应
    window.dispatchEvent(new Event('resize'));
  });
});

// 组件挂载时进行初始化
onMounted(() => {
  console.log('情况视图组件已挂载，初始左侧面板状态:', leftPanelCollapsed.value ? '收起' : '展开');
  
  // 设置初始CSS变量
  document.documentElement.style.setProperty('--bottom-panel-height', `${bottomPanelHeight.value}px`);
  
  // 确保初始状态一致性
  nextTick(() => {
    window.dispatchEvent(new Event('resize'));
  });
});
</script>

<style>
.situation-view-container {
  position: relative;
  width: 100%;
  height: 100%;
  overflow: hidden;
}

.main-content-wrapper {
  position: relative;
  height: 100%;
  width: 100%;
  transition: width 0.3s ease;
}

/* 当AI助手展开时，让主内容区域适当缩小 */
.situation-view-container.assistant-expanded .main-content-wrapper {
  width: calc(100% - 400px);
}
</style>