<template>
  <div class="mention-input-wrapper" ref="wrapperRef">
    <Mentionable
      :keys="['@']"
      :items="instances"
      offset="6"
      :insert-space="false"
      @open="handleMentionOpen"
      @close="handleMentionClose"
      @select="handleMentionSelect"
      @apply="handleMentionSelect"
      @change="handleMentionSelect"
    >
      <div
        ref="textareaRef"
        contenteditable="true"
        @input="handleTextAreaInput"
        @compositionstart="handleCompositionStart"
        @compositionend="handleCompositionEnd"
        @keydown="handleKeyDown"
        @paste="handlePaste"
        @click="handleTextAreaClick"
        :data-placeholder="placeholder"
        class="daisy-textarea w-full resize-none outline-none bg-transparent focus:outline-none focus:ring-0 border-0 focus:border-0 min-h-[4rem] max-h-32 overflow-y-auto"
        style="white-space: pre-wrap; word-wrap: break-word;"
      ></div>

      <!-- 自定义实例项模板 -->
      <template #item="{ item }">
        <div class="mention-item" @click="() => handleMentionItemClick(item)">
          <div class="flex-1 min-w-0">
            <div class="font-medium truncate">{{ item.agentName }}</div>
            <div v-if="item.agentDesc" class="text-xs text-gray-500 truncate">
              {{ item.agentDesc }}
            </div>
            <div v-if="item.campName" class="text-xs text-blue-600">
              阵营: {{ item.campName }}
            </div>
          </div>
        </div>
      </template>

      <!-- 无结果时的提示 -->
      <template #no-result>
        <div class="mention-no-result">
          <i class="fas fa-search text-gray-400 mb-2"></i>
          <div class="text-gray-500">未找到匹配的实例</div>
        </div>
      </template>
    </Mentionable>
  </div>
</template>

<script setup>
import { ref, watch, onMounted, onBeforeUnmount } from 'vue';
import { Mentionable } from 'vue-mention';
import { getInstanceBySId,getPatternByAgentId } from '../../utils/cesium';
import { useRoute } from 'vue-router';
import { useStore } from 'vuex';

// 导入样式
import 'floating-vue/dist/style.css';

const route = useRoute();
const store = useStore();

const props = defineProps({
  modelValue: { type: String, default: '' },
  placeholder: { type: String, default: '输入内容... (输入@可提及实例)' },
  rows: { type: Number, default: 3 },
  // 保持兼容性，但现在主要使用route.query.simulationSig
  parentContextProps: { type: Object, default: () => ({}) }
});

const emit = defineEmits(['update:modelValue', 'mentionSelected', 'keydown']);

const textareaRef = ref(null);
const wrapperRef = ref(null);
const instances = ref([]);
const isLoadingInstances = ref(false);
const isComposing = ref(false); // 标记是否正在使用输入法

// 存储原始mention数据
const mentionDataMap = ref(new Map());

// 解析mention格式的正则表达式
const mentionRegex = /@\[([^\]]+)\]\(([^)]+)\)/g;

// 解析mention数据
const parseMentions = (text) => {
  const mentions = [];
  let match;
  const regex = new RegExp(mentionRegex);
  
  while ((match = regex.exec(text)) !== null) {
    const [fullMatch, displayName, params] = match;
    mentions.push({
      fullMatch,
      displayName,
      params,
      startIndex: match.index,
      endIndex: match.index + fullMatch.length
    });
  }
  
  return mentions;
};

// 将mention转换为标签并存储原始数据
const convertMentionsToTags = (text) => {
  if (!text || typeof text !== 'string') return text;
  
  const mentions = parseMentions(text);
  if (mentions.length === 0) return text;
  
  // 按位置从后往前处理，避免位置偏移问题
  const sortedMentions = mentions.sort((a, b) => b.startIndex - a.startIndex);
  let processedText = text;
  
  sortedMentions.forEach(mention => {
    const mentionId = `mention_${Date.now()}_${Math.random().toString(36).substr(2, 9)}`;
    
    // 存储原始mention数据
    mentionDataMap.value.set(mentionId, mention);
    
    // 确定标签样式
    let badgeClass = 'mention-badge daisy-badge-outline';
    if (mention.params.includes('type: instance_pattern') || mention.params.includes('instance_id:')) {
      badgeClass += ' mention-badge-instance daisy-badge daisy-badge-success';
    } else if (mention.params.includes('type: scenario') || mention.params.includes('simulation_sig:')) {
      badgeClass += ' mention-badge-scenario daisy-badge daisy-badge-primary';
    } else {
      badgeClass += ' mention-badge-default';
    }
    
    // 创建标签HTML，添加空格分隔和title属性用于悬浮显示
    const tagHtml = `<span class="${badgeClass}" data-mention-id="${mentionId}" contenteditable="false" title="${mention.displayName}">${mention.displayName}</span> `;
    
    // 替换原始mention为标签（从后往前处理，不影响前面的位置）
    processedText = processedText.substring(0, mention.startIndex) + tagHtml + processedText.substring(mention.endIndex);
  });
  
  return processedText;
};

