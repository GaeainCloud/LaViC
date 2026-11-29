<template>
  <div class="left-panel-wrapper">
    <div class="left-panel-container" :class="{ 'collapsed': isCollapsed }">
      <div class="daisy-card bg-base-100 bg-opacity-90 shadow-lg h-full" style="border-bottom-left-radius: 0px;border-bottom-right-radius: 0px;" v-show="!isCollapsed">
        <div v-if="!isCollapsed" class="daisy-card-body p-4">
          <h3 class="daisy-card-title text-lg pb-2 border-b border-gray-200 cursor-default">
            {{ simulationData.simulationName }} 
            <span class="ml-auto daisy-badge daisy-badge-sm daisy-badge-primary">{{ totalCount }}</span>
          </h3>
          
          <!-- 实例树状图 -->
          <div class="instance-tree mt-3 overflow-y-auto">
            <!-- 动态渲染各个阵营的实例组 -->
            <div v-for="(categoryData, categoryKey) in instanceCategories" :key="categoryKey" class="mb-2">
              <div class="flex items-center cursor-pointer py-1 hover:bg-primary/10 px-2 rounded-lg" @click="toggleInstanceGroup(categoryKey)">
                <span class="font-medium text-sm" :style="{ color: categoryData?.campColor || '#64748b' }">
                  {{ categoryData?.title || '未知分组' }}
                </span>
                <span class="ml-auto font-medium" :style="{ color: categoryData?.campColor || '#64748b' }">
                  {{ categoryData?.InstanceCount || 0 }}
                </span>
              </div>
              <div v-if="instanceGroups[categoryKey]?.expanded" class="ml-4">
                <!-- 递归渲染实例树 -->
                <template v-for="item in getCategoryChildren(categoryData)" :key="item.key">
                  <!-- 父实例 -->
                  <div class="instance-tree-item px-2 py-1 rounded-lg flex items-center text-sm" 
                      :class="{ 'active': selectedInstance && selectedInstance.key == item.key }" 
                      @click="onInstanceSelect(item)"
                      @contextmenu.prevent="onMenuIconClick(item, $event)">
                    <div class="w-full">
                      <!-- 如果有子实例，显示展开/折叠图标 -->
                      <button v-if="getInstanceChildren(item).length > 0"
                        class="daisy-btn daisy-btn-xs daisy-btn-ghost mr-1 w-6 h-6 min-h-0 p-0" 
                        @click.stop="toggleSubInstances(item.key, $event)">
                        <!-- <i class="fa-solid" :class="expandedInstances[item.key] ? 'fa-chevron-down' : 'fa-chevron-right'"></i> -->
                        <i v-show="expandedInstances[item.key]" class="fa-solid fa-chevron-down"></i>
                        <i v-show="!expandedInstances[item.key]" class="fa-solid fa-chevron-right"></i>
                      </button>
                      <span v-else class="w-6"></span> <!-- 占位，保持对齐 -->
                      {{ item.title }}
                    </div>
                    <!-- 状态指示器 -->
                    <div v-if="item.healthPoint != undefined || item.agentType === 'Weather' || item.agentType === 'Build' || item.agentType === 'Elevation'" class="ml-auto flex items-center">
                      <button class="daisy-btn daisy-btn-xs daisy-btn-ghost ml-1" @click.stop="onMenuIconClick(item, $event)">
                        <i class="fa-solid fa-ellipsis-vertical"></i>
                      </button>
                    </div>
                  </div>
                  
                  <!-- 子实例，紧跟在父实例后面 -->
                  <div v-if="getInstanceChildren(item).length > 0 && expandedInstances[item.key]" class="ml-6">
                    <div v-for="childItem in getInstanceChildren(item)" :key="childItem.key"
                        class="instance-tree-item px-2 py-1 rounded-lg flex items-center text-sm" 
                        :class="{ 'active': selectedInstance && selectedInstance.key == childItem.key }" 
                        @click="onInstanceSelect(childItem)"
                        @contextmenu.prevent="onMenuIconClick(childItem, $event)">
                      <div class="flex items-center w-full">
                        <!-- <span class="w-6 flex justify-center">
                          <i class="fa-solid fa-arrow-turn-down-right text-xs text-gray-400"></i>
                        </span> -->
                        {{ childItem.title }}
                      </div>
                      <!-- 状态指示器 -->
                      <div v-if="childItem.healthPoint != undefined || childItem.agentType === 'Weather' || childItem.agentType === 'Build' || childItem.agentType === 'Elevation'" class="ml-auto flex items-center">
                        <button class="daisy-btn daisy-btn-xs daisy-btn-ghost ml-1" @click.stop="onMenuIconClick(childItem, $event)">
                          <i class="fa-solid fa-ellipsis-vertical"></i>
                        </button>
                      </div>
                    </div>
                  </div>
                </template>
              </div>
            </div>
          </div>
        </div>
      </div>
    </div>
    
    <!-- 收起/展开按钮，移到了容器外面 -->
    <button class="collapse-button button-collapsed" v-if="isCollapsed" @click="toggleCollapse">
      <i class="fa-solid fa-chevron-right"></i>
    </button>
    <button class="collapse-button" v-else @click="toggleCollapse">
      <i class="fa-solid fa-chevron-left"></i>
    </button>
    
    <!-- 收起/展开菜单 -->
    <div v-if="contextMenuVisible" class="context-menu-container" :style="contextMenuStyle">
      <ul class="daisy-menu bg-base-100 shadow-lg rounded-box p-2 w-48">
        <li v-if="contextMenuInstance?.agentType === 'Build'">
          <button @click="onContextMenuAction('toBuildDetails')" class="daisy-btn daisy-btn-sm daisy-btn-ghost">
            <i class="fa-solid fa-link"></i>
            跳转到建筑模型详情
          </button>
        </li>
        <li v-if="contextMenuInstance?.agentType !== 'Weather' && contextMenuInstance?.agentType !== 'Build' && contextMenuInstance?.agentType !== 'Elevation'">
          <button @click="onContextMenuAction('intelligence')" class="daisy-btn daisy-btn-sm daisy-btn-ghost">
            <i class="fa-solid fa-circle-info"></i>
            情报板
          </button>
        </li>
        <!-- <li class="mt-2 mb-2" @click="onContextMenuAction('edit')">
          <button class="daisy-btn daisy-btn-sm daisy-btn-ghost">
            <i class="fa-solid fa-gear"></i>
            动作板
          </button>
        </li> -->
        <li v-if="contextMenuInstance?.agentType !== 'Weather' && contextMenuInstance?.agentType !== 'Build' && contextMenuInstance?.agentType !== 'Elevation'">
          <button @click="onContextMenuAction('toAgentDetails')" class="daisy-btn daisy-btn-sm daisy-btn-ghost">
            <i class="fa-solid fa-link"></i>
            跳转到仿真模型
          </button>
        </li>
        <li>
          <button @click="onContextMenuAction('delete')" class="daisy-btn daisy-btn-sm daisy-btn-ghost daisy-btn-error" :disabled="heartbeat || !hasEditPermission || props.currentMode === 'run'">
            <i class="fa-solid fa-trash-can"></i>
            删除
          </button>
        </li>
      </ul>
    </div>
    
    <!-- 实例详情面板 -->
    <div v-if="showInstanceDetail && selectedInstance && selectedInstance.key" class="instance-detail-panel rounded-lg">
      <div class="daisy-card bg-base-100 bg-opacity-90 shadow-lg">
        <div class="daisy-card-body p-0">
          <div class="p-2 border-b border-gray-200 flex justify-between items-center">
            <div class="font-medium text-lg">{{ selectedInstance ? `实例详情 - ${selectedInstance.title}` : '实例详情' }}</div>
            <div class="flex space-x-1">
              <button class="daisy-btn daisy-btn-sm daisy-btn-circle daisy-btn-ghost" @click="closeInstanceDetail">
                <i class="fa-solid fa-times"></i>
              </button>
            </div>
          </div>
          
          <div class="p-2 pt-0">
            <div class="daisy-tabs daisy-tabs-lift">
              <input v-if="selectedInstance?.agentType !== 'Weather'" type="radio" name="instance_detail_tabs" class="daisy-tab" aria-label="基本信息" 
                :checked="instanceDetailTab === 'basic'" 
                @change="instanceDetailTab = 'basic'" />
              <!-- 气象参数 Tab (仅针对气象模型) -->
              <input v-if="selectedInstance?.agentType === 'Weather'" type="radio" name="instance_detail_tabs" class="daisy-tab" aria-label="气象参数" 
                :checked="instanceDetailTab === 'weather'" 
                @change="instanceDetailTab = 'weather'" />

              <!-- 气象参数内容 -->
              <div class="daisy-tab-content p-4 border-base-300" v-if="instanceDetailTab === 'weather' && selectedInstance?.weatherEditData">
                <div class="space-y-4">
                  <!-- 气象名称 (只读) -->
                  <!-- <div class="form-control">
                    <label class="daisy-label">
                      <span class="daisy-label-text font-medium">气象模型名称</span>
                    </label>
                    <input type="text" :value="selectedInstance.title" class="daisy-input daisy-input-bordered w-full" readonly />
                  </div> -->

                  <!-- 风模型编辑 -->
                  <template v-if="selectedInstance.weatherEditData.type === 'wind'">
                    <div class="form-control">
                      <label class="daisy-label">
                        <span class="daisy-label-text">风速 (m/s)</span>
                      </label>
                      <div class="flex items-center gap-4">
                        <input type="range" min="0" max="20" v-model.number="selectedInstance.weatherEditData.windSpeed" class="daisy-range daisy-range-primary daisy-range-xs flex-1" />
                        <span class="daisy-badge daisy-badge-primary">{{selectedInstance.weatherEditData.windSpeed}} m/s</span>
                      </div>
                    </div>
                    <div class="form-control">
                      <label class="daisy-label">
                        <span class="daisy-label-text">风向 (0-360°)</span>
                      </label>
                      <div class="flex items-center gap-2">
                        <input type="number" min="0" max="360" v-model.number="selectedInstance.weatherEditData.windDirection" class="daisy-input daisy-input-bordered daisy-input-sm w-full" />
                        <span class="text-xs whitespace-nowrap text-gray-500">以北为0，顺时针</span>
                      </div>
                    </div>
                  </template>

                  <!-- 雨模型编辑 -->
                  <template v-if="selectedInstance.weatherEditData.type === 'rain'">
                    <div class="form-control">
                      <label class="daisy-label">
                        <span class="daisy-label-text">降雨强度 (mm/h)</span>
                      </label>
                      <div class="flex items-center gap-4">
                        <input type="range" min="0" max="50" v-model.number="selectedInstance.weatherEditData.rainIntensity" class="daisy-range daisy-range-info daisy-range-xs flex-1" />
                        <span class="daisy-badge daisy-badge-info">{{selectedInstance.weatherEditData.rainIntensity}} mm/h</span>
                      </div>
                    </div>
                    <div class="form-control">
                      <label class="daisy-label">
                        <span class="daisy-label-text">雨型</span>
                      </label>
                      <select v-model="selectedInstance.weatherEditData.rainType" class="daisy-select daisy-select-bordered daisy-select-sm w-full">
                        <option value="小雨">小雨</option>
                        <option value="中雨">中雨</option>
                        <option value="大雨">大雨</option>
                        <option value="暴雨">暴雨</option>
                      </select>
                    </div>
                  </template>

                  <!-- 雾模型编辑 -->
                  <template v-if="selectedInstance.weatherEditData.type === 'fog'">
                    <div class="form-control">
                      <label class="daisy-label">
                        <span class="daisy-label-text">能见度 (m)</span>
                      </label>
                      <div class="flex items-center gap-4">
                        <input type="range" min="50" max="10000" step="50" v-model.number="selectedInstance.weatherEditData.fogVisibility" class="daisy-range daisy-range-neutral daisy-range-xs flex-1" />
                        <span class="daisy-badge daisy-badge-neutral">{{selectedInstance.weatherEditData.fogVisibility}} m</span>
                      </div>
                    </div>
                    <div class="form-control">
                      <label class="daisy-label">
                        <span class="daisy-label-text">雾浓度</span>
                      </label>
                      <select v-model="selectedInstance.weatherEditData.fogDensity" class="daisy-select daisy-select-bordered daisy-select-sm w-full">
                        <option value="无雾">无雾</option>
                        <option value="普通">普通</option>
                        <option value="浓雾">浓雾</option>
                      </select>
                    </div>
                  </template>

                  <div class="pt-4">
                    <button class="daisy-btn daisy-btn-primary w-full" @click="handleSaveWeatherModel" :disabled="heartbeat || props.currentMode === 'run'">
                      保存修改
                    </button>
                  </div>
                </div>
              </div>
              <!-- 基本信息 Tab -->
              <div class="daisy-tab-content p-4 border-base-300" v-if="instanceDetailTab === 'basic'">
                <!-- 图片和简介区域 -->
                <div class="pb-4 rounded-lg">
                  <div class="flex gap-4">
                    <!-- 实例图片 -->
                    <div class="flex-shrink-0">
                      <div class="w-20 h-20 bg-gray-200 rounded-lg flex items-center justify-center">
                        <img :src="selectedInstance.modelUrlSymbols?.[0]?.thumbnail || '/img/mineModelImg/city.png'"
                             :alt="selectedInstance.title"
                             class="w-full h-full object-cover rounded-lg">
                      </div>
                    </div>
                    
                    <!-- 简介区域 -->
                    <div class="flex-1">
                      <div class="text-sm text-gray-600 h-20 flex items-start">
                        <p :title="selectedInstance.agentDesc" class="line-clamp-4">
                          {{ selectedInstance.agentDesc || '暂无描述信息' }}
                        </p>
                      </div>
                    </div>
                  </div>
                </div>
                <!-- 业务参数面板 -->
                <div class="mb-4">
                  <div class="overflow-x-auto">
                    <table class="daisy-table w-full">
                      <thead>
                        <tr class="font-medium">
                          <th class="text-left text-gray-700">参数</th>
                          <th class="text-left text-gray-700">值</th>
                          <!-- <th class="text-center text-gray-700">是否显示在标牌</th> -->
                        </tr>
                      </thead>
                      <tbody>
                        <tr>
                          <td class="text-sm text-gray-800">状态</td>
                          <td class="text-sm" :class="selectedInstance.isCrashed ? 'text-red-600 font-semibold' : 'text-gray-600'">
                            {{ selectedInstance.runtimeStatus || '正常' }}
                          </td>
                        </tr>
                        <!-- 经纬度 -->
                        <tr>
                          <td class="text-sm text-gray-800">经纬度（°）</td>
                          <td class="text-sm text-gray-600">
                            {{ formatCoordinates(selectedInstance.longitude, selectedInstance.latitude) }}
                          </td>
                          <!-- <td class="text-center">
                            <input type="checkbox" 
                                   class="daisy-checkbox daisy-checkbox-sm daisy-checkbox-primary" 
                                   v-model="businessParams.coordinates.showOnLabel"
                                   disabled 
                                   checked>
                          </td> -->
                        </tr>
                        <!-- 高度 -->
                        <tr>
                          <td class="text-sm text-gray-800">高度（m）</td>
                          <td class="text-sm text-gray-600">
                            {{ formatHeight(selectedInstance.height) }}
                          </td>
                          <!-- <td class="text-center">
                            <input type="checkbox" 
                                   class="daisy-checkbox daisy-checkbox-sm daisy-checkbox-primary" 
                                   v-model="businessParams.coordinates.showOnLabel"
                                   disabled 
                                   checked>
                          </td> -->
                        </tr>
                        <!-- 速度 -->
                        <tr>
                          <td class="text-sm text-gray-800">速度（m/s）</td>
                          <td class="text-sm text-gray-600">{{ formatNumberDisplay(selectedInstance.speed, 2) }}</td>
                          <!-- <td class="text-center">
                            <input type="checkbox" 
                                   class="daisy-checkbox daisy-checkbox-sm daisy-checkbox-primary" 
                                   v-model="businessParams.speed.showOnLabel"
                                   @change="handleParamToggle(1)">
                          </td> -->
                        </tr>
                        <!-- 运行状态 -->
                        <tr>
                          <td class="text-sm text-gray-800">状态</td>
                          <td class="text-sm" :class="selectedInstance.isCrashed ? 'text-red-500' : 'text-gray-600'">
                            {{ formatSelectedRuntimeStatus(selectedInstance) }}
                          </td>
                        </tr>
                        <!-- 航向 -->
                        <tr>
                          <td class="text-sm text-gray-800">航向（°）</td>
                          <td class="text-sm text-gray-600">
                            {{ formatAngleDisplay(selectedInstance.heading) }}
                          </td>
                        </tr>
                        <!-- 俯仰 -->
                        <tr>
                          <td class="text-sm text-gray-800">俯仰（°）</td>
                          <td class="text-sm text-gray-600">
                            {{ formatAngleDisplay(selectedInstance.pitch) }}
                          </td>
                        </tr>
                        <!-- 滚转 -->
                        <tr>
                          <td class="text-sm text-gray-800">滚转（°）</td>
                          <td class="text-sm text-gray-600">
                            {{ formatAngleDisplay(selectedInstance.roll) }}
                          </td>
                        </tr>
                        <!-- 动态自定义参数 -->
                        <tr>
                          <td class="text-sm text-gray-800">方位角（°）</td>
                          <td class="text-sm text-gray-600">{{ formatAngle(selectedInstance.heading) }}</td>
                        </tr>
                        <tr>
                          <td class="text-sm text-gray-800">俯仰角（°）</td>
                          <td class="text-sm text-gray-600">{{ formatAngle(selectedInstance.pitch) }}</td>
                        </tr>
                        <tr>
                          <td class="text-sm text-gray-800">滚转角（°）</td>
                          <td class="text-sm text-gray-600">{{ formatAngle(selectedInstance.roll) }}</td>
                        </tr>
                        <tr v-for="customParam in businessParams.customParams" :key="`${customParam.name}-${customParam.datatype || ''}`">
                          <td class="text-sm text-gray-800">{{ customParam.name }}</td>
                          <td>{{ customParam.value }}</td>
                          <!-- <td class="text-center">
                            <input type="checkbox" 
                                   class="daisy-checkbox daisy-checkbox-sm daisy-checkbox-primary" 
                                   v-model="customParam.showOnLabel"
                                   @change="handleParamToggle(customParam)">
                          </td> -->
                        </tr>
                      </tbody>
                    </table>
                  </div>
                </div>
              </div>
              <input v-if="selectedInstance?.agentType !== 'Weather'" type="radio" name="instance_detail_tabs" class="daisy-tab" aria-label="任务编辑" 
                :checked="instanceDetailTab === 'path'" 
                @change="instanceDetailTab = 'path'" />

              <!-- 路径编辑 Tab -->
              <div class="daisy-tab-content p-4 border-base-300" v-if="instanceDetailTab === 'path'">
                <!-- 初始速度设置区域 -->
                <div class="mb-4 p-3 rounded-lg">
                  <h4 class="text-sm font-medium mb-3 text-gray-700">初始速度设置
                    <!-- info图标 -->
                    <div class="daisy-tooltip" data-tip="设置实例初始的速度值。初始速度默认是0">
                      <i class="fa-solid fa-circle-info"></i>
                    </div>
                  </h4>
                  <div class="grid grid-cols-1 gap-2">
                                          <div class="form-control mb-2">
                          <!-- <label class="daisy-label py-1">
                            <span class="daisy-label-text text-sm">初始速度</span>
                          </label> -->
                          <input class="daisy-input daisy-input-sm w-full" 
                                 v-model="editingRunStyle.speed0" 
                                 @change="handleSaveRunStyle"
                                 placeholder="请输入初始速度">
                      </div>
                      <!-- <div class="form-control mb-2">
                          <label class="daisy-label py-1">
                            <span class="daisy-label-text text-sm">步长设置</span>
                          </label>
                          <input class="daisy-input daisy-input-sm w-full" v-model="editingRunStyle.ncycles">
                      </div> -->
                    </div>
                </div>
                
                <!-- 路径编辑区域 -->
                <div class="mb-4">
                  <h4 class="text-sm font-medium mb-3 text-gray-700">路径管理</h4>
                  
                  <!-- 地图操作工具区域 -->
                  <div v-if="route.query.type === 'edit'"  class="mb-3 p-3 rounded-lg bg-blue-50 border border-blue-200">
                    <div class="flex items-center justify-between">
                      <div class="flex items-center space-x-2">
                        <i class="fa-solid fa-info-circle text-blue-500"></i>
                        <span class="text-sm text-blue-700">点击此按钮，可在地图上增删或移动路径。</span>
                      </div>
                      <operateFunctionUpdateCesiumEntity 
                        :simulationId="route.query.simulationSig" />
                    </div>
                  </div>
                  
                  <div class="flex justify-between items-center mb-2">
                    <div class="flex-1">
                      <a-select
                        v-model:value="waypointsIndexActiveSelect"
                        class="w-full max-w-xs"
                        placeholder="选择路径"
                        :dropdownStyle="{ zIndex: 2147483647 }"
                        :disabled="!selectedInstance?.waypoints || selectedInstance.waypoints.length === 0 || heartbeat || !hasEditPermission || props.currentMode === 'run'"
                        @change="handleWaypointsIndexChange"
                      >
                        <a-select-option v-for="(item, index) in selectedInstance.waypoints" :key="item?.wpsKey || index" :value="index">
                          <div class="flex items-center justify-between gap-2">
                            <span class="truncate">路径{{index+1}} - {{item?.wpsKey}}</span>
                            <a-button
                              type="text"
                              danger
                              size="small"
                              @mousedown.prevent
                              @click.stop="handleDeletePathByIndex(index)"
                              :disabled="index === waypointsIndexActive || selectedInstance.waypoints.length <= 1 || heartbeat || !hasEditPermission || props.currentMode === 'run'"
                            >
                              <i class="fa-solid fa-trash"></i>
                            </a-button>
                          </div>
                        </a-select-option>
                      </a-select>
                    </div>
                    <div class="flex space-x-1">
                      <!-- <button class="daisy-btn daisy-btn-sm daisy-btn-error" title="删除该路径" @click="handleDeletePath" :disabled="!selectedInstance?.waypoints || selectedInstance.waypoints.length <= 1 || waypointsIndexActive === -1 || heartbeat || !hasEditPermission || props.currentMode === 'run'">
                        <i class="fa-solid fa-trash"></i>
                      </button> -->
                      <button class="daisy-btn daisy-btn-sm daisy-btn-primary" title="闭合路径" @click="handleClosePath" :disabled="!selectedInstance?.waypoints || waypointsIndexActive === -1 || (selectedInstance.waypoints[waypointsIndexActive]?.wps || []).length < 3 || heartbeat || !hasEditPermission || props.currentMode === 'run'">
                        <i class="fa-solid fa-route"></i>
                      </button>
                      <button class="daisy-btn daisy-btn-sm daisy-btn-success" title="上传GeoJson文件" @click="handleUploadPath" :disabled="!selectedInstance?.waypoints || waypointsIndexActive === -1 || heartbeat || !hasEditPermission || props.currentMode === 'run'">
                        <i class="fa-solid fa-upload"></i>
                      </button>
                    </div>
                  </div>
                  
                  <div class="space-y-2 mt-3">
                    <div v-if="!selectedInstance.waypoints || selectedInstance.waypoints.length === 0 || waypointsIndexActive === -1" 
                         class="text-center py-6 text-gray-500 border border-dashed border-gray-300 rounded-lg">
                      暂无路径点数据，请添加路径或上传路径文件
                    </div>
                    
                    <template v-else>
                      <div class="overflow-x-auto">
                        <table class="daisy-table w-full">
                          <thead>
                            <tr>
                              <th></th>
                              <th>经度</th>
                              <th>纬度</th>
                              <th>高度(m)</th>
                              <th>参考高</th>
                              <th>操作</th>
                            </tr>
                          </thead>
                          <tbody>
                            <tr v-for="(waypoint, idx) in selectedInstance.waypoints[waypointsIndexActive]?.wps"
                                :key="idx"
                                @click="handleSelectWaypointRow(idx)"
                                :class="{'bg-red-100': selectedWaypointRowIndex === idx}"
                                style="cursor: pointer;">
                              <td class="text-center w-1">{{ idx + 1 }}</td>
                              <td class="w-30">
                                <input type="number" step="0.000001" 
                                       v-model="waypoint.wpsCore[0]" 
                                       @blur="changeWayPointLine(selectedInstance.waypoints[waypointsIndexActive], 1, Number(waypoint.wpsCore[0]).toFixed(6), idx)"
                                       :min="-180" :max="180"
                                       class="daisy-input daisy-input-bordered daisy-input-sm w-full" />
                              </td>
                              <td class="w-30">
                                <input type="number" step="0.000001" 
                                       v-model="waypoint.wpsCore[1]" 
                                       @blur="changeWayPointLine(selectedInstance.waypoints[waypointsIndexActive], 2, Number(waypoint.wpsCore[1]).toFixed(6), idx)"
                                       :min="-90" :max="90"
                                       class="daisy-input daisy-input-bordered daisy-input-sm w-full" />
                              </td>
                              <td class="w-20">
                                <input type="number" step="1" 
                                       v-model="waypoint.wpsCore[2]" 
                                       @blur="changeWayPointLine(selectedInstance.waypoints[waypointsIndexActive], 3, Number(waypoint.wpsCore[2]).toFixed(2), idx)"
                                       :min="-3000"
                                       class="daisy-input daisy-input-bordered daisy-input-sm w-full" />
                              </td>
                              <td>
                                <select class="daisy-select daisy-select-bordered daisy-select-sm w-full" 
                                        v-model="waypoint.wpsCore[3]"
                                        @change="changeWayPointLine(selectedInstance.waypoints[waypointsIndexActive], 4, waypoint.wpsCore[3], idx)">
                                  <option disabled selected>请选择参考高</option>
                                  <option :value="0">参考海面</option>
                                  <option :value="1">参考地面</option>
                                </select>
                              </td>
                              <td>
                                <button 
                                  class="daisy-btn daisy-btn-xs daisy-btn-error" 
                                  title="删除该路径点" 
                                  @click.stop="removeWaypoint(idx)"
                                  :disabled="simulationStatus !== 'Unstart' || !hasEditPermission || props.currentMode === 'run'">
                                  <i class="fa-solid fa-trash"></i>
                                </button>
                              </td>
                            </tr>
                          </tbody>
                        </table>
                      </div>
                      <div class="flex justify-center mt-4">
                        <button class="daisy-btn daisy-btn-sm daisy-btn-primary" title="添加路径点" @click="addWaypoint">
                          <i class="fa-solid fa-plus"></i>
                        </button>
                      </div>
                    </template>
                  </div>
                </div>
              </div>
              <input v-if="selectedInstance?.agentType !== 'Weather'" type="radio" name="instance_detail_tabs" class="daisy-tab" aria-label="通信协议"  :checked="instanceDetailTab === 'comms'" @change="instanceDetailTab = 'comms'" />
              <!-- 通信协议 Tab -->
              <div class="daisy-tab-content p-4 border-base-300" v-if="instanceDetailTab === 'comms'">
                <div class="mb-4">
                  <!-- <h3 class="text-sm font-medium mb-2">协议栈配置</h3> -->
                  <CommVersion />
                </div>
              </div>
              <input v-if="selectedInstance?.agentType !== 'Weather'" type="radio" name="instance_detail_tabs" class="daisy-tab" aria-label="感知域" 
                :checked="instanceDetailTab === 'radar'" 
                @change="instanceDetailTab = 'radar'" />
              <!-- 感知域 Tab -->
              <div class="daisy-tab-content p-4 border-base-300" v-if="instanceDetailTab === 'radar'">
                <MapGeojsonTree_Domain />
              </div>
              <input v-if="selectedInstance?.agentType !== 'Weather'" type="radio" name="instance_detail_tabs" class="daisy-tab" aria-label="动作板" 
                :checked="instanceDetailTab === 'action'" 
                @change="instanceDetailTab = 'action'" />
              <!-- 动作板 Tab -->
              <div class="daisy-tab-content p-4 border-base-300" v-if="instanceDetailTab === 'action'">
                <!-- 动作列表 -->
                 <!-- 选择动作显示动作输入参数弹窗结束 -->
                <!-- <cesiumEditEntity @getDrawWayPointValue="getDrawWayPointValue" ref="editCesium">
                </cesiumEditEntity> -->
                <div class="mb-4">
                  <h3 class="text-sm font-medium mb-2">可执行动作</h3>
                  <div class="flex flex-wrap gap-2">
                    <div v-for="(item, index) in exampleActionList" 
                         :key="index"
                         class="action-button"
                         :class="{ 'action-selected': item.isSelected }"
                         @click="triggerAction(item, index)">
                      <div class="daisy-tooltip" :data-tip="item.axnNameI18n">
                        <button class="daisy-btn daisy-btn-sm p-2" :class="{ 'daisy-btn-primary': item.isSelected }">
                          <img :src="item.axnIcon" 
                               v-if="item.axnIcon" 
                               :alt="item.axnNameI18n"
                               class="w-5 h-5">
                          <img src="/img/defaultAxn.png" 
                               v-else 
                               :alt="item.axnNameI18n + '(默认图标)'"
                               class="w-5 h-5">
                               {{item.axnNameI18n}}
                        </button>
                      </div>
                    </div>
                  </div>
                </div>

                <!-- 动作参数设置 -->
                <div v-if="showActionVardefs && actionVardefsListForm.length > 0" class="border-t pt-4">
                  <h3 class="text-sm font-medium mb-3">动作参数设置</h3>
                  <div class="space-y-3">
                    <div v-for="(item, index) in actionVardefsListForm" :key="index">
                      <div class="form-control">
                        <label class="daisy-label py-1">
                          <span class="daisy-label-text text-sm">{{ item.varNameI18n }}</span>
                        </label>
                        
                        <!-- Location 类型参数 -->
                        <div v-if="item.varType == 'Location'">
                          <div v-if="item.varDefault.length > 0" class="space-y-2">
                            <!-- 显示坐标信息的表单 -->
                            <div class="daisy-card daisy-card-compact bg-base-200 p-3">
                              <div class="grid grid-cols-1 gap-2">
                                <div class="form-control">
                                  <label class="daisy-label py-1">
                                    <span class="daisy-label-text text-xs">经度</span>
                                  </label>
                                  <input type="number" 
                                         step="0.000001"
                                         :value="getLocationLongitude(item)"
                                         @change="(e) => handleLocationChange(item, 'longitude', e.target.value)"
                                         class="daisy-input daisy-input-bordered daisy-input-xs w-full" 
                                         placeholder="请输入经度" />
                                </div>
                                <div class="form-control">
                                  <label class="daisy-label py-1">
                                    <span class="daisy-label-text text-xs">纬度</span>
                                  </label>
                                  <input type="number" 
                                         step="0.000001"
                                         :value="getLocationLatitude(item)"
                                         @change="(e) => handleLocationChange(item, 'latitude', e.target.value)"
                                         class="daisy-input daisy-input-bordered daisy-input-xs w-full" 
                                         placeholder="请输入纬度" />
                                </div>
                                <div class="form-control">
                                  <label class="daisy-label py-1">
                                    <span class="daisy-label-text text-xs">高度</span>
                                  </label>
                                  <input type="number" 
                                         step="1"
                                         :value="getLocationHeight(item)"
                                         @change="(e) => handleLocationChange(item, 'height', e.target.value)"
                                         class="daisy-input daisy-input-bordered daisy-input-xs w-full" 
                                         placeholder="请输入高度" />
                                </div>
                              </div>
                            </div>
                            
                            <div class="flex gap-2">
                              <button class="daisy-btn daisy-btn-sm daisy-btn-error w-full" 
                                      @click="removePoint(item)">
                                删除该点
                              </button>
                            </div>
                          </div>
                          
                          <button v-else 
                                  class="daisy-btn daisy-btn-sm daisy-btn-primary w-full" 
                                  @click="checkPointPostiion(item)">
                            选择目标点
                          </button>
                        </div>
                        
                        <!-- Waypoints 类型参数 -->
                        <div v-else-if="item.varType == 'Waypoints'" class="space-y-2">
                          <div class="grid grid-cols-2 gap-2">
                            <select v-model="item.checkWayKey" 
                                    class="daisy-select daisy-select-bordered daisy-select-sm w-full"
                                    @focus="getAgentWaypoints(item)" 
                                    @change="handleChangeWaypoint(item)">
                              <option value="">请选择路径</option>
                              <option v-for="(itemWay, idx) in actionWayList" 
                                      :key="idx" 
                                      :value="itemWay.wpsKey">
                                路径{{ idx + 1 }}
                              </option>
                            </select>
                            <select v-model="checkDrawLines" 
                                    class="daisy-select daisy-select-bordered daisy-select-sm w-full"
                                    @change="addWayPoint(item, checkDrawLines)">
                              <option value="">规划路径</option>
                              <option :value="1">绘制路径</option>
                              <option :value="2">绘制闭合路径</option>
                            </select>
                          </div>
                          
                          <!-- 路径点表格 -->
                          <div v-if="item.wayPointsDataSource?.length > 0" class="overflow-x-auto">
                            <table class="daisy-table daisy-table-zebra daisy-table-xs w-full">
                              <thead>
                                <tr>
                                  <th>经度</th>
                                  <th>纬度</th>
                                  <th>高度</th>
                                </tr>
                              </thead>
                              <tbody>
                                <tr v-for="(record, ridx) in item.wayPointsDataSource" :key="ridx">
                                  <td>
                                    <input type="number" 
                                           step="0.000001"
                                           v-model="record.longitude"
                                           @change="(e) => handleWaypointChange(item, record, 'longitude', e.target.value)"
                                           class="daisy-input daisy-input-bordered daisy-input-xs w-full" />
                                  </td>
                                  <td>
                                    <input type="number" 
                                           step="0.000001"
                                           v-model="record.latitude"
                                           @change="(e) => handleWaypointChange(item, record, 'latitude', e.target.value)"
                                           class="daisy-input daisy-input-bordered daisy-input-xs w-full" />
                                  </td>
                                  <td>
                                    <input type="number" 
                                           step="1"
                                           v-model="record.height"
                                           @change="(e) => handleWaypointChange(item, record, 'height', e.target.value)"
                                           class="daisy-input daisy-input-bordered daisy-input-xs w-full" />
                                  </td>
                                </tr>
                              </tbody>
                            </table>
                          </div>
                        </div>
                        
                        <!-- Number 类型参数 -->
                        <input v-else-if="item.varType == 'Number'" 
                               type="number"
                               placeholder="请输入参数"
                               v-model="item.varDefault[0]" 
                               class="daisy-input daisy-input-bordered daisy-input-sm w-full" />
                        
                        <!-- Integer 类型参数 -->
                        <input v-else-if="item.varType == 'Integer'" 
                               type="number"
                               step="1"
                               placeholder="请输入参数"
                               v-model="item.varDefault[0]" 
                               class="daisy-input daisy-input-bordered daisy-input-sm w-full" />

                        <!-- String 类型参数 -->
                        <div v-else-if="isStringActionParam(item)" class="flex gap-2">
                          <input type="text"
                                 placeholder="请输入参数"
                                 v-model="item.varDefault[0]"
                                 @change="changeLocation(item)"
                                 class="daisy-input daisy-input-bordered daisy-input-sm flex-1 min-w-0" />
                          <button class="daisy-btn daisy-btn-sm daisy-btn-square"
                                  :class="{ 'daisy-btn-primary': equipmentPickParam === item }"
                                  title="在地图中点选装备获取"
                                  @click="startEquipmentPickFromMap(item)">
                            <i class="fa-solid fa-crosshairs"></i>
                          </button>
                        </div>
                        
                        <!-- 其他类型参数 -->
                        <input v-else 
                               type="text"
                               placeholder="请输入参数"
                               v-model="item.varDefault[0]" 
                               @change="changeLocation(item)"
                               class="daisy-input daisy-input-bordered daisy-input-sm w-full" />
                      </div>
                    </div>
                  </div>
                </div>
                <!-- 执行按钮 -->
                <div class="flex justify-end mt-4">
                    <button @click="handlExecuteAction" 
                            :disabled="handleActionLoading || !checkActionData || route.query.simulationStatus === 'Unstart'"
                            class="daisy-btn daisy-btn-primary daisy-btn-sm">
                      <span v-if="handleActionLoading" class="daisy-loading daisy-loading-spinner daisy-loading-xs"></span>
                      执行
                    </button>
                  </div>
              </div>
            </div>
          </div>
        </div>
      </div>
    </div>
    
    <!-- cesiumEditEntity 路径绘制组件 -->
    <cesiumEditEntity :wayPointViewer="wayPointViewer" v-if="wayPointViewer" :openScenarios="openScenarios"
        @getDrawWayPointValue="getDrawWayPointValue" ref="editCesium">
    </cesiumEditEntity>
  </div>
