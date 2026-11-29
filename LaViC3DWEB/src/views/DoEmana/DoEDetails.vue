<template>
    <!-- 运行详情 -->
    <div class="bg-white gaea-dark:bg-gray-900 p-8" style="overflow-y: auto;height: 100vh;">
        <div class="container mx-auto">
            <!-- <h2 class="text-2xl font-bold mb-6">运行记录</h2> -->
            <!-- 监控信息仪表盘 -->
            <div class="mb-12">
                <div class="grid grid-cols-1 md:grid-cols-3 gap-4">
                    <!-- 总运行任务 -->
                    <div class="rounded-lg shadow-md p-6 border-t-4 border-purple-500 bg-white relative transition-all duration-300 hover:-translate-y-1 hover:shadow-lg hover:rounded-b-xl">
                        <div class="flex justify-between">
                            <div>
                                <h3 class="text-lg font-medium text-gray-700">总运行任务</h3>
                                <p class="text-3xl font-bold mt-2">{{ total }}</p>
                            </div>
                            <div class="bg-purple-100 rounded-full w-12 h-12 flex items-center justify-center">
                                <i class="fas fa-sync-alt text-purple-500"></i>
                            </div>
                        </div>
                    </div>
                    
                    <!-- 运行中任务 -->
                    <div class="rounded-lg shadow-md p-6 border-t-4 border-blue-500 bg-white relative transition-all duration-300 hover:-translate-y-1 hover:shadow-lg hover:rounded-b-xl">
                        <div class="flex justify-between">
                            <div>
                                <h3 class="text-lg font-medium text-gray-700">运行中任务</h3>
                                <p class="text-3xl font-bold mt-2">{{ recordCountData.runningCount }}</p>
                            </div>
                            <div class="bg-blue-100 rounded-full w-12 h-12 flex items-center justify-center">
                                <i class="fas fa-spinner fa-spin text-blue-500"></i>
                            </div>
                        </div>
                    </div>
                    
                    <!-- 已完成任务 -->
                    <div class="rounded-lg shadow-md p-6 border-t-4 border-green-500 bg-white relative transition-all duration-300 hover:-translate-y-1 hover:shadow-lg hover:rounded-b-xl">
                        <div class="flex justify-between">
                            <div>
                                <h3 class="text-lg font-medium text-gray-700">已完成任务</h3>
                                <p class="text-3xl font-bold mt-2">{{ recordCountData.finishedCount }}</p>
                            </div>
                            <div class="bg-green-100 rounded-full w-12 h-12 flex items-center justify-center">
                                <i class="fas fa-check text-green-500"></i>
                            </div>
                        </div>
                    </div>
                    
                    <!-- 服务器状态 -->
                    <!-- <div class="rounded-lg shadow-md p-6 border-t-4 border-yellow-500 bg-white relative transition-all duration-300 hover:-translate-y-1 hover:shadow-lg hover:rounded-b-xl">
                        <div class="flex justify-between">
                            <div>
                                <h3 class="text-lg font-medium text-gray-700">服务器状态</h3>
                                <p class="text-3xl font-bold mt-2">正常</p>
                            </div>
                            <div class="bg-yellow-100 rounded-full w-12 h-12 flex items-center justify-center">
                                <i class="fas fa-server text-yellow-500"></i>
                            </div>
                        </div>
                    </div> -->
                </div>
            </div>
            
            <!-- 筛选区域 -->
            <!-- <h2 class="text-2xl font-bold mb-6">运行筛选选项</h2> -->
            <div class="rounded-lg shadow-md p-6 mb-6 bg-white">
                <div class="grid grid-cols-1 md:grid-cols-5 gap-6">
                    <div class="form-group">
                        <label class="block text-gray-700 font-medium mb-2">想定筛选</label>
                        <div class="relative">
                            <select v-model="filters.simulationSig" @change="getInsDetailsRunningList(filters.simulationSig)" class="daisy-select">
                                <option value="">全部想定</option>
                                <option v-for="sim in simList" :key="sim.simulationSig" :value="sim.simulationSig">{{ sim.simulationName }}</option>
                            </select>
                        </div>
                    </div>
                    <div class="form-group">
                        <label class="block text-gray-700 font-medium mb-2">DoE筛选</label>
                        <div class="relative">
                            <select v-model="filters.doe" @change="getInsDetailsRunningList(filters.doe)" class="daisy-select">
                                <option value="">全部DoE</option>
                                <option v-for="doe in doeList" :key="doe.doeConfigSig" :value="doe.doeConfigSig">{{ doe.topic }}</option>
                            </select>
                        </div>
                    </div>
                    <div class="form-group">
                        <label class="block text-gray-700 font-medium mb-2">状态筛选</label>
                        <div class="relative">
                            <select v-model="filters.status" class="daisy-select">
                                <option value="">全部状态</option>
                                <option value="Unstart">未启动</option>
                                <option value="Running">运行中</option>
                                <option value="Stopping">关闭中</option>
                                <option value="Starting">启动中</option>
                                <option value="Finished">已完成</option>
                            </select>
                        </div>
                    </div>
                    <!-- 时间筛选 -->
                    <div class="form-group" id="time-filter">
                        <label class="block text-gray-700 font-medium mb-2">时间筛选</label>
                        <a-range-picker 
                            :show-time="{ format: 'HH:mm:ss',okText:'确认' }" 
                            style="border-radius: 0.5rem;height: 40px;" 
                            format="YYYY-MM-DD HH:mm:ss"
                            :value="filters.timeValue"
                            :placeholder="['开始时间', '结束时间']"
                            @ok="handleChangeTime" />
                    </div>
                    
                    <div class="flex items-end">
                        <button @click="resetFilters" class="daisy-btn">
                            <i class="fas fa-redo-alt"></i>重置筛选器
                        </button>
                    </div>
                </div>
            </div>

            <!-- 表格控制区域 -->
            <div class="flex justify-between items-center mb-4">
                <div class="flex items-center gap-3">
                    <h2 class="text-2xl font-bold">运行记录列表</h2>
                    <!-- <span v-if="selectedRows.length > 0" class="daisy-badge daisy-badge-primary">
                        已选择 {{ selectedRows.length }} 条记录
                    </span> -->
                </div>
                <div class="flex gap-3 items-center">
                    <button class="daisy-btn daisy-btn-outline daisy-btn-error" :disabled="selectedRows.length === 0 || isLoading" @click="handleBatchDelete">
                        <i class="fas fa-trash-alt"></i>
                        批量删除
                    </button>
                    <div class="daisy-dropdown daisy-dropdown-end">
                        <button tabindex="0" :disabled="selectedRows.length === 0" class="daisy-btn daisy-btn-outline m-1">
                            <i class="fas fa-file-export"></i>导出数据
                            <i class="fas fa-chevron-down ml-1"></i>
                        </button>
                        <ul tabindex="0" class="daisy-dropdown-content z-[1] menu shadow bg-base-100 rounded-box p-2 w-full text-center">
                            <li>
                                <button 
                                    @click="exportSimulationData" 
                                    class="daisy-btn daisy-btn-outline">
                                    <i class="fas fa-cubes mr-1"></i>仿真数据
                                </button>
                            </li>
                            <li class="mt-2">
                                <button 
                                    @click="exportEvaluationData" 
                                    class="daisy-btn daisy-btn-outline">
                                    <i class="fas fa-chart-bar mr-1"></i>评估数据
                                </button>
                            </li>
                        </ul>
                    </div>
                </div>
            </div>

            <!-- 表格区域 -->
            <div class="daisy-card daisy-card-base shadow daisy-card-xl mb-4 w-full">
                <div class="w-full">
                    <div class="overflow-x-auto overflow-y-hidden bg-white gaea-dark:bg-gray-800 rounded-lg" style="max-width: 100%; width: 100%;">
                        <table class="daisy-table w-full table-fixed">
                            <thead class="bg-gray-50 gaea-dark:bg-gray-700 text-center">
                                <tr>
                                    <th scope="col" class="gaea-dark:text-gray-300 uppercase tracking-wider w-12">
                                        <div class="flex items-center justify-center">
                                            <input type="checkbox" 
                                                class="daisy-checkbox" 
                                                :checked="isAllSelected" 
                                                @change="toggleSelectAll" />
                                        </div>
                                    </th>
                                    <th scope="col" class="gaea-dark:text-gray-300 uppercase tracking-wider w-32">运行名称</th>
                                    <!-- <th scope="col" class=" gaea-dark:text-gray-300 uppercase tracking-wider">运行ID</th> -->
                                    <th scope="col" class="font-medium gaea-dark:text-gray-300 uppercase tracking-wider w-28">关联想定</th>
                                    <th scope="col" class="font-medium gaea-dark:text-gray-300 tracking-wider w-28">关联DoE</th>
                                    <th scope="col" class="gaea-dark:text-gray-300 uppercase tracking-wider w-20">启动人</th>
                                    <th scope="col" class="gaea-dark:text-gray-300 uppercase tracking-wider w-36">启动时间</th>
                                    <th scope="col" class="gaea-dark:text-gray-300 uppercase tracking-wider w-36">结束时间</th>
                                    <th scope="col" class="gaea-dark:text-gray-300 uppercase tracking-wider w-20">存储</th>
                                    <th scope="col" class="gaea-dark:text-gray-300 uppercase tracking-wider w-16">实例数</th>
                                    <th scope="col" class="gaea-dark:text-gray-300 uppercase tracking-wider w-20">状态</th>
                                    <th scope="col" class="gaea-dark:text-gray-300 uppercase tracking-wider w-80">操作</th>
                                </tr>
                            </thead>
                            <tbody class="bg-white divide-y divide-gray-200 gaea-dark:bg-gray-800 gaea-dark:divide-gray-700 text-center">
                                <tr v-for="(item, index) in filteredRunData" :key="index" class="hover:bg-gray-50 gaea-dark:hover:bg-gray-700">
                                    <td class="whitespace-nowrap gaea-dark:text-gray-400 w-12">
                                        <div class="flex items-center justify-center">
                                            <input type="checkbox" 
                                                class="daisy-checkbox" 
                                                :checked="isSelected(item)" 
                                                @change="toggleSelect(item)" />
                                        </div>
                                    </td>
                                    <td class="whitespace-nowrap gaea-dark:text-gray-400 w-32 truncate" :title="item.recordName">{{ item.recordName }}</td>
                                    <!-- <td class=" whitespace-nowrap gaea-dark:text-gray-400">{{ item.recordSig }}</td> -->
                                    <td class="whitespace-nowrap gaea-dark:text-gray-400 w-28 truncate" :title="item.doe.scenarioName">{{ item.doe.scenarioName }}</td>
                                    <td class="whitespace-nowrap gaea-dark:text-gray-400 w-28 truncate" :title="item.doe.topic">{{ item.doe.topic }}</td>
                                    <td class="whitespace-nowrap gaea-dark:text-gray-400 w-20 truncate" :title="item.audit?.startBy">
                                        {{ item.audit?.startBy }}
                                    </td>
                                    <td class="whitespace-nowrap gaea-dark:text-gray-400 w-36 ">
                                        {{ item.audit?.startTime }}
                                    </td>
                                    <td class="whitespace-nowrap gaea-dark:text-gray-400 w-36 ">
                                        {{ item.audit?.stopTime }}
                                    </td>
                                    <td class="whitespace-nowrap gaea-dark:text-gray-400 w-20">
                                        {{ (item.storageSize || '0') + ' MB' }}
                                    </td>
                                    <td class="whitespace-nowrap gaea-dark:text-gray-400 w-16">
                                        {{ item.instanceNum || '0' }}
                                    </td>
                                    <td class="whitespace-nowrap gaea-dark:text-gray-400 w-20">
                                        <span :class="getStatusClass(item.recordStatus)" class="inline-flex items-center px-1 py-0.5 rounded-full font-medium">
                                            <i :class="getStatusIcon(item.recordStatus)" class="mr-1 "></i>
                                            {{ getStatusText(item.recordStatus) }}
                                        </span>
                                    </td>
                                    <td class="whitespace-nowrap text-sm text-center w-80">
                                        <div class="flex flex-nowrap gap-1 justify-center">
                                            <button v-if="item.recordStatus === 'Finished' && item.reviewAvailable" class="daisy-btn daisy-btn-sm daisy-btn-outline" @click="handleCheckReplay(item)" title="查看回放">
                                                <i class="fas fa-play"></i>
                                                <span class="hidden lg:inline ml-1">查看回放</span>
                                            </button>
                                            <button
                                                v-if="item.recordStatus === 'Finished'"
                                                class="daisy-btn daisy-btn-sm daisy-btn-outline"
                                                @click="handleDownloadData(item)"
                                                title="下载数据（CSV）"
                                            >
                                                <i class="fas fa-download"></i>
                                                <span class="hidden lg:inline ml-1">下载数据（CSV）</span>
                                            </button>
                                        
                                            <details
                                                :class="[
                                                    'daisy-dropdown',
                                                    'daisy-dropdown-end',
                                                    index >= filteredRunData.length - 2 ? 'daisy-dropdown-top' : ''
                                                ]"
                                            >
                                                <summary
                                                    class="daisy-btn daisy-btn-sm daisy-btn-outline"
                                                    title="更多操作"
                                                >
                                                    <i class="fas fa-ellipsis-h"></i>
                                                </summary>
                                                <ul class="daisy-menu daisy-dropdown-content daisy-bg-base-100 rounded-box z-[50] w-40 p-2 shadow bg-base-100">
                                                    <li v-if="isShowBtn">
                                                        <button
                                                            class="daisy-btn daisy-btn-sm daisy-btn-ghost w-full justify-start"
                                                            @click="getAgentDoeData(item)"
                                                            title="获取调试数据"
                                                        >
                                                            <i class="fas fa-download mr-1"></i>
                                                            <span>获取调试数据</span>
                                                        </button>
                                                    </li>
                                                    <li v-else>
                                                        <button
                                                            class="daisy-btn daisy-btn-sm daisy-btn-ghost w-full justify-start"
                                                            :disabled="item.recordStatus !== 'Running'"
                                                            @click="showMainMap(item)"
                                                            title="进入运行"
                                                        >
                                                            <i class="fas fa-chart-line mr-1"></i>
                                                            <span>进入运行</span>
                                                        </button>
                                                    </li>
                                                    <li>
                                                        <button
                                                            class="daisy-btn daisy-btn-xs daisy-btn-ghost w-full justify-start"
                                                            @click="showSampleDetails(item)"
                                                            title="查看采样状态"
                                                        >
                                                            <i class="fas fa-vial mr-1"></i>
                                                            <span>采样状态</span>
                                                        </button>
                                                    </li>
                                                </ul>
                                            </details>
                                        </div>
                                    </td>
                                </tr>
                                <tr v-if="loading">
                                    <td colspan="11" class="text-center py-8">
                                        <div class="flex flex-col items-center justify-center">
                                            <span class="daisy-loading daisy-loading-spinner daisy-loading-lg daisy-text-primary daisy-mb-3"></span>
                                            <p class="gaea-dark:text-gray-300">加载中...</p>
                                        </div>
                                    </td>
                                </tr>
                                <tr v-else-if="filteredRunData.length === 0">
                                    <td colspan="11" class="text-center py-8">
                                        <div class="flex flex-col items-center justify-center">
                                            <p class="gaea-dark:text-gray-300">没有找到匹配的运行记录</p>
                                        </div>
                                    </td>
                                </tr>
                            </tbody>
                        </table>
                    </div>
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
        </div>

        <div v-if="showDownloadProgress" class="fixed bottom-4 right-4 bg-white gaea-dark:bg-gray-800 shadow rounded-lg p-4 w-64 z-50">
            <div class="text-sm mb-2">下载进度：{{ downloadProgress }}%</div>
            <progress class="daisy-progress daisy-progress-primary w-full" :value="downloadProgress" max="100"></progress>
        </div>

        <!-- 采样信息模态框 -->
        <dialog id="sample_modal" class="daisy-modal">
            <div class="daisy-modal-box">
                <h3 class="text-lg font-bold">采样信息</h3>
                <div class="py-4 overflow-x-auto">
                    <table class="min-w-full divide-y divide-gray-200 gaea-dark:divide-gray-700">
                        <thead class="bg-gray-50 gaea-dark:bg-gray-700">
                            <tr>
                                <th scope="col" class=" text-left font-medium gaea-dark:text-gray-300 uppercase tracking-wider">采样ID</th>
                                <th scope="col" class=" text-left font-medium gaea-dark:text-gray-300 uppercase tracking-wider">参数ID</th>
                                <th scope="col" class=" text-left font-medium gaea-dark:text-gray-300 uppercase tracking-wider">计算值</th>
                            </tr>
                        </thead>
                        <tbody class="bg-white divide-y divide-gray-200 gaea-dark:bg-gray-800 gaea-dark:divide-gray-700">
                            <tr v-for="(sample, index) in sampleTable" :key="index" class="hover:bg-gray-50 gaea-dark:hover:bg-gray-700">
                                <td class=" whitespace-nowrap gaea-dark:text-gray-400">{{ sample.varSampleSig }}</td>
                                <td class=" whitespace-nowrap gaea-dark:text-gray-400">{{ sample.varSelectionSig }}</td>
                                <td class=" whitespace-nowrap gaea-dark:text-gray-400">{{ sample.varSampleValue }}</td>
                            </tr>
                            <tr v-if="sampleTable.length === 0">
                                <td colspan="3" class="text-center py-8">
                                    <div class="flex flex-col items-center justify-center">
                                        <p class="gaea-dark:text-gray-300">暂无采样数据</p>
                                    </div>
                                </td>
                            </tr>
                        </tbody>
                    </table>
                </div>
                <div class="daisy-modal-action">
                    <form method="dialog">
                        <button class="daisy-btn daisy-btn-sm">
                            <i class="fas fa-check mr-1"></i>关闭
                        </button>
                    </form>
                </div>
            </div>
        </dialog>

        <!-- 确认删除模态框 -->
        <dialog id="delete_confirm_modal" class="daisy-modal">
            <div class="daisy-modal-box">
                <h3 class="text-lg font-bold text-red-600">
                    <i class="fas fa-exclamation-triangle mr-2"></i>
                    确认删除
                </h3>
                <p class="py-4 text-gray-700">
                    您确定要删除选中的 <span class="font-bold text-red-600">{{ selectedRows.length }}</span> 条运行记录吗？
                    <br>
                    <span class="text-sm text-gray-500 mt-2 block">此操作不可撤销，请谨慎操作。</span>
                </p>
                <div class="daisy-modal-action">
                    <button 
                        class="daisy-btn daisy-btn-outline" 
                        @click="cancelBatchDelete"
                        :disabled="isLoading">
                        <i class="fas fa-times mr-1"></i>
                        取消
                    </button>
                    <button 
                        class="daisy-btn daisy-btn-error" 
                        @click="confirmBatchDelete"
                        :disabled="isLoading">
                        <span v-if="isLoading" class="daisy-loading daisy-loading-spinner daisy-loading-sm mr-2"></span>
                        <i v-else class="fas fa-trash-alt mr-1"></i>
                        确认删除
                    </button>
                </div>
            </div>
        </dialog>

    </div>
