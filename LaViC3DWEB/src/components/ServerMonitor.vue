<template>
  <!-- 服务器监控抽屉 -->
  <div class="daisy-drawer drawer-end">
    <input v-show="false" id="my-drawer-4" type="checkbox" class="drawer-toggle" />
    <div class="drawer-content">
      <!-- 内容区域为空，只需要通过CesiumModule中的按钮控制 -->
    </div>
    <div class="drawer-side" style="overflow-y: auto;">
      <label for="my-drawer-4" aria-label="close sidebar" class="drawer-overlay"></label>
      <div class="bg-white text-gray-800 min-h-full p-6 server-panel">
        <div class="flex justify-between items-center mb-6">
          <h2 class="text-2xl font-bold text-gray-800">服务器资源监控</h2>
          <label for="my-drawer-4" class="daisy-btn daisy-btn-sm daisy-btn-circle daisy-btn-ghost" @click="handleCLoseDrawer" style="cursor: pointer;">✕</label>
        </div>
        
        <!-- 服务器资源监控部分 -->
        <div class="mb-8">
          <h3 class="text-xl font-bold mb-4">系统资源</h3>
          <div v-if="warningList.length > 0" class="bg-yellow-50 p-3 rounded-lg border border-yellow-200 mb-4">
            <ul class="list-disc list-inside text-yellow-700">
              <li v-for="(w,i) in warningList" :key="i">{{ w }}</li>
            </ul>
          </div>
          
          <div v-if="serverResources && !serverResources._error" class="mb-6">
            <!-- CPU 使用率 -->
            <div class="mb-5 bg-base-100 rounded-lg p-4 shadow-sm border border-gray-100">
              <div class="flex justify-between mb-2">
                <span class="font-medium">CPU使用率 ({{ serverResources.cpuCoreCount || 0 }}核)</span>
                <span :class="serverResources.cpu > 80 ? 'text-red-500 font-bold' : 'text-gray-600'">
                  {{ serverResources.cpu }}%
                  <span v-if="serverResources.cpu > 80" class="ml-2 text-red-500">⚠️ 高负载</span>
                </span>
              </div>
              <div class="w-full bg-gray-200 rounded-full h-2.5">
                <div class="h-2.5 rounded-full" 
                  :class="getProgressBarColor(serverResources.cpu)"
                  :style="{ width: `${serverResources.cpu}%` }"></div>
              </div>
            </div>
            
            <!-- 内存使用率 -->
            <div class="mb-5 bg-base-100 rounded-lg p-4 shadow-sm border border-gray-100">
              <div class="flex justify-between mb-2">
                <span class="font-medium">内存使用率</span>
                <span :class="serverResources.memory > 80 ? 'text-red-500 font-bold' : 'text-gray-600'">
                  {{ serverResources.memory }}%
                  <span v-if="serverResources.memory > 80" class="ml-2 text-red-500">⚠️ 内存不足</span>
                </span>
              </div>
              <div class="w-full bg-gray-200 rounded-full h-2.5">
                <div class="h-2.5 rounded-full" 
                  :class="getProgressBarColor(serverResources.memory)"
                  :style="{ width: `${serverResources.memory}%` }"></div>
              </div>
              <div class="flex justify-between text-xs text-gray-500 mt-2">
                <span class="px-2 py-0.5 bg-gray-100 rounded">已用: {{ serverResources.memoryUsed }}</span>
                <span class="px-2 py-0.5 bg-gray-100 rounded">缓存: {{ serverResources.memoryBuffCache }}</span>
                <span class="px-2 py-0.5 bg-gray-100 rounded">可用: {{ serverResources.memoryAvailable }}</span>
                <span class="px-2 py-0.5 bg-gray-100 rounded">总计: {{ serverResources.memoryTotal }}</span>
              </div>
            </div>
            
            <!-- 磁盘使用率 -->
            <div v-if="!serverResources.diskNull" class="mb-4 bg-base-100 rounded-lg p-4 shadow-sm border border-gray-100">
              <div class="flex justify-between mb-2">
                <span class="font-medium">磁盘使用率</span>
                <span :class="serverResources.disk > 80 ? 'text-red-500 font-bold' : 'text-gray-600'">
                  {{ serverResources.disk }}%
                  <span v-if="serverResources.disk > 80" class="ml-2 text-red-500">⚠️ 磁盘空间不足</span>
                </span>
              </div>
              <div class="w-full bg-gray-200 rounded-full h-2.5">
                <div class="h-2.5 rounded-full" 
                  :class="getProgressBarColor(serverResources.disk)"
                  :style="{ width: `${serverResources.disk}%` }"></div>
              </div>
              <div class="flex justify-between text-xs text-gray-500 mt-2">
                <span class="px-2 py-0.5 bg-gray-100 rounded">已用: {{ serverResources.diskUsed }}</span>
                <span class="px-2 py-0.5 bg-gray-100 rounded">可用: {{ serverResources.diskAvailable }}</span>
                <span class="px-2 py-0.5 bg-gray-100 rounded">总计: {{ serverResources.diskTotal }}</span>
              </div>
            </div>
            <div v-else class="mb-4 bg-base-100 rounded-lg p-4 shadow-sm border border-gray-100">
              <div class="flex justify-between mb-2">
                <span class="font-medium">磁盘使用率</span>
                <span class="text-gray-600">暂无磁盘数据</span>
              </div>
              <div class="flex justify-between text-xs text-gray-500 mt-2">
                <span class="px-2 py-0.5 bg-gray-100 rounded">已用: {{ serverResources.diskUsed }}</span>
                <span class="px-2 py-0.5 bg-gray-100 rounded">可用: {{ serverResources.diskAvailable }}</span>
                <span class="px-2 py-0.5 bg-gray-100 rounded">总计: {{ serverResources.diskTotal }}</span>
              </div>
            </div>
          </div>
          
          <div v-else-if="serverResources && serverResources._error" class="bg-red-50 p-4 rounded-lg border border-red-200 mb-6 flex items-center">
            <svg xmlns="http://www.w3.org/2000/svg" fill="none" viewBox="0 0 24 24" class="h-6 w-6 stroke-red-500 mr-2">
              <path stroke-linecap="round" stroke-linejoin="round" stroke-width="2" d="M12 9v2m0 4h.01m-6.938 4h13.856c1.54 0 2.502-1.667 1.732-3L13.732 4c-.77-1.333-2.694-1.333-3.464 0L3.34 16c-.77 1.333.192 3 1.732 3z"></path>
            </svg>
            <div>
              <p class="font-medium text-red-700">系统资源监控连接失败</p>
              <p class="text-sm text-red-600 mt-1">无法从服务器获取实时数据，正在尝试重新连接...</p>
            </div>
          </div>
          
          <div v-else class="flex justify-center items-center h-20">
            <div class="daisy-loading daisy-loading-spinner daisy-loading-md"></div>
          </div>
        </div>
        
        <!-- Docker容器监控部分 -->
        <div>
          <div class="flex justify-between items-center mb-4">
            <h3 class="text-xl font-bold text-gray-800">Docker 容器</h3>
          </div>
          
          <div v-if="serviceList.length > 0">
            <div v-for="(item, index) in serviceList" :key="index" class="card bg-base-100 shadow-sm mb-4 overflow-hidden hover:shadow-md transition-all duration-200 border border-gray-100" :class="{'border-red-200 bg-red-50': item._error}">
              <div class="card-body p-4">
                <div class="flex justify-between items-center">
                  <div>
                    <h3 class="card-title text-lg flex items-center gap-2">
                      <span class="font-medium">{{ item.serviceName }}</span>
                      <div :class="getContainerStatusBadgeClass(item.State, item.Id)">
                        {{ getContainerStatusText(item.State, item.Id) }}
                      </div>
                    </h3>
                  </div>
                  <div class="flex gap-2">
                    <button 
                      class="daisy-btn daisy-btn-sm daisy-btn-primary" 
                      :class="{'daisy-btn-disabled': item._error}"
                      @click="!item._error && viewLogs(item)"
                    >
                      <i class="mr-1 fas fa-file-alt text-xs"></i> 查看日志
                    </button>
                    <button 
                      class="daisy-btn daisy-btn-sm" 
                      :class="{
                        'daisy-btn-disabled': isRestarting(item.Id) || item._error,
                        'daisy-btn-warning': !isRestarting(item.Id) && !item._error
                      }"
                      @click="!isRestarting(item.Id) && !item._error && showRestartConfirm(item)"
                    >
                      <span v-if="isRestarting(item.Id)" class="flex items-center">
                        <span class="daisy-loading daisy-loading-spinner daisy-loading-xs mr-1"></span> 重启中
                      </span>
                      <span v-else>
                        <i class="mr-1 fas fa-sync-alt text-xs"></i> 重启
                      </span>
                    </button>
                  </div>
                </div>
                
                <div class="mt-3 text-sm">
                  <div class="flex flex-wrap gap-x-4 text-gray-600">
                    <p class="text-sm text-gray-500 font-mono">{{ item.Image }}</p>
                    <div>运行时间: <span class="font-medium">{{ item.Status }}</span></div>
                  </div>
                  
                  <div v-if="item._error" class="mt-3 text-red-500 text-xs flex items-center">
                    <svg xmlns="http://www.w3.org/2000/svg" fill="none" viewBox="0 0 24 24" class="h-4 w-4 stroke-current mr-1">
                      <path stroke-linecap="round" stroke-linejoin="round" stroke-width="2" d="M12 9v2m0 4h.01m-6.938 4h13.856c1.54 0 2.502-1.667 1.732-3L13.732 4c-.77-1.333-2.694-1.333-3.464 0L3.34 16c-.77 1.333.192 3 1.732 3z"></path>
                    </svg>
                    <span>无法连接到容器，请检查网络或服务状态</span>
                  </div>
                  
                  <!-- 共享内存使用情况 -->
                  <div class="mt-3" v-if="item.sharedMemoryInfo && !item._error">
                    <div class="flex justify-between items-center mb-1">
                      <span class="text-gray-600">共享内存</span>
                      <div class="flex items-center">
                        <span class="text-xs bg-gray-100 px-2 py-0.5 rounded mr-2">{{ getMemoryUsagePercent(item.sharedMemoryInfo) }}</span>
                        <span class="text-xs">{{ item.sharedMemoryInfo.used }} / {{ item.sharedMemoryInfo.size }}</span>
                      </div>
                    </div>
                    <div class="w-full bg-gray-200 rounded-full h-1.5 mt-1">
                      <div class="h-1.5 rounded-full" 
                        :class="getMemoryProgressBarColor(getMemoryUsagePercent(item.sharedMemoryInfo))"
                        :style="{ width: getMemoryUsagePercent(item.sharedMemoryInfo) }"></div>
                    </div>
                  </div>
                </div>
              </div>
            </div>
          </div>
          
          <div v-else class="flex justify-center items-center h-40">
            <div class="daisy-loading daisy-loading-spinner daisy-loading-lg"></div>
          </div>
        </div>
      </div>
    </div>
  </div>
  
  <!-- 查看日志对话框 -->
  <dialog id="log_modal" class="daisy-modal" :open="logModalVisible" @close="closeLogModal">
    <div class="daisy-modal-box w-11/12 max-w-7xl h-9/10">
      <h3 class="font-bold text-lg">容器日志</h3>
      <div class="bg-gray-900 text-gray-200 p-4 font-mono text-sm rounded h-9/10 overflow-auto mt-4">
        <div v-if="containerLogs.length > 0">
          <div v-for="(line, index) in containerLogs" :key="index" class="whitespace-pre-wrap mb-1">
            {{ line }}
          </div>
        </div>
        <div v-else class="flex justify-center items-center h-full">
          <div class="daisy-loading daisy-loading-spinner daisy-loading-md"></div>
        </div>
      </div>
      <div class="daisy-modal-action">
        <form method="dialog">
          <button class="daisy-btn daisy-btn-sm daisy-btn-neutral" @click="closeLogModal">关闭</button>
        </form>
      </div>
    </div>
  </dialog>
  
  <!-- 重启确认对话框 -->
  <dialog id="restart_modal" class="daisy-modal" :open="restartModalVisible" @close="cancelRestart">
    <div class="daisy-modal-box">
      <h3 class="font-bold text-lg">确认重启？</h3>
      <p class="py-2">确定要重启容器 <span class="font-bold">{{ selectedContainer?.serviceName }}</span> 吗？</p>
      <p class="text-yellow-600 mt-2">⚠️ 重启容器可能会导致服务暂时不可用。</p>
      <p v-if="isCore(selectedContainer)" class="text-yellow-600 mt-2">⚠️ 重启容器会导致所有运行中的想定都会关闭。</p>
      <div class="daisy-modal-action">
        <form method="dialog" class="flex gap-2">
          <button class="daisy-btn daisy-btn-sm daisy-btn-neutral" @click="cancelRestart">取消</button>
          <button class="daisy-btn daisy-btn-sm daisy-btn-warning" @click="confirmRestart">确认重启</button>
        </form>
      </div>
    </div>
  </dialog>
