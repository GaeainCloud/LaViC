<template>
    <div class="flex items-center gap-4 w-full">
        <socketRequest v-if="socketUrl" :socketUrl="socketUrl" />
        
        <!-- 返回按钮 -->
        <div class="flex-shrink-0">
            <button @click="handleGoBack" class="daisy-btn daisy-btn-circle daisy-btn-warning daisy-btn-sm" title="返回">
                <i class="fa-solid fa-arrow-left"></i>
            </button>
        </div>
        
        <!-- 播放/暂停按钮 -->
        <div class="flex-shrink-0">
            <button v-if="reviewStatus == 'Running'" @click="handlePause" class="daisy-btn daisy-btn-primary daisy-btn-sm" title="暂停回放">
                <i class="fas fa-pause"></i>
            </button>
            <button v-else @click="handleContinus" :disabled="isStartEnd" class="daisy-btn daisy-btn-primary daisy-btn-sm" title="播放回放">
                <i class="fas fa-play"></i>
            </button>
            <button  @click="handleStop" v-if="reviewStatus !== 'Unstart'" class="daisy-btn daisy-btn-error daisy-btn-sm ml-2" title="停止回放">
                <i class="fas fa-stop"></i>
            </button>
        </div>
        <!-- 进度条 -->
        <div class="flex-1">
            <input type="range" :min="reviewMin" :disabled="reviewStatus == 'Unstart'" :max="reviewMax" v-model="reviewPercent" @input="handleSliderChange" @change="handleSliderAfterChange" class="daisy-range daisy-range-primary daisy-range-sm w-full" />
        </div>
        <!-- 百分比显示 -->
        <div class="flex-shrink-0 min-w-[60px] text-center">
            <span class="font-medium">{{reviewPercent}}%</span>
        </div>
        
        <!-- 倍速选择 -->
        <div class="flex-shrink-0">
            <select @change="changeSpeed" v-model="reviewSpeedControl" :disabled="reviewStatus == 'Unstart'" class="daisy-select daisy-select-primary daisy-select-sm w-20">
                <option v-for="item in reviewSpeedList" :key="item.val" :value="item.val">
                    {{item.name}}
                </option>
            </select>
        </div>
    </div>
</template>

<script setup>
import { ref, onMounted,onUnmounted,defineEmits } from "vue";
import { useStore } from 'vuex';
import { message } from 'ant-design-vue';
import { startReview,getReviewStatus,resumeReviewer,pauseReviewer,stopReview,getSimReviewParamCtrl,getSimulationReviewRange,progressReviewCtrl } from '../utils/cesium.js'
import { useRoute, useRouter } from 'vue-router';
import socketRequest from '../views/socketRequest.vue';

const route = useRoute();
const router = useRouter();
const _store = useStore(); // 获取 Vuex store 实例，重命名避免linter错误
const emits = defineEmits(['clearCesiumEntities'])
const reviewMin = ref(0)
const reviewMax = ref(100)
const reviewSpeedControl = ref('1.0');
const reviewStatus = ref('Unstart');
let percentInterval
let socketUrl = ref('')
let isFinishingReview = false

const stopProgressPolling = () => {
    if (percentInterval) {
        clearInterval(percentInterval)
        percentInterval = undefined
    }
}

const startProgressPolling = () => {
    stopProgressPolling()
    simulationReviewRange()
    percentInterval = setInterval(simulationReviewRange, 3000)
}

onMounted(() => {
    reviewStatus.value = route.query.reviewerStatus || 'Unstart'
    if(reviewStatus.value !== 'Unstart') {
        getReviewIpInfo();
        
    }
})

onUnmounted(() => {
    stopProgressPolling();
})

let reviewSpeedList = ref([{
    val: '1.0',
    name: 'x1'
}, {
    val: '2.0',
    name: 'x2'
},
{
    val: '3.0',
    name: 'x3'
}
])
let reviewPercent = ref(0)
let isDragging = ref(false)

//获取回放IP信息
const getReviewIpInfo = () => {
    getReviewStatus({
        reviewId: route.query.reviewId
    }).then(async res => {
        if (res.code === 200) {
            if (!res.data || !res.data.length) {
                reviewStatus.value = 'Unstart'
                return
            }
            await updateWindowGaeaIp(res.data[0].ports)
            getReviewStatusAndSpeed();
            startProgressPolling();
        }
    })
}

