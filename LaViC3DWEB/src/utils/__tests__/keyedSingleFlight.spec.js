import { describe, expect, it, vi } from 'vitest'
import { createKeyedSingleFlight, createLatestRevisionTracker } from '../keyedSingleFlight.js'

describe('createKeyedSingleFlight', () => {
  it('shares one in-flight promise for the same key', async () => {
    let resolveTask
    const task = vi.fn(() => new Promise(resolve => { resolveTask = resolve }))
    const singleFlight = createKeyedSingleFlight()
    const first = singleFlight.run('missile-1', task)
    const second = singleFlight.run('missile-1', task)
    expect(first).toBe(second)
    expect(task).toHaveBeenCalledTimes(1)
    resolveTask('created')
    await expect(first).resolves.toBe('created')
    expect(singleFlight.has('missile-1')).toBe(false)
  })

  it('runs different keys independently and releases failures for retry', async () => {
    const singleFlight = createKeyedSingleFlight()
    await expect(Promise.all([
      singleFlight.run('a', async () => 'A'),
      singleFlight.run('b', async () => 'B')
    ])).resolves.toEqual(['A', 'B'])
    await expect(singleFlight.run('retry', async () => { throw new Error('failed') })).rejects.toThrow('failed')
    await expect(singleFlight.run('retry', async () => 'ok')).resolves.toBe('ok')
  })

  it('does not let an old cleared promise remove a newer task', async () => {
    const singleFlight = createKeyedSingleFlight()
    let resolveOld
    let resolveNew
    const oldTask = singleFlight.run('missile-1', () => new Promise(resolve => { resolveOld = resolve }))
    singleFlight.clear()
    const newTask = singleFlight.run('missile-1', () => new Promise(resolve => { resolveNew = resolve }))
    resolveOld('old')
    await oldTask
    expect(singleFlight.has('missile-1')).toBe(true)
    resolveNew('new')
    await newTask
    expect(singleFlight.has('missile-1')).toBe(false)
  })
})

describe('createLatestRevisionTracker', () => {
  it('marks only the newest revision for each key as current and clears revisions', () => {
    const tracker = createLatestRevisionTracker()
    const first = tracker.next('missile-1')
    const second = tracker.next('missile-1')
    expect(tracker.isLatest('missile-1', first)).toBe(false)
    expect(tracker.isLatest('missile-1', second)).toBe(true)
    tracker.clear()
    expect(tracker.isLatest('missile-1', second)).toBe(false)
  })
})
