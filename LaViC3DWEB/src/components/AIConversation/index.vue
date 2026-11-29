<template>
  <!-- 
    This component is named "AIConversationPage" in the script setup,
    but the file name is index.vue, which causes the linter warning.
    It's used this way for routing purposes.
  -->
  <div class="flex flex-col h-screen overflow-hidden">
    <!-- 左侧边栏 -->
    <div class="flex h-full">
      
      <!-- 主导航栏 -->
      <div class="w-72 bg-white border-r border-gray-200 flex flex-col">
        <!-- 顶部标题 -->
        <div class="p-4 border-b border-gray-200">
          <div class="font-bold text-lg truncate max-w-xs pb-6" :title="route.query.name">{{ route.query.name }}</div>
          <button @click="startNewChat" class="daisy-btn daisy-btn-primary">
            <i class="fas fa-plus"></i> 开启新对话
          </button>
        </div>

        <!-- 导航列表 -->
        <div class="overflow-y-auto flex-1">
          <!-- 动态渲染导航列表 -->
          <div v-for="item in conversationList" :key="item.category" class="px-4 py-2">
            <div class="text-xs text-gray-500 font-medium mb-1" v-if="item.conversations.length > 0">{{ item.category }}</div>
            <div v-if="Array.isArray(item.conversations) && item.conversations.length > 0">
              <div v-for="conversation in item.conversations" 
                   :key="conversation.conversationId" 
                   class="py-2 px-2 text-sm hover:bg-primary/80 cursor-pointer rounded-lg group mt-2"
                   :class="{'bg-primary text-primary-content': selectedConversationId === conversation.conversationId}"
                   @click="selectNavItem(conversation.name, conversation.conversationId)">
                <div class="flex justify-between items-center">
                  <div v-if="isRenaming && renamingChatMap[conversation.conversationId]" class="flex-1">
                    <input 
                      type="text" 
                      v-model="newChatName" 
                      class="w-full px-2 py-1 text-sm border border-blue-300 rounded"
                      @blur="saveNewChatName"
                      @keyup.enter="saveNewChatName"
                      ref="renameInput"
                      placeholder="输入新名称"
                    >
                  </div>
                  <span v-else class="truncate flex-1">{{ chatNameMap[conversation.conversationId] || conversation.name }}</span>
                  <div v-if="isRenaming && renamingChatMap[conversation.conversationId]" class="flex space-x-1">
                    <button @click.stop="saveNewChatName" class="p-1 text-gray-500 hover:text-green-500">
                      <i class="fas fa-save text-xs"></i>
                    </button>
                </div>
                  <div v-else-if="showMenuFor === conversation.conversationId" class="menu-container">
                      <div class="popup-menu">
                        <div @click.stop="renameChat(conversation.conversationId, conversation.name)" class="menu-item">
                          <i class="fas fa-edit text-xs mr-2"></i>
                          <span>重命名</span>
                    </div>
                        <div @click.stop="deleteChat(conversation)" class="menu-item text-red-500">
                          <i class="fas fa-trash-alt text-xs mr-2"></i>
                          <span>删除</span>
                    </div>
                  </div>
                      <button @click.stop="toggleMenu(conversation.conversationId)" class="menu-trigger">
                        <i class="fas fa-ellipsis-h text-xs"></i>
                      </button>
                </div>
                  <div v-else class="menu-trigger-container">
                    <button @click.stop="toggleMenu(conversation.conversationId)" class="menu-trigger">
                      <i class="fas fa-ellipsis-h text-xs"></i>
                  </button>
              </div>
            </div>
          </div>
        </div>
      </div>

          <!-- 显示无会话时的提示 -->
          <div v-if="isConversationListEmpty" 
               class="px-4 py-8 text-center text-gray-500">
            暂无会话记录
            </div>
          </div>
        </div>

      <!-- 主内容区域 -->
      <div class="flex-1 flex flex-col">
        <!-- 顶部标题栏 -->
        <div class="bg-white p-4 flex items-center justify-between relative">
          <button @click="closeChat" class="daisy-btn">
            <i class="fas fa-arrow-left"></i>
            返回列表
          </button>
          <h1 class="text-lg font-medium font-bold truncate text-center absolute left-1/2 transform -translate-x-1/2">{{ selectedNavItem }}</h1>
          <div class="w-[120px]"></div> <!-- 空白元素保持布局平衡 -->
        </div>
              
        <!-- 聊天内容区域 -->
        <div class="flex-1 bg-white overflow-y-auto flex justify-center" ref="messageContainer" @scroll="handleScroll">
          <div class="w-full max-w-4xl">
            <!-- 初始欢迎界面 -->
            <div v-if="!hasMessages" class="flex flex-col items-center justify-center h-full p-8">
              <!-- 欢迎图标 -->
              <div class="text-4xl text-blue-600 mb-6">
                <i class="fas fa-comment-dots text-blue-600 text-5xl"></i>
              </div>
              
              <!-- 欢迎文本 -->
              <h1 class="text-2xl font-bold mb-3">智能对话助手</h1>
              <p class="text-gray-600 text-center max-w-lg mb-8">
                您好！我可以帮助解答问题，请直接在下方输入您想咨询的内容。
              </p>
            </div>
            
            <!-- 消息区域 -->
            <div v-else class="p-6">
              <div v-for="(msg, index) in currentChatMessages" :key="index">
                <!-- 用户消息 -->
                <div v-if="msg.type === 'user'" class="flex justify-end mb-4">
                  <div class="max-w-md bg-blue-100 p-3 rounded-lg">
                    <p>{{ msg.content }}</p>
                  </div>
                </div>
                
                <!-- AI消息 -->
                <div v-else class="flex mb-4 items-top">
                  <!-- AI头像 -->
                  <div class="daisy-avatar mr-2 ">
                    <div class="w-8 h-8 rounded-full bg-primary mt-3">
                      <img :src="route.query.icon" style="width: 100%;height: 100%;" />
                    </div>
                  </div>
                  
                  <!-- AI消息内容区域 -->
                  <div class="flex-1 flex flex-col">
                    <!-- 深度思考部分 -->
                    <div v-if="msg.reasoning" class="mb-4">
                      <div :id="`collapse-${msg.id || index}`" :class="{ 'daisy-collapse-open': msg.collapeOpen }" class="daisy-collapse bg-base-100 border border-base-300">
                        <input type="checkbox" :id="`collapse-${msg.id || index}`" class="peer collapse-checkbox" /> 
                        <div class="daisy-collapse-title bg-gray-100 font-medium" @click.stop="toggleCollapse(msg)">
                          深度思考
                        </div>
                        <div class="daisy-collapse-content"> 
                          <div class="pt-2 text-sm text-gray-500 whitespace-pre-wrap">
                            {{ msg.reasoning }}
                          </div>
                        </div>
                      </div>
                    </div>
                    <!-- AI回复内容 -->
                    <div class="p-3 rounded-lg w-full">
                      <p v-html="formatContent(msg.content === '正在生成回复...' || msg.content === '正在思考中...' ? 
                          (msg.content + '<span class=\'loading-icon inline-flex\'><i class=\'fas fa-circle-notch fa-spin ml-2\'></i></span>') : 
                          msg.content)"></p>
                    </div>
                  </div>
                </div>
              </div>
            </div>
            <!-- 滚动到底部按钮 -->
          <button v-if="showScrollButton" class="scroll-to-bottom-btn" @click="scrollToBottom">
            <i class="fas fa-arrow-down"></i>
          </button>
          </div>
        </div>

        <!-- 底部输入区域 -->
        <div class="bg-white p-4 w-full">
          <div class="flex justify-center mb-4">
            <button @click="startNewChat" class="daisy-btn daisy-btn-primary daisy-btn-sm">
              <i class="fas fa-plus"></i> 开启新对话
            </button>
          </div>
          <div class="max-w-3xl mx-auto relative">
            <div class="flex flex-col bg-gray-100 rounded-lg" :class="{'p-2 rounded-lg': route.query.requestType === 'Decision'}">
              <!-- 级联选择器 -->
              <div v-if="route.query.requestType === 'Decision'" class="mb-2">
                <a-cascader 
                  v-model:value="cascaderValue" 
                  :options="options" 
                  style="width: 100%;" 
                  :load-data="loadChildOptions" 
                  placeholder="请依次选择想定/批次/运行" 
                  change-on-select 
                  :show-search="true"
                  @change="handleCascaderChange"
                />
              </div>
              <div class="flex rounded-lg shadow-sm border border-gray-200 overflow-hidden ">
                <textarea
                  v-model="inputMessage"
                  rows="3"
                  class="daisy-textarea border-none w-full resize-none focus:ring-0 focus:outline-none focus:border-none p-2 bg-gray-100"
                  placeholder="请输入您的问题..."
                  @keydown.enter.prevent="!isStreaming && inputMessage.trim() && sendMessage()"
                ></textarea>
                <div class="flex items-center pr-6">
                  <button
                    v-if="!isCurrentChatStreaming"
                    class="daisy-btn daisy-btn-primary ml-2"
                    :disabled="!inputMessage.trim()"
                    @click="sendMessage"
                  >
                    <i class="fas fa-paper-plane"></i>
                    发送
                  </button>
                  <button
                    v-else
                    class="daisy-btn daisy-btn-error ml-2"
                    @click="stopStreaming"
                  >
                    <i class="fas fa-stop-circle mr-1"></i>
                    终止
                  </button>
                </div>
              </div>
            </div>
          </div>
        </div>
      </div>
    </div>
  </div>

  <!-- 添加确认删除对话框 -->
  <dialog id="delete_chat_modal" class="daisy-modal">
    <div class="daisy-modal-box">
      <h3 class="text-lg font-bold">确认删除</h3>
      <p class="py-4">您确定要删除这个会话吗？此操作无法撤销。</p>
      <div class="daisy-modal-action">
        <form method="dialog" class="flex gap-2">
          <button @click="confirmDeleteChat" class="daisy-btn daisy-btn-error">删除</button>
          <button class="daisy-btn">取消</button>
        </form>
      </div>
    </div>
  </dialog>