</template>

<script setup>
import { ref, defineEmits, onMounted, onUnmounted, watch, toRefs, nextTick, computed } from 'vue';
import { useRoute,useRouter } from 'vue-router';
import { useStore } from 'vuex';
import { message, Modal } from 'ant-design-vue';
import { getInstanceBySId, getAgentInstByParentId, deleteInstInSimulation, getAgentPatternById, getCampByUser, getInstByPatternId,
  updateAgentPattern, updateWayPoint, deleteWayPoint, getActionByAgentId, getPatternByAgentId, saveWayPoint, updateWpsActivate,PoiCmd, deleteWeatherModel, updateWeatherModel, deleteSimulationBuild, deleteSimulationElevationAsset } from '../../utils/cesium';
import { parseWeatherModelVars } from '../../utils/weatherModels.js';
import { getElevationAssetSig, unwrapElevationAsset } from '../simModelLib/elevationAssetBounds.js';
import cesiumEditEntity from '../cesiumVue/cesiumEditEntity.vue';
import CommVersion from '../CommVersion.vue';
import MapGeojsonTree_Domain from '../cesiumVue/MapGeojsonTree_Domain.vue';
import operateFunctionUpdateCesiumEntity from '../cesiumVue/operateFunction_updateCesiumEntity.vue';
import { updateFllowDialog, createPoint, createLabel, createPrimitiveLine, trackRuntimePrimitive } from '../../assets/js/cesiumCreateAgent.js';
import { getAgentRuntimeState, getAttachAgents } from '../../utils/agentModule.js';
import { isLaunchAction, shouldAutoTrackAction } from '../../utils/actionViewPolicy.js';
import { completeLaunchActionParams, completeTargetLocationActionParams } from '../../utils/launchActionParams.js';
import { collectRuntimeStateRemovals } from '../../utils/runtimeLifecycleEvents.js';
import {
  buildConfiguredAgentTree,
  countAgentTreeNodes,
  flattenRuntimeAgentTree,
  promoteSeparatedAgents,
  reconcileRuntimeAgentTree
} from '../../utils/runtimeAgentTree.js';

const route = useRoute();
const router = useRouter();
const store = useStore(); // 获取 Vuex store 实例

const emit = defineEmits([
  'instanceEdit', 
  'collapseChange',
  'instanceSelect',
  'weather-model-added',
  'build-model-changed',
  'elevation-assets-changed'
]);

const props = defineProps({
  CampList: {
    type: Map,
    default: () => new Map()
  },
  patternDataDetails: {
    type: Object,
    default: () => {}
  },
  scenarioForm: {
    type: Object,
    default: () => {}
  },
  currentMode: {
    type: String,
    default: 'edit'
  }
});

// 状态变量
const isCollapsed = ref(false);
const contextMenuVisible = ref(false);
const contextMenuStyle = ref({
  top: '0px',
  left: '0px'
});
const simulationStatus = ref(null);
const contextMenuInstance = ref(null);
const selectedInstance = ref(null);
const showInstanceDetail = ref(false);
const instanceDetailTab = ref('basic');

// 新增：描述展开状态
const isDescriptionExpanded = ref(false);

// 新增：业务参数数据
const businessParams = ref({
  instanceName: {
    showOnLabel: true,
    value: ''
  },
  coordinates: {
    showOnLabel: true,
    value: ''
  },
  speed: {
    showOnLabel: false, // 修改为false，与标牌初始显示保持一致
    value: 0
  },
  customParams: []
});

// 从runExampleList添加的变量
const runExampleListData = ref([]);
const selectedAgentId = ref([]);
const checkCampSig = ref(null);
const campSig = ref('');
const totalCount = ref(0);
const isRunningStatus = (status) => Boolean(status && status !== 'Unstart');
const heartbeat = ref(isRunningStatus(store.getters.getSimulationStatus));
let campList = ref(new Map());
let patternData = ref([])
// 将所有实例分类整合到一个对象中
const instanceCategories = ref({});

// 实例组展开/折叠状态
const instanceGroups = ref({});
// 子实例展开/折叠状态
const expandedInstances = ref({});

const getCategoryChildren = (categoryData) => {
  return Array.isArray(categoryData?.children) ? categoryData.children : [];
};

const getInstanceChildren = (instance) => {
  return Array.isArray(instance?.children) ? instance.children : [];
};

const formatSpeed = (speed) => {
  const value = Number(speed);
  return Number.isFinite(value) ? value.toFixed(2) : '0.00';
};

// 当前选中的路径索引
const waypointsIndexActive = ref(-1);
const selectedWaypointRowIndex = ref(-1);
const waypointsIndexActiveSelect = computed({
  get () {
    return waypointsIndexActive.value === -1 ? undefined : waypointsIndexActive.value;
  },
  set (v) {
    waypointsIndexActive.value = v === undefined || v === null ? -1 : v;
  }
});

const handleDeletePathByIndex = (index) => {
  if (!selectedInstance.value) {
    message.warning('请先选择要删除的路径');
    return;
  }

  if (!selectedInstance.value.waypoints || selectedInstance.value.waypoints.length <= 1) {
    message.warning('至少需要保留一条路径');
    return;
  }

  const target = selectedInstance.value.waypoints[index];
  if (!target) {
    message.warning('请先选择要删除的路径');
    return;
  }

  deleteWayPoint({
    agentId: selectedInstance.value.key,
    patternSig: editingRunStyle.value.patternSigRef || '',
    wpsKey: target.wpsKey
  }).then(res => {
    if (res.code === 200) {
      selectedInstance.value.waypoints.splice(index, 1);
      if (waypointsIndexActive.value === index) {
        if (waypointsIndexActive.value >= selectedInstance.value.waypoints.length) {
          waypointsIndexActive.value = selectedInstance.value.waypoints.length - 1;
        }
      } else if (waypointsIndexActive.value > index) {
        waypointsIndexActive.value = waypointsIndexActive.value - 1;
      }
      message.success('已删除路径');
      store.commit('SET_updateInstanceTree', store.getters.getUpdateInstanceTree + 1);
    } else {
      message.error(res.message || '删除路径失败');
    }
  }).catch(err => {
    console.error('删除路径错误:', err);
    message.error('删除路径失败');
  });
};

// 动作相关数据
const exampleActionList = ref([]);
const actionVardefsListForm = ref([]);
const showActionVardefs = ref(false);
const checkActionData = ref(null);
const handleActionLoading = ref(false);
const actionWayList = ref([]);
const checkDrawLines = ref(null);
const runPatternData = ref(null);
const openScenarios = ref('');
const equipmentPickParam = ref(null);
const equipmentPickHandler = ref(null);
let equipmentPickPreviousCursor = '';
const launchSeparationMonitors = new Map();

const clearLaunchSeparationMonitor = (agentId) => {
  const timeoutId = launchSeparationMonitors.get(agentId);
  if (timeoutId) clearTimeout(timeoutId);
  launchSeparationMonitors.delete(agentId);
};

const monitorLaunchSeparation = (agentId) => {
  clearLaunchSeparationMonitor(agentId);
  const separatedAgentIds = store.getters.getSeparateInstanceList;
  if (Array.isArray(separatedAgentIds) && separatedAgentIds.map(String).includes(agentId)) {
    message.success('导弹已脱离并开始飞行');
    return;
  }
  const timeoutId = setTimeout(() => {
    launchSeparationMonitors.delete(agentId);
    message.warning(`实例 ${agentId} 的发射指令已提交，但20秒内未收到脱离状态`);
  }, 20000);
  launchSeparationMonitors.set(agentId, timeoutId);
};

watch(() => store.getters.getSeparateInstanceList, (separatedAgentIds) => {
  if (!Array.isArray(separatedAgentIds)) return;
  separatedAgentIds.map(String).forEach(agentId => {
    if (!launchSeparationMonitors.has(agentId)) return;
    clearLaunchSeparationMonitor(agentId);
    message.success('导弹已脱离并开始飞行');
  });
}, { deep: true });

const getActionWaypointsScopeKey = () => {
  const simulationSig = openScenarios.value || route.query.simulationSig || '';
  const agentId = selectedInstance.value?.key || '';
  if (!simulationSig || !agentId) return null;
  return `${simulationSig}::${agentId}`;
};

const getActionWaypointsDraftForCurrentAgent = () => {
  const scopeKey = getActionWaypointsScopeKey();
  if (!scopeKey) return null;
  return store.getters.getActionWaypointsDraft?.[scopeKey] || null;
};

const upsertActionWaypointsDraft = (wpsKey, wps, isTemp) => {
  const scopeKey = getActionWaypointsScopeKey();
  if (!scopeKey) return;
  store.commit('UPSERT_actionWaypointsDraft', { scopeKey, wpsKey, wps, isTemp });
};

const createTempWpsKey = () => `temp_${Date.now()}_${Math.random().toString(16).slice(2)}`;

const applyActionWaypointsDraftToList = (baseList) => {
  const draft = getActionWaypointsDraftForCurrentAgent();
  const list = Array.isArray(baseList) ? baseList : [];
  if (!draft) return list;

  const existingKeys = new Set();
  const merged = list.map(w => {
    const wpsKey = w?.wpsKey;
    if (wpsKey) existingKeys.add(wpsKey);
    const d = wpsKey ? draft[wpsKey] : null;
    if (!d) return w;
    return { ...w, wps: d.wps };
  });

  for (const [wpsKey, d] of Object.entries(draft)) {
    if (!d?.isTemp) continue;
    if (existingKeys.has(wpsKey)) continue;
    merged.push({ wpsKey, wps: d.wps, isTemp: true });
  }

  return merged;
};

const clearActionWaypointGraphics = (agentId) => {
  if (!agentId || !window.$viewer) return;

  for (let nn = 0; nn < 999; nn++) {
    const pid = agentId + 'linePointEntity' + nn;
    const lid = pid + 'label';
    if (window.$viewer.entities.getById(pid)) {
      window.$viewer.entities.removeById(pid);
    }
    if (window.$viewer.entities.getById(lid)) {
      window.$viewer.entities.removeById(lid);
    }
  }
  if (window.$viewer.entities.getById(agentId + 'lineEntity')) {
    window.$viewer.entities.removeById(agentId + 'lineEntity');
  }

  try {
    const primitiveModels = store.getters.getPrimitiveModel;
    const pointColl = store.getters.getPointPrimitiveColl;
    const labelColl = store.getters.getLabelPrimitiveColl;
    const lineColl = store.getters.getLinePrimitiveColl;
    const line = primitiveModels.get(agentId + 'lineEntity');
    if (line && lineColl) {
      lineColl.remove(line);
      primitiveModels.delete(agentId + 'lineEntity');
    }
    for (let i = 0; i < 999; i++) {
      const pid = agentId + 'linePointEntity' + i;
      const lid = pid + 'label';
      const p = primitiveModels.get(pid);
      const l = primitiveModels.get(lid);
      if (p && pointColl) {
        pointColl.remove(p);
        primitiveModels.delete(pid);
      }
      if (l && labelColl) {
        labelColl.remove(l);
        primitiveModels.delete(lid);
      }
    }
  } catch (err) {
    console.warn('清理 primitives 路径对象失败', err);
  }
};

const updateActionWaypointGraphics = (agentId, wps) => {
  if (!agentId || !Array.isArray(wps) || !window.$viewer) return;

  const primitiveModels = store.getters.getPrimitiveModel;
  const pointColl = store.getters.getPointPrimitiveColl;
  const labelColl = store.getters.getLabelPrimitiveColl;

  const positions = wps.map(wp => Cesium.Cartesian3.fromDegrees(
    Number(wp?.wpsCore?.[0]),
    Number(wp?.wpsCore?.[1]),
    Number(wp?.wpsCore?.[2] ?? 0)
  ));

  for (let i = 0; i < positions.length; i++) {
    const pos = positions[i];
    const pid = agentId + 'linePointEntity' + i;
    const lid = pid + 'label';

    const p = primitiveModels.get(pid);
    if (p) {
      p.position = pos;
    } else {
      createPoint(pos, pid, true, Cesium.Color.BLUE);
    }

    const l = primitiveModels.get(lid);
    if (l) {
      l.position = pos;
    } else {
      createLabel(pos, i, lid, 'linePointLabelNum', true);
    }
  }

  const lineId = agentId + 'lineEntity';
  const line = primitiveModels.get(lineId);
  if (line) {
    line.positions = positions;
  } else {
    createPrimitiveLine(lineId, positions, Cesium.Color.YELLOW, true);
  }

  for (let i = positions.length; i < 999; i++) {
    const pid = agentId + 'linePointEntity' + i;
    const lid = pid + 'label';
    const p = primitiveModels.get(pid);
    const l = primitiveModels.get(lid);
    if (!p && !l) break;
    if (p && pointColl) {
      pointColl.remove(p);
      primitiveModels.delete(pid);
    }
    if (l && labelColl) {
      labelColl.remove(l);
      primitiveModels.delete(lid);
    }
  }
  const entityLine = window.$viewer.entities.getById(lineId);
  if (entityLine?.polyline) {
    entityLine.polyline.positions = positions;
  }
};

