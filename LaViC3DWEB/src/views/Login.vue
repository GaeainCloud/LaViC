<template>
  <div class="login-page-wrapper">
    <!-- Floating Orbs Background -->
    <div class="floating-orbs-container">
      <div 
        v-for="orb in floatingOrbs" 
        :key="orb.id"
        class="floating-orb"
        :style="{
          left: orb.x + 'px',
          top: orb.y + 'px',
          width: orb.size + 'px',
          height: orb.size + 'px',
          backgroundColor: orb.color,
          animationDuration: orb.duration + 's',
          animationDelay: orb.delay + 's'
        }"
      ></div>
    </div>

    <div class="login-card">
      <!-- Left Side - Branding -->
      <div class="left-panel">
        <div class="brand-content">
          <!-- Green glowing orb -->
          <div class="glow-orb" v-if="isShowLogo">
             <img src="/logo.png" alt="">
          </div>
          <img src="../assets/GAEALaViC.png" v-if="isShowLogo" style="height: 100px;" alt="" srcset="">
          <p class="brand-subtitle">智能联合仿真平台</p>
          <p class="brand-description">新一代协同仿真解决方案</p>
          
          <!-- Feature list -->
          <ul class="feature-list">
            <li class="feature-item">
              <span class="feature-icon">🤖</span>
              <span>AI智能化想定生成</span>
            </li>
            <li class="feature-item">
              <span class="feature-icon">🔗</span>
              <span>多领域耦合仿真</span>
            </li>
            <li class="feature-item">
              <span class="feature-icon">☁️</span>
              <span>云端协同作业</span>
            </li>
          </ul>
        </div>
      </div>

      <!-- Right Side - Login Form -->
      <div class="right-panel">
        <div class="login-form-container">
          <h2 class="login-title">欢迎登录</h2>
          <p class="login-subtitle">请选择您的登录方式</p>

          <!-- Login method tabs -->
          <div class="login-tabs-wrapper">
            <div role="tablist" class="daisy-tabs daisy-tabs-box w-full">
              <input 
                type="radio" 
                name="login_tabs" 
                class="daisy-tab flex-1" 
                aria-label="租户登录" 
                :checked="loginMethod === 'account'"
                @change="loginMethod = 'account'"
              />
              <input 
                type="radio" 
                name="login_tabs" 
                class="daisy-tab flex-1" 
                aria-label="微信登录" 
                :checked="loginMethod === 'wechat'"
                @change="handleChangeWeChat"
              />
            </div>
          </div>

          <!-- Login Content Container with Fixed Height -->
          <div class="login-content-container">
            <!-- Account Login Form -->
            <div v-if="loginMethod === 'account'" class="login-form">
              <form @submit.prevent="onFinish">
                <div class="form-group">
                  <label class="form-label">租户</label>
                  <input 
                    type="text" 
                    class="daisy-input w-full" 
                    placeholder="请输入租户"
                    v-model="formState.tenantId"
                  />
                </div>

                <div class="form-group">
                  <label class="form-label">用户名</label>
                  <input 
                    type="text" 
                    class="daisy-input w-full" 
                    placeholder="请输入用户名"
                    v-model="formState.userName"
                  />
                </div>

                <div class="form-group">
                  <label class="form-label">密码</label>
                  <!-- <a-input-password class="daisy-input w-full" v-model:value="formState.password" placeholder="请输入密码" /> -->
                  <input 
                    type="password" 
                    class="daisy-input w-full" 
                    placeholder="请输入密码"
                    v-model="formState.password"
                  />
                </div>

                <button 
                  type="submit" 
                  class="daisy-btn daisy-btn-primary w-full"
                  :disabled="isDisabled"
                >
                  登录
                </button>
              </form>
            </div>

            <!-- WeChat Login (placeholder) -->
            <div v-else class="wechat-login">
              <div class="wechat-scan-container">
                <!-- QR Code Container -->
                <div class="qr-container">
                  <div class="qr-refresh-btn" @click="refreshQRCode">
                    <svg width="16" height="16" viewBox="0 0 16 16" fill="none">
                      <path d="M8 2C6.93913 2 5.92172 2.42143 5.17157 3.17157C4.42143 3.92172 4 4.93913 4 6" stroke="currentColor" stroke-width="1.5" stroke-linecap="round"/>
                      <path d="M12 10C12 11.0609 11.5786 12.0783 10.8284 12.8284C10.0783 13.5786 9.06087 14 8 14C6.93913 14 5.92172 13.5786 5.17157 12.8284C4.42143 12.0783 4 11.0609 4 10" stroke="currentColor" stroke-width="1.5" stroke-linecap="round"/>
                      <path d="M6 4L4 6L2 4" stroke="currentColor" stroke-width="1.5" stroke-linecap="round" stroke-linejoin="round"/>
                      <path d="M10 12L12 10L14 12" stroke="currentColor" stroke-width="1.5" stroke-linecap="round" stroke-linejoin="round"/>
                    </svg>
                  </div>
                  
                  <div class="qr-code-frame">
                    <iframe 
                      v-if="qrCodeUrl && !wechatLoginExpired" 
                      :src="qrCodeUrl" 
                      class="qr-code-iframe"
                      frameborder="0"
                      @load="onIframeLoad"
                    ></iframe>
                    <div v-else-if="wechatLoginExpired" class="qr-expired">
                      <p>二维码已过期</p>
                      <button @click="refreshQRCode" class="refresh-btn">点击刷新</button>
                    </div>
                    <div v-else class="qr-loading">
                      <p>正在加载二维码...</p>
                    </div>
                  </div>
                  
                </div>
                
              </div>
            </div>
          </div>
        </div>
      </div>
    </div>
  </div>
