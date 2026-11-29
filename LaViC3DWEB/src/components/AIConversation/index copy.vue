<template>
  <div class="ai-conversation-wrapper">
    <div class="ai-conversation">
      <!-- 卡片选择区域 -->
      <div v-if="!selectedCard" class="card-container">
        <div class="cards-grid">
          <div 
            v-for="card in cards" 
            :key="card.bot_id" 
            class="card"
            @click="selectCard(card)"
          >
            <div class="card-left">
              <h3 class="card-title">{{ card.name }}</h3>
              <p class="card-desc">{{ card.description }}</p>
            </div>
            <div class="card-right">
              <img :src="card.icon_url" :alt="card.name">
            </div>
          </div>
        </div>
      </div>
      <!-- 聊天界面 -->
      <div v-else class="chat-interface">
        <div class="chat-header">
          <a-button class="back-btn" @click="backToCards">
            <left-outlined />返回
          </a-button>
          <h2>{{ selectedCard.name }}</h2>
        </div>
        <div class="chat-body">
          <div class="chat-messages" ref="messageContainer" @scroll="handleScroll">
            <div  v-for="(message, index) in messages"  :key="index" :class="['message', message.type]">
              <div class="message-wrapper">
                <!-- AI头像 (包括系统消息) -->
                <div v-if="message.type === 'ai' || message.type === 'system'" class="avatar ai-avatar">AI</div>
                <div class="message-content">
                  <!-- 显示思维链 -->
                  <a-collapse v-if="message.reasoning" v-model:activeKey="activeKey">
                    <a-collapse-panel :key="message.id">
                      <template #header>
                        <h3 style="margin: 0;font-weight: 900;">深度思考</h3>
                      </template>
                      <div style="color: #999;">{{ message.reasoning }}</div>
                    </a-collapse-panel>
                  </a-collapse>
                  <!-- Decision类型 -->
                  <div v-if="selectedCard && selectedCard.requestType === 'Decision'">
                    <div v-if="message.content.includes('正在思考中')" class="thinking-container">
                      {{ message.content }}
                      <loading-outlined />
                    </div>
                    <div v-else v-html="message.content"></div>
                  </div>
                  <!-- 非Decision类型或用户消息 -->
                  <div v-else>
                    <div v-if="message.content.includes('正在思考中')" class="thinking-container">
                      {{ message.content }}
                      <loading-outlined />
                    </div>
                    <div v-else-if="message.type === 'user'" v-html="message.content"></div>
                    <div v-else v-html="formatContent(message.content)"></div>
                  </div>
                </div>
                <!-- 用户头像 -->
                <div v-if="message.type === 'user'" class="avatar user-avatar">我</div>
              </div>
            </div>
          </div>
          <!-- 滚动到底部按钮 -->
          <div v-if="showScrollButton" class="scroll-to-bottom" @click="scrollToBottom">
            <down-outlined />
            查看新消息
          </div>
          <div class="chat-input-container">
            <div class="input-wrapper">
              <!-- 当类型为Decision时，显示两个输入框 -->
              <div v-if="selectedCard.requestType === 'Decision'" class="dual-input">
                <a-cascader v-model:value="inputMessage" :options="options" style="width: 100%;margin-bottom: 10px;" 
                  :load-data="loadChildOptions" placeholder="请依次选择想定/批次/运行" change-on-select 
                  :show-search="true" />
                <a-textarea v-model:value="textInputMessage" :rows="3"
                  :disabled="isStreaming" :placeholder="isStreaming ? '正在等待AI回复...' : '请输入您的问题...'"
                  @keydown.enter="handleEnter"
                />
              </div>
              <!-- 非Decision类型时只显示文本框 -->
              <a-textarea v-else v-model:value="inputMessage" :rows="3"
                :disabled="isStreaming" :placeholder="isStreaming ? '正在等待AI回复...' : '请输入您的问题...'"
                @keydown.enter="handleEnter"
              />
              <div class="button-group">
                <a-button type="primary" v-if="!isStreaming" 
                  :disabled="isStreaming || 
                    (selectedCard.requestType === 'Decision' ? 
                    (inputMessage && !textInputMessage.trim()) : 
                    !inputMessage.trim())" 
                  @click="sendMessage">
                  <ArrowUpOutlined />
                  发送
                </a-button>
                <a-button v-else type="primary" danger @click="stopStreaming">
                  <BorderOutlined />
                  终止对话
                </a-button>
              </div>
            </div>
          </div>
        </div>
      </div>
    </div>
  </div>
