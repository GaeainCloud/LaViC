import { beforeEach, describe, expect, it, vi } from 'vitest'
import {
  classifyRuntimeEntityPositionFrame,
  isRuntimeEntityZeroHexFrame,
  normalizeRuntimePosition,
  resetRuntimePositionWarnings,
  warnInvalidRuntimePositionOnce
} from '../runtimePositionGuard.js'

describe('runtime position guard', () => {
  beforeEach(() => resetRuntimePositionWarnings())

  it('normalizes numeric strings and preserves both consumer result shapes', () => {
    const result = normalizeRuntimePosition({
      uildsrc: 101,
      PARAM_longitude: '120.25',
      PARAM_latitude: '31.5',
      PARAM_amsl: 'invalid'
    })
    expect(result).toMatchObject({
      valid: true,
      reason: null,
      longitude: 120.25,
      latitude: 31.5,
      altitude: 0,
      position: { uildsrc: 101, PARAM_longitude: 120.25, PARAM_latitude: 31.5, PARAM_amsl: 0 }
    })
  })

  it('rejects non-finite and unresolved horizontal coordinates', () => {
    expect(normalizeRuntimePosition({ PARAM_longitude: Number.NaN, PARAM_latitude: 31 }))
      .toMatchObject({ valid: false, reason: 'non-finite-coordinate' })
    for (const attached of [0, 1]) {
      expect(normalizeRuntimePosition({
        PARAM_longitude: 0.00000001,
        PARAM_latitude: -0.00000001,
        PARAM_attached: attached
      })).toMatchObject({ valid: false, reason: 'unresolved-origin' })
    }
    expect(normalizeRuntimePosition({ PARAM_longitude: 0, PARAM_latitude: 30 }).valid).toBe(true)
  })

  it('warns only once per agent until warnings are reset', () => {
    const warn = vi.fn()
    const position = { uildsrc: 'missile-1' }
    const invalid = { valid: false, reason: 'unresolved-origin' }
    expect(warnInvalidRuntimePositionOnce(position, invalid, warn)).toBe(true)
    expect(warnInvalidRuntimePositionOnce(position, invalid, warn)).toBe(false)
    resetRuntimePositionWarnings()
    expect(warnInvalidRuntimePositionOnce(position, invalid, warn)).toBe(true)
    expect(warn).toHaveBeenCalledTimes(2)
  })

  it.each([0, '0', 0n])('recognizes an ambiguous zero-H3 position frame %s', (hexIndex) => {
    expect(isRuntimeEntityZeroHexFrame({ PARAM_pos_hexidx: hexIndex })).toBe(true)
  })

  it('distinguishes startup zero-H3 placeholders from clear frames after a resolved position', () => {
    const valid = {
      PARAM_pos_hexidx: '8a2a1072895ffff',
      PARAM_longitude: 121.185,
      PARAM_latitude: 25
    }
    expect(classifyRuntimeEntityPositionFrame({
      PARAM_pos_hexidx: '0',
      PARAM_longitude: 0,
      PARAM_latitude: 0
    })).toBe('await-lifecycle')
    expect(classifyRuntimeEntityPositionFrame({
      PARAM_pos_hexidx: '0',
      PARAM_longitude: 121.185,
      PARAM_latitude: 25
    }, { wasResolved: true, incomingSequence: 11, lastSequence: 10 })).toBe('remove')
    expect(classifyRuntimeEntityPositionFrame(valid, { authoritativeRemoved: true })).toBe('blocked')
    expect(classifyRuntimeEntityPositionFrame(valid, { incomingSequence: 9, lastSequence: 10 })).toBe('stale')
    expect(classifyRuntimeEntityPositionFrame(valid, { incomingSequence: 11, lastSequence: 10 })).toBe('position')
  })

  it('does not let an out-of-order zero-H3 frame remove a resolved instance', () => {
    expect(classifyRuntimeEntityPositionFrame({
      PARAM_pos_hexidx: 0,
      PARAM_longitude: 121.185,
      PARAM_latitude: 25
    }, { wasResolved: true, incomingSequence: 9, lastSequence: 10 })).toBe('stale')
  })
})
