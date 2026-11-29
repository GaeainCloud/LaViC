<template>
    <!-- 设置 -->
  <div class="settings">
    <a-tabs v-model:activeKey="activeKey"  :tab-position="'left'" @tabScroll="callback" >
        <a-tab-pane key="mapLayer" tab="地图">
            <div style="padding: 10px 0;">
                <a-checkbox @change="changeHideMapImage" v-model:checked="settingsForm.showMapImage">显示影像图</a-checkbox>
            </div>
            <div style="padding: 10px 0;">
                <a-checkbox @change="changegeojson" v-model:checked="settingsForm.geojsonData">显示GeoJSON图层树</a-checkbox>
            </div>
            
        </a-tab-pane>
        <a-tab-pane key="followInfo" tab="随动信息">
            <a-form-item label="标牌">
                <a-select @change="disabledJbShow" v-model:value="settingsForm.isShowRunningTitle">
                    <a-select-option v-for="item in mapIconList" :key="item.id" :value="item.id">{{ item.iconType }}</a-select-option>
                    <a-select-option value="0">不显示</a-select-option>
                </a-select>
            </a-form-item>
            <a-form-item>
                <div style="padding: 10px 0;">
                    <a-checkbox @change="changeHideCampColor" v-model:checked="settingsForm.enableColor">显示阵营颜色</a-checkbox>
                </div>
                <div style="padding: 10px 0;">
                    <a-checkbox @change="changeDebug" v-model:checked="settingsForm.DebugData">可启动调试</a-checkbox>
                </div>
            </a-form-item>
        </a-tab-pane>
        <a-tab-pane key="protocolStack" tab="协议栈">
            <a-form-item label="启用协议栈">
                <a-switch v-model:checked="settingsForm.protocolData" @change="changeCommon" checked-children="开" un-checked-children="关" />
            </a-form-item>
        </a-tab-pane>
        <!-- <a-tab-pane key="subscribe" tab="信息订阅">
            <a-form-item label="开启订阅">
                <a-switch v-model:checked="settingsForm.subscribe" @change="changeSubscribe" checked-children="开" un-checked-children="关" />
            </a-form-item>
        </a-tab-pane> -->
    </a-tabs>
  </div>

</template>

<script setup>
import { onMounted, ref,defineEmits } from "vue" 
import { useStore } from 'vuex';
import deepCopy from '/public/js/deepCopy.js';//深拷贝
import { getIconTypeList,updateMilitaryStandard,findUserByToken,updateProtocolStack,updateUser,updateCampColor } from '../utils/cesium'

const store = useStore(); // 获取 Vuex store 实例
let activeKey = ref('mapLayer')
let settingsForm = ref({
    geojsonData: false,
    showDrawList: [],
    isShowRunningTitle: '0',
    showMapImage: true,
    protocolData: false,
    subscribe: false,
    enableColor: false,
    DebugData: false,
})
let mapIconList = ref([])

// 监听 Vuex 中的数据变化
store.watch(() => store.getters.getGeojsonData,(newData) => {
        settingsForm.value.showDrawList = newData;
    }
);

const emits = defineEmits(['tooleMapImage','tooleGeoJson','isDisabledMapIcon'])

onMounted(() => {
    getMapIcon()
    getUserStatus()
})

//改变订阅状态
const changeSubscribe = () => {
    // 获取到用户的信息
    findUserByToken().then(res => {
        if (res.code === 200) {
            res.data.subscribe = settingsForm.value.subscribe
            updateUser(res.data).then(updateRes => {
                if(updateRes.code === 200) {
                    // 需要使用深拷贝，不然不会更新列表
                    settingsForm.value.showDrawList = deepCopy(store.getters.getGeojsonData)
                    const index = settingsForm.value.showDrawList.findIndex(item => item.value == 6);
                    // 如果包含 value 等于 1 的项，则删除
                    if (index !== -1) {
                        settingsForm.value.showDrawList.splice(index, 1);
                    }else{
                        settingsForm.value.showDrawList.push({
                            name: '信息订阅',
                            value: 6
                        })
                    }
                    // 提交 mutation 更新 Vuex 中的数据
                    store.commit('SET_GEOJSON_DATA', settingsForm.value.showDrawList);
                    store.commit('SET_subscribe', settingsForm.value.subscribe);
                }else{
                    message.error(res.message)
                }
            })
        }
    })
}