// cesiumEditEntity 相关数据
const wayPointViewer = ref(null);
const editCesium = ref(null);
const tooltipEntity = ref(null);
const handler = ref(null);
const drawType = ref(null);
const drawData = ref(null);
let isDrawing = ref(false);
let isMineScenario = ref()
const isSimulationTagOne = computed(() => route.query.simulationTag === '1' || route.query.simulationTag === 1)
const isAdmin = computed(() => {
  const rn = store.getters.getUserPermission
  return rn && ['管理员','超级管理员'].includes(String(rn).trim())
})
const hasEditPermission = computed(() => {
  if (isSimulationTagOne.value) {
    return !!isAdmin.value
  }
  return !!isMineScenario.value
})

let simulationData = toRefs(props).scenarioForm
const CAMERA_FOLLOW_DEFAULT_RANGE = 5000;
const CAMERA_FOLLOW_MIN_RANGE = 800;
const CAMERA_FOLLOW_MAX_RANGE = 12000;
const CAMERA_FOLLOW_RETRY_LIMIT = 12;
const CAMERA_FOLLOW_POSITION_EPSILON = 0.01;
let cameraFollowState = null;
let cameraFollowRetryTimer = null;
let cameraFollowPausedForMapPick = null;

const isFiniteCartesian = (position) => {
  return position
    && Number.isFinite(position.x)
    && Number.isFinite(position.y)
    && Number.isFinite(position.z);
};

const cloneCartesian = (position) => {
  return isFiniteCartesian(position) ? Cesium.Cartesian3.clone(position, new Cesium.Cartesian3()) : null;
};

const getPrimitivePosition = (primitive) => {
  if (!primitive) return null;
  try {
    if (primitive.modelMatrix) {
      return Cesium.Matrix4.getTranslation(primitive.modelMatrix, new Cesium.Cartesian3());
    }
    if (primitive.position?.getValue) {
      return primitive.position.getValue(window.$viewer?.clock?.currentTime || Cesium.JulianDate.now());
    }
    if (primitive.position) {
      return primitive.position;
    }
    if (primitive.boundingSphere?.center) {
      return primitive.boundingSphere.center;
    }
  } catch (error) {
    console.warn('获取相机跟随目标位置失败:', error);
  }
  return null;
};

const getCameraFollowTarget = (entityKey) => {
  if (!entityKey) return null;
  const modelList = store.getters.getPrimitiveModel;
  let targetKey = entityKey;
  let primitive = modelList.get(targetKey);

  if (!primitive) {
    const parentEntityKey = findParentEntity(entityKey);
    if (parentEntityKey) {
      targetKey = parentEntityKey;
      primitive = modelList.get(targetKey);
    }
  }

  return primitive ? { primitive, targetKey } : null;
};

const getCameraFollowRange = (primitive) => {
  const radius = Number(primitive?.boundingSphere?.radius);
  if (!Number.isFinite(radius) || radius <= 0) {
    return CAMERA_FOLLOW_DEFAULT_RANGE;
  }
  return Math.min(
    CAMERA_FOLLOW_MAX_RANGE,
    Math.max(CAMERA_FOLLOW_MIN_RANGE, radius * 12)
  );
};

const getDefaultCameraFollowDestination = (position, primitive) => {
  try {
    const cartographic = Cesium.Cartographic.fromCartesian(position);
    if (!cartographic) return position;
    const range = getCameraFollowRange(primitive);
    return Cesium.Cartesian3.fromRadians(
      cartographic.longitude,
      cartographic.latitude,
      (Number.isFinite(cartographic.height) ? cartographic.height : 0) + range
    );
  } catch {
    return position;
  }
};

const getCameraFollowSwitchOffset = (targetPosition) => {
  if (!window.$viewer || !cameraFollowState?.lastTargetPosition || !isFiniteCartesian(targetPosition)) {
    return null;
  }
  try {
    const offset = Cesium.Cartesian3.subtract(
      window.$viewer.camera.positionWC || window.$viewer.camera.position,
      cameraFollowState.lastTargetPosition,
      new Cesium.Cartesian3()
    );
    return isFiniteCartesian(offset) && Cesium.Cartesian3.magnitude(offset) > CAMERA_FOLLOW_POSITION_EPSILON
      ? offset
      : null;
  } catch {
    return null;
  }
};

const updateCameraFollow = () => {
  if (!cameraFollowState?.active || !window.$viewer) return;
  const target = getCameraFollowTarget(cameraFollowState.entityKey);
  const position = getPrimitivePosition(target?.primitive);
  if (!isFiniteCartesian(position)) return;

  try {
    const currentPosition = cloneCartesian(position);
    if (!cameraFollowState.lastTargetPosition) {
      cameraFollowState.lastTargetPosition = currentPosition;
      return;
    }

    const delta = Cesium.Cartesian3.subtract(
      currentPosition,
      cameraFollowState.lastTargetPosition,
      new Cesium.Cartesian3()
    );

    cameraFollowState.lastTargetPosition = currentPosition;
    if (Cesium.Cartesian3.magnitude(delta) <= CAMERA_FOLLOW_POSITION_EPSILON) return;

    const camera = window.$viewer.camera;
    const nextCameraPosition = Cesium.Cartesian3.add(
      camera.positionWC || camera.position,
      delta,
      new Cesium.Cartesian3()
    );
    camera.setView({
      destination: nextCameraPosition,
      orientation: {
        heading: camera.heading,
        pitch: camera.pitch,
        roll: camera.roll
      }
    });
    window.$viewer.scene?.requestRender?.();
  } catch (error) {
    console.warn('更新相机跟随失败:', error);
  }
};

const stopCameraFollow = () => {
  if (cameraFollowRetryTimer) {
    clearTimeout(cameraFollowRetryTimer);
    cameraFollowRetryTimer = null;
  }
  const viewer = window.$viewer;
  if (viewer?.scene?.preRender && cameraFollowState?.active) {
    viewer.scene.preRender.removeEventListener(updateCameraFollow);
  }
  cameraFollowState = null;
  try {
    if (viewer) {
      viewer.trackedEntity = undefined;
      viewer.camera.lookAtTransform(Cesium.Matrix4.IDENTITY);
    }
  } catch (error) {
    console.warn('取消相机跟随失败:', error);
  }
};

const startCameraFollowSelectedEntity = (entityKey, retryCount = 0, options = {}) => {
  if (!entityKey || !window.$viewer) return;
  const target = getCameraFollowTarget(entityKey);
  const targetPosition = getPrimitivePosition(target?.primitive);
  if (!target?.primitive || !isFiniteCartesian(targetPosition)) {
    if (retryCount < CAMERA_FOLLOW_RETRY_LIMIT) {
      if (cameraFollowRetryTimer) clearTimeout(cameraFollowRetryTimer);
      cameraFollowRetryTimer = setTimeout(() => {
        startCameraFollowSelectedEntity(entityKey, retryCount + 1, options);
      }, 250);
    } else {
      console.warn(`未找到可跟随的模型实体: ${entityKey}`);
    }
    return;
  }

  const viewer = window.$viewer;
  const preserveCurrentView = options?.preserveCurrentView === true;
  const previousOffset = getCameraFollowSwitchOffset(targetPosition);
  stopCameraFollow();
  const initialDestination = preserveCurrentView
    ? Cesium.Cartesian3.clone(viewer.camera.positionWC || viewer.camera.position, new Cesium.Cartesian3())
    : previousOffset
    ? Cesium.Cartesian3.add(targetPosition, previousOffset, new Cesium.Cartesian3())
    : getDefaultCameraFollowDestination(targetPosition, target.primitive);
  const initialOrientation = preserveCurrentView
    ? {
        heading: viewer.camera.heading || 0,
        pitch: Number.isFinite(viewer.camera.pitch) ? viewer.camera.pitch : Cesium.Math.toRadians(-55),
        roll: viewer.camera.roll || 0
      }
    : previousOffset
    ? {
        heading: viewer.camera.heading || 0,
        pitch: Number.isFinite(viewer.camera.pitch) ? viewer.camera.pitch : Cesium.Math.toRadians(-55),
        roll: viewer.camera.roll || 0
      }
    : {
        heading: 0,
        pitch: Cesium.Math.toRadians(-90),
        roll: 0
      };

  try {
    viewer.trackedEntity = undefined;
    viewer.camera.lookAtTransform(Cesium.Matrix4.IDENTITY);
    viewer.camera.setView({
      destination: initialDestination,
      orientation: initialOrientation
    });
  } catch (error) {
    console.warn('初始化相机跟随视角失败:', error);
  }

  cameraFollowState = {
    active: true,
    entityKey,
    targetKey: target.targetKey,
    lastTargetPosition: cloneCartesian(targetPosition)
  };
  viewer.scene.preRender.addEventListener(updateCameraFollow);
};

const pauseCameraFollowForMapPick = () => {
  if (cameraFollowPausedForMapPick) return;
  const followedEntityKey = cameraFollowState?.active ? cameraFollowState.entityKey : '';
  cameraFollowPausedForMapPick = {
    shouldResume: Boolean(followedEntityKey),
    entityKey: followedEntityKey
  };
  if (followedEntityKey) {
    stopCameraFollow();
  }
};

const resumeCameraFollowAfterMapPick = () => {
  const pausedState = cameraFollowPausedForMapPick;
  cameraFollowPausedForMapPick = null;
  if (!pausedState?.shouldResume) return;

  const selectedKey = selectedInstance.value?.key || selectedInstance.value?.agentId || pausedState.entityKey;
  if (!selectedKey || !showInstanceDetail.value) return;
  // 相机跟随暂时关闭，退出地图点选后不再恢复持续跟随。
  // startCameraFollowSelectedEntity(selectedKey, 0, { preserveCurrentView: true });
};

const isStringActionParam = (item) => {
  return String(item?.varType ?? '').trim().toLowerCase() === 'string';
};

const isNonEquipmentMapId = (id) => {
  const text = String(id ?? '');
  return !text
    || text.includes('actionPoint_')
    || text.includes('linePointEntity')
    || text.includes('lineEntity')
    || text.includes('polygonPoint')
    || text.includes('poiPoint')
    || text.includes('_gainCircle')
    || text.includes('_lossCircle')
    || text.includes('_powerCircle');
};

const getKnownInstanceIds = () => {
  const ids = new Set();
  const visit = (item) => {
    if (!item) return;
    if (item.key) ids.add(String(item.key));
    if (item.agentId) ids.add(String(item.agentId));
    if (Array.isArray(item.children)) {
      item.children.forEach(visit);
    }
  };

  Object.values(instanceCategories.value || {}).forEach((category) => {
    if (Array.isArray(category?.children)) {
      category.children.forEach(visit);
    }
  });
  if (Array.isArray(runExampleListData.value)) {
    runExampleListData.value.forEach(visit);
  }
  const primitiveModels = store.getters.getPrimitiveModel;
  if (primitiveModels?.keys) {
    for (const key of primitiveModels.keys()) {
      const id = normalizePickedAgentIdFromString(key);
      if (id) ids.add(id);
    }
  }
  return ids;
};

const normalizePickedAgentIdFromString = (rawId, knownIds = null) => {
  if (rawId === undefined || rawId === null) return '';
  let id = String(rawId).trim();
  if (isNonEquipmentMapId(id)) return '';

  const suffixes = [
    'dialogPosition_canvasLabel',
    'dialogPosition_deleteIcon',
    'dialogPosition_icon',
    'dialogPosition_insNum',
    'dialogPosition',
    '_canvasLabel',
    '_deleteIcon',
    '_icon',
    '_insNum'
  ];

  for (const suffix of suffixes) {
    if (id.endsWith(suffix)) {
      id = id.slice(0, -suffix.length);
      break;
    }
  }

  if (!id || isNonEquipmentMapId(id)) return '';
  if (knownIds?.size && !knownIds.has(id)) {
    const matchedId = Array.from(knownIds).find((knownId) => id === knownId || id.startsWith(knownId + 'dialogPosition'));
    return matchedId || '';
  }
  return id;
};

const getPickedObjectIdValue = (value) => {
  if (value === undefined || value === null) return '';
  if (typeof value === 'string' || typeof value === 'number') return String(value);
  if (typeof value.id === 'string' || typeof value.id === 'number') return String(value.id);
  return '';
};

const resolvePickedEquipmentAgentId = (picked) => {
  if (!picked) return '';
  const knownIds = getKnownInstanceIds();
  const candidates = [
    getPickedObjectIdValue(picked.id),
    getPickedObjectIdValue(picked.primitive?.id),
    getPickedObjectIdValue(picked.collection?.id),
    getPickedObjectIdValue(picked.primitive),
    getPickedObjectIdValue(picked)
  ];

  const primitiveModels = store.getters.getPrimitiveModel;
  if (primitiveModels?.entries) {
    for (const [key, value] of primitiveModels.entries()) {
      if (value === picked || value === picked.id || value === picked.primitive || value === picked.collection) {
        candidates.push(key);
      }
    }
  }

  for (const candidate of candidates) {
    const agentId = normalizePickedAgentIdFromString(candidate, knownIds);
    if (agentId) return agentId;
  }
  return '';
};

const setEquipmentPickCursor = (enabled) => {
  const canvas = window.$viewer?.canvas;
  if (!canvas) return;
  if (enabled) {
    equipmentPickPreviousCursor = canvas.style.cursor || '';
    canvas.style.cursor = 'crosshair';
  } else {
    canvas.style.cursor = equipmentPickPreviousCursor;
    equipmentPickPreviousCursor = '';
  }
};

const stopEquipmentPickFromMap = ({ resumeFollow = true, showMessage = false } = {}) => {
  if (equipmentPickHandler.value) {
    equipmentPickHandler.value.destroy();
    equipmentPickHandler.value = null;
  }
  if (equipmentPickParam.value) {
    equipmentPickParam.value = null;
    setEquipmentPickCursor(false);
    if (resumeFollow) {
      resumeCameraFollowAfterMapPick();
    } else {
      cameraFollowPausedForMapPick = null;
    }
    if (showMessage) {
      message.info('已取消装备点选');
    }
  }
};

const startEquipmentPickFromMap = (item) => {
  if (!window.$viewer?.scene || !window.$viewer?.canvas) {
    message.warning('地图未初始化，无法点选装备');
    return;
  }

  stopEquipmentPickFromMap({ resumeFollow: true });
  equipmentPickParam.value = item;
  pauseCameraFollowForMapPick();
  setEquipmentPickCursor(true);
  message.info('请在地图中点击装备模型、图标或标牌，按ESC取消');

  equipmentPickHandler.value = new Cesium.ScreenSpaceEventHandler(window.$viewer.canvas);
  equipmentPickHandler.value.setInputAction((movement) => {
    const picked = window.$viewer.scene.pick(movement.position);
    const agentId = resolvePickedEquipmentAgentId(picked);
    if (!agentId) {
      message.warning('未选中装备，请点击装备模型、图标或标牌');
      return;
    }

    if (!Array.isArray(item.varDefault)) {
      item.varDefault = [];
    }
    item.varDefault[0] = agentId;
    changeLocation(item);
    message.success(`已选择装备：${agentId}`);
    stopEquipmentPickFromMap({ resumeFollow: true });
  }, Cesium.ScreenSpaceEventType.LEFT_CLICK);
};

watch(() => store.getters.getUserCheckCampSig, (newVal) => {
  checkCampSig.value = newVal;
  campSig.value = newVal.campSig;
});

//监听getCheckCommInsAgentId的变化
watch(() => store.getters.getCheckCommInsAgentId, (newVal) => {
  if (newVal) {
    selectedAgentId.value = [newVal];
  }
  if (!newVal) {
    stopCameraFollow();
    // 获取到存储的所有primitive对象的map
    const primitive = store.getters.getPrimitiveModel;
    // 获取cesium的其他集合
    let circlePrimitive = store.getters.getPrimitiveColl;
    // 获取到label集合
    const labelPrimitives = store.getters.getLabelPrimitiveColl;
    for (const [key, value] of primitive) {
      if (key.includes('_gainCircle') || key.includes('_lossCircle') || key.includes('_powerCircle') || key.includes('_gainLabel') || key.includes('_lossLabel') || key.includes('_powerLabel')) {
        circlePrimitive.remove(value);
        labelPrimitives.remove(value);
        store.commit('REMOVE_PrimitiveModel', key);
      } 
    }
  }
});

watch(() => store.getters.getSimulationStatus, (newValue) => {
  const wasRunning = heartbeat.value;
  heartbeat.value = isRunningStatus(newValue);
  if (wasRunning !== heartbeat.value && route.query.simulationSig) {
    getRunExample();
  }
});

// 流中的脱离状态优先本地生效，不等待下一次 HTTP 运行态快照。
watch(() => store.getters.getSeparateInstanceList, async (newValue) => {
  if (!heartbeat.value || !Array.isArray(newValue) || newValue.length === 0) return;
  const nextTree = promoteSeparatedAgents(runExampleListData.value, newValue);
  if (nextTree === runExampleListData.value) return;

  runExampleListData.value = nextTree;
  totalCount.value = countAgentTreeNodes(nextTree);
  store.commit('SET_runningInsList', nextTree);
  store.commit('SET_runningTreeAgentData', nextTree);
  await convertToLeftPanelFormat();
}, { deep: true });

//监听是否要更新实例树
watch(() => store.getters.getUpdateInstanceTree, () => {
  getRunExample();
});

//监听vuex中的getCustomData，获取自定义参数
watch(() => store.getters.getCustomData, (newCustomData) => {
  if (newCustomData && selectedInstance.value) {
    updateCustomParams(newCustomData, selectedInstance.value);
  }
}, { deep: true });

// 监听业务参数变化，自动更新标牌显示
watch(() => businessParams.value, async (newParams) => {
  if (selectedInstance.value && selectedInstance.value.key) {
    await updateInstanceLabel(selectedInstance.value.key, newParams);
  }
}, { deep: true });

// 监听getAllAgentPosition，实时更新选中实例的位置和速度信息
watch(() => store.getters.getAllAgentPosition, (newPositionData) => {
  if (newPositionData && selectedInstance.value && selectedInstance.value.key) {
    updateSelectedInstancePosition(newPositionData);
  }
}, { deep: true });

// 监听路径编辑时的数据变化，实时更新路径点输入框
watch(() => store.getters.getGeojsonData, (newGeojsonData) => {
  if (newGeojsonData && selectedInstance.value) {
    const pathData = newGeojsonData.find(item => item.value === '3');
    if (pathData && pathData.agentId === selectedInstance.value.agentId) {
      // 更新selectedInstance的waypoints数据
      if (pathData.wayTableData && pathData.wayTableData.waypoints) {
        const activeWaypointIndex = pathData.wayTableData.waypointsIndexActive || 0;
        if (pathData.wayTableData.waypoints[activeWaypointIndex]) {
          // 更新waypoints数据以触发组件重新渲染
          if (selectedInstance.value.waypoints) {
            selectedInstance.value.waypoints = [...pathData.wayTableData.waypoints];
          }
          
          // 如果当前显示的是路径编辑面板，强制更新界面
          if (waypointsIndexActive.value === activeWaypointIndex) {
            // 强制Vue重新检测数据变化
            nextTick(() => {
              console.log('路径数据已更新，触发界面刷新');
            });
          }
        }
      }
    }
  }
}, { deep: true });

// 监听实例删除事件，刷新实例树数据
watch(() => store.getters.getExampleTreeDeleteData, (newValue) => {
  if (newValue) {
    console.log('检测到实例删除事件，刷新实例树数据');
    // 延迟一下确保删除操作完成
    setTimeout(() => {
      getRunExample();
    }, 500);
  }
}, { immediate: true });

let runExampleRequestVersion = 0;

const resolveRuntimeTree = async (configuredAgents) => {
  let tree = buildConfiguredAgentTree(configuredAgents);
  const shouldQueryRuntime = heartbeat.value && route.query.startType !== 'review';
  if (shouldQueryRuntime) {
    try {
      const [runtimeResponse, attachResponse] = await Promise.all([
        getAgentRuntimeState({
          recordSig: store.getters.getCurrentRecordSigMap?.[route.query.simulationSig] || ''
        }),
        getAttachAgents()
      ]);
      const runtimeSnapshotAgents = runtimeResponse?.data?.agents;
      const removedRuntimeAgentIds = new Set(collectRuntimeStateRemovals(runtimeSnapshotAgents));
      const runtimeAgents = Array.isArray(runtimeSnapshotAgents)
        ? runtimeSnapshotAgents.filter(agent => (
          !removedRuntimeAgentIds.has(String(agent?.agentId ?? '').trim())
        ))
        : runtimeSnapshotAgents;
      const attachAgents = attachResponse?.data?.attachagents;
      if (Array.isArray(runtimeAgents)) {
        tree = reconcileRuntimeAgentTree(configuredAgents, runtimeAgents, attachAgents);
      }
    } catch (error) {
      // 兼容尚未提供运行态快照接口的环境，保留配置树并继续接收实时脱离消息。
      console.warn('运行态实例树校准失败，暂用想定配置树:', error);
    }
  }

  return promoteSeparatedAgents(tree, store.getters.getSeparateInstanceList);
};

// 获取实例树数据
const getRunExample = async () => {
  const requestVersion = ++runExampleRequestVersion;
  runExampleListData.value = [];
  instanceCategories.value = {};
  // 确保simulationSig存在
  if (!route.query.simulationSig) {
    console.warn('No simulationSig available, skipping API call');
    totalCount.value = 0;
    return;
  }
  
  try {
    const res = await getInstanceBySId({ campSig: campSig.value, key: route.query.simulationSig });
    // 添加空值检查，确保res.data存在
    if (res && Array.isArray(res.data)) {
      if (res.data.length > 0) {
        const nextTree = await resolveRuntimeTree(res.data);
        if (requestVersion !== runExampleRequestVersion) return;
        runExampleListData.value = nextTree;
        totalCount.value = countAgentTreeNodes(nextTree);
        
        store.commit('SET_runningInsList', nextTree);
        store.commit('SET_runningTreeAgentData', flattenRuntimeAgentTree(nextTree));

        await convertToLeftPanelFormat();
      } else {
        console.warn('No data returned from getInstanceBySId');
        totalCount.value = 0;
        // 即使没有实例数据，也要尝试加载气象模型
        await convertToLeftPanelFormat();
      }
    } else {
      console.warn('No data returned from getInstanceBySId');
      totalCount.value = 0;
      await convertToLeftPanelFormat();
    }
  } catch (error) {
    if (requestVersion !== runExampleRequestVersion) return;
    console.error('Error fetching run examples:', error);
    runExampleListData.value = [];
    totalCount.value = 0;
    // 发生错误时，也要尝试加载气象模型
    await convertToLeftPanelFormat();
  }
};

// 监听scenarioForm变化，以便在气象模型/建筑模型数据更新时刷新树
watch(() => props.scenarioForm, () => {
  if (props.scenarioForm) {
    convertToLeftPanelFormat();
  }
}, { deep: true });