</template>

<script setup name="AIConversationView">
import { ref, onMounted, nextTick, onBeforeUnmount } from 'vue';
import { LeftOutlined, DownOutlined,ArrowUpOutlined,BorderOutlined,LoadingOutlined } from '@ant-design/icons-vue';
import { message } from "ant-design-vue";
import { getAllBot,getAllSysOfSysStep,getCopyNoBySimulation } from '../../utils/cesium';
import MarkdownIt from 'markdown-it';
import hljs from 'highlight.js';
import 'highlight.js/styles/atom-one-dark.css';

// 定义卡片数据
const cards = ref([
  {
    bot_id: 1,
    name: 'AIScript助手',
    description: '可以回答各种常见问题的AI助手',
    icon_url: '/img/AIIcon/script.png',
    apiEndpoint: '/api/chat/general'
  }
]);
let messageId = ref(0);  // 用于生成消息 id
const selectedCard = ref(null);
const messages = ref([]);
const inputMessage = ref('');
const textInputMessage = ref(''); // 添加文本输入消息变量
const messageContainer = ref(null);
const showScrollButton = ref(false);
const isNearBottom = ref(true);
let queryContent = ref('');
let pageSize = ref(10)
let pageNum = ref(1)
let activeKey = ref(null)
// 新增状态控制
const isStreaming = ref(false);
let currentController = null;

//级联选择器的options
let options = ref([])

// 组件挂载时添加事件监听
onMounted(() => {
  getSysData()
  getAICardList();
// 在组件挂载时添加全局复制函数
  window.__copyCode = (code) => {
    copyCode(code);
  };
  getAICardList();
  // 使用事件委托处理复制按钮点击
  document.addEventListener('click', (e) => {
    if (e.target.classList.contains('copy-button')) {
      const code = decodeURIComponent(e.target.dataset.code || '');
      if (code) {
        handleCopy(code);
      }
    }
  });
  getAICardList();
});

// 组件卸载时移除事件监听
onBeforeUnmount(() => {
  delete window.__copyCode;
  document.removeEventListener('click', handleCopy);
  stopStreaming();
});

//获取到第一级的想定数据
const getSysData = () => {
  getAllSysOfSysStep({
    pageNum: 1,
    pageSize: 9999
  }).then(res => {
    if(res.code === 200) {
      options.value = res.data.content
      options.value.forEach(item => {
        item.label = item.simulationName
        item.value = item.simulationSig
        item.children = []
        item.isLeaf = false
      })
    } else {
      message.error(res.message)
    }
  })
}
//级联选择器的loadData
const loadChildOptions = async (selectedOptions) => {
  const targetOption = selectedOptions[selectedOptions.length - 1];
  targetOption.loading = true;
  //判断只有选择的第一层想定后才请求,选择批次时不请求
  if(selectedOptions.length > 1) {
    targetOption.loading = false
    return
  }
  //获取到想定后，获取到该想定的批次数据
  await getCopyNoBySimulation({
    simulationSig: targetOption.value
  }).then(res => {
    if(res.code === 200) {
      if(res.data.length === 0) {
        message.error('当前想定没有批次!')
        inputMessage.value = ''
        targetOption.isLeaf = false
        return
      }
      //循环获取到的批次数据,每一条的doeInstances为该条的children
      res.data.forEach(item => {
        let labelStatus = ''
        if(item.doeCopyStatus === "Running") {
          labelStatus = '(运行中)'
        }
        item.label = item.audit.startTime + labelStatus
        item.value = item.copyFileNo
        item.isLeaf = false
        if(item.doeInstances.length === 0) {
          item.isLeaf = true
        }else {
          //循环doeInstances,每一条的doeInstances为该条的children
          item.doeInstances.forEach((doeItem,index) => {
            let labelStatus = ''
            if(doeItem.doeInstanceStatus === "Running") {
              labelStatus = '(运行中)'
            }
            doeItem.label = '运行' + (index + 1) + labelStatus
            doeItem.value = doeItem.doeInstSignature
            doeItem.isLeaf = true
          })
          item.children = item.doeInstances
        }
      })
      targetOption.children = res.data
    } else {
      message.error(res.message)
    }
  })
}


