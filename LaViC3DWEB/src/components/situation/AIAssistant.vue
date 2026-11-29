<template>
  <div>
    <!-- AI助手按钮 - 当面板关闭时显示 -->
    <button class="daisy-btn daisy-btn-circle ai-button daisy-btn-primary" v-if="!showPanel" @click="togglePanel" :style="buttonStyle">
      <i class="fa-solid fa-robot"></i>
    </button>

    <!-- AI助手抽屉容器 -->
    <div class="ai-drawer" :class="{ 'ai-drawer-open': showPanel }">
      <div class="ai-drawer-content">
        <div class="w-full h-full bg-base-100 shadow-lg">
          <div class="p-0 flex flex-col h-full">
            <div class="panel-header bg-base-200 px-4 py-3">
              <div class="panel-title font-bold text-lg flex items-center gap-2">
                <i class="fa-solid fa-robot"></i>
                {{ props.currentMode === 'edit' ? '想定规划助手' : 'AI决策助手' }}
              </div>
              <button class="daisy-btn daisy-btn-ghost daisy-btn-sm daisy-btn-circle" @click="togglePanel">
                <i class="fa-solid fa-xmark"></i>
              </button>
            </div>
            
            <div class="chat-container flex-1 overflow-hidden flex flex-col">
              <div class="message-list flex-1 overflow-y-auto p-4" ref="messageList">
                <div 
                  v-for="(message, index) in messages" 
                  :key="message.msgId || index" 
                  class="message mb-4"
                  :class="{ 'assistant': message.sender === 'assistant', 'user': message.sender === 'user' }"
                >
                  <div class="flex gap-3" :class="{'flex-row-reverse': message.sender === 'user'}">
                    <div class="message-avatar w-8 h-8 rounded-full flex items-center justify-center">
                      <i v-if="message.sender === 'assistant'" class="fa-solid fa-robot"></i>
                      <i v-else class="fa-solid fa-user"></i>
                    </div>
                    <div class="message-content flex-1">
                      <!-- <div class="message-sender text-xs text-gray-500 mb-1">{{ message.sender === 'assistant' ? '智能助手' : '用户' }}</div> -->
                      <!-- 深度思考部分 -->
                      <div v-if="message.sender === 'assistant' && message.reasoning" class="mb-2">
                        <div class="daisy-collapse bg-base-100 border border-base-300 rounded-lg">
                          <input type="checkbox" class="peer collapse-checkbox" /> 
                          <div class="daisy-collapse-title bg-gray-100 font-medium">
                            深度思考
                          </div>
                          <div class="daisy-collapse-content"> 
                            <div class="pt-2 text-sm text-gray-500 whitespace-pre-wrap">
                              {{ message.reasoning }}
                            </div>
                          </div>
                        </div>
                      </div>
                      <div class="message-text p-3 rounded-lg whitespace-pre-line break-words">
                        <div v-html="formatMessageText(message.text)"></div>
                        <div v-if="message.isThinking" class="flex items-center gap-2 mt-1 text-xs text-gray-400">
                          <span class="loading loading-spinner loading-xs"></span>
                          正在思考中...
                        </div>
                      </div>
                      <div class="message-time text-xs text-gray-500 text-right mt-1">{{ message.time }}</div>
                    </div>
                  </div>
                </div>
              </div>
              
              <div class="input-container p-4 border-t border-gray-200 relative">
                <div class="daisy-form-control">
                  <div class="daisy-join w-full daisy-join-vertical">
                    <MentionInput
                      v-model="userInput"
                      :mention-config="aiAssistantMentionConfig"
                      :parent-context-props="{ currentScenarioId: props.currentScenarioId }"
                      placeholder="请输入您的问题，可使用 @ 提及实例"
                      @mention-selected="handleMentionCompletion"
                      @keydown="handleInputKeyDown"
                    />
                  </div>
                  <button 
                    v-if="!isStreaming"
                    class="daisy-btn daisy-btn-primary w-full mt-2" 
                    @click="sendMessage" 
                    :disabled="isSending || !userInput.trim()"
                  >
                    {{ isSending ? '发送中...' : '发送' }}
                  </button>
                  <button
                    v-else
                    class="daisy-btn daisy-btn-error w-full mt-2"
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
</template>

