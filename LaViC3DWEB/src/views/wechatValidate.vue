<template>
  <div class="wechat-validate-container">
    <!-- 背景装饰 -->
    <div class="bg-decoration">
      <div class="wechat-logo">
        <svg width="80" height="80" viewBox="0 0 1024 1024" fill="none">
          <path d="M710.4 352c-17.067-8.533-34.133-12.8-55.467-12.8-110.933 0-196.267 76.8-196.267 170.667 0 55.467 29.867 102.4 76.8 136.533l-17.067 51.2 59.733-29.867c21.333 4.267 38.4 8.533 59.733 8.533 12.8 0 21.333 0 29.867-4.267-4.267-17.067-8.533-29.867-8.533-46.933 0-89.6 72.533-162.133 162.133-162.133 8.533 0 17.067 0 25.6 4.267-8.533-72.533-68.267-115.2-136.533-115.2z" fill="#07C160"/>
          <path d="M537.6 243.2c-136.533 0-247.467 93.867-247.467 213.333 0 68.267 34.133 128 89.6 170.667L358.4 704l72.533-38.4c25.6 4.267 51.2 12.8 76.8 12.8 8.533 0 12.8 0 21.333 0-4.267-12.8-4.267-25.6-4.267-38.4 0-119.467 98.133-213.333 221.867-213.333 12.8 0 21.333 0 34.133 4.267C742.4 315.733 648.533 243.2 537.6 243.2z" fill="#07C160"/>
        </svg>
      </div>
    </div>

    <!-- 主内容 -->
    <div class="main-content">
      <!-- 成功图标 -->
      <div class="success-icon">
        <div class="check-circle">
          <svg width="60" height="60" viewBox="0 0 24 24" fill="none">
            <circle cx="12" cy="12" r="10" fill="#07C160"/>
            <path d="M9 12l2 2 4-4" stroke="white" stroke-width="2" stroke-linecap="round" stroke-linejoin="round"/>
          </svg>
        </div>
      </div>

      <!-- 标题 -->
      <h1 class="title">微信登录成功</h1>
      
      <!-- 用户信息 -->
      <div v-if="userInfo.userName" class="user-info">
        <p class="welcome-text">欢迎回来，{{ userInfo.userName }}！</p>
        <p v-if="userInfo.tenantName" class="tenant-text">租户：{{ userInfo.tenantName }}</p>
      </div>

      <!-- 加载状态 -->
      <div v-if="loading" class="loading-container">
        <div class="loading-spinner">
          <div class="spinner"></div>
        </div>
        <p class="loading-text">正在验证登录信息...</p>
      </div>

      <!-- 倒计时 -->
      <div v-if="!loading && !error" class="countdown-container">
        <p class="countdown-text">
          {{ countdown }} 秒后自动进入系统
        </p>
        <div class="progress-bar">
          <div class="progress-fill" :style="{ width: progressWidth + '%' }"></div>
        </div>
      </div>

      <!-- 错误信息 -->
      <div v-if="error" class="error-container">
        <div class="error-icon">
          <svg width="40" height="40" viewBox="0 0 24 24" fill="none">
            <circle cx="12" cy="12" r="10" fill="#FF4D4F"/>
            <path d="M15 9l-6 6M9 9l6 6" stroke="white" stroke-width="2" stroke-linecap="round"/>
          </svg>
        </div>
        <p class="error-text">{{ error }}</p>
        <button @click="goToLogin" class="retry-btn">返回登录</button>
      </div>
    </div>
  </div>
</template>

<script setup>
import { ref, onMounted, defineOptions } from 'vue'
import { useRouter, useRoute } from 'vue-router'
import { message } from 'ant-design-vue'
import { findUserByToken } from '../utils/cesium.js'

defineOptions({
  name: 'WechatValidate'
})

const router = useRouter()
const route = useRoute()

const loading = ref(true)
const error = ref('')
const countdown = ref(2)
const progressWidth = ref(100)
const userInfo = ref({
  userName: '',
  tenantName: '',
  tenantId: ''
})

// 验证token并获取用户信息
const validateToken = async (token) => {
  try {
    loading.value = true
    
    const response = await findUserByToken({ token: token })
    
    if (response.code === 200 && response.data) {
      const userData = response.data
      
      // 存储登录信息到sessionStorage
      sessionStorage.setItem('userName', userData.name || userData.userName || '')
      sessionStorage.setItem('tenantId', userData.tenantId || '')
      sessionStorage.setItem('userId', userData.id || userData.userId || '')
      sessionStorage.setItem('userTitle', `${userData.name || userData.userName || ''}(${userData.name || userData.userName || ''})`)
      
      // 设置特殊租户标识
      const tenantId = userData.tenantId || ''
      sessionStorage.setItem('isPassStation', tenantId === '000003' ? 'true' : 'false')
      
      // 更新用户信息显示
      userInfo.value = {
        userName: userData.name || userData.userName || userData.username || '',
        tenantName: userData.tenantName || '',
        tenantId: userData.tenantId || ''
      }
      
      loading.value = false
      
      // 开始倒计时
      startCountdown()
      
    } else {
      throw new Error(response.message || '获取用户信息失败')
    }
  } catch (err) {
    console.error('Token验证失败:', err)
    loading.value = false
    error.value = err.message || '登录验证失败，请重新登录'
    message.error(error.value, 3)
  }
}

