<template>
  <div class="dialogue-details-page bg-white h-screen flex overflow-hidden">
    <!-- 左侧历史记录导航 -->
    <!-- <div class="nav-sidebar border-r border-gray-200 flex-shrink-0 overflow-hidden"
         :class="{ 'nav-collapsed': !isNavExpanded, 'nav-expanded': isNavExpanded }">
      <ChatHistoryNavigation :botId="botId" :conversName="''" :selectedConversationId="selectedConversationId"
        @selectConversation="handleSelectConversation" @collapseNavigation="toggleNavigation" @newChat="handleNewChat" ref="historyNavRef" />
    </div> -->

    <!-- 右侧主内容区域 -->
    <div class="flex flex-col flex-1 h-screen">
      <!-- 顶部导航栏 -->
      <div class="sticky top-0 z-20 flex items-center justify-between px-4 py-3 bg-base-100/80 backdrop-blur border-b border-base-200 shadow-sm flex-shrink-0">
        <div class="flex items-center space-x-3">
          <!-- 左侧导航切换按钮 -->
          <!-- <button @click="toggleNavigation" v-if="!isNavExpanded" class="daisy-btn daisy-btn-sm daisy-btn-ghost mr-3"
            title="展开历史会话记录列表">
          <svg t="1753234400628" class="icon" viewBox="0 0 1024 1024" version="1.1" xmlns="http://www.w3.org/2000/svg" p-id="8337" width="14" height="14"><path d="M849.92 981.333333H175.658667A132.736 132.736 0 0 1 42.666667 848.597333V175.36A132.736 132.736 0 0 1 175.658667 42.666667H849.92C921.898667 42.666667 981.333333 102.016 981.333333 175.402667v673.152C981.333333 922.026667 921.898667 981.333333 849.92 981.333333zM175.658667 136.362667a38.698667 38.698667 0 0 0-39.125334 39.04v673.152c0 21.888 17.194667 39.082667 39.125334 39.082666H849.92a38.698667 38.698667 0 0 0 39.125333-39.04V175.36c-1.578667-21.845333-18.773333-39.04-39.125333-39.04H175.658667z" fill="#2c2c2c" p-id="8338"></path><path d="M374.314667 957.866667a46.08 46.08 0 0 1-46.933334-46.805334V111.36a46.08 46.08 0 0 1 46.933334-46.890667c26.624 0 46.933333 20.309333 46.933333 46.890667v799.658667a46.08 46.08 0 0 1-46.933333 46.848z" fill="#2c2c2c" p-id="8339"></path></svg>
          </button> -->

          <button @click="goBack" title="返回" class="daisy-btn daisy-btn-ghost daisy-btn-sm">
            <i class="fa-solid fa-arrow-left"></i>
            返回
          </button>
          <!-- <h1 class="text-xl font-bold text-base-content">AI对话详情</h1> -->
        </div>
        <div class="flex items-center space-x-2">
          <span class="text-sm text-base-content/60">{{ formatTime(new Date()) }}</span>
        </div>
      </div>

      <!-- 聊天消息区域 - 单独可滚动 -->
      <div class="flex-1 overflow-y-auto bg-base-200/30" ref="chatContainer">
                <div class="max-w-5xl mx-auto p-6 space-y-6">
          <!-- 统一消息列表 -->
          <div v-for="(msg, index) in allMessages" :key="`msg-${index}`" class="mb-4">
            <!-- 只有当msg存在时才渲染 -->
            <div v-if="msg">
              <!-- 用户消息 -->
              <div v-if="msg.isUser" class="daisy-chat justify-end">
              <div class="daisy-chat-bubble daisy-chat-bubble-primary shadow-md ring-1 ring-primary/20">
                <!-- 设置白色字体 -->
                <div class="whitespace-pre-wrap text-white">{{ processMessageContent(msg.content) }}</div>
                <!-- 显示上传的文件 -->
                <div v-if="msg.files && msg.files.length > 0" class="mt-3 space-y-2">
                  <div class="text-xs opacity-75">附件：</div>
                  <div class="space-y-1">
                    <div v-for="(file, fileIndex) in msg.files" :key="fileIndex"
                      class="flex items-center space-x-2 bg-white/20 rounded px-2 py-1 text-xs">
                      <i class="fa-solid fa-file"></i>
                      <span>{{ file.name }}</span>
                      <span class="opacity-75">({{ formatFileSize(file.size) }})</span>
                    </div>
                  </div>
                </div>
              </div>
            </div>

            <!-- AI消息 -->
            <div v-else class="daisy-chat" style="align-items: flex-start;">
              <div class="">
                <div class="w-10 h-10 rounded-full bg-primary flex items-center justify-center text-primary-content">
                  <i class="fa-solid fa-robot text-sm" style="margin: 0; padding: 0;"></i>
                </div>
              </div>
              <div class="daisy-chat-bubble bg-base-100/90 text-base-content border border-base-300 shadow-sm ring-1 ring-base-300/40">
                <!-- 深度思考折叠面板 - 按步骤分组 -->
                <div v-if="msg.steps && msg.steps.length > 0" class="mb-4">
                  <!-- 深度思考加载状态 -->
                  <div v-if="(msg.isLoading || (isLoading && !msg.isHistorical)) && !msg.content" class="flex items-center space-x-2 mb-3">
                    <LoadingOutlined />
                    <span>AI 深度思考中...</span>
                  </div>
                  
                  <!-- 按node分组的步骤面板 -->
                  <div class="space-y-2">
                    <div 
                      v-for="(stepGroup, nodeName) in getGroupedSteps(msg.steps)" 
                      :key="nodeName"
                      class="daisy-collapse daisy-collapse-arrow border border-base-300 bg-base-100 rounded-lg shadow-sm hover:shadow-md transition-shadow"
                    >
                      <input type="checkbox" :checked="false" />
                      <div class="daisy-collapse-title text-sm font-medium text-base-content">
                        <!-- 根据步骤组状态显示不同图标 -->
                        <i class="fa-solid fa-check-circle mr-2 text-green-600"></i>
                        
                        <span class="text-green-600">{{ nodeName }}</span>
                        <!-- <span class="text-xs opacity-60 ml-2">({{ stepGroup.length }} 条)</span> -->
                      </div>
                      <div class="daisy-collapse-content">
                        <div class="pt-2">
                          <!-- 渲染该步骤的思考内容 -->
                          <div class="prose prose-sm max-w-none text-base-content bg-base-100 p-3 rounded" 
                               v-html="renderStepGroupContent(stepGroup)"></div>
                        </div>
                      </div>
                    </div>
                  </div>
                </div>

                <!-- 错误消息显示 -->
                <div v-if="msg.errors && msg.errors.length > 0" class="mb-4">
                  <div v-for="(error, errorIndex) in msg.errors" :key="errorIndex" 
                       class="bg-red-50 border border-red-200 rounded-lg p-3 mb-2">
                    <div class="flex items-start space-x-2">
                      <i class="fa-solid fa-exclamation-triangle text-red-500 mt-1"></i>
                      <div class="flex-1">
                        <div class="text-red-700 font-medium text-sm">错误</div>
                        <div class="text-red-600 text-sm mt-1">{{ error.content }}</div>
                      </div>
                    </div>
                  </div>
                </div>

                <!-- AI回复内容 -->
                <div v-if="msg.content" class="prose prose-sm max-w-none text-base-content">
                  <div v-html="msg.isHistorical ? md.render(processMessageContent(msg.content)) : renderMarkdown(processMessageContent(msg.content))"></div>
                </div>

                <!-- 加载状态 - 仅在没有步骤时显示 -->
                <div v-if="(msg.isLoading || (isLoading && !msg.isHistorical)) && !msg.content && (!msg.steps || msg.steps.length === 0)" class="flex items-center space-x-2">
                  <LoadingOutlined />
                  <span>AI 深度思考中...</span>
                </div>
              </div>
            </div>

            <!-- 卡片显示 - 移到消息气泡外面 -->
            <div v-if="!msg.isUser && msg.content && getMessageCards(msg.content).length > 0" class="mt-4 ml-14 mr-4">
              <div v-for="card in getMessageCards(msg.content)" :key="`${card.type}_${card.id}`" class="scenario-card">
                <!-- 想定卡片 -->
                <div v-if="card.type === 'scenario'" class="scenario-card-content">
                  <!-- 背景图片 -->
                  <div class="scenario-card-bg">
                    <img :src="card.iconUrl" :alt="card.title" class="w-full h-32 object-cover">
                    <div class="scenario-card-overlay"></div>
                  </div>
                  
                  <!-- 卡片内容 -->
                  <div class="scenario-card-body">
                    <div class="scenario-card-header">
                      <h3 class="scenario-card-title">{{ card.title }}</h3>
                    </div>
                    
                    <p class="scenario-card-description">{{ card.description }}</p>
                    
                    <div class="scenario-card-footer">
                      <div class="scenario-card-actions">
                        <span v-if="card.createTime" class="scenario-card-time">
                          想定ID: {{ card.id }}
                        </span>
                        <button 
                          @click="handleViewScenario(card)"
                          class="scenario-card-button"
                        >
                          进入想定 →
                        </button>
                      </div>
                    </div>
                  </div>
                </div>
              </div>
            </div>
          </div>

          <!-- 用户消息下的卡片显示 -->
          <div v-if="msg.isUser && msg.content && getMessageCards(msg.content).length > 0" class="mt-4 mr-14 ml-4">
            <div v-for="card in getMessageCards(msg.content)" :key="`user-${card.type}_${card.id}`" class="scenario-card">
              <!-- 同样的卡片结构 -->
              <div v-if="card.type === 'scenario'" class="scenario-card-content">
                <!-- 背景图片 -->
                <div class="scenario-card-bg">
                  <img :src="card.iconUrl" :alt="card.title" class="w-full h-32 object-cover">
                  <div class="scenario-card-overlay"></div>
                </div>
                
                <!-- 卡片内容 -->
                <div class="scenario-card-body">
                  <div class="scenario-card-header">
                    <h3 class="scenario-card-title">{{ card.title }}</h3>
                  </div>
                  
                  <p class="scenario-card-description">{{ card.description }}</p>
                  
                  <div class="scenario-card-footer">
                    <div class="scenario-card-actions">
                      <span v-if="card.createTime" class="scenario-card-time">
                        想定ID: {{ card.id }}
                      </span>
                      <button 
                        @click="handleViewScenario(card)"
                        class="scenario-card-button"
                      >
                        进入想定 →
                      </button>
                    </div>
                  </div>
                </div>
              </div>
            </div>
          </div>
        </div>
        </div>
      </div>

      <!-- 底部输入区域（继续对话） -->
      <div class="border-t border-base-200 flex-shrink-0 bg-base-100/80 backdrop-blur">
        <div class="max-w-4xl mx-auto p-4">
          <!-- 文件显示区域 -->
          <div v-if="newUploadedFiles.length > 0" class="mb-4">
            <div class="grid grid-cols-1 md:grid-cols-2 lg:grid-cols-3 gap-3">
              <div v-for="(file, index) in newUploadedFiles" :key="index"
                class="daisy-card daisy-card-border bg-base-100/90 border border-base-300/60 shadow-sm transition hover:shadow-md">
                <div class="daisy-card-body p-3">
                  <div class="flex items-center">
                    <div class="flex-shrink-0 mr-3">
                      <div class="w-8 h-8 bg-warning/20 rounded-lg flex items-center justify-center">
                        <i class="fa-solid fa-file text-warning"></i>
                      </div>
                    </div>
                    <div class="flex-1 min-w-0">
                      <p class="text-sm font-medium text-base-content truncate" :title="file.name">{{ file.name }}</p>
                      <p class="text-xs text-base-content/60">{{ formatFileSize(file.size) }}</p>
                    </div>
                    <button @click="removeNewFile(index)" class="daisy-btn daisy-btn-ghost daisy-btn-xs">
                      <i class="fa-solid fa-times"></i>
                    </button>
                  </div>
                </div>
              </div>
            </div>
          </div>

          <!-- 输入区域 -->
          <div class="daisy-card bg-base-100/80 border border-base-300/60 shadow-sm backdrop-blur">
            <div class="daisy-card-body p-2 ring-1 ring-base-300/50 rounded-xl focus-within:ring-2 focus-within:ring-primary/40 transition">
              <MentionInput 
                ref="mentionInputRef"
                v-model="newMessage" 
                :mention-config="mentionConfig"
                :parent-context-props="{ currentScenarioId: route.query.simulationSig }" 
                placeholder="继续对话，输入 @ 选择实例"
                @mention-selected="handleMentionCompletion" 
                @keydown="handleInputKeyDown"
                class="w-full resize-none outline-none bg-transparent text-base-content placeholder:text-base-content/50" />

              <div class="daisy-card-actions justify-between mt-2">
                <div class="flex items-center space-x-2">
                  <input ref="newFileInput" type="file" accept=".txt,.pdf,.doc,.docx,.md,.json,.html" multiple
                    @change="handleNewFileSelect" class="hidden" />
                  <div class="daisy-tooltip">
                    <div class="daisy-tooltip-content">
                      <div class="text-left">
                        <div>
                          文件数量：最多1个
                        </div>
                        <div>
                          文件大小：不超过10MB
                        </div>
                        <div>
                          文件类型：txt、pdf、doc、docx、md、json、html
                        </div>
                      </div>
                    </div>
                    <button @click="$refs.newFileInput.click()" class="daisy-btn daisy-btn-ghost daisy-btn-sm daisy-btn-square hover:bg-base-200/60">
                      <i class="fa-solid fa-paperclip"></i>
                    </button>
                  </div>
                </div>

                <button 
                  v-if="!isLoading" 
                  @click="sendNewMessage" 
                  :disabled="!canSubmitNew" 
                  class="daisy-btn daisy-btn-primary daisy-btn-sm shadow-md"
                >
                  发送
                </button>
                <button 
                  v-else 
                  @click="cancelRequest" 
                  class="daisy-btn daisy-btn-error daisy-btn-sm"
                >
                  <span class="loading loading-spinner loading-xs mr-2"></span>
                  终止
                </button>
              </div>
            </div>
          </div>
        </div>
      </div>

    </div>
  </div>
