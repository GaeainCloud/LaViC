import { createHash } from "node:crypto";
import { realpath } from "node:fs/promises";
import { basename, isAbsolute, relative } from "node:path";
import { loadAgentContracts } from "../agents/agent-md-loader.js";
import type { AgentContract } from "../agents/agent-contract.js";
import { FactionError } from "./faction-registry.js";
import type { RuntimeStateStore } from "./runtime-state-store.js";

export interface AgentWorkspaceSnapshot {
  workspaceId: string;
  name: string;
  path: string;
  version: string;
  loadedAt: number;
  agents: AgentContract[];
}

/** Reusable role definitions, with no engine, recordSig, mission or mutable run state. */
export class AgentWorkspaceLibrary {
  #snapshots = new Map<string, AgentWorkspaceSnapshot>();
  constructor(private root?: string, private store?: RuntimeStateStore) {
    for (const snapshot of store?.workspaces<AgentWorkspaceSnapshot>() ?? []) this.#snapshots.set(snapshot.workspaceId, snapshot);
  }
  async load(path: string) {
    if (!this.root) throw new FactionError("WORKSPACE_SCOPE_DENIED", "configure the runtime-agent workspace root");
    let source: string, root: string;
    try { source = await realpath(path); root = await realpath(this.root); }
    catch { throw new FactionError("WORKSPACE_NOT_FOUND", "workspace path does not exist"); }
    const child = relative(root, source);
    if (child === ".." || child.startsWith("../") || isAbsolute(child)) throw new FactionError("WORKSPACE_SCOPE_DENIED", "workspace is outside configured root");
    const loaded = await loadAgentContracts(source);
    if (loaded.errors.length || !loaded.contracts.length) throw new FactionError("INVALID_AGENT_CONTRACT", JSON.stringify(loaded.errors));
    const ids = loaded.contracts.map(a => a.agentId);
    if (new Set(ids).size !== ids.length) throw new FactionError("INVALID_AGENT_CONTRACT", "workspace contains duplicate agent IDs");
    loaded.contracts.sort((a,b) => a.agentId.localeCompare(b.agentId));
    const version = createHash("sha256").update(JSON.stringify(loaded.contracts.map(a => [a.agentId, a.sourceHash]))).digest("hex");
    const workspaceId = createHash("sha256").update(JSON.stringify([source, version])).digest("hex");
    const previous = this.#snapshots.get(workspaceId);
    if (previous) return this.summary(previous);
    const snapshot: AgentWorkspaceSnapshot = { workspaceId, name: basename(source), path: source, version, loadedAt: Date.now(), agents: loaded.contracts };
    this.store?.saveWorkspace(workspaceId, snapshot);
    this.#snapshots.set(workspaceId, snapshot);
    return this.summary(snapshot);
  }
  get(id: string): AgentWorkspaceSnapshot {
    const snapshot = this.#snapshots.get(id);
    if (!snapshot) throw new FactionError("WORKSPACE_NOT_FOUND", "load the runtime-agent workspace first");
    return structuredClone(snapshot);
  }
  list() { return [...this.#snapshots.values()].sort((a,b) => b.loadedAt - a.loadedAt).map(s => this.summary(s)); }
  private summary(snapshot: AgentWorkspaceSnapshot) {
    return { workspaceId: snapshot.workspaceId, name: snapshot.name, path: snapshot.path, version: snapshot.version, loadedAt: snapshot.loadedAt,
      agents: snapshot.agents.map(a => ({ agentId: a.agentId, displayName: a.displayName ?? a.agentId, authorityLevel: a.authorityLevel,
        missionScope: [...a.missionScope], factionId: a.factionId, sourceFile: a.sourceFile, sourceHash: a.sourceHash })) };
  }
}
