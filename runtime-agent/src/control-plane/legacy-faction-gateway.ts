import type { ControlPlaneGateway } from "./client.js";
import type { AgentCommand } from "./agent-command.js";
import type { RuntimeEvent, RuntimeSnapshot } from "../schemas/runtime.js";
import { FactionError, FactionRegistry, type FactionRunScope } from "../runtime/faction-registry.js";
import { projectFactionView } from "../runtime/faction-view-projector.js";
import { guardFactionCommand } from "./v1-dispatch-guard.js";

function record(value: unknown): Record<string, unknown> {
  return value && typeof value === "object" && !Array.isArray(value) ? value as Record<string, unknown> : {};
}

const visibleEventFields = ["sourceAgentId", "observedBy", "sensorId", "detectedBy", "agentId",
  "targetId", "entityId", "observedEntityId", "eventType", "eventTypeName", "simTime", "observedAt", "receivedAt",
  "eventSequence", "canonicalTargetId", "semanticId", "fireSourceId", "targetName", "targetType",
  "targetRole", "identityStatus", "identitySource", "identityRevision", "discoveryStatus",
  "semanticTags", "targetAliases",
  "ewSuppressed", "radarScanState", "suppressionSourceAgentId",
  "effectState", "effectSourceAgentId", "effectReason", "effect", "engineStatus",
  "confidence", "quality", "location", "position", "distance", "state", "status",
  "commandId", "effectCommandId", "taskGoalId", "reason"] as const;
function visibleEventPayload(payload: Record<string, unknown>): Record<string, unknown> {
  const entries: Array<[string, unknown]> = [];
  for (const field of visibleEventFields) {
    const value = payload[field];
    if ((field === "location" || field === "position") && value && typeof value === "object" && !Array.isArray(value)) {
      const position = value as Record<string, unknown>;
      entries.push([field, Object.fromEntries(["lon", "lat", "alt", "longitude", "latitude", "height", "x", "y", "z"]
        .filter(key => typeof position[key] === "number" && Number.isFinite(position[key]))
        .map(key => [key, position[key]]))]);
      continue;
    }
    if ((field === "semanticTags" || field === "targetAliases") && Array.isArray(value)) {
      const values = value.filter((entry): entry is string => typeof entry === "string")
        .map((entry) => entry.trim()).filter(Boolean).slice(0, 12);
      if (values.length > 0) entries.push([field, values]);
      continue;
    }
    if (typeof value === "string" || typeof value === "number" || typeof value === "boolean") entries.push([field, value]);
  }
  return Object.fromEntries(entries);
}

/** A hard information and command boundary around the original RuntimeManager. */
export class LegacyFactionGateway implements ControlPlaneGateway {
  #view?: RuntimeSnapshot;
  #commands = new Set<string>();
  #active = true;
  constructor(
    private readonly upstream: ControlPlaneGateway,
    private readonly registry: FactionRegistry,
    readonly scope: FactionRunScope,
    private readonly getRawSnapshot: () => Promise<RuntimeSnapshot>,
  ) {}

