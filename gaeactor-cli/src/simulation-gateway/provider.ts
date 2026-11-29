import { createHash, createHmac, timingSafeEqual } from "node:crypto";

import type { AppConfig } from "../config/env.js";
import type { AgentCommandService } from "../agent-command/service.js";
import type { RuntimeSnapshotService } from "../runtime/snapshot.js";
import {
  GatewayError,
  gatewayErrorCodeSchema,
  PROTOCOL_VERSION,
  REQUIRED_ACTIVE_CAPABILITIES,
  type GatewayErrorCode,
} from "./schema.js";

type Capability = {
  supported: boolean;
  source: "engine" | "adapter";
  version: string;
  reasonIfUnavailable?: string;
};

type ContextPayload = {
  runId: string;
  sideId: string;
  runFingerprint: string;
  engineInstanceId: string;
  observationVersion: string;
  expiresAtSimTime: number;
};

function object(value: unknown): Record<string, unknown> {
  return value && typeof value === "object" && !Array.isArray(value)
    ? value as Record<string, unknown>
    : {};
}

function unwrap(value: unknown): Record<string, unknown> {
  const root = object(value);
  return object(root.data ?? root);
}

function string(value: unknown): string | undefined {
  return typeof value === "string" && value.length > 0 ? value : undefined;
}

function number(value: unknown): number | undefined {
  return typeof value === "number" && Number.isFinite(value) ? value : undefined;
}

function boolean(value: unknown): boolean {
  return value === true;
}

export class GaeactorProvider {
  constructor(private readonly dependencies: {
    config: AppConfig;
    snapshots: RuntimeSnapshotService;
    commands: AgentCommandService;
  }) {}

  async handshake(traceId: string) {
    let raw: Record<string, unknown> = {};
    let reachable = false;
    try {
      raw = await this.engineJson("/RuntimeCapabilities", { method: "GET" });
      reachable = true;
    } catch {
      // Handshake remains available while the engine is offline.
    }
    const caps = this.capabilities(unwrap(raw), reachable);
    return {
      protocolVersion: PROTOCOL_VERSION,
      supportedProtocolVersions: [PROTOCOL_VERSION],
      traceId,
      cli: { name: "gaeactor-cli", version: "0.1.0" },
      provider: { name: "gaeactor", version: "v1" },
      engineReachable: reachable,
      engineInstanceId: string(unwrap(raw).engineBootId),
      runFingerprint: string(unwrap(raw).recordSig),
      engineRunId: string(unwrap(raw).battleRunId),
      battleValid: boolean(unwrap(raw).battleValid),
      simulationTime: number(unwrap(raw).simulationTime),
      capabilities: caps,
      readyForActive: reachable && Boolean(this.contextSecret()) && REQUIRED_ACTIVE_CAPABILITIES.every((key) => caps[key]?.supported),
    };
  }

  async bind(runId: string, request: {
    sideId: string;
    runFingerprint: string;
    expectedEngineInstanceId?: string;
    mode: "readonly" | "active";
    factions?: Array<Record<string, unknown>>;
    traceId: string;
  }, credential?: string) {
    const handshake = await this.handshake(request.traceId);
    if (!handshake.engineReachable || !handshake.engineInstanceId) {
      throw this.error("UPSTREAM_UNAVAILABLE", "engine is unavailable", 503, true, "retry handshake", request.traceId);
    }
    if (request.expectedEngineInstanceId && request.expectedEngineInstanceId !== handshake.engineInstanceId) {
      throw this.error("ENGINE_EPOCH_CHANGED", "engine instance changed", 409, false, "rebind and reconcile commands", request.traceId);
    }
    if (handshake.runFingerprint && handshake.runFingerprint !== request.runFingerprint) {
      throw this.error("COMMAND_CONFLICT", "run fingerprint does not match the loaded simulation", 409, false, "bind the matching run", request.traceId);
    }
    if (request.mode === "active" && !handshake.readyForActive) {
      throw this.error("ACTIVE_UNSUPPORTED", "provider is not ready for active operation", 409, false, "use readonly mode or upgrade the engine", request.traceId);
    }
    if (request.mode === "active" && handshake.engineRunId !== runId) {
      await this.engineJson("/RuntimeControl", {
        method: "POST",
        body: JSON.stringify({ data: { op: "bind", battleRunId: runId, recordSig: request.runFingerprint,
          factions: request.factions ?? [{ factionId: request.sideId }] } }),
      }, credential);
    }
    const simTime = await this.simulationTime();
    const observationVersion = `bind:${handshake.engineInstanceId}:${simTime}`;
    return {
      protocolVersion: PROTOCOL_VERSION,
      traceId: request.traceId,
      runId,
      sideId: request.sideId,
      engineInstanceId: handshake.engineInstanceId,
      runFingerprint: handshake.runFingerprint ?? request.runFingerprint,
      capabilities: handshake.capabilities,
      contextRef: this.signContext({ runId, sideId: request.sideId, runFingerprint: request.runFingerprint,
        engineInstanceId: handshake.engineInstanceId, observationVersion, expiresAtSimTime: simTime + 15 }),
      source: "engine",
      observedAtSimTime: simTime,
    };
  }

