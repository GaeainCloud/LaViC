<template>
  <!-- 舰队 -->
  <div class="fleet-title">敌方辅助控制系统</div>
  <div class="fleet-icon">
    <LeftSquareFilled style="font-size: 2rem;color: #225477;cursor: pointer;" title="返回上一页" @click="handleBack" />
    <img src="/img-flight/loginOut.svg" style="width:2rem;margin-left: 1rem;cursor: pointer;" title="退出登录" @click="handleLoginOut" alt="" srcset="" />
  </div>
  <div class="fleet-container">
    <div class="image-container" v-for="(item, index) in dataList" :key="index" :style="getTransformStyle(index)"
      :class="{ selected: selectedIndex === index }" @click="selectItem(index)">
      <span>{{ item.name }}</span>
      <img :src="item.img" alt="" srcset="">
    </div>
  </div>
  <a-button class="center-button" :disabled="!selectedIndex" style="background-color: rgb(154,125,49);color: #000;font-weight: 600;" size="large"
    @click="handleClick">点击进入</a-button>
</template>

<script setup>
import { ref, onMounted } from "vue";
import { useRoute, useRouter } from 'vue-router';
import { LeftSquareFilled } from '@ant-design/icons-vue';
import { message,Modal } from 'ant-design-vue';

const router = useRouter();
const route = useRoute();

const dataList = ref([
  { name: '预警探测指挥官', id: 1, img: '/img-flight/waringDetection.svg' },
  { name: '防空反导指挥官', id: 2, img: '/img-flight/airDefenseAntimissile.svg' },
  { name: '对面打击指挥官', id: 3, img: '/img-flight/strike.svg' },
  { name: '电子战指挥官', id: 4, img: '/img-flight/electronicWarfare.svg' },
  { name: '作战中心指挥官', id: 5, img: '/img-flight/combatCenter.svg' },
]);

const selectedIndex = ref(null);

const getTransformStyle = (index) => {
  let transform = '';
  switch (index) {
    case 0:
      transform = 'translateY(-10rem)';
      break;
    case 1:
      transform = 'translateY(-7rem)';
      break;
    case 3:
      transform = 'translateY(-7rem)';
      break;
    case 4:
      transform = 'translateY(-10rem)';
      break;
    default:
      transform = 'translateY(0)';
  }
  return { transform };
};

// 点击退出登录
const handleLoginOut = () => {
  Modal.confirm({
    title: '确定要退出登录吗？',
    okText: '确认退出',
    okType: 'danger',
    cancelText: '取消',
    onOk () {
      sessionStorage.removeItem('userName')
      sessionStorage.removeItem('token')
      sessionStorage.removeItem('tenantId')
      sessionStorage.removeItem('isPassStation')
      sessionStorage.removeItem('setRunningMode')
      router.push({ path: '/login' });
    }
  });
  
};

//点击返回上一页
const handleBack = () => {
  router.go(-1);
}

// 定义 handleClick 方法
const handleClick = () => {
  if (selectedIndex.value === null) {
    message.warning('请选择');
  } else {
    router.push({ path: '/' });
  }
};

const selectItem = (index) => {
  selectedIndex.value = index;
};

onMounted(() => {
  // 你的代码
});
</script>

<style>
.fleet-container {
  width: 100%;
  /* 视口宽度 */
  height: 100vh;
  /* 视口高度 */
  display: flex;
  align-items: center;
  justify-content: space-evenly;
  background-image: url('/img-flight/fleet.png');
  background-repeat: no-repeat;
  background-size: cover;
  position: relative;
  /* 为了定位按钮 */
}

.fleet-container .image-container {
  width: 15rem;
  height: 22rem;
  cursor: pointer;
  background-image: url('/img-flight/fleetCardBg.png');
  background-repeat: no-repeat;
  background-size: contain;
  /* 让背景图片撑满整个div */
  background-position: center;
  color: rgb(111, 197, 245);
  padding: 2.5rem 1.5rem;
  text-align: center;
  display: flex;
  /* 使用 flexbox 布局 */
  flex-direction: column;
  /* 垂直排列子元素 */
  align-items: center;
  /* 垂直居中 */
  justify-content: space-evenly;
  transition: transform 0.3s ease;
  /* 添加过渡效果 */
}

.fleet-container .image-container img {
  width: 8rem;
  display: block;
}

.fleet-container .image-container.selected {
  border: 2px solid rgb(111, 197, 245);
  /* 选中时的边框样式 */
  box-shadow: 0 0 10px rgba(111, 197, 245, 0.5);
  /* 选中时的阴影效果 */
}

.fleet-title {
  position: absolute;
  top: 2.3rem;
  left: 0%;
  right: 0;
  bottom: 0;
  text-align: center;
  font-size: 1.5rem;
  color: rgb(111, 197, 245);
  width: 100%;
  height: 10rem;
  z-index: 10;
  /* margin-left: -25%; */
}

.center-button {
  position: absolute;
  left: 50%;
  bottom: 15%;
  transform: translate(-50%);
  /* 水平和垂直居中 */
}

.fleet-icon {
  position: absolute;
  z-index: 11;
  right: 2rem;
  display: flex;
  align-items: center;
  top: 5px;
}

/* 针对24寸及更大的屏幕 */
@media (min-width: 1920px) {
  .fleet-container .image-container {
    width: 21rem;
    height: 31rem;
    background-size: cover;
    /* 让背景图片撑满整个div */
    font-size: 1.5rem;
  }

  .fleet-title {
    top: 5rem;
  }
  .fleet-icon{
    top: 1%;
  }
  .fleet-container .image-container.selected {
    border: 3px solid rgb(111, 197, 245);
    /* 选中时的边框样式 */
    box-shadow: 0 0 15px rgba(111, 197, 245, 0.5);
    /* 选中时的阴影效果 */
  }

  .fleet-container .image-container img {
    width: 11rem;
    display: block;
  }
}

/* 针对17寸及以下的屏幕 */
@media (max-width: 1280px) {
  .fleet-container .image-container {
    width: 15rem;
    height: 22rem;
    font-size: 1rem;
  }

  .fleet-title {
    top: 2.3rem;
  }
  .fleet-icon{
    top: 0;
  }
  .fleet-container .image-container.selected {
    border: 2px solid rgb(111, 197, 245);
    /* 选中时的边框样式 */
    box-shadow: 0 0 10px rgba(111, 197, 245, 0.5);
    /* 选中时的阴影效果 */
  }
}
</style>