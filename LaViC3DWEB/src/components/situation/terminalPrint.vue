<template>
  <div class="terminal-container h-full flex flex-col rounded-lg">
    <!-- 筛选标签 -->
    <div class="filter-tabs bg-white px-4 py-3 border-b border-gray-200 rounded-lg">
      <div class="flex items-center justify-between">
        <div class="flex space-x-2">
          <button @click="activeFilter = 'all'" 
                  class="daisy-btn daisy-btn-sm hover:daisy-btn-primary"
                  :class="activeFilter === 'all' ? 'daisy-btn-primary' : 'daisy-btn-ghost'">
            <i class="fas fa-terminal"></i>
            全部 ({{ terminalHistory.length }})
          </button>
          <button @click="activeFilter = 'error'" 
                  class="daisy-btn daisy-btn-sm hover:daisy-btn-error"
                  :class="activeFilter === 'error' ? 'daisy-btn-error' : 'daisy-btn-ghost'">
                  <i class="fas fa-exclamation-triangle text-red-500"></i>
            错误 ({{ errorCount }})
          </button>
          <button @click="activeFilter = 'output'" 
                  class="daisy-btn daisy-btn-sm hover:daisy-btn-success"
                  :class="activeFilter === 'output' ? 'daisy-btn-success' : 'daisy-btn-ghost'">
                  <i class="fas fa-info-circle text-green-500"></i>
            输出 ({{ outputCount }})
          </button>
          <button @click="activeFilter = 'engine'"
                  class="daisy-btn daisy-btn-sm hover:daisy-btn-info"
                  :class="activeFilter === 'engine' ? 'daisy-btn-info' : 'daisy-btn-ghost'">
            <i class="fas fa-plug text-green-500"></i>
            引擎连接
          </button>
          <button @click="activeFilter = 'event'"
                  class="daisy-btn daisy-btn-sm hover:daisy-btn-warning"
                  :class="activeFilter === 'event' ? 'daisy-btn-warning' : 'daisy-btn-ghost'">
            <i class="fas fa-bell text-yellow-500"></i>
            事件 ({{ eventCount }})
          </button>
          <button @click="activeFilter = 'scriptTree'"
                  class="daisy-btn daisy-btn-sm hover:daisy-btn-secondary"
                  :class="activeFilter === 'scriptTree' ? 'daisy-btn-secondary' : 'daisy-btn-ghost'">
            <i class="fas fa-sitemap text-purple-500"></i>
            脚本树 ({{ scriptTreeEntryCount }})
          </button>
        </div>
      </div>
    </div>

    <!-- 表格容器 -->
    <div class="table-container flex-1 overflow-y-auto bg-white rounded-lg" 
         :style="{ height: `${terminalContentHeight}px` }" 
         ref="terminalContent"
         @scroll="handleScroll">
      
      <div v-if="activeFilter === 'scriptTree'" class="script-tree-view h-full">
        <div v-if="terminalPrintTree.length === 0" class="empty-state flex flex-col items-center justify-center h-full text-gray-500">
          <i class="fas fa-sitemap text-4xl mb-4 text-gray-300"></i>
          <p class="text-lg font-medium">{{ getEmptyMessage() }}</p>
          <p class="text-sm text-gray-400 mt-1">{{ getEmptySubMessage() }}</p>
        </div>

        <div v-else class="script-tree-list p-3 space-y-3">
          <section v-for="agent in terminalPrintTree" :key="agent.agentId" class="script-tree-agent border border-gray-200 rounded-lg overflow-hidden bg-white">
            <button class="script-tree-agent-header w-full flex items-center justify-between gap-3 px-3 py-2 text-left hover:bg-gray-50"
                    @click="toggleAgentTree(agent.agentId)">
              <div class="flex items-center gap-2 min-w-0">
                <i :class="isAgentTreeExpanded(agent.agentId) ? 'fas fa-chevron-down' : 'fas fa-chevron-right'"
                   class="text-xs text-gray-500 w-4"></i>
                <i class="fas fa-microchip text-blue-500"></i>
                <span class="font-mono text-sm text-gray-900 truncate">{{ agent.agentId }}</span>
                <span v-if="getAgentName(agent.agentId)" class="text-xs text-gray-500 truncate">
                  {{ getAgentName(agent.agentId) }}
                </span>
              </div>
              <div class="flex items-center gap-2 shrink-0 text-xs text-gray-500">
                <span class="daisy-badge daisy-badge-xs daisy-badge-info">{{ agent.scriptCount }} 脚本</span>
                <span class="daisy-badge daisy-badge-xs" :class="agent.errorCount > 0 ? 'daisy-badge-error' : 'daisy-badge-ghost'">
                  {{ agent.errorCount }} 错误
                </span>
                <span>{{ formatTimestamp(agent.lastTimestamp) }}</span>
              </div>
            </button>

            <div v-if="isAgentTreeExpanded(agent.agentId)" class="script-tree-script-list border-t border-gray-100">
              <article v-for="script in agent.scripts" :key="script.key" class="script-tree-script border-b border-gray-100 last:border-b-0">
                <button class="script-tree-script-header w-full flex items-center justify-between gap-3 px-8 py-2 text-left hover:bg-gray-50"
                        @click="toggleScriptTree(script.key)">
                  <div class="flex items-center gap-2 min-w-0">
                    <i :class="isScriptTreeExpanded(script) ? 'fas fa-chevron-down' : 'fas fa-chevron-right'"
                       class="text-xs text-gray-500 w-4"></i>
                    <span class="daisy-badge daisy-badge-xs" :class="getScriptBadgeClass(script.type)">
                      {{ getScriptTypeText(script.type) }}
                    </span>
                    <span class="font-mono text-sm text-gray-900 truncate">{{ script.scriptId }}</span>
                    <span v-if="script.scriptName" class="text-sm text-gray-700 truncate">{{ script.scriptName }}</span>
                  </div>
                  <div class="flex items-center gap-2 shrink-0 text-xs text-gray-500">
                    <span class="daisy-badge daisy-badge-xs daisy-badge-ghost">{{ script.printCount }} print</span>
                    <span v-if="script.errorCount > 0" class="daisy-badge daisy-badge-xs daisy-badge-error">{{ script.errorCount }} 错误</span>
                    <span>{{ formatTimestamp(script.lastTimestamp) }}</span>
                  </div>
                </button>

                <div v-if="isScriptTreeExpanded(script)" class="script-tree-prints bg-gray-50 px-8 py-3 space-y-2">
                  <div v-for="entry in getScriptPreviewEntries(script)" :key="entry.messageId || entry.contentKey" class="script-print-card border border-gray-200 bg-white rounded-md overflow-hidden">
                    <div class="flex items-center justify-between gap-2 px-3 py-2 border-b border-gray-100">
                      <div class="flex items-center gap-2 min-w-0 text-xs">
                        <span class="daisy-badge daisy-badge-xs" :class="getStatusBadgeClass(entry)">{{ getStatusText(entry) }}</span>
                        <span v-if="entry.duplicateCount > 1" class="daisy-badge daisy-badge-xs daisy-badge-warning">x{{ entry.duplicateCount }}</span>
                        <span class="text-gray-500">{{ formatTimestamp(entry.lastDuplicateTime || entry.timestamp) }}</span>
                      </div>
                      <button class="text-xs text-blue-600 hover:text-blue-800 shrink-0" @click.stop="togglePrintDetail(entry)">
                        {{ entry.expanded ? '收起详情' : '查看详情' }}
                      </button>
                    </div>
                    <pre class="script-print-content text-xs text-gray-800 font-mono px-3 py-2">{{ getEntryContentPreview(entry) }}</pre>
                    <div v-if="entry.expanded" class="border-t border-gray-100 bg-gray-900 px-3 py-2">
                      <pre class="text-xs text-green-400 font-mono whitespace-pre-wrap">{{ entry.content || '无内容输出' }}</pre>
                    </div>
                  </div>

                  <div v-if="script.entries.length > SCRIPT_TREE_PRINT_PREVIEW_LIMIT" class="text-xs text-gray-500 px-1">
                    仅显示最近 {{ SCRIPT_TREE_PRINT_PREVIEW_LIMIT }} 条，共 {{ script.entries.length }} 条。
                  </div>
                </div>
              </article>
            </div>
          </section>
        </div>
      </div>

      <template v-else>
      <div v-if="filteredHistory.length === 0" class="empty-state flex flex-col items-center justify-center h-full text-gray-500">
        <i class="fas fa-inbox text-4xl mb-4 text-gray-300"></i>
        <p class="text-lg font-medium">{{ getEmptyMessage() }}</p>
        <p class="text-sm text-gray-400 mt-1">{{ getEmptySubMessage() }}</p>
      </div>
      
      <table v-else class="w-full daisy-table daisy-table-sm">
        <thead class="bg-gray-50 sticky top-0 z-10">
          <tr class="border-b border-gray-200">
            <th class="text-left text-xs font-medium text-gray-500 uppercase"></th>
            <th class="text-left text-xs font-medium text-gray-500 uppercase">状态</th>
            <th class=" text-left text-xs font-medium text-gray-500 uppercase">描述</th>
            <th class=" text-left text-xs font-medium text-gray-500">AgentId</th>
            <th class=" text-left text-xs font-medium text-gray-500 uppercase">类型</th>
            <th class=" text-left text-xs font-medium text-gray-500 uppercase">脚本名称</th>
            <th class=" text-left text-xs font-medium text-gray-500 uppercase">行号</th>
            <th class="text-left text-xs font-medium text-gray-500 uppercase">时间</th>
          </tr>
        </thead>
        <tbody class="bg-white divide-y divide-gray-100">
          <template v-for="(entry, index) in renderHistory" :key="entry.messageId || entry.contentKey || `${entry.timestamp}-${index}`">
            <!-- 主行 -->
            <tr class="hover:bg-gray-50 transition-colors cursor-pointer"
                :class="getRowClass(entry)"
                @click="toggleRowExpand(entry)">
              <td>
                <button class="w-5 h-5 flex items-center justify-center rounded hover:bg-gray-200 transition-colors">
                  <i :class="entry.expanded ? 'fas fa-chevron-down' : 'fas fa-chevron-right'" 
                     class="text-xs text-gray-500"></i>
                </button>
              </td>
              <td>
                <div class="flex items-center">
                  <div class="w-6 h-6 rounded-full flex items-center justify-center mr-2"
                       :class="getStatusIconClass(entry)">
                    <i :class="getStatusIcon(entry)" class="text-xs"></i>
                  </div>
                  <span class="daisy-badge daisy-badge-xs" :class="getStatusBadgeClass(entry)">
                    {{ getStatusText(entry) }}
                  </span>
                </div>
              </td>
              <td>
                <div class="text-sm text-gray-900 font-medium">
                  {{ entry.title }}
                </div>
              </td>
              <td>
                <span class="text-sm text-gray-900 font-mono">
                  {{ entry.agentId || '-' }}
                </span>
                <div class="text-xs text-gray-500">
                  {{ getAgentName(entry.agentId) || '' }}
                </div>
              </td>
              <td>
                {{ entry.type || '-' }}
              </td>
              <td>
                {{ entry.scriptName || entry.scriptId || '-' }}
              </td>
              <td>
                {{ entry.lineNumber || '' }}
              </td>
              <td>
                {{ formatTimestamp(entry.lastDuplicateTime || entry.timestamp) }}
              </td>
            </tr>
            
            <!-- 展开行 - 详细内容 -->
            <tr v-if="entry.expanded" class="bg-gray-50">
              <td colspan="8" >
                <div class="bg-white rounded-lg border border-gray-200 p-4">
                  <div class="grid grid-cols-1 md:grid-cols-2 gap-4 mb-4">
                    <!-- 基本信息 -->
                    <div>
                      <h4 class="text-sm font-medium text-gray-900 mb-2">基本信息</h4>
                      <dl class="space-y-1 text-sm">
                        <div class="flex">
                          <dt class="w-20 text-gray-500">Agent ID:</dt>
                          <dd class="text-gray-900 font-mono">{{ entry.agentId || '-' }}</dd>
                        </div>
                        <div class="flex">
                          <dt class="w-20 text-gray-500">名称:</dt>
                          <dd class="text-gray-900">{{ getAgentName(entry.agentId) || '-' }}</dd>
                        </div>
                        <div class="flex">
                          <dt class="w-20 text-gray-500">类型:</dt>
                          <dd class="text-gray-900">{{ entry.type || '-' }}</dd>
                        </div>
                        <div class="flex">
                          <dt class="w-20 text-gray-500">脚本ID:</dt>
                          <dd class="text-gray-900 font-mono">{{ entry.scriptId || '-' }}</dd>
                        </div>
                        <div class="flex">
                          <dt class="w-20 text-gray-500">脚本名称:</dt>
                          <dd class="text-gray-900">{{ entry.scriptName || '-' }}</dd>
                        </div>
                      </dl>
                    </div>
                    
                    <!-- 统计信息 -->
                    <div>
                      <h4 class="text-sm font-medium text-gray-900 mb-2">统计信息</h4>
                      <dl class="space-y-1 text-sm">
                        <div class="flex">
                          <dt class="w-20 text-gray-500">消息码:</dt>
                          <dd class="text-gray-900 font-mono">{{ entry.messagecode }}</dd>
                        </div>
                        <div class="flex">
                          <dt class="w-20 text-gray-500">重复次数:</dt>
                          <dd class="text-gray-900">
                            <div class="daisy-badge daisy-badge-soft daisy-badge-warning">
                              {{ entry.duplicateCount }}
                            </div>
                          </dd>
                        </div>
                        <div class="flex">
                          <dt class="w-20 text-gray-500">首次时间:</dt>
                          <dd class="text-gray-900">{{ formatTimestamp(entry.timestamp) }}</dd>
                        </div>
                        <div v-if="entry.lastDuplicateTime" class="flex">
                          <dt class="w-20 text-gray-500">最后时间:</dt>
                          <dd class="text-gray-900">{{ formatTimestamp(entry.lastDuplicateTime) }}</dd>
                        </div>
                      </dl>
                    </div>
                  </div>
                  
                  <!-- 详细内容 -->
                  <div>
                    <h4 class="text-sm font-medium text-gray-900 mb-2 flex items-center">
                      <i class="fas fa-code text-gray-500 mr-2"></i>
                      {{ entry.contentType }}详情
                    </h4>
                    <div class="bg-gray-900 rounded-lg p-4 overflow-x-auto w-full max-w-full min-w-0">
                      <pre class="text-sm text-green-400 font-mono whitespace-pre-wrap" style="max-width: 50vw;">{{ entry.content || '无内容输出' }}</pre>
                    </div>
                  </div>
                </div>
              </td>
            </tr>
          </template>
        </tbody>
      </table>
      </template>
    </div>
  </div>