</template>

<script setup>
import { ref, computed, onMounted, onUnmounted, nextTick, watch, reactive } from 'vue';
import { useStore } from 'vuex';
import { useRoute, useRouter } from 'vue-router';
import { message } from 'ant-design-vue';
import MentionInput from '../Common/MentionInput.vue';
import ChatHistoryNavigation from './ChatHistoryNavigation.vue';
import MarkdownIt from 'markdown-it';
import { getMsgByConversationId, getSimulationById } from '../../utils/cesium.js';
import { LoadingOutlined } from '@ant-design/icons-vue';

const store = useStore();
const route = useRoute();
const router = useRouter();

// Markdown渲染器
const md = new MarkdownIt({
  html: true,
  linkify: true,
  breaks: true, // 启用换行符识别
  typographer: true
});

// 响应式数据
const userName = ref(sessionStorage.getItem('userName') || 'User');
const userMessage = ref('');
const uploadedFiles = ref([]);
const aiMessage = ref('');
const isLoading = ref(false);
const messageTime = ref(new Date());
const aiResponseTime = ref(null);
const newMessage = ref('');
const newUploadedFiles = ref([]);
const chatContainer = ref(null);
const newFileInput = ref(null);
const mentionInputRef = ref(null);
const stepInfoMessages = ref([]);
const errorMessages = ref([]);
const historyMessages = ref([]);
const currentConversationMessages = ref([]);

// 卡片相关数据
const cardData = ref(new Map()); // 存储卡片数据的Map，key为卡片标识，value为卡片数据

// 对话状态缓存 - 用于保存切换对话时的状态（暂未使用）
// const conversationStateCache = ref(new Map());

// 历史记录导航相关
const historyNavRef = ref(null);
const selectedConversationId = ref('');
const isNavExpanded = ref(true);
const botId = ref(window.AI_BOT_ID_1 || '');

// 流式响应相关
let currentController = null;
let _messageId = 1;

// 内容显示相关

// MentionInput 配置
const mentionConfig = ref({
  triggerChar: '@',
  menuPlacement: 'bottom-start',
  allowMentions: true
});

// 计算属性
const canSubmitNew = computed(() => {
  return newMessage.value.trim().length > 0 || newUploadedFiles.value.length > 0;
});