</template>

<script setup>
import { ref, defineExpose, onMounted, onUnmounted, defineEmits, defineProps } from 'vue';
import { message } from 'ant-design-vue';
import { startService, getServiceLog } from '../utils/cesium';

const serviceList = ref([]);
const serverResources = ref(null);
const warningList = ref([]);
const logModalVisible = ref(false);
const restartModalVisible = ref(false);
const containerLogs = ref([]);
const selectedContainer = ref(null);
const restartingContainers = ref(new Set()); // 存储正在重启的容器ID
let abortController = null; // 用于取消fetch请求

const props = defineProps({
  loadOver: Boolean
});

const emit = defineEmits(['closeServerDrawer', 'updateServiceStatus']);

let isLoadOver = ref();
onMounted(() => {
  isLoadOver.value = props.loadOver;
  // 初始化SSE连接
  initSSEConnection();
});

onUnmounted(() => {
  // 关闭SSE连接
  closeSSEConnection();
});

// 自定义SSE连接实现，使用fetch API支持自定义请求头
const initSSEConnection = async () => {
  try {
    // 关闭现有连接
    closeSSEConnection();
    
    // 默认初始化资源数据
    serverResources.value = {
      cpu: 0,
      memory: 0,
      disk: 0
    };
    
    console.log('正在创建SSE连接...');
    
    // 获取token
    const token = sessionStorage.getItem('token');
    
    // 创建AbortController用于取消fetch请求
    abortController = new AbortController();
    const signal = abortController.signal;
    
    // 构建SSE URL
    const baseUrl = window.BaseUrl || '';
    const sseEndpoint = '/lavic-check/startMonitor';
    const fullUrl = `${baseUrl}${sseEndpoint}`;
    
    // 设置请求头，将token放在Authorization头中
    const headers = new Headers();
    if (token) {
      headers.append('Authorization', 'admin-Token=' + token);
    }
    
    try {
      // 使用fetch API发起请求
      const response = await fetch(fullUrl, {
        method: 'GET',
        headers: headers,
        signal: signal,
        cache: 'no-store',
        credentials: 'same-origin'
      });
      
      if (!response.ok) {
        throw new Error(`HTTP错误 ${response.status}: ${response.statusText}`);
      }
      
      if (!response.body) {
        throw new Error('ReadableStream不受支持');
      }
      
      // 创建一个reader来读取response数据流
      const reader = response.body.getReader();
      const decoder = new TextDecoder();
      let buffer = '';
      
      message.success('服务器监控已连接');
      
      // 循环读取数据流
      const processStream = async () => {
        try {
          while (true) {
            const { value, done } = await reader.read();
            
            // 如果流结束，退出循环
            if (done) {
              console.log('SSE连接已关闭');
              break;
            }
            
            // 解码接收到的数据
            const chunk = decoder.decode(value, { stream: true });
            buffer += chunk;
            
            // 按照SSE协议处理数据 - 每条消息以双换行分隔
            while (buffer.includes('\n\n')) {
              const messageIndex = buffer.indexOf('\n\n');
              const message = buffer.slice(0, messageIndex);
              buffer = buffer.slice(messageIndex + 2);
              
              // 处理消息 - 提取data字段
              if (message.startsWith('data:')) {
                const data = message.slice(5).trim();
                updateResourceData(data);
              }
            }
          }
        } catch (error) {
          if (error.name === 'AbortError') {
            console.log('SSE连接被手动取消');
          } else {
            console.error('处理SSE数据流时出错:', error);
            message.error('服务器监控连接中断，正在尝试重新连接...');
            
            // 标记所有容器为不可用状态
            markContainersAsUnavailable();
            
            setTimeout(initSSEConnection, 5000);
          }
        }
      };
      
      // 开始处理流
      processStream();
      
    } catch (error) {
      console.error('SSE请求失败:', error);
      // message.error('服务器监控连接失败，正在尝试重新连接...');
      
      // 标记所有容器为不可用状态
      markContainersAsUnavailable();
      
      setTimeout(initSSEConnection, 5000);
    }
  } catch (error) {
    console.error('初始化SSE连接失败:', error);
    message.error('无法连接到服务器监控');
    
    // 标记所有容器为不可用状态
    markContainersAsUnavailable();
  }
};

