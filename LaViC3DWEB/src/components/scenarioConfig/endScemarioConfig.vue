<template>
    <!-- 参数选择 -->
    <div class="insParam-container">
        <button class="daisy-btn daisy-btn-primary" @click="saveInsParam()">新增</button>
        <div class="overflow-x-auto mt-4">
            <table class="daisy-table daisy-table-zebra w-full">
                <thead>
                    <tr>
                        <th class="text-center">判据关键字</th>
                        <th class="text-center">判据针对的实例</th>
                        <th class="text-center">判据类型</th>
                        <th class="text-center">判据返回值</th>
                        <th class="text-center">操作</th>
                    </tr>
                </thead>
                <tbody>
                    <tr v-for="record in dataSource" :key="record.criterionKeyword">
                        <td class="text-center">{{ record.criterionKeyword }}</td>
                        <td class="text-center">{{ record.criterionAgentId }}</td>
                        <td class="text-center">{{ record.criterionType }}</td>
                        <td class="text-center">{{ record.criterionExpr }}</td>
                        <td class="text-center">
                            <button class="daisy-btn daisy-btn-ghost daisy-btn-sm mr-2" @click="edirInsParam(record)">编辑</button>
                            <button class="daisy-btn daisy-btn-ghost daisy-btn-sm text-error" @click="showDeleteConfirm(record)">删除</button>
                        </td>
                    </tr>
                </tbody>
            </table>
        </div>

        <!-- 删除确认对话框 -->
        <dialog id="delete_confirm_modal" class="daisy-modal">
            <div class="daisy-modal-box">
                <h3 class="text-lg font-bold">删除确认</h3>
                <p class="py-4">你确定删除该数据吗?</p>
                <div class="daisy-modal-action">
                    <button class="daisy-btn daisy-btn-outline" @click="closeDeleteModal">否</button>
                    <button class="daisy-btn daisy-btn-error" @click="confirmDelete">是</button>
                </div>
            </div>
        </dialog>
        
        <!-- 条件配置对话框 -->
        <dialog id="end_config_modal" class="daisy-modal">
            <div class="daisy-modal-box relative max-w-2xl">
                <h3 class="text-lg font-bold mb-4">终止条件配置</h3>
                
                <form ref="formRef" class="daisy-form-control mt-4 grid grid-cols-1 gap-4">
                    <div class="form-field">
                        <label class="daisy-label">
                            <span class="daisy-label-text">判据关键字</span>
                        </label>
                        <input type="text" class="daisy-input daisy-input-bordered w-full" 
                               @input="validateInput3" v-model="formState.criterionKeyword" />
                    </div>
                    
                    <div class="form-field">
                        <label class="daisy-label">
                            <span class="daisy-label-text">判据针对的实例</span>
                        </label>
                        <select class="daisy-select daisy-select-bordered w-full" v-model="formState.criterionAgentId">
                            <option value="" disabled selected>请选择实例</option>
                            <option v-for="item in instanceDataList" :key="item.agentId" :value="item.agentId">
                                {{ item.agentName }}
                            </option>
                        </select>
                    </div>
                    
                    <div class="form-field">
                        <label class="daisy-label">
                            <span class="daisy-label-text">装备分类标签</span>
                        </label>
                        <input type="text" class="daisy-input daisy-input-bordered w-full" 
                               ref="select" v-model="formState.criterionAgentLabel" placeholder="请输入装备分类标签" />
                    </div>
                    
                    <div class="form-field">
                        <label class="daisy-label">
                            <span class="daisy-label-text">过滤归档</span>
                        </label>
                        <select class="daisy-select daisy-select-bordered w-full" 
                                ref="select" v-model="formState.criterionAgentFileters" @change="changeType">
                            <option value="" disabled selected>请选择过滤归档</option>
                            <option v-for="item in FiletersOptions" :key="item.value" :value="item.value">
                                {{ item.name }}
                            </option>
                        </select>
                    </div>
                    
                    <div class="form-field">
                        <label class="daisy-label">
                            <span class="daisy-label-text">判据类型</span>
                        </label>
                        <select class="daisy-select daisy-select-bordered w-full" 
                                ref="select" v-model="formState.criterionType" @change="changeType">
                            <option value="" disabled selected>请选择判据类型</option>
                            <option v-for="item in paramNameOptions" :key="item.value" :value="item.value">
                                {{ item.name }}
                            </option>
                        </select>
                    </div>
                    
                    <div class="form-field">
                        <label class="daisy-label">
                            <span class="daisy-label-text">判据计算参数值</span>
                        </label>
                        <div v-if="formState.criterionType === 'AgentVarValue'" class="relative">
                            <a-select 
                                v-model:value="formState.criterionVariables" 
                                mode="multiple" 
                                @focus="getSelectData" 
                                placeholder="请选择参数"
                                style="width: 100%;"
                                :getPopupContainer="triggerNode => triggerNode.parentNode"
                                :popupMatchSelectWidth="false"
                                :popupStyle="{ zIndex: 9999 }"
                                :options="vardefsSelectList.map(item => ({
                                    value: item.varSig,
                                    label: item.varName
                                }))"
                            />
                        </div>
                        <div v-else class="relative">
                            <a-select 
                                v-model:value="formState.criterionVariables" 
                                mode="multiple" 
                                @focus="getSelectData" 
                                placeholder="请选择参数"
                                style="width: 100%;"
                                :getPopupContainer="triggerNode => triggerNode.parentNode"
                                :popupMatchSelectWidth="false"
                                :popupStyle="{ zIndex: 9999 }"
                                :options="vardefsSelectList.map(item => ({
                                    value: item.wpsKey,
                                    label: item.wpsKeyword
                                }))"
                            />
                        </div>
                    </div>
                    
                    <div class="form-field">
                        <label class="daisy-label">
                            <span class="daisy-label-text">判据返回值</span>
                        </label>
                        <input type="text" class="daisy-input daisy-input-bordered w-full" 
                               v-model="formState.criterionExpr" />
                    </div>
                    
                    <div class="daisy-modal-action mt-6">
                        <button class="daisy-btn daisy-btn-outline" @click.prevent="handleCancel">取消</button>
                        <button class="daisy-btn daisy-btn-primary" @click.prevent="handleOk(formState)">确认</button>
                    </div>
                </form>
            </div>
        </dialog>
    </div>
