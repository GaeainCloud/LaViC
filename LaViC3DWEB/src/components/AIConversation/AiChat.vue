<template>
  <div id="app" class="flex flex-col h-screen">

    <!-- 主内容区域 -->
    <div class="flex flex-1 overflow-hidden">
      <!-- 侧边栏（历史记录） -->
      <div :class="['sidebar bg-white gaea_dark:bg-gray-800 h-screen flex flex-col relative', {'active': isSidebarOpen}]">
        <!-- 侧边栏头部 -->
        <div class="p-5 border-b border-gray-200 gaea_dark:border-gray-700 flex justify-between items-center">
          <div class="flex items-center">
            <div class="w-8 h-8 rounded-lg bg-gradient-to-r from-primary-500 to-secondary-500 flex items-center justify-center text-white mr-3">
              <i class="fas fa-robot"></i>
            </div>
            <h2 class="text-xl font-bold bg-clip-text bg-gradient-to-r from-primary-500 to-secondary-500">AI 智能助手</h2>
          </div>
          <button @click="createNewChat" class="btn btn-sm btn-primary btn-custom bg-gradient-to-r from-primary-500 to-secondary-500 border-none text-white">
            <i class="fas fa-plus mr-2"></i> 新对话
          </button>
        </div>

        <!-- 历史列表 -->
        <div class="flex-1 overflow-y-auto p-4">
          <div class="mb-4">
            <h3 class="text-sm font-medium text-gray-500 gaea_dark:text-gray-400 mb-2 pl-2">历史记录</h3>
          </div>
          <div v-for="(chat, index) in chatHistory" :key="index" 
               class="history-card group mb-3 shadow-sm"
               :class="{'active': selectedChatIndex === index}"
               @click="selectChat(index)">
            <div class="p-4 flex items-center justify-between">
              <div class="flex items-center">
                <div class="w-8 h-8 rounded-full bg-gradient-to-r from-primary-400 to-secondary-400 flex items-center justify-center text-white mr-3 shadow-sm">
                  <i class="fas" :class="chat.type === 'evaluation' ? 'fa-clipboard-check' : (chat.type === 'decision' ? 'fa-lightbulb' : 'fa-comment-dots')"></i>
                </div>
                <div>
                  <div v-if="chat.isEditing">
                    <input type="text" v-model="chat.editName" @blur="finishRenaming(index)" @keyup.enter="finishRenaming(index)" 
                           class="input input-sm input-bordered border-primary-300 focus:border-primary-500 w-full max-w-xs custom-input" autofocus>
                  </div>
                  <span v-else class="font-medium truncate block w-40">{{ chat.title }}</span>
                  <span class="text-xs text-gray-500 gaea_dark:text-gray-400 mt-1 block">{{ formatDate() }}</span>
                </div>
              </div>
              <div class="dropdown dropdown-end">
                <button tabindex="0" class="btn btn-ghost btn-xs btn-circle">
                  <i class="fas fa-ellipsis-v"></i>
                </button>
                <ul tabindex="0" class="dropdown-content z-[1] menu p-2 shadow-lg bg-white gaea_dark:bg-gray-700 rounded-lg w-48 border border-gray-200 gaea_dark:border-gray-600 mt-1">
                  <li>
                    <a @click.stop="renameChat(index)">
                      <i class="fas fa-edit mr-2 text-primary"></i>重命名
                    </a>
                  </li>
                  <li>
                    <a @click.stop="deleteChat(index)">
                      <i class="fas fa-trash-alt mr-2 text-red-500"></i>删除
                    </a>
                  </li>
                </ul>
              </div>
            </div>
          </div>
        </div>
      </div>

      <!-- 主内容区域 -->
      <div class="flex-1 flex flex-col h-full overflow-hidden relative">
        <!-- 顶部导航栏 -->
        <div class="bg-white gaea_dark:bg-gray-800 border-b border-gray-200 gaea_dark:border-gray-700 p-5 flex items-center justify-between shadow-sm">
          <div class="flex items-center">
            <button @click="toggleSidebar" class="lg:hidden btn btn-ghost btn-sm rounded-full hover:bg-gray-200 gaea_dark:hover:bg-gray-700 mr-2">
              <i class="fas fa-bars"></i>
            </button>
            <div class="flex items-center">
              <h2 class="text-lg font-bold">{{ selectedChat ? selectedChat.title : '新对话' }}</h2>
              <span v-if="selectedChat && selectedChat.type === 'evaluation'" class="ml-2 px-3 py-1 text-xs bg-blue-100 gaea_dark:bg-blue-900 text-blue-800 gaea_dark:text-blue-200 rounded-full">评估模式</span>
              <span v-if="selectedChat && selectedChat.type === 'decision'" class="ml-2 px-3 py-1 text-xs bg-purple-100 gaea_dark:bg-purple-900 text-purple-800 gaea_dark:text-purple-200 rounded-full">决策模式</span>
            </div>
          </div>
          <div class="flex items-center">
            <a href="#" class="nav-pill px-4 py-2 text-sm text-gray-600 gaea_dark:text-gray-300 hover:text-primary-500 mr-2">
              <i class="fas fa-cog mr-1"></i> 设置
            </a>
            <button @click="goBack" class="nav-pill px-4 py-2 text-sm text-gray-600 gaea_dark:text-gray-300 hover:text-primary-500">
              <i class="fas fa-store-alt mr-1"></i> AI 商店
            </button>
          </div>
        </div>

        <!-- 聊天内容区域 -->
        <div ref="chatContainer" class="chat-area flex-1 p-6 overflow-y-auto bg-gradient-to-br from-blue-50 to-indigo-50 gaea_dark:from-gray-800 gaea_dark:to-gray-900 relative">
          <!-- 空对话的引导页面 -->
          <div v-if="selectedChat && selectedChat.messages.length === 0" class="onboarding-container">
            <h1 class="onboarding-heading">开始一段智能对话</h1>
            <p class="onboarding-subheading">我是您的 AI 智能助手，能够针对不同需求提供帮助。选择下方任一功能或直接输入您的问题开始对话。</p>
            
            <div class="flex flex-wrap justify-center mb-8">
              <!-- 功能卡片 -->
              <div class="feature-card" @click="useTemplate('如何使用评估功能？')">
                <div class="feature-icon animate-pulse">
                  <i class="fas fa-clipboard-check"></i>
                </div>
                <h3 class="feature-title">智能评估</h3>
                <p class="feature-description">上传文件获取专业评估和分析报告</p>
              </div>
              
              <div class="feature-card" @click="useTemplate('帮我制定一个商业决策方案')">
                <div class="feature-icon animate-float">
                  <i class="fas fa-lightbulb"></i>
                </div>
                <h3 class="feature-title">决策助手</h3>
                <p class="feature-description">分析情境并提供最优决策建议</p>
              </div>
              
              <div class="feature-card" @click="useTemplate('你能做什么？')">
                <div class="feature-icon">
                  <i class="fas fa-magic"></i>
                </div>
                <h3 class="feature-title">通用问答</h3>
                <p class="feature-description">解答任何问题，提供有价值的信息</p>
              </div>
            </div>
            
            <button @click="focusInput" class="btn btn-lg bg-gradient-to-r from-primary-500 to-secondary-500 hover:from-primary-600 hover:to-secondary-600 text-white border-none rounded-full px-8 shadow-lg hover:shadow-xl transform transition-all hover:-translate-y-1 btn-custom">
              <i class="fas fa-comment-alt mr-2"></i> 开始对话
            </button>
          </div>
          
          <!-- 聊天消息 -->
          <div v-else class="space-y-8">
            <div v-for="(message, idx) in currentMessages" :key="idx" 
                 class="message transition-all"
                 :style="{'animation-delay': `${0.1 * idx}s`}">
              <div class="chat" :class="{'chat-end': message.sender === 'user', 'chat-start': message.sender === 'ai'}">
                <div class="chat-image avatar">
                  <div class="w-10 h-10 rounded-full flex items-center justify-center text-white shadow-md"
                       :class="[message.sender === 'ai' ? 'bg-gradient-to-r from-primary to-primary-focus' : 'bg-gradient-to-r from-secondary to-secondary-focus']">
                    <i class="fas" :class="[message.sender === 'ai' ? 'fa-robot' : 'fa-user']"></i>
                  </div>
                </div>
                <div class="chat-header">
                  {{ message.sender === 'ai' ? 'AI 助手' : '您' }}
                </div>
                <div class="chat-bubble" :class="[message.sender === 'user' ? 'chat-bubble-secondary' : 'chat-bubble-primary']">
                  <div v-if="message.content" class="whitespace-pre-wrap leading-relaxed">{{ message.content }}</div>
                </div>
                <div v-if="message.files && message.files.length" class="chat-footer mt-2">
                  <div v-for="(file, fileIdx) in message.files" :key="fileIdx" class="p-3 bg-white gaea_dark:bg-gray-700 rounded-lg border border-gray-200 gaea_dark:border-gray-600 flex items-center shadow-sm mt-2">
                    <div class="w-8 h-8 rounded-full bg-primary-content flex items-center justify-center text-primary mr-3">
                      <i class="fas fa-file"></i>
                    </div>
                    <div class="flex-1">
                      <p class="font-medium">{{ file.name }}</p>
                      <p class="text-xs text-gray-500 gaea_dark:text-gray-400">{{ formatFileSize(file.size) }}</p>
                    </div>
                    <button class="btn btn-ghost btn-circle btn-sm">
                      <i class="fas fa-download text-primary"></i>
                    </button>
                  </div>
                </div>
              </div>
            </div>
            
            <!-- 输入指示器 -->
            <div v-if="isAiTyping" class="message transition-all">
              <div class="chat chat-start">
                <div class="chat-image avatar">
                  <div class="w-10 h-10 rounded-full bg-gradient-to-r from-primary to-primary-focus flex items-center justify-center text-white shadow-md">
                    <i class="fas fa-robot"></i>
                  </div>
                </div>
                <div class="chat-header">AI 助手正在输入</div>
                <div class="chat-bubble chat-bubble-primary">
                  <div class="flex items-center space-x-1">
                    <span class="typing-dot"></span>
                    <span class="typing-dot"></span>
                    <span class="typing-dot"></span>
                  </div>
                </div>
              </div>
            </div>
          </div>
        </div>

        <!-- 输入区域 -->
        <div class="bg-white gaea_dark:bg-gray-800 p-5 relative">
          <div class="input-decoration"></div>
          
          <!-- 想定选择器 -->
          <div v-if="selectedChat && selectedChat.type === 'decision'" class="mb-4">
            <select v-model="selectedScenario" class="w-full max-w-sm p-3 bg-gray-50 gaea_dark:bg-gray-700 border border-gray-300 gaea_dark:border-gray-600 rounded-lg shadow-sm focus:border-primary-500 focus:ring-2 focus:ring-primary-200 gaea_dark:focus:ring-primary-800 custom-input">
              <option disabled selected value="">选择想定场景</option>
              <option v-for="(scenario, idx) in scenarios" :key="idx" :value="scenario.id">
                {{ scenario.name }}
              </option>
            </select>
          </div>
          
          <div class="flex items-end space-x-4 z-10 relative">
            <div class="flex-1 relative">
              <textarea
                ref="inputField"
                v-model="userInput"
                :disabled="isAiResponding"
                @keydown.enter.prevent="sendMessage"
                class="w-full p-4 pr-12 pt-5 min-h-[80px] resize-none rounded-2xl shadow-sm focus:ring-2 focus:ring-primary-200 gaea_dark:focus:ring-primary-800 custom-input"
                placeholder="输入您的问题或指令..."></textarea>
                
              <div class="absolute right-3 bottom-3 flex space-x-1">
                <label v-if="selectedChat && selectedChat.type === 'evaluation'" class="btn btn-ghost btn-circle hover:bg-gray-100 gaea_dark:hover:bg-gray-700">
                  <i class="fas fa-paperclip text-gray-500 gaea_dark:text-gray-400"></i>
                  <input type="file" class="hidden" @change="handleFileUpload" multiple />
                </label>
                <button class="btn btn-ghost btn-circle hover:bg-gray-100 gaea_dark:hover:bg-gray-700">
                  <i class="fas fa-microphone text-gray-500 gaea_dark:text-gray-400"></i>
                </button>
              </div>
            </div>
            <button
              @click="isAiResponding ? stopAiResponse() : sendMessage()"
              :disabled="!canSendMessage"
              :class="['btn px-6 py-3 rounded-full shadow-lg transition-all transform hover:-translate-y-1',
                      isAiResponding ? 'bg-red-500 hover:bg-red-600' : 'bg-gradient-to-r from-primary-500 to-secondary-500 hover:from-primary-600 hover:to-secondary-600',
                      !canSendMessage ? 'opacity-50 cursor-not-allowed' : 'btn-custom'
              ]">
              <i :class="['fas', isAiResponding ? 'fa-stop' : 'fa-paper-plane', 'mr-2']"></i>
              {{ isAiResponding ? '停止' : '发送' }}
            </button>
          </div>
          
          <!-- 输入帮助文本 -->
          <div class="mt-2 text-center text-xs text-gray-500 gaea_dark:text-gray-400">
            输入您的问题，或尝试左侧的模板提示 · 按 Enter 键发送
          </div>
        </div>
      </div>
    </div>
  </div>