<script setup>
import { ref, onMounted, nextTick, watch, defineProps, defineEmits, computed } from 'vue';
import MentionInput from '../Common/MentionInput.vue';
import { getConversationBySimulation, getMsgByConversationId } from '../../utils/cesium';
import { useRoute } from 'vue-router';
import { message } from 'ant-design-vue';
import MarkdownIt from 'markdown-it';
import deepCopy from '/public/js/deepCopy.js';//深拷贝

const props = defineProps({
  currentMode: { type: String, default: 'edit' }, // 当前模式：编辑或运行
  bottomPanelHeight: { type: Number, default: 250 }, // 底部面板高度
  bottomPanelCollapsed: { type: Boolean, default: false }, // 底部面板是否折叠
  currentScenarioId: { type: String, default: null }, // 当前想定ID
});

const route = useRoute();
const emit = defineEmits(['panelChange']);

const showPanel = ref(false); // 控制面板显示状态
const userInput = ref(''); // 用户输入内容
const messageList = ref(null); // 消息列表DOM引用
const currentConversationId = ref(''); // 当前会话ID
let messages = ref([
  {
    sender: 'assistant',
    text: '您好！我是您的智能助手，有什么需要帮助的吗？',
    time: formatTime(new Date())
  }
]);
const isSending = ref(false); // 发送状态标记
const isStreaming = ref(false); // 发送状态标记
let currentController = null; // 用于终止请求

// AI助手提及输入配置
const aiAssistantMentionConfig = ref({
  trigger: '@', // 触发字符
  itemSeparator: ':', // 分隔符
  allowedTypes: [
    {
      name: '实例',
      showItemPicker: true, // 允许选择具体实例
      // 如果传入了想定ID，直接跳过类型选择，进入实例选择
      directItemPicker: true, // 开启直接选择实例功能
      loadItems: async (query, contextProps) => {
        // 这里需要实现加载实例的逻辑
        console.log('Loading instances for scenario:', contextProps.currentScenarioId);
        if (contextProps.currentScenarioId) {
          // 从后端获取该想定下的实例列表
          return [
            { id: 'demo1', name: '实例1' },
            { id: 'demo2', name: '实例2' },
            // 实际应用中应该从API获取数据
          ];
        }
        return [];
      }
    }
  ],
});

// 初始化 markdown-it
const md = new MarkdownIt({
  html: true,
  linkify: true,
  breaks: true
});

onMounted(() => {
  // 根据当前模式初始化面板显示状态
  if (props.currentMode === 'edit') {
    showPanel.value = true;
    emit('panelChange', true);
  } else {
    showPanel.value = false;
    emit('panelChange', false);
  }
  
  // 获取会话记录
  getConversation();
  
  // 滚动到底部并触发重新布局
  nextTick(() => {
    scrollToBottom();
    window.dispatchEvent(new Event('resize'));
  });
  
  // 设置CSS变量以控制底部面板高度
  if (!document.documentElement.style.getPropertyValue('--bottom-panel-height')) {
    document.documentElement.style.setProperty('--bottom-panel-height', `${props.bottomPanelHeight}px`);
  }
});

watch(() => props.currentMode, (newMode) => {
  if (newMode === 'run') {
    showPanel.value = false;
    // 获取会话记录
    getConversation();
    emit('panelChange', false);
  }else{
    showPanel.value = true;
    getConversation();
    emit('panelChange', true);
  }
});

watch(() => props.bottomPanelCollapsed, () => {
  nextTick(() => window.dispatchEvent(new Event('resize')));
});

