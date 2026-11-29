<template>
    <!-- 运行详情 -->
    <div class="min-h-screen bg-white gaea-dark:bg-gray-900 p-8">
        <div class="container mx-auto">
            <div class="daisy-breadcrumbs text-sm mb-2">
                <ul>
                    <li><a @click="goBack">{{ route.query.name }}</a></li>
                    <li>配置计算结果</li>
                </ul>
            </div>
            <h2 class="text-2xl font-bold mb-6">{{ route.query.name + '配置计算结果' }}</h2>
            <!-- 表格区域 -->
            <div class="daisy-card daisy-card-base shadow daisy-card-xl mb-4">
                <div>
                    <div class="overflow-x-auto bg-white gaea-dark:bg-gray-800 rounded-lg">
                        <table class="daisy-table">
                            <thead class="bg-gray-50 gaea-dark:bg-gray-700 text-center">
                                <tr>
                                    <th scope="col" class="px-6 py-3 gaea-dark:text-gray-300 tracking-wider">配置唯一标识符</th>
                                    <th scope="col" class="px-6 py-3 font-medium gaea-dark:text-gray-300 tracking-wider">关联DoE</th>
                                    <th scope="col" class="px-6 py-3 gaea-dark:text-gray-300 tracking-wider">操作</th>
                                </tr>
                            </thead>
                            <tbody class="bg-white divide-y divide-gray-200 gaea-dark:bg-gray-800 gaea-dark:divide-gray-700 text-center">
                                <tr v-for="(item, index) in runDataTableList" :key="index" class="hover:bg-gray-50 gaea-dark:hover:bg-gray-700">
                                    <td class="px-6 py-4 whitespace-nowrap gaea-dark:text-gray-400">{{ item.doeResultSignature }}</td>
                                    <td class="px-6 py-4 whitespace-nowrap gaea-dark:text-gray-400">{{ route.query.name }}</td>
                                    <td class="px-6 py-4 whitespace-nowrap text-sm text-center">
                                        <button 
                                            class="daisy-btn daisy-btn-sm daisy-btn-outline"
                                            @click="showSampleDetails(item)"
                                            title="查看采样状态">
                                            <i class="fas fa-vial mr-1"></i>
                                            <span>采样状态</span>
                                        </button>
                                    </td>
                                </tr>
                                <tr v-if="loading">
                                    <td colspan="7" class="text-center py-8">
                                        <div class="flex flex-col items-center justify-center">
                                            <span class="daisy-loading daisy-loading-spinner daisy-loading-lg daisy-text-primary daisy-mb-3"></span>
                                            <p class="gaea-dark:text-gray-300">加载中...</p>
                                        </div>
                                    </td>
                                </tr>
                                <tr v-else-if="runDataTableList.length === 0">
                                    <td colspan="7" class="text-center py-8">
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

        <!-- 采样信息模态框 -->
        <dialog id="sample_modal" class="daisy-modal">
            <div class="daisy-modal-box">
                <h3 class="text-lg font-bold">采样信息</h3>
                <div class="py-4 overflow-x-auto">
                    <table class="min-w-full divide-y divide-gray-200 gaea-dark:divide-gray-700">
                        <thead class="bg-gray-50 gaea-dark:bg-gray-700">
                            <tr>
                                <th scope="col" class="px-6 py-3 text-left font-medium gaea-dark:text-gray-300 uppercase tracking-wider">采样ID</th>
                                <th scope="col" class="px-6 py-3 text-left font-medium gaea-dark:text-gray-300 uppercase tracking-wider">参数ID</th>
                                <th scope="col" class="px-6 py-3 text-left font-medium gaea-dark:text-gray-300 uppercase tracking-wider">计算值</th>
                            </tr>
                        </thead>
                        <tbody class="bg-white divide-y divide-gray-200 gaea-dark:bg-gray-800 gaea-dark:divide-gray-700">
                            <tr v-for="(sample, index) in sampleTable" :key="index" class="hover:bg-gray-50 gaea-dark:hover:bg-gray-700">
                                <td class="px-6 py-4 whitespace-nowrap gaea-dark:text-gray-400">{{ sample.varSampleSig }}</td>
                                <td class="px-6 py-4 whitespace-nowrap gaea-dark:text-gray-400">{{ sample.varSelectionSig }}</td>
                                <td class="px-6 py-4 whitespace-nowrap gaea-dark:text-gray-400">{{ sample.varSampleValue }}</td>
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
    </div>
</template>

<script setup>
import { message } from "ant-design-vue";
import { ref, onMounted } from "vue"
import { getDoeResultByConfig } from '../../utils/cesium'

import DataPagination from '../../components/Common/DataPagination.vue';
import { useRoute,useRouter } from 'vue-router';

const route = useRoute();
const router = useRouter();

const loading = ref(false);
const current = ref(1);
const pageSize = ref(10);
const total = ref(0);

const runDataTableList = ref([]); // 列表

let sampleTable = ref([]);

//生命周期
onMounted(() => {
    getInsDetailsRunningList()
});

const goBack = () => {
    router.back()
}

//切换分页
const handlePageChange = ({ page, pageSize: size }) => {
    current.value = page;
    pageSize.value = size;
    getInsDetailsRunningList()
};

//获取到运行详情中的列表数据
const getInsDetailsRunningList = () => {
    loading.value = true;
    getDoeResultByConfig({
        doeSig: route.query.id,
        pageNum: current.value,
        pageSize: pageSize.value,
    }).then(res => {
        loading.value = false;
        if (res.code === 200) {
            total.value = res.data.totalElements;
            runDataTableList.value = res.data.content;
        } else {
            message.error(res.message);
        }
    }).catch(() => {
        loading.value = false;
        message.error('获取数据失败');
    });
};

//点击显示采样详情
const showSampleDetails = (record) => {
    sampleTable.value = record.varSamples || [];
    document.getElementById('sample_modal').showModal();
};
</script>

<style scoped>
/* 基础样式已通过Tailwind提供 */
/* 这里添加额外的自定义样式 */
</style>