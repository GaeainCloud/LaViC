<template>
  <div style="height: 100vh;overflow-y: auto;" >
    <!-- AI商店页面 -->
    <div>
      <!-- Hero Section -->
      <section class="hero-section">
        <div class="hero-bg"></div>
        <div class="hero-mesh"></div>
        
        <!-- Gradient Orbs -->
        <div class="hero-gradient-orb"></div>
        <div class="hero-gradient-orb"></div>
        <div class="hero-gradient-orb"></div>
        
        <div class="hero-content">
          <div class="hero-text">
            <h1 class="hero-title">发现 AI 的<br><span class="highgaea-text">无限可能</span></h1>
            <p class="hero-subtitle mb-4" style="font-weight: 500;">精准选择契合需求的AI助手，畅享个性化智能服务，助力开启人机协同的全新工作模式！</p>
            <div class="hero-buttons ">
              <button @click="handleClickToScroll('1')" class="daisy-btn daisy-btn-primary daisy-btn-xl">
                <span class="btn-text-icon">
                  <i class="fas fa-robot"></i>
                  探索GAEALaViC<span style="font-size: 0.8em;position: relative;top: -0.3em;">®</span>专用AI
                </span>
              </button>
              <button @click="handleClickToScroll('2')" class="daisy-btn daisy-btn-accent daisy-btn-xl">
                <span class="btn-text-icon">
                  <i class="fas fa-robot"></i>
                  探索通用AI
                </span>
              </button>
            </div>
          </div>
          
          <div class="hero-card-container" id="heroCard">
            <div class="hero-card">
              <div class="card-elements">
                <div class="card-element-1"></div>
                <div class="card-element-2"></div>
              </div>
              <div class="card-inner">
                <h3 class="card-title">个性化 AI 体验</h3>
                <p class="card-content">我们的AI助手专为您量身打造，提供从产品答疑到可视化呈现的一站式智能服务。通过精准需求匹配与自然语言交互的方式，让AI成为您的高效伙伴。</p>
                
                <div class="card-tags">
                  <span class="daisy-badge  daisy-badge-soft daisy-badge-primary">智能对话</span>
                  <span class="daisy-badge daisy-badge-soft daisy-badge-secondary">个性化</span>
                  <span class="daisy-badge daisy-badge-soft daisy-badge-accent">高效协作</span>
                </div>
              </div>
            </div>
          </div>
        </div>
      </section>
      
      <!-- 专用AI -->
      <section id="specialAI" class="py-16 mx-auto px-4 bg-white">
        <h2 class="text-5xl font-bold text-center mb-4" style="color: #0b348a;">专业 AI 助手</h2>
        <p class="text-center mx-auto text-lg max-w-2xl mb-16 opacity-70" style="color: #27364b;">
          我们精心设计的AI助手，为您提供智能、高效的解决方案，满足不同场景的需求
        </p>
        
        <div class="masonry-grid">
          <!-- AI助手卡片 -->
          <div v-for="(ai, index) in aiList" 
               :key="index" 
               class="ai-card cursor-pointer"
               :class="[
                 ai.aiweightily === 'large' ? 'card-large' : 
                 (ai.aiweightily === 'medium' ? 'card-medium' : 'card-small')
               ]">
            <div class="card-header">
              <div class="icon-container" 
                   :class="{
                     'bg-primary': index % 4 === 0,
                     'bg-secondary': index % 4 === 1,
                     'bg-accent': index % 4 === 2,
                     'bg-info': index % 4 === 3
                   }">
                <img :src="ai.icon_url" style="width: 100%;height: 100%;">
              </div>
              <h2 class="card-title">{{ ai.name }}</h2>
            </div>
            <div class="card-body">
              <p class="card-description">{{ ai.description }}</p>
              
              <div class="card-footer">
                <div class="card-feature-list">
                  <div v-for="(feature, fIndex) in ai.functions" :key="fIndex" class="feature-item">
                    <i class="fas fa-check-circle feature-icon"
                       :class="{
                         'text-primary': index % 4 === 0,
                         'text-secondary': index % 4 === 1,
                         'text-accent': index % 4 === 2,
                         'text-info': index % 4 === 3
                       }"></i>
                    <span>{{ feature }}</span>
                  </div>
                </div>
                <button 
                    @click="handleClickToChat(ai)"
                  :class="{
                    'daisy-btn daisy-btn-lg w-full': true,
                    'daisy-btn-primary': index % 4 === 0,
                    'daisy-btn-secondary': index % 4 === 1,
                    'daisy-btn-accent': index % 4 === 2,
                    'daisy-btn-info': index % 4 === 3
                  }">
                  <span>
                    开始对话
                    <i class="fas fa-arrow-right ml-2"></i>
                  </span>
                </button>
              </div>
            </div>
          </div>
        </div>
      </section>
      <!-- 通用AI -->
      <section id="generalAI" class="py-16 mx-auto px-4 bg-white">
        <h2 class="text-5xl font-bold text-center mb-4" style="color: #0b348a;">通用 AI 助手</h2>
        <p class="text-center mx-auto text-lg max-w-2xl mb-16 opacity-70" style="color: #27364b;">
          我们精心设计的AI助手，为您提供智能、高效的解决方案，满足不同场景的需求
        </p>
        
        <div class="masonry-grid">
          <!-- AI助手卡片 -->
          <div v-for="(ai, index) in generalAIList" 
               :key="index" 
               class="ai-card cursor-pointer"
               :class="[
                 ai.aiweightily === 'large' ? 'card-large' : 
                 (ai.aiweightily === 'medium' ? 'card-medium' : 'card-small')
               ]">
            <div class="card-header">
              <div class="icon-container" 
                   :class="{
                     'bg-primary': index % 4 === 0,
                     'bg-secondary': index % 4 === 1,
                     'bg-accent': index % 4 === 2,
                     'bg-info': index % 4 === 3
                   }">
                <img :src="ai.icon_url" style="width: 100%;height: 100%;">
              </div>
              <h2 class="card-title">{{ ai.name }}</h2>
            </div>
            <div class="card-body">
              <p class="card-description">{{ ai.description }}</p>
              
              <div class="card-footer">
                <div class="card-feature-list">
                  <div v-for="(feature, fIndex) in getAIFeatures(index)" :key="fIndex" class="feature-item">
                    <i class="fas fa-check-circle feature-icon"
                       :class="{
                         'text-primary': index % 4 === 0,
                         'text-secondary': index % 4 === 1,
                         'text-accent': index % 4 === 2,
                         'text-info': index % 4 === 3
                       }"></i>
                    <span>{{ feature }}</span>
                  </div>
                </div>
                <button 
                    @click="handleClickToChat(ai)"
                  :class="{
                    'daisy-btn daisy-btn-lg w-full': true,
                    'daisy-btn-primary': index % 4 === 0,
                    'daisy-btn-secondary': index % 4 === 1,
                    'daisy-btn-accent': index % 4 === 2,
                    'daisy-btn-info': index % 4 === 3
                  }">
                  <span>
                    开始对话
                    <i class="fas fa-arrow-right ml-2"></i>
                  </span>
                </button>
              </div>
            </div>
          </div>
        </div>
      </section>
      <!-- 回到顶部按钮 -->
      <button 
        @click="scrollToTop" 
        class="back-to-top"
        :class="{'visible': showBackToTop}">
        <i class="fas fa-arrow-up"></i>
      </button>
    </div>
  </div>
