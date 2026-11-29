<template>
    <router-view  v-if="route.query.page == 2"></router-view>
    <div id="doeList" v-else  class="bg-white gaea-dark:bg-gray-900 px-8 py-8" style="overflow-y: auto;height: 100vh;">
      <!-- 主内容区 - 适配大屏显示，不居中 -->
      <main class="mx-auto container">
        <!-- 页面标题 -->
        <!-- <div class="mb-6">
          <h1 class="text-2xl font-bold">实验配置</h1>
        </div> -->
        <!-- 操作栏 -->
        <div class="mt-6 rounded-lg shadow-md p-6 mb-6 flex justify-between items-center">
          <input 
            type="text" 
            v-model="searchQuery" 
            placeholder="搜索 DoE ID 或想定名称" 
            class="daisy-input daisy-input-bordered max-w-xs h-10"/>
          <div class="flex gap-2">
            <button @click="showImportModal = true" class="daisy-btn daisy-btn-outline daisy-btn-outline h-10 daisy-px-4 daisy-min-h-0">
              <i class="fas fa-file-import"></i>导入
            </button>
            <button @click="navigateToCreate" class="daisy-btn daisy-btn-primary daisy-btn-primary h-10 daisy-px-4 daisy-min-h-0">
              <i class="fas fa-plus"></i>新增
            </button>
          </div>
        </div>
        <!-- 数据表格 -->
        <div class="daisy-card daisy-card-base shadow daisy-card-xl mb-4">
          <div class="overflow-x-auto rounded-lg">
            <table class="daisy-table" style="width: 100%;">
              <!-- 表头 -->
              <thead class="text-center">
                <tr>
                  <th scope="col" class=" gaea-dark:text-gray-300 uppercase tracking-wider bg-gray-50  min-w-[10rem]">实验主题</th>
                  <th scope="col" class=" gaea-dark:text-gray-300 uppercase tracking-wider bg-gray-50  min-w-[10rem]">实验背景</th>
                  <th scope="col" class=" gaea-dark:text-gray-300 uppercase tracking-wider bg-gray-50  min-w-[10rem]">实验目的</th>
                  <th scope="col" class=" gaea-dark:text-gray-300 uppercase tracking-wider bg-gray-50  min-w-[10rem]">关联想定</th>
                  <th scope="col" class=" gaea-dark:text-gray-300 uppercase tracking-wider bg-gray-50  min-w-[10rem]">启动人</th>
                  <th scope="col" class=" gaea-dark:text-gray-300 uppercase tracking-wider bg-gray-50  min-w-[10rem]">启动时间</th>
                  <th scope="col" class="  gaea-dark:text-gray-300 tracking-wider bg-gray-50  min-w-[10rem]">启动状态</th>
                  <th scope="col" class=" gaea-dark:text-gray-300 uppercase tracking-wider bg-gray-50  min-w-[150px]">操作</th>
                </tr>
              </thead>
              <tbody class="bg-white divide-y divide-gray-200 gaea-dark:bg-gray-800 gaea-dark:divide-gray-700 text-center">
                <tr v-for="(item, index) in dataSource" :key="index" class="hover:bg-gray-50 gaea-dark:hover:bg-gray-700">
                  <td class=" whitespace-nowrap gaea-dark:text-gray-400">{{ item. topic }}</td>
                  <td class=" whitespace-nowrap gaea-dark:text-gray-200">{{ item.background }}</td>
                  <td class=" whitespace-nowrap gaea-dark:text-gray-400">{{ item.purpose }}</td>
                  <td class=" whitespace-nowrap gaea-dark:text-gray-400">{{ item.scenarioName }}</td>
                  <td class=" whitespace-nowrap gaea-dark:text-gray-400">{{ item.audit?.startBy }}</td>
                  <td class=" whitespace-nowrap gaea-dark:text-gray-400">{{ item.audit?.startTime }}</td>
                  <td class=" whitespace-nowrap gaea-dark:text-gray-400">
                    <span class="daisy-badge daisy-badge-primary daisy-badge-outline"  v-if="item.doeStatus === 'Unstart'">未启动</span>
                    <span class="daisy-badge daisy-badge-success daisy-badge-outline" v-else-if="item.doeStatus === 'Running'">运行中</span>
                    <span class="daisy-badge daisy-badge-warning daisy-badge-outline" v-else-if="item.doeStatus === 'Paused'">暂停</span>
                    <span class="daisy-badge daisy-badge-error daisy-badge-outline" v-else-if="item.doeStatus === 'Stopping'">关闭中</span>
                    <span class="daisy-badge daisy-badge-info daisy-badge-outline" v-else-if="item.doeStatus === 'Starting'">启动中</span>
                    <span class="daisy-badge daisy-badge-success daisy-badge-outline" v-else-if="item.doeStatus === 'Finished'">已完成</span>
                    <span class="daisy-badge daisy-badge-warning daisy-badge-outline" v-else-if="item.doeStatus === 'PartRunning'">部分运行</span>
                    <span class="daisy-badge daisy-badge-error daisy-badge-outline" v-else-if="item.doeStatus === 'Failed'">已失败</span>
                    <span class="daisy-badge daisy-badge-info daisy-badge-outline" v-else-if="item.doeStatus === 'Waiting'">等待中</span>
                  </td>
                  <td class=" whitespace-nowrap gaea-dark:text-gray-400">
                    <div class="flex space-x-2">
                      <button 
                        v-if="['Running', 'Paused', 'PartRunning'].includes(item.doeStatus)"
                        @click="viewSituation(item)"
                        class="daisy-btn daisy-btn-sm daisy-btn-outline daisy-btn-info"
                        title="查看运行态势">
                        <i class="fas fa-eye"></i>
                        <span>查看</span>
                      </button>
                      <button 
                        v-if="item.doeStatus === 'Running' || item.doeStatus === 'Paused'"
                        @click="handlestopDoE(item)" 
                        :disabled="item.doeStatus === 'Starting' || item.doeStatus === 'Stopping'" 
                        class="daisy-btn daisy-btn-sm daisy-btn-outline"
                        :class="{
                          'daisy-btn-success': item.doeStatus !== 'Running' && item.doeStatus !== 'Paused',
                          'daisy-btn-warning': item.doeStatus === 'Running' || item.doeStatus === 'Paused',
                          'cursor-not-allowed': item.doeStatus === 'Starting' || item.doeStatus === 'Stopping'
                        }">
                        <i class="fas fa-stop" ></i>
                          停止
                      </button>
                      <button v-else @click="startUpDoE(item)" :disabled="item.doeStatus === 'Starting' || item.doeStatus === 'Stopping'" 
                        class="daisy-btn daisy-btn-sm daisy-btn-outline"
                        :class="{
                          'daisy-btn-success': item.doeStatus !== 'Running' && item.doeStatus !== 'Paused',
                          'daisy-btn-warning': item.doeStatus === 'Running' || item.doeStatus === 'Paused',
                          'cursor-not-allowed': item.doeStatus === 'Starting' || item.doeStatus === 'Stopping'
                        }">
                        <i class="fas fa-play"></i>
                        启动
                      </button>
                      <button 
                        @click="editDOE(item)" 
                        :disabled="item.doeStatus === 'Running' || item.doeStatus === 'Starting' || item.doeStatus === 'Stopping'" 
                        class="daisy-btn daisy-btn-sm daisy-btn-outline"
                        :class="{'cursor-not-allowed': item.doeStatus === 'Running' || item.doeStatus === 'Starting' || item.doeStatus === 'Stopping'}"
                        title="编辑实验设计运行">
                        <i class="fas fa-edit"></i>
                        <span >编辑</span>
                      </button>
                      <button 
                        @click="lookBatch(item)" 
                        class="daisy-btn daisy-btn-sm daisy-btn-outline"
                        title="查看计算结果">
                        <i class="fas fa-layer-group"></i>
                        <span>计算结果</span>
                      </button>
                      <button 
                        @click="exportDOE(item)" 
                        class="daisy-btn daisy-btn-sm daisy-btn-outline"
                        title="导出实验数据">
                        <i class="fas fa-download"></i>
                        <span>导出</span>
                      </button>
                      <button 
                        @click="deleteDOE(item)" 
                        :disabled="item.doeStatus === 'Running' || item.doeStatus === 'Starting' || item.doeStatus === 'Stopping' || item.isSingleton" 
                        class="daisy-btn daisy-btn-error daisy-btn-sm daisy-btn-outline"
                        :class="{'opacity-50 cursor-not-allowed': item.doeStatus === 'Running' || item.doeStatus === 'Starting' || item.doeStatus === 'Stopping'}"
                        title="删除实验设计运行">
                        <i class="fas fa-trash"></i>
                        <span>删除</span>
                      </button>
                    </div>
                  </td>
                </tr>
                <tr v-if="dataSource.length === 0">
                  <td colspan="8" class="text-center py-8">
                    <div class="flex flex-col items-center justify-center">
                      <span class="loading loading-spinner loading-lg daisy-text-primary daisy-mb-3"></span>
                      <p>未找到匹配的实验数据</p>
                    </div>
                  </td>
                </tr>
              </tbody>
            </table>
          </div>
          <!-- 分页 -->
          <DataPagination 
            v-model:current="current" 
            v-model:pageSize="pageSize" 
            :total="total" 
            :pageSizeOptions="[10, 20, 50]" 
            @change="handlePageChange"
          />
        </div>
      </main>
      <!-- 导入模态框 -->
      <dialog id="importModal" class="daisy-modal" :class="{'daisy-modal-open': showImportModal}">
        <div class="daisy-modal-box">
          <h3 class="font-bold text-lg">导入 DoE 数据</h3>
          <p class="py-4">请选择要导入的JSON文件</p>
          <div class="daisy-form-control daisy-w-full">
            <input type="file" accept=".json" @change="handleFileChange" class="daisy-file-input daisy-file-input-bordered daisy-w-full" />
          </div>
          <div class="daisy-modal-action">
            <button @click="importFile" class="daisy-btn daisy-btn-primary" :disabled="!selectedFile">导入</button>
            <button @click="showImportModal = false" class="daisy-btn">取消</button>
          </div>
        </div>
        <form method="dialog" class="daisy-modal-backdrop">
          <button @click="showImportModal = false">关闭</button>
        </form>
      </dialog>

      <!-- 启动进度模态框 -->
      <dialog id="progressModal" class="daisy-modal" :class="{'daisy-modal-open': showProgressModal}">
        <div class="daisy-modal-box">
          <h3 class="daisy-font-bold daisy-text-lg">{{ operationType === 'start' ? '正在启动实验设计运行' : operationType === 'stop' ? '正在停止实验设计运行' : '正在处理' }}</h3>
          <div class="daisy-py-4">
            <progress class="daisy-progress daisy-progress-primary daisy-w-full" :value="progressValue" max="100"></progress>
            <p class="daisy-text-center daisy-mt-2">{{ progressText }}</p>
            
            <!-- 只显示第一个未完成的进度项 -->
            <div v-if="progressList.length > 0" class="daisy-mt-4">
              <div v-if="!progressList.every(item => item.enable)" 
                   class="daisy-p-3 daisy-mb-2 daisy-border daisy-rounded-lg daisy-bg-blue-50 daisy-border-blue-200 gaea-dark:daisy-bg-blue-900 gaea-dark:daisy-border-blue-700">
                <p class="daisy-font-medium">正在启动: {{ getCurrentStep() }}</p>
              </div>
              <div v-else
                   class="daisy-p-3 daisy-mb-2 daisy-border daisy-rounded-lg daisy-bg-green-50 daisy-border-green-200 gaea-dark:daisy-bg-green-900 gaea-dark:daisy-border-green-700">
                <div class="daisy-flex daisy-items-center">
                  <div class="daisy-mr-2 daisy-text-green-600 gaea-dark:daisy-text-green-400">
                    <i class="fas fa-check-circle"></i>
                  </div>
                </div>
              </div>
            </div>
          </div>
        </div>
      </dialog>

      <!-- 加载中模态框 -->
      <dialog id="loadingModal" class="daisy-modal" :class="{'daisy-modal-open': showLoadingModal}">
        <div class="daisy-modal-box daisy-text-center">
          <span class="loading loading-spinner loading-lg daisy-text-primary"></span>
          <p class="daisy-mt-4">{{ loadingText }}</p>
        </div>
      </dialog>

      <!-- 确认删除模态框 -->
      <dialog id="deleteModal" class="daisy-modal" :class="{'daisy-modal-open': showDeleteModal}">
        <div class="daisy-modal-box">
          <h3 class="font-bold text-lg">确认删除</h3>
          <p class="daisy-py-4">您确定要删除此实验设计吗？此操作无法撤销。</p>
          <div class="daisy-modal-action">
            <button @click="confirmDelete" class="daisy-btn daisy-btn-error">删除</button>
            <button @click="showDeleteModal = false" class="daisy-btn">取消</button>
          </div>
        </div>
        <form method="dialog" class="daisy-modal-backdrop">
          <button @click="showDeleteModal = false">关闭</button>
        </form>
      </dialog>

      <!-- 批次列表模态框 -->
      <dialog id="batchesModal" class="daisy-modal" :class="{'daisy-modal-open': showBatchesModal}">
        <div class="daisy-modal-box">
          <h3 class="daisy-font-bold daisy-text-lg">关联批次列表</h3>
          <div class="daisy-py-4">
            <div class="grid grid-cols-1 sm:grid-cols-2 gap-2 daisy-max-h-60 daisy-overflow-y-auto">
              <div 
                v-for="(batch, index) in selectedItemBatches" 
                :key="index"
                @click="navigateToBatch(batch.id)" 
                class="daisy-text-sm daisy-px-3 daisy-py-2 daisy-border daisy-border-blue-300 daisy-text-blue-700 daisy-bg-blue-50 daisy-hover:daisy-bg-blue-100 daisy-gaea-dark:daisy-bg-blue-900 daisy-gaea-dark:daisy-text-blue-300 daisy-gaea-dark:daisy-border-blue-800 daisy-rounded daisy-cursor-pointer daisy-transition daisy-colors">
                {{ batch.name }}
              </div>
            </div>
          </div>
          <div class="daisy-modal-action">
            <button @click="showBatchesModal = false" class="daisy-btn">关闭</button>
          </div>
        </div>
        <form method="dialog" class="daisy-modal-backdrop">
          <button @click="showBatchesModal = false">关闭</button>
        </form>
      </dialog>
    </div>
