const LOCAL_LISTEN_HOSTS = new Set(['', '0.0.0.0', '::', '[::]', '127.0.0.1', 'localhost']);
const ADMIN_TOKEN_PREFIX = 'admin-Token=';

export function buildTacviewAuthorizationHeaders (token, headers = {}) {
  const result = { ...headers };
  const rawToken = String(token || '').trim();
  if (!rawToken) return result;

  const normalizedToken = rawToken.startsWith(ADMIN_TOKEN_PREFIX)
    ? rawToken.slice(ADMIN_TOKEN_PREFIX.length).trim()
    : rawToken;
  if (normalizedToken) {
    result.Authorization = `${ADMIN_TOKEN_PREFIX}${normalizedToken}`;
  }
  return result;
}

function parseTacviewAddress (value) {
  const text = String(value || '').trim();
  const match = text.match(/^\[?([^\]]+)]?:(\d+)$/);
  if (!match) return { host: '', port: null };
  return { host: match[1], port: Number(match[2]) };
}

export function formatTacviewConnectAddress (status = {}, pageHostname = '') {
  const parsed = parseTacviewAddress(status.tacviewAddress);
  const port = Number(status.listenPort ?? parsed.port);
  if (!Number.isInteger(port) || port < 1 || port > 65535) return '';

  const listenHost = String(status.listenHost ?? parsed.host ?? '').trim();
  const host = LOCAL_LISTEN_HOSTS.has(listenHost.toLowerCase())
    ? String(pageHostname || '').trim()
    : listenHost;
  if (!host) return '';

  const displayHost = host.includes(':') && !host.startsWith('[') ? `[${host}]` : host;
  return `${displayHost}:${port}`;
}