// 将标签转换回mention格式
const convertTagsToMentions = (element) => {
  if (!element) return '';
  
  // 克隆节点以避免修改原始DOM
  const clonedElement = element.cloneNode(true);
  
  // 查找所有mention标签
  const mentionTags = clonedElement.querySelectorAll('[data-mention-id]');
  
  mentionTags.forEach(tag => {
    const mentionId = tag.getAttribute('data-mention-id');
    const mentionData = mentionDataMap.value.get(mentionId);
    
    if (mentionData) {
      // 替换为原始mention格式
      const textNode = document.createTextNode(mentionData.fullMatch);
      tag.parentNode.replaceChild(textNode, tag);
    } else {
      // 如果在mentionDataMap中找不到数据，可能是新插入的标签
      // 尝试从标签文本重构mention格式
      const tagText = tag.textContent || tag.innerText || '';
      if (tagText) {
        // 这是一个兜底处理，但可能不够准确
        // 实际应用中应该确保mentionDataMap中有完整数据
        tag.parentNode.replaceChild(document.createTextNode(tagText), tag);
      }
    }
  });
  
  return clonedElement.innerText || clonedElement.textContent || '';
};

// 处理textarea输入
const handleTextAreaInput = (event) => {
  // 如果正在使用输入法，不立即更新
  if (isComposing.value) return;
  
  // 检查是否有新的mention格式文本需要转换为标签
  const plainText = event.target.innerText || event.target.textContent || '';
  
  // 如果包含mention格式，则转换新的mention
  if (/@\[([^\]]+)\]\(([^)]+)\)/.test(plainText)) {
    const hasChanges = convertNewMentions(event.target);
    
    if (hasChanges) {
      // 将光标移动到末尾
      setTimeout(() => {
        setCursorToEnd();
      }, 0);
    }
  }
  
  // 获取原始mention格式的文本
  const mentionText = convertTagsToMentions(event.target);
  
  // 检查内容是否为空，如果为空则清理DOM确保placeholder显示
  if (!mentionText.trim()) {
    cleanEmptyContent(event.target);
    mentionDataMap.value.clear(); // 清空mention数据
  }
  
  emit('update:modelValue', mentionText);
};

// 清除空内容，确保placeholder显示
const cleanEmptyContent = (element) => {
  if (element) {
    const text = element.innerText || element.textContent || '';
    if (!text.trim()) {
      // 完全清空内容，确保:empty伪类生效
      element.innerHTML = '';
      // 额外确保没有任何不可见字符
      element.textContent = '';
    }
  }
};

// 处理输入法开始
const handleCompositionStart = () => {
  isComposing.value = true;
};

// 处理输入法结束
const handleCompositionEnd = (event) => {
  isComposing.value = false;
  // 输入法结束后，更新内容
  const mentionText = convertTagsToMentions(event.target);
  
  // 检查内容是否为空，如果为空则清理DOM确保placeholder显示
  if (!mentionText.trim()) {
    cleanEmptyContent(event.target);
    mentionDataMap.value.clear();
  }
  
  emit('update:modelValue', mentionText);
};

