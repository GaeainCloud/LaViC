<template>
  <div class="min-h-screen bg-base-100 gaea-dark:bg-base-300 DoeEditDetials px-8  text-neutral-600">
    <!-- 主内容区 -->
    <main class="mx-auto py-6 container">
      <div class="daisy-breadcrumbs mb-8">
        <ul>
          <!-- <li @click="handleBack(1)"><a>首页</a></li> -->
          <li @click="handleBack(2)"><a>实验设计配置列表</a></li>
          <li>{{ route.query.type == 'add' ? '新增实验设计配置' : '编辑实验设计配置' }}</li>
        </ul>
      </div>
      <!-- 步骤指示器 -->
      <div class="mb-8">
        <ul class="daisy-steps daisy-steps-horizontal w-full">
          <li class="daisy-step" :class="{'daisy-step-accent': currentStep >= 1}">基本信息</li>
          <li class="daisy-step" :class="{'daisy-step-accent': currentStep >= 2}">条件配置</li>
          <li class="daisy-step" :class="{'daisy-step-accent': currentStep >= 3}">实验设计参数编辑</li>
          <li class="daisy-step" :class="{'daisy-step-accent': currentStep >= 4}">完成</li>
        </ul>
      </div>
      
      <!-- 步骤1：基本信息 -->
      <div v-if="currentStep === 1" class="fade-in">
        <div class="daisy-card bg-base-100 gaea-dark:bg-base-200 shadow-md">
          <div class="daisy-card-body">
            <h2 class="daisy-card-title text-xl mb-6">基本信息</h2>
            <!-- 基本信息表单 -->
            <form @submit.prevent="saveBasicInfo">
              <div class="grid grid-cols-1 md:grid-cols-2 gap-6 mb-4">
                <div class="fieldset">
                  <label class="daisy-label" for="attachedScenarioSig">
                    <span>关联想定 <span class="text-error">*</span></span>
                  </label>
                  <select id="attachedScenarioSig" v-model="basicInfo.attachedScenarioSig" class="daisy-select w-full" required>
                    <option disabled value="">请选择关联想定</option>
                    <option v-for="item in scenarioOptions" :key="item.value" :value="item.value">{{ item.label }}</option>
                  </select>
                </div>
                <div class="fieldset">
                  <label class="daisy-label" for="maxSample">
                    <span>最大样本量 <span class="text-error">*</span></span>
                  </label>
                  <input id="maxSample" type="number" v-model="basicInfo.maxSample" placeholder="请输入最大样本量" class="daisy-input w-full" required min="1" />
                </div>
                <div class="fieldset">
                  <label class="daisy-label" for="topic">
                    <span>实验主题 <span class="text-error">*</span></span>
                  </label>
                  <input id="topic" type="text" v-model="basicInfo.topic" placeholder="请输入实验主题" class="daisy-input w-full" required />
                </div>
                <div class="fieldset">
                  <label class="daisy-label" for="optimizationMethod">
                    <span>排优方法 <span class="text-error">*</span></span>
                  </label>
                  <select id="optimizationMethod" v-model="basicInfo.optimizationMethod" class="daisy-select w-full" required>
                    <option disabled value="">请选择排优方法</option>
                    <option :value="1">居中</option>
                    <option :value="2">上限</option>
                    <option :value="0">下限</option>
                  </select>
                </div>
                <div class="fieldset w-full">
                  <label class="daisy-label" for="background">
                    <span>实验背景 <span class="text-error">*</span></span>
                  </label>
                  <textarea id="background" v-model="basicInfo.background" class="daisy-textarea h-24 w-full" placeholder="请输入实验背景" required></textarea>
                </div>
                <div class="fieldset w-full">
                  <label class="daisy-label" for="purpose">
                    <span>实验目的 <span class="text-error">*</span></span>
                  </label>
                  <textarea id="purpose" v-model="basicInfo.purpose" class="daisy-textarea h-24 w-full" placeholder="请输入实验目的" required></textarea>
                </div>
                <div class="fieldset">
                  <label class="daisy-label" for="factorDesign">
                    <span>分析因子设计 <span class="text-error">*</span></span>
                  </label>
                  <select id="factorDesign" v-model="basicInfo.factorDesign" class="daisy-select w-full" required @change="handleFactorDesignChange">
                    <option disabled value="">请选择分析因子设计</option>
                    <option value="均匀设计">均匀设计</option>
                    <option value="相对设计">相对设计</option>
                    <option value="自由设计">自由设计</option>
                  </select>
                </div>
              </div>
              
              <!-- 根据分析因子设计类型显示不同内容 -->
              <div v-if="basicInfo.factorDesign === '均匀设计'" class="mb-4">
                <div class="flex justify-between items-center mb-4">
                  <h3 class="font-medium">均匀设计参数</h3>
                </div>
                <div class="card bg-base-200 gaea-dark:bg-neutral-700 p-4 mb-4">
                  <div class="form-control">
                    <label class="daisy-label">
                      <span class="daisy-label-text gaea-dark:text-neutral-200">实验采样方法 <span class="text-error">*</span></span>
                    </label>
                    <select v-model="basicInfo.samplingMethod" class="daisy-select daisy-select-bordered w-full" required>
                      <option disabled value="">请选择实验采样方法</option>
                      <option value="田口方法">田口方法</option>
                      <option value="二水平K因子方法">二水平K因子方法</option>
                      <option value="网格全因子方法">网格全因子方法</option>
                      <option value="正交试验方法">正交试验方法</option>
                      <option value="最优拉丁超立方设计方法">最优拉丁超立方设计方法</option>
                    </select>
                  </div>
                </div>
              </div>
              <div v-else-if="basicInfo.factorDesign === '相对设计'" class="mb-4">
                <div class="flex justify-between items-center mb-4">
                  <h3 class="font-medium">相对设计参数</h3>
                </div>
                <div class="card bg-base-200 gaea-dark:bg-neutral-700 p-4 mb-4">
                  <div class="grid grid-cols-1 md:grid-cols-3 gap-4">
                    <div class="form-control">
                      <label class="daisy-label">
                        <span class="daisy-label-text gaea-dark:text-neutral-200">选择</span>
                      </label>
                      <select v-model="relativeDesign.sourceType" class="daisy-select daisy-select-bordered w-full">
                        <option v-for="item in agentParams" :key="item.value" :value="item.value">{{ item.name }}</option>
                      </select>
                    </div>
                    <div class="form-control">
                      <label class="daisy-label">
                        <span class="daisy-label-text gaea-dark:text-neutral-200">是</span>
                      </label>
                      <select v-model="relativeDesign.targetType" class="daisy-select daisy-select-bordered w-full">
                        <option v-for="item in agentParams" :key="item.value" :value="item.value">{{ item.name }}</option>
                      </select>
                    </div>
                    <div class="form-control">
                      <label class="daisy-label">
                        <span class="daisy-label-text gaea-dark:text-neutral-200">倍数</span>
                      </label>
                      <input type="number" v-model="relativeDesign.multiple" placeholder="请输入倍数" class="daisy-input daisy-input-bordered w-full" step="0.1" min="0" />
                    </div>
                  </div>
                </div>
              </div>
              <div v-else-if="basicInfo.factorDesign === '自由设计'" class="mb-4">
                <div class="flex justify-between items-center mb-4">
                  <h3 class="font-medium">自由设计参数</h3>
                  <button type="button" @click="addFreeDesignParam" class="daisy-btn daisy-btn-sm daisy-btn-primary">
                    <i class="fas fa-plus mr-1"></i> 添加参数
                  </button>
                </div>
                <div class="card bg-base-200 gaea-dark:bg-neutral-700 p-4 mb-4">
                  <div v-for="(param, index) in freeDesignParams" :key="index" class="grid grid-cols-1 md:grid-cols-2 gap-4 mb-4 p-3 border border-neutral-200 gaea-dark:border-neutral-600 rounded-lg">
                    <div class="form-control">
                      <label class="daisy-label">
                        <span class="daisy-label-text gaea-dark:text-neutral-200">参数名称</span>
                      </label>
                      <select v-model="param.param1" class="daisy-select daisy-select-bordered w-full">
                        <option v-for="item in agentParams" :key="item.value" :value="item.value">{{ item.name }}</option>
                      </select>
                    </div>
                    <div class="form-control">
                      <label class="daisy-label">
                        <span class="daisy-label-text gaea-dark:text-neutral-200">最大取值</span>
                      </label>
                      <div class="flex">
                        <input type="number" v-model="param.value" placeholder="请输入最大取值" class="daisy-input daisy-input-bordered w-full" min="0" />
                        <button type="button" @click="removeFreeDesignParam(index)" class="daisy-btn daisy-btn-error ml-2">
                          <i class="fas fa-trash"></i>
                        </button>
                      </div>
                    </div>
                  </div>
                </div>
              </div>
              
              <div class="flex justify-end mt-6">
                <button type="submit" class="daisy-btn daisy-btn-primary">
                  提交并继续
                  <i class="fas fa-arrow-right ml-2"></i>
                </button>
              </div>
            </form>
          </div>
        </div>
      </div>
      
      <!-- 步骤2：条件配置 -->
      <div v-if="currentStep === 2" class="fade-in">
        <div class="daisy-card bg-base-100 gaea-dark:bg-base-200 shadow-md">
          <div class="daisy-card-body">
            <h2 class="daisy-card-title text-xl mb-6">条件配置</h2>
              
              <!-- 起始条件配置 -->
              <div class="mb-8">
                <div class="flex justify-between items-center mb-4">
                  <h3 class="text-lg font-medium">起始条件配置</h3>
                  <button type="button" @click="addStartCondition" class="daisy-btn daisy-btn-sm daisy-btn-primary">
                    <i class="fas fa-plus mr-1"></i> 添加起始条件
                  </button>
                </div>
                <div class="overflow-x-auto">
                  <table class="daisy-table daisy-table-zebra w-full text-center">
                    <thead>
                      <tr>
                        <th>判据关键字</th>
                        <th>判据针对的实例</th>
                      <th>装备分类标签</th>
                      <th>过滤归档</th>
                        <th>判据类型</th>
                        <th>判据计算参数值</th>
                        <th>判据返回值</th>
                        <th>操作</th>
                      </tr>
                    </thead>
                    <tbody>
                      <tr v-for="(condition, index) in startConditions" :key="index" class="hover:bg-base-300">
                        <td>
                          <input type="text" v-model="condition.criterionKeyword" class="daisy-input daisy-input-sm w-full" placeholder="关键字" required />
                        </td>
                        <td>
                          <select v-model="condition.criterionAgentId" class="daisy-select daisy-select-sm w-full" required>
                            <option value="">请选择实例</option>
                            <option v-for="instance in instances" :key="instance.id" :value="instance.id">
                              {{ instance.name }}
                            </option>
                          </select>
                        </td>
                      <td>
                        <input type="text" v-model="condition.criterionAgentLabel" class="daisy-input daisy-input-sm w-full" placeholder="装备标签" required />
                      </td>
                      <td>
                        <select v-model="condition.criterionAgentFileters" class="daisy-select daisy-select-sm w-full" required>
                          <option value="">请选择</option>
                          <option v-for="item in FiletersOptions" :key="item.value" :value="item.value">{{ item.name }}</option>
                        </select>
                      </td>
                        <td>
                          <select v-model="condition.criterionType" class="daisy-select daisy-select-sm w-full" required>
                            <option value="">请选择类型</option>
                            <option v-for="item in paramNameOptions" :key="item.value" :value="item.value">{{ item.name }}</option>
                          </select>
                        </td>
                        <td>
                            <a-style-provider hash-priority="high">
                            <a-select v-model:value="condition.criterionVariables" v-if="condition.criterionType == 'AgentVarValue'" class="w-full" mode="multiple" @focus="getSelectData(condition)" placeholder="请选择参数">
                                <a-select-option v-for="item in vardefsSelectList" :key="item.varSig" :value="item.varSig">{{ item.varName }}</a-select-option>
                            </a-select>
                            <a-select v-model:value="condition.criterionVariables" v-else mode="multiple" @focus="getSelectData(condition)" class="w-full" placeholder="请选择判据计算参数值">
                                <a-select-option v-for="item in vardefsSelectList" :key="item.wpsKey" :value="item.wpsKey">{{ item.wpsKeyword }}</a-select-option>
                            </a-select>
                          </a-style-provider>
                        </td>
                        <td>
                          <input type="text" v-model="condition.criterionExpr" class="daisy-input daisy-input-sm w-full" placeholder="返回值" required />
                        </td>
                        <td>
                          <button type="button" @click="removeStartCondition(index)" class="daisy-btn daisy-btn-error daisy-btn-sm">
                            <i class="fas fa-trash"></i>
                          </button>
                        </td>
                      </tr>
                      <tr v-if="startConditions.length === 0">
                      <td colspan="8" class="text-center py-4 text-base-content opacity-50">暂无数据</td>
                      </tr>
                    </tbody>
                  </table>
                </div>
              </div>
              
              <!-- 终止条件配置 -->
              <div class="mb-8">
                <div class="flex justify-between items-center mb-4">
                  <h3 class="text-lg font-medium">终止条件配置</h3>
                  <button type="button" @click="addEndCondition" class="daisy-btn daisy-btn-sm daisy-btn-primary">
                    <i class="fas fa-plus mr-1"></i> 添加终止条件
                  </button>
                </div>
                <div class="overflow-x-auto">
                  <table class="daisy-table daisy-table-zebra w-full text-center">
                    <thead>
                      <tr>
                        <th>判据关键字</th>
                        <th>判据针对的实例</th>
                        <th>装备分类标签</th>
                        <th>过滤归档</th>
                        <th>判据类型</th>
                        <th>判据计算参数值</th>
                        <th>判据返回值</th>
                        <th>操作</th>
                      </tr>
                    </thead>
                    <tbody>
                      <tr v-for="(condition, index) in endConditions" :key="index" class="hover:bg-base-300">
                        <td>
                          <input type="text" v-model="condition.criterionKeyword" class="daisy-input daisy-input-sm w-full" placeholder="关键字" required />
                        </td>
                        <td>
                          <select v-model="condition.criterionAgentId" class="daisy-select daisy-select-sm w-full" required>
                            <option value="">请选择实例</option>
                            <option v-for="instance in instances" :key="instance.id" :value="instance.id">
                              {{ instance.name }}
                            </option>
                          </select>
                        </td>
                        <td>
                          <input type="text" v-model="condition.criterionAgentLabel" class="daisy-input daisy-input-sm w-full" placeholder="装备标签" required />
                        </td>
                        <td>
                          <select v-model="condition.criterionAgentFileters" class="daisy-select daisy-select-sm w-full" required>
                            <option value="">请选择</option>
                            <option v-for="item in FiletersOptions" :key="item.value" :value="item.value">{{ item.name }}</option>
                          </select>
                        </td>
                        <td>
                          <select v-model="condition.criterionType" class="daisy-select daisy-select-sm w-full" required>
                            <option value="">请选择类型</option>
                            <option v-for="item in paramNameOptions" :key="item.value" :value="item.value">{{ item.name }}</option>
                          </select>
                        </td>
                        <td>
                          <a-style-provider hash-priority="high">
                            <a-select v-model:value="condition.criterionVariables" v-if="condition.criterionType == 'AgentVarValue'" class="w-full" mode="multiple" @focus="getSelectData(condition)" placeholder="请选择参数">
                                <a-select-option v-for="item in vardefsSelectList" :key="item.varSig" :value="item.varSig">{{ item.varName }}</a-select-option>
                            </a-select>
                            <a-select v-model:value="condition.criterionVariables" v-else mode="multiple" @focus="getSelectData(condition)" class="w-full" placeholder="请选择判据计算参数值">
                                <a-select-option v-for="item in vardefsSelectList" :key="item.wpsKey" :value="item.wpsKey">{{ item.wpsKeyword }}</a-select-option>
                            </a-select>
                          </a-style-provider>
                        </td>
                        <td>
                          <input type="text" v-model="condition.criterionExpr" class="daisy-input daisy-input-sm w-full" placeholder="返回值" required />
                        </td>
                        <td>
                          <button type="button" @click="removeEndCondition(index)" class="daisy-btn daisy-btn-error daisy-btn-sm">
                            <i class="fas fa-trash"></i>
                          </button>
                        </td>
                      </tr>
                      <tr v-if="endConditions.length === 0">
                        <td colspan="8" class="text-center py-4 text-base-content opacity-50">暂无数据</td>
                      </tr>
                    </tbody>
                  </table>
                </div>
              </div>
              
            <div class="daisy-form-control md:col-span-1 mb-8">
              <label class="daisy-label">
                <span class="daisy-label-text gaea-dark:text-neutral-200">DoE退出判据列表结果汇总表达式</span>
              </label>
              <textarea v-model="basicInfo.doeExitCriteria" placeholder="请输入表达式" class="daisy-textarea daisy-textarea-bordered h-24 w-full" ></textarea>
            </div>
            
            <!-- 底部按钮 -->
            <div class="flex justify-between mt-6">
              <button @click="goBackStep" class="daisy-btn daisy-btn-outline">
                <i class="fas fa-arrow-left mr-2"></i>
                返回上一步
              </button>
              <button @click="saveConditionsAndContinue" class="daisy-btn daisy-btn-primary">
                  提交并继续
                  <i class="fas fa-arrow-right ml-2"></i>
                </button>
              </div>
          </div>
        </div>
      </div>
      
      <!-- 步骤3：实验设计参数编辑 -->
      <div v-if="currentStep === 3" class="fade-in">
        <div class="daisy-card bg-base-100 gaea-dark:bg-base-200 shadow-md mb-6">
          <div class="daisy-card-body">
            <h2 class="daisy-card-title text-xl mb-6">实验设计参数编辑</h2>
            <!-- 实例选择 -->
            <div class="mb-6">
              <label class="daisy-label">
                <span class="daisy-label-text gaea-dark:text-neutral-200 font-medium">选择实例</span>
              </label>
              <div class="flex flex-wrap gap-4">
                <div class="daisy-form-control">
                  <select v-model="selectedInstance" class="daisy-select daisy-select-bordered w-full min-w-[200px]" @change="loadInstanceData">
                    <option disabled value="">请选择实例</option>
                    <option v-for="instance in instances" :key="instance.id" :value="instance.id">
                      {{ instance.name }}
                    </option>
                  </select>
                </div>
                <!-- <div v-if="selectedInstance" class="daisy-badge daisy-badge-primary p-3">
                  已选择: {{ getInstanceName(selectedInstance) }}
                </div> -->
                </div>
              </div>
            
            <!-- 实例树形结构 -->
            <!-- <div v-if="selectedInstance" class="mb-8">
              <div class="daisy-collapse daisy-collapse-arrow bg-base-200 gaea-dark:bg-neutral-700">
                <input type="checkbox" /> 
                <div class="daisy-collapse-title font-medium">
                  实例结构树
            </div>
                <div class="daisy-collapse-content"> 
                  <div class="bg-base-100 gaea-dark:bg-neutral-800 p-4 rounded-lg max-h-[300px] overflow-auto">
                    <ul class="daisy-menu bg-base-100 gaea-dark:bg-neutral-800 w-full daisy-rounded-box">
                      <li v-for="node in instanceTree || []" :key="node.id">
                        <details>
                          <summary>{{ node.name }}</summary>
                          <ul v-if="node.children && node.children.length">
                            <li v-for="child in node.children" :key="child.id">
                              <a @click="selectTreeNode && selectTreeNode(child)">{{ child.name }}</a>
                              <ul v-if="child.children && child.children.length">
                                <li v-for="grandchild in child.children" :key="grandchild.id">
                                  <a @click="selectTreeNode && selectTreeNode(grandchild)">{{ grandchild.name }}</a>
                                </li>
                              </ul>
                            </li>
                          </ul>
                        </details>
                      </li>
                    </ul>
                  </div>
                </div>
              </div>
            </div> -->
            
            <!-- 参数编辑选项卡 -->
            <div role="tablist" v-if="selectedInstance" class="daisy-tabs daisy-tabs-lift mb-4">
              <input type="radio" name="my_tabs_6" @click="activeTab = 'path'" class="daisy-tab" :class="{ 'daisy-tab-active': activeTab === 'path' }" aria-label="路径选择" />
              <input type="radio" name="my_tabs_6" @click="activeTab = 'input'" class="daisy-tab" :class="{ 'daisy-tab-active': activeTab === 'input' }" aria-label="输入参数选择" />
              <input type="radio" name="my_tabs_6" @click="activeTab = 'output'" class="daisy-tab" :class="{ 'daisy-tab-active': activeTab === 'output' }" aria-label="输出参数选择" />
            </div>
            <!-- 路径选择 -->
            <div v-if="selectedInstance && activeTab === 'path'" class="mb-6">
              <div class="flex justify-between items-center mb-4">
                <h3 class="font-medium">路径编辑</h3>
                <div class="flex gap-2">
                  <select v-model="selectedPath" class="daisy-select daisy-select-bordered daisy-select-sm">
                    <option disabled value="">选择路径</option>
                    <option v-for="(path, index) in paths" :key="index" :value="index">路径 {{ index + 1 }}</option>
                  </select>
                </div>
              </div>
              <div class="overflow-x-auto">
                <table class="daisy-table daisy-table-zebra w-full">
                  <thead>
                    <tr>
                      <th>智能体参数类型</th>
                      <th>是否激活</th>
                      <th>采样下限</th>
                      <th>采样上限</th>
                      <th>采样分布</th>
                    </tr>
                  </thead>
                  <tbody>
                    <tr v-for="(item, index) in currentPathItems || []" :key="index">
                      <td>{{ item.agentVarType }}</td>
                      <td>
                        <input type="checkbox" v-model="item.active" class="daisy-toggle daisy-toggle-primary" />
                      </td>
                      <td>
                        <input type="number" v-model="item.samplingBottom" class="daisy-input daisy-input-bordered daisy-input-sm w-full" />
                      </td>
                      <td>
                        <input type="number" v-model="item.samplingTop" class="daisy-input daisy-input-bordered daisy-input-sm w-full" />
                      </td>
                      <td>
                        <select v-model="item.samplingDist" class="daisy-select daisy-select-bordered daisy-select-sm w-full">
                          <option value="BySamplingMethod">BySamplingMethod</option>
                          <option value="ByUniformDist">ByUniformDist</option>
                          <option value="ByNormalDist">ByNormalDist</option>
                        </select>
                      </td>
                    </tr>
                    <tr v-if="!currentPathItems || currentPathItems.length === 0">
                      <td colspan="5" class="text-center py-4 text-neutral-500">请先选择路径</td>
                    </tr>
                  </tbody>
                </table>
              </div>
            </div>
            
            <!-- 输入参数选择 -->
            <div v-if="selectedInstance && activeTab === 'input'" class="mb-6">
              <div class="flex justify-between items-center mb-4">
                <h3 class="font-medium">输入参数选择</h3>
                <button @click="addInputParam && addInputParam()" class="daisy-btn daisy-btn-sm daisy-btn-primary">
                  <i class="fas fa-plus mr-1"></i> 添加参数
                </button>
              </div>
              <div class="overflow-x-auto">
                <table class="daisy-table daisy-table-zebra w-full text-center">
                  <thead>
                    <tr>
                      <th>智能体参数类型</th>
                      <th>参数名称</th>
                      <th>参数路径</th>
                      <th>是否激活</th>
                      <th>采样下限</th>
                      <th>采样上限</th>
                      <th>采样分布</th>
                      <th>操作</th>
                    </tr>
                  </thead>
                  <tbody>
                    <tr v-for="(param, index) in inputParams || []" :key="index">
                      <td>
                        <select v-model="param.agentVarType" class="daisy-select daisy-select-bordered daisy-select-sm w-full" @change="updateParamNames && updateParamNames(param)">
                          <option value="AgentVar">实体参数定义</option>
                          <option value="AgentActive">实体动作参数定义</option>
                          <option value="AgentFieldInput">实体场域输入</option>
                          <option value="AgentSimInput">实体感知域输入</option>
                          <option value="patternBasicSettings">样式基础设置</option>
                          <option value="AgentWpk">样式航点包选择</option>
                        </select>
                      </td>
                      <td>
                        <select v-model="param.paramName" class="daisy-select daisy-select-bordered daisy-select-sm w-full" @focus="getParamNamesByType(param.agentVarType,1)" @change="param.paramPath = param.paramName">
                          <option v-if="inputParamsOptions.length === 0" value="" disabled>暂无数据</option>
                          <option v-for="name in inputParamsOptions" :key="name" :value="name">
                            {{ name }}
                          </option>
                        </select>
                      </td>
                      <td>{{ param.paramPath }}</td>
                      <td>
                        <input type="checkbox" v-model="param.active" class="daisy-toggle daisy-toggle-primary" />
                      </td>
                      <td>
                        <input type="number" v-model="param.samplingBottom" placeholder="请输入采样下限" class="daisy-input daisy-input-bordered daisy-input-sm w-full" />
                      </td>
                      <td>
                        <input type="number" v-model="param.samplingTop" placeholder="请输入采样上限" class="daisy-input daisy-input-bordered daisy-input-sm w-full" />
                      </td>
                      <td>
                        <select v-model="param.samplingDist" placeholder="请选择采样分布" class="daisy-select daisy-select-bordered daisy-select-sm w-full">
                          <option value="BySamplingMethod">BySamplingMethod</option>
                          <option value="ByUniformDist">ByUniformDist</option>
                          <option value="ByNormalDist">ByNormalDist</option>
                        </select>
                      </td>
                      <td>
                        <button @click="removeInputParam && removeInputParam(index)" class="daisy-btn daisy-btn-error daisy-btn-sm">
                          <i class="fas fa-trash"></i>
                        </button>
                      </td>
                    </tr>
                    <tr v-if="!inputParams || inputParams.length === 0">
                      <td colspan="8" class="text-center py-4 text-neutral-500">暂无数据</td>
                    </tr>
                  </tbody>
                </table>
              </div>
            </div>
            
            <!-- 输出参数选择 -->
            <div v-if="selectedInstance && activeTab === 'output'" class="mb-6">
              <div class="flex justify-between items-center mb-4">
                <h3 class="font-medium">输出参数选择</h3>
                <button @click="addOutputParam && addOutputParam()" class="daisy-btn daisy-btn-sm daisy-btn-primary">
                  <i class="fas fa-plus mr-1"></i> 添加参数
                </button>
              </div>
              <div class="overflow-x-auto">
                <table class="daisy-table daisy-table-zebra w-full">
                  <thead>
                    <tr>
                      <th>智能体参数类型</th>
                      <th>参数名称</th>
                      <th>参数路径</th>
                      <th>是否激活</th>
                      <th>采样下限</th>
                      <th>采样上限</th>
                      <th>采样分布</th>
                      <th>操作</th>
                    </tr>
                  </thead>
                  <tbody>
                    <tr v-for="(param, index) in outputParams || []" :key="index">
                      <td>
                        <select v-model="param.agentVarType" class="daisy-select daisy-select-bordered daisy-select-sm w-full" @change="updateParamNames && updateParamNames(param)">
                          <option value="AgentVar">实体参数定义</option>
                          <option value="AgentActive">实体动作参数定义</option>
                          <option value="AgentFieldInput">实体场域输入</option>
                          <option value="AgentSimInput">实体感知域输入</option>
                          <option value="patternBasicSettings">样式基础设置</option>
                          <option value="AgentWpk">样式航点包选择</option>
                        </select>
                      </td>
                      <td>
                        <select v-model="param.paramName" class="daisy-select daisy-select-bordered daisy-select-sm w-full" @focus="getParamNamesByType(param.agentVarType,2)" @change="param.paramPath = param.paramName">
                          <option v-if="outputParamsOptions.length === 0" value="" disabled>暂无数据</option>
                          <option v-for="name in  outputParamsOptions" :key="name" :value="name">
                            {{ name }}
                          </option>
                        </select>
                      </td>
                      <td>{{ param.paramPath }}</td>
                      <td>
                        <input type="checkbox" v-model="param.active" class="daisy-toggle daisy-toggle-primary" />
                      </td>
                      <td>
                        <input type="number" v-model="param.samplingBottom" class="daisy-input daisy-input-bordered daisy-input-sm w-full" />
                      </td>
                      <td>
                        <input type="number" v-model="param.samplingTop" class="daisy-input daisy-input-bordered daisy-input-sm w-full" />
                      </td>
                      <td>
                        <select v-model="param.samplingDist" class="daisy-select daisy-select-bordered daisy-select-sm w-full">
                          <option value="BySamplingMethod">BySamplingMethod</option>
                          <option value="ByUniformDist">ByUniformDist</option>
                          <option value="ByNormalDist">ByNormalDist</option>
                        </select>
                      </td>
                      <td>
                        <button @click="removeOutputParam && removeOutputParam(index)" class="daisy-btn daisy-btn-error daisy-btn-sm">
                          <i class="fas fa-trash"></i>
                        </button>
                      </td>
                    </tr>
                    <tr v-if="!outputParams || outputParams.length === 0">
                      <td colspan="8" class="text-center py-4 text-neutral-500">暂无数据</td>
                    </tr>
                  </tbody>
                </table>
              </div>
            </div>
            
            <!-- 底部按钮 -->
            <div class="flex justify-between mt-6">
              <button @click="goBack" class="daisy-btn daisy-btn-outline">
                <i class="fas fa-arrow-left mr-2"></i>
                返回
              </button>
              <button @click="saveExperimentDesign" class="daisy-btn daisy-btn-primary">
                保存实验设计
                <i class="fas fa-save ml-2"></i>
              </button>
            </div>
          </div>
        </div>
      </div>
      
      <!-- 步骤4：保存完成页面 -->
      <div v-if="currentStep === 4" class="fade-in">
        <div class="daisy-card bg-base-100 gaea-dark:bg-base-200 shadow-md mb-6">
          <div class="daisy-card-body">
            <!-- 成功图标 -->
            <div class="flex items-center justify-center mb-8">
              <div class="text-success text-8xl">
                <i class="fas fa-check-circle"></i>
              </div>
            </div>
            <h2 class="text-2xl font-bold text-center mb-8">实验设计保存成功</h2>

            <!-- 预览信息卡片网格 -->
            <div class="grid grid-cols-1 md:grid-cols-2 lg:grid-cols-3 gap-6 mb-8">
              <!-- 实验设计名称 -->
              <div class="bg-base-200 gaea-dark:bg-base-300 rounded-lg p-6">
                <h3 class="text-lg font-medium mb-2 flex items-center">
                  <i class="fas fa-bookmark text-primary-500 mr-2"></i>
                  实验设计名称
                </h3>
                <p class="text-base-content/80">{{ basicInfo.topic || '暂无' }}</p>
              </div>

              <!-- 实验设计场景 -->
              <div class="bg-base-200 gaea-dark:bg-base-300 rounded-lg p-6">
                <h3 class="text-lg font-medium mb-2 flex items-center">
                  <i class="fas fa-map text-primary-500 mr-2"></i>
                  实验设计场景
                </h3>
                <p class="text-base-content/80">{{ basicInfo.attachedScenarioSig || '暂无' }}</p>
              </div>

              <!-- 实验设计目的 -->
              <div class="bg-base-200 gaea-dark:bg-base-300 rounded-lg p-6">
                <h3 class="text-lg font-medium mb-2 flex items-center">
                  <i class="fas fa-bullseye text-primary-500 mr-2"></i>
                  实验设计目的
                </h3>
                <p class="text-base-content/80 line-clamp-2">{{ basicInfo.purpose || '暂无' }}</p>
              </div>

              <!-- 最大样本量 -->
              <div class="bg-base-200 gaea-dark:bg-base-300 rounded-lg p-6">
                <h3 class="text-lg font-medium mb-2 flex items-center">
                  <i class="fas fa-chart-bar text-primary-500 mr-2"></i>
                  最大样本量
                </h3>
                <p class="text-base-content/80">{{ basicInfo.maxSample || '0' }}</p>
              </div>

              <!-- 优化方法 -->
              <div class="bg-base-200 gaea-dark:bg-base-300 rounded-lg p-6">
                <h3 class="text-lg font-medium mb-2 flex items-center">
                  <i class="fas fa-magic text-primary-500 mr-2"></i>
                  优化方法
                </h3>
                <p class="text-base-content/80">{{ 
                  basicInfo.optimizationMethod === 1 ? '居中' : 
                  basicInfo.optimizationMethod === 2 ? '上限' : 
                  basicInfo.optimizationMethod === 0 ? '下限' : '暂无'
                }}</p>
              </div>

              <!-- 因子设计 -->
              <div class="bg-base-200 gaea-dark:bg-base-300 rounded-lg p-6">
                <h3 class="text-lg font-medium mb-2 flex items-center">
                  <i class="fas fa-cube text-primary-500 mr-2"></i>
                  因子设计
                </h3>
                <p class="text-base-content/80">{{ basicInfo.factorDesign || '暂无' }}</p>
              </div>
            </div>

            <!-- 底部按钮 -->
            <div class="flex justify-between mt-8">
              <button @click="goToExperimentList" class="daisy-btn daisy-btn-outline gap-2">
                <i class="fas fa-list"></i>
                返回实验列表
              </button>
              <button @click="startExperiment" class="daisy-btn daisy-btn-primary gap-2">
                <i class="fas fa-play"></i>
                立即启动实验
              </button>
            </div>
          </div>
        </div>
      </div>
    </main>
    
    <!-- 加载中遮罩 -->
    <div v-if="loading" class="fixed inset-0 bg-white bg-opacity-50 flex items-center justify-center z-50">
      <div class="bg-base-100 gaea-dark:bg-base-200 p-6 rounded-lg shadow-lg flex flex-col items-center">
        <span class="daisy-loading daisy-loading-spinner daisy-loading-lg"></span>
        <p class="mt-4 text-lg">{{ loadingMessage }}</p>
      </div>
    </div>
  </div>
