import { ref, computed, nextTick, watch } from 'vue';
import { OODA_MODE, DRAWER_TITLE_MAP } from '../constants/agentConfig.js';

export function useAgentForm() {
  // 核心模式状态（兼容数字与字符串 'multiple'）
  const isOODAofAxns = ref(OODA_MODE.NONE);
  
  // 辅助 UI 状态
  const isCheckDomain = ref(false);
  const isAddAgent = ref(false);
  // 可以在这里管理 configTitle，也可以保留 ref 模式以兼容旧逻辑，但推荐 computed
  const configTitle = ref('Agent配置');

  // 计算属性：抽屉是否可见
  const isMainDrawerVisible = computed(() => {
    const mode = isOODAofAxns.value;
    // 排除不需要显示抽屉的模式
    const hiddenModes = [
      OODA_MODE.NONE,
      OODA_MODE.COGNITIVE,
      OODA_MODE.VARDEFS,
      OODA_MODE.OODA,
      OODA_MODE.SPACE_TIME,
      OODA_MODE.ACTION,
      OODA_MODE.DOCTRINE,
      OODA_MODE.BEHAVIOR_TREE,
      OODA_MODE.DYNAMICS_COMMON,
      OODA_MODE.DYNAMICS
    ];
    return !hiddenModes.includes(mode);
  });

  // 监听模式变化，设置标题和基础状态
  // 注意：这里只处理通用的 UI 状态重置。特定领域的副作用（如地图加载）建议在组件中监听 isOODAofAxns 处理
  watch(isOODAofAxns, (newOODA) => {
    // 1. 设置标题
    if (newOODA === 'multiple') {
      configTitle.value = '';
    } else {
      configTitle.value = DRAWER_TITLE_MAP[newOODA] || 'Agent配置';
    }

    // 2. 设置通用显隐状态
    if (newOODA === OODA_MODE.ACTION || 
        newOODA === OODA_MODE.OODA || 
        newOODA === OODA_MODE.AGENT || 
        newOODA === OODA_MODE.FLDMD_SET || 
        newOODA === OODA_MODE.WAYPOINTS || 
        newOODA === OODA_MODE.VARDEFS || 
        newOODA === OODA_MODE.POI || 
        newOODA === OODA_MODE.DYNAMICS_COMMON || 
        newOODA === OODA_MODE.SUBAGENT || 
        newOODA === OODA_MODE.SUBAGENT_OFFSET || 
        newOODA === OODA_MODE.BEHAVIOR_TREE || 
        newOODA === OODA_MODE.DOCTRINE || 
        newOODA === OODA_MODE.PROTOCOL || 
        newOODA === OODA_MODE.COGNITIVE) {
       isAddAgent.value = false;
       isCheckDomain.value = false;
    }
    
    if (newOODA === OODA_MODE.DOMAIN) {
      isCheckDomain.value = true;
      // ppgtFocus() 等副作用需在外部处理
    } else if (newOODA === 'multiple') {
      isCheckDomain.value = false;
    }
  });

  return {
    isOODAofAxns,
    isCheckDomain,
    isAddAgent,
    configTitle,
    isMainDrawerVisible,
    OODA_MODE // 导出供组件使用
  };
}
