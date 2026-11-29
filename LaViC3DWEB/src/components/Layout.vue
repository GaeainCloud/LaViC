<template>
  <div >
    <!-- <a-config-provider
    :theme="{
      // token: {
      //   colorPrimary: '#00b96b', 
      // },
    }"
  > -->  
    <!-- <followDialog v-if="modelUrlList.length > 0 && loadSuccess" @changeType="changeEntityType" :modelUrlList="modelUrlList"></followDialog> -->
    <!-- <socketRequest ref="socketRef" v-if="socketUrl && userCheckCampSig && $wayPointViewer" :socketUrl="socketUrl">
    </socketRequest> -->
    <groupEquip></groupEquip>
    <div class="layout-container" style="display: flex;position: relative;">
      
      
      <div class="layout-container-leftSilde" 
           v-show="showEntityType.type == 0"
           :class="{ 'sidebar-collapsed': !sidebarExpanded }">
        <div class="sidebar-layout">
          
          <!-- 顶部Logo区域 -->
          <div class="sidebar-header" v-if="isShowLogo">
            <div v-if="sidebarExpanded" class="full-logo-wrap mb-4">
              <img src="../assets/GAEALaViC.png" style="margin-left: -12px;" alt="logo">
              <button class="collapse-toggle daisy-btn daisy-btn-sm daisy-btn-circle daisy-btn-ghost p-1" title="收回侧栏" @click="toggleSidebar">
                <img src="/img/sildeBar/sildeBarBlack.svg" alt="">
              </button>
            </div>
            <div v-else class="collapsed-logo">
              <div class="collapsed-logo-wrap" @click="toggleSidebar">
                <img class="logo-image" src="/img/logo.png" alt="logo">
                <button class="expand-overlay daisy-btn daisy-btn-sm daisy-btn-circle daisy-btn-ghost p-1" title="展开侧栏" @click.stop="toggleSidebar">
                  <img src="/img/sildeBar/sildeBarBlack.svg" alt="expand">
                </button>
              </div>
            </div>
          </div>

          <!-- 可滚动的内容区域 -->
          <div class="sidebar-content">
            <!-- 展示所有的运行样式 -->
            <a-menu @click="handleClick" 
                    v-model:selectedKeys="selectedKeys" 
                    mode="inline"
                    :inlineCollapsed="!sidebarExpanded"
                    class="sidebar-menu">
              <div>
                <a-menu-item key="10" v-if="isShowAI && !isSuperAdminUser" title="AI">
                  <template #icon>
                    <i class="fas fa-robot"></i>
                  </template>
                  AI
                </a-menu-item>
                <a-sub-menu v-if="currentMode === 'developer' && !isSuperAdminUser" key="sub1" title="建模">
                  <template #icon>
                    <i class="fas fa-cogs"></i>
                  </template>
                  <template #title>
                    <span>
                      建模
                    </span>
                  </template>
                  <a-menu-item key="12-1" title="我的模型">我的模型</a-menu-item>
                  <a-menu-item  key="12-2" title="模型案例">模型案例</a-menu-item>
                </a-sub-menu>
                <a-menu-item key="12-1" v-else-if="!isSuperAdminUser" title="建模">
                  <template #icon>
                    <i class="fas fa-cogs"></i>
                  </template>
                  <span>
                    建模
                  </span>
                </a-menu-item>
                <a-sub-menu v-if="currentMode === 'developer' && !isSuperAdminUser" key="sub2" title="实例">
                  <template #icon>
                    <i class="fas fa-cube"></i>
                  </template>
                  <template #title>
                    <span>
                      实例
                    </span>
                  </template>
                  <a-menu-item key="2" title="我的实例">我的实例</a-menu-item>
                  <a-menu-item key="2-1" title="编队编成">编队编成</a-menu-item>
                </a-sub-menu>
                <a-sub-menu key="sub3" v-if="currentMode === 'developer' && !isSuperAdminUser" title="想定">
                  <template #icon>
                    <i class="fas fa-project-diagram"></i>
                  </template>
                  <template #title>
                    <span>
                      想定
                    </span>
                  </template>
                  <a-menu-item key="1-2" title="我的想定">我的想定</a-menu-item>
                  <a-menu-item key="1-1" title="想定案例">想定案例</a-menu-item>
                </a-sub-menu>
                <a-menu-item v-else-if="!isSuperAdminUser" key="1-2" title="想定">
                  <template #icon>
                    <i class="fas fa-project-diagram"></i>
                  </template>
                  <span>想定</span>
                </a-menu-item>
                <a-sub-menu  v-if="currentMode === 'developer' && !isSuperAdminUser" key="sub4" title="运行">
                  <template #icon>
                    <i class="fas fa-play-circle"></i>
                  </template>
                  <template #title>
                    <span>
                      运行
                    </span>
                  </template>
                  <a-menu-item key="7-1" title="实验配置">实验配置</a-menu-item>
                  <!-- <a-menu-item key="7-2">批次</a-menu-item> -->
                  <a-menu-item key="7-3" title="运行记录">运行记录</a-menu-item>
                </a-sub-menu>
                <a-menu-item v-else-if="!isSuperAdminUser" key="7-3" title="运行记录">
                  <template #icon>
                    <i class="fas fa-play-circle"></i>
                  </template>
                  <span>运行</span>
                </a-menu-item>

                <a-sub-menu v-if="currentMode === 'developer' && !isSuperAdminUser" key="sub5" title="评估">
                  <template #icon>
                    <i class="fas fa-chart-line"></i>
                  </template>
                  <template #title>
                    <span>
                      评估
                    </span>
                  </template>
                  <!-- <a-menu-item key="9-1">评估算子</a-menu-item> -->
                  <a-menu-item key="9" title="评估方案">评估方案</a-menu-item>
                  <!-- <a-menu-item key="9-3">评估应用</a-menu-item> -->
                </a-sub-menu>
                <a-sub-menu v-if="currentMode === 'developer' && !isSuperAdminUser" key="sub6" title="扩展">
                  <template #icon>
                    <i class="fas fa-puzzle-piece"></i>
                  </template>
                  <template #title>
                    <span>
                      扩展
                    </span>
                  </template>
                  <!-- <a-menu-item key="13-1">我的插件</a-menu-item> -->
                  <a-menu-item key="13-2" title="插件商店">插件商店</a-menu-item>
                  <!-- <a-menu-item key="13-3">开发者API</a-menu-item> -->
                </a-sub-menu>
                <a-menu-item v-if="!isSuperAdminUser" key="learning" title="强化学习">
                  <template #icon>
                    <i class="fas fa-brain"></i>
                  </template>
                  <span>
                    强化学习
                  </span>
                </a-menu-item>
                <a-menu-item v-if="!isSuperAdminUser" key="3" title="帮助">
                  <template #icon>
                    <i class="fas fa-question-circle"></i>
                  </template>
                  <span>
                    帮助
                  </span>
                </a-menu-item>
                <a-sub-menu v-if="isSuperAdminUser" key="sub_admin" title="用户管理">
                  <template #icon>
                    <i class="fas fa-user-shield"></i>
                  </template>
                  <template #title>
                    <span>
                      用户管理
                    </span>
                  </template>
                  <a-menu-item key="20-1" title="租户管理">租户管理</a-menu-item>
                  <a-menu-item key="20-2" title="用户管理">用户管理</a-menu-item>
                </a-sub-menu>
                <a-menu-item v-if="isSuperAdminUser" key="20-3" title="参与方">
                  <template #icon>
                    <i class="fas fa-question-circle"></i>
                  </template>
                  <span>
                    参与方
                  </span>
                </a-menu-item>
              </div>
            </a-menu>

            <!-- 最近打开区域 -->
            <!-- <div class="recent-section" v-if="recentItems.length > 0">
              <ul class="daisy-list daisy-bg-base-100 daisy-rounded-box daisy-shadow-md">
                <li class="p-3 pb-2 opacity-60 tracking-wide">
                  <i class="fas fa-clock mr-1"></i>
                  最近打开
                </li>
                
                <li 
                  v-for="item in recentItems" 
                  :key="item.id"
                  class="daisy-list-row recent-item-clickable"
                  @click="handleRecentItemClick(item)"
                >
                  <div class="recent-item-icon-wrapper">
                    <div class="recent-item-icon" :class="getIconClass(item.type)">
                      <i :class="item.icon"></i>
                    </div>
                  </div>
                  <div class="flex-1">
                    <div class="recent-item-title">{{ item.title }}</div>
                    <div class="text-xs uppercase font-semibold opacity-60">{{ item.time }}</div>
                  </div>
                </li>
              </ul>
            </div> -->
          </div>

          <!-- 用户信息和设置按钮 -->
          <div class="sidebar-footer">
            <div v-if="sidebarExpanded" class="daisy-user-settings flex items-center justify-between px-2 py-3">
              <div class="flex items-center">
                <div class="daisy-avatar daisy-avatar-sm rounded-full">
                  <div class="w-8 h-8 rounded-full bg-primary items-center justify-center" style="display: flex;">
                    <i class="fas fa-user text-white"></i>
                  </div>
                </div>
                <span class="ml-2 text-sm font-medium "
                  style="max-width: 70px;overflow: hidden;text-overflow: ellipsis;white-space: nowrap;"
                  :title="username">{{ username }}</span>
              </div>
              <a-popover placement="top" trigger="click">
                <template #content>
                  <div>
                    <div class="mb-3" v-if="!isSuperAdminUser">
                      <div class="daisy-join">
                        <button class="daisy-btn daisy-btn-sm daisy-join-item" 
                          :class="{ 'daisy-btn-primary': currentMode === 'standard'}"
                          @click="switchMode('standard')">标准模式</button>
                        <button class="daisy-btn daisy-btn-sm daisy-join-item" 
                          :class="{ 'daisy-btn-primary': currentMode === 'developer'}"
                          @click="switchMode('developer')">开发者模式</button>
                      </div>
                    </div>
                    <div class="mb-3">
                      <div class="font-semibold mb-2">图层切换</div>
                      <a-select
                        v-model:value="selectedBaseLayer"
                        @change="handleLayerChange"
                        style="width: 100%"
                      >
                        <a-select-option value="satellite">卫星图层</a-select-option>
                        <a-select-option value="white">白色图层</a-select-option>
                        <a-select-option value="dark">黑色图层</a-select-option>
                      </a-select>
                    </div>
                    <button class="w-full daisy-btn daisy-btn-sm daisy-btn-error daisy-btn-outline mb-2"
                      @click="handleLogout">
                      <i class="fas fa-sign-out-alt"></i>
                      退出登录
                    </button>
                    <button @click="toggleServerMonitor" v-if="serviceStatus"
                      class="w-full daisy-btn daisy-btn-sm daisy-btn-outline daisy-btn-success">
                      <i class="fas fa-check-circle"></i>
                      运行中
                    </button>
                    <button @click="toggleServerMonitor" v-else
                      class="w-full daisy-btn daisy-btn-sm daisy-btn-outline daisy-btn-error">
                      <i class="fas fa-exclamation-circle"></i>
                      服务状态异常
                    </button>
                  </div>
                  <div class="copyRight" v-if="isShowLogo">
                    <p>{{ versionNo + '&nbsp;&nbsp;' + releaseDate }}</p>
                    <p><span>Copyright©&nbsp;&nbsp;</span> <span>{{ yearSpan }}</span></p>
                    <p>北京云中盖娅科技有限公司</p>
                  </div>
                </template>
                <button type="link" class="daisy-btn daisy-btn-sm daisy-btn-ghost">
                  <i class="fas fa-cog text-base"></i>
                </button>
              </a-popover>
            </div>
            <div v-else class="flex flex-col items-center gap-3 py-3">
              <a-popover placement="left" trigger="click">
                <template #content>
                  <div>
                    <div class="mb-3" v-if="!isSuperAdminUser">
                      <div class="daisy-join">
                        <button class="daisy-btn daisy-btn-sm daisy-join-item" 
                          :class="{ 'daisy-btn-primary': currentMode === 'standard'}"
                          @click="switchMode('standard')">标准模式</button>
                        <button class="daisy-btn daisy-btn-sm daisy-join-item" 
                          :class="{ 'daisy-btn-primary': currentMode === 'developer'}"
                          @click="switchMode('developer')">开发者模式</button>
                      </div>
                    </div>
                    <div class="mb-3">
                      <div class="font-semibold mb-2">图层切换</div>
                      <a-select
                        v-model:value="selectedBaseLayer"
                        @change="handleLayerChange"
                        style="width: 100%"
                      >
                        <a-select-option value="satellite">卫星图层</a-select-option>
                        <a-select-option value="white">白色图层</a-select-option>
                        <a-select-option value="dark">黑色图层</a-select-option>
                      </a-select>
                    </div>
                    <button class="w-full daisy-btn daisy-btn-sm daisy-btn-error daisy-btn-outline mb-2"
                      @click="handleLogout">
                      <i class="fas fa-sign-out-alt"></i>
                      退出登录
                    </button>
                    <button @click="toggleServerMonitor" v-if="serviceStatus"
                      class="w-full daisy-btn daisy-btn-sm daisy-btn-outline daisy-btn-success">
                      <i class="fas fa-check-circle"></i>
                      运行中
                    </button>
                    <button @click="toggleServerMonitor" v-else
                      class="w-full daisy-btn daisy-btn-sm daisy-btn-outline daisy-btn-error">
                      <i class="fas fa-exclamation-circle"></i>
                      服务状态异常
                    </button>
                    <div class="copyRight" v-if="isShowLogo">
                      <p>{{ versionNo + '&nbsp;&nbsp;' + releaseDate }}</p>
                      <p><span>Copyright©&nbsp;&nbsp;</span> <span>{{ yearSpan }}</span></p>
                      <p>北京云中盖娅科技有限公司</p>
                    </div>
                  </div>
                </template>
                <button type="link" class="daisy-btn daisy-btn-sm daisy-btn-ghost">
                  <i class="fas fa-cog text-base"></i>
                </button>
              </a-popover>
              <a-tooltip :title="username">
                <button type="link" class="daisy-btn daisy-btn-sm daisy-btn-ghost">
                  <i class="fas fa-user text-base"></i>
                </button>
              </a-tooltip>
            </div>
          </div>
        </div>
      </div>
      <div class="flex w-full">
        <a-layout 
          :style="{
            'overflow-y': 'hidden',
            'width': showChatAssistant ? `calc(${100 - chatAssistantWidth}% - ${sidebarExpanded ? '180px' : '60px'})` : `calc(100% - ${sidebarExpanded ? '180px' : '60px'})`,
            'transition': 'width 0.3s ease'
          }">
          <router-view v-slot="{ Component, route }">
            <transition name="route-fade" appear>
              <keep-alive :include="cachedViews" :exclude="excludeViews">
                <Suspense>
                  <template #default>
                    <!-- 对 situationPage 忽略 query 变化，避免重挂载导致白屏 -->
                    <component :is="Component" :key="route.path.includes('situationPage') ? route.path : route.fullPath" />
                  </template>
                  <template #fallback>
                    <transition name="fade" appear>
                      <div class="route-loading" role="status" aria-live="polite">
                        <svg class="route-loading-svg" viewBox="0 0 50 50" xmlns="http://www.w3.org/2000/svg" aria-label="Loading">
                          <circle cx="25" cy="25" r="20" fill="none" stroke="currentColor" stroke-width="4" stroke-linecap="round">
                            <animate attributeName="stroke-dasharray" values="1,200;90,200;90,200" keyTimes="0;0.5;1" dur="1.4s" repeatCount="indefinite" />
                            <animate attributeName="stroke-dashoffset" values="0;-35;-124" dur="1.4s" repeatCount="indefinite" />
                          </circle>
                          <animateTransform attributeName="transform" type="rotate" from="0 25 25" to="360 25 25" dur="1.2s" repeatCount="indefinite" />
                        </svg>
                        <div class="route-loading-text">正在载入页面…</div>
                      </div>
                    </transition>
                  </template>
                </Suspense>
              </keep-alive>
            </transition>
          </router-view>
          <!-- 全局导航覆盖层：在路由切换时统一显示，避免白屏与时长不一致的主观感受 -->
          <transition name="nav-fade" appear>
            <div v-if="isNavigating" class="nav-overlay" role="status" aria-live="polite">
              <div class="nav-grid"></div>
              <div class="nav-holo">
                <div class="nav-radar">
                  <div class="nav-radar-sweep"></div>
                </div>
                <div class="nav-orbit nav-orbit-1"><span class="dot"></span></div>
                <div class="nav-orbit nav-orbit-2"><span class="dot"></span></div>
                <div class="nav-orbit nav-orbit-3"><span class="dot"></span></div>
                <div class="nav-label">正在切换页面…</div>
              </div>
              <div class="nav-progress">
                <div class="nav-progress-bar">
            <img class="nav-progress-plane" src="/img/cc-plane1.svg" alt="plane" />
                </div>
              </div>
            </div>
          </transition>
          <div v-if="currentMode === 'developer' && tenantId !== '000000'" :style="{'width': showChatAssistant ? `calc(${100 - chatAssistantWidth}% - ${sidebarExpanded ? '180px' : '60px'})` : `calc(100% - ${sidebarExpanded ? '180px' : '60px'})`,}" style="height: 100%;background-color: rgba(255, 255, 255, 0.3);backdrop-filter: blur(10px);-webkit-backdrop-filter: blur(10px);position: absolute;top: 0;z-index: 1000;right: 0;" ></div>
        </a-layout>
        <!-- AI助手面板过渡动画 -->
        <transition name="chat-assistant-slide" mode="out-in">
          <LayoutScenarioCaseDetails 
            v-if="showChatAssistant && !isInScenarioCaseDetailsPage" 
            @closeChatAssistant="toggleChatAssistant" 
            @updateWidth="updateChatAssistantWidth" 
            :chatAssistantWidth="chatAssistantWidth" 
          />
        </transition>
      </div>
    </div>
    <!-- 代码调试 -->
    <div v-if="heightStyle !== 100" class="footerStyle" :style="{ height: (100 - heightStyle) + 'vh' }">
      <div class="dragLine" @mousedown="onMouseDown"></div>
      <DebugList class="DebugClass" />
    </div>
    <!-- 退出登录确认对话框 -->
    <dialog id="logout_confirm_modal" class="daisy-modal">
      <div class="daisy-modal-box">
        <div class="daisy-flex daisy-flex-col daisy-items-center daisy-gap-4">
          <div class="flex gap-4 items-center  mb-4">
            <div class="daisy-text-warning daisy-text-6xl">
              <i class="fas fa-exclamation-triangle"></i>
            </div>
            <h3 class="daisy-text-lg daisy-font-bold daisy-text-base-content">确认退出登录吗？</h3>
          </div>
          <p class="daisy-text-base-content daisy-text-center">
            退出后将需要重新登录才能访问系统。
          </p>
        </div>
        <div class="daisy-modal-action daisy-mt-6">
          <button class="daisy-btn daisy-btn-error daisy-btn-outline" @click="logoOut">
            <i class="fas fa-sign-out-alt daisy-mr-2"></i>
            确认退出
          </button>
          <button class="daisy-btn" @click="handleCloseLogout">
            <i class="fas fa-times daisy-mr-2"></i>
            取消
          </button>
        </div>
      </div>
    </dialog>
    <div v-show="loadOver" >
      <ServerMonitor @closeServerDrawer="() => { loadOver = false }"
      @updateServiceStatus="updateServiceStatus" ref="serverMonitorRef" :loadOver="loadOver" />
    </div>
    
    <!-- 聊天助手悬浮按钮过渡动画 -->
    <transition v-if="isShowAI" name="chat-button-fade">
      <div 
        v-if="!showChatAssistant && !isInScenarioCaseDetailsPage"
        class="chat-assistant-button bg-primary hover:scale-105 transition-all duration-300"
        @click="toggleChatAssistant"
        :class="{ 'active': showChatAssistant }">
        <i class="fas fa-robot"></i>
        <div class="button-text">AI助手</div>
      </div>
    </transition>
  </div>