// 统一的消息列表
const allMessages = computed(() => {
  const messages = [];
  
  // 添加历史消息，标记为历史消息
  historyMessages.value.forEach(msg => {
    messages.push({
      ...msg,
      isHistorical: true
    });
  });
  
  // 添加当前对话消息
  currentConversationMessages.value.forEach(msg => {
    messages.push({
      ...msg,
      isHistorical: false
    });
  });
  
  // 添加初始会话消息（兼容旧逻辑）
  if (userMessage.value && historyMessages.value.length === 0 && currentConversationMessages.value.length === 0) {
    // 添加初始用户消息
    messages.push({
      isUser: true,
      content: userMessage.value,
      files: uploadedFiles.value.map(file => ({
        name: file.name,
        size: file.size,
        type: file.type
      })),
      time: messageTime.value,
      isHistorical: false
    });
    
    // 添加初始AI消息
    if (aiMessage.value || isLoading.value) {
      messages.push({
        isUser: false,
        content: aiMessage.value,
        time: aiResponseTime.value || new Date(),
        isLoading: isLoading.value,
        steps: stepInfoMessages.value,
        errors: errorMessages.value,
        isHistorical: false
      });
    }
  }

  // 如果没有任何消息，显示默认欢迎语
  if (messages.length === 0 && selectedConversationId.value) {
    messages.push({
      isUser: false,
      content: '您好，我是AI助手，有什么可以帮您的吗？',
      time: new Date(),
      isHistorical: false,
      steps: [],
      errors: []
    });
  }
  
  // 按时间排序
  return messages.sort((a, b) => {
    const timeA = new Date(a.time || 0).getTime();
    const timeB = new Date(b.time || 0).getTime();
    return timeA - timeB;
  });
});

// 文件上传配置
const FILE_CONFIG = {
  maxFiles: 1,
  maxSizeBytes: 10 * 1024 * 1024, // 10MB
  allowedTypes: ['.txt', '.pdf', '.doc', '.docx', '.md', '.json', '.html']
};

// 方法
const goBack = () => {
  // 清除当前选中的对话状态
  selectedConversationId.value = '';

  router.push({
    path: '/scenarioCaseDetails',
    query: {
      // 添加参数表示从详情页返回，用于清除选中状态
      clearSelection: '1'
    }
  });
};

const formatTime = (date) => {
  if (!date) return '';
  return new Date(date).toLocaleTimeString('zh-CN', {
    hour: '2-digit',
    minute: '2-digit'
  });
};

const formatFileSize = (bytes) => {
  if (bytes === 0) return '0 Bytes';
  const k = 1024;
  const sizes = ['Bytes', 'KB', 'MB', 'GB'];
  const i = Math.floor(Math.log(bytes) / Math.log(k));
  return parseFloat((bytes / Math.pow(k, i)).toFixed(2)) + ' ' + sizes[i];
};

const handleMentionCompletion = (mentionData) => {
  console.log('Mention selected:', mentionData);
};

const handleInputKeyDown = (event) => {
  if (event.key === 'Enter' && !event.shiftKey) {
    event.preventDefault();
    if (newMessage.value.trim() && !isLoading.value) {
      sendNewMessage();
    }
  }
};

const scrollToBottom = () => {
  nextTick(() => {
    if (chatContainer.value) {
      chatContainer.value.scrollTop = chatContainer.value.scrollHeight;
    }
  });
};

// 解析SSE数据
const parseSSEData = (line) => {
  try {
    // 处理 'data:' 格式（可能带空格也可能不带空格）
    if (line.startsWith('data:')) {
      let jsonStr;
      if (line.startsWith('data: ')) {
        jsonStr = line.substring(6); // 'data: ' 后面的内容
      } else {
        jsonStr = line.substring(5); // 'data:' 后面的内容
      }
      
      if (jsonStr.trim() === '[DONE]') {
        return { type: 'done' };
      }
      
      const parsed = JSON.parse(jsonStr);
      return parsed;
    }
  } catch (error) {
    console.error('解析SSE数据失败:', error, '原始数据:', line);
  }
  return null;
};

// 解析内容 - 未使用，已注释
// const parseContent = (content) => {
//   // 简单的内容解析，可根据实际需要调整
//   return {
//     content: content,
//     reasoning: ''
//   };
// };

// 更新进度步骤 - 已废弃，使用stepInfoMessages代替
// const updateProgressSteps = (stepText, completed = false, active = false) => {
//   const existingIndex = progressSteps.value.findIndex(step => step.text === stepText);
//   
//   if (existingIndex >= 0) {
//     progressSteps.value[existingIndex] = { text: stepText, completed, active };
//   } else {
//     progressSteps.value.push({ text: stepText, completed, active });
//   }
// };

