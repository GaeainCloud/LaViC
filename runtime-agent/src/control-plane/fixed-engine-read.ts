import type { DiscoveredV1ControlPlane } from "./v1-discovery.js";

const localHosts = new Set(["localhost", "127.0.0.1", "[::1]"]);

export function localEngineGroups(groups: DiscoveredV1ControlPlane[]) {
  return groups.filter(group => {
    try { const url = new URL(group.hubUrl); return url.protocol === "http:" && localHosts.has(url.hostname) && !url.username && !url.password && !url.search && !url.hash; }
    catch { return false; }
  });
}

export async function readFixedEngine(group: DiscoveredV1ControlPlane, read: typeof fetch = fetch) {
  // Recheck immediately before connecting; never accept a browser-supplied URL.
  if (!localEngineGroups([group]).length) throw new Error("ENGINE_NOT_LOCAL");
  try {
    const response = await read(`${group.hubUrl.replace(/\/+$/, "")}/AgentRuntimeState`, {
      method: "GET", redirect: "error", signal: AbortSignal.timeout(5000),
    });
    if (!response.ok) return { ok: false, error: `HTTP ${response.status}`, instanceCount: 0, instances: [] };
    const body: unknown = await response.json();
    if (!body || typeof body !== "object" || !Array.isArray((body as { agents?: unknown }).agents)) {
      return { ok: false, error: "引擎未返回有效的 AgentRuntimeState", instanceCount: 0, instances: [] };
    }
    const agents = (body as { agents: unknown[] }).agents;
    const value = (item: Record<string, unknown>, key: string) => {
      const data = item[key]; return typeof data === "string" || typeof data === "number" ? String(data).slice(0, 200) : "";
    };
    return { ok: true, instanceCount: agents.length, instances: agents.slice(0, 250).map(item => {
      const agent = item && typeof item === "object" && !Array.isArray(item) ? item as Record<string, unknown> : {};
      return { agentId: value(agent, "agentId"), status: value(agent, "status"), iffcode: value(agent, "iffcode"), campSig: value(agent, "campSig") };
    }) };
  } catch {
    return { ok: false, error: "无法读取本机引擎 AgentRuntimeState", instanceCount: 0, instances: [] };
  }
}
