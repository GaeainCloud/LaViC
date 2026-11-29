/**
 * 页面缓存工具 - 使用 Vuex 实现页面状态缓存
 * 
 * 功能：
 * 1. 缓存页面的筛选条件
 * 2. 缓存页面的分页状态  
 * 3. 缓存表格数据
 * 4. 支持设置缓存过期时间
 * 
 * 使用方法：
 * 1. 在组件中导入: import { usePageCache } from '@/composables/usePageCache.js'
 * 2. 在组件中使用: const { savePageState, restorePageState, clearPageCache } = usePageCache()
 * 
 * 示例：
 * // 保存页面状态
 * savePageState('scenarioTable', {
 *   filterValue: { createdBy: '123', status: 'active' },
 *   pageNum: 2,
 *   pageSize: 20,
 *   tableData: [...data]
 * })
 * 
 * // 恢复页面状态  
 * const cachedState = restorePageState('scenarioTable', 300000) // 5分钟缓存
 * 
 * // 清除页面缓存
 * clearPageCache('scenarioTable')
 */

import { useStore } from 'vuex'

export function usePageCache() {
  const store = useStore()

  /**
   * 保存页面状态到 Vuex
   * @param {string} pageName - 页面名称，如 'scenarioTable'
   * @param {object} state - 要保存的状态对象
   */
  const savePageState = (pageName, state) => {
    const mutationName = `SET_${pageName}Cache`
    if (store._mutations[mutationName]) {
      store.commit(mutationName, {
        ...state,
        lastUpdateTime: Date.now()
      })
      console.log(`💾 已保存 ${pageName} 页面状态到缓存`, state)
    } else {
      console.warn(`⚠️ 未找到 ${mutationName} mutation，请确保在 Vuex store 中定义`)
    }
  }

  /**
   * 从 Vuex 恢复页面状态
   * @param {string} pageName - 页面名称，如 'scenarioTable'
   * @param {number} maxAge - 缓存最大有效期（毫秒），默认5分钟
   * @returns {object|null} 缓存的状态对象或 null
   */
  const restorePageState = (pageName, maxAge = 300000) => {
    const getterName = `get${pageName.charAt(0).toUpperCase() + pageName.slice(1)}Cache`
    
    if (store.getters[getterName]) {
      const cachedData = store.getters[getterName]
      const cacheAge = cachedData.lastUpdateTime ? Date.now() - cachedData.lastUpdateTime : Infinity
      
      if (cachedData.lastUpdateTime && cacheAge < maxAge) {
        console.log(`🔄 从缓存恢复 ${pageName} 页面状态`, {
          cacheAge: Math.round(cacheAge / 1000) + 's',
          maxAge: Math.round(maxAge / 1000) + 's'
        })
        return cachedData
      } else {
        console.log(`⏰ ${pageName} 页面缓存已过期或不存在`, {
          cacheAge: Math.round(cacheAge / 1000) + 's',
          maxAge: Math.round(maxAge / 1000) + 's'
        })
        return null
      }
    } else {
      console.warn(`⚠️ 未找到 ${getterName} getter，请确保在 Vuex store 中定义`)
      return null
    }
  }

  /**
   * 清除指定页面的缓存
   * @param {string} pageName - 页面名称，如 'scenarioTable'
   */
  const clearPageCache = (pageName) => {
    const mutationName = `CLEAR_${pageName}Cache`
    if (store._mutations[mutationName]) {
      store.commit(mutationName)
      console.log(`🗑️ 已清除 ${pageName} 页面缓存`)
    } else {
      console.warn(`⚠️ 未找到 ${mutationName} mutation，请确保在 Vuex store 中定义`)
    }
  }

  /**
   * 更新页面筛选条件
   * @param {string} pageName - 页面名称
   * @param {object} filterData - 筛选数据
   */
  const updatePageFilter = (pageName, filterData) => {
    const mutationName = `UPDATE_${pageName}Filter`
    if (store._mutations[mutationName]) {
      store.commit(mutationName, filterData)
      console.log(`🔍 已更新 ${pageName} 筛选条件`, filterData)
    }
  }

  /**
   * 更新页面分页信息
   * @param {string} pageName - 页面名称
   * @param {object} paginationData - 分页数据
   */
  const updatePagePagination = (pageName, paginationData) => {
    const mutationName = `UPDATE_${pageName}Pagination`
    if (store._mutations[mutationName]) {
      store.commit(mutationName, paginationData)
      console.log(`📄 已更新 ${pageName} 分页信息`, paginationData)
    }
  }

  /**
   * 检查缓存是否有效
   * @param {string} pageName - 页面名称
   * @param {number} maxAge - 最大有效期
   * @returns {boolean} 缓存是否有效
   */
  const isCacheValid = (pageName, maxAge = 300000) => {
    const cachedData = restorePageState(pageName, maxAge)
    return cachedData !== null && cachedData.tableData && cachedData.tableData.length > 0
  }

  return {
    savePageState,
    restorePageState,
    clearPageCache,
    updatePageFilter,
    updatePagePagination,
    isCacheValid
  }
}

export default usePageCache