</template>

<script setup>
import { ref, computed, onMounted, nextTick } from 'vue';
import gsap from 'gsap';
import ScrollTrigger from 'gsap/ScrollTrigger';
import AOS from 'aos';
import 'aos/dist/aos.css';
import { getAllBot } from '../../utils/cesium';
import { message } from "ant-design-vue";
import { useRouter } from 'vue-router';

// 主题设置
const isDarkMode = ref(window.matchMedia('(prefers-color-scheme: gaea_dark)').matches);

const router = useRouter();

// 滚动到顶部按钮
const showBackToTop = ref(false);
let queryContent = ref('')
// AI商店专用列表数据
const aiList = ref([]);
// 通用AI列表数据
const generalAIList = ref([
]);

// 分页设置
const itemsPerPage = ref(10);
const currentPageNum = ref(1);

const paginatedAIList = computed(() => {
  const start = (currentPageNum.value - 1) * itemsPerPage.value;
  const end = start + itemsPerPage.value;
  return aiList.value.slice(start, end);
});

//点击跳转到对应的锚点位置
const handleClickToScroll = (type) => {
  if(type === '1') {
    document.getElementById('specialAI').scrollIntoView({ behavior: 'smooth' });
  } else {
    document.getElementById('generalAI').scrollIntoView({ behavior: 'smooth' });
  }
}

//点击开始对话跳转到对话页面，传递bot_id,name,icon_url,requestType,page
const handleClickToChat = (ai) => {
    router.push({
        path: '/chatPage',
        query: {
            id: ai.bot_id,
            name: ai.name,
            icon: ai.icon_url,
            requestType: ai.requestType,
        }
    })
}

