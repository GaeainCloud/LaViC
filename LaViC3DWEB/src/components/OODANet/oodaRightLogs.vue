<template>
    <a-config-provider :theme="{ token: {
        colorPrimary: '#1f1f1f',
    }}">
        <a-drawer :width="500" title="日志" placement="right" :closable="false" :mask="false" :open="open" @close="onClose">
            <!-- <template #extra>
                <a-button style="margin-right: 8px" @click="onClose">Cancel</a-button>
                <a-button type="primary" @click="onClose">Submit</a-button>
            </template> -->
            <div class="logsDrawClass">
                <p v-for="item in logsList" :key="item.identity"> <span>{{ item.simTime.toFixed(2) + '秒：' }}</span> <a-button @click="clickToPosition(item.start)" type="link">{{  item.startName }}</a-button> <span> {{ item.actions }}</span> <a-button @click="clickToPosition(item.end)" type="link">{{ item.endName }}</a-button></p>
            </div>
        </a-drawer>
    </a-config-provider>
</template>

<script setup>
import { ref, onMounted, nextTick, onUnmounted, defineProps, toRefs, watch} from 'vue';

let open = ref(true);
const props = defineProps({
    showMapDataN: {
        type: Array
    },
    showMapDataR: {
        type: Array
    },
    mapBox: {
        type: Object
    },
    deckgl: {
        type: Object
    }
})
let showMapDataN = toRefs(props).showMapDataN;
let showMapDataR = toRefs(props).showMapDataR;
let mapBox = toRefs(props).mapBox;
let deckgl = toRefs(props).deckgl;
let logsList = ref([]);
let logsPrint = ref('');

watch(showMapDataR, (val) => {
    //logsList如果为空则直接赋值为val，否则将val中的数据与logsList中的数据进行比较，如果有不同则添加到logsList中
    if(logsList.value.length == 0) {
        logsList.value = val;
        //然后循环logsList中的数据，使用start和end这两个id去showMapDataN中比对showMapDataN的identity，如果相同则将这个数据的start和end的name取出来，然后拼接成字符串
        logsList.value.forEach((item) => {
            //同时需要判断item.type，如果为o1_senseby则logsPrint.value为item.startName + actions + item.endName + ' '
            item.actions = getTypeIngo(item);
            // logsPrint.value += item.startName + actions + item.endName + '，';
        })
    }else{
        val.forEach((item) => {
            let flag = false;
            logsList.value.forEach((item2) => {
                if(item2.identity == item.identity) {
                    flag = true;
                }
            })
            if(!flag) {
                //向logsList中添加数据时，要使用这个item的数据去getTypeIngo中比对，然后将这个item的start和end的name取出来，然后拼接成字符串
                item.actions = getTypeIngo(item);
                // logsPrint.value += item.startName + actions + item.endName + '，';
                logsList.value.push(item);
            }
        })
    }
}, {deep: true})

//点击实体名称，将地图定位到该实体
const clickToPosition = (id) => {
    //去showMapDataN.value中找到这个id对应的数据，然后将这个数据的坐标取出来，然后将地图定位到这个坐标
    showMapDataN.value.forEach((item) => {
        if(item.identity == id) {
            mapBox.value.flyTo({
                center: [item.properties.lon, item.properties.lat],
                zoom: 12, // 设置 Mapbox 的目标缩放级别
                essential: true // 这个选项是为了平滑过渡
            });
            deckgl.value.setProps({
                initialViewState: {
                    ...deckgl.value.props.initialViewState,
                    longitude: item.properties.lon,
                    latitude: item.properties.lat,
                    zoom: 12, // 确保 DeckGL 的缩放级别与 Mapbox 一致
                }
            })
        }
    })
}

const getTypeIngo = (item) => {
    showMapDataN.value.forEach((item2) => {
        if(item2.identity == item.start) {
            item.startName = item2.properties.name;
        }
        if(item2.identity == item.end) {
            item.endName = item2.properties.name;
        }
    })
    switch (item.type) {
        case 'o1_senseby':
            return '感知到了';
        case 'o1_sampledby':
            return '分析得到';
        case 'o2_commstacktargeting':
            return '通过通信协议栈发送目标信息至';
        case 'o2_iffrequest':
            return '发送敌我识别请求到';
        case 'o2_iffreponse':
            return '返回敌我识别响应到';
        case 'o2_iffgeneral':
            return '通过其他非通信方式标定到';
        case 'd_handletarget':
            return '将目标分配给';
        case 'a_lifeend':
            return '生命周期结束';
        case 'a_explode':
            return '爆炸了';
        case 'a_launch':
            return '发射了';
        case 'a_intercept':
            return '拦截了';
        case 'a_suppress':
            return '压制了';
        case 'a_interfere':
            return '干扰了';
    }
}

</script>

<style lang="scss">
.ant-drawer .ant-drawer-content{
    background-color: #1f1f1f;
    color: white;
}
.ant-drawer .ant-drawer-title{
    color: white;
}
* {
    -webkit-user-select: none;
    /* Safari */
    -moz-user-select: none;
    /* Firefox */
    -ms-user-select: none;
    /* IE/Edge */
    user-select: none;
    /* 标准语法 */
}
.logsDrawClass{
    max-height: 100%;
    overflow-y: auto;
}
.logsDrawClass .ant-btn{
    padding: 0;
}
</style>