</template>

<script setup>
import { onMounted, onUnmounted, ref, watch, computed } from "vue"
// import addConfig from "./addConfig.vue";
// import operateModule from "./operateModule.vue";
// import CesiumModule from "../views/CesiumModule.vue";
import { getVersion, getCampByUser, findUserByToken, getSimulationById, getAllCamp, updateSysMode, updateMapLayer } from '../utils/cesium.js'
import { isSuperAdmin,getAllRole } from '../utils/api.js'
import { getSimulationReviewRange } from '../utils/agent89Model.js'
import { message } from 'ant-design-vue';
// import followDialog from "./cesiumVue/followDialog.vue";
import groupEquip from "./formationVue/groupEquip.vue";
import socketRequest from '../views/socketRequest.vue';
// import Assessment from '../views/Assessment/AssessmentList.vue'
import DebugList from '../views/debug/DebugList.vue'
//初始加载左侧菜单
import processDataById from '/public/js/rootShow/index.js';
// import { color } from "echarts";
import deepCopy from '/public/js/deepCopy.js';//深拷贝
import { useStore } from 'vuex';
import { useRouter } from 'vue-router';
import ServerMonitor from '../components/ServerMonitor.vue';
import LayoutScenarioCaseDetails from './scenarioManager/Layout_scenarioCaseDetails.vue';

