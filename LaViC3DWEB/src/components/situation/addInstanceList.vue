<template>
    <div v-if="isShowDetails == 1" class="addInstanceList" ref="containerRef">
        <div class="header-container p-6 flex justify-between items-center">
            <div class="search-row ">
                <div class="flex items-center gap-4">
                    <div class="w-48">
                        <label for="creator-filter" class="block font-medium daisy-text-base-content">创建人</label>
                        <div class="pt-2">
                            <select id="creator-filter" v-model="userFilter" @change="handleChangeSortTable" class="daisy-select">
                            <option value="">全部</option>
                            <option v-for="item in filterUserData" :key="item.value" :value="item.value">{{ item.text }}</option>
                            </select>
                        </div>
                    </div>
                    <div class="w-48">
                        <label for="type-filter" class="block font-medium daisy-text-base-content">实例类型</label>
                        <div class="pt-2">
                            <select id="type-filter" v-model="searchType" @change="getInstanceTable" class="daisy-select">
                                <option value="">全部类型</option>
                                <option value="Instagent">装备智能体</option>
                                <option value="Scene">场景智能体</option>
                            </select>
                        </div>
                    </div>
                    <div class=" w-48">
                        <label for="search" class="block font-medium daisy-text-base-content">搜索</label>
                        <div class="pt-2">
                            <input v-model="searchValue" type="text" placeholder="搜索实例..." class="daisy-input" @input="handleSearch" />
                        </div>
                    </div>
                    
                </div>
            </div>
            <button class="daisy-btn daisy-btn-primary daisy-btn-sm" @click="handleAddInstanceList">
                <i class="fa-solid fa-plus"></i>
                新增实例
            </button>
        </div>

        <div class="content-container p-4 mb-8 pt-0">
            <div v-if="tableData.length === 0" class="flex flex-col items-center justify-center py-12">
                <div class="text-center">
                    <i class="fa-solid fa-face-frown text-4xl text-gray-400"></i>
                    <p class="mt-4 text-gray-400">暂无数据</p>
                </div>
            </div>

            <div v-else ref="cardContainer" class="grid grid-cols-1 md:grid-cols-2 lg:grid-cols-2  xl:grid-cols-4 xxl:grid-cols-5 gap-4">
                <div v-for="record in tableData" :key="record.agentId"
                    class="daisy-card daisy-card-side bg-base-200 shadow-xl daisy-card-compact h-44"
                    :draggable="route.query.simulationSig && hasEditPermission ? true : false" @dragstart="(e) => handleDragStart(record, e)"
                    @dragend="(e) => handleDragEnd(e, record)"
                    :class="{ 
                        'not-draggable': !record.draggable, 
                        'selected-card': selectedItems.includes(record.agentId) 
                    }"
                    @click="record.draggable && hasEditPermission && handleItemClick(record)">

                    <figure class="w-2/5 h-full flex-shrink-0">
                        <img :src="record.thumbnailUrl || (record.agentType === 'Instagent' ? '/img/mineModelImg/plain.png' : '/img/mineModelImg/city.png')" :alt="record.agentName" class="h-full w-full object-cover">
                    </figure>
                    <div class="daisy-card-body w-3/5 flex flex-col p-2 min-w-0">
                        <div class="flex flex-col flex-1 overflow-hidden min-h-0">
                            <div class="text-sm font-medium overflow-hidden text-ellipsis whitespace-nowrap mb-0.5" :title="record.agentName + record.instanceName">{{ record.agentName + '(' + record.instanceName + ')' }}</div>
                            <div class="text-xs text-gray-400 line-clamp-2 flex-1 leading-4 overflow-hidden">{{ record.agentDesc || '暂无描述' }}</div>
                        </div>
                        <div class="flex-shrink-0 space-y-0.5 mt-1">
                            <div class="flex items-center justify-between">
                                <div class="daisy-badge daisy-badge-soft daisy-badge-xs"
                                    :class="record.agentType == 'Instagent' ? 'daisy-badge-primary' : 'daisy-badge-success'">
                                    {{ record.agentType == 'Instagent' ? '装备智能体' : '场景智能体' }}
                                </div>
                            </div>
                            <div class="flex items-center text-xs leading-none py-0.5">
                                <i class="fa-solid fa-user mr-1 text-xs"></i>
                                <span class="truncate">{{ record.audit ? record.audit.createdBy : '--' }}</span>
                            </div>
                            <div class="flex items-center text-xs text-gray-400 leading-none py-0.5">
                                <i class="fa-solid fa-clock mr-1 text-xs"></i>
                                <span class="truncate">{{ record.audit ? new Date(record.audit.updatedOn).toLocaleDateString() : '--' }}</span>
                            </div>
                            <!-- 按钮组 -->
                            <div class="flex justify-end gap-1 mt-1 flex-shrink-0">
                                <button 
                                    @click.stop="confirmDelete(record)"
                                    class="daisy-btn daisy-btn-error daisy-btn-xs"
                                    :disabled="!record.draggable || record.audit.createdById !== userId"
                                    >
                                    <i class="fa-solid fa-trash"></i>删除
                                </button>

                                <button 
                                    :disabled="record.audit.createdById !== userId || isFormDisabled"
                                    @click.stop="handleEditInstance(record)"
                                    class="daisy-btn daisy-btn-outline daisy-btn-xs">
                                    <i class="fa-solid fa-edit"></i>编辑
                                </button>
                                <button 
                                    @click.stop="handleAddInstance(record)"
                                    class="daisy-btn daisy-btn-primary daisy-btn-xs"
                                    :disabled="!record.draggable || !hasEditPermission">
                                    <i class="fa-solid fa-plus"></i>加入
                                </button>
                            </div>
                        </div>
                    </div>
                </div>
            </div>

            <!-- 分页组件 -->
            <div v-if="tableData.length > 0" class="mt-6">
                <DataPagination 
                    v-model:current="pageNum" 
                    v-model:pageSize="pageSize" 
                    :total="total" 
                    :pageSizeOptions="[10, 20, 50]" 
                    @change="changePage"
                />
            </div>
        </div>
    </div>

    <!-- 新建实例模态框 -->
    <dialog id="add_instance_modal" class="daisy-modal">
        <div class="daisy-modal-box w-11/12 max-w-md">
            <h3 class="font-bold text-lg">新建实例</h3>
            <div class="py-4">
                <div class="daisy-form-control mb-4">
                    <label class="daisy-label">
                        <span class="daisy-label-text">创建人筛选</span>
                    </label>
                    <div class="flex gap-2">
                        <label class="daisy-label cursor-pointer justify-start">
                            <input type="radio" name="radio-filter" class="daisy-radio daisy-radio-primary mr-2" 
                                v-model="createFilterValue" value="1" @change="changeFilter" />
                            <span class="daisy-label-text">筛选自己</span>
                        </label>
                        <label class="daisy-label cursor-pointer justify-start">
                            <input type="radio" name="radio-filter" class="daisy-radio daisy-radio-primary mr-2" 
                                v-model="createFilterValue" value="2" @change="changeFilter" />
                            <span class="daisy-label-text">筛选所有</span>
                        </label>
                    </div>
                </div>
                <div class="daisy-form-control mb-4">
                    <label class="daisy-label">
                        <span class="daisy-label-text">选择实体<span class="text-error">*</span></span>
                    </label>
                    <a-select class="daisy-select-bordered w-full" size="large" required
                        v-model:value="agentIdData" show-search :filter-option="filterOption"
                        @focus="getAgentKey"
                        :getPopupContainer="getSelectPopupContainer"
                        :dropdownClassName="'high-z-index-dropdown modal-select-dropdown'"
                        :class="{'daisy-select-error': agentIdError}">
                        <a-select-option value="">请选择实体</a-select-option>
                        <a-select-option v-for="item in agentKeyList" :key="item.agentKey" :value="item.agentKey">
                            {{ item.agentName }}
                        </a-select-option>
                    </a-select>
                    <label v-if="agentIdError" class="daisy-label">
                        <span class="daisy-label-text-alt text-error">请选择实体</span>
                    </label>
                </div>
            </div>
            <div class="daisy-modal-action">
                <form method="dialog">
                    <button class="daisy-btn mr-2">取消</button>
                    <button type="button" class="daisy-btn daisy-btn-primary" 
                        @click="insertInstg(agentIdData)" :disabled="openInsLoading">
                        <span v-if="openInsLoading">处理中...</span>
                        <span v-else>确认</span>
                    </button>
                </form>
            </div>
        </div>
        <form method="dialog" class="daisy-modal-backdrop">
            <button>关闭</button>
        </form>
    </dialog>

    <!-- 删除确认模态框 -->
    <dialog id="delete_modal" class="daisy-modal">
        <div class="daisy-modal-box">
            <h3 class="font-bold text-lg">确认删除</h3>
            <p class="py-4">您确定要删除该实例吗？此操作不可撤销！</p>
            <div class="daisy-modal-action">
                <form method="dialog">
                    <button class="daisy-btn mr-2">取消</button>
                    <button class="daisy-btn daisy-btn-error" @click="deleteThisIns(currentRecord)">确认删除</button>
                </form>
            </div>
        </div>
    </dialog>

    <!-- 实例编辑弹窗 -->
    <dialog id="instance_edit_modal" class="daisy-modal">
        <div class="daisy-modal-box w-11/12 max-w-5xl max-h-[90vh]">
            <form method="dialog">
                <button class="daisy-btn daisy-btn-sm daisy-btn-circle daisy-btn-ghost absolute right-2 top-2">✕</button>
            </form>
            
            <!-- 引入实例详情组件 -->
            <InstanceDetailComponent 
                ref="instanceDetailRef"
                :instance-data="currentEditInstance"
                @update-instance="handleInstanceUpdate"
                @close="handleCloseEdit"
            />
        </div>
        <form method="dialog" class="daisy-modal-backdrop">
            <button>关闭</button>
        </form>
    </dialog>
    
</template>

