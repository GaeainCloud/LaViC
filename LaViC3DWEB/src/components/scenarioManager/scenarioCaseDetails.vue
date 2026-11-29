<template>
  <transition name="fade-slide" mode="out-in">
    <router-view v-if="route.query.page === '2'"></router-view>
    <div v-else class="chat-container bg-white min-h-screen scenario_list_operationCaseDetails flex">
    <!-- 左侧历史记录导航 -->
    <!-- <div class="nav-sidebar border-r border-gray-200 flex-shrink-0 overflow-hidden"
         :class="{ 'nav-collapsed': !isNavExpanded, 'nav-expanded': isNavExpanded }">
      <ChatHistoryNavigation 
        :botId="botId"
        :conversName="''"
        :selectedConversationId="selectedConversationId"
        @selectConversation="handleSelectConversation"
        @collapseNavigation="toggleNavigation"
        @newChat="handleNewChat"
        ref="historyNavRef"
      />
    </div> -->
    
    <!-- 右侧主内容区域 -->
    <div class="flex flex-col flex-1">
      <!-- 顶部控制栏 -->
      <!-- <div v-if="!isNavExpanded" class="px-4 py-3 border-b border-gray-200 flex justify-between items-center bg-white">
        <div class="flex items-center">
          <button @click="toggleNavigation" 
                  class="daisy-btn daisy-btn-sm daisy-btn-ghost mr-3" 
                  title="展开历史会话记录列表">
          <svg t="1753234400628" class="icon" viewBox="0 0 1024 1024" version="1.1" xmlns="http://www.w3.org/2000/svg" p-id="8337" width="14" height="14"><path d="M849.92 981.333333H175.658667A132.736 132.736 0 0 1 42.666667 848.597333V175.36A132.736 132.736 0 0 1 175.658667 42.666667H849.92C921.898667 42.666667 981.333333 102.016 981.333333 175.402667v673.152C981.333333 922.026667 921.898667 981.333333 849.92 981.333333zM175.658667 136.362667a38.698667 38.698667 0 0 0-39.125334 39.04v673.152c0 21.888 17.194667 39.082667 39.125334 39.082666H849.92a38.698667 38.698667 0 0 0 39.125333-39.04V175.36c-1.578667-21.845333-18.773333-39.04-39.125333-39.04H175.658667z" fill="#2c2c2c" p-id="8338"></path><path d="M374.314667 957.866667a46.08 46.08 0 0 1-46.933334-46.805334V111.36a46.08 46.08 0 0 1 46.933334-46.890667c26.624 0 46.933333 20.309333 46.933333 46.890667v799.658667a46.08 46.08 0 0 1-46.933333 46.848z" fill="#2c2c2c" p-id="8339"></path></svg>
          </button>
        </div>
      </div> -->
      
      <!-- 主聊天内容区域 -->
      <div class="flex-1 overflow-auto">
        <div class="flex justify-center p-6 bg-gradient-to-b from-base-200/50 to-transparent">
          <div class="max-w-6xl w-full px-4 py-8">
            <!-- 欢迎语区域 -->
            <div class="relative overflow-hidden rounded-2xl border border-base-300 bg-gradient-to-r from-primary/10 via-success/10 to-secondary/10 shadow-sm mb-10">
              <div class="p-8 text-center">
                <h1 class="text-3xl font-bold text-base-content mb-2">你好, {{ userName || 'GAEA'}}</h1>
                <p class="text-base-content/70">我可以帮助您构建想定、模型设计、仿真运行和文档查询</p>
                <div class="flex flex-wrap justify-center gap-2 mt-4">
                  <button
                    v-for="(s, i) in quickSuggestions"
                    :key="i"
                    @click="applySuggestion(s)"
                    class="daisy-btn daisy-btn-xs md:daisy-btn-sm rounded-full px-3 md:px-4 bg-white/80 text-base-content border border-base-300 shadow-sm hover:shadow-md hover:bg-primary hover:text-primary-content transition-all duration-200 focus:outline-none focus:ring-2 focus:ring-primary/40 hover:-translate-y-0.5">
                    <i class="fa-solid fa-magic opacity-70 mr-1"></i>
                    <span>{{ s }}</span>
                  </button>
                </div>
              </div>
              <svg class="absolute -top-10 -right-10 w-56 h-56 opacity-20" viewBox="0 0 200 200" xmlns="http://www.w3.org/2000/svg">
                <circle cx="100" cy="100" r="90" fill="none" stroke="currentColor" stroke-width="4" />
              </svg>
            </div>
            
            <!-- 文件显示区域 -->
            <div v-if="uploadedFiles.length > 0" class="mb-6">
              <div class="grid grid-cols-1 md:grid-cols-2 lg:grid-cols-3 gap-4">
                <div 
                  v-for="(file, index) in uploadedFiles" 
                  :key="index"
                  class="daisy-card daisy-card-border bg-base-100 shadow-md hover:shadow-lg transition-shadow ring-1 ring-base-300/50">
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
                      <button 
                        @click="removeFile(index)"
                        class="daisy-btn daisy-btn-ghost daisy-btn-xs">
                        <i class="fa-solid fa-times"></i>
                      </button>
                    </div>
                  </div>
                </div>
              </div>
            </div>
            
            <!-- 输入区域 -->
            <div class="mb-8">
              <div class="daisy-card bg-base-100/90 shadow-lg border border-base-300/60 backdrop-blur-sm">
                <div class="daisy-card-body p-3 border border-base-300/60 rounded-xl focus-within:ring-2 focus-within:ring-primary/30">
                  <!-- 功能标签显示区域 -->
                  <div v-if="selectedFunction" class="flex items-center">
                    <div 
                      class="daisy-badge daisy-badge-outline daisy-badge-primary relative group inline-flex items-center gap-2"
                      @mouseenter="showDeleteIcon = true"
                      @mouseleave="showDeleteIcon = false">
                      <i :class="selectedFunction.icon"></i>
                      <span>{{ selectedFunction.name }}</span>
                      <button 
                        v-if="showDeleteIcon"
                        @click="clearSelectedFunction"
                        class="w-4 h-4 rounded-full border border-primary flex items-center justify-center transition-all cursor-pointer">
                        <i class="fa-solid fa-times text-xs"></i>
                      </button>
                    </div>
                  </div>

                  <MentionInput
                    ref="mentionInputRef"
                    v-model="userInput"
                    :mention-config="mentionConfig"
                    :parent-context-props="{ currentScenarioId: route.query.simulationSig }"
                    :placeholder="defaultPlaceholder"
                    @mention-selected="handleMentionCompletion"
                    @keydown="handleKeyDown"
                    class="w-full resize-none outline-none bg-transparent" />
                  
                  <div class="daisy-card-actions justify-between">
                    <div class="flex items-center space-x-2">
                      <input 
                        ref="fileInput"
                        type="file"
                        accept=".txt,.pdf,.doc,.docx,.md,.json,.html"
                        multiple 
                        @change="handleFileSelect"
                        class="hidden" />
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
                          <button 
                            @click="$refs.fileInput.click()"
                            class="daisy-btn daisy-btn-ghost daisy-btn-sm daisy-btn-square">
                            <i class="fa-solid fa-paperclip "></i>
                          </button>
                        </div>
                    </div>
                    
                    <div class="flex items-center gap-4">
                      <span class="text-xs text-base-content/60 hidden md:inline">Enter 发送 · Shift+Enter 换行</span>
                      <button 
                        @click="submitMessage"
                        :disabled="!canSubmit"
                        class="daisy-btn daisy-btn-primary daisy-btn-sm">
                        发送
                      </button>
                    </div>
                  </div>
                </div>
              </div>
            </div>
            
            <!-- 功能按钮区域 - 只在未选择功能时显示 -->
            <div v-if="!selectedFunction" class="mb-8">
              <div class="bg-base-100/80 rounded-xl p-4 border border-base-300/50 shadow-sm">
                <div class="grid grid-cols-2 sm:grid-cols-3 lg:grid-cols-4 xl:grid-cols-5 gap-3 md:gap-4">
                  <button 
                    v-for="(func, index) in functionButtons" 
                    :key="index"
                    @click="selectFunction(func)"
                    class="daisy-btn daisy-btn-outline daisy-btn-sm md:daisy-btn-md bg-base-100 border-base-300 hover:bg-primary hover:text-primary-content transition-all">
                    <i :class="func.icon + ' text-sm'"></i>
                    <span>{{ func.name }}</span>
                  </button>
                </div>
              </div>
            </div>

          </div>
        </div>
        
        <!-- 选中功能后显示的内容卡片区域 - 独立的更宽容器 -->
        <div v-if="selectedFunction" class="w-full px-4 py-4">
          <div class="max-w-7xl mx-auto">
            <div class="mb-6 text-center">
              <div class="inline-flex items-center gap-2 mb-2">
                <span class="daisy-badge daisy-badge-outline daisy-badge-primary">{{ selectedFunction.name }}</span>
                <i :class="selectedFunction.icon + ' text-primary'" />
              </div>
              <h2 class="text-2xl font-bold text-base-content mb-2">{{ selectedFunction.name }}助手</h2>
              <p class="text-base-content/70">{{ selectedFunction.fullDescription }}</p>
            </div>
            
            <!-- 示例卡片区域 -->
            <div class="grid grid-cols-1 md:grid-cols-2 lg:grid-cols-3 xl:grid-cols-4 gap-6 md:gap-8">
              <div 
                v-for="(example, index) in currentExamples" 
                :key="index"
                @click="setExample(example)"
                class="relative daisy-card bg-base-100 border border-base-300 shadow-sm hover:shadow-lg cursor-pointer overflow-hidden group example-card rounded-xl">
                
                <!-- 项目封面图 -->
                <figure class="example-card__figure aspect-video overflow-hidden relative">
                  <img 
                    :src="example.imgUrl" 
                    :alt="example.title"
                    class="example-card__image w-full h-full object-cover">
                  <!-- 扫光高亮效果：替换原黑蒙层 -->
                  <div class="sheen opacity-0"></div>
                </figure>
                
                <!-- 项目信息 -->
                <div class="daisy-card-body p-4">
                  <!-- 项目标题 -->
                  <h3 class="daisy-card-title text-sm line-clamp-1">{{ example.title }}</h3>
                  
                  <!-- 项目描述 -->
                  <p class="text-xs text-base-content/70 line-clamp-2 leading-relaxed">{{ example.text }}</p>
                </div>
              </div>
            </div>
          </div>
        </div>
      </div>
    </div>
    </div>
  </transition>
