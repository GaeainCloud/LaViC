<template>
  <div class="w-full h-full bg-white" style="height: 100vh;overflow-y: auto;">
    <div class="container mx-auto px-4 py-8">
      <!-- 欢迎语区域 -->
      <div class="text-center my-8">
        <h1 class="text-2xl font-bold text-gray-800">你好，请输入想要构建的想定。</h1>
      </div>
      
      <!-- 输入区域 -->
      <div class="max-w-4xl mx-auto mb-8">
        <div class="daisy-card bg-white shadow-lg overflow-hidden border border-gray-100">
          <div class="daisy-card-body p-4">
            <textarea 
              v-model="userInput" 
              class="daisy-textarea daisy-textarea-bordered w-full h-32 text-gray-700 rounded-lg" 
              placeholder="给LaViC一个任务..."></textarea>
            
            <div class="flex justify-between items-center">
              <div>
                <a-upload :multiple="true" :file-list="fileList" :customRequest="handleUpladFile">
                  <button title="上传文件" class="daisy-btn daisy-btn-outline daisy-btn-sm">
                    <i class="fa-solid fa-paperclip"></i>
                  </button>
                </a-upload>
              </div>
              <button class="daisy-btn daisy-btn-primary daisy-btn-sm" :disabled="!userInput" @click="submitTask">
                发送
              </button>
            </div>
          </div>
        </div>
      </div>
      
      <!-- 快捷按钮区域 -->
      <div class="flex flex-wrap justify-center gap-3 mb-10">
        <button 
          v-for="(task, index) in quickTasks" 
          :key="index"
          class="daisy-btn daisy-btn-sm md:daisy-btn-md daisy-btn-outline bg-gray-100 hover:bg-gray-200 text-gray-800 rounded-full btn-hover"
          @click="setTask(task)">
          {{ task }}
        </button>
      </div>
      
      <!-- 标签栏 -->
      <div class="justify-center mb-6 flex w-full">
        <button 
          v-for="(tab, index) in tabs" 
          :key="index" 
          class="ml-2"
          :class="['daisy-btn daisy-btn-outline', activeTab === tab ? 'daisy-btn-primary' : 'text-gray-700']"
          @click="setActiveTab(tab)">
          {{ tab }}
        </button>
      </div>
      
      <!-- 内容卡片区域 -->
      <div class="grid grid-cols-1 md:grid-cols-2 lg:grid-cols-4 gap-6">
        <div 
          v-for="(card, index) in filteredCards" 
          :key="index" 
          class="daisy-card card-hover bg-white shadow-md border border-gray-200 overflow-hidden">
          <figure class="px-4 pt-4">
            <img 
              :src="card.image" 
              :alt="card.title" 
              class="rounded-lg h-48 w-full object-cover">
          </figure>
          <div class="daisy-card-body p-4">
            <h2 class="daisy-card-title text-lg font-bold text-gray-800">{{ card.title }}</h2>
            <p class="text-gray-600 text-sm">{{ card.description }}</p>
            <div class="daisy-card-actions justify-end mt-3">
              <button class="daisy-btn daisy-btn-sm daisy-btn-primary" @click="handleView(card)">查看</button>
            </div>
          </div>
        </div>
      </div>
    </div>
  </div>
</template>

<script setup>
import { ref, computed } from 'vue';
import { useRouter } from 'vue-router';
// import { message } from 'ant-design-vue';
import { saveConversation } from '../../utils/cesium';

const router = useRouter();
const userInput = ref('');
const activeTab = ref('推荐');
const fileList = ref([]);

// 快捷任务
const quickTasks = ref([
  '生成防空反导的想定',
  '生成森林灭火的想定',
  '生成空战拦截的想定'
]);

// 标签列表
const tabs = ref(['推荐', '精选', '军事', '低空', '民航', '通用']);

// 卡片数据
const cards = ref([
  {
    title: '防空反导想定',
    description: '模拟防空反导系统在复杂环境下的作战能力和战术协同',
    image: 'https://cdn.pixabay.com/photo/2016/11/11/08/49/f-16-1816071_1280.jpg',
    category: ['推荐', '军事']
  },
  {
    title: '空战拦截任务',
    description: '模拟空战拦截任务的全流程，包括发现、跟踪、识别和拦截',
    image: 'https://cdn.pixabay.com/photo/2024/04/15/09/55/ai-generated-8697482_640.jpg',
    category: ['推荐', '军事', '低空']
  }
]);

// 根据当前标签过滤卡片
const filteredCards = computed(() => {
  return cards.value.filter(card => card.category.includes(activeTab.value));
});

//上传文件时触发
const handleUpladFile = (file) => {
  // 将文件添加到fileList
  fileList.value.push({
    uid: file.file.uid,
    name: file.file.name,
    type: file.file.type,
    file: file.file,
    size: file.file.size,
    url: URL.createObjectURL(file.file)
  });
}

// 设置当前标签
const setActiveTab = (tab) => {
  activeTab.value = tab;
};

// 设置快捷任务到输入框
const setTask = (task) => {
  userInput.value = task;
};

// 提交任务
const submitTask = async () => {
  if (userInput.value.trim()) {
    // 收集上传的文件
    const attachments = fileList.value.map((file, index) => {
      // 为每个文件生成唯一ID
      const fileId = Date.now() + '_' + index;
      // 将文件对象存储到sessionStorage（需要将File对象转换为可序列化的形式）
      const fileForStorage = {
        name: file.name,
        type: file.file.type,
        lastModified: file.file.lastModified,
        size: file.file.size,
        // 其他需要的元数据
      };
      sessionStorage.setItem('file_' + fileId, JSON.stringify(fileForStorage));
      
      // 将实际的File对象存储在一个特殊的存储区域
      if (!window._fileStorage) window._fileStorage = {};
      window._fileStorage[fileId] = file.file;
      
      return {
        id: fileId,
        name: file.name,
        url: file.url,
        type: getFileType(file.name)
      };
    });
    // 调用创建会话API
    const res = await saveConversation({
      botId: window.AI_BOT_ID_1
    });

    router.push({
      name: 'scenarioCaseDetails',
      params: { id: 'new' },
      query: { 
        message: userInput.value,
        time: new Date().toLocaleTimeString('zh-CN', { hour: '2-digit', minute: '2-digit' }),
        attachments: attachments.length ? JSON.stringify(attachments) : null,
        conversationId: res.data.conversationId
      }
    });
    userInput.value = '';
    fileList.value = [];
  }
};

// 根据文件名获取文件类型
const getFileType = (fileName) => {
  const extension = fileName.split('.').pop().toLowerCase();
  const imageExts = ['jpg', 'jpeg', 'png', 'gif', 'bmp', 'webp'];
  const documentExts = ['doc', 'docx', 'pdf', 'txt', 'rtf'];
  const spreadsheetExts = ['xls', 'xlsx', 'csv'];
  
  if (imageExts.includes(extension)) return 'image';
  if (documentExts.includes(extension)) return 'document';
  if (spreadsheetExts.includes(extension)) return 'spreadsheet';
  return 'default';
};

// 查看详情
const handleView = (card) => {
  router.push({
    name: 'scenarioCaseDetails',
    params: { id: card.id }
  });
};
</script>

<style>
</style>