<script setup>
import { ref, onMounted, onUnmounted, watch, defineExpose, computed } from "vue"
import { getAllInstance, selectAllModel, getCampByUser, getInstanceBySId, getAgentInstByParentId, setAgentIdWithWps, getAllAgent, saveInst, findUserByTenant, deleteInstanceById, getAgentByAgentId, saveAgentPattern, getSimulationById, getAgentPatternById, saveSysOfSysStep } from '../../utils/cesium.js'
import { message } from "ant-design-vue";
import { useStore } from 'vuex';
import { createAgent, createPoint, createPrimitiveLine, createSimpleInstanceLabel } from '../../assets/js/cesiumCreateAgent.js';
import { useRoute } from 'vue-router';
import InstanceDetailComponent from '../exampleDetail/exampleTableDetailsComponents.vue';
import DataPagination from '../Common/DataPagination.vue';

const route = useRoute();
const store = useStore();
let searchValue = ref('');
let load = ref(true);
// let loading = ref(false); // 添加loading状态用于触底加载
let tableData = ref([]);
let pageNum = ref(1);
let pageSize = ref(20);
let total = ref(0);
let isShowDetails = ref(1);
let searchType = ref('');
let scenarioInstance = ref([]);
let selectedItems = ref([]);
let selectedItemsData = ref([]); // 存储选中实例的完整数据
// let hasMore = ref(true); // 是否还有更多数据
let containerRef = ref(null); // 用于滚动容器的引用
let userId = ref(sessionStorage.getItem('userId'));
// debugger
// 新建实例相关状态
let agentKeyList = ref([]); // 实体列表
let agentIdData = ref(''); // 选中的实体ID
let agentIdError = ref(false); // 实体选择错误状态
let createFilterValue = ref('1'); // 创建人筛选值: 1-筛选自己, 2-筛选所有
let openInsLoading = ref(false); // 新建实例加载状态
let userFilter = ref(sessionStorage.getItem('userId')); // 创建人筛选值
let filterUserData = ref([]); // 创建人选项列表

// 实例编辑相关
let instanceDetailRef = ref(null); // 实例详情组件引用
let currentEditInstance = ref({}); // 当前编辑的实例数据
let currentRecord = ref(null); // 当前要删除的记录

// 接收openScenarios作为prop
const props = defineProps({
    openScenarios: {
        type: String,
        default: ''
    },
    containerHeight: {
        type: Number,
        default: 0
    },
    isFormDisabled: {
        type: Boolean,
        default: false
    }
});

// 定义事件
const emit = defineEmits(['instanceAdded']);

// 过滤选项
const filterOption = (input, option) => {
    if (!input) return true;
    
    // 根据 option.value (agentKey) 在 agentKeyList 中找到对应的实体
    const agent = agentKeyList.value.find(item => item.agentKey === option.value);
    
    if (!agent) return false;
    
    // 在实体名称中搜索输入内容
    return agent.agentName.toLowerCase().indexOf(input.toLowerCase()) >= 0;
};

// 获取下拉框的弹出容器
const getSelectPopupContainer = (_triggerNode) => {
    // 首先尝试获取模态框的 dialog 元素本身
    const dialog = document.querySelector('#add_instance_modal');
    if (dialog) {
        return dialog;
    }
    // 如果找不到dialog，使用body
    return document.body;
};

// 调整容器高度的方法
const adjustContainerHeight = (height) => {
    if (!containerRef.value) return;
    
    // 设置容器高度
    containerRef.value.style.height = `${height}px`;
    
    // 触发一次滚动事件，刷新触底检测
    setTimeout(() => {
        if (containerRef.value) {
            const scrollEvent = new Event('scroll');
            containerRef.value.dispatchEvent(scrollEvent);
        }
    }, 100);
};

// 对外暴露resizeContainer方法
const resizeContainer = (height) => {
    adjustContainerHeight(height);
};

// 确保暴露方法给父组件使用
defineExpose({
    resizeContainer
});

// 处理搜索输入的防抖
let searchTimeout = null;
const handleSearch = () => {
    if (searchTimeout) {
        clearTimeout(searchTimeout);
    }
    searchTimeout = setTimeout(() => {
        resetList();
        getInstanceTable();
    }, 300);
};
let isMineScenario = ref(false)
const isSimulationTagOne = computed(() => route.query.simulationTag === '1' || route.query.simulationTag === 1)
const isAdmin = computed(() => {
    const rn = store.getters.getUserPermission
    return rn && ['管理员','超级管理员'].includes(String(rn).trim())
})
const hasEditPermission = computed(() => {
    if (isSimulationTagOne.value) {
        return !!isAdmin.value
    }
    return !!isMineScenario.value
})
onMounted(async () => {
    if(route.query.isMineScenario === 'true') {
        isMineScenario.value = true
    }else{
        isMineScenario.value = false
    }
    getFiltersUser()
    await getCampList();
    await getTheScenarioInstance();
    await getModelUrlList();
    // 注释掉滚动容器初始化，改为分页模式
    // initScrollContainer();
    
    // 再添加一个延迟，确保数据加载完成后刷新拖拽功能
    setTimeout(() => {
        refreshDragDrop();
    }, 500);
    
    // 监听窗口大小变化，确保在窗口调整大小后拖拽功能仍然正常
    window.addEventListener('resize', handleResize);
    
    // 为地图容器添加拖拽事件监听器，防止显示禁止图标
    setTimeout(() => {
        const viewer = window.$viewer;
        if (viewer && viewer.container) {
            const cesiumContainer = viewer.container;
            
            // 添加dragover事件监听器
            cesiumContainer.addEventListener('dragover', (event) => {
                event.preventDefault(); // 阻止默认行为
                event.dataTransfer.dropEffect = 'copy'; // 设置为复制操作
                
                // 强制设置光标样式
                document.body.style.cursor = 'grabbing';
                document.documentElement.style.cursor = 'grabbing';
            });
            
            // 添加dragenter事件监听器
            cesiumContainer.addEventListener('dragenter', (event) => {
                event.preventDefault(); // 阻止默认行为
                event.dataTransfer.dropEffect = 'copy'; // 设置为复制操作
                
                // 强制设置光标样式
                document.body.style.cursor = 'grabbing';
                document.documentElement.style.cursor = 'grabbing';
            });
            
            // 添加dragleave事件监听器
            cesiumContainer.addEventListener('dragleave', (event) => {
                // 检查是否真的离开了容器（不是移动到子元素）
                if (!cesiumContainer.contains(event.relatedTarget)) {
                    // 可以在这里处理离开地图区域的逻辑
                }
            });
            
            console.log('已为地图容器添加拖拽事件监听器');
        } else {
            console.warn('地图容器未找到，将重试添加拖拽事件监听器');
            // 如果地图还没初始化，延迟重试
            setTimeout(() => {
                const retryViewer = window.$viewer;
                if (retryViewer && retryViewer.container) {
                    const cesiumContainer = retryViewer.container;
                    
                    cesiumContainer.addEventListener('dragover', (event) => {
                        event.preventDefault();
                        event.dataTransfer.dropEffect = 'copy';
                        document.body.style.cursor = 'grabbing';
                        document.documentElement.style.cursor = 'grabbing';
                    });
                    
                    cesiumContainer.addEventListener('dragenter', (event) => {
                        event.preventDefault();
                        event.dataTransfer.dropEffect = 'copy';
                        document.body.style.cursor = 'grabbing';
                        document.documentElement.style.cursor = 'grabbing';
                    });
                    
                    console.log('重试成功：已为地图容器添加拖拽事件监听器');
                }
            }, 2000);
        }
        
        // 为整个文档添加全局拖拽事件监听器
        document.addEventListener('dragover', (event) => {
            // 检查是否是我们的拖拽操作
            if (document.body.classList.contains('dragging-global')) {
                event.preventDefault();
                event.dataTransfer.dropEffect = 'copy';
                document.body.style.cursor = 'grabbing';
                document.documentElement.style.cursor = 'grabbing';
            }
        });
        
        document.addEventListener('dragenter', (event) => {
            // 检查是否是我们的拖拽操作
            if (document.body.classList.contains('dragging-global')) {
                event.preventDefault();
                event.dataTransfer.dropEffect = 'copy';
                document.body.style.cursor = 'grabbing';
                document.documentElement.style.cursor = 'grabbing';
            }
        });
        
        console.log('已添加全局拖拽事件监听器');
    }, 1000);
});



//获取到筛选的用户的数据
const getFiltersUser = () => {
  findUserByTenant().then(res => {
    if(res.code === 200) {
        filterUserData.value = res.data.map(item => {
          return {
            text: item.name || '佚名',
            value: item.id
          }
        })
        filterUserData.value.forEach(item => {
          if(item.value === sessionStorage.getItem('userId')) {
            userFilter.value = item.value
          }
        })
    }else{
      message.error(res.message)
    }
    })
}

// 在组件卸载时移除事件监听器
onUnmounted(() => {
    window.removeEventListener('resize', handleResize);
    
    if (searchTimeout) {
        clearTimeout(searchTimeout);
    }
});

// 处理创建人筛选
const handleChangeSortTable = () => {
    resetList();
    pageNum.value = 1;
    getInstanceTable();
};


// 重置列表
const resetList = () => {
    pageNum.value = 1;
    pageSize.value = 20;
    tableData.value = [];
    // hasMore.value = true;
};

// 分页切换
const changePage = (page) => {
    pageSize.value = page.pageSize;
    pageNum.value = page.page;
    if (page.pageSize !== pageSize.value) {
        pageSize.value = page.pageSize;
    }
    getInstanceTable();
};

// 处理窗口大小变化
const handleResize = () => {
    // 调整滚动容器高度以适应窗口变化
    if (containerRef.value) {
        // 如果有外部传入的高度，优先使用外部高度
        if (props.containerHeight > 0) {
            adjustContainerHeight(props.containerHeight);
        } else {
            // 否则根据窗口高度计算
            const height = window.innerHeight;
            const calculatedHeight = height - 200; // 默认减去200px的空间
            containerRef.value.style.height = `${calculatedHeight}px`;
        }
    }
    
    // 刷新拖拽功能
    refreshDragDrop();
};