</template>

<script setup>
import { ref, computed, watch, nextTick, onUnmounted } from 'vue'
import { useStore } from 'vuex'
import { getAgentByAgentId } from '../../utils/cesium.js'

// 定义props接收容器高度
const props = defineProps({
  containerHeight: {
    type: Number,
    default: 400
  }
})

const store = useStore()
const terminalContent = ref(null)
const terminalHistory = ref([])
const engineHistory = ref([])
const autoScroll = ref(true) // 默认开启自动滚动
const isNearBottom = ref(true) // 是否在底部
const activeFilter = ref('all') // 当前筛选类型
const isScrollLockedByExpand = ref(false) // 展开详情时锁定滚动，防止被新数据顶走
const lockedVisibleHistory = ref([]) // 展开时冻结可见列表，避免新数据顶走当前内容

// 性能参数：限制历史长度 + 分批刷新 + 窗口化渲染
const TERMINAL_HISTORY_MAX = 600
const ENGINE_HISTORY_MAX = 800
const UI_RENDER_LIMIT = 80
const FLUSH_BATCH_SIZE = 40
const MERGE_WINDOW_MS = 1200
const MAX_PENDING_MESSAGES = 800
const INITIAL_BOOTSTRAP_MAX = 120
const MAX_CONTENT_LENGTH = 8000
const MAX_AGENT_FETCH_CONCURRENCY = 2
const MAX_AGENT_FETCH_CANDIDATES = 40
const SCRIPT_TREE_PRINT_PREVIEW_LIMIT = 20
const SCRIPT_TREE_CONTENT_PREVIEW_LENGTH = 1600
const SCRIPT_TYPES = new Set(['action', 'ooda', 'scenariolife', 'evaluate'])
const SCRIPT_HEADER_RE = /(?:^|\n)\s*(\d{6,})\s+(action|ooda|scenariolife|evaluate)\s+(\d+)(?:\s+([^\n]*))?/i