watch(() => props.bottomPanelHeight, (newHeight) => {
  document.documentElement.style.setProperty('--bottom-panel-height', `${newHeight}px`);
  nextTick(() => window.dispatchEvent(new Event('resize')));
}, { immediate: true });

// 格式化时间为小时:分钟格式
function formatTime (date) {
  const hours = String(date.getHours()).padStart(2, '0');
  const minutes = String(date.getMinutes()).padStart(2, '0');
  return `${hours}:${minutes}`;
}

// 获取对话记录
const getConversation = async () => {
  messages.value = [];
  let botId
  if(props.currentMode === 'edit') {
    botId = window.AI_BOT_ID_1
  } else {
    botId = window.AI_BOT_ID_2
  }
  const res = await getConversationBySimulation({ 
    simulationId: route.query.simulationSig,
    botId: botId
  });
  if(res.code === 200) {
    // 保存会话ID
    currentConversationId.value = res.data.conversationId;
    const msgRes = await getMsgByConversationId({
      conversationId: res.data.conversationId
    });
    if(msgRes.code === 200) {
      messages.value = msgRes.data.map(item => ({
        sender: item.role,
        text: item.content,
        time: item.createOn,
        reasoning: item.think,
        msgId: item.msgId
      }));
    }
  }
}

// 切换面板显示状态
const togglePanel = () => {
  showPanel.value = !showPanel.value;
  emit('panelChange', showPanel.value);
  
  // 如果打开面板，滚动到消息底部
  if (showPanel.value) nextTick(scrollToBottom);
  
  // 触发窗口重新布局
  nextTick(() => window.dispatchEvent(new Event('resize')));
};

// 将消息滚动到底部
const scrollToBottom = () => {
  if (messageList.value) {
    messageList.value.scrollTop = messageList.value.scrollHeight;
  }
};

// 处理提及完成事件
const handleMentionCompletion = (mentionDetails) => {
  console.log('Mention completed in AIAssistant:', mentionDetails);
  // 在实际应用中，可以根据提及的实例执行特定操作
};