// 将runExampleListData转换为LeftPanel需要的instanceCategories格式
const convertToLeftPanelFormat = async () => {
  // 清空当前分类
  instanceCategories.value = {};
  
  // 是否为导调方
  const isLeader = checkCampSig.value?.isLeader || false;
  
  // 按阵营分类实例
  const instancesByCamp = {};
  
  // 初始化各参与方的实例列表
  for (const [campId, campInfo] of campList.value) {
    instancesByCamp[campId] = {
      title: campInfo.campName,
      campSig: campInfo.campSig,
      campColor: campInfo.campColor,
      campIcon: campInfo.campIcon,
      InstanceCount: 0,
      children: []
    };
  }
  
  // 处理气象模型
  if (props.scenarioForm && Array.isArray(props.scenarioForm.weatherModel) && props.scenarioForm.weatherModel.length > 0) {
    const weatherModels = props.scenarioForm.weatherModel;
    const weatherChildren = weatherModels.map((wm, index) => {
      let title = '未知气象';
      const type = wm.weatherModelType || wm.type;
      const parsed = parseWeatherModelVars(type, wm.weatherModelVars);
      
      if (type === 'wind') {
        title = `风模型 (风速${parsed.windSpeed}m/s)`;
      } else if (type === 'rain') {
        title = `雨模型 (${parsed.rainType || '中雨'})`;
      } else if (type === 'fog') {
        title = `雾模型 (${parsed.fogDensity || '普通'})`;
      }
      return {
        title: title,
        key: wm.weatherModelSig || `weather_${index}`,
        agentId: wm.weatherModelSig || `weather_${index}`, // 兼容ID字段
        weatherModelSig: wm.weatherModelSig, // 显式存储 weatherModelSig，与 waypoint 同级
        agentType: 'Weather',
        weatherData: wm,
        campSig: 'weather_system',
        children: [],
        healthPoint: undefined // 气象模型无血量
      };
    });

    instancesByCamp['weather_system'] = {
      title: '气象模型',
      campSig: 'weather_system',
      campColor: '#0ea5e9', // 天蓝色
      campIcon: '', 
      InstanceCount: weatherChildren.length,
      children: weatherChildren
    };
  }

  // 处理建筑模型
  if (props.scenarioForm && Array.isArray(props.scenarioForm.buildings) && props.scenarioForm.buildings.length > 0) {
    const buildChildren = props.scenarioForm.buildings.map((build, index) => {
      const buildSig = String(build?.buildAgentKey || build?.buildSig || build?.id || `build_${index}`);
      const buildName = build?.name || build?.properties?.name || `建筑_${index + 1}`;
      return {
        title: buildName,
        key: buildSig,
        agentId: buildSig,
        buildSig,
        buildData: build,
        agentType: 'Build',
        campSig: 'build_system',
        children: [],
        healthPoint: undefined
      };
    });

    instancesByCamp['build_system'] = {
      title: '建筑模型',
      campSig: 'build_system',
      campColor: '#2563eb',
      campIcon: '',
      InstanceCount: buildChildren.length,
      children: buildChildren
    };
  }

  // 处理想定已关联的高程资产
  if (props.scenarioForm && Array.isArray(props.scenarioForm.elevationAssets) && props.scenarioForm.elevationAssets.length > 0) {
    const elevationChildren = props.scenarioForm.elevationAssets.map((record, index) => {
      const asset = unwrapElevationAsset(record);
      const elevationSig = String(getElevationAssetSig(asset) || `elevation_${index}`);
      return {
        title: asset.assetName || asset.fileName || `高程_${index + 1}`,
        key: elevationSig,
        agentId: elevationSig,
        elevationSig,
        elevationData: asset,
        agentType: 'Elevation',
        campSig: 'elevation_system',
        children: [],
        healthPoint: undefined
      };
    });

    instancesByCamp.elevation_system = {
      title: '高程数据',
      campSig: 'elevation_system',
      campColor: '#d97706',
      campIcon: '',
      InstanceCount: elevationChildren.length,
      children: elevationChildren
    };
  }

  // 递归计算实例数量（包括子实例）
  const countInstancesRecursively = (instance) => {
    let count = 1; // 当前实例本身
    if (instance.children && instance.children.length > 0) {
      instance.children.forEach(child => {
        count += countInstancesRecursively(child);
      });
    }
    return count;
  };
  
  // 根据实例的campSig分配到对应参与方
  runExampleListData.value.forEach(instance => {
    // 尝试从实例中获取参与方ID，如果没有，默认为空字符串
    const instanceCampSig = instance.campSig || "";
    
    // 计算这个实例及其子实例的总数
    const instanceCount = countInstancesRecursively(instance);
    
    // 如果该参与方存在于campList中
    if (instancesByCamp[instanceCampSig]) {
      instance.campName = instancesByCamp[instanceCampSig].title;
      instancesByCamp[instanceCampSig].children.push(instance);
      instancesByCamp[instanceCampSig].InstanceCount += instanceCount;
    } else {
      // 如果找不到对应的参与方，归类到"未知"
      if (!instancesByCamp["unknown"]) {
        instancesByCamp["unknown"] = {
          title: "未知参与方",
          campSig: "unknown",
          campColor: "#999999",
          InstanceCount: 0,
          children: []
        };
      }
      instancesByCamp["unknown"].children.push(instance);
      instancesByCamp["unknown"].InstanceCount += instanceCount;
    }
  });
  
  // 根据用户身份筛选要显示的参与方
  Object.keys(instancesByCamp).forEach(campId => {
    const campData = instancesByCamp[campId];
    
    // 特殊处理气象、建筑和高程分类，始终显示（如果有数据）
    if (campId === 'weather_system' || campId === 'build_system' || campId === 'elevation_system') {
      // 避免重复添加
      if (campData.children.length > 0 && !instanceCategories.value[campId]) {
        // 创建或更新气象模型分类
        instanceCategories.value[campId] = {
          title: campData.title,
          campSig: campData.campSig,
          campColor: campData.campColor,
          campIcon: campData.campIcon,
          InstanceCount: campData.InstanceCount,
          children: campData.children,
          expanded: true
        };
        // 初始化展开状态
        if (!instanceGroups.value[campId]) {
          instanceGroups.value[campId] = { expanded: true };
        }
      }
      return; // 系统模型处理完毕，跳过后续常规逻辑
    }

    // 如果是导调方，显示所有参与方，否则只显示用户自己的参与方
    if (isLeader || campData.campSig === campSig.value) {
      // 只添加有实例的参与方
      if (campData.children.length > 0) {
        // 创建参与方分类
        if (!instanceCategories.value[campId]) {
          instanceCategories.value[campId] = {
            title: campData.title,
            campSig: campData.campSig,
            campColor: campData.campColor,
            campIcon: campData.campIcon,
            InstanceCount: campData.InstanceCount,
            expanded: true  // 默认展开
          };
          
          // 初始化展开状态
          if (!instanceGroups.value[campId]) {
            instanceGroups.value[campId] = { expanded: true };
          }
        }
        
        // 添加实例到该参与方
        instanceCategories.value[campId] = campData;
      }
    }
  });
  
  // 更新总数
  await countTotalInstances();
  
  // 初始化展开状态 - 确保所有有子实例的父实例都有展开状态
  Object.values(instanceCategories.value).forEach(campData => {
    if (campData.children && campData.children.length > 0) {
      campData.children.forEach(instance => {
        if (instance.children && instance.children.length > 0) {
          // 如果父实例有子实例，但展开状态未定义，则设置为折叠状态
          if (expandedInstances.value[instance.key] === undefined) {
            expandedInstances.value[instance.key] = false;
          }
        }
      });
    }
  });
};

// 计算实例总数
const countTotalInstances = async () => {
  let count = 0;
  // 遍历所有参与方
  Object.values(instanceCategories.value).forEach(campData => {
    // 如果有子实例，计算子实例数量
    if (campData.children && campData.children.length > 0) {
      // 递归计算子实例数量
      const countChildren = (items) => {
        items.forEach(item => {
          count++; // 每个实例+1
          
          // 如果实例有子实例，递归计算
          if (item.children && item.children.length > 0) {
            countChildren(item.children);
          }
        });
      };
      
      countChildren(campData.children);
    }
  });

  totalCount.value = count;
};

// 方法
const toggleCollapse = () => {
  isCollapsed.value = !isCollapsed.value;
  emit('collapseChange', isCollapsed.value);
};

// 切换实例组展开/折叠
const toggleInstanceGroup = (group) => {
  if (!instanceGroups.value[group]) {
    instanceGroups.value[group] = { expanded: false };
  }
  instanceGroups.value[group].expanded = !instanceGroups.value[group].expanded;
};

//保存设置的运行样式的初始速度和步长
const handleSaveRunStyle = async () => {
  // 这里实现保存逻辑
  let runPatternData = await getAgentPatternById({id: editingRunStyle.value.patternSigRef})
  runPatternData.data.patternAgents = runPatternData.data.patternAgents.map(agent => {
    if (agent.agentId === editingRunStyle.value.agentId) {
      return editingRunStyle.value;
    }
    return agent;
  });
  updateAgentPattern(runPatternData.data).then(res=>{
    if(res.code === 200) {
      message.success('设置成功！下次启动仿真时生效！');
    }else{
      message.error(res.message)
    }
  })
}

let editingRunStyle = ref({});
//获取实例的初始位置（从路径点或参数中获取）
const getInstanceInitialPosition = (instance) => {
  
  // 方法1: 从路径点获取位置
  if (instance.waypoints && instance.waypoints.length > 0) {
    const firstWaypoint = instance.waypoints[0];
    if (firstWaypoint.wps && firstWaypoint.wps.length > 0) {
      const firstPoint = firstWaypoint.wps[0];
      if (firstPoint.wpsCore && firstPoint.wpsCore.length >= 3) {
        const position = {
          longitude: Number(firstPoint.wpsCore[0]) || 0,
          latitude: Number(firstPoint.wpsCore[1]) || 0,
          height: Number(firstPoint.wpsCore[2]) || 0
        };
        return position;
      }
    }
  }
  
  // 方法2: 从实例参数中查找Location类型的位置
  if (instance.vars && Array.isArray(instance.vars)) {
    const locationParam = instance.vars.find(param => param.varType === 'Location');
    if (locationParam && locationParam.varDefault && locationParam.varDefault.length >= 3) {
      const position = {
        longitude: Number(locationParam.varDefault[0]) || 0,
        latitude: Number(locationParam.varDefault[1]) || 0,
        height: Number(locationParam.varDefault[2]) || 0
      };
      return position;
    }
  }
  
  // 方法3: 从editingRunStyle中查找位置信息
  if (editingRunStyle.value && editingRunStyle.value.vars && Array.isArray(editingRunStyle.value.vars)) {
    const locationParam = editingRunStyle.value.vars.find(param => param.varType === 'Location');
    if (locationParam && locationParam.varDefault && locationParam.varDefault.length >= 3) {
      const position = {
        longitude: Number(locationParam.varDefault[0]) || 0,
        latitude: Number(locationParam.varDefault[1]) || 0,
        height: Number(locationParam.varDefault[2]) || 0
      };
      return position;
    }
  }
  
  // 方法4: 从Cesium场景中的模型实体获取位置
  if (window.$viewer && instance.key) {
    try {
      const modelEntity = window.$viewer.entities.getById(instance.key + 'Model');
      if (modelEntity && modelEntity.position) {
        const position = modelEntity.position.getValue ? 
          modelEntity.position.getValue(Cesium.JulianDate.now()) : 
          modelEntity.position;
        
        if (position) {
          const cartographic = Cesium.Cartographic.fromCartesian(position);
          const cesiumPosition = {
            longitude: Cesium.Math.toDegrees(cartographic.longitude),
            latitude: Cesium.Math.toDegrees(cartographic.latitude),
            height: cartographic.height
          };
          return cesiumPosition;
        }
      }
    } catch (error) {
      console.warn('从Cesium实体获取位置失败:', error);
    }
  }
  
  // 如果都没有找到，返回默认值
  return { longitude: 0, latitude: 0, height: 0 };
};

//点击实例树获取实例的信息和样式信息
const onInstanceSelect = async (instance) => {
  const currentKey = selectedInstance.value?.key || selectedInstance.value?.agentId;
  const nextKey = instance?.key || instance?.agentId;
  if (currentKey && nextKey && currentKey === nextKey && showInstanceDetail.value) {
    closeInstanceDetail();
    return;
  }

  try {
    const prevKey = selectedInstance.value?.key || selectedInstance.value?.agentId;
    if (prevKey) {
      resetWaypointColorsToBlueForInstance(prevKey);
    }
  } catch (error) {
    console.warn('切换实例时重置路径点颜色异常:', error);
  }
  selectedWaypointRowIndex.value = -1;
  selectedInstance.value = instance;

  // 处理建筑模型选中：保留选中联动，不打开实例详情或自动移动相机
  if (instance.agentType === 'Build') {
    stopCameraFollow();
    showInstanceDetail.value = false;
    instanceDetailTab.value = 'basic';
    emit('instanceSelect', instance);
    return;
  }

  // 高程节点只联动地图定位，不打开通用实例详情
  if (instance.agentType === 'Elevation') {
    stopCameraFollow();
    showInstanceDetail.value = false;
    instanceDetailTab.value = 'basic';
    emit('instanceSelect', instance);
    return;
  }
  
  // 处理气象模型选中
  if (instance.agentType === 'Weather') {
    stopCameraFollow();
    showInstanceDetail.value = true;
    instanceDetailTab.value = 'weather';
    
    // 初始化天气编辑数据
    const type = instance.weatherData?.weatherModelType || instance.weatherData?.type;
    const vars = instance.weatherData?.weatherModelVars || [];
    const parsed = parseWeatherModelVars(type, vars);
    
    selectedInstance.value.weatherEditData = {
      type,
      ...parsed
    };
    
    // 触发事件通知父组件
    emit('instanceSelect', instance.agentId || instance.key);
    return;
  }
  
  // 获取实例的初始位置
  const initialPosition = getInstanceInitialPosition(instance);
  selectedInstance.value.longitude = initialPosition.longitude;
  selectedInstance.value.latitude = initialPosition.latitude;
  selectedInstance.value.height = initialPosition.height;
  selectedInstance.value.heading = 0;
  selectedInstance.value.pitch = 0;
  selectedInstance.value.roll = 0;
  const initialRuntimeSpeed = Number(instance.speed);
  selectedInstance.value.speed = Number.isFinite(initialRuntimeSpeed) ? initialRuntimeSpeed : 0;
  selectedInstance.value.isCrashed = false;
  selectedInstance.value.runtimeStatus = '正常';
  selectedInstance.value.PARAM_reserved_status = 0;
  selectedInstance.value.sensorPropertyBits = 0;
  updateSelectedInstancePosition(store.getters.getAllAgentPosition);
  //获取到父级传过来的想定下的全部的运行样式
  if (props.patternDataDetails && props.patternDataDetails.data) {
    patternData.value = props.patternDataDetails.data;
  } else {
    console.warn('patternDataDetails数据不可用，跳过运行样式获取');
    patternData.value = [];
  }
  if (patternData.value && patternData.value.length > 0) {
    for(let i = 0; i < patternData.value.length; i++) {
      //在运行样式中找到对应的选择的实例
      if (patternData.value[i].patternAgents && patternData.value[i].patternAgents.length > 0) {
        for(let j = 0; j < patternData.value[i].patternAgents.length; j++) {
          if(patternData.value[i].patternAgents[j].agentId === instance.agentId) {
            //获取到实例的运行样式的详情
            let patternInsData = await getInstByPatternId({patternId: patternData.value[i].patternSig,agentId: instance.agentId})
            editingRunStyle.value = {...patternInsData.data,...patternData.value[i].patternAgents[j]}
            editingRunStyle.value.patternSigRef = patternData.value[i].patternSig
            
            // 获取运行样式数据后，尝试从中获取更准确的位置信息
            const updatedPosition = getInstanceInitialPosition(instance);
            if (updatedPosition.longitude !== 0 || updatedPosition.latitude !== 0) {
              selectedInstance.value.longitude = updatedPosition.longitude;
              selectedInstance.value.latitude = updatedPosition.latitude;
              selectedInstance.value.height = updatedPosition.height;
            }
            break;
          }
        }
      }
    }
  }
  // 选中实例时自动显示详情面板
  showInstanceDetail.value = true;
  // 初始化路径编辑相关数据
  waypointsIndexActive.value = instance.waypoints && instance.waypoints.length > 0 ? 0 : -1;
  // 更新选中的实例ID
  selectedAgentId.value = [instance.key];
  store.commit('SET_checkCommInsAgentId', instance.key);
  // 将选中的实例信息存储到vuex中，用于AI对话自动@
  store.commit('SET_selectedInstanceForMention', {
    agentId: instance.agentId || instance.key,
    agentName: instance.agentName || instance.title || instance.name,
    type: 'instance_pattern',
    // 如果有其他需要的属性，可以在这里添加
    campName: instance.campName,
    instanceData: instance,
    patternSig: editingRunStyle.value.patternSigRef
  });
  
  // 初始化业务参数
  initializeBusinessParams(instance);
  updateSelectedInstancePosition(store.getters.getAllAgentPosition);
  
  // 获取实例的动作列表
  getAction(instance.key);
  
  // 更新地图上的显示
  stopCameraFollow();
  // startCameraFollowSelectedEntity(instance.key);
  flyToSelectedEntity(instance.key);
  // 初始化标牌显示
  setTimeout(() => {
    updateInstanceLabel(instance.key, businessParams.value);
  }, 100);
  
  // 触发事件通知父组件显示文字标牌
  emit('instanceSelect', instance.agentId || instance.key);
};

// 保存气象模型修改
const handleSaveWeatherModel = async () => {
  if (!selectedInstance.value || selectedInstance.value.agentType !== 'Weather') return;
  
  const editData = selectedInstance.value.weatherEditData;
  const weatherModelSig = selectedInstance.value.weatherModelSig;
  
  let weatherModelVars = [];
  if (editData.type === 'wind') {
    weatherModelVars = [{
      value: Number(editData.windSpeed),
      range: Number(editData.windDirection)
    }];
  } else if (editData.type === 'rain') {
    weatherModelVars = [{
      value: Number(editData.rainIntensity),
      range: editData.rainType
    }];
  } else if (editData.type === 'fog') {
    weatherModelVars = [{
      value: Number(editData.fogVisibility),
      range: editData.fogDensity
    }];
  }

  try {
    const res = await updateWeatherModel({
      simulationSig: route.query.simulationSig,
      weatherModelSig,
      weatherModelVars,
      weatherModelType: editData.type,
      waypoint: selectedInstance.value.weatherData.waypoint
    });
    
    if (res.code === 200) {
      message.success('更新气象模型成功');
      // 更新本地数据以触发界面刷新
      if (props.scenarioForm && Array.isArray(props.scenarioForm.weatherModel)) {
        const idx = props.scenarioForm.weatherModel.findIndex(wm => wm.weatherModelSig === weatherModelSig);
        if (idx > -1) {
          const newWeatherModel = [...props.scenarioForm.weatherModel];
          newWeatherModel[idx] = {
            ...newWeatherModel[idx],
            weatherModelVars
          };
          emit('update:scenarioForm', {
            ...props.scenarioForm,
            weatherModel: newWeatherModel
          });
        }
      }
      // 触发气象模型更新后的刷新事件，通知父组件重新加载地图效果
      emit('weather-model-added');
    } else {
      message.error(res.message || '更新失败');
    }
  } catch (error) {
    console.error('更新气象模型失败:', error);
    message.error('更新失败');
  }
};

// 处理参数显示切换
const _handleParamToggle = async (itemData) => {
  if (selectedInstance.value && selectedInstance.value.key) {
    // 获取到vuex中存储的选中的要显示的参数
    const instanceSelectCustomData = store.getters.getInstanceSelectCustomData;
    
    // 获取当前实例已选择的参数列表，如果不存在则创建新数组
    let currentParams = instanceSelectCustomData.get(selectedInstance.value.key) || [];
    
    // 确保currentParams是数组
    if (!Array.isArray(currentParams)) {
      currentParams = currentParams ? [currentParams] : [];
    }
    
    if (itemData === 1) {
      // 处理速度参数
      const speedParam = {
        name: '速度（m/s）',
        value: businessParams.value.speed.value
      };
      
      if (businessParams.value.speed.showOnLabel) {
        // 添加速度参数（如果不存在）
        const existingIndex = currentParams.findIndex(p => p.name === '速度（m/s）');
        if (existingIndex === -1) {
          currentParams.push(speedParam);
        } else {
          currentParams[existingIndex] = speedParam;
        }
      } else {
        // 移除速度参数
        currentParams = currentParams.filter(p => p.name !== '速度（m/s）');
      }
    } else {
      // 处理自定义参数
      const existingIndex = currentParams.findIndex(p => p.name === itemData.name);
      
      if (itemData.showOnLabel) {
        // 添加或更新自定义参数
        if (existingIndex === -1) {
          currentParams.push(itemData);
        } else {
          currentParams[existingIndex] = itemData;
        }
      } else {
        // 移除自定义参数
        if (existingIndex !== -1) {
          currentParams.splice(existingIndex, 1);
        }
      }
    }
    
    // 更新vuex存储
    if (currentParams.length > 0) {
      instanceSelectCustomData.set(selectedInstance.value.key, currentParams);
    } else {
      instanceSelectCustomData.delete(selectedInstance.value.key);
    }
    
    store.commit('SET_instanceSelectCustomData', instanceSelectCustomData);
    await updateInstanceLabel(selectedInstance.value.key, businessParams.value);
  }
};

// 查找父级实体的函数
const findParentEntity = (childEntityKey) => {
  try {
    // 遍历所有实例分类，查找父子关系
    for (const [_categoryKey, categoryData] of Object.entries(instanceCategories.value)) {
      if (categoryData.children && categoryData.children.length > 0) {
        for (const parentInstance of categoryData.children) {
          // 检查是否有子实例
          if (parentInstance.children && parentInstance.children.length > 0) {
            // 在子实例中查找目标实体
            const foundChild = parentInstance.children.find(child => child.key === childEntityKey);
            if (foundChild) {
              return parentInstance.key;
            }
          }
        }
      }
    }
    
    // 如果在实例分类中没找到，尝试从原始数据中查找
    if (runExampleListData.value && runExampleListData.value.length > 0) {
      for (const parentInstance of runExampleListData.value) {
        if (parentInstance.children && parentInstance.children.length > 0) {
          const foundChild = parentInstance.children.find(child => child.key === childEntityKey);
          if (foundChild) {
            return parentInstance.key;
          }
        }
      }
    }
    
    return null;
  } catch (error) {
    console.error('查找父级实体时出错:', error);
    return null;
  }
};

// 相机飞向选中实体
const flyToSelectedEntity = (entityKey) => {
  // 检查是否为场景实体
  if (selectedInstance.value && selectedInstance.value.agentType === 'Scene') {
    console.log(`检测到场景实体 ${entityKey}，直接飞向POI点`);
    flyToSceneEntityPoi(selectedInstance.value.agentId || entityKey);
    return;
  }
  
  let modelList = store.getters.getPrimitiveModel;
  let primitive = modelList.get(entityKey);
  
  // 如果找不到目标实体，尝试查找父级实体
  if (!primitive && selectedInstance.value) {
    console.log(`未找到实体 ${entityKey}，尝试查找父级实体`);
    
    // 查找父级实体
    const parentEntityKey = findParentEntity(entityKey);
    if (parentEntityKey) {
      console.log(`找到父级实体: ${parentEntityKey}`);
      primitive = modelList.get(parentEntityKey);
      
      if (!primitive) {
        console.warn(`父级实体 ${parentEntityKey} 也不存在`);
        return;
      }
    } else {
      console.warn(`未找到实体 ${entityKey} 的父级实体`);
      return;
    }
  }
  
  if (primitive && window.$viewer) {
    // 获取模型的世界坐标矩阵
    const modelMatrix = primitive.modelMatrix;
    // 获取模型的世界坐标
    const position = Cesium.Matrix4.getTranslation(modelMatrix, new Cesium.Cartesian3());
    // 将世界坐标转换为地理坐标（经纬度）
    const cartographic = Cesium.Cartographic.fromCartesian(position);
    const longitude = Cesium.Math.toDegrees(cartographic.longitude);
    const latitude = Cesium.Math.toDegrees(cartographic.latitude);
    const height = cartographic.height;
    
    let destination = Cesium.Cartesian3.fromDegrees(longitude, latitude, height + 5000);
    
    // 设置相机视角跟随primitive实体
    window.$viewer.camera.flyTo({
      destination: destination,
      orientation: {
        heading: Cesium.Math.toRadians(0.0),
        pitch: Cesium.Math.toRadians(-90.0),
        roll: 0.0
      }
    });
  } else {
    console.warn(`无法找到实体或viewer未初始化: ${entityKey}`);
  }
};

