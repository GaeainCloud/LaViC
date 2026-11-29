<template>
  <div class="bg-base-100 h-screen w-full p-2 overflow-hidden box-border">
    <div class=" flex flex-col h-full overflow-hidden rounded-xl border border-base-300 ">
      <!-- 顶部操作栏 -->
      <div class="flex justify-between items-center px-6 py-2 border-b border-base-200 bg-base-100 z-10">
        <!-- 左侧返回按钮 -->
        <button class="daisy-btn daisy-btn-ghost gap-2 text-base-content/70 hover:text-base-content" @click="$router.back()">
            <i class="fas fa-arrow-left"></i> 返回
        </button>

        <!-- 右侧操作按钮 -->
        <div class="flex items-center gap-4">
          <div v-show="trainingStatus === 1 || trainingStatus === 2 || progress > 0" class="flex items-center gap-3 min-w-[240px] bg-base-200/50 px-3 py-1.5 rounded-lg border border-base-200">
            <div class="flex flex-col w-full">
              <div class="flex justify-between text-xs mb-1">
                 <span class="text-base-content/70 font-medium flex items-center gap-1">
                   <span v-if="trainingStatus === 1" key="status-running">
                     <i class="fas fa-spinner fa-spin text-primary"></i>
                   </span>
                   <span v-else-if="progress >= 100 || trainingStatus === 2" key="status-completed">
                     <i class="fas fa-check-circle text-success"></i>
                   </span>
                   <span key="status-text">
                     {{ stoppingTraining ? '停止中...' : (trainingStatus === 1 ? '训练中...' : (progress >= 100 || trainingStatus === 2 ? '训练完成' : '已暂停')) }}
                   </span>
                 </span>
                 <span class="font-bold text-primary">{{ progress }}%</span>
              </div>
              <progress class="daisy-progress daisy-progress-primary w-full h-1.5" :value="progress" max="100"></progress>
            </div>
          </div>

          <div v-show="trainingStatus === 1 || trainingStatus === 2 || progress > 0" class="font-mono text-sm font-bold text-base-content/70 bg-base-200/50 px-3 py-1.5 rounded-lg border border-base-200 min-w-[132px] text-center whitespace-nowrap">
             {{ elapsedTimeText }}
          </div>

          <div class="flex gap-2">
            <!-- <button class="daisy-btn daisy-btn-warning daisy-btn-outline gap-2">
              <i class="fas fa-check-circle"></i> <span>验证配置</span>
            </button> -->
            <button class="daisy-btn daisy-btn-primary gap-2" :disabled="trainingStatus === 1 || startingTraining" @click="saveConfig">
              <i class="fas fa-save"></i> <span>保存</span>
            </button>
            <button class="daisy-btn daisy-btn-outline daisy-btn-error gap-2" :disabled="trainingStatus !== 1 || stoppingTraining" @click="stopTraining">
              <span v-if="stoppingTraining" key="btn-stop-loading">
                <span class="loading loading-spinner loading-sm"></span>
                <span>正在停止...</span>
              </span>
              <span v-else key="btn-stop-normal">
                <i class="fas fa-stop"></i>
                <span>停止</span>
              </span>
            </button>
            <button class="daisy-btn daisy-btn-accent gap-2 text-white" :disabled="trainingStatus === 1 || startingTraining" @click="startTraining">
              <span v-if="startingTraining" key="btn-start-loading">
                <span class="loading loading-spinner loading-sm"></span>
                <span>启动中...</span>
              </span>
              <span v-else key="btn-start-normal">
                <i class="fas fa-play"></i>
                <span>训练</span>
              </span>
            </button>
          </div>
        </div>
      </div>

      <!-- 主体内容区域 -->
      <div class="flex flex-1 overflow-hidden">
        <!-- 左侧侧边栏：配置菜单 -->
        <div class="w-1/2 flex flex-col border-r-2 border-base-300 bg-base-50/50">
          <div class="flex-1 overflow-y-auto p-4 space-y-2">
            <div 
              v-for="(section, index) in configSections" 
              :key="index"
              class="daisy-collapse daisy-collapse-arrow border border-base-300 bg-base-100 rounded-lg transition-all duration-200 hover:shadow-sm"
              :class="{'border-primary shadow-sm daisy-collapse-open': activeSection === index, 'daisy-collapse-close': activeSection !== index}"
            >
              <div class="daisy-collapse-title flex items-center gap-3 py-3 min-h-0 cursor-pointer" @click="toggleSection(index)">
                <div 
                  class="w-8 h-8 rounded flex items-center justify-center shrink-0"
                  :class="section.iconClass"
                >
                  <i :class="section.icon"></i>
                </div>
                <div class="flex flex-col">
                  <span class="font-bold text-sm text-base-content">{{ section.title }}</span>
                  <span class="text-xs text-gray-400">{{ section.desc }}</span>
                </div>
              </div>
              <div class="daisy-collapse-content text-sm">
                <!-- 环境基座设置 -->
                <div v-if="index === 0" class="py-2 space-y-6">
                  <div class="form-control w-full">
                    <label class="label pt-0 pb-2 justify-start">
                      <span class="label-text font-bold text-sm">配置名称 <span class="text-error">*</span></span>
                    </label>
                    <input 
                      type="text" 
                      placeholder="请输入配置名称" 
                      class="daisy-input daisy-input-bordered w-full bg-base-200/30" 
                      :class="{'daisy-input-error': !configName}"
                      v-model="configName" 
                    />
                  </div>

                  <div class="form-control w-full">
                    <label class="label pt-0 pb-2 justify-start">
                      <span class="label-text font-bold text-sm">配置描述</span>
                    </label>
                    <textarea 
                      placeholder="请输入配置描述" 
                      class="daisy-textarea daisy-textarea-bordered w-full bg-base-200/30 h-20" 
                      v-model="configDesc"
                    ></textarea>
                  </div>

                  <div class="form-control w-full">
                    <label class="label pt-0 pb-2 justify-start">
                      <span class="label-text font-bold text-sm">仿真模型</span>
                    </label>

                    <div v-if="!resumeModelEchoOnly" class="space-y-3">
                      <div class="flex flex-wrap items-center gap-6 rounded-lg border border-base-200 bg-base-200/20 px-4 py-3">
                        <label class="flex items-center gap-2 cursor-pointer text-sm">
                          <input
                            type="radio"
                            class="daisy-radio daisy-radio-primary daisy-radio-sm"
                            name="resume-model-source"
                            value="existing"
                            :checked="resumeModelSourceType === 'existing'"
                            @change="handleResumeModelSourceTypeChange('existing')"
                          />
                          <span>从已有配置中选择</span>
                        </label>
                        <label class="flex items-center gap-2 cursor-pointer text-sm">
                          <input
                            type="radio"
                            class="daisy-radio daisy-radio-primary daisy-radio-sm"
                            name="resume-model-source"
                            value="upload"
                            :checked="resumeModelSourceType === 'upload'"
                            @change="handleResumeModelSourceTypeChange('upload')"
                          />
                          <span>自定义上传</span>
                        </label>
                      </div>

                      <div v-if="resumeModelSourceType === 'existing'" class="form-control w-full">
                        <select
                          class="daisy-select daisy-select-bordered w-full bg-base-200/30"
                          :disabled="resumeModelConfigLoading"
                          v-model="resumeModelConfigSig"
                          @change="handleResumeModelConfigChange($event.target.value)"
                        >
                          <option value="">{{ resumeModelConfigLoading ? '加载中...' : '请选择已有配置' }}</option>
                          <option
                            v-for="item in resumeModelConfigOptions"
                            :key="item.value"
                            :value="item.value"
                          >
                            {{ item.label }}
                          </option>
                        </select>
                      </div>

                      <div v-else class="flex items-center gap-3">
                        <a-upload
                          accept=".zip"
                          :showUploadList="false"
                          :file-list="resumeModelUploadFileList"
                          :max-count="1"
                          :before-upload="handleResumeModelBeforeUpload"
                          :disabled="resumeModelUploading"
                        >
                          <a-button type="primary" :loading="resumeModelUploading">
                            {{ resumeModelUploading ? '上传中...' : '上传文件' }}
                          </a-button>
                        </a-upload>
                      </div>
                    </div>

                    <div v-if="hasResumeModelPath || resumeModelEchoOnly" class="mt-3">
                      <input
                        type="text"
                        placeholder="请输入模型路径"
                        class="daisy-input daisy-input-bordered w-full bg-base-200/30"
                        v-model="resumeModelPath"
                        @input="handleResumeModelPathInput"
                      />
                    </div>
                  </div>
                  
                  <div class="grid grid-cols-2 gap-6">
                    <div class="form-control w-full">
                      <label class="label pt-0 pb-2 justify-start">
                        <span class="label-text font-bold text-sm">周期 (Epoch)</span>
                      </label>
                      <input type="number" placeholder="10" min="1" class="daisy-input daisy-input-bordered w-full bg-base-200/30" v-model.number="configForm.epoch" />
                    </div>
                    <div class="form-control w-full">
                      <label class="label pt-0 pb-2 justify-start">
                        <span class="label-text font-bold text-sm">局数 (Episode)</span>
                      </label>
                      <input type="number" placeholder="100" min="1" class="daisy-input daisy-input-bordered w-full bg-base-200/30" v-model.number="configForm.episode" />
                    </div>
                  </div>

                  <div class="grid grid-cols-1 md:grid-cols-2 gap-6">
                     <div class="form-control w-full">
                      <label class="label pt-0 pb-2 justify-start">
                        <span class="label-text font-bold text-sm">学习率 (Learning Rate)</span>
                      </label>
                      <input type="text" placeholder="0.01" class="daisy-input daisy-input-bordered w-full bg-base-200/30" v-model="configForm.learningRate" />
                    </div>
                    <div class="form-control w-full">
                      <label class="label pt-0 pb-2 justify-start">
                        <span class="label-text font-bold text-sm">自动调整学习率</span>
                      </label>
                      <div class="h-12 bg-base-200/30 px-4 rounded-lg border border-base-200 flex justify-between items-center">
                        <span class="text-xs text-gray-500">根据训练情况动态调整</span>
                        <input type="checkbox" class="daisy-toggle daisy-toggle-primary" v-model="configForm.autoAdjust" />
                      </div>
                    </div>
                  </div>

                  <div class="grid grid-cols-2 gap-6">
                    <div class="form-control w-full">
                      <label class="label pt-0 pb-2 justify-start">
                        <span class="label-text font-bold text-sm">时间步 (Step)</span>
                      </label>
                      <input type="number" placeholder="0.1" min="0.1" step="0.1" class="daisy-input daisy-input-bordered w-full bg-base-200/30" v-model.number="configForm.timeStep" />
                    </div>
                    <div class="form-control w-full">
                      <label class="label pt-0 pb-2 justify-start">
                        <span class="label-text font-bold text-sm">最大时间步 (Max Step)</span>
                      </label>
                      <input type="number" placeholder="1000" min="1" step="0.1" class="daisy-input daisy-input-bordered w-full bg-base-200/30" v-model.number="configForm.maxStep" />
                    </div>
                  </div>

                  <div class="form-control w-full">
                    <label class="label pt-0 pb-2 justify-start">
                      <span class="label-text font-bold text-sm">采样步长 (n_step)</span>
                    </label>
                    <input type="number" placeholder="2048" min="1" step="1" class="daisy-input daisy-input-bordered w-full bg-base-200/30" v-model.number="configForm.n_step" @blur="configForm.n_step = normalizePositiveInt(configForm.n_step, 2048)" />
                  </div>
                  
                  <div class="form-control w-full">
                    <label class="label pt-0 pb-2 justify-start">
                      <span class="label-text font-bold text-sm">倍速 (speed)</span>
                    </label>
                    <input type="number" placeholder="1" min="1" step="1" class="daisy-input daisy-input-bordered w-full bg-base-200/30" v-model.number="configForm.speed" @blur="configForm.speed = normalizePositiveInt(configForm.speed, 1)" />
                  </div>

                  <div class="form-control w-full">
                    <label class="label pt-0 pb-2 justify-start">
                      <span class="label-text font-bold text-sm">算法选择</span>
                    </label>
                    <select class="daisy-select daisy-select-bordered w-full bg-base-200/30" v-model="configForm.algorithmName">
                      <option value="PPO">PPO (Proximal Policy Optimization)</option>
                      <option value="SAC">SAC (Soft Actor-Critic)</option>
                      <option value="DQN">DQN (Deep Q-Network)</option>
                      <option value="A2C">A2C (Advantage Actor Critic)</option>
                      <option value="TD3">TD3 (Twin Delayed DDPG)</option>
                    </select>
                  </div>
                </div>

                <!-- 观测空间配置 -->
                <div v-if="index === 1" class="py-2 space-y-6">
                  <div class="flex justify-between items-center mb-2">
                    <div>
                      <span class="font-bold text-sm">观测变量列表</span>
                      <span class="ml-2 text-xs text-gray-500 bg-base-200 px-2 py-0.5 rounded-full">当前维度: {{ observationDim }}</span>
                    </div>
                    <button class="daisy-btn daisy-btn-sm daisy-btn-ghost bg-base-200" @click="openAddObservationModal">+ 添加变量</button>
                  </div>
                  
                  <div class="bg-base-200/30 p-4 rounded-lg">
                    <div class="text-xs text-gray-500 mb-4">已选观测变量</div>
                    <div class="flex flex-col gap-4">
                      <div v-if="observations.length === 0" class="text-center py-4 text-gray-400 text-sm bg-base-100 rounded-lg border border-base-200 border-dashed">
                        暂无观测变量，请添加
                      </div>
                      <div v-else v-for="(obs, index) in observations" :key="obs.id" class="flex items-center justify-between group hover:bg-base-200/50 p-2 rounded-lg transition-colors border-b border-base-content/5 last:border-0 pb-4 last:pb-2">
                        <div class="flex items-center gap-4">
                          <!-- <i class="fas fa-grip-vertical text-gray-400 cursor-move opacity-0 group-hover:opacity-100 transition-opacity"></i> -->
                          <!-- <input type="checkbox" class="daisy-toggle daisy-toggle-primary" v-model="obs.enabled" /> -->
                          <div>
                            <div class="font-bold text-sm">{{ obs.name }}</div>
                            <div class="text-xs text-gray-500 font-mono">{{ obs.desc }}</div>
                          </div>
                        </div>
                        <div class="flex items-center gap-3">
                          <span class="daisy-badge daisy-badge-outline text-xs">state[{{ index }}]</span>
                          <button class="daisy-btn daisy-btn-ghost daisy-btn-sm text-gray-400 hover:text-error" @click="handleRemoveObservation(index)">
                            <i class="fas fa-trash"></i>
                          </button>
                        </div>
                      </div>
                    </div>
                  </div>
                </div>

                <!-- 数据预处理配置 -->
                <div v-if="index === 2" class="py-2 space-y-6">
                  <div class="flex flex-col gap-4">
                    <!-- 观测归一化 -->
                    <div class="bg-base-200/30 p-4 rounded-lg border border-base-200 flex justify-between items-center">
                      <div>
                        <div class="font-bold text-sm">观测归一化</div>
                        <div class="text-xs text-gray-500">将观测值归一化到 [-1, 1] 区间</div>
                      </div>
                      <div class="flex items-center gap-3">
                        <button class="daisy-btn daisy-btn-sm daisy-btn-neutral" @click="switchCodeType('normalization')">查看脚本</button>
                        <input type="checkbox" class="daisy-toggle daisy-toggle-primary" v-model="dataPreprocess.normalization" />
                      </div>
                    </div>

                    <!-- 自定义预处理列表 -->
                    <div class="space-y-3">
                      <div class="flex justify-between items-center">
                         <div>
                           <span class="font-bold text-sm">自定义预处理配置</span>
                           <span class="ml-2 text-xs text-gray-500">编写自定义预处理逻辑</span>
                         </div>
                         <button class="daisy-btn daisy-btn-sm daisy-btn-ghost bg-base-200" @click="openAddPreprocessModal">+ 添加脚本</button>
                      </div>

                      <div class="bg-base-200/30 p-4 rounded-lg">
                        <div v-if="!dataPreprocess.scripts || dataPreprocess.scripts.length === 0" class="text-center py-4 text-gray-400 text-sm bg-base-100 rounded-lg border border-base-200 border-dashed">
                          暂无预处理配置，请添加
                        </div>
                        <div v-else class="flex flex-col gap-3">
                           <div v-for="(script, idx) in dataPreprocess.scripts" :key="idx" class="bg-base-100 p-3 rounded-lg flex items-center justify-between shadow-sm border border-base-200">
                              <div class="flex items-center gap-3">
                                 <div class="w-8 h-8 rounded bg-yellow-100 text-yellow-600 flex items-center justify-center">
                                    <i class="fas fa-code"></i>
                                 </div>
                                 <div>
                                    <div class="font-bold text-sm text-base-content">{{ script.scriptName }}</div>
                                    <div class="text-xs text-gray-400">自定义脚本</div>
                                 </div>
                              </div>
                              <div class="flex items-center gap-2">
                                 <button class="daisy-btn daisy-btn-xs daisy-btn-neutral" @click="editPreprocessScript(idx)">
                                    <i class="fas fa-edit mr-1"></i> 编辑代码
                                 </button>
                                 <button class="daisy-btn daisy-btn-ghost daisy-btn-xs text-gray-400 hover:text-error" @click="handleRemovePreprocess(idx)">
                                    <i class="fas fa-trash"></i>
                                 </button>
                              </div>
                           </div>
                        </div>
                      </div>
                    </div>
                  </div>
                </div>

                <!-- 动作空间配置 -->
                <div v-if="index === 3" class="py-2 space-y-6">
                  <div class="flex justify-between items-center mb-2">
                    <div>
                        <span class="font-bold text-sm">动作列表</span>
                        <span class="ml-2 text-xs text-gray-500 bg-base-200 px-2 py-0.5 rounded-full">当前维度: {{ actionDim }}</span>
                    </div>
                    <button class="daisy-btn daisy-btn-sm daisy-btn-ghost bg-base-200" @click="openAddActionModal">+ 添加动作</button>
                  </div>
                  <div class="bg-base-200/30 p-4 rounded-lg">
                    <div class="text-xs text-gray-500 mb-4">已选动作</div>
                    <div class="flex flex-col gap-3">
                      <div v-if="actions.length === 0" class="text-center py-4 text-gray-400 text-sm bg-base-100 rounded-lg border border-base-200 border-dashed">
                        暂无动作，请添加
                      </div>
                      <div v-else v-for="(act, index) in actions" :key="act.id" class="bg-base-100 p-3 rounded-lg flex items-center justify-between shadow-sm border border-base-200 hover:shadow-md transition-shadow">
                        <div class="flex items-center gap-4 min-w-0 flex-1">
                          <!-- <i class="fas fa-grip-vertical text-gray-300 cursor-move hover:text-gray-500 transition-colors"></i> -->
                          <!-- <input type="checkbox" class="daisy-toggle daisy-toggle-primary" v-model="act.enabled" /> -->
                          <div class="min-w-0 flex-1">
                            <div class="font-bold text-sm text-base-content break-all">{{ act.name }}</div>
                            <div class="text-xs text-gray-500 font-mono">action[{{ index }}]</div>
                          </div>
                        </div>
                        <div class="flex items-center gap-2 shrink-0">
                          <button class="daisy-btn daisy-btn-xs daisy-btn-neutral" @click="editActionAfterScript(index)">
                            <i class="fas fa-edit mr-1"></i> 编辑代码
                          </button>
                          <button class="daisy-btn daisy-btn-ghost daisy-btn-sm text-gray-400 hover:text-error" @click="handleRemoveAction(index)">
                            <i class="fas fa-trash"></i>
                          </button>
                        </div>
                      </div>
                    </div>
                  </div>
                </div>

                <!-- 奖励函数配置 -->
                <div v-if="index === 4" class="py-2 space-y-6">
                  <div class="bg-base-200/30 p-4 rounded-lg border border-base-200 flex justify-between items-center">
                    <div>
                      <div class="font-bold text-sm">自定义奖励函数</div>
                      <div class="text-xs text-gray-500">编写自定义奖励计算逻辑 (包含折扣因子)</div>
                    </div>
                    <div class="flex items-center gap-3">
                      <!-- <input type="checkbox" class="daisy-toggle daisy-toggle-primary" checked /> -->
                      <button class="daisy-btn daisy-btn-sm daisy-btn-neutral" @click="switchCodeType('reward')">编辑代码</button>
                    </div>
                  </div>
                </div>

                <!-- 终止条件配置 -->
                <div v-if="index === 5" class="py-2 space-y-6">
                  <div class="grid grid-cols-1 md:grid-cols-2 gap-6">
                    <div class="bg-base-200/30 p-4 rounded-lg border border-base-200">
                      <div class="flex justify-between items-center mb-4">
                        <div>
                          <div class="font-bold text-sm">运行时间超时</div>
                          <div class="text-xs text-gray-500">最大运行时间限制</div>
                        </div>
                      </div>
                      <div class="form-control w-full">
                        <label class="label pt-0 pb-2 justify-start">
                          <span class="label-text font-bold text-sm">超时时间 (秒)</span>
                        </label>
                        <input type="number" placeholder="300" min="1" step="1" class="daisy-input daisy-input-bordered w-full bg-base-100" v-model.number="terminationCondition.timeout" />
                      </div>
                    </div>
                    <div class="bg-base-200/30 p-4 rounded-lg border border-base-200">
                      <div class="flex justify-between items-center mb-4">
                        <div>
                          <div class="font-bold text-sm">运行步数超时</div>
                          <div class="text-xs text-gray-500">最大步数限制</div>
                        </div>
                      </div>
                      <div class="form-control w-full">
                        <label class="label pt-0 pb-2 justify-start">
                          <span class="label-text font-bold text-sm">最大步数</span>
                        </label>
                        <input type="number" placeholder="1000" min="1" step="1" class="daisy-input daisy-input-bordered w-full bg-base-100" v-model.number="terminationCondition.totalMaxStep" />
                      </div>
                    </div>
                  </div>
                </div>
              </div>
            </div>
          </div>

          <!-- 底部统计区域 -->
          <div class="p-4 border-t border-base-300 bg-base-100 shadow-[0_-1px_2px_rgba(0,0,0,0.05)]">
            <div class="bg-base-200/30 rounded-xl p-4 border border-base-300">
              <h3 class="font-bold text-base text-base-content mb-4">配置统计</h3>
              <div class="grid grid-cols-4 gap-4 mb-4">
                <div class="bg-base-100 rounded-lg p-3 text-center border border-base-200 shadow-sm">
                  <div class="text-2xl font-bold text-base-content">{{ observationDim }}</div>
                  <div class="text-xs text-gray-500 mt-1">观测维度</div>
                </div>
                <div class="bg-base-100 rounded-lg p-3 text-center border border-base-200 shadow-sm">
                  <div class="text-2xl font-bold text-base-content">{{ actionDim }}</div>
                  <div class="text-xs text-gray-500 mt-1">动作维度</div>
                </div>
                <div class="bg-base-100 rounded-lg p-3 text-center border border-base-200 shadow-sm">
                  <div class="text-2xl font-bold text-base-content">{{ configForm.episode }}</div>
                  <div class="text-xs text-gray-500 mt-1">训练局数</div>
                </div>
                <div class="bg-base-100 rounded-lg p-3 text-center border border-base-200 shadow-sm">
                  <div class="text-2xl font-bold text-base-content truncate">{{ configForm.algorithmName }}</div>
                  <div class="text-xs text-gray-500 mt-1">算法</div>
                </div>
              </div>
              <!-- <div class="space-y-1.5 px-1">
                <div class="flex text-sm">
                  <span class="text-gray-500 mr-2">预估训练时间:</span>
                  <span class="text-warning font-bold">~ 4.2 小时</span>
                </div>
                <div class="flex text-sm">
                  <span class="text-gray-500 mr-2">预估内存占用:</span>
                  <span class="text-success font-bold">~ 2.8 GB</span>
                </div>
              </div> -->
            </div>
          </div>
        </div>

        <!-- 右侧内容区：代码预览与编辑 -->
        <div class="flex-1 flex flex-col bg-base-100 min-w-0 overflow-hidden">
          <!-- Tab 切换 -->
          <div class="daisy-tabs daisy-tabs-boxed bg-base-100 border-b border-base-200 rounded-none px-4 pt-2 gap-2">
            <a 
              v-for="tab in tabs" 
              :key="tab.id"
              class="daisy-tab transition-all duration-200"
              :class="{'daisy-tab-active font-bold !bg-base-200 !text-primary border-t-2 border-primary': activeTab === tab.id}"
              @click="activeTab = tab.id"
            >
              <i :class="tab.icon" class="mr-2 text-xs"></i>
              {{ tab.name }}
            </a>
          </div>

          <!-- 代码编辑器 -->
          <div v-show="activeTab === 'code'" class="flex-1 flex flex-col overflow-hidden" key="tab-code-container">
             <div v-if="codeSubTab" class="flex flex-col h-full overflow-hidden" key="code-editor-active">
               <!-- Title Header -->
               <div class="px-4 py-2 bg-base-200/50 border-b border-base-200 font-bold text-sm flex justify-between items-center shrink-0">
                  <span class="flex items-center gap-2">
                    <i class="fas fa-file-code text-primary"></i>
                    {{ currentCodeTitle }}
                  </span>
                  <span class="text-xs text-gray-400 bg-base-200 px-2 py-1 rounded">Python</span>
               </div>
               <div v-if="codeSubTab === 'actionAfterScript' && currentActionAxnVarsPretty" class="px-4 py-3 bg-base-100 border-b border-base-200 shrink-0">
                 <div class="flex items-center justify-between">
                   <span class="text-xs font-bold text-base-content/70">动作参数 (axnVars)</span>
                   <span class="text-xs text-base-content/50">{{ currentActionAxnVarsSummary }}</span>
                 </div>
                 <pre class="mt-2 p-3 bg-base-200/40 rounded-lg border border-base-200 overflow-auto max-h-40 text-[11px] leading-4 text-base-content/80 whitespace-pre-wrap">{{ currentActionAxnVarsPretty }}</pre>
               </div>
               <!-- Editor -->
               <div class="flex-1 relative min-h-0">
                  <GaeaScript2Editor 
                    ref="codeEdit"
                    v-model="codeContent" 
                    :check-type="'python'"
                    :readonly="codeSubTab === 'normalization'"
                    height="100%"
                    :show-fullscreen="false"
                    @change="handleCodeChange"
                  />
               </div>
             </div>
             
             <!-- Empty State -->
             <div v-else class="flex flex-col items-center justify-center h-full text-base-content/30 bg-base-50/50" key="code-editor-empty">
                <div class="w-24 h-24 rounded-full bg-base-200/50 flex items-center justify-center mb-6">
                  <i class="fas fa-code text-4xl"></i>
                </div>
                <h3 class="font-bold text-lg mb-2">未选择代码内容</h3>
                <p class="text-sm">请在左侧配置面板中点击<span class="mx-1 px-2 py-0.5 bg-base-200 rounded text-base-content/70 font-bold text-xs">编辑代码</span>按钮</p>
                <p class="text-xs mt-1 opacity-70">支持自定义预处理逻辑与奖励函数计算</p>
             </div>
          </div>

          <div v-show="activeTab === 'log'" class="flex flex-col h-full bg-[#1e1e1e] font-mono text-sm overflow-hidden">
              <!-- 日志 -->
              <div class="flex justify-between items-center px-4 py-2 bg-[#252526] border-b border-[#333]">
                <div class="flex items-center gap-3">
                  <div class="flex gap-1.5">
                    <div class="w-3 h-3 rounded-full bg-[#ff5f56]"></div>
                    <div class="w-3 h-3 rounded-full bg-[#ffbd2e]"></div>
                    <div class="w-3 h-3 rounded-full bg-[#27c93f]"></div>
                  </div>
                  <span class="ml-2 text-xs text-gray-400 font-sans">user@gaea:~/workspace/rl-project</span>
                </div>
                <div class="flex gap-2">
                  <button class="btn btn-xs btn-ghost btn-square text-gray-400 hover:text-white" title="清空日志" @click="clearLogs">
                    <i class="fas fa-ban"></i>
                  </button>
                  <button class="btn btn-xs btn-ghost btn-square text-gray-400 hover:text-white" title="滚动到底部" @click="scrollToBottom">
                    <i class="fas fa-arrow-down"></i>
                  </button>
                </div>
              </div>
              
              <!-- Log Content -->
                <div class="flex-1 overflow-y-auto p-4 space-y-0.5 scroll-smooth" ref="terminalContent" @scroll="handleLogScroll">
                  <div class="terminal-logs-container">
                    <div v-for="(log, i) in terminalLogs" :key="`log-${i}-${log.timestamp}`" class="flex gap-3 hover:bg-[#2a2a2a] px-2 py-0.5 rounded -mx-2 transition-colors group">
                       <span class="text-gray-400 select-none w-20 text-right shrink-0 text-xs mt-0.5 font-mono opacity-70 group-hover:opacity-100 transition-opacity">{{ log.timestamp }}</span>
                       <div class="flex-1 break-all whitespace-pre-wrap">
                         <span v-if="log.type === 'cmd'" class="text-green-400 font-bold">➜  ~ </span>
                         <span :class="getLogClass(log.type)" v-html="formatLog(log.content)"></span>
                       </div>
                    </div>
                  </div>
                  <div class="flex gap-3 px-2 py-0.5 mt-2">
                    <span class="w-20 shrink-0"></span>
                    <div class="flex-1">
                      <span class="animate-pulse text-green-400 font-bold">_</span>
                    </div>
                  </div>
                </div>
            </div>
          <!-- 监控 -->
          <div v-show="activeTab === 'monitor'" class="flex-1 flex flex-col bg-base-100 p-6 overflow-y-auto">
             <div class="max-w-4xl mx-auto w-full space-y-6">
               <!-- 实时监控 -->
               <div class="bg-base-100 border border-base-200 rounded-xl p-6 shadow-sm">
                 <h3 class="font-bold text-lg mb-4 text-center text-base-content/80">模型训练实时监控面板</h3>
                 <!-- 损失曲线 -->
                 <div ref="chartContainer" class="h-[500px] w-full bg-base-50 rounded border border-base-200 relative"></div>
               </div>
               
               <!-- 模型存储路径 -->
               <div class="bg-base-100 border border-base-200 rounded-xl p-6 shadow-sm">
                 <h3 class="font-bold text-lg mb-4">模型存储</h3>
                 <div class="flex flex-col gap-4">
                   <div class="form-control w-full">
                      <label class="label pt-0 pb-1 justify-start">
                       <span class="label-text font-bold text-sm text-gray-500">存储路径</span>
                     </label>
                     <div class="flex gap-2">
                        <div class="w-full bg-base-50 px-3 py-2 rounded-lg border border-base-200 font-mono text-sm min-h-[48px] flex items-center">
                            <a v-if="modelPath" class="link link-primary break-all hover:underline cursor-pointer" @click="downloadModel">{{ modelPath }}</a>
                            <span v-else class="text-gray-400">等待训练开始后获取...</span>
                        </div>
                        <!-- <button class="daisy-btn daisy-btn-square daisy-btn-ghost border border-base-300" title="下载" :disabled="!modelPath" @click="downloadModel"><i class="fas fa-download"></i></button> -->
                     </div>
                  </div>
                   <!-- <div class="flex gap-4 text-sm text-gray-500">
                      <span><i class="fas fa-hdd mr-1"></i> 占用空间: 45.2 MB</span>
                      <span><i class="fas fa-clock mr-1"></i> 上次保存: 2分钟前</span>
                   </div> -->
                 </div>
               </div>
             </div>
          </div>
        </div>
      </div>
    </div>

    <AddVariableModal
      v-model:visible="showModal"
      :type="modalType"
      :simulation-sig="simulationSig"
      @add="handleAdd"
    />

    <!-- 脚本名称输入弹窗 -->
    <div v-if="showScriptNameModal" class="daisy-modal daisy-modal-open">
      <div class="daisy-modal-box">
        <h3 class="font-bold text-lg">添加预处理配置</h3>
        <div class="form-control w-full mt-4">
          <label class="label">
            <span class="label-text">配置名称</span>
          </label>
          <input type="text" placeholder="请输入配置名称" class="daisy-input daisy-input-bordered w-full" v-model="newScriptName" />
        </div>
        <div class="daisy-modal-action">
          <button class="daisy-btn" @click="showScriptNameModal = false">取消</button>
          <button class="daisy-btn daisy-btn-primary" @click="handleAddPreprocess" :disabled="!newScriptName">确认</button>
        </div>
      </div>
    </div>
  </div>
