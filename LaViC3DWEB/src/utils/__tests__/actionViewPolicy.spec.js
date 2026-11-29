import { describe, expect, it } from 'vitest'
import { isLaunchAction, shouldAutoTrackAction } from '../actionViewPolicy.js'

describe('isLaunchAction', () => {
  it('recognizes known, localized, and conventional launch actions', () => {
    expect(isLaunchAction({ axnKeyword: 'wTWpSCUl' })).toBe(true)
    expect(isLaunchAction({ axnKeyword: 'LaunchMissile' })).toBe(true)
    expect(isLaunchAction({ axnNameI18n: '发射导弹' })).toBe(true)
    expect(isLaunchAction({ actionName: 'missile_fire' })).toBe(true)
  })

  it('does not classify unrelated or incomplete actions as launch actions', () => {
    expect(isLaunchAction({ axnKeyword: 'move', axnNameI18n: '机动' })).toBe(false)
    expect(isLaunchAction(null)).toBe(false)
    expect(isLaunchAction({})).toBe(false)
  })
})

describe('shouldAutoTrackAction', () => {
  it('keeps the current camera when active suppression is executed', () => {
    expect(shouldAutoTrackAction({ axnKeyword: 'ActiveSuppression' })).toBe(false)
    expect(shouldAutoTrackAction({ axnKeyword: '  activesuppression  ' })).toBe(false)
  })

  it('does not auto-track launch actions and preserves existing behavior for other actions', () => {
    expect(shouldAutoTrackAction({ axnKeyword: 'LaunchMissile' })).toBe(false)
    expect(shouldAutoTrackAction({ axnKeyword: 'move', axnNameI18n: '机动' })).toBe(true)
    expect(shouldAutoTrackAction(null)).toBe(false)
  })
})