// 发送初始消息
const sendInitialMessage = async () => {
  if (!userMessage.value.trim()) {
    message.error('没有找到要发送的消息');
    return;
  }


  // 清空之前的消息
  stepInfoMessages.value = [];
  errorMessages.value = [];
  aiMessage.value = '';
  aiResponseTime.value = new Date();
  isLoading.value = true;

  // 重置模拟步骤状态
  Object.keys(simulatedSteps.value).forEach(stepName => {
    const step = simulatedSteps.value[stepName];
    step.active = false;
    step.completed = false;
  });

  // 准备文件数据
  const files = uploadedFiles.value.map(fileInfo => fileInfo.file || fileInfo);

  try {
    // 创建新的 AbortController
    currentController = new AbortController();
    const signal = currentController.signal;

    // 构建请求体
    const formData = new FormData();
    formData.append('botId', window.AI_BOT_ID_1);
    formData.append('content', userMessage.value);
    formData.append('conversationId', route.query.conversationId);
    formData.append('requestType', route.query.requestType || 'scenario_list_operation');

    // 添加文件
    files.forEach((file, index) => {
      if (file) {
        formData.append(`files[${index}]`, file);
      }
    });

    if (route.query.simulationSig) {
      formData.append('simulationSig', route.query.simulationSig);
    }

    const token = sessionStorage.getItem('token');

    const response = await fetch(`${window.BaseUrl}/lavic-core/chat`, {
      method: 'POST',
      headers: {
        'Authorization': 'admin-Token=' + token
      },
      body: formData,
      signal
    });

    // 注意：避免在详情页内修改路由参数导致二次渲染闪烁
    // 不再在此处 push/replace 路由，仅保持当前状态处理流式内容

    if (!response.ok) {
      throw new Error(`HTTP error! status: ${response.status}`);
    }


    // 处理流式响应
    const reader = response.body.getReader();
    const decoder = new TextDecoder();
    let isCompleted = false;
    let hasReceivedContent = false;
    let buffer = '';
    let accumulatedContent = '';

    try {
      while (!isCompleted) {
        const { done, value } = await reader.read();
        if (done) {
          break;
        }

        const chunk = decoder.decode(value, { stream: true });
        buffer += chunk;

        const lines = buffer.split('\n');
        buffer = lines.pop() || '';

        for (const line of lines) {
          if (line.trim()) {
            const messageData = parseSSEData(line);
            if (messageData) {
              hasReceivedContent = true;

              if (messageData.type === 'step_info' && messageData.content) {
                const content = messageData.content; // 保留原始内容，不使用trim()

                // 先标记同一node下之前的步骤为已完成
                stepInfoMessages.value.forEach(step => {
                  if (step.node === messageData.node && step.type === 'step_info') {
                    step.completed = true;
                  }
                });

                // 添加到步骤信息，包含node参数，新步骤标记为未完成（正在进行中）
                stepInfoMessages.value.push({
                  content: content,
                  type: 'step_info',
                  node: messageData.node, // 添加node参数
                  completed: false, // 新接收到的步骤标记为正在进行中
                  timestamp: new Date()
                });
                
                // step_info内容不应该显示在主回复区域，只在折叠面板中显示
              } else if (messageData.type === 'step_file' && messageData.content) {
                let fileInfo = '';
                if (typeof messageData.content === 'object') {
                  const file = messageData.content;
                  fileInfo = `📎 文件处理: ${file.sourceFileName || '未知文件'}`;
                  if (file.sourceFileType) {
                    fileInfo += ` (${file.sourceFileType.toUpperCase()})`;
                  }
                  if (file.sourceFileSize) {
                    const sizeKB = Math.round(parseInt(file.sourceFileSize) / 1024);
                    fileInfo += ` - ${sizeKB}KB`;
                  }
                } else {
                  fileInfo = `📎 ${messageData.content}`;
                }

                stepInfoMessages.value.push({
                  content: fileInfo,
                  type: 'step_file',
                  node: messageData.node, // 添加node参数
                  completed: true,
                  timestamp: new Date()
                });
                
                // 更新临时内容
                aiMessage.value = `正在处理文件: ${fileInfo}`;
                scrollToBottom();
              } else if (messageData.type === 'error' && messageData.content) {
                const errorContent = messageData.content.trim();
                
                errorMessages.value.push({
                  content: errorContent,
                  type: 'error',
                  timestamp: new Date()
                });

                // 只有当node不为null时才添加到步骤中，否则只在错误区域显示
                if (messageData.node) {
                  stepInfoMessages.value.push({
                    content: '❌ ' + errorContent,
                    type: 'error',
                    node: messageData.node,
                    completed: false,
                    timestamp: new Date()
                  });
                }
                scrollToBottom();
              } else if (messageData.type === 'answer' && messageData.content) {
                const content = messageData.content; // 不使用trim()保留原始格式
                accumulatedContent += content;
                
                // 直接更新aiMessage用于初始消息显示
                aiMessage.value = (aiMessage.value || '') + content;
                
                // 标记最后的步骤信息为完成
                if (stepInfoMessages.value.length > 0) {
                  const lastIndex = stepInfoMessages.value.length - 1;
                  if (stepInfoMessages.value[lastIndex].type !== 'error') {
                    stepInfoMessages.value[lastIndex].completed = true;
                  }
                }
              } else if (messageData.type === 'final_result' && messageData.content) {
                const content = messageData.content.trim();
                
                // 最终结果会覆盖之前的内容，无需额外处理
                
                aiMessage.value = content;
                
                // 处理卡片标记
                await processCardMarkers(content);

                // 标记所有非错误的步骤为完成
                stepInfoMessages.value.forEach((step) => {
                  if (step.type !== 'error') {
                    step.completed = true;
                  }
                });

                isCompleted = true;
                scrollToBottom();
              } else if (messageData.type === 'verbose' && messageData.content) {
                try {
                  const verboseContent = JSON.parse(messageData.content);
                  if (verboseContent.msg_type === 'generate_answer_finish') {
                    console.log('检测到生成完成信号');
                    isCompleted = true;
                    
                    // 只有在真正没有内容时才设置默认消息，避免覆盖final_result
                    if (!aiMessage.value || aiMessage.value.trim() === '') {
                      aiMessage.value = '回复已完成。';
                    }

                    // 标记所有非错误的步骤为完成
                    stepInfoMessages.value.forEach((step) => {
                      if (step.type !== 'error') {
                        step.completed = true;
                      }
                    });
                  }
                } catch (e) {
                  console.debug('解析verbose内容失败:', e);
                }
              }
            } else {
              console.log('解析SSE数据失败:', line);
            }
          }
        }
      }


      // 如果完成了请求但没有内容，添加提示信息
      if (!hasReceivedContent) {
        console.log('未收到任何内容，显示错误消息');
        aiMessage.value = '抱歉，未能获取到回答。请稍后再试。';
      } else if (!aiMessage.value || aiMessage.value.trim() === '') {
        console.log('收到内容但aiMessage为空，使用累积内容');
        aiMessage.value = accumulatedContent.trim() || '处理完成，但未收到具体回答内容。';
      } else if (aiMessage.value.startsWith('正在处理')) {
        console.log('最终消息仍是处理状态，更新为完成状态');
        aiMessage.value = accumulatedContent.trim() || '处理已完成。';
      }

      // 只有在真正没有内容时才设置默认消息，避免覆盖final_result
      if (!aiMessage.value || aiMessage.value.trim() === '') {
        aiMessage.value = '回复已完成。';
      }


    } catch (error) {
      if (error.name === 'AbortError') {
        console.log('请求被中止');
        aiMessage.value = '对话已被终止。如需继续，请重新发送问题。';
      } else {
        console.error('读取流数据错误:', error);
        aiMessage.value = '连接中断，请刷新页面后重试。';
      }
      throw error;
    } finally {
      reader.releaseLock();
    }

  } catch (error) {
    if (error.name !== 'AbortError') {
      console.error('发送消息失败:', error);
      aiMessage.value = '请求失败，可能是网络问题或服务器繁忙。请稍后再试。';
    }
  } finally {
    // 在加载完成时，确保所有非错误步骤都标记为已完成
    stepInfoMessages.value.forEach((step) => {
      if (step.type !== 'error') {
        step.completed = true;
      }
    });
    
    isLoading.value = false;
    currentController = null;
    scrollToBottom();
  }
};

// 加载指定会话的数据
const loadConversationData = async (conversationId) => {
  if (!conversationId) {
    message.error('未找到会话ID');
    return;
  }

  try {
    isLoading.value = true;

    // 清空当前数据
    historyMessages.value = [];
    currentConversationMessages.value = [];

    const res = await getMsgByConversationId({
      conversationId: conversationId
    });

    if (res.code === 200) {
      const messages = res.data || [];
      const hasPendingInitial = !!(userMessage.value && userMessage.value.trim()) ||
        (aiMessage.value && aiMessage.value.trim()) ||
        (stepInfoMessages.value && stepInfoMessages.value.length > 0);

      if (messages.length === 0) {
        // 如果没有历史消息且当前存在待发送/已接收的初始内容，则保留当前流式内容
        if (!hasPendingInitial) {
          currentConversationMessages.value = [{
            isUser: false,
            content: '您好，我是AI助手，有什么可以帮您的吗？',
            time: new Date(),
            isHistorical: false,
            steps: [],
            errors: []
          }];
        }
        return;
      }

      // 按时间排序
      const sortedMessages = [...messages].sort((a, b) => {
        const timeA = new Date(a.createOn || a.createTime || 0).getTime();
        const timeB = new Date(b.createOn || b.createTime || 0).getTime();
        return timeA - timeB;
      });

      // 加载到真实历史消息后，清理初始会话占位内容
      aiMessage.value = '';
      userMessage.value = '';
      stepInfoMessages.value = [];
      errorMessages.value = [];
      uploadedFiles.value = [];

      // 解析消息并添加到历史消息数组
      for (const msg of sortedMessages) {
        if (msg.role === 'User' || msg.role === 'user') {
          // 处理用户消息
          const userMsg = {
            isUser: true,
            content: msg.content || '',
            time: new Date(msg.createOn || msg.createTime || msg.timestamp),
            files: []
          };

          // 处理用户消息的文件
          if (msg.sourceFiles && msg.sourceFiles.length > 0) {
            userMsg.files = msg.sourceFiles.map(file => ({
              name: file.sourceFileName || file.name || '未知文件',
              size: parseInt(file.sourceFileSize || file.size || 0),
              type: (file.sourceFileName || file.name || '').split('.').pop()?.toLowerCase() || 'unknown'
            }));
          }

          historyMessages.value.push(userMsg);
        } else if (msg.role === 'Assistant' || msg.role === 'assistant') {
          // 处理AI回复
          const aiMsg = {
            isUser: false,
            content: msg.content || '',
            time: new Date(msg.createOn || msg.createTime || msg.timestamp),
            thinking: null,
            steps: [] // 新增步骤数组
          };
          
          // 处理卡片标记
          if (aiMsg.content) {
            await processCardMarkers(aiMsg.content);
          }

          // 处理think数据，直接使用think字段作为steps
          if (msg.think && Array.isArray(msg.think) && msg.think.length > 0) {
            aiMsg.steps = msg.think.map(step => ({
              content: step.content,
              type: step.type,
              node: step.node, // 添加node参数
              completed: true, // 历史消息默认为已完成
              timestamp: new Date(msg.createOn || msg.createTime || msg.timestamp)
            }));
          }

          // 处理step_info数据，提取content内容（兼容处理）
          if (msg.step_info && Array.isArray(msg.step_info) && msg.step_info.length > 0) {
            aiMsg.steps = msg.step_info.map(step => ({
              content: step.content,
              type: step.type,
              node: step.node, // 添加node参数
              completed: step.completed,
              timestamp: new Date(step.timestamp)
            }));
          }

          historyMessages.value.push(aiMsg);
        }
      }

    } else {
      message.error(res.message || '加载会话数据失败');
    }
  } catch (error) {
    console.error('加载会话数据失败:', error);
    message.error('加载会话数据时出错');
  } finally {
    isLoading.value = false;
    scrollToBottom();
  }
};