//获取到用户详情
const getUserStatus = () => {
    findUserByToken().then(res => {
        if(res.code === 200) {
            //获取到用户的军标状态
            settingsForm.value.isShowRunningTitle = res.data.showMilitaryStandard
            store.commit('SET_showMJBIcon', settingsForm.value.isShowRunningTitle);

            settingsForm.value.enableColor = res.data.enableColor
            store.commit('SET_showColorCamp', settingsForm.value.enableColor);

            //获取到用户的协议栈状态
            settingsForm.value.protocolData = res.data.showProtocolStack
            settingsForm.value.subscribe = res.data.subscribe
        }
    })
}

//获取到地图类型list
const getMapIcon = () => {
    getIconTypeList().then(res => {
        if(res.code === 200) {
            mapIconList.value  = res.data
        }
    })
}

//点击是否禁用军标切换显示
const disabledJbShow = () => {
    updateMilitaryStandard({
        status: settingsForm.value.isShowRunningTitle + ''
    }).then(res => {
        if(res.code === 200) {
            store.commit('SET_showMJBIcon', settingsForm.value.isShowRunningTitle);
            emits('isDisabledMapIcon', settingsForm.value.isShowRunningTitle);
        }
    })
}

//点击切换显示是否显示图层
const changeHideMapImage = () => {
    emits('tooleMapImage', settingsForm.value.showMapImage);
}

//点击切换显示阵营颜色
const changeHideCampColor = () =>{
    updateCampColor({
        colorStatus: settingsForm.value.enableColor
    }).then(res => {
        if(res.code === 200) {
            store.commit('SET_showColorCamp', settingsForm.value.enableColor);
            // emits('isDisabledMapIcon', settingsForm.value.enableColor);
        }
    })
}

//切换是否显示Debug
const changeDebug = () =>{
    // 提交 mutation 更新 Vuex 中的数据
    store.commit('SET_debugData', settingsForm.value.DebugData);
}

//改变是否展示协议栈
const changeCommon = () => {
    updateProtocolStack({
        status: settingsForm.value.protocolData
    }).then(res => {
        if(res.code === 200) {
            let selectId = store.getters.getCheckCommInsAgentId
            if(selectId !== '') {
                // 需要使用深拷贝，不然不会更新列表
                settingsForm.value.showDrawList = deepCopy(store.getters.getGeojsonData)
                const index = settingsForm.value.showDrawList.findIndex(item => item.value == 2);
                // 如果包含 value 等于 1 的项，则删除
                if (index !== -1) {
                    settingsForm.value.showDrawList.splice(index, 1);
                }else{
                    settingsForm.value.showDrawList.push({
                        name: '通信协议栈',
                        value: 2
                    })
                }
                // 提交 mutation 更新 Vuex 中的数据
                store.commit('SET_GEOJSON_DATA', settingsForm.value.showDrawList);
            }
        }
    })

}

//切换是否显示geojson
const changegeojson = () => {
    settingsForm.value.showDrawList = deepCopy(store.getters.getGeojsonData)
    const index = settingsForm.value.showDrawList.findIndex(item => item.value == 1);
    // 如果包含 value 等于 1 的项，则删除
    if (index !== -1) {
        settingsForm.value.showDrawList.splice(index, 1);
    }else{
        settingsForm.value.showDrawList.push({
            name: 'GeoJSON图层',
            value: 1
        });
    }
    // 提交 mutation 更新 Vuex 中的数据
    store.commit('SET_GEOJSON_DATA', settingsForm.value.showDrawList);
}


</script>

<style lang="scss">
.settings .ant-tabs{
    color: #fff;
}
.settings{
    padding-top: 20px;
}
</style>