</template>

<script setup>
import { ref, onMounted, onBeforeUnmount, nextTick, computed, watch } from 'vue';
import { useRoute } from 'vue-router';
import { useStore } from 'vuex';
import { message, Modal } from 'ant-design-vue';
import * as echarts from 'echarts';
import GaeaScript2Editor from '../GS2/GaeaScript2Editor.vue';
import AddVariableModal from './AddVariableModal.vue';
import { getAllRlConfig, getRlConfigById, updateRlConfig, runRlConfig, stopRlConfig, getInstanceBySId, uploadObject } from '../../utils/cesium';
import { connectWebsocket, closeWebsocket } from '../../assets/js/socket';
import { preprocessTemplate, rewardFunctionTemplate, actionMappingTemplate, normalizationTemplate, normalizeTemplateText, templateToLines } from './learnCodeTemplates.js'

// --- 1. 初始化 & 路由/状态 ---
const route = useRoute();
const store = useStore();

// --- 2. 页面布局状态 ---
const activeSection = ref(0); // 左侧配置菜单展开项索引
const activeTab = ref('code'); // 右侧主Tab: code, log, monitor
const codeSubTab = ref(''); // 代码编辑器子Tab
const currentActionIndex = ref(-1); // 当前正在编辑的动作索引

// --- 3. 配置表单数据 ---
const simulationSig = ref(''); // 关联的想定ID
const configName = ref('');
const configDesc = ref('');
const sessionUserId = sessionStorage.getItem('userId') || '';
const resumeModelPath = ref('');
const resumeModelSourceType = ref('existing');
const resumeModelConfigSig = ref('');
const resumeModelConfigOptions = ref([]);
const resumeModelConfigLoading = ref(false);
const resumeModelUploading = ref(false);
const resumeModelEchoOnly = ref(false);
const resumeModelUploadFileList = ref([]);
const configForm = ref({
  epoch: 10,
  episode: 100,
  learningRate: 0.01,
  autoAdjust: true,
  timeStep: 0.1,
  maxStep: 1000,
  n_step: 2048,
  speed: 1,
  algorithmName: 'PPO',
  trainMode: 0,
  headless: false,
  // 补充字段以匹配完整结构
  dimension: 0,
  estimatedMemory: 0,
  estimatedTime: 0,
  status: 0,
  rlConfigSig: '',
  rlConfigName: '',
  rlConfigDesc: '',
  simulationSig: '',
  audit: {} // 增加 audit 字段
});