  async control(runId: string, operation: "inspect" | "acquire" | "revoke" | "release", body: Record<string, unknown>, credential?: string) {
    const engineBody = {
      data: {
        op: operation,
        battleRunId: runId,
        factionId: body.sideId,
        expectedEpoch: body.expectedEpoch,
        runtimeSessionId: body.runtimeSessionId,
        factions: body.factions,
        recordSig: body.runFingerprint,
      },
    };
    const result = unwrap(await this.engineJson("/RuntimeControl", {
      method: "POST",
      body: JSON.stringify(engineBody),
    }, credential));
    return { ...result, protocolVersion: PROTOCOL_VERSION, traceId: body.traceId, source: "engine" };
  }

  async observation(runId: string, sideId: string, runFingerprint: string, traceId: string, maxAgeMs: number, credential?: string) {
    const [rawSnapshot, handshake, rawProjection] = await Promise.all([
      this.dependencies.snapshots.getSnapshot(runFingerprint, "full"),
      this.handshake(traceId),
      this.engineJson("/RuntimeObservation", { method: "GET" }, credential),
    ]);
    const projection = unwrap(rawProjection);
    if (handshake.battleValid && projection.factionId !== sideId) {
      throw this.error("AUTH_DENIED", "engine observation credential belongs to another side", 403, false,
        "use the acquired credential for this side", traceId);
    }
    const snapshot = this.projectObservation(rawSnapshot as Record<string, unknown>, projection);
    const simTime = number((snapshot as Record<string, unknown>).simulationTime);
    if (!handshake.engineReachable || !handshake.engineInstanceId || simTime === undefined) {
      throw this.error("UPSTREAM_UNAVAILABLE", "strict live observation is unavailable", 503, true, "retry observation", traceId);
    }
    if (!handshake.capabilities.strictLiveObservation?.supported) {
      throw this.error("ACTIVE_UNSUPPORTED", "engine did not declare strict live observation", 409, false, "use readonly diagnostics", traceId);
    }
    const observedAt = number((snapshot as Record<string, unknown>).observedAtWallTimeMs);
    if (observedAt !== undefined && Date.now() - observedAt > maxAgeMs) {
      throw this.error("STALE_OBSERVATION", "observation exceeds maximum age", 409, true, "request a fresh observation", traceId);
    }
    const observationVersion = string(snapshot.snapshotRef) ?? `obs:${handshake.engineInstanceId}:${simTime}`;
    return {
      protocolVersion: PROTOCOL_VERSION,
      traceId,
      runId,
      sideId,
      engineInstanceId: handshake.engineInstanceId,
      runFingerprint,
      observationVersion,
      contextRef: this.signContext({ runId, sideId, runFingerprint, engineInstanceId: handshake.engineInstanceId,
        observationVersion, expiresAtSimTime: simTime + 15 }),
      source: "engine",
      observedAtSimTime: simTime,
      observation: snapshot,
    };
  }

