<template>
  <div class="chat-container bg-white scenarioCaseDetails">
    <div class="w-full h-full bg-white " v-if="isShowDetails" style="height: 100vh;overflow-y: auto;">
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
                @keydown="handleMainKeyDown"
                class="daisy-textarea daisy-textarea-bordered w-full h-32 text-gray-700 rounded-lg" 
                placeholder="请输入想要构建的想定..."></textarea>
              
              <div class="flex justify-between items-center">
                <div>
                  <a-upload :multiple="true" :file-list="fileList" :customRequest="handleUpladFile" :showUploadList="true" @remove="handleRemoveFile">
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
    <div v-else :class="[
      'flex h-full ',
      !showPreview ? 'justify-center' : ''
    ]">
      <!-- 左侧区域 - 聊天区 -->
      <div :class="[
        showPreview ? 'w-1/2' : 'w-full container mx-auto', 
        'flex flex-col bg-white shadow-lg'
      ]">
        <!-- 标题区域 -->
        <div class="px-4 py-3 border-b border-gray-200 flex justify-between items-center">
          <div v-if="!isEditingTitle" @click="startEditingTitle" class="text-xl font-bold text-gray-800 clickable flex items-center">
            {{ conversName }}
            <i class="fas fa-pencil-alt ml-2 text-sm text-gray-500"></i>
          </div>
          <div v-else class="flex items-center w-full">
            <input ref="titleInput" v-model="conversName"  class="daisy-input w-full mr-2"
              @keyup.enter="finishEditingTitle" @blur="finishEditingTitle" />
            <button @click="finishEditingTitle" class="daisy-btn daisy-btn-sm daisy-btn-primary">
              <i class="fas fa-check"></i>
            </button>
          </div>
          <!-- <div class="flex space-x-2">
            <button class="daisy-btn daisy-btn-sm daisy-btn-outline daisy-btn-info">
              <i class="fas fa-download mr-1"></i> 跳转到想定详情
            </button>
          </div> -->
        </div>
        
        <!-- 消息区域 -->
        <div class="chat-messages" ref="chatMessages">
          <div v-for="(message, index) in messages" :key="index" class="message mb-4">
            <!-- 用户发送的消息 -->
            <div v-if="message.isUser" class="bg-gray-100 rounded-lg p-4 shadow-sm ml-12">
              <div class="flex items-center mb-2">
                <div class="ml-auto text-xs text-gray-500">{{ message.time }}</div>
                <div class="ml-2 font-semibold text-gray-700">我</div>
                <div class="w-8 h-8 rounded-full bg-gray-500 flex items-center justify-center text-white ml-2">
                  <i class="fas fa-user"></i>
                </div>
              </div>
              <div class="text-gray-700 text-right">
                {{ message.content }}
              </div>
              
              <!-- 如果消息包含文件，显示文件 -->
              <div v-if="message.files && message.files.length > 0" class="mt-3">
                <div class="grid grid-cols-2 sm:grid-cols-3 gap-3">
                  <div v-for="(file, fileIndex) in message.files" :key="fileIndex" 
                      @click.prevent="previewFile(file)" 
                      class="daisy-card bg-white border border-gray-200 shadow-sm hover:shadow-md transition-shadow cursor-pointer">
                    <div class="daisy-card-body p-3">
                      <div class="flex items-center mb-2">
                        <div class="w-10 h-10 rounded bg-gray-100 flex items-center justify-center mr-3">
                          <i :class="[getFileIcon(file.type), 'text-gray-600']"></i>
                        </div>
                        <h3 class="daisy-card-title text-sm truncate text-gray-700">
                          {{ file.name }}
                        </h3>
                      </div>
                      <div class="text-xs text-gray-500">
                        {{ file.size }}
                      </div>
                    </div>
                  </div>
                </div>
              </div>
            </div>
            
            <!-- AI 回复消息 -->
            <div v-else-if="message.type === 'text'" class="bg-blue-50 rounded-lg p-4 shadow-sm">
              <div class="flex items-center mb-2">
                <div class="w-8 h-8 rounded-full bg-blue-500 flex items-center justify-center text-white">
                  <i class="fas fa-robot"></i>
                </div>
                <div class="ml-2 font-semibold text-blue-700">想定规划助手</div>
                <div class="ml-auto text-xs text-gray-500">{{ message.time }}</div>
              </div>
              
              <!-- 按顺序显示所有内容项 -->
              <div v-if="message.items && message.items.length > 0">
                <div v-for="(item, itemIndex) in message.items" :key="itemIndex" class="mb-3">
                  <!-- 深度思考内容 -->
                  <div v-if="item.type === 'thinking'" class="text-gray-600 text-sm bg-gray-50 p-3 rounded-lg border-l-4 border-gray-300">
                    <div class="flex items-center mb-2">
                      <i class="fas fa-brain mr-2 text-gray-500"></i>
                      <span class="font-medium text-gray-700">思考过程</span>
                    </div>
                    <div class="whitespace-pre-wrap">{{ item.content }}</div>
                  </div>
            
                  <!-- 文件内容 -->
                  <div v-else-if="item.type === 'file'" class="mb-3">
                    <div class="daisy-card bg-white border border-gray-200 shadow-sm hover:shadow-md transition-shadow cursor-pointer w-fit"
                         @click.prevent="previewFile(item.file)">
                      <div class="daisy-card-body p-3">
                        <div class="flex items-center">
                          <div class="w-10 h-10 rounded bg-gray-100 flex items-center justify-center mr-3">
                            <i :class="[getFileIcon(item.file.type), 'text-blue-600']"></i>
                          </div>
                          <div>
                            <h3 class="daisy-card-title text-sm text-blue-600">{{ item.file.name }}</h3>
                            <div class="text-xs text-gray-500">{{ item.file.size }}</div>
                          </div>
                        </div>
                      </div>
                    </div>
                  </div>
                  
                  <!-- 最终答案内容 -->
                  <div v-else-if="item.type === 'answer'" class="text-gray-700" v-html="formatContent(item.content)">
                  </div>
                </div>
              </div>
              
              <!-- 兼容旧格式：正常内容，非状态信息 -->
              <div v-else-if="message.content !== '正在思考中...' && !message.content.includes('对话已被终止') && 
                  !message.content.includes('连接中断') &&
                  message.content !== '正在生成回复...'" class="text-gray-700" v-html="formatContent(message.content)">
              </div>
              
              <!-- 状态信息（正在思考中...、对话已终止等） -->
              <div v-if="message.content === '正在思考中...' || 
                         message.content.includes('对话已被终止') || 
                         message.content.includes('连接中断') ||
                         message.content === '正在生成回复...'"
                   class="mt-4 flex items-center justify-center py-3 bg-gray-50 rounded-lg">
                <div class="daisy-loading daisy-loading-spinner daisy-loading-xs mr-2"
                     v-if="message.content === '正在思考中...' || message.content === '正在生成回复...'">
                </div>
                <span class="text-gray-600" v-html="formatContent(message.content)"></span>
              </div>
            </div>
            
            <!-- AI 回复消息 (含文件) -->
            <div v-else-if="message.type === 'mixed' && !message.isUser" class="bg-blue-50 rounded-lg p-4 shadow-sm">
              <div class="flex items-center mb-2">
                <div class="w-8 h-8 rounded-full bg-blue-500 flex items-center justify-center text-white">
                  <i class="fas fa-robot"></i>
                </div>
                <div class="ml-2 font-semibold text-blue-700">想定规划助手</div>
                <div class="ml-auto text-xs text-gray-500">{{ message.time }}</div>
              </div>
              
              <!-- 按顺序显示所有内容项 -->
              <div v-if="message.items && message.items.length > 0">
                <div v-for="(item, itemIndex) in message.items" :key="itemIndex" class="mb-3">
                  <!-- 深度思考内容 -->
                  <div v-if="item.type === 'thinking'" class="text-gray-600 text-sm bg-gray-50 p-3 rounded-lg border-l-4 border-gray-300">
                    <div class="flex items-center mb-2">
                      <i class="fas fa-brain mr-2 text-gray-500"></i>
                      <span class="font-medium text-gray-700">思考过程</span>
                    </div>
                    <div class="whitespace-pre-wrap">{{ item.content }}</div>
                  </div>
                  
                  <!-- 文件内容 -->
                  <div v-else-if="item.type === 'file'" class="mb-3">
                    <div class="daisy-card bg-white border border-gray-200 shadow-sm hover:shadow-md transition-shadow cursor-pointer w-fit"
                         @click.prevent="previewFile(item.file)">
                      <div class="daisy-card-body p-3">
                        <div class="flex items-center">
                          <div class="w-10 h-10 rounded bg-gray-100 flex items-center justify-center mr-3">
                            <i :class="[getFileIcon(item.file.type), 'text-blue-600']"></i>
                          </div>
                          <div>
                            <h3 class="daisy-card-title text-sm text-blue-600">{{ item.file.name }}</h3>
                            <div class="text-xs text-gray-500">{{ item.file.size }}</div>
                          </div>
                        </div>
                      </div>
                    </div>
                  </div>
                  
                  <!-- 最终答案内容 -->
                  <div v-else-if="item.type === 'answer'" class="text-gray-700" v-html="formatContent(item.content)">
                  </div>
                </div>
              </div>
              
              <!-- 兼容旧格式：正常内容，非状态信息 -->
              <div v-else-if="message.content !== '正在思考中...' && 
                         !message.content.includes('对话已被终止') && 
                         !message.content.includes('连接中断') &&
                         message.content !== '正在生成回复...'"
                   class="text-gray-700 mb-3" 
                   v-html="formatContent(message.content)">
              </div>
              
              <!-- 兼容旧格式：显示文件 -->
              <div v-if="message.files && message.files.length > 0 && (!message.items || message.items.length === 0)" class="grid grid-cols-2 sm:grid-cols-3 gap-3">
                <div v-for="(file, fileIndex) in message.files" :key="fileIndex" 
                  @click.prevent="previewFile(file)" 
                  class="daisy-card bg-white border border-gray-200 shadow-sm hover:shadow-md transition-shadow cursor-pointer">
                  <div class="daisy-card-body p-3">
                    <div class="flex items-center mb-2">
                      <div class="w-10 h-10 rounded bg-gray-100 flex items-center justify-center mr-3">
                        <i :class="[getFileIcon(file.type), 'text-blue-600']"></i>
                  </div>
                      <h3 class="daisy-card-title text-sm truncate text-blue-600">
                        {{ file.name }}
                      </h3>
                    </div>
                    <div class="text-xs text-gray-500">
                      {{ file.size }}
                    </div>
                  </div>
                </div>
              </div>
              
              <!-- 状态信息（正在思考中...、对话已终止等） -->
              <div v-if="message.content === '正在思考中...' || 
                         message.content.includes('对话已被终止') || 
                         message.content.includes('连接中断') ||
                         message.content === '正在生成回复...'"
                   class="mt-4 flex items-center justify-center py-3 bg-gray-50 rounded-lg">
                <div class="daisy-loading daisy-loading-spinner daisy-loading-xs mr-2"
                     v-if="message.content === '正在思考中...' || message.content === '正在生成回复...'">
                </div>
                <span class="text-gray-600" v-html="formatContent(message.content)"></span>
              </div>
            </div>
            
            <!-- 附件列表 - 仅用于保持向后兼容性 -->
            <div v-else-if="message.type === 'attachments'" class="bg-blue-50 rounded-lg p-4 shadow-sm" :class="{ 'ml-12 bg-gray-100': message.isUser }">
              <div class="flex items-center mb-2">
                <template v-if="!message.isUser">
                <div class="w-8 h-8 rounded-full bg-blue-500 flex items-center justify-center text-white">
                  <i class="fas fa-robot"></i>
                </div>
                <div class="ml-2 font-semibold text-blue-700">想定规划助手</div>
                <div class="ml-auto text-xs text-gray-500">{{ message.time }}</div>
                </template>
                <template v-else>
                  <div class="ml-auto text-xs text-gray-500">{{ message.time }}</div>
                  <div class="ml-2 font-semibold text-gray-700">我</div>
                  <div class="w-8 h-8 rounded-full bg-gray-500 flex items-center justify-center text-white ml-2">
                    <i class="fas fa-user"></i>
              </div>
                </template>
              </div>
              <div class="text-gray-700 mb-3" :class="{ 'text-right': message.isUser }">
                {{ message.content }}
              </div>
              <div class="grid grid-cols-2 sm:grid-cols-3 gap-3">
                <div v-for="(file, fileIndex) in message.files" :key="fileIndex" 
                  @click.prevent="previewFile(file)" 
                  class="daisy-card bg-white border border-gray-200 shadow-sm hover:shadow-md transition-shadow cursor-pointer">
                  <div class="daisy-card-body p-3">
                    <div class="flex items-center mb-2">
                      <div class="w-10 h-10 rounded bg-gray-100 flex items-center justify-center mr-3">
                        <i :class="[getFileIcon(file.type), message.isUser ? 'text-gray-600' : 'text-blue-600']"></i>
                  </div>
                      <h3 class="daisy-card-title text-sm truncate" :class="{ 'text-blue-600': !message.isUser, 'text-gray-700': message.isUser }">
                        {{ file.name }}
                      </h3>
                  </div>
                    <div class="text-xs text-gray-500">
                      {{ file.size }}
                    </div>
                  </div>
                </div>
              </div>
            </div>
            
            <!-- 想定和智能体卡片 -->
            <div v-else-if="message.type === 'cards'" class="bg-blue-50 rounded-lg p-4 shadow-sm">
              <div class="flex items-center mb-2">
                <div class="w-8 h-8 rounded-full bg-blue-500 flex items-center justify-center text-white">
                  <i class="fas fa-robot"></i>
                </div>
                <div class="ml-2 font-semibold text-blue-700">想定规划助手</div>
                <div class="ml-auto text-xs text-gray-500">{{ message.time }}</div>
              </div>
              <div class="text-gray-700 mb-3">
                {{ message.content }}
              </div>
              <div class="grid grid-cols-2 gap-3">
                <div v-for="(card, cardIndex) in message.cards" :key="cardIndex" 
                  @click="previewCard(card)" 
                  class="daisy-card bg-white border border-gray-200 shadow-sm clickable"
                >
                  <div class="daisy-card-body p-3">
                    <div class="flex items-center">
                      <i :class="getCardIcon(card.type)" class="mr-2"></i>
                      <h3 class="daisy-card-title text-base">{{ card.title }}</h3>
                    </div>
                    <p class="text-sm text-gray-600">{{ card.description }}</p>
                    <div class="daisy-card-actions justify-end mt-2">
                      <div class="daisy-badge daisy-badge-sm" :class="getCardBadgeClass(card.type)">
                        {{ getCardTypeName(card.type) }}
                      </div>
                    </div>
                  </div>
                </div>
              </div>
            </div>
          </div>
        </div>

        <!-- 底部输入区域 -->
        <div class="border-t border-gray-200 bg-white p-4">
          <!-- 任务完成提示 -->
          <!-- <div class="bg-green-50 border border-green-200 rounded-lg p-3 mb-3 flex items-center">
            <i class="fas fa-check-circle text-green-500 mr-2"></i>
            <span class="text-green-700">已完成当前任务</span>
          </div>
          
          <div class="mb-3 flex justify-between items-center">
            <div class="font-medium text-gray-700 flex items-center">
              <i class="fas fa-tasks mr-2 text-blue-500"></i> 任务列表
            </div>
            <button @click="toggleTaskList" class="daisy-btn daisy-btn-xs daisy-btn-ghost">
              <i :class="taskListExpanded ? 'fas fa-chevron-up' : 'fas fa-chevron-down'"></i>
            </button>
          </div>
          
          <div :class="['task-list rounded-lg border border-gray-200 mb-3', taskListExpanded ? 'expanded' : '']">
            <div class="p-2 max-h-48 overflow-y-auto">
              <div v-for="(task, index) in tasks" :key="index" class="task-item flex items-center p-2 border-b border-gray-100 last:border-b-0">
                <div v-if="task.status === 'completed'" class="w-5 h-5 rounded-full bg-green-100 flex items-center justify-center mr-2">
                  <i class="fas fa-check text-xs text-green-600"></i>
                </div>
                <div v-else-if="task.status === 'in-progress'" class="w-5 h-5 flex items-center justify-center mr-2">
                  <div class="daisy-loading daisy-loading-spinner daisy-loading-xs text-blue-500"></div>
                </div>
                <div v-else class="w-5 h-5 rounded-full border border-gray-300 mr-2"></div>
                <span class="text-sm" :class="{'text-gray-800': task.status !== 'completed', 'text-gray-500': task.status === 'completed'}">
                  {{ task.name }}
                </span>
              </div>
            </div>
          </div> -->
          
          <!-- 消息输入框 -->
          <div class="relative border border-gray-200 rounded-lg p-4 rounded-lg">
            <textarea 
              v-model="newMessage" 
              style="border: none; padding: 0;"
              class="daisy-textarea w-full resize-none focus:outline-none focus:ring-0"
              placeholder="发送消息"
              @keydown="handleKeyDown"
            ></textarea>
            <div>
              <!-- 文件上传按钮 -->
            <div class="flex items-center justify-between mt-2">
              <a-upload :multiple="true" 
                  :file-list="uploadFileList" 
                  :customRequest="handleUploadFile"
                  :showUploadList="true"
                  @remove="handleRemoveUploadFile"
                >
                  <button title="上传文件" class="daisy-btn daisy-btn-sm">
                    <i class="fa-solid fa-paperclip"></i>
                  </button>
                </a-upload>
              
              <!-- 发送/终止按钮 -->
            <button 
                v-if="!isStreaming"
              @click="sendMessage" 
                title="发送消息"
                class="daisy-btn daisy-btn-primary daisy-btn-sm"
                :disabled="!newMessage.trim() && uploadFileList.length === 0"
            >
              发送
            </button>
              <button
                v-else
                @click="stopStreaming"
                title="终止回复"
                class="daisy-btn daisy-btn-sm daisy-btn-error"
              >
                终止
            </button>
            </div>

            </div>
          </div>
          
          <!-- 上传文件预览 -->
          <div v-if="uploadFileList.length > 0" class="mt-3 rounded-lg">
            <div class="text-sm font-medium text-gray-700 mb-2">准备上传的文件：</div>
            <div class="grid grid-cols-2 sm:grid-cols-3 md:grid-cols-4 gap-3">
              <div v-for="(file, index) in uploadFileList" :key="index" 
                  class="daisy-card bg-base-100 border border-gray-200 shadow-sm hover:shadow-md transition-shadow cursor-pointer"
                  @click.prevent="previewUploadFile(file)">
                <div class="daisy-card-body p-3">
                  <div class="flex items-center mb-2">
                    <div class="w-10 h-10 rounded bg-gray-100 flex items-center justify-center mr-3">
                      <i :class="[getFileIcon(getFileType(file.name)), message.isUser ? 'text-gray-600' : 'text-blue-600']"></i>
                    </div>
                    <h3 class="daisy-card-title text-sm truncate" :class="{ 'text-blue-600': !message.isUser, 'text-gray-700': message.isUser }">
                      {{ file.name }}
                    </h3>
                  </div>
                  <div class="flex justify-between items-center">
                    <span class="text-xs text-gray-500">{{ formatFileSize(file.file.size) }}</span>
                    <button @click.stop="removeFile(index)" class="daisy-btn daisy-btn-xs daisy-btn-ghost text-red-500 hover:bg-red-50">
                      <i class="fas fa-times"></i>
                    </button>
                  </div>
                </div>
              </div>
            </div>
          </div>
        </div>
      </div>
      
      <!-- 右侧区域 - 预览区 -->
      <div v-if="showPreview" class="w-1/2 bg-white preview-container">
        <!-- 预览区工具栏 -->
        <div class="bg-white px-4 py-3 border-b border-gray-200 flex justify-between items-center">
          <div class="font-semibold text-lg">
            {{ previewTitle }}
          </div>
          <div class="flex space-x-2">
            <!-- 文件预览工具按钮 -->
            <template v-if="previewType === 'file'">
              <button class="daisy-btn daisy-btn-sm daisy-btn-outline" @click="downloadFile(currentPreview)">
                <i class="fas fa-download mr-1"></i> 下载
              </button>
              <button class="daisy-btn daisy-btn-sm daisy-btn-outline">
                <i class="fas fa-expand mr-1"></i> 全屏
              </button>
              <button class="daisy-btn daisy-btn-sm daisy-btn-outline">
                <i class="fas fa-chevron-left mr-1"></i>
              </button>
              <button class="daisy-btn daisy-btn-sm daisy-btn-outline">
                <i class="fas fa-chevron-right mr-1"></i>
              </button>
              <button class="daisy-btn daisy-btn-sm daisy-btn-outline">
                <i class="fas fa-copy mr-1"></i> 复制
              </button>
            </template>
            <button @click="closePreview" class="daisy-btn daisy-btn-sm daisy-btn-outline daisy-btn-error">
              <i class="fas fa-times"></i>
            </button>
          </div>
        </div>
        
        <!-- 预览内容区 -->
        <div class="p-4 h-full">
          <!-- 文件预览 -->
          <div v-if="previewType === 'file'" class="bg-white rounded-lg shadow-sm h-full">
            <!-- PDF文档预览 -->
            <div v-if="currentPreview.type === 'pdf'" class="text-center h-full">
              <div class="bg-gray-50 rounded-lg overflow-hidden h-full">
                <PDFView v-if="currentPreview.url" :pdfUrl="currentPreview.url" />
                <div v-else class="p-6 text-center text-gray-600">
                  <p>PDF预览暂不可用，请下载后查看</p>
                  <button class="daisy-btn daisy-btn-sm daisy-btn-primary mt-3" @click="downloadFile(currentPreview)">
                    <i class="fas fa-download mr-1"></i> 下载PDF
                  </button>
                </div>
              </div>
            </div>

            <!-- 图片预览 -->
            <div v-else-if="currentPreview.type === 'image'" class="text-center">
              <h3 class="flex items-center mb-3">
                <i class="fas fa-image mr-2 text-blue-500"></i>
                {{ currentPreview.name }}
              </h3>
              <div class="bg-gray-50 p-4 rounded-lg">
                <img :src="currentPreview.url" alt="预览图片" class="mx-auto max-h-[600px] object-contain">
            </div>
              <div class="mt-3 text-center">
                <button class="daisy-btn daisy-btn-sm daisy-btn-primary" @click="downloadFile(currentPreview)">
                  <i class="fas fa-download mr-1"></i> 下载图片
                </button>
              </div>
              </div>
              
            <!-- Markdown文档预览 -->
            <div v-else-if="currentPreview.type === 'md'" class="prose max-w-none">
              <div v-if="currentPreview.content === '正在加载文件内容...'" class="flex items-center justify-center p-5">
                <div class="daisy-loading daisy-loading-spinner text-primary"></div>
                <span class="ml-2">{{ currentPreview.content }}</span>
              </div>
              <div v-else-if="currentPreview.content" class="bg-white rounded-lg border border-gray-200 overflow-hidden">
                <div class="p-4 overflow-auto" style="height: 100%;" v-html="renderMarkdown(currentPreview.content)"></div>
              </div>
            </div>

            <!-- Word/文本文档预览 -->
            <div v-else-if="currentPreview.type === 'docx' || currentPreview.type === 'doc' || currentPreview.type === 'text' || currentPreview.type === 'code'" class="prose max-w-none">
              <!-- <h3 class="flex items-center">
                <i :class="getFileIcon(currentPreview.type)" class="mr-2 text-blue-500"></i>
                {{ currentPreview.name }}
              </h3> -->
              <div v-if="currentPreview.content === '正在加载文件内容...'" class="flex items-center justify-center p-5">
                <div class="daisy-loading daisy-loading-spinner text-primary"></div>
                <span class="ml-2">{{ currentPreview.content }}</span>
              </div>
              <div v-else-if="currentPreview.content" class="mt-4 bg-white rounded-lg border border-gray-200 overflow-hidden">
                <!-- <div class="bg-gray-50 px-4 py-2 border-b border-gray-200 flex justify-between items-center">
                  <span class="font-medium text-gray-700">文档内容</span>
                  <button class="daisy-btn daisy-btn-xs daisy-btn-ghost" @click="downloadFile(currentPreview)">
                    <i class="fas fa-download"></i>
                  </button>
                </div> -->
                <!-- 根据文件类型选择渲染方式 -->
                <div v-if="currentPreview.type === 'docx' || currentPreview.type === 'doc'" 
                     class="p-4 overflow-auto h-full prose prose-sm max-w-none" 
                     v-html="currentPreview.content">
                </div>
                <pre v-else class="whitespace-pre-wrap p-4 overflow-auto max-h-[500px] text-sm">{{ currentPreview.content }}</pre>
              </div>
              <div v-else class="daisy-alert daisy-alert-info mt-4">
                <i class="fas fa-info-circle mr-2"></i>
                <span>无法读取此文档的内容，请下载后查看</span>
                <button class="daisy-btn daisy-btn-sm daisy-btn-outline ml-auto" @click="downloadFile(currentPreview)">
                  <i class="fas fa-download mr-1"></i> 下载文件
                </button>
              </div>
            </div>
          <!-- HTML文档预览 -->
          <div v-else-if="currentPreview.type === 'html'" class="prose max-w-none">
            <div v-if="currentPreview.content === '正在加载文件内容...'" class="flex items-center justify-center p-5">
              <div class="daisy-loading daisy-loading-spinner text-primary"></div>
              <span class="ml-2">{{ currentPreview.content }}</span>
            </div>
            <div v-else-if="currentPreview.url" class="mt-4 bg-white rounded-lg border border-gray-200 overflow-hidden">
              <!-- 渲染预览模式 -->
              <div v-if="htmlPreviewMode === 'render'">
                <div class="relative">
                  <iframe 
                    :key="htmlIframeKey"
                    :src="currentPreview.url"
                    frameborder="0"
                    class="w-full border-none"
                    style="height: 100vh; min-height: 400px;"
                    @load="onHtmlIframeLoad"
                  ></iframe>
                </div>
              </div>
            </div>
          </div>
            <!-- 其他文件类型 -->
            <!-- <div v-else class="p-6 bg-gray-50 rounded-lg text-center">
              <i :class="getFileIcon(currentPreview.type)" class="text-4xl mb-3"></i>
              <p class="font-medium text-lg">{{ currentPreview.name }}</p>
              <p class="text-sm text-gray-600 mb-4">{{ currentPreview.size }}</p>
              <p class="text-gray-600 mb-4">此文件类型不支持预览</p>
              <button class="daisy-btn daisy-btn-sm daisy-btn-primary" @click="downloadFile(currentPreview)">
                <i class="fas fa-download mr-1"></i> 下载文件
              </button>
            </div> -->
          </div>
          
          <!-- 想定态势预览 -->
          <div v-else-if="previewType === 'situation'" class="bg-white rounded-lg shadow-sm p-5">
            <div class="prose max-w-none">
              <h3 class="flex items-center">
                <i class="fas fa-globe-asia text-green-500 mr-2"></i>
                {{ currentPreview.title }} - 态势预览
              </h3>
              <div class="bg-gray-50 p-3 rounded-lg mb-4">
                <p class="text-sm text-gray-600">{{ currentPreview.description }}</p>
              </div>
              <div class="border border-gray-200 rounded-lg p-4">
                <h4 class="text-lg font-medium mb-3">态势详情</h4>
                <!-- 此处可以根据实际情况添加态势详情内容 -->
                <div class="grid grid-cols-2 gap-4">
                  <div class="border border-gray-200 rounded-lg p-3">
                    <p class="font-medium text-gray-700">参与角色</p>
                    <ul class="mt-2 space-y-1 text-sm">
                      <li class="flex items-center"><i class="fas fa-user-circle mr-1 text-blue-500"></i> 角色 A</li>
                      <li class="flex items-center"><i class="fas fa-user-circle mr-1 text-green-500"></i> 角色 B</li>
                      <li class="flex items-center"><i class="fas fa-user-circle mr-1 text-red-500"></i> 角色 C</li>
                    </ul>
                  </div>
                  <div class="border border-gray-200 rounded-lg p-3">
                    <p class="font-medium text-gray-700">事件时间线</p>
                    <div class="mt-2 text-sm space-y-2">
                      <div>
                        <div class="text-gray-500">10:00</div>
                        <div>事件发生</div>
                      </div>
                      <div>
                        <div class="text-gray-500">10:15</div>
                        <div>情况升级</div>
                      </div>
                    </div>
                  </div>
                </div>
              </div>
              
              <!-- 嵌入态势页面 -->
              <div class="mt-6 border border-gray-200 rounded-lg">
                <div class="bg-gray-50 p-3 border-b border-gray-200">
                  <h5 class="font-medium text-gray-700 flex items-center">
                    <i class="fas fa-map mr-2 text-green-500"></i>态势地图视图
                  </h5>
                </div>
                <div class="h-96 p-4 flex items-center justify-center bg-gray-100">
                  <div class="text-center">
                    <i class="fas fa-map-marked-alt text-4xl mb-3 text-green-500"></i>
                    <p class="text-gray-600">这里将嵌入态势地图页面</p>
                    <button class="daisy-btn daisy-btn-sm daisy-btn-primary mt-3">
                      <i class="fas fa-external-link-alt mr-1"></i> 打开态势页面
                    </button>
                  </div>
                </div>
              </div>
            </div>
          </div>
          
          <!-- 智能体预览 -->
          <div v-else-if="previewType === 'agent'" class="bg-white rounded-lg shadow-sm p-5">
            <div class="prose max-w-none">
              <h3 class="flex items-center">
                <i class="fas fa-microchip text-purple-500 mr-2"></i>
                {{ currentPreview.title }} - 智能体编辑
              </h3>
              <div class="bg-gray-50 p-3 rounded-lg mb-4">
                <p class="text-sm text-gray-600">{{ currentPreview.description }}</p>
              </div>
              <div class="border border-gray-200 rounded-lg p-4">
                <h4 class="text-lg font-medium mb-3">智能体属性</h4>
                <div class="space-y-4">
                  <div class="daisy-form-control">
                    <label class="daisy-label">
                      <span class="daisy-label-text">智能体名称</span>
                    </label>
                    <input type="text" class="daisy-input daisy-input-bordered" :value="currentPreview.title">
                  </div>
                  <div class="daisy-form-control">
                    <label class="daisy-label">
                      <span class="daisy-label-text">描述</span>
                    </label>
                    <textarea class="daisy-textarea daisy-textarea-bordered" rows="3" v-model="currentPreview.description"></textarea>
                  </div>
                  <div class="daisy-form-control">
                    <label class="daisy-label">
                      <span class="daisy-label-text">角色</span>
                    </label>
                    <select class="daisy-select daisy-select-bordered">
                      <option>分析师</option>
                      <option>协调员</option>
                      <option>专家</option>
                    </select>
                  </div>
                </div>
              </div>
              
              <!-- 嵌入智能体编辑页面 -->
              <div class="mt-6 border border-gray-200 rounded-lg">
                <div class="bg-gray-50 p-3 border-b border-gray-200">
                  <h5 class="font-medium text-gray-700 flex items-center">
                    <i class="fas fa-code mr-2 text-purple-500"></i>智能体编辑器
                  </h5>
                </div>
                <div class="h-96 p-4 flex items-center justify-center bg-gray-100">
                  <div class="text-center">
                    <i class="fas fa-robot text-4xl mb-3 text-purple-500"></i>
                    <p class="text-gray-600">这里将嵌入智能体编辑页面</p>
                    <button class="daisy-btn daisy-btn-sm daisy-btn-primary mt-3">
                      <i class="fas fa-external-link-alt mr-1"></i> 打开编辑器
                    </button>
                  </div>
                </div>
              </div>
            </div>
          </div>
          
          <!-- 实例预览 -->
          <div v-else-if="previewType === 'instance'" class="bg-white rounded-lg shadow-sm p-5">
            <div class="prose max-w-none">
              <h3 class="flex items-center">
                <i class="fas fa-cube text-blue-500 mr-2"></i>
                {{ currentPreview.title || '新建实例' }} - 实例编辑
              </h3>
              <div class="bg-gray-50 p-3 rounded-lg mb-4">
                <p class="text-sm text-gray-600">{{ currentPreview.description || '这是一个可自定义的实例，用于模拟特定场景下的运行情况。' }}</p>
              </div>
              <div class="border border-gray-200 rounded-lg p-4">
                <h4 class="text-lg font-medium mb-3">实例配置</h4>
                <div class="space-y-4">
                  <div class="daisy-form-control">
                    <label class="daisy-label">
                      <span class="daisy-label-text">实例名称</span>
                    </label>
                    <input type="text" class="daisy-input daisy-input-bordered" :value="currentPreview.title">
                  </div>
                  <div class="daisy-form-control">
                    <label class="daisy-label">
                      <span class="daisy-label-text">描述</span>
                    </label>
                    <textarea class="daisy-textarea daisy-textarea-bordered" rows="3" v-model="currentPreview.description"></textarea>
                  </div>
                  <div class="daisy-form-control">
                    <label class="daisy-label">
                      <span class="daisy-label-text">类型</span>
                    </label>
                    <select class="daisy-select daisy-select-bordered">
                      <option>演习实例</option>
                      <option>训练实例</option>
                      <option>测试实例</option>
                    </select>
                  </div>
                </div>
              </div>
              
              <!-- 嵌入实例编辑页面 -->
              <div class="mt-6 border border-gray-200 rounded-lg">
                <div class="bg-gray-50 p-3 border-b border-gray-200">
                  <h5 class="font-medium text-gray-700 flex items-center">
                    <i class="fas fa-cogs mr-2 text-blue-500"></i>实例编辑器
                  </h5>
                </div>
                <div class="h-96 p-4 flex items-center justify-center bg-gray-100">
                  <div class="text-center">
                    <i class="fas fa-cube text-4xl mb-3 text-blue-500"></i>
                    <p class="text-gray-600">这里将嵌入实例编辑页面</p>
                    <button class="daisy-btn daisy-btn-sm daisy-btn-primary mt-3">
                      <i class="fas fa-external-link-alt mr-1"></i> 打开编辑器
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
</template>