// 增量消费 store 数据，避免每次全量重算
let hasInitializedFromStore = false
const pendingMessages = []
let flushRaf = null
const terminalIndexByKey = new Map()
const engineIndexByKey = new Map()
const collapsedTreeAgents = ref(new Set())
const expandedTreeScripts = ref(new Set())
const collapsedTreeScripts = ref(new Set())

// Agent名称缓存
const agentNameCache = ref({})
const _agentNameLoading = new Set()
const _agentNameQueued = new Set()
const _agentNameQueue = []
let _agentNameActive = 0
const getAgentName = (agentId) => {
  if (!agentId) return ''
  return agentNameCache.value[agentId] || ''
}
const scheduleAgentNameFetch = (agentId) => {
  if (!agentId || agentId === '0') return
  if (agentNameCache.value[agentId]) return
  if (_agentNameLoading.has(agentId)) return
  if (_agentNameQueued.has(agentId)) return
  _agentNameQueue.push(agentId)
  _agentNameQueued.add(agentId)
  drainAgentNameFetchQueue()
}

const drainAgentNameFetchQueue = () => {
  while (_agentNameActive < MAX_AGENT_FETCH_CONCURRENCY && _agentNameQueue.length > 0) {
    const agentId = _agentNameQueue.shift()
    _agentNameQueued.delete(agentId)
    _agentNameLoading.add(agentId)
    _agentNameActive += 1
    getAgentByAgentId({ agentId }).then(res => {
      let name = ''
      if (res && res.code === 200) {
        const d = res.data || {}
        name = d.agentName || d.instanceName || d.agentidName || d.name || ''
      }
      agentNameCache.value[agentId] = name
    }).catch(() => {
      agentNameCache.value[agentId] = ''
    }).finally(() => {
      _agentNameLoading.delete(agentId)
      _agentNameActive = Math.max(0, _agentNameActive - 1)
      drainAgentNameFetchQueue()
    })
  }
}