// 加载历史消息 (兼容原有调用)
const loadHistoryMessages = async () => {
  await loadConversationData(route.query.conversationId);
};

// 切换左侧导航展开/收回
const toggleNavigation = () => {
  isNavExpanded.value = !isNavExpanded.value;
};

// 处理选择会话
const handleSelectConversation = async ({ title: _title, conversationId }) => {
  if (!conversationId) return;

  // 如果是同一个会话，不需要重新加载
  if (selectedConversationId.value === conversationId) {
    return;
  }

  // 取消当前正在进行的请求
  if (currentController) {
    currentController.abort();
    currentController = null;
  }

  // 切换对话时不需要额外处理内容显示

  // 重置加载状态
  isLoading.value = false;

  selectedConversationId.value = conversationId;

  // 清空当前数据并加载新的对话历史
  await loadConversationData(conversationId);

  // 更新路由参数，但不跳转页面（放在加载数据之后，避免触发watch重复调用）
  // 为避免不必要的路由重渲染，仅在路径一致时更新查询参数
  router.replace({
    path: '/dialogueDetails',
    query: {
      page: '2',
      conversationId: conversationId
    }
  });
};

// 处理新会话
const handleNewChat = async ({ conversationId }) => {
  // 先清空当前状态
  currentConversationMessages.value = [];
  historyMessages.value = [];
  stepInfoMessages.value = [];
  errorMessages.value = [];
  aiMessage.value = '';
  userMessage.value = '';
  uploadedFiles.value = [];
  
  selectedConversationId.value = conversationId;

  // 跳转到新对话并加载数据
  router.push({
    path: '/dialogueDetails',
    query: {
      page: '2',
      conversationId: conversationId
    }
  });

  // 立即加载对话数据，确保新建对话时也能正确显示
  await loadConversationData(conversationId);
};

// 处理新文件选择
const handleNewFileSelect = (event) => {
  const newFiles = Array.from(event.target.files);

  // 检查文件数量限制
  if (newUploadedFiles.value.length + newFiles.length > FILE_CONFIG.maxFiles) {
    showMessage(`最多只能上传${FILE_CONFIG.maxFiles}个文件`);
    event.target.value = '';
    return;
  }

  // 验证每个文件
  for (const file of newFiles) {
    // 检查文件大小
    if (file.size > FILE_CONFIG.maxSizeBytes) {
      showMessage(`文件"${file.name}"超过10MB大小限制`);
      event.target.value = '';
      return;
    }

    // 检查文件类型
    const fileExtension = '.' + file.name.split('.').pop().toLowerCase();
    if (!FILE_CONFIG.allowedTypes.includes(fileExtension)) {
      showMessage(`文件"${file.name}"类型不被支持，支持的类型：${FILE_CONFIG.allowedTypes.join(', ')}`);
      event.target.value = '';
      return;
    }

    // 检查文件名重复
    const isDuplicate = newUploadedFiles.value.some(existingFile => existingFile.name === file.name);
    if (isDuplicate) {
      showMessage(`文件"${file.name}"已存在，请选择其他文件`);
      event.target.value = '';
      return;
    }
  }

  // 所有验证通过，添加文件
  newFiles.forEach(file => {
    newUploadedFiles.value.push(file);
  });

  // 清空input，允许重复选择相同文件
  event.target.value = '';

  showMessage(`成功上传${newFiles.length}个文件`, 'success');
};

// 删除新文件
const removeNewFile = (index) => {
  newUploadedFiles.value.splice(index, 1);
};

// 显示提示消息
const showMessage = (msg, type = 'error') => {
  if (type === 'error') {
    message.error(msg);
  } else if (type === 'success') {
    message.success(msg);
  }
};

// 移除打字机效果相关函数

// 取消当前请求
const cancelRequest = () => {
  if (currentController) {
    console.log('用户主动取消请求');
    currentController.abort();
    currentController = null;
    isLoading.value = false;
    
    // 不需要额外处理内容显示
    
    // 如果有当前正在加载的AI消息，更新其状态
    const lastMessage = allMessages.value[allMessages.value.length - 1];
    if (lastMessage && !lastMessage.isUser && lastMessage.isLoading) {
      lastMessage.isLoading = false;
      lastMessage.content = '请求已被用户终止。';
    }
    
    // 清空步骤信息中的加载状态
    stepInfoMessages.value.forEach(step => {
      step.completed = false;
    });
    
    // 重置模拟步骤状态
    Object.keys(simulatedSteps.value).forEach(stepName => {
      const step = simulatedSteps.value[stepName];
      step.active = false;
      step.completed = false;
    });
    
    message.info('请求已终止');
    scrollToBottom();
  }
};

// 发送新消息
const sendNewMessage = async () => {
  console.log('=== sendNewMessage 开始执行 ===');
  console.log('canSubmitNew.value:', canSubmitNew.value);
  console.log('isLoading.value:', isLoading.value);
  console.log('newMessage.value:', newMessage.value);
  console.log('newUploadedFiles.value:', newUploadedFiles.value);

  if (!canSubmitNew.value || isLoading.value) {
    console.log('提前返回：条件不满足');
    return;
  }

  const messageContent = newMessage.value.trim();
  const files = [...newUploadedFiles.value];

  console.log('消息内容:', messageContent);
  console.log('文件列表:', files);

  // 添加用户消息到当前对话
  const userMsg = {
    isUser: true,
    content: messageContent,
    files: files.map(file => ({
      name: file.name,
      size: file.size,
      type: file.type
    })),
    time: new Date()
  };
  currentConversationMessages.value.push(userMsg);

  // 添加AI消息占位符
  const aiMsg = reactive({
    isUser: false,
    content: '',
    steps: [],
    errors: [],
    time: new Date(),
    isLoading: true
  });
  currentConversationMessages.value.push(aiMsg);

  console.log('添加了用户消息和AI占位符');

  // 重置模拟步骤状态
  Object.keys(simulatedSteps.value).forEach(stepName => {
    const step = simulatedSteps.value[stepName];
    step.active = false;
    step.completed = false;
  });

  // 清空输入
  newMessage.value = '';
  
  // 清空 MentionInput 组件的内容
  if (mentionInputRef.value && typeof mentionInputRef.value.forceCleanContent === 'function') {
    mentionInputRef.value.forceCleanContent();
  }
  
  newUploadedFiles.value = [];

  // 滚动到底部
  scrollToBottom();

  console.log('准备调用 sendMessageToServer');

  // 发送消息到服务器
  await sendMessageToServer(messageContent, files, aiMsg);
};

