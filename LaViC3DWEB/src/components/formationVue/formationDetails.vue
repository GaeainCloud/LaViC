<template>
    <div class="px-8 bg-white " style="overflow-y: auto;height: 100vh;" data-theme="gaea">
        <div class="container mx-auto">
            <div class="daisy-breadcrumbs text-sm mb-4 mt-4">
                <ul>
                    <li><a @click="handleGoBack">编队编成列表</a></li>
                    <li>{{ formationDetails.formationName }}</li>
                </ul>
            </div>
            <div v-if="formationDetails" class="daisy-card daisy-card-bordered shadow-xl rounded-2xl"
                data-aos="fade-up">
                <div class="daisy-card-body p-0">
                    <!-- 详情头部 -->
                    <div class="p-8 bg-base-200 relative overflow-hidden rounded-t-2xl">
                        <div class="flex flex-col md:flex-row md:items-start justify-between gap-6 relative z-10">
                            <div>
                                <div class="flex items-center gap-3 mb-3">
                                    <h3 class="text-3xl font-bold text-gray-900 dark:text-white font-display">{{
                                        formationDetails.formationName }}</h3>
                                    <div class="daisy-badge"
                                        :class="formationDetails.formationPattern === 1 ? 'daisy-badge-primary' : 'daisy-badge-secondary'">
                                        <i class="fas"
                                            :class="formationDetails.formationPattern === 0 ? 'fa-sitemap' : 'fa-network-wired'"></i>
                                        {{ formationDetails.formationPattern === 0 ? '长僚模式' : '编队模式' }}
                                    </div>
                                </div>
                                <div class="space-y-2 mb-4">
                                    <p class="flex items-center gap-2 text-gray-700 dark:text-gray-300">
                                        <i class="fas fa-fingerprint text-primary-500 dark:text-primary-400 w-6"></i>
                                        <span class="font-medium">编码：</span>
                                        <span
                                            class="font-mono bg-gray-100 dark:bg-gray-700 px-2 py-1 rounded text-sm">{{
                                            formationDetails.formationCode }}</span>
                                    </p>
                                    <p class="flex items-center gap-2 text-gray-700 dark:text-gray-300">
                                        <i class="fas fa-language text-primary-500 dark:text-primary-400 w-6"></i>
                                        <span class="font-medium">中文名称：</span>
                                        <span>{{ formationDetails.formationNameI18n }}</span>
                                    </p>
                                </div>
                            </div>

                            <div class="flex flex-wrap gap-2">
                                <button @click="addEquipment" class="daisy-btn daisy-btn-primary gap-2">
                                    <i class="fas fa-plus-circle"></i>添加子装备
                                </button>
                                <button @click="renameFleet" class="daisy-btn daisy-btn gap-2">
                                    <i class="fas fa-plus-circle"></i>编辑
                                </button>
                                <!-- <button @click="addSubfleet" class="daisy-btn daisy-btn-secondary gap-2">
                                    <i class="fas fa-layer-group"></i>添加子编队
                                </button> -->
                                <!-- <div class="daisy-dropdown daisy-dropdown-end">
                                    <label tabindex="0" class="daisy-btn">
                                        <i class="fas fa-cog mr-2"></i>操作
                                    </label>
                                    <ul tabindex="0"
                                        class="daisy-dropdown-content daisy-menu p-2 shadow-xl bg-white dark:bg-gray-800 rounded-box w-52 z-10">
                                        <li>
                                            <a @click="renameFleet" class="hover:bg-primary-50 dark:hover:bg-gray-700">
                                                <i class="fas fa-edit text-primary-500 mr-2"></i>编辑
                                            </a>
                                        </li>
                                        <li><a @click="confirmDelete"
                                                class="hover:bg-red-50 dark:hover:bg-red-900/30 text-red-600 dark:text-red-400">
                                                <i class="fas fa-trash text-red-500 mr-2"></i>删除
                                            </a></li>
                                    </ul>
                                </div> -->
                            </div>
                        </div>
                    </div>

                    <!-- 内容部分 -->
                    <div class="p-6 md:p-8">
                        <!-- 子装备列表 -->
                        <div class="mb-12" data-aos="fade-up" data-aos-delay="100">
                            <h4 class="text-xl font-semibold text-gray-800 dark:text-white mb-6 flex items-center">
                                <i class="fas fa-tools text-primary-500 mr-3"></i>子装备列表
                            </h4>
                            <div v-if="formationDetails.formationMembers && formationDetails.formationMembers.length > 0"
                                class="grid grid-cols-1 md:grid-cols-2 lg:grid-cols-3 gap-4">
                                <div v-for="(equipment, index) in formationDetails.formationMembers" :key="index"
                                    class="daisy-card daisy-card-compact daisy-card-bordered bg-base-100 hover:shadow-md transition-all border-1 border-gray-200"
                                    :data-aos="'fade-up'" :data-aos-delay="100 + (index * 50)">
                                    <div class="daisy-card-body">
                                        <div class="flex justify-between items-center">
                                            <div class="flex items-center gap-2">
                                                <h5 class="daisy-card-title text-base m-0 flex items-center">
                                                    {{ equipment.agentName + '(' + equipment.instanceName + ')' }}
                                                </h5>
                                                <div v-if="formationDetails.formationPattern === 0" class="flex-shrink-0">
                                                    <div v-if="equipment.isMainRoot" 
                                                        class="daisy-badge daisy-badge-warning daisy-badge-sm">
                                                        <i class="fas fa-crown"></i> 长机
                                                    </div>
                                                    <div v-else 
                                                        class="daisy-badge daisy-badge-ghost daisy-badge-sm">
                                                        <i class="fas fa-plane"></i> 僚机
                                                    </div>
                                                </div>
                                            </div>
                                            <button @click="removeEquipment(equipment)" 
                                                class="daisy-btn daisy-btn-sm daisy-btn-ghost hover:daisy-btn-error">
                                                <i class="fas fa-trash"></i>
                                            </button>
                                        </div>
                                        <p class="text-sm text-gray-600 dark:text-gray-400 mt-2">
                                            <i class="fas fa-tag mr-1.5 text-primary-400 dark:text-primary-600"></i>
                                            装备 ID: #{{ equipment.agentId }}
                                        </p>
                                    </div>
                                </div>
                            </div>
                            <div v-else class="daisy-card daisy-card-bordered bg-base-100 p-6 items-center text-center">
                                <div class="mb-4">
                                    <i class="fas fa-tools text-4xl text-gray-300 dark:text-gray-600"></i>
                                </div>
                                <p class="text-gray-500 dark:text-gray-400">暂无子装备</p>
                                <div class="mt-4">
                                    <button @click="addEquipment"
                                        class="daisy-btn daisy-btn-sm daisy-btn-outline daisy-btn-primary">
                                        <i class="fas fa-plus-circle mr-1.5"></i>添加装备
                                    </button>
                                </div>
                            </div>
                        </div>

                        <!-- 子编队列表 -->
                        <div data-aos="fade-up" data-aos-delay="200">
                            <h4 class="text-xl font-semibold text-gray-800 dark:text-white mb-6 flex items-center">
                                <i class="fas fa-layer-group text-primary-500 mr-3"></i>子编队列表
                            </h4>
                            <div v-if="formationDetails.subfleets && formationDetails.subfleets.length > 0"
                                class="grid grid-cols-1 md:grid-cols-2 lg:grid-cols-3 gap-6">
                                <div v-for="(subfleet, index) in formationDetails.subfleets" :key="index"
                                    class="daisy-card daisy-card-bordered shadow-md hover:shadow-xl transition-all"
                                    :data-aos="'fade-up'" :data-aos-delay="200 + (index * 50)">
                                    <div class="daisy-card-body">
                                        <div class="flex justify-between items-start mb-4">
                                            <h5
                                                class="daisy-card-title text-primary-600 dark:text-primary-300 hover:text-primary-500 dark:hover:text-primary-400 transition-colors">
                                                <a href="#" @click.prevent="viewSubfleet(subfleet)"
                                                    class="hover:underline flex items-center gap-2">
                                                    {{ subfleet.name }}
                                                    <i
                                                        class="fas fa-external-link-alt text-sm opacity-50 group-hover:opacity-100"></i>
                                                </a>
                                            </h5>
                                            <div class="daisy-badge"
                                                :class="subfleet.mode === '长僚模式' ? 'daisy-badge-primary' : 'daisy-badge-secondary'">
                                                {{ subfleet.mode }}
                                            </div>
                                        </div>
                                        <div class="space-y-2 mb-4">
                                            <p class="text-sm text-gray-700 dark:text-gray-300">
                                                <span class="font-medium">编码：</span>
                                                <span
                                                    class="font-mono bg-gray-100 dark:bg-gray-700 px-1.5 py-0.5 rounded">{{
                                                    subfleet.formationCode }}</span>
                                            </p>
                                            <p class="text-sm text-gray-700 dark:text-gray-300">
                                                <span class="font-medium">装备：</span>
                                                <span>{{ subfleet.formationMembers ? subfleet.formationMembers.length : 0 }}
                                                    件</span>
                                            </p>
                                        </div>
                                        <div
                                            class="daisy-card-actions justify-end mt-4 pt-3 border-t border-gray-100 dark:border-gray-700">
                                            <button @click="viewSubfleet(subfleet)"
                                                class="daisy-btn daisy-btn-sm daisy-btn-ghost daisy-btn-primary">
                                                <i class="fas fa-eye mr-1"></i>详情
                                            </button>
                                            <button @click="removeSubfleet(subfleet)"
                                                class="daisy-btn daisy-btn-sm daisy-btn-ghost hover:daisy-btn-error">
                                                <i class="fas fa-trash"></i>
                                            </button>
                                        </div>
                                    </div>
                                </div>
                            </div>
                            <div v-else class="daisy-card daisy-card-bordered bg-base-100 p-6 items-center text-center">
                                <div class="mb-4">
                                    <i class="fas fa-object-group text-4xl text-gray-300 dark:text-gray-600"></i>
                                </div>
                                <p class="text-gray-500 dark:text-gray-400">暂无子编队</p>
                                <!-- <div class="mt-4">
                                    <button @click="addSubfleet"
                                        class="daisy-btn daisy-btn-sm daisy-btn-outline daisy-btn-secondary">
                                        <i class="fas fa-layer-group mr-1.5"></i>添加子编队
                                    </button>
                                </div> -->
                            </div>
                        </div>
                    </div>
                </div>
            </div>
        </div>
    </div>
    
    <!-- 添加删除确认对话框 -->
    <dialog id="deleteConfirmModal" class="daisy-modal">
      <div class="daisy-modal-box">
        <h3 class="text-lg font-bold">确认删除</h3>
        <p class="py-4">您确定要删除该装备吗？此操作无法撤销。</p>
        <div class="daisy-modal-action">
          <form method="dialog" class="flex gap-2">
            <button class="daisy-btn">取消</button>
            <button @click="handleDeleteConfirm" class="daisy-btn daisy-btn-error">确认删除</button>
          </form>
        </div>
      </div>
    </dialog>

    <!-- 添加子装备对话框 -->
    <dialog id="addEquipmentModal" class="daisy-modal">
      <div class="daisy-modal-box">
        <h3 class="text-lg font-bold">添加子装备</h3>
        <div class="pt-4">
            <div v-if="formationDetails.formationPattern === 0" class="daisy-form-control mb-4">
                <label class="daisy-label">
                    <span class="daisy-label-text">是否为长机<span class="text-error">*</span></span>
                </label>
                <div class="flex flex-row gap-4">
                    <!-- 单选按钮 -->
                    <div class="daisy-form-control">
                        <label class="daisy-label">
                            <input type="radio" class="daisy-radio" name="isLeader" :value="true" v-model="basicInfoForm.isMainRoot">
                            <span class="daisy-label-text">是</span>
                        </label>
                    </div>
                    <div class="daisy-form-control">
                        <label class="daisy-label">
                            <input type="radio" class="daisy-radio" name="isLeader" :value="false" v-model="basicInfoForm.isMainRoot">
                            <span class="daisy-label-text">否</span>
                        </label>
                    </div>
                </div>
            </div>
            <div class="daisy-form-control mb-4">
                <label class="daisy-label">
                    <span class="daisy-label-text">选择实例 <span class="text-error">*</span></span>
                </label>
                <select @popupScroll="handlePopupScroll" v-model="basicInfoForm.agentId" @change="handleAgentSelect" placeholder="请选择实例" class="daisy-select daisy-select-bordered w-full" :class="{'daisy-select-error': errors.agentId}">
                    <option value="" disabled>请选择实例</option>
                    <option v-for="item in agentList" :key="item.agentId" :value="item.agentId">{{ item.agentNameI18n + '('+ item.instanceName +')' }}</option>
                </select>
                <label v-if="errors.agentId" class="daisy-label">
                    <span class="daisy-label-text-alt text-error">请选择实例</span>
                </label>
            </div>
        </div>
        <div class="daisy-modal-action">
          <form method="dialog" class="flex gap-2">
            <button class="daisy-btn">取消</button>
            <button @click="handleSaveData" class="daisy-btn daisy-btn-primary">确认</button>
          </form>
        </div>
      </div>
    </dialog>

    <!-- 编辑编队对话框 -->
    <dialog id="editFormationModal" class="daisy-modal">
        <div class="daisy-modal-box">
            <h3 class="text-lg font-bold">编辑编队</h3>
            <div class="pt-4">
                <div class="daisy-form-control mb-4">
                    <label class="daisy-label">
                    <span class="daisy-label-text">编队编码 <span class="text-error">*</span></span>
                    </label>
                    <input 
                      type="number" required
                      v-model="formationData.formationCode" 
                      placeholder="请输入编队编码" 
                      class="daisy-input daisy-input-bordered w-full" 
                      :class="{'daisy-input-error': errors.formationCode}"
                      disabled
                    />
                    <label v-if="errors.formationCode" class="daisy-label">
                      <span class="daisy-label-text-alt text-error">请输入编队编码</span>
                    </label>
                </div>
                <div class="daisy-form-control mb-4">
                    <label class="daisy-label">
                    <span class="daisy-label-text">编队名称 <span class="text-error">*</span></span>
                    </label>
                    <input 
                      type="text" 
                      v-model="formationData.formationName" 
                      placeholder="请输入编队名称" 
                      class="daisy-input daisy-input-bordered w-full"
                      :class="{'daisy-input-error': errors.formationName}" 
                    />
                    <label v-if="errors.formationName" class="daisy-label">
                      <span class="daisy-label-text-alt text-error">请输入编队名称</span>
                    </label>
                </div>
                <div class="daisy-form-control mb-4">
                    <label class="daisy-label">
                    <span class="daisy-label-text">编队国际化名称（中文）<span class="text-error">*</span></span>
                    </label>
                    <input 
                      type="text" 
                      v-model="formationData.formationNameI18n" 
                      placeholder="请输入编队国际化名称（中文）" 
                      class="daisy-input daisy-input-bordered w-full"
                      :class="{'daisy-input-error': errors.formationNameI18n}"  
                    />
                    <label v-if="errors.formationNameI18n" class="daisy-label">
                      <span class="daisy-label-text-alt text-error">请输入编队国际化名称</span>
                    </label>
                </div>
                <div class="daisy-form-control mb-4">
                    <label class="daisy-label">
                    <span class="daisy-label-text">编队模式<span class="text-error">*</span></span>
                    </label>
                    <select 
                      v-model="formationData.formationPattern" 
                      disabled
                      class="daisy-select daisy-select-bordered w-full"
                      :class="{'daisy-select-error': errors.formationPattern}"
                    >
                        <option value="0">长僚模式</option>
                        <option value="1">对等模式</option>
                    </select>
                    <label v-if="errors.formationPattern" class="daisy-label">
                      <span class="daisy-label-text-alt text-error">请选择编队模式</span>
                    </label>
                </div>
            </div>
            <div class="daisy-modal-action">
                <form method="dialog">
                    <button @click="cancelEdit" class="daisy-btn daisy-btn mr-2">取消</button>
                    <button @click="handleSubmitEdit" class="daisy-btn daisy-btn-primary">确定</button>
                </form>
            </div>
        </div>
    </dialog>
