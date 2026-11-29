import { defineComponent, h, nextTick } from 'vue'
import { shallowMount } from '@vue/test-utils'
import { createStore } from 'vuex'
import { beforeEach, describe, expect, it, vi } from 'vitest'

const mocks = vi.hoisted(() => ({
  closeWebsocket: vi.fn(),
  cleanupRuntime: vi.fn(),
  route: {
    path: '/situationPage',
    query: {
      simulationSig: 'simulation-1',
      simulationStatus: 'Running'
    }
  },
  router: {
    replace: vi.fn(),
    push: vi.fn(),
    back: vi.fn()
  }
}))

vi.mock('vue-router', async (importOriginal) => ({
  ...await importOriginal(),
  useRoute: () => mocks.route,
  useRouter: () => mocks.router
}))

vi.mock('../../../assets/js/socket', () => ({
  closeWebsocket: mocks.closeWebsocket
}))

vi.mock('../../../utils/cesium', () => ({
  pauseSimulation: vi.fn(),
  findUserByToken: vi.fn(),
  updateUser: vi.fn(),
  resumeSimulation: vi.fn(),
  progressCtrlRest: vi.fn(),
  getPrgCtrl: vi.fn().mockResolvedValue({
    code: 200,
    data: JSON.stringify({ ctrlparam: '1' })
  }),
  startSimulation: vi.fn()
}))

vi.mock('../../../utils/agent89.js', () => ({
  getReviewPrgCtrl: vi.fn(),
  progressReviewCtrl: vi.fn()
}))

import TopControlBar from '../TopControlBar.vue'

const SocketRequestStub = defineComponent({
  name: 'SocketRequest',
  props: {
    socketUrl: String
  },
  setup (_, { expose }) {
    expose({ cleanUpAllDomainData: mocks.cleanupRuntime })
    return () => h('div')
  }
})

const createTestStore = () => createStore({
  state: {
    primitiveModel: new Map()
  },
  getters: {
    getUserPermission: () => '管理员',
    getSimulationServiceDown: () => false,
    getSimulationServiceDownMessage: () => '',
    getStepSizeTimeData: () => ({}),
    getShowStereoPerceptionDomain: () => false,
    getLineTypesShowList: () => [],
    getPrimitiveModel: state => state.primitiveModel,
    getReviewData: () => false,
    getCurrentRecordSig: () => ''
  },
  mutations: {
    SET_currentRecordSig: vi.fn()
  }
})

describe('TopControlBar runtime record updates', () => {
  beforeEach(() => {
    mocks.closeWebsocket.mockClear()
    mocks.cleanupRuntime.mockClear()
    window.wsUrl = 'localhost:7980/'
    window.tacviewAutoConnectEnabled = false
  })

  it('keeps the active runtime alive when container status is transiently empty', async () => {
    const wrapper = shallowMount(TopControlBar, {
      props: {
        currentModes: 'run',
        runningType: 'Running',
        recordIpList: []
      },
      global: {
        plugins: [createTestStore()],
        stubs: {
          RightToolBar: true,
          'a-popover': true,
          socketRequest: SocketRequestStub
        }
      }
    })

    await wrapper.setProps({
      recordIpList: [{
        recordSig: 'record-1',
        recordName: 'run-1',
        ports: [{
          name: 'gaeactor_hub_websocket_port',
          hostIP: '127.0.0.1',
          hostPort: 31769
        }]
      }]
    })
    await nextTick()

    mocks.closeWebsocket.mockClear()
    mocks.cleanupRuntime.mockClear()

    await wrapper.setProps({ recordIpList: [] })
    await nextTick()

    expect(mocks.closeWebsocket).not.toHaveBeenCalled()
    expect(mocks.cleanupRuntime).not.toHaveBeenCalled()
    expect(wrapper.findComponent(SocketRequestStub).exists()).toBe(true)

    wrapper.unmount()
  })

  it('lets the user opt in to Tacview recording from the run toolbar', async () => {
    const wrapper = shallowMount(TopControlBar, {
      props: {
        currentModes: 'run',
        runningType: 'Unstart',
        recordIpList: []
      },
      global: {
        plugins: [createTestStore()],
        stubs: {
          RightToolBar: true,
          'a-popover': true,
          socketRequest: SocketRequestStub
        }
      }
    })

    const toggle = wrapper.find('[data-testid="tacview-recording-toggle"]')
    expect(toggle.exists()).toBe(true)
    expect(toggle.element.checked).toBe(false)

    await toggle.setValue(true)
    expect(toggle.element.checked).toBe(true)

    wrapper.unmount()
  })
})
