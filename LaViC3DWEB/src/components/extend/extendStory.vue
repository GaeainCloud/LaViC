<template>
    <!-- 插件商店页面 -->
    <div class="extend-story min-h-screen bg-white dark:bg-gray-900 overflow-y-auto" style="height: 100vh;">
        <div class=" mx-auto px-8 py-6">
            <!-- <div class="mt-4 mb-6 flex items-center">
                <h1 class="text-2xl font-bold daisy-text-base-content">插件商店</h1>
            </div> -->
            <!-- 搜索和筛选区域 -->
            <div class="mb-4 mt-6">
                <div class="daisy-form-control w-full">
                    <div class="daisy-input-group text-center">
                        <input type="text" placeholder="搜索插件..." @input="handleSearchInput" class="daisy-input w-104" v-model="searchQuery" />
                    </div>
                </div>
                <div class="flex gap-2 justify-center mt-10" style="align-items: center;">
                    <span class="text-lg font-medium mr-2">筛选：</span>
                    <button 
                        class="daisy-btn" 
                        v-for="item in filterType"
                        :key="item.pluginType"
                        :class="{'daisy-btn-primary': selectedType === item.pluginType, 'daisy-btn-outline': selectedType !== item.pluginType}"
                        @click="changePluginType(item.pluginType)">
                        {{ item.name }}
                    </button>
                </div>
                <div v-if="selectedType === 'commprotocol'" class="flex gap-3 justify-center mt-4" style="align-items: center;">
                    <a-upload
                        accept=".json,application/json"
                        :showUploadList="false"
                        :beforeUpload="uploadDefinition"
                    >
                        <a-button type="primary" :loading="loadingDefinition">
                            上传数据包协议
                        </a-button>
                    </a-upload>
                    <a-upload
                        accept=".json,application/json"
                        :showUploadList="false"
                        :beforeUpload="uploadEngine"
                    >
                        <a-button type="primary" :loading="loadingEngine">
                            上传数据包协议引擎
                        </a-button>
                    </a-upload>
                </div>
            </div>

            <!-- 插件卡片列表区域 -->
            <div class="grid grid-cols-1 md:grid-cols-2 lg:grid-cols-3 xl:grid-cols-3 2xl:grid-cols-5 3xl:grid-cols-6 gap-6 mb-6">
                <div v-for="(plugin, index) in pluginsListData" :key="plugin?.id || `${selectedType}-${index}`" class="daisy-card daisy-card-compact shadow-md hover:shadow-xl transition-shadow w-full max-w-sm ">
                    <!-- 插件预览图 -->
                    <figure class="relative">
                        <img :src="plugin?.image || 'https://placehold.co/600x400'" alt="插件图片" class="w-full h-48 object-cover" />
                        <div class="absolute top-2 right-2">
                            <span class="px-2 py-1 rounded-lg text-xs font-medium daisy-badge daisy-badge-soft daisy-badge-primary">
                                <!-- 插件类型从filterType中比对pluginType -->
                                {{ filterType.find(item => item.pluginType === selectedType)?.name || '未知类型' }}
                            </span>
                        </div>
                    </figure>
                    <!-- 插件信息 -->
                    <div class="daisy-card-body p-4 pt-2">
                        <div class="flex justify-between items-center">
                            <!-- 设置插件名称超出显示... -->
                            <div class="text-lg font-medium" style="max-width: 75%; overflow: hidden; text-overflow: ellipsis; white-space: nowrap;" :title="(plugin?.pluginObjectSetting?.pluginNoteI18n || plugin?.pluginName || '未命名插件') + '(' + (plugin?.pluginName || '-') + ')'">{{ (plugin?.pluginObjectSetting?.pluginNoteI18n || plugin?.pluginName || '未命名插件') + '(' + (plugin?.pluginName || '-') + ')' }}</div>
                        </div>
                        
                        <div class="space-y-2 text-gray-500">
                            <div class="flex items-center text-sm daisy-text-neutral-content">
                                <i class="fas fa-user mr-2"></i> 
                                <span>来源：LaViC</span>
                            </div>
                        </div>
                        <!-- 描述 -->
                        <p class="text-sm daisy-text-neutral-content line-clamp-2 mt-2">{{ plugin?.pluginObjectSetting?.pluginDescription?.introduction || '暂无描述' }}</p>
                        <!-- 操作按钮 -->
                        <div class="daisy-card-actions mt-4 flex flex-wrap gap-1">
                            <div class="daisy-tooltip" data-tip="查看详情">
                                <button @click="navigateToPluginDetails(plugin)" class="daisy-btn daisy-btn-sm daisy-btn-outline">
                                    <i class="fas fa-eye"></i>
                                </button>
                            </div>
                            <div class="daisy-tooltip" data-tip="使用案例">
                                <button class="daisy-btn daisy-btn-sm daisy-btn-outline">
                                    <!-- 使用图标 -->
                                    <i class="fas fa-play"></i>
                                </button>
                            </div>
                        </div>
                    </div>
                </div>
            </div>
            <div class="mb-6">
                <DataPagination 
                v-model:current="pageNum" 
                v-model:pageSize="pageSize" 
                :total="total" 
                :pageSizeOptions="[10, 20, 30, 50]" 
                @change="changeTable"
                />
            </div>
            <!-- 没有找到结果时显示的内容 -->
            <div v-if="pluginsListData.length === 0" class="text-center py-12">
                <div class="text-6xl mb-4">
                    <i class="far fa-frown"></i>
                </div>
                <h3 class="text-xl font-semibold mb-2">没有找到匹配的插件</h3>
                <p class="text-gray-600 dark:text-gray-400">请尝试调整搜索条件或筛选类型</p>
            </div>
        </div>
    </div>
