<template>
    <!-- 席位 -->
    <div class="seat-container">
        <!-- <div> -->
            <div class="image-container" style="margin-right: 20rem" @click="handleClick(1)">
                <span>单舰作战</span>
                <img src="/public/img-flight/fleetOne.png" alt="" >
            </div>
            <div class="image-container" @click="handleClick(2)">
                <span>舰队作战</span>
                <img src="/public/img-flight/fleetTwo.png" alt="">
            </div>
        <!-- </div> -->
        <a-modal  v-model:open="flightOpen" :title="`选择${oneORtwo}作战配置`">
            <a-form ref="formRef" :model="fomrState" style="margin-top: 20px;" :rules="rules" :label-col="{style: {width: '160px',}}" name="basic" autocomplete="off">
                <a-form-item label="选择舰艇">
                    <a-select v-model:value="fomrState.fleet">
                        <a-select-option v-for="(item,index) in fleetData" :key="index"  :value="value">{{item.label}}</a-select-option>
                    </a-select>
                </a-form-item>
                <a-form-item label="选择舰艇">
                    <a-select v-model:value="fomrState.WQ">
                        <a-select-option  v-for="(item,index) in WQData" :key="index"  :value="value">{{ item.label }}</a-select-option>
                    </a-select>
                </a-form-item>
                <a-form-item label="是否选择主舰" v-if="mainShip">
                        <a-radio-group v-model:value="fomrState.mainShip" name="radioGroup">
                            <a-radio value="true">是</a-radio>
                            <a-radio value="false">否</a-radio>
                        </a-radio-group>
                </a-form-item>
            </a-form>
            <template #footer>
                <a-button @click="flightOpen = false">取消</a-button>
                <a-button type="primary" @click="submit">确定</a-button>
            </template>
        </a-modal>
    </div>
</template>

<script setup>
import { ref,onMounted } from "vue" 
import {useRoute,useRouter} from 'vue-router'

const router = useRouter()
const route = useRoute()
const flightOpen = ref(false) //对话框
const oneORtwo = ref('单舰')
const mainShip = ref(false) //是否选择主舰
const formRef = ref(null)
const fomrState = ref({
    fleet: '阿利伯克驱逐舰',
    WQ: 'SM3',
    mainShip: 'true'
})

const fleetData = ref([
    {label: '阿利伯克驱逐舰', value: '阿利伯克驱逐舰'}
])
const WQData = ref([
    {label: 'SM3', value: 'SM3'},
    {label: 'AIM-9X', value: 'AIM-9X'},
    {label: 'TLAN', value: 'TLAN'},
    {label: 'JDAM', value: 'JDAM'}
])

const handleClick = (value) =>{
    if(value === 1) {
        oneORtwo.value = '单舰'
        mainShip.value = false
    }else{
        oneORtwo.value = '舰队'
        mainShip.value = true
    }

    flightOpen.value = true

}

const submit = () =>{
    // if(mainShip.value){
        //舰队
        router.push({
            path: '/fleet',
            query: {
                background: mainShip.value == true ? 2 : 1,
            }

        })
    // }else{
    //     //单舰

    // }
}

</script>

<style>
.seat-container{
    width:100%;
    height:100vh;
    background: url('/img-flight/operationSeat.png');
    background-repeat: no-repeat;
    background-size: cover;
    background-position: center center;
    display: flex;
    align-items: center;
    justify-content: center;
}

.seat-container .image-container {
  position: relative;
  width: 40rem;
  height: 25rem;
  cursor: pointer;
}

.seat-container .image-container img {
  width: 100%;
  height: 100%;
  display: block;
}

.seat-container .image-container span {
  position: absolute;
  top: 40%;
  left: 35%;
  /* width: 100%; */
  padding: 10px; /* 根据需要调整内边距 */
  color: #000; /* 设置文字颜色，通常白色蒙版上的文字颜色为黑色或白色 */
  font-size: 3rem; /* 根据需要调整字体大小 */
  z-index: 2; /* 确保文字在蒙版之上 */
}

.seat-container .image-container::after {
  content: "";
  position: absolute;
  top: 0;
  left: 0;
  right: 0;
  bottom: 0;
  background-color: white;
  opacity: 0.3; /* 调整这里的值来改变蒙版的透明度 */
  pointer-events: none; /* 可选，如果你不希望蒙版影响图片的点击事件 */
}

.seat-container.ant-modal .ant-modal-content{
    background-color: rgba(255, 255, 255) !important;
}

</style>