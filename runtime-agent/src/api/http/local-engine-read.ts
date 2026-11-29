import type { FastifyRequest } from "fastify";

export const LOCAL_ENGINE_PATH = "/api/runtime/fixed-engine";

const LOOPBACK_HOSTS = new Set(["localhost", "127.0.0.1", "::1", "[::1]"]);

/** Refuse network-wide management access unless operator authentication is usable. */
export function assertOperatorAuthForServerBinding(host: string, operatorToken?: string): void {
  if (LOOPBACK_HOSTS.has(host.trim().toLowerCase())) return;
  if (operatorToken && operatorToken.length >= 32) return;
  throw new Error("RUNTIME_AGENT_API_TOKEN (32+ characters) is required for non-loopback server binding");
}

/** Only the exact read-only route may bypass operator authentication. */
export function isLocalEngineRead(request: FastifyRequest): boolean {
  if (request.method !== "GET" || request.url.split("?")[0] !== LOCAL_ENGINE_PATH) return false;
  const address = request.raw.socket.remoteAddress ?? request.ip;
  if (!["127.0.0.1", "::1", "::ffff:127.0.0.1"].includes(address)) return false;
  return /^(?:localhost|127\.0\.0\.1|\[::1\])(?::\d{1,5})?$/i.test(request.headers.host ?? "");
}