</template>

<script setup>
import { ref, onMounted, defineProps, toRefs } from "vue"
import { getAllDoeConfig, deleteDoe, inputDoE, isDoeExist, pauseSimulation, resumeSimulation } from '../../utils/cesium'
import { message } from 'ant-design-vue'
import { useStore } from 'vuex';
import DataPagination from '../../components/Common/DataPagination.vue';
import { useRouter, useRoute } from 'vue-router';

let router = useRouter();
let route = useRoute();
// 分页相关
let current = ref(1);
let total = ref(0);
let pageSize = ref(10);
let searchQuery = ref('');
let showImportModal = ref(false);
let selectedFile = ref(null);
let progressValue = ref(0);
let progressText = ref('正在启动...');
let showDeleteModal = ref(false);
let itemToDelete = ref(null);
let showBatchesModal = ref(false);
let selectedItemBatches = ref([]);
let loadingText = ref('加载中...');
let operationType = ref(''); // 操作类型：'start' 或 'stop'

const store = useStore();
const DoEVisual = ref(0)  //详情/编辑/窗口可见
const DoEsaveVis = ref(0)  //新增窗口是否可见
const loading = ref(false) //数据加载
const open = ref(false)  //新增窗口是否可见
const DoeRecord = ref({})  //编辑传递信息
const dataSource = ref([]) //table信息
let showProgressModal = ref(false) //是否显示启动进度
let scenarioOpen = ref(false) //是否显示覆盖弹窗
let showLoadingModal = ref(false)
let uploadLoding = ref(false)
let doeUploadList = ref([])
let exportLoading = ref(false)
const formState = ref({})
const props = defineProps({
    selectedKeys: {
        type: Array
    }
})
let _selectedKeys = toRefs(props).selectedKeys
let AgentFile = ref(null)
let isAddEdit = ref(false)
onMounted(() => {
    load()
})

