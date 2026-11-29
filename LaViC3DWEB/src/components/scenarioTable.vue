<template>
  <!-- 想定列表 -->
  <div
    style="height: 100vh; overflow-y: auto"
    class="flex w-full scenaTable bg-base-100 scenarioTable px-8"
  >
    <!-- 主要内容区域 -->
    <main class="main-content w-full">
      <!-- 标题 -->
      <div class="mt-4 mb-6">
        <!-- <h1 class="text-2xl font-bold daisy-text-base-content">我的想定</h1> -->
      </div>
      <!-- 筛选区域 -->
      <div class="mb-6 daisy-bg-base-100 p-6 rounded-lg shadow-sm daisy-border">
        <div class="flex flex-row items-end justify-between">
          <div class="flex flex-wrap gap-4 items-end">
            <div class="w-72">
              <label
                for="creator-filter"
                class="block font-medium daisy-text-base-content"
                >创建人</label
              >
              <div class="pt-2">
                <select
                  id="creator-filter"
                  v-model="filterValue.createdBy"
                  @change="getInstanceTable"
                  class="daisy-select"
                >
                  <option
                    v-for="item in filterUserData"
                    :key="item.value"
                    :value="item.value"
                  >
                    {{ item.text }}
                  </option>
                </select>
              </div>
            </div>
            <div class="w-72">
              <label
                for="status-filter"
                class="block font-medium daisy-text-base-content"
                >启动状态</label
              >
              <div class="pt-2">
                <select
                  id="status-filter"
                  v-model="filterValue.simulationStatus"
                  @change="getInstanceTable"
                  class="daisy-select"
                >
                  <option value="">全部</option>
                  <option value="Unstart">未启动</option>
                  <option value="Running">运行中</option>
                  <option value="Stopping">停止中</option>
                  <option value="Starting">启动中</option>
                  <option value="Paused">已暂停</option>
                </select>
              </div>
            </div>
            <div class="min-w-[240px]">
              <label
                for="search"
                class="block font-medium daisy-text-base-content"
                >搜索</label
              >
              <div class="relative pt-2">
                <span class="absolute inset-y-0 left-0 flex items-center pl-3">
                  <i class="fas fa-search daisy-text-neutral-content"></i>
                </span>
                <input
                  type="text"
                  placeholder="搜索想定名称"
                  v-model="filterValue.simulationName"
                  @input="onSearchInput"
                  class="daisy-input daisy-input-bordered"
                />
              </div>
            </div>
          </div>
          <div class="flex gap-2">
            <button
              @click="showImportModal = true"
              class="daisy-btn daisy-btn-outline"
            >
              <i class="fas fa-file-import"></i> 导入想定
            </button>
            <button
              @click="openScenarioModal()"
              class="daisy-btn daisy-btn-primary"
            >
              <i class="fas fa-plus"></i> 新增想定
            </button>
            <button
              @click="showScenarioAddFromTemplateDialog"
              class="daisy-btn daisy-btn-primary"
            >
              <i class="fas fa-plus"></i> 在模板中新增
            </button>
          </div>
        </div>
      </div>

      <!-- 想定卡片列表 -->
      <div v-if="isLoading">
        <!-- Loading 指示器 -->
        <div class="flex flex-col items-center justify-center py-12 mb-6">
          <span
            class="daisy-loading daisy-loading-spinner daisy-loading-xl daisy-text-primary mb-4"
          ></span>
          <p class="text-lg font-medium text-gray-600 gaea-dark:text-gray-300">
            正在加载想定数据...
          </p>
        </div>

        <!-- 骨架屏卡片 -->
        <div class="grid gap-6 mb-6" :class="gridCols">
          <div
            v-for="n in pageSize"
            :key="`loading-${n}`"
            class="daisy-card daisy-card-compact daisy-bg-base-100 shadow-md w-full max-w-sm daisy-border opacity-60"
          >
            <!-- 图片骨架 -->
            <figure class="relative">
              <div class="skeleton w-full h-48"></div>
              <div class="absolute top-2 right-2">
                <div class="skeleton w-16 h-6 rounded-full"></div>
              </div>
            </figure>

            <!-- 内容骨架 -->
            <div class="daisy-card-body p-4 pt-2">
              <div class="flex justify-between items-center mb-2">
                <div class="skeleton h-6 w-3/4"></div>
              </div>

              <div class="space-y-2 mt-2">
                <div class="skeleton h-4 w-full"></div>
                <div class="skeleton h-4 w-5/6"></div>
                <div class="skeleton h-4 w-4/5"></div>
                <div class="skeleton h-4 w-3/4"></div>
              </div>

              <!-- 按钮骨架 -->
              <div class="mt-4 flex flex-wrap gap-1">
                <div class="skeleton w-8 h-8 rounded"></div>
                <div class="skeleton w-8 h-8 rounded"></div>
                <div class="skeleton w-8 h-8 rounded"></div>
                <div class="skeleton w-8 h-8 rounded"></div>
                <div class="skeleton w-8 h-8 rounded"></div>
              </div>
            </div>
          </div>
        </div>
      </div>

      <!-- 无数据显示 -->
      <div
        v-else-if="!isLoading && tableData.length === 0"
        class="flex justify-center items-center py-12"
      >
        <div class="text-center">
          <i class="fas fa-database text-4xl mb-4 opacity-30"></i>
          <p class="text-lg opacity-50">暂无想定数据</p>
        </div>
      </div>

      <!-- 正常显示的想定卡片列表 -->
      <div
        v-else-if="!isLoading && tableData.length > 0"
        class="grid gap-6 mb-6"
        :class="gridCols"
      >
        <div
          v-for="(scenario, index) in tableData"
          :key="index"
          class="daisy-card daisy-card-compact shadow-md hover:shadow-xl transition-shadow duration-300 w-full max-w-sm"
        >
          <!-- 想定预览图 -->
          <figure class="relative">
            <img
              :src="
                scenario.iconUrl ||
                '/img/sim.jpg'
              "
              alt="想定预览"
              class="w-full h-48 object-cover"
            />
            <div class="absolute top-2 right-2">
              <span
                class="text-xs font-medium daisy-badge daisy-badge-soft"
                :class="{
                  ' daisy-badge-warning ':
                    scenario.simulationStatus === 'Unstart',
                  ' daisy-badge-success ':
                    scenario.simulationStatus === 'Running',
                  ' daisy-badge-error ':
                    scenario.simulationStatus === 'Stopping',
                  ' daisy-badge-neutral':
                    scenario.simulationStatus === 'Starting',
                  ' daisy-badge-warning':
                    scenario.simulationStatus === 'Paused',
                }"
              >
                <span v-if="scenario.simulationStatus === 'Unstart'"
                  >未启动</span
                >
                <span v-else-if="scenario.simulationStatus === 'Running'"
                  >运行中</span
                >
                <span v-else-if="scenario.simulationStatus === 'Stopping'"
                  >停止中</span
                >
                <span v-else-if="scenario.simulationStatus === 'Starting'"
                  >启动中</span
                >
                <span v-else-if="scenario.simulationStatus === 'Paused'"
                  >已暂停</span
                >
                <span v-else-if="scenario.simulationStatus === 'Finished'"
                  >已完成</span
                >
                <span v-else>未启动</span>
              </span>
            </div>
          </figure>

          <!-- 想定信息 -->
          <div class="daisy-card-body p-4 pt-2">
            <div class="flex justify-between items-center">
              <!-- 设置想定名称超出显示... -->
              <div
                class="text-lg font-medium"
                style="
                  overflow: hidden;
                  text-overflow: ellipsis;
                  white-space: nowrap;
                "
                :title="scenario.simulationName"
              >
                {{ scenario.simulationName }}
              </div>
              <!-- <input type="radio" :id="'scenario-' + index" name="selectedScenario" :checked="tableSelectedKey === scenario.simulationSig" :value="scenario.simulationSig" @change="handleRowSelectionChange(scenario.simulationSig)" class="daisy-radio daisy-radio-sm daisy-radio-primary"> -->
            </div>

            <div class="space-y-2 text-gray-500">
              <div class="flex items-center text-sm daisy-text-neutral-content">
                <i class="fas fa-user mr-2"></i>
                <span>创建人：{{ scenario.audit.createdBy }}</span>
              </div>
              <div class="flex items-center text-sm daisy-text-neutral-content">
                <i class="fas fa-play-circle mr-2"></i>
                <span>启动人：{{ scenario.audit.startBy }}</span>
              </div>
              <div class="flex items-center text-sm daisy-text-neutral-content">
                <i class="fas fa-clock mr-2"></i>
                <span>启动时间：{{ scenario.audit.startTime }}</span>
              </div>
              <div class="flex items-center text-sm daisy-text-neutral-content">
                <i class="fas fa-tag mr-2"></i>
                <span>启动类型：{{ scenario.simulationRunType }}</span>
              </div>
            </div>
            <!-- 操作按钮 -->
            <div class="daisy-card-actions mt-4 flex flex-wrap gap-1">
              <div class="daisy-tooltip" data-tip="进入态势页">
                <button
                  @click="handleRowSelectionChange(scenario, 'run')"
                  class="daisy-btn daisy-btn-sm daisy-btn-primary"
                >
                  <i class="fas fa-sign-in-alt"></i>
                </button>
              </div>
              <!-- <div class="daisy-tooltip" data-tip="详情">
                                <button @click="viewScenarioDetail(scenario)" class="daisy-btn daisy-btn-sm daisy-btn daisy-btn-outline">
                                    <i class="fas fa-eye"></i>
                                </button>
                            </div> -->
              <div class="daisy-tooltip" data-tip="修改">
                <button
                  @click="handleRowSelectionChange(scenario, 'edit')"
                  :disabled="
                    scenario.audit
                      ? scenario.audit.createdById != sessionUserId
                      : false
                  "
                  class="daisy-btn daisy-btn-sm daisy-btn daisy-btn-outline"
                >
                  <i class="fas fa-edit"></i>
                </button>
              </div>
              <div class="daisy-tooltip" data-tip="复制">
                <button
                  @click="copySimlationBySig(scenario)"
                  :disabled="scenario.simulationStatus !== 'Unstart'"
                  class="daisy-btn daisy-btn-sm daisy-btn daisy-btn-outline"
                >
                  <i class="fas fa-copy"></i>
                </button>
              </div>
              <div class="daisy-tooltip" data-tip="导出">
                <button
                  @click="downloadSimlationSig(scenario)"
                  :disabled="
                    (scenario.audit
                      ? scenario.audit.createdById != sessionUserId
                      : false) || scenario.simulationStatus !== 'Unstart'
                  "
                  class="daisy-btn daisy-btn-sm daisy-btn daisy-btn-outline"
                >
                  <i class="fas fa-file-export"></i>
                </button>
              </div>
              <div class="daisy-tooltip" data-tip="删除">
                <button
                  @click="deleteScenario(scenario)"
                  :disabled="
                    scenario.audit
                      ? scenario.audit.createdById != sessionUserId
                      : false
                  "
                  class="daisy-btn daisy-btn-sm daisy-btn-error daisy-btn-outline"
                >
                  <i class="fas fa-trash"></i>
                </button>
              </div>
            </div>
          </div>
        </div>
      </div>

      <!-- 分页 -->
      <DataPagination
        v-model:current="currentPage"
        v-model:pageSize="pageSize"
        :total="total"
        :pageSizeOptions="[10, 20, 50]"
        @change="changePage"
      />
    </main>

    <!-- 详情对话框 -->
    <div v-if="showDetailModal" class="daisy-modal daisy-modal-open">
      <div class="daisy-modal-box max-w-4xl daisy-bg-base-100">
        <h3 class="text-lg font-medium text-gray-900 gaea-dark:text-white mb-4">
          {{ "想定详情：" + detailScenario.simulationName }}
        </h3>

        <!-- 标签切换 -->
        <div role="tablist" class="daisy-tabs daisy-tabs-lift mb-4">
          <input
            type="radio"
            name="my_tabs_6"
            @click="detailTab = 'basic'"
            class="daisy-tab"
            :class="{ 'daisy-tab-active': detailTab === 'basic' }"
            aria-label="基本信息"
          />
          <input
            type="radio"
            name="my_tabs_6"
            @click="detailTab = 'runStyle'"
            class="daisy-tab"
            :class="{ 'daisy-tab-active': detailTab === 'runStyle' }"
            aria-label="实例样式"
          />
          <input
            type="radio"
            name="my_tabs_6"
            @click="detailTab = 'formation'"
            class="daisy-tab"
            :class="{ 'daisy-tab-active': detailTab === 'formation' }"
            aria-label="编队数据"
          />
        </div>

        <!-- 基本信息 -->
        <div v-if="detailTab === 'basic'" class="py-4 space-y-4">
          <div class="grid grid-cols-1 md:grid-cols-2 gap-4">
            <div>
              <h4
                class="text-sm font-medium text-gray-500 gaea-dark:text-gray-400"
              >
                想定ID
              </h4>
              <p class="mt-1 text-sm text-gray-900 gaea-dark:text-gray-200">
                {{ detailScenario.simulationSig }}
              </p>
            </div>
            <div>
              <h4
                class="text-sm font-medium text-gray-500 gaea-dark:text-gray-400"
              >
                创建人
              </h4>
              <p class="mt-1 text-sm text-gray-900 gaea-dark:text-gray-200">
                {{ detailScenario.audit.createdBy }}
              </p>
            </div>
            <div>
              <h4
                class="text-sm font-medium text-gray-500 gaea-dark:text-gray-400"
              >
                启动人
              </h4>
              <p class="mt-1 text-sm text-gray-900 gaea-dark:text-gray-200">
                {{ detailScenario.audit.startBy }}
              </p>
            </div>
            <div>
              <h4
                class="text-sm font-medium text-gray-500 gaea-dark:text-gray-400"
              >
                启动时间
              </h4>
              <p class="mt-1 text-sm text-gray-900 gaea-dark:text-gray-200">
                {{ detailScenario.audit.startTime }}
              </p>
            </div>
            <div>
              <h4
                class="text-sm font-medium text-gray-500 gaea-dark:text-gray-400"
              >
                想定启动状态
              </h4>
              <p class="mt-1 text-sm text-gray-900 gaea-dark:text-gray-200">
                <span
                  v-if="detailScenario.simulationStatus === 'Unstart'"
                  class="daisy-badge daisy-badge-primary daisy-badge-soft"
                  >未启动</span
                >
                <span
                  v-else-if="detailScenario.simulationStatus === 'Running'"
                  class="daisy-badge daisy-badge-success daisy-badge-soft"
                  >运行中</span
                >
                <span
                  v-else-if="detailScenario.simulationStatus === 'Stopping'"
                  class="daisy-badge daisy-badge-warning daisy-badge-soft"
                  >停止中</span
                >
                <span
                  v-else-if="detailScenario.simulationStatus === 'Paused'"
                  class="daisy-badge daisy-badge-warning daisy-badge-soft"
                  >已暂停</span
                >
                <span
                  v-else
                  class="daisy-badge daisy-badge-error daisy-badge-soft"
                  >未启动</span
                >
              </p>
            </div>
            <div>
              <h4
                class="text-sm font-medium text-gray-500 gaea-dark:text-gray-400"
              >
                启动类型
              </h4>
              <p class="mt-1 text-sm text-gray-900 gaea-dark:text-gray-200">
                {{ detailScenario.simulationRunType }}
              </p>
            </div>
            <div>
              <h4
                class="text-sm font-medium text-gray-500 gaea-dark:text-gray-400"
              >
                创建时间
              </h4>
              <p class="mt-1 text-sm text-gray-900 gaea-dark:text-gray-200">
                {{ detailScenario.audit.createdOn }}
              </p>
            </div>
          </div>
          <div>
            <h4
              class="text-sm font-medium text-gray-500 gaea-dark:text-gray-400"
            >
              想定说明
            </h4>
            <p class="mt-1 text-sm text-gray-900 gaea-dark:text-gray-200">
              {{ detailScenario.simulationNote }}
            </p>
          </div>
          <div>
            <h4
              class="text-sm font-medium text-gray-500 gaea-dark:text-gray-400"
            >
              预览
            </h4>
            <img
              :src="detailScenario.image"
              alt="想定预览"
              class="mt-2 w-full h-64 object-cover rounded-lg"
            />
          </div>
        </div>

        <!-- 运行样式 -->
        <div v-if="detailTab === 'runStyle'" class="py-4">
          <div class="flex justify-end mb-4">
            <button
              @click="showAddRunStyleModal = true"
              class="daisy-btn daisy-btn-sm bg-blue-600 hover:bg-blue-700 border-none text-white"
            >
              <i class="fas fa-plus mr-2"></i> 添加实例
            </button>
          </div>
          <div
            v-if="
              detailScenario.runningPatternInstance &&
              detailScenario.runningPatternInstance.length > 0
            "
          >
            <div
              v-for="(style, index) in detailScenario.runningPatternInstance"
              :key="index"
              class="daisy-collapse bg-base-100 border-base-300 border my-4"
            >
              <input type="checkbox" />
              <div
                class="daisy-collapse-title font-semibold flex justify-between items-center"
              >
                {{ style.agentName }}
                <div style="position: relative; z-index: 999" @click.stop>
                  <button
                    @click="editRunStyle(style)"
                    class="daisy-btn daisy-btn-sm"
                  >
                    修改
                  </button>
                </div>
              </div>
              <div class="daisy-collapse-content text-sm">
                <div
                  v-for="(item, index) in style.children"
                  class="my-4"
                  :key="index"
                >
                  <div class="flex justify-between items-center">
                    <span>{{ item.agentName }}</span>
                    <div class="flex gap-2">
                      <button
                        @click="editRunStyle(item)"
                        class="daisy-btn daisy-btn-sm mr-8"
                      >
                        修改
                      </button>
                    </div>
                  </div>
                </div>
              </div>
            </div>
          </div>

          <!-- <div v-if="detailScenario.runningPatternInstance && detailScenario.runningPatternInstance.length > 0" class="space-y-4">
                        <div v-for="(style, index) in detailScenario.runningPatternInstance" :key="index" class="daisy-card gaea-dark:bg-gray-800 shadow-sm border border-gray-200 gaea-dark:border-gray-700">
                            <div class="daisy-card-body p-4">
                                <div class="flex items-center justify-between">
                                    <div class="flex items-center">
                                        <div class="ml-4">
                                            <div class="text-sm font-medium text-gray-900 gaea-dark:text-white">{{ style.agentName }}</div>
                                        </div>
                                    </div>
                                    <div class="flex space-x-2">
                                        <button @click="editRunStyle(style)" class="daisy-btn daisy-btn-sm bg-blue-50 gaea-dark:bg-blue-900 hover:bg-blue-100 gaea-dark:hover:bg-blue-800 border-blue-200 gaea-dark:border-blue-700 text-blue-700 gaea-dark:text-blue-300">
                                            修改
                                        </button>
                                        <button @click="validateRunStyle(style)" class="daisy-btn daisy-btn-sm bg-amber-50 gaea-dark:bg-amber-900 hover:bg-amber-100 gaea-dark:hover:bg-amber-800 border-amber-200 gaea-dark:border-amber-700 text-amber-700 gaea-dark:text-amber-300">
                                            验证
                                        </button>
                                    </div>
                                </div>
                                <div class="mt-4 grid grid-cols-1 sm:grid-cols-2 md:grid-cols-3 gap-4">
                                    <div v-for="(param, pIndex) in style.params" :key="pIndex" class="text-sm">
                                        <span class="text-gray-500 gaea-dark:text-gray-400">{{ param.agentName }}: </span>
                                        <span class="text-gray-900 gaea-dark:text-gray-200">{{ param.agentKey }}</span>
                                    </div>
                                </div>
                            </div>
                        </div>
                    </div> -->
          <div v-else class="text-center py-12">
            <i
              class="fas fa-info-circle text-gray-400 gaea-dark:text-gray-500 text-4xl mb-4"
            ></i>
            <p class="text-gray-500 gaea-dark:text-gray-400">
              暂无运行样式数据
            </p>
          </div>
        </div>

        <!-- 编队数据 -->
        <div v-if="detailTab === 'formation'" class="py-4">
          <div
            v-if="
              detailScenario.formations && detailScenario.formations.length > 0
            "
            class="space-y-4"
          >
            <div
              v-for="(formation, index) in detailScenario.formations"
              :key="index"
              class="daisy-card bg-white gaea-dark:bg-gray-800 shadow-sm border border-gray-200 gaea-dark:border-gray-700"
            >
              <div class="daisy-card-body p-4">
                <div class="flex items-center justify-between">
                  <div class="flex items-center">
                    <div
                      class="flex-shrink-0 h-10 w-10 bg-blue-100 gaea-dark:bg-blue-900 rounded-full flex items-center justify-center"
                    >
                      <i
                        class="fas fa-plane text-blue-600 gaea-dark:text-blue-400"
                      ></i>
                    </div>
                    <div class="ml-4">
                      <div
                        class="text-sm font-medium text-gray-900 gaea-dark:text-white"
                      >
                        {{ formation.name }}
                      </div>
                      <div
                        class="text-sm text-gray-500 gaea-dark:text-gray-400"
                      >
                        单位数量: {{ formation.units }}
                      </div>
                    </div>
                  </div>
                </div>

                <!-- 编队数据 -->
                <div class="mt-4 grid grid-cols-1 sm:grid-cols-2 gap-4">
                  <div class="text-sm">
                    <span class="text-gray-500 gaea-dark:text-gray-400"
                      >类型:
                    </span>
                    <span class="text-gray-900 gaea-dark:text-gray-200">{{
                      formation.type
                    }}</span>
                  </div>
                  <div class="text-sm">
                    <span class="text-gray-500 gaea-dark:text-gray-400"
                      >状态:
                    </span>
                    <span class="text-gray-900 gaea-dark:text-gray-200">{{
                      formation.status
                    }}</span>
                  </div>
                </div>
              </div>
            </div>
          </div>
          <div v-else class="text-center py-12">
            <i
              class="fas fa-info-circle text-gray-400 gaea-dark:text-gray-500 text-4xl mb-4"
            ></i>
            <p class="text-gray-500 gaea-dark:text-gray-400">暂无编队数据</p>
          </div>
        </div>

        <div class="daisy-modal-action">
          <button
            @click="showDetailModal = false"
            class="daisy-btn daisy-btn-sm bg-white gaea-dark:bg-gray-800 border-gray-300 gaea-dark:border-gray-600 text-gray-700 gaea-dark:text-gray-300 hover:bg-gray-50 gaea-dark:hover:bg-gray-700"
          >
            关闭
          </button>
        </div>
      </div>
    </div>

    <!-- 新增/编辑想定对话框 -->
    <div v-if="scenarioModal" class="daisy-modal daisy-modal-open">
      <div class="daisy-modal-box max-w-4xl daisy-bg-base-100">
        <h3 class="text-lg font-medium daisy-text-base-content mb-4">
          {{ isEditMode ? "编辑想定" : "新增想定" }}
        </h3>

        <!-- 标签切换 -->
        <div class="daisy-tabs daisy-tabs-lift mb-4">
          <input
            type="radio"
            name="my_tabs_7"
            @click="editTabs = 'basic'"
            class="daisy-tab"
            :class="{ 'daisy-tab-active': editTabs === 'basic' }"
            aria-label="基本信息"
          />
          <input
            type="radio"
            name="my_tabs_7"
            @click="editTabs = 'exit'"
            class="daisy-tab"
            :class="{ 'daisy-tab-active': editTabs === 'exit' }"
            aria-label="退出判据"
          />
          <input
            type="radio"
            name="my_tabs_7"
            @click="editTabs = 'start'"
            class="daisy-tab"
            :class="{ 'daisy-tab-active': editTabs === 'start' }"
            aria-label="起始条件"
          />
          <input
            type="radio"
            name="my_tabs_7"
            @click="editTabs = 'end'"
            class="daisy-tab"
            :class="{ 'daisy-tab-active': editTabs === 'end' }"
            aria-label="终止条件"
          />
        </div>
        <!-- 基本信息 -->
        <div v-if="editTabs === 'basic'" class="py-4 space-y-4">
          <div class="daisy-form-control">
            <label class="daisy-label">
              <span class="daisy-label-text">想定名称</span>
              <span class="daisy-label-text-alt text-error">*</span>
            </label>
            <input
              type="text"
              v-model="scenarioForm.simulationName"
              @input="() => (formErrors.simulationName = false)"
              class="daisy-input daisy-input-bordered w-full"
              :class="{ 'daisy-input-error': formErrors.simulationName }"
              placeholder="请输入想定名称"
            />
            <label v-if="formErrors.simulationName" class="daisy-label">
              <span class="daisy-label-text-alt text-error"
                >请输入想定名称</span
              >
            </label>
          </div>

          <div class="daisy-form-control">
            <label class="daisy-label">
              <span class="daisy-label-text">想定国际化名称</span>
              <span class="daisy-label-text-alt text-error">*</span>
            </label>
            <input
              type="text"
              v-model="scenarioForm.simulationNameI18n"
              @input="() => (formErrors.simulationNameI18n = false)"
              class="daisy-input daisy-input-bordered w-full"
              :class="{ 'daisy-input-error': formErrors.simulationNameI18n }"
              placeholder="请输入想定国际化名称"
            />
            <label v-if="formErrors.simulationNameI18n" class="daisy-label">
              <span class="daisy-label-text-alt text-error"
                >请输入想定国际化名称</span
              >
            </label>
          </div>

          <div class="daisy-form-control">
            <label class="daisy-label">
              <span class="daisy-label-text">想定描述</span>
              <span class="daisy-label-text-alt text-error">*</span>
            </label>
            <textarea
              v-model="scenarioForm.simulationNote"
              @input="() => (formErrors.simulationNote = false)"
              class="daisy-textarea daisy-textarea-bordered w-full"
              :class="{ 'daisy-textarea-error': formErrors.simulationNote }"
              placeholder="请输入想定描述"
              rows="3"
            ></textarea>
            <label v-if="formErrors.simulationNote" class="daisy-label">
              <span class="daisy-label-text-alt text-error"
                >请输入想定描述</span
              >
            </label>
          </div>

          <div class="daisy-form-control">
            <label class="daisy-label">
              <span class="daisy-label-text">评估体系</span>
            </label>
            <a-style-provider hash-priority="high">
              <a-select
                v-model:value="scenarioForm.evalSysPlanSigs"
                style="height: 100%; border: none"
                class="daisy-select w-full"
                mode="multiple"
                placeholder="请选择评估体系"
              >
                <a-select-option
                  v-for="item in evalSysList"
                  :key="item.evalSysPlanSig"
                  :value="item.evalSysPlanSig"
                  >{{ item.evalSysPlanNameI18n }}</a-select-option
                >
              </a-select>
            </a-style-provider>
          </div>
          <div class="daisy-form-control">
            <label class="daisy-label">
              <span class="daisy-label-text">想定预览图</span>
            </label>
            <div class="daisy-form-control pb-4">
              <a-upload
                v-model:file-list="fileList"
                list-type="picture-card"
                accept="image/*"
                :remove="handleRemove"
                :max-count="1"
                :customRequest="handleUploadPreview"
                :showUploadList="{
                  showPreviewIcon: false,
                  showRemoveIcon: true,
                }"
              >
                <div v-if="fileList.length < 1">
                  <plus-outlined />
                  <div style="margin-top: 8px">上传</div>
                </div>
              </a-upload>
            </div>
          </div>
        </div>
        <!-- 退出判据 -->
        <div v-if="editTabs === 'exit'" class="py-4 space-y-4">
          <div class="daisy-form-control mb-4">
            <label class="daisy-label">
              <span class="daisy-label-text"
                >想定退出判据列表结果汇总表达式</span
              >
            </label>
            <textarea
              v-model="exitingCriterionsSummary.criterionSummaryExpr"
              class="daisy-textarea daisy-textarea-bordered w-full"
              rows="6"
            ></textarea>
          </div>
        </div>

        <!-- 起始条件 -->
        <div v-if="editTabs === 'start'" class="py-4 space-y-4">
          <startScemarioConfig
            :showScenario="showScenarioSig"
          ></startScemarioConfig>
        </div>

        <!-- 终止条件 -->
        <div v-if="editTabs === 'end'" class="py-4 space-y-4">
          <endScemarioConfig
            :showScenario="showScenarioSig"
          ></endScemarioConfig>
        </div>

        <div class="daisy-modal-action">
          <button
            @click="submitScenarioForm"
            class="daisy-btn daisy-btn-primary daisy-btn-sm"
            :class="{ 'daisy-btn-disabled daisy-loading': submitLoading }"
          >
            保存
          </button>
          <button
            @click="closeScenarioModal"
            class="daisy-btn daisy-btn-ghost daisy-btn-sm"
          >
            取消
          </button>
        </div>
      </div>
      <div class="daisy-modal-backdrop" @click="closeScenarioModal"></div>
    </div>

    <!-- 导入想定对话框 -->
    <div v-if="showImportModal" class="daisy-modal daisy-modal-open">
      <div class="daisy-modal-box max-w-lg bg-white gaea-dark:bg-gray-800">
        <h3 class="font-medium text-lg text-gray-900 gaea-dark:text-white mb-4">
          导入想定
        </h3>
        <div class="space-y-4">
          <div class="daisy-form-control">
            <input
              type="file"
              @change="handleFileChange"
              accept=".zip"
              class="daisy-file-input daisy-file-input-bordered w-full"
            />
            <div class="mt-2 text-xs text-gray-500 gaea-dark:text-gray-400">
              只支持 .zip 格式文件
            </div>
          </div>
        </div>
        <div class="daisy-modal-action">
          <button
            @click="handleImportFile"
            :disabled="!selectedFile || uploadLoding"
            class="daisy-btn daisy-btn-sm daisy-btn-primary"
            :class="{ 'daisy-loading': uploadLoding }"
          >
            导入
          </button>
          <button
            @click="showImportModal = false"
            class="daisy-btn daisy-btn-sm daisy-btn-ghost"
          >
            取消
          </button>
        </div>
      </div>
    </div>

    <!-- 添加导出想定对话框 -->
    <div v-if="downloadScenario" class="daisy-modal daisy-modal-open">
      <div class="daisy-modal-box max-w-md bg-white gaea-dark:bg-gray-800">
        <h3 class="font-medium text-lg text-gray-900 gaea-dark:text-white mb-4">
          导出想定
        </h3>
        <div class="space-y-4">
          <div class="daisy-form-control">
            <label class="daisy-label">
              <span
                class="daisy-label-text text-gray-700 gaea-dark:text-gray-300"
                >导出方式</span
              >
            </label>
            <select
              v-model="exportFormState.simulationSigType"
              class="daisy-select daisy-select-bordered w-full"
            >
              <option value="json">json</option>
              <option value="xml">xml</option>
              <option value="txt">txt</option>
            </select>
          </div>
        </div>
        <div class="daisy-modal-action">
          <button
            @click="exportOk()"
            class="daisy-btn daisy-btn-sm daisy-btn-primary"
            :class="{ 'daisy-btn-disabled daisy-loading': exportLoading }"
          >
            确定
          </button>
          <button
            @click="downloadScenario = false"
            class="daisy-btn daisy-btn-sm daisy-btn-ghost"
          >
            取消
          </button>
        </div>
      </div>
      <div class="daisy-modal-backdrop" @click="downloadScenario = false"></div>
    </div>

    <!-- 删除确认对话框 -->
    <dialog id="delete_scenario_modal" class="daisy-modal">
      <div class="daisy-modal-box">
        <h3 class="text-lg font-bold">确认删除</h3>
        <p class="py-4">您确定要删除该想定吗？此操作不可撤销。</p>
        <div class="daisy-modal-action">
          <form method="dialog">
            <button
              class="daisy-btn daisy-btn-sm daisy-btn-outline mr-2"
              @click="hideDeleteConfirmDialog"
            >
              取消
            </button>
            <button
              class="daisy-btn daisy-btn-sm daisy-btn-error"
              @click="confirmDeleteScenario"
            >
              删除
            </button>
          </form>
        </div>
      </div>
    </dialog>
  </div>
  <!-- <ScenarioDetail v-if="scenarioVisual == 1" :selectedKeys="selectedKeys" :scenarioId="scenarioId" @closeRefreash="closeRefreash" @goBack="goBack" /> -->

  <!-- 添加运行样式模态框 -->
  <div v-if="showAddRunStyleModal" class="daisy-modal daisy-modal-open">
    <div class="daisy-modal-box max-w-lg bg-white gaea-dark:bg-gray-800">
      <h3 class="font-medium text-lg text-gray-900 gaea-dark:text-white mb-4">
        添加实例
      </h3>
      <div class="space-y-4">
        <!-- 添加筛选选项 -->
        <div class="daisy-form-control">
          <label class="daisy-label">
            <span class="daisy-label-text text-gray-700 gaea-dark:text-gray-300"
              >创建人筛选</span
            >
            <span class="text-error">*</span>
          </label>
          <div class="flex gap-4">
            <label class="daisy-label cursor-pointer">
              <input
                type="radio"
                name="createFilter"
                class="daisy-radio"
                value="1"
                v-model="createFilterValue"
                @change="handleFilterChange"
              />
              <span class="daisy-label-text ml-2">筛选自己</span>
            </label>
            <label class="daisy-label cursor-pointer">
              <input
                type="radio"
                name="createFilter"
                class="daisy-radio"
                value="2"
                v-model="createFilterValue"
                @change="handleFilterChange"
              />
              <span class="daisy-label-text ml-2">筛选所有</span>
            </label>
          </div>
        </div>

        <div class="daisy-form-control">
          <label class="daisy-label">
            <span class="daisy-label-text text-gray-700 gaea-dark:text-gray-300"
              >选择实例</span
            >
          </label>
          <select
            v-model="addInstanceAgentId"
            @change="handleChangeInstance"
            class="daisy-select daisy-select-bordered w-full"
          >
            <option value="">请选择实例</option>
            <option
              v-for="item in filteredInstanceList"
              :key="item.agentId"
              :value="item.agentId"
            >
              {{ item.agentName }}
            </option>
          </select>
        </div>
      </div>
      <div class="daisy-modal-action">
        <button @click="showAddRunStyleModal = false" class="daisy-btn">
          取消
        </button>
        <button @click="setAgent" class="daisy-btn daisy-btn-primary">
          保存
        </button>
      </div>
    </div>
    <div
      class="daisy-modal-backdrop"
      @click="showAddRunStyleModal = false"
    ></div>
  </div>

  <!-- 添加运行样式编辑弹窗 -->
  <div v-if="showEditRunStyleModal" class="daisy-modal daisy-modal-open">
    <div class="daisy-modal-box max-w-lg bg-white gaea-dark:bg-gray-800">
      <h3 class="font-medium text-lg text-gray-900 gaea-dark:text-white mb-4">
        编辑实例
      </h3>
      <div class="space-y-4">
        <div class="daisy-form-control">
          <label class="daisy-label">
            <span class="daisy-label-text text-gray-700 gaea-dark:text-gray-300"
              >步长设置</span
            >
          </label>
          <input
            type="number"
            v-model="editingRunStyle.ncycles"
            class="daisy-input daisy-input-bordered w-full"
            min="0"
          />
        </div>
        <div class="daisy-form-control">
          <label class="daisy-label">
            <span class="daisy-label-text text-gray-700 gaea-dark:text-gray-300"
              >初始速度 (m/s)</span
            >
          </label>
          <input
            type="number"
            v-model="editingRunStyle.speed0"
            class="daisy-input daisy-input-bordered w-full"
            min="0"
          />
        </div>
        <!-- 更多表单字段 -->
      </div>
      <div class="daisy-modal-action">
        <button @click="cancelEditRunStyle" class="daisy-btn daisy-btn-ghost">
          取消
        </button>
        <button @click="saveEditRunStyle" class="daisy-btn daisy-btn-primary">
          保存
        </button>
      </div>
    </div>
    <div class="daisy-modal-backdrop" @click="cancelEditRunStyle"></div>
  </div>

  <!-- 从模板新增想定弹窗 -->
  <dialog id="add_scenario_from_template_modal" class="daisy-modal">
    <div class="daisy-modal-box max-w-5xl h-[80vh] flex flex-col">
      <h3 class="text-lg font-bold">从模板新增</h3>
      <!-- <div class="mt-4 mb-6 flex items-center gap-4 shrink-0">
        <div class="daisy-form-control">
          <label class="daisy-label">
            <span class="daisy-label-text">数量</span>
          </label>
          <a-input-number v-model:value="templateScenarioAddCount" :min="1" :precision="0" />
        </div>
      </div> -->
      <div class="grid grid-cols-1 sm:grid-cols-2 lg:grid-cols-3 xl:grid-cols-4 gap-4 flex-1 overflow-y-auto pr-1 mt-2">
        <div
          v-for="sc in availableScenarioTemplates"
          :key="sc.simulationSig"
          class="daisy-card daisy-card-compact daisy-bg-base-100 shadow-md transition-all duration-200 cursor-pointer"
          :class="{'border-2 border-primary': selectedScenarioTemplateSig === sc.simulationSig}"
          @click="selectScenarioTemplate(sc)"
        >
          <figure class="relative">
            <img :src="sc.iconUrl || '/img/sim.jpg'" class="w-full h-40 object-cover" />
            <div class="absolute top-2 right-2">
              <span class="text-xs daisy-badge daisy-badge-soft whitespace-nowrap">
                {{ sc.simulationStatus === 'Running' ? '运行中' : (sc.simulationStatus === 'Unstart' ? '未启动' : (sc.simulationStatus === 'Stopping' ? '停止中' : (sc.simulationStatus === 'Starting' ? '启动中' : (sc.simulationStatus === 'Paused' ? '已暂停' : '未启动')))) }}
              </span>
            </div>
          </figure>
          <div class="p-4 daisy-card-body">
            <div class="flex justify-between items-center gap-2">
              <div class="text-sm font-medium truncate max-w-[70%]" :title="sc.simulationName">{{ sc.simulationName }}</div>
            </div>
            <div class="mt-2 text-xs text-gray-500 gaea-dark:text-gray-400 line-clamp-2" :title="sc.simulationNote">{{ sc.simulationNote || '暂无描述' }}</div>
          </div>
        </div>
      </div>
      <div class="daisy-modal-action shrink-0">
        <form method="dialog">
          <button class="daisy-btn daisy-btn-sm daisy-btn-outline mr-2" @click.prevent="hideScenarioAddFromTemplateDialog">取消</button>
          <button class="daisy-btn daisy-btn-sm daisy-btn-primary" :disabled="!selectedScenarioTemplateSig" @click.prevent="proceedScenarioFromTemplate">确认</button>
        </form>
      </div>
    </div>
  </dialog>