</template>

<script setup>
import { ref, computed, watch, nextTick, onMounted } from 'vue';

const isDarkMode = ref(false);
const isSidebarOpen = ref(window.innerWidth > 768);
const chatHistory = ref([
  {
    id: 1,
    title: '评估助手对话',
    type: 'evaluation',
    messages: [
      { sender: 'ai', content: '您好，我是评估助手，很高兴为您提供帮助。请问有什么需要我评估的内容吗？您可以上传相关文件以获得更准确的评估。' },
      { sender: 'user', content: '我想评估一份报告', files: [] }
    ],
    isEditing: false,
    editName: ''
  },
  {
    id: 2,
    title: '决策助手对话',
    type: 'decision',
    messages: [
      { sender: 'ai', content: '您好，我是决策助手。请选择一个想定，我将帮助您进行分析和决策。' }
    ],
    isEditing: false,
    editName: ''
  },
  {
    id: 3,
    title: '空白对话',
    type: 'general',
    messages: [],
    isEditing: false,
    editName: ''
  }
]);
const selectedChatIndex = ref(0);
const userInput = ref('');
const isAiResponding = ref(false);
const isAiTyping = ref(false);
const selectedScenario = ref('');
const uploadedFiles = ref([]);
const chatContainer = ref(null);
const inputField = ref(null);
const pageLoading = ref(true);

