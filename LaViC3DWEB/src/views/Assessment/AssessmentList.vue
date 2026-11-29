<template>
    <div v-if="assesstVisual == 0" class="w-full min-h-screen p-8 bg-white gaea-dark:bg-gray-900" style="overflow-y: auto;height: 100vh;">
        <div class="container mx-auto">
            <!-- <h2 class="text-2xl font-bold mb-6">评估方案</h2> -->
            
            <!-- 筛选区域 -->
            <div class="rounded-lg shadow-md p-6 mb-6 bg-white gaea-dark:bg-gray-800">
                <div class="flex flex-wrap items-end gap-4">
                    <!-- 搜索框 -->
                    <div>
                        <label class="block text-gray-700 font-medium mb-2">评估方案名称</label>
                        <div class="relative w-72">
                            <div class="absolute inset-y-0 left-0 flex items-center pl-3 pointer-events-none">
                                <i class="fas fa-search text-gray-400"></i>
                            </div>
                            <input 
                                v-model="evalSchemaName" 
                                type="text"
                                class="daisy-input"
                                placeholder="请输入评估方案名称"
                                style="outline: none;"
                            />
                        </div>
                    </div>
                    
                    <!-- 搜索按钮 -->
                    <div>
                        <button @click="loadProposal" class="daisy-btn daisy-btn-primary">
                            <i class="fas fa-search"></i>查询
                        </button>
                    </div>
                    
                    <!-- 新增按钮 -->
                    <div class="ml-auto">
                        <button 
                            class="daisy-btn daisy-btn-primary" 
                            @click="saveAssessment()"
                        >
                            <i class="fas fa-plus"></i>新增评估方案
                        </button>
                    </div>
                </div>
            </div>

            <!-- 表格区域 -->
            <div class="daisy-card daisy-card-base shadow daisy-card-xl mb-4">
                <div class="overflow-x-auto bg-white gaea-dark:bg-gray-800 rounded-lg">
                    <table class="daisy-table">
                        <thead class="bg-gray-50 gaea-dark:bg-gray-700 text-center">
                            <tr>
                                <th scope="col" class="px-6 py-3 gaea-dark:text-gray-300 uppercase tracking-wider">评估方案名称</th>
                                <th scope="col" class="px-6 py-3 gaea-dark:text-gray-300 uppercase tracking-wider">操作</th>
                            </tr>
                        </thead>
                        <tbody class="bg-white divide-y divide-gray-200 gaea-dark:bg-gray-800 gaea-dark:divide-gray-700 text-center">
                            <tr v-for="(record, index) in dataSource" :key="index" class="hover:bg-gray-50 gaea-dark:hover:bg-gray-700">
                                <td class="px-6 py-4 whitespace-nowrap gaea-dark:text-gray-400">{{ record.evalSchemaName }}</td>
                                <td class="px-6 py-4 whitespace-nowrap">
                                    <div class="flex justify-center gap-2">
                                        <button 
                                            @click="saveAssessment(record,2)" 
                                            class="daisy-btn daisy-btn-outline daisy-btn-sm"
                                            title="编辑评估"
                                        >
                                            <i class="fas fa-edit"></i>
                                            编辑
                                        </button>
                                        <button 
                                            @click="handleViewAssessmentReport(index)" 
                                            class="daisy-btn daisy-btn-outline daisy-btn-sm"
                                            title="查看评估报告"
                                        >
                                            <i class="fas fa-file-alt"></i>
                                            查看
                                        </button>
                                        <button 
                                            @click="showDeleteConfirm(record)"
                                            class="daisy-btn daisy-btn-outline daisy-btn-sm daisy-btn-error"
                                            title="删除"
                                        >
                                            <i class="fas fa-trash"></i>
                                            删除
                                        </button>
                                    </div>
                                </td>
                            </tr>
                            <tr v-if="dataSource.length === 0">
                                <td colspan="2" class="text-center py-8">
                                    <div class="flex flex-col items-center justify-center">
                                        <p class="gaea-dark:text-gray-300">暂无评估方案数据</p>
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
                    @change="changeTable"
                />
            </div>
        </div>

        <!-- 新增/编辑评估方案模态框 -->
        <dialog id="assessment_modal" class="daisy-modal">
            <div class="daisy-modal-box">
                <h3 class="text-lg font-bold">{{ isEditMode ? '编辑评估方案' : '新增评估方案' }}</h3>
                <div class="mt-4">
                    <form @submit.prevent="handleOk">
                        <div class="daisy-form-control mb-4">
                            <label class="daisy-label">
                                <span class="daisy-label-text daisy-text-base-content">评估方案名称</span>
                            </label>
                            <input 
                                v-model="formModel.evalSchemaName" 
                                class="daisy-input daisy-input-bordered w-full" 
                                placeholder="请输入评估方案名称"
                            />
                        </div>
                        <div class="daisy-form-control daisy-mt-4">
                            <label class="daisy-label">
                                <span class="daisy-label-text daisy-text-base-content">评估方案中文名称</span>
                            </label>
                            <input 
                                v-model="formModel.evalSchemaNameI18n" 
                                class="daisy-input daisy-input-bordered w-full" 
                                placeholder="请输入评估方案中文名称"
                            />
                        </div>
                        <div class="daisy-modal-action">
                            <button type="submit" 
                                class="daisy-btn daisy-btn-primary"
                                :class="{'daisy-loading': addLoading}">
                                提交
                            </button>
                            <button 
                                type="button" 
                                class="daisy-btn" 
                                @click="closeModal">
                                取消
                            </button>
                        </div>
                    </form>
                </div>
            </div>
        </dialog>

        <!-- 删除确认模态框 -->
        <dialog id="delete_confirm_modal" class="daisy-modal">
            <div class="daisy-modal-box">
                <div class="daisy-flex daisy-flex-col daisy-items-center daisy-gap-4">
                    <div class="daisy-text-error daisy-text-6xl">
                        <i class="fas fa-exclamation-triangle"></i>
                    </div>
                    <h3 class="daisy-text-lg daisy-font-bold daisy-text-base-content">确认删除评估方案</h3>
                    <p class="daisy-text-base-content daisy-text-center">
                        您确定要删除评估方案 <span class="daisy-font-bold">{{ recordToDelete?.evalSchemaName }}</span> 吗？<br>
                        此操作不可撤销，请谨慎操作！
                    </p>
                </div>
                <div class="daisy-modal-action daisy-mt-6">
                    <button 
                        class="daisy-btn daisy-btn-error daisy-btn-outline" 
                        @click="confirmDelete"
                    >
                        <i class="fas fa-trash daisy-mr-2"></i>
                        确认删除
                    </button>
                    <button 
                        class="daisy-btn" 
                        @click="hideDeleteConfirm"
                    >
                        <i class="fas fa-times daisy-mr-2"></i>
                        取消
                    </button>
                </div>
            </div>
        </dialog>
    </div>
    <AssessmentDetail v-if="assesstVisual != 0" :assesstRecord="assesstRecord" @goBack="goBack"/>
