<template>
  <div class="w-48 bg-white border-r border-gray-200 flex flex-col h-full chat-nav-container min-w-0">
    <!-- 顶部标题 -->
    <div class="p-4 border-b border-gray-200 flex-shrink-0">
      <div class="font-bold text-lg pb-2 flex items-center justify-between">
        <div class="flex items-center min-w-0">
          <i class="fas fa-comments mr-2 text-blue-600 flex-shrink-0"></i>
          <span class="truncate">{{ conversNameValue }}</span>
        </div>
        <!-- 收回按钮 -->
        <button @click="collapseNavigation" class="daisy-btn daisy-btn-sm daisy-btn-ghost flex-shrink-0"
                title="收起历史会话记录列表">
          <svg t="1753234400628" class="icon" viewBox="0 0 1024 1024" version="1.1" xmlns="http://www.w3.org/2000/svg" p-id="8337" width="14" height="14"><path d="M849.92 981.333333H175.658667A132.736 132.736 0 0 1 42.666667 848.597333V175.36A132.736 132.736 0 0 1 175.658667 42.666667H849.92C921.898667 42.666667 981.333333 102.016 981.333333 175.402667v673.152C981.333333 922.026667 921.898667 981.333333 849.92 981.333333zM175.658667 136.362667a38.698667 38.698667 0 0 0-39.125334 39.04v673.152c0 21.888 17.194667 39.082667 39.125334 39.082666H849.92a38.698667 38.698667 0 0 0 39.125333-39.04V175.36c-1.578667-21.845333-18.773333-39.04-39.125333-39.04H175.658667z" fill="#2c2c2c" p-id="8338"></path><path d="M374.314667 957.866667a46.08 46.08 0 0 1-46.933334-46.805334V111.36a46.08 46.08 0 0 1 46.933334-46.890667c26.624 0 46.933333 20.309333 46.933333 46.890667v799.658667a46.08 46.08 0 0 1-46.933333 46.848z" fill="#2c2c2c" p-id="8339"></path></svg>
          <!-- <i class="fas fa-chevron-left"></i> -->
        </button>
      </div>
      <button @click="startNewChat" class="daisy-btn daisy-btn-primary w-full flex-shrink-0">
        <i class="fas fa-plus"></i> 
        <span class="ml-1">开启新对话</span>
      </button>
    </div>

    <!-- 导航列表 -->
    <div class="overflow-y-auto flex-1 min-w-0">
      <!-- 动态渲染导航列表 -->
      <div v-for="item in conversationList" :key="item.category" class="px-4 py-2">
        <div class="text-xs text-gray-500 font-medium mb-1 truncate" v-if="item.conversations.length > 0">{{ item.category }}</div>
        <div v-if="Array.isArray(item.conversations) && item.conversations.length > 0">
          <div v-for="conversation in item.conversations" 
               :key="conversation.conversationId" 
               class="py-2 px-2 text-sm hover:bg-primary/80 cursor-pointer rounded-lg group mt-2 min-w-0"
               :class="{'bg-primary text-primary-content': internalSelectedId === conversation.conversationId}"
               @click="selectNavItem(conversation.name, conversation.conversationId)">
            <div class="flex justify-between items-center min-w-0">
              <div v-if="isRenaming && renamingChatMap[conversation.conversationId]" class="flex-1 min-w-0">
                <input 
                  type="text" 
                  v-model="newChatName" 
                  class="w-full px-2 py-1 text-sm border border-blue-300 rounded min-w-0"
                  @blur="saveNewChatName"
                  @keyup.enter="saveNewChatName"
                  ref="renameInput"
                  placeholder="输入新名称"
                >
              </div>
              <span v-else class="truncate flex-1 min-w-0" :title="chatNameMap[conversation.conversationId] || conversation.name">{{ chatNameMap[conversation.conversationId] || conversation.name }}</span>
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

    <!-- 添加确认删除对话框 -->
    <dialog id="delete_chat_modal_nav" class="daisy-modal">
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
  </div>
</template>

