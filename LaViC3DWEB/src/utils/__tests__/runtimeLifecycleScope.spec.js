import { describe, expect, it } from 'vitest';
import {
  createRuntimeLifecycleScope,
  parseRuntimeLifecycleScope,
} from '../runtimeLifecycleScope.js';

describe('runtimeLifecycleScope', () => {
  it('binds the websocket and Core proxy request to the same record', () => {
    const scope = createRuntimeLifecycleScope(
      'ws://gateway/api/v1/lavic-core/connect/record-a',
      'record-a',
    );

    expect(parseRuntimeLifecycleScope(scope)).toEqual({
      socketUrl: 'ws://gateway/api/v1/lavic-core/connect/record-a',
      recordSig: 'record-a',
    });
  });

  it('changes generation scope when the record changes', () => {
    const socketUrl = 'ws://gateway/api/v1/lavic-core/connect/record-a';
    expect(createRuntimeLifecycleScope(socketUrl, 'record-a'))
      .not.toBe(createRuntimeLifecycleScope(socketUrl, 'record-b'));
  });

  it('rejects a missing record instead of falling back globally', () => {
    expect(createRuntimeLifecycleScope('ws://gateway/record-a', '')).toBe('');
    expect(parseRuntimeLifecycleScope('record-a')).toBeNull();
  });
});