</template>

<script setup>
import { ref, onMounted, defineEmits, watch, computed } from "vue";
import {
  saveSysOfSysStep,
  getAllSysOfSysStep,
  findUserByTenant,
  selectSim,
  getSelectedSysOfSys,
  getAllEvalSys,
  uploadObject,
  getSimulationById,
  updateSysOfSysStep,
  deleteSimulation,
  existSimulationZip,
  inputSimulation,
  copySimulation,
  getAllInstance,
  getInstByPatternId,
  setAgentIdWithWps,
  getAgentByAgentId,
  getInstanceByAgentId,
  getAgentInstByParentId,
  getInstanceBySId,
  getAgentPatternById,
  updateAgentPattern,
} from "../utils/cesium.js";
// import Zunnzunn from "../views/PassStation/zunnzunn.vue";
import { PlusOutlined } from "@ant-design/icons-vue";
import startScemarioConfig from "./scenarioConfig/startScemarioConfig.vue";
import endScemarioConfig from "./scenarioConfig/endScemarioConfig.vue";
import { message } from "ant-design-vue";
import { useStore } from "vuex";
// import ScenarioDetail  from './scenarioManager/scenarioDetail.vue'
import deepCopy from "/public/js/deepCopy.js"; //深拷贝
import { closeWebsocket } from "../assets/js/socket";
import { useRouter } from "vue-router";
import DataPagination from "./Common/DataPagination.vue";
// import MultiSelect from './select/MultiSelect.vue';