const router = useRouter();
// 全局导航覆盖层状态：在路由切换期间显示，保证至少一定时长的过渡体验
const isNavigating = ref(false)
let navStartAt = 0
const MIN_NAV_MS = 500
let navHideTimer = null
let removeNavBeforeEach = null
let removeNavAfterEach = null
let removeNavOnError = null

// 不参与 keep-alive 缓存的页面组件名称
const excludeViews = ['situationPage', 'agentEditPage']
// 显式提供 include 列表，避免模板引用未定义变量导致渲染错误
// 留空表示不限定缓存白名单，由 excludeViews 控制不缓存页面
const cachedViews = []

// 防止重复注册（开发环境热更新或组件重复挂载时）
const clearNavHideTimer = () => {
  if (navHideTimer) {
    clearTimeout(navHideTimer)
    navHideTimer = null
  }
}

onMounted(() => {
  removeNavBeforeEach = router.beforeEach((to, from, next) => {
    clearNavHideTimer()
    navStartAt = performance.now()
    // 浠呭湪璺緞鍙樺寲鏃舵樉绀鸿繃娓★紱鍚屼竴璺緞鐨?query 鍙樻洿鎴栨樉寮忛潤榛樺鑸笉鏄剧ず杩囨浮
    const samePath = to.path === from.path
    const silent = to.query && (to.query.silentNav === '1' || to.query._silent === '1')
    isNavigating.value = !(samePath || silent)
    next()
  })

  removeNavAfterEach = router.afterEach(() => {
    clearNavHideTimer()
    const elapsed = performance.now() - navStartAt
    const remain = MIN_NAV_MS - elapsed
    if (remain > 0) {
      navHideTimer = setTimeout(() => {
        isNavigating.value = false
        navHideTimer = null
      }, remain)
    } else {
      isNavigating.value = false
    }
  })

  removeNavOnError = router.onError(() => {
    clearNavHideTimer()
    isNavigating.value = false
  })
})

onUnmounted(() => {
  clearNavHideTimer()
  isNavigating.value = false
  removeNavBeforeEach?.()
  removeNavAfterEach?.()
  removeNavOnError?.()
  removeNavBeforeEach = null
  removeNavAfterEach = null
  removeNavOnError = null
})

const tenantId = sessionStorage.getItem('tenantId')

const store = useStore(); // 获取 Vuex store 实例
const username = sessionStorage.getItem('userTitle')
const isDarkMode = ref(false)

// 聊天助手相关状态
const showChatAssistant = ref(false)
const chatAssistantWidth = ref(25) // 聊天助手占据的屏幕宽度百分比
// 基础图层选择状态，默认黑色图层（与 RightToolBar.vue 一致）
const selectedBaseLayer = ref('dark')
const isShowLogo = ref(!!window.isShowLogo)
const isShowAI = ref(!!window.isShowAI)
const STEREO_PERCEPTION_ON_FLAG = '__STEREO_PERCEPTION_DOMAIN_ON__'
const STEREO_PERCEPTION_OFF_FLAG = '__STEREO_PERCEPTION_DOMAIN_OFF__'

const parseSimulationLineAndStereo = (userData = {}) => {
  const rawList = Array.isArray(userData.simulationLine) ? userData.simulationLine.map(item => String(item)) : []
  const hasOnFlag = rawList.includes(STEREO_PERCEPTION_ON_FLAG)
  const hasOffFlag = rawList.includes(STEREO_PERCEPTION_OFF_FLAG)
  const lineTypes = rawList.filter(item => item !== STEREO_PERCEPTION_ON_FLAG && item !== STEREO_PERCEPTION_OFF_FLAG)

  let showStereoPerceptionDomain
  if (hasOnFlag) {
    showStereoPerceptionDomain = true
  } else if (hasOffFlag) {
    showStereoPerceptionDomain = false
  } else {
    const stereoSettingRaw = userData.showStereoPerceptionDomain
    showStereoPerceptionDomain = stereoSettingRaw === undefined || stereoSettingRaw === null
      ? true
      : (stereoSettingRaw === true || stereoSettingRaw === 'true' || stereoSettingRaw === 1 || stereoSettingRaw === '1')
  }

  return { lineTypes, showStereoPerceptionDomain }
}

// 模式切换状态
const currentMode = ref('standard') // 'standard' | 'developer'

// 侧边栏展开状态
const sidebarExpanded = ref(true)

// 最近打开的项目数据
const recentItems = ref([
  {
    id: 1,
    title: '防空导想定',
    time: '30分钟前',
    icon: 'fas fa-file-alt',
    type: 'scenario',
    path: '/scenarioTable'
  },
  {
    id: 2,
    title: '导弹系统模型',
    time: '2小时前',
    icon: 'fas fa-cube',
    type: 'model',
    path: '/mineModelList'
  },
  {
    id: 3,
    title: '海上搜救想定',
    time: '1天前',
    icon: 'fas fa-file-alt',
    type: 'scenario',
    path: '/scenarioTable'
  },
  {
    id: 4,
    title: '构建机模型',
    time: '3天前',
    icon: 'fas fa-cog',
    type: 'model',
    path: '/mineModelList'
  }
])