// 添加一个方法，可以在需要时手动刷新拖拽功能
const refreshDragDrop = () => {
    // 确保拖拽事件正确绑定
    setTimeout(() => {
        const cards = document.querySelectorAll('.daisy-card');
        cards.forEach(card => {
            if (!card.getAttribute('data-drag-initialized')) {
                card.setAttribute('data-drag-initialized', 'true');
                card.setAttribute('draggable', route.query.simulationSig ? 'true' : 'false');
            }
        });
    }, 100);
};

// 处理列表项点击
const handleItemClick = (item) => {
    // 如果项目不可拖拽（已添加），则不允许选择
    if (!item.draggable) return;
    
    if (!hasEditPermission.value) return;

    // 如果已经选中，则取消选中
    if (selectedItems.value.includes(item.agentId)) {
        selectedItems.value = selectedItems.value.filter(id => id !== item.agentId);
        selectedItemsData.value = selectedItemsData.value.filter(data => data.agentId !== item.agentId);
    } else {
        // 否则添加到选中项
        selectedItems.value.push(item.agentId);
        // 同时保存完整的实例数据
        selectedItemsData.value.push(JSON.parse(JSON.stringify(item)));
    }
};

// 确认删除
const confirmDelete = (record) => {
    if (!record) {
        message.warning('无效的实例数据');
        return;
    }
    
    if (record.audit.createdById !== userId.value) {
        message.warning('只能删除自己创建的实例');
        return;
    }
    
    currentRecord.value = record;
    document.getElementById('delete_modal').showModal();
};

// 点击删除该实例
const deleteThisIns = (record) => {
    deleteInstanceById({
        instId: record.instanceId || record.agentId
    }).then(res => {
        if (res.code === 200) {
            message.success('删除成功');
            // 关闭对话框
            document.getElementById('delete_modal').close();
            // 重新加载数据
            getInstanceTable();
        } else {
            message.error('删除失败: ' + res.message);
        }
    });
};

// 处理加入按钮点击事件
const handleAddInstance = async (record) => {
    // 检查基本条件
    if (!record.draggable) {
        message.warning('该实例已添加到想定中');
        return;
    }
    
    if (!route.query.simulationSig) {
        message.warning('请先选择想定');
        return;
    }
    
    if (!hasEditPermission.value) {
        message.warning('当前用户无权在该想定中添加实例');
        return;
    }
    
    if (store.getters.getSimulationStatus !== '' && store.getters.getSimulationStatus !== 'Unstart') {
        message.warning('请先结束想定运行后再执行添加操作');
        return;
    }

    try {
        let position;

        // 检查实例是否有路径点数据
        if (record.waypoints && record.waypoints.length > 0 &&
            record.waypoints[0].wps && record.waypoints[0].wps.length > 0 &&
            record.waypoints[0].wps[0].wpsCore && record.waypoints[0].wps[0].wpsCore.length >= 2) {
            
            // 如果有路径点，使用路径点的位置
            const firstWaypoint = record.waypoints[0].wps[0].wpsCore;
            const longitude = firstWaypoint[0];
            const latitude = firstWaypoint[1];
            const height = firstWaypoint.length > 2 ? firstWaypoint[2] : 0;
            
            position = Cesium.Cartesian3.fromDegrees(longitude, latitude, height);
            
        } else {
            // 如果没有路径点，使用地图中心位置
            const viewer = window.$viewer;
            if (!viewer) {
                message.error('地图视图未初始化');
                return;
            }

            // 获取当前相机视角的中心点
            const center = viewer.camera.positionCartographic;
            const longitude = Cesium.Math.toDegrees(center.longitude);
            const latitude = Cesium.Math.toDegrees(center.latitude);
            const height = 0; // 默认高度

            position = Cesium.Cartesian3.fromDegrees(longitude, latitude, height);
        }

        // 调用处理单个实例的函数
        const success = await processSingleInstance(record, position);
        
        if (success) {
            // 如果是选中的实例，更新其状态
            const index = selectedItemsData.value.findIndex(item => item.agentId === record.agentId);
            if (index !== -1) {
                selectedItemsData.value[index].draggable = false;
            }
            
            // 刷新表格数据，确保状态更新
            setTimeout(() => {
                getInstanceTable();
            }, 500);
        }
    } catch (error) {
        message.destroy();
        console.error('添加实例失败:', error);
        message.error('添加实例失败，请重试');
    }
};

// 添加拖拽相关的方法
const handleDragStart = (record, event) => {
    // 确保event对象存在
    if (!event) {
        event = window.event;
    }

    // 检查实例是否已经添加到地图中
    if (!record.draggable) {
        // 如果实例已添加，阻止拖拽
        event.preventDefault();
        return;
    }
    if (!route.query.simulationSig) {
        message.info('请先选中想定再执行拖拽操作！');
        event.preventDefault();
        return;
    }
    if (!hasEditPermission.value) {
        message.info('当前用户无权在该想定中添加实例！');
        event.preventDefault();
        return;
    }
    if (store.getters.getSimulationStatus !== '' && store.getters.getSimulationStatus !== 'Unstart') {
        message.info('请先结束想定运行后再执行拖拽操作！');
        event.preventDefault();
        return;
    }

    // 设置拖拽时的光标样式
    document.body.style.cursor = 'grabbing';
    document.documentElement.style.cursor = 'grabbing';
    event.target.style.cursor = 'grabbing';
    
    // 添加拖拽状态类
    event.target.classList.add('is-dragging');
    document.body.classList.add('dragging-global');
    document.documentElement.classList.add('dragging-global');
    
    // 为整个文档设置拖拽光标
    const style = document.createElement('style');
    style.id = 'drag-cursor-style';
    style.innerHTML = `
        * {
            cursor: grabbing !important;
        }
        body * {
            cursor: grabbing !important;
        }
    `;
    document.head.appendChild(style);

    // 设置拖拽效果为copy，避免显示禁止图标
    event.dataTransfer.effectAllowed = 'copy';
    event.dataTransfer.dropEffect = 'copy';
    
    // 创建一个自定义的拖拽图像来替代默认的
    const dragImage = document.createElement('div');
    dragImage.style.cssText = `
        width: 100px;
        height: 50px;
        background: rgba(59, 130, 246, 0.8);
        color: white;
        border-radius: 8px;
        display: flex;
        align-items: center;
        justify-content: center;
        font-size: 12px;
        position: absolute;
        top: -1000px;
        left: -1000px;
        z-index: 9999;
        pointer-events: none;
    `;
    
    // 设置拖拽图像内容
    if (selectedItems.value.length > 0 && selectedItems.value.includes(record.agentId)) {
        const selectedRecords = selectedItemsData.value.filter(item => item.draggable);
        dragImage.textContent = `${selectedRecords.length} 个实例`;
    } else {
        dragImage.textContent = record.agentName || '实例';
    }
    
    document.body.appendChild(dragImage);
    event.dataTransfer.setDragImage(dragImage, 50, 25);
    
    // 延迟移除拖拽图像
    setTimeout(() => {
        if (document.body.contains(dragImage)) {
            document.body.removeChild(dragImage);
        }
    }, 0);

    try {
        // 如果有选中的项目，并且当前拖拽的项目在选中列表中
        if (selectedItems.value.length > 0 && selectedItems.value.includes(record.agentId)) {
            // 使用存储的完整实例数据，而不是从tableData中查找
            const selectedRecords = selectedItemsData.value.filter(item => item.draggable);

            // 设置拖拽数据为多个实例
            const dragData = {
                type: 'batch-instances',
                data: selectedRecords
            };

            // 使用简化的数据结构，避免过大的数据传输
            const simplifiedRecords = selectedRecords.map(item => ({
                agentId: item.agentId,
                agentType: item.agentType,
                agentName: item.agentName,
                instanceName: item.instanceName,
                modelUrlSlim: item.modelUrlSlim,
                agentCamp: item.agentCamp,
                draggable: item.draggable
            }));

            const simplifiedData = {
                type: 'batch-instances',
                data: simplifiedRecords
            };

            // 存储完整数据到全局变量，以便在拖放时使用
            window._currentDragData = dragData;

            // 设置简化的数据到dataTransfer
            event.dataTransfer.setData('application/json', JSON.stringify(simplifiedData));
            event.dataTransfer.setData('text/plain', 'batch-' + selectedRecords.length);
        } else {
            // 单个实例拖拽
            const dragData = {
                type: 'instance',
                data: record
            };

            // 存储完整数据到全局变量
            window._currentDragData = dragData;

            // 设置简化的数据到dataTransfer
            const simplifiedRecord = {
                agentId: record.agentId,
                agentType: record.agentType,
                agentName: record.agentName,
                instanceName: record.instanceName,
                modelUrlSlim: record.modelUrlSlim,
                agentCamp: record.agentCamp,
                draggable: record.draggable
            };

            event.dataTransfer.setData('application/json', JSON.stringify({
                type: 'instance',
                data: simplifiedRecord
            }));
            event.dataTransfer.setData('text/plain', 'single-' + record.agentId);
        }
    } catch (error) {
        console.error('设置拖拽数据时出错:', error);
        // 设置一个简单的标识，以便在拖放时能识别
        event.dataTransfer.setData('text/plain', 'drag-error');
    }
}