</template>

<script setup>
import { ref, computed, onMounted, watch } from 'vue';
import { useStore } from 'vuex';
import { useRoute,useRouter } from 'vue-router';
import { message } from 'ant-design-vue';
import MentionInput from '../Common/MentionInput.vue';
import ChatHistoryNavigation from './ChatHistoryNavigation.vue';
import { getAllSysOfSysStep,getAllAgent,saveConversation,selectSim  } from '../../utils/cesium.js';

const store = useStore();
const route = useRoute();
const router = useRouter();

// 响应式数据
const userInput = ref('');
const uploadedFiles = ref([]);
const showDeleteIcon = ref(false);
// 快捷建议数据（场景相关）
const quickSuggestions = ref([
  '飞行器巡航的想定',
  '无人驾驶货运小车想定'
]);


// 历史记录导航相关
const historyNavRef = ref(null);
const mentionInputRef = ref(null);
const selectedConversationId = ref('');
const allChats = ref({});
const isNavExpanded = ref(true);
const botId = ref(window.AI_BOT_ID_1 || '');
let userName = ref(sessionStorage.getItem('userName') || 'GAEA');
const conversName = ref('AI');
// 切换左侧导航展开/收回
const toggleNavigation = () => {
  isNavExpanded.value = !isNavExpanded.value;
};

