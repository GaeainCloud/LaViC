import { describe, expect, it } from 'vitest';

import { hasUsableRuntimeContainerStatus } from '../runtimeContainerStatus.js';

describe('runtime container status authority', () => {
  it('does not treat an empty discovery snapshot as a runtime lifecycle signal', () => {
    expect(hasUsableRuntimeContainerStatus([])).toBe(false);
    expect(hasUsableRuntimeContainerStatus([null, {}, { ports: [] }])).toBe(false);
  });

  it('accepts a record identity or a concrete port binding', () => {
    expect(hasUsableRuntimeContainerStatus([{ recordSig: 'sr_active' }])).toBe(true);
    expect(hasUsableRuntimeContainerStatus([{ ports: [{ hostPort: 30001 }] }])).toBe(true);
  });
});