</template>

<script setup>
import { ref, watch, onMounted } from 'vue';
import { getPluginByType,getAllFrame } from '../../utils/cesium'
import { inputFrame, inputEngine } from '../../utils/api'
import { message } from 'ant-design-vue';
import DataPagination from '../Common/DataPagination.vue';
import { useRouter } from 'vue-router';

const router = useRouter();

// 主题和搜索状态
const darkMode = ref(false);
const searchQuery = ref('');
const selectedType = ref('dynamics');

// 节流函数
const throttle = (fn, delay) => {
  let timer = null;
  let lastTime = 0;
  
  return function (...args) {
    const now = Date.now();
    
    if (now - lastTime >= delay) {
      fn.apply(this, args);
      lastTime = now;
    } else {
      clearTimeout(timer);
      timer = setTimeout(() => {
        fn.apply(this, args);
        lastTime = now;
      }, delay);
    }
  };
};

// 插件类型
const filterType = ref([
    {
        name: '动力学',
        pluginType: 'dynamics'
    },
    {
        name: '通信协议栈',
        pluginType: 'commcluster'
    },
    {
        name: '通信协议',
        pluginType: 'commprotocol'
    },{
        name: '传感融合',
        pluginType: 'sensorfusionunit'
    },{
        name: '传播模型',
        pluginType: 'propagator'
    },{
        name: '特征模型',
        pluginType: 'cognitivecluster'
    },{
        name: '路径生成器',
        pluginType: 'pathplanner'
    },{
        name: '感知插件',
        pluginType: 'sensorcluster'
    },
    {
        name: '修饰器',
        pluginType: 'vardecorator'
    },{
        name: '跳频',
        pluginType: 'freqhopping'
    },{
        name: '增益图',
        pluginType: 'gaingraph'
    }
    
])

// 示例插件数据
const pluginsListData = ref([]);

// 切换插件类型
const changePluginType = (data) => {
    selectedType.value = data
    pageNum.value = 1
    loadPlugin()
}
let pageNum = ref(1)
let pageSize = ref(10);
let total = ref(0);
const loadingDefinition = ref(false);
const loadingEngine = ref(false);

const isJsonFile = (file) => {
    const fileName = file?.name?.toLowerCase() || '';
    const isJsonByName = fileName.endsWith('.json');
    const mimeType = file?.type || '';
    const isJsonByMime = mimeType === 'application/json' || mimeType === 'text/json';
    return isJsonByName || isJsonByMime;
};

//切换分页
const changeTable = (page) => {
  pageNum.value = page.page
  pageSize.value = page.pageSize
  loadPlugin()
}

const mapFrameToPluginCard = (item, index) => {
    const general = item?.general || {};
    const pluginName = general?.name || item?.name || `协议-${index + 1}`;
    const note = general?.note || item?.note || '';
    return {
        id: item?.id || `${pluginName}-${index}`,
        pluginName,
        pluginObjectSetting: {
            pluginNoteI18n: note || '通信协议',
            pluginDescription: {
                introduction: note || '暂无描述'
            }
        },
        protocolRawData: item
    };
};