// 文件上传配置
const FILE_CONFIG = {
  maxFiles: 1,
  maxSizeBytes: 10 * 1024 * 1024, // 10MB
  allowedTypes: ['.txt', '.pdf', '.doc', '.docx', '.md', '.json', '.html']
};

// 功能按钮配置
const functionButtons = ref([
  // {
  //   name: '模型',
  //   description: 'AI建模助手',
  //   fullDescription: '帮助您创建和管理仿真模型，包括实体建模、行为定义、参数配置等',
  //   icon: 'fa-solid fa-cogs',
  //   color: '#3b82f6',
  //   bgColor: 'bg-primary/20',
  //   type: 'lavicagent_list_operation'
  // },
  {
    name: '想定',
    description: 'AI想定生成',
    fullDescription: '协助您构建想定，包括场景设置、实体部署、任务规划等',
    icon: 'fa-solid fa-project-diagram',
    color: '#10b981',
    bgColor: 'bg-success/20',
    type: 'scenario_list_operation'
  },
  // {
  //   name: '运行',
  //   description: 'AI运行控制',
  //   fullDescription: '指导您进行仿真实验，包括参数设置、执行控制、结果分析等',
  //   icon: 'fa-solid fa-play-circle',
  //   color: '#f59e0b',
  //   bgColor: 'bg-warning/20',
  //   type: 'execution'
  // },
  // {
  //   name: '文档',
  //   description: 'AI帮助文档',
  //   fullDescription: '提供系统使用说明、最佳实践、故障排除等文档支持',
  //   icon: 'fa-solid fa-book',
  //   color: '#8b5cf6',
  //   bgColor: 'bg-secondary/20',
  //   type: 'documentation'
  // }
]);