<script setup>
import { ref, computed, nextTick, onMounted, watch } from 'vue';
import { message } from "ant-design-vue";
import { getAllConversation, deleteConversation, saveConversation, rename } from '../../utils/cesium';

// Props 定义
const props = defineProps({
  botId: {
    type: String,
    default: window.AI_BOT_ID_1
  },
  conversName: {
    type: String,
    default: '想定规划助手'
  },
  selectedConversationId: {
    type: String,
    default: ''
  }
});
let conversNameValue = props.conversName;
// Emits 定义
const emits = defineEmits(['selectConversation', 'newChat', 'collapseNavigation']);

// 状态变量
const conversationList = ref([]);
const chatNameMap = ref({});
const isRenaming = ref(false);
const renamingChatMap = ref({});
const newChatName = ref('');
const renameInput = ref(null);
const showMenuFor = ref('');
const chatToDelete = ref(null);

// 内部选中的会话ID，用于本地状态管理
const internalSelectedId = ref(props.selectedConversationId || '');

// 计算属性：会话列表是否为空
const isConversationListEmpty = computed(() => {
  if (!conversationList.value) return true;
  
  if (!Array.isArray(conversationList.value) || conversationList.value.length === 0) return true;
  
  return !conversationList.value.some(item => 
    item.conversations && Array.isArray(item.conversations) && item.conversations.length > 0
  );
});

// 获取所有会话列表
const getAllConversationList = async () => {
  try {
    const res = await getAllConversation({
      botId: props.botId
    });
    
    if (res.code === 200) {
      conversationList.value = Object.entries(res.data || {})
        .map(([key, value]) => ({
          category: key,
          conversations: value
        }));
    } else {
      message.error(res.message);
    }
  } catch (error) {
    console.error('获取会话列表失败:', error);
    message.error('获取会话列表失败');
  }
};

// 选择导航项
const selectNavItem = async (title, conversationId) => {
  internalSelectedId.value = conversationId;
  showMenuFor.value = '';
  
  // 通知父组件选择了会话
  emits('selectConversation', { title, conversationId });
};

// 切换弹出菜单
const toggleMenu = (conversationId) => {
  if (showMenuFor.value === conversationId) {
    showMenuFor.value = '';
  } else {
    showMenuFor.value = conversationId;
  }
};

// 重命名会话
const renameChat = (conversationId, chatName) => {
  Object.keys(renamingChatMap.value).forEach(key => {
    renamingChatMap.value[key] = false;
  });
  
  renamingChatMap.value[conversationId] = true;
  newChatName.value = chatNameMap.value[conversationId] || chatName;
  isRenaming.value = true;
  showMenuFor.value = '';
  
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
      conversationId: internalSelectedId.value,
      newName: newChatName.value.trim()
    });
    
    if (res.code === 200) {
      chatNameMap.value[internalSelectedId.value] = newChatName.value.trim();
      message.success('重命名成功');
    } else {
      message.error(res.message);
    }
  }
  isRenaming.value = false;
  renamingChatMap.value[internalSelectedId.value] = false;
};

// 删除会话
const deleteChat = (chat) => {
  chatToDelete.value = chat;
  document.getElementById('delete_chat_modal_nav').showModal();
};

// 确认删除会话
const confirmDeleteChat = async () => {
  if (!chatToDelete.value) return;
  
  try {
    const res = await deleteConversation({
      conversationId: chatToDelete.value.conversationId
    });
    
    if (res.code === 200) {
      if (chatNameMap.value[chatToDelete.value.conversationId]) {
        delete chatNameMap.value[chatToDelete.value.conversationId];
      }
      
      if (internalSelectedId.value === chatToDelete.value.conversationId) {
        internalSelectedId.value = '';
        emits('selectConversation', { title: '', conversationId: '' });
      }
      
      await getAllConversationList();
      message.success('删除成功');
    } else {
      message.error(res.message || '删除失败');
    }
  } catch (error) {
    console.error('删除会话出错:', error);
    message.error('删除会话时发生错误');
  } finally {
    chatToDelete.value = null;
    showMenuFor.value = '';
  }
};

