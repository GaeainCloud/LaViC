import type { RuntimeCapabilities } from "./runtime-control.js";
import { URL } from "node:url";

import WebSocket from "ws";

import {
  auditTickRequestSchema,
  batchDispatchRequestSchema,
  batchDispatchResponseSchema,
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

type SubscribeOptions = {
  recordSig: string;
  onEvent: (event: RuntimeEvent) => void;
  onError?: (error: Error) => void;
};

type EventSubscription = {
  close: () => void;
};

export interface ControlPlaneGateway {
  getRuntimeCapabilities?(): Promise<RuntimeCapabilities>;
  runtimeControl?(request: Record<string, unknown>, credential: string): Promise<Record<string, unknown>>;
  getExecutorCatalog?(input?: {
    agentId?: string;
    scope?: "available" | "all";
    view?: "flat" | "tree";
  }): Promise<ExecutorCatalogResponse>;
  getExecutorContract?(executorId: string): Promise<ExecutorContract>;
  validateAgentCommand?(command: AgentCommand, credential?: string): Promise<AgentCommandValidationResult>;
  submitAgentCommand?(command: AgentCommand, credential?: string): Promise<AgentCommandStatus>;
  getAgentCommandStatus?(commandId: string, credential?: string): Promise<AgentCommandStatus>;
  getAgentCommandEvents?(commandId: string, credential?: string): Promise<AgentCommandEvent[]>;
  getCapabilities(): Promise<Record<string, unknown>>;
  getCommandSchema(name: string): Promise<Record<string, unknown>>;
  getSnapshot(input: {
    recordSig: string;
    view?: "compact" | "full";
  }): Promise<RuntimeSnapshot>;
  getFactionSnapshot?(input: {
    recordSig: string;
    factionId: string;
    credential: string;
    view?: "compact" | "full";
  }): Promise<RuntimeSnapshot>;
  dispatchBatch(input: BatchDispatchRequest): Promise<BatchDispatchResponse>;
  configureAgentRuntime?(input: {
    agentId: string;
    ncycles?: number;
    dt?: number;
  }): Promise<Record<string, unknown>>;
  auditTick(input: AuditTickRequest): Promise<Record<string, unknown>>;
  subscribeEvents(options: SubscribeOptions): EventSubscription;
  healthCheck(): Promise<{ ok: boolean; error?: string }>;
}

export class ControlPlaneClient implements ControlPlaneGateway {
  #baseUrl: URL;
  #requestTimeoutMs: number;
  #reconnectDelayMs: number;

  get baseUrl(): string {
    return this.#baseUrl.toString();
  }

  constructor(config: RuntimeAgentConfig["controlPlane"]) {
    const parsed = runtimeAgentConfigSchema.shape.controlPlane.parse(config);
    this.#baseUrl = new URL(parsed.baseUrl);
    this.#requestTimeoutMs = parsed.requestTimeoutMs;
    this.#reconnectDelayMs = parsed.reconnectDelayMs;
  }

  async getCapabilities(): Promise<Record<string, unknown>> {
    return this.#requestJson("/runtime/capabilities");
  }

  async getExecutorCatalog(input: {
    agentId?: string;
    scope?: "available" | "all";
    view?: "flat" | "tree";
  } = {}): Promise<ExecutorCatalogResponse> {
    const search = new URLSearchParams();
    if (input.agentId) search.set("agentId", input.agentId);
    if (input.scope) search.set("scope", input.scope);
    if (input.view) search.set("view", input.view);
    const suffix = search.size > 0 ? `?${search.toString()}` : "";
    const payload = await this.#requestJson(`/executors${suffix}`);
    return executorCatalogResponseSchema.parse(payload);
  }

  async getExecutorContract(executorId: string): Promise<ExecutorContract> {
    const payload = await this.#requestJson(
      `/executors/${encodeURIComponent(executorId)}/contract`,
    );
    return executorContractSchema.parse(payload);
  }

  async validateAgentCommand(
    command: AgentCommand,
  ): Promise<AgentCommandValidationResult> {
    const response = await this.#requestJson("/commands/validate", {
      method: "POST",
      body: JSON.stringify(command),
    });
    return agentCommandValidationResultSchema.parse(response);
  }

  async submitAgentCommand(command: AgentCommand): Promise<AgentCommandStatus> {
    const response = await this.#requestJson("/commands", {
      method: "POST",
      body: JSON.stringify(command),
    });
    return agentCommandStatusSchema.parse(response);
  }

  async getAgentCommandStatus(commandId: string): Promise<AgentCommandStatus> {
    const response = await this.#requestJson(
      `/commands/${encodeURIComponent(commandId)}`,
    );
    return agentCommandStatusSchema.parse(response);
  }

  async getAgentCommandEvents(commandId: string): Promise<AgentCommandEvent[]> {
    const response = await this.#requestJson(
      `/commands/${encodeURIComponent(commandId)}/events`,
    );
    return agentCommandEventsResponseSchema.parse(response).events;
  }

  async healthCheck(): Promise<{ ok: boolean; error?: string }> {
    try {
      await this.#requestJson("/runtime/capabilities");
      return { ok: true };
    } catch (error) {
      return { ok: false, error: (error as Error).message };
    }
  }

  async getCommandSchema(name: string): Promise<Record<string, unknown>> {
    return this.#requestJson(`/runtime/schema/commands/${encodeURIComponent(name)}`);
  }

  async getSnapshot(input: {
    recordSig: string;
    view?: "compact" | "full";
  }): Promise<RuntimeSnapshot> {
    const search = new URLSearchParams({
      recordSig: input.recordSig,
      view: input.view ?? "compact",
    });
    const payload = await this.#requestJson(`/runtime/snapshot?${search.toString()}`);
    return runtimeSnapshotSchema.parse(payload);
  }

  async dispatchBatch(
    input: BatchDispatchRequest,
  ): Promise<BatchDispatchResponse> {
    const payload = batchDispatchRequestSchema.parse(input);
    const response = await this.#requestJson("/runtime/dispatch/batch", {
      method: "POST",
      body: JSON.stringify(payload),
    });

    return batchDispatchResponseSchema.parse(response);
  }

  async auditTick(input: AuditTickRequest): Promise<Record<string, unknown>> {
    const payload = auditTickRequestSchema.parse(input);
    return this.#requestJson("/runtime/audit/tick", {
      method: "POST",
      body: JSON.stringify(payload),
    });
  }

  subscribeEvents(options: SubscribeOptions): EventSubscription {
    let socket: WebSocket | undefined;
    let closed = false;
    let reconnectTimer: NodeJS.Timeout | undefined;

    const connect = () => {
      if (closed) {
        return;
      }

      const wsUrl = new URL(
        `/runtime/events/${encodeURIComponent(options.recordSig)}`,
        this.#baseUrl,
      );
      wsUrl.protocol = wsUrl.protocol === "https:" ? "wss:" : "ws:";

      socket = new WebSocket(wsUrl);
      socket.on("message", (data) => {
        try {
          const parsed = runtimeEventSchema.parse(JSON.parse(data.toString()));
          options.onEvent(parsed);
        } catch (error) {
          options.onError?.(error as Error);
        }
      });
      socket.on("close", () => {
        if (closed) {
          return;
        }
        reconnectTimer = setTimeout(connect, this.#reconnectDelayMs);
      });
      socket.on("error", (error) => {
        options.onError?.(error as Error);
      });
    };

    connect();

    return {
      close: () => {
        closed = true;
        if (reconnectTimer) {
          clearTimeout(reconnectTimer);
        }
        socket?.close();
      },
    };
  }

  async #requestJson(
    pathName: string,
    init?: RequestInit,
  ): Promise<Record<string, unknown>> {
    const url = new URL(pathName, this.#baseUrl);
    const controller = new AbortController();
    const timeout = setTimeout(() => controller.abort(), this.#requestTimeoutMs);

    try {
      const response = await fetch(url, {
        ...init,
        headers: {
          "content-type": "application/json",
          ...(init?.headers ?? {}),
        },
        signal: controller.signal,
      });

      if (!response.ok) {
        throw new Error(`control plane request failed: ${response.status}`);
      }

      return (await response.json()) as Record<string, unknown>;
    } finally {
      clearTimeout(timeout);
    }
  }
}