// 处理粘贴事件，确保mention格式能正确转换为标签
const handlePaste = (event) => {
  // 阻止默认粘贴行为
  event.preventDefault();
  
  // 获取剪贴板数据
  const clipboardData = event.clipboardData || window.clipboardData;
  const pastedText = clipboardData.getData('text/plain');
  
  // 获取当前选区
  const selection = window.getSelection();
  if (selection.rangeCount > 0) {
    // 删除选中的内容
    const range = selection.getRangeAt(0);
    range.deleteContents();
    
    // 检查粘贴的文本是否包含mention格式
    if (/@\[([^\]]+)\]\(([^)]+)\)/.test(pastedText)) {
      // 如果包含mention，转换为标签格式
      const taggedContent = convertMentionsToTags(pastedText);
      
      // 创建临时容器来解析HTML
      const tempDiv = document.createElement('div');
      tempDiv.innerHTML = taggedContent;
      
      // 插入解析后的内容
      const fragment = document.createDocumentFragment();
      let lastNode = null;
      while (tempDiv.firstChild) {
        lastNode = tempDiv.firstChild;
        fragment.appendChild(lastNode);
      }
      range.insertNode(fragment);
      
      // 移动光标到插入内容的末尾
      if (lastNode) {
        range.setStartAfter(lastNode);
        range.setEndAfter(lastNode);
        selection.removeAllRanges();
        selection.addRange(range);
      }
    } else {
      // 如果不包含mention，插入纯文本
      const textNode = document.createTextNode(pastedText);
      range.insertNode(textNode);
      
      // 移动光标到插入文本的末尾
      range.setStartAfter(textNode);
      range.setEndAfter(textNode);
      selection.removeAllRanges();
      selection.addRange(range);
    }
    
    // 触发 input 事件
    const inputEvent = new Event('input', { 
      bubbles: true, 
      cancelable: true 
    });
    event.target.dispatchEvent(inputEvent);
  }
};

// 初始化内容和监听modelValue变化
const updateContent = () => {
  if (textareaRef.value) {
    const currentMentionText = convertTagsToMentions(textareaRef.value);
    const targetValue = props.modelValue || '';
    
    // 如果内容不同，需要更新
    if (currentMentionText !== targetValue) {
      // 只有在用户正在输入法输入时才不更新，其他情况都要更新
      if (!isComposing.value) {
        if (!targetValue.trim()) {
          // 如果目标值为空，完全清理DOM确保placeholder显示
          textareaRef.value.innerHTML = '';
          mentionDataMap.value.clear();
        } else {
          // 将mention格式转换为标签显示
          const taggedContent = convertMentionsToTags(targetValue);
          textareaRef.value.innerHTML = taggedContent;
        }
      }
    }
  }
};

// 监听modelValue变化
watch(() => props.modelValue, () => {
  updateContent();
}, { immediate: false });

// 处理点击事件
const handleTextAreaClick = (_event) => {
  // 可以在这里添加其他点击处理逻辑
};

// 处理键盘事件
const handleKeyDown = (event) => {
  // 处理Enter键，防止在contenteditable中插入div
  if (event.key === 'Enter' && !event.shiftKey) {
    // 可以根据需要决定是否阻止默认行为
    // event.preventDefault();
  }
  
  // 处理删除键和退格键，确保删除后placeholder能正确显示
  if (event.key === 'Backspace' || event.key === 'Delete') {
    // 延迟检查内容是否为空，因为删除操作还没有完成
    setTimeout(() => {
      if (textareaRef.value) {
        const mentionText = convertTagsToMentions(textareaRef.value);
        if (!mentionText.trim()) {
          cleanEmptyContent(textareaRef.value);
          mentionDataMap.value.clear();
        }
      }
    }, 0);
  }
  
  // Ctrl+Shift+V 清除格式粘贴（纯文本粘贴）
  if (event.ctrlKey && event.shiftKey && event.key === 'V') {
    event.preventDefault();
    // 触发粘贴事件，会自动处理为纯文本
    return;
  }
  
  // Ctrl+Shift+C 清除当前内容的所有格式
  if (event.ctrlKey && event.shiftKey && event.key === 'C') {
    event.preventDefault();
    cleanFormat();
    return;
  }
  
  emit('keydown', event);
};

// 获取当前光标位置的文本内容
const getCurrentText = () => {
  if (textareaRef.value) {
    return convertTagsToMentions(textareaRef.value);
  }
  return '';
};

// 设置光标位置到末尾
const setCursorToEnd = () => {
  if (textareaRef.value) {
    const range = document.createRange();
    const selection = window.getSelection();
    range.selectNodeContents(textareaRef.value);
    range.collapse(false);
    selection.removeAllRanges();
    selection.addRange(range);
  }
};