// 标记所有容器为不可用状态
const markContainersAsUnavailable = () => {
  // 如果有已有容器数据，则将它们标记为状态未知
  serviceList.value = serviceList.value.map(container => {
    return {
      ...container,
      _error: true,  // 添加错误标记
      State: 'unknown'  // 将状态设为未知
    };
  });
  
  // 清空或标记系统资源数据
  if (serverResources.value) {
    serverResources.value = {
      ...serverResources.value,
      _error: true,
      cpu: 0,
      memory: 0,
      disk: 0
    };
  }
  
  // 通知父组件服务状态异常
  emit('updateServiceStatus', true);
};

// 关闭SSE连接
const closeSSEConnection = () => {
  if (abortController) {
    // abortController.abort();
    // abortController = null;
  }
};


// 更新资源数据（用于SSE回调）
const updateResourceData = (data) => {
  if (!data) return;
  
  // console.log('处理监控数据:', data);
  
  // 处理事件流中传递的data字符串，可能需要解析JSON
  if (typeof data === 'string') {
    try {
      data = JSON.parse(data);
      // console.log('解析后的数据:', data);
    } catch (error) {
      console.error('解析数据失败:', error);
      return;
    }
  }
  
  // 检查status字段，将状态传递给父组件
  // 注意：这里的逻辑是相反的 - status为true时表示异常，为false时表示正常
  if (data.status !== undefined) {
    // 将服务状态发送给父组件
    emit('updateServiceStatus', data.status);
  }
  
  // 处理CPU、内存和磁盘使用率数据
  {
    let cpuUsage = 0;
    let cpuCoreCount = 0;
    if (data.cpu && typeof data.cpu.usagePercent === 'string') {
      cpuUsage = parseFloat(data.cpu.usagePercent.replace('%', ''));
    }
    cpuCoreCount = data.cpu && data.cpu.coreCount ? data.cpu.coreCount : 0;
    let memoryUsage = 0;
    let memoryTotal = '0 GB';
    let memoryUsed = '0 GB';
    let memoryAvailable = '0 GB';
    let memoryBuffCache = '0 GB';
    if (data.memory && typeof data.memory.usagePercent === 'string') {
      memoryUsage = parseFloat(data.memory.usagePercent.replace('%', ''));
      memoryTotal = data.memory.totalGB || '0 GB';
      memoryUsed = data.memory.usedGB || '0 GB';
      memoryAvailable = data.memory.availableGB || '0 GB';
      memoryBuffCache = data.memory.buffCacheGB || '0 GB';
    }
    let diskUsage = 0;
    let diskTotal = 'N/A';
    let diskUsed = 'N/A';
    let diskAvailable = 'N/A';
    let diskNull = false;
    if (data.disk && typeof data.disk.usagePercent === 'string') {
      diskUsage = parseFloat(data.disk.usagePercent.replace('%', ''));
      diskTotal = data.disk.totalGB || '0 GB';
      diskUsed = data.disk.usedGB || '0 GB';
      diskAvailable = data.disk.availableGB || '0 GB';
    } else if (data.disk === null) {
      diskNull = true;
    }
    serverResources.value = {
      cpu: cpuUsage,
      memory: memoryUsage,
      disk: diskUsage,
      cpuCoreCount,
      memoryTotal,
      memoryUsed,
      memoryAvailable,
      memoryBuffCache,
      diskTotal,
      diskUsed,
      diskAvailable,
      diskNull
    };
  }
  
  // 更新容器列表数据
  if (data.lavicServiceInfo && Array.isArray(data.lavicServiceInfo)) {
    updateContainers(data.lavicServiceInfo);
    // console.log('更新容器列表:', serviceList.value);
  }
  warningList.value = Array.isArray(data.warningInfo) ? data.warningInfo : [];
  
  // 检查资源是否超出阈值并显示警告
  checkResourceThresholds();
};