// 点击最近打开项目
const handleRecentItemClick = (item) => {
  // 根据项目类型执行不同的跳转逻辑
  router.push(item.path)
  
  // 更新最近访问时间
  item.time = '刚刚'
  
  // 将该项目移到列表顶部
  const index = recentItems.value.findIndex(i => i.id === item.id)
  if (index > 0) {
    recentItems.value.splice(index, 1)
    recentItems.value.unshift(item)
  }
}

// 根据类型获取图标样式类
const getIconClass = (type) => {
  switch (type) {
    case 'scenario':
      return 'icon-scenario'
    case 'model':
      return 'icon-model'
    default:
      return 'icon-default'
  }
}

// 判断是否在 scenarioCaseDetails 页面或其子页面
const isInScenarioCaseDetailsPage = computed(() => {
  return router.currentRoute.value.path.includes('scenarioCaseDetails')
})

// 切换聊天助手显示状态
const toggleChatAssistant = () => {
  showChatAssistant.value = !showChatAssistant.value
  
  // 更新CSS变量以调整实例详情面板位置
  updateInstanceDetailPanelPosition()
  
  // 当打开AI助手面板时，给一点延迟让动画更流畅
  if (showChatAssistant.value) {
    // 可以在这里添加打开时的额外逻辑
    console.log('AI助手面板正在打开...')
  } else {
    // 可以在这里添加关闭时的额外逻辑
    console.log('AI助手面板正在关闭...')
  }
}

// 更新聊天助手宽度
const updateChatAssistantWidth = (newWidth) => {
  chatAssistantWidth.value = newWidth
  // 更新CSS变量以调整实例详情面板位置
  updateInstanceDetailPanelPosition()
}

// 更新实例详情面板位置的CSS变量
const updateInstanceDetailPanelPosition = () => {
  const offset = showChatAssistant.value 
    ? `calc(${chatAssistantWidth.value}% + 10px)` 
    : '10px'
  document.documentElement.style.setProperty('--chat-assistant-offset', offset)
  // 当聊天助手打开时，增加额外间距；关闭时不影响默认边距
  const gap = showChatAssistant.value ? '8px' : '0px'
  document.documentElement.style.setProperty('--chat-assistant-gap', gap)
}

// 切换侧边栏展开状态
const toggleSidebar = () => {
  sidebarExpanded.value = !sidebarExpanded.value
}

// 切换运行模式
const switchMode = (mode) => {
  store.commit('SET_userCurrentMode', mode)
  if (currentMode.value === mode) return;
  updateSysMode({
    mode: mode
  }).then(res => {
    if(res.code === 200) {
      // message.success('切换成功');
      // 根据模式显示相应的功能
      if (mode === 'developer') {
        // 开发者模式可以启用额外的调试功能

      } else {
        store.commit('SET_debugDataVis', false);
      }
      message.success(`已切换到${mode === 'standard' ? '标准' : '开发者'}模式`);
      currentMode.value = mode;
    }
  })
  
  
}

// 切换主题
// const toggleTheme = (dark) => {
//   isDarkMode.value = dark
//   document.documentElement.setAttribute('data-theme', dark ? 'gaea-dark' : 'gaea')
// }

const reviewdata = ref('')
let socketUrl = ref('')
let socketRef = ref(null)
let agentStyleList = ref([]);
let showEntityType = ref({
  type: 0,
  id: ''
})
let selectedKeys = ref([])
let $wayPointViewer = ref(null)
// let collapsed = ref(false)
let openScenarios = ref('')
const listValue = ref({})
let userCheckCampSig = ref(null)
let isShowRunTree = ref(true)
let isInitUser = ref(0)
// 超级管理员可见的“用户管理”菜单控制
const isSuperAdminUser = ref(false)

watch(() => store.getters.getMenuSelectedKeys, (newVal) => {
  selectedKeys.value = newVal
})

//监听用户选中的想定
watch(() => store.getters.getopenScenarios, async (newVal) => {
  openScenarios.value = newVal
  if (newVal) {
    getParentIdByPlan(newVal);
  } else {
    // delCesium()
  }
})

// 监听参与方
watch(() => store.getters.getUserCheckCampSig, (newVal) => {
  if (newVal) {
    isShowRunTree.value = false
    userCheckCampSig.value = deepCopy(store.getters.getUserCheckCampSig)
    setTimeout(() => {
      isShowRunTree.value = true
    }, 10)
  } else {
    isShowRunTree.value = false
  }
})

// 监听显示的是否是情报板或者是动作版
watch(() => store.getters.getShowEntityType, (newVal) => {
  showEntityType.value = newVal
})

let heightStyle = ref(100)
//监听是否为debug模式
watch(() => store.getters.getdebugDataVis, (newValue) => {
  if (newValue) {
    heightStyle.value = 65
  } else {
    heightStyle.value = 100
  }
})

//监听路由来改变菜单的选中
watch(() => router.currentRoute.value.path, (newPath, oldPath) => {
  // 检查是否从各个页面离开到其他页面（非相关跳转）
  
  // 检查 mineModelList 缓存清理
  const isLeavingMineModelList = oldPath && oldPath.includes('mineModelList') && 
                                  !newPath.includes('mineModelList') && 
                                  !newPath.includes('mineModelList_ModelInfoDetails') &&
                                  !newPath.includes('environmentAssetDetail') &&
                                  !newPath.includes('agentEditPage');
  if (isLeavingMineModelList) {
    const navigationSource = sessionStorage.getItem('navigationSource');
    if (navigationSource !== 'mineModelList') {
      store.commit('CLEAR_mineModelListCache');
      console.log('从mineModelList通过菜单导航离开，清空缓存');
    }
    sessionStorage.removeItem('navigationSource');
  }
  
  // 检查 scenarioTable 缓存清理
  const isLeavingScenarioTable = oldPath && oldPath.includes('scenarioTable') && 
                                  !newPath.includes('scenarioTable') && 
                                  !newPath.includes('situationPage');
  if (isLeavingScenarioTable) {
    const fromScenarioTable = sessionStorage.getItem('fromScenarioTable');
    if (!fromScenarioTable) {
      store.commit('CLEAR_scenarioTableCache');
      console.log('从scenarioTable通过菜单导航离开，清空缓存');
    }
    // 清理标记（如果不是跳转到 situationPage）
    if (!newPath.includes('situationPage')) {
      sessionStorage.removeItem('fromScenarioTable');
    }
  }
  
  // 检查 DoEDetails 缓存清理
  const isLeavingDoEDetails = oldPath && oldPath.includes('DoEDetails') && 
                              !newPath.includes('DoEDetails') && 
                              !newPath.includes('situationPage');
  if (isLeavingDoEDetails) {
    const reviewNavSource = sessionStorage.getItem('reviewNavSource');
    if (reviewNavSource !== 'doeDetails') {
      store.commit('CLEAR_doeDetailsCache');
      console.log('从DoEDetails通过菜单导航离开，清空缓存');
    }
    // 清理标记（如果不是跳转到 situationPage）
    if (!newPath.includes('situationPage')) {
      sessionStorage.removeItem('reviewNavSource');
    }
  }
  
  if (newPath.includes('DoEDetails')) {
    selectedKeys.value = ['7-3']
  } else if (newPath.includes('DoeBatchList')) {
    selectedKeys.value = ['7-2']
  } else if (newPath.includes('DoEList')) {
    selectedKeys.value = ['7-1']
  } else if (newPath.includes('AIHub')) {
    selectedKeys.value = ['10']
  } else if (newPath.includes('scenarioTable')) {
    selectedKeys.value = ['1-2']
  } else if (newPath.includes('extendStory')) {
    selectedKeys.value = ['13-2']
  } else if (newPath.includes('myPlugin')) {
    selectedKeys.value = ['13-1']
  } else if (newPath.includes('developerAPI')) {
    selectedKeys.value = ['13-3']
  } else if (newPath.includes('mineModelList')) {
    selectedKeys.value = ['12-1']
  } else if (newPath.includes('environmentAssetDetail')) {
    selectedKeys.value = ['12-1']
  } else if (newPath.includes('agentModelList')) {
    selectedKeys.value = ['12-2']
  } else if (newPath.includes('scenarioCaseDetails')) {
    selectedKeys.value = ['10']
  } else if (newPath.includes('scenarioCaseList')) {
    selectedKeys.value = ['1-1']
  } else if (newPath.includes('situationPage')) {
    selectedKeys.value = ['10-1']
    // 当进入situationPage时，自动收回左侧菜单栏
    sidebarExpanded.value = false
  }

  // 检查是否从 situationPage 退出，如果是则展开侧边栏
  const isLeavingSituationPage = oldPath && oldPath.includes('situationPage') && 
                                 !newPath.includes('situationPage');
  if (isLeavingSituationPage) {
    // 当退出situationPage时，自动展开左侧菜单栏
    sidebarExpanded.value = true
    // 同步重置显示类型，确保侧边栏可见
    store.commit('SET_showEntityType', { type: 0, id: '' })
  }

  // 将更新后的选中状态同步到store
  store.commit('SET_menuSelectedKeys', selectedKeys.value);
})