// 强制清空内容
const forceCleanContent = () => {
  if (textareaRef.value) {
    // 完全清空内容和格式
    textareaRef.value.innerHTML = '';
    textareaRef.value.innerText = '';
    textareaRef.value.textContent = '';
    
    // 清空mention数据
    mentionDataMap.value.clear();
    
    // 立即触发 input 事件
    const inputEvent = new Event('input', { 
      bubbles: true, 
      cancelable: true 
    });
    textareaRef.value.dispatchEvent(inputEvent);
  }
};

// 清除格式，只保留纯文本
const cleanFormat = () => {
  if (textareaRef.value) {
    // 获取mention格式的文本
    const mentionText = convertTagsToMentions(textareaRef.value);
    
    // 清空并重新设置内容
    textareaRef.value.innerHTML = '';
    
    // 如果有mention数据，重新转换为标签
    if (mentionText.trim()) {
      const taggedContent = convertMentionsToTags(mentionText);
      textareaRef.value.innerHTML = taggedContent;
    }
    
    // 重新设置光标到末尾
    setCursorToEnd();
    
    // 触发 input 事件
    const inputEvent = new Event('input', { 
      bubbles: true, 
      cancelable: true 
    });
    textareaRef.value.dispatchEvent(inputEvent);
  }
};

// 处理@提及打开
const handleMentionOpen = (key) => {
  if (key === '@') {
    loadInstances();
  }
};

// 处理@提及关闭
const handleMentionClose = () => {
  // 可以在这里添加关闭时的逻辑
};

// 查找并转换新插入的mention
const convertNewMentions = (element) => {
  if (!element) return false;
  
  let hasChanges = false;
  const walker = document.createTreeWalker(
    element,
    NodeFilter.SHOW_TEXT,
    null,
    false
  );
  
  const textNodes = [];
  let node = walker.nextNode();
  while (node) {
    textNodes.push(node);
    node = walker.nextNode();
  }
  
  textNodes.forEach(textNode => {
    const text = textNode.textContent || '';
    if (/@\[([^\]]+)\]\(([^)]+)\)/.test(text)) {
      // 找到包含mention的文本节点，转换它
      const mentions = parseMentions(text);
      if (mentions.length > 0) {
        let processedText = text;
        const sortedMentions = mentions.sort((a, b) => b.startIndex - a.startIndex);
        
        sortedMentions.forEach(mention => {
          const mentionId = `mention_${Date.now()}_${Math.random().toString(36).substr(2, 9)}`;
          
          // 存储原始mention数据
          mentionDataMap.value.set(mentionId, mention);
          
          // 确定标签样式
          let badgeClass = 'mention-badge daisy-badge-outline';
          if (mention.params.includes('type: instance_pattern') || mention.params.includes('instance_id:')) {
            badgeClass += ' mention-badge-instance daisy-badge daisy-badge-success';
          } else if (mention.params.includes('type: scenario') || mention.params.includes('simulation_sig:')) {
            badgeClass += ' mention-badge-scenario daisy-badge daisy-badge-primary';
          } else {
            badgeClass += ' mention-badge-default';
          }
          
          // 创建标签HTML，添加title属性用于悬浮显示
          const tagHtml = `<span class="${badgeClass}" data-mention-id="${mentionId}" contenteditable="false" title="${mention.displayName}">${mention.displayName}</span> `;
          
          // 替换mention为标签
          processedText = processedText.substring(0, mention.startIndex) + tagHtml + processedText.substring(mention.endIndex);
        });
        
        // 创建临时容器解析HTML
        const tempDiv = document.createElement('div');
        tempDiv.innerHTML = processedText;
        
        // 替换文本节点
        const fragment = document.createDocumentFragment();
        while (tempDiv.firstChild) {
          fragment.appendChild(tempDiv.firstChild);
        }
        
        textNode.parentNode.replaceChild(fragment, textNode);
        hasChanges = true;
      }
    }
  });
  
  return hasChanges;
};

// 处理@提及选择
const handleMentionSelect = (item, key) => {
  if (key === '@') {
    // 延迟处理，确保vue-mention已经插入了内容
    setTimeout(() => {
      if (textareaRef.value) {
        // 只转换新插入的mention，保留已有的标签
        const hasChanges = convertNewMentions(textareaRef.value);
        
        if (hasChanges) {
          // 将光标移动到末尾
          setTimeout(() => {
            setCursorToEnd();
          }, 0);
          
          // 触发input事件以同步数据
          setTimeout(() => {
            const inputEvent = new Event('input', { 
              bubbles: true, 
              cancelable: true 
            });
            textareaRef.value.dispatchEvent(inputEvent);
          }, 0);
        }
      }
    }, 10);
    
    emit('mentionSelected', {
      type: '实例',
      item: item,
      text: item.value, // 使用完整的格式化文本
      instanceId: item.agentId,
      instanceName: item.agentName,
      instanceDesc: item.agentDesc,
      campName: item.campName
    });
  }
};