// 通用的消息发送函数
const sendMessageToServer = async (messageContent, files, aiMsgRef) => {
  console.log('=== sendMessageToServer 开始执行 ===');
  console.log('消息内容:', messageContent);
  console.log('文件数量:', files.length);
  console.log('AI消息引用:', aiMsgRef);

  isLoading.value = true;

  try {
    // 创建新的 AbortController
    currentController = new AbortController();
    const signal = currentController.signal;

    // 构建请求体
    const formData = new FormData();
    formData.append('botId', window.AI_BOT_ID_1);
    formData.append('content', messageContent);
    formData.append('conversationId', route.query.conversationId);
    formData.append('requestType', route.query.requestType || 'scenario_list_operation');

    // 添加文件
    files.forEach((file, index) => {
      if (file) {
        formData.append(`files[${index}]`, file);
      }
    });

    if (route.query.simulationSig) {
      formData.append('simulationSig', route.query.simulationSig);
    }

    console.log('请求参数准备完成，准备发送请求');
    console.log('请求URL:', `${window.BaseUrl}/lavic-core/chat`);

    const token = sessionStorage.getItem('token');
    const response = await fetch(`${window.BaseUrl}/lavic-core/chat`, {
      method: 'POST',
      headers: {
        'Authorization': 'admin-Token=' + token
      },
      body: formData,
      signal
    });

    console.log('收到响应，状态:', response.status);

    if (!response.ok) {
      throw new Error(`HTTP error! status: ${response.status}`);
    }

    console.log('开始处理流式响应');

    // 处理流式响应
    const reader = response.body.getReader();
    const decoder = new TextDecoder();
    let isCompleted = false;
    let hasReceivedContent = false;
    let buffer = '';
    let accumulatedContent = '';

    try {
      while (!isCompleted) {
        const { done, value } = await reader.read();
        if (done) {
          console.log('流式读取完成');
          break;
        }

        const chunk = decoder.decode(value, { stream: true });
        buffer += chunk;

        const lines = buffer.split('\n');
        buffer = lines.pop() || '';

        for (const line of lines) {
          if (line.trim()) {
            console.log('原始SSE行:', line);
            const messageData = parseSSEData(line);
            if (messageData) {
              hasReceivedContent = true;
              console.log('解析后的消息:', messageData);

              if (messageData.type === 'step_info' && messageData.content) {
                const content = messageData.content; // 保留原始内容，不使用trim()
                console.log('收到step_info内容:', content);

                // 先标记同一node下之前的步骤为已完成
                aiMsgRef.steps.forEach(step => {
                  if (step.node === messageData.node && step.type === 'step_info') {
                    step.completed = true;
                  }
                });

                // 添加到思考步骤，包含node参数，新步骤标记为未完成（正在进行中）
                aiMsgRef.steps.push({
                  content: content,
                  type: 'step_info',
                  node: messageData.node, // 添加node参数
                  completed: false, // 新接收到的步骤标记为正在进行中
                  timestamp: new Date()
                });
                
                console.log('当前步骤数组长度:', aiMsgRef.steps.length);
                console.log('步骤内容:', aiMsgRef.steps);
                
                // 滚动到底部以显示新的步骤信息
                scrollToBottom();
                
                // 触发模拟步骤更新
                if (content.includes('解析') || content.includes('文件')) {
                  simulateStep('file');
                } else if (content.includes('查询') || content.includes('模型库')) {
                  simulateStep('query');
                } else if (content.includes('提取') || content.includes('装备')) {
                  simulateStep('extract');
                } else if (content.includes('生成') || content.includes('实例')) {
                  simulateStep('model');
                } else if (content.includes('起点') || content.includes('终点')) {
                  simulateStep('points');
                } else if (content.includes('任务') || content.includes('推演')) {
                  simulateStep('waypoints');
                }
              } else if (messageData.type === 'step_file' && messageData.content) {
                let fileInfo = '';
                if (typeof messageData.content === 'object') {
                  const file = messageData.content;
                  fileInfo = `📎 文件处理: ${file.sourceFileName || '未知文件'}`;
                  if (file.sourceFileType) {
                    fileInfo += ` (${file.sourceFileType.toUpperCase()})`;
                  }
                  if (file.sourceFileSize) {
                    const sizeKB = Math.round(parseInt(file.sourceFileSize) / 1024);
                    fileInfo += ` - ${sizeKB}KB`;
                  }
                } else {
                  fileInfo = `📎 ${messageData.content}`;
                }

                console.log('添加文件信息:', fileInfo);
                // 添加到思考步骤，包含node参数
                aiMsgRef.steps.push({
                  content: fileInfo,
                  type: 'step_file',
                  node: messageData.node, // 添加node参数
                  completed: true,
                  timestamp: new Date()
                });
                
                console.log('当前步骤数组长度:', aiMsgRef.steps.length);
                scrollToBottom();
              } else if (messageData.type === 'error' && messageData.content) {
                const errorContent = messageData.content.trim();
                console.log('收到错误信息:', errorContent);
                
                aiMsgRef.errors.push({
                  content: errorContent,
                  type: 'error',
                  timestamp: new Date()
                });

                // 只有当node不为null时才添加到步骤中，否则只在错误区域显示
                if (messageData.node) {
                  aiMsgRef.steps.push({
                    content: errorContent,
                    type: 'error',
                    node: messageData.node,
                    completed: false,
                    timestamp: new Date()
                  });
                }
                
                console.log('当前步骤数组长度:', aiMsgRef.steps.length);
                scrollToBottom();
              } else if (messageData.type === 'answer' && messageData.content) {
                const content = messageData.content; // 不使用trim()保留原始格式
                console.log('收到答案内容:', content);
                
                // 直接更新内容显示
                aiMsgRef.content = (aiMsgRef.content || '') + content;
                console.log('更新内容显示:', content);
              } else if (messageData.type === 'final_result' && messageData.content) {
                const content = messageData.content.trim();
                console.log('收到最终结果:', content);
                // 更新最终内容
                aiMsgRef.content = content;
                
                // 处理卡片标记
                await processCardMarkers(content);
                
                aiMsgRef.isLoading = false;
                // 完成所有模拟步骤
                Object.keys(simulatedSteps.value).forEach(stepName => {
                  const step = simulatedSteps.value[stepName];
                  step.active = false;
                  step.completed = true;
                });
                console.log('设置最终AI消息:', content);
                scrollToBottom();
              } else if (messageData.type === 'verbose') {
                console.log('收到verbose消息，标记完成');
                isCompleted = true;
                aiMsgRef.isLoading = false;
                // 确保有内容避免显示加载状态
                if (!aiMsgRef.content || aiMsgRef.content.trim() === '') {
                  aiMsgRef.content = '回复已完成。';
                }
                // 标记所有非错误的步骤为完成
                aiMsgRef.steps.forEach((step) => {
                  if (step.type !== 'error') {
                    step.completed = true;
                  }
                });
              }
            }
          }
        }
      }

      // 如果完成了请求但没有内容，添加提示信息
      if (!hasReceivedContent) {
        aiMsgRef.content = '抱歉，未能获取到回答。请稍后再试。';
        aiMsgRef.isLoading = false;
      } else if (!aiMsgRef.content || aiMsgRef.content === '正在生成回复...') {
        aiMsgRef.content = accumulatedContent.trim() || '抱歉，未能获取到完整回答。请稍后再试。';
        aiMsgRef.isLoading = false;
      }
      
      // 确保加载状态被重置和步骤标记为完成
      aiMsgRef.isLoading = false;
      
      // 标记所有非错误的步骤为完成（确保最终状态正确）
      aiMsgRef.steps.forEach((step) => {
        if (step.type !== 'error') {
          step.completed = true;
        }
      });

    } catch (error) {
      if (error.name === 'AbortError') {
        aiMsgRef.content = '对话已被终止。如需继续，请重新发送问题。';
        aiMsgRef.isLoading = false;
      } else {
        console.error('读取流数据错误:', error);
        aiMsgRef.content = '连接中断，请刷新页面后重试。';
        aiMsgRef.isLoading = false;
      }
      throw error;
    } finally {
      reader.releaseLock();
    }

  } catch (error) {
    if (error.name !== 'AbortError') {
      console.error('发送消息失败:', error);
      aiMsgRef.content = '请求失败，可能是网络问题或服务器繁忙。请稍后再试。';
      aiMsgRef.isLoading = false;
    }
  } finally {
    // 在流程结束时，确保将aiMsgRef中所有非错误步骤标记为已完成
    if (aiMsgRef && aiMsgRef.steps) {
      aiMsgRef.steps.forEach((step) => {
        if (step.type !== 'error') {
          step.completed = true;
        }
      });
    }
    
    isLoading.value = false;
    currentController = null;
    scrollToBottom();
    
    // 检查当前对话消息中的所有步骤是否已完成
    currentConversationMessages.value.forEach(msg => {
      if (msg.steps && Array.isArray(msg.steps)) {
        msg.steps.forEach(step => {
          if (step.type !== 'error') {
            step.completed = true;
          }
        });
      }
    });
  }
};

// 判断步骤组是否已完成
// 注意：此函数当前在模板中被注释掉，但保留供将来可能使用
const _isStepGroupCompleted = (stepGroup) => {
  if (!stepGroup || stepGroup.length === 0) return false;
  // 检查组内所有步骤是否都已完成
  return stepGroup.every(step => step.completed === true);
};

// 判断步骤组是否正在进行中
// 注意：此函数当前在模板中被注释掉，但保留供将来可能使用
const _isStepGroupInProgress = (stepGroup) => {
  // 如果对话已完成（不在加载状态），则不应显示任何步骤为进行中状态
  if (!isLoading.value) {
    return false;
  }
  
  if (!stepGroup || stepGroup.length === 0) return false;
  
  // 检查组内是否有步骤正在进行中（有步骤存在但未全部完成）
  const hasSteps = stepGroup.length > 0;
  const allCompleted = stepGroup.every(step => step.completed === true);
  const hasIncompleteSteps = stepGroup.some(step => step.completed === false);
  
  // 如果有步骤但不是全部完成，且有未完成的步骤，则认为正在进行中
  return hasSteps && !allCompleted && hasIncompleteSteps;
};

// 渲染Markdown
const renderMarkdown = (content) => {
  return md.render(content);
};

