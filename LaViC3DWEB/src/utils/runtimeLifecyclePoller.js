const normalizeScope = (value) => String(value ?? '').trim();

// Self-scheduling, record-scoped lifecycle polling. Each scope owns a
// generation; an old HTTP response can never mutate the next record even if
// its transport ignores AbortSignal and resolves late.
export function createRuntimeLifecyclePoller({
  fetchSnapshot,
  onSnapshot,
  onError = () => {},
  intervalMs = 1000,
  timeoutMs = 3000,
  setTimer = setTimeout,
  clearTimer = clearTimeout,
} = {}) {
  if (typeof fetchSnapshot !== 'function') {
    throw new TypeError('fetchSnapshot must be a function');
  }
  if (typeof onSnapshot !== 'function') {
    throw new TypeError('onSnapshot must be a function');
  }

  let generation = 0;
  let scope = '';
  let active = false;
  let nextTimer = null;
  let activeController = null;

  const clearNextTimer = () => {
    if (nextTimer !== null) {
      clearTimer(nextTimer);
      nextTimer = null;
    }
  };

  const abortActiveRequest = () => {
    const controller = activeController;
    activeController = null;
    if (controller && !controller.signal.aborted) {
      controller.abort('runtime lifecycle scope changed');
    }
  };

  const isCurrent = (expectedGeneration, expectedScope) => (
    active &&
    expectedGeneration === generation &&
    expectedScope === scope
  );

  const scheduleNext = (expectedGeneration, expectedScope) => {
    if (!isCurrent(expectedGeneration, expectedScope)) return;
    clearNextTimer();
    nextTimer = setTimer(() => {
      nextTimer = null;
      void run(expectedGeneration, expectedScope);
    }, intervalMs);
  };

  const run = async (expectedGeneration, expectedScope) => {
    if (!isCurrent(expectedGeneration, expectedScope)) return;

    const controller = new AbortController();
    activeController = controller;
    const timeoutTimer = setTimer(() => {
      if (!controller.signal.aborted) controller.abort('runtime lifecycle request timeout');
    }, timeoutMs);

    try {
      const snapshot = await fetchSnapshot({
        scope: expectedScope,
        signal: controller.signal,
        timeoutMs,
      });
      if (!controller.signal.aborted && isCurrent(expectedGeneration, expectedScope)) {
        await onSnapshot(snapshot, {
          scope: expectedScope,
          generation: expectedGeneration,
        });
      }
    } catch (error) {
      if (!controller.signal.aborted && isCurrent(expectedGeneration, expectedScope)) {
        onError(error, {
          scope: expectedScope,
          generation: expectedGeneration,
        });
      }
    } finally {
      clearTimer(timeoutTimer);
      if (activeController === controller) activeController = null;
      scheduleNext(expectedGeneration, expectedScope);
    }
  };

  const stop = () => {
    generation += 1;
    active = false;
    scope = '';
    clearNextTimer();
    abortActiveRequest();
  };

  const start = (nextScope) => {
    const normalizedScope = normalizeScope(nextScope);
    if (!normalizedScope) {
      stop();
      return false;
    }
    if (active && scope === normalizedScope) return false;

    generation += 1;
    active = true;
    scope = normalizedScope;
    clearNextTimer();
    abortActiveRequest();
    void run(generation, scope);
    return true;
  };

  const getState = () => ({
    active,
    scope,
    generation,
    requestInFlight: activeController !== null,
    nextPollScheduled: nextTimer !== null,
  });

  return { start, stop, getState };
}