// 默认选中想定功能
const selectedFunction = ref(functionButtons.value.find(func => func.type === 'scenario_list_operation'));


// 不同功能的示例配置
const examplesByFunction = ref({
  lavicagent_list_operation: [],
  scenario_list_operation: [],
  execution: [],
  documentation: []
});

// 默认placeholder文本
const defaultPlaceholder = '请帮我构建一个想定：在北京大兴国际机场的某一个停机坪，部署6台无人驾驶货运小车进行货物自动运输。小车自动运输路线有十字路口。机场内设有两座专用充电站。小车在执行运输任务途中，途经充电站时自动进行充电，以保障连续作业能力。';

// 计算属性
const canSubmit = computed(() => {
  // 如果有输入内容或上传文件，可以提交
  if (userInput.value.trim().length > 0 || uploadedFiles.value.length > 0) {
    return true;
  }
  // 如果没有输入内容但有默认placeholder，也可以提交
  return selectedFunction.value && defaultPlaceholder.length > 0;
});

const currentExamples = computed(() => {
  if (selectedFunction.value) {
    return examplesByFunction.value[selectedFunction.value.type] || [];
  }
  return [];
});

// MentionInput 配置
const mentionConfig = ref({
  triggerChar: '@',
  menuPlacement: 'bottom-start',
  allowMentions: true
});

onMounted(() => {
  // 首先检查是否需要恢复缓存
  const cache = store.getters.getScenarioCaseDetailsCache;
  const shouldRestoreCache = cache && 
    cache.lastUpdateTime && 
    (Date.now() - new Date(cache.lastUpdateTime).getTime()) < 5 * 60 * 1000; // 5分钟内有效

  if (shouldRestoreCache) {
    console.log('恢复scenarioCaseDetails缓存状态:', cache);
    
    // 恢复AI输入框内容
    if (cache.userInput !== undefined) {
      userInput.value = cache.userInput;
    }
    
    // 恢复上传的文件
    if (cache.uploadedFiles && Array.isArray(cache.uploadedFiles)) {
      uploadedFiles.value = cache.uploadedFiles;
    }
    
    // 恢复选中的功能
    if (cache.selectedFunction) {
      const foundFunction = functionButtons.value.find(func => func.type === cache.selectedFunction);
      if (foundFunction) {
        selectedFunction.value = foundFunction;
      }
    }
  }

  getScenarioCaseList();
  getAgentList();
  
  // 检查是否从详情页返回，如果是则清除选中状态
  if (route.query.clearSelection) {
    selectedConversationId.value = '';
    
    // 如果历史导航组件已加载，也清除其选中状态
    if (historyNavRef.value && historyNavRef.value.clearSelection) {
      historyNavRef.value.clearSelection();
    }
    
    // 清除路由参数，避免刷新页面时重复触发
    router.replace({
      path: route.path,
      query: Object.fromEntries(
        Object.entries(route.query).filter(([key]) => key !== 'clearSelection')
      )
    });
  }
})

//获取到所有仿真模型
const getAgentList = async () => {
  await getAllAgent({
    pageNum: 1,
    pageSize: 9999,
    findUserId: window.boxAdminUserId,
  }).then(res => {
    if (res.code === 200) {
      let data = res.data.content
      for (let i = 0; i < data.length; i++) {
        let imgUrl = '';
        if(data[i].model) {
          imgUrl = data[i].model.thumbnail.url;
        }else {
          imgUrl = data[i].modelUrlSymbols[0].thumbnail;
        }
        examplesByFunction.value['lavicagent_list_operation'].push({
          title: data[i].agentName,
          text: data[i].agentDesc,
          imgUrl: imgUrl,
          id: data[i].agentKey,
          ...data[i]
        })
      }
    }
  })
}

