import { describe, expect, it, vi } from 'vitest';
import {
  createGaeactorReadRequest,
  DEFAULT_GAEACTOR_READ_TIMEOUT_MS
} from '../gaeactorReadRequest.js';

describe('createGaeactorReadRequest', () => {
  it('shares one request while the same query is in flight', async () => {
    let release;
    const request = vi.fn(() => new Promise(resolve => {
      release = resolve;
    }));
    const read = createGaeactorReadRequest(request);
    const payload = { recordSig: 'record-a', agentsId: ['agent-a'] };

    const first = read('/SensingAgentQueryRunning', payload);
    const second = read('/SensingAgentQueryRunning', payload);
    await Promise.resolve();

    expect(request).toHaveBeenCalledTimes(1);
    expect(request).toHaveBeenCalledWith({
      url: '/SensingAgentQueryRunning',
      method: 'post',
      data: payload,
      timeout: DEFAULT_GAEACTOR_READ_TIMEOUT_MS
    });

    release({ code: 200 });
    await expect(Promise.all([first, second])).resolves.toEqual([
      { code: 200 },
      { code: 200 }
    ]);
  });

  it('keeps different endpoints and payloads independent', async () => {
    const request = vi.fn(async config => config.url);
    const read = createGaeactorReadRequest(request, { timeoutMs: 9000 });

    await Promise.all([
      read('/AgentQueryRunning', { agentsId: ['agent-a'] }),
      read('/AgentQueryRunning', { agentsId: ['agent-b'] }),
      read('/SensingAgentQueryRunning', { agentsId: ['agent-a'] })
    ]);

    expect(request).toHaveBeenCalledTimes(3);
    expect(request.mock.calls[0][0].timeout).toBe(9000);
  });

  it('releases a failed request so the next poll can retry', async () => {
    const request = vi.fn()
      .mockRejectedValueOnce(new Error('timeout'))
      .mockResolvedValueOnce({ code: 200 });
    const read = createGaeactorReadRequest(request);

    await expect(read('/AgentQueryRunning', { agentsId: ['agent-a'] }))
      .rejects.toThrow('timeout');
    await expect(read('/AgentQueryRunning', { agentsId: ['agent-a'] }))
      .resolves.toEqual({ code: 200 });
    expect(request).toHaveBeenCalledTimes(2);
  });
});