</template>

<script setup>
import { reactive, ref, computed, watch, onMounted, defineOptions, onUnmounted } from 'vue';
import { message } from 'ant-design-vue';
import { login, getTenantIsEnable, decodeToken, findUserById, wechatLoginUrl } from '../utils/cesium.js'
import { isSuperAdmin } from '../utils/api.js'
import { useRouter } from 'vue-router';

defineOptions({
  name: 'LoginPage'
})

const $router = useRouter()
const loginMethod = ref('account')
const isShowLogo = ref(!!window.isShowLogo)
const isShowAI = ref(!!window.isShowAI)

const formState = reactive({
  password: '',
  tenantId: '',
  userName: '',
});

const isDisabled = ref(true);

// 漂浮圆球配置
const floatingOrbs = ref([]);

// 微信登录相关状态
const qrCodeUrl = ref('')
const wechatLoginExpired = ref(false)
const loginStatusTimer = ref(null)

// 创建漂浮圆球
const createFloatingOrbs = () => {
  const orbs = [];
  const colors = [
    'rgba(20, 46, 82, 0.08)',      // 深蓝色 - 透明
    'rgba(226, 232, 237, 0.6)',    // 浅灰色 - 半透明
    'rgba(76, 86, 100, 0.12)',     // 中灰色 - 透明
    'rgba(236, 245, 255, 0.7)',    // 浅蓝色 - 半透明
    'rgba(243, 124, 25, 0.15)',    // 强调色橙色 - 透明
    'rgba(31, 177, 138, 0.18)',    // 强调色绿色 - 透明
  ];

  // 获取视窗尺寸
  const vw = window.innerWidth;
  const vh = window.innerHeight;

  // 生成60个圆球，分布策略：右侧白色背景区域更密集
  for (let i = 0; i < 60; i++) {
    const isRightSide = Math.random() > 0.25; // 75%的圆球在右侧白色区域
    
    orbs.push({
      id: i,
      x: isRightSide 
        ? Math.random() * (vw * 0.6) + (vw * 0.4) // 右侧60%区域（白色背景）
        : Math.random() * (vw * 0.4), // 左侧40%区域
      y: Math.random() * vh,
      size: Math.random() * 35 + 8, // 8-43px 大小
      color: colors[Math.floor(Math.random() * colors.length)],
      duration: Math.random() * 25 + 20, // 20-45秒
      delay: Math.random() * 8, // 0-8秒延迟
    });
  }
  
  floatingOrbs.value = orbs;
};

onMounted(() => {
  getTenantEnable()
  createFloatingOrbs()
})

onUnmounted(() => {
  clearLoginStatusCheck()
})

let background = ref({
  homePagePic: '/img/loginBgCompress.jpg',
  systemName: 'GAEALaViC®'
})

const handleChangeWeChat = () => {
  loginMethod.value = 'wechat'
  wechatLoginUrl().then(res => {
    if (res.code === 200) {
      qrCodeUrl.value = res.data
      // 不再需要监听消息，因为使用重定向方式
    }
  }).catch(err => {
    console.error('获取微信登录URL失败:', err)
    message.error('获取微信登录二维码失败，请稍后重试', 3)
  })
}