<script setup>
import { ref, nextTick, onMounted,computed } from 'vue';
import { useRoute } from 'vue-router';
import MarkdownIt from 'markdown-it';
import hljs from 'highlight.js';
import 'highlight.js/styles/atom-one-dark.css';
import { saveConversation } from '../../utils/cesium';
import PDFView from './PDFView.vue';
import mammoth from 'mammoth';

//主页显示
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

const route = useRoute();
const isEditingTitle = ref(false);
const titleInput = ref(null);
const chatMessages = ref(null);
const newMessage = ref('');
const showPreview = ref(false);
const previewType = ref('');
const previewTitle = ref('');
const currentPreview = ref({});
const uploadFileList = ref([]);
const isStreaming = ref(false);
let currentController = null;
let isShowDetails = ref(true);

// HTML预览相关状态
const htmlPreviewMode = ref('render'); // 'render' 或 'source'
const htmlIframeKey = ref(0);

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

// 示例消息数据
const messages = ref([]);

//想定主页内容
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
  console.log('文件已添加到上传列表:', file.file.name);
}

// 删除主页文件
const handleRemoveFile = (file) => {
  const index = fileList.value.findIndex(item => item.uid === file.uid);
  if (index > -1) {
    fileList.value.splice(index, 1);
  }
}

