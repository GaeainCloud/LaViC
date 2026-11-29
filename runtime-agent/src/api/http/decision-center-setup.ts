import { readdir, realpath, stat } from "node:fs/promises";
import { basename, isAbsolute, join, relative } from "node:path";
import { loadAgentContracts } from "../../agents/agent-md-loader.js";
import type { DiscoveredV1ControlPlane } from "../../control-plane/v1-discovery.js";
import type { V1Connection, BindingDetection } from "../../control-plane/v1-binding-discovery.js";
import type { FactionModelSettings } from "../../runtime/faction-model-settings.js";

export interface DecisionCenterSetupOptions {
  workspaceRoot?: string;
  connection?: { providerEndpoint?: string; hubUrl?: string; hubManagerUrl?: string; wsUrl?: string; lavicBaseUrl?: string };
  model?: { provider: string; planner: string };
  modelSettings?: FactionModelSettings;
  probe?: () => Promise<{ ok: boolean; error?: string }>;
  discover?: () => DiscoveredV1ControlPlane[];
  inspect?: (connection: V1Connection, group?: DiscoveredV1ControlPlane) => Promise<BindingDetection>;
  probeConnection?: (connection: V1Connection) => Promise<{ ok: boolean; error?: string }>;
}

// Do not send URL credentials, query strings, model keys or role prompt bodies to the browser.
function endpoint(value?: string) {
  if (!value) return null;
  const url = new URL(value); url.username = url.password = url.search = url.hash = "";
  return url.toString().replace(/\/$/, "");
}
export async function readDecisionCenterSetup(options: DecisionCenterSetupOptions) {
  const workspaces = [];
  const errors: string[] = [];
  let root: string | null = null;
  if (options.workspaceRoot) {
    try {
      root = await realpath(options.workspaceRoot);
      const entries = await readdir(root, { withFileTypes: true });
      const candidates = [root, ...entries.filter(e => !e.name.startsWith(".") && (e.isDirectory() || e.isSymbolicLink())).map(e => join(root!, e.name))];
      for (const candidate of candidates) {
        try {
          const path = await realpath(candidate), child = relative(root, path);
          if (child === ".." || child.startsWith("../") || isAbsolute(child)) continue;
          if (!(await stat(join(path, ".agents"))).isDirectory()) continue;
          const loaded = await loadAgentContracts(path);
          workspaces.push({ name: basename(path), path, valid: !loaded.errors.length && loaded.contracts.length > 0,
            agents: loaded.contracts.map(a => ({ agentId: a.agentId, displayName: a.displayName ?? a.agentId,
              authorityLevel: a.authorityLevel, factionId: a.factionId, missionScope: a.missionScope })),
            errors: loaded.errors.map(e => e.message) });
        } catch (error) {
          if ((error as NodeJS.ErrnoException).code !== "ENOENT") errors.push(`无法读取 workspace：${basename(candidate)}`);
        }
      }
    } catch { errors.push("workspace 根目录不可读，请检查服务启动配置"); }
  }
  return { workspaceRoot: root, workspaces: workspaces.sort((a,b) => a.name.localeCompare(b.name)), errors,
    connection: { mode: "v1", providerEndpoint: endpoint(options.connection?.providerEndpoint), hubUrl: endpoint(options.connection?.hubUrl), hubManagerUrl: endpoint(options.connection?.hubManagerUrl), wsUrl: endpoint(options.connection?.wsUrl), lavicBaseUrl: endpoint(options.connection?.lavicBaseUrl) },
    model: options.modelSettings?.read() ?? options.model ?? null };
}