//停止回放
const handleStop = () => {
    stopReview({
        recordSig: route.query.recordSig
    }).then(res => {
        if (res.code === 200) {
            message.success('停止成功！');
            reviewStatus.value = 'Unstart'
            reviewPercent.value = 0
            reviewSpeedControl.value = '1.0'
            socketUrl.value = ''
            stopProgressPolling();
            emits('clearCesiumEntities', { force: true, reason: 'review_stop_success' })
            router.push({
                path: '/situationPage',
                query: {
                    ...route.query,
                    reviewerStatus: 'Unstart'
                }
            })
        }
    })
}

// 自然播放结束时保留最后一帧，但立即释放后端动态运行组和端口。
const finishReview = async () => {
    if (isFinishingReview) {
        return
    }
    isFinishingReview = true
    stopProgressPolling()

    try {
        const res = await stopReview({
            recordSig: route.query.recordSig
        })
        if (res.code === 200) {
            reviewStatus.value = 'Unstart'
            socketUrl.value = ''
            await router.replace({
                path: '/situationPage',
                query: {
                    ...route.query,
                    reviewerStatus: 'Unstart'
                }
            })
            message.success('回放结束，运行资源已释放！')
        } else {
            message.warning('回放已结束，后台正在回收运行资源')
        }
    } catch (error) {
        console.error('回放结束资源释放失败:', error)
        message.warning('回放已结束，后台正在回收运行资源')
    } finally {
        isFinishingReview = false
    }
}

// 返回按钮处理
const handleGoBack = () => {
    // 检查是否从 DoEDetails 页面跳转过来
    const navigationSource = sessionStorage.getItem('reviewNavSource');
    console.log('handleGoBack - 检查导航来源:', navigationSource);
    
    if (navigationSource === 'doeDetails') {
        // 清除标记
        sessionStorage.removeItem('reviewNavSource');
        console.log('返回到 DoEDetails 页面');
        // 返回到 DoEDetails 页面
        router.push('/DoEDetails');
    } else {
        console.log('返回到默认页面 situationPage');
        // 默认返回到情况页面
        router.push('/situationPage');
    }
}

//获取回放进度
const simulationReviewRange = async () => {
  try {
    const res = await getSimulationReviewRange({
        recordSig: route.query.recordSig
    })
    if (res.code === 200) {
        const reviewData = typeof res.data === 'string' ? JSON.parse(res.data) : res.data
        const reviewMinTime = Number(reviewData.time_review_min)
        const reviewCurrentTime = Number(reviewData.time_review_cur)
        const reviewMaxTime = Number(reviewData.time_review_max)
        const totalDuration = reviewMaxTime - reviewMinTime
        if (!Number.isFinite(totalDuration) || totalDuration <= 0) {
            return
        }
        const reviewPercentValue = ((reviewCurrentTime - reviewMinTime) / totalDuration) * 100
        // 如果进度条没有拖动，则更新进度条
        if (!isDragging.value) {
            reviewPercent.value = Math.min(100, Math.max(0, Math.round(reviewPercentValue)))
        }
        if (reviewCurrentTime >= reviewMaxTime || reviewPercentValue >= 99.99) {
            reviewPercent.value = 100
            await finishReview()
        }
    }
  } catch (error) {
    console.error('获取回放进度失败:', error)
  }
}

//进度条拖动
const handleSliderAfterChange = () => {
    reviewChange(reviewPercent.value); // 调用接口更新进度
};

//进度条拖动
const reviewChange = async (data) => {
  await progressReviewCtrl({
    "ctrltype": "processjumpctrl",
    "ctrlparam": String(data / 100),
    "recordSig": route.query.recordSig
  }).then(res => {
    if(res.code === 200) {
        isDragging.value = false
    }
  })
}