</template>

<script setup>
import { ref, onMounted, watch } from 'vue';
import { message } from 'ant-design-vue';
import { getDoeById, getInstanceBySId, getPatternByAgentId, updateDoe, getAllSysOfSysStep, saveDoe, getAgentByAgentId, getInputVarPath, getOutputVarPath,getWpkIndex } from '../../utils/cesium';
import { useRoute, useRouter } from 'vue-router';
import { useStore } from 'vuex';

const store = useStore();
const route = useRoute();
const router = useRouter();

// 系统状态
const currentStep = ref(1);
const loading = ref(false);
const loadingMessage = ref('加载中...');
const isDarkMode = ref(false);

// 步骤1：基本信息
const basicInfo = ref({
  attachedScenarioSig: '',
  maxSample: '',
  topic: '',
  background: '',
  purpose: '',
  optimizationMethod: '',
  factorDesign: '',
  doeExitCriteria: ''
});

// 相对设计
const relativeDesign = ref({
  sourceType: 'AgentVar',
  targetType: 'AgentVar',
  multiple: 1
});

// 自由设计
const freeDesignParams = ref([]);

// 起始条件和终止条件
const startConditions = ref([]);
const endConditions = ref([]);

// 步骤2：实验设计参数编辑
const selectedInstance = ref('');
const instances = ref([]);
const activeTab = ref('path');
const selectedPath = ref('');
const paths = ref([]);
const currentPathItems = ref([]); // 当前选择路径的项目
const inputParams = ref([]); // 输入参数列表
const outputParams = ref([]); // 输出参数列表
const agentParams = ref([
    {
        name: '实体参数定义',
        value: 'AgentVar'
    },
    {
        name: '实体动作参数定义',
        value: 'AgentActive'
    },
    {
        name: '实体场域输入',
        value: 'AgentFieldInput'
    },
    {
        name: '实体感知域输入',
        value: 'AgentSimInput'
    },
    {
        name: '样式基础设置',
        value: 'patternBasicSettings'
    },
    {
        name: '样式航点包选择',
        value: 'AgentWpk'
    }
])
const paramNameOptions = ref([{
    name: 'AgentVarValue',
    value: 'AgentVarValue',
},{
    name: 'AgentLocationStatus',
    value: 'AgentLocationStatus',
}]);//条件类型