  private projectObservation(snapshot: Record<string, unknown>, projection: Record<string, unknown>): Record<string, unknown> {
    const allowed = new Set(Array.isArray(projection.visibleEntityIds) ? projection.visibleEntityIds.map(String) : []);
    const owned = new Set(Array.isArray(projection.ownedAgentIds) ? projection.ownedAgentIds.map(String) : []);
    const engineAgents = new Map((Array.isArray(projection.agents) ? projection.agents : [])
      .map(object).map((agent) => [String(agent.agentId ?? ""), agent] as const).filter(([id]) => id));
    const id = (value: unknown, ...keys: string[]) => {
      const item = object(value);
      for (const key of keys) if (typeof item[key] === "string") return String(item[key]);
      return undefined;
    };
    const platforms = (Array.isArray(snapshot.platforms) ? snapshot.platforms : [])
      .filter((item) => allowed.has(id(item, "agentId", "id") ?? ""))
      .map((item) => ({ ...object(item), ...engineAgents.get(id(item, "agentId", "id") ?? "") }));
    const tracks = (Array.isArray(snapshot.tracks) ? snapshot.tracks : []).filter((item) => {
      const source = id(item, "sourceAgentId", "sensorId"); const target = id(item, "targetId", "agentId", "entityId");
      return Boolean(source && owned.has(source) && target && allowed.has(target));
    });
    const targets = (Array.isArray(snapshot.targets) ? snapshot.targets : [])
      .filter((item) => allowed.has(id(item, "targetId", "agentId", "entityId", "id") ?? ""));
    const resourceState = (Array.isArray(snapshot.resourceState) ? snapshot.resourceState : [])
      .filter((item) => owned.has(id(item, "agentId", "sourceAgentId", "ownerAgentId") ?? ""));
    const recentEvents = (Array.isArray(snapshot.recentEvents) ? snapshot.recentEvents : []).filter((item) => {
      const source = id(item, "sourceAgentId", "agentId"); const target = id(item, "targetId", "entityId");
      if (source && !allowed.has(source)) return false;
      if (target && !allowed.has(target)) return false;
      return Boolean((source && owned.has(source)) || (target && allowed.has(target)));
    });
    // Formation visibility has no engine-authoritative projection in v1 yet.
    // Fail closed instead of passing a future full-state field through.
    const content = { ...snapshot, platforms, tracks, targets, formations: [], resourceState, recentEvents,
      commandAcks: [], observationSource: "engine_faction_projection" };
    const snapshotHash = `sha256:${createHash("sha256").update(JSON.stringify(content)).digest("hex")}`;
    return { ...content, snapshotHash, snapshotRef: `${String(snapshot.engineInstanceId ?? "engine")}:${String(snapshot.simulationTime ?? 0)}:${snapshotHash}` };
  }

  async events(runId: string, sideId: string, after: string | undefined, pageSize: number, traceId: string, credential?: string) {
    const search = new URLSearchParams({ battleRunId: runId, factionId: sideId, limit: String(pageSize) });
    if (after) search.set("after", after);
    const response = unwrap(await this.engineJson(`/RuntimeEvents?${search.toString()}`, { method: "GET" }, credential));
    const events = Array.isArray(response.events) ? response.events : [];
    return { protocolVersion: PROTOCOL_VERSION, traceId, runId, sideId, engineInstanceId: string(response.engineBootId),
      source: "engine", events, nextCursor: string(response.nextCursor) ?? after ?? "0", observedAtSimTime: number(response.simulationTime) };
  }

  listActions(input: { actorId?: string; traceId: string }) {
    return this.dependencies.commands.listExecutors({ agentId: input.actorId, scope: "available", view: "flat", requireEngine: true });
  }

  describeAction(actionId: string) {
    return this.dependencies.commands.getContract(actionId, true);
  }

  async checkAction(runId: string, body: Record<string, unknown>, credential?: string) {
    const context = this.verifyContext(String(body.contextRef), runId, String(body.sideId), String(body.observationVersion));
    this.verifyPortableContext(body, context);
    return this.dependencies.commands.validateCommand(this.toEngineCommand(body), { requireEngine: true, credential });
  }