// 更新服务状态
const updateServiceStatus = (status) => {
  // status为true表示异常，false表示正常
  serviceStatus.value = !status; // 取反，因为serviceStatus为true表示正常
};

// 处理图层切换（与 RightToolBar.vue 保持一致）
const handleLayerChange = async () => {
  if (window.isOutLine) {
    return
  }
  updateMapLayer({
    mapLayer: selectedBaseLayer.value
  }).then(async res => {
    if (res.code === 200) {
      await switchMapLayer(selectedBaseLayer.value)
      // 广播图层切换事件，通知其他局部viewer
      window.dispatchEvent(new CustomEvent('map-layer-changed', {
        detail: { layer: selectedBaseLayer.value }
      }))
      message.success('已切换图层')
    } else {
      message.error(res.message)
    }
  })
}

// 图层切换逻辑（与 RightToolBar.vue 一致）
const switchMapLayer = async (layerType) => {
  if (window.isOutLine) {
    return
  }
  if (!window.$viewer) {
    // 无 Cesium viewer 时仅更新偏好，跳过地图切换
    console.warn('Cesium viewer 未初始化，已仅更新用户图层偏好')
    return
  }

  try {
    // 若当前图层已匹配，避免重复切换（检查 Mapbox 样式）
    if (window.$viewer.imageryLayers.length > 0) {
      const currentLayer = window.$viewer.imageryLayers.get(0)
      const imageryProvider = currentLayer._imageryProvider
      if (imageryProvider && imageryProvider.constructor.name === 'MapboxStyleImageryProvider') {
        const currentStyleId = imageryProvider._styleId
        const targetStyleId = layerType === 'dark' ? 'dark-v11' : layerType === 'white' ? 'streets-v12' : null
        if (currentStyleId === targetStyleId) {
          console.log(`当前已经是 ${layerType} 图层 (${currentStyleId})，跳过切换`)
          return
        }
      }
    }

    console.log(`开始切换到 ${layerType} 图层...`)
    window.$viewer.imageryLayers.removeAll()

    let imageryProvider
    const mapboxAccessToken = window.mapboxAccessToken
    switch (layerType) {
      case 'satellite':
        console.log('切换到卫星图层')
        try {
          imageryProvider = await Cesium.createWorldImageryAsync()
          console.log('成功加载Ion卫星图层')
        } catch (ionError) {
          console.warn('Ion卫星图层加载失败，使用OpenStreetMap备用图层:', ionError)
          imageryProvider = new Cesium.OpenStreetMapImageryProvider({
            url: 'https://tile.openstreetmap.org/'
          })
        }
        break
      case 'white':
        if (!mapboxAccessToken) break
        console.log('切换到白色图层（街道地图）')
        imageryProvider = new Cesium.MapboxStyleImageryProvider({
          styleId: 'streets-v12',
          username: 'mapbox',
          accessToken: mapboxAccessToken,
          tilesize: 512,
          scaleFactor: true
        })
        break
      case 'dark':
      default:
        if (!mapboxAccessToken) break
        console.log('切换到黑色图层')
        imageryProvider = new Cesium.MapboxStyleImageryProvider({
          styleId: 'dark-v11',
          username: 'mapbox',
          accessToken: mapboxAccessToken,
          tilesize: 512,
          scaleFactor: true
        })
        break
    }

    if (!imageryProvider || typeof imageryProvider.requestImage !== 'function') {
      console.warn('图层提供器无效，回退为 OpenStreetMap')
      imageryProvider = new Cesium.OpenStreetMapImageryProvider({
        url: 'https://tile.openstreetmap.org/'
      })
    }

    const layer = window.$viewer.imageryLayers.addImageryProvider(imageryProvider)
    layer.alpha = 1.0
    layer._userLayerType = layerType
    window.$viewer.scene.requestRender()
    console.log(`图层切换完成: ${layerType}`)
  } catch (error) {
    console.error('图层切换失败:', error)
    try {
      console.log('尝试使用基础图层作为备用...')
      const fallbackProvider = new Cesium.SingleTileImageryProvider({
        url: 'data:image/png;base64,iVBORw0KGgoAAAANSUhEUgAAAAEAAAABCAYAAAAfFcSJAAAADUlEQVR42mNkYPhfDwAChwGA60e6kgAAAABJRU5ErkJggg=='
      })
      const fallbackLayer = window.$viewer.imageryLayers.addImageryProvider(fallbackProvider)
      fallbackLayer._userLayerType = layerType
    } catch (fallbackError) {
      console.error('备用图层也失败了:', fallbackError)
    }
  }
}

//点击退出登录显示弹窗
const handleLogout = () => {
  document.getElementById('logout_confirm_modal').showModal()
}

//点击取消关闭退出登录弹窗
const handleCloseLogout = () => {
  document.getElementById('logout_confirm_modal').close()
}

//点击退出登录
const logoOut = () => {
  sessionStorage.removeItem('userName')
  sessionStorage.removeItem('token')
  sessionStorage.removeItem('tenantId')
  sessionStorage.removeItem('isPassStation')
  sessionStorage.removeItem('setRunningMode')
  router.push({
    path: '/login'
  })
  // 清除所有的 setInterval 定时器
  let id = window.setInterval(() => { }, 0)
  while (id--) {
    window.clearInterval(id)
  }
}

//
const scenChangeisInitUser = () => {
  isInitUser.value = 0
  handldReviewdata()
  setTimeout(() => {
    isInitUser.value = 1
  }, 1200)
}

const ParentIdByPlan = ref('')
const getParentIdByPlan = async (id) => {
  let res = await getSimulationById({ key: id });
  if (res.code === 200) {
    scenChangeisInitUser()
    if (res.data) {
      ParentIdByPlan.value = res.data.simulationName
    } else {
      ParentIdByPlan.value = ''
    }
  } else {
    ParentIdByPlan.value = ''
    message.error(res.message)
  }
}
onMounted(async () => {
  // 初始化模式状态
  const savedMode = localStorage.getItem('systemMode') || 'standard';
  currentMode.value = savedMode;
  store.commit('SET_userCurrentMode', savedMode)
  
  // 根据当前路由设置菜单选中状态
  const currentPath = router.currentRoute.value.path;
  if (currentPath === '/') {
    store.commit('SET_menuSelectedKeys', [])
    selectedKeys.value = []
  } else {
    // 根据当前路径设置对应的菜单选中状态
    if (currentPath.includes('DoEDetails')) {
      selectedKeys.value = ['7-3']
    } else if (currentPath.includes('DoeBatchList')) {
      selectedKeys.value = ['7-2']
    } else if (currentPath.includes('DoEList')) {
      selectedKeys.value = ['7-1']
    } else if (currentPath.includes('AIHub')) {
      selectedKeys.value = ['10']
    } else if (currentPath.includes('scenarioTable')) {
      selectedKeys.value = ['1-2']
    } else if (currentPath.includes('scenarioCaseList')) {
      selectedKeys.value = ['1-1']
     } else if (currentPath.includes('extendStory')) {
      selectedKeys.value = ['13-2']
    } else if (currentPath.includes('myPlugin')) {
      selectedKeys.value = ['13-1']
    } else if (currentPath.includes('developerAPI')) {
      selectedKeys.value = ['13-3']
    } else if (currentPath.includes('mineModelList')) {
      selectedKeys.value = ['12-1']
    } else if (currentPath.includes('agentModelList')) {
      selectedKeys.value = ['12-2']
    } else if (currentPath.includes('scenarioCaseDetails')) {
      selectedKeys.value = ['10']
    } else if (currentPath.includes('exampleTable')) {
      selectedKeys.value = ['2']
    } else if (currentPath.includes('formationCardList')) {
      selectedKeys.value = ['2-1']
    } else if (currentPath.includes('assessmentOperator')) {
      selectedKeys.value = ['9-1']
    } else if (currentPath.includes('assessmentApplication')) {
      selectedKeys.value = ['9-3']
    } else if (currentPath.includes('AssessmentList')) {
      selectedKeys.value = ['9']
    } else if (currentPath.includes('helpPage')) {
      selectedKeys.value = ['3']
    } else if (currentPath.includes('tenantList')) {
      selectedKeys.value = ['20-1']
    } else if (currentPath.includes('situationPage')) {
      selectedKeys.value = ['10-1']
      // 当直接访问situationPage时，自动收回左侧菜单栏
      sidebarExpanded.value = false
    } else {
      // 如果路径不匹配任何已知路由，清空选中状态
      selectedKeys.value = []
    }
    
    // 将初始化的选中状态同步到store
    store.commit('SET_menuSelectedKeys', selectedKeys.value);
  }
  
  getVersionInfo()
  // handleWatchDeleteIcon()
  //获取所有参与方
  await getCampList()
  // setTimeout(async () => {
  getUserStatus()
  //用户权限菜单
  listValue.value = await processDataById(sessionStorage.getItem('tenantId'), 'layout')
  agentStyleList.value = listValue.value.dataArray
  // 检查是否为超级管理员（控制“用户管理”菜单显示）
  try {
    const token = sessionStorage.getItem('token')
    if (token) {
      const res = await isSuperAdmin({ token })
      if (res && res.code === 200) {
        isSuperAdminUser.value = !!res.data
        if (isSuperAdminUser.value) {
          const currentPath = router.currentRoute.value.path
          if (currentPath !== '/tenantList') {
            router.replace('/tenantList')
          }
        }
      }
    }
  } catch (e) {
    console.log('check super admin failed:', e)
  }
  // }, 3000)

  // 检查系统深色模式
  const darkModeMediaQuery = window.matchMedia('(prefers-color-scheme: dark)')
  isDarkMode.value = darkModeMediaQuery.matches

  // 设置初始主题
  document.documentElement.setAttribute('data-theme', isDarkMode.value ? 'gaea-dark' : 'gaea')

  // 监听系统主题变化
  darkModeMediaQuery.addEventListener('change', e => {
    isDarkMode.value = e.matches
    document.documentElement.setAttribute('data-theme', isDarkMode.value ? 'gaea-dark' : 'gaea')
  })
  
  // 初始化实例详情面板位置CSS变量
  updateInstanceDetailPanelPosition()
})