//获取到想定案例列表
const getScenarioCaseList = async () => {
  examplesByFunction.value['scenario_list_operation'] = []
  await getAllSysOfSysStep({
    order: 'desc',
    pageNum: 1,
    pageSize: 9999,
    simulationTag: 1,
    findUserId: window.boxAdminUserId,
    status: ''
  }).then(res => {
    if (res.code === 200) {
      let data = res.data.content
      for (let i = 0; i < data.length; i++) {
        examplesByFunction.value['scenario_list_operation'].push({
          title: data[i].simulationName,
          text: data[i].simulationNote,
          imgUrl: data[i].iconUrl || '/img/sim.jpg',
          id: data[i].simulationSig,
          ...data[i]
        })
      }
    } else {
      message.error(res.message || '加载数据失败')
    }
  })
}


// 方法
const handleKeyDown = (event) => {
  if (event.key === 'Enter' && !event.shiftKey) {
    event.preventDefault();
    if (canSubmit.value) {
      submitMessage();
    }
  }
};

//上传文件时的限制函数
const handleFileSelect = (event) => {
  const newFiles = Array.from(event.target.files);
  
  // 检查文件数量限制
  if (uploadedFiles.value.length + newFiles.length > FILE_CONFIG.maxFiles) {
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
    const isDuplicate = uploadedFiles.value.some(existingFile => existingFile.name === file.name);
    if (isDuplicate) {
      showMessage(`文件"${file.name}"已存在，请选择其他文件`);
      event.target.value = '';
      return;
    }
  }
  
  // 所有验证通过，添加文件
  newFiles.forEach(file => {
    uploadedFiles.value.push(file);
  });
  
  // 清空input，允许重复选择相同文件
  event.target.value = '';
  
  showMessage(`成功上传${newFiles.length}个文件`, 'success');
};

//删除文件
const removeFile = (index) => {
  uploadedFiles.value.splice(index, 1);
};

//格式化文件大小
const formatFileSize = (bytes) => {
  if (bytes === 0) return '0 Bytes';
  const k = 1024;
  const sizes = ['Bytes', 'KB', 'MB', 'GB'];
  const i = Math.floor(Math.log(bytes) / Math.log(k));
  return parseFloat((bytes / Math.pow(k, i)).toFixed(2)) + ' ' + sizes[i];
};

//选择功能
const selectFunction = (func) => {
  selectedFunction.value = func;
  // 根据功能类型设置不同的默认问题
  const defaultQuestions = {
    lavicagent_list_operation: '我想创建一个新的仿真模型，请帮我开始建模过程',
    scenario_list_operation: defaultPlaceholder,
    execution: '我想运行仿真实验，请帮我配置运行参数',
    documentation: '我需要查看系统文档和使用帮助'
  };
  
  userInput.value = defaultQuestions[func.type] || '';
};

// 应用快捷建议到输入框（填充更详细的内容）
const applySuggestion = (s) => {
  const detailedMap = {
    '飞行器巡航的想定': '请帮我构建一个想定：在德清区的一个机场，停放3架大疆无人机，并规划不同的路径巡航。附近增加一个基站，让巡航路径经过基站位置。',
    '无人驾驶货运小车想定': '请帮我构建一个想定：在北京大兴国际机场的某一个停机坪，部署6台无人驾驶货运小车进行货物自动运输。小车自动运输路线有十字路口。机场内设有两座专用充电站。小车在执行运输任务途中，途经充电站时自动进行充电，以保障连续作业能力。'
  };
  const fillText = detailedMap[s] || s;
  userInput.value = fillText;
  // 若 MentionInput 暴露设置内容的方法，可尝试同步
  if (mentionInputRef.value && typeof mentionInputRef.value.setContent === 'function') {
    try {
      mentionInputRef.value.setContent(fillText);
    } catch (e) {
      // 兼容没有该方法的情况，保持静默
    }
  }
};