  async submit(runId: string, body: Record<string, unknown>, credential?: string) {
    const context = this.verifyContext(String(body.contextRef), runId, String(body.sideId), String(body.observationVersion));
    this.verifyPortableContext(body, context);
    if (context.engineInstanceId !== body.engineInstanceId) {
      throw new GatewayError("ENGINE_EPOCH_CHANGED", "command targets a different engine instance", 409, false, "rebind and reconcile commands", "engineInstanceId", String(body.commandId));
    }
    const engine = await this.engineState();
    const simTime = engine.simulationTime;
    if (engine.engineInstanceId !== context.engineInstanceId) {
      throw new GatewayError("ENGINE_EPOCH_CHANGED", "engine restarted after the observation", 409, false,
        "rebind and reconcile commands", "engineInstanceId", String(body.commandId));
    }
    if (simTime > Number(body.deadlineSimTime) || simTime > context.expiresAtSimTime) {
      throw new GatewayError("STALE_OBSERVATION", "command context expired", 409, false, "request a new observation", "deadlineSimTime", String(body.commandId));
    }
    const status = await this.dependencies.commands.submitCommand(this.toEngineCommand(body), { requireEngine: true, credential });
    return { ...status, protocolVersion: PROTOCOL_VERSION, traceId: body.traceId, engineInstanceId: context.engineInstanceId,
      source: "engine", authoritative: true, observedAtSimTime: simTime };
  }

  async commandStatus(runId: string, commandId: string, traceId: string, credential?: string) {
    const status = await this.dependencies.commands.getAuthoritativeStatus(commandId, credential);
    if (!status) throw new GatewayError("COMMAND_NOT_FOUND", `command ${commandId} was not found by the engine`, 404, false,
      "call retire-if-absent with the same commandId before releasing locks", undefined, commandId);
    const simTime = await this.simulationTime();
    return { ...status, protocolVersion: PROTOCOL_VERSION, traceId, runId, source: "engine", authoritative: true, observedAtSimTime: simTime };
  }

  async commandEvents(runId: string, commandId: string, traceId: string, credential?: string) {
    const events = await this.dependencies.commands.getAuthoritativeEvents(commandId, credential);
    if (!events) throw new GatewayError("COMMAND_NOT_FOUND", `command ${commandId} events were not found by the engine`, 404, false,
      "query command status with the same commandId", undefined, commandId);
    return { protocolVersion: PROTOCOL_VERSION, traceId, runId, commandId, source: "engine", authoritative: true, events };
  }

  async commandOperation(runId: string, commandId: string, operation: "retire-if-absent" | "settle", body: Record<string, unknown>, credential?: string) {
    const command = object(body.command);
    if (operation === "retire-if-absent" && String(command.commandId ?? "") !== commandId) {
      throw new GatewayError("SCHEMA_MISMATCH", "retire-if-absent requires the original command", 400, false,
        "send the persisted command with the same commandId", "command", commandId);
    }
    if (operation === "retire-if-absent") command.runId = runId;
    const response = await this.dependencies.commands.postEngineRuntimeControl({
      op: operation === "retire-if-absent" ? "retire_if_absent" : "settle",
      battleRunId: runId,
      factionId: body.sideId,
      controllerEpoch: body.controllerEpoch,
      commandId,
      ...(operation === "retire-if-absent" ? { command: this.toEngineCommand(command) } : {}),
      evidenceRefs: body.evidenceRefs,
      traceId: body.traceId,
    }, credential);
    if (!response.ok) {
      const nativeCode = string(object(response.body).code) ?? string(unwrap(response.body).code);
      const code = this.gatewayCode(response.status, nativeCode, `/RuntimeControl:${operation}`);
      throw new GatewayError(code, `engine ${operation} failed with ${response.status}`, response.status, response.status >= 500,
        response.status >= 500 ? "retry with the same commandId" : "inspect command state", undefined, commandId);
    }
    return { ...unwrap(response.body), protocolVersion: PROTOCOL_VERSION, traceId: body.traceId, runId, commandId,
      source: "engine", authoritative: true };
  }

