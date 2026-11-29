import { config } from '@vue/test-utils'
import { vi } from 'vitest'

// Mock matchMedia
Object.defineProperty(window, 'matchMedia', {
  writable: true,
  value: vi.fn().mockImplementation(query => ({
    matches: false,
    media: query,
    onchange: null,
    addListener: vi.fn(), // deprecated
    removeListener: vi.fn(), // deprecated
    addEventListener: vi.fn(),
    removeEventListener: vi.fn(),
    dispatchEvent: vi.fn(),
  })),
})

// Mock ResizeObserver
global.ResizeObserver = class ResizeObserver {
  observe() {}
  unobserve() {}
  disconnect() {}
}

// Mock window.URL.createObjectURL
if (typeof window.URL.createObjectURL === 'undefined') {
  Object.defineProperty(window.URL, 'createObjectURL', { value: vi.fn() })
}

// Mock window.wsUrl
window.wsUrl = 'localhost:8080/'

// Global mocks for components
config.global.stubs = {
  'a-tree': true,
  'a-select': true,
  'a-select-option': true,
  'a-upload': true,
  'plus-outlined': true,
  'a-style-provider': true,
  'a-empty': true,
  'GaeaScript2Editor': true,
  'DataPagination': true,
  'font-awesome-icon': true
}

// Mock echarts
vi.mock('echarts', () => ({
  init: vi.fn(() => ({
    setOption: vi.fn(),
    resize: vi.fn(),
    dispose: vi.fn(),
    getOption: vi.fn(() => ({
        series: [{ data: [] }],
        xAxis: [{ data: [] }]
    }))
  }))
}))

// Mock ant-design-vue message
vi.mock('ant-design-vue', async () => {
    const actual = await vi.importActual('ant-design-vue');
    return {
        ...actual,
        message: {
            success: vi.fn(),
            error: vi.fn(),
            warning: vi.fn(),
            info: vi.fn(),
            loading: vi.fn()
        },
        Modal: {
            confirm: vi.fn()
        }
    };
});
