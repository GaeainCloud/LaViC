import { createKeyedSingleFlight } from './keyedSingleFlight.js';

export const DEFAULT_GAEACTOR_READ_TIMEOUT_MS = 7000;

const requestKey = (url, data) => `${url}:${JSON.stringify(data ?? null)}`;

export const createGaeactorReadRequest = (
  request,
  { timeoutMs = DEFAULT_GAEACTOR_READ_TIMEOUT_MS } = {}
) => {
  if (typeof request !== 'function') {
    throw new TypeError('request must be a function');
  }

  const singleFlight = createKeyedSingleFlight();

  return (url, data) => singleFlight.run(requestKey(url, data), () => request({
    url,
    method: 'post',
    data,
    timeout: timeoutMs
  }));
};
