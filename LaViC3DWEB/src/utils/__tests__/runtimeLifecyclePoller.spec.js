import { afterEach, describe, expect, it, vi } from 'vitest';
import { createRuntimeLifecyclePoller } from '../runtimeLifecyclePoller.js';

const deferred = () => {
  let resolve;
  let reject;
  const promise = new Promise((nextResolve, nextReject) => {
    resolve = nextResolve;
    reject = nextReject;
  });
  return { promise, resolve, reject };
};

const flushPromises = async () => {
  await Promise.resolve();
  await Promise.resolve();
};

describe('runtimeLifecyclePoller', () => {
  afterEach(() => {
    vi.useRealTimers();
  });

  it('drops a late response from the previous record generation', async () => {
    const oldRequest = deferred();
    const newRequest = deferred();
    const fetchSnapshot = vi.fn(({ scope }) => (
      scope === 'record-old' ? oldRequest.promise : newRequest.promise
    ));
    const onSnapshot = vi.fn();
    const poller = createRuntimeLifecyclePoller({ fetchSnapshot, onSnapshot });

    poller.start('record-old');
    poller.start('record-new');
    expect(fetchSnapshot.mock.calls.map(([request]) => request.scope)).toEqual([
      'record-old',
      'record-new',
    ]);

    oldRequest.resolve({ lifecycleEvents: ['old'] });
    await flushPromises();
    expect(onSnapshot).not.toHaveBeenCalled();

    newRequest.resolve({ lifecycleEvents: ['new'] });
    await flushPromises();
    expect(onSnapshot).toHaveBeenCalledTimes(1);
    expect(onSnapshot).toHaveBeenCalledWith(
      { lifecycleEvents: ['new'] },
      expect.objectContaining({ scope: 'record-new' }),
    );
    poller.stop();
  });

  it('aborts a hung request and retries without a global in-flight lock', async () => {
    vi.useFakeTimers();
    const signals = [];
    const fetchSnapshot = vi.fn(({ signal }) => {
      signals.push(signal);
      return new Promise((_resolve, reject) => {
        signal.addEventListener('abort', () => reject(new Error('aborted')), { once: true });
      });
    });
    const onSnapshot = vi.fn();
    const onError = vi.fn();
    const poller = createRuntimeLifecyclePoller({
      fetchSnapshot,
      onSnapshot,
      onError,
      timeoutMs: 200,
      intervalMs: 100,
    });

    poller.start('record-1');
    expect(fetchSnapshot).toHaveBeenCalledTimes(1);
    await vi.advanceTimersByTimeAsync(200);
    expect(signals[0].aborted).toBe(true);
    expect(onError).not.toHaveBeenCalled();

    await vi.advanceTimersByTimeAsync(100);
    expect(fetchSnapshot).toHaveBeenCalledTimes(2);
    poller.stop();
  });

  it('does not create duplicate loops for the same active scope', () => {
    const request = deferred();
    const fetchSnapshot = vi.fn(() => request.promise);
    const poller = createRuntimeLifecyclePoller({
      fetchSnapshot,
      onSnapshot: vi.fn(),
    });

    expect(poller.start('record-1')).toBe(true);
    expect(poller.start('record-1')).toBe(false);
    expect(fetchSnapshot).toHaveBeenCalledTimes(1);
    poller.stop();
  });

  it('aborts on stop and suppresses a transport that resolves late', async () => {
    const request = deferred();
    let requestSignal;
    const fetchSnapshot = vi.fn(({ signal }) => {
      requestSignal = signal;
      return request.promise;
    });
    const onSnapshot = vi.fn();
    const poller = createRuntimeLifecyclePoller({ fetchSnapshot, onSnapshot });

    poller.start('record-1');
    poller.stop();
    expect(requestSignal.aborted).toBe(true);
    expect(poller.getState()).toEqual(expect.objectContaining({
      active: false,
      scope: '',
      requestInFlight: false,
      nextPollScheduled: false,
    }));

    request.resolve({ lifecycleEvents: ['late'] });
    await flushPromises();
    expect(onSnapshot).not.toHaveBeenCalled();
  });
});
