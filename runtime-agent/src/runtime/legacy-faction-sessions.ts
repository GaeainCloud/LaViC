import { randomUUID } from "node:crypto";
import type { ControlPlaneGateway } from "../control-plane/client.js";
import { LegacyFactionGateway } from "../control-plane/legacy-faction-gateway.js";
import type { RuntimeSnapshot } from "../schemas/runtime.js";
import type { V1Connection } from "../control-plane/v1-binding-discovery.js";
import { FactionError, FactionRegistry, type FactionDefinition, type FactionRunScope } from "./faction-registry.js";
import { RuntimeManager } from "./runtime-manager.js";

export type LegacyFactionBinding = {
  recordSig: string;
  workspacePath: string;
  factions: FactionDefinition[];
  factionWorkspaces?: Array<{ factionId: string; workspacePath: string }>;
  connection?: V1Connection;
};

/** Original RuntimeManager instances with one isolated state tree per faction. */
export class LegacyFactionSessions {
  #battleRunId?: string;
  #binding?: LegacyFactionBinding;
  #registry?: FactionRegistry;
  #managers = new Map<string, RuntimeManager>();
  #gateways = new Map<string, LegacyFactionGateway>();
  #scopes = new Map<string, FactionRunScope>();
  #snapshot?: { at: number; value: RuntimeSnapshot };
  #snapshotPromise?: Promise<RuntimeSnapshot>;

  #upstream: ControlPlaneGateway;
  #ownedUpstream?: ControlPlaneGateway & { close?: () => void };

  constructor(private readonly defaultUpstream: ControlPlaneGateway,
    private readonly makeManager: (gateway: ControlPlaneGateway, scope: FactionRunScope) => RuntimeManager,
    private readonly beforeBind?: () => void,
    private readonly connect?: (connection: V1Connection, recordSig: string) => ControlPlaneGateway & { close?: () => void },
    private readonly requireConnection = false) {
    this.#upstream = defaultUpstream;
  }

