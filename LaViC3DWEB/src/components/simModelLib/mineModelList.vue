<template>
  <div style="height: 100vh;overflow-y: auto;" class="fade-in flex bg-base-100 px-8">
    <!-- 主内容区 -->
    <div class="main-content w-full">
      <!-- 顶部Tab切换 -->
      <div class="mt-6 mb-4 flex justify-start">
        <div class="daisy-join bg-base-200 p-1 rounded-lg border border-base-300">
          <button 
            class="daisy-btn daisy-join-item px-6 transition-all duration-200"
            :class="activeTab === 'agents' ? 'daisy-btn-primary shadow-md' : 'daisy-btn-ghost'"
            @click="activeTab = 'agents'"
          >
            <i class="fas fa-fighter-jet mr-2"></i>
            装备智能体
          </button>
          <button 
            class="daisy-btn daisy-join-item px-6 transition-all duration-200"
            :class="activeTab === 'environment' ? 'daisy-btn-primary shadow-md' : 'daisy-btn-ghost'"
            @click="activeTab = 'environment'"
          >
            <i class="fas fa-city mr-2"></i>
            环境资产
          </button>
          <button
            class="daisy-btn daisy-join-item px-6 transition-all duration-200"
            :class="activeTab === 'elevation' ? 'daisy-btn-primary shadow-md' : 'daisy-btn-ghost'"
            @click="activeTab = 'elevation'"
          >
            <i class="fas fa-mountain mr-2"></i>
            高程数据
          </button>
        </div>
      </div>

      <div v-if="activeTab === 'agents'">
        <!-- 操作栏 -->
        <div class="bg-white gaea-dark:bg-gray-800 rounded-lg shadow-sm mb-6 pl-0">
          <div class="flex flex-wrap gap-4 items-end justify-between p-6">
            <!-- 搜索和筛选区域 -->
            <div class="flex flex-wrap items-center gap-3 flex-grow ">
              <div class="w-48">
                  <label for="creator-filter" class="block font-medium daisy-text-base-content">创建人</label>
                  <div class="pt-2">
                      <select id="creator-filter" v-model="createdBy" @change="getAgentList" class="daisy-select">
                          <option v-for="item in filterUserData" :key="item.value" :value="item.value">{{ item.text }}</option>
                      </select>
                  </div>
              </div>
              <!-- 参与方筛选 -->
              <div class="w-48">
                  <label for="camp-filter" class="block font-medium daisy-text-base-content">参与方</label>
                  <div class="pt-2">
                      <select id="camp-filter" v-model="participantFilter" @change="getAgentList" placeholder="请选择参与方" class="daisy-select">
                          <option value="">全部</option>
                          <option v-for="camp in campList" :key="camp.campSig" :value="camp.campSig">{{ camp.campName }}</option>
                      </select>
                  </div>
              </div>
              <!-- 搜索框 -->
              <div class="relative w-48">
                  <label class="block font-medium daisy-text-base-content">搜索</label>
                  <div class="pt-2">
                      <input type="text" @input="onSearchInput" v-model="searchQuery" class="daisy-input" placeholder="搜索我的模型...">
                  </div>
              </div>
            </div>
            
            <!-- 批量操作区域 -->
            <div class="flex items-center gap-3">
              <!-- OODA检查按钮 -->
              <!-- <button @click="showOODADialog" class="daisy-btn daisy-btn">
                <i class="fas fa-check-double"></i>
                OODA检查
              </button> -->
              
              <!-- 批量操作按钮 -->
              <button 
                class="daisy-btn daisy-btn-outline"
                :class="{'daisy-btn-active': batchMode}"
                @click="toggleBatchMode"
              >
                <i :class="batchMode ? 'fas fa-times' : 'fas fa-check-square'"></i>
                {{ batchMode ? '取消批量操作' : '批量操作' }}
              </button>
              
              <!-- 批量数据校验 - 只在批量模式且有选中项时显示 -->
              <button 
                v-if="batchMode && selectedAgents.length > 0"
                @click="validateSelectedAgents" 
                class="daisy-btn daisy-btn"
              >
                <i class="fas fa-clipboard-check"></i>
                批量数据校验 ({{ selectedAgents.length }})
              </button>
              
              <!-- 导出 -->
              <button @click="exportSelectedAgents" :disabled="selectedAgents.length === 0" class="daisy-btn daisy-btn">
                <i class="fas fa-download"></i>
                导出
              </button>
              
              <!-- 上传 -->
              <button @click="showUploadDialog" class="daisy-btn daisy-btn">
                <i class="fas fa-upload "></i>
                上传
              </button>
              
              <!-- 新增 -->
              <button @click="showAddAgentDialog" class="daisy-btn daisy-btn-primary">
                <i class="fas fa-plus"></i>
                新增
              </button>

              <!-- 从模板中新增 -->
              <button @click="showAddFromTemplateDialog" class="daisy-btn daisy-btn-primary">
                <i class="fas fa-plus"></i>
                在模板中新增
              </button>
            </div>
          </div>
        </div>
        
        <!-- 智能体列表 -->
        <div class="grid gap-6 mb-6" :class="gridCols">
          <!-- Loading 骨架屏 -->
          <template v-if="isLoading">
            <!-- Loading 指示器 -->
            <div class="col-span-full flex flex-col items-center justify-center py-12 mb-6">
              <span class="daisy-loading daisy-loading-spinner daisy-loading-xl daisy-text-primary mb-4"></span>
              <p class="text-lg font-medium text-gray-600 gaea-dark:text-gray-300">正在加载智能体数据...</p>
            </div>
            
            <!-- 骨架屏卡片 -->
            <div v-for="n in itemsPerPage" :key="`loading-${n}`" class="daisy-card daisy-card-compact daisy-bg-base-100 shadow-md w-full max-w-sm daisy-border opacity-60">
              <!-- 图片骨架 -->
              <figure class="relative">
                <div class="skeleton w-full h-48"></div>
                <div class="absolute top-2 right-2">
                  <div class="skeleton w-12 h-6 rounded-full"></div>
                </div>
              </figure>
              
              <!-- 内容骨架 -->
              <div class="p-4 daisy-card-body">
                <div class="flex justify-between items-start mb-2">
                  <div class="skeleton h-6 w-3/4"></div>
                  <div class="skeleton w-4 h-4 rounded"></div>
                </div>
                
                <div class="mt-2 space-y-2">
                  <div class="skeleton h-4 w-full"></div>
                  <div class="skeleton h-4 w-5/6"></div>
                  <div class="skeleton h-4 w-4/5"></div>
                  <div class="skeleton h-4 w-3/4"></div>
                  <div class="skeleton h-4 w-5/6"></div>
                </div>
                
                <!-- 按钮骨架 -->
                <div class="mt-3 flex flex-wrap gap-2">
                  <div class="skeleton w-8 h-8 rounded"></div>
                  <div class="skeleton w-8 h-8 rounded"></div>
                  <div class="skeleton w-8 h-8 rounded"></div>
                  <div class="skeleton w-8 h-8 rounded"></div>
                </div>
              </div>
            </div>
          </template>

          <!-- 智能体卡片 -->
          <template v-else>
            <div v-for="agent in agentsList" :key="agent.id" class="daisy-card daisy-card-compact daisy-bg-base-100 shadow-md hover:shadow-xl transition-shadow duration-300 w-full max-w-sm daisy-border">
              <!-- 智能体预览图 -->
              <figure class="relative">
                <img :src="agent.model?.thumbnail?.url || agent.modelUrlSymbols?.[0]?.thumbnail || '/img/mineModelImg/city.png'" alt="智能体图片" class="w-full h-48 object-cover">
                <div class="absolute top-2 right-2">
                  <span class="daisy-badge daisy-badge-soft"
                  :class="{
                    'daisy-badge-error': agent.agentCampName === '红方',
                    'daisy-badge-primary': agent.agentCampName === '蓝方',
                    'daisy-badge-neutral': agent.agentCampName === '导调方'
                  }">
                    {{ agent.agentCampName }}
                  </span>
                </div>
              </figure>
              
              <!-- 智能体信息 -->
              <div class="p-4 daisy-card-body">
                <div class="flex justify-between items-start">
                  <div class="text-lg font-medium" style="max-width: 95%; overflow: hidden; text-overflow: ellipsis; white-space: nowrap;" :title="agent.agentNameI18n">{{ agent.agentName }}</div>
                  <div class="flex">
                    <!-- 复选框 - 只在批量模式下显示 -->
                    <label v-if="batchMode" class="custom-checkbox flex items-center">
                      <input type="checkbox" v-model="agent.selected" @change="updateSelectedAgents(agent)" class="daisy-checkbox daisy-checkbox-sm daisy-checkbox-primary">
                    </label>
                  </div>
                </div>
                
                <div class="mt-2 space-y-1">
                  <div class="flex items-center text-sm text-gray-500 gaea-dark:text-gray-400">
                    <i class="fas fa-cogs mr-2"></i> 
                    类型：
                    <span v-if="agent.agentType === 'Instagent'" class="daisy-badge daisy-badge-primary daisy-badge-soft">装备智能体</span>
                    <span v-else class='daisy-badge daisy-badge-secondary daisy-badge-soft'>场景智能体</span>
                  </div>
                  <div class="flex items-center text-sm text-gray-500 gaea-dark:text-gray-400">
                    <i class="fas fa-user mr-2"></i> 
                    <span>创建人：{{ agent.audit?.createdBy }}</span>
                  </div>
                  <div class="flex items-center text-sm text-gray-500 gaea-dark:text-gray-400">
                    <i class="fas fa-clock mr-2"></i> 
                    <span>创建时间：{{ agent.audit?.createdOn }}</span>
                  </div>
                  <div class="flex items-center text-sm text-gray-500 gaea-dark:text-gray-400">
                    <i class="fas fa-user-edit mr-2"></i> 
                    <span>修改人：{{ agent.audit?.updatedBy }}</span>
                  </div>
                  <div class="flex items-center text-sm text-gray-500 gaea-dark:text-gray-400">
                    <i class="fas fa-history mr-2"></i> 
                    <span>修改时间：{{ agent.audit?.updatedOn }}</span>
                  </div>
                </div>
                <!-- 操作按钮 -->
                <div class="mt-3 flex flex-wrap gap-2 daisy-card-actions">
                  <div class="daisy-tooltip" data-tip="修改">
                    <button @click="editAgent(agent)" :disabled="agent.audit ? agent.audit.createdById != sessionUserId : false" class="daisy-btn daisy-btn-sm daisy-btn-primary daisy-btn-outline">
                        <i class="fas fa-edit"></i>
                    </button>
                  </div>
                  <div class="daisy-tooltip" data-tip="预览">
                    <button @click="showAgentDetail(agent)" class="daisy-btn daisy-btn-sm daisy-btn daisy-btn-outline">
                        <i class="fas fa-eye"></i>
                    </button>
                  </div>
                  <div class="daisy-tooltip" data-tip="详情">
                    <button @click="handleClickModelInfoDetails(agent)" class="daisy-btn daisy-btn-sm daisy-btn daisy-btn-outline">
                        <i class="fas fa-info"></i>
                    </button>
                  </div>
                  <div class="daisy-tooltip" data-tip="复制">
                    <button @click="handlecopyAgent(agent)" class="daisy-btn daisy-btn-sm daisy-btn daisy-btn-outline">
                        <i class="fas fa-copy"></i>
                    </button>
                  </div>
                  <div class="daisy-tooltip" data-tip="删除">
                    <button @click="handleDeleteAgent(agent)" :disabled="agent.audit ? agent.audit.createdById != sessionUserId : false" class="daisy-btn daisy-btn-sm daisy-btn-error daisy-btn-outline">
                        <i class="fas fa-trash"></i>
                    </button>
                  </div>
                </div>
              </div>
            </div>
          </template>
          
          <!-- 无数据提示 -->
          <div v-if="!isLoading && agentsList.length === 0" class="col-span-full flex flex-col items-center justify-center py-12 text-center">
            <i class="fas fa-robot text-6xl text-gray-300 gaea-dark:text-gray-600 mb-4"></i>
            <h3 class="text-lg font-medium text-gray-900 gaea-dark:text-white">没有找到智能体</h3>
            <p class="text-sm text-gray-500 gaea-dark:text-gray-400 mt-2">尝试调整搜索条件或创建新的智能体</p>
          </div>
        </div>
        
        <!-- 分页控件 -->
        <DataPagination 
            v-model:current="currentPage" 
            v-model:pageSize="itemsPerPage" 
            :total="totalItems" 
            :pageSizeOptions="[5, 10, 20, 50]" 
            @change="changePage"
          />
      </div>

      <!-- 环境资产组件 -->
      <div v-else-if="activeTab === 'environment'">
        <EnvironmentAssets />
      </div>

      <!-- 高程数据资产组件 -->
      <div v-else-if="activeTab === 'elevation'">
        <ElevationAssets />
      </div>
    </div>
    
    <!-- OODA检查模态框 -->
    <oodaInpect :showOODAInspect="showOODAInspect" @close="hideOODAInspect" />
    
    <!-- 上传模态框 -->
    <dialog id="upload_modal" class="daisy-modal">
      <div class="daisy-modal-box">
        <h3 class="text-lg font-bold">上传智能体配置</h3>
        <p class="py-4">请选择json格式的智能体配置文件进行上传</p>
        
        <div class="daisy-form-control w-full mb-4">
          <label class="daisy-label">
            <span class="daisy-label-text">选择文件</span>
          </label>
          <input type="file" accept=".json,.zip" @change="handleFileUpload" class="daisy-file-input daisy-file-input-bordered w-full" />
        </div>
        
        <!-- 上传进度 -->
        <div v-if="uploadProgress > 0" class="mb-4">
          <div class="text-sm text-gray-600 gaea-dark:text-gray-400 mb-1">上传进度: {{ uploadProgress }}%</div>
          <progress class="daisy-progress daisy-progress-primary w-full" :value="uploadProgress" max="100"></progress>
        </div>
        
        <div class="daisy-modal-action">
          <form method="dialog">
            <button class="daisy-btn daisy-btn-sm daisy-btn-outline mr-2" @click="hideUploadDialog">取消</button>
            <button class="daisy-btn daisy-btn-sm daisy-btn-primary" @click="uploadFile" :disabled="!selectedFile || uploadProgress > 0">
              确认上传
            </button>
          </form>
        </div>
      </div>
    </dialog>
    
    <!-- 新增智能体模态框 -->
    <dialog id="add_agent_modal" class="daisy-modal">
      <div class="daisy-modal-box max-w-4xl">
        <h3 class="text-lg font-bold">新增智能体</h3>
        
        <!-- 步骤指示器 -->
        <ul class="daisy-steps daisy-steps-horizontal w-full mt-4 mb-6">
          <li class="daisy-step" :class="{'daisy-step-primary': addAgentStep >= 1}">选择类型</li>
          <li class="daisy-step" :class="{'daisy-step-primary': addAgentStep >= 2}">关键信息</li>
          <li class="daisy-step" :class="{'daisy-step-primary': addAgentStep >= 3}">基本信息</li>
          <li class="daisy-step" :class="{'daisy-step-primary': addAgentStep >= 4}">确认创建</li>
        </ul>
        
        <!-- 步骤1：选择类型 -->
        <div v-if="addAgentStep === 1" class="py-4">
          <p class="mb-4">智能体类型</p>
          
          <div class="flex gap-4">
            <div class="daisy-form-control">
              <label class="daisy-label cursor-pointer justify-start gap-4">
                <input type="radio" v-model="addAgentForm.agentType" value="Instagent" class="daisy-radio daisy-radio-primary" />
                <span class="daisy-label-text">装备智能体</span>
              </label>
            </div>
            <div class="daisy-form-control">
              <label class="daisy-label cursor-pointer justify-start gap-4">
                <input type="radio" v-model="addAgentForm.agentType" value="Scene" class="daisy-radio daisy-radio-primary" />
                <span class="daisy-label-text">场景智能体</span>
              </label>
            </div>
          </div>
          
          <!-- 装备智能体说明 -->
          <div v-if="addAgentForm.agentType === 'Instagent'" class="mt-6 bg-base-200 p-4 rounded-lg">
            <p class="text-sm text-indent mb-4">
              装备智能体指的是飞机、潜艇、车辆等具备移动能力的实体。在体本系仿真平台中,对这些实体进行细致的建
              模,旨在捕捉其独特的特性。建模内容包括但不限于单装备的通用配置、通信协议、大闭环任务功能、外接实
              装通信内核、数理动力学模型、参数配置、兴趣点、感知范围集合和感知域或、动作、内含路径、行为OODA闭环、约束
              围栏和子级实体等多个方面。
            </p>
            <div class="flex justify-around items-center mt-4">
              <img src="/img/mineModelImg/plain.png" alt="飞机" class="h-30 object-contain" />
              <img src="/img/mineModelImg/Boat.png" alt="船只" class="h-30 object-contain" />
              <img src="/img/mineModelImg/cat.png" alt="车辆" class="h-30 object-contain" />
            </div>
          </div>
          
          <!-- 场景智能体说明 -->
          <div v-else-if="addAgentForm.agentType === 'Scene'" class="mt-6 bg-base-200 p-4 rounded-lg">
            <p class="text-sm text-indent mb-4">
              场景智能体是指某个机场、某片海域、某个城市等不可移动的实体。在体系仿真平台中,场景智能体的建模关
              注其独特特性的细致表达。建模内容包括单装备的通用配置、兴趣点、感知范围集合和感知域、内含路径、行为OODA
              闭环、约束围栏等多个方面。
            </p>
            <div class="flex justify-around items-center mt-4">
              <img src="/img/mineModelImg/sea.png" alt="海域" class="h-30 object-contain" />
              <img src="/img/mineModelImg/city.png" alt="城市" class="h-30 object-contain" />
            </div>
          </div>
        </div>
        
        <!-- 步骤2：关键信息 -->
        <div v-if="addAgentStep === 2" class="py-4">
          <div class="daisy-form-control mb-4">
            <label class="daisy-label">
              <span class="daisy-label-text">智能体关键字 <span class="text-error">*</span></span>
            </label>
            <input type="text" v-model="addAgentForm.agentKeyword" @input="checkKeyword" placeholder="输入关键字(关键字只能输入大小写字母及_)" class="daisy-input daisy-input-bordered w-full" />
          </div>
          <div class="daisy-form-control mb-4 flex justify-start items-center gap-4" v-if="addAgentForm.agentType !== 'Scene'">
            <label class="daisy-label">
              <span class="daisy-label-text">是否自定义上传模型 <span class="text-error">*</span></span>
            </label>
            <label class="daisy-label cursor-pointer justify-start gap-4">
              <input type="radio" v-model="addAgentForm.isCustomModel" value="1" class="daisy-radio daisy-radio-primary" />
              <span class="daisy-label-text">是</span>
            </label>
            <label class="daisy-label cursor-pointer justify-start gap-4">
              <input type="radio" v-model="addAgentForm.isCustomModel" value="0" checked class="daisy-radio daisy-radio-primary" />
              <span class="daisy-label-text">否</span>
            </label>
          </div>
          <div class="daisy-form-control mb-4 mineDialogAddModel" v-if="addAgentForm.agentType !== 'Scene'">
            <div v-if="addAgentForm.isCustomModel === '0'">
              <label class="daisy-label">
                <span class="daisy-label-text">选择已有仿真模型 <span class="text-error">*</span></span>
              </label>
              <a-select 
                v-model:value="addAgentForm.agentModelKey" 
                placeholder="请选择仿真模型"
                show-search
                :getPopupContainer="triggerNode => triggerNode.parentNode"
                :filter-option="filterSimulationModels"
                class="w-full"
                style="width: 100%;"
              >
                <a-select-option v-for="model in simulationModels" :key="model.agentKey" :value="model.agentKey">
                  {{ model.agentName }}
                </a-select-option>
              </a-select>
            </div>
            <div v-else>
              <CustomUpload 
                ref="customUploadRef"
                :initial-data="uploadData"
                @change="handleUploadChange"
              />
            </div>
          </div>
        </div>
        
        <!-- 步骤3：基本信息 -->
        <div v-if="addAgentStep === 3" class="py-4">
          <div class="daisy-form-control mb-4">
            <label class="daisy-label">
              <span class="daisy-label-text">智能体名称 <span class="text-error">*</span></span>
            </label>
            <input type="text" v-model="addAgentForm.agentName" placeholder="输入智能体名称" class="daisy-input daisy-input-bordered w-full" />
          </div>
          
          <div class="daisy-form-control mb-4">
            <label class="daisy-label">
              <span class="daisy-label-text">智能体国际化名称 <span class="text-error">*</span></span>
            </label>
            <input type="text" v-model="addAgentForm.agentNameI18n" placeholder="输入国际化名称" class="daisy-input daisy-input-bordered w-full" />
          </div>
          <div class="daisy-form-control mb-4">
            <label class="daisy-label">
              <span class="daisy-label-text">智能体描述</span>
            </label>
            <textarea v-model="addAgentForm.agentDesc" placeholder="输入智能体描述" class="daisy-textarea daisy-textarea-bordered w-full" rows="3"></textarea>
          </div>
          
          <div class="daisy-form-control mb-4">
            <label class="daisy-label">
              <span class="daisy-label-text">参与方 <span class="text-error">*</span></span>
            </label>
            <select v-model="addAgentForm.agentCamp" class="daisy-select daisy-select-bordered w-full">
              <option value="" disabled>请选择参与方</option>
              <option v-for="camp in campList" :key="camp.campSig" :value="camp.campSig">{{ camp.campName }}</option>
            </select>
          </div>
          
          <div v-if="addAgentForm.agentType === 'Instagent'" class="daisy-form-control mb-4">
            <label class="daisy-label">
              <span class="daisy-label-text">装备类型 <span class="text-error">*</span></span>
            </label>
            <agentJetds :jetdsList="addAgentForm.agentJetdsCodes" :showAction="false" @changeJetdsCodes="handleChangeJetdsCodes" />
          </div>
        </div>
        
        <!-- 步骤4：确认创建 -->
        <div v-if="addAgentStep === 4" class="py-4">
          <h4 class="font-semibold mb-2">请确认以下信息</h4>
          
          <div class="bg-gray-100 gaea-dark:bg-gray-700 p-4 rounded-lg mb-4">
            <div class="mb-2">
              <span class="font-semibold">智能体类型:</span> 
              {{ addAgentForm.agentType === 'Instagent' ? '装备智能体' : '场景智能体' }}
            </div>
            <div class="mb-2">
              <span class="font-semibold">智能体关键字:</span> {{ addAgentForm.agentKeyword }}
            </div>
            <div class="mb-2">
              <span class="font-semibold">仿真模型:</span> 
              {{ getModelName(addAgentForm.agentModelKey) }}
            </div>
            <div class="mb-2">
              <span class="font-semibold">中文名称:</span> {{ addAgentForm.agentName }}
            </div>
            <div class="mb-2">
              <span class="font-semibold">英文名称:</span> {{ addAgentForm.agentNameI18n }}
            </div>
            <div class="mb-2">
              <span class="font-semibold">参与方:</span> 
              {{ getParticipantName(addAgentForm.agentCamp) }}
            </div>
            <!-- <div v-if="addAgentForm.agentType === 'Instagent'" class="mb-2">
              <span class="font-semibold">装备类型:</span> 
              <span v-for="(item,index) in addAgentForm.agentJetdsCodes" :key="index">{{ item }}</span>
            </div> -->
          </div>
        </div>
        
        <div class="daisy-modal-action">
          <form method="dialog">
            <button class="daisy-btn daisy-btn-sm daisy-btn-outline mr-2" @click.prevent="hideAddAgentDialog">取消</button>
            <button v-if="addAgentStep > 1" @click.prevent="prevStep" class="daisy-btn daisy-btn-sm daisy-btn-outline mr-2">上一步</button>
            <button v-if="addAgentStep < 4" @click.prevent="nextStep" class="daisy-btn daisy-btn-sm daisy-btn-primary" 
                    :disabled="!canProceedToNextStep">下一步</button>
            <button v-if="addAgentStep === 4" @click.prevent="createNewAgent" class="daisy-btn daisy-btn-sm daisy-btn-primary ml-2">创建</button>
          </form>
        </div>
      </div>
    </dialog>

        <!-- 从模板新增模态框 -->
    <dialog id="add_from_template_modal" class="daisy-modal">
          <div class="daisy-modal-box max-w-5xl h-[80vh] flex flex-col">
            <h3 class="text-lg font-bold">从模板新增</h3>
            <div class="mt-2 mb-2 shrink-0">
              <div class="daisy-join">
                <button
                  v-for="c in templateFilterOptions"
                  :key="String(c.value ?? 'all')"
                  class="daisy-btn daisy-join-item rounded-full"
                  :class="templateFilterCategory === c.value ? 'daisy-btn-primary' : 'daisy-btn-ghost'"
                  @click="getModelUrlList(2,c.value)"
                >
                  {{ c.name }}
                </button>
              </div>
            </div>
            <!-- <div class="mt-4 mb-6 flex items-center gap-4 shrink-0">
              <div class="daisy-form-control">
                <label class="daisy-label">
                  <span class="daisy-label-text">数量</span>
                </label>
                <a-input-number v-model:value="templateAddCount" :min="1" :precision="0" />
              </div>
            </div> -->
            <div class="grid grid-cols-1 sm:grid-cols-2 lg:grid-cols-3 xl:grid-cols-4 gap-4 flex-1 overflow-y-auto pr-1 items-start template-grid">
              <div 
                v-for="model in simulationModels" 
                :key="model.agentKey" 
                class="daisy-card daisy-card-compact daisy-bg-base-100 shadow-md transition-all duration-200 cursor-pointer h-auto template-card"
                :class="{'border-2 border-primary': selectedTemplateKey === model.agentKey}"
                @click="selectTemplate(model)">
              <figure class="relative">
                <img :src="model.model?.thumbnail?.url || model.modelUrlSymbols?.[0]?.thumbnail || '/img/mineModelImg/city.png'" class="w-full h-40 object-cover" />
              </figure>
            <div class="p-4 daisy-card-body">
              <div class="flex justify-between items-center gap-2">
                <div class="text-sm font-medium truncate max-w-[70%]" :title="model.agentName">{{ model.agentName }}</div>
                <span class="daisy-badge daisy-badge-soft whitespace-nowrap flex-none" 
                  :class="{
                    'daisy-badge-error': model.agentCampName === '红方',
                    'daisy-badge-primary': model.agentCampName === '蓝方',
                    'daisy-badge-neutral': model.agentCampName === '导调方'
                  }">
                  {{ model.agentCampName || '未分组' }}
                </span>
              </div>
              <div class="mt-2 text-xs text-gray-500 gaea-dark:text-gray-400 line-clamp-2" :title="model.agentDesc">{{ model.agentDesc || '暂无描述' }}</div>
            </div>
          </div>
        </div>
        <div class="daisy-modal-action shrink-0">
          <form method="dialog">
            <button class="daisy-btn daisy-btn-sm daisy-btn-outline mr-2" @click.prevent="hideAddFromTemplateDialog">取消</button>
            <button class="daisy-btn daisy-btn-sm daisy-btn-primary" :disabled="!selectedTemplateKey" @click.prevent="proceedFromTemplate">确认</button>
          </form>
        </div>
      </div>
    </dialog>
    
    <!-- 校验结果模态框 -->
    <div class="daisy-modal daisy-modal-bottom sm:daisy-modal-middle" :class="{'daisy-modal-open': showValidationModal}">
      <div class="daisy-modal-box relative">
        <h3 class="font-bold text-lg mb-4">数据校验结果</h3>
        
        <div v-if="validationResult.success" class="daisy-alert daisy-alert-success mb-4">
          <i class="fas fa-check-circle mr-2"></i>
          <span>数据校验通过</span>
        </div>
        
        <div v-if="!validationResult.success" class="mb-4">
          <div class="daisy-alert daisy-alert-error mb-4">
            <i class="fas fa-exclamation-triangle mr-2"></i>
            <span>数据校验失败</span>
          </div>
          
          <div class="overflow-x-auto">
            <table class="daisy-table daisy-table-compact w-full">
              <thead>
                <tr>
                  <th>智能体</th>
                  <th>错误项</th>
                  <th>错误描述</th>
                </tr>
              </thead>
              <tbody>
                <tr v-for="(error, index) in validationResult.errors" :key="index">
                  <td>{{ error.agentName }}</td>
                  <td>{{ error.field }}</td>
                  <td>{{ error.message }}</td>
                </tr>
              </tbody>
            </table>
          </div>
        </div>
        
        <div class="daisy-modal-action">
          <button @click="hideValidationDialog" class="daisy-btn daisy-btn-sm">关闭</button>
        </div>
      </div>
    </div>
    
    <!-- 删除确认模态框 -->
    <dialog id="delete_confirm_modal" class="daisy-modal">
      <div class="daisy-modal-box">
        <h3 class="text-lg font-bold">确认删除</h3>
        <p class="py-4">您确定要删除该智能体吗？此操作不可撤销。</p>
        <div class="daisy-modal-action">
          <form method="dialog">
            <button class="daisy-btn daisy-btn-sm daisy-btn-outline mr-2" @click="hideDeleteConfirmDialog">取消</button>
            <button class="daisy-btn daisy-btn-sm daisy-btn-error" @click="confirmDelete">删除</button>
          </form>
        </div>
      </div>
    </dialog>
    
    <!-- 智能体详情模态框 -->
    <dialog id="agent_detail_modal" class="daisy-modal">
      <div class="daisy-modal-box w-11/12 max-w-5xl">
        <div v-if="selectedAgentDetail">
          <h3 class="text-lg font-bold mb-4">智能体详情</h3>
          <div class="grid grid-cols-1 md:grid-cols-3 gap-4">
            <div class="md:col-span-1 flex justify-center">
              <img :src="selectedAgentDetail.modelUrlSymbols?.[0]?.thumbnail" class="rounded-lg w-80 h-45 object-cover" />
            </div>
            <div class="md:col-span-2">
              <div class="grid grid-cols-2 gap-4">
                <div class="daisy-form-control">
                  <label class="daisy-label"><span class="daisy-label-text font-bold">中文名称</span></label>
                  <p>{{ selectedAgentDetail.agentNameI18n }}</p>
                </div>
                <div class="daisy-form-control">
                  <label class="daisy-label"><span class="daisy-label-text font-bold">英文名称</span></label>
                  <p>{{ selectedAgentDetail.agentName || '无' }}</p>
                </div>
                <div class="daisy-form-control">
                  <label class="daisy-label"><span class="daisy-label-text font-bold">智能体类型</span></label>
                  <p>{{ selectedAgentDetail.agentType == 'Instagent' ?'装备智能体' : '场景智能体' }}</p>
                </div>
                <div class="daisy-form-control">
                  <label class="daisy-label"><span class="daisy-label-text font-bold">创建人</span></label>
                  <p>{{ selectedAgentDetail.audit?.createdBy }}</p>
                </div>
                <div class="daisy-form-control">
                  <label class="daisy-label"><span class="daisy-label-text font-bold">创建时间</span></label>
                  <p>{{ selectedAgentDetail.audit?.createdOn }}</p>
                </div>
                <div class="daisy-form-control">
                  <label class="daisy-label"><span class="daisy-label-text font-bold">最后更新时间</span></label>
                  <p>{{ selectedAgentDetail.audit?.updatedOn }}</p>
                </div>
              </div>
            </div>
          </div>
          
          <div class="mt-4">
            <div class="daisy-form-control">
              <label class="daisy-label"><span class="daisy-label-text font-bold">描述</span></label>
              <p class="whitespace-pre-line">{{ selectedAgentDetail.agentDesc || '暂无描述' }}</p>
            </div>
          </div>
          
          <!-- <div class="mt-4">
            <div class="daisy-form-control">
              <label class="daisy-label"><span class="daisy-label-text font-bold">能力清单</span></label>
              <ul class="list-disc pl-5" v-if="selectedAgentDetail.abilities && selectedAgentDetail.abilities.length > 0">
                <li v-for="(ability, index) in selectedAgentDetail.abilities" :key="index">
                  {{ ability }}
                </li>
              </ul>
              <p v-else>暂无能力信息</p>
            </div>
          </div> -->
        </div>
        <div class="daisy-modal-action">
          <form method="dialog">
            <button class="daisy-btn daisy-btn-sm">关闭</button>
          </form>
        </div>
      </div>
    </dialog>

    <!-- 确认覆盖弹窗 -->
    <dialog id="confirm_cover_modal" class="daisy-modal">
      <div class="daisy-modal-box">
        <h3 class="text-lg font-bold">确认覆盖</h3>
        <p class="py-4">{{ existAgentMsg }}</p>
        <div class="daisy-modal-action">
        <form method="dialog">
            <button class="daisy-btn daisy-btn-sm daisy-btn-outline mr-2" @click="hideConfirmCoverDialog">取消</button>
            <button class="daisy-btn daisy-btn-sm daisy-btn-primary" @click="confirmCover">确认</button>
            </form>
        </div>
      </div>
      
    </dialog>
  </div>