// 更新容器列表
const updateContainers = (containers) => {
  if (!containers || !Array.isArray(containers)) return;
  
  serviceList.value = containers.map(container => {
    return {
      ...container,
      serviceName: container.Names && container.Names.length > 0 ? container.Names[0].split("/").pop() : '未知服务'
    };
  });
};

// 检查资源阈值
const checkResourceThresholds = () => {
  if (!serverResources.value) return;
};

const handleCLoseDrawer = () => {
  closeSSEConnection();
  emit('closeServerDrawer', false);
};

// 设置服务列表数据
const setServiceData = (data) => {
  serviceList.value = data.map(item => {
    return {
      ...item,
      serviceName: item.Names && item.Names.length > 0 ? item.Names[0].split("/").pop() : '未知服务'
    };
  });
};

// 刷新容器列表
const refreshContainers = () => {
  // 重新初始化SSE连接即可
  // message.loading('正在刷新数据...');
  initSSEConnection();
  // setTimeout(() => {
  //   message.success('数据已刷新');
  // }, 1000);
};

// 查看容器日志
const viewLogs = (container) => {
  if (container._error) return;
  
  selectedContainer.value = container;
  logModalVisible.value = true;
  document.getElementById('log_modal').showModal();
  
  // 清空日志数据
  containerLogs.value = [];
  
  // 显示加载中状态
  message.loading({
    content: '正在加载日志...',
    key: 'loadLogs',
    duration: 0
  });
  
  // 调用API获取容器日志
  getServiceLog({ serviceName: container.serviceName })
    .then(res => {
      if (res.code === 200 && Array.isArray(res.data)) {
        containerLogs.value = res.data;
        message.success({
          content: '日志加载成功',
          key: 'loadLogs',
          duration: 1
        });
      } else {
        message.error({
          content: res.message || '获取日志失败',
          key: 'loadLogs',
          duration: 2
        });
        containerLogs.value = ['无法获取日志数据'];
      }
    })
    .catch(error => {
      console.error('获取容器日志错误:', error);
      message.error({
        content: '获取日志失败，请检查网络连接',
        key: 'loadLogs',
        duration: 2
      });
      containerLogs.value = ['加载日志时发生错误'];
    });
};