// 设置当前标签
const setActiveTab = (tab) => {
  activeTab.value = tab;
};

// 设置快捷任务到输入框
const setTask = (task) => {
  userInput.value = task;
};

let conversationId = ref('');

// 通用聊天请求处理函数
const handleChatRequest = async (messageContent, files = [], aiMessageIndex) => {
  try {
    // 设置正在流式响应状态
    isStreaming.value = true;
    
    // 创建新的 AbortController 用于终止请求
    currentController = new AbortController();
    const signal = currentController.signal;
    
    // 使用FormData来发送文件和消息内容
    const formData = new FormData();
    formData.append('content', messageContent);
    formData.append('botId', window.AI_BOT_ID_1);
    formData.append('conversationId', conversationId.value);
    
    // 如果有文件，直接添加源文件到FormData
    if (files.length > 0) {
      console.log('正在处理文件上传，文件数量:', files.length);
      files.forEach((fileItem, index) => {
        // 获取文件对象
        const fileObj = fileItem.file || fileItem.originalFile;
        if (fileObj) {
          formData.append(`files[${index}]`, fileObj, fileObj.name);
          console.log(`添加文件 ${index}:`, fileObj.name);
        } else {
          console.warn(`文件 ${index} 没有文件对象:`, fileItem.name);
        }
      });
    }
    
    // 获取token
    const token = sessionStorage.getItem('token');
    
    // 发送请求
    const response = await fetch(`${window.BaseUrl}/lavic-core/chat`, {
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
    let buffer = '';
    let accumulatedContent = '';
    let filesInCurrentMessage = [];
    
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
              console.log('收到SSE消息:', messageData);
              
              // 处理不同类型的消息
              if (messageData.type) {
                try {
                  // 处理step_info类型 - 思考过程
                  if (messageData.type === 'step_info' && messageData.content) {
                    if (messages.value[aiMessageIndex]) {
                      // 初始化items数组
                      if (!messages.value[aiMessageIndex].items) {
                        messages.value[aiMessageIndex].items = [];
                      }
                      
                      // 添加思考过程项
                      messages.value[aiMessageIndex].items.push({
                        type: 'thinking',
                        content: messageData.content
                      });
                    }
                  } 
                  // 处理step_file类型 - 文件
                  else if (messageData.type === 'step_file' && messageData.content) {
                    const fileContent = messageData.content;
                    
                    if (typeof fileContent === 'object' && fileContent.sourceFileName) {
                      // 创建文件对象
                      const file = {
                        name: fileContent.sourceFileName,
                        size: formatFileSize(parseInt(fileContent.sourceFileSize || 0)),
                        type: fileContent.sourceFileType, // 优先使用sourceFileType
                        url: fileContent.sourceFileUrl || '',
                        content: fileContent.sourceFileContent || ''
                      };
                      
                      // 将文件添加到当前消息的文件列表中
                      filesInCurrentMessage.push(file);
                      
                      // 初始化items数组
                      if (messages.value[aiMessageIndex]) {
                        if (!messages.value[aiMessageIndex].items) {
                          messages.value[aiMessageIndex].items = [];
                        }
                        
                        // 添加文件项
                        messages.value[aiMessageIndex].items.push({
                          type: 'file',
                          file: file
                        });
                        
                        // 更新消息类型和文件列表（兼容旧格式）
                        messages.value[aiMessageIndex].type = 'mixed';
                        messages.value[aiMessageIndex].files = [...filesInCurrentMessage];
                      }
                    }
                  } 
                  // 处理final_result类型 - 最终答案
                  else if (messageData.type === 'final_result' && messageData.content) {
                    if (messages.value[aiMessageIndex]) {
                      // 初始化items数组
                      if (!messages.value[aiMessageIndex].items) {
                        messages.value[aiMessageIndex].items = [];
                      }
                      
                      // 添加答案项
                      messages.value[aiMessageIndex].items.push({
                        type: 'answer',
                        content: messageData.content
                      });
                      
                      // 兼容旧格式
                      messages.value[aiMessageIndex].content = messageData.content;
                      
                      // 如果没有其他内容，则根据是否有文件决定消息类型
                      if (filesInCurrentMessage.length > 0) {
                        messages.value[aiMessageIndex].type = 'mixed';
                        messages.value[aiMessageIndex].files = [...filesInCurrentMessage];
                      } else {
                        messages.value[aiMessageIndex].type = 'text';
                      }
                      isCompleted = true;
                    }
                  }
                } catch (error) {
                  console.error('处理新格式响应失败:', error);
                  if (messages.value[aiMessageIndex]) {
                    messages.value[aiMessageIndex].content = '处理响应失败，格式异常';
                  }
                }
                continue;
              }
              
              // 处理旧格式的Create类型响应
              if (messageData.message) {
                try {
                  const assistantMessage = messageData.message;
                  if (assistantMessage && assistantMessage.role === 'assistant' && assistantMessage.content) {
                    const { content, reasoning } = parseCreateContent(assistantMessage.content);
                    
                    // 更新消息内容
                    if (messages.value[aiMessageIndex]) {
                      messages.value[aiMessageIndex].content = content || '处理响应失败';
                      
                      if (reasoning) {
                        messages.value[aiMessageIndex].reasoning = reasoning;
                        messages.value[aiMessageIndex].collapeOpen = true;
                      }
                    }
                    
                    if (content) {
                      isCompleted = true;
                    }
                  }
                } catch (error) {
                  console.error('处理Create响应失败:', error);
                  if (messages.value[aiMessageIndex]) {
                    messages.value[aiMessageIndex].content = '处理响应失败，格式异常';
                  }
                }
                continue;
              }
              
              // 处理普通的文本响应
              if (messageData.type === 'answer') {
                // 累加内容
                accumulatedContent += messageData.content;
                
                // 更新消息
                if (messages.value[aiMessageIndex]) {
                  messages.value[aiMessageIndex].content = accumulatedContent || '正在生成回复...';
                  // 处理思维链
                  if (messageData.reasoning_content) {
                    messages.value[aiMessageIndex].reasoning += messageData.reasoning_content;
                  }
                  messages.value[aiMessageIndex].collapeOpen = true;
                }
              }
            }
          }
        }
      }
      
      // 确保最终消息不显示"正在生成回复..."
      if (messages.value[aiMessageIndex]) {
        const finalMsg = messages.value[aiMessageIndex];
        if (finalMsg.content === '正在思考中...' || finalMsg.content === '正在生成回复...') {
          finalMsg.content = accumulatedContent.trim() || '抱歉，未能获取到完整回答。请稍后再试。';
        }
        
        // 如果有收集到文件但没有设置类型，确保设置为mixed
        if (filesInCurrentMessage.length > 0 && finalMsg.type === 'text') {
          finalMsg.type = 'mixed';
          finalMsg.files = [...filesInCurrentMessage];
        }
      }
      
    } catch (error) {
      if (error.name === 'AbortError') {
        if (messages.value[aiMessageIndex]) {
          messages.value[aiMessageIndex].content = '对话已被终止。如需继续，请重新发送问题。';
        }
      } else {
        console.error('读取流数据错误:', error);
        // 确保不会显示"正在生成回复..."
        if (messages.value[aiMessageIndex]) {
          const currentContent = messages.value[aiMessageIndex].content;
          if (currentContent === '正在生成回复...' || currentContent === '正在思考中...') {
            messages.value[aiMessageIndex].content = '连接中断，请刷新页面后重试。';
          }
        }
      }
      throw error;
    } finally {
      reader.releaseLock();
    }
    
  } catch (error) {
    if (error.name !== 'AbortError') {
      console.error('聊天请求失败:', error);
      // 如果请求失败，可以在此处理错误状态
      // 更新AI消息显示错误
      if (messages.value[aiMessageIndex]) {
        const aiMessage = messages.value[aiMessageIndex];
        if (!aiMessage.content || aiMessage.content === '正在思考中...') {
          aiMessage.content = '请求失败，可能是网络问题或服务器繁忙。请稍后再试。';
        }
      }
    }
  } finally {
    isStreaming.value = false;
    currentController = null;
    
    // 滚动到最新消息
    nextTick(() => {
      if (chatMessages.value) {
        chatMessages.value.scrollTop = chatMessages.value.scrollHeight;
      }
    });
  }
};
const conversName = ref('');
// 提交任务
const submitTask = async () => {
  if (userInput.value.trim() || fileList.value.length > 0) {
    // 收集上传的文件
    const uploadedFiles = fileList.value.map((file) => {
      return {
        name: file.name,
        type: file.file.type || getFileType(file.name),
        size: formatFileSize(file.file.size),
        url: file.url || URL.createObjectURL(file.file),
        file: file.file // 保存原始文件对象
      };
    });
    
    try {
      // 调用创建会话API
      const res = await saveConversation({
        botId: window.AI_BOT_ID_1
      });
      conversationId.value = res.data.conversationId;
      conversName.value = res.data.createOn + '的对话';
      // 创建包含文本和文件的单一消息
      messages.value.push({
        type: uploadedFiles.length > 0 ? 'mixed' : 'text',
        time: new Date().toLocaleTimeString('zh-CN', { hour: '2-digit', minute: '2-digit' }),
        content: userInput.value.trim() || (uploadedFiles.length > 0 ? '发送了文件' : ''),
        files: uploadedFiles.length > 0 ? uploadedFiles : undefined,
        isUser: true
      });
      
      // 保存用户输入内容用于发送请求
      const messageContent = userInput.value;
      
      // 清空输入和文件列表
      userInput.value = '';
      fileList.value = [];
      
      // 切换到详情视图
      isShowDetails.value = false;
      
      // 确保视图更新后滚动到最新消息
      nextTick(() => {
        if (chatMessages.value) {
          chatMessages.value.scrollTop = chatMessages.value.scrollHeight;
        }
      });
      
      // 创建AI回复占位消息
      const aiMessageIndex = messages.value.push({
        type: 'text',
        time: new Date().toLocaleTimeString('zh-CN', { hour: '2-digit', minute: '2-digit' }),
        content: '正在思考中...',
        reasoning: '',
        collapeOpen: false
      }) - 1;
      
      // 调用通用聊天请求函数
      await handleChatRequest(messageContent, uploadedFiles, aiMessageIndex);
      
    } catch (error) {
      console.error('提交任务失败:', error);
      // 处理错误状态
    }
  }
};

