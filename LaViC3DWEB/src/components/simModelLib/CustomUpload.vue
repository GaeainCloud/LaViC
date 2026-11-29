<template>
  <div class="custom-upload-container">
    <!-- 自定义上传区域 -->
    <div class="flex gap-4 items-center">
      <!-- 缩略图上传 -->
      <div class="form-control mb-4">
        <a-upload
          list-type="picture-card"
          accept="image/*"
          :max-count="1"
          v-model:file-list="thumbList" 
          @remove="(file) => handleRemove('thumbnail', file)" 
                    :customRequest="(options) => customRequest({...options, fileType: 'thumbnail'})">
          <div v-if="thumbList.length < 1">
            <i class="fas fa-upload"></i>
            <div class="ant-upload-text">上传缩略图</div>
          </div>
        </a-upload>
        <!-- 上传进度显示 -->
        <div v-if="uploadProgress > 0 && uploadProgress < 100" class="mt-2">
          <div class="text-sm text-gray-600 dark:text-gray-400 mb-1">上传进度: {{ uploadProgress }}%</div>
          <a-progress :percent="uploadProgress" size="small" />
        </div>
      </div>

      <!-- 地图图标上传 -->
      <div class="form-control mb-4">
        <a-upload
          list-type="picture-card"
          accept="image/*"
          :max-count="1"
          v-model:file-list="mapIconList" 
          @remove="(file) => handleRemove('mapIcon', file)" 
          :customRequest="(options) => customRequest({...options, fileType: 'mapIcon'})">
          <div v-if="mapIconList.length < 1">
            <i class="fas fa-upload"></i>
            <div class="ant-upload-text">上传地图图标</div>
          </div>
        </a-upload>
      </div>
    </div>

    <!-- 三维模型文件上传 -->
    <div class="form-control mb-4">
      <a-upload
        :multiple="false"
        :max-count="1"
        accept=".glb,.gltf"
        v-model:file-list="fileList"
        @change="handleChangeModel"
        @remove="(file) => handleRemove('model', file)"
        :customRequest="customRequest"
      >
        <button class="daisy-btn daisy-btn-primary daisy-btn-sm">
          <i class="fas fa-upload mr-2"></i>
          上传三维模型文件 (最多1个)
        </button>
      </a-upload>
      
      <!-- 文件列表显示 -->
      <!-- <div v-if="fileList.length > 0" class="mt-2">
        <div v-for="file in fileList" :key="file.uid" class="flex items-center justify-between bg-gray-50 dark:bg-gray-700 p-2 rounded">
          <span class="text-sm">{{ file.name }}</span>
          <a-button size="small" type="text" @click="() => handleRemove('model')">
            <i class="fas fa-times"></i>
          </a-button>
        </div>
      </div> -->
    </div>
  </div>
</template>

<script setup>
import { ref, watch, onMounted } from 'vue';
import { message } from 'ant-design-vue';
import axios from 'axios';

// Props
const props = defineProps({
  // 初始文件数据
  initialData: {
    type: Object,
    default: () => ({
      thumbnailData: null,
      mapIconData: null, 
      modelUrlData: null
    })
  },
  // 是否禁用
  disabled: {
    type: Boolean,
    default: false
  }
});

// Emits
const emit = defineEmits(['update:data', 'change']);

// 响应式数据
const thumbList = ref([]);
const mapIconList = ref([]);
const fileList = ref([]);
const uploadProgress = ref(0);

// 上传数据
const uploadData = ref({
  thumbnailData: null,
  mapIconData: null,
  modelUrlData: null
});

// 获取请求类型和基础URL
const getRequestConfig = () => {
  const requestType = window.requestType === 'unified' ? 'lavic-core' : 'lavic_model';
  const baseURL = window.BaseUrl || '';
  return { requestType, baseURL };
};

// 处理三维模型文件变化
const handleChangeModel = (info) => {
  if (info.fileList.length > 1) {
    // 限制只能上传一个文件
    info.fileList = info.fileList.slice(-1);
    message.warning('三维模型文件最多只能上传1个');
  }
  fileList.value = info.fileList;
};

// 处理文件删除
const handleRemove = (type, _file) => {
  switch (type) {
    case 'thumbnail':
      thumbList.value = [];
      uploadData.value.thumbnailData = null;
      break;
    case 'mapIcon':
      mapIconList.value = [];
      uploadData.value.mapIconData = null;
      break;
    case 'model':
      fileList.value = [];
      uploadData.value.modelUrlData = null;
      break;
  }
  emitUpdate();
  return true; // 允许删除
};