// 关闭日志模态框
const closeLogModal = () => {
  logModalVisible.value = false;
  document.getElementById('log_modal').close();
  containerLogs.value = [];
};

// 显示重启确认对话框
const showRestartConfirm = (container) => {
  selectedContainer.value = container;
  restartModalVisible.value = true;
  document.getElementById('restart_modal').showModal();
};

// 确认重启容器
const confirmRestart = () => {
  if (!selectedContainer.value) return;
  
  const serviceName = selectedContainer.value.serviceName;
  const containerId = selectedContainer.value.Id;
  
  // 关闭模态框
  restartModalVisible.value = false;
  document.getElementById('restart_modal').close();
  
  // 标记容器为重启中状态
  restartingContainers.value.add(containerId);
  
  message.loading({
    content: `正在重启容器 ${serviceName}...`,
    duration: 0, // 不自动关闭
    key: `restart-${containerId}`
  });
  
  startService({ serviceName }).then(res => {
    if (res.code === 200) {
      message.success({
        content: `容器 ${serviceName} 已成功重启`,
        key: `restart-${containerId}`,
        duration: 3
      });
      // 刷新容器列表
      refreshContainers();
    } else {
      message.error({
        content: res.message || `重启容器 ${serviceName} 失败`,
        key: `restart-${containerId}`,
        duration: 3
      });
    }
    // 延迟移除重启状态，因为需要等待服务重启完成
    setTimeout(() => {
      restartingContainers.value.delete(containerId);
    }, 2000);
  }).catch(err => {
    console.error('重启容器错误:', err);
    message.error({
      content: `重启容器失败，请检查网络连接`,
      key: `restart-${containerId}`,
      duration: 3
    });
    // 移除重启状态
    restartingContainers.value.delete(containerId);
  });
};

