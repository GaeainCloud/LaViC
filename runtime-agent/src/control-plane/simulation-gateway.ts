import { randomUUID } from "node:crypto";
import { URL } from "node:url";

import {
  runtimeAgentConfigSchema,
  runtimeEventSchema,
  runtimeSnapshotSchema,
  type AuditTickRequest,
  type BatchDispatchRequest,
  type BatchDispatchResponse,
  type RuntimeAgentConfig,
  type RuntimeEvent,
  type RuntimeSnapshot,
} from "../schemas/runtime.js";
import {
  agentCommandEventsResponseSchema,
  agentCommandStatusSchema,
  agentCommandValidationResultSchema,
  executorCatalogResponseSchema,
  executorContractSchema,
  type AgentCommand,
  type AgentCommandEvent,
  type AgentCommandStatus,
  type AgentCommandValidationResult,
  type ExecutorCatalogResponse,
  type ExecutorContract,
} from "./agent-command.js";
import { runtimeCapabilitiesSchema, type RuntimeCapabilities } from "./runtime-control.js";
import type { ControlPlaneGateway } from "./client.js";

const PROTOCOL_VERSION = "1.0" as const;

type GatewayErrorBody = {
  code?: string;
  message?: string;
  retryable?: boolean;
  nextStep?: string;
  traceId?: string;
  commandId?: string;
};

type BindingState = {
  runId: string;
  runFingerprint: string;
  engineInstanceId: string;
  sideId: string;
  contextRef?: string;
  observationVersion?: string;
  controllerEpoch?: number;
  credential?: string;
};

export class SimulationGatewayRequestError extends Error {
  constructor(readonly status: number, readonly body: GatewayErrorBody) {
    super(`${body.code ?? "GATEWAY_ERROR"}: ${body.message ?? `HTTP ${status}`}`);
  }
}

/** Platform-neutral v1 client. It deliberately contains no Gaeactor endpoint,
 * field conversion, action keyword, or native credential construction. */
export class SimulationGatewayClient implements ControlPlaneGateway {
  readonly #baseUrl: URL;
  readonly #requestTimeoutMs: number;
  readonly #reconnectDelayMs: number;
  #runId?: string;
  #runFingerprint?: string;
  #engineInstanceId?: string;
  #simulationTime?: number;
  #bindings = new Map<string, BindingState>();
  #commandSides = new Map<string, string>();

