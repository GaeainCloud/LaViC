import { beforeEach, describe, expect, it, vi } from 'vitest';

vi.mock('../httpC.js', () => ({
  default: vi.fn(config => Promise.resolve(config)),
}));
vi.mock('../http.js', () => ({
  default: vi.fn(config => Promise.resolve({
    code: 200,
    data: {
      agents: [],
      lifecycleEvents: [],
      requestConfig: config,
    },
  })),
}));

import coreAxios from '../http.js';
import { getAgentRuntimeState } from '../agentModule.js';

describe('getAgentRuntimeState', () => {
  beforeEach(() => {
    coreAxios.mockClear();
  });

  it('uses the Core record-scoped proxy instead of a browser-visible Hub address', async () => {
    const response = await getAgentRuntimeState({
      recordSig: 'record-a',
      timeoutMs: 3000,
    });

    expect(coreAxios).toHaveBeenCalledWith(expect.objectContaining({
      method: 'get',
      params: { recordSig: 'record-a' },
      timeout: 3000,
      url: 'lavic-core/AgentRuntimeState',
    }));
    expect(response.data).toEqual(expect.objectContaining({
      agents: [],
      lifecycleEvents: [],
    }));
  });

  it('rejects an unscoped request instead of falling back to mutable window.GaeaUrl', async () => {
    await expect(getAgentRuntimeState()).rejects.toThrow('recordSig is required');
    expect(coreAxios).not.toHaveBeenCalled();
  });
});
