import { mount, flushPromises } from '@vue/test-utils'
import { describe, it, expect, vi, beforeEach, afterEach } from 'vitest'
import learnDetails from '../learnDetails.vue'
import { createStore } from 'vuex'
import { createRouter, createWebHistory } from 'vue-router'

// 模拟工具函数和 socket
vi.mock('@/utils/cesium', () => ({
  getAllRlConfig: vi.fn(),
  getRlConfigById: vi.fn(),
  updateRlConfig: vi.fn(),
  runRlConfig: vi.fn(),
  stopRlConfig: vi.fn(),
  getInstanceBySId: vi.fn(),
  uploadObject: vi.fn()
}))

vi.mock('@/assets/js/socket', () => ({
  connectWebsocket: vi.fn(),
  closeWebsocket: vi.fn()
}))

import { getAllRlConfig, getRlConfigById, runRlConfig, stopRlConfig, getInstanceBySId, updateRlConfig, uploadObject } from '@/utils/cesium'
import { connectWebsocket,closeWebsocket } from '@/assets/js/socket'

describe('learnDetails.vue', () => {
  let store
  let router

  beforeEach(async () => {
    store = createStore({
      getters: {
        getUserCheckCampSig: () => ({ campSig: 'camp1' }),
        token: () => 'mock-token'
      }
    })
    
    router = createRouter({
      history: createWebHistory(),
      routes: [{ path: '/learnDetails', name: 'learnDetails', component: { template: '<div></div>'} }]
    })
    
    // 设置初始路由参数并等待
    await router.push('/learnDetails?rlConfigSig=config1')
    await router.isReady()

    getRlConfigById.mockImplementation(async ({ configSig }) => {
      if (configSig === 'config2') {
        return {
          code: 200,
          data: {
            rlConfigSig: 'config2',
            rlConfigName: 'Existing Config',
            model_url: '/models/existing.zip',
            status: 0,
            simulationSig: 'sim2',
            observationSpace: [],
            actionSpace: []
          }
        }
      }
      return {
        code: 200,
        data: {
          rlConfigSig: 'config1',
          rlConfigName: 'Test Config',
          status: 0,
          simulationSig: 'sim1',
          observationSpace: [],
          actionSpace: []
        }
      }
    })

    getAllRlConfig.mockResolvedValue({
      code: 200,
      data: {
        content: [
          { rlConfigSig: 'config1', rlConfigName: 'Current Config' },
          { rlConfigSig: 'config2', rlConfigName: 'Existing Config' }
        ]
      }
    })

    uploadObject.mockResolvedValue({
      code: 200,
      data: '/models/uploaded.zip'
    })

    getInstanceBySId.mockResolvedValue({
      code: 200,
      data: [
        { id: 'agent1', name: 'Agent 1', agentCamp: 'camp1' }
      ]
    })
  })
  
  afterEach(() => {
    vi.clearAllMocks()
  })

  it('fetches details on mount', async () => {
    const wrapper = mount(learnDetails, {
      global: { plugins: [store, router] }
    })
    
    await flushPromises()
    expect(getRlConfigById).toHaveBeenCalledWith({ configSig: 'config1' })
    // 检查名称输入框是否有值
    expect(wrapper.vm.configName).toBe('Test Config')
  })

  it('starts training', async () => {
    runRlConfig.mockResolvedValue({ code: 200 })
    
    const wrapper = mount(learnDetails, {
      global: { plugins: [store, router] }
    })
    await flushPromises()
    
    const startBtn = wrapper.findAll('button').find(b => b.text().includes('训练'))
    // 如果正在加载，开始按钮可能会被禁用，确保没有被禁用
    expect(startBtn.attributes('disabled')).toBeUndefined()
    
    await startBtn.trigger('click')
    
    expect(runRlConfig).toHaveBeenCalledWith({ configSig: 'config1' })
    await flushPromises()
    expect(connectWebsocket).toHaveBeenCalled()
  })

  it('stops training', async () => {
    getRlConfigById.mockResolvedValue({
      code: 200,
      data: {
        rlConfigSig: 'config1',
        rlConfigName: 'Test Config',
        status: 1, // Training
        simulationSig: 'sim1'
      }
    })
    stopRlConfig.mockResolvedValue({ code: 200 })
    
    const wrapper = mount(learnDetails, {
      global: { plugins: [store, router] }
    })
    await flushPromises()

    wrapper.vm.progress = 50
    wrapper.vm.elapsedTimeText = '00时01分02秒'
    
    const stopBtn = wrapper.findAll('button').find(b => b.text().includes('停止'))
    await stopBtn.trigger('click')
    await flushPromises()
    
    expect(stopRlConfig).toHaveBeenCalledWith({ configSig: 'config1' })
    expect(wrapper.vm.progress).toBe(0)
    expect(wrapper.vm.elapsedTimeText).toBe('00时00分00秒')
  })
  
  it('switches tabs', async () => {
      const wrapper = mount(learnDetails, {
        global: { plugins: [store, router] }
      })
      await flushPromises()
      
      const logTab = wrapper.findAll('.daisy-tab').find(t => t.text().includes('日志'))
      await logTab.trigger('click')
      
      expect(wrapper.vm.activeTab).toBe('log')
  })

  it('saveConfig preserves axnVarsRaw even if vardefs exist', async () => {
    updateRlConfig.mockResolvedValue({ code: 200 })

    const wrapper = mount(learnDetails, {
      global: { plugins: [store, router] }
    })
    await flushPromises()

    wrapper.vm.actions = [
      {
        enabled: true,
        agentId: 'agent1',
        axnKeyword: 'move',
        afterScript: [],
        axnVarsRaw: '{"speed":2}',
        vardefs: [{ varKeyword: 'speed', varType: 'Number', varDefault: [1] }]
      }
    ]

    await wrapper.vm.saveConfig()
    expect(updateRlConfig).toHaveBeenCalled()
    const payload = updateRlConfig.mock.calls[0][0]
    expect(payload.actionSpace[0].parameters[0].axnVars).toEqual(['{"speed":2}'])
  })

  it('saveConfig does not write axnVars as [\"{}\"] when empty', async () => {
    updateRlConfig.mockResolvedValue({ code: 200 })

    const wrapper = mount(learnDetails, {
      global: { plugins: [store, router] }
    })
    await flushPromises()

    wrapper.vm.actions = [
      {
        enabled: true,
        agentId: 'agent1',
        axnKeyword: 'noop',
        afterScript: [],
        axnVarsRaw: '{}',
        vardefs: []
      }
    ]

    await wrapper.vm.saveConfig()
    const payload = updateRlConfig.mock.calls[0][0]
    expect(payload.actionSpace[0].parameters[0].axnVars).toEqual([])
  })

  it('saveConfig sends resumeModelPath only as the current path', async () => {
    updateRlConfig.mockResolvedValue({ code: 200 })

    const wrapper = mount(learnDetails, {
      global: { plugins: [store, router] }
    })
    await flushPromises()

    wrapper.vm.resumeModelPath = '/models/resume.zip'

    await wrapper.vm.saveConfig()
    const payload = updateRlConfig.mock.calls[0][0]
    expect(payload.resumeModelPath).toBe('/models/resume.zip')
  })

  it('handleWsMessage resets status when stop=true', async () => {
    const wrapper = mount(learnDetails, {
      global: { plugins: [store, router] }
    })
    await flushPromises()

    wrapper.vm.trainingStatus = 1
    wrapper.vm.progress = 50
    wrapper.vm.elapsedTimeText = '00时01分02秒'

    wrapper.vm.handleWsMessage({ stop: true, logs: ['end'] })
    await flushPromises()

    expect(wrapper.vm.trainingStatus).toBe(0)
    expect(wrapper.vm.progress).toBe(0)
    expect(wrapper.vm.elapsedTimeText).toBe('00时00分00秒')
    expect(closeWebsocket).toHaveBeenCalled()
  })

  it('new preprocess script is prefilled with template', async () => {
    const wrapper = mount(learnDetails, {
      global: { plugins: [store, router] }
    })
    await flushPromises()

    wrapper.vm.newScriptName = 'pp1'
    wrapper.vm.handleAddPreprocess()
    await flushPromises()

    expect(wrapper.vm.dataPreprocess.scripts.length).toBe(1)
    const scriptText = Array.isArray(wrapper.vm.dataPreprocess.scripts[0].script)
      ? wrapper.vm.dataPreprocess.scripts[0].script.join('\n')
      : String(wrapper.vm.dataPreprocess.scripts[0].script || '')
    expect(scriptText).toContain('数据预处理脚本模板')
    expect(wrapper.vm.codeSubTab).toBe('preprocess')
    expect(wrapper.vm.codeContent).toContain('数据预处理脚本模板')
  })

  it('reward editor shows default template when empty', async () => {
    const wrapper = mount(learnDetails, {
      global: { plugins: [store, router] }
    })
    await flushPromises()

    wrapper.vm.codeMap.reward = ''
    wrapper.vm.switchCodeType('reward')
    await flushPromises()

    expect(wrapper.vm.codeSubTab).toBe('reward')
    expect(wrapper.vm.codeContent).toContain('custom_reward_function')
  })

  it('action afterScript editor shows default template when empty', async () => {
    const wrapper = mount(learnDetails, {
      global: { plugins: [store, router] }
    })
    await flushPromises()

    wrapper.vm.actions = [
      { enabled: true, name: 'a1', agentId: 'agent1', axnKeyword: 'move', afterScript: [] }
    ]

    wrapper.vm.editActionAfterScript(0)
    await flushPromises()

    expect(wrapper.vm.codeSubTab).toBe('actionAfterScript')
    expect(wrapper.vm.codeContent).toContain('动作映射模板')
  })

  it('getDetails tolerates empty axnVars without console error', async () => {
    const spy = vi.spyOn(console, 'error').mockImplementation(() => {})
    getRlConfigById.mockResolvedValue({
      code: 200,
      data: {
        rlConfigSig: 'config1',
        rlConfigName: 'Test Config',
        status: 0,
        simulationSig: 'sim1',
        observationSpace: [],
        actionSpace: [
          {
            agentId: 'agent1',
            afterScript: [],
            parameters: [
              { axnKeyword: 'move', axnVars: [''] }
            ]
          }
        ]
      }
    })

    const wrapper = mount(learnDetails, {
      global: { plugins: [store, router] }
    })
    await flushPromises()

    expect(wrapper.vm.actions.length).toBe(1)
    expect(wrapper.vm.actions[0].axnVarsRaw).toBe('')
    expect(wrapper.vm.actions[0].axnVarsObj).toBe(null)
    expect(spy).not.toHaveBeenCalled()
    spy.mockRestore()
  })

  it('loads resumeModelPath in echo-only mode and resets selection mode when cleared', async () => {
    getRlConfigById.mockImplementation(async ({ configSig }) => {
      if (configSig === 'config1') {
        return {
          code: 200,
          data: {
            rlConfigSig: 'config1',
            rlConfigName: 'Test Config',
            resumeModelPath: '/models/echo.zip',
            status: 0,
            simulationSig: 'sim1',
            observationSpace: [],
            actionSpace: []
          }
        }
      }
      return {
        code: 200,
        data: {
          rlConfigSig: configSig,
          rlConfigName: 'Other Config',
          status: 0,
          simulationSig: 'sim1',
          observationSpace: [],
          actionSpace: []
        }
      }
    })

    const wrapper = mount(learnDetails, {
      global: { plugins: [store, router] }
    })
    await flushPromises()

    expect(wrapper.vm.resumeModelPath).toBe('/models/echo.zip')
    expect(wrapper.vm.resumeModelEchoOnly).toBe(true)

    wrapper.vm.resumeModelPath = ''
    await flushPromises()

    expect(wrapper.vm.resumeModelEchoOnly).toBe(false)
    expect(wrapper.vm.resumeModelSourceType).toBe('existing')
    expect(wrapper.vm.resumeModelConfigSig).toBe('')
  })

  it('fills resumeModelPath from an existing config selection', async () => {
    const wrapper = mount(learnDetails, {
      global: { plugins: [store, router] }
    })
    await flushPromises()

    expect(wrapper.vm.resumeModelConfigOptions.some(item => item.value === 'config1')).toBe(true)
    await wrapper.vm.handleResumeModelConfigChange('config2')
    await flushPromises()

    expect(getRlConfigById).toHaveBeenCalledWith({ configSig: 'config2' })
    expect(wrapper.vm.resumeModelPath).toBe('/models/existing.zip')
  })

  it('keeps upload mode after switching from existing config with a populated path', async () => {
    const wrapper = mount(learnDetails, {
      global: { plugins: [store, router] }
    })
    await flushPromises()

    await wrapper.vm.handleResumeModelConfigChange('config2')
    await flushPromises()
    expect(wrapper.vm.resumeModelPath).toBe('/models/existing.zip')

    wrapper.vm.handleResumeModelSourceTypeChange('upload')
    await flushPromises()

    expect(wrapper.vm.resumeModelSourceType).toBe('upload')
    expect(wrapper.vm.resumeModelPath).toBe('')
  })
})