</template>

<script setup>
import { ref, onMounted } from "vue" 
import { getAllEvalProposal, deleteEvalProposalById, saveEvalProposal } from '../../utils/cesium'
import AssessmentDetail from "./AssessmentDetail.vue"
import DataPagination from '../../components/Common/DataPagination.vue'
import { message } from 'ant-design-vue'

const assesstVisual = ref(0)
const assesstRecord = ref('')
let evalSchemaName = ref('')
let current = ref(1)
let total = ref(0)
let pageSize = ref(10)
let dataSource = ref([])
let addLoading = ref(false)
let isEditMode = ref(false)
let formModel = ref({
    evalSchemaName: '',
    evalSchemaNameI18n: ''
})
let recordToDelete = ref(null)

// 显示删除确认对话框
const showDeleteConfirm = (record) => {
    recordToDelete.value = record
    document.getElementById('delete_confirm_modal').showModal()
}

// 隐藏删除确认对话框
const hideDeleteConfirm = () => {
    recordToDelete.value = null
    document.getElementById('delete_confirm_modal').close()
}

// 确认删除
const confirmDelete = async () => {
    if (recordToDelete.value) {
        const res = await deleteEvalProposalById({ id: recordToDelete.value.evalSchemaSig })
        if (res.code === 200) {
            message.success('删除成功！')
            loadProposal()
        } else {
            message.error('删除失败！')
        }
        hideDeleteConfirm()
    }
}

// 打开模态框
const openModal = () => {
    isEditMode.value = false
    formModel.value = {
        evalSchemaName: '',
        evalSchemaNameI18n: ''
    }
    document.getElementById('assessment_modal').showModal()
}

// 关闭模态框
const closeModal = () => {
    document.getElementById('assessment_modal').close()
}

// 点击新增评估方案
const handleOk = () => {
    if (!formModel.value.evalSchemaName || !formModel.value.evalSchemaNameI18n) {
        message.error('请填写完整信息！')
        return
    }

    addLoading.value = true
    saveEvalProposal(formModel.value).then(res => {
        if(res.code === 200) {
            assesstRecord.value = res.data.evalSchemaSig
            assesstVisual.value = 1
            message.success('新增成功！')
            closeModal()
        } else {
            message.error(res.message)
        }
    }).finally(() => {
        addLoading.value = false
    })
}

// 获取评估方案数据
const loadProposal = async () => {
    let res = await getAllEvalProposal({
        evalSchemaName: evalSchemaName.value,
        pageNum: current.value,
        pageSizeL: pageSize.value
    })

    if (res.code === 200) {
        dataSource.value = res.data.content
        total.value = res.data.totalElements
    } else {
        message.error(res.message)
    }
}

// 分页改变时触发的函数
const changeTable = (page) => {
    current.value = page.page
    pageSize.value = page.pageSize
    loadProposal()
}

const saveAssessment = (data, value) => {
    if(!data) {
        openModal()
    } else {
        assesstVisual.value = value
        assesstRecord.value = data.evalSchemaSig
    }
}

//返回编辑运行详情显示消除
const goBack = () => { 
    assesstVisual.value = 0
    assesstRecord.value = ''
    loadProposal()
}

const handleViewAssessmentReport = (data) => {
    const reportFiles = [
        '/assessmentFile/Isomerism.html',
        '/assessmentFile/takeoffLand.html',
        '/assessmentFile/eVTOL.html',
        '/assessmentFile/comm.html',
        '/assessmentFile/passengerFlow.html',
        '/assessmentFile/flood.html',
        '/assessmentFile/earthquake.html',
        '/assessmentFile/forest.html'
    ];
    
    const fileIndex = data === 8 ? 0 : data;
    const targetFile = reportFiles[fileIndex];
    window.open(targetFile, '_blank');
}

onMounted(() => {
    loadProposal()
})
</script>

<style scoped>
.form-group {
    margin-bottom: 1rem;
}
</style>