</template>

<script setup>
import { ref, computed, onMounted, watch } from 'vue';
import DataPagination from '../Common/DataPagination.vue';
import { getAllAgent,getAllCamp,findUserByTenant,deleteAgent,copyAgent,isAgentExist,inputAgent,saveAgent,copyAgentModel, queryBusinessType } from '../../utils/cesium.js';
import { message } from 'ant-design-vue';
import oodaInpect from './oodaInpect.vue';
import EnvironmentAssets from './EnvironmentAssets.vue';
import ElevationAssets from './ElevationAssets.vue';
import agentJetds from './agentJetds.vue';
import CustomUpload from './CustomUpload.vue';
import { useRouter } from 'vue-router';
import { useStore } from 'vuex';

// 容器宽度响应式计算
const containerWidth = ref(window.innerWidth);

// 监听窗口大小变化和聊天助手宽度变化
const updateContainerWidth = () => {
  // 获取主内容区域的实际宽度
  const mainContent = document.querySelector('.main-content');
  if (mainContent) {
    containerWidth.value = mainContent.offsetWidth;
  } else {
    // 备用计算方法
    const chatAssistantElement = document.querySelector('.Layout_scenarioCaseDetails');
    const sidebarElement = document.querySelector('.layout-container-leftSilde');
    const chatAssistantWidth = chatAssistantElement ? chatAssistantElement.offsetWidth : 0;
    const sidebarWidth = sidebarElement ? sidebarElement.offsetWidth : 0;
    containerWidth.value = window.innerWidth - chatAssistantWidth - sidebarWidth;
  }
};