</template>

<script setup name="AIConversationPage">
import { ref, onMounted, onBeforeUnmount, computed, nextTick, watch } from 'vue';
import { message } from "ant-design-vue";
import { getAllBot, getAllSysOfSysStep, getCopyNoBySimulation,getAllConversation,deleteConversation,getMsgByConversationId,saveConversation,rename } from '../../utils/cesium';
import MarkdownIt from 'markdown-it';
import hljs from 'highlight.js';
import 'highlight.js/styles/atom-one-dark.css';
import { useRoute, useRouter } from 'vue-router';

const route = useRoute();
const router = useRouter();
// 定义选中的导航项
const selectedNavItem = ref('');

// 级联选择器相关变量
const showCascader = ref(false);
const cascaderValue = ref([]);
const options = ref([]);

// 请求类型
let requestType = ref('');
if(window.requestType === 'unified') {
  requestType.value = 'lavic-core';
} else {
  requestType.value = 'lavic_agent';
}

// 会话名称映射表，用于重命名
const chatNameMap = ref({});

// 重命名相关变量
const isRenaming = ref(false);
const renamingChatMap = ref({});
const newChatName = ref('');
const renameInput = ref(null);

// 菜单显示控制变量
const showMenuFor = ref('');

// 所有会话的消息记录
const allChats = ref({});

// 消息及输入相关
let messageId = ref(0);
const inputMessage = ref('');
const isStreaming = ref(false);
let currentController = null;

// 记录每个会话的流式响应状态
const streamingStatus = ref({});

// 添加状态变量存储当前选中的会话ID
const selectedConversationId = ref('');
let currentConversationId = null; // 添加全局变量声明

// 计算属性：当前选中会话的消息
const currentChatMessages = computed(() => {
  return allChats.value[selectedConversationId.value] || [];
});

// 计算属性：当前会话是否正在流式响应
const isCurrentChatStreaming = computed(() => {
  return streamingStatus.value[selectedConversationId.value] || false;
});

// 计算属性：是否有消息
const hasMessages = computed(() => {
  return currentChatMessages.value.length > 0;
});

const closeChat = () => {
  router.push('/AIHub');
}

let conversationList = ref([]);
// 获取所有会话列表
const getAllConversationList = async () => {
  try {
    const res = await getAllConversation({
      botId: route.query.id
    });
    
    if (res.code === 200) {
      // 格式化成数组格式，category和conversations
      conversationList.value = Object.entries(res.data || {})
        .map(([key, value]) => ({
          category: key,
          conversations: value
        }));
      
      // 获取所有会话（从原始响应中提取）
      const allConversations = Object.values(res.data || {})
        .filter(arr => Array.isArray(arr) && arr.length > 0)
        .flat();
      
      if (allConversations.length > 0) {
        // 选择第一个会话
        // await selectNavItem(allConversations[0].name, allConversations[0].conversationId);
      } else {
        // message.info('暂无会话');
      }
    } else {
      message.error(res.message);
    }
  } catch (error) {
    console.error('获取会话列表失败:', error);
    message.error('获取会话列表失败');
  }
};

// 初始化 markdown-it 配置
const md = new MarkdownIt({
  html: true,
  linkify: true,
  breaks: true,
  highlight: function (str, lang) {
    if (lang && hljs.getLanguage(lang)) {
      try {
        const highlighted = hljs.highlight(str, { language: lang, ignoreIllegals: true }).value;
        return `<div class="code-block">
                <pre class="code-content"><code class="hljs ${lang}">${highlighted}</code></pre>
              </div>`;
      } catch (error) {
        console.error('高亮失败:', error);
      }
    }
    return `<pre class="code-content"><code class="hljs">${md.utils.escapeHtml(str)}</code></pre>`;
  }
});