  get active(): boolean { return this.#managers.size > 0; }
  get battleRunId(): string | undefined { return this.#battleRunId; }
  get binding(): LegacyFactionBinding | undefined { return this.#binding ? structuredClone(this.#binding) : undefined; }

  private async rawSnapshot(): Promise<RuntimeSnapshot> {
    if (!this.#binding || !this.#registry) throw new FactionError("FACTION_SCOPE_REQUIRED", "bind a faction first");
    if (this.#snapshot && Date.now() - this.#snapshot.at < 100) return this.#snapshot.value;
    if (this.#snapshotPromise) return this.#snapshotPromise;
    const recordSig = this.#binding.recordSig;
    this.#snapshotPromise = this.#upstream.getSnapshot({ recordSig, view: "compact" }).then(snapshot => {
      if (snapshot.recordSig !== recordSig) throw new FactionError("BATTLE_SCOPE_MISMATCH", "engine returned a different recordSig");
      this.#registry!.refresh(snapshot.platforms);
      this.#snapshot = { at: Date.now(), value: snapshot };
      return snapshot;
    }).finally(() => { this.#snapshotPromise = undefined; });
    return this.#snapshotPromise;
  }

  async bind(binding: LegacyFactionBinding) {
    this.beforeBind?.();
    if (this.active) throw new FactionError("BATTLE_BINDING_BUSY", "stop and release the current legacy faction binding first");
    if (this.requireConnection && !binding.connection)
      throw new FactionError("V1_CONNECTION_UNAVAILABLE", "select a live V1 connection before binding factions");
    const selected = binding.factionWorkspaces ?? [];
    if (!selected.length) throw new FactionError("FACTION_REQUIRED", "select an Agent Workspace for each faction that may plan");
    if (new Set(selected.map(item => item.factionId)).size !== selected.length)
      throw new FactionError("FACTION_ALREADY_BOUND", "a faction may bind only one Agent Workspace");
    const registry = new FactionRegistry(binding.factions);
    this.#binding = structuredClone(binding);
    this.#battleRunId = randomUUID();
    this.#registry = registry;
    try {
      if (binding.connection) {
        if (!this.connect) throw new FactionError("V1_CONNECTION_UNAVAILABLE", "selected connection cannot be created");
        this.#ownedUpstream = this.connect(binding.connection, binding.recordSig);
        this.#upstream = this.#ownedUpstream;
      }
      const snapshot = await this.rawSnapshot();
      if (!snapshot.platforms.length) throw new FactionError("EVIDENCE_UNAVAILABLE", "engine snapshot has no instances");
      for (const faction of binding.factions) {
        const owned = snapshot.platforms.filter(p => registry.owner(String(p.agentId ?? p.id ?? "")) === faction.factionId);
        if (!owned.length) throw new FactionError("FACTION_MAPPING_UNRESOLVED", `no live instances for ${faction.factionId}`);
      }
      for (const item of selected) await this.addFaction(item.factionId, item.workspacePath);
      return this.list();
    } catch (error) {
      await this.release();
      throw error;
    }
  }

  async addFaction(factionId: string, workspacePath: string) {
    if (!this.#binding || !this.#battleRunId || !this.#registry || !this.#registry.has(factionId))
      throw new FactionError("FACTION_SCOPE_REQUIRED", `faction ${factionId} is not bound to this battle`);
    if (this.#managers.has(factionId)) throw new FactionError("FACTION_ALREADY_BOUND", factionId);
    const owned = this.#snapshot?.value.platforms.filter(p => this.#registry!.owner(String(p.agentId ?? p.id ?? "")) === factionId) ?? [];
    if (!owned.length) throw new FactionError("FACTION_MAPPING_UNRESOLVED", `no live instances for ${factionId}`);
    const scope: FactionRunScope = { recordSig: this.#binding.recordSig, battleRunId: this.#battleRunId,
      factionId, runtimeSessionId: randomUUID(), controllerEpoch: 1 };
    const gateway = new LegacyFactionGateway(this.#upstream, this.#registry, scope, () => this.rawSnapshot());
    const manager = this.makeManager(gateway, scope);
    await manager.loadScenario({ recordSig: scope.recordSig, workspacePath });
    this.#scopes.set(factionId, scope);
    this.#managers.set(factionId, manager);
    this.#gateways.set(factionId, gateway);
    if (!this.#binding.factionWorkspaces?.some(item => item.factionId === factionId))
      this.#binding.factionWorkspaces = [...(this.#binding.factionWorkspaces ?? []), { factionId, workspacePath }];
    return this.list();
  }

  async startFaction(factionId: string, options: { autoWorldTick: boolean; autoDecision: boolean; freshBattle?: boolean }): Promise<Record<string, unknown> & { scope: FactionRunScope }> {
    if (options.freshBattle) {
      const binding = this.binding;
      if (!binding?.factionWorkspaces?.some(item => item.factionId === factionId))
        throw new FactionError("FACTION_SCOPE_REQUIRED", `faction ${factionId} has no workspace binding`);
      await this.release();
      await this.bind(binding);
      return this.startFaction(factionId, { ...options, freshBattle: false });
    }
    const previousManager = this.manager(factionId);
    const oldScope = this.scope(factionId);
    const workspacePath = this.#binding?.factionWorkspaces?.find(item => item.factionId === factionId)?.workspacePath ?? this.#binding?.workspacePath;
    if (!workspacePath || !this.#registry) throw new FactionError("FACTION_SCOPE_REQUIRED", "workspace binding was lost");
    const hadSession = previousManager.listSessions().sessions.length > 0;
    const nextScope: FactionRunScope = hadSession
      ? { ...oldScope, runtimeSessionId: randomUUID(), controllerEpoch: oldScope.controllerEpoch + 1 }
      : oldScope;
    const gateway = new LegacyFactionGateway(this.#upstream, this.#registry, nextScope, () => this.rawSnapshot());
    const manager = this.makeManager(gateway, nextScope);
    try {
      // Every attach reads the current role files, including the first attach after binding.
      await manager.loadScenario({ recordSig: nextScope.recordSig, workspacePath });
    } catch (error) {
      gateway.close();
      await manager.close();
      throw error;
    }
    this.#gateways.get(factionId)?.close();
    await previousManager.close();
    this.#gateways.set(factionId, gateway);
    this.#scopes.set(factionId, nextScope);
    this.#managers.set(factionId, manager);
    const scope = this.scope(factionId);
    const workflow = manager.listScenarios().find(scenario => scenario.recordSig === scope.recordSig)?.workflowNames[0] ?? "default";
    return { ...await manager.startSession({ recordSig: scope.recordSig, workflow, mode: "observe", ...options }), scope };
  }

  manager(factionId: string): RuntimeManager {
    const manager = this.#managers.get(factionId);
    if (!manager) throw new FactionError("FACTION_SCOPE_REQUIRED", `faction ${factionId} is not bound`);
    return manager;
  }

  scope(factionId: string): FactionRunScope {
    const scope = this.#scopes.get(factionId);
    if (!scope) throw new FactionError("FACTION_SCOPE_REQUIRED", `faction ${factionId} is not bound`);
    return { ...scope };
  }

  list() {
    return { battleRunId: this.#battleRunId ?? null, recordSig: this.#binding?.recordSig ?? null,
      factions: this.#binding?.factions.map(faction => ({ ...faction,
        scope: this.#scopes.get(faction.factionId) ?? null,
        workspacePath: this.#binding?.factionWorkspaces?.find(item => item.factionId === faction.factionId)?.workspacePath ?? null,
        workspaceVersion: this.#managers.get(faction.factionId)?.listScenarios()
          .find(scenario => scenario.recordSig === this.#scopes.get(faction.factionId)?.recordSig)?.workspaceVersion ?? null,
        instanceCount: this.#snapshot?.value.platforms.filter(p => this.#registry?.owner(String(p.agentId ?? p.id ?? "")) === faction.factionId).length ?? 0,
        sessions: this.#managers.get(faction.factionId)?.listSessions().sessions ?? [],
      })) ?? [] };
  }

  async connectionStatus() {
    const health = await this.#upstream.healthCheck();
    const connection = this.#binding?.connection;
    return { mode: "LaViC-v1" as const, baseUrl: connection?.hubUrl ?? null,
      hubManagerUrl: connection?.hubManagerUrl ?? null,
      wsUrl: connection?.wsUrl ?? null,
      connected: health.ok, error: health.error ?? null, simulation: null };
  }

  async release() {
    for (const gateway of this.#gateways.values()) gateway.close();
    await Promise.all([...this.#managers.values()].map(manager => manager.close()));
    this.#gateways.clear(); this.#managers.clear(); this.#scopes.clear(); this.#registry = undefined;
    this.#binding = undefined; this.#battleRunId = undefined; this.#snapshot = undefined;
    this.#ownedUpstream?.close?.(); this.#ownedUpstream = undefined; this.#upstream = this.defaultUpstream;
  }
}