const clearSelectedFunction = () => {
  selectedFunction.value = null;
  userInput.value = '';
  showDeleteIcon.value = false;
};
let sessionUserId = sessionStorage.getItem('userId')
//点击卡片
const setExample = (example) => {
  if(example.simulationSig) {
    if(example.simulationSig === window.to939SimulationSig) {
      //页面跳转到其他网页，不打开新标签
      window.location.href = window.toMainUrl;
      return;
    }

    //如果存在想定ID那么就是想定卡片，就跳转到想定详情页面
    selectSim({
      SmiSig: example.simulationSig
    }).then(res => {
      if(res.code === 200) {
        // 保存当前页面状态到缓存
        const cacheData = {
          userInput: userInput.value,
          uploadedFiles: uploadedFiles.value,
          selectedFunction: selectedFunction.value?.type || null,
          lastUpdateTime: new Date().toISOString()
        };
        store.commit('SET_scenarioCaseDetailsCache', cacheData);
        console.log('保存scenarioCaseDetails缓存状态:', cacheData);
        
        // 设置导航来源标记
        sessionStorage.setItem('navigationSource', 'scenarioCaseDetails');
        
        // 保存当前选中的conversationId，用于在想定详情页面的AI助手中恢复对话
        // 优先使用selectedConversationId，如果没有则从路由参数获取
        let currentConversationId = selectedConversationId.value;
        if (!currentConversationId && route.query.conversationId) {
          currentConversationId = route.query.conversationId;
        }
        
        if (currentConversationId) {
          sessionStorage.setItem('scenarioCaseDetailsConversationId', currentConversationId);
          console.log('保存scenarioCaseDetails的conversationId:', currentConversationId);
        } else {
          console.log('没有找到conversationId，无法保存');
        }
        
        router.push({
          path: '/situationPage',
          query: {
            name: example.simulationName,
            simulationSig: example.simulationSig,
            startType: 'simulation',
            type: 'run',
            simulationStatus: example.simulationStatus,
            isMineScenario: example.audit ? example.audit.createdById === sessionUserId : false 
          }
        })
        store.commit('SET_selectReviewDataId', '');  //存储选中的回放id
        store.commit('SET_reviewData', '');  //启动的回放的id

        //获取到当前选中的想定
        for (const element of examplesByFunction.value['scenario_list_operation']) {
          if(element.simulationSig === example.simulationSig) {

            store.commit('SET_openScenarios', example.simulationSig);
            return
          }
        }
      }else{
        message.error(res.message)
      }
    })
  }
};