// 选择导航项
const selectNavItem = async (title, conversationId) => {
  // 更新选中的会话ID和标题
  selectedNavItem.value = title;
  selectedConversationId.value = conversationId;
  // showMenuFor.value = ''; // 关闭可能打开的菜单
  
  // 如果有其他会话正在流式响应中，不要中断，但要确保UI显示正确
  // 注意：这里不会中断实际的API请求，只是确保UI状态正确
  
  // 查找选中的会话
  let selectedConversation = null;
  
  // 遍历所有分类，找到对应的会话
  for (const category of conversationList.value || []) {
    if (Array.isArray(category.conversations)) {
      const found = category.conversations.find(conv => conv.conversationId === conversationId);
      if (found) {
        selectedConversation = found;
        break;
      }
    }
  }
  
  if (selectedConversation) {
    // 使用conversationId作为键查找缓存
    const cacheKey = selectedConversation.conversationId;
    
    // 检查是否已经获取过此会话的消息
    if (allChats.value[cacheKey] && allChats.value[cacheKey].length > 0) {
      // 已有消息，不再重新获取
      console.log('使用已有消息记录:', cacheKey, allChats.value[cacheKey].length);
      return;
    }
    
    try {
      // 获取该会话的消息列表
      const res = await getMsgByConversationId({
        conversationId: selectedConversation.conversationId
      });
      
      if (res.code === 200) {
        // 处理获取到的消息列表
        const messages = res.data || [];
        
        // 初始化当前会话的消息数组
        allChats.value[cacheKey] = [];
        
        // 如果没有消息，显示空数组
        if (messages.length === 0) {
          return;
        }
        
        // 按照消息创建时间排序（确保顺序正确）
        const sortedMessages = [...messages].sort((a, b) => {
          const timeA = new Date(a.createOn || a.createTime || 0).getTime();
          const timeB = new Date(b.createOn || b.createTime || 0).getTime();
          return timeA - timeB;
        });
        
        // 转换消息格式并添加到会话
        sortedMessages.forEach(msg => {
          // 根据消息类型处理
          if (msg.role === 'User' || msg.role === 'user') {
            allChats.value[cacheKey].push({
              id: messageId.value++,
              time: new Date(msg.createOn || msg.createTime || 0).getTime(),
              type: 'user',
              content: msg.content || ''
            });
          } else if (msg.role === 'Assistant' || msg.role === 'assistant') {
            // 处理AI回复，尝试解析reasoning
            const { content, _reasoning } = parseContent(msg.content || '');
            const reasoningContent = msg.think|| '';
            allChats.value[cacheKey].push({
              id: messageId.value++,
              time: new Date(msg.createOn || msg.createTime || 0).getTime(),
              type: 'ai',
              content: content,
              collapeOpen: false,
              reasoning: reasoningContent || msg.reasoning || ''
            });
          }
        });
        
        // 打印调试信息
        console.log('已加载消息:', cacheKey, allChats.value[cacheKey].length);
      } else {
        message.error({ content: res.message || '加载消息失败', key: 'loadMessages' });
      }
    } catch (error) {
      console.error('获取会话消息失败:', error);
      message.error({ content: '获取消息时出错', key: 'loadMessages' });
    }
  } else {
    console.warn('找不到会话:', title);
    // 如果找不到会话，初始化空消息数组
    allChats.value[conversationId] = [];
  }
};

// 切换弹出菜单
const toggleMenu = (conversationId) => {
  // 如果已经打开的是当前菜单，则关闭它
  if (showMenuFor.value === conversationId) {
    showMenuFor.value = '';
  } else {
    // 否则关闭之前打开的菜单，打开新菜单
    showMenuFor.value = conversationId;
  }
};

// 重命名会话
const renameChat = (conversationId, chatName) => {
  // 将所有会话重置为非重命名状态
  Object.keys(renamingChatMap.value).forEach(key => {
    renamingChatMap.value[key] = false;
  });
  
  // 设置当前会话为重命名状态
  renamingChatMap.value[conversationId] = true;
  newChatName.value = chatNameMap.value[conversationId] || chatName;
  isRenaming.value = true; // 激活重命名状态
  showMenuFor.value = ''; // 关闭菜单
  
  // 下一帧时自动聚焦输入框
  nextTick(() => {
    if (renameInput.value) {
      renameInput.value.focus();
    }
  });
};

// 保存新的会话名称
const saveNewChatName = async () => {
  if (newChatName.value.trim()) {
    const res = await rename({
      conversationId: selectedConversationId.value,
      newName: newChatName.value.trim()
    })
    if(res.code === 200) {
      chatNameMap.value[selectedConversationId.value] = newChatName.value.trim();
      message.success('重命名成功');
    } else {
      message.error(res.message);
    }
  }
  isRenaming.value = false;
  renamingChatMap.value[selectedConversationId.value] = false;
};

// 删除会话相关变量
const chatToDelete = ref(null);

// 删除会话
const deleteChat = (chat) => {
  chatToDelete.value = chat;
  document.getElementById('delete_chat_modal').showModal();
};

// 确认删除会话
const confirmDeleteChat = async () => {
  if (!chatToDelete.value) return;
  
  try {
    // 调用删除接口
    const res = await deleteConversation({
      conversationId: chatToDelete.value.conversationId
    });
    
    if (res.code === 200) {
      // 删除消息记录
      if (allChats.value[chatToDelete.value.conversationId]) {
        delete allChats.value[chatToDelete.value.conversationId];
      }
      
      // 删除重命名记录
      if (chatNameMap.value[chatToDelete.value.conversationId]) {
        delete chatNameMap.value[chatToDelete.value.conversationId];
      }
      
      // 如果删除的是当前选中的会话，清空所选会话和内容
      if (selectedConversationId.value === chatToDelete.value.conversationId) {
        // 清空所选会话ID和标题
        selectedConversationId.value = '';
        selectedNavItem.value = '';
        
        // 刷新会话列表
        await getAllConversationList();
      } else {
        // 否则只刷新列表
        await getAllConversationList();
      }
      
      message.success('删除成功');
    } else {
      message.error(res.message || '删除失败');
    }
  } catch (error) {
    console.error('删除会话出错:', error);
    message.error('删除会话时发生错误');
  } finally {
    // 清空要删除的会话
    chatToDelete.value = null;
    // 关闭菜单
    showMenuFor.value = '';
  }
};

// 关闭所有弹出菜单的事件处理器
const closeAllMenus = () => {
  showMenuFor.value = '';
};

