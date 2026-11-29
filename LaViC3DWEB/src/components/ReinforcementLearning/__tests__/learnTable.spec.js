import { mount } from '@vue/test-utils'
import { describe, it, expect, vi, beforeEach } from 'vitest'
import learnTable from '../learnTable.vue'
import { createRouter, createWebHistory } from 'vue-router'

// 模拟工具函数
vi.mock('@/utils/cesium', () => ({
  getAllRlConfig: vi.fn(),
  getRlConfigCount: vi.fn(),
  getAllSysOfSysStep: vi.fn(),
  findUserByTenant: vi.fn(),
  saveRlConfig: vi.fn(),
  deleteRlConfig: vi.fn()
}))

import { getAllRlConfig, getRlConfigCount, getAllSysOfSysStep, findUserByTenant, saveRlConfig, deleteRlConfig } from '@/utils/cesium'

describe('learnTable.vue', () => {
  let router

  beforeEach(() => {
    router = createRouter({
      history: createWebHistory(),
      routes: [{ path: '/learnDetails', name: 'learnDetails', component: { template: '<div></div>' } }]
    })

    getAllRlConfig.mockResolvedValue({
      code: 200,
      data: {
        content: [
          { 
             rlConfigSig: 'config1', 
             rlConfigName: 'Config 1', 
             status: 1, 
             simulationSig: 'sim1',
             dimension: 10,
             actionSpace: [],
             estimatedTime: 3600
          }
        ],
        totalElements: 1
      }
    })
    
    getRlConfigCount.mockResolvedValue({
      code: 200,
      data: { training: 1, completed: 2, pending: 3 }
    })
    
    getAllSysOfSysStep.mockResolvedValue({
        code: 200,
        data: {
            content: []
        }
    })

    findUserByTenant.mockResolvedValue({
      code: 200,
      data: []
    })
  })

  it('renders stats correctly', async () => {
    const wrapper = mount(learnTable, {
      global: { plugins: [router] }
    })
    
    await new Promise(resolve => setTimeout(resolve, 0))
    await wrapper.vm.$nextTick()
    
    expect(getRlConfigCount).toHaveBeenCalled()
    expect(wrapper.text()).toContain('总配置数')
    expect(wrapper.text()).toContain('训练中')
  })

  it('renders config list', async () => {
    const wrapper = mount(learnTable, {
      global: { plugins: [router] }
    })
    
    await new Promise(resolve => setTimeout(resolve, 0))
    await wrapper.vm.$nextTick()
    
    expect(getAllRlConfig).toHaveBeenCalled()
    expect(wrapper.text()).toContain('Config 1')
  })

  it('opens create modal', async () => {
    const wrapper = mount(learnTable, {
      global: { plugins: [router] }
    })
    
    const createBtn = wrapper.findAll('button').find(b => b.text().includes('新建配置'))
    expect(createBtn).toBeDefined()
    
    await createBtn.trigger('click')
    
    expect(wrapper.vm.showCreateModal).toBe(true)
    expect(wrapper.text()).toContain('创建新配置')
  })
})