const resetResumeModelSelection = () => {
  resumeModelSourceType.value = 'existing';
  resumeModelConfigSig.value = '';
};

const extractResumeModelPath = (data) => {
  if (!data || typeof data !== 'object') return '';
  return data.resumeModelPath || data.modelUrl || data.model_url || '';
};

const extractSelectedConfigModelPath = (data) => {
  if (!data || typeof data !== 'object') return '';
  return data.model_url || data.modelUrl || '';
};

const fetchResumeModelConfigOptions = async () => {
  if (resumeModelConfigLoading.value || resumeModelConfigOptions.value.length > 0) return;

  resumeModelConfigLoading.value = true;
  try {
    const params = {
      pageNum: 1,
      pageSize: 200
    };
    if (sessionUserId) {
      params.userId = sessionUserId;
    }

    const res = await getAllRlConfig(params);
    const content = Array.isArray(res?.data?.content) ? res.data.content : [];
    resumeModelConfigOptions.value = content
      .filter(item => String(item?.rlConfigSig || ''))
      .map(item => ({
        value: item.rlConfigSig,
        label: item.rlConfigName || item.rlConfigSig
      }));
  } catch (e) {
    console.error('获取强化学习配置列表失败:', e);
    message.error('获取已有配置失败');
  } finally {
    resumeModelConfigLoading.value = false;
  }
};