// 计算终端内容区域高度：容器高度减去筛选栏高度
const terminalContentHeight = computed(() => {
  // 筛选栏高度约70px + 内边距
  return Math.max(200, props.containerHeight - 90)
})

// 从vuex获取终端数据
const terminalData = computed(() => store.getters.getTerminalData)
const terminalAppendChunk = computed(() => store.getters.getTerminalAppendChunk)
const terminalAppendVersion = computed(() => store.getters.getTerminalAppendVersion)

// 计算筛选后的历史记录
const filteredHistory = computed(() => {
  if (activeFilter.value === 'all') {
    return terminalHistory.value
  } else if (activeFilter.value === 'error') {
    return terminalHistory.value.filter(entry => entry.isError)
  } else if (activeFilter.value === 'output') {
    return terminalHistory.value.filter(entry => !entry.isError && !entry.isEvent && !entry.isEngine)
  } else if (activeFilter.value === 'engine') {
    return engineHistory.value
  } else if (activeFilter.value === 'event') {
    return terminalHistory.value.filter(entry => entry.isEvent)
  }
  return terminalHistory.value
})

// 仅渲染最近一段，避免大量 DOM 导致卡顿
const visibleHistory = computed(() => {
  const list = filteredHistory.value
  if (list.length <= UI_RENDER_LIMIT) return list
  return list.slice(list.length - UI_RENDER_LIMIT)
})

// 实际渲染列表：展开锁定时使用冻结快照
const renderHistory = computed(() => {
  if (isScrollLockedByExpand.value) return lockedVisibleHistory.value
  return visibleHistory.value
})

// 计算错误数量
const errorCount = computed(() => {
  return terminalHistory.value.filter(entry => entry.isError).length
})