// 自定义上传请求
const customRequest = (options) => {
  const { file, onProgress, onSuccess, onError } = options;
  
  if (props.disabled) {
    onError(new Error('上传已禁用'));
    return;
  }
  
  const formData = new FormData();
  formData.append('file', file);
  
  const { requestType, baseURL } = getRequestConfig();
  
  axios.post(`${baseURL}/${requestType}/uploadDimModel`, formData, {
    headers: {
      'Authorization': 'admin-Token=' + sessionStorage.getItem('token'),
      'Content-Type': 'multipart/form-data'
    },
    onUploadProgress: progressEvent => {
      const percent = Math.round((progressEvent.loaded * 100) / progressEvent.total);
      uploadProgress.value = percent;
      onProgress({ percent });
    }
  }).then((res) => {
    if (res.data.code === 200) {
      // 根据文件类型保存到不同的字段，保存完整的文件信息
      if (file.type.startsWith('image/')) {
        if (options.fileType === 'thumbnail') {
          uploadData.value.thumbnailData = res.data.data;
        } else if (options.fileType === 'mapIcon') {
          uploadData.value.mapIconData = res.data.data;
        }
      } else {
        // 三维模型文件
        uploadData.value.modelUrlData = res.data.data;
      }
      
      onSuccess(res.data, file);
      message.success('上传成功');
      emitUpdate();
    } else {
      onError(new Error(res.data.message || '上传失败'));
      message.error(res.data.message || '上传失败');
    }
  }).catch((error) => {
    onError(error);
    message.error('上传失败：' + error.message);
  }).finally(() => {
    uploadProgress.value = 0;
  });
};

// 发出数据更新事件
const emitUpdate = () => {
  emit('update:data', uploadData.value);
  emit('change', uploadData.value);
};

// 清空所有上传数据
const clearAll = () => {
  thumbList.value = [];
  mapIconList.value = [];
  fileList.value = [];
  uploadData.value = {
    thumbnailData: null,
    mapIconData: null,
    modelUrlData: null
  };
  uploadProgress.value = 0;
  emitUpdate();
};

// 验证是否有必需的文件
const validate = () => {
  return uploadData.value.modelUrlData !== null;
};

// 根据上传数据设置文件列表显示
const setFileListFromData = (data) => {
  console.log('CustomUpload: 设置文件列表数据', data);
  
  // 设置缩略图文件列表
  if (data.thumbnailData && data.thumbnailData.url) {
    thumbList.value = [{
      uid: 'thumbnail-1',
      name: data.thumbnailData.ossSig || '缩略图文件',
      status: 'done',
      url: data.thumbnailData.url,
      response: data.thumbnailData
    }];
  } else {
    thumbList.value = [];
  }

  // 设置地图图标文件列表
  if (data.mapIconData && data.mapIconData.url) {
    mapIconList.value = [{
      uid: 'mapicon-1',
      name: data.mapIconData.ossSig || '地图图标文件',
      status: 'done',
      url: data.mapIconData.url,
      response: data.mapIconData
    }];
  } else {
    mapIconList.value = [];
  }

  // 设置三维模型文件列表
  if (data.modelUrlData && data.modelUrlData.url) {
    fileList.value = [{
      uid: 'model-1',
      name: data.modelUrlData.ossSig || '三维模型文件',
      status: 'done',
      url: data.modelUrlData.url,
      response: data.modelUrlData
    }];
  } else if (Array.isArray(data.modelUrlData) && data.modelUrlData.length > 0) {
    // 处理数组格式的情况
    const modelData = data.modelUrlData[0];
    fileList.value = [{
      uid: 'model-1',
      name: modelData.ossSig || '三维模型文件',
      status: 'done',
      url: modelData.url,
      response: modelData
    }];
  } else {
    fileList.value = [];
  }
};

// 初始化数据
onMounted(() => {
  if (props.initialData) {
    uploadData.value = { ...props.initialData };
    setFileListFromData(props.initialData);
  }
});

// 监听初始数据变化
watch(() => props.initialData, (newData) => {
  if (newData) {
    uploadData.value = { ...newData };
    setFileListFromData(newData);
  }
}, { deep: true, immediate: true });

// 暴露方法给父组件
defineExpose({
  clearAll,
  validate,
  uploadData
});
</script>

<style scoped>
.custom-upload-container {
  padding: 16px;
  background: #f9f9f9;
  border-radius: 8px;
  border: 1px dashed #d9d9d9;
}

.form-control {
  margin-bottom: 16px;
}

.label {
  display: block;
  margin-bottom: 8px;
  font-weight: 500;
}

.label-text {
  color: #333;
  font-size: 14px;
}

.text-red-500 {
  color: #ef4444;
}
</style> 