//过滤归档
const FiletersOptions = ref([{
    name: 'Agent_*',
    value: 'Agent_*',
},{
    name: 'AgentId_Target',
    value: 'AgentId_Target',
},{
    name: 'AgentLabel_Target',
    value: 'AgentLabel_Target',
}])

// 定义emit
const emit = defineEmits(['goBack']);
// let scenarioInstance = ref([])
// 初始化时加载数据
onMounted(async () => {
  {
    const step = Number(route.query.step);
    currentStep.value = Number.isFinite(step) && step >= 1 && step <= 4 ? step : 1;
  }
  if (route.query.id) {
    await loadDoeData(route.query.id);
    await loadScenarioList(route.query.scenarioSig || basicInfo.value.attachedScenarioSig);
  }
  agentFocus()
  // 设置系统主题
  checkSystemTheme();
});

const getWayPonintInputVal = () => {
  
  getWpkIndex({
    agentId: selectedInstance.value,
    doeSig: basicInfo.value.attachedScenarioSig
  }).then(res => {
    if(res.code === 200) {
      currentPathItems.value = res.data
    }else {
      // message.error(res.message)
    }
  })
}

// const getScenarioInstance = () => {
//   getInstanceBySId({
//     campSig: store.getters.getUserCheckCampSig.campSig,
//     key: route.query.scenarioSig
//   }).then(res => {
//     if(res.code === 200) {
//       scenarioInstance.value = res.data
//     }
//   })
// }
let vardefsSelectList = ref([])
const getSelectData = async (params) => {
  if(params.criterionType === 'AgentVarValue') {
      for (const iterator of instances.value) {
          if(iterator.id === params.criterionAgentId) {
              let agentData = await getAgentByAgentId({agentId: iterator.id})
              vardefsSelectList.value = agentData.data.vardefs
              return
          }
      }
  }else{
      for (const iterator of instances.value) {
          if(iterator.id === params.criterionAgentId) {
              let agentData = await getAgentByAgentId({agentId: iterator.id})
              vardefsSelectList.value = agentData.data.waypoints
              return
          }
      }
  }
}
//获取输入参数和输出参数的参数名称
const inputParamsOptions = ref([])
const outputParamsOptions = ref([])
const getParamNamesByType = async (type,index) => {
  if(index === 1) {
    let res = await getInputVarPath({agentId: selectedInstance.value,simulationId: basicInfo.value.attachedScenarioSig,varType: type})
    if(res.code === 200) {
      inputParamsOptions.value = res.data.map(item=>item.path)
    }else {
      message.error(res.message)
    }
  }else{
    let res = await getOutputVarPath({agentId: selectedInstance.value,simulationId: basicInfo.value.attachedScenarioSig,varType: type})
    if(res.code === 200) {
      outputParamsOptions.value = res.data.map(item=>item.path)
    }else {
      message.error(res.message)
    }
  }
}