// 获取卡片列表
const getAICardList = async () => {
  getAllBot({
    name: queryContent.value,
    pageNum: 1,
    pageSize: 999
  }).then(res => {
    if(res.code === 200) {
      //根据aitype区分专用和通用
        aiList.value = res.data.content.filter(item => item.aitype === 0)
        generalAIList.value = res.data.content.filter(item => item.aitype === 1)
    } else {
      message.error(res.message)
    }
  })
};

// 获取AI特性
const getAIFeatures = (index) => {
  const featureSets = [
    ["智能对话", "内容创作", "风格调整"],
    ["专业建议", "自定义调试", "代码优化"],
    ["数据分析", "可视化报表", "趋势预测"],
    ["创意灵感", "排版建议", "风格一致性"],
  ];
  
  return featureSets[index % featureSets.length];
};

// 获取按钮文本
// const getButtonText = (index) => {
//   const texts = ["开始对话", "立即体验", "了解更多", "选择助手"];
//   return texts[index % texts.length];
// };

// 滚动到页面顶部
const scrollToTop = () => {
  window.scrollTo({
    top: 0,
    behavior: 'smooth'
  });
};

// 设置英雄卡片的3D悬停效果
const setupHeroCard = () => {
  const card = document.getElementById('heroCard');
  if (!card) return;
  
  let bounds;
  
  const rotateToMouse = (e) => {
    bounds = card.getBoundingClientRect();
    const mouseX = e.clientX;
    const mouseY = e.clientY;
    const leftX = mouseX - bounds.x;
    const topY = mouseY - bounds.y;
    const center = {
      x: leftX - bounds.width / 2,
      y: topY - bounds.height / 2
    };
    
    // 根据鼠标位置计算旋转角度
    card.querySelector('.hero-card').style.transform = `
      perspective(1000px)
      rotateX(${-center.y / 15}deg)
      rotateY(${center.x / 15}deg)
      translateZ(10px)
    `;
  };
  
  const resetRotation = () => {
    card.querySelector('.hero-card').style.transform = `
      perspective(1000px)
      rotateX(0deg)
      rotateY(0deg)
      translateZ(0)
    `;
  };
  
  card.addEventListener('mousemove', rotateToMouse);
  card.addEventListener('mouseleave', resetRotation);
};

// 使用GSAP设置高级动画
const setupGSAPAnimations = () => {
  gsap.registerPlugin(ScrollTrigger);
  
  // Hero标题动画
  gsap.from('.hero-content h1', { 
    opacity: 0, 
    y: 50, 
    duration: 0.8, 
    ease: "power2.out" 
  });
  
  gsap.from('.hero-content p', { 
    opacity: 0, 
    y: 30, 
    duration: 0.8, 
    delay: 0.3, 
    ease: "power2.out" 
  });
  
  // 卡片网格滚动动画
  gsap.utils.toArray('.ai-card').forEach((card, i) => {
    gsap.from(card, { 
      y: 100,
      opacity: 0,
      duration: 0.6,
      ease: "power1.out",
      scrollTrigger: {
        trigger: card,
        start: "top bottom-=100",
        toggleActions: "play none none none"
      },
      delay: i * 0.1 % 0.5 // 分组延迟
    });
  });
};

// 初始化页面
onMounted(() => {
    getAICardList()
    // 初始化主题
    document.documentElement.setAttribute('data-theme', isDarkMode.value ? 'gaea_dark' : 'gaea');
    
    // 初始化AOS库
    AOS.init({
        duration: 800,
        once: false,
        mirror: true,
        anchorPlacement: 'top-bottom'
    });
    
    // 设置滚动监听
    window.addEventListener('scroll', () => {
        showBackToTop.value = window.scrollY > 300;
    });
    
    // 监听系统主题变化
    const mediaQuery = window.matchMedia('(prefers-color-scheme: gaea_dark)');
    mediaQuery.addEventListener('change', (e) => {
        isDarkMode.value = e.matches;
        document.documentElement.setAttribute('data-theme', isDarkMode.value ? 'gaea_dark' : 'gaea');
    });
    
    // 初始化hero卡片交互
    nextTick(() => {
        setupHeroCard();
        setupGSAPAnimations();
    });
});
</script>

<style scoped>
/* 基础样式 */
.hero-section {
  min-height: 100vh;
  display: flex;
  align-items: center;
  background-color: #f0f5ff;
  position: relative;
  overflow: hidden;
  padding: 0;
}

[data-theme="gaea_dark"] .hero-section {
  background-color: #0e1525;
}