  private toEngineCommand(body: Record<string, unknown>) {
    return {
      commandId: body.commandId,
      taskGoalId: body.taskGoalId,
      executorId: body.actionId,
      contractId: body.contractId,
      contractDigest: body.contractDigest,
      agentId: body.actorId,
      params: body.params,
      approval: body.approval,
      traceId: body.traceId,
      dryRun: false,
      runtimeContext: {
        recordSig: body.runFingerprint,
        battleRunId: body.runId ?? undefined,
        factionId: body.sideId,
        runtimeSessionId: body.controllerSessionId,
        controllerEpoch: body.controllerEpoch,
        missionGoalId: body.missionGoalId,
        taskGoalId: body.taskGoalId,
        taskGoalRevision: body.taskGoalRevision,
        invocationId: body.invocationId,
        ownershipRevision: body.ownershipRevision,
        expectedEntityRevisions: body.expectedEntityRevisions,
        validUntilWallTime: body.validUntilWallTime,
      },
    };
  }

  private verifyPortableContext(body: Record<string, unknown>, context: ContextPayload): void {
    if (body.runFingerprint !== context.runFingerprint || body.sideId !== context.sideId) {
      throw new GatewayError("AUTH_DENIED", "command provenance does not match contextRef", 403, false,
        "bind and observe again", "runFingerprint", String(body.commandId));
    }
    body.runId = context.runId;
  }

  private capabilities(raw: Record<string, unknown>, reachable: boolean): Record<string, Capability> {
    const unavailable = (reason: string): Capability => ({ supported: false, source: "engine", version: "1", reasonIfUnavailable: reason });
    const engine = (supported: boolean, reason: string): Capability => supported
      ? { supported: true, source: "engine", version: "1" }
      : unavailable(reason);
    return {
      strictLiveObservation: engine(reachable && boolean(raw.strictLiveObservation), "engine did not declare strictLiveObservation"),
      factionGuard: engine(boolean(raw.factionGuard), "engine faction guard unavailable"),
      controllerEpoch: engine(boolean(raw.controllerEpoch) || boolean(raw.factionGuard), "engine controller epochs unavailable"),
      atomicReservation: engine(boolean(raw.atomicReservation) || boolean(raw.atomicCommandReservation), "engine atomic reservation unavailable"),
      durableCommands: engine(boolean(raw.durableCommands) || boolean(raw.persistentCommands), "engine durable commands unavailable"),
      authoritativeStatus: engine(boolean(raw.authoritativeStatus) || boolean(raw.persistentCommands), "engine authoritative status unavailable"),
      retireIfAbsent: engine(boolean(raw.retireIfAbsent), "engine retire-if-absent unavailable"),
      eventReplay: engine(boolean(raw.eventReplay), "engine event replay unavailable"),
      settleOrEquivalent: engine(boolean(raw.settleOrEquivalent), "engine settle unavailable"),
    };
  }

  private async simulationTime(): Promise<number> {
    return (await this.engineState()).simulationTime;
  }

  private async engineState(): Promise<{ simulationTime: number; engineInstanceId: string }> {
    const raw = unwrap(await this.engineJson("/RuntimeCapabilities", { method: "GET" }));
    const simTime = number(raw.simulationTime);
    if (simTime === undefined) throw new GatewayError("UPSTREAM_UNAVAILABLE", "engine simulation time unavailable", 503, true, "retry", "simulationTime");
    const engineInstanceId = string(raw.engineBootId);
    if (!engineInstanceId) throw new GatewayError("UPSTREAM_UNAVAILABLE", "engine instance identity unavailable", 503, true, "retry", "engineInstanceId");
    return { simulationTime: simTime, engineInstanceId };
  }

  private signContext(payload: ContextPayload): string {
    const secret = this.contextSecret();
    const encoded = Buffer.from(JSON.stringify(payload)).toString("base64url");
    if (!secret) return `readonly.${encoded}`;
    const signature = createHmac("sha256", secret).update(encoded).digest("base64url");
    return `${encoded}.${signature}`;
  }

