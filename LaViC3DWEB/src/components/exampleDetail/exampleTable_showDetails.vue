<template>
  <div class="w-full">
    <div class="flex items-center mb-4">
      <!-- <button class="daisy-btn daisy-btn-sm daisy-btn-ghost" @click="handleBack">
        <i class="fas fa-arrow-left"></i>
      </button> -->
      <h2 class="text-xl font-bold ml-2">{{ '实例详情：' + exampleData.agentName + '('+ exampleData.instanceName +')' }}</h2>
    </div>

    <!-- 详情内容 -->
    <div class="flex flex-col md:flex-row gap-6">
      <!-- 大图展示区域 -->
      <div class="w-full md:w-1/2">
        <img :src="exampleData?.thumbnailUrl || exampleData?.modelUrlSymbols?.[0]?.thumbnail || 'https://picsum.photos/600/400'" 
          alt="实例图片" class="w-full h-64 object-cover rounded-lg shadow-md" />
      </div>
      
      <!-- 实例信息区域 -->
      <div class="w-full md:w-1/2">
        <div class="flex gap-2 mb-4">
          <div class="daisy-badge daisy-badge-primary" v-if="exampleData?.agentType === 'Instagent'">装备实体</div>
          <div class="daisy-badge daisy-badge-success" v-if="exampleData?.agentType === 'Scene'">场景实体</div>
        </div>
        
        <div class="grid grid-cols-1 md:grid-cols-2 gap-4 mb-6">
          <div class="flex flex-col">
            <span class="text-sm opacity-70">实例ID</span>
            <span class="font-medium">{{ exampleData?.agentId || '--' }}</span>
          </div>
          
          <div class="flex flex-col">
            <span class="text-sm opacity-70">更新时间</span>
            <span class="font-medium">{{ exampleData?.audit ? new Date(exampleData.audit.updatedOn).toLocaleString() : '--' }}</span>
          </div>
          
          <div class="flex flex-col">
            <span class="text-sm opacity-70">创建人</span>
            <span class="font-medium">{{ exampleData?.audit?.createdBy || '--' }}</span>
          </div>
          
          <div class="flex flex-col">
            <span class="text-sm opacity-70">装备类型</span>
            <span class="font-medium">{{ exampleData?.agentType === 'Instagent' ? '装备智能体' : '场景智能体' }}</span>
          </div>
        </div>
        
        <!-- 分类信息 -->
        <div class="mb-6">
          <h3 class="text-lg font-semibold mb-2 flex items-center">
            <div class="w-1 h-4 bg-primary rounded mr-2"></div>
            分类
          </h3>
          <div class="daisy-badge daisy-badge-outline">
            {{ exampleData?.agentJetdsCodes && exampleData?.agentJetdsCodes[0]?.agentJetdsCode || '未分类' }}
          </div>
        </div>
        
        <!-- 描述信息 -->
        <div class="mb-6">
          <h3 class="text-lg font-semibold mb-2 flex items-center">
            <div class="w-1 h-4 bg-primary rounded mr-2"></div>
            描述
          </h3>
          <p class="whitespace-pre-line">{{ exampleData?.agentDesc || '暂无描述' }}</p>
        </div>
        
        <!-- 仿真模型信息 -->
        <div class="mb-6">
          <h3 class="text-lg font-semibold mb-2 flex items-center">
            <div class="w-1 h-4 bg-primary rounded mr-2"></div>
            仿真模型
          </h3>
          <div class="daisy-card daisy-bg-base-200 p-4 rounded-lg">
            <div class="flex flex-col">
              <span class="text-sm opacity-70">模型ID</span>
              <code class="font-mono">{{ exampleData?.modelUrlSlim || '--' }}</code>
            </div>
          </div>
        </div>
      </div>
    </div>
  </div>
</template>

<script setup>
import { defineProps, defineEmits, toRefs } from "vue"

// 定义事件
const emit = defineEmits(['goBack'])

// 定义props
const prop = defineProps({
  exampleData: {
    type: Object,
    default: () => ({})
  }
})

// 转换props为响应式引用
const exampleData = toRefs(prop).exampleData

// 返回按钮处理函数
const handleBack = () => {
  emit('goBack');
}
</script>

<style lang="scss">
.exampleTable_showDetails {
  color: #fff;
  width: 100%;
  display: flex;
  flex-direction: column;
  align-items: center;
  
  .header-container {
    width: 100%;
    padding: 10px 20px;
    display: flex;
    align-items: center;
    align-self: flex-start;
  }
}

.example-details-content {
  display: flex;
  flex-direction: column;
  margin-bottom: 24px;
  max-width: 600px;
  width: 100%;
  
  .image-container {
    width: 100%;
    overflow: hidden;
    margin-bottom: 20px;
    
    .main-image {
      width: 100%;
      height: 100%;
      object-fit: cover;
      border-radius: 8px;
    }
  }
  
  .info-container {
    padding: 0 20px;
    
    .tags {
      margin-bottom: 20px;
    }
    
    .meta-info {
      display: grid;
      grid-template-columns: repeat(2, 1fr);
      gap: 16px;
      margin-bottom: 24px;
      
      .meta-item {
        display: flex;
        align-items: center;
        
        .label {
          color: rgba(255, 255, 255, 0.65);
          margin-right: 8px;
          min-width: 80px;
        }
        
        .value {
          color: #ffffff;
        }
      }
    }
    
    .section {
      margin-bottom: 24px;
      
      .section-title {
        font-size: 18px;
        font-weight: 500;
        margin-bottom: 12px;
        color: rgba(255, 255, 255, 0.85);
        position: relative;
        padding-left: 12px;
        
        &::before {
          content: '';
          position: absolute;
          left: 0;
          top: 50%;
          transform: translateY(-50%);
          width: 4px;
          height: 16px;
          background-color: #1890ff;
          border-radius: 2px;
        }
      }
      
      .section-content {
        color: rgba(255, 255, 255, 0.85);
        line-height: 1.6;
        
        &.description {
          white-space: pre-line;
        }
      }
    }
    
    .model-info {
      background-color: rgba(255, 255, 255, 0.05);
      border-radius: 8px;
      padding: 16px;
      
      .model-id {
        display: flex;
        align-items: center;
        
        .label {
          color: rgba(255, 255, 255, 0.65);
          margin-right: 8px;
        }
        
        .value {
          color: #ffffff;
          font-family: monospace;
        }
      }
    }
  }
}

@media (max-width: 768px) {
  .example-details-content {
    max-width: 100%;
    
    .meta-info {
      grid-template-columns: 1fr !important;
    }
  }
}
</style>