const submitMessage = async () => {
  if (!canSubmit.value) return;
  
  // 确定要发送的内容：如果用户有输入则使用用户输入，否则使用placeholder
  const contentToSend = userInput.value.trim() || defaultPlaceholder;
  
  // 最终验证文件
  if (uploadedFiles.value.length > FILE_CONFIG.maxFiles) {
    showMessage(`文件数量超过限制，最多只能上传${FILE_CONFIG.maxFiles}个文件`);
    return;
  }
  
  // 验证每个文件的大小和类型
  for (const file of uploadedFiles.value) {
    if (file.size > FILE_CONFIG.maxSizeBytes) {
      showMessage(`文件"${file.name}"超过10MB大小限制`);
      return;
    }
    
    const fileExtension = '.' + file.name.split('.').pop().toLowerCase();
    if (!FILE_CONFIG.allowedTypes.includes(fileExtension)) {
      showMessage(`文件"${file.name}"类型不被支持`);
      return;
    }
  }
  
  // 准备要存储的数据
  const chatData = {
    question: contentToSend,
    files: uploadedFiles.value.map(file => ({
      name: file.name,
      size: file.size,
      type: file.type,
      file: file // 保存完整的文件对象
    })),
    selectedFunction: selectedFunction.value?.type || null,
    timestamp: new Date().toISOString()
  };
  
  // 存储到vuex
  store.commit('SET_currentQuestion', chatData.question);
  store.commit('SET_chatFiles', chatData.files);
  store.commit('ADD_chatHistory', chatData);
  try {
    // 调用添加新对话接口
    message.loading({ content: '创建新会话...', key: 'createChat' });
    
    const res = await saveConversation({
      botId: botId.value
    });
    
    if (res.code === 200) {
      message.success({ content: '创建成功', key: 'createChat', duration: 1 });
      
      const newConversationId = res.data.conversationId;
      
      // 设置选中的会话ID
      selectedConversationId.value = newConversationId;
      console.log('设置selectedConversationId:', newConversationId);
      
      // 确保左侧导航是展开状态，这样ChatHistoryNavigation组件能正确初始化
      // if (!isNavExpanded.value) {
      //   isNavExpanded.value = true;
        
      //   // 等待DOM更新
      //   await nextTick();
      //   await new Promise(resolve => setTimeout(resolve, 50));
      // }
      
      // // 刷新ChatHistoryNavigation组件的会话列表
      // if (historyNavRef.value && historyNavRef.value.getAllConversationList) {
      //   await historyNavRef.value.getAllConversationList();
        
      //   // 等待一下让列表更新完成，然后选中新创建的对话
      //   setTimeout(async () => {
      //     // 再次检查ref是否可用
      //     if (!historyNavRef.value || !historyNavRef.value.conversationList) {
      //       console.warn('ChatHistoryNavigation组件未正确加载');
      //       return;
      //     }
          
      //     try {
      //       // 查找新创建的对话并选中
      //       const conversations = historyNavRef.value.conversationList.value;
      //       let newConversation = null;
            
      //       for (const category of conversations || []) {
      //         if (Array.isArray(category.conversations)) {
      //           const found = category.conversations.find(conv => conv.conversationId === newConversationId);
      //           if (found) {
      //             newConversation = found;
      //             break;
      //           }
      //         }
      //       }
            
      //       if (newConversation && historyNavRef.value.selectNavItem) {
      //         // 选中新创建的对话
      //         await historyNavRef.value.selectNavItem(newConversation.name, newConversation.conversationId);
      //       }
      //     } catch (error) {
      //       console.error('选中新对话时出错:', error);
      //     }
      //   }, 300);
      // } else {
      //   console.warn('ChatHistoryNavigation组件引用未找到，无法刷新列表');
      // }
      
      let isFile = false;
      if(chatData.files && chatData.files.length > 0) {
        isFile = true;
      }

      // 保存当前页面状态到缓存（在跳转前）
      const cacheData = {
        userInput: userInput.value, // 这时候还没有清空
        uploadedFiles: uploadedFiles.value, // 这时候还没有清空
        selectedFunction: selectedFunction.value?.type || null,
        lastUpdateTime: new Date().toISOString()
      };
      store.commit('SET_scenarioCaseDetailsCache', cacheData);
      console.log('保存scenarioCaseDetails缓存状态（提交消息时）:', cacheData);
      
      // 设置导航来源标记
      sessionStorage.setItem('navigationSource', 'scenarioCaseDetails');

      // 跳转到对话详情页面，传递会话ID
      router.push({
        path: '/dialogueDetails',
        query: {
          isFile,
          page: '2',
          conversationId: newConversationId,
          requestType: selectedFunction.value.type
        }
      });
      
      // 清空输入
      userInput.value = '';
      
      // 清空 MentionInput 组件的内容
      if (mentionInputRef.value && typeof mentionInputRef.value.forceCleanContent === 'function') {
        mentionInputRef.value.forceCleanContent();
      }
      
      uploadedFiles.value = [];
    } else {
      message.error({ content: res.message || '创建会话失败', key: 'createChat' });
    }
  } catch (error) {
    console.error('创建新会话失败:', error);
    message.error({ content: '创建新会话出错', key: 'createChat' });
  }
};

const handleMentionCompletion = (mentionData) => {
  console.log('Mention selected:', mentionData);
};

// 显示提示消息
const showMessage = (msg, type = 'error') => {
  // 可以替换为更好的toast组件
  if (type === 'error') {
    message.error(msg);
  } else if (type === 'success') {
    message.success(msg);
  }
};

