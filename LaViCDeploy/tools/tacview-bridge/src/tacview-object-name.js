export function selectTacviewNativeObjectName(displayName, suppressNativeLabel, hiddenText) {
  return suppressNativeLabel ? hiddenText : String(displayName ?? '');
}

export function buildTacviewNativeNameFields(displayName, suppressNativeLabel, hiddenText) {
  const nativeName = selectTacviewNativeObjectName(displayName, suppressNativeLabel, hiddenText);
  return [`Name=${nativeName}`, `ShortName=${nativeName}`];
}

export function selectTacviewCallSign(defaultCallSign, displayName, forceInstanceName = false) {
  return forceInstanceName ? String(displayName ?? '') : String(defaultCallSign ?? '');
}

export function shouldEmitTacviewCallSign(callSign, displayName, floatingLabel, force = false) {
  if (!String(callSign ?? '').trim()) return false;
  return force || (!floatingLabel && callSign !== displayName);
}