// 动态计算网格列数
const gridCols = computed(() => {
  const width = containerWidth.value;
  
  // 根据实际可用宽度计算列数
  if (width < 640) {
    return 'grid-cols-1'; // 手机
  } else if (width < 768) {
    return 'grid-cols-2'; // 小平板
  } else if (width < 1024) {
    return 'grid-cols-2'; // 平板
  } else if (width < 1280) {
    return 'grid-cols-3'; // 小桌面
  } else if (width < 1536) {
    return 'grid-cols-4'; // 中等桌面
  } else if (width < 1920) {
    return 'grid-cols-5'; // 大桌面
  } else {
    return 'grid-cols-5'; // 超大桌面
  }
});

// 数据初始化
const store = useStore();
const router = useRouter();
const activeTab = ref('agents');
const agentsList = ref([]);
let totalItems = ref(0)
let createdBy = ref('')
// Loading状态
const isLoading = ref(false);

// 搜索和筛选
const searchQuery = ref('');
const participantFilter = ref('');
let searchTimer = null
let lastFetchId = 0
const lastQuery = ref('')

// 被选中的智能体
const selectedAgents = ref([]);
// 添加批量操作模式控制
const batchMode = ref(false);

// 分页相关状态
const currentPage = ref(1);
const itemsPerPage = ref(10);
let filterUserData = ref([])
// 新增智能体功能
const addAgentStep = ref(1);
const simulationModels = ref([]);
const templateFilterOptions = ref([{ name: '全部', value: null }])
const templateFilterCategory = ref(null)