// 发送用户消息并生成AI回复
const sendMessage = async () => {
  // 输入验证
  if (!userInput.value.trim() || isSending.value) return;
  
  // 设置发送状态
  isSending.value = true;
  isStreaming.value = true;
  const userMessageText = userInput.value;
  
  // 添加用户消息到消息列表
  messages.value.push({
    sender: 'user',
    text: userMessageText,
    time: formatTime(new Date())
  });

  // 立即添加AI思考中的消息（后续会直接更新这条消息内容）
  const aiMessage = {
    sender: 'assistant',
    text: '正在思考中...',
    reasoning: '',
    isThinking: true,
    time: formatTime(new Date())
  };
  messages.value.push(aiMessage);
  
  // 清空输入框并滚动到底部
  userInput.value = '';
  nextTick(scrollToBottom);

  try {
    // 创建新的 AbortController
    currentController = new AbortController();
    const signal = currentController.signal;
    let requestContent = deepCopy(userMessageText);
    requestContent = `本想定(simulation_id=${ route.query.simulationSig })\n` + requestContent
    // 构建请求体
    const requestBody = {
      botId: props.currentMode === 'edit' ? window.AI_BOT_ID_1 : window.AI_BOT_ID_2,
      content: requestContent,
      conversationId: currentConversationId.value
    };

    // 获取token
    const token = sessionStorage.getItem('token');

    // 创建FormData对象
    const formData = new FormData();
    formData.append('botId', requestBody.botId);
    formData.append('content', requestBody.content);
    formData.append('conversationId', requestBody.conversationId);

    // 发送请求
    const response = await fetch(`${window.BaseUrl}/lavic-core/chat`, {
      method: 'POST',
      headers: {
        'Authorization': 'admin-Token=' + token,
      },
      body: formData,
      signal
    });

    if (!response.ok) {
      throw new Error(`HTTP error! status: ${response.status}`);
    }

    // 处理流式响应，直接更新aiMessage内容
    const reader = response.body.getReader();
    const decoder = new TextDecoder();
    let buffer = '';
    let accumulatedContent = '';
    let hasReceivedContent = false;
    let isCompleted = false;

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

              // 处理编辑模式下的特殊响应
              if (props.currentMode === 'edit') {
                try {
                  // 如果是step_info类型，添加到深度思考中
                  if (messageData.type === 'step_info' && messageData.content) {
                    if (!aiMessage.reasoning) {
                      aiMessage.reasoning = '';
                    }
                    // 添加分段换行
                    if (aiMessage.reasoning.length > 0) {
                      aiMessage.reasoning += '\n\n---\n\n';
                    }
                    aiMessage.reasoning += messageData.content;
                  } 
                  // 如果是final_result类型，则作为答案显示
                  else if (messageData.type === 'final_result' && messageData.content) {
                    aiMessage.text = messageData.content;
                    isCompleted = true;
                  }
                } catch (error) {
                  console.error('处理编辑模式响应失败:', error);
                  aiMessage.text = '处理响应失败，格式异常';
                  isCompleted = true;
                }
                await nextTick();
                scrollToBottom();
                continue;
              }

              // 处理运行模式下的响应（Decision类型）
              if (props.currentMode === 'run' && messageData.message && messageData.llm_response) {
                try {
                  aiMessage.text = md.render(messageData.llm_response);
                } catch (error) {
                  console.error('渲染Decision响应失败:', error);
                  aiMessage.text = messageData.llm_response || '处理响应失败';
                }
                isCompleted = true;
                await nextTick();
                scrollToBottom();
                continue;
              }

              // 处理普通响应
              if (messageData.type === 'answer') {
                // 累加内容
                accumulatedContent += messageData.content;
                
                // 解析内容
                const { content, reasoning } = parseContent(accumulatedContent);
                
                // 更新消息
                aiMessage.text = content || '正在生成回复...';
                if (messageData.reasoning_content) {
                  aiMessage.reasoning += messageData.reasoning_content;
                } else if (reasoning) {
                  aiMessage.reasoning = reasoning;
                }
                await nextTick();
                scrollToBottom();
              } else if (messageData.type === 'verbose') {
                if (messageData.content) {
                  try {
                    const verboseContent = JSON.parse(messageData.content);
                    if (verboseContent.msg_type === 'generate_answer_finish') {
                      isCompleted = true;
                    }
                  } catch (e) {
                    console.debug('解析verbose内容失败:', e);
                  }
                }
              }
            }
          }
        }
      }

      // 如果完成了请求但没有内容，添加提示信息
      if (!hasReceivedContent) {
        aiMessage.text = '抱歉，未能获取到回答。请稍后再试。';
      } else {
        // 确保最终消息不显示"正在生成回复..."
        if (aiMessage.text === '正在生成回复...' || aiMessage.text === '正在思考中...') {
          aiMessage.text = accumulatedContent.trim() || '抱歉，未能获取到完整回答。请稍后再试。';
        }
      }
      // 响应结束，移除isThinking标记
      aiMessage.isThinking = false;
      await nextTick();
      scrollToBottom();

    } catch (error) {
      if (error.name === 'AbortError') {
        aiMessage.text = '对话已被终止。如需继续，请重新发送问题。';
      } else {
        console.error('读取流数据错误:', error);
        if (aiMessage.text === '正在生成回复...' || aiMessage.text === '正在思考中...') {
          aiMessage.text = '连接中断，请刷新页面后重试。';
        }
      }
      aiMessage.isThinking = false;
      await nextTick();
      scrollToBottom();
      throw error;
    } finally {
      reader.releaseLock();
    }

  } catch (error) {
    if (error.name !== 'AbortError') {
      console.error('发送消息失败:', error);
      messages.value.push({
        sender: 'assistant',
        text: '请求失败，可能是网络问题或服务器繁忙。请稍后再试。',
        time: formatTime(new Date())
      });
    }
  } finally {
    // 重置发送状态并滚动到底部
    isSending.value = false;
    isStreaming.value = false;
    currentController = null;
    nextTick(scrollToBottom);
  }
};