// 开始编辑标题
const startEditingTitle = () => {
  isEditingTitle.value = true;
  nextTick(() => {
    titleInput.value.focus();
  });
};

// 完成标题编辑
const finishEditingTitle = () => {
  isEditingTitle.value = false;
};

// 处理文件上传
const handleUploadFile = (file) => {
  // 将文件添加到上传列表
  uploadFileList.value.push({
    uid: Date.now() + Math.random().toString(36).substring(2),
    name: file.file.name,
    status: 'done',
    size: formatFileSize(file.file.size),
    file: file.file,
    url: URL.createObjectURL(file.file)
  });
};

// 删除详情页上传文件
const handleRemoveUploadFile = (file) => {
  const index = uploadFileList.value.findIndex(item => item.uid === file.uid);
  if (index > -1) {
    uploadFileList.value.splice(index, 1);
  }
};

// 格式化文件大小
const formatFileSize = (bytes) => {
  if (!bytes || isNaN(bytes)) return '未知大小';
  if (bytes < 1024) return bytes + 'B';
  else if (bytes < 1024 * 1024) return (bytes / 1024).toFixed(1) + 'KB';
  else if (bytes < 1024 * 1024 * 1024) return (bytes / (1024 * 1024)).toFixed(1) + 'MB';
  else return (bytes / (1024 * 1024 * 1024)).toFixed(1) + 'GB';
};