const router = useRouter();
const scenarioVisual = ref(0);
const emit = defineEmits([
  "delSys",
  "openSimlationSig",
  "delCesium",
  "loadRunPattern",
  "scenChangeisInitUser",
]);
const store = useStore(); // 获取 Vuex store 实例
let scenarioId = ref(null);
let showScenarioSig = ref("");
let exitingCriterionsSummary = ref("");
const _searchQuery = ref("");
let sessionUserId = sessionStorage.getItem("userId");
// 添加详情相关变量
let detailScenario = ref({});
let detailTab = ref("basic");
let showDetailModal = ref(false);
let showAddRunStyleModal = ref(false); // 添加运行样式模态框状态
// 移除不再需要的变量
// let openEditModal = ref(false)
// let currentEditScenario = ref({})
// let editTabs = ref('basic')

// 新增/编辑想定弹窗状态和表单数据
let scenarioModal = ref(false);
let isEditMode = ref(false);
let submitLoading = ref(false);
let editTabs = ref("basic");
let scenarioForm = ref({
  i18nLabels: {
    transtgt: "",
    uuid: "",
  },
  runningPatterns: [],
  simulationName: "",
  simulationNameI18n: "",
  simulationNote: "",
  evalSysPlanSigs: [],
  simulationUpdateStatus: true,
});
let formErrors = ref({
  simulationName: false,
  simulationNameI18n: false,
  simulationNote: false,
});