const handleResumeModelSourceTypeChange = (type) => {
  if (resumeModelSourceType.value === type && !resumeModelPath.value && !resumeModelEchoOnly.value) {
    if (type === 'existing') {
      fetchResumeModelConfigOptions();
    }
    return;
  }

  resumeModelEchoOnly.value = false;
  resumeModelSourceType.value = type;
  resumeModelPath.value = '';
  resumeModelConfigSig.value = '';

  if (type === 'existing') {
    fetchResumeModelConfigOptions();
  }
};

const handleResumeModelConfigChange = async (configSig) => {
  resumeModelConfigSig.value = configSig;
  if (!configSig) {
    resumeModelPath.value = '';
    return;
  }

  resumeModelConfigLoading.value = true;
  try {
    const res = await getRlConfigById({ configSig });
    if (res.code === 200 && res.data) {
      const path = extractSelectedConfigModelPath(res.data);
      resumeModelPath.value = path;
      if (!path) {
        message.warning('所选配置暂无可用模型路径');
      }
    } else {
      resumeModelPath.value = '';
      message.error(res?.message || '获取模型路径失败');
    }
  } catch (e) {
    console.error('获取已有配置模型路径失败:', e);
    resumeModelPath.value = '';
    message.error('获取模型路径失败');
  } finally {
    resumeModelConfigLoading.value = false;
  }
};

const handleResumeModelBeforeUpload = async (file) => {
  if (!file) return;

  const fileName = String(file.name || '').toLowerCase();
  const isValidModelFile = fileName.endsWith('.zip');
  if (!isValidModelFile) {
    resumeModelUploadFileList.value = [];
    message.error('只能上传 .zip 格式的模型文件');
    return false;
  }

  resumeModelEchoOnly.value = false;
  resumeModelUploading.value = true;
  resumeModelUploadFileList.value = [];
  try {
    const formData = new FormData();
    formData.append('file', file);
    const res = await uploadObject(formData);
    if (res.code === 200 && res.data) {
      const path = res.data;
      resumeModelPath.value = path;
      if (path) {
        message.success('模型上传成功');
      } else {
        message.warning('上传成功，但未获取到模型路径');
      }
    } else {
      message.error(res?.message || '模型上传失败');
    }
  } catch (e) {
    console.error('上传模型文件失败:', e);
    message.error('模型上传失败');
  } finally {
    resumeModelUploading.value = false;
    resumeModelUploadFileList.value = [];
  }
  return false;
};

const handleResumeModelPathInput = (event) => {
  const value = typeof event?.target?.value === 'string' ? event.target.value.trim() : '';
  if (value) return;

  resumeModelEchoOnly.value = false;
  resetResumeModelSelection();
};

const normalizePositiveInt = (value, fallback = 1) => {
  const n = Number(value);
  if (!Number.isFinite(n) || n <= 0) return fallback;
  return Math.max(1, Math.floor(n));
};

