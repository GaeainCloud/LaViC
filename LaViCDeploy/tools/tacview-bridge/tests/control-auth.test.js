import assert from 'node:assert/strict';
import test from 'node:test';
import {
  createControlCapability,
  extractAuthorizationToken,
  isOriginAllowed,
  parseAllowedOrigins,
  secureTokenEqual
} from '../src/control-auth.js';

test('extractAuthorizationToken accepts only the LaViC authorization scheme', () => {
  assert.equal(extractAuthorizationToken({ authorization: 'admin-Token=secret' }), 'secret');
  assert.equal(extractAuthorizationToken({ Authorization: 'admin-Token= spaced-token ' }), 'spaced-token');
  assert.equal(extractAuthorizationToken({ authorization: 'Bearer secret' }), '');
  assert.equal(extractAuthorizationToken({}), '');
});

test('secureTokenEqual rejects empty and mismatched tokens', () => {
  assert.equal(secureTokenEqual('same-token', 'same-token'), true);
  assert.equal(secureTokenEqual('same-token', 'other-token'), false);
  assert.equal(secureTokenEqual('', ''), false);
});

test('createControlCapability creates non-empty per-session capabilities', () => {
  const first = createControlCapability();
  const second = createControlCapability();
  assert.match(first, /^[A-Za-z0-9_-]{43}$/);
  assert.notEqual(first, second);
});

test('origin allowlist normalizes whitespace and trailing slashes', () => {
  const allowed = parseAllowedOrigins('https://lavic.example/, http://127.0.0.1:8080');
  assert.equal(isOriginAllowed('https://lavic.example', allowed), true);
  assert.equal(isOriginAllowed('http://127.0.0.1:8080/', allowed), true);
  assert.equal(isOriginAllowed('https://attacker.example', allowed), false);
});