let tableSelectedKey = ref("");

let load = ref(true);
let tableData = ref([]);
let currentPage = ref(1);
let pageSize = ref(10);
let total = ref(0);
let totalScenarios = ref(0); // 添加总记录数变量
let filterUserData = ref([]);
let showImportModal = ref(false);
// Loading状态
const isLoading = ref(false);

// 容器宽度响应式计算
const containerWidth = ref(window.innerWidth);

// 监听窗口大小变化和聊天助手宽度变化
const updateContainerWidth = () => {
  // 获取主内容区域的实际宽度
  const mainContent = document.querySelector(".main-content");
  if (mainContent) {
    containerWidth.value = mainContent.offsetWidth;
  } else {
    // 备用计算方法
    const chatAssistantElement = document.querySelector(
      ".Layout_scenarioCaseDetails"
    );
    const sidebarElement = document.querySelector(
      ".layout-container-leftSilde"
    );
    const chatAssistantWidth = chatAssistantElement
      ? chatAssistantElement.offsetWidth
      : 0;
    const sidebarWidth = sidebarElement ? sidebarElement.offsetWidth : 0;
    containerWidth.value =
      window.innerWidth - chatAssistantWidth - sidebarWidth;
  }
};

// 动态计算网格列数
const gridCols = computed(() => {
  const width = containerWidth.value;

  // 根据实际可用宽度计算列数
  if (width < 640) {
    return "grid-cols-1"; // 手机
  } else if (width < 768) {
    return "grid-cols-2"; // 小平板
  } else if (width < 1024) {
    return "grid-cols-2"; // 平板
  } else if (width < 1280) {
    return "grid-cols-3"; // 小桌面
  } else if (width < 1536) {
    return "grid-cols-4"; // 中等桌面
  } else if (width < 1920) {
    return "grid-cols-5"; // 大桌面
  } else {
    return "grid-cols-5"; // 超大桌面
  }
});