</template>

<script setup>
import { ref, onMounted, defineProps } from "vue" 
import { getExitCriterions, getAllInstance as _getAllInstance, getAgentByAgentId, saveExitCriterions, updateExitCriterions, deleteExitCriterions, getInstanceBySId } from '../../utils/cesium'
import { message } from 'ant-design-vue'
import { useStore } from 'vuex';
import deepCopy from '/public/js/deepCopy.js'; // 深拷贝

const store = useStore(); // 获取 Vuex store 实例
const loading = ref(false)
const open = ref(false)
const formRef = ref();
const formState = ref({})
const dataSource = ref([])
const paramNameOptions = ref([{
    name: 'AgentVarValue',
    value: 'AgentVarValue',
},{
    name: 'AgentLocationStatus',
    value: 'AgentLocationStatus',
}]); // 终止条件类型

const FiletersOptions = ref([{
    name: 'Agent_*',
    value: 'Agent_*',
},{
    name: 'AgentId_Target',
    value: 'AgentId_Target',
},{
    name: 'AgentLabel_Target',
    value: 'AgentLabel_Target',
}])

let vardefsSelectList = ref([])
let instanceDataList = ref([])
let isEdit = ref(0)
let recordToDelete = ref(null)

const props = defineProps({
    showScenario: {
        type: Object,
        default: () => ({})
    }
})

onMounted(() => {
    load()
    getInstanceData()
})

// 显示删除确认对话框
const showDeleteConfirm = (record) => {
    recordToDelete.value = record;
    document.getElementById('delete_confirm_modal').showModal();
}

// 关闭删除确认对话框
const closeDeleteModal = () => {
    document.getElementById('delete_confirm_modal').close();
    recordToDelete.value = null;
}

// 确认删除
const confirmDelete = () => {
    if (recordToDelete.value) {
        delInsParam(recordToDelete.value);
        closeDeleteModal();
    }
}

// 添加删除选中变量的方法
const _removeSelectedVar = (index) => {
    formState.value.criterionVariables.splice(index, 1);
};

// 关键字限制输入
const validateInput3 = () => {
    let inputValue = formState.value.criterionKeyword;
    // 去除非法字符，只保留字母、数字和下划线
    inputValue = inputValue.replace(/[\W]/g, '');
    // 检查是否以字母开头
    if (/^[a-zA-Z]/.test(inputValue)) {
        formState.value.criterionKeyword = inputValue;
    } else {
        // 如果不是以字母开头，清空输入
        formState.value.criterionKeyword = '';
    }
}