// 模拟想定数据
const scenarios = ref([
  { id: 'scenario1', name: '业务决策分析' },
  { id: 'scenario2', name: '投资风险评估' },
  { id: 'scenario3', name: '产品发布策略' }
]);

// 计算属性
const selectedChat = computed(() => {
  return chatHistory.value[selectedChatIndex.value] || null;
});

const currentMessages = computed(() => {
  return selectedChat.value ? selectedChat.value.messages : [];
});

const canSendMessage = computed(() => {
  if (isAiResponding.value) return true; // 可以终止响应
  if (!userInput.value.trim() && uploadedFiles.value.length === 0) return false;
  if (selectedChat.value && selectedChat.value.type === 'decision' && !selectedScenario.value) return false;
  return true;
});

// 方法
const toggleSidebar = () => {
  isSidebarOpen.value = !isSidebarOpen.value;
};

const goBack = () => {
  alert('返回到 AI 商店页面');
};

const selectChat = (index) => {
  selectedChatIndex.value = index;
  if (window.innerWidth <= 768) {
    isSidebarOpen.value = false;
  }
};

const createNewChat = () => {
  const newChat = {
    id: Date.now(),
    title: `新对话 ${chatHistory.value.length + 1}`,
    type: 'general',
    messages: [],
    isEditing: false,
    editName: ''
  };
  chatHistory.value.unshift(newChat);
  selectedChatIndex.value = 0;
  
  nextTick(() => {
    if(inputField.value) {
      inputField.value.focus();
    }
  });
};