const templateScenarioAddCount = ref(1);
const selectedScenarioTemplateSig = ref("");
const availableScenarioTemplates = ref([]);

const showScenarioAddFromTemplateDialog = async () => {
  templateScenarioAddCount.value = 1;
  selectedScenarioTemplateSig.value = "";
  if (!availableScenarioTemplates.value.length) {
    const res = await getAllSysOfSysStep({ pageNum: 1, pageSize: 9999, findUserId: "", simulationTag: 1 });
    if (res.code === 200) {
      availableScenarioTemplates.value = res.data.content || [];
    }
  }
  document.getElementById("add_scenario_from_template_modal").showModal();
};

const hideScenarioAddFromTemplateDialog = () => {
  document.getElementById("add_scenario_from_template_modal").close();
};

const selectScenarioTemplate = (item) => {
  selectedScenarioTemplateSig.value = item.simulationSig;
};

const proceedScenarioFromTemplate = async () => {
  if (!selectedScenarioTemplateSig.value) {
    message.error("请选择一个模板");
    return;
  }
  hideScenarioAddFromTemplateDialog();
  let count = Math.max(1, Number(templateScenarioAddCount.value || 1));
  for (let i = 0; i < count; i++) {
    const res = await copySimulation({ simulationSig: selectedScenarioTemplateSig.value });
    if (res.code !== 200) {
      message.error(res.message || "复制失败");
      break;
    }
  }
  message.success(count === 1 ? "复制成功" : `已复制 ${count} 个想定`);
  getInstanceTable();
};

// watch(() => store.getters.getStartSimlitionStatus, () => {
//   getInstanceTable()
// })

