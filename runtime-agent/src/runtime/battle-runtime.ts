import { realpath } from "node:fs/promises";
import { relative, isAbsolute } from "node:path";
import { loadAgentContracts } from "../agents/agent-md-loader.js";
import { randomUUID } from "node:crypto";
import { z } from "zod";
import { agentContractSchema } from "../agents/agent-contract.js";
import type { AgentLoopLlmProvider } from "../agents/agent-loop-runner.js";
import type { ControlPlaneGateway } from "../control-plane/client.js";
import { runtimeControllerBindingSchema, type RuntimeCapabilities, type RuntimeControllerBinding } from "../control-plane/runtime-control.js";
import type { ExecutorCatalogResponse, ExecutorContract } from "../control-plane/agent-command.js";
import { FactionError, FactionRegistry, factionDefinitionSchema } from "./faction-registry.js";
import { FactionRuntime, newFactionScope, type FactionSavedState } from "./faction-runtime.js";
import { projectFactionView } from "./faction-view-projector.js";
import { ResourceLockManager } from "./resource-lock-manager.js";
import { RuntimeStateStore } from "./runtime-state-store.js";
import { AgentWorkspaceLibrary } from "./agent-workspace-library.js";
import { v1ConnectionSchema, type V1Connection } from "../control-plane/v1-binding-discovery.js";

export const battleStartSchema = z.object({
  connection: v1ConnectionSchema.optional(),
  providerEndpoint: z.string().url().optional(),
  recordSig: z.string().min(1).max(128), mode: z.enum(["shadow", "active"]).default("shadow"),
  factions: z.array(factionDefinitionSchema).min(1).max(16),
  agents: z.array(agentContractSchema.extend({ factionId: z.string().min(1) })).max(64).default([]),
  factionWorkspaces: z.array(z.object({ factionId: z.string().min(1), path: z.string().min(1) }).strict()).max(16).default([]),
  workspaceBindings: z.array(z.object({ factionId: z.string().min(1), workspaceId: z.string().min(1) }).strict()).max(16).default([]),
  autoTick: z.boolean().default(true), tickIntervalMs: z.number().int().min(250).max(60000).default(1000),
}).strict();
export type BattleStartInput = z.input<typeof battleStartSchema>;
type Gateway = ControlPlaneGateway & { close?: () => void };
export interface BattleSavedState {
  version: 1; battleRunId: string; input: z.infer<typeof battleStartSchema>; stopped: boolean; invalidated: boolean; archived?: boolean; released?: boolean;
  engineBootId?: string; bindings: Record<string, RuntimeControllerBinding>; factions: FactionSavedState[];
  registry: ReturnType<FactionRegistry["exportState"]>; locks: ReturnType<ResourceLockManager["list"]>;
}
export interface BattleOptions { store?: RuntimeStateStore; adminToken?: string; saved?: BattleSavedState; workspaceRoot?: string; }

/** One immutable V1 transport binding, with separately fenced faction controllers. */
export class BattleRuntime {
  readonly battleRunId: string;
  readonly registry: FactionRegistry;
  readonly factions = new Map<string, FactionRuntime>();
  readonly locks = new ResourceLockManager();
  readonly recordSig: string;
  #stopped = false;
  #closed = false;
  #closingRunning?: Map<string, boolean>;
  #invalidated = false;
  #archived = false;
  #released = false;
  #timer?: ReturnType<typeof setInterval>;
  #tick?: Promise<void>;
  #subscription?: { close(): void };
  #catalog?: ExecutorCatalogResponse;
  #contracts: ExecutorContract[] = [];
  #errors: string[] = [];
  #bindings: Record<string, RuntimeControllerBinding> = {};
  #capabilities?: RuntimeCapabilities;
  #engineBootId?: string;
  #live = false;
  #catalogRefreshAt = 0;
  #catalogJob?: Promise<void>;
  #controlBusy = new Set<string>();