  private verifyContext(value: string, runId: string, sideId: string, observationVersion: string): ContextPayload {
    const [encoded, provided] = value.split(".");
    const secret = this.contextSecret();
    if (!encoded || !provided || !secret) throw new GatewayError("AUTH_DENIED", "invalid contextRef", 403, false, "bind and observe again", "contextRef");
    const expected = createHmac("sha256", secret).update(encoded).digest("base64url");
    if (provided.length !== expected.length || !timingSafeEqual(Buffer.from(provided), Buffer.from(expected))) {
      throw new GatewayError("AUTH_DENIED", "invalid contextRef signature", 403, false, "bind and observe again", "contextRef");
    }
    let payload: ContextPayload;
    try { payload = JSON.parse(Buffer.from(encoded, "base64url").toString("utf8")) as ContextPayload; }
    catch { throw new GatewayError("AUTH_DENIED", "invalid contextRef payload", 403, false, "bind and observe again", "contextRef"); }
    if (payload.runId !== runId || payload.sideId !== sideId || payload.observationVersion !== observationVersion) {
      throw new GatewayError("AUTH_DENIED", "contextRef scope mismatch", 403, false, "bind and observe again", "contextRef");
    }
    return payload;
  }

  private contextSecret(): string | undefined {
    const secret = this.dependencies.config.simulationGatewayContextSecret ??
      (process.env.NODE_ENV === "test" ? "simulation-gateway-test-context-secret" : undefined);
    return secret && secret.length >= 32 ? secret : undefined;
  }

  private async engineJson(path: string, init: RequestInit, credential?: string): Promise<Record<string, unknown>> {
    const base = this.dependencies.config.hubBaseUrl;
    if (!base) throw new GatewayError("UPSTREAM_UNAVAILABLE", "engine endpoint is not configured", 503, true, "configure GAEACTOR_HUB_BASE_URL");
    const controller = new AbortController();
    const timer = setTimeout(() => controller.abort(), this.dependencies.config.hubTimeoutMs);
    try {
      const response = await fetch(new URL(path, base), {
        ...init,
        headers: { "content-type": "application/json", ...(credential ? { authorization: `Bearer ${credential}` } : {}), ...(init.headers ?? {}) },
        signal: controller.signal,
      });
      const text = await response.text();
      const body = text ? JSON.parse(text) as Record<string, unknown> : {};
      if (!response.ok) {
        const code = this.gatewayCode(response.status, string(body.code) ?? string(unwrap(body).code), path);
        throw new GatewayError(code, `engine request failed with ${response.status}`, response.status, response.status >= 500,
          response.status >= 500 ? "retry the same operation" : "check credentials");
      }
      return body;
    } catch (error) {
      if (error instanceof GatewayError) throw error;
      throw new GatewayError("UPSTREAM_UNAVAILABLE", error instanceof Error ? error.message : String(error), 503, true, "retry the same operation");
    } finally { clearTimeout(timer); }
  }

  private error(code: GatewayErrorCode, message: string, status: number, retryable: boolean, nextStep: string, _traceId: string) {
    return new GatewayError(code, message, status, retryable, nextStep);
  }

  private gatewayCode(status: number, nativeCode: string | undefined, path: string): GatewayErrorCode {
    const upstream = gatewayErrorCodeSchema.safeParse(nativeCode);
    if (upstream.success) return upstream.data;
    if (status === 401 || status === 403 || nativeCode === "RUNTIME_ADMIN_REQUIRED" ||
      nativeCode === "COMMAND_ACCESS_DENIED" || nativeCode === "CROSS_FACTION_CONTROL_DENIED") return "AUTH_DENIED";
    if (nativeCode === "CONTROLLER_REVOKED" || nativeCode === "CONTROLLER_EPOCH_CONFLICT") return "CONTROL_LOST";
    if (nativeCode === "BATTLE_INVALIDATED" || nativeCode === "ENGINE_BOOT_CONFLICT") return "ENGINE_EPOCH_CHANGED";
    if (nativeCode === "COMMAND_ID_CONFLICT" || nativeCode === "RESOURCE_BUSY" || nativeCode === "COMMAND_NOT_TERMINAL") return "COMMAND_CONFLICT";
    if (nativeCode === "COMMAND_NOT_FOUND" || (status === 404 && path.startsWith("/AgentCommand/"))) return "COMMAND_NOT_FOUND";
    if (nativeCode === "EVENT_GAP") return "EVENT_GAP";
    return "UPSTREAM_UNAVAILABLE";
  }
}