  close(): void { this.#active = false; }
  private assertActive(): void {
    if (!this.#active) throw new FactionError("RUNTIME_SESSION_STALE", "faction session has been replaced");
  }

  private owned(id: unknown): boolean {
    return typeof id === "string" && this.registry.owner(id) === this.scope.factionId;
  }

  private assertActor(id: unknown): asserts id is string {
    if (!this.owned(id)) throw new FactionError("CROSS_FACTION_CONTROL_DENIED", `instance ${String(id)} is not owned by ${this.scope.factionId}`);
  }

  async getSnapshot(input: { recordSig: string; view?: "compact" | "full" }): Promise<RuntimeSnapshot> {
    this.assertActive();
    if (input.recordSig !== this.scope.recordSig) throw new FactionError("BATTLE_SCOPE_MISMATCH", "recordSig changed");
    const raw = await this.getRawSnapshot();
    if (raw.recordSig !== input.recordSig) throw new FactionError("BATTLE_SCOPE_MISMATCH", "engine returned another recordSig");
    this.#view = projectFactionView({ snapshot: raw, registry: this.registry, factionId: this.scope.factionId,
      battleRunId: this.scope.battleRunId, commandIds: this.#commands });
    return structuredClone(this.#view);
  }

  async getExecutorCatalog(input?: Parameters<NonNullable<ControlPlaneGateway["getExecutorCatalog"]>>[0]) {
    const catalog = await this.upstream.getExecutorCatalog?.(input);
    if (!catalog) throw new FactionError("EXECUTOR_CATALOG_UNAVAILABLE", "V1 executor catalog unavailable");
    const visible = <T extends { agentId?: string; agentInstanceId?: string }>(items: T[]) =>
      items.filter(item => this.owned(item.agentId ?? item.agentInstanceId));
    return { ...catalog, executors: catalog.executors ? visible(catalog.executors) : undefined,
      nodes: catalog.nodes?.map(node => ({ ...node, children: visible(node.children) })).filter(node => node.children.length) };
  }

  async getExecutorContract(executorId: string) {
    const contract = await this.upstream.getExecutorContract?.(executorId);
    if (!contract) throw new FactionError("EXECUTOR_CONTRACT_UNAVAILABLE", executorId);
    this.assertActor(contract.agentId ?? contract.agentInstanceId);
    return contract;
  }

  private async checkCommand(command: AgentCommand): Promise<void> {
    this.assertActive();
    this.assertActor(command.agentId);
    const contract = await this.getExecutorContract(command.executorId);
    const view = this.#view ?? await this.getSnapshot({ recordSig: this.scope.recordSig });
    guardFactionCommand({ scope: this.scope, registry: this.registry, command, contract, view,
      expectedOwnershipRevision: this.registry.revision() });
    this.assertActive();
  }

  async validateAgentCommand(command: AgentCommand, credential?: string) {
    await this.checkCommand(command);
    if (!this.upstream.validateAgentCommand) throw new FactionError("COMMAND_PROTOCOL_UNAVAILABLE", "V1 validation unavailable");
    return this.upstream.validateAgentCommand(command, credential);
  }

  async submitAgentCommand(command: AgentCommand, credential?: string) {
    await this.checkCommand(command);
    if (!this.upstream.submitAgentCommand) throw new FactionError("COMMAND_PROTOCOL_UNAVAILABLE", "V1 submit unavailable");
    this.#commands.add(command.commandId);
    return this.upstream.submitAgentCommand(command, credential);
  }

  async getAgentCommandStatus(commandId: string, credential?: string) {
    if (!this.#commands.has(commandId)) throw new FactionError("CROSS_FACTION_CONTROL_DENIED", "command belongs to another faction");
    if (!this.upstream.getAgentCommandStatus) throw new FactionError("COMMAND_PROTOCOL_UNAVAILABLE", "status unavailable");
    return this.upstream.getAgentCommandStatus(commandId, credential);
  }

  async getAgentCommandEvents(commandId: string, credential?: string) {
    if (!this.#commands.has(commandId)) throw new FactionError("CROSS_FACTION_CONTROL_DENIED", "command belongs to another faction");
    if (!this.upstream.getAgentCommandEvents) throw new FactionError("COMMAND_PROTOCOL_UNAVAILABLE", "events unavailable");
    return this.upstream.getAgentCommandEvents(commandId, credential);
  }

  async dispatchBatch(input: Parameters<ControlPlaneGateway["dispatchBatch"]>[0]) {
    this.assertActive();
    if (input.recordSig !== this.scope.recordSig) throw new FactionError("BATTLE_SCOPE_MISMATCH", "recordSig changed");
    for (const command of input.commands) {
      const payload = record(command.payload);
      this.assertActor(payload.agentId ?? payload.engineAgentId);
    }
    for (const command of input.commands) this.#commands.add(command.commandId);
    return this.upstream.dispatchBatch(input);
  }

  async configureAgentRuntime(input: { agentId: string; ncycles?: number; dt?: number }) {
    this.assertActive();
    this.assertActor(input.agentId);
    if (!this.upstream.configureAgentRuntime) throw new FactionError("RUNTIME_TUNING_UNAVAILABLE", "V1 runtime tuning unavailable");
    return this.upstream.configureAgentRuntime(input);
  }

  subscribeEvents(options: { recordSig: string; onEvent: (event: RuntimeEvent) => void; onError?: (error: Error) => void }) {
    if (options.recordSig !== this.scope.recordSig) throw new FactionError("BATTLE_SCOPE_MISMATCH", "recordSig changed");
    return this.upstream.subscribeEvents({ ...options, onEvent: event => {
      const payload = record(event.payload);
      const source = payload.sourceAgentId ?? payload.observedBy ?? payload.sensorId ?? payload.detectedBy ?? payload.agentId;
      if (this.owned(source) || (typeof payload.commandId === "string" && this.#commands.has(payload.commandId))) {
        const targetId = String(payload.targetId ?? payload.entityId ?? "");
        const commandOwned = typeof payload.commandId === "string" && this.#commands.has(payload.commandId);
        if (targetId && this.registry.observedOwner(targetId) === this.scope.factionId && !commandOwned) return;
        const visiblePayload = visibleEventPayload(payload);
        if (payload.identityStatus !== undefined && targetId) {
          const relation = this.registry.relation(this.scope.factionId, this.registry.observedOwner(targetId));
          visiblePayload.affiliation = relation === "hostile" ? "opposing" : relation;
        }
        options.onEvent({ ...event, payload: visiblePayload });
      }
    } });
  }

  async getCapabilities() { return {}; }
  async getCommandSchema(name: string) { return this.upstream.getCommandSchema(name); }
  async healthCheck() { return this.upstream.healthCheck(); }
  async auditTick(input: Parameters<ControlPlaneGateway["auditTick"]>[0]) {
    return this.upstream.auditTick({ ...input,
      sessionId: JSON.stringify([this.scope.recordSig, this.scope.battleRunId, this.scope.factionId, this.scope.runtimeSessionId]) });
  }
}