onMounted(() => {
  // 首先尝试从 Vuex 缓存恢复状态
  const cachedData = store.getters.getScenarioTableCache;
  const cacheAge = cachedData.lastUpdateTime ? Date.now() - cachedData.lastUpdateTime : Infinity;
  const shouldForceRefresh = sessionStorage.getItem('scenarioStatusUpdated') === 'true';
  
  // 如果缓存数据存在且在5分钟内（300000ms），则使用缓存
  if (cachedData.lastUpdateTime && cacheAge < 300000 && cachedData.tableData.length > 0 && !shouldForceRefresh) {
    console.log('🔄 从缓存恢复想定表格状态');
    
    // 恢复筛选状态
    filterValue.value = {
      createdBy: cachedData.filterValue.createdBy,
      simulationStatus: cachedData.filterValue.simulationStatus,
      simulationName: cachedData.filterValue.simulationName
    };
    
    // 恢复分页状态
    currentPage.value = cachedData.pageNum;
    pageSize.value = cachedData.pageSize;
    
    // 恢复表格数据
    tableData.value = cachedData.tableData;
    total.value = cachedData.totalElements || total.value || 0;
    totalScenarios.value = cachedData.totalElements || totalScenarios.value || 0;
    
    // 更新加载状态
    load.value = false;
    isLoading.value = false;
    
    console.log('✅ 想定表格状态恢复完成', {
      filterValue: filterValue.value,
      currentPage: currentPage.value,
      pageSize: pageSize.value,
      dataCount: tableData.value.length
    });
  } else if (shouldForceRefresh) {
    console.log('♻️ 状态已在态势页更新，强制刷新列表数据');
    // 恢复筛选与分页以保持用户上下文
    if (cachedData.filterValue) {
      filterValue.value = {
        createdBy: cachedData.filterValue.createdBy,
        simulationStatus: cachedData.filterValue.simulationStatus,
        simulationName: cachedData.filterValue.simulationName
      };
    }
    if (cachedData.pageNum) currentPage.value = cachedData.pageNum;
    if (cachedData.pageSize) pageSize.value = cachedData.pageSize;
    // 清除标记并强制拉取最新数据
    sessionStorage.removeItem('scenarioStatusUpdated');
    getInstanceTable();
  }

  getFiltersUser();
  getSelectedScenarios();
  getEvalSysList();

  // 初始化容器宽度
  updateContainerWidth();

  // 监听窗口大小变化
  window.addEventListener("resize", updateContainerWidth);

  // 监听DOM变化（聊天助手显示/隐藏）
  const observer = new MutationObserver((mutations) => {
    // 只在特定变化时更新，避免频繁计算
    let shouldUpdate = false;
    mutations.forEach((mutation) => {
      if (
        mutation.target.classList.contains("Layout_scenarioCaseDetails") ||
        mutation.target.classList.contains("layout-container-leftSilde") ||
        (mutation.type === "attributes" && mutation.attributeName === "style")
      ) {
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
    attributeFilter: ["style", "class"],
  });

  // 保存observer引用以便清理
  window._scenarioLayoutObserver = observer;
});
let filterValue = ref({
  createdBy: "",
  simulationStatus: "",
  simulationName: "",
});

// 搜索防抖与请求顺序控制
let _searchTimer = null
let _lastFetchId = 0
const _lastQuery = ref("")

let wayPoiintData = ref({});
let fileList = ref([
  {
    uid: "-1",
    name: "已有图片",
    status: "done",
    url: "/img/sim.jpg",
  },
]);

//上传预览图
const handleUploadPreview = (e) => {
  const file = e.file;
  let params = new FormData();
  params.append("file", file);
  uploadObject(params)
    .then((res) => {
      if (res.code === 200) {
        scenarioForm.value.iconUrl = res.data;
        // 更新fileList状态，使上传后的图片能够显示
        fileList.value = [
          {
            uid: "-1",
            name: file.name,
            status: "done",
            url: res.data,
          },
        ];
        // 通知Ant Design上传组件上传成功
        e.onSuccess(res, file);
      } else {
        // 上传失败时通知
        e.onError(new Error(res.message || "上传失败"), file);
      }
    })
    .catch((error) => {
      // 捕获并处理网络错误
      e.onError(error, file);
    });
};

const handleRemove = (file) => {
  fileList.value = fileList.value.filter((item) => item.uid !== file.uid);
  scenarioForm.value.iconUrl = "";
  return true;
};

let checkInitChildrenModel = ref([]);
//选择实例
const handleChangeInstance = () => {
  getAgentByAgentId({ agentId: addInstanceAgentId.value }).then(async (res) => {
    if (res.code === 200) {
      let agentData = res.data;
      wayPoiintData.value.wps = [];
      let positions = [];
      if (agentData.waypoints.length > 0) {
        for (
          let index = 0;
          index < agentData.waypoints[0].wps.length;
          index++
        ) {
          const wayEle = agentData.waypoints[0].wps[index];
          positions.push(wayEle);
        }
        wayPoiintData.value = { ...agentData.waypoints[0] };
        wayPoiintData.value.wps = positions;
      }
      checkInitChildrenModel.value = [
        {
          agentId: addInstanceAgentId.value,
        },
      ];
      if (res.data.subagents.length > 0) {
        const childRes = await getAgentInstByParentId({
          agentParentId: addInstanceAgentId.value,
        });
        // 获取到自己实体的详情主要需要模型路径
        childRes.data.forEach((element) => {
          // 从三维模型库中获取到模型路径
          checkInitChildrenModel.value.push({
            agentId: element.agentId,
          });
        });
      }
    }
  });
};

let addInstanceAgentId = ref("");
let instanceListData = ref([]);
//获取到所有实例
const getInstanceList = () => {
  getAllInstance({
    campSig: store.getters.getUserCheckCampSig.campSig,
    pageNum: 1,
    pageSize: 9999,
  }).then((res) => {
    if (res.code === 200) {
      instanceListData.value = res.data.content;
    }
  });
};

//获取所有评估体系
let evalSysList = ref([]);
const getEvalSysList = () => {
  getAllEvalSys().then((res) => {
    if (res.code === 200) {
      evalSysList.value = res.data;
    } else {
      message.error(res.message);
    }
  });
};

//获取到当前用户选中的想定
const getSelectedScenarios = () => {
  getSelectedSysOfSys().then((res) => {
    if (res.code === 200) {
      if (res.data) {
        tableSelectedKey.value = res.data.simulationSig;
        store.commit("SET_openScenarios", res.data.simulationSig);
      }
    }
  });
};

//改变想定选中状态
const handleRowSelectionChange = (scenario, type) => {
  tableSelectedKey.value = scenario.simulationSig;
  if(scenario.simulationSig === window.to939SimulationSig) {
    let token = sessionStorage.getItem("token");
    let tenantId = sessionStorage.getItem("tenantId");
    let userName = sessionStorage.getItem("userName");
    //页面跳转到其他网页，不打开新标签
    window.location.href = window.toMainUrl + '?token=' + token + '&simulationSig=' + scenario.simulationSig + '&tenantId=' + tenantId + '&userName=' + userName;
    return;
  }

  // 禁用表格单选按钮
  store.commit("SET_GEOJSON_DATA", []);
  selectSim({
    SmiSig: scenario.simulationSig,
  }).then((res) => {
    if (res.code === 200) {
      // 设置标记，表示从想定表格进入
      sessionStorage.setItem('fromScenarioTable', 'true');
      console.log('📋 设置进入标记，从想定表格跳转到态势页面');
      
      router.push({
        path: "/situationPage",
        query: {
          name: scenario.simulationName,
          simulationSig: scenario.simulationSig,
          startType: "simulation",
          type: type,
          simulationStatus: scenario.simulationStatus,
          isMineScenario: scenario.audit
            ? scenario.audit.createdById === sessionUserId
            : false,
        },
      });
      closeWebsocket();
      // emit('delCesium')
      // message.success('切换成功！');
      store.commit("SET_selectReviewDataId", ""); //存储选中的回放id
      store.commit("SET_reviewData", ""); //启动的回放的id

      //获取到当前选中的想定
      for (const element of tableData.value) {
        if (element.simulationSig === scenario.simulationSig) {
          // setTimeout(() => {
          //   emit('loadRunPattern', element.runningPatterns, scenario.simulationSig);
          // }, 200);
          store.commit("SET_openScenarios", scenario.simulationSig);
          emit("scenChangeisInitUser");
          return;
        }
      }
    } else {
      tableSelectedKey.value = "";
      message.error(res.message);
    }
  });
};

//获取到筛选的用户的数据
const getFiltersUser = () => {
  // 检查是否已经从缓存恢复了筛选值
  const cachedData = store.getters.getScenarioTableCache;
  const cacheAge = cachedData.lastUpdateTime ? Date.now() - cachedData.lastUpdateTime : Infinity;
  
  findUserByTenant().then((res) => {
    if (res.code === 200) {
      filterUserData.value = res.data.map((item) => {
        return {
          text: item.name || "佚名",
          value: item.id,
        };
      });
      //插入全部
      filterUserData.value.unshift({
        text: "全部",
        value: "",
      });
      
      // 只有在没有有效缓存时才设置默认值和加载数据
      if (!cachedData.lastUpdateTime || cacheAge >= 300000 || cachedData.tableData.length === 0) {
        filterValue.value.createdBy = sessionUserId;
        getInstanceTable();
        console.log('📊 首次加载或缓存过期，重新获取想定数据');
      } else {
        console.log('💾 使用缓存数据，跳过重新获取');
      }
    } else {
      message.error(res.message);
    }
  });
};

// 计算总页数
const _totalPages = computed(() => {
  return Math.ceil(total.value / pageSize.value) || 1;
});

// 分页切换
const changePage = ({ page }) => {
  currentPage.value = page;
  getInstanceTable();
};

// 加载列表数据
const getInstanceTable = async () => {
  const fetchId = ++_lastFetchId
  if (filterValue.value.simulationName !== _lastQuery.value) {
    currentPage.value = 1
    _lastQuery.value = filterValue.value.simulationName
  }
  isLoading.value = true; // 开始加载
  load.value = true;
  tableData.value = [];

  // 保存当前筛选和分页状态到 Vuex
  store.commit('UPDATE_scenarioTableFilter', {
    createdBy: filterValue.value.createdBy,
    simulationStatus: filterValue.value.simulationStatus,
    simulationName: filterValue.value.simulationName
  });
  
  store.commit('UPDATE_scenarioTablePagination', {
    pageNum: currentPage.value,
    pageSize: pageSize.value
  });

  await getAllSysOfSysStep({
    order: "desc",
    pageNum: currentPage.value,
    pageSize: pageSize.value,
    findUserId: filterValue.value.createdBy,
    status: filterValue.value.simulationStatus,
    simulationName: filterValue.value.simulationName,
  })
    .then((res) => {
      if (fetchId !== _lastFetchId) {
        return
      }
      if (res.code === 200) {
        tableData.value = res.data.content;
        total.value = res.data.totalElements;
        totalScenarios.value = res.data.totalElements;
        
        // 保存表格数据到 Vuex
        store.commit('SET_scenarioTableData', res.data.content);
        store.commit('SET_scenarioTableTotal', res.data.totalElements);
      } else {
        message.error(res.message || "加载数据失败");
      }
    })
    .catch((err) => {
      message.error("加载数据失败：" + err.message);
    })
    .finally(() => {
      if (fetchId === _lastFetchId) {
        load.value = false;
        // 添加小延迟让loading效果更明显
        setTimeout(() => {
          isLoading.value = false; // 结束加载
        }, 500);
      }
    });
};

// 搜索输入防抖
const onSearchInput = () => {
  if (_searchTimer) clearTimeout(_searchTimer)
  _searchTimer = setTimeout(() => {
    getInstanceTable()
  }, 250)
}

//删除想定
const delSimlationSig = (data) => {
  deleteSimulation(data.simulationSig).then((res) => {
    if (res.code === 200) {
      if (data.simulationSig === store.getters.getopenScenarios) {
        store.commit("SET_openScenarios", "");
        emit("delSys", 0);
      }
      message.success("删除成功");
      getInstanceTable();
    } else {
      message.error("正在运行该想定，不可删除");
    }
  });
};

// 打开想定编辑弹窗
const openScenarioModal = (scenario) => {
  resetFormErrors();

  if (scenario) {
    // 编辑模式
    isEditMode.value = true;
    scenarioForm.value = deepCopy(scenario);

    // 确保evalSysPlanSigs是数组
    if (!Array.isArray(scenarioForm.value.evalSysPlanSigs)) {
      scenarioForm.value.evalSysPlanSigs = [];
    }

    // 如果有图片，初始化fileList
    if (scenarioForm.value.iconUrl) {
      fileList.value = [
        {
          uid: "-1",
          name: "已有图片",
          status: "done",
          url: scenarioForm.value.iconUrl,
        },
      ];
    } else {
      fileList.value = [];
    }
  } else {
    // 新增模式
    isEditMode.value = false;
    scenarioForm.value = {
      i18nLabels: {
        transtgt: "",
        uuid: "",
      },
      runningPatterns: [],
      simulationName: "",
      simulationNameI18n: "",
      simulationNote: "",
      evalSysPlanSigs: [],
      simulationUpdateStatus: true,
    };
    // 清空文件列表
    fileList.value = [
      {
        uid: "-1",
        name: "已有图片",
        status: "done",
        url: "/img/sim.jpg",
      },
    ];
  }

  scenarioModal.value = true;
};

// 关闭想定弹窗
const closeScenarioModal = () => {
  scenarioModal.value = false;
  resetFormErrors();
  // 清空文件列表
  fileList.value = [];
};

// 重置表单错误
const resetFormErrors = () => {
  formErrors.value = {
    simulationName: false,
    simulationNameI18n: false,
    simulationNote: false,
  };
};

// 验证表单
const validateForm = () => {
  let isValid = true;

  if (!scenarioForm.value.simulationName) {
    formErrors.value.simulationName = true;
    isValid = false;
  } else {
    formErrors.value.simulationName = false;
  }

  if (!scenarioForm.value.simulationNameI18n) {
    formErrors.value.simulationNameI18n = true;
    isValid = false;
  } else {
    formErrors.value.simulationNameI18n = false;
  }

  if (!scenarioForm.value.simulationNote) {
    formErrors.value.simulationNote = true;
    isValid = false;
  } else {
    formErrors.value.simulationNote = false;
  }

  return isValid;
};

// 提交表单
const submitScenarioForm = () => {
  if (!validateForm()) {
    message.error("请填写完整信息！");
    return;
  }

  submitLoading.value = true;

  // 如果在编辑模式下且在编辑退出判据
  if (isEditMode.value && editTabs.value === "exit") {
    // 确保必要的对象结构存在
    if (!scenarioForm.value.scenarioLifecycleCtrls) {
      scenarioForm.value.scenarioLifecycleCtrls = {};
    }
    if (!scenarioForm.value.scenarioLifecycleCtrls.criterions) {
      scenarioForm.value.scenarioLifecycleCtrls.criterions = {};
    }

    // 更新退出判据
    scenarioForm.value.scenarioLifecycleCtrls.criterions.exitingCriterionsSummary =
      exitingCriterionsSummary.value;
    scenarioForm.value.scenarioLifecycleCtrls.sostepSig = showScenarioSig.value;
  }

  if (isEditMode.value && scenarioForm.value.simulationSig) {
    // 编辑模式
    updateSysOfSysStep(scenarioForm.value)
      .then((res) => {
        submitLoading.value = false;
        if (res.code === 200) {
          message.success("修改成功");
          closeScenarioModal();
          getInstanceTable();
        } else {
          message.error(res.message || "修改失败");
        }
      })
      .catch((err) => {
        submitLoading.value = false;
        message.error("修改失败：" + err.message);
      });
  } else {
    // 新增模式
    saveSysOfSysStep(scenarioForm.value)
      .then((res) => {
        submitLoading.value = false;
        if (res.code === 200) {
          message.success("想定新建成功！");
          closeScenarioModal();
          getInstanceTable();
        } else {
          message.error(res.message || "新建失败");
        }
      })
      .catch((err) => {
        submitLoading.value = false;
        message.error("新建失败：" + err.message);
      });
  }
};

//添加实例
const setAgent = () => {
  setAgentIdWithWps({
    agentId: addInstanceAgentId.value,
    simulationSig: detailScenario.value.simulationSig,
    latOffset: 0,
    lonOffset: 0,
    patternWayPoint: wayPoiintData.value,
  }).then(async (response) => {
    if (response.code === 200) {
      getInstanceTable();
      let runningTree = store.getters.getRunningInsList;
      //导入实例后向vuex中存储实例
      const AgentData = await getInstanceByAgentId({
        agentId: addInstanceAgentId.value,
      });
      let childAgent = await getAgentInstByParentId({
        agentParentId: addInstanceAgentId.value,
      });
      if (childAgent.data) {
        if (childAgent.data.length > 0) {
          for (const item of childAgent.data) {
            store.commit("SET_initInstance", {
              key: item.agentId,
              value: item,
            });
          }
        }
      }
      store.commit("SET_initInstance", {
        key: addInstanceAgentId.value,
        value: AgentData.data,
      });
      // 添加实例时向打开的想定中添加运行样式
      wayPoiintData.value.wps = [];
      message.success("导入成功");
      let parent = {
        key: "",
        title: "",
        waypoints: {},
        children: [],
      };
      for (const element of checkInitChildrenModel.value) {
        const agentData = await getAgentByAgentId({ agentId: element.agentId });
        if (element.agentId === addInstanceAgentId.value) {
          parent = {
            key: element.agentId,
            title: agentData.data.agentName,
            waypoints: wayPoiintData.value,
            children: [],
          };
          runningTree.push(parent);
        } else {
          parent.children.push({
            key: element.agentId,
            title: agentData.data.agentName,
            waypoints: agentData.data.waypoints[0],
            // children: []
          });
        }
      }
      store.commit("SET_runningInsList", runningTree);
      showAddRunStyleModal.value = false;
    } else {
      message.error("添加失败");
    }
  });
};

/**
 * 将数据转换为树状结构，其中每个父节点包含其子节点的详细信息。
 * @param {Array} data - 包含父节点和子节点信息的数组。
 * @returns {Array} - 转换后的树状结构数组。
 */
async function transParrent (data, simIns) {
  const result = [];
  const parentMap = new Map();

  for (const item of data) {
    if (!item.patternAgentUpdates) {
      continue;
    }
    for (const agent of item.patternAgentUpdates) {
      if (agent.patternAgentInstId) {
        //循环想定中所有的实例
        for (const element of simIns) {
          if (agent.patternAgentInstId === element.agentId) {
            // 父级节点
            const parent = {
              key: element.agentId,
              agentName: element.agentName + "(" + element.instanceName + ")",
              patternSigRef: item.patternSigRef,
              children: [],
              agentKey: element.agentKey,
            };
            if (element.subAgentInstances) {
              for (const child of element.subAgentInstances) {
                parent.children.push({
                  key: child.agentId,
                  agentName: child.agentName + "(" + child.instanceName + ")",
                  patternSigRef: item.patternSigRef,
                  agentKey: child.agentKey,
                });
              }
            }
            parentMap.set(element.agentId, parent);
          }
        }
      }
    }
  }
  // 将父级节点添加到结果数组中
  parentMap.forEach((parent) => {
    result.push(parent);
  });

  return result;
}

// 查看详情
const viewScenarioDetail = async (scenario) => {
  getInstanceList();
  detailScenario.value = deepCopy(scenario);
  let simIns = await getInstanceBySId({
    campSig: store.getters.getUserCheckCampSig.campSig,
    key: scenario.simulationSig,
  });
  detailScenario.value.runningPatternInstance = await transParrent(
    scenario.runningPatterns,
    simIns.data
  );
  showDetailModal.value = true;
  detailTab.value = "basic";
};

// 在 script setup 部分添加新的变量和方法
let scenarioToDelete = ref(null);

// 显示删除确认对话框
const showDeleteConfirmDialog = (scenario) => {
  scenarioToDelete.value = scenario;
  document.getElementById("delete_scenario_modal").showModal();
};

// 隐藏删除确认对话框
const hideDeleteConfirmDialog = () => {
  scenarioToDelete.value = null;
  document.getElementById("delete_scenario_modal").close();
};

// 确认删除想定
const confirmDeleteScenario = () => {
  if (scenarioToDelete.value) {
    delSimlationSig(scenarioToDelete.value);
    hideDeleteConfirmDialog();
  }
};

// 修改删除按钮的点击事件
const deleteScenario = (scenario) => {
  showDeleteConfirmDialog(scenario);
};

// 添加运行样式编辑功能
const editRunStyle = async (style) => {
  let patternInsData = await getInstByPatternId({
    patternId: style.patternSigRef,
    agentId: style.key,
  });
  editingRunStyle.value = { ...patternInsData.data, ...style };
  showEditRunStyleModal.value = true;
};

// 取消编辑
const cancelEditRunStyle = () => {
  showEditRunStyleModal.value = false;
};

// 保存编辑
const saveEditRunStyle = async () => {
  // 这里实现保存逻辑
  let runPatternData = await getAgentPatternById({
    id: editingRunStyle.value.patternSigRef,
  });
  runPatternData.data.patternAgents = runPatternData.data.patternAgents.map(
    (agent) => {
      if (agent.agentId === editingRunStyle.value.key) {
        return editingRunStyle.value;
      }
      return agent;
    }
  );
  updateAgentPattern(runPatternData.data).then((res) => {
    if (res.code === 200) {
      message.success("设置成功！下次启动仿真时生效！");
      showEditRunStyleModal.value = false;
    } else {
      message.error(res.message);
    }
  });
};

const downloadScenario = ref(false);
const exportLoading = ref(false);
const exportFormState = ref({
  SimulationSigs: "",
  simulationSigType: "json",
});

//导出想定
const downloadSimlationSig = (data) => {
  downloadScenario.value = true;
  exportFormState.value.SimulationSigs = data.simulationSig;
};

let requestType = ref("");
if (window.requestType === "unified") {
  requestType.value = "lavic-core";
} else {
  requestType.value = "lavic_agent";
}

//导出想定
const exportOk = () => {
  message.success("正在下载请稍后！");
  exportLoading.value = true;
  try {
    const xhr = new XMLHttpRequest();

    const url = `${window.BaseUrl}/${requestType.value}/exportSimulation`;
    const data = JSON.stringify({
      exportType: exportFormState.value.simulationSigType,
      simulationSigs: exportFormState.value.SimulationSigs,
    });
    xhr.open("post", url);
    xhr.setRequestHeader("Content-Type", "application/json");
    // 添加Authorization请求头
    const token = sessionStorage.getItem("token");
    xhr.setRequestHeader("Authorization", "admin-Token=" + token);
    xhr.responseType = "blob"; // 必须设置为blob才能获取文件内容

    xhr.onload = () => {
      if (xhr.status === 200) {
        exportLoading.value = false;
        downloadScenario.value = false; // 关闭对话框
        const blob = xhr.response;
        let filename = "agentData.zip"; // 默认文件名
        const contentDisposition = xhr.getResponseHeader("Content-Disposition");
        const matches = /filename[^;=\n]*=((['"]).*?\2|[^;\n]*)/.exec(
          contentDisposition
        );
        if (matches !== null && matches[1]) {
          // 解码URL编码的文件名
          try {
            filename = decodeURIComponent(matches[1].replace(/['"]/g, "")); // 去除引号并解码URL编码
          } catch (e) {
            // 如果解码失败，使用原始值
            filename = matches[1].replace(/['"]/g, "");
            console.error("文件名解码失败:", e);
          }
        }
        const a = document.createElement("a");
        const url = window.URL.createObjectURL(blob);
        a.href = url;
        a.download = filename; // 你可以根据需要更改文件名
        a.click();
        window.URL.revokeObjectURL(url);
      } else {
        message.error("下载失败！请重试！");
        exportLoading.value = false;
      }
    };
    xhr.send(data);
  } catch (err) {
    console.log(err);
    exportLoading.value = false;
    message.error("导出发生错误，请重试！");
  }
};

const _handleDetail = (_data, _num) => {
  scenarioVisual.value = _num;
  scenarioId.value = _data.simulationSig;
};

// 监听pageSize变化
watch(pageSize, () => {
  currentPage.value = 1; // 重置到第一页
  getInstanceTable(); // 重新加载数据
});

//导入想定相关变量和函数
let selectedFile = ref(null);
const uploadLoding = ref(false);
let AgentFile = ref(null);
const scenarioOpen = ref(false);
const _SimlationSigFile = ref([]);

const handleFileChange = (event) => {
  const file = event.target.files[0];
  if (file && !file.name.toLowerCase().endsWith(".zip")) {
    message.error("只能上传 ZIP 格式文件！");
    event.target.value = ""; // 清空选择
    selectedFile.value = null;
    return;
  }
  selectedFile.value = file;
};

//导入想定
const handleImportFile = async () => {
  if (!selectedFile.value) {
    message.error("请选择文件");
    return;
  }

  // 再次确认文件类型
  if (!selectedFile.value.name.toLowerCase().endsWith(".zip")) {
    message.error("只能上传 ZIP 格式文件！");
    selectedFile.value = null;
    return;
  }

  uploadLoding.value = true;
  const file = selectedFile.value;

  try {
    let existRes = await existSimulationZip({ fileName: file.name });
    if (existRes.code === 200) {
      AgentFile.value = file;
      if (!existRes.data) {
        await inputSimFile();
      } else {
        message.warning("文件已存在");
        // 这里可以添加确认覆盖的逻辑
        scenarioOpen.value = true;
      }
    }
  } catch (error) {
    console.error("导入文件检查失败:", error);
    message.error("导入失败: " + (error.message || "未知错误"));
  } finally {
    uploadLoding.value = false;
    showImportModal.value = false;
    selectedFile.value = null;
  }
};

const inputSimFile = async () => {
  let params = new FormData();
  params.append("file", AgentFile.value);

  try {
    let res = await inputSimulation(params);
    if (res.code === 200) {
      message.success("导入成功!");
      getInstanceTable();
    } else {
      message.error(res.message || "导入失败!");
    }
  } catch (error) {
    console.error("导入文件失败:", error);
    message.error("导入失败: " + (error.message || "未知错误"));
  }
};

// 编辑想定功能
const _editScenario = (scenario) => {
  // 如果是简单编辑，使用新的弹窗
  if (!scenario.simulationSig) {
    message.error("想定信息不完整，无法编辑");
    return;
  }
  // 获取完整的想定数据
  getSimulationById({
    key: scenario.simulationSig,
  }).then((res) => {
    if (res.code === 200) {
      isEditMode.value = true;
      scenarioForm.value = res.data;
      showScenarioSig.value = res.data.simulationSig;
      exitingCriterionsSummary.value = res.data.scenarioLifecycleCtrls
        ?.criterions?.exitingCriterionsSummary || {
        criterionSummaryExpr: "",
      };
      if (res.data.iconUrl) {
        fileList.value = [
          {
            uid: "-1",
            name: "已有图片",
            status: "done",
            url: res.data.iconUrl,
          },
        ];
      } else {
        fileList.value = [
          {
            uid: "-1",
            name: "已有图片",
            status: "done",
            url: "/img/sim.jpg",
          },
        ];
      }
      // 确保evalSysPlanSigs是数组
      if (!Array.isArray(scenarioForm.value.evalSysPlanSigs)) {
        scenarioForm.value.evalSysPlanSigs = [];
      }

      editTabs.value = "basic";
      scenarioModal.value = true;
    } else {
      message.error("获取想定详情失败");
    }
  });
};

//复制想定
const copySimlationBySig = (data) => {
  if (!data) return;
  try {
    copySimulation({
      simulationSig: data.simulationSig,
    })
      .then((res) => {
        if (res.code === 200) {
          message.success("复制成功");
          getInstanceTable();
        } else {
          message.error(res.message || "复制失败");
        }
      })
      .catch((err) => {
        console.error("复制想定出错:", err);
        message.error("复制失败：" + (err.message || "未知错误"));
      });
  } catch (error) {
    console.error("复制想定处理出错:", error);
    message.error("复制失败：" + (error.message || "未知错误"));
  }
};

// 添加运行样式编辑相关的变量
let showEditRunStyleModal = ref(false);
let editingRunStyle = ref({
  ncycles: 0,
  speed0: 0,
  // 其他需要编辑的字段
});

// 添加筛选相关的变量
const createFilterValue = ref("1"); // 默认筛选自己
const filteredInstanceList = computed(() => {
  if (!instanceListData.value) return [];

  if (createFilterValue.value === "1") {
    // 筛选自己创建的实例
    let data = instanceListData.value.filter(
      (item) => item.audit.createdById === sessionUserId
    );
    return data;
  } else {
    // 显示所有实例
    return instanceListData.value;
  }
});

// 处理筛选变化
const handleFilterChange = () => {
  // 重置选中的实例
  addInstanceAgentId.value = "";
  // 重置路径数据
  wayPoiintData.value = { wps: [] };
  checkInitChildrenModel.value = [];
};
</script>

<style>
.anticon-close {
  display: inline-flex !important;
  align-items: center !important;
}
.scenarioTable
  .ant-select:not(.ant-select-customize-input)
  .ant-select-selector {
  background: none;
  border: solid 1px rgba(0, 0, 0, 0.5);
}
.scenarioTable .ant-select {
  color: #000 !important;
}
.scenarioTable .anticon {
  color: #999;
}
</style>