// 组件挂载
onMounted(() => {
  if(!route.query.id) {
    return;
  }
  getAllConversationList();
  getAICardList();
  if(route.query.requestType === 'Decision') {
    getSysData();
  }
  // 复制功能
  window.__copyCode = (code) => {
    copyCode(code);
  };
  
  // 使用事件委托处理复制按钮点击
  document.addEventListener('click', (e) => {
    if (e.target.classList.contains('copy-button')) {
      const code = decodeURIComponent(e.target.dataset.code || '');
      if (code) {
        handleCopy(code);
      }
    } else {
      // 点击其他区域关闭弹出菜单
      closeAllMenus();
    }
  });
  
  // 调试输出会话列表
  setTimeout(() => {
    console.log('会话列表数据:', conversationList.value);
    if (Array.isArray(conversationList.value)) {
      const totalConversations = conversationList.value.reduce((total, category) => {
        return total + (Array.isArray(category.conversations) ? category.conversations.length : 0);
      }, 0);
      console.log('会话总数:', totalConversations);
    }
  }, 2000);
});

// 组件卸载时移除事件监听
onBeforeUnmount(() => {
  delete window.__copyCode;
  document.removeEventListener('click', handleCopy);
  document.removeEventListener('click', closeAllMenus);
  if (currentController) {
    currentController.abort();
  }
});

// 获取卡片列表
const getAICardList = async () => {
  getAllBot({
    name: '',
    pageNum: 1,
    pageSize: 10
  }).then(res => {
    if(res.code === 200) {
      // 处理获取到的机器人列表数据
    } else {
      message.error(res.message);
    }
  });
};

// 复制功能
const copyCode = (code) => {
  navigator.clipboard.writeText(code).then(() => {
    message.success('代码已复制');
  }).catch(() => {
    message.error('复制失败');
  });
};

// 处理复制
const handleCopy = (text) => {
  if (navigator.clipboard) {
    navigator.clipboard.writeText(text)
      .then(() => {
        message.success('复制成功');
      })
      .catch(() => {
        message.error('复制失败');
      });
  } else {
    // 降级方案
    const textarea = document.createElement('textarea');
    textarea.value = text;
    document.body.appendChild(textarea);
    textarea.select();
    try {
      document.execCommand('copy');
      message.success('复制成功');
    } catch {
      message.error('复制失败');
    }
    document.body.removeChild(textarea);
  }
};

// 处理级联选择器变化
const handleCascaderChange = (value) => {
  console.log('级联选择器值变化:', value);
  cascaderValue.value = value;
};

// 获取第一级想定数据
const getSysData = () => {
  getAllSysOfSysStep({
    pageNum: 1,
    pageSize: 9999
  }).then(res => {
    if (res.code === 200) {
      options.value = res.data.content;
      options.value.forEach(item => {
        item.label = item.simulationName;
        item.value = item.simulationSig;
        item.children = [];
        item.isLeaf = false;
      });
    } else {
      message.error(res.message);
    }
  });
};

// 级联选择器的loadData
const loadChildOptions = async (selectedOptions) => {
  const targetOption = selectedOptions[selectedOptions.length - 1];
  targetOption.loading = true;
  
  // 判断只有选择的第一层想定后才请求，选择批次时不请求
  if (selectedOptions.length > 1) {
    targetOption.loading = false;
    return;
  }
  
  // 获取到想定后，获取到该想定的批次数据
  try {
    const res = await getCopyNoBySimulation({
      simulationSig: targetOption.value
    });
    
    if (res.code === 200) {
      if (res.data.length === 0) {
        message.error('当前想定没有批次!');
        cascaderValue.value = [];
        targetOption.isLeaf = false;
        return;
      }
      
      // 循环获取到的批次数据，每一条的doeInstances为该条的children
      res.data.forEach(item => {
        let labelStatus = '';
        if (item.doeCopyStatus === "Running") {
          labelStatus = '(运行中)';
        }
        
        item.label = item.audit.startTime + labelStatus;
        item.value = item.copyFileNo;
        item.isLeaf = false;
        
        if (item.doeInstances.length === 0) {
          item.isLeaf = true;
        } else {
          // 循环doeInstances，每一条的doeInstances为该条的children
          item.doeInstances.forEach((doeItem, index) => {
            let labelStatus = '';
            if (doeItem.doeInstanceStatus === "Running") {
              labelStatus = '(运行中)';
            }
            
            doeItem.label = '运行' + (index + 1) + labelStatus;
            doeItem.value = doeItem.doeInstSignature;
            doeItem.isLeaf = true;
          });
          
          item.children = item.doeInstances;
        }
      });
      
      targetOption.children = res.data;
    } else {
      message.error(res.message);
    }
  } catch (error) {
    console.error('加载级联选择器子选项失败:', error);
    message.error('加载子选项失败，请重试');
  } finally {
    targetOption.loading = false;
  }
};

// 修改格式化内容函数，使用markdown渲染
const formatContent = (content) => {
  if (!content) return '';
  // 确保content是字符串类型
  if (typeof content !== 'string') {
    return String(content);
  }
  // 使用markdown-it渲染内容
  return md.render(content);
};