//返回
const handleBack = (type) => {
  if(type === 1) {
    router.push('/');
  }else if(type === 2) {
    router.push('/DoEList');
  }
}

//获取到所有的想定
const scenarioOptions = ref([])
const agentFocus = () =>{
    getAllSysOfSysStep({
        order: 'desc',
        pageNum: 1,
        pageSize: 9999
    }).then(res=>{
        if(res.code === 200) {
            scenarioOptions.value = res.data.content.map(item=>({
                label: item.simulationName,
                value: item.simulationSig
            }))
        }
    })
}

// 检查系统主题
const checkSystemTheme = () => {
  const mediaQuery = window.matchMedia('(prefers-color-scheme: gaea-dark)');
  isDarkMode.value = mediaQuery.matches;
  document.documentElement.setAttribute('data-theme', isDarkMode.value ? 'gaea_dark' : 'gaea');
  
  // 监听系统主题变化
  mediaQuery.addEventListener('change', e => {
    isDarkMode.value = e.matches;
    document.documentElement.setAttribute('data-theme', isDarkMode.value ? 'gaea_dark' : 'gaea');
  });
};

// 加载DoE数据
const loadDoeData = async (doeSig) => {
  loading.value = true;
  loadingMessage.value = '加载DoE数据中...';
  
  try {
    const res = await getDoeById({ doeSig });
    if (res.code === 200) {
      // 填充基本信息
      basicInfo.value = res.data;
      
      // 处理自由设计参数
      if (basicInfo.value.factorDesign === '自由设计') {
        freeDesignParams.value = res.data.doEParams || [];
      } 
      // 处理相对设计参数
      else if (basicInfo.value.factorDesign === '相对设计' && res.data.doEParams && res.data.doEParams.length > 0) {
        const relParams = res.data.doEParams[0];
        relativeDesign.value = {
          sourceType: relParams.param1 || 'AgentVar',
          targetType: relParams.param2 || 'AgentVar',
          multiple: relParams.multiple || 1
        };
      } else {
        freeDesignParams.value = [];
      }
      
      // 处理DoE退出判据表达式
      if (res.data.scenarioLifecycleCtrls?.criterions?.exitingCriterionsSummary?.criterionSummaryExpr) {
        basicInfo.value.doeExitCriteria = res.data.scenarioLifecycleCtrls.criterions.exitingCriterionsSummary.criterionSummaryExpr;
      } else {
        basicInfo.value.doeExitCriteria = '';
      }
      
      // 处理起始条件 (enteringCriterions)
      if (res.data.scenarioLifecycleCtrls?.criterions?.enteringCriterions) {
        startConditions.value = res.data.scenarioLifecycleCtrls.criterions.enteringCriterions.map(criterion => ({
          criterionKeyword: criterion.criterionKeyword || '',
          criterionAgentId: criterion.criterionAgentId || '',
          criterionType: criterion.criterionType || '',
          criterionVariables: criterion.criterionVariables || [],
          criterionExpr: criterion.criterionExpr || '',
          criterionAgentLabel: criterion.criterionAgentLabel || '',
          criterionAgentFileters: criterion.criterionAgentFileters || ''
        }));
      } else {
        startConditions.value = [];
      }
      
      // 处理终止条件 (exitingCriterions)
      if (res.data.scenarioLifecycleCtrls?.criterions?.exitingCriterions) {
        endConditions.value = res.data.scenarioLifecycleCtrls.criterions.exitingCriterions.map(criterion => ({
          criterionKeyword: criterion.criterionKeyword || '',
          criterionAgentId: criterion.criterionAgentId || '',
          criterionAgentLabel: criterion.criterionAgentLabel || '',
          criterionAgentFileters: criterion.criterionAgentFileters || '',
          criterionType: criterion.criterionType || '',
          criterionVariables: criterion.criterionVariables || '',
          criterionExpr: criterion.criterionExpr || ''
        }));
      } else {
        endConditions.value = [];
      }
      
      // 处理输入输出参数 (varSelections)
      if (res.data.varSelections && res.data.varSelections.length > 0) {
        // 查找当前实例的数据
        const instanceData = res.data.varSelections.find(item => item.agentId);
        
        if (instanceData) {
          // 如果找到实例数据，设置当前选中的实例
          selectedInstance.value = instanceData.agentId;
          
          // 加载输入参数
          if (instanceData.inputVarSelections && instanceData.inputVarSelections.length > 0) {
            inputParams.value = instanceData.inputVarSelections.map(param => ({
              active: param.active,
              agentVarType: param.agentVarType || 'AgentVar',
              paramName: param.paramName || '',
              paramPath: param.paramPath || '',
              samplingBottom: param.samplingBottom || 0,
              samplingDist: param.samplingDist || 'BySamplingMethod',
              samplingTop: param.samplingTop || 100,
              varSelectionSig: param.varSelectionSig || ''
            }));
          } else {
            inputParams.value = [];
          }
          
          // 加载输出参数
          if (instanceData.outputVarSelections && instanceData.outputVarSelections.length > 0) {
            outputParams.value = instanceData.outputVarSelections.map(param => ({
              active: param.active,
              agentVarType: param.agentVarType || 'AgentVar',
              paramName: param.paramName || '',
              paramPath: param.paramPath || '',
              samplingBottom: param.samplingBottom || 0,
              samplingDist: param.samplingDist || 'BySamplingMethod',
              samplingTop: param.samplingTop || 100,
              varSelectionSig: param.varSelectionSig || ''
            }));
          } else {
            outputParams.value = [];
          }
          
          // 加载完实例相关数据后，加载实例的其他信息
          await loadInstanceData();
        }
      } else {
        // 如果没有varSelections数据，清空输入输出参数
        inputParams.value = [];
        outputParams.value = [];
      }
    } else {
      message.error('加载DoE数据失败！');
    }
  } catch (error) {
    console.error('加载DoE数据出错：', error);
    message.error('加载DoE数据出错！');
  } finally {
    loading.value = false;
  }
};