</template>

<script setup>
import { ref, onMounted } from 'vue';
import { getFormationById, deleteMember, updateFormation, getAllInstance, saveMember } from '../../utils/cesium.js';
import { useRoute, useRouter } from 'vue-router';
import { message } from 'ant-design-vue';
import { useStore } from 'vuex';

const store = useStore(); // 获取 Vuex store 实例
let formationDetails = ref({});
const route = useRoute();
const router = useRouter();

// 设置要删除的装备ID
const targetEquipmentId = ref(null);

// 表单相关
const formationData = ref({
  formationCode: '',
  formationName: '',
  formationNameI18n: '',
  formationPattern: '0',
  formationSig: ''
});

const errors = ref({
  formationCode: false,
  formationName: false,
  formationNameI18n: false,
  formationPattern: false,
  agentId: false
});

const basicInfoForm = ref({
  isMainRoot: true,
  agentId: '',
  agentName: '',
  instanceName: ''
});

// 实例列表
let agentList = ref([]);

onMounted(() => {
    getFormationDetails();
    getAgentIdList();
});

// 生成10到1000范围内的随机数，用来生成偏移参数
const getRandomNumber = (min = 10, max = 1000) => {
  return Math.floor(Math.random() * (max - min + 1)) + min;
};

// 处理实例选择
const handleAgentSelect = () => {
    // 选择实例后，记录实例信息并移除错误状态
    agentList.value.forEach(item => {
        if(item.agentId === basicInfoForm.value.agentId) {
            basicInfoForm.value.agentName = item.agentNameI18n;
            basicInfoForm.value.instanceName = item.instanceName;
        }
    });
    errors.value.agentId = false;
};