const formatSeconds = (seconds) => {
  const h = Math.floor(seconds / 3600);
  const m = Math.floor((seconds % 3600) / 60);
  const s = Math.floor(seconds % 60);
  return `${String(h).padStart(2, '0')}时${String(m).padStart(2, '0')}分${String(s).padStart(2, '0')}秒`;
};

// 终止条件
const terminationCondition = ref({
  timeout: 300,
  totalMaxStep: 1000
});

// 数据预处理
const dataPreprocess = ref({
  normalization: true,
  scripts: []
});
const currentPreprocessIndex = ref(-1);
const showScriptNameModal = ref(false);
const newScriptName = ref('');

// --- 4. 训练状态监控 (Mock逻辑, 需对接真实Socket) ---
const trainingStatus = ref(0); // 0: 停止, 1: 训练中, 2: 完成
const startingTraining = ref(false); // 是否正在启动训练
const stoppingTraining = ref(false); // 是否正在停止训练
const progress = ref(0);
const modelPath = ref(''); // 模型存储路径
let progressInterval = null;
let elapsedInterval = null;
const hasResumeModelPath = computed(() => {
  return typeof resumeModelPath.value === 'string' && resumeModelPath.value.trim().length > 0;
});

watch([resumeModelSourceType, resumeModelEchoOnly], ([sourceType, echoOnly]) => {
  if (!echoOnly && sourceType === 'existing') {
    fetchResumeModelConfigOptions();
  }
}, { immediate: true });

// 计算属性：当前代码编辑器标题
const currentCodeTitle = computed(() => {
  if (codeSubTab.value === 'preprocess') {
    const name = currentPreprocessIndex.value !== -1 && dataPreprocess.value.scripts[currentPreprocessIndex.value]
      ? dataPreprocess.value.scripts[currentPreprocessIndex.value].scriptName 
      : '未命名';
    return `数据预处理逻辑: ${name}`;
  }
  if (codeSubTab.value === 'actionAfterScript') {
    const name = currentActionIndex.value !== -1 && actions.value[currentActionIndex.value]
      ? actions.value[currentActionIndex.value].name 
      : '未命名动作';
    return `动作后置脚本: ${name}`;
  }
  const map = {
    'reward': '奖励函数逻辑 (Reward Function)',
    'terminate': '终止条件逻辑 (Termination)',
    'preview': '环境预览 (Preview)',
    'normalization': '观测归一化逻辑 (Normalization)'
  };
  return map[codeSubTab.value] || '代码编辑器';
});

// 安全解析 JSON：用于处理后端/编辑器传入的字符串。
// 该函数永不抛异常，统一返回 { ok, value }，便于上层做降级处理。
const safeJsonParse = (text) => {
  try {
    return { ok: true, value: JSON.parse(text) };
  } catch (e) {
    return { ok: false, value: null };
  }
};

// 从动作参数定义（vardefs）推导出一份可提交的 axnVars 对象。
// - vardefs 是动作参数定义列表，通常包含 varKeyword/varType/varDefault 等字段
// - 不同接口/历史数据可能字段名不一致，这里做了兼容：varKeyword/varSig/keyword/name、varDefault/defaultValue
// - 类型映射约定：
//   - Location: 传数组字符串（兼容后端期望）
//   - Waypoints: 传数组字符串（对象会 JSON.stringify）
//   - Number/Double/Float/Int/...: 传 number
//   - 其他：按原样传字符串或默认空串
const buildAxnVarsObjectFromVardefs = (vardefs) => {
  const result = {};
  if (!Array.isArray(vardefs) || vardefs.length === 0) return result;

  vardefs.forEach(vardef => {
    const varKeyword = vardef?.varKeyword || vardef?.varSig || vardef?.keyword || vardef?.name;
    if (!varKeyword) return;

    const varType = vardef?.varType;
    const valuesRaw = vardef?.varDefault ?? vardef?.defaultValue ?? [];
    const values = Array.isArray(valuesRaw) ? valuesRaw : [valuesRaw];

    if (varType === 'Location') {
      result[varKeyword] = values.map(v => String(v));
    } else if (varType === 'Waypoints') {
      result[varKeyword] = values.map(obj => (typeof obj === 'string' ? obj : JSON.stringify(obj)));
    } else if (['Number', 'Double', 'Float', 'Int', 'Integer', 'Long'].includes(varType)) {
      result[varKeyword] = values.length > 0 ? Number(values[0]) : 0;
    } else {
      result[varKeyword] = values.length > 0 ? values[0] : '';
    }
  });

  return result;
};

// 保存时生成 axnVars 的“最终字符串”（用于 parameters[0].axnVars 数组里的元素）。
//
// 关键目标：
// 1) 优先保留用户/后端已有的 axnVars（axnVarsRaw/axnVarsObj），避免被 vardefs 默认值覆盖
// 2) 过滤空对象/空数组，避免把空参数写成 ['{}']（该问题会导致后端或回显异常）
// 3) 对合法 JSON 字符串做规范化（JSON.stringify），避免同义但格式不同的字符串导致 diff/回显抖动
//
// 优先级：
// axnVarsRaw(非空且非空对象) -> axnVarsObj(非空) -> 从 vardefs 推导(非空) -> ''（表示不写入 axnVars）
const getAxnVarsStringForSave = (action) => {
  const raw = typeof action?.axnVarsRaw === 'string' ? action.axnVarsRaw.trim() : '';
  if (raw) {
    const parsed = safeJsonParse(raw);
    if (parsed.ok) {
      const v = parsed.value;
      if (v && typeof v === 'object' && !Array.isArray(v) && Object.keys(v).length === 0) return '';
      if (Array.isArray(v) && v.length === 0) return '';
      return JSON.stringify(v);
    }
    return raw;
  }

  if (action?.axnVarsObj && typeof action.axnVarsObj === 'object') {
    const keys = Object.keys(action.axnVarsObj || {});
    if (keys.length > 0) return JSON.stringify(action.axnVarsObj);
  }

  const axnVarsFromDefaults = buildAxnVarsObjectFromVardefs(action?.vardefs);
  if (Object.keys(axnVarsFromDefaults).length > 0) return JSON.stringify(axnVarsFromDefaults);

  return '';
};

const currentActionAxnVarsPretty = computed(() => {
  if (codeSubTab.value !== 'actionAfterScript') return '';
  if (currentActionIndex.value === -1) return '';
  const action = actions.value[currentActionIndex.value];
  if (!action) return '';

  const raw = typeof action.axnVarsRaw === 'string' ? action.axnVarsRaw.trim() : '';
  if (raw) {
    const parsed = safeJsonParse(raw);
    if (parsed.ok) return JSON.stringify(parsed.value, null, 2);
    return raw;
  }
  if (action.axnVarsObj && typeof action.axnVarsObj === 'object') {
    return JSON.stringify(action.axnVarsObj, null, 2);
  }
  if (Array.isArray(action.vardefs) && action.vardefs.length > 0) {
    const axnVars = {};
    action.vardefs.forEach(vardef => {
      const varKeyword = vardef.varKeyword;
      if (!varKeyword) return;
      const values = Array.isArray(vardef.varDefault) ? vardef.varDefault : [];
      if (vardef.varType === 'Location') {
        axnVars[varKeyword] = values.map(v => String(v));
      } else if (vardef.varType === 'Waypoints') {
        axnVars[varKeyword] = values.map(obj => JSON.stringify(obj));
      } else if (vardef.varType === 'Number') {
        axnVars[varKeyword] = values.length > 0 ? Number(values[0]) : 0;
      } else {
        axnVars[varKeyword] = values.length > 0 ? values[0] : '';
      }
    });
    return JSON.stringify(axnVars, null, 2);
  }
  return '{}';
});

const currentActionAxnVarsSummary = computed(() => {
  if (codeSubTab.value !== 'actionAfterScript') return '';
  if (!currentActionAxnVarsPretty.value) return '';
  const parsed = safeJsonParse(currentActionAxnVarsPretty.value);
  if (!parsed.ok || !parsed.value || typeof parsed.value !== 'object') return '非 JSON';
  const keys = Array.isArray(parsed.value) ? parsed.value.length : Object.keys(parsed.value).length;
  return Array.isArray(parsed.value) ? `数组 • ${keys} 项` : `共 ${keys} 项`;
});

const elapsedTimeText = ref('00时00分00秒');

// --- 5. 观测/动作空间数据 ---
const observations = ref([]);
const actions = ref([]);

// 计算维度
const observationDim = computed(() => observations.value.filter(o => o.enabled).length);
const actionDim = computed(() => actions.value.filter(a => a.enabled).length);

// --- 6. 代码编辑器数据 ---
const codeMap = ref({
  preview: '',      // 环境预览
  preprocess: '',   // 数据预处理 (仅用于编辑器显示)
  reward: '',       // 奖励函数 (仅用于编辑器显示)
  terminate: '',    // 终止条件 (仅用于编辑器显示，实际可能不需要代码形式)
  normalization: '' // 归一化逻辑 (仅用于编辑器显示)
});
const codeContent = ref(''); // 当前编辑器显示的内容

// --- 7. 弹窗逻辑 (添加变量/动作) ---
const showModal = ref(false);
const modalType = ref('observation'); // 'observation' | 'action'

// --- 8. 日志与图表 ---
const terminalLogs = ref([]);
const terminalContent = ref(null); // 日志容器 ref
const isUserScrolling = ref(false); // 用户是否正在向上滚动
const chartContainer = ref(null);
let chartInstance = null;