//拖拽结束事件，结束时识别
const handleDragEnd = async (event, record) => {
    // 重置光标样式
    document.body.style.cursor = '';
    document.documentElement.style.cursor = '';
    if (event.target) {
        event.target.style.cursor = '';
        event.target.classList.remove('is-dragging');
    }
    
    // 移除拖拽状态类
    document.body.classList.remove('dragging-global');
    document.documentElement.classList.remove('dragging-global');
    
    // 移除动态添加的拖拽光标样式
    const dragStyle = document.getElementById('drag-cursor-style');
    if (dragStyle) {
        dragStyle.remove();
    }
    
    // 确保event对象存在
    if (!event) {
        event = window.event;
    }

    // 获取视图器
    const viewer = window.$viewer;
    if (!viewer) {
        return;
    }

    // 获取地图容器和实例列表容器
    const cesiumContainer = viewer.container;
    const exampleTableContainer = document.querySelector('.assetBoard');
    const addInstanceListContainer = containerRef.value; // 获取当前组件的容器引用

    if (!cesiumContainer) {
        console.warn('Cesium container not found');
        return;
    }

    // 获取容器的位置信息
    const cesiumRect = cesiumContainer.getBoundingClientRect();
    
    // 检查鼠标是否在地图容器内
    const isInCesiumContainer = (
        event.clientX >= cesiumRect.left &&
        event.clientX <= cesiumRect.right &&
        event.clientY >= cesiumRect.top &&
        event.clientY <= cesiumRect.bottom
    );
    
    // 检查鼠标是否在当前实例列表容器内
    let isInCurrentContainer = false;
    if (addInstanceListContainer) {
        const containerRect = addInstanceListContainer.getBoundingClientRect();
        isInCurrentContainer = (
            event.clientX >= containerRect.left &&
            event.clientX <= containerRect.right &&
            event.clientY >= containerRect.top &&
            event.clientY <= containerRect.bottom
        );
    }
    
    // 检查鼠标是否在其他资产面板内
    let isInOtherContainer = false;
    if (exampleTableContainer) {
        const exampleTableRect = exampleTableContainer.getBoundingClientRect();
        isInOtherContainer = (
            event.clientX >= exampleTableRect.left &&
            event.clientX <= exampleTableRect.right &&
            event.clientY >= exampleTableRect.top &&
            event.clientY <= exampleTableRect.bottom
        );
    }

    // 只有当鼠标在地图容器内且不在任何实例列表容器内时才执行添加操作
    if (isInCesiumContainer && !isInCurrentContainer && !isInOtherContainer) {
        handleDropInMap(event, record);
    }

    // 清理全局变量
    setTimeout(() => {
        window._currentDragData = null;
    }, 100);
}

// 从三维模型库中获取到JB
const getModelUrlForIconUrl = async (model) => {
    let modelSlim = modelUrlList.value.filter(item => {
        return item.sig === model;
    });
    if(modelSlim.length > 0) {
        if (modelSlim[0].mapIconUrl) {
            return modelSlim[0].mapIconUrl.url
        } else {
            return "/public/img/undefined.png"
        }
    }
}

// 辅助函数：处理在地图中的放置
const handleDropInMap = async (event, record) => {
    try {
        // 尝试从全局变量获取完整的拖拽数据
        let dragData = window._currentDragData;

        // 如果全局变量中没有数据，则尝试从dataTransfer获取
        if (!dragData) {
            const dataTransfer = event.dataTransfer;
            const jsonData = dataTransfer.getData('application/json');

            // 检查是否有有效的JSON数据
            if (jsonData && jsonData.trim() !== '') {
                try {
                    dragData = JSON.parse(jsonData);
                } catch (error) {
                    console.warn('无法解析拖拽数据:', error);
                    // 如果无法解析JSON，则使用传入的record作为备选
                    dragData = { type: 'instance', data: record };
                }
            } else {
                // 如果没有JSON数据，则使用传入的record作为备选
                console.warn('没有获取到拖拽数据，使用传入的record');
                dragData = { type: 'instance', data: record };
            }
        }

        // 获取拖拽位置
        let position = getDropPosition(event, record);

        // 如果没有获取到有效位置，则不执行后续操作
        if (!position) {
            return;
        }

        // 处理批量实例
        if (dragData.type === 'batch-instances') {
            // 批量处理实例
            const records = dragData.data;
            if (!records || records.length === 0) return;

            // 获取完整的实例数据
            let fullRecords = records;

            // 如果是简化数据，则从selectedItemsData中获取完整数据
            if (records[0] && !records[0].waypoints) {
                fullRecords = [];
                for (const simpleRecord of records) {
                    // 首先从selectedItemsData中查找
                    const fullRecord = selectedItemsData.value.find(item => item.agentId === simpleRecord.agentId);
                    if (fullRecord) {
                        fullRecords.push(fullRecord);
                    } else {
                        // 如果在selectedItemsData中找不到，则从tableData中查找
                        const tableRecord = tableData.value.find(item => item.agentId === simpleRecord.agentId);
                        if (tableRecord) {
                            fullRecords.push(tableRecord);
                        }
                    }
                }
            }

            // 计算放置位置的偏移量，使实例分散放置
            // 根据实例数量调整间距，避免重叠
            const spacing = fullRecords.length <= 4 ? 0.001 : 0.002; // 经纬度偏移量，约100-200米
            let successCount = 0;

            // 显示进度提示
            message.loading(`正在添加 ${fullRecords.length} 个实例...`, 0);

            // 创建一个Promise数组来并行处理所有实例
            const processingPromises = [];

            // 获取拖拽位置的经纬度坐标（不包含高度）
            const cartographic = Cesium.Cartographic.fromCartesian(position);
            const baseLon = Cesium.Math.toDegrees(cartographic.longitude);
            const baseLat = Cesium.Math.toDegrees(cartographic.latitude);

            for (let i = 0; i < fullRecords.length; i++) {
                const currentRecord = fullRecords[i];

                // 计算网格布局的行和列
                const cols = Math.ceil(Math.sqrt(fullRecords.length));
                const row = Math.floor(i / cols);
                const col = i % cols;

                // 计算偏移后的经纬度，使用更大的偏移量避免重叠
                // 使用行列索引计算偏移，形成网格布局
                const offsetLon = baseLon + (col - Math.floor(cols / 2)) * spacing;
                const offsetLat = baseLat + (row - Math.floor(fullRecords.length / cols / 2)) * spacing;

                // 获取实例自己的高度信息
                let instanceHeight = 0;
                if (currentRecord.waypoints && currentRecord.waypoints.length > 0 &&
                    currentRecord.waypoints[0].wps && currentRecord.waypoints[0].wps.length > 0 &&
                    currentRecord.waypoints[0].wps[0].wpsCore && currentRecord.waypoints[0].wps[0].wpsCore.length > 2) {
                    instanceHeight = currentRecord.waypoints[0].wps[0].wpsCore[2];
                }

                // 创建偏移后的位置，使用实例自己的高度
                const offsetPosition = Cesium.Cartesian3.fromDegrees(offsetLon, offsetLat, instanceHeight);

                // 将处理任务添加到Promise数组
                processingPromises.push(
                    processSingleInstance(currentRecord, offsetPosition)
                        .then(success => {
                            if (success) {
                                successCount++;

                                // 更新selectedItemsData中的draggable状态
                                const index = selectedItemsData.value.findIndex(item => item.agentId === currentRecord.agentId);
                                if (index !== -1) {
                                    selectedItemsData.value[index].draggable = false;
                                }
                            }
                            return success;
                        })
                        .catch(error => {
                            console.error(`处理实例 ${currentRecord.agentId} 失败:`, error);
                            return false;
                        })
                );
            }

            // 等待所有实例处理完成
            await Promise.all(processingPromises);

            // 关闭进度提示
            message.destroy();

            // 更新选中状态
            if (successCount > 0) {
                message.success(`成功添加 ${successCount} 个实例到想定`);
                selectedItems.value = []; // 清空选中列表
                selectedItemsData.value = []; // 清空选中实例数据

                // 刷新表格数据，确保状态更新
                setTimeout(() => {
                    getInstanceTable();
                }, 500);
            }
        } else {
            // 单个实例处理
            // 如果是简化数据，则从tableData中获取完整数据
            let fullRecord = record;
            if (dragData.data && dragData.data.agentId && !dragData.data.waypoints) {
                // 首先从selectedItemsData中查找
                const selectedRecord = selectedItemsData.value.find(item => item.agentId === dragData.data.agentId);
                if (selectedRecord) {
                    fullRecord = selectedRecord;
                } else {
                    // 如果在selectedItemsData中找不到，则从tableData中查找
                    const tableRecord = tableData.value.find(item => item.agentId === dragData.data.agentId);
                    if (tableRecord) {
                        fullRecord = tableRecord;
                    }
                }
            }

            const success = await processSingleInstance(fullRecord, position);
            if (success) {
                // 如果是选中的实例，更新其状态
                const index = selectedItemsData.value.findIndex(item => item.agentId === fullRecord.agentId);
                if (index !== -1) {
                    selectedItemsData.value[index].draggable = false;
                }
            }
        }
    } catch (error) {
        console.error('处理拖放操作时出错:', error);
        message.error('添加实例失败，请重试');

        // 尝试使用传入的record作为备选方案
        try {
            const position = getDropPosition(event, record);
            if (position) {
                await processSingleInstance(record, position);
            }
        } catch (fallbackError) {
            console.error('备选方案也失败:', fallbackError);
        }
    } finally {
        // 清理全局变量
        window._currentDragData = null;
    }
}
let latOffset = ref(0);
let lonOffset = ref(0);