// 发送消息
const sendMessage = async () => {
  if (newMessage.value.trim() || uploadFileList.value.length > 0) {
    // 处理文件
    const uploadedFiles = [];
    if (uploadFileList.value.length > 0) {
      uploadFileList.value.forEach(file => {
        uploadedFiles.push({
          name: file.name,
          size: file.size,
          type: getFileType(file.name),
          url: file.url,
          file: file.file
        });
      });
    }
    
    // 创建包含文本和文件的单一消息
    messages.value.push({
      type: uploadedFiles.length > 0 ? 'mixed' : 'text',
      time: new Date().toLocaleTimeString('zh-CN', { hour: '2-digit', minute: '2-digit' }),
      content: newMessage.value.trim() || (uploadedFiles.length > 0 ? '发送了文件' : ''),
      files: uploadedFiles.length > 0 ? uploadedFiles : undefined,
      isUser: true
    });
    
    // 保存用户消息内容
    const userMessageContent = newMessage.value;
    
    // 清空输入框
    newMessage.value = '';
    
    // 清空上传列表
    uploadFileList.value = [];
    
    // 滚动到最新消息
    nextTick(() => {
      if (chatMessages.value) {
        chatMessages.value.scrollTop = chatMessages.value.scrollHeight;
      }
    });
    
    // 创建AI回复占位消息
    const aiMessageIndex = messages.value.push({
      type: 'text',
      time: new Date().toLocaleTimeString('zh-CN', { hour: '2-digit', minute: '2-digit' }),
      content: '正在思考中...',
      reasoning: '',
      collapeOpen: false
    }) - 1;

    // 调用通用聊天请求函数
    await handleChatRequest(userMessageContent, uploadedFiles, aiMessageIndex);
  }
};