// 添加终止对话的方法
const stopStreaming = () => {
  if (currentController) {
    // 终止当前请求
    currentController.abort();
    
    // 设置状态为非请求中
    isStreaming.value = false;
    currentController = null;
    
    // 显示已终止的消息
    message.info('已终止对话');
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

// 添加内容解析函数
const parseContent = (content) => {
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

// 计算AI助手按钮的样式，根据底部面板的状态调整位置
const buttonStyle = computed(() => {
  // 当底部面板折叠时，按钮固定在右下角
  if (props.bottomPanelCollapsed) {
    return { bottom: '20px', right: '20px', position: 'fixed', zIndex: 1001 };
  }
  // 当底部面板展开时，按钮位于面板上方
  return { bottom: `calc(${props.bottomPanelHeight}px + 10px)`, right: '20px', position: 'fixed', zIndex: 1001 };
});

// 格式化消息文本，高亮显示提及的实例或想定
const formatMessageText = (text) => {
  if (typeof text !== 'string') return '';
  
  // 匹配 "@实例" 后跟空格或结束，或 "@想定:名称" 格式
  const mentionRegex = /(@实例(?=\s|$)|@想定:[^s@]+)/g; 
  
  // 将匹配到的文本替换为带高亮样式的HTML
  return text.replace(mentionRegex, '<strong class="text-primary">$1</strong>');
};

// 处理输入框按键事件
const handleInputKeyDown = (event) => {
  // 如果正在发送消息，不处理按键
  if (isSending.value) return;
  
  // 如果按下 Enter 键且没有按下 Shift 键
  if (event.key === 'Enter' && !event.shiftKey) {
    event.preventDefault(); // 阻止默认的换行行为
    // 如果输入框有内容，发送消息
    if (userInput.value.trim()) {
      sendMessage();
    }
  }
  // Shift + Enter 保持默认的换行行为
};

</script>

<style scoped>
.ai-button {
  width: 50px;
  height: 50px;
  display: flex;
  align-items: center;
  justify-content: center;
  cursor: pointer;
  z-index: 1000;
  transition: bottom 0.3s;
}

.ai-drawer {
  position: fixed;
  top: 0;
  right: -400px; 
  width: 400px;
  height: 100vh;
  background-color: var(--base-100, white);
  box-shadow: -2px 0 10px rgba(0, 0, 0, 0.1);
  transition: right 0.3s ease;
  z-index: 1002; 
}

.ai-drawer-open {
  right: 0; 
}

.ai-drawer-content {
  width: 100%;
  height: 100%;
  overflow: hidden;
  display: flex;
  flex-direction: column;
}

.panel-header {
  display: flex;
  justify-content: space-between;
  align-items: center;
}

.message.assistant .message-avatar {
  background-color: rgba(24, 144, 255, 0.1);
  color: var(--primary-color);
}

.message.user .message-avatar {
  background-color: rgba(82, 196, 26, 0.1);
  color: #52c41a;
}

.message.assistant .message-text {
  background-color: rgba(24, 144, 255, 0.1);
}

.message.user .message-text {
  background-color: rgba(82, 196, 26, 0.1);
}

.message.user .message-content {
  align-items: flex-end;
}

[data-theme="gaea_dark"] .ai-drawer {
  background-color: #1a1d1e;
  box-shadow: -2px 0 10px rgba(0, 0, 0, 0.3);
}

[data-theme="gaea_dark"] .message.assistant .message-text {
  background-color: rgba(24, 144, 255, 0.2);
}

[data-theme="gaea_dark"] .message.user .message-text {
  background-color: rgba(82, 196, 26, 0.2);
}

/* mention-dropdown styles are now handled by MentionInput.vue */

</style> 