// 加载想定数据和实例
const loadScenarioList = async (scenarioSig) => {
  const effectiveScenarioSig = scenarioSig || basicInfo.value.attachedScenarioSig || route.query.scenarioSig;
  if (!effectiveScenarioSig) {
    loading.value = false;
    message.error('缺少想定标识，无法加载想定数据');
    return;
  }

  loading.value = true;
  loadingMessage.value = '加载想定数据中...';
  
  try {
    const res = await getInstanceBySId({
      key: effectiveScenarioSig,
      campSig: store.getters.getUserCheckCampSig.campSig
    });
    
    if (res.code === 200 && res.data) {
      // 构建实例列表
      instances.value = res.data.map(instance => ({
        id: instance.agentId,
        name: instance.agentName
      }));
      
      if (instances.value.length > 0) {
        selectedInstance.value = instances.value[0].id;
        await loadInstanceData();
      } else {
        message.warning('无实例数据！');
      }
    } else {
      message.warning('实例数据为空！');
    }
  } catch (error) {
    console.error('加载想定数据出错：', error);
    message.error('加载想定数据出错！');
  } finally {
    loading.value = false;
  }
};

// 加载实例数据
const loadInstanceData = async () => {
  if (!selectedInstance.value) return;
  
  loading.value = true;
  loadingMessage.value = '加载实例数据中...';
  
  try {
    const res = await getPatternByAgentId({
      agentId: selectedInstance.value,
      simulationId: basicInfo.value.attachedScenarioSig
    });
    
    if (res.code === 200) {
      getWayPonintInputVal();
      // 处理路径数据
      const agent = res.data.patternAgents.find(a => a.agentId === selectedInstance.value);
      if (agent && agent.waypoints) {
        paths.value = [agent.waypoints];
        // selectedPath.value = 0;
      }
    } else {
      message.error('路径获取错误！');
    }
  } catch (error) {
    console.error('加载实例数据出错：', error);
    message.error('加载实例数据出错！');
  } finally {
    loading.value = false;
  }
};