// 处理弹窗滚动
const handlePopupScroll = () => {
    // 弹窗滚动时的处理，可以留空
};

// 验证添加装备表单
const validateEquipmentForm = () => {
    let isValid = true;
    
    // 检查是否已选择实例
    if (!basicInfoForm.value.agentId) {
        errors.value.agentId = true;
        isValid = false;
    } else {
        errors.value.agentId = false;
    }
    
    return isValid;
};

// 获取到实例的列表
const getAgentIdList = () => {
    getAllInstance({
        campSig: store.getters.getUserCheckCampSig.campSig,
        pageNum: 1,
        pageSize: 9999,
    }).then(res => {
        if (res.code === 200) {
            if (res.data.content.length === 0) {
                return;
            } else {
                agentList.value = res.data.content;
            }
        }
    });
};

// 添加装备
const addEquipment = () => {
    // 重置表单
    basicInfoForm.value = {
        isMainRoot: true,
        agentId: '',
        agentName: '',
        instanceName: ''
    };
    errors.value.agentId = false;
    // 显示添加子装备弹窗
    document.getElementById('addEquipmentModal').showModal();
};

// 确认添加子装备
const handleSaveData = () => {
    if (!validateEquipmentForm()) {
        message.error('请选择实例！');
        return;
    }
    
    let memberData = {
        "agentOffsetx": getRandomNumber(),
        "agentOffsety": getRandomNumber(),
        "agentOffsetz": getRandomNumber(),
    };
    
    memberData.memberLevelPath = formationDetails.value.formationSig;
    memberData.formationSig = formationDetails.value.formationSig;
    memberData.agentId = basicInfoForm.value.agentId;
    memberData.mainRoot = basicInfoForm.value.isMainRoot;
    memberData.agentName = basicInfoForm.value.agentName;
    memberData.instanceName = basicInfoForm.value.instanceName;
    memberData.formationMembers = formationDetails.value.formationMembers;
    saveMember(memberData).then(res => {
        if(res.code === 200) {
            message.success('添加装备成功');
            // 关闭弹窗
            document.getElementById('addEquipmentModal').close();
            // 重置表单
            basicInfoForm.value = {
                isMainRoot: true,
                agentId: '',
                agentName: '',
                instanceName: ''
            };
            errors.value.agentId = false;
            // 刷新详情
            getFormationDetails();
        } else {
            message.error(res.message || '添加失败');
        }
    }).catch(err => {
        message.error('添加装备失败：' + (err.message || '未知错误'));
    });
};