// --- 9. 常量配置 (左侧菜单项) ---
const configSections = [
  {
    title: '环境基座设置',
    desc: '基础仿真参数配置',
    icon: 'fas fa-server',
    iconClass: 'bg-blue-100 text-blue-600'
  },
  {
    title: '观测空间配置',
    desc: '定义Agent可观测的状态信息',
    icon: 'fas fa-eye',
    iconClass: 'bg-purple-100 text-purple-600'
  },
  {
    title: '数据预处理配置',
    desc: '观测的预处理方法',
    icon: 'fas fa-filter',
    iconClass: 'bg-yellow-100 text-yellow-600'
  },
  {
    title: '动作空间配置',
    desc: '定义Agent可执行的动作',
    icon: 'fas fa-gamepad',
    iconClass: 'bg-green-100 text-green-600'
  },
  {
    title: '奖励函数配置',
    desc: '定义Agent的奖励计算方式',
    icon: 'fas fa-star',
    iconClass: 'bg-teal-100 text-teal-600'
  },
  {
    title: '终止条件配置',
    desc: '定义Episode何时结束',
    icon: 'fas fa-flag-checkered',
    iconClass: 'bg-red-100 text-red-600'
  }
];

const tabs = [
  { id: 'code', name: '代码编辑器', icon: 'fas fa-code' },
  { id: 'log', name: '日志', icon: 'fas fa-terminal' },
  { id: 'monitor', name: '监控', icon: 'fas fa-chart-line' }
];

// --- 方法定义 ---

// UI交互方法
const toggleSection = (index) => {
  activeSection.value = activeSection.value === index ? -1 : index;
};


/**
 * 切换代码编辑器上下文 (Preview, Preprocess, Reward, Terminate)
 * @param {string} type - 代码类型
 */
const switchCodeType = (type) => {
  // 保存当前正在编辑的代码
  if (activeTab.value === 'code') {
    if (codeSubTab.value === 'preprocess' && currentPreprocessIndex.value !== -1) {
       const script = dataPreprocess.value.scripts[currentPreprocessIndex.value];
       if (script) script.script = codeContent.value.split(/\r?\n/);
    } else if (codeSubTab.value === 'actionAfterScript' && currentActionIndex.value !== -1) {
       const action = actions.value[currentActionIndex.value];
       if (action) action.afterScript = codeContent.value.split(/\r?\n/);
    } else if (codeSubTab.value) {
       codeMap.value[codeSubTab.value] = codeContent.value;
    }
  }
  
  // 如果切换到非预处理和非动作脚本，重置索引
  if (type !== 'preprocess' && type !== 'actionAfterScript') {
      currentPreprocessIndex.value = -1;
      currentActionIndex.value = -1;
      codeSubTab.value = type;
      if (type === 'reward') {
        const existing = codeMap.value.reward;
        if (!existing || !String(existing).trim()) {
          codeMap.value.reward = normalizeTemplateText(rewardFunctionTemplate);
        }
      } else if (type === 'normalization') {
        const existing = codeMap.value.normalization;
        if (!existing || !String(existing).trim()) {
          codeMap.value.normalization = normalizeTemplateText(normalizationTemplate);
        }
      }
      codeContent.value = codeMap.value[type] || '';
      activeTab.value = 'code';
  }
};

const editActionAfterScript = (index) => {
  // 保存当前正在编辑的代码
  if (activeTab.value === 'code') {
    if (codeSubTab.value === 'preprocess' && currentPreprocessIndex.value !== -1) {
       const script = dataPreprocess.value.scripts[currentPreprocessIndex.value];
       if (script) script.script = codeContent.value.split(/\r?\n/);
    } else if (codeSubTab.value === 'actionAfterScript' && currentActionIndex.value !== -1) {
       const action = actions.value[currentActionIndex.value];
       if (action) action.afterScript = codeContent.value.split(/\r?\n/);
    } else if (codeSubTab.value && codeSubTab.value !== 'preprocess' && codeSubTab.value !== 'actionAfterScript') {
       codeMap.value[codeSubTab.value] = codeContent.value;
    }
  }

  currentActionIndex.value = index;
  const actionData = actions.value[index];
  let content = Array.isArray(actionData.afterScript) ? actionData.afterScript.join('\n') : (actionData.afterScript || '');
  if (!content || !String(content).trim()) {
    content = normalizeTemplateText(actionMappingTemplate);
  }
  
  codeSubTab.value = 'actionAfterScript';
  codeContent.value = content;
  activeTab.value = 'code';
};

const handleCodeChange = (val) => {
  codeContent.value = val;
};

// 预处理脚本操作
const openAddPreprocessModal = () => {
  newScriptName.value = '';
  showScriptNameModal.value = true;
};

const handleAddPreprocess = () => {
  if (!newScriptName.value) return;
  if (!dataPreprocess.value.scripts) dataPreprocess.value.scripts = [];
  
  dataPreprocess.value.scripts.push({
      scriptName: newScriptName.value,
      script: templateToLines(preprocessTemplate),
  });
  showScriptNameModal.value = false;
  
  // 自动选中新建的脚本进行编辑
  editPreprocessScript(dataPreprocess.value.scripts.length - 1);
};

const handleRemovePreprocess = (index) => {
  Modal.confirm({
    title: '确认删除',
    content: '确定要删除该预处理配置吗？',
    okText: '确认',
    cancelText: '取消',
    onOk () {
        if (currentPreprocessIndex.value === index) {
            currentPreprocessIndex.value = -1;
            codeSubTab.value = '';
            codeContent.value = '';
        } else if (currentPreprocessIndex.value > index) {
            currentPreprocessIndex.value--;
        }
        
        dataPreprocess.value.scripts.splice(index, 1);
        message.success('删除成功');
    }
  });
};

const editPreprocessScript = (index) => {
  // 保存当前正在编辑的代码
  if (activeTab.value === 'code') {
    if (codeSubTab.value === 'preprocess' && currentPreprocessIndex.value !== -1) {
       const script = dataPreprocess.value.scripts[currentPreprocessIndex.value];
       if (script) script.script = codeContent.value.split(/\r?\n/);
    } else if (codeSubTab.value && codeSubTab.value !== 'preprocess') {
       codeMap.value[codeSubTab.value] = codeContent.value;
    }
  }

  currentPreprocessIndex.value = index;
  const scriptData = dataPreprocess.value.scripts[index];
  const currentRaw = Array.isArray(scriptData.script) ? scriptData.script.join('\n') : (scriptData.script || '');
  if (!currentRaw || !String(currentRaw).trim()) {
    scriptData.script = templateToLines(preprocessTemplate);
  }
  const content = Array.isArray(scriptData.script) ? scriptData.script.join('\n') : (scriptData.script || '');
  
  codeMap.value.preprocess = content; 
  codeSubTab.value = 'preprocess';
  codeContent.value = content;
  activeTab.value = 'code';
};

// 弹窗操作
const openAddObservationModal = () => {
  modalType.value = 'observation';
  showModal.value = true;
};

const openAddActionModal = () => {
  modalType.value = 'action';
  showModal.value = true;
};

// 处理添加事件 (来自 AddVariableModal)
const handleAdd = (newItem) => {
  if (modalType.value === 'observation') {
    observations.value.push(newItem);
  } else {
    // 确保新添加的动作有 afterScript 字段
    if (!newItem.afterScript) newItem.afterScript = [];
    actions.value.push(newItem);
  }
};

// 删除观测变量
const handleRemoveObservation = (index) => {
  Modal.confirm({
    title: '确认删除',
    content: '确定要删除该观测变量吗？',
    okText: '确认',
    cancelText: '取消',
    onOk () {
      observations.value.splice(index, 1);
      message.success('删除成功');
    }
  });
};

// 删除动作
const handleRemoveAction = (index) => {
  Modal.confirm({
    title: '确认删除',
    content: '确定要删除该动作吗？',
    okText: '确认',
    cancelText: '取消',
    onOk () {
      actions.value.splice(index, 1);
      message.success('删除成功');
    }
  });
};

// 日志操作
const pushTerminalLog = (type, content) => {
  terminalLogs.value.push({
    type,
    content,
    timestamp: new Date().toLocaleTimeString('en-GB')
  });

  // 自动滚动到底部
  if (!isUserScrolling.value) {
    nextTick(() => {
      scrollToBottom();
    });
  }
};

const scrollToBottom = () => {
  if (terminalContent.value) {
    terminalContent.value.scrollTop = terminalContent.value.scrollHeight;
  }
};

// 监听日志容器滚动事件
const handleLogScroll = (e) => {
    const el = e.target;
    // 判断是否滚动到底部 (容差 5px)
    const isAtBottom = el.scrollHeight - el.scrollTop - el.clientHeight <= 15;
    
    if (isAtBottom) {
        isUserScrolling.value = false;
    } else {
        isUserScrolling.value = true;
    }
};

const clearLogs = () => {
  terminalLogs.value = [];
};

const copyLogs = () => {
  const text = terminalLogs.value.map(l => `[${l.timestamp}] ${l.content}`).join('\n');
  navigator.clipboard.writeText(text);
};

const formatLog = (content) => {
  if (content.includes('|')) {
    return content.replace(/\|\s+([\w\/]+)\s+\|\s+([-\d\.]+)\s+\|/g, '| <span class="text-cyan-400">$1</span> | <span class="text-purple-400">$2</span> |');
  }
  return content;
};

const getLogClass = (type) => {
  const classes = {
    cmd: 'text-white font-bold',
    info: 'text-gray-300',
    success: 'text-green-400',
    warning: 'text-yellow-400',
    error: 'text-red-400',
    data: 'text-blue-300'
  };
  return classes[type] || 'text-gray-300';
};

// 训练控制
const resetMonitorContent = () => {
  progress.value = 0;
  elapsedTimeText.value = '00时00分00秒';
  modelPath.value = '';
  if (chartInstance) {
    chartInstance.setOption({
      xAxis: [{ data: [] }],
      series: [{ data: [] }]
    });
  }
};