// 获取实例名称
const _getInstanceName = (id) => {
  const instance = instances.value.find(i => i.id === id);
  return instance ? instance.name : '';
};

// 添加自由设计参数
const addFreeDesignParam = () => {
  freeDesignParams.value.push({
    param1: 'AgentVar',
    value: 100
  });
};

// 移除自由设计参数
const removeFreeDesignParam = (index) => {
  // 不允许删除最后一个参数
  if (freeDesignParams.value.length <= 1) {
    message.warning('自由设计至少需要保留一个参数');
    return;
  }
  freeDesignParams.value.splice(index, 1);
};

// 添加起始条件
const addStartCondition = () => {
  startConditions.value.push({
    criterionKeyword: '',
    criterionAgentId: '',
    criterionAgentLabel: '',
    criterionAgentFileters: '',
    criterionType: '',
    criterionVariables: [],
    criterionExpr: ''
  });
};

// 移除起始条件
const removeStartCondition = (index) => {
  startConditions.value.splice(index, 1);
};

// 添加终止条件
const addEndCondition = () => {
  endConditions.value.push({
    criterionKeyword: '',
    criterionAgentId: '',
    criterionAgentLabel: '',
    criterionAgentFileters: '',
    criterionType: '',
    criterionVariables: [],
    criterionExpr: ''
  });
};