let userCampList = ref([])
//根据用户获取当前用户的参与方，可切换参与方
const getUserCampList = async () => {
  try {
    await getCampByUser().then(res => {
      if (res.code === 200) {
        userCampList.value = res.data.filter(item => item !== null)
        for (const iterator of userCampList.value) {
          if (iterator.isLeader) {
            //如果是上帝视角
            store.commit('SET_userCheckCamp', iterator);
            return
          } else {
            store.commit('SET_userCheckCamp', userCampList.value[0]);
          }
        }
      } else {
        message.error(res.message)
      }
    })
  } catch (error) {
    console.log(error, 'error')
    message.error('获取参与方失败！')
  }
}
getUserCampList()

let versionNo = ref('')
let releaseDate = ref('')
let yearSpan = ref('')
let organization = ref('')
const getVersionInfo = async () => {
  const res = await getVersion()
  if (res.code === 200) {
    if (res.data) {
      organization.value = res.data.organization
      versionNo.value = res.data.versionNo
      releaseDate.value = res.data.releaseDate
      yearSpan.value = res.data.yearSpan
    }
  } else {
    message.error('获取版本信息失败')
  }
}

let CampList = new Map()
const getCampList = async () => {
  getAllCamp().then(res => {
    if (res.code === 200) {
      res.data.map(item => {
        if (!(item === null)) {
          CampList.set(item.campSig, item)
          // 新增：同步所有阵营列表到 Vuex store
          store.commit('SET_allCampList', CampList)
        }
      })
    }
  })
}

//获取所有角色列表
let roleList = ref([])
const getAllRoleList = async () => {
 await getAllRole().then(res => {
    if (res.code === 200) {
      roleList.value = res.data
    }
  })
}

//获取到用户详情
const getUserStatus = () => {
  findUserByToken().then( async res => {
    if (res.code === 200) {
      if(res.data.sysMode) {
        currentMode.value = res.data.sysMode
        store.commit('SET_userCurrentMode', res.data.sysMode)
      }
      // await getAllRoleList()
      // roleList.value
      // debugger
      // 新增：同步用户已保存的基础图层偏好
      if (res.data.mapLayer) {
        selectedBaseLayer.value = res.data.mapLayer
      }
      isInitUser.value = 1
      const { lineTypes, showStereoPerceptionDomain } = parseSimulationLineAndStereo(res.data)
      //获取到用户中选择显示的线
      store.commit('SET_lineTypesShowList', lineTypes);
      store.commit('SET_showStereoPerceptionDomain', showStereoPerceptionDomain)
      store.commit('SET_showMJBIcon', res.data.showMilitaryStandard);
      store.commit('SET_showColorCamp', res.data.enableColor);
      //设置用户权限
      store.commit('SET_userPermission', res.data.roleName)
      let geoList = store.getters.getGeojsonData
      if (res.data.showProtocolStack && store.getters.getCheckCommInsAgentId !== '') {
        geoList.push({
          name: '通信协议栈',
          value: 2
        })
        // 提交 mutation 更新 Vuex 中的数据
        store.commit('SET_GEOJSON_DATA', geoList);
      }
      // if (res.data.subscribe) {
      //   geoList.push({
      //     name: '信息订阅',
      //     value: 6
      //   })
      //   // 提交 mutation 更新 Vuex 中的数据
      //   store.commit('SET_GEOJSON_DATA', geoList);
      // }
    }
  })
}

//加载场景实体的函数
const _initLoadSence = (data, agentId) => {
  //geojson不标准所以循环加载后续可以直接使用cesium加载geojson的方法
  // let flyToPOs = Cesium.Cartesian3.fromDegrees(data.pois[0].poiGeoJSON.features[0].geometry.coordinates[0][0][0],data.pois[0].poiGeoJSON.features[0].geometry.coordinates[0][0][1],10000)
  if (data.pois) {
    for (const iterator of data.pois) {
      let pointList = iterator.poiGeoJSON.features[0].geometry.coordinates[0]
      //获取多边形是否存在
      let getModel = store.getters.getPrimitiveModel
      let polygonEntity = getModel.get(agentId + 'polygonEntity')
      if (!polygonEntity) {
        // 重新添加多边形
        const polygonInstance = new Cesium.GeometryInstance({
          geometry: new Cesium.PolygonGeometry({
            polygonHierarchy: new Cesium.PolygonHierarchy(
              Cesium.Cartesian3.fromDegreesArray(pointList.flat())
            ),
            perPositionHeight: true
          }),
          id: agentId + 'polygonPrimitive'
        });
        polygonEntity = new Cesium.Primitive({
          geometryInstances: polygonInstance,
          appearance: new Cesium.MaterialAppearance({
            material: Cesium.Material.fromType('Color', {
              color: Cesium.Color.RED.withAlpha(0.5)
            })
          })
        });
        //存储进vuex中的primitive对象中
        store.commit('SET_PrimitiveModel', { key: agentId + 'polygonPrimitive', value: polygonEntity })
        window.$viewer.scene.primitives.add(polygonEntity);
      }
      for (let index = 0; index < pointList.length; index++) {
        const element = pointList[index];
        let pos = Cesium.Cartesian3.fromDegrees(element[0], element[1]);
        createPoint(pos, agentId + 'polygonPoint' + index, true)
      }
    }
  }
}

// 创建点的函数
const createPoint = (position, id, isShow) => {
  const pointPrimitives = store.getters.getPointPrimitiveColl;
  const pointWay = pointPrimitives.add({
    id: id,
    name: "agentPoint",
    position: position,
    pixelSize: 8,
    color: Cesium.Color.BLUE,
    show: isShow
  });

  store.commit('SET_PrimitiveModel', { key: id, value: pointWay });
  return pointWay;
};

//导航栏点击事件
const openOodaPage = () => {
  const routeQuery = router.currentRoute.value?.query || {};
  const scenarioSig = routeQuery.simulationSig || routeQuery.ScenarioSig || store.getters.getopenScenarios || openScenarios.value;
  const currentRecordSigMap = store.getters.getCurrentRecordSigMap || {};
  const recordSig = routeQuery.recordSig || currentRecordSigMap[scenarioSig] || '';
  const camp = store.getters.getUserCheckCampSig || {};
  const params = new URLSearchParams();

  if (recordSig) {
    params.set('recordSig', recordSig);
    params.set('isRunning', 'true');
  }
  if (scenarioSig) {
    params.set('ScenarioSig', scenarioSig);
  }
  if (camp.campSig) {
    params.set('campSig', camp.campSig);
  }
  if (camp.iffCode) {
    params.set('iffcode', camp.iffCode);
  }
  if (camp.isLeader !== undefined && camp.isLeader !== null) {
    params.set('isLeader', camp.isLeader);
  }

  const queryString = params.toString();
  const separator = window.oodaPage && window.oodaPage.includes('?') ? '&' : '?';
  window.open(queryString ? `${window.oodaPage}${separator}${queryString}` : window.oodaPage, "_blank");
}

