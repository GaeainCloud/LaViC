const normalizeText = (value) => String(value ?? '').trim();

export function createRuntimeLifecycleScope(socketUrl, recordSig) {
  const normalizedSocketUrl = normalizeText(socketUrl);
  const normalizedRecordSig = normalizeText(recordSig);
  if (!normalizedSocketUrl || !normalizedRecordSig) return '';
  return JSON.stringify({
    socketUrl: normalizedSocketUrl,
    recordSig: normalizedRecordSig,
  });
}

export function parseRuntimeLifecycleScope(scope) {
  try {
    const parsed = JSON.parse(normalizeText(scope));
    const socketUrl = normalizeText(parsed?.socketUrl);
    const recordSig = normalizeText(parsed?.recordSig);
    if (!socketUrl || !recordSig) return null;
    return { socketUrl, recordSig };
  } catch (_error) {
    return null;
  }
}