const initLoadSence = (data, agentId) => {
    // 兼容不规范的 GeoJSON 并避免空值导致的错误
    if (!data || !Array.isArray(data.pois) || data.pois.length === 0) {
        console.warn('initLoadSence: 未找到有效的pois数据', { agentId, data });
        return;
    }

    let flyToPos = null;

    for (const iterator of data.pois) {
        const feature = iterator?.poiGeoJSON?.features?.[0];
        const geometry = feature?.geometry;
        const coordinates = geometry?.coordinates;

        if (!geometry || !coordinates) {
            // 解析 poiPoint
            const poi = iterator?.poiPoint;
            let lon = null, lat = null, alt = 0;

            if (Array.isArray(poi) && poi.length >= 2) {
                const _lon = typeof poi[0] === 'string' ? parseFloat(poi[0]) : poi[0];
                const _lat = typeof poi[1] === 'string' ? parseFloat(poi[1]) : poi[1];
                const _altRaw = poi.length >= 3 ? poi[2] : 0;
                const _alt = typeof _altRaw === 'string' ? parseFloat(_altRaw) : (typeof _altRaw === 'number' ? _altRaw : 0)
                ;
                lon = Number.isFinite(_lon) ? _lon : null;
                lat = Number.isFinite(_lat) ? _lat : null;
                alt = Number.isFinite(_alt) ? _alt : 0;
            } else if (poi && typeof poi === 'object') {
                const _lon = poi.longitude ?? poi.lon ?? poi.lng ?? null;
                const _lat = poi.latitude ?? poi.lat ?? null;
                const _altRaw = poi.altitude ?? poi.alt ?? 0;
                lon = typeof _lon === 'string' ? parseFloat(_lon) : _lon;
                lat = typeof _lat === 'string' ? parseFloat(_lat) : _lat;
                const _alt = typeof _altRaw === 'string' ? parseFloat(_altRaw) : (typeof _altRaw === 'number' ? _altRaw : 0);
                alt = Number.isFinite(_alt) ? _alt : 0;
            } else if (typeof poi === 'string') {
                const parts = poi.split(/[\s,]+/).map(p => parseFloat(p)).filter(n => Number.isFinite(n));
                if (parts.length >= 2) {
                    lon = parts[0];
                    lat = parts[1];
                    alt = parts.length >= 3 ? parts[2] : 0;
                }
            }

            if (Number.isFinite(lon) && Number.isFinite(lat)) {
                const pos = Cesium.Cartesian3.fromDegrees(lon, lat, Number.isFinite(alt) ? alt : 0);
                // 创建场景 POI 点（用于联动定位）
                createPoint(pos, agentId + 'poiPoint', true);
                // 创建隐形实体参与回退定位
                const id = agentId + 'poiPointEntity';
                const exists = window.$viewer?.entities?.getById?.(id);
                if (!exists) {
                    window.$viewer.entities.add({ id, position: pos, point: { pixelSize: 0, show: false } });
                }
                if (!flyToPos) flyToPos = pos;
                continue;
            }
            console.warn('initLoadSence: 缺少geometry/coordinates且无有效poiPoint，跳过该POI', iterator);
            continue;
        }

        // 处理 GeoJSON 几何
        if (geometry.type === 'Polygon' || geometry.type === 'MultiPolygon') {
            const ring = geometry.type === 'Polygon'
                ? (Array.isArray(coordinates[0]) ? coordinates[0] : null)
                : (Array.isArray(coordinates[0]?.[0]) ? coordinates[0][0] : null);

            if (Array.isArray(ring) && Array.isArray(ring[0]) && ring[0].length >= 2) {
                // 绘制面实体（Entity），便于兜底清理
                try {
                    window.$viewer?.entities?.add({
                        id: agentId + 'polygonEntity',
                        name: 'agentKeyModel',
                        polygon: {
                            hierarchy: Cesium.Cartesian3.fromDegreesArray(ring.flat()),
                            material: Cesium.Color.RED.withAlpha(0.5)
                        }
                    });
                } catch (e) {}

                // 顶点点集（用于编辑和删除时的清理）
                ring.forEach((vertex, index) => {
                    if (Array.isArray(vertex) && vertex.length >= 2) {
                        const pos = Cesium.Cartesian3.fromDegrees(vertex[0], vertex[1], vertex.length >= 3 ? Number(vertex[2]) : 0);
                        createPoint(pos, agentId + 'polygonPoint' + index, true);
                    }
                });

                // 使用第一个顶点作为 POI 回退，确保联动定位可用
                const first = ring[0];
                if (Array.isArray(first) && first.length >= 2) {
                    const lon = Number(first[0]);
                    const lat = Number(first[1]);
                    const alt = first.length >= 3 ? Number(first[2]) : 0;
                    const pos = Cesium.Cartesian3.fromDegrees(lon, lat, Number.isFinite(alt) ? alt : 0);
                    const id = agentId + 'poiPointEntity';
                    const exists = window.$viewer?.entities?.getById?.(id);
                    if (!exists) {
                        window.$viewer.entities.add({ id, position: pos, point: { pixelSize: 0, show: false } });
                    }
                    if (!flyToPos) flyToPos = Cesium.Cartesian3.fromDegrees(lon, lat, 10000);
                }
            } else {
                console.warn('initLoadSence: Polygon/MultiPolygon坐标格式无效，跳过');
            }
        } else if (geometry.type === 'Point' && Array.isArray(coordinates) && coordinates.length >= 2) {
            const lon = typeof coordinates[0] === 'string' ? parseFloat(coordinates[0]) : coordinates[0];
            const lat = typeof coordinates[1] === 'string' ? parseFloat(coordinates[1]) : coordinates[1];
            const _altRaw = coordinates.length >= 3 ? coordinates[2] : 0;
            const alt = typeof _altRaw === 'string' ? parseFloat(_altRaw) : (typeof _altRaw === 'number' ? _altRaw : 0);
            if (Number.isFinite(lon) && Number.isFinite(lat)) {
                const pos = Cesium.Cartesian3.fromDegrees(lon, lat, Number.isFinite(alt) ? alt : 0);
                createPoint(pos, agentId + 'poiPoint', true);
                const id = agentId + 'poiPointEntity';
                const exists = window.$viewer?.entities?.getById?.(id);
                if (!exists) {
                    window.$viewer.entities.add({ id, position: pos, point: { pixelSize: 0, show: false } });
                }
                if (!flyToPos) flyToPos = pos;
            } else {
                console.warn('initLoadSence: Point坐标无法解析为数字', coordinates);
            }
        } else {
            console.warn('initLoadSence: 未支持的几何类型或坐标格式', geometry.type);
        }
    }

    // 飞到首个有效坐标
    if (flyToPos) {
        window.$viewer.camera.flyTo({
            destination: flyToPos,
            orientation: {
                heading: Cesium.Math.toRadians(0.0),
                pitch: Cesium.Math.toRadians(-90.0),
                roll: 0.0
            },
            duration: 1
        });
    } else {
        console.warn('initLoadSence: 未找到用于飞行的坐标');
    }
};

// 保存想定（用于把运行样式加入想定）
const saveSys = async (data) => {
    await saveSysOfSysStep(data).then(res => {
        if (res.code !== 200) {
            message.error(res.messgae)
        }
    }).catch(err => {
        console.error('保存想定失败:', err);
        message.error('保存想定失败');
    });
};

// 保存运行样式（场景）
const saveAgentPatternSence = (agentId, agentKey) => {
    return new Promise((resolve, reject) => {
        saveAgentPattern({
            patternAgents: [
                {
                    agentEntityId: 'string',
                    agentIcon: 'string',
                    agentId: agentId,
                    agentInstId: 'string',
                    agentKey: agentKey,
                    agentLabel: 'string',
                    agentNote: 'string',
                    asmOffsets: {
                        offsetpitch0: 0,
                        offsetroll0: 0,
                        offsetx0: 0,
                        offsety0: 0,
                        offsetyaw0: 0,
                        offsetz0: 0
                    },
                    asmParentPath: 'string',
                    azimuth: 0,
                    clusterCodes: [],
                    speed0: 0,
                    waypoints: []
                }
            ],
            inputSimInfo: []
        }).then(res => {
            if (res.code === 200) {
                message.success('运行样式已保存');
                resolve(res.data);
            } else {
                reject(new Error('保存运行样式失败'));
            }
        }).catch(error => {
            reject(error);
        });
    });
};

// 将保存的运行样式追加到当前打开的想定
const getInsRunStyleList = (patternSig, agentId) => {
    const openScenarioKey = props.openScenarios || route.query.simulationSig;
    if (!openScenarioKey) {
        message.error('未检测到打开的想定，无法添加运行样式');
        return;
    }
    getSimulationById({
        key: openScenarioKey
    }).then(res => {
        if (res.code == 200) {
            let data = res.data;
            getAgentPatternById({ id: patternSig }).then(resA => {
                if (resA.code == 200) {
                    if (data.runningPatterns) {
                        data.runningPatterns.push({
                            patternAgentUpdates: [],
                            patternSigRef: patternSig
                        });
                    } else {
                        data.runningPatterns = [];
                        data.runningPatterns.push({
                            patternAgentUpdates: [],
                            patternSigRef: patternSig
                        });
                    }
                    for (const item of resA.data.patternAgents) {
                        for (const i of data.runningPatterns) {
                            if (i.patternSigRef == resA.data.patternSig) {
                                i.patternAgentUpdates.push({
                                    patternAgentAzimuth: 0,
                                    patternAgentInstId: item.agentId,
                                    patternAgentInstWaypoints: []
                                });
                                break;
                            }
                        }
                    }
                    saveSys(data);
                }
            });
        }
    }).catch(err => {
        console.error('获取想定详情失败:', err);
    });
};

