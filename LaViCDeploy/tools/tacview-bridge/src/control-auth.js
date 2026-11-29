import { randomBytes, timingSafeEqual } from 'node:crypto';

const AUTHORIZATION_PREFIX = 'admin-Token=';

export function extractAuthorizationToken(headers = {}) {
  const raw = String(headers.authorization || headers.Authorization || '').trim();
  if (!raw.startsWith(AUTHORIZATION_PREFIX)) return '';
  return raw.slice(AUTHORIZATION_PREFIX.length).trim();
}

export function secureTokenEqual(left, right) {
  const leftBuffer = Buffer.from(String(left || ''), 'utf8');
  const rightBuffer = Buffer.from(String(right || ''), 'utf8');
  if (leftBuffer.length === 0 || leftBuffer.length !== rightBuffer.length) return false;
  return timingSafeEqual(leftBuffer, rightBuffer);
}

export function createControlCapability() {
  return randomBytes(32).toString('base64url');
}

export function parseAllowedOrigins(value = '') {
  return new Set(
    String(value)
      .split(',')
      .map((origin) => origin.trim().replace(/\/$/, ''))
      .filter(Boolean)
  );
}

export function isOriginAllowed(origin, allowedOrigins) {
  const normalized = String(origin || '').trim().replace(/\/$/, '');
  if (!normalized) return false;
  return allowedOrigins instanceof Set && (allowedOrigins.has(normalized) || allowedOrigins.has('*'));
}