const renameChat = (index) => {
  chatHistory.value[index].isEditing = true;
  chatHistory.value[index].editName = chatHistory.value[index].title;
};

const finishRenaming = (index) => {
  const chat = chatHistory.value[index];
  if (chat.editName && chat.editName.trim()) {
    chat.title = chat.editName.trim();
  }
  chat.isEditing = false;
};

const deleteChat = (index) => {
  if (confirm('确定要删除这个对话吗？')) {
    chatHistory.value.splice(index, 1);
    if (chatHistory.value.length === 0) {
      createNewChat();
    }
    if (selectedChatIndex.value >= chatHistory.value.length) {
      selectedChatIndex.value = chatHistory.value.length - 1;
    }
  }
};

const handleFileUpload = (event) => {
  const files = Array.from(event.target.files);
  uploadedFiles.value = files;
};

const useTemplate = (template) => {
  userInput.value = template;
  
  nextTick(() => {
    if(inputField.value) {
      inputField.value.focus();
    }
  });
};

const focusInput = () => {
  nextTick(() => {
    if(inputField.value) {
      inputField.value.focus();
    }
  });
};

const formatDate = () => {
  const date = new Date();
  return `${date.getMonth() + 1}月${date.getDate()}日`;
};

const formatFileSize = (bytes) => {
  if (bytes < 1024) return bytes + ' B';
  else if (bytes < 1048576) return (bytes / 1024).toFixed(1) + ' KB';
  else return (bytes / 1048576).toFixed(1) + ' MB';
};