// 开始倒计时
const startCountdown = () => {
  const timer = setInterval(() => {
    countdown.value--
    progressWidth.value = (countdown.value / 2) * 100
    
    if (countdown.value <= 0) {
      clearInterval(timer)
      // 跳转到主页面，使用replace避免返回
      router.replace({ path: '/scenarioCaseDetails' })
    }
  }, 1000)
}

// 返回登录页面
const goToLogin = () => {
  // 清除可能的错误登录信息
  sessionStorage.clear()
  router.replace({ path: '/login' })
}

onMounted(() => {
  // 从路由参数获取token
  const token = route.query.token || route.params.token
  sessionStorage.setItem('token', token)
  
  // 验证token
  validateToken(token)
})
</script>

<style scoped>
.wechat-validate-container {
  min-height: 100vh;
  background: #f8fffe;
  display: flex;
  align-items: center;
  justify-content: center;
  position: relative;
  overflow: hidden;
  font-family: -apple-system, BlinkMacSystemFont, 'Segoe UI', Roboto, sans-serif;
}

/* 背景装饰 */
.bg-decoration {
  position: absolute;
  top: 0;
  left: 0;
  right: 0;
  bottom: 0;
  opacity: 0.03;
  pointer-events: none;
}

.wechat-logo {
  position: absolute;
  top: 10%;
  right: 10%;
  animation: float 6s ease-in-out infinite;
}

@keyframes float {
  0%, 100% { transform: translateY(0px) rotate(0deg); }
  50% { transform: translateY(-20px) rotate(5deg); }
}

/* 主内容 */
.main-content {
  background: white;
  border-radius: 20px;
  padding: 3rem 2rem;
  text-align: center;
  box-shadow: 0 20px 40px rgba(7, 193, 96, 0.08);
  border: 2px solid rgba(7, 193, 96, 0.1);
  max-width: 400px;
  width: 90%;
  position: relative;
  z-index: 10;
}

/* 成功图标 */
.success-icon {
  margin-bottom: 1.5rem;
}

.check-circle {
  display: inline-block;
  animation: scaleIn 0.5s ease-out;
}

@keyframes scaleIn {
  0% { transform: scale(0); }
  50% { transform: scale(1.1); }
  100% { transform: scale(1); }
}

/* 标题 */
.title {
  font-size: 1.75rem;
  font-weight: 600;
  color: #07C160;
  margin-bottom: 1rem;
  letter-spacing: -0.02em;
}

/* 用户信息 */
.user-info {
  margin-bottom: 2rem;
  padding: 1rem;
  background: rgba(7, 193, 96, 0.05);
  border-radius: 12px;
  border: 1px solid rgba(7, 193, 96, 0.1);
}

.welcome-text {
  font-size: 1.125rem;
  color: #07C160;
  font-weight: 600;
  margin-bottom: 0.5rem;
}

.tenant-text {
  font-size: 0.875rem;
  color: #666;
  margin: 0;
}

/* 加载状态 */
.loading-container {
  padding: 2rem 0;
}

.loading-spinner {
  margin-bottom: 1rem;
}

.spinner {
  width: 40px;
  height: 40px;
  border: 3px solid #f3f3f3;
  border-top: 3px solid #07C160;
  border-radius: 50%;
  animation: spin 1s linear infinite;
  margin: 0 auto;
}

@keyframes spin {
  0% { transform: rotate(0deg); }
  100% { transform: rotate(360deg); }
}

.loading-text {
  color: #666;
  font-size: 0.875rem;
  margin: 0;
}

/* 倒计时 */
.countdown-container {
  padding: 1rem 0;
  background: rgba(7, 193, 96, 0.05);
  border-radius: 12px;
  margin: 1rem 0;
}

.countdown-text {
  font-size: 1rem;
  color: #07C160;
  font-weight: 600;
  margin-bottom: 1rem;
}

.progress-bar {
  width: 80%;
  height: 8px;
  background: rgba(7, 193, 96, 0.15);
  border-radius: 4px;
  overflow: hidden;
  margin: 0 auto;
}

.progress-fill {
  height: 100%;
  background: linear-gradient(90deg, #07C160, #00AC47);
  border-radius: 4px;
  transition: width 1s linear;
  box-shadow: 0 0 10px rgba(7, 193, 96, 0.3);
}

/* 错误状态 */
.error-container {
  padding: 1rem 0;
}

.error-icon {
  margin-bottom: 1rem;
}

.error-text {
  color: #FF4D4F;
  font-size: 0.875rem;
  margin-bottom: 1.5rem;
  line-height: 1.5;
}

.retry-btn {
  background: #07C160;
  color: white;
  border: none;
  padding: 0.75rem 2rem;
  border-radius: 8px;
  font-size: 0.875rem;
  font-weight: 500;
  cursor: pointer;
  transition: all 0.2s ease;
  box-shadow: 0 4px 12px rgba(7, 193, 96, 0.2);
}

.retry-btn:hover {
  background: #00AC47;
  transform: translateY(-1px);
  box-shadow: 0 6px 16px rgba(7, 193, 96, 0.3);
}

.retry-btn:active {
  transform: translateY(0);
}

/* 响应式设计 */
@media (max-width: 480px) {
  .main-content {
    padding: 2rem 1.5rem;
    border-radius: 16px;
  }
  
  .title {
    font-size: 1.5rem;
  }
  
  .wechat-logo {
    display: none;
  }
}
</style>