// 卡片标记的正则表达式
const cardRegex = /\{\{card\((?:type|id)='[^']+'(?:,\s*(?:type|id)='[^']+')*\)\}\}/g;

// 处理卡片标记
const processCardMarkers = async (content) => {
  if (!content) return content;
  
  const matches = [...content.matchAll(cardRegex)];
  
  for (const match of matches) {
    const cardMarker = match[0];
    const cardInfo = parseCardMarker(cardMarker);
    
    if (cardInfo) {
      // 获取卡片数据
      await fetchCardData(cardInfo);
      // 从内容中移除卡片标记
      content = content.replace(cardMarker, '');
    }
  }
  
  return content;
};

// 解析卡片标记
const parseCardMarker = (marker) => {
  try {
    // 提取参数部分：card(type='scenario', id='sostep_229488502248353792')
    const paramMatch = marker.match(/card\(([^)]+)\)/);
    if (!paramMatch) return null;
    
    const params = paramMatch[1];
    const typeMatch = params.match(/type='([^']+)'/);
    const idMatch = params.match(/id='([^']+)'/);
    
    if (typeMatch && idMatch) {
      return {
        type: typeMatch[1],
        id: idMatch[1],
        marker: marker
      };
    }
  } catch (error) {
    console.error('解析卡片标记失败:', error);
  }
  return null;
};

// 获取卡片数据
const fetchCardData = async (cardInfo) => {
  const { type, id } = cardInfo;
  const cardKey = `${type}_${id}`;
  
  // 如果已经有缓存数据，直接返回
  if (cardData.value.has(cardKey)) {
    return;
  }
  
  try {
    let data = null;
    
    switch (type) {
      case 'scenario': {
        const response = await getSimulationById({ key: id });
        if (response.code === 200) {
          data = {
            type: 'scenario',
            id,
            title: response.data.simulationName || '未知想定',
            description: response.data.simulationNote || response.data.simulationNameI18n || '暂无描述',
            status: response.data.simulationStatus,
            createTime: response.data.createTime,
            iconUrl: response.data.iconUrl || '/img/sim.jpg',
            simulationSig: response.data.simulationSig,
            audit: response.data.audit 
          };
        }
        break;
      }
      
      // 这里可以添加其他类型的卡片处理
      // case 'agent':
      //   // 处理agent类型卡片
      //   break;
      
      default:
        console.warn('未知的卡片类型:', type);
        return;
    }
    
    if (data) {
      cardData.value.set(cardKey, data);
    }
  } catch (error) {
    console.error('获取卡片数据失败:', error);
  }
};

// 获取消息的卡片数据
const getMessageCards = (content) => {
  if (!content) return [];
  
  const matches = [...content.matchAll(cardRegex)];
  const cards = [];
  
  for (const match of matches) {
    const cardMarker = match[0];
    const cardInfo = parseCardMarker(cardMarker);
    
    if (cardInfo) {
      const cardKey = `${cardInfo.type}_${cardInfo.id}`;
      const data = cardData.value.get(cardKey);
      if (data) {
        cards.push(data);
      }
    }
  }
  
  return cards;
};

// 处理消息内容，移除卡片标记
const processMessageContent = (content) => {
  if (!content) return content;
  return content.replace(cardRegex, '').trim();
};

// 获取状态文本 - 未使用但保留供将来使用
const _getStatusText = (status) => {
  switch (status) {
    case 'active':
      return '活跃';
    case 'inactive':
      return '非活跃';
    case 'draft':
      return '草稿';
    default:
      return status || '未知';
  }
};
let sessionUserId = sessionStorage.getItem("userId");
// 处理查看想定
const handleViewScenario = (card) => {
  if (card.type === 'scenario' && card.simulationSig) {
    if(card.simulationSig === window.to939SimulationSig) {
      //页面跳转到其他网页，不打开新标签
      window.location.href = window.toMainUrl;
      return;
    }
    
    // 保存当前选中的conversationId，用于在想定详情页面的AI助手中恢复对话
    const currentConversationId = selectedConversationId.value || route.query.conversationId;
    if (currentConversationId) {
      sessionStorage.setItem('scenarioCaseDetailsConversationId', currentConversationId);
      console.log('从对话详情页面保存conversationId:', currentConversationId);
    } else {
      console.log('没有找到conversationId，无法保存');
    }
    
    // 设置导航来源标记
    // sessionStorage.setItem('navigationSource');
    
    router.push({
      path: '/situationPage',
      query: {
          name: card.title,
          simulationSig: card.id,
          startType: "simulation",
          type: 'run',
          simulationStatus: card.status,
          isMineScenario: card.audit
            ? card.audit.createdById === sessionUserId
            : false,
        }
    });
  }
};

// 按node分组步骤
const getGroupedSteps = (steps) => {
  const grouped = {};
  
  steps.forEach(step => {
    // 只处理有明确node的步骤，跳过node为null、undefined或空字符串的步骤
    if (step.node && step.node.trim()) {
      const node = step.node.trim();
      if (!grouped[node]) {
        grouped[node] = [];
      }
      grouped[node].push(step);
    }
  });
  
  return grouped;
};

// 渲染步骤组内容
const renderStepGroupContent = (stepGroup) => {
  let combinedContent = '';
  
  stepGroup.forEach(step => {
    if (step.type === 'step_info' && step.content !== undefined) {
      // 处理 step_info 类型，直接添加内容，保留所有换行符和空格
      combinedContent += step.content;
    } else if (step.type === 'step_file' && step.content) {
      // 处理 step_file 类型，只显示 sourceFileName
      if (typeof step.content === 'object' && step.content.sourceFileName) {
        combinedContent += step.content.sourceFileName;
      } else {
        // 兜底处理，如果 content 不是对象格式
        combinedContent += step.content;
      }
    }
  });
  
  // 使用 markdown 渲染，支持换行和格式化
  return md.render(combinedContent || '');
};

// 合并思考过程和步骤信息 - 保留用于兼容
const _renderCombinedThinking = (steps) => {
  let combinedContent = '';
  
  steps.forEach(step => {
    if (step.type === 'step_info' && step.content !== undefined) {
      // 处理 step_info 类型，直接添加内容，保留所有换行符和空格
      combinedContent += step.content;
    } else if (step.type === 'step_file' && step.content) {
      // 处理 step_file 类型，只显示 sourceFileName
      if (typeof step.content === 'object' && step.content.sourceFileName) {
        combinedContent += step.content.sourceFileName;
      } else {
        // 兜底处理，如果 content 不是对象格式
        combinedContent += step.content;
      }
    }
  });
  
  // 先不用 trim() 以保留开头和结尾的空格/换行
  // 使用 markdown 渲染，支持换行和格式化
  return md.render(combinedContent || '');
};

// 页面初始化
onMounted(async () => {
  console.log('页面开始初始化');
  console.log('路由参数:', route.query);

  try {
    // 清空之前的数据
    stepInfoMessages.value = [];
    errorMessages.value = [];
    aiMessage.value = '';
    historyMessages.value = [];
    currentConversationMessages.value = []; // 添加这行来清空当前对话消息

    // 设置当前会话ID
    if (route.query.conversationId) {
      selectedConversationId.value = route.query.conversationId;
      console.log('设置会话ID:', route.query.conversationId);
    }


      console.log('走新对话分支');
      // 新对话逻辑
      // 从路由参数获取是否有文件
      const hasFiles = route.query.isFile === 'true';
      console.log('是否有文件:', hasFiles);

      // 从vuex获取聊天数据
      const chatData = store.state.chatData;
      console.log('Vuex聊天数据:', chatData);

      if (chatData.currentQuestion) {
        userMessage.value = chatData.currentQuestion;
        messageTime.value = new Date();
        console.log('设置用户消息:', chatData.currentQuestion);
      }

      if (hasFiles && chatData.files && chatData.files.length > 0) {
        uploadedFiles.value = chatData.files;
        console.log('设置上传文件:', chatData.files);
      }

      // 如果有消息，自动发送
      if (userMessage.value) {
        console.log('准备发送初始消息');
        nextTick(() => {
          sendInitialMessage();
        })
      } else {
        console.log('没有用户消息，显示警告');
        message.warning('没有找到要发送的消息，请返回重新输入');
      }

  } catch (error) {
    console.error('初始化页面失败:', error);
    message.error('页面初始化失败');
  }
});