</template>

<script setup>
import { message } from "ant-design-vue";
import { ref, onMounted, computed, onUnmounted } from "vue"
import { getDoeById, getDoeInstByDoEAndCopy, getDoeInstData, getAllDoeConfig, getCopyNos, getAllRecord, getAllSysOfSysStep,deleteBatchRecord,getRecordCount } from '../../utils/cesium'
import { useStore } from 'vuex';
import DataPagination from '../../components/Common/DataPagination.vue';
import { useRoute, useRouter } from 'vue-router';

const router = useRouter();
const _store = useStore(); // 获取 Vuex store 实例，重命名为_store避免linter错误
const route = useRoute();

const isShowBtn = window.isShowDebugGetDataBtn;
const batchDetails = ref();
const loading = ref(false);
const current = ref(1);
const pageSize = ref(10);
const IntervalTime = ref(5000);
const total = ref(0);
const formstate = ref({
    topic: '',
    background: '',
    purpose: '',
    samplingMethod: '',
    factorDesign: '',
    attachedScenarioSig: ''
});

// 多选相关
const selectedRows = ref([]);
const showDownloadProgress = ref(false);
const downloadProgress = ref(0);
// 所有已选择的记录Map，键为记录ID，值为完整记录对象
const selectedRowsMap = ref(new Map());
let isLoading = ref(false);
//点击触发批量删除
const handleBatchDelete = async () => {
    // 显示确认删除的modal
    document.getElementById('delete_confirm_modal').showModal();
}