const sendMessage = () => {
  if (!canSendMessage.value || (userInput.value.trim() === '' && uploadedFiles.value.length === 0)) {
    return;
  }

  // 添加用户消息
  const userMessage = {
    sender: 'user',
    content: userInput.value.trim(),
    files: uploadedFiles.value.map(file => ({
      name: file.name,
      size: file.size,
      type: file.type
    }))
  };
  
  if (!selectedChat.value.messages || selectedChat.value.messages.length === 0) {
    // 如果是第一条消息，更新对话标题
    selectedChat.value.title = userInput.value.slice(0, 20) + (userInput.value.length > 20 ? '...' : '');
  }
  
  selectedChat.value.messages.push(userMessage);
  
  // 清空输入
  userInput.value = '';
  uploadedFiles.value = [];
  
  // 模拟AI响应
  isAiResponding.value = true;
  isAiTyping.value = true;

  // 滚动到底部
  scrollToBottom();
  
  // 模拟AI打字延迟
  setTimeout(() => {
    isAiTyping.value = false;
    
    // 根据不同类型的助手生成不同响应
    let aiResponse;
    if (selectedChat.value.type === 'evaluation') {
      aiResponse = {
        sender: 'ai',
        content: `我已收到您的消息${userMessage.files.length ? '和上传的文件' : ''}。根据您提供的信息，我的评估如下：\n\n1. 该内容结构完整，逻辑清晰\n2. 数据支持充分，论证有力\n3. 建议您在第二部分增加更多实证数据\n\n如有其他问题，请继续提问。`
      };
    } else if (selectedChat.value.type === 'decision') {
      const scenarioName = scenarios.value.find(s => s.id === selectedScenario.value)?.name || '未选择想定';
      aiResponse = {
        sender: 'ai',
        content: `基于"${scenarioName}"想定分析，我的决策建议如下：\n\n1. 短期策略：优先考虑市场稳定性，控制风险\n2. 中期策略：逐步扩大市场份额，增加产品多样性\n3. 长期策略：寻求创新突破，建立行业领导地位\n\n您对哪一部分决策有疑问？我可以提供更详细的分析。`
      };
    } else {
      aiResponse = {
        sender: 'ai',
        content: `感谢您的提问。我已理解您的问题，我的回答如下：\n\n根据您提供的信息，这个问题涉及多个方面。首先，我们需要考虑基本原则；其次，要分析可能的影响因素；最后，给出具体建议。\n\n您是否需要我对某个特定方面进行更深入的解释？`
      };
    }
    
    selectedChat.value.messages.push(aiResponse);
    isAiResponding.value = false;
    
    // 再次滚动到底部
    scrollToBottom();
  }, 2000);
};