// 计算输出数量
const outputCount = computed(() => {
  return terminalHistory.value.filter(entry => !entry.isError && !entry.isEvent && !entry.isEngine).length
})

const eventCount = computed(() => {
  return terminalHistory.value.filter(entry => entry.isEvent).length
})

const normalizeScriptType = (type) => String(type || '').trim().toLowerCase()

const getScriptContextFromRawText = (entry) => {
  const rawText = [entry?.title, entry?.content]
    .filter(Boolean)
    .map(item => String(item))
    .join('\n')
  if (!rawText) return null

  const match = rawText.match(SCRIPT_HEADER_RE)
  if (!match) return null

  return {
    agentId: match[1],
    type: normalizeScriptType(match[2]),
    scriptId: match[3],
    scriptName: (match[4] || '').trim()
  }
}

const getScriptContext = (entry) => {
  if (!entry) return null

  const type = normalizeScriptType(entry.type)
  const agentId = String(entry.agentId || '').trim()
  const scriptId = String(entry.scriptId || '').trim()

  if (agentId && scriptId && SCRIPT_TYPES.has(type)) {
    return {
      agentId,
      type,
      scriptId,
      scriptName: String(entry.scriptName || '').trim()
    }
  }

  return getScriptContextFromRawText(entry)
}

const getEntryLatestTimestamp = (entry) => entry?.lastDuplicateTime || entry?.timestamp || 0

const getTreeScriptKey = (ctx) => `${ctx.agentId}|${ctx.type}|${ctx.scriptId}`

const terminalPrintTree = computed(() => {
  const agentsById = new Map()

  for (const entry of terminalHistory.value) {
    const ctx = getScriptContext(entry)
    if (!ctx) continue

    let agent = agentsById.get(ctx.agentId)
    if (!agent) {
      agent = {
        agentId: ctx.agentId,
        scriptCount: 0,
        printCount: 0,
        errorCount: 0,
        lastTimestamp: 0,
        scriptMap: new Map()
      }
      agentsById.set(ctx.agentId, agent)
    }

    const scriptKey = getTreeScriptKey(ctx)
    let script = agent.scriptMap.get(scriptKey)
    if (!script) {
      script = {
        key: scriptKey,
        agentId: ctx.agentId,
        type: ctx.type,
        scriptId: ctx.scriptId,
        scriptName: ctx.scriptName,
        printCount: 0,
        errorCount: 0,
        lastTimestamp: 0,
        entries: []
      }
      agent.scriptMap.set(scriptKey, script)
    } else if (!script.scriptName && ctx.scriptName) {
      script.scriptName = ctx.scriptName
    }

    const occurrenceCount = entry.duplicateCount || 1
    const latestTimestamp = getEntryLatestTimestamp(entry)
    script.entries.push(entry)
    script.printCount += occurrenceCount
    script.lastTimestamp = Math.max(script.lastTimestamp, latestTimestamp)
    agent.printCount += occurrenceCount
    agent.lastTimestamp = Math.max(agent.lastTimestamp, latestTimestamp)

    if (entry.isError) {
      script.errorCount += occurrenceCount
      agent.errorCount += occurrenceCount
    }
  }

  return Array.from(agentsById.values())
    .map((agent) => {
      const scripts = Array.from(agent.scriptMap.values())
        .sort((a, b) => b.lastTimestamp - a.lastTimestamp)
      return {
        agentId: agent.agentId,
        scriptCount: scripts.length,
        printCount: agent.printCount,
        errorCount: agent.errorCount,
        lastTimestamp: agent.lastTimestamp,
        scripts
      }
    })
    .sort((a, b) => b.lastTimestamp - a.lastTimestamp)
})

const scriptTreeEntryCount = computed(() => {
  return terminalPrintTree.value.reduce((sum, agent) => sum + agent.printCount, 0)
})

// 判断是否为错误条目
const isErrorEntry = (entry) => {
  return Boolean(entry?.isError)
}

// 获取状态图标
const getStatusIcon = (entry) => {
  if (isErrorEntry(entry)) {
    return 'fas fa-exclamation-triangle'
  } else {
    return 'fas fa-info-circle'
  }
}

// 获取状态图标样式
const getStatusIconClass = (entry) => {
  if (isErrorEntry(entry)) {
    return 'bg-red-100 text-red-600'
  } else {
    return 'bg-blue-100 text-blue-600'
  }
}

// 获取状态文本
const getStatusText = (entry) => {
  return entry.status || 'print'
}

// 获取行样式
const getRowClass = (entry) => {
  if (isErrorEntry(entry)) {
    return 'border-l-4 border-l-red-500'
  } else {
    return 'border-l-4 border-l-blue-500'
  }
}

const hasExpandedRows = (source = terminalHistory.value) => source.some(item => item && item.expanded)

// 切换行展开状态
const toggleRowExpand = (entry) => {
  entry.expanded = !entry.expanded
  if (entry.expanded) {
    if (!isScrollLockedByExpand.value) {
      lockedVisibleHistory.value = visibleHistory.value.slice()
    }
    isScrollLockedByExpand.value = true
  } else if (!hasExpandedRows(lockedVisibleHistory.value)) {
    isScrollLockedByExpand.value = false
    lockedVisibleHistory.value = []
  }
}