// 飞向场景实体POI点的函数
const flyToSceneEntityPoi = (agentId) => {
  if (!window.$viewer || !agentId) {
    console.warn('viewer未初始化或agentId为空');
    return;
  }
  
  try {
    // 保存当前相机的方向
    const currentHeading = window.$viewer.camera.heading;
    const currentPitch = window.$viewer.camera.pitch;
    const currentRoll = window.$viewer.camera.roll;
    
    // 查找场景实体的POI点实体
    const poiEntity = window.$viewer.entities.getById(agentId + 'poiPointEntity');
    if (poiEntity && poiEntity.position) {
      const position = poiEntity.position.getValue(window.$viewer.clock.currentTime);
      if (position) {
        // 将世界坐标转换为地理坐标
        const cartographic = Cesium.Cartographic.fromCartesian(position);
        const longitude = Cesium.Math.toDegrees(cartographic.longitude);
        const latitude = Cesium.Math.toDegrees(cartographic.latitude);
        const height = cartographic.height;
        
        console.log(`飞向场景实体POI点: 经度=${longitude}, 纬度=${latitude}, 高度=${height}`);
        
        // 设置目标位置，高度增加5000米用于俯视
        const destination = Cesium.Cartesian3.fromDegrees(longitude, latitude, height + 5000);
        
        // 飞向POI点，保持当前相机方向
        window.$viewer.camera.flyTo({
          destination: destination,
          orientation: {
            heading: currentHeading, // 保持当前朝向
            pitch: currentPitch,     // 保持当前俯仰角
            roll: currentRoll        // 保持当前翻滚角
          },
          duration: 2.0 // 飞行持续时间2秒
        });
        
        console.log(`成功飞向场景实体 ${agentId} 的POI点，保持当前视角`);
        return;
      }
    }
    
    // 如果找不到POI点实体，尝试从点集合中查找
    const pointCollection = store.getters.getPointPrimitiveColl;
    if (pointCollection) {
      for (let i = 0; i < pointCollection.length; i++) {
        const point = pointCollection.get(i);
        if (point.id === agentId + 'poiPoint') {
          const position = point.position;
          if (position) {
            // 将世界坐标转换为地理坐标
            const cartographic = Cesium.Cartographic.fromCartesian(position);
            const longitude = Cesium.Math.toDegrees(cartographic.longitude);
            const latitude = Cesium.Math.toDegrees(cartographic.latitude);
            const height = cartographic.height;
            
            console.log(`从点集合找到POI点: 经度=${longitude}, 纬度=${latitude}, 高度=${height}`);
            
            // 设置目标位置，高度增加5000米用于俯视
            const destination = Cesium.Cartesian3.fromDegrees(longitude, latitude, height + 5000);
            
            // 飞向POI点，保持当前相机方向
            window.$viewer.camera.flyTo({
              destination: destination,
              orientation: {
                heading: currentHeading, // 保持当前朝向
                pitch: currentPitch,     // 保持当前俯仰角
                roll: currentRoll        // 保持当前翻滚角
              },
              duration: 2.0 // 飞行持续时间2秒
            });
            
            console.log(`成功飞向场景实体 ${agentId} 的POI点，保持当前视角`);
            return;
          }
        }
      }
    }
    
    console.warn(`未找到场景实体 ${agentId} 的POI点`);
  } catch (error) {
    console.error(`飞向场景实体POI点时出错:`, error);
  }
};

// 点击菜单图标显示菜单
const getBoundedContextMenuPosition = (event, menuEl) => {
  const menuRect = menuEl?.getBoundingClientRect?.();
  const menuWidth = menuRect?.width || 192;
  const menuHeight = menuRect?.height || 180;
  const margin = 8;
  const clickX = Number(event?.clientX ?? 0);
  const clickY = Number(event?.clientY ?? 0);
  const maxLeft = Math.max(margin, window.innerWidth - menuWidth - margin);
  const maxTop = Math.max(margin, window.innerHeight - menuHeight - margin);

  return {
    left: `${Math.min(Math.max(clickX, margin), maxLeft)}px`,
    top: `${Math.min(Math.max(clickY, margin), maxTop)}px`
  };
};

const onMenuIconClick = async (instance, event) => {
  event.preventDefault();
  event.stopPropagation();
  
  // 选中实例
  selectedInstance.value = instance;
  contextMenuInstance.value = instance;
  contextMenuVisible.value = true;
  
  // 获取图标元素的位置信息
  contextMenuStyle.value = getBoundedContextMenuPosition(event);
  
  // 设置菜单位置在图标的右侧
  await nextTick();
  const menu = document.querySelector('.context-menu-container');
  contextMenuStyle.value = getBoundedContextMenuPosition(event, menu);
  /*
  contextMenuStyle.value = {
    left: `${iconRect.left - 120}px` // 向左偏移以使菜单显示在适当位置
  };
  */
};

// 右键菜单动作
const onContextMenuAction = (action) => {
  contextMenuVisible.value = false;
  switch (action) {
    case 'locate':
      stopCameraFollow();
      // startCameraFollowSelectedEntity(selectedInstance.value.key);
      flyToSelectedEntity(selectedInstance.value.key);
      break;
    case 'detail':
      openInstanceDetail();
      break;
    case 'intelligence':
      emit('instanceEdit', selectedInstance.value);
      break;
    case 'toAgentDetails':
      hanldetoAgentDetails(selectedInstance.value);
      break;
    case 'toBuildDetails':
      handleToBuildDetails(selectedInstance.value);
      break;
    case 'delete':
      handleDeleteInstance(selectedInstance.value);
      break;
  }
};

// 跳转到仿真模型
const hanldetoAgentDetails = (instance) => {
  router.push({
    path: '/agentEditPage',
    query: {
      agentKey: instance.agentKey,
      page: 2,
      type: instance.agentType,
      status: 'update',
      returnTo: route.fullPath,
    }
  })
};

// 跳转到建筑模型详情
const handleToBuildDetails = (instance) => {
  const buildId = instance?.buildSig || instance?.agentId || instance?.key;
  if (!buildId) {
    message.error('缺少建筑ID，无法跳转');
    return;
  }
  router.push({
    path: '/environmentAssetDetail',
    query: {
      id: buildId,
      returnTo: encodeURIComponent(route.fullPath)
    }
  });
};

// 删除实例
const clearSelectedInstanceAfterDelete = (instance) => {
  const deletedKey = instance?.agentId || instance?.key;
  const selectedKey = selectedInstance.value?.agentId || selectedInstance.value?.key;
  if (!deletedKey || selectedKey !== deletedKey) return;

  selectedAgentId.value = [];
  selectedInstance.value = null;
  showInstanceDetail.value = false;
  store.commit('SET_checkCommInsAgentId', '');
  store.commit('SET_selectedInstanceForMention', null);
};

const handleDeleteInstance = (instance) => {
  if (!instance || !instance.key || heartbeat.value) return;

  if (instance.agentType === 'Build') {
    const buildId = instance.buildSig || instance.agentId || instance.key;
    if (!buildId) {
      message.error('缺少建筑ID，无法删除');
      return;
    }
    Modal.confirm({
      title: '确认删除',
      content: `确定要从想定中删除建筑模型 "${instance.title}" 吗？`,
      okText: '确定',
      okType: 'danger',
      cancelText: '取消',
      onOk () {
        deleteSimulationBuild({
          buildId,
          simulationSig: route.query.simulationSig
        }).then(res => {
          if (res.code === 200) {
            message.success('删除建筑模型成功');
            clearSelectedInstanceAfterDelete(instance);
            emit('build-model-changed');
          } else {
            message.error(res.message || '删除失败');
          }
        }).catch(err => {
          console.error('删除建筑模型失败:', err);
          message.error('删除失败');
        });
      }
    });
    return;
  }

  if (instance.agentType === 'Elevation') {
    const elevationSig = instance.elevationSig || getElevationAssetSig(instance.elevationData) || instance.key;
    if (!elevationSig) {
      message.error('缺少高程资产 ID，无法删除');
      return;
    }
    Modal.confirm({
      title: '确认移除',
      content: `确定要从想定中移除高程数据 "${instance.title}" 吗？`,
      okText: '确定',
      okType: 'danger',
      cancelText: '取消',
      onOk () {
        return deleteSimulationElevationAsset({
          simulationSig: route.query.simulationSig,
          elevationSig
        }).then(res => {
          if (res.code === 200 || res.code === 0 || res.code === undefined) {
            message.success('移除高程数据成功');
            clearSelectedInstanceAfterDelete(instance);
            emit('elevation-assets-changed');
          } else {
            message.error(res.message || '移除失败');
          }
        }).catch(err => {
          console.error('移除高程数据失败:', err);
          message.error('移除失败');
        });
      }
    });
    return;
  }
  
  if (instance.agentType === 'Weather') {
    Modal.confirm({
      title: '确认删除',
      content: `确定要删除气象模型 "${instance.title}" 吗？`,
      okText: '确定',
      okType: 'danger',
      cancelText: '取消',
      onOk () {
        // 使用数据中的 weatherModelSig，如果不存在则回退到 instance.key
        const weatherModelSig = instance.weatherModelSig || instance.weatherData?.weatherModelSig || instance.key;
        
        // 调用删除气象模型的接口
        deleteWeatherModel({
          simulationSig: route.query.simulationSig,
          weatherModelSig: weatherModelSig
        }).then(res => {
          if(res.code === 200) {
            message.success('删除气象模型成功');
            // 手动移除该气象模型，触发watch刷新
            clearSelectedInstanceAfterDelete(instance);
            if (props.scenarioForm && Array.isArray(props.scenarioForm.weatherModel)) {
              // 使用 weatherModelSig 进行匹配删除
              const idx = props.scenarioForm.weatherModel.findIndex(wm => wm.weatherModelSig === weatherModelSig);
              if (idx > -1) {
            // 通过 emit 通知父组件删除对应的气象模型
            emit('update:scenarioForm', {
              ...props.scenarioForm,
              weatherModel: props.scenarioForm.weatherModel.filter((_, i) => i !== idx)
            });
              }
            }
            store.commit('SET_exampleTreeDeleteData', instance.key);
            // 触发气象模型删除后的刷新事件，通知父组件清理地图实体
            emit('weather-model-added');
          } else {
            message.error(res.message || '删除失败');
          }
        }).catch(err => {
          console.error('删除气象模型失败:', err);
          message.error('删除失败');
        });
      }
    });
    return;
  }

  Modal.confirm({
    title: '确认删除',
    content: `确定要删除实例 "${instance.title}" 吗？`,
    okText: '确定',
    okType: 'danger',
    cancelText: '取消',
    onOk () {
      deleteInstInSimulation({
        instKey: instance.key,
        key: route.query.simulationSig
      }).then(res => {
        if(res.code === 200) {
          message.success('删除成功');
          store.commit('SET_exampleTreeDeleteData', instance.key);
          // 刷新实例树
          getRunExample();
          
          // 删除路径、标牌、实体
          delPrimitiveModel(instance.agentId || instance.key);
          
          // 如果选中的实例是删除的实例，重置选中状态
          clearSelectedInstanceAfterDelete(instance);
        } else {
          message.error(res.message);
        }
      }).catch(err => {
        message.error('删除失败');
        console.error(err);
      });
    }
  });
};

// 删除模型、标签和标牌
const delPrimitiveModel = async (agentId) => {
  // 获取到存储的所有primitive对象的map
  const primitive = store.getters.getPrimitiveModel;
  // 获取到label集合
  const labelPrimitives = store.getters.getLabelPrimitiveColl;
  // 获取到point集合
  const pointPrimitives = store.getters.getPointPrimitiveColl;
  // 获取line集合
  const linePrimitives = store.getters.getLinePrimitiveColl;
  // 获取图标集合
  const boardPrimitives = store.getters.getBillboardCollection;

  // 1) 先删除已记录在Map中的相关图元，并同步移除Scene中的Primitive
  for (const [key, value] of primitive) {
    if (key.includes(agentId)) {
      try { labelPrimitives && labelPrimitives.remove && labelPrimitives.remove(value); } catch (e) {
        console.warn('删除 LabelPrimitive 失败', e);
      }
      try { pointPrimitives && pointPrimitives.remove && pointPrimitives.remove(value); } catch (e) {
        console.warn('删除 PointPrimitive 失败', e);
      }
      try { linePrimitives && linePrimitives.remove && linePrimitives.remove(value); } catch (e) {
        console.warn('删除 LinePrimitive 失败', e);
      }
      try { boardPrimitives && boardPrimitives.remove && boardPrimitives.remove(value); } catch (e) {
        console.warn('删除 BillboardPrimitive 失败', e);
      }
      // 若为Primitive类型（例如 polygonPrimitive），从Scene中移除
      try {
        if (value && (value instanceof Cesium.Primitive || value.geometryInstances || value.appearance)) {
          window.$viewer?.scene?.primitives?.remove(value);
        }
      } catch (e) {
        console.warn('删除 Primitive 失败', e);
      }
      if (key !== agentId) {
        store.commit('REMOVE_PrimitiveModel', key);
      }
    }
  }

  // 2) 补充删除：直接遍历点集合，删除该实例的所有POI点（包括polygonPoint）
  if (pointPrimitives && typeof pointPrimitives.length === 'number' && pointPrimitives.get) {
    const toRemovePoints = [];
    for (let i = 0; i < pointPrimitives.length; i++) {
      const point = pointPrimitives.get(i);
      if (!point || !point.id) continue;
      if (point.id === agentId + 'poiPoint' || point.id.startsWith(agentId + 'polygonPoint')) {
        toRemovePoints.push(point);
      }
    }
    toRemovePoints.forEach(p => {
      try {
        pointPrimitives.remove(p);
        if (primitive.has && primitive.has(p.id)) {
          store.commit('REMOVE_PrimitiveModel', p.id);
        }
      } catch (err) {
        console.warn('删除POI点失败: ', p?.id, err);
      }
    });
  }

  // 3) 删除隐藏的POI实体（用于相机回退）
  const poiEntityId = agentId + 'poiPointEntity';
  if (window.$viewer && window.$viewer.entities && window.$viewer.entities.getById(poiEntityId)) {
    window.$viewer.entities.removeById(poiEntityId);
  }
  
  const primitives = window.$viewer.scene.primitives;
  
  // 4) 精确删除该实例的 polygonPrimitive（若存在）
  try {
    const polyKey = agentId + 'polygonPrimitive';
    const polyPrimitive = primitive.get(polyKey);
    if (polyPrimitive) {
      primitives.remove(polyPrimitive);
      store.commit('REMOVE_PrimitiveModel', polyKey);
    } else {
      const list = primitives?._primitives || [];
      const found = list.find(p => p && p.id === polyKey);
      if (found) {
        primitives.remove(found);
      }
    }
  } catch (e) {
    console.warn('删除 polygonPrimitive 失败', e);
  }

  // 5) 查询该实例是否有子实例，删除它们的模型primitive
  getAgentInstByParentId({ agentParentId: agentId }).then(res => {
    if (res.code === 200 && Array.isArray(res.data) && res.data.length > 0) {
      res.data.forEach(item => {
        const foundPrimitive = primitives._primitives.find(p => p.id === item.agentId);
        if (foundPrimitive) {
          primitives.remove(foundPrimitive);
        }
      });
    }
    
    // 6) 删除主模型primitive
    const delModel = primitive.get(agentId);
    if (delModel) {
      const foundPrimitive = primitives._primitives.find(p => p.id === delModel.id);
      if (foundPrimitive) {
        primitives.remove(foundPrimitive);
      }
    }
  });

  // 7) 清理可能存在的多边形实体（按ID前缀）
  try {
    const entities = window.$viewer?.entities?.values || [];
    for (let i = 0; i < entities.length; i++) {
      const ent = entities[i];
      if (ent && typeof ent.id === 'string' && ent.id.includes(agentId) && ent.polygon) {
        window.$viewer.entities.remove(ent);
      }
    }
  } catch (e) {
    console.warn('删除 polygonEntity 失败', e);
  }
};

// 实例详情面板控制
const openInstanceDetail = () => {
  showInstanceDetail.value = true;
};

const closeInstanceDetail = () => {
  showInstanceDetail.value = false;
  stopEquipmentPickFromMap({ resumeFollow: false });
  stopCameraFollow();
  selectedInstance.value = null;
  selectedAgentId.value = [];
  store.commit('SET_checkCommInsAgentId', '');
  store.commit('SET_selectedInstanceForMention', null);
  // 触发取消选中事件，清除地图上的线段高亮
  emit('instanceSelect', null);
};

// 点击页面其他地方关闭右键菜单和详情面板
const handleClickOutside = (event) => {
  // 检查点击是否在右键菜单外部
  if (contextMenuVisible.value) {
    const menu = document.querySelector('.context-menu-container');
    if (menu && !menu.contains(event.target)) {
      contextMenuVisible.value = false;
    }
  }
};

// 添加切换子实例展开/折叠的方法
const toggleSubInstances = (instanceKey, event) => {
  // 阻止冒泡，避免触发选中实例的事件
  event.stopPropagation();
  
  const newState = !expandedInstances.value[instanceKey];
  expandedInstances.value[instanceKey] = newState;
  
  console.log(`切换实例 ${instanceKey} 展开状态:`, newState);
};

// 切换选中的路径
const handleWaypointsIndexChange = async () => {
  // 基础校验
  if (!selectedInstance.value || waypointsIndexActive.value === -1) return;
  const agentId = selectedInstance.value.key || selectedInstance.value.agentId;
  let patternSig = runPatternData.value?.patternSig;

  // 重置表格选中行，并恢复之前选中点为默认颜色
  if (selectedWaypointRowIndex.value !== -1) {
    const prevPointId = agentId + 'linePointEntity' + selectedWaypointRowIndex.value;
    let prevEntity = window.$viewer.entities.getById(prevPointId);
    if (prevEntity && prevEntity.point) {
      prevEntity.point.color = Cesium.Color.YELLOW;
    } else {
      const prevPrimitive = store.getters.getPrimitiveModel.get(prevPointId);
      if (prevPrimitive?.point?.color) {
        prevPrimitive.point.color = Cesium.Color.YELLOW;
      } else if (prevPrimitive?.color) {
        prevPrimitive.color = Cesium.Color.YELLOW;
      }
    }
    selectedWaypointRowIndex.value = -1;
  }

  try {
    // 若未初始化运行样式，先拉取一次
    if (!patternSig) {
      await getAgentWaypoints();
      patternSig = runPatternData.value?.patternSig;
    }

    const res = await updateWpsActivate({
      agentId,
      patternSig,
      wpsIndex: waypointsIndexActive.value
    });

    if (res.code === 200) {
      // 更新本地运行样式与路径
      runPatternData.value = res.data;
      const agentPattern = res.data.patternAgents?.find(p => p.agentId === agentId);
      if (agentPattern) {
        selectedInstance.value.waypoints = agentPattern.waypoints || [];
        waypointsIndexActive.value = agentPattern.waypointsIndexActive ?? waypointsIndexActive.value;
        selectedInstance.value.waypoints.forEach((wp, i) => {
          wp.activeWaypoint = i === waypointsIndexActive.value;
        });
      }

      // 清除旧路径（Entities 与 Primitives）
      const baseKey = agentId;
      // 1) 删除 Entities
      if (window.$viewer?.entities.getById(baseKey + 'lineEntity')) {
        window.$viewer.entities.removeById(baseKey + 'lineEntity');
      }
      for (let i = 0; i < 999; i++) {
        const pid = baseKey + 'linePointEntity' + i;
        const lid = pid + 'label';
        if (window.$viewer?.entities.getById(pid)) {
          window.$viewer.entities.removeById(pid);
        }
        if (window.$viewer?.entities.getById(lid)) {
          window.$viewer.entities.removeById(lid);
        }
      }
      // 2) 删除 Primitives
      const primitiveModels = store.getters.getPrimitiveModel;
      const linePrimitiveGroup = store.getters.getLinePrimitiveColl;
      const labelPrimitiveGroup = store.getters.getLabelPrimitiveColl;
      const pointPrimitiveGroup = store.getters.getPointPrimitiveColl;
      try {
        const oldLinePrimitive = primitiveModels.get(baseKey + 'lineEntity');
        if (oldLinePrimitive && linePrimitiveGroup?.remove) {
          linePrimitiveGroup.remove(oldLinePrimitive);
          store.commit('REMOVE_PrimitiveModel', baseKey + 'lineEntity');
        }
      } catch (e) {
        console.warn('删除 Entity 路径线失败', e);
      }
      for (let i = 0; i < 999; i++) {
        try {
          const pId = baseKey + 'linePointEntity' + i;
          const p = primitiveModels.get(pId);
          if (p && pointPrimitiveGroup?.remove) {
            pointPrimitiveGroup.remove(p);
            store.commit('REMOVE_PrimitiveModel', pId);
          }
          const lId = pId + 'label';
          const l = primitiveModels.get(lId);
          if (l && labelPrimitiveGroup?.remove) {
            labelPrimitiveGroup.remove(l);
            store.commit('REMOVE_PrimitiveModel', lId);
          }
        } catch (e) {
          console.warn('删除 Entity 路径点失败', e);
        }
      }

      // 使用内置方法重绘当前激活路径
      _renumberWaypointsOnMap();
      // 标记地图需要刷新编辑态
      updateMapPath(agentId);
      message.success('已切换至选中航路并更新地图');
    } else {
      message.error(res.message || '切换航路失败');
    }
  } catch (err) {
    console.error('切换航路错误:', err);
    message.error('切换航路出错');
  }
};

// 添加新的路径点
const addWaypoint = () => {
  if (!selectedInstance.value || waypointsIndexActive.value === -1) return;
  
  // 获取当前路径
  const currentPath = selectedInstance.value.waypoints[waypointsIndexActive.value];
  if (!currentPath || !currentPath.wps) return;
  
  // 基于最后一个点创建新点，或使用默认值
  const lastPoint = currentPath.wps.length > 0 ? currentPath.wps[currentPath.wps.length - 1] : null;
  const newPoint = {
    wpsCore: lastPoint ? [...lastPoint.wpsCore] : [0, 0, 0, 1, 0],
    useExt: 0,
    speed: 0,
    roll: 0,
    pitch: 0,
    yaw: 0,
    yawEx: 0
  };
  
  // 如果有上一个点，稍微偏移新点位置
  if (lastPoint && newPoint.wpsCore.length >= 3) {
    newPoint.wpsCore[0] += 0.001; // 经度偏移
    newPoint.wpsCore[1] += 0.001; // 纬度偏移
  }
  
  // 添加到路径点数组
  currentPath.wps.push(newPoint);
  // 重新绘制地图上的点与线
  _renumberWaypointsOnMap();
  // 保存修改到服务器
  editRunPattern(currentPath);
  message.success('已添加新路径点');
};

// 删除指定索引的路径点
const removeWaypoint = async (index) => {
  if (!selectedInstance.value || waypointsIndexActive.value === -1) return;
  
  const currentPath = selectedInstance.value.waypoints[waypointsIndexActive.value];
  
  try {
    // 删除地图中对应的点和标签
    removeWaypointFromMap(index);
    
    // 从数组中删除指定索引的路径点
    currentPath.wps.splice(index, 1);

    // 更新选中索引：若删除了选中点则清空；删除前面的点则左移
    if (selectedWaypointRowIndex.value === index) {
      selectedWaypointRowIndex.value = -1;
    } else if (selectedWaypointRowIndex.value > index) {
      selectedWaypointRowIndex.value = selectedWaypointRowIndex.value - 1;
    }
    
    // 重新绘制/删除路径线与点标签（少于2点时删除线）
    _renumberWaypointsOnMap();
    
    // 保存修改到服务器
    await editRunPattern(currentPath);
    
    message.success('已删除路径点');
  } catch (error) {
    console.error('删除路径点失败:', error);
    message.error('删除路径点失败');
  }
};

// 从地图中删除指定索引的路径点（兼容 Entity 与 Primitive）
const removeWaypointFromMap = (index) => {
  if (!window.$viewer || !selectedInstance.value) return;
  
  const pointId = selectedInstance.value.key + 'linePointEntity' + index;
  const labelId = pointId + 'label';
  
  // 删除点实体
  if (window.$viewer.entities.getById(pointId)) {
    window.$viewer.entities.removeById(pointId);
  }
  // 删除标签实体
  if (window.$viewer.entities.getById(labelId)) {
    window.$viewer.entities.removeById(labelId);
  }
  
  // 删除 Primitive 点与标签
  try {
    const primitiveModels = store.getters.getPrimitiveModel;
    const pointPrimitiveColl = store.getters.getPointPrimitiveColl;
    const labelPrimitiveColl = store.getters.getLabelPrimitiveColl;
    const p = primitiveModels.get(pointId);
    const l = primitiveModels.get(labelId);
    if (p && pointPrimitiveColl) {
      pointPrimitiveColl.remove(p);
      primitiveModels.delete(pointId);
    }
    if (l && labelPrimitiveColl) {
      labelPrimitiveColl.remove(l);
      primitiveModels.delete(labelId);
    }
  } catch (err) {
    console.warn('删除 Primitive 路径点失败', err);
  }
};