// 处理单个实例的添加
const processSingleInstance = async (record, position) => {
    if (!record || !position) return false;

    if (record.agentType === 'Scene') {
        try {
            const resAgent = await getAgentByAgentId({ agentId: record.agentId });
            if (resAgent.code === 200 && resAgent.data) {
                // 先保存运行样式并追加到想定
                const agentKeyCandidate = resAgent.data.agentKey || record.agentKey;
                if (agentKeyCandidate) {
                    try {
                        const patternSig = await saveAgentPatternSence(record.agentId, agentKeyCandidate);
                        getInsRunStyleList(patternSig, record.agentId);
                    } catch (err) {
                        console.warn('保存运行样式失败，继续加载场景:', err);
                    }
                }

                // 加载场景实体
                initLoadSence(resAgent.data, record.agentId);

                record.draggable = false;
                scenarioInstance.value.push(record);

                store.commit('SET_initInstance', { key: record.agentId, value: record });
                
                // 延迟触发实例树更新，确保后端数据已完全同步
                setTimeout(() => {
                    let num = store.getters.getUpdateInstanceTree;
                    store.commit('SET_updateInstanceTree', ++num);
                    
                    emit('instanceAdded', {
                        agentId: record.agentId,
                        simulationSig: route.query.simulationSig
                    });
                }, 300);

                return true;
            } else {
                message.error('加载场景实体数据失败');
                return false;
            }
        } catch (e) {
            console.error('加载场景实体失败:', e);
            message.error('加载场景实体失败');
            return false;
        }
    }
    
    // 获取子实例列表
    let childInstances = [];
    try {
        const res = await getAgentInstByParentId({
            agentParentId: record.agentId
        });

        if (res.code === 200) {
            childInstances = res.data;
            // 获取模型相关信息
            // const DEFAULT_COLOR = '#ffffff';
            // const modelColor = record.agentCamp
            //     ? CampList.get(record.agentCamp) || { campColor: DEFAULT_COLOR }
            //     : { campColor: DEFAULT_COLOR };

            // 为每个子实例创建模型
            for (const childInstance of childInstances) {
                // let childModelUrl = getModelUrlFormodelUrlSlim(childInstance.modelUrlSlim);
                // if(!childModelUrl) {
                //     if(childInstance.model.dimModelUrls && childInstance.model.dimModelUrls.length > 0) {
                //         childModelUrl = childInstance.model.dimModelUrls[0].url
                //     }else {
                //         childModelUrl = 'public/img/agent/arrow.glb'
                //     }
                // }
                // await createAgent(childInstance.agentId, childModelUrl, position, modelColor);
                store.commit('SET_initInstance', { key: childInstance.agentId, value: childInstance });

                // 标记子实例为不可拖拽
                childInstance.draggable = false;
            }
        }
    } catch (error) {
        console.error('获取子实例失败:', error);
    }

    // 计算路径偏移
    let adjustedWaypoints = null;
    // 如果有路径点数据，则计算偏移后的路径
    if (record.waypoints && record.waypoints.length > 0 &&
        record.waypoints[0].wps && record.waypoints[0].wps.length > 0) {

        // 计算原始起点和新位置之间的偏移量
        const originalFirstPoint = record.waypoints[0].wps[0].wpsCore;
        if (originalFirstPoint && originalFirstPoint.length >= 2) {
            // 获取原始起点的经纬度
            const originalLon = originalFirstPoint[0];
            const originalLat = originalFirstPoint[1];

            // 获取新位置的经纬度
            const cartographic = Cesium.Cartographic.fromCartesian(position);
            const newLon = Cesium.Math.toDegrees(cartographic.longitude);
            const newLat = Cesium.Math.toDegrees(cartographic.latitude);

            // 计算偏移量
            lonOffset.value = newLon - originalLon;
            latOffset.value = newLat - originalLat;

            // 创建偏移后的路径点数据（深拷贝原始路径）
            adjustedWaypoints = JSON.parse(JSON.stringify(record.waypoints));

            // 遍历所有路径点并应用偏移
            for (let i = 0; i < adjustedWaypoints[0].wps.length; i++) {
                const wp = adjustedWaypoints[0].wps[i];
                if (wp.wpsCore && wp.wpsCore.length >= 2) {
                    wp.wpsCore[0] += lonOffset.value; // 经度偏移
                    wp.wpsCore[1] += latOffset.value; // 纬度偏移
                    // 高度保持不变
                }
            }
        }
    }

    // 如果是装备实例，则调用后端API创建运行样式
    if (record.agentType === 'Instagent') {
        // 调用后端API保存实例，使用偏移后的路径
        try {
            const res = await setAgentIdWithWps({
                agentId: record.agentId,
                simulationSig: route.query.simulationSig,
                latOffset: latOffset.value,
                lonOffset: lonOffset.value,
                patternWayPoint: adjustedWaypoints ? adjustedWaypoints[0] : (record.waypoints ? record.waypoints[0] : null)
            });

            if (res.code !== 200) {
                message.error(res.message);
                return false;
            } else {
                message.success('实例添加成功');
            }
        } catch (error) {
            console.error('保存实例路径失败:', error);
            return false;
        }
    }

    // 获取模型相关信息
    let lineTypeList = store.getters.getLineTypesShowList;
    let isShow = lineTypeList.find(item => item === '10') ? true : false;
    const DEFAULT_COLOR = '#ffffff';
    const modelColor = record.agentCamp
        ? CampList.get(record.agentCamp) || { campColor: DEFAULT_COLOR }
        : { campColor: DEFAULT_COLOR };

    let modelUrl = getModelUrlFormodelUrlSlim(record.modelUrlSlim); // 获取到的该实例的模型url
    if(!modelUrl) {
        if(record.model.dimModelUrls && record.model.dimModelUrls.length > 0) {
            modelUrl = record.model.dimModelUrls[0].url
        }else {
            modelUrl = 'public/img/agent/arrow.glb'
        }
    }
    // 创建模型
    let model = await createAgent(record.agentId, modelUrl, position, modelColor);
    if (!model) {
        message.error('模型添加失败！');
        return false;
    }

    // 创建初始路径点
    createPoint(position, record.agentId + 'linePointEntity' + '0', isShow);
    let imgUrl = await getModelUrlForIconUrl(record.modelUrlSlim);
    if(!imgUrl) {
        if(record.model.mapIconUrl) {
            imgUrl = record.model.mapIconUrl.url
        }
    }
    let isShowIcon = false
    if(store.getters.getshowMJBIcon === '0') {
        isShowIcon = false
    }else{
        isShowIcon = true
    }
    // 创建军牌
    // 使用简易标牌创建功能 - 图标根据isShowIcon显示，文字默认隐藏
    createSimpleInstanceLabel(
      record,
      position,
      record.agentId + 'dialogPosition',
      imgUrl,
      isShowIcon, // 图标根据设置显示
      false // 文字标牌默认隐藏
    );
    // if (createSimpleLabelResult) {
    //   // 存储标牌信息，用于后续控制显示
    //   labelDisplayMap.set(record.agentId, {
    //     labelId: record.agentId + 'dialogPosition',
    //     isShowIcon: isShowIcon,
    //     textVisible: false // 文字是否显示
    //   });
    // }
    // 如果有路径点数据，则创建路径线
    if (record.waypoints && record.waypoints.length > 0 && record.waypoints[0].wps && record.waypoints[0].wps.length > 0) {

        // 计算原始起点和新位置之间的偏移量
        const originalFirstPoint = record.waypoints[0].wps[0].wpsCore;
        if (originalFirstPoint && originalFirstPoint.length >= 2) {
            // 获取原始起点的经纬度
            const originalLon = originalFirstPoint[0];
            const originalLat = originalFirstPoint[1];

            // 获取新位置的经纬度
            const cartographic = Cesium.Cartographic.fromCartesian(position);
            const newLon = Cesium.Math.toDegrees(cartographic.longitude);
            const newLat = Cesium.Math.toDegrees(cartographic.latitude);

            // 计算偏移量
            const lonOffset = newLon - originalLon;
            const latOffset = newLat - originalLat;

            // 创建偏移后的路径点数组
            const pathPositions = [];

            // 遍历所有路径点并应用偏移
            for (let i = 0; i < record.waypoints[0].wps.length; i++) {
                const wp = record.waypoints[0].wps[i];
                if (wp.wpsCore && wp.wpsCore.length >= 3) {
                    const adjustedLon = wp.wpsCore[0] + lonOffset;
                    const adjustedLat = wp.wpsCore[1] + latOffset;
                    const height = wp.wpsCore[2]; // 保持原始高度

                    // 创建调整后的位置
                    const adjustedPosition = Cesium.Cartesian3.fromDegrees(adjustedLon, adjustedLat, height);

                    // 添加到路径点数组
                    pathPositions.push(adjustedPosition);

                    // 为每个路径点创建点标记（除了第一个点，因为已经在前面创建过了）
                    if (i > 0) {
                        // 为每个路径点创建唯一的ID
                        const pointId = `${record.agentId}linePointEntity${i}`;
                        createPoint(adjustedPosition, pointId, isShow);
                    }
                }
            }
            // 如果有有效的路径点，创建路径线
            if (pathPositions.length > 1) {
                try {
                    // 使用createPrimitiveLine创建路径线，使用固定的深蓝色
                    createPrimitiveLine(record.agentId + 'lineEntity', pathPositions, Cesium.Color.fromCssColorString('#0033A0'), true);
                } catch (error) {
                    console.error('创建路径线失败:', error);
                }
            }
        }
    }

    // 更新实例状态为已添加
    record.draggable = false;

    // 更新已添加实例列表
    scenarioInstance.value.push(record);

    // 将子实例也添加到已添加实例列表中
    for (const childInstance of childInstances) {
        if (!scenarioInstance.value.some(instance => instance.agentId === childInstance.agentId)) {
            scenarioInstance.value.push(childInstance);
        }
    }

    // 更新表格中的子实例状态
    updateChildInstancesStatus(childInstances);

    // 更新store
    store.commit('SET_initInstance', { key: record.agentId, value: record });
    let num = store.getters.getUpdateInstanceTree;
    store.commit('SET_updateInstanceTree', ++num);

    // 通知父组件有实例被添加，需要更新patternDataDetails
    emit('instanceAdded', {
        agentId: record.agentId,
        simulationSig: route.query.simulationSig
    });

    return true;
}

// 更新子实例的状态
const updateChildInstancesStatus = (childInstances) => {
    if (!childInstances || childInstances.length === 0) return;

    // 更新表格中的子实例状态
    tableData.value = tableData.value.map(item => {
        // 检查当前项是否是子实例
        const isChild = childInstances.some(child => child.agentId === item.agentId);
        if (isChild) {
            return { ...item, draggable: false };
        }
        return item;
    });

    // 同时更新selectedItemsData中的状态
    selectedItemsData.value = selectedItemsData.value.map(item => {
        const isChild = childInstances.some(child => child.agentId === item.agentId);
        if (isChild) {
            return { ...item, draggable: false };
        }
        return item;
    });

    // 刷新拖拽功能
    setTimeout(() => {
        refreshDragDrop();
    }, 100);
}