// 仿真模型搜索过滤函数
const filterSimulationModels = (input, option) => {
  if (!input) return true;
  
  // 通过 option.value 找到对应的模型数据
  const model = simulationModels.value.find(m => m.agentKey === option.value);
  if (!model) return false;
  
  // 在模型名称中搜索
  return model.agentName.toLowerCase().indexOf(input.toLowerCase()) >= 0;
};

const addAgentForm = ref({
  agentType: 'Instagent',
  agentJetdsCodes: [],
  isCustomModel: '0'
});
const templateAddCount = ref(1);
const selectedTemplateKey = ref('');
// 上传组件引用和数据
const customUploadRef = ref(null);
const uploadData = ref({
  thumbnailData: null,
  mapIconData: null,
  modelUrlData: null
});

// 缓存状态保存函数
const saveCacheState = () => {
  const cacheData = {
    filterValue: {
      createdBy: createdBy.value,
      participantFilter: participantFilter.value,
      searchQuery: searchQuery.value
    },
    pageNum: currentPage.value,
    pageSize: itemsPerPage.value,
    activeTab: activeTab.value,
    lastUpdateTime: Date.now()
  };
  store.commit('SET_mineModelListCache', cacheData);
};

// 监听 activeTab 变化保存状态
watch(activeTab, () => {
  saveCacheState();
});

