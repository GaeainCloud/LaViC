<template>
    <!-- doe批次列表 -->
    <div v-if="showBatch === 0" class="doeBatch w-full min-h-screen p-8 bg-white gaea-dark:bg-gray-900" style="overflow-y: auto;height: 100vh;">
        <div class="container mx-auto">
            <h2 class="text-2xl font-bold mb-6">批次监控信息仪表盘</h2>
            <!-- 监控信息仪表盘 -->
            <div class="mb-12">
                <!-- <p class="text-gray-600 mb-4">查看批次状态和相关能能指标的实时数据</p> -->
                <!-- 卡片组 -->
                <div class="grid grid-cols-1 md:grid-cols-4 gap-4">
                    <!-- 完成批次数量 -->
                    <div class="rounded-lg shadow-md p-6 border-t-4 border-green-500 bg-white relative transition-all duration-300 hover:-translate-y-1 hover:shadow-lg hover:rounded-b-xl">
                        <div class="flex justify-between">
                            <div>
                                <h3 class="text-lg font-medium text-gray-700">完成批次数量</h3>
                                <p class="text-3xl font-bold mt-2">{{ dashboardData.completed }}</p>
                            </div>
                            <div class="bg-green-100 rounded-full w-12 h-12 flex items-center justify-center">
                                <i class="fas fa-check text-green-500"></i>
                            </div>
                        </div>
                    </div>
                    
                    <!-- 进行中批次 -->
                    <div class="rounded-lg shadow-md p-6 border-t-4 border-blue-500 bg-white relative transition-all duration-300 hover:-translate-y-1 hover:shadow-lg hover:rounded-b-xl">
                        <div class="flex justify-between">
                            <div>
                                <h3 class="text-lg font-medium text-gray-700">进行中批次</h3>
                                <p class="text-3xl font-bold mt-2">{{ dashboardData.inProgress }}</p>
                            </div>
                            <div class="bg-blue-100 rounded-full w-12 h-12 flex items-center justify-center">
                                <i class="fas fa-spinner fa-spin text-blue-500"></i>
                            </div>
                        </div>
                    </div>
                    
                    <!-- 失败批次数量 -->
                    <div class="rounded-lg shadow-md p-6 border-t-4 border-red-500 bg-white relative transition-all duration-300 hover:-translate-y-1 hover:shadow-lg hover:rounded-b-xl">
                        <div class="flex justify-between">
                            <div>
                                <h3 class="text-lg font-medium text-gray-700">失败批次数量</h3>
                                <p class="text-3xl font-bold mt-2">{{ dashboardData.failed }}</p>
                            </div>
                            <div class="bg-red-100 rounded-full w-12 h-12 flex items-center justify-center">
                                <i class="fas fa-exclamation-circle text-red-500"></i>
                            </div>
                        </div>
                    </div>
                    
                    <!-- 总批次数量 -->
                    <div class="rounded-lg shadow-md p-6 border-t-4 border-purple-500 bg-white relative transition-all duration-300 hover:-translate-y-1 hover:shadow-lg hover:rounded-b-xl">
                        <div class="flex justify-between">
                            <div>
                                <h3 class="text-lg font-medium text-gray-700">总批次数量</h3>
                                <p class="text-3xl font-bold mt-2">{{ dashboardData.total }}</p>
                            </div>
                            <div class="bg-purple-100 rounded-full w-12 h-12 flex items-center justify-center">
                                <i class="fas fa-sync-alt text-purple-500"></i>
                            </div>
                        </div>
                    </div>
                </div>
            </div>
            
            <h2 class="text-2xl font-bold mb-6">批次筛选选项</h2>
            
            <!-- 筛选栏 -->
            <div class="rounded-lg shadow-md p-6 mb-6 bg-white">
                <div class="flex flex-wrap items-end gap-4">
                    <!-- 启动人 -->
                    <div >
                        <label class="block text-gray-700 font-medium mb-2">启动人</label>
                        <div class="relative w-72">
                            <select v-model="filters.startBy" class="daisy-select">
                                <option v-for="user in filterUserData" :key="user.value" :value="user.value">{{ user.text }}</option>
                            </select>
                        </div>
                    </div>
                    <!-- 批次状态 -->
                    <div>
                        <label class="block text-gray-700 font-medium mb-2">批次状态</label>
                        <div class="relative w-72">
                            <select v-model="filters.status" class="daisy-select">
                                <option value="">所有状态</option>
                                <option value="Unstart">未启动</option>
                                <option value="Stopping">关闭中</option>
                                <option value="Starting">启动中</option>
                                <option value="Running">运行中</option>
                            </select>
                        </div>
                    </div>
                    
                    <!-- 关联DoE -->
                    <div >
                        <label class="block text-gray-700 font-medium mb-2">关联DoE</label>
                        <div class="relative w-72">
                            <select v-model="filters.doe" @change="getInsDetailsList(filters.doe)" class="daisy-select">
                                <option value="">所有DoE</option>
                                <option v-for="doe in doeList" :key="doe.doeConfigSig" :value="doe.doeConfigSig">{{ doe.topic }}</option>
                            </select>
                            <!-- <div class="absolute inset-y-0 right-0 flex items-center px-2 pointer-events-none">
                                <i class="fas fa-chevron-down text-gray-400"></i>
                            </div> -->
                        </div>
                    </div>
                    
                    <!-- 搜索 -->
                    <div >
                        <label class="block text-gray-700 font-medium mb-2">搜索</label>
                        <div class="relative w-72">
                            <div class="absolute inset-y-0 left-0 flex items-center pl-3 pointer-events-none">
                                <i class="fas fa-search text-gray-400"></i>
                            </div>
                            <input
                                v-model="filters.copyFileNo"
                                type="text"
                                class="daisy-input"
                                placeholder="搜索批次号、启动人或DoE..."
                                style="outline: none;"
                            />
                        </div>
                    </div>
                    
                    <!-- 重置筛选器按钮 -->
                    <div class="ml-2 flex-shrink-0">
                        <button @click="resetFilters" class="daisy-btn">
                            <i class="fas fa-redo-alt"></i>重置筛选器
                        </button>
                    </div>
                </div>
            </div>
            <!-- 批次表格 -->
            <div class="daisy-card daisy-card-base shadow daisy-card-xl mb-4">
                <div>
                    <div class="overflow-x-auto bg-white gaea-dark:bg-gray-800 rounded-lg">
                        <table class="daisy-table">
                            <!-- 表头 -->
                            <thead class="bg-gray-50 gaea-dark:bg-gray-700 text-center">
                                <tr>
                                    <th scope="col" class="px-6 py-3 gaea-dark:text-gray-300 uppercase tracking-wider">批次号</th>
                                    <th scope="col" class="px-6 py-3 gaea-dark:text-gray-300 tracking-wider">关联DoE</th>
                                    <th scope="col" class="px-6 py-3 gaea-dark:text-gray-300 uppercase tracking-wider">启动人</th>
                                    <th scope="col" class="px-6 py-3 gaea-dark:text-gray-300 uppercase tracking-wider">启动时间</th>
                                    <th scope="col" class="px-6 py-3 gaea-dark:text-gray-300 uppercase tracking-wider">启动状态</th>
                                    <th scope="col" class="px-6 py-3 gaea-dark:text-gray-300 uppercase tracking-wider">操作</th>
                                </tr>
                            </thead>
                            <tbody class="bg-white divide-y divide-gray-200 gaea-dark:bg-gray-800 gaea-dark:divide-gray-700 text-center">
                                <tr v-for="item in filteredBatches" :key="item.simulationSig" class="hover:bg-gray-50 gaea-dark:hover:bg-gray-700">
                                    <td class="px-6 py-4 whitespace-nowrap gaea-dark:text-gray-400">{{ item.copyFileNo }}</td>
                                    <td class="px-6 py-4 whitespace-nowrap gaea-dark:text-gray-400">{{ item.doeConfigSig }}</td>
                                    <td class="px-6 py-4 whitespace-nowrap gaea-dark:text-gray-400">{{ item.audit ? item.audit.startBy : '' }}</td>
                                    <td class="px-6 py-4 whitespace-nowrap gaea-dark:text-gray-400">{{ item.audit ? item.audit.startTime : '' }}</td>
                                    <td class="px-6 py-4 whitespace-nowrap gaea-dark:text-gray-400">
                                        <span 
                                            class="inline-flex items-center px-2.5 py-0.5 rounded-full font-medium"
                                            :class="getStatusClass(item.doeCopyStatus)">
                                            {{ getStatusText(item.doeCopyStatus) }}
                                        </span>
                                    </td>
                                    <td class="px-6 py-4 whitespace-nowrap ">
                                        <button class="daisy-btn daisy-btn-primary daisy-btn-sm daisy-btn-outline" @click="updateData(item)">
                                            <i class="fas fa-clipboard-list"></i>
                                            <span>运行详情</span>
                                        </button>
                                    </td>
                                </tr>
                                <tr v-if="loading">
                                    <td colspan="6" class="text-center py-8">
                                        <div class="flex flex-col items-center justify-center">
                                            <span class="daisy-loading daisy-loading-spinner daisy-loading-lg daisy-text-primary daisy-mb-3"></span>
                                            <p class="gaea-dark:text-gray-300">加载中...</p>
                                        </div>
                                    </td>
                                </tr>
                                <tr v-else-if="filteredBatches.length === 0">
                                    <td colspan="6" class="text-center py-8">
                                        <div class="flex flex-col items-center justify-center">
                                            <p class="gaea-dark:text-gray-300">没有找到匹配的批次记录</p>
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
    </div>
    <!-- <DoEDetails v-else-if="showBatch === 1" :selectedKeys="selectedKeys" :batchDetails="batchDetails" :DoeRecord="DoeRecord" @goBack="goBack"></DoEDetails> -->