const getDropPosition = (event, record) => {
    // 获取视图器
    const viewer = window.$viewer;
    if (!viewer) {
        message.error('地图视图未初始化！');
        return null;
    }

    // 检查是否拖拽到地图容器内
    const cesiumContainer = viewer.container;
    const rect = cesiumContainer.getBoundingClientRect();

    // 检查鼠标是否在地图容器内
    if (
        event.clientX < rect.left ||
        event.clientX > rect.right ||
        event.clientY < rect.top ||
        event.clientY > rect.bottom
    ) {
        // 鼠标不在地图容器内，不执行操作
        return null;
    }

    // 计算鼠标在Cesium容器内的相对坐标
    const windowPosition = new Cesium.Cartesian2(
        event.clientX - rect.left,
        event.clientY - rect.top
    );

    // 从屏幕坐标拾取地球表面的点
    const pickRay = viewer.camera.getPickRay(windowPosition);
    if (!pickRay) {
        return null;
    }

    const pickedPosition = viewer.scene.globe.pick(pickRay, viewer.scene);

    // 如果没有拾取到点，则使用默认高度
    let position;
    if (!pickedPosition) {
        // 将屏幕坐标转换为地球表面的点（使用默认高度）
        const ellipsoid = viewer.scene.globe.ellipsoid;
        position = viewer.camera.pickEllipsoid(windowPosition, ellipsoid);

        if (!position) {
            // 无法确定放置位置
            return null;
        }
    } else {
        position = pickedPosition;
    }

    // 获取经纬度坐标
    const cartographic = Cesium.Cartographic.fromCartesian(position);
    const longitude = Cesium.Math.toDegrees(cartographic.longitude);
    const latitude = Cesium.Math.toDegrees(cartographic.latitude);

    // 检查经纬度是否有效
    if (isNaN(longitude) || isNaN(latitude) ||
        longitude < -180 || longitude > 180 ||
        latitude < -90 || latitude > 90) {
        return null;
    }

    // 对于单个实例拖拽，使用实例的路径点高度
    // 对于批量拖拽，我们将在handleDropInMap中为每个实例单独设置高度
    let height = 0;
    if (record.waypoints && record.waypoints.length > 0 &&
        record.waypoints[0].wps && record.waypoints[0].wps.length > 0 &&
        record.waypoints[0].wps[0].wpsCore && record.waypoints[0].wps[0].wpsCore.length > 2) {
        height = record.waypoints[0].wps[0].wpsCore[2];
    }

    // 创建新的位置，使用拾取的经纬度和实例的高度
    return Cesium.Cartesian3.fromDegrees(longitude, latitude, height);
}
let CampList = new Map()
const getCampList = async () => {
    getCampByUser().then(res => {
        if (res.code === 200) {
            res.data.map(item => {
                if (!(item === null)) {
                    CampList.set(item.campSig, item)
                }
            })
        }
    })
}

//根据modelUrlSlim获取到modelUrl
const getModelUrlFormodelUrlSlim = (model) => {
    let modelSlim = modelUrlList.value.filter(item => {
        return item.sig === model;
    });
    if (modelSlim.length > 0) {
        return modelSlim[0].modelUrl
    } else {
        return null;
    }
}

let modelUrlList = ref([])
//获取到三维模型库的数据
const getModelUrlList = async () => {
    await selectAllModel({
        pageNum: 1,
        pageSize: 9999,
    }).then(async res => {
        if (res.code === 200) {
            modelUrlList.value = res.data.content
            for (const iterator of modelUrlList.value) {
                if (iterator.dimModelUrls && iterator.dimModelUrls.length > 0) { // 确保 dimModelUrls 存在且不是 null
                    for (const item of iterator.dimModelUrls) {
                        if (item.selected) {
                            iterator.modelUrl = item.url;
                            break; // 找到选中的 url 后可以跳出循环
                        }
                    }
                }
            }
            //把模型库的数据存储到vuex中
            store.commit('SET_modelUrlList', modelUrlList.value);
        }
    })
}

//获取到当前想定下的实例
const getTheScenarioInstance = async (type) => {
    await getInstanceBySId({
        key: route.query.simulationSig,
        campSig: store.getters.getUserCheckCampSig.campSig
    }).then(res => {
        if (res.code === 200) {
            scenarioInstance.value = res.data
            if(!type) {
                getInstanceTable()
            }else{
                // 判断实例是否可拖拽
                tableData.value.forEach(item => {
                    // 检查实例本身是否已添加到地图中
                    const isInstanceAdded = scenarioInstance.value.some(instance => instance.agentId === item.agentId);
                    // 检查实例是否是已添加实例的子实例
                    let isSubInstance = false;
                    // 遍历所有已添加的实例
                    for (const instance of scenarioInstance.value) {
                        // 检查已添加实例是否有子实例数组
                        if (instance.subAgentInstances && instance.subAgentInstances.length > 0) {
                            // 检查当前实例是否在子实例数组中
                            if (instance.subAgentInstances.some(subInstance => subInstance.agentId === item.agentId)) {
                                isSubInstance = true;
                            }
                        }
                    }
                    // 如果实例本身已添加或者是已添加实例的子实例，则设置为不可拖拽
                    if (isInstanceAdded || isSubInstance) {
                        item.draggable = false;

                        // 同时更新selectedItemsData中的状态
                        const index = selectedItemsData.value.findIndex(selected => selected.agentId === item.agentId);
                        if (index !== -1) {
                            selectedItemsData.value[index].draggable = false;
                        }
                    } else {
                        item.draggable = true;
                    }
                });
            }
        }
    })
}

//获取到实例列表
const getInstanceTable = async () => {
    load.value = true
    tableData.value = []
    await getAllInstance({
        campSig: store.getters.getUserCheckCampSig.campSig,
        pageNum: pageNum.value,
        pageSize: pageSize.value,
        findUserId: userFilter.value,
        agentInstName: searchValue.value,
        agentType: searchType.value
    }).then(res => {
        if (res.code === 200) {
            // 判断实例是否可拖拽
            res.data.content.forEach(item => {
                // 检查实例本身是否已添加到地图中
                const isInstanceAdded = scenarioInstance.value.some(instance => instance.agentId === item.agentId);
                // 检查实例是否是已添加实例的子实例
                let isSubInstance = false;
                // 遍历所有已添加的实例
                for (const instance of scenarioInstance.value) {
                    // 检查已添加实例是否有子实例数组
                    if (instance.subAgentInstances && instance.subAgentInstances.length > 0) {
                        // 检查当前实例是否在子实例数组中
                        if (instance.subAgentInstances.some(subInstance => subInstance.agentId === item.agentId)) {
                            isSubInstance = true;
                        }
                    }
                }

                // 如果实例本身已添加或者是已添加实例的子实例，则设置为不可拖拽
                if (isInstanceAdded || isSubInstance) {
                    item.draggable = false;

                    // 同时更新selectedItemsData中的状态
                    const index = selectedItemsData.value.findIndex(selected => selected.agentId === item.agentId);
                    if (index !== -1) {
                        selectedItemsData.value[index].draggable = false;
                    }
                } else {
                    item.draggable = true;
                }
            });

            tableData.value = res.data.content;
            for (const item of tableData.value) {
                item.thumbnailUrl = item.model.thumbnail.url || item.modelUrlSymbols[0]?.thumbnail;

                // 同步当前页面实例与已选中实例的状态
                if (selectedItems.value.includes(item.agentId)) {
                    const index = selectedItemsData.value.findIndex(selected => selected.agentId === item.agentId);
                    if (index !== -1) {
                        // 更新已选中实例的最新数据
                        selectedItemsData.value[index] = JSON.parse(JSON.stringify(item));
                    }
                }
            }
            total.value = res.data.totalElements;
        } else {
            message.error(res.message);
        }
        load.value = false;
    });
}

// 处理新增实例按钮点击
const handleAddInstanceList = () => {
    // 打开新建实例模态框
    const modal = document.getElementById('add_instance_modal');
    if (modal) {
        getAgentKey();
        modal.showModal();
    }
}

// 获取实体列表
const getAgentKey = () => {
    let sessionUserId = sessionStorage.getItem('userId')

    getAllAgent({
        pageNum: 1,
        pageSize: 99999,
        // campSig: store.getters.getUserCheckCampSig.campSig,
        campSig: '',
        findUserId: createFilterValue.value === '1' ? sessionUserId : ''
    }).then(res => {
        if (res.code === 200) {
            agentKeyList.value = res.data.content;
        } else {
            message.error(res.message);
        }
    }).catch(err => {
        console.error('获取实体列表失败:', err);
        message.error('获取实体列表失败');
    });
}

// 筛选条件改变时重新获取实体列表
const changeFilter = () => {
    getAgentKey();
}

// 新建实例
const insertInstg = (agentId) => {
    // 验证必填字段
    if (!agentId) {
        agentIdError.value = true;
        message.error('请选择实体');
        return;
    }

    agentIdError.value = false;
    openInsLoading.value = true;

    saveInst({
        agentKey: agentId,
    }).then(res => {
        if (res.code === 200) {
            message.success('实例新建成功');
            
            // 关闭模态框
            const modal = document.getElementById('add_instance_modal');
            if (modal) {
                modal.close();
            }
            
            // 重置表单
            agentIdData.value = '';
            agentIdError.value = false;
            
            // 刷新实例列表
            resetList();
            getInstanceTable();
            
        } else {
            message.error(res.message);
        }
    }).catch(err => {
        console.error('新建实例失败:', err);
        message.error('新建实例失败');
    }).finally(() => {
        openInsLoading.value = false;
    });
}

// 处理编辑实例按钮点击
const handleEditInstance = (record) => {
    // 设置当前编辑的实例数据
    currentEditInstance.value = { ...record };
    // 显示编辑弹窗
    const modal = document.getElementById('instance_edit_modal');
    if (modal) {
        modal.showModal();
    }
}