// 监听路由变化，当 conversationId 变化时重新加载对话数据
watch(
  () => route.query.conversationId,
  async (newConversationId, oldConversationId) => {
    if (newConversationId && newConversationId !== oldConversationId) {
      // 只有当selectedConversationId还没有更新到最新值时，才执行加载
      // 这避免了handleSelectConversation中已经手动调用loadConversationData后，watch再次调用的问题
      if (selectedConversationId.value !== newConversationId) {
        selectedConversationId.value = newConversationId;

        // 重新加载对话数据（无论是新建对话还是历史对话）
        await loadConversationData(newConversationId);
      }
    }
  },
  { immediate: false }
);

// 组件卸载时清理所有定时器
onUnmounted(() => {
  // 组件卸载时的清理工作
});

// 监听加载状态变化，确保在加载完成后更新所有步骤状态
watch(
  () => isLoading.value,
  (newValue) => {
    // 当加载状态从 true 变为 false 时，确保所有步骤都被标记为完成
    if (newValue === false) {
      console.log('检测到加载完成，更新所有步骤状态');
      
      // 更新 stepInfoMessages 中的步骤状态
      stepInfoMessages.value.forEach((step) => {
        if (step.type !== 'error') {
          step.completed = true;
        }
      });
      
      // 更新当前对话中的所有步骤状态
      currentConversationMessages.value.forEach(msg => {
        if (msg.steps && Array.isArray(msg.steps)) {
          msg.steps.forEach(step => {
            if (step.type !== 'error') {
              step.completed = true;
            }
          });
        }
      });
    }
  }
);

// 模拟步骤状态
const simulatedSteps = ref({
  file: { active: false, completed: false },
  query: { active: false, completed: false },
  extract: { active: false, completed: false },
  model: { active: false, completed: false },
  points: { active: false, completed: false },
  waypoints: { active: false, completed: false }
});

// 模拟步骤方法
const simulateStep = (stepName) => {
  const step = simulatedSteps.value[stepName];
  if (step) {
    step.active = true;
    step.completed = false;
    setTimeout(() => {
      step.active = false;
      step.completed = true;
    }, 1000); // 模拟1秒
  }
};
</script>

<style scoped>
.dialogue-details-page {
  font-family: -apple-system, BlinkMacSystemFont, "Segoe UI", Roboto, "Helvetica Neue", Arial, sans-serif;
}

/* 导航栏样式 */
.nav-sidebar {
  transition: width 0.4s cubic-bezier(0.4, 0, 0.2, 1);
  flex-shrink: 0;
  height: 100vh;
  width: 0;
}

/* 导航栏展开状态 */
.nav-sidebar.nav-expanded {
  width: 12rem; /* w-48 equivalent (192px) */
}

/* 导航栏收缩状态 */
.nav-sidebar.nav-collapsed {
  width: 0;
}

/* 聊天容器滚动条样式 */
.dialogue-details-page .overflow-y-auto::-webkit-scrollbar {
  width: 6px;
}

.dialogue-details-page .overflow-y-auto::-webkit-scrollbar-track {
  background: #f1f1f1;
  border-radius: 3px;
}

.dialogue-details-page .overflow-y-auto::-webkit-scrollbar-thumb {
  background: #c1c1c1;
  border-radius: 3px;
}

.dialogue-details-page .overflow-y-auto::-webkit-scrollbar-thumb:hover {
  background: #a1a1a1;
}

/* 聊天气泡样式优化 */
.dialogue-details-page .daisy-chat-bubble {
  max-width: 70%;
  word-wrap: break-word;
}

/* Markdown内容样式 */
.dialogue-details-page .prose {
  color: inherit;
}

.dialogue-details-page .prose h1,
.dialogue-details-page .prose h2,
.dialogue-details-page .prose h3,
.dialogue-details-page .prose h4,
.dialogue-details-page .prose h5,
.dialogue-details-page .prose h6 {
  color: inherit;
  margin-top: 1em;
  margin-bottom: 0.5em;
}

.dialogue-details-page .prose p {
  margin-bottom: 1em;
}

.dialogue-details-page .prose ul,
.dialogue-details-page .prose ol {
  margin-bottom: 1em;
  padding-left: 1.5em;
}

.dialogue-details-page .prose pre {
  background-color: #f5f5f5;
  padding: 1em;
  border-radius: 0.5em;
  overflow-x: auto;
}

.dialogue-details-page .prose code {
  background-color: #f0f0f0;
  padding: 0.2em 0.4em;
  border-radius: 0.3em;
  font-size: 0.9em;
}

/* 卡片样式 */
.line-clamp-2 {
  display: -webkit-box;
  -webkit-line-clamp: 2;
  line-clamp: 2;
  -webkit-box-orient: vertical;
  overflow: hidden;
}

/* 想定卡片样式 */
.scenario-card {
  border-radius: 12px;
  overflow: hidden;
  box-shadow: 0 4px 12px rgba(0, 0, 0, 0.1);
  background: white;
  border: 1px solid #e5e7eb;
  transition: all 0.3s ease;
  margin-bottom: 16px;
  max-width: 400px;
}

.scenario-card:hover {
  box-shadow: 0 8px 25px rgba(0, 0, 0, 0.15);
  transform: translateY(-2px);
}

.scenario-card-content {
  position: relative;
}

.scenario-card-bg {
  position: relative;
  height: 128px;
  overflow: hidden;
}

.scenario-card-bg img {
  width: 100%;
  height: 100%;
  object-fit: cover;
  transition: transform 0.3s ease;
}

.scenario-card:hover .scenario-card-bg img {
  transform: scale(1.05);
}

.scenario-card-overlay {
  position: absolute;
  top: 0;
  left: 0;
  right: 0;
  bottom: 0;
  background: linear-gradient(
    to bottom,
    rgba(0, 0, 0, 0.1) 0%,
    rgba(0, 0, 0, 0.3) 100%
  );
}

.scenario-card-body {
  padding: 16px;
}

.scenario-card-header {
  display: flex;
  align-items: flex-start;
  justify-content: space-between;
  margin-bottom: 12px;
  gap: 8px;
}

.scenario-card-title {
  font-size: 16px;
  font-weight: 600;
  color: #1f2937;
  margin: 0;
  line-height: 1.4;
  flex: 1;
}

.scenario-card-status {
  display: inline-flex;
  align-items: center;
  padding: 4px 8px;
  border-radius: 12px;
  font-size: 12px;
  font-weight: 500;
  white-space: nowrap;
  flex-shrink: 0;
}

.scenario-card-status.status-active {
  background-color: #d1fae5;
  color: #065f46;
}

.scenario-card-status.status-inactive {
  background-color: #f3f4f6;
  color: #374151;
}

.scenario-card-status.status-draft {
  background-color: #dbeafe;
  color: #1e40af;
}

.scenario-card-description {
  color: #6b7280;
  font-size: 14px;
  line-height: 1.5;
  margin: 0 0 16px 0;
  display: -webkit-box;
  -webkit-line-clamp: 2;
  line-clamp: 2;
  -webkit-box-orient: vertical;
  overflow: hidden;
}

.scenario-card-footer {
  border-top: 1px solid #f3f4f6;
  padding-top: 12px;
}

.scenario-card-stats {
  display: grid;
  grid-template-columns: 1fr 1fr;
  gap: 8px;
  margin-bottom: 12px;
}

.stat-item {
  display: flex;
  align-items: center;
  gap: 6px;
  font-size: 12px;
  color: #6b7280;
}

.stat-item i {
  width: 12px;
  font-size: 12px;
}

.scenario-card-actions {
  display: flex;
  align-items: center;
  justify-content: space-between;
  gap: 8px;
}

.scenario-card-time {
  font-size: 11px;
  color: #9ca3af;
  flex: 1;
}

.scenario-card-button {
  background: linear-gradient(135deg, #3b82f6 0%, #1d4ed8 100%);
  color: white;
  border: none;
  padding: 6px 12px;
  border-radius: 6px;
  font-size: 12px;
  font-weight: 500;
  cursor: pointer;
  transition: all 0.2s ease;
  white-space: nowrap;
}

.scenario-card-button:hover {
  background: linear-gradient(135deg, #2563eb 0%, #1e40af 100%);
  transform: translateY(-1px);
  box-shadow: 0 4px 8px rgba(59, 130, 246, 0.3);
}

.scenario-card-button:active {
  transform: translateY(0);
}
</style>