const togglePrintDetail = (entry) => {
  if (!entry) return
  entry.expanded = !entry.expanded
}

const setWithItemToggled = (source, key) => {
  const next = new Set(source.value)
  if (next.has(key)) {
    next.delete(key)
  } else {
    next.add(key)
  }
  source.value = next
}

const removeFromSet = (source, key) => {
  if (!source.value.has(key)) return
  const next = new Set(source.value)
  next.delete(key)
  source.value = next
}

const addToSet = (source, key) => {
  if (source.value.has(key)) return
  const next = new Set(source.value)
  next.add(key)
  source.value = next
}

const toggleAgentTree = (agentId) => {
  if (!agentId) return
  setWithItemToggled(collapsedTreeAgents, agentId)
}

const isAgentTreeExpanded = (agentId) => {
  return !collapsedTreeAgents.value.has(agentId)
}

const isScriptTreeExpanded = (script) => {
  if (!script) return false
  if (expandedTreeScripts.value.has(script.key)) return true
  return script.errorCount > 0 && !collapsedTreeScripts.value.has(script.key)
}

const toggleScriptTree = (scriptKey) => {
  if (!scriptKey) return
  const script = terminalPrintTree.value
    .flatMap(agent => agent.scripts)
    .find(item => item.key === scriptKey)
  const currentlyExpanded = isScriptTreeExpanded(script)
  if (currentlyExpanded) {
    removeFromSet(expandedTreeScripts, scriptKey)
    addToSet(collapsedTreeScripts, scriptKey)
  } else {
    removeFromSet(collapsedTreeScripts, scriptKey)
    addToSet(expandedTreeScripts, scriptKey)
  }
}

const getScriptTypeText = (type) => {
  switch (normalizeScriptType(type)) {
    case 'action':
      return 'action'
    case 'ooda':
      return 'ooda'
    case 'scenariolife':
      return 'life'
    case 'evaluate':
      return 'eval'
    default:
      return type || '-'
  }
}

const getScriptBadgeClass = (type) => {
  switch (normalizeScriptType(type)) {
    case 'action':
      return 'daisy-badge-info'
    case 'ooda':
      return 'daisy-badge-secondary'
    case 'scenariolife':
      return 'daisy-badge-accent'
    case 'evaluate':
      return 'daisy-badge-success'
    default:
      return 'daisy-badge-ghost'
  }
}

const getScriptPreviewEntries = (script) => {
  if (!script || !Array.isArray(script.entries)) return []
  return script.entries.slice(-SCRIPT_TREE_PRINT_PREVIEW_LIMIT).reverse()
}

const getEntryContentPreview = (entry) => {
  const content = String(entry?.content || entry?.title || '无内容输出')
  if (content.length <= SCRIPT_TREE_CONTENT_PREVIEW_LENGTH) return content
  return content.slice(0, SCRIPT_TREE_CONTENT_PREVIEW_LENGTH) + `\n...[truncated ${content.length - SCRIPT_TREE_CONTENT_PREVIEW_LENGTH} chars]`
}

// 获取空状态消息
const getEmptyMessage = () => {
  switch (activeFilter.value) {
    case 'error':
      return '暂无错误消息'
    case 'output':
      return '暂无输出消息'
    case 'event':
      return '暂无事件消息'
    case 'engine':
      return '暂无引擎消息'
    case 'scriptTree':
      return '暂无脚本 print'
    default:
      return '终端已准备就绪'
  }
}

// 获取空状态子消息
const getEmptySubMessage = () => {
  switch (activeFilter.value) {
    case 'error':
      return '系统运行正常，没有发现错误'
    case 'output':
      return '等待系统生成输出消息'
    case 'event':
      return '等待系统产生事件数据'
    case 'engine':
      return '等待引擎连接状态更新'
    case 'scriptTree':
      return '等待 action/OODA 输出消息'
    default:
      return '等待接收消息...'
  }
}

const toElementMap = (elements) => {
  const map = Object.create(null)
  if (!Array.isArray(elements)) return map
  for (const el of elements) {
    if (!el || !el.dataname) continue
    map[el.dataname] = el.datacontent ?? ''
  }
  return map
}

const parseLineNumberFromContent = (isError, content) => {
  if (!isError || !content) return ''
  const lineMatch = String(content).match(/at\s*\((\d+),\s*\d+\)/)
  return lineMatch && lineMatch[1] ? lineMatch[1] : ''
}

const buildMessageTitle = (content, type, scriptName) => {
  const text = content ? String(content) : ''
  if (text) return text.length > 50 ? text.substring(0, 50) + '...' : text
  if (scriptName) return `${type || 'message'} - ${scriptName}`
  return type || 'Agent Message'
}