</template>

<script setup>
import { ref, onMounted, computed, onUnmounted } from "vue";
import { getCopyNos, getAllDoeConfig, findUserByTenant } from '../../utils/cesium';
// import DoEDetails from './DoEDetails.vue';
import DataPagination from '../../components/Common/DataPagination.vue';
import { message } from 'ant-design-vue';
import { useRoute, useRouter } from 'vue-router';

const route = useRoute();
const router = useRouter();

// const emit = defineEmits(['goBack']);

// 状态管理
const loading = ref(false);
const current = ref(1);
const pageSize = ref(10);
const total = ref(0);
const batchDetails = ref(null);
const showBatch = ref(0);
const tableData = ref([]);
const filterUserData = ref([]);

// 仪表盘数据
const dashboardData = ref({
    completed: 9,
    completedChange: 15,
    inProgress: 7,
    inProgressChange: 8,
    failed: 4,
    failedChange: -5,
    total: 20,
    totalChange: 12
});

// 筛选条件
const filters = ref({
    startBy: '',
    status: '',
    copyFileNo: '',
    doe: ''
});

// 应用筛选
const filteredBatches = computed(() => {
    let result = tableData.value;
    
    if (filters.value.startBy) {
        result = result.filter(item => 
            item.audit && item.audit.startBy && item.audit.startById === filters.value.startBy
        );
    }
    
    if (filters.value.status) {
        result = result.filter(item => 
            item.doeCopyStatus === filters.value.status
        );
    }
    
    if (filters.value.copyFileNo) {
        result = result.filter(item => 
            item.copyFileNo && item.copyFileNo.toLowerCase().includes(filters.value.copyFileNo.toLowerCase())
        );
    }
    
    if (filters.value.doe) {
        result = result.filter(item => 
            item.doeConfigSig === filters.value.doe
        );
    }
    
    return result;
});