// 刷新二维码
const refreshQRCode = () => {
  wechatLoginExpired.value = false
  qrCodeUrl.value = ''
  clearLoginStatusCheck()
  
  wechatLoginUrl().then(res => {
    if (res.code === 200) {
      qrCodeUrl.value = res.data
      // 重新开始过期检查
      startExpirationTimer()
    }
  }).catch(err => {
    console.error('获取微信登录URL失败:', err)
    message.error('获取微信登录二维码失败，请稍后重试', 3)
  })
}

// iframe加载完成
const onIframeLoad = () => {
  console.log('微信登录iframe加载完成')
  // 开始过期检查
  startExpirationTimer()
}

// 开始过期检查定时器
const startExpirationTimer = () => {
  clearLoginStatusCheck()
  
  // 3分钟后标记二维码过期
  loginStatusTimer.value = setTimeout(() => {
    wechatLoginExpired.value = true
  }, 180000)
}

// 清除登录状态检查
const clearLoginStatusCheck = () => {
  if (loginStatusTimer.value) {
    if (typeof loginStatusTimer.value.cleanup === 'function') {
      loginStatusTimer.value.cleanup()
    } else {
      clearInterval(loginStatusTimer.value)
      clearTimeout(loginStatusTimer.value)
    }
    loginStatusTimer.value = null
  }
}