// 添加复制代码功能
const copyCode = (code) => {
  navigator.clipboard.writeText(code).then(() => {
    message.success('代码已复制');
  }).catch(() => {
    message.error('复制失败');
  });
};

// 在组件内定义复制函数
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
    } catch (err) {
      message.error('复制失败');
      console.log(err)
    }
    document.body.removeChild(textarea);
  }
};
{/* <div class="code-block">
  <div class="code-header">
                  <button type="button" class="copy-button" data-code="${encodeURIComponent(str)}">复制代码</button>
                </div>
                <pre class="code-content"><code class="hljs ${lang}">${highlighted}</code></pre>
              </div> */}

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
      } catch (_) {
        // 如果高亮失败，使用普通代码块
      }
    }
    return `<pre class="code-content"><code class="hljs">${md.utils.escapeHtml(str)}</code></pre>`;
  }
});

// 获取卡片列表
const getAICardList = async () => {
  getAllBot({
    name: queryContent.value,
    pageNum: pageNum.value,
    pageSize: pageSize.value
  }).then(res => {
    if(res.code === 200) {
      cards.value = res.data.content
    } else {
      message.error(res.message)
    }
  })
};

// 选择卡片
const selectCard = (card) => {
  selectedCard.value = card;
  messages.value = [
    {
      type: 'system',
      content: `欢迎使用${card.name}，请问有什么可以帮您？`
    }
  ];
};

// 返回卡片选择时确保终止请求
const backToCards = () => {
  stopStreaming();
  showScrollButton.value = false;
  selectedCard.value = null;
  messages.value = [];
  inputMessage.value = '';
  textInputMessage.value = '';
};

// 检查是否接近底部
const checkIfNearBottom = () => {
  const container = messageContainer.value;
  if (!container) return true;
  
  const threshold = 100; // 距离底部多少像素内认为是接近底部
  const distanceFromBottom = container.scrollHeight - container.scrollTop - container.clientHeight;
  return distanceFromBottom <= threshold;
};

// 处理滚动事件
const handleScroll = () => {
  isNearBottom.value = checkIfNearBottom();
  showScrollButton.value = !isNearBottom.value;
};

// 滚动到底部
const scrollToBottom = () => {
  const container = messageContainer.value;
  if (container) {
    container.scrollTop = container.scrollHeight;
    showScrollButton.value = false;
  }
};

// 终止流式输出
const stopStreaming = () => {
  if (currentController) {
    currentController.abort();
    currentController = null;
    isStreaming.value = false;
  }
};

// 添加消息类型定义
const MessageType = {
  QUESTION: 'question',
  ANSWER: 'answer',
  FUNCTION_CALL: 'function_call',
  TOOL_RESPONSE: 'tool_response',
  FOLLOW_UP: 'follow_up',
  VERBOSE: 'verbose'
};

// 添加处理SSE数据的函数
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

