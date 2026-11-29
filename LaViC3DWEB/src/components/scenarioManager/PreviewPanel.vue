<template>
  <div class="w-1/2 bg-white preview-container">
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
        <button @click="$emit('close')" class="daisy-btn daisy-btn-sm daisy-btn-outline daisy-btn-error">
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
        <div v-else-if="currentPreview.type === 'md' || currentPreview.type === 'markdown'" class="prose max-w-none">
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
          <div v-if="currentPreview.content === '正在加载文件内容...'" class="flex items-center justify-center p-5">
            <div class="daisy-loading daisy-loading-spinner text-primary"></div>
            <span class="ml-2">{{ currentPreview.content }}</span>
          </div>
          <div v-else-if="currentPreview.content" class="mt-4 bg-white rounded-lg border border-gray-200 overflow-hidden">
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
            <div class="relative">
              <iframe 
                :src="currentPreview.url"
                frameborder="0"
                class="w-full border-none"
                style="height: 100vh; min-height: 400px;"
              ></iframe>
            </div>
          </div>
        </div>
        
        <!-- 其他文件类型 -->
        <div v-else class="p-6 bg-gray-50 rounded-lg text-center">
          <i :class="getFileIcon(currentPreview.type)" class="text-4xl mb-3"></i>
          <p class="font-medium text-lg">{{ currentPreview.name }}</p>
          <p class="text-sm text-gray-600 mb-4">{{ currentPreview.size }}</p>
          <p class="text-gray-600 mb-4">此文件类型不支持预览</p>
          <button class="daisy-btn daisy-btn-sm daisy-btn-primary" @click="downloadFile(currentPreview)">
            <i class="fas fa-download mr-1"></i> 下载文件
          </button>
        </div>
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
                <textarea class="daisy-textarea daisy-textarea-bordered" rows="3" :value="currentPreview.description"></textarea>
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
                <textarea class="daisy-textarea daisy-textarea-bordered" rows="3" :value="currentPreview.description"></textarea>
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
</template>

<script setup>

import MarkdownIt from 'markdown-it';
import hljs from 'highlight.js';
import PDFView from './PDFView.vue';

// Props
const _props = defineProps({
  previewType: {
    type: String,
    default: ''
  },
  previewTitle: {
    type: String,
    default: ''
  },
  currentPreview: {
    type: Object,
    default: () => ({})
  }
});

// Emits
const _emits = defineEmits(['close']);

// 内部状态

// 初始化 markdown-it
const md = new MarkdownIt({
  html: true,
  linkify: true,
  breaks: true,
  highlight: function (str, lang) {
    if (lang && hljs.getLanguage(lang)) {
      try {
        const highlighted = hljs.highlight(str, { language: lang, ignoreIllegals: true }).value;
        return `<div class="code-block">
                <pre class="code-content"><code class="hljs p-2 ${lang}">${highlighted}</code></pre>
              </div>`;
      } catch (error) {
        console.error('高亮失败:', error);
      }
    }
    return `<pre class="code-content"><code class="hljs">${md.utils.escapeHtml(str)}</code></pre>`;
  }
});

// 渲染Markdown内容
const renderMarkdown = (content) => {
  if (!content) return '';
  return md.render(content);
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

// 获取文件图标
const getFileIcon = (type) => {
  const icons = {
    'document': 'fas fa-file-word',
    'image': 'fas fa-file-image',
    'spreadsheet': 'fas fa-file-excel',
    'pdf': 'fas fa-file-pdf',
    'md': 'fab fa-markdown',
    'markdown': 'fab fa-markdown',
    'html': 'fab fa-html5',
    'text': 'fas fa-file-alt',
    'code': 'fas fa-file-code',
    'default': 'fas fa-file',
    'docx': 'fas fa-file-word',
    'doc': 'fas fa-file-word'
  };
  
  return icons[type] || icons.default;
};


</script>

<style scoped>
.preview-container {
  height: 100vh;
  overflow-y: auto;
}

/* 代码块样式 */
.code-block {
  position: relative;
  margin: 1rem 0;
}

.code-content {
  margin: 0;
  border-radius: 0.5rem;
  overflow-x: auto;
}

.hljs {
  background-color: #1e293b;
  color: #e2e8f0;
  border-radius: 0.5rem;
  width: 100%;
  max-width: 100%;
}
</style> 