// 取消重启
const cancelRestart = () => {
  restartModalVisible.value = false;
  document.getElementById('restart_modal').close();
};

// 获取进度条颜色
const getProgressBarColor = (value) => {
  if (value >= 90) return 'bg-red-500';
  if (value >= 70) return 'bg-yellow-500';
  return 'bg-green-500';
};

// 获取容器状态徽章样式
const getContainerStatusBadgeClass = (status, containerId) => {
  // 如果容器已标记为错误状态
  if (serviceList.value.find(c => c.Id === containerId)?._error) {
    return 'daisy-badge daisy-badge-ghost daisy-badge-sm whitespace-nowrap px-2 py-1 text-xs font-medium rounded-full';
  }
  
  // 如果容器正在重启中，显示为特殊状态
  if (isRestarting(containerId)) {
    return 'daisy-badge daisy-badge-warning daisy-badge-sm whitespace-nowrap px-2 py-1 text-xs font-medium rounded-full';
  }
  
  if (status === 'running') return 'daisy-badge daisy-badge-success daisy-badge-sm whitespace-nowrap px-2 py-1 text-xs font-medium rounded-full';
  if (status === 'exited') return 'daisy-badge daisy-badge-error daisy-badge-sm whitespace-nowrap px-2 py-1 text-xs font-medium rounded-full';
  if (status === 'created') return 'daisy-badge daisy-badge-info daisy-badge-sm whitespace-nowrap px-2 py-1 text-xs font-medium rounded-full';
  if (status === 'restarting') return 'daisy-badge daisy-badge-warning daisy-badge-sm whitespace-nowrap px-2 py-1 text-xs font-medium rounded-full';
  if (status === 'unknown') return 'daisy-badge daisy-badge-ghost daisy-badge-sm whitespace-nowrap px-2 py-1 text-xs font-medium rounded-full';
  return 'daisy-badge daisy-badge-ghost daisy-badge-sm whitespace-nowrap px-2 py-1 text-xs font-medium rounded-full';
};