// 切换类型
const changeType = () => {
    formState.value.criterionVariables = []
}

// 获取到选择的参数列表
const getSelectData = async () => {
    if (!formState.value.criterionType) {
        message.error('请先选择类型')
        vardefsSelectList.value = []
        formState.value.criterionVariables = []
        return
    }
    if (!formState.value.criterionAgentId) {
        message.error('请先选择实例')
        formState.value.criterionVariables = []
        vardefsSelectList.value = []
        return
    }
    if (formState.value.criterionType === 'AgentVarValue') {
        for (const iterator of instanceDataList.value) {
            if (iterator.agentId === formState.value.criterionAgentId) {
                let agentData = await getAgentByAgentId({ agentId: iterator.agentId })
                vardefsSelectList.value = agentData.data.vardefs
                return
            }
        }
    } else {
        for (const iterator of instanceDataList.value) {
            if (iterator.agentId === formState.value.criterionAgentId) {
                let agentData = await getAgentByAgentId({ agentId: iterator.agentId })
                vardefsSelectList.value = agentData.data.waypoints
                return
            }
        }
    }
}

// 获取到所有实例
const getInstanceData = () => {
    instanceDataList.value = []; // 清空列表
    getInstanceBySId({
        campSig: store.getters.getUserCheckCampSig.campSig,
        key: props.showScenario
    }).then(res => {
        if (res.code === 200) {
            // 递归处理实例数据，将子实例也添加到列表中
            const processAgentInstances = (instances) => {
                for (const instance of instances) {
                    instanceDataList.value.push(instance);
                    if (instance.subAgentInstances && instance.subAgentInstances.length > 0) {
                        processAgentInstances(instance.subAgentInstances);
                    }
                }
            };
            processAgentInstances(res.data);
        }
    })
}

// 加载终止条件配置列表
const load = async () => {
    loading.value = true
    getExitCriterions({
        simulationKey: props.showScenario,
    }).then(res => {
        loading.value = false
        if (res.code === 200) {
            if (res.data === '判定依据为空') {
                dataSource.value = []
            } else {
                dataSource.value = res.data
            }
        }
    }).catch(() => {
        loading.value = false
    })
}

// 保存终止条件
const handleOk = async () => {
    // 简单验证必填字段
    if (!formState.value.criterionKeyword) {
        message.error('请输入关键字！')
        return
    }
    if (!formState.value.criterionAgentId) {
        message.error('请选择实例！')
        return
    }
    if (!formState.value.criterionAgentLabel) {
        message.error('请输入判据标签！')
        return
    }
    if (!formState.value.criterionAgentFileters) {
        message.error('请选择判据归档！')
        return
    }
    if (!formState.value.criterionType) {
        message.error('请选择判据类型！')
        return
    }
    if (!formState.value.criterionVariables || formState.value.criterionVariables.length === 0) {
        message.error('请选择参数！')
        return
    }
    if (!formState.value.criterionExpr) {
        message.error('请输入判据返回值！')
        return
    }

    formState.value.simulationSig = props.showScenario
    
    if (isEdit.value === 0) {
        saveExitCriterions(formState.value).then(res => {
            if (res.code === 200) {
                message.success('保存成功！')
                handleCancel()
                load()
            }
        })
    } else {
        // 修改终止条件配置
        updateExitCriterions(formState.value).then(res => {
            if (res.code === 200) {
                handleCancel()
                load()
                message.success('修改成功！')
            }
        })
    }
}

// 删除想定判据
const delInsParam = async (data) => {
    deleteExitCriterions({
        criterionKey: data.criterionKeyword,
        simulationKey: props.showScenario
    }).then(res => {
        if (res.code === 200) {
            message.success('删除成功！')
            load()
        }
    })
}

// 点击新增
const saveInsParam = () => {
    open.value = true
    isEdit.value = 0
    formState.value = {}
    document.getElementById('end_config_modal').showModal();
}

const edirInsParam = async (data) => {
    isEdit.value = 1
    open.value = true
    formState.value = deepCopy(data)
    getSelectData()
    document.getElementById('end_config_modal').showModal();
}

// 取消对话框
const handleCancel = () => {
    open.value = false
    formState.value = {}
    document.getElementById('end_config_modal').close();
}
</script>

<style>
.insParam-container {
    max-width: 100%;
    margin: 0 auto;
}
</style>