// 开始新对话
const startNewChat = async () => {
  try {
    message.loading({ content: '创建新会话...', key: 'createChat' });
    
    const res = await saveConversation({
      botId: props.botId
    });
    
    if (res.code === 200) {
      message.success({ content: '创建成功', key: 'createChat', duration: 1 });
      
      const newConversationId = res.data.conversationId;
      await getAllConversationList();
      
      // 通知父组件创建了新会话
      emits('newChat', { conversationId: newConversationId });
      
      // 自动选择新创建的会话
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
      
      if (newConversation) {
        await selectNavItem(newConversation.name, newConversation.conversationId);
      }
    } else {
      message.error({ content: res.message || '创建失败', key: 'createChat' });
    }
  } catch (error) {
    console.error('创建新会话失败:', error);
    message.error({ content: '创建新会话出错', key: 'createChat' });
  }
};

// 关闭所有弹出菜单
const closeAllMenus = () => {
  showMenuFor.value = '';
};

// 收回导航栏
const collapseNavigation = () => {
  emits('collapseNavigation');
};

// 暴露方法给父组件使用
defineExpose({
  getAllConversationList,
  closeAllMenus,
  selectNavItem,
  conversationList
});

// 监听父组件传入的选中会话ID
watch(
  () => props.selectedConversationId,
  (newSelectedId) => {
    if (newSelectedId !== internalSelectedId.value) {
      internalSelectedId.value = newSelectedId;
    }
  },
  { immediate: true }
);

// 组件挂载
onMounted(() => {
  getAllConversationList();
  
  // 点击其他区域关闭弹出菜单
  document.addEventListener('click', closeAllMenus);
});
</script>

<style scoped lang="scss">
.chat-nav-container {
  background: linear-gradient(135deg, #f8fafc 0%, #f1f5f9 100%);
  border-right: 1px solid #e2e8f0;
  width: 12rem; /* 固定宽度，确保与父组件的宽度设置一致 */
  transition: opacity 0.3s ease-in-out;
}

.menu-trigger-container {
  position: relative;
  right: 0px;
  opacity: 0;
  color: #fff;
  transition: opacity 0.2s ease;
  flex-shrink: 0;
}

.group:hover .menu-trigger-container {
  opacity: 1;
}

.menu-container {
  position: relative;
  right: 0px;
  flex-shrink: 0;
}

.menu-trigger {
  color: #fff;
  background: transparent;
  border: none;
  cursor: pointer;
  border-radius: 4px;
  padding: 4px;
  transition: background-color 0.2s ease;
  flex-shrink: 0;
}

.menu-trigger:hover {
  background-color: rgba(0, 0, 0, 0.1);
}

.popup-menu {
  position: absolute;
  right: -20px;
  top: 20px;
  background: white;
  border-radius: 6px;
  box-shadow: 0 4px 12px rgba(0, 0, 0, 0.15);
  width: 100px;
  z-index: 10;
  overflow: hidden;
  border: 1px solid #e2e8f0;
}

.menu-item {
  display: flex;
  align-items: center;
  padding: 8px 12px;
  font-size: 0.875rem;
  color: #374151;
  cursor: pointer;
  transition: background-color 0.2s ease;
  white-space: nowrap;
}

.menu-item:hover {
  background-color: #f3f4f6;
}

.menu-item.text-red-500:hover {
  background-color: #fef2f2;
}

// 会话项样式优化
.py-2.px-2.text-sm.hover\:bg-primary\/80.cursor-pointer.rounded-lg.group.mt-2 {
  transition: all 0.2s ease;
  border: 1px solid transparent;
}

.py-2.px-2.text-sm.hover\:bg-primary\/80.cursor-pointer.rounded-lg.group.mt-2:hover {
  border-color: #ddd6fe;
  box-shadow: 0 2px 4px rgba(0, 0, 0, 0.1);
}

/* 确保所有文本都能正确截断 */
.truncate {
  overflow: hidden;
  text-overflow: ellipsis;
  white-space: nowrap;
}

/* 响应式布局优化 */
.min-w-0 {
  min-width: 0;
}
</style> 