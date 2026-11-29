import { mount } from '@vue/test-utils'
import { describe, it, expect, vi, beforeEach } from 'vitest'
import AddVariableModal from '../AddVariableModal.vue'
import { createStore } from 'vuex'

// 模拟工具函数
vi.mock('@/utils/cesium', () => ({
  getInstanceBySId: vi.fn(),
  getAllCamp: vi.fn(),
  getAllProtoField: vi.fn(),
  getActionById: vi.fn()
}))

import { getInstanceBySId, getAllCamp, getAllProtoField, getActionById } from '@/utils/cesium'

describe('AddVariableModal.vue', () => {
  let store
  
  beforeEach(() => {
    store = createStore({
      getters: {
        getUserCheckCampSig: () => ({ campSig: 'camp1' }),
        getAllCampList: () => new Map()
      }
    })
    
    getInstanceBySId.mockResolvedValue({
      code: 200,
      data: [
        { id: 'agent1', name: 'Agent 1', agentCamp: 'camp1' }
      ]
    })
    
    getAllCamp.mockResolvedValue({
      code: 200,
      data: [
        { campSig: 'camp1', campName: 'Blue Team', campColor: '#0000FF' }
      ]
    })
  })

  it('renders correctly when visible', async () => {
    const wrapper = mount(AddVariableModal, {
      props: { visible: true, type: 'observation', simulationSig: 'sim1' },
      global: {
        plugins: [store]
      }
    })
    
    expect(wrapper.find('.fixed').exists()).toBe(true)
    expect(wrapper.text()).toContain('添加观测变量')
  })

  it('does not render when not visible', async () => {
    const wrapper = mount(AddVariableModal, {
      props: { visible: false, type: 'observation', simulationSig: 'sim1' },
      global: {
        plugins: [store]
      }
    })
    
    expect(wrapper.find('.fixed').exists()).toBe(false)
  })

  it('fetches instance tree on mount if simulationSig provided', async () => {
    const wrapper = mount(AddVariableModal, {
      props: { visible: true, type: 'observation', simulationSig: 'sim1' },
      global: { plugins: [store] }
    })
    
    // 等待异步操作
    await new Promise(resolve => setTimeout(resolve, 0))
    
    expect(getInstanceBySId).toHaveBeenCalledWith({ key: 'sim1', campSig: 'camp1' })
  })

  it('fetches variables when an instance is selected', async () => {
    getAllProtoField.mockResolvedValue({
      code: 200,
      data: {
        content: [{ field: 'velocity', fieldType: 'float', desc: 'Speed' }],
        totalElements: 1
      }
    })

    const wrapper = mount(AddVariableModal, {
      props: { visible: true, type: 'observation', simulationSig: 'sim1' },
      global: { plugins: [store] }
    })
    
    // 直接调用方法模拟树选择，避免 Stub 事件触发的问题
    await wrapper.vm.onTreeSelect(['agent1'], { 
        selected: true, 
        node: { dataRef: { id: 'agent1', name: 'Agent 1', isCamp: false, agentType: 'Plane' } } 
    })

    await new Promise(resolve => setTimeout(resolve, 0))
    await wrapper.vm.$nextTick()
    
    expect(getAllProtoField).toHaveBeenCalled()
    // 检查列表是否更新（由于在 stub 中难以看到 v-for，直接检查 vm 状态）
    expect(wrapper.vm.availableItems).toHaveLength(1)
    expect(wrapper.vm.availableItems[0].name).toBe('velocity')
  })

  it('prefills observation custom script with template', async () => {
    const wrapper = mount(AddVariableModal, {
      props: { visible: true, type: 'observation', simulationSig: 'sim1' },
      global: { plugins: [store] }
    })

    await wrapper.vm.onTreeSelect(['agent1'], {
      selected: true,
      node: { dataRef: { id: 'agent1', name: 'Agent 1', isCamp: false, agentType: 'Plane' } }
    })

    wrapper.vm.selectedProto = '__custom__'
    wrapper.vm.handleProtoChange()
    await wrapper.vm.$nextTick()

    expect(wrapper.vm.customScriptCode).toContain('观测脚本模板')
  })

  it('keeps same-named observation variables from different protos selected independently', async () => {
    const wrapper = mount(AddVariableModal, {
      props: { visible: true, type: 'observation', simulationSig: 'sim1' },
      global: { plugins: [store] }
    })

    wrapper.vm.selectedInstance = { id: 'agent1', name: 'Agent 1', agentType: 'Plane' }

    wrapper.vm.selectedProto = 'ProcessTransInfo.proto'
    wrapper.vm.toggleSelection({ name: 'status', type: 'float', desc: 'from process proto' })

    wrapper.vm.selectedProto = 'DebugInfo.proto'
    wrapper.vm.toggleSelection({ name: 'status', type: 'float', desc: 'from debug proto' })

    expect(wrapper.vm.selectedVariables).toHaveLength(2)
    expect(wrapper.vm.selectedVariables.map(item => item.proto)).toEqual([
      'ProcessTransInfo.proto',
      'DebugInfo.proto'
    ])

    wrapper.vm.selectedProto = 'ProcessTransInfo.proto'
    wrapper.vm.toggleSelection({ name: 'status', type: 'float', desc: 'from process proto' })

    expect(wrapper.vm.selectedVariables).toHaveLength(1)
    expect(wrapper.vm.selectedVariables[0].proto).toBe('DebugInfo.proto')
  })
})