const stopAiResponse = () => {
  isAiResponding.value = false;
  isAiTyping.value = false;
};

const scrollToBottom = () => {
  nextTick(() => {
    if (chatContainer.value) {
      chatContainer.value.scrollTop = chatContainer.value.scrollHeight;
    }
  });
};

// 监听器
watch(isDarkMode, (newVal) => {
  document.documentElement.setAttribute('data-theme', newVal ? 'gaea_dark' : 'gaea');
  document.documentElement.classList.toggle('gaea_dark', newVal);
});

watch(selectedChat, () => {
  // 当选择新的对话时，滚动到对话的底部
  scrollToBottom();
});

// 当组件挂载时
onMounted(() => {
  // 初始设置暗色/亮色模式
  document.documentElement.setAttribute('data-theme', isDarkMode.value ? 'gaea_dark' : 'gaea');
  document.documentElement.classList.toggle('gaea_dark', isDarkMode.value);
  
  // 模拟页面加载
  setTimeout(() => {
    const loadingOverlay = document.getElementById('pageLoadingOverlay');
    loadingOverlay.style.opacity = '0';
    setTimeout(() => {
      loadingOverlay.style.display = 'none';
      pageLoading.value = false;
    }, 500);
  }, 2000);
  
  // 初始滚动到对话底部
  scrollToBottom();
  
  // 响应窗口大小变化
  window.addEventListener('resize', () => {
    if (window.innerWidth > 768) {
      isSidebarOpen.value = true;
    } else {
      isSidebarOpen.value = false;
    }
  });
});
</script>

<style>
/* 移除重复的色彩系统和主题变量，使用公共样式 */

.sidebar {
  width: 320px;
  transition: all 0.4s cubic-bezier(0.4, 0, 0.2, 1);
  box-shadow: 0 10px 15px rgba(0, 0, 0, 0.05), 0 4px 6px rgba(0, 0, 0, 0.08);
  border-radius: 0 1rem 1rem 0;
  overflow: hidden;
}

.chat-area {
  height: calc(100vh - 200px);
  overflow-y: auto;
  padding-bottom: 20px;
  scroll-behavior: smooth;
}

@media (max-width: 768px) {
  .sidebar {
    width: 100%;
    position: fixed;
    z-index: 40;
    transform: translateX(-100%);
    border-radius: 0;
  }
  
  .sidebar.active {
    transform: translateX(0);
  }
}

.message {
  transition: all 0.4s cubic-bezier(0.4, 0, 0.2, 1);
  opacity: 0;
  transform: translateY(20px);
  animation: message-appear 0.5s forwards;
}

@keyframes message-appear {
  to {
    opacity: 1;
    transform: translateY(0);
  }
}

.message:hover {
  transform: translateY(-2px);
}

.btn-custom {
  border-radius: 0.75rem;
  transition: all 0.3s cubic-bezier(0.4, 0, 0.2, 1);
  position: relative;
  overflow: hidden;
}

.btn-custom::after {
  content: "";
  position: absolute;
  top: 50%;
  left: 50%;
  width: 5px;
  height: 5px;
  background: rgba(255, 255, 255, 0.4);
  opacity: 0;
  border-radius: 100%;
  transform: scale(1, 1) translate(-50%);
  transform-origin: 50% 50%;
}

.btn-custom:hover::after {
  animation: ripple 1s ease-out;
}

@keyframes ripple {
  0% {
    transform: scale(0, 0);
    opacity: 0.5;
  }
  100% {
    transform: scale(30, 30);
    opacity: 0;
  }
}

.btn-custom:hover {
  transform: translateY(-3px);
  box-shadow: 0 20px 25px rgba(0, 0, 0, 0.07), 0 10px 10px rgba(0, 0, 0, 0.04);
}

.btn-custom:active {
  transform: translateY(1px);
}

