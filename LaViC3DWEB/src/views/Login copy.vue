<template>
  <div class="app" :style="{ backgroundImage: `url(${background.homePagePic})` }">
    <h1 style="color: #fff;
    font-size: xxx-large;
    margin-bottom: 30px;">
    {{background.systemName}}</h1>
    <div class="loginDiv">
      <a-form :model="formState"  name="basic" :label-col="{ span:  8 }" :wrapper-col="{ span: 18 }" autocomplete="off"
        @finish="onFinish" @finishFailed="onFinishFailed" class="centered-form">
        <a-form-item label="租户" name="tenantId">
          <a-input placeholder="请输入租户" v-model:value="formState.tenantId" />
        </a-form-item>
        <a-form-item label="用户名" name="userName">
          <a-input placeholder="请输入用户名" v-model:value="formState.userName" />
        </a-form-item>
        <a-form-item label="密码" name="password">
          <a-input-password placeholder="请输入密码" v-model:value="formState.password" />
        </a-form-item>
        <a-form-item :wrapper-col="{ offset: 10, span: 17 }">
          <a-button type="primary" html-type="submit" :disabled="isDisabled" @keyup.enter="onFinish">登录</a-button>
        </a-form-item>
      </a-form>
    </div>
  </div>
</template>
  
<script setup>
import { reactive, ref, computed, watch, onMounted } from 'vue';
import { message } from 'ant-design-vue';
import { login,getTenantIsEnable,decodeToken,findUserById } from '../utils/cesium.js'
import { useRouter } from 'vue-router';
const $router = useRouter()
const formState = reactive({
  password: '',
  tenantId: '',
  userName: '',
});
const isDisabled = ref(true);

onMounted(() => {
  getTenantEnable()

})

let background = ref({
  homePagePic: '/img/loginBgCompress.jpg'
})
// 获取当前启动
const getTenantEnable =() => {
     getTenantIsEnable().then(res => {
        if (res.code === 200) {
            if(res.data) {
              background.value = res.data
              if(!res.data.homePagePic) {
                background.value.homePagePic = 'img/loginBgCompress.jpg'
              }
            }else{
              background.value.homePagePic = '/img/loginBgCompress.jpg'
            }
        }
    }).catch(() => {
      background.value.homePagePic = '/img/loginBgCompress.jpg'
    });
}

const onFinish = () => {
  login({
    password: formState.password,
    tenantId: formState.tenantId,
    userName: formState.userName
  }).then(async res => {
    if (res.code === 200) {
      sessionStorage.setItem('userName', formState.userName)
      sessionStorage.setItem('token', res.data)
      sessionStorage.setItem('tenantId', formState.tenantId)
      formState.tenantId === '000003' ? sessionStorage.setItem('isPassStation', true) : sessionStorage.setItem('isPassStation', false)
      await decodeToken({token: res.data}).then(async res => {
        if(res.code === 200) {
          sessionStorage.setItem('userId', res.data)
          await findUserById({userId: res.data}).then(res => {
            if(res.code === 200) {
              sessionStorage.setItem('userTitle', res.data.name +'('+res.data.username+')')
            }
          })
        }
      })
      message.success('登录成功！',3);
      $router.push({path: '/scenarioCaseDetails'})
    } else {
      message.error(
        res.message,
        3,
      );
    }
  }).catch(err => {
    console.log(err)
    message.error(
      '登录失败！账号或密码错误！',
      3,
    );
  })
};
const onFinishFailed = errorInfo => {
  console.log('Failed:', errorInfo);
};
// 计算属性判断文本框是否为空
const isNotEmpty = computed(() => {
  return formState.password && formState.userName;
});
// 监听计算属性的变化，修改 isDisabled
watch(isNotEmpty, (val) => {
  isDisabled.value = !val;
});
</script>
  
<style>

.app {
  width: 100%;
  height: 100vh;
  display: flex;
  justify-content: center;
  align-items: center;
  background-image: url("/img/loginBgCompress.jpg");
  background-repeat: no-repeat;
  background-size: cover;
  background-position: center center;
  flex-direction: column;

}

.loginDiv {
  width: 400px;
  height: 400px;
  background: rgba(149, 157, 165, 0.3);
  border-radius: 5px;
  display: flex;
  justify-content: center;
  align-items: center;
}

.centered-form {
  margin-right: 5px;
}

.loginDiv .ant-form-item-label > label{
  color: #ffffff;
  font-size: 18px;
}
.loginDiv .ant-btn-primary:disabled{
  /* color: rgba(0, 0, 0, 0.3) !important; */
  color: rgba(255, 255, 255) !important;
  background-color: rgba(255, 255, 255, 0.5) !important;
}
.app .ant-input-affix-wrapper{
  background-color: rgba(0,0,0, 0.4) !important;
}
.app  .ant-input{
  background-color: rgba(0,0,0, 0.4) !important;
  color: #ffffff !important;
}
.app .anticon.ant-input-password-icon{
  color: #fff;
}
</style>