// 终止正在进行的流式响应
const stopStreaming = () => {
  if (currentController) {
    // 终止当前请求
    currentController.abort();
    
    // 设置状态为非请求中
    isStreaming.value = false;
    currentController = null;
    
    // 找到最后一个AI消息并更新其内容
    const aiMessages = messages.value.filter(m => m.type === 'text' && !m.isUser);
    if (aiMessages.length > 0) {
      const lastAiMessage = aiMessages[aiMessages.length - 1];
      if (lastAiMessage.content === '正在思考中...' || lastAiMessage.content === '正在生成回复...') {
        lastAiMessage.content = '对话已被终止。如需继续，请重新发送问题。';
      }
    }
  }
};

// 解析SSE数据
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

// 解析Create类型的内容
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

// 预览文件
const previewFile = async (file) => {

  showPreview.value = true;
  previewType.value = 'file';
  previewTitle.value = file.name;
  
  // 文件来源可能是聊天记录或上传预览
  const fileObj = file.file || file;
  
  currentPreview.value = {
    name: file.name,
    type: file.type || getFileType(file.name),
    size: file.size,
    url: file.url,
    content: file.content || '正在加载文件内容...'
  };
  
  // 对于PDF文件，确保URL可以在iframe中显示
  if (currentPreview.value.type === 'pdf' && currentPreview.value.url) {
    currentPreview.value.content = '';
    return;
  }
  
  // 如果是图片，不需要额外处理内容
  if (currentPreview.value.type === 'image') {
    currentPreview.value.content = '';
    return;
  }
  
  // 如果已经有内容（从step_file类型的消息中获取的），则直接使用
  if (file.content) {
    currentPreview.value.content = file.content;
    // 对于HTML文件，重置预览模式为渲染模式
    if (currentPreview.value.type === 'html') {
      htmlPreviewMode.value = 'render';
    }
    return;
  }
  if (fileObj && ['docx', 'doc', 'text', 'code', 'md', 'html'].includes(currentPreview.value.type)) {
    if (typeof fileObj === 'string' || fileObj instanceof String) {
      currentPreview.value.content = fileObj;
    } else if (fileObj instanceof File || fileObj instanceof Blob) {
      
      // 对于Word文档，使用mammoth库读取
      if ((currentPreview.value.type === 'docx' || currentPreview.value.type === 'doc') && 
          (fileObj.type.includes('word') || fileObj.type.includes('officedocument') || 
           file.name.toLowerCase().endsWith('.docx') || file.name.toLowerCase().endsWith('.doc'))) {
        try {
          const arrayBuffer = await fileObj.arrayBuffer();
          const result = await mammoth.convertToHtml({ arrayBuffer });
          currentPreview.value.content = result.value;
        } catch (error) {
          console.error('读取Word文档失败:', error);
          currentPreview.value.content = '无法读取Word文档内容，请确认文件格式正确。错误信息: ' + error.message;
        }
        return;
      }
      
      // 对于其他文本文件，使用FileReader
      const reader = new FileReader();
      reader.onload = (e) => {
        try {
          currentPreview.value.content = e.target.result;
        } catch (error) {
          currentPreview.value.content = '无法读取文件内容';
          console.error('读取文件失败:', error);
        }
      };
      reader.onerror = () => {
        currentPreview.value.content = '读取文件失败';
      };
      
      // 尝试读取为文本
      reader.readAsText(fileObj);
    } else if (typeof fileObj === 'object' && fileObj.url) {
      // 对于Word文档，从URL获取文件并用mammoth处理
      if ((currentPreview.value.type === 'docx' || currentPreview.value.type === 'doc') && 
          (file.name.toLowerCase().endsWith('.docx') || file.name.toLowerCase().endsWith('.doc'))) {
        try {
          const response = await fetch(fileObj.url);
          if (!response.ok) {
            throw new Error(`HTTP error! status: ${response.status}`);
          }
          const arrayBuffer = await response.arrayBuffer();
          
          const result = await mammoth.convertToHtml({ arrayBuffer });
          
          currentPreview.value.content = result.value;
        } catch (error) {
          console.error('从URL读取Word文档失败:', error);
          currentPreview.value.content = '无法从URL读取Word文档内容。错误信息: ' + error.message;
        }
        return;
      }
      
      // 对于其他类型的文件，从URL获取文本内容
      try {
        const response = await fetch(fileObj.url);
        if (!response.ok) {
          throw new Error(`HTTP error! status: ${response.status}`);
        }
        const textContent = await response.text();
        currentPreview.value.content = textContent;
      } catch (error) {
        console.error('从URL读取文件失败:', error);
        currentPreview.value.content = '无法从URL读取文件内容。错误信息: ' + error.message;
      }
    } else {
      currentPreview.value.content = '无法读取此文件的内容';
    }
  } else {
    console.log('原因: fileObj=' + !!fileObj + ', 类型支持=' + ['docx', 'doc', 'text', 'code', 'md', 'html'].includes(currentPreview.value.type));
    currentPreview.value.content = '无法读取此文件的内容';
  }
};