// 获取容器状态文本
const getContainerStatusText = (status, containerId) => {
  // 如果容器已标记为错误状态
  if (serviceList.value.find(c => c.Id === containerId)?._error) {
    return '连接失败';
  }
  
  // 如果容器正在重启中，显示重启中状态
  if (isRestarting(containerId)) {
    return '重启中';
  }
  
  if (status === 'running') return '运行中';
  if (status === 'exited') return '已停止';
  if (status === 'created') return '已创建';
  if (status === 'restarting') return '重启中';
  if (status === 'unknown') return '状态未知';
  return status;
};

// 检查容器是否正在重启
const isRestarting = (containerId) => {
  return restartingContainers.value.has(containerId);
};

// 获取内存使用百分比，处理格式为"0%"的字符串
const getMemoryUsagePercent = (memoryInfo) => {
  if (!memoryInfo || !memoryInfo.usagePercent) return '0%';
  return memoryInfo.usagePercent;
};

// 获取内存进度条颜色
const getMemoryProgressBarColor = (percentStr) => {
  // 移除百分号并转为数字
  const percent = parseFloat(percentStr.replace('%', ''));
  
  if (percent >= 90) return 'bg-red-500';
  if (percent >= 70) return 'bg-yellow-500';
  if (percent >= 50) return 'bg-blue-500';
  return 'bg-green-500';
};

