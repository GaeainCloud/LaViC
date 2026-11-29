<template>
    <div id="page-view" class="w-full h-full" style="overflow-y: auto;">
      <!-- 调试信息 -->
      <div v-if="showDebug" class="mb-4 p-3 bg-yellow-50 border border-yellow-200 rounded text-sm">
        <p><strong>调试信息:</strong></p>
        <p>原始URL: {{ state.source }}</p>
        <p>编码后URL: {{ encodedSource }}</p>
        <p>当前页: {{ state.pageNum }} / {{ state.numPages }}</p>
        <p>加载状态: {{ loadingStatus }}</p>
        <p>错误信息: {{ errorMessage }}</p>
        <p>组件状态: 加载中={{ isLoading }}, 有错误={{ hasError }}</p>
        <p>预览模式: {{ previewMode }}</p>
      </div>
      
      <!-- 预览模式切换 -->
      <!-- <div class="mb-4 p-3 bg-blue-50 border border-blue-200 rounded">
        <div class="flex items-center justify-between">
          <span class="text-sm font-medium text-blue-700">PDF预览模式:</span>
          <div class="flex space-x-2">
            <button 
              @click="switchPreviewMode('iframe')" 
              :class="['daisy-btn daisy-btn-xs', previewMode === 'iframe' ? 'daisy-btn-primary' : 'daisy-btn-outline']">
              iframe预览
            </button>
            <button 
              @click="switchPreviewMode('vue-pdf')" 
              :class="['daisy-btn daisy-btn-xs', previewMode === 'vue-pdf' ? 'daisy-btn-primary' : 'daisy-btn-outline']">
              vue-pdf预览
            </button>
            <button @click="toggleDebug" class="daisy-btn daisy-btn-xs daisy-btn-ghost">
              <i class="fas fa-bug"></i>
            </button>
          </div>
        </div>
      </div> -->
      
      <!-- iframe预览模式 -->
      <div v-if="previewMode === 'iframe'" style="height: 100%;">
        <div class="bg-white rounded-lg border border-gray-200 overflow-hidden h-full">
          <!-- <div class="bg-gray-50 px-4 py-2 border-b border-gray-200 flex justify-between items-center">
            <span class="text-sm font-medium text-gray-700">
              <i class="fas fa-file-pdf mr-2 text-red-500"></i>
              PDF文档预览 (iframe模式)
            </span>
            <div class="flex items-center space-x-2">
              <button @click="refreshIframe" class="daisy-btn daisy-btn-xs daisy-btn-ghost">
                <i class="fas fa-refresh"></i> 刷新
              </button>
              <button @click="openInNewTab" class="daisy-btn daisy-btn-xs daisy-btn-ghost">
                <i class="fas fa-external-link-alt"></i> 新窗口
              </button>
            </div>
          </div> -->
          <iframe 
            :key="iframeKey"
            :src="encodedSource" 
            style="width: 100%; height: 100%; border: none;"
            @load="onIframeLoad"
            @error="onIframeError"
          ></iframe>
        </div>
      </div>
      
      <!-- vue-pdf预览模式 -->
      <div v-else-if="previewMode === 'vue-pdf'">
        <!-- 加载状态 -->
        <div v-if="isLoading" class="flex items-center justify-center h-96 bg-gray-50">
          <div class="text-center">
            <div class="daisy-loading daisy-loading-spinner daisy-loading-lg text-primary mb-2"></div>
            <p class="text-gray-600">正在加载PDF...</p>
            <p class="text-sm text-gray-500">{{ loadingStatus }}</p>
          </div>
        </div>
        
        <!-- 错误状态 -->
        <div v-else-if="hasError" class="flex items-center justify-center h-96 bg-red-50">
          <div class="text-center text-red-600">
            <i class="fas fa-exclamation-triangle text-4xl mb-3"></i>
            <h3 class="text-lg font-semibold mb-2">vue-pdf加载失败</h3>
            <p class="mb-4">{{ errorMessage }}</p>
            <div class="space-y-2">
              <button @click="retryLoad" class="daisy-btn daisy-btn-sm daisy-btn-primary">
                <i class="fas fa-redo mr-1"></i> 重试
              </button>
              <button @click="switchPreviewMode('iframe')" class="daisy-btn daisy-btn-sm daisy-btn-outline">
                <i class="fas fa-eye mr-1"></i> 切换到iframe预览
              </button>
            </div>
          </div>
        </div>
        
        <!-- PDF内容 -->
        <div v-else-if="!isLoading && !hasError">
          <vue-pdf-embed 
            :source="encodedSource" 
            :page="state.pageNum" 
            textLayer
            @loaded="onPdfLoaded"
            @loading-failed="onLoadingFailed"
            @progress="onProgress"
            @rendered="onRendered"
            @render-failed="onRenderFailed"
            style="width: 100%; height: 100%;"
          />
          
          <!-- 页面控制 -->
          <div v-if="state.numPages > 1" class="flex justify-center items-center mt-4 space-x-4">
            <button 
              @click="prevPage" 
              :disabled="state.pageNum <= 1"
              class="daisy-btn daisy-btn-sm daisy-btn-outline"
            >
              <i class="fas fa-chevron-left"></i> 上一页
            </button>
            <span class="text-sm text-gray-600">
              {{ state.pageNum }} / {{ state.numPages }}
            </span>
            <button 
              @click="nextPage" 
              :disabled="state.pageNum >= state.numPages"
              class="daisy-btn daisy-btn-sm daisy-btn-outline"
            >
              下一页 <i class="fas fa-chevron-right"></i>
            </button>
          </div>
        </div>
      </div>
    </div>