// 验证编辑表单
const validateForm = () => {
    let isValid = true;
    
    // 重置所有错误
    errors.value = {
        formationCode: false,
        formationName: false,
        formationNameI18n: false,
        formationPattern: false,
        agentId: false
    };
    
    // 验证名称
    if (!formationData.value.formationName) {
        errors.value.formationName = true;
        isValid = false;
    }
    
    // 验证国际化名称
    if (!formationData.value.formationNameI18n) {
        errors.value.formationNameI18n = true;
        isValid = false;
    }
    
    return isValid;
};

// 编辑编队信息
const renameFleet = () => {
    // 设置表单数据
    formationData.value = {...formationDetails.value}
    
    // 打开编辑对话框
    document.getElementById('editFormationModal').showModal();
};

// 取消编辑
const cancelEdit = () => {
    // 关闭对话框
    document.getElementById('editFormationModal').close();
};

// 提交编辑
const handleSubmitEdit = () => {
    if (!validateForm()) {
        message.error('请填写完整信息！');
        return;
    }
    
    // 修改编队
    updateFormation(formationData.value).then(res => {
        if (res.code === 200) {
            message.success('操作成功！');
            document.getElementById('editFormationModal').close();
            // 刷新详情
            getFormationDetails();
        } else {
            message.error(res.message || '操作失败');
        }
    });
};