// 发送消息
const sendMessage = async () => {
  let messageCopy = '';
  
  // 检查消息是否为空或者是否正在等待回复
  if ((!inputMessage.value.trim() || isCurrentChatStreaming.value) || 
      (route.query.requestType === 'Decision' && !cascaderValue.value.length)) {
    return;
  }

  messageCopy = inputMessage.value.trim();
  
  try {
    // 设置全局和当前会话的流式状态
    isStreaming.value = true;
    
    // 保存消息内容并清空输入框
    const messageContent = messageCopy;
    setTimeout(() => {
      inputMessage.value = '';
    }, 0);
    
    // 检查是否在新会话中（没有选中会话或者会话ID为空）
    const isNewConversation = !selectedConversationId.value;
    let currentConversationId = selectedConversationId.value;
    
    // 如果是新会话，先创建会话
    if (isNewConversation) {
      try {
        message.loading({ content: '创建新会话...', key: 'createChat' });
        
        // 调用创建会话API
        const res = await saveConversation({
          botId: route.query.id || null
        });
        
        if (res.code === 200) {
          message.success({ content: '创建成功', key: 'createChat', duration: 1 });
          
          // 保存新创建的会话ID
          const newConversationId = res.data.conversationId;
          currentConversationId = newConversationId;
          // 刷新会话列表
          await getAllConversationList();
          // 自动选择新创建的会话
          if (newConversationId) {
            // 遍历找到新创建的会话
            let newConversation = null;
            
            for (const category of conversationList.value || []) {
              if (Array.isArray(category.conversations)) {
                const found = category.conversations.find(conv => conv.conversationId === newConversationId);
                if (found) {
                  newConversation = found;
                  break;
                }
              }
            }
            
            // 如果找到新会话，选择它
            if (newConversation) {
              await selectNavItem(newConversation.name, newConversation.conversationId);
            } else {
              // 如果无法通过ID找到，则尝试查找最新创建的会话
              if (conversationList.value.length > 0 && 
                  conversationList.value[0].conversations && 
                  conversationList.value[0].conversations.length > 0) {
                const latestConversation = conversationList.value[0].conversations[0];
                await selectNavItem(latestConversation.name, latestConversation.conversationId);
              }
            }
          }
        } else {
          message.error({ content: res.message || '创建失败', key: 'createChat' });
          isStreaming.value = false;
          return;
        }
      } catch (error) {
        console.error('创建新会话失败:', error);
        message.error({ content: '创建新会话出错，无法发送消息', key: 'createChat' });
        isStreaming.value = false;
        return;
      }
    }
    
    // 设置当前会话的流式响应状态
    streamingStatus.value[currentConversationId] = true;
    
    // 构建显示文本
    let displayContent = messageContent;
    
    // 处理级联选择器值
    if (cascaderValue.value && cascaderValue.value.length > 0) {
      // 查找选中的项目标签
      let simulationLabel = '';
      let copyLabel = '';
      let instanceLabel = '';
      
      // 查找想定名称
      const simulation = options.value.find(item => item.value === cascaderValue.value[0]);
      if (simulation) {
        simulationLabel = simulation.label;
        
        // 查找批次名称
        if (simulation.children) {
          const copy = simulation.children.find(item => item.value === cascaderValue.value[1]);
          if (copy) {
            copyLabel = copy.label;
            
            // 查找运行名称
            if (copy.children) {
              const instance = copy.children.find(item => item.value === cascaderValue.value[2]);
              if (instance) {
                instanceLabel = instance.label;
              }
            }
          }
        }
      }
      
      // 构建显示文本
      displayContent = `已选择：${simulationLabel || '未知想定'} / ${copyLabel || '未知批次'} / ${instanceLabel || '未知运行'}\n\n${messageContent}`;
    }
    
    // 用户消息对象
    const userMessage = {
      id: messageId.value++,
      time: new Date().getTime(),
      type: 'user',
      content: displayContent
    };
    
    // 将用户消息添加到当前选中会话的消息列表
    if (!allChats.value[currentConversationId]) {
      allChats.value[currentConversationId] = [];
    }
    allChats.value[currentConversationId].push(userMessage);
    
    // 创建AI消息占位符
    const aiMsgId = messageId.value++;
    const aiMessageIndex = allChats.value[currentConversationId].push({
      id: aiMsgId,
      time: new Date().getTime(),
      type: 'ai',
      content: '正在思考中...',
      reasoning: '',
      collapeOpen: false
    }) - 1;
    
    // 创建新的 AbortController
    currentController = new AbortController();
    const signal = currentController.signal;
    
    // 构建请求体
    const requestBody = {
      botId: route.query.id,
      content: messageContent,
      conversationId: currentConversationId
    };
    
    // 如果有级联选择器的值，添加到请求体
    if (cascaderValue.value && cascaderValue.value.length >= 3) {
      requestBody.simulationSig = cascaderValue.value[0];
      requestBody.copyNo = cascaderValue.value[1];
      requestBody.doeInstanceSig = cascaderValue.value[2];
    }
    
    // 实际API调用
    const token = sessionStorage.getItem('token');
    
    // 创建FormData对象
    const formData = new FormData();
    formData.append('botId', requestBody.botId);
    formData.append('content', requestBody.content);
    formData.append('conversationId', requestBody.conversationId);
    
    // 如果有级联选择器的值，添加到FormData
    if (requestBody.simulationSig) {
      formData.append('simulationSig', requestBody.simulationSig);
    }
    if (requestBody.copyNo) {
      formData.append('copyNo', requestBody.copyNo);
    }
    if (requestBody.doeInstanceSig) {
      formData.append('doeInstanceSig', requestBody.doeInstanceSig);
    }
    
    const response = await fetch(`${window.BaseUrl}/${requestType.value}/chat`, {
      method: 'POST',
      headers: {
        'Authorization': 'admin-Token=' + token
      },
      body: formData,
      signal
    });
    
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
        if (done) break;
        
        // 解码并累加响应文本
        const chunk = decoder.decode(value, { stream: true });
        buffer += chunk;
        
        // 按行分割数据
        const lines = buffer.split('\n');
        buffer = lines.pop() || '';
        
        // 处理每一行数据
        for (const line of lines) {
          if (line.trim()) {
            const messageData = parseSSEData(line);
            if (messageData) {
              hasReceivedContent = true;
              
              // 处理Create类型的特殊响应
              if (route.query.requestType === 'Create' && messageData.message) {
                try {
                  const assistantMessage = messageData.message;
                  if (assistantMessage && assistantMessage.role === 'assistant' && assistantMessage.content) {
                    const { content, reasoning } = parseCreateContent(assistantMessage.content);
                    
                    // 更新消息内容
                    if (allChats.value[currentConversationId] && allChats.value[currentConversationId][aiMessageIndex]) {
                      allChats.value[currentConversationId][aiMessageIndex].content = content || '处理响应失败';
                      
                      if (reasoning) {
                        allChats.value[currentConversationId][aiMessageIndex].reasoning = reasoning;
                        allChats.value[currentConversationId][aiMessageIndex].collapeOpen = true;
                      }
                    }
                    
                    if (content) {
                      isCompleted = true;
                      // 重置流式状态
                      isStreaming.value = false;
                      streamingStatus.value[currentConversationId] = false;
                    }
                  }
                } catch (error) {
                  console.error('处理Create响应失败:', error);
                  if (allChats.value[currentConversationId] && allChats.value[currentConversationId][aiMessageIndex]) {
                    allChats.value[currentConversationId][aiMessageIndex].content = '处理响应失败，格式异常';
                  }
                }
                continue;
              }
              
              // 处理Create类型的特殊响应（新格式）
              if (route.query.requestType === 'Create' && messageData.type) {
                try {
                  // 如果是step_info类型，添加到深度思考中
                  if (messageData.type === 'step_info' && messageData.content) {
                    if (allChats.value[currentConversationId] && allChats.value[currentConversationId][aiMessageIndex]) {
                      // 将内容追加到reasoning中
                      if (!allChats.value[currentConversationId][aiMessageIndex].reasoning) {
                        allChats.value[currentConversationId][aiMessageIndex].reasoning = '';
                      }
                      // 添加分段换行
                      if (allChats.value[currentConversationId][aiMessageIndex].reasoning.length > 0) {
                        allChats.value[currentConversationId][aiMessageIndex].reasoning += '\n\n---\n\n';
                      }
                      allChats.value[currentConversationId][aiMessageIndex].reasoning += messageData.content;
                      
                      // 确保折叠面板可正常工作
                      const msgObj = allChats.value[currentConversationId][aiMessageIndex];
                      msgObj.collapeOpen = false; // 先重置
                      nextTick(() => {
                        msgObj.collapeOpen = true; // 重新设置为展开
                      });
                    }
                  } 
                  // 如果是final_result类型，则作为答案显示
                  else if (messageData.type === 'final_result' && messageData.content) {
                    if (allChats.value[currentConversationId] && allChats.value[currentConversationId][aiMessageIndex]) {
                      allChats.value[currentConversationId][aiMessageIndex].content = messageData.content;
                      isCompleted = true;
                      // 重置流式状态
                      isStreaming.value = false;
                      streamingStatus.value[currentConversationId] = false;
                    }
                  }
                } catch (error) {
                  console.error('处理Create新格式响应失败:', error);
                  if (allChats.value[currentConversationId] && allChats.value[currentConversationId][aiMessageIndex]) {
                    allChats.value[currentConversationId][aiMessageIndex].content = '处理响应失败，格式异常';
                  }
                }
                continue;
              }
              
              // 处理Decision类型的特殊响应
              if (route.query.requestType === 'Decision' && messageData.message && messageData.llm_response) {
                try {
                  if (allChats.value[currentConversationId] && allChats.value[currentConversationId][aiMessageIndex]) {
                    allChats.value[currentConversationId][aiMessageIndex].content = md.render(messageData.llm_response);
                  }
                } catch (error) {
                  console.error('渲染Decision响应失败:', error);
                  if (allChats.value[currentConversationId] && allChats.value[currentConversationId][aiMessageIndex]) {
                    allChats.value[currentConversationId][aiMessageIndex].content = messageData.llm_response || '处理响应失败';
                  }
                }
                // 重置流式状态
                isCompleted = true;
                isStreaming.value = false;
                streamingStatus.value[currentConversationId] = false;
                continue;
              }
              
              if (messageData.type === 'answer') {
                // 累加内容
                accumulatedContent += messageData.content;
                
                // 解析内容
                const { content, reasoning } = parseContent(accumulatedContent);
                
                // 更新消息
                if (allChats.value[currentConversationId] && allChats.value[currentConversationId][aiMessageIndex]) {
                  allChats.value[currentConversationId][aiMessageIndex].content = content || '正在生成回复...';
                  // 处理思维链
                  if (messageData.reasoning_content) {
                    allChats.value[currentConversationId][aiMessageIndex].reasoning += messageData.reasoning_content;
                  } else if (reasoning) {
                    allChats.value[currentConversationId][aiMessageIndex].reasoning = reasoning;
                  }
                  allChats.value[currentConversationId][aiMessageIndex].collapeOpen = true;
                }
              } else if (messageData.type === 'verbose') {
                if (messageData.content) {
                  try {
                    const verboseContent = JSON.parse(messageData.content);
                    if (verboseContent.msg_type === 'generate_answer_finish') {
                      isCompleted = true;
                      // 重置流式状态
                      isStreaming.value = false;
                      streamingStatus.value[currentConversationId] = false;
                    }
                  } catch (e) {
                    console.debug('解析verbose内容失败:', e);
                  }
                }
              } else if (messageData.type === 'follow_up') {
                if (messageData.content && allChats.value[currentConversationId]) {
                  allChats.value[currentConversationId].push({
                    id: messageId.value++,
                    time: new Date().getTime(),
                    type: 'system',
                    content: '推荐问题：' + messageData.content
                  });
                }
              }
            }
          }
        }
      }
      
      // 如果完成了请求但没有内容，添加提示信息
      if (!hasReceivedContent && allChats.value[currentConversationId] && allChats.value[currentConversationId][aiMessageIndex]) {
        allChats.value[currentConversationId][aiMessageIndex].content = '抱歉，未能获取到回答。请稍后再试。';
      } else if (allChats.value[currentConversationId] && allChats.value[currentConversationId][aiMessageIndex]) {
        // 确保最终消息不显示"正在生成回复..."
        const finalMsg = allChats.value[currentConversationId][aiMessageIndex];
        if (finalMsg.content === '正在生成回复...') {
          finalMsg.content = accumulatedContent.trim() || '抱歉，未能获取到完整回答。请稍后再试。';
        }
      }
      
      // 使用更可靠的方法自动展开折叠面板
      if (allChats.value[currentConversationId] && allChats.value[currentConversationId][aiMessageIndex] && 
          allChats.value[currentConversationId][aiMessageIndex].reasoning) {
        allChats.value[currentConversationId][aiMessageIndex].collapeOpen = true;
        // 添加一个多次尝试的机制
        const tryExpandCollapsePanel = (attempts = 0) => {
          if (attempts > 5) return; // 最多尝试5次
          
          console.log(`尝试展开折叠面板(第${attempts+1}次)`);
          
          // 尝试通过ID查找
          const collapseCheckbox = document.getElementById(`collapse-${aiMsgId}`);
          if (collapseCheckbox) {
            collapseCheckbox.checked = true;
            console.log('通过ID展开折叠面板成功');
          } else {
            // 如果ID不存在，尝试查找所有折叠面板并展开最后一个
            const allCheckboxes = document.querySelectorAll('.collapse-checkbox');
            if (allCheckboxes.length > 0) {
              const lastCheckbox = allCheckboxes[allCheckboxes.length - 1];
              lastCheckbox.checked = true;
              console.log('通过类选择器展开最后一个折叠面板成功');
            } else {
              console.log('找不到任何折叠面板元素，将在500ms后重试');
              // 如果没找到，延迟后再次尝试
              setTimeout(() => tryExpandCollapsePanel(attempts + 1), 500);
            }
          }
        };
        
        // 初始延迟后开始尝试
        setTimeout(() => tryExpandCollapsePanel(), 500);
      }
      
      // 刷新会话列表，并更新当前会话的显示名称
      await getAllConversationList();
      
      // 更新当前选中会话的显示名称
      if (currentConversationId) {
        // 遍历找到当前会话并更新selectedNavItem
        for (const category of conversationList.value || []) {
          if (Array.isArray(category.conversations)) {
            const currentConversation = category.conversations.find(conv => conv.conversationId === currentConversationId);
            if (currentConversation) {
              selectedNavItem.value = currentConversation.name;
              break;
            }
          }
        }
      }
      
    } catch (error) {
      if (error.name === 'AbortError') {
        if (allChats.value[currentConversationId] && allChats.value[currentConversationId][aiMessageIndex]) {
          allChats.value[currentConversationId][aiMessageIndex].content = '对话已被终止。如需继续，请重新发送问题。';
        }
      } else {
        console.error('读取流数据错误:', error);
        // 确保不会显示"正在生成回复..."
        if (allChats.value[currentConversationId] && allChats.value[currentConversationId][aiMessageIndex]) {
          const currentContent = allChats.value[currentConversationId][aiMessageIndex].content;
          if (currentContent === '正在生成回复...' || currentContent === '正在思考中...') {
            allChats.value[currentConversationId][aiMessageIndex].content = '连接中断，请刷新页面后重试。';
            allChats.value[currentConversationId][aiMessageIndex].collapeOpen = true;
          }
        }
      }
      throw error;
    } finally {
      reader.releaseLock();
      // 确保流式状态被重置
      isStreaming.value = false;
      streamingStatus.value[currentConversationId] = false;
    }
    
  } catch (error) {
    if (error.name !== 'AbortError') {
      console.error('发送消息失败:', error);
      
      // 找到最后一个AI消息，如果是空内容则更新
      if (allChats.value[currentConversationId]) {
        const aiMessages = allChats.value[currentConversationId].filter(m => m.type === 'ai');
        if (aiMessages.length > 0) {
          const lastAiMessage = aiMessages[aiMessages.length - 1];
          if (!lastAiMessage.content || lastAiMessage.content === '正在思考中...') {
            lastAiMessage.content = '请求失败，可能是网络问题或服务器繁忙。请稍后再试。';
          }
        }
        
        // 添加系统消息
        allChats.value[currentConversationId].push({
          id: messageId.value++,
          time: new Date().getTime(),
          type: 'system',
          content: '发送消息失败，请稍后重试。'
        });
      }
    }
  } finally {
    isStreaming.value = false;
    // 清除当前会话的流式响应状态
    streamingStatus.value[currentConversationId] = false;
    currentController = null;
  }
};