</template>
   
<script setup>
import { reactive, onMounted, ref, watch, computed } from 'vue';
import VuePdfEmbed from 'vue-pdf-embed';

const props = defineProps({
  pdfUrl: {
    type: String,
    required: true
  }
});

const emit = defineEmits(['error', 'loaded']);

const isLoading = ref(true);
const hasError = ref(false);
const errorMessage = ref('');
const loadingStatus = ref('初始化中...');
const showDebug = ref(false);
const showIframePreview = ref(false);
const previewMode = ref('iframe');
const iframeKey = ref(0);

const state = reactive({
  source: props.pdfUrl, //预览pdf文件地址
  pageNum: 1, //当前页面
  numPages: 0 // 总页数
});

// 编码URL以处理中文字符
const encodedSource = computed(() => {
  if (!state.source) return '';
  
  try {
    // 先尝试解码URL，避免重复编码
    let processedUrl = state.source;
    
    // 检查URL是否已经被编码过
    if (/%[0-9A-F]{2}/i.test(processedUrl)) {
      try {
        // 如果已经编码，先解码
        processedUrl = decodeURIComponent(processedUrl);
        console.log('检测到已编码URL，解码后:', processedUrl);
      } catch (decodeError) {
        console.warn('URL解码失败，使用原始URL:', decodeError);
        processedUrl = state.source;
      }
    }
    
    // 解析URL各部分
    const url = new URL(processedUrl);
    
    // 分别处理路径的各个部分
    const pathSegments = url.pathname.split('/').map(segment => {
      // 只对包含中文字符的段进行编码
      if (/[\u4e00-\u9fa5]/.test(segment)) {
        return encodeURIComponent(segment);
      }
      return segment;
    });
    
    // 重新构建URL
    const finalUrl = `${url.protocol}//${url.host}${pathSegments.join('/')}${url.search}${url.hash}`;
    
    console.log('原始URL:', state.source);
    console.log('处理后URL:', finalUrl);
    return finalUrl;
    
  } catch (error) {
    console.warn('URL处理失败，使用原始URL:', error);
    return state.source;
  }
});

// 监听pdfUrl变化
watch(() => props.pdfUrl, (newUrl) => {
  console.log('PDF URL发生变化:', newUrl);
  if (newUrl) {
    state.source = newUrl;
    resetState();
  }
});

const resetState = () => {
  isLoading.value = true;
  hasError.value = false;
  errorMessage.value = '';
  showIframePreview.value = false;
  state.pageNum = 1;
  state.numPages = 0;
  loadingStatus.value = '重新加载中...';
};