  get baseUrl(): string { return this.#baseUrl.toString(); }

  constructor(config: RuntimeAgentConfig["controlPlane"]) {
    const parsed = runtimeAgentConfigSchema.shape.controlPlane.parse(config);
    this.#baseUrl = new URL(parsed.baseUrl);
    this.#requestTimeoutMs = parsed.requestTimeoutMs;
    this.#reconnectDelayMs = parsed.reconnectDelayMs;
  }

  async handshake() {
    const payload = await this.#requestJson("/v1/handshake?versions=1.0");
    if (payload.protocolVersion !== PROTOCOL_VERSION) {
      throw new Error(`INCOMPATIBLE_PROTOCOL: expected ${PROTOCOL_VERSION}`);
    }
    this.#engineInstanceId = string(payload.engineInstanceId) ?? this.#engineInstanceId;
    this.#simulationTime = finite(payload.simulationTime) ?? this.#simulationTime;
    return payload;
  }

  async getRuntimeCapabilities(): Promise<RuntimeCapabilities> {
    const handshake = await this.handshake();
    const caps = record(handshake.capabilities);
    const supported = (name: string) => record(caps[name]).supported === true;
    return runtimeCapabilitiesSchema.parse({
      protocolVersion: 1,
      factionGuard: supported("factionGuard"),
      atomicCommandReservation: supported("atomicReservation"),
      persistentCommands: supported("strictLiveObservation") && supported("controllerEpoch") &&
        supported("durableCommands") && supported("authoritativeStatus") && supported("retireIfAbsent") &&
        supported("settleOrEquivalent") && supported("eventReplay"),
      engineBootId: string(handshake.engineInstanceId) ?? "unavailable",
      battleRunId: string(handshake.engineRunId) ?? null,
      recordSig: string(handshake.runFingerprint) ?? null,
      battleValid: handshake.battleValid === true,
      simulationTime: finite(handshake.simulationTime),
      cancelSupported: supported("cancel"),
    });
  }

  async runtimeControl(request: Record<string, unknown>, credential: string): Promise<Record<string, unknown>> {
    const operation = String(request.op ?? "");
    const runId = string(request.battleRunId) ?? this.#runId;
    if (!runId) throw new Error("RUN_BINDING_REQUIRED: battleRunId is missing");
    this.#runId = runId;
    if (operation === "bind") {
      const factions = Array.isArray(request.factions) ? request.factions.map(record) : [];
      const sideId = string(factions[0]?.factionId) ?? "runtime";
      const runFingerprint = string(request.recordSig) ?? this.#runFingerprint ?? runId;
      const response = await this.#requestJson(`/v1/runs/${encodeURIComponent(runId)}/bind`, {
        method: "POST",
        credential,
        body: {
          protocolVersion: PROTOCOL_VERSION,
          sideId,
          runFingerprint,
          mode: "active",
          factions,
          traceId: randomUUID(),
        },
      });
      this.#runId = runId;
      this.#runFingerprint = string(response.runFingerprint) ?? runFingerprint;
      this.#engineInstanceId = string(response.engineInstanceId);
      for (const faction of factions) {
        const factionId = string(faction.factionId);
        if (factionId) this.#bindings.set(factionId, { runId, runFingerprint: this.#runFingerprint,
          engineInstanceId: this.#engineInstanceId ?? "unavailable", sideId: factionId });
      }
      return response;
    }
    if (operation === "retire_if_absent") {
      const command = record(request.command);
      const context = record(command.runtimeContext);
      const commandId = String(command.commandId ?? "");
      const sideId = string(context.factionId) ?? string(context.sideId) ?? this.#firstSide();
      return this.#requestJson(`/v1/runs/${encodeURIComponent(runId)}/commands/${encodeURIComponent(commandId)}/retire-if-absent`, {
        method: "POST", credential, body: { protocolVersion: PROTOCOL_VERSION, sideId,
          controllerEpoch: finite(context.controllerEpoch) ?? 1, traceId: randomUUID(),
          command: this.#portableCommand(command as AgentCommand) },
      });
    }
    if (operation === "settle") {
      const commandId = String(request.commandId ?? "");
      const sideId = string(request.factionId) ?? this.#commandSides.get(commandId) ?? this.#firstSide();
      const binding = this.#bindings.get(sideId);
      return this.#requestJson(`/v1/runs/${encodeURIComponent(runId)}/commands/${encodeURIComponent(commandId)}/settle`, {
        method: "POST", credential, body: { protocolVersion: PROTOCOL_VERSION, sideId,
          controllerEpoch: binding?.controllerEpoch ?? 1, traceId: randomUUID() },
      });
    }
    if (!["inspect", "acquire", "revoke", "release"].includes(operation)) {
      throw new Error(`UNSUPPORTED_CONTROL_OPERATION: ${operation}`);
    }
    const sideId = string(request.factionId);
    const response = await this.#requestJson(`/v1/runs/${encodeURIComponent(runId)}/control/${operation}`, {
      method: "POST", credential, body: { protocolVersion: PROTOCOL_VERSION, sideId,
        expectedEpoch: request.expectedEpoch, runtimeSessionId: request.runtimeSessionId, traceId: randomUUID() },
    });
    if (operation === "acquire" && sideId) {
      const binding = this.#bindings.get(sideId) ?? { runId, runFingerprint: this.#runFingerprint ?? runId,
        engineInstanceId: this.#engineInstanceId ?? "unavailable", sideId };
      binding.controllerEpoch = finite(response.controllerEpoch);
      binding.credential = string(response.credential);
      this.#bindings.set(sideId, binding);
    }
    return response;
  }

  async getCapabilities(): Promise<Record<string, unknown>> { return this.handshake(); }

  async getSnapshot(input: { recordSig: string; view?: "compact" | "full" }): Promise<RuntimeSnapshot> {
    const runId = this.#runId ?? input.recordSig;
    const sideId = this.#bindings.keys().next().value ?? "readonly";
    return this.#readObservation(runId, input.recordSig, sideId, this.#bindings.get(sideId)?.credential);
  }

  async getFactionSnapshot(input: { recordSig: string; factionId: string; credential: string; view?: "compact" | "full" }): Promise<RuntimeSnapshot> {
    return this.#readObservation(this.#runId ?? input.recordSig, input.recordSig, input.factionId, input.credential);
  }

  async #readObservation(runId: string, runFingerprint: string, sideId: string, credential?: string): Promise<RuntimeSnapshot> {
    const search = new URLSearchParams({ sideId, runFingerprint, strictLive: "true", maxAgeMs: "5000" });
    const response = await this.#requestJson(`/v1/runs/${encodeURIComponent(runId)}/observation?${search}`, { credential });
    const binding = this.#bindings.get(sideId);
    if (binding) {
      binding.contextRef = string(response.contextRef);
      binding.observationVersion = string(response.observationVersion);
      binding.engineInstanceId = string(response.engineInstanceId) ?? binding.engineInstanceId;
    }
    this.#engineInstanceId = string(response.engineInstanceId) ?? this.#engineInstanceId;
    this.#simulationTime = finite(response.observedAtSimTime) ?? this.#simulationTime;
    return runtimeSnapshotSchema.parse(response.observation);
  }

  async getExecutorCatalog(input: { agentId?: string; scope?: "available" | "all"; view?: "flat" | "tree" } = {}): Promise<ExecutorCatalogResponse> {
    const runId = this.#requiredRunId(); const search = new URLSearchParams();
    if (input.agentId) search.set("actorId", input.agentId);
    const response = await this.#requestJson(`/v1/runs/${encodeURIComponent(runId)}/actions?${search}`);
    return executorCatalogResponseSchema.parse(response);
  }

  async getExecutorContract(executorId: string): Promise<ExecutorContract> {
    const response = await this.#requestJson(`/v1/runs/${encodeURIComponent(this.#requiredRunId())}/actions/${encodeURIComponent(executorId)}`);
    return executorContractSchema.parse(response);
  }

  async validateAgentCommand(command: AgentCommand, credential?: string): Promise<AgentCommandValidationResult> {
    const { runId, request } = this.#commandRequest(command, false);
    const response = await this.#requestJson(`/v1/runs/${encodeURIComponent(runId)}/actions/check`, {
      method: "POST", credential, body: request,
    });
    return agentCommandValidationResultSchema.parse(response);
  }

  async submitAgentCommand(command: AgentCommand, credential?: string): Promise<AgentCommandStatus> {
    const { runId, request } = this.#commandRequest(command, true);
    this.#commandSides.set(command.commandId, command.runtimeContext!.factionId);
    const response = await this.#requestJson(`/v1/runs/${encodeURIComponent(runId)}/commands`, {
      method: "POST", credential, body: request,
    });
    return agentCommandStatusSchema.parse(response);
  }

  async getAgentCommandStatus(commandId: string, credential?: string): Promise<AgentCommandStatus> {
    try {
      const response = await this.#requestJson(`/v1/runs/${encodeURIComponent(this.#requiredRunId())}/commands/${encodeURIComponent(commandId)}`, { credential });
      return agentCommandStatusSchema.parse(response);
    } catch (error) {
      if (error instanceof SimulationGatewayRequestError && error.body.code === "COMMAND_NOT_FOUND") {
        return agentCommandStatusSchema.parse({ accepted: false, commandId, state: "timeout",
          message: error.body.message, errors: [{ code: "command_not_found", message: error.body.message ?? "command not found" }] });
      }
      throw error;
    }
  }

  async getAgentCommandEvents(commandId: string, credential?: string): Promise<AgentCommandEvent[]> {
    const response = await this.#requestJson(`/v1/runs/${encodeURIComponent(this.#requiredRunId())}/commands/${encodeURIComponent(commandId)}/events`, { credential });
    return agentCommandEventsResponseSchema.parse(response).events;
  }

  async healthCheck(): Promise<{ ok: boolean; error?: string }> {
    try { await this.#requestJson("/v1/health/live"); return { ok: true }; }
    catch (error) { return { ok: false, error: error instanceof Error ? error.message : String(error) }; }
  }

  async activeReadiness(): Promise<{ ok: boolean; error?: string }> {
    try { const result = await this.#requestJson("/v1/health/ready");
      return result.readyForActive === true ? { ok: true } : { ok: false, error: "ACTIVE_UNSUPPORTED" }; }
    catch (error) { return { ok: false, error: error instanceof Error ? error.message : String(error) }; }
  }

  subscribeEvents(options: { recordSig: string; onEvent: (event: RuntimeEvent) => void; onError?: (error: Error) => void }) {
    let closed = false; let timer: NodeJS.Timeout | undefined; const cursors = new Map<string, string>();
    const poll = async () => {
      if (closed) return;
      try {
        const runId = this.#runId ?? options.recordSig;
        for (const sideId of this.#bindings.size > 0 ? this.#bindings.keys() : ["readonly"]) {
          const cursor = cursors.get(sideId) ?? "0";
          const search = new URLSearchParams({ sideId, after: cursor, pageSize: "100" });
          const page = await this.#requestJson(`/v1/runs/${encodeURIComponent(runId)}/events?${search}`,
            { credential: this.#bindings.get(sideId)?.credential });
          for (const raw of Array.isArray(page.events) ? page.events : []) options.onEvent(runtimeEventSchema.parse(raw));
          cursors.set(sideId, string(page.nextCursor) ?? cursor);
        }
      } catch (error) { options.onError?.(error instanceof Error ? error : new Error(String(error))); }
      if (!closed) timer = setTimeout(poll, this.#reconnectDelayMs);
    };
    void poll();
    return { close: () => { closed = true; if (timer) clearTimeout(timer); } };
  }

  async getCommandSchema(name: string): Promise<Record<string, unknown>> {
    return this.#requestJson(`/v1/runs/${encodeURIComponent(this.#requiredRunId())}/actions/${encodeURIComponent(name)}`);
  }

  async dispatchBatch(_input: BatchDispatchRequest): Promise<BatchDispatchResponse> {
    throw new Error("ACTIVE_UNSUPPORTED: legacy batch dispatch is not part of SimulationGateway v1");
  }

  async auditTick(_input: AuditTickRequest): Promise<Record<string, unknown>> {
    return { status: "not_transmitted", reason: "decision audit remains runtime-owned" };
  }

  #commandRequest(command: AgentCommand, submitting: boolean) {
    const context = command.runtimeContext;
    if (!context) throw new Error("COMMAND_CONTEXT_REQUIRED");
    const sideId = context.factionId;
    const binding = this.#bindings.get(sideId);
    if (!binding?.contextRef || !binding.observationVersion) throw new Error("FRESH_OBSERVATION_REQUIRED");
    const deadline = this.#simulationTime !== undefined ? this.#simulationTime + 15 : undefined;
    if (submitting && deadline === undefined) throw new Error("SIMULATION_TIME_REQUIRED");
    return { runId: context.battleRunId, request: {
      ...this.#portableCommand(command),
      observationVersion: binding.observationVersion,
      contextRef: binding.contextRef,
      ...(submitting ? { engineInstanceId: binding.engineInstanceId, controllerEpoch: context.controllerEpoch,
        deadlineSimTime: deadline } : {}),
    } };
  }

  #portableCommand(command: AgentCommand) {
    const context = command.runtimeContext;
    if (!context) throw new Error("COMMAND_CONTEXT_REQUIRED");
    if (!command.agentId || !command.contractId || !command.contractDigest) throw new Error("COMMAND_CONTRACT_REQUIRED");
    return {
      protocolVersion: PROTOCOL_VERSION,
      sideId: context.factionId,
      commandId: command.commandId,
      actorId: command.agentId,
      actionId: command.executorId,
      contractId: command.contractId,
      contractDigest: command.contractDigest,
      params: command.params,
      approval: command.approval,
      traceId: command.traceId ?? randomUUID(),
      runFingerprint: context.recordSig,
      controllerSessionId: context.runtimeSessionId,
      controllerEpoch: context.controllerEpoch,
      missionGoalId: context.missionGoalId,
      taskGoalId: context.taskGoalId,
      taskGoalRevision: context.taskGoalRevision,
      invocationId: context.invocationId,
      ownershipRevision: context.ownershipRevision,
      expectedEntityRevisions: context.expectedEntityRevisions,
      validUntilWallTime: context.validUntilWallTime,
    };
  }

  #firstSide(): string {
    return this.#bindings.keys().next().value ?? "runtime";
  }

  #requiredRunId(): string {
    if (!this.#runId) throw new Error("RUN_BINDING_REQUIRED");
    return this.#runId;
  }

  async #requestJson(pathName: string, init: { method?: string; body?: unknown; credential?: string } = {}): Promise<Record<string, unknown>> {
    const controller = new AbortController(); const timeout = setTimeout(() => controller.abort(), this.#requestTimeoutMs);
    const traceId = randomUUID();
    try {
      const response = await fetch(new URL(pathName, this.#baseUrl), {
        method: init.method ?? "GET",
        headers: { "content-type": "application/json", "x-trace-id": traceId,
          ...(init.credential ? { authorization: `Bearer ${init.credential}` } : {}) },
        body: init.body === undefined ? undefined : JSON.stringify(init.body),
        signal: controller.signal,
      });
      const text = await response.text();
      const body = text ? JSON.parse(text) as Record<string, unknown> : {};
      if (!response.ok) throw new SimulationGatewayRequestError(response.status, body);
      return body;
    } catch (error) {
      if (error instanceof SimulationGatewayRequestError) throw error;
      if (error instanceof Error && error.name === "AbortError") {
        throw new SimulationGatewayRequestError(504, { code: "DELIVERY_UNKNOWN", message: "gateway request timed out",
          retryable: true, nextStep: "query status with the same commandId", traceId });
      }
      throw error;
    } finally { clearTimeout(timeout); }
  }
}

function record(value: unknown): Record<string, unknown> {
  return value && typeof value === "object" && !Array.isArray(value) ? value as Record<string, unknown> : {};
}
function string(value: unknown): string | undefined { return typeof value === "string" && value.length > 0 ? value : undefined; }
function finite(value: unknown): number | undefined { return typeof value === "number" && Number.isFinite(value) ? value : undefined; }