/* 动画 */
@keyframes float {
  0% { transform: translateY(0px); }
  50% { transform: translateY(-10px); }
  100% { transform: translateY(0px); }
}

@keyframes pulse {
  0% { transform: scale(1); }
  50% { transform: scale(1.05); }
  100% { transform: scale(1); }
}

@keyframes slide-up {
  0% { transform: translateY(20px); opacity: 0; }
  100% { transform: translateY(0); opacity: 1; }
}

.animate-float {
  animation: float 6s ease-in-out infinite;
}

.animate-pulse {
  animation: pulse 3s ease-in-out infinite;
}

.slide-up {
  animation: slide-up 0.5s ease forwards;
}

/* 历史记录卡片 */
.history-card {
  background: white;
  border-radius: 0.75rem;
  transition: all 0.3s ease;
  border-left: 3px solid transparent;
}

.history-card:hover {
  transform: translateX(5px);
  background: var(--color-primary-content);
  border-left: 3px solid var(--color-primary);
}

.history-card.active {
  background: var(--color-primary-content);
  border-left: 3px solid var(--color-primary);
}

[data-theme="gaea_dark"] .history-card {
  background: var(--color-base-300);
}

[data-theme="gaea_dark"] .history-card:hover {
  background: var(--color-base-200);
  border-left: 3px solid var(--color-primary);
}

[data-theme="gaea_dark"] .history-card.active {
  background: var(--color-base-200);
  border-left: 3px solid var(--color-primary);
}

/* 输入动画 */
.typing-dot {
  display: inline-block;
  width: 8px;
  height: 8px;
  border-radius: 50%;
  margin-right: 3px;
  background-color: var(--color-primary);
  animation: typing-dot 1.4s infinite ease-in-out both;
}

.typing-dot:nth-child(1) {
  animation-delay: -0.32s;
}

.typing-dot:nth-child(2) {
  animation-delay: -0.16s;
}

@keyframes typing-dot {
  0%, 80%, 100% { 
    transform: scale(0);
  }
  40% { 
    transform: scale(1.0);
  }
}

/* 导航元素 */
.nav-pill {
  transition: all 0.3s ease;
  border-radius: 1rem;
  font-weight: 500;
}

.nav-pill:hover {
  background-color: var(--color-primary-content);
  color: var(--color-primary);
}

[data-theme="gaea_dark"] .nav-pill:hover {
  background-color: var(--color-base-300);
  color: var(--color-primary-content);
}

/* 自定义输入框 */
.custom-input {
  transition: all 0.3s ease;
  border: 2px solid var(--color-base-300);
  border-radius: 1rem;
  box-shadow: 0 4px 6px rgba(0, 0, 0, 0.05), 0 1px 3px rgba(0, 0, 0, 0.1);
}

.custom-input:focus {
  border-color: var(--color-primary);
  box-shadow: 0 0 0 3px rgba(59, 130, 246, 0.25);
}

[data-theme="gaea_dark"] .custom-input {
  border-color: var(--color-base-300);
  background-color: var(--color-base-200);
  color: var(--color-base-content);
}

[data-theme="gaea_dark"] .custom-input:focus {
  border-color: var(--color-primary);
}

/* 引导页面 */
.onboarding-container {
  display: flex;
  flex-direction: column;
  align-items: center;
  justify-content: center;
  height: 100%;
  padding: 2rem;
  text-align: center;
  position: relative;
}

.onboarding-heading {
  font-size: 2.5rem;
  font-weight: 700;
  margin-bottom: 1.5rem;
  background: linear-gradient(135deg, var(--color-primary), var(--color-secondary));
  -webkit-background-clip: text;
  -webkit-text-fill-color: transparent;
  animation: slide-up 0.5s ease forwards;
  opacity: 0;
  transform: translateY(20px);
  animation-delay: 0.2s;
}

.onboarding-subheading {
  font-size: 1.2rem;
  margin-bottom: 2rem;
  color: var(--color-base-content);
  max-width: 600px;
  animation: slide-up 0.5s ease forwards;
  opacity: 0;
  transform: translateY(20px);
  animation-delay: 0.4s;
}