const startTraining = async () => {
  if (!route.query.rlConfigSig) {
    message.error('缺少配置ID');
    return;
  }
  
  // 启动训练前先保存当前配置
  try {
    message.loading({ content: '正在保存配置...', key: 'training_start' });
    await saveConfig();
  } catch (e) {
    message.error({ content: '保存配置失败，无法启动训练', key: 'training_start' });
    return;
  }
  
  startingTraining.value = true;
  message.loading({ content: '正在启动训练...', key: 'training_start' });

  try {
    const res = await runRlConfig({ configSig: route.query.rlConfigSig });
    if (res.code === 200) {
      trainingStatus.value = 1; // 设置为训练中
      message.success({ content: '开始训练', key: 'training_start' });
      
      // 使用 nextTick 确保训练状态更新后再切换 Tab
      await nextTick();
      activeTab.value = 'log';
      
      // 再次使用 nextTick 确保界面切换后再连接 WebSocket
      await nextTick();
      initWebSocket(route.query.rlConfigSig);
    } else {
      message.error({ content: '启动训练失败: ' + res.message, key: 'training_start' });
    }
  } catch (e) {
    console.error('启动训练异常:', e);
    message.error({ content: '启动训练异常', key: 'training_start' });
  } finally {
    startingTraining.value = false;
  }
};

const stopTraining = async () => {
  if (!route.query.rlConfigSig) {
    message.error('缺少配置ID');
    return;
  }

  stoppingTraining.value = true;
  try {
    const res = await stopRlConfig({ configSig: route.query.rlConfigSig });
    if (res.code === 200 || res.code === 501) {
      trainingStatus.value = 0; // 设置为停止
      message.success('停止训练');
      
      await nextTick();
      // 停止训练后断开websocket
      closeWebsocket();
      resetMonitorContent();
      
      // 重新获取配置详情以更新模型路径等信息
      getDetails();
    } else {
      message.error('停止训练失败: ' + res.message);
    }
  } catch (e) {
    console.error('停止训练异常:', e);
    message.error('停止训练异常');
  } finally {
    stoppingTraining.value = false;
  }
};

// WebSocket 连接逻辑
const initWebSocket = (rfConfigSig) => {
  const wsUrl = 'ws://' + window.wsUrl + 'api/v1/lavic-core/rl/' + rfConfigSig;
  const token = store.getters.token || sessionStorage.getItem('token');
  
  connectWebsocket(
    wsUrl,
    { token }, // 认证参数
    (msg) => {
      // WebSocket 消息回调
      try {
        const data = JSON.parse(msg);
        handleWsMessage(data);
      } catch (e) {
        // 如果不是JSON，直接作为文本日志处理
        pushTerminalLog('info', msg);
      }
    },
    (err) => {
      console.error('WebSocket连接错误:', err);
      pushTerminalLog('error', 'WebSocket连接断开');
    }
  );
};

// 处理 WebSocket 消息
const handleWsMessage = (data) => {
  // 1. 处理进度
  if (data.progress !== undefined) {
     // 转换进度为百分比，保留两位小数
     progress.value = parseFloat((data.progress * 100).toFixed(2));
  } else if (data.current_step !== undefined) {
     // 如果没有 progress 字段但有 current_step，尝试根据最大步数计算进度
     const maxStep = terminationCondition.value.totalMaxStep || (configForm.value.episode * configForm.value.maxStep);
     if (maxStep > 0) {
        progress.value = parseFloat(((data.current_step / maxStep) * 100).toFixed(2));
     }
  }

  if (progress.value >= 100) {
      trainingStatus.value = 2;
      closeWebsocket();
  }

  // 2. 处理时间
  if (data.time !== undefined) {
     const timeNum = Number(data.time);
     if (!isNaN(timeNum)) {
         elapsedTimeText.value = formatSeconds(timeNum);
     } else {
         elapsedTimeText.value = data.time;
     }
  }

  // 3. 处理模型路径
  if (data.model_url) {
    modelPath.value = data.model_url;
  }

  // 4. 处理日志
  if (data.logs && Array.isArray(data.logs)) {
     data.logs.forEach(log => {
        pushTerminalLog('info', log);
     });
  } else if (data.current_step !== undefined) {
      // 也可以显示当前步数作为日志
      // pushTerminalLog('info', `Current Step: ${data.current_step}`);
  }

  // 4. 处理 Loss 图表数据
  if (data.loss) {
     // data.loss 结构为 { step: 63, value: 0 }
     updateChart(data.loss);
  }

  // 5. 处理停止标志（与 logs/progress 同级）
  if (data.stop === true) {
    trainingStatus.value = 0;
    stoppingTraining.value = false;
    startingTraining.value = false;
    resetMonitorContent();
    closeWebsocket();
    
    // 重新获取配置详情以更新模型路径等信息
    getDetails();
  }
};

// 更新图表数据
const updateChart = (lossData) => {
    if (!chartInstance) return;
    
    // lossData: { step: number, value: number }
    if (lossData.step === undefined || lossData.value === undefined) return;

    const option = chartInstance.getOption();
    const seriesData = option.series[0].data;
    const xAxisData = option.xAxis[0].data;
    
    // 添加新数据点
    seriesData.push(lossData.value);
    xAxisData.push(String(lossData.step));
    
    // 限制显示的数据点数量，例如保留最近 200 个点
    // if (seriesData.length > 200) {
    //     seriesData.shift();
    //     xAxisData.shift();
    // }
    
    chartInstance.setOption({
        xAxis: { data: xAxisData },
        series: [{ data: seriesData }]
    });
};

// 图表初始化
const initChart = () => {
  if (!chartContainer.value) return;
  
  chartInstance = echarts.init(chartContainer.value);
  
  const option = {
    tooltip: {
      trigger: 'axis',
      formatter: '{b}: {c}'
    },
    grid: {
      left: '10%',
      right: '10%',
      bottom: '15%',
      top: '10%',
      containLabel: true
    },
    xAxis: {
      type: 'category',
      boundaryGap: false,
      data: [], // 移除默认的静态数据，改为动态
      name: 'Step (时间步)',
      nameLocation: 'middle',
      nameGap: 30,
      nameTextStyle: {
        color: '#6b7280',
        fontSize: 12
      },
      axisLine: {
        lineStyle: {
          color: '#e5e7eb'
        }
      },
      axisLabel: {
        color: '#9ca3af'
      }
    },
    yAxis: {
      type: 'value',
      name: 'Loss Value (损失函数值)',
      nameLocation: 'middle',
      nameGap: 50,
      nameRotate: 90,
      nameTextStyle: {
        color: '#6b7280',
        fontSize: 12
      },
      splitLine: {
        lineStyle: {
          color: '#f3f4f6'
        }
      },
      axisLabel: {
        color: '#9ca3af'
      }
    },
    series: [
      {
        name: 'Training Loss',
        type: 'line',
        smooth: true,
        showSymbol: false,
        lineStyle: {
          width: 3,
          color: '#f87171'
        },
        areaStyle: {
          opacity: 0.1,
          color: '#f87171'
        },
        data: []
      }
    ]
  };
  
  chartInstance.setOption(option);
  
  window.addEventListener('resize', () => {
    chartInstance?.resize();
  });
};

// 模型下载
const downloadModel = () => {
  if (!modelPath.value) {
    message.warning('暂无模型文件可下载');
    return;
  }
  
  let url = modelPath.value;
  // 如果是相对路径且不以 http 开头，尝试拼接 window.BaseUrl
  if (!url.startsWith('http') && !url.startsWith('//')) {
      if (window.BaseUrl) {
          const base = window.BaseUrl.replace(/\/+$/, '');
          const path = url.replace(/^\/+/, '');
          url = `${base}/${path}`;
      } else {
          // 如果没有 BaseUrl，尝试使用当前 Origin + url
          url = window.location.origin + (url.startsWith('/') ? '' : '/') + url;
      }
  }

  const link = document.createElement('a');
  link.href = url;
  link.download = url.split('/').pop() || 'model.zip';
  document.body.appendChild(link);
  link.click();
  document.body.removeChild(link);
};

// API: 保存配置
/**
 * 保存当前配置到后端
 * 包含表单数据、观测/动作空间、以及相关代码脚本
 */