// 处理mention项点击
const handleMentionItemClick = (item) => {
  // 延迟处理，确保内容已经插入
  setTimeout(() => {
    if (textareaRef.value) {
      // 只转换新插入的mention，保留已有的标签
      const hasChanges = convertNewMentions(textareaRef.value);
      
      if (hasChanges) {
        // 将光标移动到末尾
        setTimeout(() => {
          setCursorToEnd();
        }, 0);
        
        // 触发input事件以同步数据
        setTimeout(() => {
          const inputEvent = new Event('input', { 
            bubbles: true, 
            cancelable: true 
          });
          textareaRef.value.dispatchEvent(inputEvent);
        }, 0);
      }
    }
  }, 10);
  
  emit('mentionSelected', {
    type: '实例',
    item: item,
    text: item.value, // 使用完整的格式化文本
    instanceId: item.agentId,
    instanceName: item.agentName,
    instanceDesc: item.agentDesc,
    campName: item.campName
  });
};

// 加载实例数据
const loadInstances = async () => {
  if (isLoadingInstances.value) return;
  
  isLoadingInstances.value = true;
  
  try {
    // 优先使用route.query.simulationSig，然后是parentContextProps
    const simulationSig = route.query.simulationSig
    
    if (!simulationSig) {
      console.warn('No simulationSig available for loading instances');
      instances.value = [];
      return;
    }

    const response = await getInstanceBySId({
      key: simulationSig,
      campSig: store.getters.getUserCheckCampSig.campSig
    });
    if (response.code === 200 && response.data) {
      // 格式化实例数据为vue-mention需要的格式
      const instancePromises = response.data.map(async instance => {
        try {
          const pattern = await getPatternByAgentId({
            agentId: instance.agentId,
            simulationId: simulationSig
          });
          
          if (pattern.code === 200) {
            instance.pattern_sig = pattern.data?.patternSig;
          }
        } catch (error) {
          console.warn(`Failed to get pattern for agent ${instance.agentId}:`, error);
          instance.pattern_sig = undefined;
        }

        const mentionText = `[${instance.agentName}](type: instance_pattern, instance_id: ${instance.agentId}, pattern_sig: ${instance.pattern_sig})`;
        return {
          value: mentionText, // vue-mention插入的文本
          label: instance.agentName, // 显示的标签
          name: instance.agentName,
          description: instance.agentDesc,
          campName: instance.campName,
          // 保留原始数据
          agentId: instance.agentId,
          agentName: instance.agentName,
          agentDesc: instance.agentDesc,
          // 添加搜索文本，提高搜索匹配度
          searchText: `${instance.agentName} ${instance.agentDesc || ''} ${instance.campName || ''}`.toLowerCase()
        };
      });
      
      // 等待所有异步操作完成
      instances.value = await Promise.all(instancePromises);
      
      console.log('Loaded instances:', instances.value.length);
    } else {
      console.error('Failed to load instances:', response.message);
      instances.value = [];
    }
  } catch (error) {
    console.error('Error loading instances:', error);
    instances.value = [];
  } finally {
    isLoadingInstances.value = false;
  }
};

// 组件挂载时预加载实例（可选）
onMounted(() => {
  // 初始化内容
  updateContent();
  
  // 如果有simulationSig，可以预加载实例
  const simulationSig = route.query.simulationSig || 
                       props.parentContextProps?.currentScenarioId;
  if (simulationSig) {
    loadInstances();
  }
});

// 监听route变化，重新加载实例
watch(() => route.query.simulationSig, (newSig) => {
  if (newSig) {
    loadInstances();
  } else {
    instances.value = [];
  }
});

// 监听parentContextProps变化
watch(() => props.parentContextProps?.currentScenarioId, (newId) => {
  if (newId && !route.query.simulationSig) {
    loadInstances();
  }
});

// 暴露方法给父组件
defineExpose({
  focus: () => textareaRef.value?.focus(),
  blur: () => textareaRef.value?.blur(),
  getValue: getCurrentText,
  setCursorToEnd,
  forceCleanContent,
  cleanFormat
});