//获取回放状态及倍速
const getReviewStatusAndSpeed = () => {
    getSimReviewParamCtrl({
        recordSig: route.query.recordSig
    }).then(res => {
        if (res.code === 200) {
            if(res.data.review_status === 'start') {
                reviewStatus.value = 'resume'
            }else{
                reviewStatus.value = res.data.review_status
            }
            if(res.data.review_speed === 0) {
                reviewSpeedControl.value = '1.0';
            }else{
                reviewSpeedControl.value = (res.data.review_speed.toFixed(1)).toString();
            }
        }else{
            reviewStatus.value = 'Unstart'
            message.error('获取回放状态失败')
        }
    })
}

const handleSliderChange = () => {
    isDragging.value = true;
};

//调用暂停回放接口
const handlePause = () => {
    pauseReviewer({
        recordSig: route.query.recordSig
    }).then(res => {
        if (res.code === 200) {
            reviewStatus.value = 'pause'
            message.success('暂停成功！');
            clearInterval(percentInterval);
            router.push({
                path: '/situationPage',
                query: {
                    ...route.query,
                    reviewerStatus: 'pause'
                }
            })
        }
    })
}
let isStartEnd = ref(false)
//调用继续播放回放接口
const handleContinus = async () => {
    if(reviewStatus.value === 'Unstart') {
        isStartEnd.value = true
        message.info('正在启动，请稍后...');
        try {
            //启动回放接口
            const res = await startReview({
                "recordSig": route.query.recordSig
            });
            if(res.code === 200) {
                reviewStatus.value = 'Running'
                await updateWindowGaeaIp(res.data.ports)
                router.push({
                    path: '/situationPage',
                    query: {
                        ...route.query,
                        reviewerStatus: 'Running'
                    }
                })
                startProgressPolling();
                message.success('启动成功！')
            }else {
                message.error(res.message || res.data || '启动回放失败');
            }
        } catch (error) {
            console.error('启动回放失败:', error)
            message.error('启动回放失败，请检查 core 服务状态');
        } finally {
            isStartEnd.value = false
        }
    }else {
        //继续回放
        resumeReviewer({
            recordSig: route.query.recordSig
        }).then(res => {
            if (res.code === 200) {
                reviewStatus.value = 'Running'
                startProgressPolling();
                router.push({
                    path: '/situationPage',
                    query: {
                        ...route.query,
                        reviewerStatus: 'Running'
                    }
                })
            }
        })
    }
}

//更新gaeactor相关的IP和端口
const updateWindowGaeaIp = async (ports) => {
    let httpUrl = 'http://'
    let wsUrl = 'ws://'
    if(window.isHttps) {
        httpUrl = 'https://'
        wsUrl = 'wss://'
    }
    for (const iterator of ports) {
        switch (iterator.name) {
            case 'gaeactor_hub_http_port':
                window.GaeaUrl = httpUrl + iterator.hostIP + ':' + iterator.hostPort + '/'
                break;
            case 'gaeactor_hub_manager_http_port':
                window.Gaea88Url = httpUrl + iterator.hostIP + ':' + iterator.hostPort + '/'
                break;
            case 'gaeactor_hub_manager_websocket_port':
                // window.GaeaFKFD = wsUrl + iterator.hostIP + ':' + iterator.hostPort + '/'
                window.GaeaFKFD = "ws://" + window.wsUrl + 'api/v1/lavic-core/log/' + route.query.recordSig
                break;
            case "review":
                 window.Gaea71 = "ws://" + window.wsUrl + 'api/v1/lavic-core/review/' + route.query.recordSig
                break;
            default:
                break;
        }
    }
    
    socketUrl.value = window.Gaea71
}

//倍速调整
const changeSpeed = async () => {
    let data = {
        "ctrltype": "prgctrl",
        "ctrlparam": reviewSpeedControl.value,
        "simid": route.query.simulationSig,
        "recordSig": route.query.recordSig
    }
    let res;
    res = await progressReviewCtrl(data);
    if (res.code === 200) {
        message.success('设置' + reviewSpeedControl.value + '倍成功')
    }
}

</script>

<style scoped>

/* 确保图标居中 */
.btn-circle {
    display: flex;
    align-items: center;
    justify-content: center;
}

.btn-circle i {
    font-size: 14px;
}

/* 选择框样式优化 */
.select-sm {
    font-size: 12px;
    padding: 4px 8px;
}
</style>