// 确认删除函数
const confirmBatchDelete = async () => {
    isLoading.value = true;
    const data = selectedRows.value.map(item => item.recordSig)
    const res = await deleteBatchRecord(data);
    if (res.code === 200) {
        message.success('批量删除成功');
        selectedRows.value = [];
        selectedRowsMap.value.clear();
        getInsDetailsRunningList();
    }
    isLoading.value = false;
    // 关闭modal
    document.getElementById('delete_confirm_modal').close();
}

// 取消删除函数
const cancelBatchDelete = () => {
    document.getElementById('delete_confirm_modal').close();
}

// 判断是否选中某一行
const isSelected = (row) => {
    return selectedRowsMap.value.has(row.recordSig);
};

// 切换选中状态
const toggleSelect = (row) => {
    if (selectedRowsMap.value.has(row.recordSig)) {
        selectedRowsMap.value.delete(row.recordSig);
    } else {
        selectedRowsMap.value.set(row.recordSig, row);
    }
    // 更新selectedRows数组，用于UI展示
    selectedRows.value = Array.from(selectedRowsMap.value.values());
};

// 判断是否当前页全选
const isAllSelected = computed(() => {
    if (!filteredRunData.value || filteredRunData.value.length === 0) return false;
    
    // 检查当前页面的每一项是否都被选中
    return filteredRunData.value.every(item => 
        selectedRowsMap.value.has(item.recordSig)
    );
});

