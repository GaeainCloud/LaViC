<!-- src/components/GaeaScript2Editor.vue -->
<template>
    <div class="gaeascript2-container">
      <!-- 加载状态 -->
      <div v-if="isLoading" class="loading-state">
        <div class="spinner"></div>
        <span>正在加载 GaeaScript2 编辑器...</span>
      </div>
      
      <!-- 错误状态 -->
      <div v-else-if="error" class="error-state">
        <span>❌ {{ error }}</span>
      </div>
      
      <!-- 编辑器主体 - 只有在组件完全就绪时才渲染 -->
      <template v-else-if="componentReady">
        <!-- 工具栏 -->
        <div class="editor-toolbar">
          <button class="daisy-btn daisy-btn-sm bg-white" @click="toggleTheme" :disabled="!isReady" title="切换主题">
            <font-awesome-icon :icon="currentTheme === 'chaiscript-theme' ? faSun : faMoon" />
          </button>
          
          <!-- 新增的三个功能按钮 -->
          <button v-if="showFullscreen" class="daisy-btn daisy-btn-sm bg-white" @click="handleOpen" title="全屏编辑">
            <ExpandOutlined />
          </button>
          
          <!-- <button class="daisy-btn daisy-btn-sm bg-white" @click="codeBeauty" :disabled="!isReady" title="代码格式化">
            <FormatPainterOutlined />
          </button> -->
          
          <!-- <button class="daisy-btn daisy-btn-sm bg-white" @click="handleCheckGaeaScript" :disabled="!isReady" title="语法检查">
            <CheckOutlined />
          </button> -->
          
          <!-- <span class="status">
            {{ isReady ? '✅ 就绪' : '⏳ 初始化中...' }}
          </span> -->
        </div>
        
        <!-- 根据是否启用智能提示选择编辑器 -->
        <div v-if="enableIntelliSense" class="codemirror-container">
          <SqlCodeEdit 
            v-model="internalValue"
            :editor-height="codeMirrorEditorHeight"
            :editor-placeholder="'请输入 GaeaScript 代码'"
            :tab-size="2"
            @change="handleCodeMirrorChange"
          />
        </div>
        
        <!-- 编辑器容器 - 使用原生DOM操作 -->
        <div v-else ref="editorContainerRef" class="editor-instance"></div>
        
        <!-- 全屏编辑模态框 -->
        <a-modal 
          v-model:visible="modalOpen" 
          :maskClosable="false" 
          width="80%" 
          :footer="false" 
          :style="modalTransformStyle"
          :destroyOnClose="false"
        >
          <div class="modal-content">
            <!-- 模态框工具栏 -->
            <div class="modal-toolbar">
              <!-- <a-button @click="openMarkdownDrawer" style="margin-bottom: 20px">
                📖 文档
              </a-button> -->
              
              <div>
                <!-- <button class="daisy-btn daisy-btn-sm bg-white" @click="modalOpen = false" title="退出全屏">
                  <CompressOutlined />
                </button> -->
                <!-- <a-button @click="codeBeauty" size="small" title="代码格式化">
                  <FormatPainterOutlined />
                </a-button> -->
                <button class="daisy-btn daisy-btn-sm bg-white" @click="handleCheckGaeaScript" style="margin-left: 5px" title="语法检查">
                  <CheckOutlined />
                </button>
              </div>
            </div>
            
            <!-- 模态框中的编辑器 -->
            <div ref="modalEditorContainerRef" class="modal-editor-container"></div>
            
            <!-- 语法检查结果 -->
            <a-collapse style="margin-top: 20px;" v-model:activeKey="activeKey" v-if="scriptErrorsList.length > 0">
              <template #expandIcon>
                <ExclamationOutlined v-if="scriptErrorsList[0] !== 'no errors'" style="color: red;font-size: 14px;" />
                <CheckOutlined v-else style="color: green;font-size: 14px;" />
              </template>
              <a-collapse-panel key="1">
                <template #header>
                  <span v-if="scriptErrorsList[0] !== 'no errors'" style="color: red;">
                    语法错误详细信息
                    <a-tag style="margin-left: 10px;" color="error">
                      <template #icon>
                        <CloseCircleOutlined />
                      </template>
                      {{ errCount }}
                    </a-tag>
                  </span>
                  <span v-else style="color: green;">脚本语法正确</span>
                </template>
                <div v-for="(item,index) in scriptErrorsList" :style="[{ color: scriptErrorsList[0] == 'no errors' ? 'green' : 'red' }]" :key="index">
                  {{ item }}
                </div>
              </a-collapse-panel>
            </a-collapse>
            
            <!-- 文档抽屉 -->
            <a-drawer 
              :mask="false" 
              width="30%" 
              title="GaeaScript Functions" 
              placement="right" 
              :visible="markdownVisible" 
              @close="onClose"
            >
              <div style="height: 100%;" v-if="htmlContent">
                <iframe :src="scriptFunctionUrl" width="100%" style="height: 100%;"></iframe>
              </div>
            </a-drawer>
          </div>
        </a-modal>
      </template>
      
      <!-- 等待组件注册 -->
      <div v-else class="loading-state">
        <div class="spinner"></div>
        <span>等待编辑器组件注册...</span>
      </div>
    </div>
  </template>
  
  <script setup>
  import { defineProps, defineEmits, watch, ref, onUnmounted, nextTick, computed } from 'vue'
  import { useGaeaScript2Editor } from '@/composables/useGaeaScript2Editor'
  import { 
    ExpandOutlined, 
    CheckOutlined, 
    ExclamationOutlined, 
    CloseCircleOutlined
  } from '@ant-design/icons-vue'
  import { FontAwesomeIcon } from '@fortawesome/vue-fontawesome'
  import { faMoon, faSun } from '@fortawesome/free-solid-svg-icons'
  import { checkActionScript, checkOODAScript } from '../../utils/cesium.js'
  import { message } from 'ant-design-vue'
  import deepCopy from '/public/js/deepCopy.js'
  import SqlCodeEdit from '../simModelLib/agentManage/SqlCodeEdit.vue'
  
  // Props定义
  const props = defineProps({
    modelValue: {
      type: String,
      default: ``
    },
    readonly: {
      type: Boolean,
      default: false
    },
    height: {
      type: String,
      default: '400px'
    },
    // 新增props用于语法检查
    formData: {
      type: Object,
      default: () => ({})
    },
    checkType: {
      type: String,
      default: 'gaeascript' // 'gaeascript', 'action', 'ooda'
    },
    // 新增prop控制是否显示全屏按钮
    showFullscreen: {
      type: Boolean,
      default: true
    },
    // 新增prop控制是否启用智能提示（使用CodeMirror）
    enableIntelliSense: {
      type: Boolean,
      default: false
    }
  })
  
  // Emits定义
  const emit = defineEmits(['update:modelValue', 'change', 'ready', 'error'])
  
  // 本地引用
  const editorContainerRef = ref(null)
  const editorElementRef = ref(null)
  const modalEditorContainerRef = ref(null)
  const modalEditorElementRef = ref(null)
  
  // 内部值，用于同步不同编辑器
  const internalValue = ref(props.modelValue || '')

  const codeMirrorEditorHeight = computed(() => {
    const raw = props.height;
    if (typeof raw !== 'string') return '300px';

    const trimmed = raw.trim();
    const pxMatch = trimmed.match(/^(\d+(?:\.\d+)?)px$/i);
    if (pxMatch) {
      const value = Math.max(100, Number(pxMatch[1]) - 50);
      return `${value}px`;
    }

    const numberMatch = trimmed.match(/^(\d+(?:\.\d+)?)$/);
    if (numberMatch) {
      const value = Math.max(100, Number(numberMatch[1]) - 50);
      return `${value}px`;
    }

    if (!trimmed) return '300px';
    return `calc(${trimmed} - 50px)`;
  })
  
  // 新增功能相关的响应式数据
  const modalOpen = ref(false)
  const markdownVisible = ref(false)
  const activeKey = ref('')
  const errCount = ref(0)
  const scriptErrorsList = ref([])
  const htmlContent = ref(null)
  const transformX = ref(0)
  // 防止程序化同步触发光标重置与事件循环
  const programmaticUpdate = ref(false)
  const lastChangeSource = ref(null) // 'main' | 'modal' | null
  
  // 脚本函数文档URL
  let scriptFunctionUrl = ref(window.gaeaText || '/doc/gaea_script_functions_20240914(1).pdf')
  
  // 使用组合式函数
  const {
    isReady,
    isLoading,
    currentTheme,
    handleEditorReady: onEditorReady,
    handleEditorError: onEditorError,
    componentReady,
    error,
    toggleTheme
  } = useGaeaScript2Editor()
  
  // 配置编辑器的辅助函数
  const configureEditor = (editorElement) => {
    if (!editorElement) return
    
    try {
      // 设置 GaeaScript 语言和功能
      editorElement.setAttribute('language', 'gaeascript')
      editorElement.setAttribute('enable-autocomplete', 'true')
      editorElement.setAttribute('enable-syntax-highlighting', 'true')
      editorElement.setAttribute('enable-code-folding', 'true')
      editorElement.setAttribute('enable-line-numbers', 'true')
      editorElement.setAttribute('enable-minimap', 'false')
      editorElement.setAttribute('word-wrap', 'on')
      editorElement.setAttribute('theme', currentTheme.value)
      
      // 启用更多编辑器功能
      editorElement.setAttribute('enable-intellisense', 'true')
      editorElement.setAttribute('enable-hover-info', 'true')
      editorElement.setAttribute('enable-parameter-hints', 'true')
      editorElement.setAttribute('enable-quick-suggestions', 'true')
      editorElement.setAttribute('suggest-on-trigger-characters', 'true')
      editorElement.setAttribute('accept-suggestion-on-enter', 'on')
      editorElement.setAttribute('tab-completion', 'on')
      
      // 如果支持，调用配置方法
      if (editorElement.configure) {
        editorElement.configure({
          language: 'gaeascript',
          enableAutocomplete: true,
          enableSyntaxHighlighting: true,
          enableCodeFolding: true,
          enableLineNumbers: true,
          enableMinimap: false,
          wordWrap: 'on',
          enableIntellisense: true,
          enableHoverInfo: true,
          enableParameterHints: true,
          enableQuickSuggestions: true,
          suggestOnTriggerCharacters: true,
          acceptSuggestionOnEnter: 'on',
          tabCompletion: 'on'
        })
      }
      
      // 延迟触发编辑器功能初始化
      setTimeout(() => {
        if (editorElement.initializeLanguageFeatures) {
          editorElement.initializeLanguageFeatures()
        }
        if (editorElement.enableIntelliSense) {
          editorElement.enableIntelliSense()
        }
        if (editorElement.refreshLanguageService) {
          editorElement.refreshLanguageService()
        }
      }, 200)
      
    } catch (err) {
      console.warn('Failed to configure editor:', err)
    }
  }
  
  // 创建编辑器元素的通用函数
  const createEditorElement = (containerRef, elementRef, isModal = false) => {
    if (!componentReady.value || !containerRef.value) {
      console.log('Component not ready or container not available')
      return null
    }
    
    // 检查自定义元素是否已注册
    if (!customElements.get('gaeascript2-editor-basic')) {
      console.error('gaeascript2-editor-basic is not registered')
      emit('error', new Error('Editor component not registered'))
      return null
    }
    
    try {
      // 清理现有的编辑器
      if (elementRef.value) {
        elementRef.value.removeEventListener('code-change', isModal ? handleModalCodeChange : handleCodeChange)
        elementRef.value.removeEventListener('editor-ready', handleEditorReady)
        elementRef.value.removeEventListener('editor-error', handleEditorError)
        elementRef.value.remove()
        elementRef.value = null
      }
      
      // 创建编辑器元素
      let editorElement
      const EditorClass = customElements.get('gaeascript2-editor-basic')
      if (EditorClass) {
        try {
          editorElement = new EditorClass()
        } catch (constructorError) {
          console.warn('Constructor creation failed, falling back to createElement:', constructorError)
          editorElement = document.createElement('gaeascript2-editor-basic')
        }
      } else {
        editorElement = document.createElement('gaeascript2-editor-basic')
      }
      
      // 设置基本样式
      editorElement.style.width = '100%'
      editorElement.style.height = '100%'
      editorElement.style.display = 'block'
      
      // 设置属性
      try {
        // 总是设置 code 属性，即使是空值
        editorElement.setAttribute('code', props.modelValue || '')
        
        // 配置编辑器功能
        configureEditor(editorElement)
        
        if (props.readonly) {
          editorElement.setAttribute('readonly', 'true')
        }
      } catch (attrError) {
        console.warn('Setting attributes failed:', attrError)
      }
      
      // 添加事件监听器
      try {
        editorElement.addEventListener('code-change', isModal ? handleModalCodeChange : handleCodeChange)
        editorElement.addEventListener('editor-ready', handleEditorReady)
        editorElement.addEventListener('editor-error', handleEditorError)
      } catch (eventError) {
        console.warn('Adding event listeners failed:', eventError)
      }
      
      // 添加到容器
      containerRef.value.appendChild(editorElement)
      elementRef.value = editorElement
      
      console.log(`GaeaScript2 Editor element created successfully (${isModal ? 'modal' : 'main'})`)
      
      // 延迟设置属性
      setTimeout(() => {
        try {
          // 再次确保编辑器配置正确
          configureEditor(editorElement)
          
          if (editorElement.setCode) {
            // 总是调用 setCode，即使是空值也要设置
            const codeValue = props.modelValue || ''
            editorElement.setCode(codeValue)
          }
          
          // 尝试手动触发编辑器初始化
          if (editorElement.initialize) {
            editorElement.initialize()
          }
          if (editorElement.refresh) {
            editorElement.refresh()
          }
          
        } catch (delayedError) {
          console.warn('Delayed attribute setting failed:', delayedError)
        }
      }, 100)
      

      
      return editorElement
      
    } catch (err) {
      console.error('Failed to create editor element:', err)
      emit('error', err)
      return null
    }
  }
  
  // 创建主编辑器元素
  const createMainEditorElement = () => {
    return createEditorElement(editorContainerRef, editorElementRef, false)
  }
  
  // 创建模态框编辑器元素
  const createModalEditorElement = () => {
    return createEditorElement(modalEditorContainerRef, modalEditorElementRef, true)
  }
  
  // 事件处理
  const handleCodeChange = (event) => {
    if (programmaticUpdate.value) return
    lastChangeSource.value = 'main'
    const newCode = event.detail.code
    emit('update:modelValue', newCode)
    emit('change', newCode)
    // 不在此处直接同步到模态框，交由 watch(props.modelValue) 处理
  }
  
  const handleModalCodeChange = (event) => {
    if (programmaticUpdate.value) return
    lastChangeSource.value = 'modal'
    const newCode = event.detail.code
    emit('update:modelValue', newCode)
    emit('change', newCode)
    // 不在此处直接同步到主编辑器，交由 watch(props.modelValue) 处理
  }
  
  const handleEditorReady = (event) => {
    onEditorReady(event)
    emit('ready', event.detail.editor)
    
    // 编辑器就绪后，确保设置正确的代码值（包括空值）
    nextTick(() => {
      if (isReady.value) {
        // 确保编辑器配置正确（智能提示等功能）
        const editorElement = event.target
        if (editorElement) {
          configureEditor(editorElement)
        }
        
        // 设置初始代码值
        const codeToSet = props.modelValue || ''
        setCode(codeToSet)
      }
    })
  }
  
  const handleEditorError = (event) => {
    onEditorError(event)
    emit('error', event.detail.error)
  }
  
  // CodeMirror 编辑器变化处理
  const handleCodeMirrorChange = (newValue) => {
    internalValue.value = newValue
    emit('update:modelValue', newValue)
    emit('change', newValue)
  }
  
  // 新增功能实现
  
  // 1. 全屏编辑功能
  const handleOpen = async () => {
    modalOpen.value = true
    await nextTick()
    
    // 创建模态框编辑器
    if (modalEditorContainerRef.value && !modalEditorElementRef.value) {
      createModalEditorElement()
      // 确保模态框编辑器也被正确配置
      setTimeout(() => {
        configureEditor(modalEditorElementRef.value)
      }, 100)
    }
  }
  
  // 2. 代码格式化功能
  const codeBeauty = () => {
    try {
      const currentCode = getCode()
      if (!currentCode.trim()) {
        message.warning('代码内容为空')
        return
      }
      
      // 尝试JSON格式化
      try {
        const parsed = JSON.parse(currentCode)
        const formatted = JSON.stringify(parsed, null, 2)
        setCode(formatted)
        message.success('代码格式化成功！')
             } catch {
         // 如果不是JSON，尝试简单的代码格式化
        const formatted = currentCode
          .split('\n')
          .map(line => line.trim())
          .filter(line => line.length > 0)
          .join('\n')
        setCode(formatted)
        message.success('代码已进行简单格式化！')
      }
    } catch (error) {
      message.error('代码格式化失败，请检查语法！')
      console.error('Code formatting error:', error)
    }
  }
  
  // 3. 语法检查功能
  const handleCheckGaeaScript = () => {
    const currentCode = getCode()
    if (!currentCode.trim()) {
      message.warning('代码内容为空')
      return
    }
    
    // 根据检查类型调用不同的API
    let formValue = deepCopy(props.formData)
    
    // 处理不同类型的脚本检查
    if (props.checkType === 'action' || (formValue.axnScriptList || formValue.axnScript)) {
      if (formValue.axnScriptList) {
        formValue.axnScript = formValue.axnScriptList.split('\n')
      } else {
        // 如果没有指定脚本列表，使用当前编辑器内容
        formValue.axnScript = currentCode.split('\n')
      }
      axnCheckFun(formValue)
    } else if (props.checkType === 'ooda' || (formValue.oodaScriptList || formValue.oodaScript)) {
      if (formValue.oodaScriptList) {
        formValue.oodaScript = formValue.oodaScriptList.split('\n')
      } else {
        // 如果没有指定脚本列表，使用当前编辑器内容
        formValue.oodaScript = currentCode.split('\n')
      }
      oodaCheckFun(formValue)
    } else {
      // 默认使用动作脚本检查
      formValue.axnScript = currentCode.split('\n')
      axnCheckFun(formValue)
    }
  }
  
  // OODA脚本检查
  const oodaCheckFun = (formValue) => {
    checkOODAScript(formValue).then(res => {
      if(res.code === 200) {
        let errorsData = JSON.parse(res.data)
        if (errorsData.errors[0] === 'no errors') {
          message.success('OODA语法检查通过！')
          scriptErrorsList.value = errorsData.errors
        } else {
          message.error('OODA语法检查不通过！')
          scriptErrorsList.value = errorsData.errors
          processErrorList()
        }
      }else {
        message.error('OODA语法检查失败！')
      }
    }).catch(() => {
      message.error('语法检查失败！')
    })
  }
  
  // 动作脚本检查
  const axnCheckFun = (formValue) => {
    checkActionScript(formValue).then(res => {
      if(res.code === 200) {
        let errorsData = JSON.parse(res.data)
        if (errorsData.errors[0] === 'no errors') {
          message.success('语法检查通过！')
          scriptErrorsList.value = errorsData.errors
        } else {
          message.error('语法检查不通过！')
          scriptErrorsList.value = errorsData.errors
          processErrorList()
        }
      }else {
        message.error('语法检查失败！')
      }
    }).catch(() => {
      message.error('语法检查失败！')
    })
  }
  
  // 处理错误列表
  const processErrorList = () => {
    for (let i = 0; i < scriptErrorsList.value.length; i++) {
      if (scriptErrorsList.value[0]?.startsWith('Expression')) {
        scriptErrorsList.value.splice(0, 1)
      }
      if (scriptErrorsList.value[i]?.startsWith('errors count')) {
        let num = scriptErrorsList.value[i].split(':')[1]?.trim()
        errCount.value = Number(num) || 0
        scriptErrorsList.value.splice(i, 1)
        break
      }
    }
  }
  
  // 文档功能
  const _openMarkdownDrawer = () => {
    markdownVisible.value = !markdownVisible.value
    if (markdownVisible.value) {
      moveModalLeft()
      htmlContent.value = true // 设置为true以显示iframe
    } else {
      moveModalRight()
    }
  }
  
  const onClose = () => {
    markdownVisible.value = false
    moveModalRight()
  }
  
  const moveModalLeft = () => {
    transformX.value -= 100
  }
  
  const moveModalRight = () => {
    transformX.value += 100
  }
  
  const modalTransformStyle = computed(() => {
    return {
      transform: `translateX(${transformX.value}px)`,
    }
  })
  
  // 编辑器操作方法
  const getCode = () => {
    // 如果使用智能提示模式（CodeMirror），从内部值获取
    if (props.enableIntelliSense) {
      return internalValue.value || ''
    }
    
    // 优先从模态框编辑器获取代码（如果打开的话）
    const activeEditor = modalOpen.value && modalEditorElementRef.value ? modalEditorElementRef.value : editorElementRef.value
    if (activeEditor && typeof activeEditor.getCode === 'function') {
      try {
        const code = activeEditor.getCode()
        // 保留当前代码，不在 modelValue 为空时清空，避免切换误清除
        return code
      } catch (err) {
        console.error('Error getting code:', err)
        return ''
      }
    }
    return ''
  }
  
  // 仅同步到非活动编辑器，避免触发输入事件循环
  const _setCodeInOtherEditor = (code) => {
    const value = code || ''
    if (props.enableIntelliSense) {
      internalValue.value = value
      return
    }
    const swallowCanceled = (promise, label) => {
      Promise.resolve(promise).catch((err) => {
        if (err && String(err).includes('Canceled')) return
        console.warn(`${label} failed:`, err)
      })
    }
    if (lastChangeSource.value === 'main') {
      if (modalEditorElementRef.value && typeof modalEditorElementRef.value.setCode === 'function') {
        swallowCanceled(modalEditorElementRef.value.setCode(value), 'setCodeInOtherEditor (modal)')
      }
    } else if (lastChangeSource.value === 'modal') {
      if (editorElementRef.value && typeof editorElementRef.value.setCode === 'function') {
        swallowCanceled(editorElementRef.value.setCode(value), 'setCodeInOtherEditor (main)')
      }
    } else {
      if (editorElementRef.value && typeof editorElementRef.value.setCode === 'function') {
        swallowCanceled(editorElementRef.value.setCode(value), 'setCodeInOtherEditor (both main)')
      }
      if (modalEditorElementRef.value && typeof modalEditorElementRef.value.setCode === 'function') {
        swallowCanceled(modalEditorElementRef.value.setCode(value), 'setCodeInOtherEditor (both modal)')
      }
    }
  }
  
  const setCode = (code) => {
    const value = code || ''
    if (props.enableIntelliSense) {
      internalValue.value = value
      return
    }
    programmaticUpdate.value = true
    const swallowCanceled = (promise, label) => {
      Promise.resolve(promise).catch((err) => {
        if (err && String(err).includes('Canceled')) return
        console.warn(`${label} failed:`, err)
      })
    }
    try {
      if (editorElementRef.value && typeof editorElementRef.value.setCode === 'function') {
        swallowCanceled(editorElementRef.value.setCode(value), 'setCode (main)')
      }
      if (modalEditorElementRef.value && typeof modalEditorElementRef.value.setCode === 'function') {
        swallowCanceled(modalEditorElementRef.value.setCode(value), 'setCode (modal)')
      }
    } finally {
      setTimeout(() => { programmaticUpdate.value = false }, 0)
    }
  }
  
  const focus = () => {
    const activeEditor = modalOpen.value && modalEditorElementRef.value ? modalEditorElementRef.value : editorElementRef.value
    
    if (activeEditor && typeof activeEditor.focus === 'function') {
      try {
        activeEditor.focus()
      } catch (err) {
        console.error('Error focusing editor:', err)
      }
    }
  }
  
  const layout = () => {
    if (editorElementRef.value && typeof editorElementRef.value.layout === 'function') {
      try {
        editorElementRef.value.layout()
      } catch (err) {
        console.error('Error laying out main editor:', err)
      }
    }
    
    if (modalEditorElementRef.value && typeof modalEditorElementRef.value.layout === 'function') {
      try {
        modalEditorElementRef.value.layout()
      } catch (err) {
        console.error('Error laying out modal editor:', err)
      }
    }
  }
  
  // 监听组件就绪状态
  watch(componentReady, (ready) => {
    if (ready && !props.enableIntelliSense) {
      nextTick(() => {
        createMainEditorElement()
      })
    }
  })
  
  // 监听外部代码变化
  watch(() => props.modelValue, (newCode) => {
    internalValue.value = newCode || ''
    if (props.enableIntelliSense) return
    if (!isReady.value) return
    const value = newCode || ''
    const current = getCode()
    if (current !== value) {
      setCode(value)
    }
  })
  
  // 监听主题变化
  watch(currentTheme, (newTheme) => {
    if (editorElementRef.value) {
      editorElementRef.value.setAttribute('theme', newTheme)
      // 重新配置编辑器以确保功能正常
      configureEditor(editorElementRef.value)
    }
    if (modalEditorElementRef.value) {
      modalEditorElementRef.value.setAttribute('theme', newTheme)
      // 重新配置模态框编辑器
      configureEditor(modalEditorElementRef.value)
    }
  })
  
  // 组件卸载时清理
  onUnmounted(() => {
    if (editorElementRef.value) {
      editorElementRef.value.removeEventListener('code-change', handleCodeChange)
      editorElementRef.value.removeEventListener('editor-ready', handleEditorReady)
      editorElementRef.value.removeEventListener('editor-error', handleEditorError)
      editorElementRef.value.remove()
      editorElementRef.value = null
    }
    
    if (modalEditorElementRef.value) {
      modalEditorElementRef.value.removeEventListener('code-change', handleModalCodeChange)
      modalEditorElementRef.value.removeEventListener('editor-ready', handleEditorReady)
      modalEditorElementRef.value.removeEventListener('editor-error', handleEditorError)
      modalEditorElementRef.value.remove()
      modalEditorElementRef.value = null
    }
  })
  
  // 暴露方法给父组件
  defineExpose({
    getCode,
    setCode,
    focus,
    layout,
    toggleTheme,
    isReady,
    editorElement: editorElementRef,
    // 新增的方法
    openFullscreen: handleOpen,
    formatCode: codeBeauty,
    checkSyntax: handleCheckGaeaScript
  })
  </script>
  
  <style scoped>
  .gaeascript2-container {
    display: flex;
    flex-direction: column;
    width: 100%;
    height: v-bind(height);
    border: 1px solid #e1e5e9;
    border-radius: 8px;
    overflow: hidden;
    box-shadow: 0 2px 8px rgba(0, 0, 0, 0.1);
  }
  
  .loading-state, .error-state {
    display: flex;
    align-items: center;
    justify-content: center;
    height: 200px;
    gap: 12px;
    color: #666;
    font-size: 14px;
  }
  
  .error-state {
    color: #e74c3c;
    background: #fdf2f2;
  }
  
  .spinner {
    width: 20px;
    height: 20px;
    border: 2px solid #f3f3f3;
    border-top: 2px solid #3498db;
    border-radius: 50%;
    animation: spin 1s linear infinite;
  }
  
  @keyframes spin {
    0% { transform: rotate(0deg); }
    100% { transform: rotate(360deg); }
  }
  
  .editor-toolbar {
    display: flex;
    align-items: center;
    gap: 8px;
    justify-content: end;
    padding: 5px;
    background: linear-gradient(135deg, #f8f9fa 0%, #e9ecef 100%);
  }
  
  .status {
    margin-left: auto;
    color: #6c757d;
    font-weight: 500;
  }
  
  .editor-instance {
    flex: 1;
    width: 100%;
    min-height: 0;
    position: relative;
    overflow: auto;
  }
  
  /* 确保Web Component正确显示 */
  .editor-instance gaeascript2-editor-basic {
    display: block;
    width: 100%;
    height: 100%;
    overflow: auto;
  }
  
  /* CodeMirror 容器样式 */
  .codemirror-container {
    flex: 1;
    width: 100%;
    height: 100%;
    min-height: 0;
    position: relative;
    overflow: hidden;
    display: flex;
    flex-direction: column;
  }
  
  /* 确保 CodeMirror 编辑器正确显示 */
  .codemirror-container :deep(.cm-editor) {
    height: 100%;
    width: 100%;
  }
  
  .codemirror-container :deep(.cm-scroller) {
    overflow: auto;
  }
  
  /* 模态框样式 */
  .modal-content {
    display: flex;
    flex-direction: column;
    height: 70vh;
  }
  
  .modal-toolbar {
    display: flex;
    justify-content: space-between;
    align-items: center;
    margin-bottom: 16px;
  }
  
  .modal-toolbar-buttons {
    display: flex;
    gap: 8px;
  }
  
  .modal-editor-container {
    flex: 1;
    border: 1px solid #e1e5e9;
    border-radius: 6px;
    overflow: auto;
  }
  
  .modal-editor-container gaeascript2-editor-basic {
    display: block;
    width: 100%;
    height: 100%;
    overflow: auto;
  }
  
  /* Ant Design组件样式调整 */
  :deep(.ant-collapse > .ant-collapse-item > .ant-collapse-header) {
    color: red !important;
  }
  
  :deep(.ant-modal-body) {
    padding: 16px;
  }
  
  :deep(.ant-drawer-body) {
    padding: 16px;
  }
  </style>