const saveConfig = async () => {
  // 1. 如果当前正在编辑代码，先将编辑器内容同步到 codeMap，确保获取最新编辑内容
  if (activeTab.value === 'code') {
    if (codeSubTab.value === 'preprocess' && currentPreprocessIndex.value !== -1) {
       const script = dataPreprocess.value.scripts[currentPreprocessIndex.value];
       if (script) script.script = codeContent.value.split(/\r?\n/);
    } else if (codeSubTab.value === 'actionAfterScript' && currentActionIndex.value !== -1) {
       const action = actions.value[currentActionIndex.value];
       if (action) action.afterScript = codeContent.value.split(/\r?\n/);
    } else if (codeSubTab.value) {
       codeMap.value[codeSubTab.value] = codeContent.value;
    }
  }

  try {
    // 构造 observationSpace
    const obsMap = new Map(); // key: agentId, value: { agentId, proto: { protoName, vars: [] }, script: null }
    const scriptObsList = [];

    observations.value.filter(o => o.enabled).forEach(o => {
      if (o.source === 'custom_script') {
        const script = (o.scriptCode || '').split(/\r?\n/);
        scriptObsList.push({ agentId: o.agentId || '', script });
      } else {
        const agentId = o.agentId || '';
        // 使用 agentId 作为聚合键。如果有多个 agent 使用相同的 agentId 但不同的 protoName，可能需要更复杂的 key
        // 但通常一个 agent 对应一个 proto。如果确实不同，可以用 agentId + protoName 做 key
        const key = agentId; 
        
        if (!obsMap.has(key)) {
          obsMap.set(key, {
            agentId: agentId,
            proto: {
              protoName: o.protoName || '', 
              vars: []
            },
            script: null
          });
        }
        const entry = obsMap.get(key);
        // 如果有多个变量属于同一个 agent，确保 protoName 是一致的，或者至少取一个非空的
        if (!entry.proto.protoName && o.protoName) {
            entry.proto.protoName = o.protoName;
        }
        
        entry.proto.vars.push({
          varName: o.varName || '',
          varType: o.varType || '',
          vatDesc: o.varDesc || ''
        });
      }
    });
    
    const observationSpace = [...scriptObsList, ...obsMap.values()];

    // 构造 actionSpace
    const actionSpace = actions.value.filter(a => a.enabled).map(a => {
      const axnVarsStr = getAxnVarsStringForSave(a);

      return {
        agentId: a.agentId || '',
        afterScript: a.afterScript || [],
        parameters: [
          {
            axnKeyword: a.axnKeyword || '',
            // 这里必须用“空数组”表示“没有参数”，不要用 ['{}'] 这种空对象占位。
            // 原因：['{}'] 会被后端认为“显式传入空参数”，可能导致覆盖/回显异常。
            axnVars: axnVarsStr ? [axnVarsStr] : []
          }
        ]
      };
    });

    // 构造 dataPreprocess
    const finalDataPreprocess = {
        normalization: dataPreprocess.value.normalization,
        scripts: dataPreprocess.value.scripts || []
    };

    // 构造 rewardScript
    // 假设 codeMap.reward 存储了奖励脚本内容
    // 根据换行符切割成字符串数组，兼容各种换行符
    const finalRewardScript = codeMap.value.reward 
      ? codeMap.value.reward.split(/\r?\n/) 
      : [];

    const payload = {
      ...configForm.value,
      rlConfigSig: route.query.rlConfigSig || '',
      simulationSig: simulationSig.value || '',
      rlConfigName: configName.value || '',
      rlConfigDesc: configDesc.value || '',
      resumeModelPath: resumeModelPath.value.trim(),
      
      observationSpace: observationSpace,
      actionSpace: actionSpace,
      observationSpaceDimension: observationDim.value,
      actionSpaceDimension: actionDim.value,
      
      dataPreprocess: finalDataPreprocess,
      rewardScript: finalRewardScript,
      
      terminationCondition: {
          timeout: terminationCondition.value.timeout || 0,
          totalMaxStep: terminationCondition.value.totalMaxStep || 0
      },
      
      audit: configForm.value.audit || {} // 确保 audit 字段存在
    };
    
    const res = await updateRlConfig(payload);
    if (res.code === 200) {
      message.success('保存成功');
    } else {
      message.error('保存失败: ' + res.message);
    }
  } catch (e) {
    console.error('保存异常:', e);
    message.error('保存异常');
  }
};

// API: 获取详情
/**
 * 获取配置详情并回显数据
 * 1. 获取RL配置详情
 * 2. 回显表单、空间、代码
 * 3. 根据simulationSig获取仿真实例树
 */
const getDetails = async () => {
  if (!route.query.rlConfigSig) return;
  
  try {
    // 1. 先获取RL配置详情
    const res = await getRlConfigById({ configSig: route.query.rlConfigSig });
    if (res.code === 200 && res.data) {
      const data = res.data;
      
      // 2. 根据详情中的simulationSig获取仿真实例列表
      // 注意：需要确保campSig已获取
      let instanceMap = new Map();
      if (data.simulationSig) {
        simulationSig.value = data.simulationSig;
        const campSig = store.getters.getUserCheckCampSig?.campSig;
        if (campSig) {
          try {
            const instRes = await getInstanceBySId({ key: data.simulationSig, campSig });
            if (instRes.code === 200 && instRes.data) {
              const rawInstances = Array.isArray(instRes.data) ? instRes.data : [];
              const flattenInstances = (instances) => {
                instances.forEach(inst => {
                  const id = inst.agentId || inst.id;
                  const name = inst.instanceName + '('+ inst.agentName +')';
                  instanceMap.set(id, name);
                  if (inst.subAgentInstances) {
                    flattenInstances(inst.subAgentInstances);
                  }
                });
              };
              flattenInstances(rawInstances);
            }
          } catch (e) {
            console.error('Failed to fetch instances:', e);
          }
        }
      }

      // 3. 回显数据
      configName.value = data.rlConfigName;
      configDesc.value = data.rlConfigDesc;
      resumeModelPath.value = data.resumeModelPath || '';
      resumeModelEchoOnly.value = !!resumeModelPath.value;
      if (!resumeModelEchoOnly.value) {
        resetResumeModelSelection();
      }
      modelPath.value = data.modelUrl || data.model_url || ''; // 回显模型路径

      // 设置训练状态
      if (data.status !== undefined) {
        trainingStatus.value = data.status;
        // 如果是已完成状态，设置进度为100
        if (data.status === 2) {
          progress.value = 100;
        } else if (data.status === 1) {
          // 如果是训练中状态，自动连接 WebSocket 并切换到日志Tab
          activeTab.value = 'log';
          initWebSocket(route.query.rlConfigSig);
        }
      }

      Object.keys(configForm.value).forEach(key => {
        if (data[key] !== undefined) {
          configForm.value[key] = data[key];
        }
      });
      
      configForm.value.audit = data.audit || {};

      // 回显观测空间
      if (data.observationSpace && data.observationSpace.length > 0) {
         const allObs = [];
         let globalIdx = 0;

         data.observationSpace.forEach((obs) => {
           const instName = instanceMap.get(obs.agentId) || obs.agentId;
           
           if (Array.isArray(obs.script)) {
             allObs.push({
               id: globalIdx++,
               agentId: obs.agentId,
               name: `${instName}.自定义观测`,
               type: 'script',
               desc: '自定义脚本',
               enabled: true,
               source: 'custom_script',
               scriptCode: obs.script.join('\n')
             });
             return;
           }

           if (obs.proto && Array.isArray(obs.proto.vars)) {
             obs.proto.vars.forEach(varInfo => {
               allObs.push({
                 id: globalIdx++,
                 agentId: obs.agentId,
                 protoName: obs.proto?.protoName,
                 // 拼接显示名称: 实例名.变量名
                 name: `${instName}.${varInfo.varName}`,
                 type: varInfo.varType,
                 desc: `${varInfo.varType} • ${varInfo.vatDesc}`,
                 // 保留原始结构所需的字段以便保存时使用
                 varName: varInfo.varName,
                 varType: varInfo.varType,
                 varDesc: varInfo.vatDesc,
                 enabled: true
               });
             });
           }
         });
         
         observations.value = allObs;
      }

      // 回显动作空间
      if (data.actionSpace && data.actionSpace.length > 0) {
         actions.value = data.actionSpace.map((act, idx) => {
           const param = act.parameters?.[0] || {};
           const instName = instanceMap.get(act.agentId) || act.agentId;
           
           // 解析 vardefs 和 axnVars (这里如果后端没返回 vardefs，只能做基础回显)
           const axnVarsRaw = typeof param.axnVars?.[0] === 'string' ? param.axnVars[0] : '';
           const axnVarsRawTrim = axnVarsRaw.trim();
           const axnVarsParsed = axnVarsRawTrim ? safeJsonParse(axnVarsRawTrim) : { ok: false, value: null };
           const axnVarsObj = axnVarsParsed.ok ? axnVarsParsed.value : null;

           return {
             id: idx,
             agentId: act.agentId,
             axnKeyword: param.axnKeyword,
             // 拼接显示名称: 实例名.动作关键字
             name: `${instName}.${param.axnKeyword}`,
             type: 'action',
             desc: param.axnKeyword, // 暂时用关键字作为描述
             enabled: true,
             afterScript: act.afterScript || [],
             vardefs: [], // 注意：后端返回的结构中可能没有 vardefs，如果需要编辑可能需要重新查询动作定义
             // 尝试恢复参数值以便保存
             // 这里逻辑比较复杂，因为不知道原始的 vardefs 类型。
             // 理想情况下后端应该返回完整的 vardefs 或前端重新 fetch。
             // 暂时只能回显基础信息。
             axnVarsRaw: axnVarsRawTrim,
             axnVarsObj: axnVarsObj
           };
         });
      }

      // 回显代码相关配置
      if (data.terminationCondition) {
        terminationCondition.value = data.terminationCondition;
      }

      if (data.dataPreprocess) {
        dataPreprocess.value = data.dataPreprocess; 
        // 确保 scripts 是数组
        if (!dataPreprocess.value.scripts) {
             dataPreprocess.value.scripts = [];
        }
      }

      if (data.rewardScript) {
        codeMap.value.reward = Array.isArray(data.rewardScript) ? data.rewardScript.join('\n') : (data.rewardScript || '');
      }
    }
  } catch (e) {
    console.error('获取详情失败:', e);
  }
};

// --- 生命周期 ---
onMounted(async () => {
  // 等待获取到campSig后再获取详情
  if (store.getters.getUserCheckCampSig && store.getters.getUserCheckCampSig.campSig) {
    await getDetails();
  } else {
    const unwatch = watch(() => store.getters.getUserCheckCampSig, async (newVal) => {
      if (newVal && newVal.campSig) {
        unwatch(); // 停止监听
        await getDetails();
      }
    });
  }
});

// 监听 Tab 切换以初始化图表
watch(activeTab, (newVal) => {
  if (newVal === 'monitor') {
    nextTick(() => {
      if (!chartInstance) {
        initChart();
      } else {
        chartInstance.resize();
      }
    });
  }
});

onBeforeUnmount(() => {
  clearInterval(progressInterval);
  clearInterval(elapsedInterval);
  if (chartInstance) {
    chartInstance.dispose();
  }
  // 页面销毁时断开 WebSocket
  closeWebsocket();
});
</script>

<style scoped>
/* 滚动条样式适配 */
::-webkit-scrollbar {
  width: 8px;
  height: 8px;
}

::-webkit-scrollbar-track {
  background: transparent;
}

::-webkit-scrollbar-thumb {
  background: #cbd5e1;
  border-radius: 4px;
}

::-webkit-scrollbar-thumb:hover {
  background: #94a3b8;
}

:deep(.code-editor) {
  height: 100%;
  margin-bottom: 0;
  border: none;
  border-radius: 0;
}

:deep(.code-editor .code-block pre) {
  height: 100%;
  margin: 0;
  border-radius: 0;
}
</style>