// 预览卡片（想定或智能体）
const previewCard = (card) => {
  showPreview.value = true;
  previewType.value = card.type;
  previewTitle.value = card.title;
  currentPreview.value = card;
};

// 关闭预览
const closePreview = () => {
  showPreview.value = false;
};

// 获取文件图标
const getFileIcon = (type) => {
  const icons = {
    'document': 'fas fa-file-word',
    'image': 'fas fa-file-image',
    'spreadsheet': 'fas fa-file-excel',
    'pdf': 'fas fa-file-pdf',
    'md': 'fab fa-markdown',
    'html': 'fab fa-html5',
    'text': 'fas fa-file-alt',
    'code': 'fas fa-file-code',
    'default': 'fas fa-file',
    'docx': 'fas fa-file-word',
    'doc': 'fas fa-file-word'
  };
  
  return icons[type] || icons.default;
};

// 获取卡片图标
const getCardIcon = (type) => {
  const icons = {
    'situation': 'fas fa-globe-asia',
    'agent': 'fas fa-microchip',
    'instance': 'fas fa-cube'
  };
  
  return icons[type] || icons.situation;
};

// 获取卡片徽章类型
const getCardBadgeClass = (type) => {
  const classes = {
    'situation': 'daisy-badge-success',
    'agent': 'daisy-badge-primary',
    'instance': 'daisy-badge-info'
  };
  
  return classes[type] || classes.situation;
};