const normalizeTerminalMessage = (message) => {
  if (!message || typeof message !== 'object') return null
  if (!Array.isArray(message.elements) || message.elements.length === 0) return null

  const m = toElementMap(message.elements)
  const status = m.status ? String(m.status) : ''
  const type = m.type ? String(m.type) : ''
  const agentId = m.agentid ? String(m.agentid) : ''
  const scriptId = m.scriptid ? String(m.scriptid) : ''
  const scriptName = m.scriptname ? String(m.scriptname) : ''
  const rawContent = m.content ? String(m.content) : ''
  const content = rawContent.length > MAX_CONTENT_LENGTH
    ? rawContent.slice(0, MAX_CONTENT_LENGTH) + `\n...[truncated ${rawContent.length - MAX_CONTENT_LENGTH} chars]`
    : rawContent
  const statusLower = status.toLowerCase()
  const typeLower = type.toLowerCase()
  const isError = statusLower === 'error' || statusLower === 'failed' || statusLower === 'exception'
  const isEvent = typeLower === 'event' || statusLower === 'event'
  const isEngine = typeLower === 'engine'

  return {
    messagecode: message.messagecode,
    agentId,
    type,
    status,
    scriptId,
    scriptName,
    content,
    isError,
    isEvent,
    isEngine,
    lineNumber: parseLineNumberFromContent(isError, content),
    title: buildMessageTitle(content, type, scriptName),
    contentType: isError ? '错误' : '输出'
  }
}

// 滚动到底部
const scrollToBottom = () => {
  if (terminalContent.value) {
    terminalContent.value.scrollTop = terminalContent.value.scrollHeight
  }
}

// 处理滚动事件
const handleScroll = () => {
  const el = terminalContent.value
  if (!el) return
  // 检查是否在底部（允许50px的误差）
  const threshold = 50
  isNearBottom.value = el.scrollHeight - el.scrollTop - el.clientHeight <= threshold
}

const buildContentKey = (entry) => {
  return [
    entry.agentId || '',
    entry.type || '',
    entry.scriptId || '',
    entry.content || ''
  ].join('|')
}

const createTerminalEntry = (message) => {
  const normalized = normalizeTerminalMessage(message)
  if (!normalized) return null
  const now = Date.now()
  return {
    ...normalized,
    messageId: `${normalized.agentId}-${normalized.messagecode}-${now}-${Math.random()}`,
    timestamp: now,
    duplicateCount: 1,
    isCollapsed: false,
    expanded: false,
    contentKey: buildContentKey(normalized),
    lastDuplicateTime: null
  }
}

const rebuildKeyIndexMap = (list, indexMap) => {
  indexMap.clear()
  for (let i = 0; i < list.length; i++) {
    const key = list[i]?.contentKey
    if (key) indexMap.set(key, i)
  }
}

const appendWithMerge = (historyRef, indexMap, entry, maxSize) => {
  const list = historyRef.value
  const now = entry.timestamp || Date.now()
  const key = entry.contentKey
  const hitIndex = key ? indexMap.get(key) : undefined

  if (typeof hitIndex === 'number' && hitIndex >= 0 && hitIndex < list.length) {
    const hit = list[hitIndex]
    const lastTime = hit.lastDuplicateTime || hit.timestamp || 0
    if (hit && hit.contentKey === key && now - lastTime <= MERGE_WINDOW_MS) {
      hit.duplicateCount = (hit.duplicateCount || 1) + 1
      hit.lastDuplicateTime = now
      hit.status = entry.status
      hit.type = entry.type
      hit.scriptId = entry.scriptId
      hit.scriptName = entry.scriptName
      hit.content = entry.content
      hit.title = entry.title
      hit.lineNumber = entry.lineNumber
      hit.contentType = entry.contentType
      hit.isError = entry.isError
      hit.isEvent = entry.isEvent
      hit.isEngine = entry.isEngine
      return
    }
  }

  list.push(entry)
  if (key) indexMap.set(key, list.length - 1)

  if (list.length > maxSize) {
    const overflow = list.length - maxSize
    list.splice(0, overflow)
    rebuildKeyIndexMap(list, indexMap)
  }
}

const processMessageBatch = (batch) => {
  if (!Array.isArray(batch) || batch.length === 0) return

  for (const message of batch) {
    const entry = createTerminalEntry(message)
    if (!entry) continue
    appendWithMerge(terminalHistory, terminalIndexByKey, entry, TERMINAL_HISTORY_MAX)

    if (entry.isEngine) {
      const engineEntry = { ...entry, messageId: `${entry.messageId}-engine` }
      appendWithMerge(engineHistory, engineIndexByKey, engineEntry, ENGINE_HISTORY_MAX)
    }
  }

  if (autoScroll.value && isNearBottom.value && !isScrollLockedByExpand.value) {
    nextTick(() => {
      scrollToBottom()
    })
  }
}

const flushPendingMessages = () => {
  flushRaf = null
  if (pendingMessages.length === 0) return

  const batch = pendingMessages.splice(0, FLUSH_BATCH_SIZE)
  processMessageBatch(batch)

  if (pendingMessages.length > 0) {
    scheduleFlush()
  }
}

const scheduleFlush = () => {
  if (flushRaf !== null) return
  flushRaf = window.requestAnimationFrame(flushPendingMessages)
}

