import { describe, expect, it } from 'vitest';

import {
  buildTacviewAuthorizationHeaders,
  formatTacviewConnectAddress
} from '../tacviewConnection.js';

describe('formatTacviewConnectAddress', () => {
  it('uses the webpage host for a wildcard bridge listen address', () => {
    expect(formatTacviewConnectAddress({ listenHost: '0.0.0.0', listenPort: 42675 }, '192.168.31.218'))
      .toBe('192.168.31.218:42675');
  });

  it('uses the webpage host for a loopback bridge listen address', () => {
    expect(formatTacviewConnectAddress({ tacviewAddress: '127.0.0.1:42676' }, 'lavic.example.com'))
      .toBe('lavic.example.com:42676');
  });

  it('keeps an externally reachable bridge host', () => {
    expect(formatTacviewConnectAddress({ tacviewAddress: '10.0.0.8:42677' }, 'lavic.example.com'))
      .toBe('10.0.0.8:42677');
  });

  it('returns an empty address until a port is assigned', () => {
    expect(formatTacviewConnectAddress({}, '192.168.31.218')).toBe('');
  });
});

describe('buildTacviewAuthorizationHeaders', () => {
  it('adds the LaViC authorization scheme without exposing the token elsewhere', () => {
    expect(buildTacviewAuthorizationHeaders('session-token', { 'Content-Type': 'application/json' }))
      .toEqual({
        'Content-Type': 'application/json',
        Authorization: 'admin-Token=session-token'
      });
  });

  it('does not duplicate an existing admin token prefix', () => {
    expect(buildTacviewAuthorizationHeaders('admin-Token=session-token'))
      .toEqual({ Authorization: 'admin-Token=session-token' });
  });

  it('does not emit an authorization header for an empty token', () => {
    expect(buildTacviewAuthorizationHeaders('', { Accept: 'application/json' }))
      .toEqual({ Accept: 'application/json' });
  });
});