// 监听搜索和筛选条件变化，重置分页
watch([searchQuery, participantFilter], () => {
  currentPage.value = 1;
});

// 处理点击模型详情介绍
const handleClickModelInfoDetails = (agent) => {
  // 保存当前页面状态到缓存
  saveCacheState();
  console.log('保存mineModelList缓存状态');
  
  // 设置导航来源标记
  sessionStorage.setItem('navigationSource', 'mineModelList');
  
  router.push({
    path: '/mineModelList_ModelInfoDetails',
    query: {
      agentKey: agent.agentKey,
      agentName: agent.agentName,
    }
  })
}

// 处理上传组件数据变化
const handleUploadChange = (data) => {
  uploadData.value = data;
  // 更新表单数据
  addAgentForm.value.thumbnailData = data.thumbnailData;
  addAgentForm.value.mapIconData = data.mapIconData;
  addAgentForm.value.modelUrlData = data.modelUrlData;
};

// 接收装备分类选择后回传给父组件
const handleChangeJetdsCodes = (item) => {
    addAgentForm.value.agentJetdsCodes = item
}

//获取到三维模型库的数据
const getModelUrlList =(type,id) => {
  let data = {
        pageNum: 1,
        findUserId: '',
        pageSize: 9999,
    }
  if(type === 1) {
    data.agentTag = 1
  }
  if(type === 2) {
    data.agentTag = 1
    data.businessType = id
  }
  templateFilterCategory.value = id || null
  getAllAgent(data).then(res => {
        if(res.code === 200) {
            simulationModels.value = res.data.content
            //循环simulationModels.value，只保留agentType为Instagent的
            simulationModels.value = simulationModels.value.filter(item => item.agentType === 'Instagent')
        }else{
            message.error(res.message)
        }
    })
}