// 重新编号地图中的路径点和标签（继承颜色，并将模型/军标/标牌移动到首点）
const _renumberWaypointsOnMap = () => {
  if (!window.$viewer || !selectedInstance.value || waypointsIndexActive.value === -1) return;

  const agentId = selectedInstance.value.key || selectedInstance.value.agentId;
  const currentPath = selectedInstance.value.waypoints[waypointsIndexActive.value];
  if (!currentPath || !currentPath.wps) return;

  // 路径点默认蓝色，线保持黄色高亮
  const pointColor = Cesium.Color.BLUE;
  const lineColor = Cesium.Color.YELLOW;

  // 先删除所有现有的点和标签（Entity）
  for (let i = 0; i < 999; i++) {
    const pointId = agentId + 'linePointEntity' + i;
    const labelId = pointId + 'label';
    if (window.$viewer.entities.getById(pointId)) {
      window.$viewer.entities.removeById(pointId);
    }
    if (window.$viewer.entities.getById(labelId)) {
      window.$viewer.entities.removeById(labelId);
    }
  }

  // 同步清理所有旧的 Primitive 点与标签，避免重复残留
  try {
    const primitiveModels = store.getters.getPrimitiveModel;
    const pointColl = store.getters.getPointPrimitiveColl;
    const labelColl = store.getters.getLabelPrimitiveColl;
    for (let i = 0; i < 999; i++) {
      const pId = agentId + 'linePointEntity' + i;
      const lId = pId + 'label';
      const p = primitiveModels.get(pId);
      if (p && pointColl?.remove) {
        try { pointColl.remove(p); } catch (e) {
          console.warn('删除 Primitive 路径点失败', e);
        }
        store.commit('REMOVE_PrimitiveModel', pId);
      }
      const l = primitiveModels.get(lId);
      if (l && labelColl?.remove) {
        try { labelColl.remove(l); } catch (e) {
          console.warn('删除 Primitive 路径点标签失败', e);
        }
        store.commit('REMOVE_PrimitiveModel', lId);
      }
    }
  } catch (e) {
    console.warn('删除 Primitive 路径点失败', e);
  }

  // 重新创建所有点和标签（使用 Primitives）
  const pointList = [];
  currentPath.wps.forEach((waypoint, index) => {
    const position = Cesium.Cartesian3.fromDegrees(
      Number(waypoint.wpsCore[0]),
      Number(waypoint.wpsCore[1]),
      Number(waypoint.wpsCore[2])
    );
    const pointId = agentId + 'linePointEntity' + index;
    const labelId = pointId + 'label';

    // 使用 Primitives 创建点与标签（点为蓝色）
    createPoint(position, pointId, true, pointColor);
    createLabel(position, index, labelId, 'linePointLabelNum', true);

    pointList.push(position);
  });

  // 删除旧的线（Entity 与 Primitive），然后根据点数重建
  const lineId = agentId + 'lineEntity';
  try {
    if (window.$viewer.entities.getById(lineId)) {
      window.$viewer.entities.removeById(lineId);
    }
  } catch (e) {
    console.warn('删除 Entity 路径线失败', e);
  }
  try {
    const primitiveModels = store.getters.getPrimitiveModel;
    const lineColl = store.getters.getLinePrimitiveColl;
    const oldLine = primitiveModels.get(lineId);
    if (oldLine && lineColl?.remove) {
      lineColl.remove(oldLine);
      store.commit('REMOVE_PrimitiveModel', lineId);
    }
  } catch (e) {
    console.warn('删除 Primitive 路径线失败', e);
  }
  if (pointList.length > 1) {
    createPrimitiveLine(lineId, pointList, lineColor, true);
  }

  // 将模型、军标和标牌移动到新路径第一个点
  if (currentPath.wps.length > 0) {
    const first = currentPath.wps[0];
    const firstPos = Cesium.Cartesian3.fromDegrees(
      Number(first.wpsCore[0]),
      Number(first.wpsCore[1]),
      Number(first.wpsCore[2])
    );

    // primitive模型（实体模型使用modelMatrix）
    const modelPrimitive = store.getters.getPrimitiveModel.get(agentId);
    if (modelPrimitive) {
      const hpr = new Cesium.HeadingPitchRoll(40, Cesium.Math.toRadians(90), -80);
      const orientation = Cesium.Transforms.headingPitchRollToFixedFrame(firstPos, hpr);
      modelPrimitive.modelMatrix = orientation;
    }
    // primitive对话框/军标/编号
    const dialogPrimitive = store.getters.getPrimitiveModel.get(agentId + 'dialogPosition');
    if (dialogPrimitive) dialogPrimitive.position = firstPos;
    const iconPrimitive = store.getters.getPrimitiveModel.get(agentId + 'dialogPosition_icon');
    if (iconPrimitive) iconPrimitive.position = firstPos;
    const numPrimitive = store.getters.getPrimitiveModel.get(agentId + 'dialogPosition_insNum');
    if (numPrimitive) numPrimitive.position = firstPos;
    // 同步画布标签（canvasLabel）到首点
    const canvasLabelPrimitive = store.getters.getPrimitiveModel.get(agentId + 'dialogPosition_canvasLabel');
    if (canvasLabelPrimitive) canvasLabelPrimitive.position = firstPos;

    // entity模型/标牌
    const modelEntity = window.$viewer.entities.getById(agentId);
    if (modelEntity) modelEntity.position = firstPos;
    const dialogEntity = window.$viewer.entities.getById(agentId + 'dialogPosition');
    if (dialogEntity) dialogEntity.position = firstPos;
    const iconEntity = window.$viewer.entities.getById(agentId + 'dialogPosition_icon');
    if (iconEntity) iconEntity.position = firstPos;
    const numEntity = window.$viewer.entities.getById(agentId + '_insNum');
    if (numEntity) numEntity.position = firstPos;
    const numEntity2 = window.$viewer.entities.getById(agentId + 'dialogPosition_insNum');
    if (numEntity2) numEntity2.position = firstPos;
    // 同步画布标签（canvasLabel）Entity 到首点（如存在）
    const canvasLabelEntity = window.$viewer.entities.getById(agentId + 'dialogPosition_canvasLabel');
    if (canvasLabelEntity) canvasLabelEntity.position = firstPos;
  }
};

// 上传路径文件
const handleUploadPath = () => {
  // 创建一个隐藏的文件输入元素
  const fileInput = document.createElement('input');
  fileInput.type = 'file';
  fileInput.accept = '.geojson';
  fileInput.style.display = 'none';
  
  // 监听文件选择
  fileInput.addEventListener('change', (event) => {
    const file = event.target.files[0];
    if (file) {
      handleBeforeUpload(file);
    }
  });
  
  // 触发文件选择
  document.body.appendChild(fileInput);
  fileInput.click();
  
  // 完成后移除元素
  setTimeout(() => {
    document.body.removeChild(fileInput);
  }, 100);
};

// 处理上传文件
const handleBeforeUpload = (file) => {
  // 上传的文件为geojson格式，解析文件内容，并判断是否为有效的路径数据
  const reader = new FileReader();
  reader.readAsText(file);
  reader.onload = (e) => {
    try {
      const data = JSON.parse(e.target.result);
      if (data.type === 'FeatureCollection') {
        if (data.features.length > 0) {
          const feature = data.features[0];
          if (feature.geometry.type === 'LineString') {
            const coordinates = feature.geometry.coordinates;
            if (coordinates.length > 1) {
              if (!selectedInstance.value || waypointsIndexActive.value === -1) {
                message.error('请先选择一条路径');
                return;
              }
              
              // 获取当前路径
              const currentPath = selectedInstance.value.waypoints[waypointsIndexActive.value];
              // 清空现有路径点
              currentPath.wps = [];
              
              // 添加新的路径点
              coordinates.forEach((coords, index) => {
                const wps = [
                  Number(coords[0].toFixed(6)),
                  Number(coords[1].toFixed(6)),
                  Number((coords[2] || 0).toFixed(2)),
                  1,
                  index * 10,
                ];
                currentPath.wps.push({
                  wpsCore: wps,
                  pitch: 0,
                  roll: 0,
                  speed: 0,
                  useExt: 0,
                  yaw: 0,
                  yawEx: 0,
                });
              });
              
              // 保存更新的路径
              editRunPattern(currentPath);
              message.success('路径导入成功！');
            } else {
              message.error('路径数据至少需要两个点。');
            }
          } else {
            message.error('路径数据必须是LineString类型。');
          }
        } else {
          message.error('路径数据不能为空。');
        }
      } else {
        message.error('数据类型必须是FeatureCollection。');
      }
    } catch (error) {
      console.error('解析文件失败:', error);
      message.error('文件格式不正确。');
    }
  };
};

// 删除路径
const _handleDeletePath = () => {
  if (!selectedInstance.value || waypointsIndexActive.value === -1) {
    message.warning('请先选择要删除的路径');
    return;
  }
  
  if (selectedInstance.value.waypoints.length <= 1) {
    message.warning('至少需要保留一条路径');
    return;
  }
  
  // 调用删除路径API
  deleteWayPoint({
    agentId: selectedInstance.value.key,
    patternSig: editingRunStyle.value.patternSigRef || '', // 需要确保有patternSig
    wpsKey: selectedInstance.value.waypoints[waypointsIndexActive.value].wpsKey
  }).then(res => {
    if (res.code === 200) {
      // 更新本地数据
      selectedInstance.value.waypoints.splice(waypointsIndexActive.value, 1);
      // 更新活动路径索引
      if (waypointsIndexActive.value >= selectedInstance.value.waypoints.length) {
        waypointsIndexActive.value = selectedInstance.value.waypoints.length - 1;
      }
      
      message.success('已删除路径');
      
      // 更新实例树
      store.commit('SET_updateInstanceTree', store.getters.getUpdateInstanceTree + 1);
    } else {
      message.error(res.message || '删除路径失败');
    }
  }).catch(err => {
    console.error('删除路径错误:', err);
    message.error('删除路径失败');
  });
};

// 闭合路径
const handleClosePath = () => {
  if (!selectedInstance.value || waypointsIndexActive.value === -1) {
    message.warning('请先选择要闭合的路径');
    return;
  }
  
  // 获取当前路径
  const currentPath = selectedInstance.value.waypoints[waypointsIndexActive.value];
  if (!currentPath || !currentPath.wps || currentPath.wps.length < 3) {
    message.warning('路径点数量不足，无法闭合');
    return;
  }
  
  // 获取第一个点和最后一个点
  const first = currentPath.wps[0];
  const last = currentPath.wps[currentPath.wps.length - 1];
  
  // 检查第一个点和最后一个点是否已经相同
  if (first.wpsCore[0] === last.wpsCore[0] && 
      first.wpsCore[1] === last.wpsCore[1] && 
      first.wpsCore[2] === last.wpsCore[2]) {
    message.info('路径已经闭合');
    return;
  }
  
  // 复制第一个点作为最后一个点
  currentPath.wps.push({
    wpsCore: [...first.wpsCore],
    pitch: 0,
    roll: 0,
    speed: 0,
    useExt: 0,
    yaw: 0,
    yawEx: 0
  });
  
  // 保存更新的路径
  editRunPattern(currentPath);
  message.success('已闭合路径');
};

//输入结束后光标离开输入框时触发改变任务路径位置和poi的修改
const changeWayPointLine = (item, num, value, index) => {
  if (sessionStorage.getItem('isEmits') === 1) return;
  
  // 更新数据
  if (num === 1) {
    item.wps[index].wpsCore[0] = Number(value)
  } else if (num === 2) {
    item.wps[index].wpsCore[1] = Number(value)
  } else if (num === 3) {
    item.wps[index].wpsCore[2] = Number(value)
  } else if (num === 4) {
    item.wps[index].wpsCore[3] = Number(value)
  } else if (num === 5) {
    item.wps[index].wpsCore[4] = Number(value)
  }
  
  const pos = Cesium.Cartesian3.fromDegrees(
    Number(item.wps[index].wpsCore[0]), 
    Number(item.wps[index].wpsCore[1]), 
    Number(item.wps[index].wpsCore[2])
  );
  
  const agentId = selectedInstance.value.key;
  const pointId = agentId + 'linePointEntity' + index;
  const labelId = pointId + 'label';
  const lineId = agentId + 'lineEntity';
  
  // 更新点位置
  let pointEntity = window.$viewer.entities.getById(pointId);
  if (pointEntity) {
    pointEntity.position = pos; // 改变点的位置
  } else {
    // 如果不是entity，尝试从primitive中获取
    pointEntity = store.getters.getPrimitiveModel.get(pointId);
    if (pointEntity) {
      pointEntity.position = pos;
    }
  }
  
  // 更新标签位置
  let labelEntity = window.$viewer.entities.getById(labelId);
  if (labelEntity) {
    labelEntity.position = pos;
  } else {
    labelEntity = store.getters.getPrimitiveModel.get(labelId);
    if (labelEntity) {
      labelEntity.position = pos;
    }
  }
  
  // 更新线位置
  let lineEntity = window.$viewer.entities.getById(lineId);
  if (lineEntity && lineEntity.polyline) {
    // 获取当前线的位置数组
    const positions = lineEntity.polyline.positions.getValue(Cesium.JulianDate.now());
    if (positions && index < positions.length) {
      // 更新对应索引的位置
      positions[index] = pos;
      // 强制线重新渲染
      lineEntity.polyline.positions = [...positions];
    }
  } else {
    // 如果不是entity，尝试从primitive中获取
    lineEntity = store.getters.getPrimitiveModel.get(lineId);
    if (lineEntity && lineEntity.positions) {
      if (index < lineEntity.positions.length) {
        lineEntity.positions[index] = pos;
        // 强制线重新渲染
        const tempPositions = [...lineEntity.positions];
        lineEntity.positions = tempPositions;
      }
    }
  }
  
  // 如果是第一个点，还需要更新模型和对话框等相关实体的位置
  if (index === 0) {
    // 更新模型位置和朝向
    const modelEntity = store.getters.getPrimitiveModel.get(agentId);
    if (modelEntity) {
      const hpr = new Cesium.HeadingPitchRoll(40, Cesium.Math.toRadians(90), -80);
      const orientation = Cesium.Transforms.headingPitchRollToFixedFrame(pos, hpr);
      modelEntity.modelMatrix = orientation;
    }
    
    // 更新对话框位置
    const dialogEntity = store.getters.getPrimitiveModel.get(agentId + 'dialogPosition');
    if (dialogEntity) {
      dialogEntity.position = pos;
    }
    
    // 更新图标位置
    const iconEntity = store.getters.getPrimitiveModel.get(agentId + 'dialogPosition_icon');
    if (iconEntity) {
      iconEntity.position = pos;
    }
    
    // 更新编号位置
    const numEntity = store.getters.getPrimitiveModel.get(agentId + 'dialogPosition_insNum');
    if (numEntity) {
      numEntity.position = pos;
    }
    // 同步画布标签（canvasLabel）到首点
    const canvasLabelPrimitive = store.getters.getPrimitiveModel.get(agentId + 'dialogPosition_canvasLabel');
    if (canvasLabelPrimitive) {
      canvasLabelPrimitive.position = pos;
    }
    
    // 对于entity类型，也需要检查并更新
    const modelEntityE = window.$viewer.entities.getById(agentId);
    if (modelEntityE) {
      modelEntityE.position = pos;
    }
    
    const dialogEntityE = window.$viewer.entities.getById(agentId + 'dialogPosition');
    if (dialogEntityE) {
      dialogEntityE.position = pos;
    }
    
    const iconEntityE = window.$viewer.entities.getById(agentId + 'dialogPosition_icon');
    if (iconEntityE) {
      iconEntityE.position = pos;
    }
    
    const numEntityE = window.$viewer.entities.getById(agentId + '_insNum');
    if (numEntityE) {
      numEntityE.position = pos;
    }
    // 同步画布标签（canvasLabel）Entity 到首点（如存在）
    const canvasLabelEntityE = window.$viewer.entities.getById(agentId + 'dialogPosition_canvasLabel');
    if (canvasLabelEntityE) {
      canvasLabelEntityE.position = pos;
    }
  }
  // 检查是否在编辑模式中
  if (store.getters.getIsEditMode) {
    // 清除现有中点
    updateMidPoints();
  }
  
  // 保存更改到后端
  editRunPattern(item, index);
};

// 选中表格行时高亮并将地图对应点变为红色
const handleSelectWaypointRow = (index) => {
  // 恢复上一个选中点颜色（改为蓝色而不是黄色）
  if (selectedWaypointRowIndex.value !== -1 && selectedWaypointRowIndex.value !== index) {
    setWaypointPointColor(selectedWaypointRowIndex.value, Cesium.Color.BLUE);
  }
  selectedWaypointRowIndex.value = index;
  setWaypointPointColor(index, Cesium.Color.RED);
  moveCameraToWaypoint(index);
};

// 根据索引设置路径点颜色（兼容 Entity/Primitive）
const setWaypointPointColor = (index, color) => {
  try {
    const agentId = selectedInstance.value?.key || selectedInstance.value?.agentId;
    const pointId = agentId + 'linePointEntity' + index;
    // Entity 情况
    const e = window.$viewer.entities.getById(pointId);
    if (e && e.point) {
      e.point.color = color;
      return;
    }
    // Primitive 情况
    const p = store.getters.getPrimitiveModel.get(pointId);
    if (p?.point?.color !== undefined) {
      p.point.color = color;
    } else if (p?.color !== undefined) {
      p.color = color;
    }
  } catch (err) {
    console.warn('设置路径点颜色失败', err);
  }
};

// 重置指定实例的所有路径点颜色为蓝色（兼容 Entity/Primitive）
const resetWaypointColorsToBlueForInstance = (agentId) => {
  try {
    if (!agentId || !window.$viewer) return;
    for (let i = 0; i < 999; i++) {
      const pointId = agentId + 'linePointEntity' + i;
      // Entity 情况
      const e = window.$viewer.entities.getById(pointId);
      if (e?.point) {
        e.point.color = Cesium.Color.BLUE;
      }
      // Primitive 情况
      const p = store.getters.getPrimitiveModel.get(pointId);
      if (p?.point?.color !== undefined) {
        p.point.color = Cesium.Color.BLUE;
      } else if (p?.color !== undefined) {
        p.color = Cesium.Color.BLUE;
      }
    }
  } catch (err) {
    console.warn('重置实例路径点为蓝色失败', err);
  }
};
 
// 相机飞至指定索引的路径点
const moveCameraToWaypoint = (index) => {
  try {
    if (!window.$viewer || waypointsIndexActive.value === -1 || !selectedInstance.value) return;
    const currentPath = selectedInstance.value.waypoints[waypointsIndexActive.value];
    const wp = currentPath?.wps?.[index];
    if (!wp) return;
    const lon = Number(wp.wpsCore[0]);
    const lat = Number(wp.wpsCore[1]);
    const alt = Number(wp.wpsCore[2]);
    const destination = Cesium.Cartesian3.fromDegrees(lon, lat, Math.max(alt + 500, 800));
    window.$viewer.camera.flyTo({
      destination,
      duration: 0.8,
      orientation: {
        heading: window.$viewer.camera.heading,
        pitch: window.$viewer.camera.pitch,
        roll: 0
      }
    });
  } catch (err) {
    console.warn('移动相机到路径点失败', err);
  }
};
 
// 更新中点位置
const updateMidPoints = () => {
  // 重新添加中点
  const agentId = selectedInstance.value.key;
  const lineId = agentId + 'lineEntity';
  // 清除已有的中点
  const midPointEntities = window.$viewer.entities.values.filter(entity => 
    entity.properties && 
    entity.properties.isAddPoint && 
    entity.properties.isAddPoint.getValue() && 
    entity.properties.lineId._value === lineId
  );
  
  midPointEntities.forEach(entity => {
    window.$viewer.entities.remove(entity);
  });
  
  
  // 检查线是否为primitive
  const primitiveModel = store.getters.getPrimitiveModel.get(lineId);
  if (primitiveModel && primitiveModel.positions && primitiveModel.positions.length > 1) {
    // 对每个线段添加中点
    for (let i = 0; i < primitiveModel.positions.length - 1; i++) {
      const pos1 = primitiveModel.positions[i];
      const pos2 = primitiveModel.positions[i + 1];
      
      // 计算中点位置
      const midPoint = Cesium.Cartesian3.lerp(pos1, pos2, 0.5, new Cesium.Cartesian3());
      
      // 添加中点实体 - 使用加号图片而不是点
      window.$viewer.entities.add({
        position: midPoint,
        billboard: {
          image: '/src/assets/image/add.png',
          width: 20,
          height: 20,
          pixelOffset: new Cesium.Cartesian2(0, 0),
          verticalOrigin: Cesium.VerticalOrigin.CENTER,
          horizontalOrigin: Cesium.HorizontalOrigin.CENTER,
          scale: 1.0
        },
        properties: {
          isAddPoint: true,
          lineId: lineId,
          segmentIndex: i,
          isPrimitive: true
        }
      });
    }
  }
};

// 路径修改面板中的修改运行样式事件
const editRunPattern = async (item) => {
  if (!selectedInstance.value || !item) return;
  // if(!selectedInstance.value.patternSigRef)return;
  let updatePointData = {
    agentId: selectedInstance.value.key,
    patternSig: editingRunStyle.value.patternSigRef || '', // 需要确保有patternSig
    ...item
  };
  
  try {
    const res = await updateWayPoint(updatePointData);
    if (res.code === 200) {
      message.success('修改成功！');
      // 更新地图上的路径显示
      updateMapPath(selectedInstance.value.key, item);
      // 触发地图更新
      store.commit('SET_updateInstanceTree', store.getters.getUpdateInstanceTree + 1);
    } else {
      message.error(res.message || '修改路径失败');
    }
  } catch (err) {
    console.error('更新路径错误:', err);
    // message.error('修改路径失败');
  }
};

// 更新地图上的路径显示
const updateMapPath = (agentId) => {
  // 需要根据实际项目中的地图操作方法进行实现
  let editIsChangeWayPointPath = store.getters.getEditIsChangeWayPointPath || [];
  if (!editIsChangeWayPointPath.includes(agentId)) {
    editIsChangeWayPointPath.push(agentId);
    store.commit('SET_editIsChangeWayPointPath', editIsChangeWayPointPath);
  }
};

// 动作相关方法
// 获取实例的所有动作
const getAction = (id) => {
  openScenarios.value = route.query.simulationSig;
  getActionByAgentId({
    simulationId: openScenarios.value,
    agentId: id
  }).then(res => {
    if (res.code === 200) {
      getAgentWaypoints();
      // 为每个action添加一个isSelected属性
      for (const iterator of res.data.action) {
        iterator.isSelected = false;
      }
      exampleActionList.value = res.data.action.filter(item => item.access === 1);
      //循环判断exampleActionList.value中的access是否为1，如果不为1则不显示在页面中从数组中移除,如果不存在access那么默认是1
      // for (const iterator of exampleActionList.value) {
      //   if (iterator.access !== 1 && iterator.access !== undefined) {
      //     exampleActionList.value.splice(exampleActionList.value.indexOf(iterator), 1);
      //   }
      // }
    }else {
      exampleActionList.value = [];
    }
  });
};

// 获取到运行样式中该实例的路径
const getAgentWaypoints = async (_item = null) => {
  if (!selectedInstance.value) return;
  
  let reqData = {
    agentId: selectedInstance.value.key,
    simulationId: openScenarios.value
  };
  
  await getPatternByAgentId(reqData).then(res => {
    if (res.code === 200) {
      if (!res.data.patternAgents) {
        return;
      }
      runPatternData.value = res.data;
      // 循环res.data.patternAgents，找到agentId为selectedInstance.value.key的数据，然后将waypoints赋值给actionWayList
      for (const iterator of res.data.patternAgents) {
        if (iterator.agentId === selectedInstance.value.key) {
          actionWayList.value = applyActionWaypointsDraftToList(
            Array.isArray(iterator.waypoints) ? JSON.parse(JSON.stringify(iterator.waypoints)) : []
          );
          waypointsIndexActive.value = iterator.waypointsIndexActive
          return;
        }
      }
    }
  });
};

