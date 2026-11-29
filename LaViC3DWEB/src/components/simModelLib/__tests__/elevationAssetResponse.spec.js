import { describe, expect, it } from 'vitest';
import {
  extractElevationPage,
  isSuccessfulResponse,
  unwrapResponseData
} from '../elevationAssetResponse.js';

describe('elevation asset response helpers', () => {
  it('accepts wrapped, string and direct successful responses', () => {
    expect(isSuccessfulResponse({ code: 200, data: {} })).toBe(true);
    expect(isSuccessfulResponse({ code: '200', data: {} })).toBe(true);
    expect(isSuccessfulResponse({ code: 0, data: {} })).toBe(true);
    expect(isSuccessfulResponse({ content: [] })).toBe(true);
    expect(isSuccessfulResponse({ success: false, data: {} })).toBe(false);
    expect(isSuccessfulResponse({ code: 500, data: {} })).toBe(false);
  });

  it('extracts the standard Spring page response', () => {
    const page = extractElevationPage({
      code: 200,
      data: { content: [{ elevationSig: 'e-1' }], totalElements: 7 }
    });
    expect(page).toEqual({ content: [{ elevationSig: 'e-1' }], total: 7 });
  });

  it('extracts records from nested and alternate page wrappers', () => {
    expect(extractElevationPage({ data: { data: { records: [{ id: 'e-2' }], total: '3' } } }))
      .toEqual({ content: [{ id: 'e-2' }], total: 3 });
    expect(extractElevationPage({ result: { rows: [{ id: 'e-3' }], totalCount: 1 } }))
      .toEqual({ content: [{ id: 'e-3' }], total: 1 });
    expect(extractElevationPage({ data: { elevationAssets: [{ id: 'e-4' }] } }))
      .toEqual({ content: [{ id: 'e-4' }], total: 1 });
  });

  it('unwraps envelopes but keeps direct entity responses intact', () => {
    expect(unwrapResponseData({ code: 200, data: { data: { elevationSig: 'e-4' } } }))
      .toEqual({ elevationSig: 'e-4' });
    expect(unwrapResponseData({ elevationSig: 'e-5', data: 'asset-data' }))
      .toEqual({ elevationSig: 'e-5', data: 'asset-data' });
  });
});
