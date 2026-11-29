<template>
    <div class="menuStyle" >
        <a-row style="display: flex; justify-content: center; align-items: center;">
            <a-col :span="12">
                <a-card hoverable style="width: 500px;" class="img-card" @click="onClick">
                    <template #cover>
                        <img alt="example" src="../../public/img-menu/xiandi.png"  />
                    </template>
                    <!-- <a-card-meta title="现地侦察模拟仿真训练分系统">
                    </a-card-meta> -->
                </a-card>
            </a-col>
            <a-col :span="12">
                <a-card hoverable style="width: 500px;" @click="onClick" class="img-card">
                    <template #cover>
                        <img alt="example" src="../../public/img-menu/duiwai.png" />
                    </template>
                    <!-- <a-card-meta title="对外活动模拟仿真训练分系统">
                    </a-card-meta> -->
                </a-card>
            </a-col>
        </a-row>
        <a-row style="display: flex; justify-content: center; align-items: center;" >
            <a-col :span="12">
                <a-card hoverable style="width: 500px;" @click="onClick" class="img-card">
                    <template #cover>
                    <img alt="example" src="../../public/img-menu/junsh.png" />
                    </template>
                    <!-- <a-card-meta title="军事外交任务推演模拟仿真训练分系统">
                    </a-card-meta> -->
                </a-card>
            </a-col>
            <a-col :span="12">
                <a-card hoverable style="width: 500px;  " @click="onClick" class="img-card">
                    <template #cover>
                    <img alt="example" src="../../public/img-menu/moni.png" />
                    </template>
                    <!-- <a-card-meta title="模拟仿真训练支撑服务管理分系统">
                    </a-card-meta> -->
                </a-card>
                </a-col>
            </a-row>
    </div>
</template>

<script setup>
import { ref,onMounted } from "vue" 
import { useRoute,useRouter} from 'vue-router'

const router = useRouter()
const route = useRoute()

const onClick = () =>{
    router.push('/')
} 
</script>

<style scoped>
.menuStyle{
    height: 100vh; 
    display: flex; 
    flex-direction: column; 
    justify-content: center; 
    align-items: center;
    background: url('../../public/img-menu/background.jpg');
    background-size: cover; /* 背景图片始终覆盖整个元素 */
    background-repeat: no-repeat; /* 防止背景图片重复 */
    background-position: center; /* 背景图片始终位于元素的中心 */
}
.img-card {
  position: relative; /* 设置为 relative，以便在其上添加一个绝对定位的伪元素 */
  transition: opacity 0.3s ease; /* 添加过渡效果 */
}

.img-card:hover {
  cursor: pointer;
}

.img-card:hover::after {
  content: ""; /* 必须设置 content 属性，否则伪元素不会显示 */
  position: absolute; /* 使伪元素可以覆盖在 .img-card 上 */
  top: 0;
  left: 0;
  width: 100%; /* 使伪元素的宽度和高度与 .img-card 相同 */
  height: 100%;
  background: rgba(255, 255, 255, 0.2); /* 设置半透明的白色背景 */
}
</style>