// 移除终止条件
const removeEndCondition = (index) => {
  endConditions.value.splice(index, 1);
};

// 添加输入参数
const addInputParam = () => {
  inputParams.value.push({
    agentVarType: 'AgentVar',
    paramName: '',
    paramPath: '',
    active: true,
    samplingBottom: 0,
    samplingTop: 100,
    samplingDist: 'BySamplingMethod'
  });
};

// 移除输入参数
const removeInputParam = (index) => {
  inputParams.value.splice(index, 1);
};

// 添加输出参数
const addOutputParam = () => {
  outputParams.value.push({
    agentVarType: 'AgentVar',
    paramName: '',
    paramPath: '',
    active: true,
    samplingBottom: 0,
    samplingTop: 100,
    samplingDist: 'BySamplingMethod'
  });
};

// 移除输出参数
const removeOutputParam = (index) => {
  outputParams.value.splice(index, 1);
};

// 处理因子设计变更
const handleFactorDesignChange = () => {
  if (basicInfo.value.factorDesign === '均匀设计') {
    // 初始化均匀设计参数
    basicInfo.value.samplingMethod = '';
  } else if (basicInfo.value.factorDesign === '相对设计') {
    // 初始化相对设计参数
    relativeDesign.value = {
      sourceType: 'AgentVar',
      targetType: 'AgentVar',
      multiple: 1
    };
  } else if (basicInfo.value.factorDesign === '自由设计') {
    // 初始化自由设计参数
    if (freeDesignParams.value.length === 0) {
      addFreeDesignParam();
    }
  }
};