const lookBatch = (record) => {
  router.push({
    path: '/ConfigurationResults',
    query: {
      id: record.doeConfigSig,
      name: record.topic
    }
  })
}
//关闭确认覆盖弹窗
const _inputSimClose = () => {
    scenarioOpen.value = false
    uploadLoding.value = false
    doeUploadList.value = []
}

//导入DoE上传文件前
const handleImportDoEData = async (file) => {
    uploadLoding.value = true
    let params = new FormData();
    params.append("file", file);
    let existRes = await isDoeExist(params)
    if (existRes.code === 200) {
        AgentFile.value = file
        if (!existRes.data) {
            await inputSimFile()
        }
    } else if (existRes.code === 402) {
        AgentFile.value = file
        scenarioOpen.value = true
    }else {
        message.error(existRes.message)
    }

    return false
}

//上传文件接口
const inputSimFile = async () => {
    let params = new FormData();
    params.append("file", AgentFile.value);
    let res = await inputDoE(params)
    if (res.code === 200) {
        scenarioOpen.value = false
        doeUploadList.value = []
        message.success('导入成功!')
        uploadLoding.value = false
        load()
    } else {
        scenarioOpen.value = false
        doeUploadList.value = []
        message.error(res.message)
    }
}


let requestType = ref('')
if(window.requestType === 'unified') {
  requestType.value = 'lavic-core'
}else {
  requestType.value = 'lavic_doe'
}