// 添加终止对话的方法
const stopStreaming = () => {
  if (currentController) {
    // 终止当前请求
    currentController.abort();
    
    // 设置状态为非请求中
    isStreaming.value = false;
    // 清除当前会话的流式响应状态
    streamingStatus.value[selectedConversationId.value] = false;
    currentController = null;
    
    // 显示已终止的消息
    message.info('已终止对话');
    
    // 找到最后一个AI消息并更新其内容
    const aiMessages = allChats.value[selectedConversationId.value].filter(m => m.type === 'ai');
    if (aiMessages.length > 0) {
      const lastAiMessage = aiMessages[aiMessages.length - 1];
      if (lastAiMessage.content === '正在思考中...' || lastAiMessage.content === '正在生成回复...' ) {
        lastAiMessage.content = '对话已被终止。如需继续，请重新发送问题。';
        lastAiMessage.collapeOpen = true;
      }
    }
  }
};

// 添加内容解析函数
const parseContent = (content) => {
  if (!content) return { content: '', reasoning: '' };
  
  // 过滤掉末尾的"(Token usage:xxxx)"
  content = content.replace(/\(Token usage:\d+\)$/g, '').trim();
  
  // 对于Decision类型的消息，直接返回内容，不需要解析
  if (route.query.requestType === 'Decision') {
    try {
      // 尝试解析JSON格式
      const jsonData = JSON.parse(content);
      return {
        content: jsonData.llm_response || content,
        reasoning: ''
      };
    } catch {
      // 如果解析失败，返回原始内容
      return {
        content: content,
        reasoning: ''
      };
    }
  }
  
  // 去除分隔线
  content = content.replace(/[-#]{3,}/g, '');
  
  // 检测是否包含"深度思考"
  const hasThinking = /深度思考[：:]?\s*\n/.test(content);
  
  // 分割点是"回答内容"的位置
  const parts = content.split(/回答内容[：:]?\s*\n/);
  
  if (parts.length > 1) {
    // 如果存在"回答内容"分隔符
    const beforeAnswer = parts[0];
    const afterAnswer = parts[1];
    
    // 如果有深度思考部分
    if (hasThinking) {
      // 提取深度思考部分 - 找到"深度思考"后面的所有内容
      const reasoningContent = beforeAnswer.replace(/^.*?深度思考[：:]?\s*\n/s, '');
      
      return {
        reasoning: reasoningContent.trim(),
        content: afterAnswer.trim()
      };
    } else {
      return {
        reasoning: '',
        content: afterAnswer.trim()
      };
    }
  } else {
    // 如果没有"回答内容"分隔符
    
    // 如果有深度思考部分
    if (hasThinking) {
      // 提取深度思考和剩余内容
      const thinkingParts = content.split(/深度思考[：:]?\s*\n/);
      if (thinkingParts.length > 1) {
        return {
          reasoning: thinkingParts[1].trim(),
          content: ''
        };
      }
    }
    
    // 如果没有特殊标记，整个内容作为 content
    return {
      reasoning: '',
      content: content.trim()
    };
  }
};

// 添加SSE数据解析函数
const parseSSEData = (data) => {
  if (!data) return null;
  // 移除"data:"前缀
  if (data.startsWith('data:')) {
    data = data.slice(5);
  }
  try {
    return JSON.parse(data);
  } catch (e) {
    console.debug('无法解析的数据片段:', e);
    return null;
  }
};

// 添加Create类型的内容解析函数
const parseCreateContent = (content) => {
  if (!content) return { content: '', reasoning: '' };
  
  // 检测是否包含"深度思考"
  const hasThinking = content.includes('# 深度思考');
  
  if (hasThinking) {
    // 使用"# 深度思考"分割内容
    const parts = content.split('# 深度思考');
    
    if (parts.length > 1) {
      return {
        content: parts[0].trim(),
        reasoning: parts[1].trim()
      };
    }
  }
  
  // 如果没有深度思考部分或分割失败，返回整个内容
  return {
    content: content.trim(),
    reasoning: ''
  };
};

// 添加开始新对话的方法
const startNewChat = async () => {
  // 检查当前是否已在空会话中
  if (selectedNavItem.value === '' && (!currentChatMessages.value || currentChatMessages.value.length === 0)) {
    message.info('您已经在新对话中');
    // 聚焦到输入框
    nextTick(() => {
      document.querySelector('textarea')?.focus();
    });
    return;
  }
  
  try {
    // 显示加载状态
    message.loading({ content: '创建新会话...', key: 'createChat' });
    
    // 创建新会话标题
    const newChatTitle = ``;
    
    // 调用创建会话API
    const res = await saveConversation({
      name: newChatTitle ,
      botId: route.query.id || null
    });
    
    if (res.code === 200) {
      message.success({ content: '创建成功', key: 'createChat', duration: 1 });
      
      // 保存新创建的会话ID
      const newConversationId = res.data;
      
      // 刷新会话列表
      await getAllConversationList();
      
      // 自动选择新创建的会话
      if (newConversationId) {
        // 遍历找到新创建的会话
        let newConversation = null;
        
        for (const category of conversationList.value || []) {
          if (Array.isArray(category.conversations)) {
            const found = category.conversations.find(conv => conv.conversationId === newConversationId);
            if (found) {
              newConversation = found;
              break;
            }
          }
        }
        
        // 如果找到新会话，选择它
        if (newConversation) {
          await selectNavItem(newConversation.name, newConversation.conversationId);
        } else {
          // 如果无法通过ID找到，则尝试查找最新创建的会话
          // 通常新创建的会话会在第一个分类的最前面
          if (conversationList.value.length > 0 && 
              conversationList.value[0].conversations && 
              conversationList.value[0].conversations.length > 0) {
            const latestConversation = conversationList.value[0].conversations[0];
            await selectNavItem(latestConversation.name, latestConversation.conversationId);
          }
        }
      }
    } else {
      message.error({ content: res.message || '创建失败', key: 'createChat' });
      
      // 清空当前选择
      selectedNavItem.value = '';
      selectedConversationId.value = '';
      allChats.value[''] = [];
    }
  } catch (error) {
    console.error('创建新会话失败:', error);
    message.error({ content: '创建新会话出错', key: 'createChat' });
    
    // 如果API调用失败，仍然清空当前对话
    selectedNavItem.value = '';
    selectedConversationId.value = '';
    allChats.value[''] = [];
  } finally {
    // 清空输入框
    inputMessage.value = '';
    
    // 清空级联选择器
    cascaderValue.value = [];
    showCascader.value = false;
    
    // 关闭可能打开的菜单
    showMenuFor.value = '';
    
    // 聚焦到输入框
    nextTick(() => {
      document.querySelector('textarea')?.focus();
    });
  }
};

// 计算会话列表是否为空的计算属性
const isConversationListEmpty = computed(() => {
  if (!conversationList.value) return true;
  
  // 检查是否有会话分类
  if (!Array.isArray(conversationList.value) || conversationList.value.length === 0) return true;
  
  // 检查所有分类中是否有会话
  return !conversationList.value.some(item => 
    item.conversations && Array.isArray(item.conversations) && item.conversations.length > 0
  );
});

// 修改函数名称避免linter警告
const _toggleCascader = () => {
  showCascader.value = !showCascader.value;
  if (showCascader.value && options.value.length === 0) {
    getSysData();
  }
};

// 恢复_toggleCascader函数以避免linter警告
const _toggleCascader2 = () => {
  showCascader.value = !showCascader.value;
  if (showCascader.value && options.value.length === 0) {
    getSysData();
  }
};

// 滚动相关
const messageContainer = ref(null);
const showScrollButton = ref(false);

// 处理滚动事件，检测是否显示"滚动到底部"按钮
const handleScroll = () => {
  if (!messageContainer.value) return;
  
  const container = messageContainer.value;
  // 如果滚动条距离底部超过100px，显示滚动按钮
  const isNearBottom = container.scrollHeight - container.scrollTop - container.clientHeight < 100;
  showScrollButton.value = !isNearBottom && container.scrollHeight > container.clientHeight;
};

// 滚动到底部
const scrollToBottom = () => {
  if (!messageContainer.value) return;
  
  messageContainer.value.scrollTo({
    top: messageContainer.value.scrollHeight,
    behavior: 'smooth'
  });
};

// 监听消息变化，自动滚动到底部
watch(() => currentChatMessages.value.length, () => {
  nextTick(() => {
    scrollToBottom();
  });
});

// 在发送消息和收到响应时自动滚动到底部
watch(() => allChats.value[selectedConversationId.value], () => {
  nextTick(() => {
    scrollToBottom();
    // 短暂延迟后再次检查，确保内容完全加载后滚动到底部
    setTimeout(() => {
      scrollToBottom();
    }, 100);
  });
}, { deep: true });

// 添加切换折叠面板方法
const toggleCollapse = (msg) => {
  // 阻止默认的自动滚动行为
  msg.collapeOpen = !msg.collapeOpen;
  
  // 可选：保存当前的滚动位置
  const currentScrollTop = messageContainer.value ? messageContainer.value.scrollTop : 0;
  
  // 在下一帧恢复滚动位置
  nextTick(() => {
    if (messageContainer.value) {
      messageContainer.value.scrollTop = currentScrollTop;
    }
    
    // 尝试触发折叠面板的切换
    const collapseId = `collapse-${msg.id}`;
    const collapseCheckbox = document.getElementById(collapseId);
    if (collapseCheckbox) {
      collapseCheckbox.checked = msg.collapeOpen;
    }
  });
};
</script>

<style scoped lang="scss">
/* 基础样式 */
::-webkit-scrollbar {
  width: 4px;
  height: 4px;
}

::-webkit-scrollbar-track {
  background: transparent;
}

::-webkit-scrollbar-thumb {
  background-color: rgba(0, 0, 0, 0.2);
  border-radius: 4px;
}

::-webkit-scrollbar-thumb:hover {
  background-color: rgba(0, 0, 0, 0.3);
}

/* 确保底部输入框宽度一致 */
.max-w-3xl.mx-auto {
  width: 100%;
  max-width: 768px;
  margin-left: auto;
  margin-right: auto;
}

/* 消息区域宽度 */
.max-w-4xl {
  max-width: 896px;
}

.py-2.px-2.text-sm.hover\:bg-gray-100.cursor-pointer.rounded-lg.group {
  min-height: 32px; /* 固定最小高度 */
  position: relative;
  display: flex;
  align-items: center;
}

.menu-trigger-container {
  position: relative;
  right: 0px;
  opacity: 0;
  color: #fff;
  // transition: opacity 0.2s;
}

.group:hover .menu-trigger-container {
  opacity: 1;
}

.menu-container {
  position: relative;
  right: 0px;
}

.menu-trigger {
  color: #fff;
  background: transparent;
  border: none;
  cursor: pointer;
  border-radius: 4px;
}

.menu-trigger:hover {
  background-color: rgba(0, 0, 0, 0.05);
}

.popup-menu {
  position: absolute;
  right: -20px;
  top: 20px;
  background: white;
  border-radius: 6px;
  box-shadow: 0 2px 8px rgba(0, 0, 0, 0.15);
  width: 100px;
  z-index: 10;
  overflow: hidden;
}

.menu-item {
  display: flex;
  align-items: center;
  padding: 8px 12px;
  font-size: 0.875rem;
  color: #374151;
  cursor: pointer;
}

.menu-item:hover {
  background-color: #f3f4f6;
}

/* 滚动到底部按钮样式 */
.scroll-to-bottom-btn {
  position: fixed;
  bottom: 120px;
  right: 30px;
  width: 40px;
  height: 40px;
  border-radius: 50%;
  background-color: #4B5563;
  color: white;
  display: flex;
  align-items: center;
  justify-content: center;
  cursor: pointer;
  box-shadow: 0 2px 10px rgba(0, 0, 0, 0.2);
  transition: all 0.2s ease;
  z-index: 10;
}

.scroll-to-bottom-btn:hover {
  background-color: #374151;
  transform: scale(1.05);
}

.scroll-to-bottom-btn i {
  font-size: 16px;
}

.loading-icon {
  display: inline-flex;
  align-items: center;
  margin-left: 4px;
  color: #6b7280;
  font-size: 1rem;
}

</style>