onBeforeUnmount(() => {
  // 清理mention数据
  mentionDataMap.value.clear();
});
</script>

<style>
.mention-input-wrapper {
  position: relative;
}

/* 自定义mention项样式 */
.mention-item {
  display: flex;
  align-items: center;
  padding: 8px 12px;
  cursor: pointer;
  transition: background-color 0.2s ease;
  border-radius: 6px;
  margin: 2px 0;
}

.mention-item:hover {
  background-color: rgba(59, 130, 246, 0.1);
}

/* 无结果提示样式 */
.mention-no-result {
  display: flex;
  flex-direction: column;
  align-items: center;
  justify-content: center;
  padding: 20px;
  text-align: center;
  color: #6b7280;
}

/* 响应式设计 */
@media (max-width: 640px) {
  .mention-item {
    padding: 6px 8px;
  }
  
  .daisy-textarea {
    font-size: 16px; /* 防止iOS缩放 */
  }
  
  /* 在小屏幕上进一步限制标签宽度 */
  .mention-badge,
  .mention-badge-default,
  .mention-badge.daisy-badge,
  .mention-badge.daisy-badge-success,
  .mention-badge.daisy-badge-primary,
  .mention-badge.daisy-badge-warning,
  .mention-badge.daisy-badge-secondary,
  [data-mention-id],
  .mention-input-wrapper [data-mention-id],
  .mention-input-wrapper .mention-badge,
  .mention-input-wrapper .daisy-badge {
    max-width: 100px !important;
  }
}

/* contenteditable placeholder 样式 */
[contenteditable="true"]:empty:before {
  content: attr(data-placeholder);
  color: #9ca3af;
  pointer-events: none;
  display: block;
}

[contenteditable="true"]:focus:empty:before {
  content: attr(data-placeholder);
  color: #9ca3af;
}

/* 增强placeholder显示，处理只包含空白字符的情况 */
[contenteditable="true"]:not(:focus):empty:before,
[contenteditable="true"]:focus:empty:before {
  content: attr(data-placeholder);
  color: #9ca3af;
  pointer-events: none;
  display: block;
}

/* contenteditable 基础样式 */
[contenteditable="true"] {
  line-height: 1.5;
  padding: 0.5rem 0.75rem;
  border-radius: 0.375rem;
  word-wrap: break-word;
  overflow-wrap: break-word;
  /* 重置所有可能的样式继承 */
  font-family: inherit;
  font-size: inherit;
  font-weight: normal;
  font-style: normal;
  text-decoration: none;
  color: inherit;
  background: transparent;
}

[contenteditable="true"]:focus {
  outline: none;
}

/* 防止contenteditable中出现不必要的格式 */
[contenteditable="true"] * {
  /* 强制重置所有子元素的样式 */
  font-family: inherit !important;
  font-size: inherit !important;
  font-weight: inherit !important;
  font-style: inherit !important;
  text-decoration: none !important;
}

[contenteditable="true"] div {
  display: inline;
}

[contenteditable="true"] br {
  white-space: normal;
}

/* 处理只包含br标签的情况 */
[contenteditable="true"]:not(:focus) br:only-child {
  display: none;
}

[contenteditable="true"]:focus br:only-child + *:empty {
  display: none;
}

/* 清除粘贴内容可能带来的样式 */
[contenteditable="true"] span,
[contenteditable="true"] p,
[contenteditable="true"] strong,
[contenteditable="true"] b,
[contenteditable="true"] em,
[contenteditable="true"] i {
  font-weight: inherit !important;
  font-style: inherit !important;
  text-decoration: inherit !important;
  /* color: inherit !important; */
  /* background: transparent !important; */
  display: inline !important;
}

/* mention标签样式 */
.mention-badge {
  display: inline-flex !important;
  align-items: center;
  justify-content: flex-start !important;
  white-space: nowrap !important;
  cursor: pointer;
  user-select: none;
  vertical-align: middle;
  max-width: 165px !important;
  overflow: hidden !important;
  text-overflow: ellipsis !important;
  transition: all 0.2s ease;
  min-width: 0 !important;
  text-align: left !important;
  margin-right: 4px !important;
}

.mention-badge:hover {
  transform: scale(1.02);
  z-index: 10;
}