// 获取筛选用户数据
const getFiltersUser = () => {
    findUserByTenant().then(res => {
        if (res.code === 200) {
            filterUserData.value = res.data.map(item => {
                return {
                    text: item.name || '佚名',
                    value: item.id
                }
            });
            // 插入全部选项
            filterUserData.value.unshift({
                text: '全部',
                value: ''
            });
        } else {
            message.error(res.message);
        }
    }).catch(err => {
        console.error('获取用户数据失败', err);
    });
};

// 生命周期
onMounted(() => {
    if (route.query.id) {
        filters.value.doe = route.query.id;
        getInsDetailsList(route.query.id);
    }
    getDoeList();
    getFiltersUser();
    updateDashboardData();
});

// 更新仪表盘数据
const updateDashboardData = () => {
    // 在实际情况下，可能需要从API获取这些数据
    // 这里使用模拟数据
    getCopyNos({
        pageNum: 1,
        pageSize: 9999
    }).then(res => {
        if (res.code === 200 && res.data.content && res.data.content.length > 0) {
            const data = res.data.content;
            
            const completed = data.filter(item => item.doeCopyStatus === 'Completed').length;
            const inProgress = data.filter(item => item.doeCopyStatus === 'Starting' || item.doeCopyStatus === 'Running').length;
            const failed = data.filter(item => item.doeCopyStatus === 'Failed').length;
            const total = data.length;
            
            dashboardData.value = {
                completed,
                completedChange: 15, // 模拟数据
                inProgress,
                inProgressChange: 8, // 模拟数据
                failed,
                failedChange: -5, // 模拟数据
                total,
                totalChange: 12 // 模拟数据
            };
        }
    }).catch(err => {
        console.error('获取仪表盘数据失败', err);
    });
};