// 获取当前启动
const getTenantEnable = () => {
  getTenantIsEnable().then(res => {
    if (res.code === 200) {
      if (res.data) {
        background.value = res.data
        if (!res.data.homePagePic) {
          background.value.homePagePic = 'img/loginBgCompress.jpg'
        }
      } else {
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
      await decodeToken({ token: res.data }).then(async res => {
        if (res.code === 200) {
          sessionStorage.setItem('userId', res.data)
          await findUserById({ userId: res.data }).then(res => {
            if (res.code === 200) {
              sessionStorage.setItem('userTitle', res.data.name + '(' + res.data.username + ')')
            }
          })
        }
      })
      message.success('登录成功！', 3);
      try {
        const token = sessionStorage.getItem('token')
        const adminRes = await isSuperAdmin({ token })
        if (adminRes && adminRes.code === 200 && adminRes.data) {
          $router.replace({ path: '/tenantList' })
        } else {
          $router.push({ path: isShowAI.value ? '/scenarioCaseDetails' : '/mineModelList' })
        }
      } catch {
        $router.push({ path: isShowAI.value ? '/scenarioCaseDetails' : '/mineModelList' })
      }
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

// 计算属性判断文本框是否为空
const isNotEmpty = computed(() => {
  return formState.password && formState.userName;
});

// 监听计算属性的变化，修改 isDisabled
watch(isNotEmpty, (val) => {
  isDisabled.value = !val;
});
</script>

<style scoped>
/* 配色变量 */
:root {
  --color-deep-blue: rgb(20, 46, 82);
  --color-light-gray: rgb(226, 232, 237);
  --color-medium-gray: rgb(76, 86, 100);
  --color-light-blue: rgb(236, 245, 255);
  --color-accent-orange: rgb(243, 124, 25);
  --color-accent-green: rgb(31, 177, 138);
}

.login-page-wrapper {
  min-height: 100vh;
  background: var(--color-light-gray);
  display: flex;
  align-items: center;
  justify-content: center;
  padding: 2rem;
  font-family: -apple-system, BlinkMacSystemFont, 'Segoe UI', Roboto, sans-serif;
  position: relative;
  overflow: hidden;
}

/* 漂浮圆球容器 */
.floating-orbs-container {
  position: fixed;
  top: 0;
  left: 0;
  width: 100vw;
  height: 100vh;
  pointer-events: none;
  z-index: 1;
}

/* 漂浮圆球 */
.floating-orb {
  position: absolute;
  border-radius: 50%;
  opacity: 0.7;
  animation: float-random 20s infinite linear;
  filter: blur(1px);
}

/* 随机漂浮动画 */
@keyframes float-random {
  0% {
    transform: translate(0, 0) scale(1);
    opacity: 0.7;
  }
  25% {
    transform: translate(100px, -150px) scale(1.2);
    opacity: 0.5;
  }
  50% {
    transform: translate(-80px, -300px) scale(0.8);
    opacity: 0.8;
  }
  75% {
    transform: translate(150px, -200px) scale(1.1);
    opacity: 0.4;
  }
  100% {
    transform: translate(0, -400px) scale(1);
    opacity: 0.6;
  }
}

/* 为不同的圆球添加变化 */
.floating-orb:nth-child(odd) {
  animation-direction: reverse;
}

.floating-orb:nth-child(3n) {
  animation-duration: 25s;
}

.floating-orb:nth-child(4n) {
  animation-duration: 18s;
}

.floating-orb:nth-child(5n) {
  animation-duration: 30s;
  animation-direction: alternate;
}

.login-card {
  display: grid;
  grid-template-columns: 1fr 1fr;
  width: 100%;
  max-width: 1000px;
  background: white;
  border-radius: 1rem;
  border: 2px solid var(--color-light-gray);
  box-shadow: 0 20px 25px -5px rgba(0, 0, 0, 0.1), 0 10px 10px -5px rgba(0, 0, 0, 0.04);
  overflow: hidden;
  min-height: 600px;
  position: relative;
  z-index: 10;
}

/* Left Panel */
.left-panel {
  background: #f5f7fa;
  display: flex;
  align-items: center;
  justify-content: center;
  position: relative;
  overflow: hidden;
  padding: 3rem 2rem;
}

.brand-content {
  text-align: center;
  z-index: 2;
}

.glow-orb {
  width: 120px;
  height: 120px;
  margin: 0 auto ;
  position: relative;
}

.orb-inner {
  width: 100%;
  height: 100%;
  background: radial-gradient(circle at 30% 30%, var(--color-accent-green), #16a34a);
  border-radius: 50%;
  box-shadow: 
    0 0 30px rgba(31, 177, 138, 0.4),
    0 0 60px rgba(31, 177, 138, 0.2),
    inset 0 0 20px rgba(255, 255, 255, 0.3);
  animation: glow 3s ease-in-out infinite alternate;
}

@keyframes glow {
  from {
    box-shadow: 
      0 0 30px rgba(31, 177, 138, 0.4),
      0 0 60px rgba(31, 177, 138, 0.2),
      inset 0 0 20px rgba(255, 255, 255, 0.3);
  }
  to {
    box-shadow: 
      0 0 40px rgba(31, 177, 138, 0.6),
      0 0 80px rgba(31, 177, 138, 0.3),
      inset 0 0 25px rgba(255, 255, 255, 0.4);
  }
}

.brand-title {
  font-size: 2.5rem;
  font-weight: 700;
  color: var(--color-deep-blue);
  margin-bottom: 0.5rem;
  letter-spacing: -0.02em;
}

.brand-subtitle {
  font-size: 1.125rem;
  color: var(--color-medium-gray);
  margin-bottom: 0.25rem;
}

.brand-description {
  font-size: 1rem;
  color: var(--color-medium-gray);
  margin-bottom: 1rem;
}

.feature-list {
  list-style: none;
  padding: 0;
  text-align: left;
  max-width: 280px;
  margin: 0 auto;
}

.feature-item {
  display: flex;
  align-items: center;
  padding: 0.75rem 0;
  color: var(--color-medium-gray);
  font-size: 0.95rem;
}

.feature-icon {
  margin-right: 0.75rem;
  font-size: 1.1rem;
}

/* Right Panel */
.right-panel {
  background: white;
  display: flex;
  align-items: center;
  justify-content: center;
  padding: 3rem 2rem;
}

.login-form-container {
  width: 100%;
  max-width: 350px;
}

.login-title {
  font-size: 2rem;
  font-weight: 600;
  color: var(--color-deep-blue);
  text-align: center;
  margin-bottom: 0.5rem;
}

.login-subtitle {
  color: #ccc;
  text-align: center;
  margin-bottom: 2rem;
  font-size: 0.95rem;
}

/* DaisyUI Tabs Wrapper */
.login-tabs-wrapper {
  margin-bottom: 2rem;
}

/* Login Content Container with Fixed Height */
.login-content-container {
  height: 380px;
  display: flex;
  flex-direction: column;
}

/* Form Styles */
.login-form {
  margin-top: 1.5rem;
  flex: 1;
}

.form-group {
  margin-bottom: 1.5rem;
}

.form-label {
  display: block;
  margin-bottom: 0.5rem;
  color: var(--color-deep-blue);
  font-weight: 500;
  font-size: 0.95rem;
}

.login-btn {
  width: 100%;
  padding: 0.875rem 2rem;
  background-color: var(--color-accent-green);
  color: white;
  border: none;
  border-radius: 0.5rem;
  font-size: 1rem;
  font-weight: 500;
  cursor: pointer;
  transition: all 0.2s ease;
  margin-top: 1rem;
}

.login-btn:hover:not(:disabled) {
  background-color: rgb(26, 150, 117);
  transform: translateY(-1px);
}

.login-btn:disabled {
  opacity: 0.5;
  cursor: not-allowed;
  background-color: var(--color-medium-gray);
  transform: none;
}

/* WeChat Login */
.wechat-login {
  text-align: center;
  padding: 1.5rem 0;
  flex: 1;
  display: flex;
  flex-direction: column;
  justify-content: center;
  height: 100%;
}

.wechat-scan-container {
  flex: 1;
  display: flex;
  flex-direction: column;
  justify-content: center;
  align-items: center;
  min-height: 280px;
}

.qr-container {
  position: relative;
  margin-bottom: 1.5rem;
}

.qr-refresh-btn {
  position: absolute;
  top: -8px;
  right: -8px;
  width: 24px;
  height: 24px;
  background: white;
  border: 1px solid var(--color-light-gray);
  border-radius: 50%;
  display: flex;
  align-items: center;
  justify-content: center;
  cursor: pointer;
  color: var(--color-medium-gray);
  box-shadow: 0 1px 3px rgba(0,0,0,0.1);
  z-index: 2;
}

.qr-refresh-btn:hover {
  color: var(--color-deep-blue);
  border-color: var(--color-deep-blue);
}

.qr-code-frame {
  height: 400px;
  border: 1px solid var(--color-light-gray);
  border-radius: 8px;
  display: flex;
  align-items: center;
  justify-content: center;
  background: #fafbfc;
  position: relative;
}

.qr-code-img {
  width: 160px;
  height: 160px;
  object-fit: contain;
}

.qr-code-iframe {
  width: 100%;
  height: 100%;
  border: none;
}

.qr-expired {
  display: flex;
  flex-direction: column;
  align-items: center;
  justify-content: center;
  height: 100%;
}

.qr-expired p {
  color: var(--color-medium-gray);
  font-size: 0.875rem;
  margin-bottom: 0.5rem;
}

.refresh-btn {
  padding: 0.5rem 1rem;
  background-color: var(--color-accent-green);
  color: white;
  border: none;
  border-radius: 0.375rem;
  font-size: 0.875rem;
  font-weight: 500;
  cursor: pointer;
  transition: background-color 0.2s ease;
}

.refresh-btn:hover {
  background-color: rgb(26, 150, 117);
}

.qr-loading {
  display: flex;
  flex-direction: column;
  align-items: center;
  justify-content: center;
  height: 100%;
}

.qr-loading p {
  color: var(--color-medium-gray);
  font-size: 0.875rem;
}

.scan-title {
  margin: 0.75rem 0 0;
  color: var(--color-deep-blue);
  font-size: 1rem;
  font-weight: 500;
}

.scan-instructions {
  display: flex;
  flex-direction: column;
  gap: 0.5rem;
  max-width: 250px;
}

.instruction-text {
  margin: 0;
  color: var(--color-medium-gray);
  font-size: 0.875rem;
  line-height: 1.4;
}

.divider {
  height: 1px;
  background: var(--color-light-gray);
  margin: 0.75rem 0;
}

.instruction-link {
  margin: 0;
  color: var(--color-deep-blue);
  font-size: 0.875rem;
  cursor: pointer;
  text-decoration: underline;
}

.instruction-link:hover {
  color: var(--color-accent-green);
}

/* Responsive */
@media (max-width: 768px) {
  .login-page-wrapper {
    padding: 1rem;
  }
  
  .login-card {
    grid-template-columns: 1fr;
    grid-template-rows: auto 1fr;
    max-width: 500px;
  }
  
  .left-panel {
    padding: 2rem 1rem;
  }
  
  .feature-list {
    display: none;
  }
  
  .glow-orb {
    width: 80px;
    height: 80px;
    margin-bottom: 1rem;
  }
  
  .brand-title {
    font-size: 1.875rem;
  }
  
  .right-panel {
    padding: 2rem 1rem;
  }
}

</style>