// 点击动作
const triggerAction = (item) => {
  stopEquipmentPickFromMap({ resumeFollow: true });
  for (const iterator of exampleActionList.value) {
    if (iterator.isSelected) {
      iterator.isSelected = false;
    }
  }
  item.isSelected = true;
  
  // 深拷贝动作参数
  let copyVar = JSON.parse(JSON.stringify(item.vardefs));
  actionVardefsListForm.value = copyVar.filter(item => item.access === 1);
  checkActionData.value = item;
  showActionVardefs.value = true;
  
  // 循环actionVardefsListForm，处理Location类型的参数
  for (const iterator of actionVardefsListForm.value) {
    if (iterator.varType === 'Location') {
      // 使用动作ID生成唯一的点ID
      const uniquePointId = selectedInstance.value.key + 'actionPoint_' + checkActionData.value.axnKeyword;
      const uniqueLabelId = uniquePointId + 'label';
      
      // 首先检查地图上是否已存在该动作的点
      const existingPoint = window.$viewer.entities.getById(uniquePointId);
      
      if (existingPoint) {
        // 如果地图上存在点，从点的位置更新varDefault
        const position = existingPoint.position.getValue(Cesium.JulianDate.now());
        const cartographic = Cesium.Cartographic.fromCartesian(position);
        const longitude = Cesium.Math.toDegrees(cartographic.longitude);
        const latitude = Cesium.Math.toDegrees(cartographic.latitude);
        const height = cartographic.height || 0;
        
        // 更新varDefault以显示坐标信息
        iterator.varDefault = [longitude.toString(), latitude.toString(), height.toString(), '0', '0'];
      } else if (iterator.varDefault.length > 0) {
        // 如果地图上不存在点但varDefault有值，则创建点
        if (window.$viewer) {
          let pointEntity = window.$viewer.entities.add({
            position: Cesium.Cartesian3.fromDegrees(Number(iterator.varDefault[0]), Number(iterator.varDefault[1]), Number(iterator.varDefault[2]) || 0),
            id: uniquePointId,
            point: {
              pixelSize: 10,
              color: Cesium.Color.BLUE,
              heightReference: Cesium.HeightReference.CLAMP_TO_GROUND
            }
          });
          // 添加标签显示编号
          window.$viewer.entities.add({
            position: pointEntity.position.getValue(Cesium.JulianDate.now()),
            name: 'agentKeyModel',
            id: uniqueLabelId,
            label: {
              text: checkActionData.value.axnNameI18n || '1',
              fillColor: Cesium.Color.WHITE,
              backgroundColor: Cesium.Color.BLACK,
              font: '18px sans-serif',
              style: Cesium.LabelStyle.FILL_AND_OUTLINE,
              outlineWidth: 2,
              pixelOffset: new Cesium.Cartesian2(15, 0)
            }
          });
        }
      }
      // 如果地图上没有点且varDefault为空，则不做任何操作，保持显示"选择目标点"按钮
    }
  }
};

const persistWaypointsDraftsForExecution = async ({
  agentId = selectedInstance.value?.key,
  vardefs = actionVardefsListForm.value,
  patternData = runPatternData.value
} = {}) => {
  const simulationSig = openScenarios.value || route.query.simulationSig || '';
  const scopeKey = simulationSig && agentId ? `${simulationSig}::${agentId}` : null;
  const draft = scopeKey ? store.getters.getActionWaypointsDraft?.[scopeKey] : null;
  const patternSig = patternData?.patternSig;

  if (!scopeKey || !draft || !agentId || !patternSig) return;

  const neededKeys = vardefs
    .filter(v => v?.varType === 'Waypoints' && v?.checkWayKey)
    .map(v => v.checkWayKey);

  const uniqueNeededKeys = Array.from(new Set(neededKeys));

  for (const wpsKey of uniqueNeededKeys) {
    const d = draft[wpsKey];
    if (!d || !Array.isArray(d.wps)) continue;

    const wps = JSON.parse(JSON.stringify(d.wps));

    if (d.isTemp) {
      const beforeKeys = new Set();
      if (patternData?.patternAgents) {
        for (const p of patternData.patternAgents) {
          if (p?.agentId === agentId && Array.isArray(p?.waypoints)) {
            for (const w of p.waypoints) {
              if (w?.wpsKey) beforeKeys.add(w.wpsKey);
            }
            break;
          }
        }
      }

      const res = await saveWayPoint({ agentId, patternSig, wps });
      if (!res || res.code !== 200) {
        throw new Error(res?.message || '保存路径失败');
      }

      store.commit('REMOVE_actionWaypointsDraft', { scopeKey, wpsKey });

      const latestPatternResponse = await getPatternByAgentId({
        agentId,
        simulationId: simulationSig
      });
      const latestPatternData = latestPatternResponse?.code === 200
        ? latestPatternResponse.data
        : null;

      const afterKeys = new Set();
      if (latestPatternData?.patternAgents) {
        for (const p of latestPatternData.patternAgents) {
          if (p?.agentId === agentId && Array.isArray(p?.waypoints)) {
            for (const w of p.waypoints) {
              if (w?.wpsKey) afterKeys.add(w.wpsKey);
            }
            break;
          }
        }
      }

      let newKey = null;
      for (const k of afterKeys) {
        if (!beforeKeys.has(k)) {
          newKey = k;
          break;
        }
      }

      if (newKey) {
        for (const vardef of vardefs) {
          if (vardef?.varType === 'Waypoints' && vardef?.checkWayKey === wpsKey) {
            vardef.checkWayKey = newKey;
          }
        }
      }
    } else {
      const res = await updateWayPoint({ agentId, patternSig, wpsKey, wps });
      if (!res || res.code !== 200) {
        throw new Error(res?.message || '更新路径失败');
      }
      store.commit('REMOVE_actionWaypointsDraft', { scopeKey, wpsKey });
    }
  }
};

// 执行动作
const handlExecuteAction = async () => {
  if (!selectedInstance.value?.key || !checkActionData.value) return;

  const executedAgentId = String(selectedInstance.value.key);
  const executedAction = JSON.parse(JSON.stringify(checkActionData.value));
  const executedVardefs = JSON.parse(JSON.stringify(actionVardefsListForm.value || []));
  const executedWaypoints = JSON.parse(JSON.stringify(actionWayList.value || []));
  const executedPatternData = JSON.parse(JSON.stringify(runPatternData.value || {}));
  const executedRecordSig = store.getters.getCurrentRecordSigMap?.[route.query.simulationSig] || '';
  handleActionLoading.value = true;

  try {
    await nextTick();
    await new Promise(resolve => requestAnimationFrame(() => resolve()));

    let axnVars = {};

    if (executedVardefs.length > 0) {
      for (const vardef of executedVardefs) {
        const varKeyword = vardef?.varKeyword;
        if (!varKeyword) continue;

        if (vardef.varType === 'Location') {
          const values = Array.isArray(vardef.varDefault) ? vardef.varDefault : [];
          axnVars[varKeyword] = values.map(v => String(v));
          continue;
        }

        if (vardef.varType === 'Waypoints') {
          const wpsKey = vardef?.checkWayKey;
          const currentWaypoint = wpsKey
            ? executedWaypoints.find(w => w?.wpsKey === wpsKey)
            : null;

          const wps = Array.isArray(currentWaypoint?.wps) ? currentWaypoint.wps : [];
          vardef.varDefault = wps;
          axnVars[varKeyword] = wps.map(obj => JSON.stringify(obj));
          continue;
        }

        if (vardef.varType === 'Number') {
          const values = Array.isArray(vardef.varDefault) ? vardef.varDefault : [];
          axnVars[varKeyword] = Number(values[0]);
          continue;
        }

        const values = Array.isArray(vardef.varDefault) ? vardef.varDefault : [];
        axnVars[varKeyword] = values[0];
      }
    }

    if (isLaunchAction(executedAction)) {
      axnVars = completeLaunchActionParams({
        action: executedAction,
        visibleParams: axnVars,
        runtimePositions: store.getters.getAllAgentPosition
      });
    } else if (executedAction.axnKeyword === 'ActiveSuppression') {
      axnVars = completeTargetLocationActionParams({
        action: executedAction,
        visibleParams: axnVars,
        runtimePositions: store.getters.getAllAgentPosition
      });
    }

    await persistWaypointsDraftsForExecution({
      agentId: executedAgentId,
      vardefs: executedVardefs,
      patternData: executedPatternData
    });

    const reqData = {
      patternId: 'test',
      agentId: executedAgentId,
      parameters: [{
        axnKeyword: executedAction.axnKeyword,
        axnVars: [JSON.stringify(axnVars)]
      }],
      recordSig: executedRecordSig
    };

    const res = await PoiCmd(reqData);
    if (res.code === 200) {
      if (isLaunchAction(executedAction)) {
        message.success('指令已提交，等待导弹脱离');
        monitorLaunchSeparation(executedAgentId);
      } else {
        if (shouldAutoTrackAction(executedAction)) {
          trackRuntimePrimitive(executedAgentId);
        }
        message.success('执行成功！');
      }
      if (String(selectedInstance.value?.key || '') === executedAgentId) {
        await getAgentWaypoints();
      }
      return;
    }

    message.error('请求错误！');
  } catch (e) {
    message.error(e?.message || '请求错误！');
  } finally {
    handleActionLoading.value = false;
  }
};

// 删除点
const removePoint = (item) => {
  item.varDefault = [];
  if (window.$viewer && checkActionData.value) {
    // 使用与triggerAction相同的ID生成逻辑
    const uniquePointId = selectedInstance.value.key + 'actionPoint_' + checkActionData.value.axnKeyword;
    const uniqueLabelId = uniquePointId + 'label';
    
    window.$viewer.entities.removeById(uniquePointId);
    window.$viewer.entities.removeById(uniqueLabelId);
  }
};

// 获取Location类型参数的经度
const getLocationLongitude = (item) => {
  if (item.varDefault && item.varDefault.length > 0) {
    return Number(item.varDefault[0]) || 0;
  }
  return 0;
};

// 获取Location类型参数的纬度
const getLocationLatitude = (item) => {
  if (item.varDefault && item.varDefault.length > 1) {
    return Number(item.varDefault[1]) || 0;
  }
  return 0;
};

// 获取Location类型参数的高度
const getLocationHeight = (item) => {
  if (item.varDefault && item.varDefault.length > 2) {
    return Number(item.varDefault[2]) || 0;
  }
  return 0;
};

// 处理Location类型参数的坐标变更
const handleLocationChange = (item, field, value) => {
  const numValue = Number(value);
  
  // 验证输入值的有效性
  if (isNaN(numValue)) {
    message.error('请输入有效的数字');
    return;
  }
  
  // 确保varDefault数组有足够的元素
  if (!item.varDefault || item.varDefault.length < 3) {
    item.varDefault = ['0', '0', '0'];
  }
  
  // 根据字段类型更新对应的值
  const fieldIndex = {
    longitude: 0,
    latitude: 1,
    height: 2
  }[field];
  
  if (fieldIndex !== undefined) {
    // 验证经纬度范围
    if (field === 'longitude' && (numValue < -180 || numValue > 180)) {
      message.error('经度值应在-180到180之间');
      return;
    }
    if (field === 'latitude' && (numValue < -90 || numValue > 90)) {
      message.error('纬度值应在-90到90之间');
      return;
    }
    
    // 更新数组中的值
    item.varDefault[fieldIndex] = value.toString();
    
    // 更新地图中的点位置
    updateLocationPointOnMap(item);
    
    console.log(`${field}已更新为:`, value, '完整坐标:', item.varDefault);
  }
};

// 更新地图中Location点的位置
const updateLocationPointOnMap = (item) => {
  if (!window.$viewer || !selectedInstance.value || !checkActionData.value) return;
  
  const longitude = getLocationLongitude(item);
  const latitude = getLocationLatitude(item);
  const height = getLocationHeight(item);
  
  // 验证坐标值
  if (longitude === 0 && latitude === 0) return;
  
  // 创建新的位置
  const newPosition = Cesium.Cartesian3.fromDegrees(longitude, latitude, height);
  
  // 使用与triggerAction相同的ID生成逻辑
  const uniquePointId = selectedInstance.value.key + 'actionPoint_' + checkActionData.value.axnKeyword;
  const uniqueLabelId = uniquePointId + 'label';
  
  let pointEntity = window.$viewer.entities.getById(uniquePointId);
  let labelEntity = window.$viewer.entities.getById(uniqueLabelId);
  
  if (pointEntity) {
    // 更新现有点的位置
    pointEntity.position = newPosition;
  } else {
    // 如果点不存在，创建新的点
    pointEntity = window.$viewer.entities.add({
      position: newPosition,
      id: uniquePointId,
      point: {
        pixelSize: 10,
        color: Cesium.Color.BLUE,
        heightReference: Cesium.HeightReference.CLAMP_TO_GROUND
      }
    });
  }
  
  if (labelEntity) {
    // 更新现有标签的位置
    labelEntity.position = newPosition;
  } else {
    // 如果标签不存在，创建新的标签
    window.$viewer.entities.add({
      position: newPosition,
      name: 'agentKeyModel',
      id: uniqueLabelId,
      label: {
        text: checkActionData.value.axnNameI18n || '1',
        fillColor: Cesium.Color.WHITE,
        backgroundColor: Cesium.Color.BLACK,
        font: '18px sans-serif',
        style: Cesium.LabelStyle.FILL_AND_OUTLINE,
        outlineWidth: 2,
        pixelOffset: new Cesium.Cartesian2(15, 0)
      }
    });
  }
  
  // 可选：将视角移动到新位置
  // window.$viewer.camera.flyTo({
  //   destination: newPosition,
  //   duration: 1.0
  // });
};

// 选择目标点
const checkPointPostiion = (item) => {
  isDrawing.value = true; // 设置为绘制状态
  pauseCameraFollowForMapPick();
  drawData.value = item;
  drawType.value = 0;
  if (editCesium.value) {
    // 传递动作本身的信息，而不是参数信息
    editCesium.value.showCheckMap('point', selectedInstance.value.key, 0, {
      ...item, // 参数信息
      actionInfo: checkActionData.value // 动作本身的信息
    });
  }
  message.info('左击地图选择目标点！按ESC取消绘制');
  showTooltip('鼠标左击选择位置点，双击后移动鼠标修改位置');
};

// 修改路径点数据
const handleWaypointChange = (item, record, field, value) => {
  // 找到当前选中的路径
  const currentWaypoint = actionWayList.value.find(w => w.wpsKey === item.checkWayKey);
  
  if (!currentWaypoint) return;
  
  // 找到对应的索引
  const index = item.wayPointsDataSource.findIndex(wp => wp === record);
  if (index === -1) return;
  
  // 更新数据源
  const wpsCore = [...currentWaypoint.wps[index].wpsCore];
  const fieldIndex = {
    longitude: 0,
    latitude: 1,
    height: 2
  }[field];
  
  wpsCore[fieldIndex] = Number(value);
  currentWaypoint.wps[index].wpsCore = wpsCore;
  
  // 同步到显示数据
  item.wayPointsDataSource[index][field] = value;
  
  // 更新路径数据
  updateWaypointData(currentWaypoint.wps, currentWaypoint.wpsKey);
};

// 选择路径时获取路径并绘制
const handleChangeWaypoint = async (item) => {
  item.wayPointsDataSource = [];
  
  // 删除现有路径相关的 Entities
  for (let nn = 0; nn < 999; nn++) {
    const pid = selectedInstance.value.key + 'linePointEntity' + nn;
    const lid = pid + 'label';
    if (window.$viewer.entities.getById(pid)) {
      window.$viewer.entities.removeById(pid);
    }
    if (window.$viewer.entities.getById(lid)) {
      window.$viewer.entities.removeById(lid);
    }
  }
  if (window.$viewer.entities.getById(selectedInstance.value.key + 'lineEntity')) {
    window.$viewer.entities.removeById(selectedInstance.value.key + 'lineEntity');
  }
  
  // 同步清理 primitives 中的路径对象
  try {
    const baseKey = selectedInstance.value.key;
    const primitiveModels = store.getters.getPrimitiveModel;
    const pointColl = store.getters.getPointPrimitiveColl;
    const labelColl = store.getters.getLabelPrimitiveColl;
    const lineColl = store.getters.getLinePrimitiveColl;
    const line = primitiveModels.get(baseKey + 'lineEntity');
    if (line && lineColl) {
      lineColl.remove(line);
      primitiveModels.delete(baseKey + 'lineEntity');
    }
    for (let i = 0; i < 999; i++) {
      const pid = baseKey + 'linePointEntity' + i;
      const lid = pid + 'label';
      const p = primitiveModels.get(pid);
      const l = primitiveModels.get(lid);
      if (p && pointColl) {
        pointColl.remove(p);
        primitiveModels.delete(pid);
      }
      if (l && labelColl) {
        labelColl.remove(l);
        primitiveModels.delete(lid);
      }
    }
  } catch (err) {
    console.warn('清理 primitives 路径对象失败', err);
  }
  
  for (const iterator of actionWayList.value) {
    if (iterator.wpsKey === item.checkWayKey) {
      item.varDefault = iterator.wps;
      let pointList = [];
      
      // 先判断是否有之前的路径，有的话先删除
      if (window.$viewer.entities.getById(selectedInstance.value.key + 'lineEntity')) {
        window.$viewer.entities.removeById(selectedInstance.value.key + 'lineEntity');
      }
      
      // 循环iterator.wps，获取到经纬度值，然后绘制点
      for (let num = 0; num < iterator.wps.length; num++) {
        const posItem = iterator.wps[num];
        item.wayPointsDataSource.push({
          longitude: posItem.wpsCore[0],
          latitude: posItem.wpsCore[1],
          height: posItem.wpsCore[2],
          original: posItem // 保存原始数据引用
        });
        
        const position = Cesium.Cartesian3.fromDegrees(posItem.wpsCore[0], posItem.wpsCore[1], posItem.wpsCore[2]);
        const pointId = selectedInstance.value.key + 'linePointEntity' + num;
        const labelId = pointId + 'label';
        // 使用 primitives 绘制点与标签
        createPoint(position, pointId, true, Cesium.Color.BLUE);
        createLabel(position, num, labelId, 'linePointLabelNum', true);
        // primitive 线段使用位置数组
        pointList.push(position);
      }
      
      // 使用 primitives 创建路径线，保持与编辑组件一致
      createPrimitiveLine(selectedInstance.value.key + 'lineEntity', pointList, Cesium.Color.YELLOW, true);
      return;
    }
  }
};

// 添加新路径
const addWayPoint = (item, type) => {
  isDrawing.value = true; // 设置为绘制状态
  pauseCameraFollowForMapPick();
  drawType.value = type;
  drawData.value = item;
  if (editCesium.value) {
    editCesium.value.showCheckMap('line', selectedInstance.value.key, 0);
  }
  message.info('左击地图选择路径点！按ESC取消绘制');
  showTooltip('鼠标左击绘制航路，右击结束绘制');
  
  // 先判断是否有之前的路径，有的话先删除
  if (window.$viewer.entities.getById(selectedInstance.value.key + 'lineEntity')) {
    window.$viewer.entities.removeById(selectedInstance.value.key + 'lineEntity');
  }
  
  let num = 0;
  // 循环iterator.wps，获取到经纬度值，然后绘制点
  for (const iterator of actionWayList.value) {
    if (iterator.wpsKey === item.checkWayKey) {
      for (const _posItem of iterator.wps) {
        // 判断是否有之前的点，有的话先删除
        let entity = window.$viewer.entities.getById(selectedInstance.value.key + 'linePointEntity' + num);
        if (entity) {
          window.$viewer.entities.remove(entity);
          window.$viewer.entities.removeById(selectedInstance.value.key + 'linePointEntity' + num + 'label');
        }
        num++;
      }
      item.checkWayKey = null;
      return;
    }
  }
};

// 更新路径数据
const updateWaypointData = (wps, wpsKey) => {
  if (!selectedInstance.value || !wpsKey || !Array.isArray(wps)) return;
  const wpsCopy = JSON.parse(JSON.stringify(wps));
  upsertActionWaypointsDraft(wpsKey, wpsCopy, false);
  updateActionWaypointGraphics(selectedInstance.value.key, wpsCopy);
};

// 绘制结束后向运行样式中添加路径
const _drawEndAddWaypoint = (wps) => {
  drawEndAddWaypoint(wps);
};

// 修改位置参数
const changeLocation = (item) => {
  // 处理位置参数变化
  console.log('位置参数变化:', item);
};

// cesiumEditEntity 相关方法
// 绘制完成后子组件调用该父组件函数传递参数
const getDrawWayPointValue = async (pos, type) => {
  isDrawing.value = false; // 重置绘制状态
  if (type === 'point') {
    drawType.value = null;
    // 012经纬高，3参考高，4仿真时间戳
    drawData.value.varDefault = [pos[0].position[0], pos[0].position[1], 0, 0, 0];
  } else {
    drawData.value.varDefault = pos[0].positions;
    let id = pos[0].id;
    if (drawType.value === 2) {
      let actionLines = window.$viewer.entities.getById(id);
      //获取到actionLines的positions，然后需要把这个实体线变为闭合路径，所以需要在最后添加一个和第一个相同的点
      let positions = actionLines.polyline.positions.getValue(Cesium.JulianDate.now());
      positions.push(positions[0]);
      pos[0].positions.push(pos[0].positions[0]);
      actionLines.polyline.positions = positions;
    }
    
    drawType.value = null;
    let wps = [];
    //循环pos[0].position，向wps中添加数据，postion的经纬度值为wpsCore
    for (const iterator of pos[0].positions) {
      let obj = {
        "pitch": 0,
        "roll": 0,
        "speed": 0,
        "useExt": 0,
        "wpsCore": iterator,
        "yaw": 0,
        "yawEx": 0
      };
      wps.push(obj);
    }
    drawEndAddWaypoint(wps);
  }
  if (tooltipEntity.value) {
    window.$viewer.entities.remove(tooltipEntity.value);
    tooltipEntity.value = null;
  }
  resumeCameraFollowAfterMapPick();
};

// 绘制结束后向运行样式中添加路径
const drawEndAddWaypoint = (wps) => {
  if (!selectedInstance.value || !Array.isArray(wps)) return;

  const wpsCopy = JSON.parse(JSON.stringify(wps));
  const tempKey = createTempWpsKey();
  const agentId = selectedInstance.value.key;

  upsertActionWaypointsDraft(tempKey, wpsCopy, true);
  actionWayList.value = applyActionWaypointsDraftToList([
    ...(Array.isArray(actionWayList.value) ? actionWayList.value : []),
    { wpsKey: tempKey, wps: wpsCopy, isTemp: true }
  ]);

  if (drawData.value) {
    drawData.value.checkWayKey = tempKey;
    drawData.value.varDefault = wpsCopy;
  }

  clearActionWaypointGraphics(agentId);
  updateActionWaypointGraphics(agentId, wpsCopy);
  message.success('已添加路径（未保存）');
};

// 鼠标移动处理
const handleMouseMove = (movement) => {
  const cartesian = window.$viewer.camera.pickEllipsoid(movement.endPosition, window.$viewer.scene.globe.ellipsoid);
  if (cartesian && tooltipEntity.value) {
    tooltipEntity.value.position = cartesian;
  }
};

// 显示提示
const showTooltip = (text) => {
  if (!tooltipEntity.value) {
    tooltipEntity.value = window.$viewer.entities.add({
      position: Cesium.Cartesian3.fromDegrees(0, 0), // 初始位置
      label: {
        text: text,
        font: '14pt monospace',
        style: Cesium.LabelStyle.FILL_AND_OUTLINE,
        outlineWidth: 2,
        verticalOrigin: Cesium.VerticalOrigin.BOTTOM,
      },
    });
  } else {
    tooltipEntity.value.label.text = text;
  }
};

// 键盘事件监听函数
const handleKeyDown = (event) => {
  if (event.key === 'Escape' && equipmentPickParam.value) {
    stopEquipmentPickFromMap({ resumeFollow: true, showMessage: true });
    return;
  }
  if (event.key === 'Escape' && isDrawing.value) {
    cancelDrawing();
  }
};