// 组件销毁前清除定时器
onUnmounted(() => {
    if (window.getListInterVal) {
        clearInterval(window.getListInterVal);
    }
});

const doeList = ref([]);
const getDoeList = () => {
    getAllDoeConfig({
        pageNum: 1,
        pageSize: 9999
    }).then(res => {
        if (res.code === 200) {
            doeList.value = res.data.content;
        }
    });
};

// 重置筛选条件
const resetFilters = () => {
    filters.value = {
        startBy: '',
        status: '',
        copyFileNo: '',
        doe: ''
    };
    getInsDetailsList(filters.value.doe);
};


// 获取状态样式
const getStatusClass = (status) => {
    switch (status) {
        case 'Starting': return 'bg-green-100 text-green-800 gaea-dark:bg-green-900 gaea-dark:text-green-200';
        case 'Unstart': return 'bg-red-100 text-red-800 gaea-dark:bg-red-900 gaea-dark:text-red-200';
        case 'Stopping': return 'bg-yellow-100 text-yellow-800 gaea-dark:bg-yellow-900 gaea-dark:text-yellow-200';
        default: return 'bg-gray-100 text-gray-800 gaea-dark:bg-gray-800 gaea-dark:text-gray-200';
    }
};

// 获取状态文本
const getStatusText = (status) => {
    switch (status) {
        case 'Starting': return '启动中';
        case 'Unstart': return '未启动';
        case 'Stopping': return '关闭中';
        default: return '未知';
    }
};

// 返回事件
const _handleBack = () => {
    emit('goBack');
};

// 分页事件
const handlePageChange = ({ page, pageSize: size }) => {
    current.value = page;
    pageSize.value = size;
    if (filters.value.doe) {
        getInsDetailsList(filters.value.doe);
    }
};


// 点击跳转到运行详情
const updateData = (record) => {
    batchDetails.value = record;
    showBatch.value = 1;
    router.push({
        path: '/DoEDetails',
        query: {
            id: record.doeConfigSig,
            batchId: record.copyFileNo
        }
    });
};

// 获取到运行详情中的列表数据
const getInsDetailsList = (id) => {
    loading.value = true;
    getCopyNos({
        doeSig: id,
        pageNum: current.value,
        pageSize: pageSize.value
    }).then(res => {
        loading.value = false;
        if (res.code === 200) {
            total.value = res.data.totalElements;
            if (total.value === 0) {
                tableData.value = [];
            } else {
                tableData.value = res.data.content;
            }
        }
    }).catch(() => {
        loading.value = false;
    });
};
</script>

<style scoped>
/* 添加自定义样式 */
.form-group {
    margin-bottom: 1rem;
}

/* 卡片悬浮效果补充 */
.border-t-4 {
    border-top-width: 4px;
    cursor: pointer;
    border-radius: 0.5rem; /* 确保所有边都有圆角 */
}

.hover\:rounded-b-xl:hover {
    border-bottom-left-radius: 0.75rem !important;
    border-bottom-right-radius: 0.75rem !important;
}

/* 旋转动画效果 */
.fa-spin {
    animation: fa-spin 2s infinite linear;
}

@keyframes fa-spin {
    0% {
        transform: rotate(0deg);
    }
    100% {
        transform: rotate(360deg);
    }
}
</style>