/* 功能卡片 */
.feature-card {
  background: white;
  border-radius: 1rem;
  padding: 1.5rem;
  margin: 0.75rem;
  box-shadow: 0 10px 15px rgba(0, 0, 0, 0.05), 0 4px 6px rgba(0, 0, 0, 0.08);
  transition: all 0.3s ease;
  width: 180px;
  height: 200px;
  display: flex;
  flex-direction: column;
  align-items: center;
  justify-content: center;
  position: relative;
  overflow: hidden;
  animation: slide-up 0.5s ease forwards;
  opacity: 0;
  transform: translateY(20px);
}

.feature-card:nth-child(1) {
  animation-delay: 0.6s;
}

.feature-card:nth-child(2) {
  animation-delay: 0.8s;
}

.feature-card:nth-child(3) {
  animation-delay: 1s;
}

.feature-card::before {
  content: "";
  position: absolute;
  top: 0;
  left: 0;
  width: 100%;
  height: 100%;
  background: linear-gradient(135deg, rgba(37, 99, 235, 0.1), rgba(138, 79, 255, 0.1));
  opacity: 0;
  transition: all 0.3s ease;
  z-index: 1;
}

.feature-card:hover {
  transform: translateY(-10px);
  box-shadow: 0 20px 25px rgba(0, 0, 0, 0.07), 0 10px 10px rgba(0, 0, 0, 0.04);
}

.feature-card:hover::before {
  opacity: 1;
}

.feature-icon {
  font-size: 2.5rem;
  margin-bottom: 1rem;
  color: var(--color-primary);
  position: relative;
  z-index: 2;
}

.feature-title {
  font-weight: 600;
  margin-bottom: 0.5rem;
  position: relative;
  z-index: 2;
}

.feature-description {
  font-size: 0.875rem;
  color: var(--color-base-content);
  position: relative;
  z-index: 2;
}

[data-theme="gaea_dark"] .feature-card {
  background: var(--color-base-300);
}

[data-theme="gaea_dark"] .feature-description {
  color: var(--color-base-content);
}

/* 装饰元素 */
.curved-background {
  position: absolute;
  bottom: -50px;
  left: -50px;
  width: 120%;
  height: 200px;
  background: linear-gradient(135deg, var(--color-primary-content), var(--color-secondary-content));
  border-radius: 50% 50% 0 0;
  opacity: 0.4;
  z-index: 0;
}

.input-decoration {
  position: absolute;
  bottom: 80px;
  right: -30px;
  width: 120px;
  height: 120px;
  border-radius: 50%;
  background: linear-gradient(135deg, var(--color-primary), var(--color-secondary));
  opacity: 0.2;
  z-index: -1;
}

/* 页面加载动画 */
.page-loading-overlay {
  position: fixed;
  top: 0;
  left: 0;
  width: 100%;
  height: 100%;
  background: white;
  display: flex;
  justify-content: center;
  align-items: center;
  z-index: 9999;
  transition: all 0.5s ease;
}

[data-theme="gaea_dark"] .page-loading-overlay {
  background: var(--color-base-100);
}

.page-loading-logo {
  width: 80px;
  height: 80px;
  margin-bottom: 2rem;
  position: relative;
}

.page-loading-logo::before {
  content: "";
  position: absolute;
  top: 0;
  left: 0;
  right: 0;
  bottom: 0;
  border: 4px solid transparent;
  border-radius: 50%;
  border-top-color: var(--color-primary);
  border-bottom-color: var(--color-secondary);
  animation: rotate 1.5s linear infinite;
}

.page-loading-logo::after {
  content: "";
  position: absolute;
  top: 10px;
  left: 10px;
  right: 10px;
  bottom: 10px;
  border: 3px solid transparent;
  border-radius: 50%;
  border-left-color: var(--color-primary);
  border-right-color: var(--color-secondary);
  animation: rotate 1s linear infinite reverse;
}

@keyframes rotate {
  0% { transform: rotate(0deg); }
  100% { transform: rotate(360deg); }
}

@keyframes fade-in {
  0% { opacity: 0; }
  100% { opacity: 1; }
}
</style>