// 处理回车事件
const handleEnter = (e) => {
  // 防止任何默认行为
  e.preventDefault();
  
  // 如果按住了shift键或ctrl键，就插入换行符
  if (e.shiftKey || e.ctrlKey) {
    // 获取当前文本和光标位置
    const textarea = e.target;
    const start = textarea.selectionStart;
    const end = textarea.selectionEnd;
    
    // 判断是哪个输入框
    if (selectedCard.value && selectedCard.value.requestType === 'Decision' && 
        textarea === document.activeElement && 
        textarea.getAttribute('placeholder').includes('请输入您的问题')) {
      // Decision类型的文本输入框
      const textBefore = textInputMessage.value.substring(0, start);
      const textAfter = textInputMessage.value.substring(end);
      textInputMessage.value = textBefore + '\n' + textAfter;
      
      // 需要等下一个tick才能设置光标位置
      nextTick(() => {
        textarea.selectionStart = textarea.selectionEnd = start + 1;
      });
    } else {
      // 普通输入框
      const textBefore = inputMessage.value.substring(0, start);
      const textAfter = inputMessage.value.substring(end);
      inputMessage.value = textBefore + '\n' + textAfter;
      
      // 需要等下一个tick才能设置光标位置
      nextTick(() => {
        textarea.selectionStart = textarea.selectionEnd = start + 1;
      });
    }
  } else {
    // 发送消息
    sendMessage();
  }
};