const onPdfLoaded = (pdf) => {
  console.log('vue-pdf-embed加载完成:', pdf);
  isLoading.value = false;
  loadingStatus.value = '渲染完成';
  state.numPages = pdf.numPages;
  console.log('PDF总页数:', state.numPages);
  
  // 通知父组件PDF加载成功
  emit('loaded', { numPages: pdf.numPages });
};

const onLoadingFailed = (error) => {
  console.error('PDF加载失败:', error);
  isLoading.value = false;
  hasError.value = true;
  
  // 根据错误类型提供更友好的错误信息
  if (error.name === 'InvalidPDFException') {
    errorMessage.value = 'PDF文件格式无效或已损坏';
  } else if (error.name === 'MissingPDFException') {
    errorMessage.value = 'PDF文件不存在或无法访问';
  } else if (error.message && error.message.includes('CORS')) {
    errorMessage.value = '跨域访问被拒绝，请检查文件URL';
  } else if (error.message && error.message.includes('fetch')) {
    errorMessage.value = '网络请求失败，请检查网络连接';
  } else if (error.message && error.message.includes('404')) {
    errorMessage.value = 'PDF文件未找到(404)';
  } else {
    errorMessage.value = error.message || '未知错误';
  }
  
  loadingStatus.value = '加载失败: ' + errorMessage.value;
  
  // 通知父组件PDF加载失败
  emit('error', { message: errorMessage.value, originalError: error });
};

const onProgress = (progress) => {
  console.log('PDF加载进度:', progress);
  loadingStatus.value = `加载中... ${Math.round(progress * 100)}%`;
};

const onRendered = () => {
  console.log('PDF页面渲染完成');
  isLoading.value = false;
  loadingStatus.value = '页面渲染完成';
};

const onRenderFailed = (error) => {
  console.error('PDF渲染失败:', error);
  isLoading.value = false;
  hasError.value = true;
  errorMessage.value = '页面渲染失败: ' + (error.message || '未知错误');
  loadingStatus.value = '渲染失败: ' + errorMessage.value;
};

const retryLoad = () => {
  console.log('重试加载PDF');
  resetState();
};

const _toggleDebug = () => {
  showDebug.value = !showDebug.value;
};

const switchPreviewMode = (mode) => {
  console.log('切换预览模式到:', mode);
  previewMode.value = mode;
  if (mode === 'vue-pdf') {
    resetState();
  }
};

const _refreshIframe = () => {
  console.log('刷新iframe预览');
  iframeKey.value++;
};

const _openInNewTab = () => {
  console.log('在新窗口打开PDF');
  if (encodedSource.value) {
    window.open(encodedSource.value, '_blank');
  }
};

const onIframeLoad = () => {
  console.log('iframe加载成功');
};

const onIframeError = () => {
  console.log('iframe加载失败');
};

const prevPage = () => {
  if (state.pageNum > 1) {
    state.pageNum--;
  }
};

const nextPage = () => {
  if (state.pageNum < state.numPages) {
    state.pageNum++;
  }
};

onMounted(() => {
  console.log('PDFView组件挂载，PDF URL:', props.pdfUrl);
  console.log('编码后的URL:', encodedSource.value);
  console.log('默认预览模式:', previewMode.value);
  
  if (!props.pdfUrl) {
    isLoading.value = false;
    hasError.value = true;
    errorMessage.value = 'PDF URL未提供';
  } else {
    // 如果是iframe模式，直接设置为不加载状态
    if (previewMode.value === 'iframe') {
      isLoading.value = false;
      hasError.value = false;
    } else {
      // vue-pdf模式才需要超时检测
      setTimeout(() => {
        if (isLoading.value && previewMode.value === 'vue-pdf') {
          console.warn('PDF加载超时');
          isLoading.value = false;
          hasError.value = true;
          errorMessage.value = 'PDF加载超时，请尝试iframe预览模式';
          loadingStatus.value = '加载超时';
        }
      }, 10000); // 10秒超时
    }
  }
});
</script>