// 处理实例更新
const handleInstanceUpdate = async (updateInfo) => {
    console.log('实例更新:', updateInfo);
    if (!updateInfo?.data) return;
    
    const dataId = updateInfo.data.agentId || updateInfo.data.instanceId;
    
    // 根据更新类型处理
    switch (updateInfo.type) {
        case 'basic': {
            // 更新基本信息（先本地同步）
            const index = tableData.value.findIndex(item => (item.agentId || item.instanceId) === dataId);
            if (index !== -1) {
                tableData.value[index] = {
                    ...tableData.value[index],
                    ...updateInfo.data
                };
            }
            currentEditInstance.value = {
                ...currentEditInstance.value,
                ...updateInfo.data
            };
            break;
        }
        case 'doctrine':
            // 处理条令更新
            console.log('条令更新:', updateInfo.data);
            currentEditInstance.value = {
                ...currentEditInstance.value,
                doctrines: updateInfo.data
            };
            break;
        case 'dynamic':
            // 处理动力学更新
            console.log('动力学更新:', updateInfo.data);
            currentEditInstance.value = {
                ...currentEditInstance.value,
                ...updateInfo.data
            };
            break;
    }
    
    // 刷新表格数据，确保再次打开编辑弹窗是最新值
    await getTheScenarioInstance();
    await getInstanceTable();
}

// 处理关闭编辑弹窗
const handleCloseEdit = () => {
    const modal = document.getElementById('instance_edit_modal');
    if (modal) {
        modal.close();
    }
    
    // 重置当前编辑实例
    currentEditInstance.value = {};
}

// 在适当的位置添加containerHeight的监听
watch(() => props.containerHeight, (newHeight) => {
    if (newHeight > 0 && containerRef.value) {
        adjustContainerHeight(newHeight);
    }
}, { immediate: true });


// 监听实例删除事件，刷新当前页面数据
watch(() => store.getters.getExampleTreeDeleteData, async (newValue) => {
    if (newValue) {
        await getTheScenarioInstance();
        // 使用现有的筛选和分页参数重新获取数据
        getInstanceTable();
    }
}, { deep: true });

</script>

<style lang="scss">
.addInstanceList {
    width: 100%;
    height: 100%;
    overflow-x: hidden; /* 防止水平滚动 */
    position: relative; /* 确保定位正确 */
    display: flex;
    flex-direction: column;
}

.content-container {
    flex: 1;
    position: relative;
    overflow-x: hidden;
}

.addInstanceList .daisy-card {
    transition: all 0.3s ease;
    min-height: 176px; /* 确保最小高度 */
    max-height: 176px; /* 确保最大高度 */
    
    // 默认可拖拽卡片的光标样式
    &[draggable="true"] {
        cursor: grab !important;
        
        // 悬浮时的抓取光标
        &:hover:not(.not-draggable) {
            cursor: grab !important;
        }
        
        // 拖拽时的光标样式 - 使用更高优先级
        &:active,
        &.dragging {
            cursor: grabbing !important;
        }
    }
    
    // 确保可拖拽的卡片在不同状态下都有正确的光标
    &:not(.not-draggable) {
        cursor: grab !important;
        
        &:hover {
            cursor: grab !important;
        }
        
        // 拖拽状态
        &.dragging {
            cursor: grabbing !important;
        }
    }
    
    // 全局拖拽状态样式
    &.is-dragging {
        cursor: grabbing !important;
        opacity: 0.8;
        transform: rotate(5deg);
    }
    
    &:hover {
        transform: translateY(-5px);
        box-shadow: 0 8px 16px rgba(0, 0, 0, 0.2);
    }

    &.not-draggable {
        cursor: not-allowed !important;
        position: relative;
        opacity: 0.7;

        // 确保不可拖拽状态下的所有子元素都显示禁用光标
        * {
            cursor: not-allowed !important;
        }

        &::before {
            content: '';
            position: absolute;
            top: 0;
            left: 0;
            right: 0;
            bottom: 0;
            background: rgba(0, 0, 0, 0.1);
            z-index: 2;
            pointer-events: none;
            border-radius: inherit;
        }

        &::after {
            content: '已添加';
            position: absolute;
            top: 50%;
            left: 50%;
            transform: translate(-50%, -50%);
            background: rgba(0, 0, 0, 0.7);
            color: white;
            padding: 5px 10px;
            border-radius: 4px;
            font-size: 14px;
            z-index: 3;
            pointer-events: none;
        }
        
        // 禁用悬浮效果
        &:hover {
            transform: none;
            box-shadow: none;
        }
    }

    &.selected-card {
        border: 2px solid theme('colors.primary');
        box-shadow: 0 0 8px theme('colors.primary' / 50%);

        &::before {
            content: '';
            position: absolute;
            top: 8px;
            left: 8px;
            width: 20px;
            height: 20px;
            background-color: theme('colors.primary');
            border-radius: 50%;
            z-index: 3;
            display: flex;
            align-items: center;
            justify-content: center;
        }

        &::after {
            content: '✓';
            position: absolute;
            top: 8px;
            left: 8px;
            width: 20px;
            height: 20px;
            color: white;
            font-size: 12px;
            font-weight: bold;
            z-index: 4;
            display: flex;
            align-items: center;
            justify-content: center;
        }
    }
}

// 全局拖拽状态样式
.dragging-global {
    cursor: grabbing !important;
    
    * {
        cursor: grabbing !important;
    }
}

// 覆盖任何默认的拖拽光标样式
[draggable="true"] {
    cursor: grab !important;
    
    &:active {
        cursor: grabbing !important;
    }
}

// 拖拽时的全局光标覆盖
body.dragging-global,
body.dragging-global * {
    cursor: grabbing !important;
}

// 确保拖拽过程中不显示禁止图标
.addInstanceList [draggable="true"]:not(.not-draggable) {
    cursor: grab !important;
    
    &:hover {
        cursor: grab !important;
    }
    
    &:active,
    &.is-dragging {
        cursor: grabbing !important;
    }
}

// 强制覆盖所有可能的拖拽光标样式
* {
    &:drag,
    &:-webkit-drag,
    &:-moz-drag {
        cursor: grabbing !important;
    }
}

// 拖拽时隐藏默认的拖拽反馈
.is-dragging {
    cursor: grabbing !important;
    -webkit-user-drag: none !important;
    -moz-user-drag: none !important;
    user-drag: none !important;
}

// 全局拖拽时强制使用抓取光标
html.dragging-global,
html.dragging-global * {
    cursor: grabbing !important;
}

// 拖拽过程中的特殊处理
body.dragging-global {
    cursor: grabbing !important;
    
    // 覆盖所有子元素
    * {
        cursor: grabbing !important;
    }
    
    // 特别处理可能出现的其他光标状态
    *:hover,
    *:active,
    *:focus {
        cursor: grabbing !important;
    }
}

// 确保拖拽过程中即使有其他样式也使用抓取光标
[draggable="true"].is-dragging,
.dragging-global [draggable="true"],
.dragging-global * {
    cursor: grabbing !important;
}

/* 文本截断样式 */
.line-clamp-2 {
    display: -webkit-box;
    -webkit-line-clamp: 2;
    -webkit-box-orient: vertical;
    overflow: hidden;
}

.line-clamp-3 {
    display: -webkit-box;
    -webkit-line-clamp: 3;
    -webkit-box-orient: vertical;
    overflow: hidden;
    word-break: break-word;
    line-height: 1.4;
}

/* 确保卡片图片容器不被压缩 */
.addInstanceList .daisy-card figure {
    flex-shrink: 0;
}

/* 确保卡片内容区域可以正确处理文本溢出 */
.addInstanceList .daisy-card-body {
    min-width: 0;
    overflow: hidden;
}

/* 优化描述文字显示 */
.addInstanceList .line-clamp-2 {
    display: -webkit-box !important;
    -webkit-line-clamp: 2 !important;
    -webkit-box-orient: vertical !important;
    overflow: hidden !important;
    word-break: break-word;
    line-height: 1.4 !important;
    max-height: calc(1.4em * 2) !important; /* 确保最大高度为2行 */
    min-height: calc(1.4em * 1.5) !important; /* 确保最小高度 */
}

/* 优化卡片布局 */
.addInstanceList .daisy-card-side {
    display: flex;
    align-items: stretch;
}

/* 确保描述区域有足够空间 */
.addInstanceList .flex-1 {
    flex: 1 1 0% !important;
    min-height: 0 !important;
}

/* 优化卡片内容分布 */
.addInstanceList .daisy-card-body > div:first-child {
    flex: 1 1 0% !important;
    min-height: 60px !important;
    max-height: 85px !important;
}

/* 确保底部按钮区域有足够空间 */
.addInstanceList .daisy-card-body > div:last-child {
    flex-shrink: 0 !important;
    min-height: 75px !important;
}

/* 确保文本不会撑大容器 */
.addInstanceList .truncate {
    overflow: hidden;
    text-overflow: ellipsis;
    white-space: nowrap;
}

/* 确保模态框中的下拉框能够正确显示 */
#add_instance_modal .daisy-modal-box {
    overflow: visible !important;
}

/* 最高层级下拉框 - 确保超越所有模态框 */
.ant-select-dropdown,
:global(.ant-select-dropdown) {
    z-index: 2147483647 !important; /* 最大可能的z-index值 */
    position: fixed !important;
}

/* 高层级下拉框专用样式 */
:global(.high-z-index-dropdown) {
    z-index: 2147483647 !important;
    position: fixed !important;
}

/* 特别针对模态框内的下拉框 */
#add_instance_modal + .ant-select-dropdown,
.ant-select-dropdown[data-popper-placement] {
    z-index: 2147483647 !important;
    position: fixed !important;
}

/* 强制覆盖任何可能的z-index设置 */
body .ant-select-dropdown {
    z-index: 2147483647 !important;
    position: fixed !important;
}

/* 确保下拉框在原生dialog之上 */
dialog + .ant-select-dropdown,
dialog ~ .ant-select-dropdown {
    z-index: 2147483647 !important;
    position: fixed !important;
}

/* 模态框内下拉框的特殊样式 */
:global(.modal-select-dropdown) {
    z-index: 2147483647 !important;
    position: fixed !important;
    top: auto !important;
    left: auto !important;
}

/* 强制覆盖所有可能的层级设置 */
[class*="ant-select-dropdown"] {
    z-index: 2147483647 !important;
    position: fixed !important;
}
</style>