const handleClick = (data) => {
  if (selectedKeys.value === data.key) {
    selectedKeys.value = []
  } else {
    if (data.key === "8") {
      openOodaPage();
      selectedKeys.value.length = 0
    } else {
      selectedKeys.value = [data.key];
    }
  }
  store.commit('SET_menuSelectedKeys', selectedKeys.value)
  setTimeout(() => {
    selectedKeys.value = [data.key]
  }, 10);
  if (data.key === '1-2') {
    router.push('/scenarioTable')
    return
  } else if (data.key === '7-1') {
    router.push('/DoEList')
    return
  } else if (data.key === '7-2') {
    router.push('/DoeBatchList')
    return
  } else if (data.key === '7-3') {
    router.push('/DoEDetails')
    return
  } else if (data.key === '10') {
    // router.push('/AIHub')
    router.push('/scenarioCaseDetails')
    return
  } else if (data.key === '12-1') {
    router.push('/mineModelList')
    return
  } else if (data.key === '12-2') {
    router.push('/agentModelList')
    return
  } else if (data.key === '2') {
    router.push('/exampleTable')
    return
  } else if (data.key === '13-2') {
    router.push('/extendStory')
    return
  } else if (data.key === '2-1') {
    // 跳转到编队编成列表
    router.push('/formationCardList')
    return
  } else if (data.key === '1-1') {
    // 跳转到想定案例
    router.push('/scenarioCaseList')
    return
  } else if (data.key === '9-1') {
    // 跳转到评估算子
    router.push('/assessmentOperator')
    return
  } else if (data.key === '9-3') {
    // 跳转到评估应用
    router.push('/assessmentApplication')
    return
  } else if (data.key === '13-1') {
    // 跳转到我的插件
    router.push('/myPlugin')
    return
  } else if (data.key === '13-3') {
    // 跳转到开发者API
    router.push('/developerAPI')
    return
  } else if (data.key === '9') {
    // 跳转到评估工作流
    router.push('/AssessmentList')
    return
  } else if (data.key === '20-1') {
    // 跳转到租户管理
    router.push('/tenantList')
    return
  } else if (data.key === '20-2') {
    // 跳转到用户管理
    router.push('/userManagement')
    return
  } else if (data.key === '20-3') {
    // 跳转到参与方管理
    router.push('/campTableList')
    return
  } else if (data.key === '3') {
    // 跳转到帮助中心
    router.push('/helpPage')
    return
  }else if (data.key === 'learning') {
    // 跳转到强化学习
    router.push('/learnTable')
    return
  }
}

//获取开始后的状态
const handldReviewdata = async () => {
  //开始回放
  reviewdata.value = store.getters.getReviewData
  if (reviewdata.value) {
    //开始
    // let simulationName = reviewdata.value.split("_")[0]
    // await FlightSchedulehandle(simulationName)
    simulationReviewRange()
    percentInterval.value = setInterval(() => {
      simulationReviewRange()
    }, 5000)
  } else {
    //停止
    clearInterval(percentInterval.value);
  }
}

let reviewValue = ref(0)  //进度值
let reviewPercent = ref(0)  //进度值
const totalDuration = ref(0) //总时长
const isDragging = ref(false); // 是否正在拖动
const percentInterval = ref()

//获取回放进度
const simulationReviewRange = async () => {
  let res = await getSimulationReviewRange()
  if (res.status === 200) {
    totalDuration.value = res.data.time_review_max - res.data.time_review_min
    let reviewPercentValue = ((res.data.time_review_cur - res.data.time_review_min) / totalDuration.value) * 100;
    if (!isDragging.value) {
      reviewValue.value = reviewPercentValue
      reviewPercent.value = Math.round(reviewValue.value)
    }
    if (reviewValue.value === 100) {
      clearInterval(percentInterval.value);
      message.success('回放结束！');
      selectedKeys.value = [3]
    }
  }
}


//处理调试框拖拽
const onMouseDown = (e) => {
  e.preventDefault()
  e.stopPropagation()
  document.addEventListener('mousemove', onMouseMove);
  document.addEventListener('mouseup', onMouseUp);
};

const onMouseMove = (e) => {
  // 获取鼠标位置的 vh 值
  const vh = (e.clientY / window.innerHeight) * 100;
  // if(vh<= 30) {
  //   return
  // }
  if (e.clientY > 0) {
    heightStyle.value = vh
  }
};

const onMouseUp = () => {
  document.removeEventListener('mousemove', onMouseMove);
  document.removeEventListener('mouseup', onMouseUp);
};

// 服务器状态相关
const serviceStatus = ref(false);
const loadOver = ref(false);
const serverMonitorRef = ref(null);

// 切换服务器监控抽屉
const toggleServerMonitor = () => {
  loadOver.value = true;
  setTimeout(() => {
    if (serverMonitorRef.value) {
      const drawerToggle = document.getElementById('my-drawer-4');
      if (drawerToggle) drawerToggle.checked = !drawerToggle.checked;
    }
  }, 0);
};

</script>

<style lang="scss">
.copyRight {
  height: 75px;
  padding: 10px;
  font-size: 10px;
  color: #999;
  line-height: 17px;
}

.three-container {
  // height: 90vh;
  z-index: 100;
  position: relative;
  overflow-x: hidden;
  margin-bottom: calc((100 - v-bind(heightStyle)) * 1vh);
  /* 动态计算底部边距，为footer留出空间 */
}

.layout-container .layout-container-leftSilde {
  width: 180px;
  border-right: 1px solid rgba(0, 0, 0, 0.12);
  text-align: left;
  height: 100vh;
  overflow: hidden;
  transition: width 0.3s ease;
  flex-shrink: 0;
}

.layout-container .layout-container-leftSilde.sidebar-collapsed {
  width: 60px;
  border-right: 1px solid rgba(0, 0, 0, 0.12);
}

.layout-container .layout-container-leftSilde:not(.sidebar-collapsed) * {
  opacity: 1;
  transition: opacity 0.3s ease 0.1s;
}

/* 新的侧边栏布局 */
.sidebar-layout {
  display: flex;
  flex-direction: column;
  height: 100%;
}

.sidebar-header {
  flex-shrink: 0;
  padding: 16px 12px 8px 12px;
}
.full-logo-wrap {
  display: flex;
  align-items: center;
  justify-content: center;
}
.collapse-toggle {
  position: static;
}
.collapsed-logo .collapsed-logo-wrap {
  position: relative;
  display: flex;
  align-items: center;
  justify-content: center;
}
.collapsed-logo .expand-overlay {
  position: absolute;
  left: 50%;
  top: 50%;
  transform: translate(-50%, -50%);
  opacity: 0;
  pointer-events: none;
  display: inline-block;
  transition: opacity 0.2s ease, transform 0.2s ease;
}
.collapsed-logo .collapsed-logo-wrap:hover img.logo-image {
  opacity: 0;
}
.collapsed-logo .collapsed-logo-wrap:hover .expand-overlay {
  opacity: 1;
  pointer-events: auto;
  transform: translate(-50%, -50%) scale(1.05);
}