//获取到插件列表
const loadPlugin = () => {
    if(selectedType.value !== 'commprotocol') {
        getPluginByType({
            pluginType: selectedType.value,
            pluginName: searchQuery.value,
            pageNum: pageNum.value,
            pageSize: pageSize.value
        }).then(res => {
            if(res.code === 200) {
                if(selectedType.value === 'dynamics') {
                    for(let i = 0; i < res.data.content.length; i++) {
                        res.data.content[i].image = '/img/dynamic.gif'
                    }
                }
                pluginsListData.value = res.data.content
                total.value = res.data.totalElements;
                
            } else {
                message.error(res.message)
            }
        }).catch(err => {
            console.error('加载插件数据失败:', err);
            message.error('加载插件数据失败，请稍后重试');
        })
    }else {
        getAllFrame({
            pageNum: pageNum.value,
            pageSize: pageSize.value
        }).then(res => {
            if(res.code === 200) {
                const sourceList = res?.data?.content || [];
                const keyword = searchQuery.value?.trim().toLowerCase();
                const mappedList = sourceList
                    .map((item, index) => mapFrameToPluginCard(item, index))
                    .filter(item => {
                        if(!keyword) {
                            return true;
                        }
                        const name = item?.pluginName?.toLowerCase() || '';
                        const note = item?.pluginObjectSetting?.pluginNoteI18n?.toLowerCase() || '';
                        return name.includes(keyword) || note.includes(keyword);
                    });
                pluginsListData.value = mappedList;
                total.value = keyword ? mappedList.length : (res?.data?.totalElements || mappedList.length);
            } else {
                message.error(res.message)
            }
        }).catch(err => {
            console.error('加载通信协议数据失败:', err);
            message.error('加载通信协议数据失败，请稍后重试');
            pluginsListData.value = [];
            total.value = 0;
        })
    }
}

const uploadDefinition = (file) => {
    if (!isJsonFile(file)) {
        message.error('仅支持上传 JSON 文件');
        return false;
    }
    loadingDefinition.value = true;
    message.info('正在上传请稍后！');
    inputFrame({ file }).then(res => {
        if (res.code === 200) {
            message.success('上传成功！');
            loadPlugin();
        } else {
            message.error(res.message || '上传失败');
        }
    }).catch(() => {
        message.error('上传失败');
    }).finally(() => {
        loadingDefinition.value = false;
    });
    return false;
};

const uploadEngine = (file) => {
    if (!isJsonFile(file)) {
        message.error('仅支持上传 JSON 文件');
        return false;
    }
    loadingEngine.value = true;
    message.info('正在上传请稍后！');
    inputEngine({ file }).then(res => {
        if (res.code === 200) {
            message.success('上传成功！');
            loadPlugin();
        } else {
            message.error(res.message || '上传失败');
        }
    }).catch(() => {
        message.error('上传失败');
    }).finally(() => {
        loadingEngine.value = false;
    });
    return false;
};

// 搜索插件的节流函数，300ms内只触发一次
const throttledSearch = throttle(loadPlugin, 300);

// 处理搜索输入
const handleSearchInput = () => {
  throttledSearch();
};

// 切换暗黑模式
const toggleDarkMode = () => {
    document.documentElement.setAttribute('data-theme', darkMode.value ? 'gaea-dark' : 'gaea');
    if (darkMode.value) {
        document.documentElement.classList.add('dark');
    } else {
        document.documentElement.classList.remove('dark');
    }
};

// 跳转到插件详情页面
const navigateToPluginDetails = (plugin) => {
    // 存储插件信息到本地存储或vuex/pinia，或通过路由参数传递
    localStorage.setItem('currentPlugin', JSON.stringify(plugin));
    // 跳转到详情页
    router.push({
        name: 'extendDetails',
        // 可以通过query或params传递简单参数
        query: { 
            id: plugin.id,
            type: selectedType.value,
            pluginName: plugin.pluginName
        }
    });
};

// 初始化时检测系统主题偏好
onMounted(() => {
    //加载插件数据
    loadPlugin(filterType.value.pluginType)
    if (window.matchMedia && window.matchMedia('(prefers-color-scheme: dark)').matches) {
        darkMode.value = true;
    }
    toggleDarkMode();
    // 设置初始主题
    document.documentElement.setAttribute('data-theme', darkMode.value ? 'gaea-dark' : 'gaea');
});

// 监听主题变更
watch(darkMode, () => {
    toggleDarkMode();
});
</script>

<style>
</style>