// 统一的保存函数
const saveDoEData = async (step, nextStep) => {
  // 设置加载状态
  loading.value = true;
  loadingMessage.value = `保存${step === 1 ? '基本信息' : step === 2 ? '条件配置' : '实验设计'}中...`;
  
  try {
    // 构建基础数据对象
    const saveData = {
      doeConfigSig: route.query.id,
      attachedScenarioSig: basicInfo.value.attachedScenarioSig,
      topic: basicInfo.value.topic,
      background: basicInfo.value.background,
      purpose: basicInfo.value.purpose,
      maxSample: basicInfo.value.maxSample,
      optimizationMethod: basicInfo.value.optimizationMethod,
      factorDesign: basicInfo.value.factorDesign,
      scenarioLifecycleCtrls: {
        criterions: {
          exitingCriterionsSummary: {
            criterionSummaryExpr: basicInfo.value.doeExitCriteria
          },
          enteringCriterions: startConditions.value,
          exitingCriterions: endConditions.value
        },
        sostepSig: basicInfo.value.attachedScenarioSig
      }
    };
    
    // 根据设计类型添加特定参数
    if (basicInfo.value.factorDesign === '均匀设计') {
      saveData.samplingMethod = basicInfo.value.samplingMethod;
    } else if (basicInfo.value.factorDesign === '相对设计') {
      // 将相对设计参数放入doEParams中
      saveData.doEParams = [{
        param1: relativeDesign.value.sourceType,
        param2: relativeDesign.value.targetType,
        multiple: relativeDesign.value.multiple
      }];
    } else if (basicInfo.value.factorDesign === '自由设计') {
      saveData.doEParams = freeDesignParams.value;
    }
    
    // 添加输入输出参数，不管是哪个步骤都保存
    if (selectedInstance.value) {
      // 构建输入输出参数结构
      const varSelections = [
        {
          agentId: selectedInstance.value,
          inputVarSelections: inputParams.value.map(param => ({
            active: param.active,
            agentVarType: param.agentVarType,
            paramName: param.paramName,
            paramPath: param.paramPath,
            samplingBottom: param.samplingBottom,
            samplingDist: param.samplingDist,
            samplingTop: param.samplingTop,
            varSelectionSig: param.varSelectionSig || ''
          })),
          outputVarSelections: outputParams.value.map(param => ({
            active: param.active,
            agentVarType: param.agentVarType,
            paramName: param.paramName,
            paramPath: param.paramPath,
            samplingBottom: param.samplingBottom,
            samplingDist: param.samplingDist,
            samplingTop: param.samplingTop,
            varSelectionSig: param.varSelectionSig || ''
          }))
        }
      ];
      saveData.varSelections = varSelections;
    }
    
    // 根据类型调用不同的API
    const savePromise = route.query.type === 'add' && step === 1
      ? saveDoe(saveData) 
      : updateDoe(saveData);
    
    const res = await savePromise;
    
    if (res.code === 200) {
      // 显示成功消息
      message.success(step === 1 
        ? '实验设计配置基本信息已保存，可返回实验配置列表或继续编辑' 
        : step === 2 
          ? '条件配置已保存' 
          : '保存成功！');
      
      // 如果是添加操作，更新路由参数
      if (route.query.type === 'add' && step === 1 && res.data) {
        router.replace({
          path: route.path,
          query: {
            ...route.query,
            id: res.data.doeConfigSig,
            scenarioSig: basicInfo.value.attachedScenarioSig || route.query.scenarioSig,
            step: nextStep ? String(nextStep) : route.query.step,
            type: 'edit'
          }
        });
      }
      
      // 延迟关闭加载状态并进入下一步
      setTimeout(() => {
        loading.value = false;
        if (nextStep) {
          currentStep.value = nextStep;
        }
      }, 500);
      
      return true;
    } else {
      loading.value = false;
      message.error(res.message || '保存失败，请重试');
      return false;
    }
  } catch (error) {
    loading.value = false;
    message.error('保存出错：' + error.message);
    return false;
  }
};

// 保存基本信息并进入下一步
const saveBasicInfo = async () => {
  // 表单验证
  if (!basicInfo.value.attachedScenarioSig || 
      !basicInfo.value.maxSample || 
      !basicInfo.value.topic || 
      !basicInfo.value.background || 
      !basicInfo.value.purpose || 
      basicInfo.value.optimizationMethod === '' || 
      !basicInfo.value.factorDesign) {
    message.error('请填写所有必填字段');
    return;
  }
  
  // 根据设计类型验证相应字段
  if (basicInfo.value.factorDesign === '均匀设计' && !basicInfo.value.samplingMethod) {
    message.error('请选择实验采样方法');
    return;
  }
  
  // 验证自由设计参数
  if (basicInfo.value.factorDesign === '自由设计' && freeDesignParams.value.length === 0) {
    message.error('自由设计至少需要添加一个参数');
    return;
  }
  
  // 调用统一保存函数
  await saveDoEData(1, 2);
};

// 保存条件配置并继续
const saveConditionsAndContinue = async () => {
  // 验证起始条件字段
  if (startConditions.value.length > 0) {
    for (let i = 0; i < startConditions.value.length; i++) {
      const condition = startConditions.value[i];
      if (!condition.criterionKeyword || !condition.criterionAgentId || !condition.criterionType || !condition.criterionExpr) {
        message.error(`起始条件${i + 1}的所有字段必须填写`);
        return;
      }
    }
  }
  
  // 验证终止条件字段
  if (endConditions.value.length > 0) {
    for (let i = 0; i < endConditions.value.length; i++) {
      const condition = endConditions.value[i];
      if (!condition.criterionKeyword || !condition.criterionAgentId || !condition.criterionType || !condition.criterionExpr) {
        message.error(`终止条件${i + 1}的所有字段必须填写`);
        return;
      }
    }
  }
  
  // 调用统一保存函数
  await saveDoEData(2, 3);
};

// 保存实验设计
const saveExperimentDesign = async () => {
  // 验证起始条件字段
  if (startConditions.value.length > 0) {
    for (let i = 0; i < startConditions.value.length; i++) {
      const condition = startConditions.value[i];
      if (!condition.criterionKeyword || !condition.criterionAgentId || !condition.criterionType || !condition.criterionExpr || !condition.criterionVariables || condition.criterionVariables.length === 0) {
        message.error(`起始条件${i + 1}的所有字段必须填写`);
        return;
      }
    }
  }
  
  // 验证终止条件字段
  if (endConditions.value.length > 0) {
    for (let i = 0; i < endConditions.value.length; i++) {
      const condition = endConditions.value[i];
      if (!condition.criterionKeyword || !condition.criterionAgentId || !condition.criterionType || !condition.criterionExpr || !condition.criterionVariables || condition.criterionVariables.length === 0) {
        message.error(`终止条件${i + 1}的所有字段必须填写`);
        return;
      }
    }
  }
  
  // 验证自由设计参数
  if (basicInfo.value.factorDesign === '自由设计' && freeDesignParams.value.length === 0) {
    message.error('自由设计至少需要添加一个参数');
    return;
  }
  
  // 验证是否选择了实例
  if (!selectedInstance.value) {
    message.error('请选择实例');
    return;
  }
  
  // 调用统一保存函数
  await saveDoEData(3, 4);
};

// 返回上一步
const goBackStep = () => {
  if (currentStep.value > 1) {
    currentStep.value--;
  }
};

// 返回函数
const goBack = () => {
  if (currentStep.value > 1) {
    currentStep.value--;
  } else {
    emit('goBack');
  }
};

// 返回实验列表
const goToExperimentList = () => {
  router.push('/DoEList')
};

// 启动实验
const startExperiment = () => {
  loading.value = true;
  loadingMessage.value = '启动实验中...';
  
  setTimeout(() => {
    loading.value = false;
    message.success('实验已成功启动！');
    emit('goBack');
  }, 1000);
};

// 监听DoeRecord变化
watch(() => route.query.id, async (newValue) => {
  if (newValue) {
    {
      const step = Number(route.query.step);
      if (Number.isFinite(step) && step >= 1 && step <= 4) {
        currentStep.value = step;
      }
    }
    await loadDoeData(newValue);
    await loadScenarioList(route.query.scenarioSig || basicInfo.value.attachedScenarioSig);
  }
}, { deep: true });
</script>

<style>
.DoeEditDetials .ant-select:not(.ant-select-customize-input) .ant-select-selector{
  background: none;
  border: solid 1px rgba(0, 0, 0, 0.5);

}
.DoeEditDetials .ant-select {
  color: #000 !important;
}
.DoeEditDetials .anticon{
  color: #999;
}
</style>