// 处理删除装备
const removeEquipment = (equipment) => {
    // 保存要删除的装备信息
    targetEquipmentId.value = equipment.agentId;
    // 显示删除确认对话框
    document.getElementById('deleteConfirmModal').showModal();
};

// 处理删除确认
const handleDeleteConfirm = () => {
    if (!targetEquipmentId.value) return;
    
    deleteMember({
        formationSig: formationDetails.value.formationSig,
        memberId: targetEquipmentId.value,
    }).then(res => {
        if(res.code === 200) {
            message.success('删除成功');
            //重新获取编队编成详情
            getFormationDetails();
        }else{
            message.error(res.message);
        }
    })
}

//点击返回编队列表
const handleGoBack = () => {
    router.push('/formationCardList');
}

// 处理删除子编队
const removeSubfleet = (_subfleet) => {
    message.info('删除子编队功能待实现');
};

// 查看子编队详情
const viewSubfleet = (subfleet) => {
    router.push({
        path: '/formationDetails',
        query: {
            id: subfleet.formationSig
        }
    });
};

//获取到编队详情
const getFormationDetails = () => {
    getFormationById({
        formationSig: route.query.id
    }).then(res => {
        if (res.code === 200) {
            formationDetails.value = res.data;
        } else {
            message.error(res.message);
        }
    });
}

// 确认删除
const _confirmDelete = () => {
    // 显示删除确认对话框
    document.getElementById('deleteConfirmModal').showModal();
}

</script>

<style></style>