.collapsed-logo .planet-icon {
  width: 36px;
  height: 36px;
  border-radius: 50%;
  display: flex;
  align-items: center;
  justify-content: center;
  background: radial-gradient(circle at 30% 30%, #60a5fa 0%, #3b82f6 40%, #1f2937 100%);
  color: #fff;
  font-weight: 700;
}

.collapsed-logo .g-letter {
  font-size: 18px;
}

.sidebar-content {
  flex: 1;
  overflow-y: auto;
  overflow-x: hidden;
  min-height: 0;
  padding-bottom: 8px;
}

.sidebar-content::-webkit-scrollbar {
  width: 4px;
}

.sidebar-content::-webkit-scrollbar-track {
  background: transparent;
}

.sidebar-content::-webkit-scrollbar-thumb {
  background: rgba(156, 163, 175, 0.3);
  border-radius: 2px;
}

.sidebar-content::-webkit-scrollbar-thumb:hover {
  background: rgba(156, 163, 175, 0.5);
}

.sidebar-footer {
  flex-shrink: 0;
  border-top: 1px solid rgba(0, 0, 0, 0.08);
  background-color: rgba(255, 255, 255, 0.5);
  backdrop-filter: blur(10px);
}

.sidebar-menu {
  margin-bottom: 0;
}

/* 折叠态只显示图标，完全隐藏文字与箭头，避免出现省略号 */
.ant-menu-inline-collapsed .ant-menu-item .ant-menu-title-content,
.ant-menu-inline-collapsed .ant-menu-submenu-title .ant-menu-title-content {
  display: none !important;
}
.ant-menu-inline-collapsed .ant-menu-submenu-arrow {
  display: none !important;
}

.footerStyle {
  border: 1px solid rgba(255, 255, 255, 0.3);
  background: #000;
  text-align: left;
  /* 允许水平和垂直调整大小 */
  resize: both;
  /* 确保内容超出边界时出现滚动条 */
  // overflow: auto;
  /* 确保footer在底部显示 */
  flex-shrink: 0;
  height: 10vh;
  position: fixed;
  /* 改为fixed定位，确保可以覆盖所有元素 */
  bottom: 0;
  left: 0;
  right: 0;
  z-index: 999;
  /* 高优先级的z-index */
  pointer-events: auto !important;
  /* 确保事件不被穿透 */
}

.dragLine {
  position: absolute;
  top: 0;
  right: 0;
  width: 100%;
  height: 10px;
  /* 增加高度，更容易点击 */
  cursor: ns-resize;
  z-index: 1000;
  /* 确保拖拽线的z-index更高 */
  transform: none;
  /* 确保没有旋转或变换 */
  // background-color: rgba(255, 255, 255, 0.1); /* 添加微弱背景色，便于识别 */
}

.DebugClass {
  height: 100%;
  /* 调整为与dragLine高度一致 */
  overflow: auto;
  /* 添加滚动条确保内容可见 */
  position: relative;
  /* 确保定位正确 */
}

/*纯色边框*/
::-webkit-scrollbar {
  width: 10px;
  height: 10px;
  background-color: #eee;
}

/*渐变色边框*/
::-webkit-scrollbar-thumb {
  background: #666;
  border-radius: 0.7rem;
}

.rightSilde {
  width: 20%;
  border-left: 1px solid rgba(0, 0, 0, 0.12);
  display: inline-block;
  height: 100%;
  background: #fff;
  padding: 20px;
  position: absolute;
  right: 0;
  top: 0;
  overflow-y: auto;
  background-color: rgba(255, 255, 255, 0.7);
}

.topAdd {
  // width: 260px;
  margin: 10px;
  margin-right: 0;
  padding: 6px 10px;
  cursor: pointer;
  user-select: none;
  position: fixed;
  top: 5px;
  display: flex;
  align-items: center;
  border-radius: 10px;
}

.topAdd:hover {
  background-color: rgba(255, 255, 255, 0.1);
}


.isShowDel {
  display: none;
  color: red;
}

.topTools {
  position: absolute;
  top: 0;
  z-index: 99;
  padding: 10px 20px;
  border-radius: 10px;
  left: 50%;
  margin-left: -50%;
  margin-left: -100px;
  background-color: rgba(255, 255, 255, 0.2);
}

.zunnzunn-container {
  z-index: 101; // 设置一个比three-container更高的z-index值
  background: rgba(0, 0, 0, 0.2);
  border-radius: 10px;
}

.float-button-group-horizontal {
  display: flex;
  flex-direction: row;
  position: absolute;
  top: 0;
  left: 40vw;
  height: 20px;
  z-index: 300;
  background-color: rgba(0, 0, 0, 0.5);
}

.layout-container .three-container .anticon {
  color: #fff;
  // fill: #fff !important;
}


.three-container .assetBoard {
  height: 100%;
  z-index: 999;
  min-width: 51vw;
  position: absolute;
  top: 0;
  left: 0px;
  // padding: 20px 10px;
  background: rgba(0, 0, 0, 1);
  border-radius: 0 10px 10px 0;
  overflow-y: auto;
  overflow-x: auto;
  // padding-top: 20px;
}


.mapName {
  color: #fff;
}

.logProgress {
  z-index: 99;
  position: absolute;
  background-color: rgba(0, 0, 0, 0.7);
  padding: 0.5rem;
  border-radius: 4px;
  color: #fff
}

.reviewProgress {
  z-index: 99;
  position: absolute;
  bottom: 1rem;
  left: 50%;
  width: 40%;
  margin-left: -20%;
}

.followDiaContent {
  display: flex;
  background-color: rgba(0, 0, 0, 0.4);
  /* 透明度为0.3的黑色 */
  padding: 10px;
  align-items: center;
}


.closeDoe {
  position: fixed;
  top: 10px;
  right: 2.5vw;
  cursor: pointer;
}

.closeBtn {
  position: absolute;
  top: 10px;
  right: 2%;
  cursor: pointer;
}

/* 用户设置样式 */
.user-settings {
  background-color: rgba(255, 255, 255, 0.1);
  border: 1px solid rgba(255, 255, 255, 0.1);
}

.user-settings .daisy-avatar {
  background-color: #4338ca;
  color: white;
}

.user-settings .daisy-dropdown-content {
  border: 1px solid rgba(255, 255, 255, 0.1);
}

.user-settings .daisy-tabs-boxed {
  background-color: rgba(255, 255, 255, 0.05);
}

.user-settings .daisy-tab {
  color: #e5e7eb;
}

.user-settings .daisy-tab-active {
  background-color: #4338ca;
  color: white;
}

.svg-inline--fa {
  width: 1em;
}

/* 聊天助手悬浮按钮样式 */
.chat-assistant-button {
  position: fixed;
  bottom: 30px;
  right: 30px;
  width: 60px;
  height: 60px;
  // background: linear-gradient(135deg, #667eea 0%, #764ba2 100%);
  border-radius: 50%;
  display: flex;
  flex-direction: column;
  align-items: center;
  justify-content: center;
  cursor: pointer;
  box-shadow: 0 4px 15px rgba(102, 126, 234, 0.4);
  transition: all 0.3s ease;
  z-index: 9;
  color: white;
}

// .chat-assistant-button:hover {
//   transform: translateY(-2px);
//   box-shadow: 0 6px 20px rgba(102, 126, 234, 0.6);
//   background: linear-gradient(135deg, #5a67d8 0%, #6b46c1 100%);
// }

.chat-assistant-button.active {
  background: linear-gradient(135deg, #48bb78 0%, #38a169 100%);
  box-shadow: 0 4px 15px rgba(72, 187, 120, 0.4);
}

.chat-assistant-button.active:hover {
  background: linear-gradient(135deg, #38a169 0%, #2f855a 100%);
  box-shadow: 0 6px 20px rgba(72, 187, 120, 0.6);
}

.chat-assistant-button i {
  font-size: 24px;
  margin-bottom: 2px;
}

.chat-assistant-button .button-text {
  font-size: 8px;
  font-weight: 500;
  text-align: center;
  line-height: 1;
}

/* 侧边栏样式 */
.layout-container-leftSilde {
  width: 180px;
  position: relative;
  transition: width 0.3s ease;
  overflow-x: hidden;
  flex-shrink: 0;
}

.layout-container-leftSilde.sidebar-collapsed {
  width: 60px;
  border-right: 1px solid rgba(0, 0, 0, 0.12);
}

/* 最近打开区域样式 */
.recent-section {
  margin: 50px 0;
  padding: 0;
  flex-shrink: 0;
}

.recent-item-clickable {
  cursor: pointer;
  transition: all 0.2s ease;
}

.recent-item-clickable:hover {
  background-color: rgba(59, 130, 246, 0.06);
  transform: translateX(2px);
}

.recent-item-icon-wrapper {
  display: flex;
  align-items: center;
  margin-right: 12px;
}

.recent-item-icon {
  width: 32px;
  height: 32px;
  display: flex;
  align-items: center;
  justify-content: center;
  border-radius: 8px;
  background-color: rgba(156, 163, 175, 0.1);
  flex-shrink: 0;
}

.recent-item-icon i {
  font-size: 14px;
  color: #6b7280;
}

.recent-item-title {
  font-size: 14px;
  font-weight: 500;
  color: #374151;
  line-height: 1.3;
  margin-bottom: 2px;
  white-space: nowrap;
  overflow: hidden;
  text-overflow: ellipsis;
}

/* 不同类型项目的图标样式 */
.recent-item-icon.icon-scenario {
  background-color: rgba(34, 197, 94, 0.12);
  border: 1px solid rgba(34, 197, 94, 0.2);
}

.recent-item-icon.icon-scenario i {
  color: #22c55e;
}

.recent-item-icon.icon-model {
  background-color: rgba(59, 130, 246, 0.12);
  border: 1px solid rgba(59, 130, 246, 0.2);
}

.recent-item-icon.icon-model i {
  color: #3b82f6;
}

.recent-item-icon.icon-default {
  background-color: rgba(156, 163, 175, 0.12);
  border: 1px solid rgba(156, 163, 175, 0.2);
}

/* 侧边栏切换按钮 - 位于侧边栏右侧边缘中间 */


/* AI助手面板滑入动画 */
.chat-assistant-slide-enter-active,
.chat-assistant-slide-leave-active {
  transition: all 0.5s cubic-bezier(0.4, 0, 0.2, 1);
}

.chat-assistant-slide-enter-from {
  transform: translateX(100%);
  opacity: 0;
}

.chat-assistant-slide-leave-to {
  transform: translateX(100%);
  opacity: 0;
}

.chat-assistant-slide-enter-to,
.chat-assistant-slide-leave-from {
  transform: translateX(0);
  opacity: 1;
}

/* AI助手按钮淡入淡出动画 */
.chat-button-fade-enter-active,
.chat-button-fade-leave-active {
  transition: all 0.3s ease;
}

.chat-button-fade-enter-from,
.chat-button-fade-leave-to {
  opacity: 0;
  transform: scale(0.8) translateY(10px);
}

.chat-button-fade-enter-to,
.chat-button-fade-leave-from {
  opacity: 1;
  transform: scale(1) translateY(0);
}

</style>