  constructor(readonly input: z.infer<typeof battleStartSchema>, private gateway: Gateway,
    private provider: AgentLoopLlmProvider, private options: BattleOptions = {}) {
    this.recordSig = input.recordSig;
    this.battleRunId = options.saved?.battleRunId ?? randomUUID();
    this.registry = new FactionRegistry(input.factions);
    for (const agent of input.agents) if (!this.registry.has(agent.factionId)) throw new FactionError("FACTION_REQUIRED", `unregistered faction for ${agent.agentId}`);
    if (!input.agents.some((agent) => ["supervisor", "coordinator"].includes(agent.authorityLevel)))
      throw new FactionError("INVALID_AGENT_CONTRACT", "at least one bound faction requires a planning agent");
    for (const faction of input.factions) {
      const agents = input.agents.filter((a) => a.factionId === faction.factionId);
      if (agents.length && !agents.some((a) => ["supervisor", "coordinator"].includes(a.authorityLevel)))
        throw new FactionError("INVALID_AGENT_CONTRACT", `bound faction ${faction.factionId} requires a supervisor or coordinator`);
      this.#makeFaction(faction.factionId);
    }
    const saved = options.saved;
    if (saved) {
      this.#stopped = saved.stopped; this.#bindings = structuredClone(saved.bindings); this.#engineBootId = saved.engineBootId;
      this.#released = saved.released ?? false; this.#archived = saved.archived ?? false; this.#invalidated = saved.invalidated; this.registry.restore(saved.registry); this.locks.restore(saved.locks);
      for (const state of saved.factions) this.#makeFaction(state.scope.factionId, state);
    }
  }
  #makeFaction(id: string, saved?: FactionSavedState) {
    const binding = this.#bindings[id];
    const scope = binding ? { recordSig: this.recordSig, battleRunId: this.battleRunId, factionId: id,
      runtimeSessionId: binding.runtimeSessionId, controllerEpoch: binding.controllerEpoch } : newFactionScope(this.recordSig, this.battleRunId, id, 1);
    const runtime = new FactionRuntime(scope, this.registry, this.input.agents.filter((a) => a.factionId === id), this.provider);
    runtime.configure(() => this.persist(), this.input.mode === "active" ? { gateway: this.gateway, locks: this.locks,
      credential: () => this.#bindings[id]?.credential ?? "", valid: () => this.#live && !this.#invalidated && !this.#closed, live: () => this.#live && !this.#invalidated && !this.#stopped && runtime.running } : undefined);
    if (saved) runtime.restore(saved);
    this.factions.set(id, runtime);
    return runtime;
  }
  persist(): void {
    this.options.store?.save(this.battleRunId, { version: 1, battleRunId: this.battleRunId, input: this.input,
      stopped: this.#stopped, invalidated: this.#invalidated, archived: this.#archived, released: this.#released, engineBootId: this.#engineBootId,
      bindings: this.#bindings, registry: this.registry.exportState(), locks: this.locks.list(),
      factions: [...this.factions.values()].map((f) => ({ ...f.exportState(), running: this.#closingRunning?.get(f.scope.factionId) ?? f.running })) } satisfies BattleSavedState);
  }
  async #control(request: Record<string, unknown>) {
    if (!this.gateway.runtimeControl || !this.options.adminToken || this.options.adminToken.length < 32) throw new FactionError("RUNTIME_ADMIN_REQUIRED", "configure the engine admin credential");
    return this.gateway.runtimeControl({ ...request, battleRunId: this.battleRunId }, this.options.adminToken);
  }
  async start(): Promise<void> {
    this.persist(); // Durable battle identity exists even if a bind response is lost.
    if (this.input.mode === "active") {
      if (!this.options.store) throw new FactionError("DURABLE_STORE_REQUIRED", "active execution requires SQLite");
      const caps = await this.gateway.getRuntimeCapabilities?.();
      if (!caps?.factionGuard || !caps.atomicCommandReservation || !caps.persistentCommands) throw new FactionError("ENGINE_FACTION_GUARD_UNAVAILABLE", "upgrade/configure the V1 engine before active execution");
      if (this.#engineBootId && caps.engineBootId !== this.#engineBootId) {
        this.#invalidate("engine restart invalidated this battle"); return;
      }
      this.#engineBootId = caps.engineBootId;
      if (!caps.battleRunId || !caps.battleValid) {
        if (this.options.saved && caps.battleRunId === this.battleRunId) { this.#invalidate("engine battle invalidated"); return; }
        await this.#control({ op: "bind", recordSig: this.recordSig, factions: this.input.factions });
      } else if (caps.battleRunId !== this.battleRunId || caps.recordSig !== this.recordSig) throw new FactionError("ENGINE_BINDING_BUSY", "engine is bound to another battle");
      const inspection = await this.#control({ op: "inspect" }) as { bindings: Record<string, { controllerEpoch: number }> };
      for (const id of this.factions.keys()) {
        if (!this.faction(id).contracts.length) continue;
        const state = this.faction(id).exportState();
        // A recovered stopped faction remains stopped; retained credentials only reconcile.
        if (!state.running && this.#bindings[id]) continue;
        const binding = await this.#control({ op: "acquire", factionId: id, expectedEpoch: inspection.bindings[id]?.controllerEpoch ?? 0, runtimeSessionId: randomUUID() }) as unknown as RuntimeControllerBinding;
        this.#bindings[id] = runtimeControllerBindingSchema.parse(binding);
        this.#makeFaction(id, { ...state, running: true }); this.persist();
      }
    }
    if (this.#stopped && !this.locks.active().length) return;
    // Replay remains the source of truth; an event only accelerates the normal
    // snapshot/status reconciliation loop and never mutates mission state by itself.
    this.#subscription = this.gateway.subscribeEvents({ recordSig: this.recordSig,
      onEvent: () => { void this.tick().catch((e) => this.#error(e)); }, onError: (e) => this.#error(e) });
    try { await this.tick(); }
    catch (error) {
      // A recovered shadow battle has no command admission. Keep its durable
      // goals visible while the V1 observation endpoint is unavailable, then
      // let the regular tick retry instead of discarding the whole battle.
      if (!this.options.saved || this.input.mode !== "shadow" ||
        (error instanceof Error && error.message.includes("BATTLE_SCOPE_MISMATCH"))) throw error;
      this.#error(error);
    }
    if (this.#closed) throw new FactionError("BATTLE_STOPPED", this.battleRunId);
    if (this.input.autoTick) {
      this.#timer = setInterval(() => { void this.tick().catch((e) => this.#error(e)); }, this.input.tickIntervalMs); this.#timer.unref();
    }
  }
  faction(id: string): FactionRuntime {
    const faction = this.factions.get(id); if (!faction) throw new FactionError("FACTION_NOT_FOUND", id); return faction;
  }
  tick(): Promise<void> {
    if (this.#closed || (this.#stopped && !this.locks.active().length)) return Promise.reject(new FactionError("BATTLE_STOPPED", this.battleRunId));
    if (!this.#tick) this.#tick = this.#refresh().catch((error) => { this.#live = false; throw error; }).finally(() => { this.#tick = undefined; });
    return this.#tick;
  }
  async #refresh(): Promise<void> {
    if (this.#invalidated) return;
    const observedAtMs = Date.now();
    // Capabilities and world reads are independent; failure closes admission.
    const scopedSnapshots = this.input.mode === "active" && this.gateway.getFactionSnapshot
      ? Promise.all([...this.factions.keys()].map(async factionId => [factionId, await this.gateway.getFactionSnapshot!({
        recordSig: this.recordSig, factionId, credential: this.#bindings[factionId]?.credential ?? "", view: "full",
      })] as const))
      : undefined;
    const [snapshot, caps, factionSnapshots] = await Promise.all([
      scopedSnapshots ? scopedSnapshots.then(values => values[0]?.[1] ?? this.gateway.getSnapshot({ recordSig: this.recordSig, view: "full" }))
        : this.gateway.getSnapshot({ recordSig: this.recordSig, view: "full" }),
      this.input.mode === "active" ? this.gateway.getRuntimeCapabilities!() : Promise.resolve(undefined),
      scopedSnapshots ?? Promise.resolve(undefined),
    ]);
    if (this.#closed) return;
    if (snapshot.recordSig !== this.recordSig) throw new FactionError("BATTLE_SCOPE_MISMATCH", "snapshot belongs to another record");
    if (caps && (caps.engineBootId !== this.#engineBootId || caps.battleRunId !== this.battleRunId || caps.recordSig !== this.recordSig || !caps.battleValid)) {
      this.#invalidate("engine identity or battle binding changed"); return;
    }
    this.#capabilities = caps; snapshot.simulationTime = caps?.simulationTime;
    const sideViews = new Map(factionSnapshots ?? []);
    for (const candidate of sideViews.values()) {
      if (candidate.recordSig !== this.recordSig) throw new FactionError("BATTLE_SCOPE_MISMATCH", "faction observation belongs to another record");
      candidate.simulationTime = caps?.simulationTime;
    }
    const registryPlatforms = sideViews.size
      ? [...new Map([...sideViews.values()].flatMap(value => value.platforms).map(platform => [String(platform.agentId ?? platform.id ?? ""), platform])).values()]
      : snapshot.platforms;
    this.registry.refresh(registryPlatforms);
    if (!this.#catalogJob && this.gateway.getExecutorCatalog && this.gateway.getExecutorContract && Date.now() - this.#catalogRefreshAt >= 5000) {
      this.#catalogJob = this.#refreshCatalog().finally(() => { this.#catalogJob = undefined; });
    }
    // Initial admission needs a catalog. Later refreshes cannot stall world
    // ingestion or command reconciliation.
    if (!this.#catalog) await this.#catalogJob;
    if (this.#closed) return;
    this.#live = true;
    const catalog = this.#catalog ?? { catalogVersion: "unavailable", etag: "unavailable", view: "flat" as const, executors: [] };
    for (const [id, faction] of this.factions) {
      faction.refreshCatalog(catalog, this.#contracts);
      faction.observe(projectFactionView({ snapshot: sideViews.get(id) ?? snapshot, registry: this.registry, factionId: id, battleRunId: this.battleRunId,
        commandIds: new Set(faction.execution?.list().map((i) => i.command.commandId)) }), observedAtMs);
      faction.execution?.pump(); faction.plan();
    }
    this.persist();
  }
  async #refreshCatalog(): Promise<void> {
      try {
        const catalog = await this.gateway.getExecutorCatalog!({ view: "flat", scope: "available" });
        if (this.#closed) return;
        if (!this.#catalog || catalog.etag !== this.#catalog.etag || catalog.catalogVersion !== this.#catalog.catalogVersion) {
          const items = (catalog.executors ?? catalog.nodes?.flatMap((n) => n.children) ?? []).filter((i) => this.registry.owner(i.agentId ?? i.agentInstanceId ?? ""));
          if (items.length > 4096) throw new FactionError("CATALOG_LIMIT_EXCEEDED", "more than 4096 owned executors"); const contracts: ExecutorContract[] = [];
          for (let start = 0; start < items.length; start += 8) {
            contracts.push(...await Promise.all(items.slice(start, start + 8).map((i) => this.gateway.getExecutorContract!(i.executorId))));
            if (this.#closed) return;
          }
          this.#contracts = contracts;
        }
        this.#catalog = catalog; this.#catalogRefreshAt = Date.now();
      } catch (error) { this.#catalog = undefined; this.#contracts = []; this.#error(error); }
  }
  async stopFaction(id: string): Promise<void> {
    if (this.#controlBusy.has(id)) throw new FactionError("CONTROLLER_BUSY", id);
    this.#controlBusy.add(id);
    try {
      const faction = this.faction(id); faction.stop(); this.persist();
      if (this.input.mode === "active" && !this.#invalidated) {
        const binding = this.#bindings[id];
        if (!binding) return;
        const response = await this.#control({ op: "revoke", factionId: id, expectedEpoch: binding.controllerEpoch }) as { controllerEpoch: number };
        binding.controllerEpoch = response.controllerEpoch; this.persist();
      }
    } finally { this.#controlBusy.delete(id); }
  }
  async startFaction(id: string): Promise<void> {
    if (this.#stopped || this.#invalidated) throw new FactionError("BATTLE_STOPPED", this.battleRunId);
    if (this.#controlBusy.has(id)) throw new FactionError("CONTROLLER_BUSY", id);
    this.#controlBusy.add(id);
    try {
      const old = this.faction(id); if (!old.contracts.length) throw new FactionError("NO_PLANNING_AGENT", `faction ${id} has no bound Agent Workspace`);
      if (old.running) throw new FactionError("CONTROLLER_BUSY", id);
      await old.waitForPlanning(); await old.execution?.idle();
      if (this.input.mode === "active") {
        const inspection = await this.#control({ op: "inspect" }) as { bindings: Record<string, { controllerEpoch: number }> };
        this.#bindings[id] = runtimeControllerBindingSchema.parse(await this.#control({ op: "acquire", factionId: id, expectedEpoch: inspection.bindings[id]?.controllerEpoch ?? 0, runtimeSessionId: randomUUID() }));
      }
      this.#makeFaction(id, { ...old.exportState(), running: true }); this.persist(); await this.tick();
    } finally { this.#controlBusy.delete(id); }
  }
  #invalidate(reason: string) {
    this.#invalidated = true; this.#live = false; for (const faction of this.factions.values()) faction.stop(); this.#errors.push(reason); this.persist();
  }
  async stop(): Promise<void> {
    if (this.#stopped) return;
    this.#live = false;
    for (const faction of this.factions.values()) faction.stop(); this.persist();
    const stopped = await Promise.allSettled([...this.factions.keys()].map((id) => this.stopFaction(id)));
    for (const result of stopped) if (result.status === "rejected") this.#error(result.reason);
    this.#stopped = true;
    await this.#tick?.catch(() => undefined);
    await Promise.all([...this.factions.values()].map((f) => f.execution?.idle())); this.persist();
    // Outstanding commands still reconcile. Transport closes only after release
    // or process shutdown; shadow sessions have no such outstanding work.
    if (!this.locks.active().length) { if (this.#timer) clearInterval(this.#timer); this.#subscription?.close(); this.gateway.close?.(); }
  }
  /** Process shutdown preserves running flags; recovery fences epochs before new work. */
  async close(): Promise<void> {
    this.#closingRunning = new Map([...this.factions].map(([id, f]) => [id, f.running]));
    this.#closed = true; this.persist(); this.#live = false; if (this.#timer) clearInterval(this.#timer);
    for (const faction of this.factions.values()) faction.stop();
    this.#subscription?.close(); await this.#tick?.catch(() => undefined);
    await Promise.all([...this.factions.values()].map(f => f.waitForPlanning()));
    await Promise.all([...this.factions.values()].map((f) => f.execution?.idle())); this.persist(); this.gateway.close?.();
  }
  async abandonInvalidatedRun(): Promise<void> {
    if (!this.#invalidated) throw new FactionError("BATTLE_STATE_CONFLICT", "only invalidated runs can be archived");
    const caps = await this.gateway.getRuntimeCapabilities!();
    await this.#control({ op: "abandon_invalidated", expectedEngineBootId: caps.engineBootId });
    await Promise.all([...this.factions.values()].map((f) => f.execution?.idle()));
    for (const faction of this.factions.values()) {
      faction.execution?.abandonTerminatedEngineRun(); faction.missions.invalidate("ENGINE_RUN_TERMINATED");
    }
    this.#archived = true; this.#stopped = true; this.persist();
    if (this.#timer) clearInterval(this.#timer); this.#subscription?.close(); this.gateway.close?.();
  }
  async release(): Promise<void> {
    if (this.#archived || this.#released) return;
    if (!this.#stopped || this.locks.active().length) throw new FactionError("COMMAND_IN_FLIGHT", "stop and reconcile commands before release");
    if (this.input.mode === "active") await this.#control({ op: "release" });
    this.#released = true; this.#live = false; this.persist();
  }
  state() {
    return { recordSig: this.recordSig, battleRunId: this.battleRunId, mode: this.input.mode,
      status: this.#released ? "released" : this.#archived ? "archived" : this.#invalidated ? "invalidated" : this.#stopped ? "stopped" : !this.#live ? "waiting_for_engine" : "running",
      durability: this.options.store ? "sqlite" : "memory_only", activeExecutionAvailable: this.input.mode === "active" && this.#live && !this.#stopped && !this.#invalidated,
      simulationClockAvailable: this.#capabilities?.simulationTime !== undefined, factions: this.registry.definitions(),
      workspaceBindings: structuredClone(this.input.workspaceBindings ?? []),
      connection: this.input.connection ? { ...this.input.connection } : null,
      resources: this.locks.list(), diagnostics: [...this.#errors] };
  }
  #error(error: unknown): void { this.#errors.push(error instanceof Error ? error.message : String(error)); this.#errors = this.#errors.slice(-100); }
}

export class BattleRuntimeManager {
  readonly workspaces: AgentWorkspaceLibrary;
  #battle?: BattleRuntime;
  #starting = false;
  #closed = false;
  #recoveryErrors: string[] = [];
  constructor(private createGateway: (recordSig: string, connection?: V1Connection, providerEndpoint?: string) => Gateway, private provider: AgentLoopLlmProvider,
    private options: Omit<BattleOptions, "saved"> = {}) { this.workspaces = new AgentWorkspaceLibrary(options.workspaceRoot, options.store); }
  async recover(): Promise<void> {
    const saved = this.options.store?.all<BattleSavedState>().filter((s) => !s.archived && !s.released).at(-1);
    if (!saved || this.#battle) return;
    this.#recoveryErrors = [];
    try { await this.#start(saved.input, saved); } catch (error) { this.#recoveryErrors.push(String(error)); }
  }
  async start(raw: BattleStartInput): Promise<BattleRuntime> {
    const input = battleStartSchema.parse(raw);
    const bindings = [...input.workspaceBindings, ...input.factionWorkspaces];
    if (new Set(bindings.map(binding => binding.factionId)).size !== bindings.length)
      throw new FactionError("INVALID_AGENT_CONTRACT", "each faction may bind only one workspace");
    for (const binding of bindings) if (!input.factions.some(faction => faction.factionId === binding.factionId))
      throw new FactionError("FACTION_REQUIRED", `unregistered faction ${binding.factionId}`);
    for (const binding of input.workspaceBindings) {
      const snapshot = this.workspaces.get(binding.workspaceId);
      for (const agent of snapshot.agents) {
        if (agent.factionId && agent.factionId !== binding.factionId) throw new FactionError("CROSS_FACTION_CONTROL_DENIED", "workspace contract faction differs from its selected binding");
        input.agents.push({ ...agent, factionId: binding.factionId });
      }
    }
    for (const workspace of input.factionWorkspaces) {
      const path = await realpath(workspace.path);
      if (this.options.workspaceRoot) {
        const root = await realpath(this.options.workspaceRoot); const child = relative(root, path);
        if (child === ".." || child.startsWith("../") || isAbsolute(child)) throw new FactionError("WORKSPACE_SCOPE_DENIED", "workspace is outside configured root");
      }
      const loaded = await loadAgentContracts(path);
      if (loaded.errors.length || !loaded.contracts.length) throw new FactionError("INVALID_AGENT_CONTRACT", JSON.stringify(loaded.errors));
      for (const agent of loaded.contracts) {
        if (agent.factionId && agent.factionId !== workspace.factionId) throw new FactionError("CROSS_FACTION_CONTROL_DENIED", "workspace contract faction differs from its selected binding");
        input.agents.push({ ...agent, factionId: workspace.factionId });
      }
    }
    input.factionWorkspaces = []; // Freeze reviewed contracts in the durable battle snapshot.
    return this.#start(battleStartSchema.parse(input));
  }
  async #start(input: z.infer<typeof battleStartSchema>, saved?: BattleSavedState): Promise<BattleRuntime> {
    if (this.#closed) throw new FactionError("BATTLE_STOPPED", "manager closed");
    if (this.#starting || (this.#battle && !["stopped", "archived", "released"].includes(this.#battle.state().status))) throw new FactionError("ENGINE_BINDING_BUSY", "stop the current battle before rebinding this V1 engine");
    this.#starting = true;
    let gateway: Gateway | undefined;
    let candidate: BattleRuntime | undefined;
    try {
      if (this.#battle) await this.#battle.release();
      gateway = this.createGateway(input.recordSig, input.connection, input.providerEndpoint);
      candidate = new BattleRuntime(input, gateway, this.provider, { ...this.options, saved });
      await candidate.start(); if (this.#closed) throw new FactionError("BATTLE_STOPPED", "manager closed during start");
      this.#battle = candidate; return candidate;
    } catch (error) { await candidate?.close(); gateway?.close?.(); throw error; }
    finally { this.#starting = false; }
  }
  get(id: string): BattleRuntime {
    if (!this.#battle || this.#battle.battleRunId !== id) throw new FactionError("BATTLE_NOT_FOUND", id); return this.#battle;
  }
  list() { return this.#battle ? [this.#battle.state()] : []; }
  recoveryErrors() { return [...this.#recoveryErrors]; }
  protected() { return this.#starting || (this.#battle?.input.mode === "active" && !["released", "archived"].includes(this.#battle.state().status)); }
  async close() { this.#closed = true; await this.#battle?.close(); }
}
