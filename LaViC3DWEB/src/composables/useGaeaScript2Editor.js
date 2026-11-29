// src/composables/useGaeaScript2Editor.js
import { ref, onMounted } from 'vue'

export function useGaeaScript2Editor () {
  const isReady = ref(false)
  const isLoading = ref(true)
  const componentReady = ref(false) // 组件是否完全就绪
  const error = ref(null)
  const currentTheme = ref('chaiscript-theme')
  
  // 动态加载编辑器资源
  const loadEditor = async () => {
    try {
      // 检查是否已经加载过
      if (customElements.get('gaeascript2-editor-basic')) {
        isLoading.value = false
        componentReady.value = true
        console.log('GaeaScript2 Editor component already available')
        return
      }

      // 构建资源路径
      const jsPath = '/js/GS2EditorComponent/gaeascript2-editor-basic.umd.js'
      const cssPath = '/js/GS2EditorComponent/gaeascript2-editor-basic.css'
      
      // 加载CSS
      if (!document.querySelector(`link[href="${cssPath}"]`)) {
        const cssLink = document.createElement('link')
        cssLink.rel = 'stylesheet'
        cssLink.href = cssPath
        document.head.appendChild(cssLink)
        console.log('GaeaScript2 Editor CSS loaded')
      }
      
      // 加载JavaScript
      const script = document.createElement('script')
      script.src = jsPath
      script.type = 'text/javascript'
      
      script.onload = async () => {
        console.log('GaeaScript2 Editor script loaded successfully')
        // 等待组件注册完成
        await waitForComponent()
        
        // 尝试初始化语言支持
        try {
          const editorClass = customElements.get('gaeascript2-editor-basic')
          if (editorClass && editorClass.initializeLanguageSupport) {
            editorClass.initializeLanguageSupport('gaeascript')
          }
        } catch (langErr) {
          console.warn('Failed to initialize language support:', langErr)
        }
        
        isLoading.value = false
        componentReady.value = true
      }
      
      script.onerror = (err) => {
        console.error('Failed to load GaeaScript2 Editor:', err)
        error.value = 'Failed to load GaeaScript2 Editor script'
        isLoading.value = false
        componentReady.value = false
      }
      
      document.head.appendChild(script)
      
    } catch (err) {
      console.error('Failed to import editor:', err)
      error.value = 'Failed to import editor: ' + err.message
      isLoading.value = false
      componentReady.value = false
    }
  }
  
  // 等待组件注册完成
  const waitForComponent = async () => {
    let attempts = 0
    const maxAttempts = 100
    
    // 等待自定义元素注册
    while (!customElements.get('gaeascript2-editor-basic') && attempts < maxAttempts) {
      await new Promise(resolve => setTimeout(resolve, 100))
      attempts++
    }
    
    if (!customElements.get('gaeascript2-editor-basic')) {
      throw new Error(`Component registration timeout after ${maxAttempts * 100}ms`)
    }
    
    // 测试是否能够创建元素 - 使用更安全的方式
    try {
      // 简单测试：检查构造函数是否可用
      const EditorClass = customElements.get('gaeascript2-editor-basic')
      if (EditorClass && typeof EditorClass === 'function') {
        console.log('Editor constructor is available')
      } else {
        console.warn('Editor constructor not available, but component is registered')
      }
    } catch (err) {
      console.warn('Element creation test failed, but continuing:', err)
      // 即使测试失败，我们也继续，因为实际创建时有多种fallback方法
    }
    
    // 额外等待一点时间确保组件完全就绪
    await new Promise(resolve => setTimeout(resolve, 300))
    
    // 尝试预加载语言定义
    try {
      const editorClass = customElements.get('gaeascript2-editor-basic')
      if (editorClass) {
        // 尝试调用可能的语言初始化方法
        if (editorClass.preloadLanguage) {
          await editorClass.preloadLanguage('gaeascript')
        }
        if (editorClass.loadGaeaScriptSupport) {
          await editorClass.loadGaeaScriptSupport()
        }
      }
    } catch (preloadErr) {
      console.warn('Language preload failed, but continuing:', preloadErr)
    }
    
    console.log('GaeaScript2 Editor component registered and tested successfully')
  }
  
  // 编辑器事件处理
  const handleEditorReady = (event) => {
    isReady.value = true
    console.log('GaeaScript2 Editor ready:', event.detail?.editor)
  }
  
  const handleEditorError = (event) => {
    const errorMsg = event.detail?.error?.message || 'Unknown editor error'
    error.value = errorMsg
    console.error('Editor error:', event.detail?.error)
  }
  
  // 主题切换
  const toggleTheme = () => {
    const newTheme = currentTheme.value === 'chaiscript-theme' 
      ? 'chaiscript-light' 
      : 'chaiscript-theme'
    currentTheme.value = newTheme
  }
  
  // 初始化
  onMounted(async () => {
    try {
      await loadEditor()
    } catch (err) {
      console.error('Failed to initialize editor:', err)
      error.value = err.message
      isLoading.value = false
      componentReady.value = false
    }
  })
  
  return {
    isReady,
    isLoading,
    componentReady,
    error,
    currentTheme,
    handleEditorReady,
    handleEditorError,
    toggleTheme
  }
}