.hero-bg {
  position: absolute;
  inset: 0;
  background: linear-gradient(135deg, #f0f4ff 0%, #e0e7ff 100%);
  z-index: -3;
}

[data-theme="gaea_dark"] .hero-bg {
  background: linear-gradient(135deg, #0e1525 0%, #171e2e 100%);
}

.hero-mesh {
  position: absolute;
  inset: 0;
  background-image: url("data:image/svg+xml,%3Csvg xmlns='http://www.w3.org/2000/svg' width='100' height='100' viewBox='0 0 100 100'%3E%3Cg fill-rule='evenodd'%3E%3Cg fill='%231a365d' fill-opacity='0.03'%3E%3Cpath opacity='.5' d='M96 95h4v1h-4v4h-1v-4h-9v4h-1v-4h-9v4h-1v-4h-9v4h-1v-4h-9v4h-1v-4h-9v4h-1v-4h-9v4h-1v-4h-9v4h-1v-4h-9v4h-1v-4H0v-1h15v-9H0v-1h15v-9H0v-1h15v-9H0v-1h15v-9H0v-1h15v-9H0v-1h15v-9H0v-1h15v-9H0v-1h15v-9H0v-1h15v-9H0v-1h15v-9H0v-1h15V0h1v15h9V0h1v15h9V0h1v15h9V0h1v15h9V0h1v15h9V0h1v15h9V0h1v15h9V0h1v15h9V0h1v15h9V0h1v15h4v1h-4v9h4v1h-4v9h4v1h-4v9h4v1h-4v9h4v1h-4v9h4v1h-4v9h4v1h-4v9h4v1h-4v9zm-1 0v-9h-9v9h9zm-10 0v-9h-9v9h9zm-10 0v-9h-9v9h9zm-10 0v-9h-9v9h9zm-10 0v-9h-9v9h9zm-10 0v-9h-9v9h9zm-10 0v-9h-9v9h9zm-10 0v-9h-9v9h9zm-9-10h9v-9h-9v9zm10 0h9v-9h-9v9zm10 0h9v-9h-9v9zm10 0h9v-9h-9v9zm10 0h9v-9h-9v9zm10 0h9v-9h-9v9zm10 0h9v-9h-9v9zm10 0h9v-9h-9v9zm9-10v-9h-9v9h9zm-10 0v-9h-9v9h9zm-10 0v-9h-9v9h9zm-10 0v-9h-9v9h9zm-10 0v-9h-9v9h9zm-10 0v-9h-9v9h9zm-10 0v-9h-9v9h9zm-10 0v-9h-9v9h9zm-9-10h9v-9h-9v9zm10 0h9v-9h-9v9zm10 0h9v-9h-9v9zm10 0h9v-9h-9v9zm10 0h9v-9h-9v9zm10 0h9v-9h-9v9zm10 0h9v-9h-9v9zm10 0h9v-9h-9v9zm9-10v-9h-9v9h9zm-10 0v-9h-9v9h9zm-10 0v-9h-9v9h9zm-10 0v-9h-9v9h9zm-10 0v-9h-9v9h9zm-10 0v-9h-9v9h9zm-10 0v-9h-9v9h9zm-10 0v-9h-9v9h9zm-9-10h9v-9h-9v9zm10 0h9v-9h-9v9zm10 0h9v-9h-9v9zm10 0h9v-9h-9v9zm10 0h9v-9h-9v9zm10 0h9v-9h-9v9zm10 0h9v-9h-9v9zm10 0h9v-9h-9v9zm9-10v-9h-9v9h9zm-10 0v-9h-9v9h9zm-10 0v-9h-9v9h9zm-10 0v-9h-9v9h9zm-10 0v-9h-9v9h9zm-10 0v-9h-9v9h9zm-10 0v-9h-9v9h9zm-10 0v-9h-9v9h9zm-9-10h9v-9h-9v9zm10 0h9v-9h-9v9zm10 0h9v-9h-9v9zm10 0h9v-9h-9v9zm10 0h9v-9h-9v9zm10 0h9v-9h-9v9zm10 0h9v-9h-9v9zm10 0h9v-9h-9v9zm9-10v-9h-9v9h9zm-10 0v-9h-9v9h9zm-10 0v-9h-9v9h9zm-10 0v-9h-9v9h9zm-10 0v-9h-9v9h9zm-10 0v-9h-9v9h9zm-10 0v-9h-9v9h9zm-10 0v-9h-9v9h9zm-9-10h9v-9h-9v9zm10 0h9v-9h-9v9zm10 0h9v-9h-9v9zm10 0h9v-9h-9v9zm10 0h9v-9h-9v9zm10 0h9v-9h-9v9zm10 0h9v-9h-9v9zm10 0h9v-9h-9v9zm9-10v-9h-9v9h9zm-10 0v-9h-9v9h9zm-10 0v-9h-9v9h9zm-10 0v-9h-9v9h9zm-10 0v-9h-9v9h9zm-10 0v-9h-9v9h9zm-10 0v-9h-9v9h9zm-10 0v-9h-9v9h9zm-9-10h9v-9h-9v9zm10 0h9v-9h-9v9zm10 0h9v-9h-9v9zm10 0h9v-9h-9v9zm10 0h9v-9h-9v9zm10 0h9v-9h-9v9zm10 0h9v-9h-9v9zm10 0h9v-9h-9v9zm9-10v-9h-9v9h9zm-10 0v-9h-9v9h9zm-10 0v-9h-9v9h9zm-10 0v-9h-9v9h9zm-10 0v-9h-9v9h9zm-10 0v-9h-9v9h9zm-10 0v-9h-9v9h9zm-10 0v-9h-9v9h9zm-9-10h9v-9h-9v9zm10 0h9v-9h-9v9zm10 0h9v-9h-9v9zm10 0h9v-9h-9v9zm10 0h9v-9h-9v9zm10 0h9v-9h-9v9zm10 0h9v-9h-9v9zm10 0h9v-9h-9v9zm9-10v-9h-9v9h9zm-10 0v-9h-9v9h9zm-10 0v-9h-9v9h9zm-10 0v-9h-9v9h9zm-10 0v-9h-9v9h9zm-10 0v-9h-9v9h9zm-10 0v-9h-9v9h9zm-10 0v-9h-9v9h9zm-9-10h9v-9h-9v9zm10 0h9v-9h-9v9zm10 0h9v-9h-9v9zm10 0h9v-9h-9v9zm10 0h9v-9h-9v9zm10 0h9v-9h-9v9zm10 0h9v-9h-9v9zm10 0h9v-9h-9v9zm9-10v-9h-9v9h9zm-10 0v-9h-9v9h9zm-10 0v-9h-9v9h9zm-10 0v-9h-9v9h9zm-10 0v-9h-9v9h9zm-10 0v-9h-9v9h9zm-10 0v-9h-9v9h9zm-10 0v-9h-9v9h9zm-9-10h9v-9h-9v9zm10 0h9v-9h-9v9zm10 0h9v-9h-9v9zm10 0h9v-9h-9v9zm10 0h9v-9h-9v9zm10 0h9v-9h-9v9zm10 0h9v-9h-9v9zm10 0h9v-9h-9v9zm9-10v-9h-9v9h9zm-10 0v-9h-9v9h9zm-10 0v-9h-9v9h9zm-10 0v-9h-9v9h9zm-10 0v-9h-9v9h9zm-10 0v-9h-9v9h9zm-10 0v-9h-9v9h9zm-10 0v-9h-9v9h9zm-9-10h9v-9h-9v9zm10 0h9v-9h-9v9zm10 0h9v-9h-9v9zm10 0h9v-9h-9v9zm10 0h9v-9h-9v9zm10 0h9v-9h-9v9zm10 0h9v-9h-9v9zm10 0h9v-9h-9v9zm9-10v-9h-9v9h9zm-10 0v-9h-9v9h9zm-10 0v-9h-9v9h9zm-10 0v-9h-9v9h9zm-10 0v-9h-9v9h9zm-10 0v-9h-9v9h9zm-10 0v-9h-9v9h9zm-10 0v-9h-9v9h9zm-9-10h9v-9h-9v9zm10 0h9v-9h-9v9zm10 0h9v-9h-9v9zm10 0h9v-9h-9v9zm10 0h9v-9h-9v9zm10 0h9v-9h-9v9zm10 0h9v-9h-9v9zm10 0h9v-9h-9v9z'/%3E%3Cpath d='M6 5V0H5v5H0v1h5v94h1V6h94V5H6z'/%3E%3C/g%3E%3C/g%3E%3C/svg%3E");
  z-index: -2;
  opacity: 0.5;
}

.hero-gradient-orb {
  position: absolute;
  border-radius: 50%;
  filter: blur(50px);
  /* z-index: 999; */
}

.hero-gradient-orb:nth-child(3) {
  width: 400px;
  height: 400px;
  background: radial-gradient(circle, rgba(59, 130, 246, 0.3) 0%, rgba(59, 130, 246, 0) 70%);
  top: -50px;
  right: -50px;
}

.hero-gradient-orb:nth-child(4) {
  width: 300px;
  height: 300px;
  background: radial-gradient(circle, rgba(236, 72, 153, 0.3) 0%, rgba(236, 72, 153, 0) 70%);
  bottom: 50px;
  left: 10%;
}

.hero-gradient-orb:nth-child(5) {
  width: 250px;
  height: 250px;
  background: radial-gradient(circle, rgba(16, 185, 129, 0.3) 0%, rgba(16, 185, 129, 0) 90%);
  top: 30%;
  left: 50%;
  transform: translateX(-50%);
}

/* Hero内容布局 */
.hero-content {
  display: grid;
  grid-template-columns: 1fr 350px;
  gap: 5rem;
  align-items: center;
  max-width: 1080px;
  margin: 0 auto;
  width: 100%;
  padding: 0 1rem;
  position: relative;
  z-index: 1;
}

.hero-text {
  max-width: 500px;
}

@media (max-width: 1024px) {
  .hero-content {
    grid-template-columns: 1fr;
    gap: 3rem;
    padding: 3rem 1rem;
    text-align: center;
  }
  
  .hero-text {
    max-width: 100%;
  }
  
  .accessibility-controls {
    justify-content: center;
  }
  
  .hero-card-container {
    margin: 0 auto;
  }
}

/* Hero文字样式 */
.hero-title {
  font-size: 4.5rem;
  line-height: 1.1;
  margin-bottom: 1.25rem;
  font-weight: 700;
  color: #0e1525;
}

.highgaea-text {
  position: relative;
  display: inline-block;
}

.highgaea-text::after {
  content: '';
  position: absolute;
  left: 0;
  bottom: 5px;
  width: 100%;
  height: 0.6rem;
  background: #e0e84c;
  z-index: -1;
  opacity: 0.6;
}

[data-theme="gaea_dark"] .hero-title {
  color: #ffffff;
}

.hero-subtitle {
  font-size: 1.125rem;
  margin-bottom: 2rem;
  line-height: 1.6;
}

[data-theme="gaea_dark"] .hero-subtitle {
  color: #94a3b8;
}

/* Hero按钮 */
.hero-buttons {
  display: flex;
  gap: 1rem;
  margin-bottom: 2rem;
}

.btn-primary,
.btn-secondary {
  padding: 0.7rem 1.5rem;
  border-radius: 0.5rem;
  font-weight: 500;
  border: none;
  cursor: pointer;
  display: flex;
  align-items: center;
  transition: all 0.3s ease;
}

.btn-text-icon {
  display: flex;
  align-items: center;
}

.btn-primary {
  background-color: #3b82f6;
  color: white;
}

.btn-secondary {
  background-color: #ec4899;
  color: white;
}

.btn-primary:hover,
.btn-secondary:hover {
  transform: translateY(-2px);
  box-shadow: 0 4px 12px rgba(0, 0, 0, 0.2);
}

/* 辅助功能控件 */
.accessibility-controls {
  display: flex;
  align-items: center;
  gap: 0.75rem;
  margin-top: 1.5rem;
}

.access-label {
  font-size: 0.875rem;
  color: #64748b;
}

[data-theme="gaea_dark"] .access-label {
  color: #94a3b8;
}

.font-size-controls {
  display: flex;
  align-items: center;
  background-color: #e2e8f0;
  border-radius: 1.5rem;
  padding: 0.2rem;
}

[data-theme="gaea_dark"] .font-size-controls {
  background-color: #1e293b;
}

.font-size-text {
  padding: 0 0.5rem;
  font-size: 0.875rem;
  color: #475569;
}

[data-theme="gaea_dark"] .font-size-text {
  color: #cbd5e1;
}

.font-size-btn {
  border: none;
  background: none;
  padding: 0.2rem 0.5rem;
  cursor: pointer;
  color: #475569;
  border-radius: 0.25rem;
}

[data-theme="gaea_dark"] .font-size-btn {
  color: #cbd5e1;
}

.font-size-btn:hover {
  background-color: rgba(0, 0, 0, 0.05);
}

[data-theme="gaea_dark"] .font-size-btn:hover {
  background-color: rgba(255, 255, 255, 0.1);
}

/* Hero卡片 */
.hero-card-container {
  position: relative;
  perspective: 1200px;
  z-index: 2;
  width: 330px;
  height: 280px;
}

.hero-card {
  background: white;
  border-radius: 20px;
  position: relative;
  /* overflow: hidden; */
  transform-style: preserve-3d;
  transition: transform 0.3s ease;
  width: 100%;
  height: 100%;
  display: flex;
  flex-direction: column;
  box-shadow: 0 10px 30px rgba(0, 0, 0, 0.1);
  border: 1px solid rgba(0, 0, 0, 0.05);
}

.card-elements {
  position: absolute;
  top: 0;
  left: 0;
  width: 100%;
  height: 100%;
  pointer-events: none;
}

.card-element-1 {
  position: absolute;
  width: 130px;
  height: 130px;
  background-color: rgba(224, 48, 154, 0.15);
  border-radius: 30px;
  top: -60px;
  left: 0px;
  transform: rotate(-15deg);
  z-index: 0;
}

.card-element-2 {
    position: absolute;
    width: 80px;
    height: 80px;
    background-color: rgba(59, 130, 246, 0.1);
    border-radius: 20px;
    top: 10px;
    left: -30px;
    transform: rotate(25deg);
    z-index: 0;
}

[data-theme="gaea_dark"] .hero-card {
  background: rgba(30, 41, 59, 0.9);
  box-shadow: 0 15px 30px rgba(0, 0, 0, 0.3);
  border: 1px solid rgba(255, 255, 255, 0.1);
}

.card-inner {
  padding: 2rem;
  flex-grow: 1;
  display: flex;
  flex-direction: column;
  z-index: 1;
  position: relative;
}

.card-title {
  font-size: 1.5rem;
  font-weight: 600;
  margin-bottom: 1rem;
  color: #0f172a;
}

[data-theme="gaea_dark"] .card-title {
  color: #ffffff;
}

.card-content {
  font-size: 1rem;
  line-height: 1.5;
  color: #475569;
  margin-bottom: 1rem;
  flex-grow: 1;
}

[data-theme="gaea_dark"] .card-content {
  color: #cbd5e1;
}

.card-tags {
  display: flex;
  flex-wrap: wrap;
  gap: 0.5rem;
}

/* Masonry Grid */
.masonry-grid {
  display: grid;
  grid-template-columns: repeat(12, 1fr);
  grid-auto-rows: minmax(100px, auto);
  gap: 2rem;
  padding: 2rem;
  margin: 0 auto;
  max-width: 1400px;
}

/* 卡片样式 */
.ai-card {
  background-color: #ffffff;
  border-radius: 16px;
  box-shadow: 0 12px 32px rgba(15, 23, 42, 0.12);
  overflow: hidden;
  transition: all 0.5s cubic-bezier(0.19, 1, 0.22, 1);
  position: relative;
  z-index: 1;
  height: 100%;
  display: flex;
  flex-direction: column;
  border: 1px solid rgba(0, 0, 0, 0.1);
}

[data-theme="gaea_dark"] .ai-card {
  background-color: #1e283a;
  border: 1px solid rgba(255, 255, 255, 0.05);
  box-shadow: 0 12px 32px rgba(0, 0, 0, 0.2);
}

.ai-card:hover {
  transform: translateY(-10px);
  box-shadow: 0 20px 40px rgba(15, 23, 42, 0.15);
}

/* 不同卡片大小 */
.card-large {
  grid-column: span 6;
  grid-row: span 2;
}

.card-medium {
  grid-column: span 4;
  grid-row: span 1;
}

.card-small {
  grid-column: span 3;
  grid-row: span 1;
}

@media (max-width: 1200px) {
  .card-large {
    grid-column: span 6;
  }
  .card-medium, .card-small {
    grid-column: span 6;
  }
}

@media (max-width: 768px) {
  .card-large, .card-medium, .card-small {
    grid-column: span 12;
  }
  .masonry-grid {
    gap: 1.5rem;
    padding: 1.5rem;
  }
}

/* 大卡片特定样式 */
.card-large .card-body {
  padding: 30px;
  display: flex;
  flex-direction: column;
  justify-content: space-between;
}

.card-large .card-description {
  font-size: 1.1rem;
  margin-bottom: 30px;
  line-height: 1.7;
}

.card-large .card-feature-list {
  margin-top: 0;
  margin-bottom: 40px;
}

.card-large .feature-item {
  margin-bottom: 16px;
  font-size: 1.05rem;
}

.card-large .card-footer {
  margin-top: 0;
}

.card-large .btn-primary,
.card-large .btn-secondary,
.card-large .btn-accent,
.card-large .btn-info {
  padding: 1rem 2rem;
  font-size: 1.1rem;
}

.card-header {
  padding: 24px;
  display: flex;
  align-items: center;
  gap: 16px;
  border-bottom: 1px solid rgba(0, 0, 0, 0.05);
}

[data-theme="gaea_dark"] .card-header {
  border-bottom: 1px solid rgba(255, 255, 255, 0.05);
}

.icon-container {
  width: 60px;
  height: 60px;
  border-radius: 16px;
  display: flex;
  align-items: center;
  justify-content: center;
  color: white;
  font-size: 1.5rem;
  flex-shrink: 0;
}

.card-body {
  padding: 24px;
  flex-grow: 1;
  display: flex;
  flex-direction: column;
}

.card-description {
  font-size: 1rem;
  color: #475569;
  margin-bottom: 24px;
  line-height: 1.6;
}

[data-theme="gaea_dark"] .card-description {
  color: #cbd5e1;
}

.card-feature-list {
  margin-top: auto;
  margin-bottom: 1.5rem;
}

.feature-item {
  display: flex;
  align-items: center;
  gap: 0.75rem;
  margin-bottom: 0.75rem;
  font-size: 0.95rem;
  color: #475569;
}

[data-theme="gaea_dark"] .feature-item {
  color: #94a3b8;
}

.feature-icon {
  font-size: 0.85rem;
}

.card-footer {
  margin-top: auto;
  padding-top: 16px;
}

/* 按钮样式 */
.btn-primary, .btn-secondary, .btn-accent, .btn-info {
  color: white;
  padding: 0.85rem 1.75rem;
  border-radius: 8px;
  font-weight: 600;
  border: none;
  cursor: pointer;
  transition: all 0.3s ease;
  position: relative;
  overflow: hidden;
  display: inline-flex;
  align-items: center;
  justify-content: center;
  font-size: 1rem;
  width: 100%;
}

.btn-primary {
  background: linear-gradient(135deg, #1a7bff, #0046d9);
  box-shadow: 0 4px 12px rgba(0, 88, 240, 0.3);
}

.btn-secondary {
  background: linear-gradient(135deg, #e0309a, #af1469);
  box-shadow: 0 4px 12px rgba(209, 27, 129, 0.3);
}

.btn-accent {
  background: linear-gradient(135deg, #e0e84c, #a5a828);
  box-shadow: 0 4px 12px rgba(205, 209, 50, 0.3);
  color: #1a2234;
}

.btn-info {
  background: linear-gradient(135deg, #0ea5e9, #0284c7);
  box-shadow: 0 4px 12px rgba(14, 165, 233, 0.3);
}

.btn-primary:hover,
.btn-secondary:hover,
.btn-accent:hover,
.btn-info:hover {
  transform: translateY(-3px);
}

.btn-text-icon {
  display: flex;
  align-items: center;
  justify-content: center;
  gap: 0.5rem;
}

/* 分页控件 */
.pagination {
  display: flex;
  justify-content: center;
  margin: 4rem 0;
  gap: 0.75rem;
}

.pagination-btn {
  min-width: 45px;
  height: 45px;
  border-radius: 16px;
  display: inline-flex;
  align-items: center;
  justify-content: center;
  background-color: transparent;
  color: #475569;
  font-weight: 600;
  border: 1px solid #e2e8f0;
  transition: all 0.3s ease;
  font-size: 1rem;
}

.pagination-btn:hover:not(.pagination-btn-active, .pagination-btn-disabled) {
  background-color: #eef6ff;
  border-color: #84bdff;
  color: #0058f0;
  transform: translateY(-2px);
}

.pagination-btn-active {
  background-color: #0058f0;
  border-color: #0058f0;
  color: white;
  box-shadow: 0 4px 12px rgba(0, 88, 240, 0.2);
}

.pagination-btn-disabled {
  opacity: 0.5;
  cursor: not-allowed;
}

[data-theme="gaea_dark"] .pagination-btn {
  border-color: #27364b;
  color: #cbd5e1;
}

[data-theme="gaea_dark"] .pagination-btn:hover:not(.pagination-btn-active, .pagination-btn-disabled) {
  background-color: rgba(255, 255, 255, 0.1);
  border-color: #4a9bff;
  color: #84bdff;
}

/* 回到顶部按钮 */
.back-to-top {
  position: fixed;
  bottom: 30px;
  right: 30px;
  width: 56px;
  height: 56px;
  border-radius: 50%;
  background: linear-gradient(135deg, #1a7bff, #0046d9);
  color: white;
  display: flex;
  align-items: center;
  justify-content: center;
  cursor: pointer;
  transition: all 0.4s cubic-bezier(0.19, 1, 0.22, 1);
  opacity: 0;
  visibility: hidden;
  z-index: 99;
  box-shadow: 0 8px 20px rgba(0, 0, 0, 0.15);
  border: none;
}

.back-to-top.visible {
  opacity: 1;
  visibility: visible;
}

.back-to-top:hover {
  transform: translateY(-8px);
  box-shadow: 0 12px 28px rgba(0, 0, 0, 0.25);
}
</style>