/* 针对 DaisyUI badge 的特定样式 */
.mention-badge.daisy-badge,
.mention-badge.daisy-badge-success,
.mention-badge.daisy-badge-primary,
.mention-badge.daisy-badge-warning,
.mention-badge.daisy-badge-secondary {
  max-width: 165px !important;
  overflow: hidden !important;
  text-overflow: ellipsis !important;
  white-space: nowrap !important;
  min-width: 0 !important;
  display: inline-flex !important;
  align-items: center !important;
  justify-content: flex-start !important;
  text-align: left !important;
  margin-right: 4px !important;
}

/* 通用规则：所有带有 data-mention-id 的元素 */
[data-mention-id] {
  max-width: 165px !important;
  overflow: hidden !important;
  text-overflow: ellipsis !important;
  white-space: nowrap !important;
  min-width: 0 !important;
  display: inline-flex !important;
  align-items: center !important;
  justify-content: flex-start !important;
  text-align: left !important;
  box-sizing: border-box !important;
  margin-right: 4px !important;
}

/* 强制应用样式，覆盖所有可能的外部样式 */
.mention-input-wrapper [data-mention-id],
.mention-input-wrapper .mention-badge,
.mention-input-wrapper .daisy-badge {
  max-width: 165px !important;
  overflow: hidden !important;
  text-overflow: ellipsis !important;
  white-space: nowrap !important;
  min-width: 0 !important;
  display: inline-flex !important;
  align-items: center !important;
  justify-content: flex-start !important;
  text-align: left !important;
  flex-shrink: 1 !important;
  direction: ltr !important;
  margin-right: 4px !important;
}

/* 确保标签内的文本从左开始显示 */
.mention-input-wrapper [data-mention-id],
.mention-input-wrapper .mention-badge,
.mention-input-wrapper .daisy-badge {
  padding-left: 8px !important;
}

.mention-input-wrapper [data-mention-id] *,
.mention-input-wrapper .mention-badge *,
.mention-input-wrapper .daisy-badge * {
  text-align: left !important;
  direction: ltr !important;
  display: block !important;
  width: 100% !important;
}

/* 确保标签内容不被其他样式覆盖 */
.mention-badge * {
  font-family: inherit !important;
  font-size: inherit !important;
  font-weight: inherit !important;
  font-style: inherit !important;
  text-decoration: none !important;
  overflow: hidden !important;
  text-overflow: ellipsis !important;
  white-space: nowrap !important;
  max-width: 100% !important;
  min-width: 0 !important;
  text-align: left !important;
  direction: ltr !important;
}

/* 默认标签 - 灰色 (当没有daisy-ui类时使用) */
.mention-badge-default {
  background-color: #f3f4f6 !important;
  color: #374151 !important;
  border: 1px solid #d1d5db !important;
  padding: 2px 6px !important;
  border-radius: 4px !important;
  font-size: 0.875rem !important;
  font-weight: 500 !important;
  max-width: 165px !important;
  overflow: hidden !important;
  text-overflow: ellipsis !important;
  white-space: nowrap !important;
  transition: all 0.2s ease;
  display: inline-flex !important;
  align-items: center !important;
  justify-content: flex-start !important;
  text-align: left !important;
  min-width: 0 !important;
  margin-right: 4px !important;
}

.mention-badge-default:hover {
  background-color: #e5e7eb !important;
  transform: scale(1.02);
  z-index: 10;
}

/* vue-mention 下拉框自定义样式 */
:deep(.v-popper__popper) {
  background: white;
  border-radius: 8px;
  box-shadow: 0 4px 6px -1px rgba(0, 0, 0, 0.1), 0 2px 4px -1px rgba(0, 0, 0, 0.06);
  border: 1px solid #e5e7eb;
  max-height: 200px;
  overflow-y: auto;
  z-index: 1000;
}

:deep(.v-popper__popper .v-popper__wrapper) {
  padding: 4px;
}

/* 自定义滚动条 */
:deep(.v-popper__popper)::-webkit-scrollbar {
  width: 6px;
}

:deep(.v-popper__popper)::-webkit-scrollbar-track {
  background: transparent;
}

:deep(.v-popper__popper)::-webkit-scrollbar-thumb {
  background-color: rgba(0, 0, 0, 0.2);
  border-radius: 3px;
}

:deep(.v-popper__popper)::-webkit-scrollbar-thumb:hover {
  background-color: rgba(0, 0, 0, 0.3);
}
</style> 