// 判断容器是否是core
const isCore = (container) => {
  if (!container) return false;
  return container.serviceName === 'core' || 
         (container.Names && container.Names.some(name => name.includes('core')));
};

// 对外暴露方法
defineExpose({
  setServiceData
});
</script>

<style>
.drawer-side {
  z-index: 999;
  position: fixed;
  right: 0;
  top: 0;
  height: 100vh;
  transform: translateX(100%);
  transition: transform 0.3s ease-in-out;
  pointer-events: none;
  box-shadow: -5px 0 15px rgba(0, 0, 0, 0.1);
}

.server-panel {
  width: 40rem;
  background: #fff;
  color: #333;
  overflow-y: auto;
}

.drawer-toggle:checked ~ .drawer-side {
  transform: translateX(0);
  pointer-events: auto;
}

.drawer-overlay {
  background-color: rgba(0, 0, 0, 0.5);
  position: fixed;
  inset: 0;
  z-index: -1;
  opacity: 0;
  transition: opacity 0.3s ease-in-out;
  pointer-events: none;
  backdrop-filter: blur(2px);
}

.drawer-toggle:checked ~ .drawer-side .drawer-overlay {
  opacity: 1;
  pointer-events: auto;
}

.drawer-content {
  display: none;
}

.drawer.drawer-end {
  position: absolute;
  top: 0;
  right: 0;
  width: 0;
  height: 0;
  overflow: visible;
}

.card {
  transition: transform 0.2s, box-shadow 0.2s;
  border: 1px solid #eee;
}

.card:hover {
  transform: translateY(-2px);
  box-shadow: 0 10px 25px -5px rgba(0, 0, 0, 0.1);
}

.badge-success {
  background: rgba(16, 185, 129, 0.9);
}

.badge-error {
  background: rgba(239, 68, 68, 0.9);
}

/* 优化滚动条样式 */
.server-panel::-webkit-scrollbar {
  width: 8px;
}

.server-panel::-webkit-scrollbar-track {
  background: #f1f1f1;
}

.server-panel::-webkit-scrollbar-thumb {
  background: #ddd;
  border-radius: 4px;
}

.server-panel::-webkit-scrollbar-thumb:hover {
  background: #ccc;
}
</style>