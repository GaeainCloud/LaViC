import { describe, expect, it } from 'vitest'

import {
  RUNTIME_WORKER_TASK_COMPLETE,
  isRuntimeWorkerTaskComplete
} from '../runtimeWorkerProtocol.js'

describe('runtimeWorkerProtocol', () => {
  it('releases a worker only for an explicit task completion message', () => {
    expect(isRuntimeWorkerTaskComplete({ type: RUNTIME_WORKER_TASK_COMPLETE })).toBe(true)
    expect(isRuntimeWorkerTaskComplete({ type: 'heartbeat' })).toBe(false)
    expect(isRuntimeWorkerTaskComplete({ type: 'agentPosition' })).toBe(false)
    expect(isRuntimeWorkerTaskComplete(null)).toBe(false)
  })
})