// 取消绘制的函数
const cancelDrawing = () => {
  if (!isDrawing.value) return;
  
  isDrawing.value = false;
  if (selectedInstance.value?.key) {
    clearActionWaypointGraphics(selectedInstance.value.key);
  }
  
  // 清除路径绘制
  if (window.$viewer.entities.getById(selectedInstance.value.key + 'lineEntity')) {
    window.$viewer.entities.removeById(selectedInstance.value.key + 'lineEntity');
  }
  
  // 清除当前动作的点位绘制
  if (checkActionData.value) {
    const uniquePointId = selectedInstance.value.key + 'actionPoint_' + checkActionData.value.axnKeyword;
    const uniqueLabelId = uniquePointId + 'label';
    
    if (window.$viewer.entities.getById(uniquePointId)) {
      window.$viewer.entities.removeById(uniquePointId);
      window.$viewer.entities.removeById(uniqueLabelId);
    }
  }
  
  // 清除临时点位
  const entities = window.$viewer.entities.values;
  for (let i = 0; i < entities.length; i++) {
    const entity = entities[i];
    if (entity.id.includes(selectedInstance.value.key + 'linePointEntity')) {
      window.$viewer.entities.remove(entity);
    }
  }
  
  // 移除提示信息
  if (tooltipEntity.value) {
    window.$viewer.entities.remove(tooltipEntity.value);
    tooltipEntity.value = null;
  }
  
  // 重置绘制相关变量
  drawType.value = null;
  drawData.value = null;
  checkDrawLines.value = null;
  
  // 通知子组件取消绘制
  if (editCesium.value) {
    editCesium.value.cancelDrawing();
  }
  
  resumeCameraFollowAfterMapPick();
  message.info('已取消绘制');
};

onMounted(async () => {
  if(route.query.isMineScenario === 'true') {
    isMineScenario.value = true
  }else{
    isMineScenario.value = false
  }
  simulationStatus.value = route.query.simulationStatus;

  document.addEventListener('click', handleClickOutside);
  campList.value = props.CampList;
  // 初始化
  checkCampSig.value = store.getters.getUserCheckCampSig;
  campSig.value = checkCampSig.value?.campSig || '';
  if(campSig.value === '') {
    // 如果没有获取到vuex中的用户的参与方那么就调用接口去获取
    await getCampByUser().then(res =>{
      if(res.code === 200) {
        let userCampList = res.data.filter(item => item !== null)
        for (const iterator of userCampList) {
            if(iterator.isLeader) {
              //如果是上帝视角
              store.commit('SET_userCheckCamp', iterator);
              campSig.value = iterator.campSig;
              return
            }else{
              store.commit('SET_userCheckCamp', userCampList[0]);
              campSig.value = userCampList[0].campSig;
            }
        }
      } else {
        message.error(res.message)
      }
    })
  }
  // 检查路由参数或从store获取
  if (route.query.simulationSig) {
    
    // 只有当simulationSig存在时才获取实例树
    if (route.query.simulationSig) {
      getRunExample();
    }
  } else {
    console.log('No scenario selected yet');
  }
  
  // 初始化 cesiumEditEntity 相关功能
  wayPointViewer.value = window.$viewer;
  openScenarios.value = route.query.simulationSig;
  
  if (window.$viewer) {
    handler.value = new Cesium.ScreenSpaceEventHandler(window.$viewer.canvas);
    handler.value.setInputAction(handleMouseMove, Cesium.ScreenSpaceEventType.MOUSE_MOVE);
  }
  
  // 添加键盘事件监听
  window.addEventListener('keydown', handleKeyDown);
});

onUnmounted(() => {
  Array.from(launchSeparationMonitors.keys()).forEach(clearLaunchSeparationMonitor);
  document.removeEventListener('click', handleClickOutside);
  stopEquipmentPickFromMap({ resumeFollow: false });
  stopCameraFollow();
  
  // 移除键盘事件监听
  window.removeEventListener('keydown', handleKeyDown);
  
  // 确保清理所有绘制状态
  if (isDrawing.value) {
    cancelDrawing();
  }
  
  // 清理handler
  if (handler.value) {
    handler.value.destroy();
  }

});


// 新增：格式化坐标显示
const formatCoordinates = (longitude, latitude) => {
  if (longitude === undefined || latitude === undefined || longitude === null || latitude === null) return '-';
  
  const lonDir = longitude >= 0 ? 'E' : 'W';
  const latDir = latitude >= 0 ? 'N' : 'S';
  
  const lonStr = Math.abs(longitude).toFixed(6); // 提高精度到6位小数
  const latStr = Math.abs(latitude).toFixed(6);
  
  return `${lonStr}°${lonDir}, ${latStr}°${latDir}`;
};

// 新增：格式化高度显示
const formatHeight = (height) => {
  if (height === undefined || height === null) return '0';
  
  const numHeight = Number(height);
  
  // 如果是科学计数法的很小数字，显示为0
  if (Math.abs(numHeight) < 0.001) {
    return '0';
  }
  
  // 保留2位小数
  return Math.round(numHeight * 100) / 100;
};

const formatNumberDisplay = (value, digits = 2) => {
  const num = Number(value);
  return Number.isFinite(num) ? num.toFixed(digits) : Number(0).toFixed(digits);
};

const formatAngleDisplay = (value) => formatNumberDisplay(value, 2);

const ENTITY_RESERVED_CRASHED = 5;

const numericValue = (value) => {
  if (value === undefined || value === null) {
    return undefined;
  }
  if (typeof value === 'number') {
    return Number.isFinite(value) ? value : undefined;
  }
  if (typeof value === 'bigint') {
    return Number(value);
  }
  if (typeof value === 'string') {
    const trimmed = value.trim();
    if (!trimmed) return undefined;
    const parsed = /^0x/i.test(trimmed) ? Number.parseInt(trimmed, 16) : Number(trimmed);
    return Number.isFinite(parsed) ? parsed : undefined;
  }
  if (typeof value === 'object') {
    if (typeof value.toNumber === 'function') {
      const parsed = value.toNumber();
      return Number.isFinite(parsed) ? parsed : undefined;
    }
    if ('low' in value || 'high' in value) {
      const low = Number(value.low) >>> 0;
      const high = Number(value.high) || 0;
      const parsed = high * 0x100000000 + low;
      return Number.isFinite(parsed) ? parsed : undefined;
    }
  }
  const parsed = Number(value);
  return Number.isFinite(parsed) ? parsed : undefined;
};

const explicitReservedStatus = (value) => {
  const parsed = numericValue(value);
  if (!Number.isFinite(parsed)) {
    return undefined;
  }
  const status = Math.trunc(parsed);
  return status >= 0 && status <= 7 ? status : undefined;
};

const sensorPropertyReservedStatus = (value) => {
  const parsed = numericValue(value);
  if (!Number.isFinite(parsed)) {
    return undefined;
  }
  return (Math.trunc(parsed) >>> 12) & 0x07;
};

const getReservedStatus = (posItem) => {
  const explicitStatuses = [
    explicitReservedStatus(posItem?.PARAM_reserved_status),
    explicitReservedStatus(posItem?.paramReservedStatus),
    explicitReservedStatus(posItem?.reservedStatus),
    explicitReservedStatus(posItem?.sensorPropertyBits),
    explicitReservedStatus(posItem?.PARAMSensorPropertyReserved),
  ].filter(status => status !== undefined);
  const propertyStatuses = [
    sensorPropertyReservedStatus(posItem?.PARAM_sensor_property),
    sensorPropertyReservedStatus(posItem?.PARAMSensorProperty),
    sensorPropertyReservedStatus(posItem?.sensorProperty),
    sensorPropertyReservedStatus(posItem?.sensorPropertyBits),
    sensorPropertyReservedStatus(posItem?.entityinfo?.PARAMSensorProperty),
  ].filter(status => status !== undefined);
  if (explicitStatuses.includes(ENTITY_RESERVED_CRASHED) || propertyStatuses.includes(ENTITY_RESERVED_CRASHED)) {
    return ENTITY_RESERVED_CRASHED;
  }
  return explicitStatuses[0] ?? propertyStatuses[0] ?? 0;
};

const isCrashedPosition = (posItem) => Boolean(posItem?.isCrashed) || getReservedStatus(posItem) === ENTITY_RESERVED_CRASHED;

const formatRuntimeStatus = (posItem) => isCrashedPosition(posItem) ? '坠毁' : '正常';

const formatSelectedRuntimeStatus = (instance) => {
  if (!instance) return '正常';
  if (instance.isCrashed) return '坠毁';
  return instance.runtimeStatus || '正常';
};

// 新增：初始化业务参数
const formatAngle = (angle) => {
  if (angle === undefined || angle === null || angle === '') return '0.00';
  const numAngle = Number(angle);
  if (!Number.isFinite(numAngle)) return '0.00';
  return numAngle.toFixed(2);
};

const initializeBusinessParams = (instance) => {
  if (!instance) return;
  
  businessParams.value.instanceName.value = instance.instanceName || instance.title || '';
  businessParams.value.coordinates.value = formatCoordinates(instance.longitude, instance.latitude);
  businessParams.value.speed.value = instance.speed || 0;
  
  // 重置描述展开状态
  isDescriptionExpanded.value = false;
  
  // 初始化时也尝试获取自定义参数
  const customData = store.getters.getCustomData;
  if (customData && instance) {
    updateCustomParams(customData, instance);
  }
  
  // 恢复用户的参数选择状态
  const instanceSelectCustomData = store.getters.getInstanceSelectCustomData;
  if (instanceSelectCustomData && instanceSelectCustomData.has(instance.key)) {
    const selectedParams = instanceSelectCustomData.get(instance.key);
    const paramsArray = Array.isArray(selectedParams) ? selectedParams : [selectedParams];
    
    // 恢复速度参数的选择状态
    const speedParam = paramsArray.find(p => p.name === '速度（m/s）');
    if (speedParam) {
      businessParams.value.speed.showOnLabel = true;
    }
    
    // 恢复自定义参数的选择状态
    paramsArray.forEach(selectedParam => {
      if (selectedParam.name !== '速度（m/s）') {
        const customParam = businessParams.value.customParams.find(p => p.name === selectedParam.name);
        if (customParam) {
          customParam.showOnLabel = true;
        }
      }
    });
  }
};

// 更新自定义参数
const getInstanceIdentityCandidates = (instanceOrId) => {
  const ids = new Set();
  const add = (value) => {
    if (value !== undefined && value !== null && value !== '') {
      ids.add(String(value));
    }
  };

  if (typeof instanceOrId === 'object') {
    add(instanceOrId.key);
    add(instanceOrId.agentId);
    add(instanceOrId.agentid);
    add(instanceOrId.agentKey);
    add(instanceOrId.instKey);
    add(instanceOrId.patternAgentInstId);
    add(instanceOrId.uildsrc);
  } else {
    add(instanceOrId);
  }

  return Array.from(ids);
};

const getCustomDataForInstance = (customData, instanceOrId) => {
  if (!customData) return null;
  const candidates = getInstanceIdentityCandidates(instanceOrId);
  for (const id of candidates) {
    const data = customData.get?.(id);
    if (data) return data;
  }

  if (customData.entries) {
    for (const [key, value] of customData.entries()) {
      if (candidates.includes(String(key))) {
        return value;
      }
    }
  }
  return null;
};

const updateCustomParams = (customData, instanceOrId) => {
  if (!customData || !instanceOrId) return;
  const instanceCustomData = getCustomDataForInstance(customData, instanceOrId);
  if (!instanceCustomData || !Array.isArray(instanceCustomData.elements)) {
    businessParams.value.customParams = [];
    return;
  }
  // 保存当前的showOnLabel状态
  const existingParamStates = new Map();
  if (businessParams.value.customParams && businessParams.value.customParams.length > 0) {
    businessParams.value.customParams.forEach(param => {
      existingParamStates.set(param.name, param.showOnLabel);
    });
  }
  // 将自定义参数转换为businessParams.customParams的格式，保持原有的showOnLabel状态
  const agentIdFieldNames = new Set(['agentid', 'agent_id', 'agentkey', 'agent_key', 'uildsrc', 'mentityid', 'msensorid']);
  businessParams.value.customParams = instanceCustomData.elements.filter(param => {
    const name = String(param?.dataname ?? '').trim().toLowerCase();
    return !agentIdFieldNames.has(name);
  }).map(param => {
    const paramName = param.dataname || '自定义参数';
    return {
      name: paramName,
      value: param.datacontent ?? '',
      showOnLabel: existingParamStates.has(paramName) ? existingParamStates.get(paramName) : false, // 保持原有状态，新参数默认为false
      datatype: param.datatype
    };
  });
};

// 更新选中实例的位置和速度信息
const updateSelectedInstancePosition = (positionData) => {
  if (!positionData || !selectedInstance.value || !selectedInstance.value.key) return;
  // 遍历位置数据数组，查找匹配的实例
  let targetPositionData = null;
  
  if (Array.isArray(positionData)) {
    // 如果positionData是数组，遍历查找匹配的实例
    targetPositionData = positionData.find(item => {
      // 尝试匹配uildsrc字段与实例key
      return item.uildsrc === selectedInstance.value.key || 
             item.uildsrc === selectedInstance.value.agentId ||
             item.agentId === selectedInstance.value.key ||
             item.agentId === selectedInstance.value.agentId;
    });
  } else if (positionData.uildsrc || positionData.agentId) {
    // 如果是单个对象，直接检查是否匹配
    if (positionData.uildsrc === selectedInstance.value.key || 
        positionData.uildsrc === selectedInstance.value.agentId ||
        positionData.agentId === selectedInstance.value.key ||
        positionData.agentId === selectedInstance.value.agentId) {
      targetPositionData = positionData;
    }
  }
  
  if (!targetPositionData) {
    // 只在调试模式下显示未找到匹配数据的日志
    // console.log('未找到匹配的位置数据');
    return;
  }
  
  
  // 更新实例的位置和速度信息
  const hasUpdates = updateInstanceData(targetPositionData);
  
  // 如果有数据更新，且当前显示实例详情面板，则更新标牌显示
  if (hasUpdates && showInstanceDetail.value) {
    updateInstanceLabel(selectedInstance.value.key, businessParams.value);
  }
};

// 更新实例数据
const updateInstanceData = (positionData) => {
  if (!selectedInstance.value || !positionData) return false;
  
  let hasUpdates = false;
  const updates = [];

  const nextReservedStatus = positionData.PARAM_reserved_status ?? positionData.sensorPropertyBits;
  const nextRuntimeStatus = positionData.isCrashed ? '坠毁' : (positionData.runtimeStatus || '正常');
  if (selectedInstance.value.isCrashed !== !!positionData.isCrashed) {
    selectedInstance.value.isCrashed = !!positionData.isCrashed;
    hasUpdates = true;
  }
  if (selectedInstance.value.runtimeStatus !== nextRuntimeStatus) {
    selectedInstance.value.runtimeStatus = nextRuntimeStatus;
    hasUpdates = true;
  }
  if (nextReservedStatus !== undefined && selectedInstance.value.sensorPropertyBits !== Number(nextReservedStatus)) {
    selectedInstance.value.sensorPropertyBits = Number(nextReservedStatus);
    selectedInstance.value.PARAM_reserved_status = Number(nextReservedStatus);
    hasUpdates = true;
  }
  
  // 更新经度
  if (positionData.PARAM_longitude !== undefined && positionData.PARAM_longitude !== selectedInstance.value.longitude) {
    selectedInstance.value.longitude = Number(positionData.PARAM_longitude);
    updates.push(`经度: ${positionData.PARAM_longitude}`);
    hasUpdates = true;
  }
  
  // 更新纬度
  if (positionData.PARAM_latitude !== undefined && positionData.PARAM_latitude !== selectedInstance.value.latitude) {
    selectedInstance.value.latitude = Number(positionData.PARAM_latitude);
    updates.push(`纬度: ${positionData.PARAM_latitude}`);
    hasUpdates = true;
  }
  
  // 更新高度 (优先使用其他高度字段，然后使用PARAM_amsl)
  let newHeight = selectedInstance.value.height;
  
  // 尝试从不同的高度字段获取数据
  if (positionData.PARAM_altitude !== undefined) {
    newHeight = Number(positionData.PARAM_altitude);
  } else if (positionData.PARAM_height !== undefined) {
    newHeight = Number(positionData.PARAM_height);
  } else if (positionData.PARAM_amsl !== undefined) {
    // PARAM_amsl可能是相对海平面高度，如果值太小可能需要特殊处理
    const amslValue = Number(positionData.PARAM_amsl);
    if (Math.abs(amslValue) < 0.001) {
      // 如果值非常小，可能接近海平面，显示为0
      newHeight = 0;
    } else {
      newHeight = Math.round(amslValue * 100) / 100;
    }
  }
  
  if (newHeight !== selectedInstance.value.height) {
    selectedInstance.value.height = newHeight;
    updates.push(`高度: ${newHeight}m`);
    hasUpdates = true;
  }
  
  // 更新速度
  if (positionData.PARAM_speed !== undefined && positionData.PARAM_speed !== selectedInstance.value.speed) {
    selectedInstance.value.speed = Number(positionData.PARAM_speed);
    // 同时更新业务参数中的速度值
    businessParams.value.speed.value = Number(positionData.PARAM_speed);
    updates.push(`速度: ${positionData.PARAM_speed}`);
    hasUpdates = true;
  }
  
  if (positionData.PARAM_yaw !== undefined) {
    const heading = Number(positionData.PARAM_yaw);
    if (Number.isFinite(heading) && heading !== selectedInstance.value.heading) {
      selectedInstance.value.heading = heading;
      updates.push(`航向: ${heading}`);
      hasUpdates = true;
    }
  }
  
  if (positionData.PARAM_pitch !== undefined) {
    const pitch = Number(positionData.PARAM_pitch);
    if (Number.isFinite(pitch) && pitch !== selectedInstance.value.pitch) {
      selectedInstance.value.pitch = pitch;
      updates.push(`俯仰: ${pitch}`);
      hasUpdates = true;
    }
  }
  
  if (positionData.PARAM_roll !== undefined) {
    const roll = Number(positionData.PARAM_roll);
    if (Number.isFinite(roll) && roll !== selectedInstance.value.roll) {
      selectedInstance.value.roll = roll;
      updates.push(`滚转: ${roll}`);
      hasUpdates = true;
    }
  }

  const crashed = isCrashedPosition(positionData);
  const runtimeStatus = formatRuntimeStatus(positionData);
  if (selectedInstance.value.isCrashed !== crashed) {
    selectedInstance.value.isCrashed = crashed;
    updates.push(`状态: ${runtimeStatus}`);
    hasUpdates = true;
  }
  if (selectedInstance.value.runtimeStatus !== runtimeStatus) {
    selectedInstance.value.runtimeStatus = runtimeStatus;
    hasUpdates = true;
  }
  
  // 更新业务参数中的坐标显示
  if (hasUpdates) {
    businessParams.value.coordinates.value = formatCoordinates(
      selectedInstance.value.longitude, 
      selectedInstance.value.latitude
    );
    
  }
  
  return hasUpdates;
};

// 更新实例标牌显示
const updateInstanceLabel = async (agentId, params) => {
  if (!agentId || !params) return;

  try {
    // 构建要显示在标牌上的自定义参数
    const customParams = [];

    // 添加坐标信息（如果选中显示）
    if (params.coordinates.showOnLabel) {
      const instance = selectedInstance.value;
      if (instance) {
        const longitude = instance.longitude || 0;
        const latitude = instance.latitude || 0;
        const height = instance.height || 0;
        
        // 格式化经纬度显示，添加方向标识
        const formatCoordinates = (longitude, latitude) => {
          const lonDir = longitude >= 0 ? 'E' : 'W';
          const latDir = latitude >= 0 ? 'N' : 'S';
          const lonStr = Math.abs(longitude).toFixed(4);
          const latStr = Math.abs(latitude).toFixed(4);
          return `${lonStr}°${lonDir}, ${latStr}°${latDir}`;
        };

        customParams.push({
          name: '经纬度（°）',
          value: formatCoordinates(longitude, latitude)
        });
        
        customParams.push({
          name: '高度（m）',
          value: Math.round(height).toString()
        });
      }
    }

    // 添加速度信息（如果选中显示）
    if (params.speed.showOnLabel) {
      const instance = selectedInstance.value;
      if (instance) {
        customParams.push({
          name: '速度（m/s）',
          value: (instance.speed || 0).toString()
        });
      }
    }

    // 添加自定义参数（如果选中显示）
    if (params.customParams && params.customParams.length > 0) {
      params.customParams.forEach(param => {
        if (param.showOnLabel) {
          customParams.push({
            name: param.name,
            value: param.value
          });
        }
      });
    }

    // 获取实例的图标URL - 从存储的模型数据中获取
    let iconUrl = null;
    if (selectedInstance.value && selectedInstance.value.modelUrlSymbols && selectedInstance.value.modelUrlSymbols.length > 0) {
      // 尝试从modelUrlSymbols获取图标
      const iconSymbol = selectedInstance.value.modelUrlSymbols.find(symbol => symbol.mapIconUrl);
      if (iconSymbol && iconSymbol.mapIconUrl) {
        iconUrl = iconSymbol.mapIconUrl.url || iconSymbol.mapIconUrl;
      }
    }
    
    // 如果没有找到图标，尝试从store中获取模型列表并查找
    if (!iconUrl && selectedInstance.value && selectedInstance.value.modelUrlSlim) {
      const modelUrlList = store.getters.getModelUrlList;
      if (modelUrlList && modelUrlList.length > 0) {
        const modelData = modelUrlList.find(item => item.sig === selectedInstance.value.modelUrlSlim);
        if (modelData && modelData.mapIconUrl) {
          iconUrl = modelData.mapIconUrl.url || modelData.mapIconUrl;
        }
      }
    }

    // 构建标牌更新配置，包含图标信息
    const updateConfig = {
      customParams: customParams, // 移除参数数量限制
      title: selectedInstance.value?.agentName || selectedInstance.value?.title || '未知实例',
      subtitle: selectedInstance.value?.instanceName || '',
      iconUrl: iconUrl || '/img/defaultImg.svg' // 确保图标信息被传递，没有图标时使用默认图标
    };

    // 调用标牌更新函数，注意这里传入的id应该是不包含'_canvasLabel'后缀的
    await updateFllowDialog(agentId + 'dialogPosition', updateConfig);

  } catch (error) {
    console.error('更新标牌失败:', error);
  }
};

</script>

<style scoped>
.left-panel-wrapper {
  position: absolute;
  top: 80px;
  left: 0;
  bottom: 0;
  z-index: 9;
}

.left-panel-container {
  position: relative;
  height: 100%;
  width: 290px;
  margin-left: 10px;
  transition: all 0.3s;
}

.left-panel-container.collapsed {
  width: 0;
  overflow: hidden;
}

.daisy-card {
  background-color: rgba(255, 255, 255, 0.5) !important; /* 半透明背景 */
  backdrop-filter: blur(5px); /* 背景模糊效果 */
  height: 100%;
  width: 100%;
}

.collapse-button {
  position: absolute;
  top: 50%;
  transform: translateY(-50%);
  width: 30px;
  height: 30px;
  background-color: white;
  border-radius: 50%;
  display: flex;
  justify-content: center;
  align-items: center;
  cursor: pointer;
  box-shadow: 0 2px 8px rgba(0, 0, 0, 0.15);
  z-index: 21;
  transition: all 0.3s;
  left: auto;
  right: -15px;
}

.button-collapsed {
  left: 10px;
  right: auto;
}

.instance-tree {
  height: calc(100vh - 160px);
}

.instance-tree-item {
  transition: all 0.2s;
  /* border-left: 3px solid transparent; */
  cursor: pointer;
}

.instance-tree-item:hover {
  /* border-left-color: var(--color-primary); */
  background-color: rgba(37, 99, 235, 0.1);
}

.instance-tree-item.active {
  border-left-color: var(--color-primary);
  background-color: rgba(37, 99, 235, 0.15);
}

.context-menu-container {
  position: fixed;
  z-index: 100;
}

/* Tab样式 */
.daisy-tabs-lift {
  margin-bottom: 0;
}



/* 新增实例详情面板样式 */
.instance-detail-panel {
  position: fixed;
  top: 75px;
  right: var(--chat-assistant-offset, 10px);
  width: 600px;
  z-index: 30;
  max-height: 30rem;
  overflow-y: auto;
  box-shadow: -2px 0 10px rgba(0, 0, 0, 0.1);
}

/* 子实例样式 */
.instance-tree-item .fa-arrow-turn-down-right {
  opacity: 0.6;
}

/* 展开/折叠按钮样式 */
.instance-tree-item .fa-chevron-right,
.instance-tree-item .fa-chevron-down {
  transition: transform 0.2s ease;
}

.instance-tree-item .fa-chevron-right:hover,
.instance-tree-item .fa-chevron-down:hover {
  transform: scale(1.1);
}

/* 子实例缩进样式 */
.ml-6 .instance-tree-item {
  border-left: 2px solid rgba(156, 163, 175, 0.3);
  margin-left: 0.5rem;
  padding-left: 0.5rem;
}

/* 新增：文本行数限制样式 */
.line-clamp-4 {
  display: -webkit-box;
  -webkit-line-clamp: 4;
  -webkit-box-orient: vertical;
  overflow: hidden;
  text-overflow: ellipsis;
}
</style>