// 添加内容解析函数
const parseContent = (content) => {
  if (!content) return { content: '', reasoning: '' };
  
  // 对于Decision类型的消息，直接返回内容，不需要解析
  if (selectedCard.value && selectedCard.value.requestType === 'Decision') {
    try {
      // 尝试解析JSON格式
      const jsonData = JSON.parse(content);
      return {
        content: jsonData.llm_response || content,
        reasoning: ''
      };
    } catch (_) {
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
let requestType = ref('')
if(window.requestType === 'unified') {
  requestType.value = 'lavic-core'
}else {
  requestType.value = 'lavic_agent'
}

// 发送消息函数
const sendMessage = async () => {
  let messageCopy = ''
  let textMessageCopy = ''
  let bodyJsonStr = {
    botId: selectedCard.value.bot_id,
    content: '' // 这里也要使用正确的变量名
  }
  if(selectedCard.value.requestType !== 'Decision') {
    messageCopy = inputMessage.value.trim();
  }else {
    if(inputMessage.value.length < 3) {
      message.error('请依次选择想定/批次/运行')
      return
    }
    messageCopy = inputMessage.value
    textMessageCopy = textInputMessage.value.trim()
  }
  if ((!messageCopy && selectedCard.value.requestType !== 'Decision') || 
      (selectedCard.value.requestType === 'Decision' && !messageCopy) || 
      isStreaming.value) return;

  try {
    isStreaming.value = true;
    // 保存消息内容并清空输入框
    const messageContent = messageCopy;
    const textContent = textMessageCopy;
    setTimeout(() => {
      inputMessage.value = '';
      textInputMessage.value = '';
    }, 0);
    
    // 对于Decision类型，查找对应的label
    if(selectedCard.value && selectedCard.value.requestType === 'Decision') {
      // 查找想定名称
      let simulationLabel = '';
      let copyLabel = '';
      let instanceLabel = '';
      
      // 查找想定名称
      const simulation = options.value.find(item => item.value === messageContent[0]);
      if (simulation) {
        simulationLabel = simulation.label;
        
        // 查找批次名称
        if (simulation.children) {
          const copy = simulation.children.find(item => item.value === messageContent[1]);
          if (copy) {
            copyLabel = copy.label;
            
            // 查找运行名称
            if (copy.children) {
              const instance = copy.children.find(item => item.value === messageContent[2]);
              if (instance) {
                instanceLabel = instance.label;
              }
            }
          }
        }
      }
      
      // 构建显示文本
      let displayContent = `已选择：${simulationLabel || '未知想定'} / ${copyLabel || '未知批次'} / ${instanceLabel || '未知运行'}`;
      
      // 如果有文本输入，添加到显示内容中，使用HTML标签
      if (textContent) {
        displayContent = `${displayContent}<br><br>${textContent}`;
      }
      
      messages.value.push({
        type: 'user',
        content: displayContent
      });
    } else {
      messages.value.push({
        type: 'user',
        content: messageContent
      });
    }
    
    let msgId = ++messageId.value;
    const aiMessageIndex = messages.value.push({
      id: msgId,
      type: 'ai',
      content: '正在思考中...',
      reasoning: '' // 添加思维链显示
    }) - 1;
    activeKey.value = msgId;
    // 创建新的 AbortController
    currentController = new AbortController();
    const signal = currentController.signal;

    if(selectedCard.value.requestType === 'Decision') {
      bodyJsonStr.copyNo = messageContent[1]
      bodyJsonStr.doeInstanceSig = messageContent[2]
      // 如果有文本输入，添加到请求中
      if(textContent) {
        bodyJsonStr.content = textContent
      } else {
        delete bodyJsonStr.content
      }
    }else {
      bodyJsonStr.content = messageContent
    }
    
    const token = sessionStorage.getItem('token');
    const response = await fetch(`${window.BaseUrl}/${requestType.value}/chat`, {
      method: 'POST',
      headers: {
        'Content-Type': 'application/json',
        'Authorization': 'admin-Token=' + token
      },
      body: JSON.stringify(bodyJsonStr),
      signal // 添加 signal 用于终止请求
    });

    if (!response.ok) {
      throw new Error(`HTTP error! status: ${response.status}`);
    }

    const reader = response.body.getReader();
    const decoder = new TextDecoder();
    let isCompleted = false;
    let hasReceivedContent = false;  // 添加标志，检查是否收到过内容

    try {
      let buffer = ''; // 用于存储未完整的数据
      let accumulatedContent = ''; // 用于累加内容
      
      while (!isCompleted) {
        const { done, value } = await reader.read();
        if (done) break;

        // 解码并累加响应文本
        const chunk = decoder.decode(value, { stream: true });
        buffer += chunk;

        // 按行分割数据
        const lines = buffer.split('\n');
        buffer = lines.pop() || ''; // 保存最后一个可能不完整的行
        inputMessage.value = '';
        // 处理每一行数据
        for (const line of lines) {
          if (line.trim()) { // 忽略空行
            const messageData = parseSSEData(line);
            if (messageData) {
              hasReceivedContent = true;  // 标记已收到内容
              
              // 针对Decision类型特殊处理，它的数据没有type字段，但有message和llm_recommendation字段
              if (selectedCard.value && selectedCard.value.requestType === 'Decision' && 
                  messageData.message && messageData.llm_response) {
                try {
                  // 直接使用markdown渲染llm_recommendation字段
                  messages.value[aiMessageIndex].content = md.render(messageData.llm_response);
                } catch (error) {
                  console.error('渲染Decision响应失败:', error);
                  messages.value[aiMessageIndex].content = messageData.llm_response || '处理响应失败';
                }
                continue; // 跳过下面的switch处理
              }
              
              switch (messageData.type) {
                case MessageType.ANSWER:{
                  // 累加内容
                  accumulatedContent += messageData.content;
                  // 解析内容
                  const { content, reasoning } = parseContent(accumulatedContent);
                  // 更新消息
                  messages.value[aiMessageIndex].content = content || '正在生成回复...';
                  // 首先检查是否有 reasoning_content 字段
                  if (messageData.reasoning_content) {
                    messages.value[aiMessageIndex].reasoning += messageData.reasoning_content;
                  } else {
                    if(reasoning) {
                      messages.value[aiMessageIndex].reasoning = reasoning;
                    }
                  }
                  break;
                }
                case MessageType.VERBOSE:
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
                  break;

                case MessageType.FOLLOW_UP:
                  if (messageData.content) {
                    messages.value.push({
                      type: 'system',
                      content: '推荐问题：' + messageData.content
                    });
                  }
                  break;

                case MessageType.TOOL_RESPONSE:
                case MessageType.FUNCTION_CALL:
                  messages.value.push({
                    type: 'system',
                    content: `[${messageData.type}] ${messageData.content}`
                  });
                  break;
              }
              // 检查是否接近底部，如果是则滚动到底部
              if (isNearBottom.value) {
                nextTick(() => {
                  scrollToBottom();
                })
              }
            }
          }
        }
      }
      
      // 如果完成了请求但没有内容，添加提示信息
      if (!hasReceivedContent) {
        messages.value[aiMessageIndex].content = '抱歉，未能获取到回答。请稍后再试。';
      }
      
    } catch (error) {
      if (error.name === 'AbortError') {
        messages.value[aiMessageIndex].content = '对话已被终止。如需继续，请重新发送问题。';
      } else {
        console.error('读取流数据错误:', error);
        messages.value[aiMessageIndex].content = '连接中断，请刷新页面后重试。';
      }
      throw error;
    } finally {
      reader.releaseLock();
    }

  } catch (error) {
    if (error.name !== 'AbortError') {
      console.error('发送消息失败:', error);
      // 找到最后一个AI消息，如果是空内容则更新
      const lastAiMessageIndex = [...messages.value].reverse().findIndex(m => m.type === 'ai');
      if (lastAiMessageIndex >= 0) {
        const actualIndex = messages.value.length - 1 - lastAiMessageIndex;
        if (!messages.value[actualIndex].content || messages.value[actualIndex].content === '正在思考中...') {
          messages.value[actualIndex].content = '请求失败，可能是网络问题或服务器繁忙。请稍后再试。';
        }
      }
      
      messages.value.push({
        type: 'system',
        content: '发送消息失败，请稍后重试。'
      });
    }
  } finally {
    isStreaming.value = false;
    currentController = null;
    // 无需在这里清空输入框，因为我们已经在函数开始时清空了
  }
};

</script>

<style scoped lang="scss">
.ai-conversation-wrapper {
  width: 100%;
  height: 100vh;
  display: flex;
  align-items: center;
  justify-content: center;
  background: #1a1a1a;
}
.ai-conversation-wrapper.ant-select .ant-select-clear:hover{
  color: #fff;
}
.ai-conversation-wrapper .ant-select .ant-select-clear {
  background: #303336;
}

.ai-conversation {
  width: 100%;
  height: 100%;
  background: #1a1a1a;
  color: #fff;
}

.card-container {
  padding: 20px;
  height: 100%;
  overflow-y: auto;
  padding-top: 40px;
}

.cards-grid {
  display: grid;
  grid-template-columns: repeat(auto-fill, minmax(300px, 1fr));
  gap: 20px;
  margin: 0 auto;
  justify-items: center; /* 新增：卡片居中对齐 */
}

.card {
  background: #2a2a2a;
  border-radius: 12px;
  padding: 20px;
  cursor: pointer;
  transition: all 0.3s ease;
  display: flex;
  justify-content: space-between;
  align-items: center;
  border: 1px solid #333;
  min-height: 100px;
  width: 100%; /* 新增：限制卡片宽度 */
  max-width: 300px; /* 新增：限制卡片最大宽度 */
}

.card:hover {
  transform: translateY(-2px);
  background: #333;
  border-color: #444;
  box-shadow: 0 4px 12px rgba(0, 0, 0, 0.2);
}

.card-left {
  flex: 1;
  padding-right: 20px;
}

.card-title {
  margin: 0 0 12px 0;
  color: #fff;
  font-size: 18px;
  font-weight: 600;
}

.card-desc {
  margin: 0;
  color: #999;
  font-size: 14px;
  line-height: 1.5;
}

.card-right {
  width: 60px;
  height: 60px;
  flex-shrink: 0;
  display: flex;
  align-items: center;
  justify-content: center;
  background: #333;
  border-radius: 8px;
  overflow: hidden;
}

.card-right img {
  width: 100%;
  height: 100%;
  object-fit: cover;
}

@media (max-width: 768px) {
  .cards-grid {
    grid-template-columns: 1fr;
  }

  .card {
    min-height: 100px;
  }

  .card-right {
    width: 50px;
    height: 50px;
  }
}

.chat-interface {
  height: 100%;
  display: flex;
  flex-direction: column;
  background: #1a1a1a;
}

.chat-header {
  padding: 16px 24px;
  background: #2a2a2a;
  border-bottom: 1px solid #333;
  display: flex;
  align-items: center;
}

.chat-header h2 {
  margin: 0 0 0 20px;
  color: #fff;
}

.back-btn {
  background: #333;
  border-color: #444;
  color: #fff;
}

.back-btn:hover {
  background: #444;
  border-color: #555;
}

.chat-body {
  flex: 1;
  display: flex;
  flex-direction: column;
  height: calc(95vh - 64px); /* 调整为95%的视口高度减去header */
  position: relative;
}

.chat-messages {
  flex: 1;
  overflow-y: auto;
  padding: 20px;
  background: #1a1a1a;
}

.message {
  margin-bottom: 16px;
  display: flex;
  flex-direction: column;
}

.message-wrapper {
  display: flex;
  align-items: flex-start;
  gap: 12px;
  width: fit-content;
  max-width: 80%;
}

/* AI消息样式 */
.message.ai .message-wrapper,
.message.system .message-wrapper {
  flex-direction: row;
  margin-right: auto;
}

.message-content {
  padding: 12px 16px;
  border-radius: 12px;
  background: #2a2a2a;
  color: #fff;
  min-width: 60px;
  max-width: 60rem;
  word-break: break-word;
  white-space: pre-wrap; /* 保留换行符 */
  
  .thinking-container {
    display: flex;
    align-items: center;
    
    .loading-icon {
      margin-left: 8px;
      color: #1890ff;
    }
  }
}

.message-content pre {
  margin: 0;
  white-space: pre-wrap;
  font-family: inherit;
  color: inherit;
}

/* 用户消息样式 */
.message.user {
  align-items: flex-end;
}

.message.user .message-wrapper {
  flex-direction: row;
  margin-left: auto;
}

.avatar {
  width: 32px;
  height: 32px;
  border-radius: 50%;
  display: flex;
  align-items: center;
  justify-content: center;
  font-size: 14px;
  font-weight: bold;
  flex-shrink: 0;
}

.ai-avatar {
  background: #2a2a2a;
  border: 1px solid #444;
  color: #1890ff;
}

.user-avatar {
  background: #1890ff;
  border: 1px solid #40a9ff;
  color: #fff;
}

.message.user .message-content {
  background: #0050b3;
  white-space: pre-wrap; /* 保留换行符 */
}

.message.system .message-content {
  background: #333;
  color: #999;
  /* font-style: italic; */
}

.chat-input-container {
  padding: 20px;
  background: #2a2a2a;
  border-top: 1px solid #333;
}

.input-wrapper {
  display: flex;
  gap: 8px;
  max-width: 1200px;
  margin: 0 auto;

  .dual-input {
    flex: 1;
    display: flex;
    flex-direction: column;
    width: 100%;
    border: 1px solid #444;
    border-radius: 8px;
    padding: 12px;
    background-color: #333;
  }

  .dual-input :deep(.ant-textarea) {
    background: transparent;
    border-color: #555;
    border-radius: 6px;
    margin-bottom: 12px;
  }

  .dual-input :deep(.ant-cascader-input) {
    background: transparent;
    border-color: #555;
    border-radius: 6px;
  }

  .dual-input :deep(.ant-cascader-input:focus) {
    border-color: #1890ff;
    box-shadow: 0 0 0 2px rgba(24, 144, 255, 0.2);
  }

  .button-group {
    display: flex;
    flex-direction: column;
    justify-content: center;
    gap: 8px;
  }

  :deep(.ant-input) {
    flex: 1;
  }

  .ant-btn {
    min-width: 90px;  // 设置最小宽度确保按钮不会太窄
    height: 32px;     // 固定按钮高度
  }
}

.chat-input-container :deep(.ant-input) {
  background: #333;
  border-color: #444;
  color: #fff;
  resize: none;
}

.chat-input-container :deep(.ant-input:focus) {
  border-color: #1890ff;
  box-shadow: 0 0 0 2px rgba(24, 144, 255, 0.2);
}

.chat-input-container :deep(.ant-input::placeholder) {
  color: #666;
}

chat-input-container :deep(.ant-input[disabled]) {
  background: #2a2a2a;
  cursor: not-allowed;
  opacity: 0.7;
}

.chat-input-container .ant-btn {
  height: auto;
  align-self: stretch;
  background: #1890ff;
  border-color: #1890ff;
}

.chat-input-container .ant-btn:hover {
  background: #40a9ff;
  border-color: #40a9ff;
}

::-webkit-scrollbar {
  width: 8px;
}

::-webkit-scrollbar-track {
  background: #1a1a1a;
}

::-webkit-scrollbar-thumb {
  background: #333;
  border-radius: 4px;
}

::-webkit-scrollbar-thumb:hover {
  background: #444;
}

.scroll-to-bottom {
  position: absolute;
  bottom: 130px;
  left: 50%;
  transform: translateX(-50%);
  background: rgba(24, 144, 255, 0.9);
  color: white;
  padding: 8px 16px;
  border-radius: 20px;
  cursor: pointer;
  display: flex;
  align-items: center;
  gap: 8px;
  box-shadow: 0 2px 8px rgba(0, 0, 0, 0.2);
  transition: all 0.3s ease;
  z-index: 10;
}

.scroll-to-bottom:hover {
  background: rgba(24, 144, 255, 1);
  transform: translateX(-50%) translateY(-2px);
  box-shadow: 0 4px 12px rgba(0, 0, 0, 0.3);
}

/* .reasoning-content {
  margin-top: 8px;
  padding-top: 8px;
  border-top: 1px solid rgba(255, 255, 255, 0.1);
  font-size: 0.9em;
  color: #888;
}

.reasoning-title {
  color: #666;
  margin-bottom: 4px;
  font-weight: 500;
} */
.message-content {
  .code-block {
    margin: 0;
    background: #282c34;
    border-radius: 6px;
    overflow: hidden;

    .code-header {
      display: flex;
      justify-content: flex-end;
      align-items: right;
      // padding: 6px 12px;
      background: #21252b;
      border-bottom: 1px solid #333;

      .copy-button {
        background: transparent;
        border: 1px solid #444;
        color: #abb2bf;
        padding: 4px 8px;
        border-radius: 4px;
        cursor: pointer;
        font-size: 0.85em;
        transition: all 0.3s;
        white-space: nowrap;

        &:hover {
          background: #444;
          color: #fff;
        }

        &:active {
          transform: translateY(1px);
        }
      }
    }

    .code-content {
      margin: 0;
      padding: 12px 16px;
      background: transparent;
      
      code {
        font-family: 'Fira Code', Consolas, Monaco, monospace;
        font-size: 0.9em;
        line-height: 1.5;
        padding: 0;
        background: transparent;
        white-space: pre;
      }
    }
  }

  p {
    margin: 1em 0;
    line-height: 1.6;
  }

  :deep(p) {
    margin: 0.5em 0;
    line-height: 1.6;
  }

  :deep(pre) {
    background: #282c34;
    border-radius: 6px;
    overflow-x: auto;
  }

  :deep(code) {
    font-family: 'Fira Code', Consolas, Monaco, monospace;
    font-size: 0.9em;
  }

  :deep(p code) {
    background: #282c34;
    padding: 2px 4px;
    border-radius: 4px;
  }

  :deep(ul), :deep(ol) {
    margin: 0.5em 0;
    padding-left: 1.5em;
  }

  :deep(blockquote) {
    margin: 1em 0;
    padding-left: 1em;
    border-left: 4px solid #444;
    color: #999;
  }

  :deep(table) {
    border-collapse: collapse;
    margin: 1em 0;
    width: 100%;

    th, td {
      border: 1px solid #444;
      padding: 8px;
      text-align: left;
    }

    th {
      background: #282c34;
    }
  }
}

.dual-input .input-label {
  color: #bbb;
  font-size: 14px;
  margin-bottom: 6px;
  font-weight: 500;
}
</style>