// 切换全选状态
const toggleSelectAll = () => {
    if (isAllSelected.value) {
        // 取消当前页全选
        filteredRunData.value.forEach(item => {
            selectedRowsMap.value.delete(item.recordSig);
        });
    } else {
        // 全选当前页
        filteredRunData.value.forEach(item => {
            selectedRowsMap.value.set(item.recordSig, item);
        });
    }
    // 更新selectedRows数组
    selectedRows.value = Array.from(selectedRowsMap.value.values());
};

// 清空所有选择
const clearSelection = () => {
    selectedRowsMap.value.clear();
    selectedRows.value = [];
};

// 导出评估数据
const exportEvaluationData = () => {
    if (selectedRows.value.length === 0) {
        message.warning('请先选择要导出的数据');
        return;
    }
    
    try {
        message.success('正在下载评估数据，请稍后！');
        
        const xhr = new XMLHttpRequest();
        const url = `${window.BaseUrl}/lavic-core/getRecordResult`;
        
        xhr.open('post', url);
        xhr.setRequestHeader('Content-Type', 'application/json');
        
        // 添加Authorization请求头
        const token = sessionStorage.getItem('token');
        xhr.setRequestHeader('Authorization', 'admin-Token=' + token);
        xhr.responseType = 'blob'; // 必须设置为blob才能获取文件内容
        
        xhr.onload = () => {
            if (xhr.status === 200) {
                const blob = xhr.response;
                let filename = 'evaluation_data.json'; // 默认文件名
                
                // 从响应头中获取文件名
                const contentDisposition = xhr.getResponseHeader('Content-Disposition');
                if (contentDisposition) {
                    const matches = /filename[^;=\n]*=((['"]).*?\2|[^;\n]*)/.exec(contentDisposition);
                    if (matches !== null && matches[1]) {
                        // 解码URL编码的文件名
                        try {
                            filename = decodeURIComponent(matches[1].replace(/['"]/g, '')); // 去除引号并解码URL编码
                        } catch (e) {
                            // 如果解码失败，使用原始值
                            filename = matches[1].replace(/['"]/g, '');
                            console.error('文件名解码失败:', e);
                        }
                    }
                }
                
                // 下载文件
                const a = document.createElement('a');
                const url = window.URL.createObjectURL(blob);
                a.href = url;
                a.download = filename;
                a.click();
                window.URL.revokeObjectURL(url);
                
                message.success('评估数据导出成功');
            } else {
                message.error('下载失败！请重试！');
            }
        };
        
        xhr.onerror = () => {
            message.error('下载出错！请检查网络连接！');
        };
        
        // 发送请求，传递所选记录ID
        xhr.send(JSON.stringify(selectedRows.value.map(item => item.recordSig)));
        
    } catch (error) {
        console.error('导出评估数据失败:', error);
        message.error('导出评估数据失败');
    }
};

// 导出仿真数据
const exportSimulationData = () => {
    if (selectedRows.value.length === 0) {
        message.warning('请先选择要导出的数据');
        return;
    }
    
    try {
        message.success('正在下载仿真数据，请稍后！');
        
        const xhr = new XMLHttpRequest();
        const recordSigs = selectedRows.value.map(item => item.recordSig).join(',');
        const url = `${window.BaseUrl}/lavic-core/getRecordData?recordSig=${recordSigs}`;
        
        xhr.open('post', url);
        xhr.setRequestHeader('Content-Type', 'application/json');
        
        // 添加Authorization请求头
        const token = sessionStorage.getItem('token');
        xhr.setRequestHeader('Authorization', 'admin-Token=' + token);
        xhr.responseType = 'blob'; // 必须设置为blob才能获取文件内容
        
        xhr.onload = () => {
            if (xhr.status === 200) {
                const blob = xhr.response;
                let filename = 'simulation_data.json'; // 默认文件名
                
                // 从响应头中获取文件名
                const contentDisposition = xhr.getResponseHeader('Content-Disposition');
                if (contentDisposition) {
                    const matches = /filename[^;=\n]*=((['"]).*?\2|[^;\n]*)/.exec(contentDisposition);
                    if (matches !== null && matches[1]) {
                        // 解码URL编码的文件名
                        try {
                            filename = decodeURIComponent(matches[1].replace(/['"]/g, '')); // 去除引号并解码URL编码
                        } catch (e) {
                            // 如果解码失败，使用原始值
                            filename = matches[1].replace(/['"]/g, '');
                            console.error('文件名解码失败:', e);
                        }
                    }
                }
                
                // 下载文件
                const a = document.createElement('a');
                const url = window.URL.createObjectURL(blob);
                a.href = url;
                a.download = filename;
                a.click();
                window.URL.revokeObjectURL(url);
                
                message.success('仿真数据导出成功');
            } else {
                message.error('下载失败！请重试！');
            }
        };
        
        xhr.onerror = () => {
            message.error('下载出错！请检查网络连接！');
        };
        
        // 发送请求，传递所选记录ID
        xhr.send(JSON.stringify(selectedRows.value.map(item => item.recordSig)));
        
    } catch (error) {
        console.error('导出仿真数据失败:', error);
        message.error('导出仿真数据失败');
    }
};

// 筛选条件
const filters = ref({
    doe: '',
    status: '',
    copyFileNo: '',
    simulationSig: '',
    timeValue: []
});

// 重置筛选
const resetFilters = () => {
    filters.value = {
        doe: '',
        status: '',
        copyFileNo: null,
        simulationSig: '',
        timeValue: []
    };
    clearSelection(); // 清空选择
};

const runDataTableList = ref([]); // 列表

// 筛选后的数据
const filteredRunData = computed(() => {
    if (!runDataTableList.value) return [];

    let result = runDataTableList.value;

    if (filters.value.status) {
        result = result.filter(item => item.recordStatus === filters.value.status);
    }
    return result;
});

let sampleTable = ref([]);
const getListInterVal = ref(null);
let doeList = ref([]);

// 处理时间筛选
const handleChangeTime = (value) => {
    if (value && value.length === 2) {
        filters.value.timeValue = value;
        getInsDetailsRunningList();
    }
};

// 记录数量数据
const recordCountData = ref({
    runningCount: 0,
    finishedCount: 0,
    failedCount: 0,
    unstartCount: 0
});

//获取到运行记录数量情况
const getRecordCountData = async () => {
    const res = await getRecordCount()
    if (res.code === 200) {
        // 处理接口返回的数据
        res.data.forEach(item => {
            switch (item._id) {
                case 'Running':
                    recordCountData.value.runningCount = item.total_count;
                    break;
                case 'Finished':
                    recordCountData.value.finishedCount = item.total_count;
                    break;
                case 'Failed':
                    recordCountData.value.failedCount = item.total_count;
                    break;
                case 'Unstart':
                    recordCountData.value.unstartCount = item.total_count;
                    break;
            }
        });
    }
}


//生命周期
onMounted(() => {
    // 尝试从缓存恢复页面状态
    const cachedState = _store.getters.getDoeDetailsCache;
    const cacheAge = cachedState.lastUpdateTime ? Date.now() - cachedState.lastUpdateTime : Infinity;
    let shouldLoadData = true;
    
    console.log('DoEDetails onMounted - 检查缓存状态:', cachedState);
    console.log('缓存时间差:', cacheAge, '毫秒');
    
    // 如果缓存数据存在且在5分钟内（300000ms），则使用缓存
    if (cachedState.lastUpdateTime && cacheAge < 300000 && cachedState.tableData.length > 0) {
        console.log('缓存有效，恢复状态...');
        // 恢复筛选条件
        filters.value = { ...cachedState.filterValue };
        // 恢复分页状态
        current.value = cachedState.pageNum;
        pageSize.value = cachedState.pageSize;
        // 恢复选中行
        selectedRows.value = cachedState.selectedRows || [];
        // 恢复选中行映射
        selectedRowsMap.value.clear();
        cachedState.selectedRows?.forEach(row => {
            selectedRowsMap.value.set(row.recordSig, row);
        });
        // 恢复表格数据
        if (cachedState.tableData && cachedState.tableData.length > 0) {
            runDataTableList.value = cachedState.tableData;
            total.value = cachedState.total;
            shouldLoadData = false; // 有缓存数据，不需要重新加载
            console.log('表格数据已恢复，条数:', cachedState.tableData.length, '选中行数:', selectedRows.value.length);
        }
        
        console.log('DoE页面状态已从缓存恢复');
    } else {
        console.log('无有效缓存，将重新加载数据');
    }
    
    getRecordCountData()
    getScenarioList()
    getDoeList();
    
    // 只有在没有缓存数据时才调用数据加载
    if (shouldLoadData) {
        console.log('调用 getInsDetailsRunningList 加载数据');
        getInsDetailsRunningList()
    } else {
        console.log('跳过数据加载，使用缓存数据');
    }
    
    if (route.query.id) {
        filters.value.doe = route.query.id;
        getBatchList();
        DoeById(route.query.id);
        // if (!batchDetails.value || !batchDetails.value.running) {
        //     getInsDetailsRunningList(route.query.id);
        //     getListInterVal.value = setInterval(() => {
        //         getInsDetailsRunningList(route.query.id);
        //     }, IntervalTime.value);
        // } else {
        //     getInsDetailsList(route.query.id);
        //     getListInterVal.value = setInterval(() => {
        //         getInsDetailsList(route.query.id);
        //     }, IntervalTime.value);
        // }
    }
});
let simList = ref([]);
//获取到所有想定
const getScenarioList = async () => {
    const res = await getAllSysOfSysStep({
        pageNum: 1,
        pageSize: 9999,
    });
    if (res.code === 200) {
        simList.value = res.data.content;
    }
}

// 获取DoE列表
const getDoeList = async () => {
    const res = await getAllDoeConfig({
        pageNum: 1,
        pageSize: 9999
    })
    if (res.code === 200) {
        doeList.value = res.data.content;
    }
}

// 获取状态样式
const getStatusClass = (status) => {
    switch (status) {
        case 'Running': return 'bg-green-100 text-green-800 gaea-dark:bg-green-900 gaea-dark:text-green-200';
        case 'Unstart': return 'bg-red-100 text-red-800 gaea-dark:bg-red-900 gaea-dark:text-red-200';
        case 'Starting': return 'bg-blue-100 text-blue-800 gaea-dark:bg-blue-900 gaea-dark:text-blue-200';
        case 'Stopping': return 'bg-yellow-100 text-yellow-800 gaea-dark:bg-yellow-900 gaea-dark:text-yellow-200';
        case 'Finished': return 'bg-green-100 text-green-800 gaea-dark:bg-green-900 gaea-dark:text-green-200';
        case 'PartRunning': return 'bg-yellow-100 text-yellow-800 gaea-dark:bg-yellow-900 gaea-dark:text-yellow-200';
        case 'Failed': return 'bg-red-100 text-red-800 gaea-dark:bg-red-900 gaea-dark:text-red-200';
        case 'Waiting': return 'bg-gray-100 text-gray-800 gaea-dark:bg-gray-800 gaea-dark:text-gray-200';
        default: return 'bg-gray-100 text-gray-800 gaea-dark:bg-gray-800 gaea-dark:text-gray-200';
    }
};

// 获取状态文本
const getStatusText = (status) => {
    switch (status) {
        case 'Running': return '运行中';
        case 'Unstart': return '未启动';
        case 'Starting': return '启动中';
        case 'Stopping': return '关闭中';
        case 'Finished': return '已完成';
        case 'PartRunning': return '部分运行';
        case 'Failed': return '失败';
        case 'Waiting': return '等待中';
        default: return '未知';
    }
};

// 获取状态图标
const getStatusIcon = (status) => {
    switch(status) {
        case 'Running': return 'fas fa-spinner fa-spin';
        case 'Unstart': return 'fas fa-stop-circle';
        default: return 'fas fa-question-circle';
    }
};

let batchList = ref([]);
// 获取批次列表
const getBatchList = async () => {
    const res = await getCopyNos({
        doeSig: filters.value.doe,
        pageNum: 1,
        pageSize: 9999
    })
    if (res.code === 200) {
        batchList.value = res.data.content;
        filters.value.copyFileNo = route.query.batchId ? route.query.batchId : '';
        //循环batchList找到选择的doe并赋值给batchDetails
        const selectedDoe = batchList.value.find(item => item.copyFileNo === filters.value.copyFileNo);
        batchDetails.value = selectedDoe;
    }
}


//组件销毁前清除定时器
onUnmounted(() => {
    // 清除所有定时器
    clearInterval(getListInterVal.value);
});

//下载json文件
const downloadJson = (data, filename) => {
    const blob = new Blob([JSON.stringify(data, null, 2)], { type: 'application/json' });
    const url = URL.createObjectURL(blob);
    const a = document.createElement('a');
    a.href = url;
    a.download = filename;
    document.body.appendChild(a);
    a.click();
    document.body.removeChild(a);
    URL.revokeObjectURL(url);
};

//点击获取到agentData和运行样式，条令，doe数据
const getAgentDoeData = (record) => {
    getDoeInstData({
        doeSig: record.attachedDoEConfigSig,
        recordSig: record.recordSig
    }).then(res => {
        downloadJson(res, 'doeInstData.json');
    }).catch(err => {
        console.log(err);
        message.error('获取数据失败');
    });
};

const safeJsonParse = (s) => {
    try { return JSON.parse(s); } catch { return null; }
};

const handleDownloadData = (record) => {
    try {
        const token = sessionStorage.getItem('token');
        showDownloadProgress.value = true;
        downloadProgress.value = 0;
        const progressUrl = new URL(`${window.BaseUrl}/lavic-core/getRecordDataProgress`);
        progressUrl.searchParams.append('recordSig', record.recordSig);
        const controller = new AbortController();
        fetch(progressUrl, {
            method: 'GET',
            headers: {
                Authorization: 'admin-Token=' + token
            },
            signal: controller.signal
        }).then(async (response) => {
            if (!response.ok) throw new Error(`HTTP error! status: ${response.status}`);
            const reader = response.body.getReader();
            const decoder = new TextDecoder();
            let buffer = '';
            while (true) {
                const { done, value } = await reader.read();
                if (done) break;
                buffer += decoder.decode(value, { stream: true });
                const lines = buffer.split('\n');
                buffer = lines.pop();
                for (const line of lines) {
                    if (line.startsWith('data:')) {
                        const dataStr = line.slice(5).trim();
                        if (!dataStr) continue;
                        const dataObj = safeJsonParse(dataStr);
                        if (dataObj) {
                            if (typeof dataObj.progress !== 'undefined') {
                                downloadProgress.value = Number(dataObj.progress);
                            }
                            if (typeof dataObj.message === 'string' && dataObj.message.includes('源文件不存在')) {
                                message.error('下载失败：' + dataObj.message);
                                showDownloadProgress.value = false;
                                if (controller && typeof controller.abort === 'function') {
                                    controller.abort();
                                }
                            }
                        }
                    }
                }
            }
            showDownloadProgress.value = false;
        }).catch(() => {
            showDownloadProgress.value = false;
        });
        message.success('正在下载请稍后！');
        const xhr = new XMLHttpRequest();
        const url = `${window.BaseUrl}/lavic-core/getRecordData?recordSig=${encodeURIComponent(record.recordSig)}`;
        xhr.open('post', url);
        xhr.setRequestHeader('Content-Type', 'application/json');
        xhr.setRequestHeader('Authorization', 'admin-Token=' + token);
        xhr.responseType = 'blob';
        xhr.onload = () => {
            if (xhr.status === 200) {
                const blob = xhr.response;
                let filename = 'recordData.csv';
                const contentDisposition = xhr.getResponseHeader('Content-Disposition');
                const matches = /filename[^;=\n]*=((['"]).*?\2|[^;\n]*)/.exec(contentDisposition);
                if (matches !== null && matches[1]) {
                    try {
                        filename = decodeURIComponent(matches[1].replace(/['"]/g, ''));
                    } catch {
                        filename = matches[1].replace(/['"]/g, '');
                    }
                }
                const a = document.createElement('a');
                const u = window.URL.createObjectURL(blob);
                a.href = u;
                a.download = filename;
                a.click();
                window.URL.revokeObjectURL(u);
            } else {
                message.error('下载失败！请重试！');
                showDownloadProgress.value = false;
                if (controller && typeof controller.abort === 'function') {
                    controller.abort();
                }
            }
        };
        xhr.onerror = () => {
            message.error('下载出错！请检查网络连接！');
            showDownloadProgress.value = false;
            if (controller && typeof controller.abort === 'function') {
                controller.abort();
            }
        };
        xhr.send();
    } catch {
        message.error('下载失败！请重试！');
    }
}

//点击查看回放
const handleCheckReplay = (record) => {
    const simulationSig = record?.attachedSimulationSig || record?.doe?.attachedScenarioSig;
    if (!simulationSig) {
        message.error('该运行记录缺少想定信息，无法加载实例模型');
        return;
    }

    // 设置导航来源标记
    sessionStorage.setItem('reviewNavSource', 'doeDetails');
    console.log('handleCheckReplay - 设置导航标记并跳转到回放页面');
    
    router.push({
        path: '/situationPage',
        query: {
            name: record?.doe?.scenarioName || record?.recordName || '',
            simulationSig,
            startType: 'review',
            recordSig: record.recordSig,
            reviewerStatus: record.reviewerStatus,
            reviewId: record.reviewId
        }
    })
}

//点击查看态势
const showMainMap = (record) => {
    router.push({
        path: '/situationPage',
        query: {
            simulationSig: record.attachedSimulationSig,
            startType: 'doe',
            doeConfigSig: record.attachedDoEConfigSig,
            name: record.doe.scenarioName,
            recordSig: record.recordSig
        }
    })
};

//点击显示采样详情
const showSampleDetails = (record) => {
    sampleTable.value = record.varSamples || [];
    document.getElementById('sample_modal').showModal();
};

//改变定时调用列表的接口时长 - 保留以备将来使用
const _changeTime = () => {
    IntervalTime.value = 1000;
    setTimeout(() => {
        IntervalTime.value = 5000;
    }, 60000);
};

//切换分页
const handlePageChange = ({ page, pageSize: size }) => {
    current.value = page;
    pageSize.value = size;
    
    if (!batchDetails.value || !batchDetails.value.running) {
        getInsDetailsRunningList(filters.value.doe);
    } else {
        getInsDetailsList(filters.value.doe);
    }
};

//获取到运行详情中的列表数据
const getInsDetailsRunningList = () => {
    loading.value = true;
    getAllRecord({
        doeSig: filters.value.doe,
        pageNum: current.value,
        pageSize: pageSize.value,
        simulationSig: filters.value.simulationSig
    }).then(res => {
        loading.value = false;
        if (res.code === 200) {
            total.value = res.data.totalElements;
            runDataTableList.value = res.data.content;
            
            // 刷新选中状态，而不是清空选择
            selectedRows.value = Array.from(selectedRowsMap.value.values());
            
            // 保存页面状态到缓存
            console.log('getInsDetailsRunningList - 保存DoE页面状态到缓存，选中行数:', selectedRows.value.length);
            _store.commit('SET_doeDetailsCache', {
                filterValue: filters.value,
                pageNum: current.value,
                pageSize: pageSize.value,
                selectedRows: selectedRows.value,
                tableData: runDataTableList.value,
                total: total.value,
                lastUpdateTime: Date.now()
            });
        } else {
            message.error(res.message);
        }
    }).catch(() => {
        loading.value = false;
        message.error('获取数据失败');
    });
};

//获取到运行详情中的列表数据,已经运行结束时调用
const getInsDetailsList = () => {
    loading.value = true;
    getDoeInstByDoEAndCopy({
        doeSig: filters.value.doe,
        copyNo: filters.value.copyFileNo,
        pageNum: current.value,
        pageSize: pageSize.value
    }).then(res => {
        loading.value = false;
        if (res.code === 200) {
            total.value = res.data.totalElements;
            runDataTableList.value = res.data.content;
            
            // 刷新选中状态，而不是清空选择
            selectedRows.value = Array.from(selectedRowsMap.value.values());
            
            //循环batchList找到选择的doe并赋值给batchDetails
            const selectedDoe = batchList.value.find(item => item.copyFileNo === filters.value.copyFileNo);
            batchDetails.value = selectedDoe;
            
            // 保存页面状态到缓存
            _store.commit('SET_doeDetailsCache', {
                filterValue: filters.value,
                pageNum: current.value,
                pageSize: pageSize.value,
                selectedRows: selectedRows.value,
                tableData: runDataTableList.value,
                total: total.value,
                lastUpdateTime: Date.now()
            });
        } else {
            message.error(res.message);
        }
    }).catch(() => {
        loading.value = false;
        message.error('获取数据失败');
    });
};

//获取到运行详情
const DoeById = async (id) => {
    try {
        let res = await getDoeById({ doeSig: id });
        if (res.code === 200) {
            formstate.value = res.data;
        } else {
            message.error('获取DoE详情失败');
        }
    } catch {
        message.error('获取DoE详情失败');
    }
};

// 注意：状态数量现在从接口getRecordCount获取，不再从列表数据计算

</script>

<style scoped>
/* 基础样式已通过Tailwind提供 */
/* 这里添加额外的自定义样式 */
</style>
