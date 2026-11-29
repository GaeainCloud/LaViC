const LAUNCH_ACTION_PATTERN = /(launch|missile[_\s-]*fire|fire[_\s-]*missile|发射|发弹)/i
const KNOWN_LAUNCH_ACTION_KEYWORDS = new Set(['wTWpSCUl'])
const VIEW_PRESERVING_ACTION_KEYWORDS = new Set(['activesuppression'])

export function isLaunchAction (action) {
  if (!action || typeof action !== 'object') return false

  if (KNOWN_LAUNCH_ACTION_KEYWORDS.has(action.axnKeyword)) return true
  const searchable = [
    action.axnKeyword,
    action.axnName,
    action.axnNameI18n,
    action.actionName,
    action.name,
    action.keyword
  ].filter(value => typeof value === 'string').join(' ')

  return LAUNCH_ACTION_PATTERN.test(searchable)
}

export function shouldAutoTrackAction (action) {
  if (!action || typeof action !== 'object') return false
  if (isLaunchAction(action)) return false

  const keyword = typeof action.axnKeyword === 'string'
    ? action.axnKeyword.trim().toLowerCase()
    : ''

  return !VIEW_PRESERVING_ACTION_KEYWORDS.has(keyword)
}