// 检查关键字
const checkKeyword = () => {
  //关键字限制字母开头，只能输入大小写字母及_
  if (!/^[a-zA-Z_]+$/.test(addAgentForm.value.agentKeyword)) {
    addAgentForm.value.agentKeyword = addAgentForm.value.agentKeyword.replace(/[^a-zA-Z_]/g, '');
  }
};

let sessionUserId = sessionStorage.getItem('userId')
//获取到筛选的用户的数据
const getFiltersUser = () => {
  findUserByTenant().then(res => {
    if(res.code === 200) {
        filterUserData.value = res.data.map(item => {
          return {
              text: item.name || '佚名',
              value: item.id
          }
        })
        //插入全部
        filterUserData.value.unshift({
          text: '全部',
          value: ''
        })
        
        // 只有在没有设置创建人筛选时才使用默认值（当前用户）
        if (!createdBy.value) {
          createdBy.value = sessionUserId
        }
        
        getAgentList()
    }else{
        message.error(res.message)
    }
  })
}

let campList = ref([])
//获取到所有参与方
const getCampList = async () => {
  const res = await getAllCamp()
  if (res.code === 200) {
    campList.value = res.data
  }else{
    message.error(res.message)
  }
}

//获取到所有仿真模型
const getAgentList = async () => {
    const fetchId = ++lastFetchId
    if (searchQuery.value !== lastQuery.value) {
      currentPage.value = 1
      lastQuery.value = searchQuery.value
    }
    isLoading.value = true; // 开始加载
    try {
        let data = {
            agentKwd: searchQuery.value,
            findUserId: createdBy.value,
            pageNum: currentPage.value,
            pageSize: itemsPerPage.value
        }
        if(participantFilter.value === '') {
            delete data.campSig
        }else{
            data.campSig = participantFilter.value
        }
        const res = await getAllAgent(data)
        if (fetchId !== lastFetchId) {
          return
        }
        if (res.code === 200) {
            totalItems.value = res.data.totalElements
            const selectedKeys = Array.isArray(selectedAgents.value) ? selectedAgents.value : []
            agentsList.value = res.data.content.map((agent) => {
              const selected = selectedKeys.includes(agent.agentKey)
              return { ...agent, selected }
            })
            
            // 保存当前筛选和分页状态到缓存
            saveCacheState();
        }else{
            message.error(res.message)
        }
    } finally {
      isLoading.value = false; // 结束加载
    }
}

const onSearchInput = () => {
  if (searchTimer) clearTimeout(searchTimer)
  searchTimer = setTimeout(() => {
    getAgentList()
  }, 250)
}

// 分页变化处理函数
const changePage = ({ page }) => {
  currentPage.value = page
  
  // 在数据加载前保存分页状态到缓存
  saveCacheState();
  
  getAgentList()
}

// 获取参与方名称
const getParticipantName = (agentCamp) => {
  for (const item of campList.value) {
    if (item.campSig === agentCamp) {
      return item.campName
    }
  }
};

// 更新选中的智能体列表
const updateSelectedAgents = (agent) => {
  const key = agent.agentKey
  if (agent.selected) {
    if (!selectedAgents.value.includes(key)) {
      selectedAgents.value.push(key)
    }
  } else {
    const index = selectedAgents.value.indexOf(key)
    if (index !== -1) {
      selectedAgents.value.splice(index, 1)
    }
  }
};

// OODA检查相关
const showOODAInspect = ref(false);

// 显示OODA检查对话框
const _showOODADialog = () => {
  // 显示OODA检查组件
  showOODAInspect.value = true;
};

// 隐藏OODA检查对话框
const hideOODAInspect = () => {
  showOODAInspect.value = false;
};

// 批量数据校验
const validationResult = ref({
  success: false,
  errors: []
});
const showValidationModal = ref(false);

const validateSelectedAgents = () => {
  // 模拟校验过程
  console.log(`校验选中的智能体: ${selectedAgents.value.join(', ')}`);
  
  // 随机生成校验结果 (示例)
  const success = Math.random() > 0.5;
  
  validationResult.value = {
    success: success,
    errors: success ? [] : [
      {
        agentName: agentsList.value.find(a => a.id === selectedAgents.value[0])?.agentName,
        field: '参数配置',
        message: '缺少必要的航行参数'
      },
      {
        agentName: agentsList.value.find(a => a.id === selectedAgents.value[0])?.agentName,
        field: '模型关联',
        message: '模型版本不兼容'
      }
    ]
  };
  
  // 显示校验结果对话框
  showValidationModal.value = true;
};

const hideValidationDialog = () => {
  showValidationModal.value = false;
};

//导出接口的请求类型，因为合并服务，需要根据配置来适应
let requestType = ref('')
if(window.requestType === 'unified') {
    requestType.value = 'lavic-core'
}else {
    requestType.value = 'lavic_model'
}