// 处理选择会话
const handleSelectConversation = async ({ title, conversationId }) => {
  selectedConversationId.value = conversationId;
  conversName.value = title;
  
  if (conversationId) {
    // 保存当前页面状态到缓存
    const cacheData = {
      userInput: userInput.value,
      uploadedFiles: uploadedFiles.value,
      selectedFunction: selectedFunction.value?.type || null,
      lastUpdateTime: new Date().toISOString()
    };
    store.commit('SET_scenarioCaseDetailsCache', cacheData);
    console.log('保存scenarioCaseDetails缓存状态（选择会话时）:', cacheData);
    
    // 设置导航来源标记
    sessionStorage.setItem('navigationSource', 'scenarioCaseDetails');
    
    // 跳转到对话详情页面
    router.push({
      path: '/dialogueDetails',
      query: {
        page: '2',
        conversationId: conversationId,
        isNewDialog: '1'
      }
    });
  }
};

// 处理新会话
const handleNewChat = ({ conversationId }) => {
  selectedConversationId.value = conversationId;
  conversName.value = '新对话';
  allChats.value[conversationId] = [];
};

// 监听路由变化，处理从详情页返回的状态清除
watch(
  () => route.query.clearSelection,
  (clearSelection) => {
    if (clearSelection) {
      selectedConversationId.value = '';
      
      // 如果历史导航组件已加载，也清除其选中状态
      if (historyNavRef.value && historyNavRef.value.clearSelection) {
        historyNavRef.value.clearSelection();
      }
      
      // 清除路由参数，避免刷新页面时重复触发
      router.replace({
        path: route.path,
        query: Object.fromEntries(
          Object.entries(route.query).filter(([key]) => key !== 'clearSelection')
        )
      });
    }
  },
  { immediate: true }
);
</script>

<style scoped>
.fade-slide-enter-active, .fade-slide-leave-active {
  transition: opacity 0.28s ease, transform 0.28s cubic-bezier(.22,.61,.36,1);
}
.fade-slide-enter-from, .fade-slide-leave-to {
  opacity: 0;
  transform: translateY(8px);
}

.line-clamp-1 {
  display: -webkit-box;
  -webkit-line-clamp: 1;
  -webkit-box-orient: vertical;
  overflow: hidden;
  line-clamp: 1;
}

.line-clamp-2 {
  display: -webkit-box;
  -webkit-line-clamp: 2;
  -webkit-box-orient: vertical;
  overflow: hidden;
  line-clamp: 2;
}

/* 标签删除按钮动画 */
.group:hover .opacity-0 {
  opacity: 1;
}

.transition-opacity {
  transition: opacity 0.2s ease-in-out;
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

/* 聊天容器样式 */
.chat-container {
  height: 100vh;
  overflow: hidden;
}

/* 头像样式 */
.daisy-avatar-xs .w-6 {
  width: 1.5rem;
  height: 1.5rem;
}

/* 图片缩放效果 */
.hover\:scale-105:hover {
  transform: scale(1.05);
}
</style>
<style scoped>
/* 示例卡片交互优化：扫光与微动效，替换黑蒙层 */
.example-card {
  transform: translateY(0);
  transition: transform 0.28s cubic-bezier(.22,.61,.36,1), box-shadow 0.28s ease;
  will-change: transform;
}
.example-card:hover {
  transform: translateY(-3px);
  box-shadow: 0 16px 28px -16px rgba(17, 24, 39, 0.35),
              0 8px 20px -8px rgba(59, 130, 246, 0.25);
}
.example-card__figure {
  position: relative;
  overflow: hidden;
}
.example-card__image {
  transition: transform 0.45s cubic-bezier(.22,.61,.36,1), filter 0.35s ease;
  will-change: transform, filter;
  transform-origin: center;
  backface-visibility: hidden;
}
.example-card:hover .example-card__image {
  transform: scale(1.03);
  filter: brightness(1.03) saturate(1.05);
}
.sheen {
  position: absolute;
  top: 0;
  left: -30%;
  width: 30%;
  height: 100%;
  background: linear-gradient(90deg,
    rgba(255, 255, 255, 0) 0%,
    rgba(255, 255, 255, 0.5) 50%,
    rgba(255, 255, 255, 0) 100%);
  transform: skewX(-15deg) translateX(-100%);
  pointer-events: none;
}
.example-card:hover .sheen {
  animation: sheen-move 1.1s ease-out forwards;
  opacity: 1;
}
@keyframes sheen-move {
  0% {
    transform: skewX(-15deg) translateX(-120%);
    opacity: 0;
  }
  20% {
    opacity: 0.35;
  }
  100% {
    transform: skewX(-15deg) translateX(280%);
    opacity: 0;
  }
}
</style>