const enqueueMessages = (messages) => {
  if (!Array.isArray(messages) || messages.length === 0) return
  pendingMessages.push(...messages)
  if (pendingMessages.length > MAX_PENDING_MESSAGES) {
    const overflow = pendingMessages.length - MAX_PENDING_MESSAGES
    pendingMessages.splice(0, overflow)
  }
  scheduleFlush()
}

const resetTerminalState = () => {
  pendingMessages.length = 0
  terminalHistory.value = []
  engineHistory.value = []
  terminalIndexByKey.clear()
  engineIndexByKey.clear()
  collapsedTreeAgents.value = new Set()
  expandedTreeScripts.value = new Set()
  collapsedTreeScripts.value = new Set()
  _agentNameQueue.length = 0
  _agentNameQueued.clear()
  lockedVisibleHistory.value = []
  isScrollLockedByExpand.value = false
}

// 只消费增量批次；首次挂载时回放当前 store 缓存
watch(terminalAppendVersion, () => {
  const source = Array.isArray(terminalData.value) ? terminalData.value : []

  if (!hasInitializedFromStore) {
    hasInitializedFromStore = true
    if (source.length === 0) {
      resetTerminalState()
      return
    }
    const initialSlice = source.slice(Math.max(0, source.length - INITIAL_BOOTSTRAP_MAX))
    enqueueMessages(initialSlice)
    return
  }

  if (source.length === 0) {
    resetTerminalState()
    return
  }

  const chunk = Array.isArray(terminalAppendChunk.value) ? terminalAppendChunk.value : []
  enqueueMessages(chunk)
}, { immediate: true })

// 仅对当前可见行按需拉取 Agent 名称，避免高频消息触发请求风暴
watch(visibleHistory, (list) => {
  if (!Array.isArray(list) || list.length === 0) return
  let picked = 0
  for (let i = list.length - 1; i >= 0 && picked < MAX_AGENT_FETCH_CANDIDATES; i--) {
    const entry = list[i]
    if (!entry || !entry.agentId) continue
    scheduleAgentNameFetch(entry.agentId)
    picked += 1
  }
}, { immediate: true })

watch(terminalPrintTree, (agents) => {
  if (!Array.isArray(agents) || agents.length === 0) return
  let picked = 0
  for (const agent of agents) {
    if (picked >= MAX_AGENT_FETCH_CANDIDATES) break
    if (!agent || !agent.agentId) continue
    scheduleAgentNameFetch(agent.agentId)
    picked += 1
  }
}, { immediate: true })

// 监听容器高度变化，调整滚动位置
watch(() => props.containerHeight, () => {
  if (autoScroll.value && isNearBottom.value && !isScrollLockedByExpand.value) {
    nextTick(() => {
      scrollToBottom()
    })
  }
})

// 获取状态徽章样式
const getStatusBadgeClass = (entry) => {
  if (isErrorEntry(entry)) {
    return 'daisy-badge-error'
  } else {
    return 'daisy-badge-info'
  }
}

// 格式化时间戳
const formatTimestamp = (timestamp) => {
  return new Date(timestamp).toLocaleTimeString('zh-CN', {
    hour: '2-digit',
    minute: '2-digit',
    second: '2-digit'
  })
}

// 清空终端 - 添加下划线前缀避免linter错误
const _clearTerminal = () => {
  console.log('Clearing terminal history')
  resetTerminalState()
  nextTick(() => {
    console.log('Terminal cleared, current history length:', terminalHistory.value.length)
  })
}

// 切换自动滚动 - 添加下划线前缀避免linter错误
const _toggleAutoScroll = () => {
  autoScroll.value = !autoScroll.value
  console.log('Auto scroll toggled:', autoScroll.value)
  if (autoScroll.value) {
    nextTick(() => {
      scrollToBottom()
    })
  }
}

// 组件销毁时清理资源
onUnmounted(() => {
  if (flushRaf !== null) {
    window.cancelAnimationFrame(flushRaf)
    flushRaf = null
  }
  pendingMessages.length = 0
})
</script>

<style scoped>
.terminal-container {
  font-family: -apple-system, BlinkMacSystemFont, 'Segoe UI', Roboto, 'Helvetica Neue', Arial, sans-serif;
}

.table-container {
  scrollbar-width: thin;
  scrollbar-color: #cbd5e0 #f7fafc;
}

.table-container::-webkit-scrollbar {
  width: 8px;
}

.table-container::-webkit-scrollbar-thumb:hover {
  background: #a0aec0;
}

table {
  border-collapse: separate;
  border-spacing: 0;
}

tbody tr:hover {
  background-color: #f9fafb;
}

.empty-state {
  min-height: 400px;
}

.filter-tabs button {
  border: 1px solid;
}

.script-tree-view {
  overflow-y: auto;
}

.script-tree-agent-header,
.script-tree-script-header {
  min-height: 40px;
}

.script-print-content {
  max-height: 240px;
  overflow: auto;
  white-space: pre-wrap;
  word-break: break-all;
}

/* 错误行的特殊样式 */
.border-l-red-500:hover {
  background-color: #fef2f2 !important;
}

/* 输出行的特殊样式 */
.border-l-blue-500:hover {
  background-color: #eff6ff !important;
}

/* 展开行的样式 */
tr:nth-child(even) {
  background-color: #f9fafb;
}
</style>