// 导出功能
const exportSelectedAgents = () => {
    message.success('正在下载请稍后！')
    try{
        const xhr = new XMLHttpRequest();
        const queryString = selectedAgents.value.map(key => `agentKeys=${encodeURIComponent(key)}`).join('&');
        const url = `${window.BaseUrl}/${requestType.value}/exportAgent?${queryString}`;

        xhr.open('post', url);
        xhr.setRequestHeader('Content-Type', 'application/json'); 
        // 添加Authorization请求头
        const token = sessionStorage.getItem('token');
        xhr.setRequestHeader('Authorization', 'admin-Token=' + token);
        xhr.responseType = 'blob'; // 必须设置为blob才能获取文件内容

        xhr.onload = () => {
        if(xhr.status === 200) {
            selectedAgents.value = []
            const blob = xhr.response;
            let filename = 'agentData.json'; // 默认文件名
            const contentDisposition = xhr.getResponseHeader('Content-Disposition');
            const matches = /filename[^;=\n]*=((['"]).*?\2|[^;\n]*)/.exec(contentDisposition);
            if (matches !== null && matches[1]) {
                // 解码URL编码的文件名
                try {
                    filename = decodeURIComponent(matches[1].replace(/['"]/g, '')); // 去除引号并解码URL编码
                } catch (e) {
                    // 如果解码失败，使用原始值
                    filename = matches[1].replace(/['"]/g, '');
                    console.error('文件名解码失败:', e);
                }
            }
            const a = document.createElement('a');
            const url = window.URL.createObjectURL(blob);
            a.href = url;
            a.download = filename; // 你可以根据需要更改文件名
            a.click();
            window.URL.revokeObjectURL(url);
        } else {
            message.error('下载失败！请重试！');
            selectedAgents.value = []
        }
        } 
        xhr.send();

    }catch(err) {
        console.log(err)
    }
};

// 上传功能
const selectedFile = ref(null);
const uploadProgress = ref(0);

const showUploadDialog = () => {
  document.getElementById('upload_modal').showModal();
};

const hideUploadDialog = () => {
  document.getElementById('upload_modal').close();
  selectedFile.value = null;
  uploadProgress.value = 0;
};

const handleFileUpload = (event) => {
  selectedFile.value = event.target.files[0];
};

let existAgentMsg = ref('')
//确认上传文件
const uploadFile = () => {
  if (!selectedFile.value) return;
  //判断文件中的智能体是否已存在
  isAgentExist({file: selectedFile.value}).then(res=>{
        if(res.code === 200) {
            if(Array.isArray(res.data)) {
                message.success('上传成功！')
                getAgentList()
            }
        }else if(res.code === 402) {
            //显示确认覆盖弹窗
            existAgentMsg.value = res.message;
            //显示确认覆盖弹窗
            document.getElementById('confirm_cover_modal').showModal();
            message.error(res.message)
        }else{
            message.error(res.message)
        }
    })
};

//取消确认覆盖
const hideConfirmCoverDialog = () => {
  document.getElementById('confirm_cover_modal').close();
}

//确认覆盖
const confirmCover = () => {
    inputAgent({file: selectedFile.value}).then(res=>{
        if(res.code === 200) {
            document.getElementById('confirm_cover_modal').close();
            getAgentList();
            message.success('上传成功！');
        }else {
            message.error(res.message)
        }
    })
}

const showAddAgentDialog = () => {
  // 重置新增智能体表单
  addAgentStep.value = 1;
  addAgentForm.value = {
    agentType: 'Instagent',
    agentJetdsCodes: [],
    isCustomModel: '0',
    agentKeyword: '',
    agentModelKey: '',
    agentName: '',
    agentNameI18n: '',
    agentDesc: '',
    agentCamp: '',
    thumbnailData: null,
    mapIconData: null,
    modelUrlData: null
  };
  
  // 重置上传数据
  uploadData.value = {
    thumbnailData: null,
    mapIconData: null,
    modelUrlData: null
  };
  
  document.getElementById('add_agent_modal').showModal();
};

const hideAddAgentDialog = () => {
  document.getElementById('add_agent_modal').close();
  // 清理上传数据
  if (customUploadRef.value) {
    customUploadRef.value.clearAll();
  }
};

const showAddFromTemplateDialog = () => {
  getModelUrlList(1)
  loadTemplateFilterOptions()
  templateAddCount.value = 1;
  selectedTemplateKey.value = '';
  document.getElementById('add_from_template_modal').showModal();
};

const hideAddFromTemplateDialog = () => {
  document.getElementById('add_from_template_modal').close();
};

const selectTemplate = (model) => {
  selectedTemplateKey.value = model.agentKey;
};

const proceedFromTemplate = () => {
  if (!selectedTemplateKey.value) {
    message.error('请选择一个模板');
    return;
  }
  copyAgent({
    agentKey: selectedTemplateKey.value,
    isGitLab: false
  }).then(res => {
    if (res.code === 200) {
      message.success('复制成功！');
      hideAddFromTemplateDialog();
      getAgentList();
    } else {
      message.error(res.message);
    }
  })
};

const nextStep = () => {
  if (addAgentStep.value < 4) {
    addAgentStep.value++;
  }
};

const prevStep = () => {
  if (addAgentStep.value > 1) {
    addAgentStep.value--;
  }
};

// 是否可以进入下一步
const canProceedToNextStep = computed(() => {
  switch (addAgentStep.value) {
    case 1:
      return addAgentForm.value.agentType;
    case 2:
      if (addAgentForm.value.agentType === 'Scene') {
        // 场景智能体仅需要关键字
        return addAgentForm.value.agentKeyword;
      } else {
        // 装备智能体需要关键字
        if (!addAgentForm.value.agentKeyword) return false;
        
        // 如果选择使用已有模型，需要选择模型
        if (addAgentForm.value.isCustomModel === '0') {
          return addAgentForm.value.agentModelKey;
        } else {
          // 如果选择自定义上传，需要上传三维模型文件
          return uploadData.value.modelUrlData !== null;
        }
      }
    case 3:
      return addAgentForm.value.agentName && 
             addAgentForm.value.agentNameI18n && 
             addAgentForm.value.agentCamp &&
             (addAgentForm.value.agentType !== 'Instagent' || (addAgentForm.value.agentJetdsCodes && addAgentForm.value.agentJetdsCodes.length > 0));
    default:
      return true;
  }
});

const getModelName = (modelKey) => {
  if (!modelKey) return '未选择';
  const model = simulationModels.value.find(m => m.agentKey === modelKey);
  return model ? (model.agentName || model.modelName || '未知模型') : '未知模型';
};

// 创建新智能体
const createNewAgent = () => {
    let data = {
        ...addAgentForm.value,
        freelanceable: false,
        gitLabStore: false,
        locatable: false,
        missionable: false,
        useIb: true,
        operatable: false,
        navigatable: false,
        agentCampName: getParticipantName(addAgentForm.value.agentCamp),
        stopCond: {
            "stopCondType": 1,
            "vicinityDist": 1,
            "loopTimes": 0
        }
    }
    
    // 如果是自定义上传模式，构建完整的 model 对象
    if (addAgentForm.value.isCustomModel === '1') {
        data.model = {
            modelName: addAgentForm.value.agentName,
            introduction: addAgentForm.value.agentDesc || '',
            description: {
                labels: [],
                previews: []
            }
        };

        // 添加缩略图信息
        if (addAgentForm.value.thumbnailData) {
            data.model.thumbnail = {
                url: addAgentForm.value.thumbnailData.url,
                selected: addAgentForm.value.thumbnailData.selected || true,
                mutexType: addAgentForm.value.thumbnailData.mutexType,
                fileSize: addAgentForm.value.thumbnailData.fileSize,
                bucket: addAgentForm.value.thumbnailData.bucket,
                ossSig: addAgentForm.value.thumbnailData.ossSig
            };
        }

        // 添加地图图标信息
        if (addAgentForm.value.mapIconData) {
            data.model.mapIconUrl = {
                url: addAgentForm.value.mapIconData.url,
                selected: addAgentForm.value.mapIconData.selected || true,
                mutexType: addAgentForm.value.mapIconData.mutexType,
                fileSize: addAgentForm.value.mapIconData.fileSize,
                bucket: addAgentForm.value.mapIconData.bucket,
                ossSig: addAgentForm.value.mapIconData.ossSig
            };
        }

        // 添加三维模型文件信息
        if (addAgentForm.value.modelUrlData) {
            data.model.dimModelUrls = [{
                url: addAgentForm.value.modelUrlData.url,
                selected: addAgentForm.value.modelUrlData.selected || true,
                mutexType: addAgentForm.value.modelUrlData.mutexType,
                fileSize: addAgentForm.value.modelUrlData.fileSize,
                bucket: addAgentForm.value.modelUrlData.bucket,
                ossSig: addAgentForm.value.modelUrlData.ossSig
            }];
        }
    }
    
    if (data.agentJetdsCodes && data.agentJetdsCodes.length > 0) {
        data.agentJetdsCodes.forEach(item => {
            // 把item.agentJetdsCode数组中的每个元素转换为字符串
            let codeVal = ''
            for (const jetdCode of item.agentJetdsCode) {
                codeVal += jetdCode
            }
            item.agentJetdsCode = codeVal
        })
    }
    
    saveAgent(data).then(res=>{
        if(res.code === 200) {
          if(addAgentForm.value.agentType === 'Instagent') {
            if(addAgentForm.value.isCustomModel === '0') {
              copyAgentModel({
                agentKey: res.data,
                agentModelKey: addAgentForm.value.agentModelKey
              }).then(copyRes=>{
                if(copyRes.code === 200) {
                  copyAgentModelSuccess(res.data)
                }else{
                  message.error(copyRes.message)
                }
              })
            } else {
              // 自定义上传模式直接成功
              copyAgentModelSuccess(res.data)
            }
          }else {
            // 自定义上传模式直接成功
            copyAgentModelSuccess(res.data)
          }
        }else{
          message.error(res.message)
        }
    })
};

//封装统一的创建成功后的操作
const copyAgentModelSuccess = (key) => {
  message.success('创建成功！')
  getAgentList();
  // 关闭对话框
  hideAddAgentDialog();
  // 跳转到编辑页面
  router.push({
    path: '/agentEditPage',
    query: {
      agentKey: key,
      page: 2,
      type: addAgentForm.value.agentType,
      status: 'update',
    }
  })
}

// 编辑智能体
const editAgent = (agent) => {
  // 打开新窗口，跳转到编辑页面
  router.push({
    path: '/agentEditPage',
    query: {
      agentKey: agent.agentKey,
      page: 2,
      type: agent.agentType,
      status: 'update',
    }
  })
  // window.open(`${window.toOutherUrl}#/login?agentKey=${agent.agentKey}&page=2&type=${agent.agentType}&status=update&token=${sessionStorage.getItem('token')}&userName=${sessionStorage.getItem('userName')}&tenantId=${sessionStorage.getItem('tenantId')}&userId=${sessionStorage.getItem('userId')}`, '_blank');
};

// 复制智能体
const handlecopyAgent = (agent) => {
  // 复制智能体逻辑
  copyAgent({
    agentKey: agent.agentKey,
    isGitLab: false
  }).then(res => {
    if (res.code === 200) {
      message.success('复制成功！');
      getAgentList()
    } else {
      message.error(res.message);
    }
  })
};

// 删除智能体
const deleteTarget = ref(null);

const handleDeleteAgent = (agent) => {
  deleteTarget.value = agent;
  document.getElementById('delete_confirm_modal').showModal();
};

const hideDeleteConfirmDialog = () => {
  document.getElementById('delete_confirm_modal').close();
  deleteTarget.value = null;
};
// 确认删除
const confirmDelete = () => {
  if (deleteTarget.value) {
    deleteAgent({id: deleteTarget.value.agentKey}).then(res => {
      if (res.code === 200) {
        message.success('删除成功！');
        hideDeleteConfirmDialog();
        getAgentList()
      }else{
        message.error(res.message);
      }
    })
  }
};

// 智能体详情模态框
const selectedAgentDetail = ref(null);

const showAgentDetail = (agent) => {
  router.push({
    path: '/agentEditPage',
    query: {
      agentKey: agent.agentKey,
      page: 2,
      type: agent.agentType,
      status: 'detail',
    }
  })
  // 确保处理完整的智能体对象及其属性
  // selectedAgentDetail.value = agent;
  // document.getElementById('agent_detail_modal').showModal();
};

// 切换批量操作模式
const toggleBatchMode = () => {
  batchMode.value = !batchMode.value;
  
  // 如果退出批量模式，清除所有选择
  if (!batchMode.value) {
    clearAllSelections();
  }
};

// 清除所有选择
const clearAllSelections = () => {
  selectedAgents.value = [];
  // 清除所有智能体的选中状态
  agentsList.value.forEach(agent => {
    agent.selected = false;
  });
};

// 生命周期钩子
onMounted(() => {
    // 首先检查是否需要恢复缓存
    const cache = store.getters.getMineModelListCache;
    const shouldRestoreCache = cache && 
      cache.lastUpdateTime && 
      (Date.now() - cache.lastUpdateTime) < 5 * 60 * 1000; // 5分钟内有效

    if (shouldRestoreCache) {
      console.log('恢复mineModelList缓存状态:', cache);
      
      // 恢复筛选状态
      if (cache.filterValue) {
        if (cache.filterValue.createdBy !== undefined) {
          createdBy.value = cache.filterValue.createdBy;
        }
        if (cache.filterValue.participantFilter !== undefined) {
          participantFilter.value = cache.filterValue.participantFilter;
        }
        if (cache.filterValue.searchQuery !== undefined) {
          searchQuery.value = cache.filterValue.searchQuery;
        }
      }
      
      // 恢复分页状态
      if (cache.pageNum !== undefined) {
        currentPage.value = cache.pageNum;
      }
      if (cache.pageSize !== undefined) {
        itemsPerPage.value = cache.pageSize;
      }
      
      // 恢复 activeTab
      if (cache.activeTab) {
        activeTab.value = cache.activeTab;
      }
      
      // 恢复缓存后重新加载数据
      getCampList();
      getModelUrlList();
      getFiltersUser();
      getAgentList(); // 使用恢复的状态加载数据
      loadTemplateFilterOptions()
    } else {
      // 没有缓存或缓存过期，正常初始化
      getCampList();
      getModelUrlList();
      getFiltersUser();
      getAgentList();
      loadTemplateFilterOptions()
    }
    
    // 初始化容器宽度
    updateContainerWidth();
    
    // 监听窗口大小变化
    window.addEventListener('resize', updateContainerWidth);
    
    // 监听DOM变化（聊天助手显示/隐藏）
    const observer = new MutationObserver((mutations) => {
      // 只在特定变化时更新，避免频繁计算
      let shouldUpdate = false;
      mutations.forEach(mutation => {
        if (mutation.target.classList.contains('Layout_scenarioCaseDetails') ||
            mutation.target.classList.contains('layout-container-leftSilde') ||
            (mutation.type === 'attributes' && mutation.attributeName === 'style')) {
          shouldUpdate = true;
        }
      });
      if (shouldUpdate) {
        updateContainerWidth();
      }
    });
    
    observer.observe(document.body, {
      childList: true,
      subtree: true,
      attributes: true,
      attributeFilter: ['style', 'class']
    });
    
    // 保存observer引用以便清理
    window._mineModelLayoutObserver = observer;
    
    // 初始化主题设置
    const savedTheme = localStorage.getItem('theme');
    if (savedTheme === 'gaea-dark' || (savedTheme === null && window.matchMedia('(prefers-color-scheme: gaea-dark)').matches)) {
        document.documentElement.setAttribute('data-theme', 'gaea-dark');
        document.documentElement.classList.add('gaea-dark');
    } else {
        document.documentElement.setAttribute('data-theme', 'gaea');
        document.documentElement.classList.remove('gaea-dark');
    }
});

const loadTemplateFilterOptions = async () => {
  try {
    const res = await queryBusinessType({ typeTag: 'Agent' })
    if (res.code === 200) {
      const list = res.data
      templateFilterOptions.value = [{
        name: '全部',
        value: null
      }, ...list.map(it => ({
        name: it.typeName,
        value: it.typeSig
      }))]
    }
  } catch {
    // ignore
  }
}
</script>

<style>
.text-indent {
  text-indent: 2em;
}
.template-grid {
  align-items: start;
  grid-auto-rows: max-content;
}
.template-card {
  height: auto;
}
</style>
