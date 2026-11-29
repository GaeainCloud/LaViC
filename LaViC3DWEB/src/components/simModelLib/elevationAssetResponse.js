const LIST_KEYS = ['content', 'records', 'list', 'rows', 'items', 'elevationAssets'];
const WRAPPER_KEYS = ['data', 'result', 'page', 'payload'];
const TOTAL_KEYS = ['totalElements', 'total', 'totalCount', 'count'];

const isObject = value => value !== null && typeof value === 'object';

export const isSuccessfulResponse = (response) => {
  if (!isObject(response)) return false;
  if (response.success === false) return false;
  if (response.code !== undefined && response.code !== null && response.code !== '') {
    const code = Number(response.code);
    return code === 0 || code === 200;
  }
  // Axios 已在 HTTP 非 2xx 时抛出异常；没有业务码的直接分页/实体响应也应视为成功。
  return true;
};

export const unwrapResponseData = (response) => {
  let current = response;
  const visited = new Set();
  while (isObject(current) && !Array.isArray(current) && !visited.has(current)) {
    visited.add(current);
    const isEnvelope = Object.prototype.hasOwnProperty.call(current, 'data') && (
      Object.prototype.hasOwnProperty.call(current, 'code') ||
      Object.prototype.hasOwnProperty.call(current, 'success') ||
      Object.prototype.hasOwnProperty.call(current, 'message') ||
      Object.keys(current).length === 1
    );
    if (!isEnvelope) break;
    current = current.data;
  }
  return current;
};

export const extractElevationPage = (response) => {
  const queue = [response];
  const visited = new Set();

  while (queue.length > 0) {
    const candidate = queue.shift();
    if (Array.isArray(candidate)) {
      return { content: candidate, total: candidate.length };
    }
    if (!isObject(candidate) || visited.has(candidate)) continue;
    visited.add(candidate);

    for (const key of LIST_KEYS) {
      if (!Array.isArray(candidate[key])) continue;
      const totalKey = TOTAL_KEYS.find(item => candidate[item] !== undefined && candidate[item] !== null);
      const total = totalKey ? Number(candidate[totalKey]) : candidate[key].length;
      return {
        content: candidate[key],
        total: Number.isFinite(total) ? total : candidate[key].length
      };
    }

    for (const key of WRAPPER_KEYS) {
      if (isObject(candidate[key])) queue.push(candidate[key]);
    }
  }

  return { content: [], total: 0 };
};