//导入DoE数据
const downloadDoE = (record) => {
    message.success('正在下载请稍后！');
    exportLoading.value = true;
    try {
        const xhr = new XMLHttpRequest();

        // 将 doeSig 作为查询参数放在请求的链接中
        const url = `${window.BaseUrl}/${requestType.value}/exportDoE?doeSig=${record.doeConfigSig}`;
        xhr.open('GET', url); // 使用 GET 请求
        // 添加 Authorization 请求头
        xhr.setRequestHeader('Content-Type', 'application/json');
        const token = sessionStorage.getItem('token');
        xhr.setRequestHeader('Authorization', 'admin-Token=' + token);
        xhr.responseType = 'blob'; // 必须设置为 blob 才能获取文件内容

        xhr.onload = () => {
            if (xhr.status === 200) {
                exportLoading.value = false;
                const blob = xhr.response;
                let filename = record.topic + 'DoE.json'; // 默认文件名
                const contentDisposition = xhr.getResponseHeader('Content-Disposition');
                const matches = /filename[^;=\n]*=((['"]).*?\2|[^;\n]*)/.exec(contentDisposition);
                if (matches !== null && matches[1]) {
                    filename = matches[1].replace(/['"]/g, ''); // 去除引号
                }
                const a = document.createElement('a');
                const url = window.URL.createObjectURL(blob);
                a.href = url;
                a.download = filename; // 你可以根据需要更改文件名
                a.click();
                window.URL.revokeObjectURL(url);
            } else {
                message.error('下载失败！请重试！');
                exportLoading.value = false;
            }
        };
        xhr.send(); // 不需要请求体
    } catch (err) {
        console.log(err);
    }
};

//停止成功
const handlestopDoE = (record) => {
    showProgressModal.value = true;
    progressValue.value = 0;
    progressText.value = '正在停止...';
    progressList.value = [];
    operationType.value = 'stop';
    
    // 直接创建SSE连接来接收停止进度
    const token = sessionStorage.getItem('token');
    const headers = new Headers();
    if (token) {
        headers.append('Authorization', 'admin-Token=' + token);
    }
    headers.append('Content-Type', 'application/json');

    // 构建SSE URL
    const baseUrl = window.BaseUrl || '';
    const sseEndpoint = '/lavic-core/stopSimulation';
    const fullUrl = `${baseUrl}${sseEndpoint}`;

    const requestData = {
        "configId": record.doeConfigSig,
        "isStopAll": true,
        "recordSig": record.doeResultSig
    };

    fetch(fullUrl, {
        method: 'POST',
        headers: headers,
        body: JSON.stringify(requestData),
        cache: 'no-store',
        credentials: 'same-origin'
    }).then(response => {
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

        // 循环读取数据流
        const processStream = async () => {
            try {
                while (true) {
                    const { value, done } = await reader.read();

                    // 如果流结束，退出循环
                    if (done) {
                        console.log('停止SSE连接已关闭');
                        break;
                    }

                    // 解码接收到的数据
                    const chunk = decoder.decode(value, { stream: true });
                    buffer += chunk;

                    // 按照SSE协议处理数据 - 每条消息以双换行分隔
                    while (buffer.includes('\n\n')) {
                        const messageIndex = buffer.indexOf('\n\n');
                        const messageData = buffer.slice(0, messageIndex);
                        buffer = buffer.slice(messageIndex + 2);

                        // 处理消息 - 提取data字段
                        if (messageData.startsWith('data:')) {
                            const data = messageData.slice(5).trim();
                            try {
                                const jsonData = JSON.parse(data);
                                
                                // 处理步骤信息
                                if (jsonData.type === 'step_info') {
                                    // 更新进度值（将0-1的范围转换为0-100）
                                    progressValue.value = Math.floor(jsonData.progress * 100);
                                    progressText.value = `总进度: ${progressValue.value}%`;
                                    
                                    // 添加到进度列表用于显示
                                    progressList.value = [{
                                        progress: jsonData.info,
                                        enable: false
                                    }];
                                }
                                
                                // 处理失败信息
                                else if (jsonData.type === 'fail') {
                                    progressValue.value = 0;
                                    progressText.value = jsonData.info || '停止失败！';
                                    
                                    // 显示失败消息
                                    message.error(jsonData.info || '停止实验设计失败');
                                    
                                    // 关闭弹窗并重置状态
                                    setTimeout(() => {
                                        showProgressModal.value = false;
                                        progressValue.value = 0;
                                        progressText.value = '正在停止...';
                                        progressList.value = [];
                                        operationType.value = '';
                                    }, 1000);
                                    
                                    return; // 结束处理
                                }
                                
                                // 处理成功信息
                                else if (jsonData.type === 'success') {
                                    progressValue.value = 100;
                                    progressText.value = '停止完成！';
                                    
                                    // 标记完成
                                    progressList.value = [{
                                        progress: jsonData.info,
                                        enable: true
                                    }];
                                    
                                    message.success('停止实验设计成功');
                                    
                                    // 1秒后关闭弹窗并刷新列表
                                    setTimeout(() => {
                                        showProgressModal.value = false;
                                        progressValue.value = 0;
                                        progressText.value = '正在停止...';
                                        progressList.value = [];
                                        operationType.value = '';
                                        
                                        // 刷新列表
                                        load();
                                    }, 1000);
                                    
                                    return; // 结束处理
                                }
                            } catch (e) {
                                console.error('解析停止SSE数据失败:', e);
                            }
                        }
                    }
                }
            } catch (error) {
                console.error('处理停止SSE数据流时出错:', error);
                message.error(error.message || '停止实验设计失败');
                showProgressModal.value = false;
                progressValue.value = 0;
                progressText.value = '正在停止...';
                progressList.value = [];
                operationType.value = '';
            }
        };

        // 开始处理流
        processStream();
        
    }).catch(error => {
        console.error('停止SSE请求失败:', error);
        message.error(error.message || '停止实验设计失败');
        showProgressModal.value = false;
        progressValue.value = 0;
        progressText.value = '正在停止...';
        progressList.value = [];
        operationType.value = '';
    });
}
let progressList = ref([])

//暂停实验设计
const pauseDoe = (record) => {
  pauseSimulation({
    "ctrlDoe": true,
    "doeSig": record.doeConfigSig,
    // "recordSig": record.doeResultSig
  }).then(res => {
        if (res.code === 200) {
            load()
             message.success('暂停成功！')
        } else {
            message.error(res.message)
        }
    })
}

//恢复实验设计
const resumeDoe = (record) => {
    resumeSimulation({
      "ctrlDoe": true,
      "doeSig": record.doeConfigSig
    }).then(res => {
        if (res.code === 200) {
            load()
            store.commit('SET_startSimlitionStatus', ('doe' + record.doeConfigSig));
            message.success('恢复成功！')
        } else {
            message.error(res.message)
        }
    })
}

// 获取当前正在执行的步骤
const getCurrentStep = () => {
  if (progressList.value.length === 0) return '';
  const firstFalseStep = progressList.value.find(item => !item.enable);
  return firstFalseStep ? firstFalseStep.progress : progressList.value[progressList.value.length - 1].progress;
}

//启动
const startUpDoE = (record) => {
    showProgressModal.value = true
    progressValue.value = 0
    progressText.value = '正在启动...'
    progressList.value = []
    operationType.value = 'start'
    
    // 直接创建SSE连接来接收启动进度
    const token = sessionStorage.getItem('token');
    const headers = new Headers();
    if (token) {
        headers.append('Authorization', 'admin-Token=' + token);
    }
    headers.append('Content-Type', 'application/json');

    // 构建SSE URL
    const baseUrl = window.BaseUrl || '';
    const sseEndpoint = '/lavic-core/startSimulation';
    const fullUrl = `${baseUrl}${sseEndpoint}`;

    const requestData = {
        "configId": record.doeConfigSig,
        "startType": "doe"
    };

    fetch(fullUrl, {
        method: 'POST',
        headers: headers,
        body: JSON.stringify(requestData),
        cache: 'no-store',
        credentials: 'same-origin'
    }).then(response => {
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

        // 循环读取数据流
        const processStream = async () => {
            try {
                while (true) {
                    const { value, done } = await reader.read();

                    // 如果流结束，退出循环
                    if (done) {
                        console.log('启动SSE连接已关闭');
                        break;
                    }

                    // 解码接收到的数据
                    const chunk = decoder.decode(value, { stream: true });
                    buffer += chunk;

                    // 按照SSE协议处理数据 - 每条消息以双换行分隔
                    while (buffer.includes('\n\n')) {
                        const messageIndex = buffer.indexOf('\n\n');
                        const messageData = buffer.slice(0, messageIndex);
                        buffer = buffer.slice(messageIndex + 2);

                        // 处理消息 - 提取data字段
                        if (messageData.startsWith('data:')) {
                            const data = messageData.slice(5).trim();
                            try {
                                const jsonData = JSON.parse(data);
                                
                                // 处理步骤信息
                                if (jsonData.type === 'step_info') {
                                    // 更新进度值（将0-1的范围转换为0-100）
                                    progressValue.value = Math.floor(jsonData.progress * 100);
                                    progressText.value = `总进度: ${progressValue.value}%`;
                                    
                                    // 添加到进度列表用于显示
                                    progressList.value = [{
                                        progress: jsonData.info,
                                        enable: false
                                    }];
                                }
                                
                                // 处理失败信息
                                else if (jsonData.type === 'fail') {
                                    progressValue.value = 0;
                                    progressText.value = jsonData.info || '启动失败！';
                                    
                                    // 显示失败消息
                                    message.error(jsonData.info || '启动实验设计失败');
                                    
                                    // 关闭弹窗并重置状态
                                    setTimeout(() => {
                                        showProgressModal.value = false;
                                        progressValue.value = 0;
                                        progressText.value = '正在启动...';
                                        progressList.value = [];
                                        operationType.value = '';
                                    }, 1000);
                                    
                                    return; // 结束处理
                                }
                                
                                // 处理成功信息
                                else if (jsonData.type === 'success') {
                                    progressValue.value = 100;
                                    progressText.value = '启动完成！';
                                    
                                    // 标记完成
                                    progressList.value = [{
                                        progress: jsonData.info,
                                        enable: true
                                    }];
                                    
                                    // 设置状态
                                    store.commit('SET_heartBeat', 'OPEN');
                                    store.commit('SET_startSimlitionStatus', ('doe' + record.doeConfigSig));
                                    message.success('启动实验设计成功');
                                    
                                    // 1秒后关闭弹窗并跳转
                                    setTimeout(() => {
                                        showProgressModal.value = false;
                                        progressValue.value = 0;
                                        progressText.value = '正在启动...';
                                        progressList.value = [];
                                        operationType.value = '';
                                        
                                        // 刷新列表并跳转
                                        load();
                                        router.push({
                                            path: '/situationPage',
                                            query: {
                                                simulationSig: record.attachedScenarioSig,
                                                startType: 'doe',
                                                doeConfigSig: record.doeConfigSig,
                                                name: record.scenarioName,
                                                type: 'run'
                                            }
                                        });
                                    }, 1000);
                                    
                                    return; // 结束处理
                                }
                            } catch (e) {
                                console.error('解析启动SSE数据失败:', e);
                            }
                        }
                    }
                }
            } catch (error) {
                console.error('处理启动SSE数据流时出错:', error);
                message.error(error.message || '启动实验设计失败');
                showProgressModal.value = false;
                progressValue.value = 0;
                progressText.value = '正在启动...';
                progressList.value = [];
                operationType.value = '';
            }
        };

        // 开始处理流
        processStream();
        
    }).catch(error => {
        console.error('启动SSE请求失败:', error);
        message.error(error.message || '启动实验设计失败');
        showProgressModal.value = false;
        progressValue.value = 0;
        progressText.value = '正在启动...';
        progressList.value = [];
        operationType.value = '';
    });
}

const stopCheckInterval = ref(null) // 新增定时器，用于检测 Stopping 状态
const load = async () => {  //初始加载
    loading.value = true
    getAllDoeConfig({
        pageNum: current.value,
        pageSize: pageSize.value
    }).then(async res => {
        if (res.code === 200) {
            dataSource.value = res.data.content
            // 如果有任何记录为 Stopping，则启动 stopCheckInterval，让它不断调用 load(1)
            const hasStopping = dataSource.value.some(item => item.doeStatus === 'Stopping')
            if (hasStopping && !stopCheckInterval.value) {
                stopCheckInterval.value = setInterval(() => {
                load()
                }, 1000)
            } else if (!hasStopping && stopCheckInterval.value) {
                // 如果没有记录为 Stopping 且定时器存在，说明都已变为 Unstart 或其它状态
                clearInterval(stopCheckInterval.value)
                store.commit('SET_doeChangeStatus', -1)
                stopCheckInterval.value = null
            }
            //如果运行的id等于当前id，并且状态为running，那么按钮显示为，暂停，并且停止可用，其他数据的按钮不可用，如果为pasued，那么按钮显示为恢复，停止可用，其他按钮不可用，如果为unstart，那么按钮显示为启动，停止不可用，其他数据的按钮都可用，如果为stopping,那么当前数据的按钮不可用，其他数据的启动按钮可用，停止不可用，如果为starting，那么当前数据的按钮不可用，其他数据的按钮都不可用
            total.value = res.data.totalElements
            loading.value = false
        }else {
            message.error(res.message)
        }
    })
}

/**
 * 主按钮点击逻辑
 */
const _handleMainButton = (record) => {
    let num = store.getters.getDoeChangeStatus
    num++
    store.commit('SET_doeChangeStatus', num)
    if (record.doeStatus === 'Unstart') {
        startUpDoE(record);
    } else if (record.doeStatus === 'Running') {
        pauseDoe(record);
    } else if (record.doeStatus === 'Paused') {
        resumeDoe(record);
    }
};

const viewSituation = (record) => {
    router.push({
        path: '/situationPage',
        query: {
            simulationSig: record.attachedScenarioSig,
            startType: 'doe',
            doeConfigSig: record.doeConfigSig,
            name: record.scenarioName,
            type: 'run'
        }
    });
};


const _handleClick = () => {  //新增窗口
    DoEsaveVis.value = 1
    open.value = true
    formState.value = {}
}
const _edirDoE = (record, value) => {  //编辑页面
    DoEVisual.value = value
    DoeRecord.value = record
}

const _startupDetailDoE = (record, value) => {  //运行详情
    DoEVisual.value = value
    DoeRecord.value = record
}

const _goBack = () => {  //返回编辑运行详情显示消除
    DoEVisual.value = 0
    DoeRecord.value = {}
    load()
}
const _handleClose = () => { //新增页面回退
    open.value = false
    load()
}

const delDoE = async (data) => {
    let res = await deleteDoe({ doeSig: data.doeConfigSig })
    if (res.code === 200) {
        message.success('删除成功!')
        load()
    } else {
        message.error(res.message)
    }
}

// 分页相关函数
const handleFileChange = (e) => {
  selectedFile.value = e.target.files[0];
};

const importFile = () => {
  if (selectedFile.value) {
    handleImportDoEData(selectedFile.value);
    showImportModal.value = false;
  }
};

const navigateToCreate = () => {
  // handleClick(); // 复用已有新增函数
  isAddEdit.value = true
  router.push({
    path: '/DoeEditDetials',
    query: {
      type: 'add',
      page: 2
    }
  });
};

//实验设计配置编辑
const editDOE = (item) => {
  // edirDoE(item, 1); // 使用已有编辑函数
  router.push({
    path: '/DoeEditDetials',
    query: {
      type: 'edit',
      id: item.doeConfigSig,
      page: 2,
      scenarioSig: item.attachedScenarioSig
    }
  });
};

const deleteDOE = (item) => {
  itemToDelete.value = item;
  showDeleteModal.value = true;
};

const confirmDelete = () => {
  if (itemToDelete.value) {
    delDoE(itemToDelete.value);
    showDeleteModal.value = false;
    itemToDelete.value = null;
  }
};

const exportDOE = (item) => {
  downloadDoE(item);
};

const navigateToBatch = (batchId) => {
  // 实现批次导航
  console.log('Navigate to batch:', batchId);
  showBatchesModal.value = false;
};

const _showAllBatches = (item) => {
  selectedItemBatches.value = item.batches || [];
  showBatchesModal.value = true;
};

// 分页相关方法
const handlePageChange = (_) => {
  load();
};

</script>

<style>
.daisy-card-base thead th {
  position: sticky;
  top: 0;
  z-index: 10;
  background-color: #f9fafb;
}

.gaea-dark .daisy-card-base thead th {
  background-color: #374151;
}

/* 确保水平滚动时表格背景色一致 */
.daisy-card-base .overflow-x-auto {
  scrollbar-width: thin;
}
</style>