// 获取卡片类型名称
const getCardTypeName = (type) => {
  const names = {
    'situation': '想定',
    'agent': '智能体',
    'instance': '实例'
  };
  
  return names[type] || names.situation;
};

// 获取文件类型
const getFileType = (fileName) => {
  if (!fileName) return 'default';
  
  const extension = fileName.split('.').pop().toLowerCase();
  const types = {
    'doc': 'doc',
    'docx': 'docx',
    'txt': 'text',
    'md': 'markdown',
    'markdown': 'markdown',
    'pdf': 'pdf',
    'jpg': 'image',
    'jpeg': 'image',
    'png': 'image',
    'gif': 'image',
    'svg': 'image',
    'xlsx': 'spreadsheet',
    'xls': 'spreadsheet',
    'json': 'code',
    'js': 'code',
    'html': 'html',
    'htm': 'html',
    'css': 'code',
    'py': 'code'
  };
  return types[extension] || 'default';
};

// 渲染Markdown内容
const renderMarkdown = (content) => {
  if (!content) return '';
  return md.render(content);
};

// 移除文件
const removeFile = (index) => {
  uploadFileList.value.splice(index, 1);
};

// 格式化内容，使用markdown渲染
const formatContent = (content) => {
  if (!content) return '';
  
  // 确保content是字符串类型
  if (typeof content !== 'string') {
    return String(content);
  }
  
  // 使用markdown-it渲染内容
  return md.render(content);
};

// 预览上传文件
const previewUploadFile = async (file) => {
  showPreview.value = true;
  previewType.value = 'file';
  previewTitle.value = file.name;
  
  // 创建预览对象
  currentPreview.value = {
    name: file.name,
    type: getFileType(file.name),
    size: formatFileSize(file.file.size),
    url: file.url || URL.createObjectURL(file.file),
    content: '正在加载文件内容...'
  };
  
  // 如果是图片或PDF，不需要额外处理内容
  if (['image', 'pdf'].includes(currentPreview.value.type)) {
    currentPreview.value.content = '';
    return;
  }

  if (['docx', 'doc', 'text', 'code', 'md'].includes(currentPreview.value.type)) {
    // 对于Word文档，使用mammoth库读取
    if ((currentPreview.value.type === 'docx' || currentPreview.value.type === 'doc') && 
        (file.file.type.includes('word') || file.file.type.includes('officedocument') || 
         file.name.toLowerCase().endsWith('.docx') || file.name.toLowerCase().endsWith('.doc'))) {
      
      try {
        const arrayBuffer = await file.file.arrayBuffer();
        const result = await mammoth.convertToHtml({ arrayBuffer });
        currentPreview.value.content = result.value;
        if (result.messages && result.messages.length > 0) {
          console.warn('Mammoth转换警告:', result.messages);
        }
      } catch (error) {
        console.error('读取Word文档失败:', error);
        currentPreview.value.content = '无法读取Word文档内容，请确认文件格式正确。错误信息: ' + error.message;
      }
      return;
    }
    
    // 对于其他文本文件，使用FileReader
    const reader = new FileReader();
    reader.onload = (e) => {
      try {
        currentPreview.value.content = e.target.result;
      } catch (error) {
        currentPreview.value.content = '无法读取文件内容';
        console.error('读取文件失败:', error);
      }
    };
    reader.onerror = () => {
      currentPreview.value.content = '读取文件失败';
      console.error('FileReader读取错误');
    };
    
    // 尝试读取为文本
    reader.readAsText(file.file);
  } else {
    console.log('文件类型不在支持列表中:', currentPreview.value.type);
    currentPreview.value.content = '无法读取此文件的内容';
  }
};

// 下载文件
const downloadFile = (file) => {
  if (file.url) {
    const link = document.createElement('a');
    link.href = file.url;
    link.download = file.name;
    document.body.appendChild(link);
    link.click();
    document.body.removeChild(link);
  } else {
    console.error('无法下载文件，URL不存在');
  }
};

onMounted(() => {
  // 初始化时滚动到最新消息
  if (chatMessages.value) {
    chatMessages.value.scrollTop = chatMessages.value.scrollHeight;
  }
  
  // 检查路由参数，如果有conversationId，则加载之前的会话
  if (route.query.conversationId) {
    conversationId.value = route.query.conversationId;
    isShowDetails.value = false; // 直接显示对话详情
    
    // 这里可以添加加载历史消息的逻辑
    // loadConversationHistory(conversationId.value);
  }
});

// 处理键盘快捷键
const handleKeyDown = (event) => {
  // Enter发送，Shift+Enter换行
  if (event.key === 'Enter') {
    if (!event.shiftKey) {
      // 如果按下Enter但没有按Shift，则发送消息
      event.preventDefault(); // 阻止默认的换行行为
      if (newMessage.value.trim() || uploadFileList.value.length > 0) {
        sendMessage();
      }
    }
    // 如果同时按下Shift+Enter，则使用默认行为（插入换行符）
  }
};

// 处理主页输入框的键盘事件
const handleMainKeyDown = (event) => {
  // Enter发送，Shift+Enter换行
  if (event.key === 'Enter') {
    if (!event.shiftKey) {
      // 如果按下Enter但没有按Shift，则提交任务
      event.preventDefault(); // 阻止默认的换行行为
      if (userInput.value.trim() || fileList.value.length > 0) {
        submitTask();
      }
    }
    // 如果同时按下Shift+Enter，则使用默认行为（插入换行符）
  }
};

</script>

<style>
.chat-container {
  height: 100vh;
  overflow: hidden;
}

.chat-messages {
  height: calc(100% - 220px);
  overflow-y: auto;
  padding: 1rem;
}

.preview-container {
  height: 100vh;
  overflow-y: auto;
}

.task-list {
  max-height: 0;
  overflow: hidden;
  transition: max-height 0.3s ease;
}

.task-list.expanded {
  max-height: 200px;
}

.clickable {
  cursor: pointer;
  transition: transform 0.2s, box-shadow 0.2s;
}

.clickable:hover {
  transform: translateY(-2px);
  box-shadow: 0 4px 6px -1px rgba(0, 0, 0, 0.1), 0 2px 4px -1px rgba(0, 0, 0, 0.06);
}

.message {
  animation: fadeIn 0.3s ease-in;
}

@keyframes fadeIn {
  from { opacity: 0; transform: translateY(10px); }
  to { opacity: 1; transform: translateY(0); }
}

.attachment-item {
  transition: background-color 0.2s;
}

.attachment-item:hover {
  background-color: rgba(59, 130, 246, 0.1);
}

.task-item {
  transition: background-color 0.2s;
}

.task-item:hover {
  background-color: rgba(59, 130, 246, 0.05);
}

/* 自定义滚动条 */
::-webkit-scrollbar {
  width: 8px;
}

::-webkit-scrollbar-track {
  background: var(--color-neutral-100);
}

::-webkit-scrollbar-thumb {
  background: var(--color-neutral-500);
  border-radius: 4px;
}

::-webkit-scrollbar-thumb:hover {
  background: var(--color-neutral-600);
}

/* Markdown样式 */
.text-gray-700 p {
  margin-bottom: 1rem;
}

/* 加载动画 */
.loading-icon {
  display: inline-flex;
  align-items: center;
  margin-left: 4px;
  color: #6b7280;
  font-size: 1rem;
}

/* 代码块样式 */
.code-block {
  position: relative;
  margin: 1rem 0;
}

.code-content {
  margin: 0;
  padding: 1rem;
  border-radius: 0.5rem;
  overflow-x: auto;
}

.scenarioCaseDetails .hljs {
  background-color: #1e293b;
  color: #e2e8f0;
  padding: 1rem;
  border-radius: 0.5rem;
}
</style>