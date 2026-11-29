import { runtimeCapabilitiesSchema } from "./runtime-control.js";
/**
 * LegacyV1ControlPlane — adapts the C++ GaeactorEngine (v1) HTTP endpoints
 * into the ControlPlaneGateway interface used by RuntimeManager.
 *
 * The v1 engine consists of two servers:
 *   - Hub (default port 18087): agent data, config, actions, events
 *   - Hub-Manager (default port 18088): sensing, targets, handles, sim control
 *
 * Key differences from v2:
 *   - No WebSocket event stream → polling-based subscribeEvents
 *   - No unified /runtime/snapshot → aggregates from multiple v1 endpoints
 *   - POST endpoints lack leading `/` (oatpp convention)
 *   - Position data lives in hub-manager's sensing endpoint
 */

import type { ControlPlaneGateway } from "./client.js";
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
import type {
  AuditTickRequest,
  BatchDispatchRequest,
  BatchDispatchResponse,
  RuntimeEvent,
  RuntimeSnapshot,
} from "../schemas/runtime.js";
import WebSocket from "ws";
import protobuf from "protobufjs";
import { readFile } from "node:fs/promises";
import { fileURLToPath } from "node:url";
import { dirname, join } from "node:path";
import type pino from "pino";
import { isUsableGeographicCoordinate } from "../runtime/geospatial.js";
import { resolveObservedTargetIdentity } from "../runtime/target-identity.js";
import { isCompleteLavicLocation } from "../runtime/lavic-location-params.js";

// ── Types ──────────────────────────────────────────────────────────────────

type V1ActionParams = Record<string, unknown> | unknown[];

type SubscribeOptions = {
  recordSig: string;
  onEvent: (event: RuntimeEvent) => void;
  onError?: (error: Error) => void;
};

type EventSubscription = {
  close: () => void;
};

type V1AgentInstance = {
  agentKey?: string;
  agentId?: string;
  agentInstId?: string;
  agentEntityId?: string;
  agentKeyword?: string;
  entitySignature?: string;
  agentLabel?: string;
  agentNote?: string;
  agentIcon?: string;
  instanceName?: string;
  agentName?: string;
  iffcode?: string;
  freelanceable?: boolean;
  freelanceableDynamics?: Array<Record<string, unknown>>;
  locatable?: boolean;
  locatableDynamics?: Array<Record<string, unknown>>;
  navigatable?: boolean;
  navigatableDynamics?: Array<Record<string, unknown>>;
  missionable?: boolean;
  missionableDynamics?: Array<Record<string, unknown>>;
  fldmds?: Array<Record<string, unknown>>;
  clusterCodes?: string[];
  waypointsIndexActive?: number;
  azimuth?: number;
  speed0?: number;
  ncycles?: number;
  asmParentPath?: string;
  asmOffsets?: Record<string, unknown>;
  waypoints?: Array<{
    wpsKey?: string;
    wpsUsage?: string;
    wpsKeyword?: string;
    wpsFrame?: number;
    wps?: Array<{
      wpsCore?: number[];
      speed?: number;
      roll?: number;
      pitch?: number;
      yaw?: number;
    }>;
  }>;
};

type V1SensingInfo = {
  sensingInfos?: Array<{
    bid?: string;
    modsigaids?: Array<{
      modsig?: string;
      aidinfos?: Array<{
        alon?: number;
        alat?: number;
        ahgt?: number;
        bvalid?: boolean;
        agnt_aid?: string;
        agnt_bid?: string;
        distab?: number;
      }>;
    }>;
  }>;
};

// ── WS binary position ─────────────────────────────────────────────────────

type WsPosition = { lon: number; lat: number; hgt: number; heading: number; speed: number; ts: number };
type WsTarget = {
  entityId: string;
  sensorId: string;
  recordSig: string;
  eventType: number;
  lon: number;
  lat: number;
  hgt: number;
  heading: number;
  speed: number;
  distance: number;
  ts: number;
  tick: number;
  sensorLon?: number;
  sensorLat?: number;
  sensorHgt?: number;
};

type EngineTerminalTarget = {
  recordSig: string;
  targetId: string;
  status: string;
  effectState: string;
  effectReason?: string;
  effectSourceAgentId?: string;
  entityRevision?: string;
  observedAt: number;
  tick: number;
  metadata: Record<string, unknown>;
};

// ── Adapter ────────────────────────────────────────────────────────────────

export class LegacyV1ControlPlane implements ControlPlaneGateway {
  readonly #hubUrl: string;
  readonly #managerUrl: string;
  readonly #recordSig: string;
  #eventRecordSig: string;
  readonly #requestTimeoutMs: number;
  readonly #logger?: pino.Logger;
  #tick = 0;
  #subscribers = new Set<(event: RuntimeEvent) => void>();
  #pollTimer: ReturnType<typeof setInterval> | null = null;
  #pollClosed = false;
  #activeWorldSnapshotRecordSig: string | null = null;
  #latestAcks: Record<string, unknown>[] = [];
  #latestEvents: Record<string, unknown>[] = [];
  #agentInstanceMeta = new Map<string, Record<string, unknown>>();
  #agentInstanceMetaLoaded = false;
  #lastAgentInstanceMetaUnavailableLogAt = 0;
  #agentRuntimeOverrides = new Map<string, { ncycles?: number; dt?: number }>();
  #domainProfiles = new Map<string, string>();

  // ── WebSocket position streaming ──────────────────────────────────────
  #ws: WebSocket | null = null;
  #wsUrl: string | null = null;
  #wsPositions = new Map<string, WsPosition>();
  #detectedTargets = new Map<string, WsTarget>();
  #observedTargetsByEntity = new Map<string, Map<string, WsTarget>>();
  #engineTerminalTargets = new Map<string, EngineTerminalTarget>();
  #emittedEngineEffectEvents = new Set<string>();
  #wsRetryCount = 0;
  #wsReconnectTimer: ReturnType<typeof setTimeout> | null = null;
  #wsHeartbeatTimer: ReturnType<typeof setInterval> | null = null;
  #protoRoot: protobuf.Root | null = null;
  #protoLoading: Promise<protobuf.Root | null> | null = null;
  #wsOodaEventSeq = 0;
  #_eventLogged = false;  // one-shot proto debug
  #_rawLogged = false;     // one-shot raw debug
  #_msgCounts: Record<number, number> = {};
  readonly #debugEventPipeline = process.env.EVENT_PIPELINE_DEBUG === "1";
  // ── Debug: watch specific entity IDs across the event pipeline ──────
  readonly #_watchIds = new Set([
    "232728568816693259",
    "232728568816693261",
    "232728568816693260",
    "232728568816693255",
    "232728568816693254",
  ]);
  #_watchHit(site: string, detail: Record<string, unknown>) {
    if (!this.#debugEventPipeline) return;
    console.warn(`[v1-WS] 👁 ${site}`, detail);
  }
  #_msgCountLogTimer: ReturnType<typeof setInterval> | null = null;  // periodic type counter
  #wsCleanupTimer: ReturnType<typeof setInterval> | null = null;

  get hubUrl(): string {
    return this.#hubUrl;
  }

  get hubManagerUrl(): string {
    return this.#managerUrl;
  }

  get wsUrl(): string | null {
    return this.#wsUrl;
  }

  get iffcode(): string | null {
    return this.#iffcode;
  }

  #iffcode: string | null = null;
  #strictObservations = false;

  constructor(options: {
    hubUrl: string;
    hubManagerUrl: string;
    recordSig: string;
    requestTimeoutMs?: number;
    wsUrl?: string;
    iffcode?: string;
    strictObservations?: boolean;
    logger?: pino.Logger;
  }) {
    this.#hubUrl = options.hubUrl.replace(/\/+$/, "");
    this.#managerUrl = options.hubManagerUrl.replace(/\/+$/, "");
    this.#recordSig = options.recordSig;
    this.#strictObservations = options.strictObservations ?? false;
    this.#eventRecordSig = options.recordSig;
    this.#requestTimeoutMs = options.requestTimeoutMs ?? 5000;
    this.#logger = options.logger;
    if (options.wsUrl) this.#wsUrl = options.wsUrl;
    if (options.iffcode) this.#iffcode = options.iffcode;

    // Eagerly connect WS (don't wait for first getSnapshot call)
    setTimeout(() => this.#ensureWsConnected(), 100);

    this.#startWsCleanupTimer();
  }

  // ── ControlPlaneGateway implementation ────────────────────────────────

  async getRuntimeCapabilities() {
    const response = await this.#fetch(this.#hubUrl, "/RuntimeCapabilities");
    return runtimeCapabilitiesSchema.parse(response.data);
  }
  async runtimeControl(request: Record<string, unknown>, credential: string): Promise<Record<string, unknown>> {
    const response = await this.#fetch(this.#hubUrl, "/RuntimeControl", { method: "POST", body: JSON.stringify({ data: request }), credential });
    return response.data as Record<string, unknown>;
  }

  async getCapabilities(): Promise<Record<string, unknown>> {
    return {
      runtime: { snapshot: true, events: true, dispatch: true },
      mode: "v1-legacy",
      engine: "GaeactorEngine C++",
      hub: this.#hubUrl,
      hubManager: this.#managerUrl,
    };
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
    const payload = await this.#fetch(this.#hubUrl, `/AgentExecutors${suffix}`);
    return executorCatalogResponseSchema.parse(payload);
  }

  async getExecutorContract(executorId: string): Promise<ExecutorContract> {
    const payload = await this.#fetch(
      this.#hubUrl,
      `/AgentExecutors/${encodeURIComponent(executorId)}/contract`,
    );
    return inferLegacyEntityReferences(executorContractSchema.parse(payload));
  }

  async validateAgentCommand(
    command: AgentCommand, credential?: string,
  ): Promise<AgentCommandValidationResult> {
    const payload = await this.#fetch(this.#hubUrl, "/AgentCommand/validate", {
      method: "POST",
      body: JSON.stringify(command), credential,
    });
    return agentCommandValidationResultSchema.parse(payload);
  }

  async submitAgentCommand(command: AgentCommand, credential?: string): Promise<AgentCommandStatus> {
    const payload = await this.#fetch(this.#hubUrl, "/AgentCommand", {
      method: "POST",
      body: JSON.stringify(command), credential,
    });
    return agentCommandStatusSchema.parse(payload);
  }

  async getAgentCommandStatus(commandId: string, credential?: string): Promise<AgentCommandStatus> {
    const payload = await this.#fetch(
      this.#hubUrl,
      `/AgentCommand/${encodeURIComponent(commandId)}`, { credential },
    );
    return agentCommandStatusSchema.parse(payload);
  }

  async getAgentCommandEvents(commandId: string, credential?: string): Promise<AgentCommandEvent[]> {
    const payload = await this.#fetch(
      this.#hubUrl,
      `/AgentCommand/${encodeURIComponent(commandId)}/events`, { credential },
    );
    return agentCommandEventsResponseSchema.parse(payload).events;
  }

  async healthCheck(): Promise<{ ok: boolean; error?: string }> {
    try {
      // Ping both hub and hub-manager
      const [hubOk, mgrOk] = await Promise.all([
        this.#fetch(this.#hubUrl, "/getRunningSpeed", { timeoutMs: 3000 }).then(
          () => true,
          () => false,
        ),
        this.#fetch(this.#managerUrl, "/getGroupStatus", { timeoutMs: 3000 }).then(
          () => true,
          () => false,
        ),
      ]);
      if (!hubOk && !mgrOk) {
        return { ok: false, error: "Both hub (18087) and hub-manager (18088) are unreachable" };
      }
      if (!hubOk) {
        return { ok: false, error: `Hub (${this.#hubUrl}) unreachable` };
      }
      if (!mgrOk) {
        return { ok: false, error: `Hub-manager (${this.#managerUrl}) unreachable` };
      }
      return { ok: true };
    } catch (error) {
      return { ok: false, error: (error as Error).message };
    }
  }

  async getCommandSchema(name: string): Promise<Record<string, unknown>> {
    return { name, version: "v1", source: "legacy-gaeactor-engine" };
  }

  async getSnapshot(input?: {
    recordSig: string;
    view?: "compact" | "full";
  }): Promise<RuntimeSnapshot> {
    this.#tick++;
    const tickId = this.#tick;
    const recordSig = input?.recordSig || this.#eventRecordSig || this.#recordSig;
    if (this.#strictObservations && recordSig !== this.#recordSig) throw new Error("BATTLE_SCOPE_MISMATCH");
    this.#activateWorldSnapshotEventScope(recordSig);

    // 1. Fetch live agent state from new agent-specific endpoint; fallback to legacy if unavailable
    let agents: Array<Record<string, unknown>> = [];
    const instanceMeta = await this.#loadAgentInstanceMetadata();
    const agentState = await this.#fetch(this.#hubUrl, "/AgentRuntimeState").catch(() => null);
    if (this.#strictObservations && (!agentState || !Array.isArray(agentState.agents))) throw new Error("EVIDENCE_UNAVAILABLE: live AgentRuntimeState required");
    if (agentState && Array.isArray(agentState?.agents)) {
      agents = (agentState.agents as Array<Record<string, unknown>>).map((agent) => {
        const agentId = String(agent.agentId ?? "");
        const meta = instanceMeta.get(agentId) ?? {};
        const runtimeOverride = this.#agentRuntimeOverrides.get(agentId) ?? {};
        return {
          ...meta,
          ...agent,
          agentLabel: agent.agentLabel ?? meta.agentLabel,
          agentKey: agent.agentKey ?? meta.agentKey,
          iffcode: agent.iffcode ?? meta.iffcode,
          agentName: agent.agentName ?? meta.agentName,
          instanceName: agent.instanceName ?? meta.instanceName,
          agentKeyword: agent.agentKeyword ?? meta.agentKeyword,
          entitySignature: agent.entitySignature ?? meta.entitySignature,
          axns: agent.axns ?? meta.axns,
          freelanceableDynamics: agent.freelanceableDynamics ?? meta.freelanceableDynamics,
          locatableDynamics: agent.locatableDynamics ?? meta.locatableDynamics,
          navigatableDynamics: agent.navigatableDynamics ?? meta.navigatableDynamics,
          missionableDynamics: agent.missionableDynamics ?? meta.missionableDynamics,
          fldmds: agent.fldmds ?? meta.fldmds,
          asmParentPath: agent.asmParentPath ?? meta.asmParentPath,
          asmOffsets: agent.asmOffsets ?? meta.asmOffsets,
          waypoints: agent.waypoints ?? meta.waypoints,
          ncycles: runtimeOverride.ncycles ?? agent.ncycles ?? meta.ncycles,
          dt: runtimeOverride.dt ?? agent.dt ?? meta.dt,
        };
      });
    } else {
      // Fallback: old AgentLoadedInstances pattern (before C++ engine rebuild)
      const legacyData = await this.#fetch(this.#hubUrl, "/AgentLoadedInstances").catch(() => ({ patternAgents: [] }));
      const patternAgents = (legacyData?.patternAgents ?? []) as Array<V1AgentInstance>;
      agents = patternAgents.length > 0
        ? patternAgents.map((pa) => ({
            ...this.#agentRuntimeOverrides.get(String(pa.agentId ?? "")),
            agentId: pa.agentId ?? "",
            agentKey: pa.agentKey ?? "",
            agentKeyword: pa.agentKeyword ?? "",
            entitySignature: pa.entitySignature ?? "",
            agentLabel: pa.agentLabel ?? "",
            iffcode: pa.iffcode ?? "",
            freelanceableDynamics: pa.freelanceableDynamics ?? [],
            locatableDynamics: pa.locatableDynamics ?? [],
            navigatableDynamics: pa.navigatableDynamics ?? [],
            missionableDynamics: pa.missionableDynamics ?? [],
            fldmds: pa.fldmds ?? [],
            speed: pa.speed0 ?? 0,
            attitude: { yaw: pa.azimuth ?? 0 },
            asmParentPath: pa.asmParentPath,
            asmOffsets: pa.asmOffsets,
            waypoints: pa.waypoints,
            ncycles: this.#agentRuntimeOverrides.get(String(pa.agentId ?? ""))?.ncycles ?? pa.ncycles,
            status: "active",
          }))
        : Array.from(instanceMeta.values()).map((meta) => {
            const agentId = String(meta.agentId ?? "");
            const runtimeOverride = this.#agentRuntimeOverrides.get(agentId) ?? {};
            return {
              ...meta,
              ...runtimeOverride,
              agentId,
              speed: meta.speed0 ?? meta.speed ?? 0,
              attitude: { yaw: meta.azimuth ?? meta.heading ?? 0 },
              ncycles: runtimeOverride.ncycles ?? meta.ncycles,
              status: "active",
            };
          });
    }

    // 2. Fetch simulation state
    const [runSpeed, groupStatus] = await Promise.all([
      this.#fetch(this.#hubUrl, "/getRunningSpeed").catch(() => ({ speed: 1, ctrltype: "" })),
      this.#fetch(this.#managerUrl, "/getGroupStatus").catch(() => ({ status: "unknown" })),
    ]);

    const domainProfile = this.#domainProfileForRecord(recordSig);

    // ── Build platforms from live agent state ────────────────────────────
    const platforms = agents.map((a) => {
      const agentId = String(a.agentId ?? "");
      const pos = (a.position as Record<string, unknown>) ?? {};
      const att = (a.attitude as Record<string, unknown>) ?? {};
      const runtimeActions = this.#runtimeActionsFromAgent(a);
      const sensingDomains = this.#sensingDomainsFromAgent(a);
      const sensingRanges = sensingDomains
        .map((domain) => this.#finiteNumber(domain.rangeMeters ?? domain.radius))
        .filter((range): range is number => range !== undefined);

      return {
        id: agentId,
        agentId,
        label: (a.agentLabel ?? a.agentKey ?? agentId) as string,
        agentKey: (a.agentKey ?? "") as string,
        agentKeyword: (a.agentKeyword ?? "") as string,
        entitySignature: (a.entitySignature ?? "") as string,
        targetAliases: this.#entityAliases(a, agentId, domainProfile),
        shortId: this.#shortEntityId(agentId),
        displayName: this.#agentDisplayName(a, agentId),
        agentName: (a.agentName ?? "") as string,
        instanceName: (a.instanceName ?? "") as string,
        role: this.#iffcodeToRole(a.iffcode as string),
        group: (a.iffcode ?? "unknown") as string,
        iffcode: (a.iffcode ?? "unknown") as string,
        status: (a.status ?? (this.#strictObservations ? "unknown" : "active")) as string,
        entityRevision: a.entityRevision,
        mode: a.mode,
        ...this.#engineReportedEffect(a),
        capabilities: runtimeActions.map((action) => action.keyword),
        runtimeActions,
        actionCatalog: runtimeActions,
        actions: runtimeActions,
        sensingInfoCount: sensingDomains.length,
        sensingDomains,
        sensingRangeMeters: sensingRanges.length > 0 ? Math.max(...sensingRanges) : undefined,
        freelanceableDynamics: this.#recordArray(a.freelanceableDynamics),
        locatableDynamics: this.#recordArray(a.locatableDynamics),
        navigatableDynamics: this.#recordArray(a.navigatableDynamics),
        missionableDynamics: this.#recordArray(a.missionableDynamics),
        asmParentPath: (a.asmParentPath ?? "") as string,
        asmOffsets: (a.asmOffsets ?? undefined) as Record<string, unknown> | undefined,
        parentAgentId: this.#parentAgentIdFromPath(String(a.asmParentPath ?? ""), agentId),
        ncycles: Number(a.ncycles ?? 0),
        position: this.#strictObservations
          ? this.#locationFromRecord(pos)
          : Number(pos.lon) || Number(pos.lat) ? { lon: Number(pos.lon), lat: Number(pos.lat), hgt: Number(pos.alt) } : undefined,
        speed: a.speed === undefined && this.#strictObservations ? undefined : Number(a.speed ?? 0),
        heading: att.yaw === undefined && this.#strictObservations ? undefined : Number(att.yaw ?? 0),
        health: 100,
      };
    });
    if (!this.#strictObservations) this.#applyWsPositions(platforms);
    this.#refreshObservedIdentityMetadata(platforms, recordSig);
    this.#syncEngineTerminalEffects(agents, recordSig, tickId);

    // ── Build targets strictly from current-session WS/event stream ──
    const targets = this.#buildWsTargets(platforms, recordSig);

    // Filter platforms by iffcode if specified
    const filteredPlatforms = this.#iffcode
      ? platforms.filter((p) => String(p.group ?? p.iffcode ?? "") === this.#iffcode)
      : platforms;

    // ── Build events — poll from HTTP if WS/poller cache is empty ────
    let recentEvents: Record<string, unknown>[] = this.#latestEvents
      .filter((event) => this.#eventRecordSigOf(event) === recordSig)
      .filter((event) => this.#shouldIncludeWorldEvent(event, recordSig))
      .slice(-20);
    if (recentEvents.length === 0) {
      const eventsData = await this.#fetch(this.#hubUrl, "/EventsPageQuery", {
        method: "POST",
        body: JSON.stringify({ pageNum: 0, agentsPerPage: 50 }),
      }).catch(() => ({ timelines: [] }));
      const timelines: Array<Record<string, unknown>> = (eventsData as Record<string, unknown>)?.timelines as Array<Record<string, unknown>> ?? [];
      for (const tl of timelines) {
        const timeEvents = (tl.timeEvents as Array<Record<string, unknown>>) ?? [];
        for (const evt of timeEvents) {
          const event = this.#timelineEventRecord(evt, recordSig, tickId);
          if (event && !this.#shouldIncludeWorldEvent(event, recordSig)) continue;
          if (event) recentEvents.push(event);
        }
      }
      recentEvents = recentEvents.slice(-20);
    }

    return {
      recordSig,
      sessionId: `v1_${recordSig}`,
      schemaVersion: "v1",
      snapshotRef: `v1_snap_${tickId}`,
      tickTime: tickId,
      simTime: tickId,
      stepFreq: Number(runSpeed?.speed ?? 1),
      platforms: filteredPlatforms,
      tracks: [],
      targets,
      formations: [],
      resourceState: [],
      recentEvents,
      commandAcks: this.#latestAcks,
      health: {
        gaeactor: String(
          (groupStatus as Record<string, unknown>)?.status === "ready" ? "ready"
          : (groupStatus as Record<string, unknown>)?.status === "pending" ? "starting"
          : (groupStatus as Record<string, unknown>)?.status || "unknown"
        ),
        envSocket: true,
        hubHttp: true,
      },
    };
  }

  async dispatchBatch(input: BatchDispatchRequest): Promise<BatchDispatchResponse> {
    await this.#loadAgentInstanceMetadata().catch(() => this.#agentInstanceMeta);
    const perAgentSequence = new Map<string, number>();
    const results = await Promise.all(
      input.commands.map(async (cmd) => {
        const schedulingPayload =
          cmd.payload && typeof cmd.payload === "object"
            ? (cmd.payload as Record<string, unknown>)
            : {};
        const schedulingAgentId = String(schedulingPayload.agent_id || "");
        if (schedulingAgentId) {
          const sequence = perAgentSequence.get(schedulingAgentId) ?? 0;
          perAgentSequence.set(schedulingAgentId, sequence + 1);
          if (sequence > 0) {
            await new Promise((resolve) => setTimeout(resolve, sequence * 250));
          }
        }

        try {
          const payload =
            cmd.payload && typeof cmd.payload === "object"
              ? (cmd.payload as Record<string, unknown>)
              : {};
          const action = String(payload.action || "");
          const agentId = String(payload.agent_id || "");
          const params = this.#actionParamsFromPayload(payload.params);
          const paramsSchema = this.#runtimeActionParamsSchema(agentId, action);
          const engineParams = this.#normalizeActionParams(action, params, {
            forDispatch: true,
            paramsSchema,
          });
          const paramRecord = Array.isArray(params) ? {} : params;
          const targetId = String(paramRecord.targetId || payload.targetId || "");

          if (this.#isWaypointAction(action) && !this.#hasActionParams(engineParams)) {
            return {
              commandId: cmd.commandId,
              status: "rejected",
              handledBy: "v1-hub-poi",
              policy: { allowed: false },
              errors: [{ message: `waypoint action ${action} missing valid params waypoint` }],
            };
          }

          // Map action types to v1 endpoints
          if (action === "ASSIGN_HANDLE_AGENTS" || action === "SET_HANDLE_AGENTS") {
            const handleAgents = (paramRecord.handleAgentIds as string[]) ?? [];
            const handleId = String(paramRecord.handleId || targetId || `h_${cmd.commandId}`);
            const requestBody = {
              handleagentids: [
                {
                  handleId,
                  targetId: targetId || paramRecord.targetId,
                  handleagentsId: handleAgents,
                },
              ],
            };
            const res = await this.#fetch(
              this.#managerUrl,
              "/setHandleAgents",
              {
                method: "POST",
                body: JSON.stringify(requestBody),
              },
            ).catch((err) => ({ error: (err as Error).message }));
            return {
              commandId: cmd.commandId,
              status: res?.error ? "rejected" : "accepted",
              handledBy: "v1-hub-manager",
              policy: { allowed: !res?.error },
              executionCommand: this.#dispatchExecutionCommand({
                endpoint: "/setHandleAgents",
                requestBody,
                action,
                agentId,
                targetId,
              }),
              errors: res?.error ? [res as unknown as Record<string, unknown>] : [],
            };
          }

          const hasParams = this.#hasActionParams(engineParams);
          const endpoint = hasParams ? "/PoiCmd" : "/AgentAction";
          const requestBody = hasParams
            ? {
                recordSig: input.recordSig,
                patternId: String(payload.patternId ?? paramRecord.patternId ?? "test"),
                agentId,
                parameters: [
                  {
                    axnKeyword: action,
                    axnVars: [JSON.stringify(engineParams)],
                  },
                ],
              }
            : {
                agentId,
                axnKeyword: action,
              };
          const res = await this.#fetch(
            this.#hubUrl,
            endpoint,
            {
              method: "POST",
              body: JSON.stringify(requestBody),
            },
          ).catch((err) => ({
            axnStatus: "error",
            axnError: (err as Error).message,
          }));
          const status = res?.axnStatus === "error" ? "rejected" : "accepted";
          if (
            action === "wTWpSCUl" ||
            this.#shouldLogDomainDispatchAction(input.recordSig, action) ||
            process.env.CONTROL_PLANE_DISPATCH_DEBUG === "1"
          ) {
            this.#logger?.warn(
              {
                recordSig: input.recordSig,
                tickId: input.tickId,
                commandId: cmd.commandId,
                action,
                agentId,
                targetId,
                endpoint,
                requestBody,
                response: res,
                mappedStatus: status,
              },
              "v1 dispatch command response",
            );
          }

          return {
            commandId: cmd.commandId,
            status,
            handledBy: hasParams ? "v1-hub-poi" : "v1-hub",
            policy: { allowed: res?.axnStatus !== "error" },
            executionCommand: this.#dispatchExecutionCommand({
              endpoint,
              requestBody,
              action,
              agentId,
              targetId,
            }),
            errors: res?.axnError ? [{ message: res.axnError }] : [],
          };
        } catch (error) {
          return {
            commandId: cmd.commandId,
            status: "rejected",
            handledBy: "v1",
            policy: { allowed: false },
            errors: [{ message: (error as Error).message }],
          };
        }
      }),
    );

    // Feed results back as latest acks for next snapshot
    this.#latestAcks = results.map((r) => {
      const command = input.commands.find((entry) => entry.commandId === r.commandId);
      const payload =
        command?.payload && typeof command.payload === "object"
          ? (command.payload as Record<string, unknown>)
          : {};
      const params = this.#actionParamsFromPayload(payload.params);
      const action = typeof payload.action === "string" ? payload.action : undefined;
      const ackParams = action ? this.#normalizeActionParams(action, params) : params;
      const paramRecord = Array.isArray(ackParams) ? {} : ackParams;
      return {
        commandId: r.commandId,
        commandName: command?.name,
        status: r.status,
        handledBy: r.handledBy,
        timestamp: new Date().toISOString(),
        action,
        agentId: typeof payload.agent_id === "string" ? payload.agent_id : undefined,
        params: ackParams,
        targetId:
          typeof paramRecord.targetId === "string"
            ? paramRecord.targetId
            : typeof payload.targetId === "string"
              ? payload.targetId
              : undefined,
      };
    });

    return {
      recordSig: input.recordSig,
      tickId: input.tickId,
      results,
    };
  }

  async configureAgentRuntime(input: {
    agentId: string;
    ncycles?: number;
    dt?: number;
  }): Promise<Record<string, unknown>> {
    const hasNcycles = Number.isFinite(input.ncycles);
    const hasDt = Number.isFinite(input.dt);
    if (!hasNcycles && !hasDt) {
      return { status: "skipped", reason: "empty_runtime_config" };
    }

    const type =
      hasNcycles && hasDt ? "set_dt_ncycles"
      : hasNcycles ? "set_ncycles"
      : "set_dt";

    const result = await this.#fetch(this.#hubUrl, "/setAgentsDt", {
      method: "POST",
      body: JSON.stringify({
        agentsdt: [
          {
            agentId: input.agentId,
            type,
            ncycles: hasNcycles ? Math.max(1, Math.round(Number(input.ncycles))) : 0,
            dt: hasDt ? Number(input.dt) : 0,
          },
        ],
      }),
    });
    const current = this.#agentRuntimeOverrides.get(input.agentId) ?? {};
    this.#agentRuntimeOverrides.set(input.agentId, {
      ...current,
      ...(hasNcycles ? { ncycles: Math.max(1, Math.round(Number(input.ncycles))) } : {}),
      ...(hasDt ? { dt: Number(input.dt) } : {}),
    });
    return result;
  }

  configureDomainProfile(input: {
    recordSig: string;
    domainProfile?: string;
  }): void {
    const recordSig = this.#normalizeRecordSig(input.recordSig);
    const profile = this.#stringValue(input.domainProfile)?.toLowerCase();
    if (profile) {
      this.#domainProfiles.set(recordSig, profile);
      return;
    }
    this.#domainProfiles.delete(recordSig);
  }

  async auditTick(input: AuditTickRequest): Promise<Record<string, unknown>> {
    return { status: "stored", tickId: input.tickId, engine: "v1-legacy" };
  }

  subscribeEvents(options: SubscribeOptions): EventSubscription {
    const recordSig = this.#normalizeRecordSig(options.recordSig);
    if (this.#eventRecordSig !== recordSig) {
      if (this.#pollTimer) {
        clearInterval(this.#pollTimer);
        this.#pollTimer = null;
      }
      this.#subscribers.clear();
      this.#resetRunScopedState();
      this.#eventRecordSig = recordSig;
    }
    this.#eventRecordSig = recordSig;
    this.#pollClosed = false;
    this.#startWsCleanupTimer();
    void this.#loadAgentInstanceMetadata();
    void this.#ensureWsConnected();

    if (this.#pollTimer) {
      // Already polling — just add the subscriber
      this.#subscribers.add(options.onEvent);
      return {
        close: () => {
          this.#subscribers.delete(options.onEvent);
        },
      };
    }

    this.#subscribers.add(options.onEvent);

    let lastEventTs = 0;
    const seenEventIds = new Set<string>();

    // Poll every 2 seconds for new events (incremental by timestamp)
    this.#pollTimer = setInterval(async () => {
      if (this.#pollClosed) return;

      try {
        const data = await this.#fetch(this.#hubUrl, "/EventsPageQuery", {
          method: "POST",
          body: JSON.stringify({ pageNum: 0, agentsPerPage: 50 }),
        });
        const timelines: Array<Record<string, unknown>> = (data?.timelines ?? []) as Array<Record<string, unknown>>;
        const newEvents: Record<string, unknown>[] = [];
        let maxTs = lastEventTs;

        for (const tl of timelines) {
          const timeEvents = (tl.timeEvents as Array<Record<string, unknown>>) ?? [];
          for (const evt of timeEvents) {
            const evtStart = Number(evt.timeEventStart ?? 0);
            // Skip events already seen or before last checkpoint
            const evtId = String(evt.timeEventId || `${evt.timeEventStart}_${evt.baseEventType}`);
            if (seenEventIds.has(evtId) || evtStart <= lastEventTs) continue;
            seenEventIds.add(evtId);

            if (evtStart > maxTs) maxTs = evtStart;

            const event = this.#timelineEventRecord(evt, recordSig, this.#tick);
            if (!event) continue;
            newEvents.push(event);
            this.#emit({
              eventId: evtId,
              type: String(event.type ?? "timeline_event"),
              recordSig,
              tickId: this.#tick,
              simTime: this.#tick,
              source: { subsystem: "v1-hub-polling" },
              payload: this.#dropUndefined({
                ...(this.#isRecord(event.payload) ? event.payload : {}),
                ...event,
                payload: undefined,
                rawTimelineEvent: evt,
              }),
            });
          }
        }

        lastEventTs = maxTs;
        // Limit dedup set to prevent unbounded memory
        if (seenEventIds.size > 5000) seenEventIds.clear();
        if (newEvents.length > 0) {
          const merged = [...this.#latestEvents, ...newEvents].slice(-100);
          this.#latestEvents = merged;
        }
      } catch (error) {
        options.onError?.(error as Error);
      }
    }, 2000);

    return {
      close: () => {
        this.#pollClosed = true;
        this.#subscribers.delete(options.onEvent);
        if (this.#pollTimer && this.#subscribers.size === 0) {
          this.close();
        }
      },
    };
  }

  close(): void {
    this.#pollClosed = true;
    this.#subscribers.clear();
    if (this.#pollTimer) { clearInterval(this.#pollTimer); this.#pollTimer = null; }
    if (this.#ws) { this.#ws.close(); this.#ws = null; }
    if (this.#wsReconnectTimer) { clearTimeout(this.#wsReconnectTimer); this.#wsReconnectTimer = null; }
    if (this.#wsHeartbeatTimer) { clearInterval(this.#wsHeartbeatTimer); this.#wsHeartbeatTimer = null; }
    if (this.#wsCleanupTimer) { clearInterval(this.#wsCleanupTimer); this.#wsCleanupTimer = null; }
    if (this.#_msgCountLogTimer) { clearInterval(this.#_msgCountLogTimer); this.#_msgCountLogTimer = null; }
    this.#wsPositions.clear();
    this.#detectedTargets.clear();
    this.#resetRunScopedState();
    this.#eventRecordSig = this.#recordSig;
  }

  // ── Private helpers ───────────────────────────────────────────────────

  #normalizeRecordSig(recordSig: string | undefined): string {
    const normalized = String(recordSig ?? "").trim();
    return normalized.length > 0 ? normalized : this.#recordSig;
  }

  #activateWorldSnapshotEventScope(recordSig: string): void {
    const normalized = this.#normalizeRecordSig(recordSig);
    if (this.#isDiagnosticRecordSig(normalized)) return;
    if (this.#subscribers.size > 0 && this.#eventRecordSig !== normalized) return;
    if (this.#eventRecordSig !== normalized) {
      this.#resetRunScopedState();
      this.#eventRecordSig = normalized;
    }
    this.#activeWorldSnapshotRecordSig = normalized;
    this.#pollClosed = false;
    this.#startWsCleanupTimer();
  }

  #isDiagnosticRecordSig(recordSig: string): boolean {
    return recordSig.startsWith("_diag") || recordSig === "_observe_";
  }

  #domainProfileForRecord(recordSig: string): string | undefined {
    return this.#domainProfiles.get(this.#normalizeRecordSig(recordSig));
  }

  #isForestFireDomain(recordSig: string): boolean {
    return this.#domainProfileForRecord(recordSig) === "forest-fire";
  }

  #resetRunScopedState(): void {
    this.#latestAcks = [];
    this.#latestEvents = [];
    this.#detectedTargets.clear();
    this.#observedTargetsByEntity.clear();
    this.#engineTerminalTargets.clear();
    this.#emittedEngineEffectEvents.clear();
    this.#wsPositions.clear();
    this.#agentRuntimeOverrides.clear();
    this.#activeWorldSnapshotRecordSig = null;
    this.#wsOodaEventSeq = 0;
  }

  #startWsCleanupTimer(): void {
    if (this.#wsCleanupTimer) return;
    this.#wsCleanupTimer = setInterval(() => {
      const cutoff = Date.now() - 60_000;
      for (const [id, pos] of this.#wsPositions) {
        if (pos.ts < cutoff) this.#wsPositions.delete(id);
      }
      // OODA target discoveries are stateful. They remain visible until the
      // matching sensor emits REMOVE; wall-clock expiry makes a quiet but
      // still valid discovery disappear and reappear on the command center.
    }, 30_000);
  }

  #hasActiveEventSession(): boolean {
    return !this.#pollClosed &&
      (this.#subscribers.size > 0 || this.#activeWorldSnapshotRecordSig === this.#eventRecordSig) &&
      this.#eventRecordSig.length > 0;
  }

  #eventRecordSigOf(event: Record<string, unknown>): string | undefined {
    const payload = this.#isRecord(event.payload) ? event.payload : {};
    const value = event.recordSig ?? payload.recordSig;
    return typeof value === "string" && value.length > 0 ? value : undefined;
  }

  #timelineEventRecord(
    evt: Record<string, unknown>,
    recordSig: string,
    tickId: number,
  ): Record<string, unknown> | undefined {
    const type = String(evt.baseEventType || "timeline_event");
    if (this.#isIgnorableTimelineEvent(evt, type)) {
      return undefined;
    }
    const payloads = this.#recordArray(evt.timeEventPayloads);
    const payload = payloads[0] ?? {};
    const targetId = this.#stringValue(
      payload.fireSourceId ??
        payload.fire_source_id ??
        payload.targetId ??
        payload.target_id ??
        payload.entityId ??
        payload.entity_id ??
        evt.targetId ??
        evt.entityId,
    );
    const sourceAgentId = this.#stringValue(
      payload.sourceAgentId ??
        payload.source_agent_id ??
        payload.detectedBy ??
        payload.detected_by ??
        payload.sensorId ??
        payload.sensor_id ??
        evt.sourceAgentId,
    );
    const domainProfile = this.#domainProfileForRecord(recordSig);
    const targetMeta = targetId ? this.#agentInstanceMeta.get(targetId) : undefined;
    const targetAliases = this.#entityAliases(
      { ...(targetMeta ?? {}), ...payload, timeEventName: evt.timeEventName },
      targetId,
      domainProfile,
    );
    const canonicalTargetId = targetId
      ? this.#canonicalEntityId(
          { ...(targetMeta ?? {}), ...payload, timeEventName: evt.timeEventName },
          targetId,
          domainProfile,
        )
      : targetAliases[0];
    const location = payload.location ?? payload.position ?? payload.detectionLocation;
    return this.#dropUndefined({
      eventId: evt.timeEventId || `${evt.timeEventStart}_${evt.baseEventType}`,
      type,
      recordSig,
      tickId,
      simTime: tickId,
      timeEventName: evt.timeEventName,
      timeEventStart: evt.timeEventStart,
      timeEventEnd: evt.timeEventEnd,
      sourceAgentId,
      detectedBy: sourceAgentId,
      sensorId: sourceAgentId,
      targetId,
      entityId: targetId,
      fireSourceId: this.#isFireSourceEntity(
        { ...(targetMeta ?? {}), ...payload, timeEventName: evt.timeEventName },
        targetId,
        domainProfile,
      )
        ? canonicalTargetId ?? targetId
        : undefined,
      canonicalTargetId,
      semanticId: canonicalTargetId,
      targetAliases,
      location,
      payload: this.#dropUndefined({
        ...payload,
        sourceAgentId,
        detectedBy: sourceAgentId,
        sensorId: sourceAgentId,
        targetId,
        entityId: targetId,
        canonicalTargetId,
        semanticId: canonicalTargetId,
        targetAliases,
        location,
        rawTimelineEvent: evt,
      }),
    });
  }

  #isIgnorableTimelineEvent(evt: Record<string, unknown>, type: string): boolean {
    const normalizedType = type.toLowerCase().replace(/[^a-z]/g, "");
    if (normalizedType !== "absolutetimeoutevent") {
      return false;
    }
    const payloads = Array.isArray(evt.timeEventPayloads) ? evt.timeEventPayloads : [];
    const timedOutActions = Array.isArray(evt.axnsTimeOut) ? evt.axnsTimeOut : [];
    const dependencies = Array.isArray(evt.timeEventDependencies)
      ? evt.timeEventDependencies
      : [];
    return payloads.length === 0 &&
      timedOutActions.length === 0 &&
      dependencies.length === 0;
  }

  #actionParamsFromPayload(value: unknown): V1ActionParams {
    if (Array.isArray(value)) return value;
    return this.#isRecord(value) ? value : {};
  }

  #hasActionParams(params: V1ActionParams): boolean {
    return Array.isArray(params)
      ? params.length > 0
      : Object.keys(params).length > 0;
  }

  #normalizeActionParams(
    action: string,
    params: V1ActionParams,
    options: { forDispatch?: boolean; paramsSchema?: Record<string, unknown> } = {},
  ): V1ActionParams {
    if (this.#isWaypointAction(action)) {
      const waypointParams = Array.isArray(params) ? { params } : params;
      return options.forDispatch
        ? this.#normalizeWaypointEngineActionParams(action, waypointParams, options.paramsSchema)
        : this.#normalizeWaypointActionParams(waypointParams);
    }
    if (Array.isArray(params)) return params;
    let engineParams = params;
    if (action === "Height" && params.height !== undefined && params.alt === undefined) {
      engineParams = {
        ...params,
        alt: params.height,
      };
    }
    if (action === "wTWpSCUl") {
      const rawLocation = engineParams.Location ?? engineParams.location;
      const targetId = this.#stringValue(engineParams.targetId ?? engineParams.target_id);
      const location = !targetId || isCompleteLavicLocation(rawLocation)
        ? this.#normalizeLocationActionParam(rawLocation)
        : undefined;
      if (location) {
        engineParams = {
          ...engineParams,
          Location: location,
        };
        delete engineParams.location;
      } else if (targetId) {
        engineParams = { ...engineParams };
        delete engineParams.Location;
        delete engineParams.location;
      }
    }
    return engineParams;
  }

  #normalizeWaypointEngineActionParams(
    action: string,
    params: Record<string, unknown>,
    paramsSchema?: Record<string, unknown>,
  ): Record<string, unknown> {
    const waypointEntry = this.#firstDefinedWaypointEntry(params);
    const waypointValue = waypointEntry?.value;
    const locationParamKey = action === "NewHeading"
      ? this.#waypointActionLocationParamKey(paramsSchema)
      : undefined;
    const outputKey = locationParamKey ?? (waypointEntry?.key === "Location" ? "Location" : "params");
    const directLocation = action === "NewHeading"
      ? this.#normalizeLocationActionParam(waypointValue)
      : undefined;
    if (directLocation) {
      return { [outputKey]: directLocation };
    }
    const waypoints = this.#coerceWaypointList(
      waypointValue,
    );
    const actionWaypoints = action === "NewHeading" ? waypoints.slice(0, 1) : waypoints;
    if (
      action === "NewHeading" &&
      locationParamKey &&
      actionWaypoints[0]
    ) {
      const location = this.#normalizeLocationActionParam(actionWaypoints[0]);
      return location ? { [outputKey]: location } : {};
    }
    if (
      action === "NewHeading" &&
      !Array.isArray(waypointValue) &&
      actionWaypoints[0]
    ) {
      return { params: actionWaypoints[0] };
    }
    return actionWaypoints.length > 0 ? { params: actionWaypoints } : {};
  }

  #normalizeWaypointActionParams(params: Record<string, unknown>): Record<string, unknown> {
    const waypointValue =
      params.params ??
      params.waypoints ??
      params.waypoint ??
      params.targetLocation ??
      params.dropLocation ??
      params.location;
    const waypoints = this.#coerceWaypointList(
      waypointValue,
    );
    const first = waypoints[0];
    const normalized: Record<string, unknown> = {
      ...params,
    };
    if (waypoints.length > 0) {
      normalized.params = !Array.isArray(waypointValue) && first ? first : waypoints;
      normalized.waypoints = waypoints;
    }
    if (first) {
      normalized.waypoint ??= first;
      normalized.lon ??= first.lon;
      normalized.lat ??= first.lat;
      normalized.hgt ??= first.hgt;
    }
    return this.#dropUndefined(normalized);
  }

  #coerceWaypointList(value: unknown): Array<Record<string, number>> {
    const directLocation = this.#coerceLocationValue(value);
    const directWaypoint = directLocation ? this.#numericWaypoint(directLocation) : undefined;
    if (directWaypoint) return [directWaypoint];
    if (Array.isArray(value)) {
      return value.flatMap((entry) => {
        const location = this.#coerceLocationValue(entry);
        return location ? [this.#numericWaypoint(location)].filter(Boolean) as Array<Record<string, number>> : [];
      });
    }
    const location = this.#coerceLocationValue(value);
    const waypoint = location ? this.#numericWaypoint(location) : undefined;
    return waypoint ? [waypoint] : [];
  }

  #firstDefinedWaypointEntry(params: Record<string, unknown>): { key: string; value: unknown } | undefined {
    for (const key of [
      "params",
      "Location",
      "waypoints",
      "waypoint",
      "targetLocation",
      "dropLocation",
      "location",
    ]) {
      if (params[key] !== undefined) {
        return { key, value: params[key] };
      }
    }
    return undefined;
  }

  #numericWaypoint(
    value: { lon: unknown; lat: unknown; hgt?: unknown; ref?: unknown; simTime?: unknown },
  ): Record<string, number> | undefined {
    const lon = Number(value.lon);
    const lat = Number(value.lat);
    const hgt = Number(value.hgt ?? 0);
    if (!Number.isFinite(lon) || !Number.isFinite(lat)) return undefined;
    return {
      lon,
      lat,
      hgt: Number.isFinite(hgt) ? hgt : 0,
    };
  }

  #normalizeLocationActionParam(value: unknown): string[] | undefined {
    const parsed = this.#coerceLocationValue(value);
    if (!parsed) return undefined;
    const lon = Number(parsed.lon);
    const lat = Number(parsed.lat);
    const hgt = Number(parsed.hgt ?? 0);
    const ref = Number(parsed.ref ?? 0);
    const simTime = Number(parsed.simTime ?? 0);
    if (!Number.isFinite(lon) || !Number.isFinite(lat)) return undefined;
    return [
      String(lon),
      String(lat),
      String(Number.isFinite(hgt) ? hgt : 0),
      String(Number.isFinite(ref) ? ref : 0),
      String(Number.isFinite(simTime) ? simTime : 0),
    ];
  }

  #coerceLocationValue(value: unknown): { lon: unknown; lat: unknown; hgt?: unknown; ref?: unknown; simTime?: unknown } | undefined {
    if (Array.isArray(value)) {
      if (value.length < 3) return undefined;
      return {
        lon: value[0],
        lat: value[1],
        hgt: value[2],
        ref: value[3],
        simTime: value[4],
      };
    }
    if (value && typeof value === "object") {
      const record = value as Record<string, unknown>;
      return {
        lon: record.lon ?? record.lng ?? record.longitude,
        lat: record.lat ?? record.latitude,
        hgt: record.hgt ?? record.alt ?? record.height,
        ref: record.ref,
        simTime: record.simTime ?? record.sim_timestamp ?? record.simTimestamp ?? record.t,
      };
    }
    if (typeof value === "string") {
      const trimmed = value.trim();
      if (!trimmed) return undefined;
      if (trimmed.startsWith("[") || trimmed.startsWith("{")) {
        try {
          return this.#coerceLocationValue(JSON.parse(trimmed));
        } catch {
          return undefined;
        }
      }
      return this.#coerceLocationValue(trimmed.split(",").map((entry) => entry.trim()));
    }
    return undefined;
  }

  async #loadAgentInstanceMetadata(): Promise<Map<string, Record<string, unknown>>> {
    if (this.#agentInstanceMetaLoaded && this.#agentInstanceMeta.size > 0) {
      return this.#agentInstanceMeta;
    }
    const [legacyResult, loadedInfoResult] = await Promise.allSettled([
      this.#fetch(this.#hubUrl, "/AgentLoadedInstances"),
      this.#fetch(this.#hubUrl, "/AgentLoadedInfos"),
    ]);
    const legacyData = legacyResult.status === "fulfilled"
      ? legacyResult.value
      : { patternAgents: [] };
    const loadedInfo = loadedInfoResult.status === "fulfilled"
      ? loadedInfoResult.value
      : null;
    const patternAgents = (legacyData?.patternAgents ?? []) as Array<V1AgentInstance>;
    const loadedAgents = this.#recordArray((loadedInfo as Record<string, unknown> | null)?.loadedagents);
    const loadedAgentById = new Map<string, Record<string, unknown>>();
    for (const loaded of loadedAgents) {
      const agentId = this.#stringValue(loaded.agentId);
      if (agentId) loadedAgentById.set(agentId, loaded);
    }

    const ids = new Set<string>();
    for (const pa of patternAgents) {
      const agentId = this.#stringValue(pa.agentId);
      if (agentId) ids.add(agentId);
    }
    for (const agentId of loadedAgentById.keys()) ids.add(agentId);
    if (ids.size === 0) {
      this.#agentInstanceMetaLoaded = false;
      const now = Date.now();
      if (now - this.#lastAgentInstanceMetaUnavailableLogAt > 15_000) {
        this.#lastAgentInstanceMetaUnavailableLogAt = now;
        this.#logger?.warn(
          {
            recordSig: this.#recordSig,
            legacyLoaded: legacyResult.status === "fulfilled",
            loadedInfoLoaded: loadedInfoResult.status === "fulfilled",
            cachedInstanceCount: this.#agentInstanceMeta.size,
          },
          "v1 agent instance metadata unavailable; will retry",
        );
      }
      return this.#agentInstanceMeta;
    }

    let runtimeActionCount = 0;
    this.#agentInstanceMeta.clear();
    for (const agentId of ids) {
      const loaded = loadedAgentById.get(agentId);
      const loadedPattern = this.#isRecord(loaded?.patternData) ? loaded.patternData : {};
      const agentData = this.#isRecord(loaded?.agentData) ? loaded.agentData : {};
      const pa =
        (patternAgents.find((entry) => String(entry.agentId ?? "") === agentId) as Record<string, unknown> | undefined) ??
        loadedPattern;
      const meta = {
        agentId,
        agentKey: pa.agentKey ?? agentData.agentKey ?? "",
        agentKeyword: pa.agentKeyword ?? agentData.agentKeyword ?? "",
        entitySignature: pa.entitySignature ?? agentData.entitySignature ?? "",
        agentInstId: pa.agentInstId ?? agentData.agentInstId ?? "",
        agentEntityId: pa.agentEntityId ?? agentData.agentEntityId ?? "",
        agentLabel: pa.agentLabel ?? agentData.agentLabel ?? "",
        agentName: pa.agentName ?? agentData.agentName ?? "",
        instanceName: pa.instanceName ?? agentData.instanceName ?? "",
        iffcode: pa.iffcode ?? agentData.iffcode ?? "",
        speed0: pa.speed0 ?? agentData.speed0 ?? 0,
        azimuth: pa.azimuth ?? agentData.azimuth ?? 0,
        ncycles: pa.ncycles ?? agentData.ncycles ?? 0,
        asmParentPath: pa.asmParentPath ?? agentData.asmParentPath ?? "",
        asmOffsets: pa.asmOffsets ?? agentData.asmOffsets,
        waypoints: pa.waypoints ?? agentData.waypoints,
        axns: this.#firstRecordArray(agentData.axns, pa.axns, agentData.actions, pa.actions),
        freelanceableDynamics: this.#firstRecordArray(pa.freelanceableDynamics, agentData.freelanceableDynamics),
        locatableDynamics: this.#firstRecordArray(pa.locatableDynamics, agentData.locatableDynamics),
        navigatableDynamics: this.#firstRecordArray(pa.navigatableDynamics, agentData.navigatableDynamics),
        missionableDynamics: this.#firstRecordArray(pa.missionableDynamics, agentData.missionableDynamics),
        fldmds: this.#firstRecordArray(pa.fldmds, agentData.fldmds, pa.fieldMedias, agentData.fieldMedias),
      };
      runtimeActionCount += this.#runtimeActionsFromAgent(meta).length;
      this.#agentInstanceMeta.set(agentId, {
        ...meta,
      });
    }
    this.#agentInstanceMetaLoaded = true;
    if (ids.size > 0) {
      this.#logger?.info(
        {
          recordSig: this.#recordSig,
          instanceCount: ids.size,
          loadedInfoCount: loadedAgents.length,
          runtimeActionCount,
        },
        "loaded v1 agent instance metadata with runtime actions",
      );
    }
    return this.#agentInstanceMeta;
  }

  #runtimeActionsFromAgent(agent: Record<string, unknown>): Array<Record<string, unknown>> {
    const actions: Array<Record<string, unknown>> = [];
    const seen = new Set<string>();
    const fields = [
      ["freelanceableDynamics", "freelanceable"],
      ["locatableDynamics", "locatable"],
      ["navigatableDynamics", "navigatable"],
      ["missionableDynamics", "missionable"],
    ] as const;
    for (const [field, dynamicKind] of fields) {
      for (const dynamic of this.#recordArray(agent[field])) {
        const records = Array.isArray(dynamic.actions)
          ? dynamic.actions.filter(this.#isRecord)
          : [dynamic];
        for (const record of records) {
          const keyword = this.#stringValue(
            record.axnKeyword ??
              record.keyword ??
              record.actionKeyword ??
              record.actionTypeOODA ??
              record.action,
          );
          if (!keyword) continue;
          const actionRecordId = this.#stringValue(
            record.actionId ??
              record.actionSig ??
              record.axnSig ??
              record.id ??
              record.sig ??
              record.uuid ??
              dynamic.actionId ??
              dynamic.actionSig ??
              dynamic.axnSig ??
              dynamic.id ??
              dynamic.sig ??
              dynamic.uuid,
          );
          const actionKey = actionRecordId
            ? `${dynamicKind}:${actionRecordId}:${keyword}`
            : `${dynamicKind}:${keyword}`;
          const dedupKey = actionKey;
          if (seen.has(dedupKey)) continue;
          seen.add(dedupKey);
          actions.push({
            ...record,
            keyword,
            axnKeyword: keyword,
            name: this.#stringValue(
              record.axnNameI18n ??
                record.actionNameI18n ??
                record.nameI18n ??
                record.axnName ??
                record.name ??
                record.title,
            ) ?? keyword,
            actionKey,
            dynamicKind,
            source: field,
            poiCmd: true,
            paramsSchema: this.#actionParamsSchema(record),
            rawAction: record,
          });
        }
      }
    }
    for (const record of this.#recordArray(agent.axns ?? agent.actions)) {
      const keyword = this.#stringValue(
        record.axnKeyword ??
          record.keyword ??
          record.actionKeyword ??
          record.actionTypeOODA ??
          record.action,
      );
      if (!keyword) continue;
      const actionRecordId = this.#stringValue(
        record.scriptId ??
          record.actionId ??
          record.actionSig ??
          record.axnSig ??
          record.id ??
          record.sig ??
          record.uuid,
      );
      const actionKey = actionRecordId
        ? `agent-action:${actionRecordId}:${keyword}`
        : `agent-action:${keyword}`;
      if (seen.has(actionKey)) continue;
      seen.add(actionKey);
      actions.push({
        ...record,
        keyword,
        axnKeyword: keyword,
        name: this.#stringValue(
          record.axnNameI18n ??
            record.actionNameI18n ??
            record.nameI18n ??
            record.axnName ??
            record.name ??
            record.title,
        ) ?? keyword,
        actionKey,
        dynamicKind: "agent-action",
        source: "AgentLoadedInfos.agentData.axns",
        poiCmd: false,
        dispatchKind: "agent_command",
        paramsSchema: this.#actionParamsSchema(record),
        rawAction: record,
      });
    }
    return actions;
  }

  #runtimeActionParamsSchema(agentId: string, action: string): Record<string, unknown> | undefined {
    if (!agentId || !action) return undefined;
    const agent = this.#agentInstanceMeta.get(agentId);
    if (!agent) return undefined;
    const normalizedAction = action.trim().toLowerCase();
    for (const runtimeAction of this.#runtimeActionsFromAgent(agent)) {
      const keyword = this.#stringValue(
        runtimeAction.keyword ??
          runtimeAction.axnKeyword ??
          runtimeAction.actionKeyword ??
          runtimeAction.action,
      );
      if (keyword?.trim().toLowerCase() !== normalizedAction) continue;
      const schema = runtimeAction.paramsSchema;
      return this.#isRecord(schema) ? schema : undefined;
    }
    return undefined;
  }

  #dispatchExecutionCommand(input: {
    endpoint: string;
    requestBody: Record<string, unknown>;
    action: string;
    agentId: string;
    targetId?: string;
  }): Record<string, unknown> {
    return this.#dropUndefined({
      adapter: "gaeactor-v1",
      method: "POST",
      endpoint: input.endpoint,
      action: input.action,
      agentId: input.agentId,
      targetId: input.targetId,
      requestBody: input.requestBody,
    });
  }

  #actionParamsSchema(record: Record<string, unknown>): Record<string, unknown> {
    const result: Record<string, unknown> = {};
    for (const key of [
      "paramsSchema",
      "params",
      "parameters",
      "inputVar",
      "inputVars",
      "axnVars",
      "vardefs",
      "varDefs",
      "defaultVars",
    ]) {
      if (record[key] !== undefined) result[key] = record[key];
    }
    return result;
  }

  #waypointActionLocationParamKey(schema: Record<string, unknown> | undefined): string | undefined {
    if (!schema || Object.keys(schema).length === 0) return undefined;
    const visitVardefs = (value: unknown): string | undefined => {
      if (!Array.isArray(value)) return undefined;
      for (const entry of value) {
        if (!this.#isRecord(entry)) continue;
        const type = this.#stringValue(entry.varType ?? entry.type ?? entry.valueType);
        if (type?.trim().toLowerCase() !== "location") continue;
        return this.#stringValue(entry.varKeyword ?? entry.varSig ?? entry.name ?? entry.keyword);
      }
      return undefined;
    };

    return visitVardefs(schema.vardefs) ??
      visitVardefs(schema.varDefs) ??
      visitVardefs(schema.defaultVars) ??
      visitVardefs(schema.parameters);
  }

  #sensingDomainsFromAgent(agent: Record<string, unknown>): Array<Record<string, unknown>> {
    const domains: Array<Record<string, unknown>> = [];
    const fields = this.#firstRecordArray(agent.fldmds, agent.fieldMedias, agent.fieldMedia);
    for (const field of fields) {
      const smds = this.#firstRecordArray(field.smds, field.sensingMedias, field.sensingMedia);
      for (const smd of smds) {
        const rangeMeters = this.#finiteNumber(smd.radius ?? smd.rangeMeters ?? smd.range ?? smd.distance);
        const emgwpty = this.#finiteNumber(smd.emgwpty ?? smd.emwTypeCode);
        const frqusage = this.#finiteNumber(smd.frqusage ?? smd.usageCode);
        const label = this.#stringValue(field.fldmdName ?? field.name ?? field.label) ?? "感知域";
        const fieldKey = this.#stringValue(field.fldmdkey ?? smd.fldid ?? smd.fieldKey);
        const modsig = this.#stringValue(smd.modsig ?? smd.sensingMediaModsig);
        const domain = {
          id: modsig ?? fieldKey ?? `${label}:${domains.length + 1}`,
          fieldKey,
          modsig,
          label,
          type: emgwpty === 64 ? "visual" : "sensing",
          rangeMeters,
          radius: rangeMeters,
          emwType: emgwpty === 64 ? "visible_light" : undefined,
          emgwpty,
          usage: frqusage === 8 ? "detection" : undefined,
          frqusage,
          sensorCorePlugin: this.#stringValue(smd.sensorCorePlugin),
          sensorFusionUnit: this.#stringValue(field.sensorFusionUnit),
          passive: Boolean(field.passive),
          rawField: field,
          rawSensingMedia: smd,
        };
        if (domain.rangeMeters !== undefined || domain.modsig || domain.fieldKey) {
          domains.push(domain);
        }
      }
    }
    return domains;
  }

  #recordArray(value: unknown): Array<Record<string, unknown>> {
    return Array.isArray(value) ? value.filter(this.#isRecord) : [];
  }

  #firstRecordArray(...values: unknown[]): Array<Record<string, unknown>> {
    for (const value of values) {
      const records = this.#recordArray(value);
      if (records.length > 0) return records;
    }
    return [];
  }

  #isRecord(value: unknown): value is Record<string, unknown> {
    return Boolean(value && typeof value === "object" && !Array.isArray(value));
  }

  #stringValue(value: unknown): string | undefined {
    return typeof value === "string" && value.trim().length > 0
      ? value.trim()
      : undefined;
  }

  #uniqueStrings(values: unknown[]): string[] {
    const result: string[] = [];
    const seen = new Set<string>();
    const visit = (value: unknown) => {
      if (Array.isArray(value)) {
        for (const entry of value) visit(entry);
        return;
      }
      const string = this.#stringValue(value);
      if (!string || seen.has(string)) return;
      seen.add(string);
      result.push(string);
    };
    for (const value of values) visit(value);
    return result;
  }

  #entityAliases(
    entity: Record<string, unknown> | undefined,
    fallbackId?: string,
    domainProfile?: string,
  ): string[] {
    const aliases = this.#uniqueStrings([
      fallbackId,
      entity?.id,
      entity?.agentId,
      entity?.agent_id,
      entity?.agentInstId,
      entity?.agentEntityId,
      entity?.targetId,
      entity?.target_id,
      entity?.entityId,
      entity?.fireSourceId,
      entity?.fire_source_id,
      entity?.canonicalTargetId,
      entity?.semanticId,
      entity?.entitySignature,
      entity?.agentKeyword,
      entity?.agentKey,
      entity?.targetAliases,
    ]);
    for (const text of [
      entity?.entitySignature,
      entity?.agentKeyword,
      entity?.agentKey,
      entity?.agentName,
      entity?.instanceName,
      entity?.targetName,
      entity?.label,
      entity?.timeEventName,
    ]) {
      const normalized = this.#semanticAliasFromText(text, domainProfile);
      if (normalized && !aliases.includes(normalized)) aliases.push(normalized);
    }
    return aliases;
  }

  #semanticAliasFromText(value: unknown, domainProfile?: string): string | undefined {
    if (domainProfile !== "forest-fire") return undefined;
    const text = this.#stringValue(value);
    if (!text) return undefined;
    const lower = text.toLowerCase().replaceAll("_", "-");
    const fireSourceMatch = lower.match(/fire\s*-?\s*source\s*-?\s*0*(\d+)/) ??
      lower.match(/fire-source-0*(\d+)/) ??
      text.match(/火源\s*0*(\d+)/);
    if (!fireSourceMatch) return undefined;
    return `fire-source-${fireSourceMatch[1].padStart(3, "0")}`;
  }

  #canonicalEntityId(
    entity: Record<string, unknown> | undefined,
    fallbackId: string,
    domainProfile?: string,
  ): string {
    return this.#entityAliases(entity, fallbackId, domainProfile).find((alias) =>
      /^fire-source-\d+$/i.test(alias),
    ) ?? fallbackId;
  }

  #isFireSourceEntity(
    entity: Record<string, unknown> | undefined,
    fallbackText?: string,
    domainProfile?: string,
  ): boolean {
    if (domainProfile !== "forest-fire") return false;
    const aliases = this.#entityAliases(entity, fallbackText, domainProfile);
    if (aliases.some((alias) => /^fire-source-\d+$/i.test(alias))) return true;
    const text = [
      fallbackText,
      entity?.type,
      entity?.targetType,
      entity?.role,
      entity?.label,
      entity?.targetName,
      entity?.agentName,
      entity?.instanceName,
      entity?.agentKeyword,
      entity?.entitySignature,
      entity?.agentKey,
    ].map((entry) => String(entry ?? "").toLowerCase()).join(" ");
    return text.includes("fire_source") ||
      text.includes("fire-source") ||
      text.includes("fire source") ||
      text.includes("火源");
  }

  #shouldRestrictWorldTargetsToFireSources(
    recordSig: string,
    platforms?: Array<Record<string, unknown>>,
  ): boolean {
    void platforms;
    return this.#isForestFireDomain(recordSig);
  }

  #shouldIncludeWorldTarget(input: {
    recordSig: string;
    entityId: string;
    targetMeta?: Record<string, unknown>;
    targetName?: string;
    platforms?: Array<Record<string, unknown>>;
  }): boolean {
    if (!this.#shouldRestrictWorldTargetsToFireSources(input.recordSig, input.platforms)) {
      return true;
    }
    const targetName = input.targetName ?? this.#platformDisplayName(input.targetMeta, input.entityId);
    return this.#isFireSourceEntity(
      input.targetMeta,
      targetName,
      this.#domainProfileForRecord(input.recordSig),
    );
  }

  #shouldIncludeWorldEvent(event: Record<string, unknown>, recordSig: string): boolean {
    if (!this.#shouldRestrictWorldTargetsToFireSources(recordSig)) return true;
    const payload = this.#isRecord(event.payload) ? event.payload : {};
    const type = String(
      event.type ?? event.eventType ?? payload.type ?? payload.eventType ?? payload.baseEventType ?? "",
    ).toLowerCase();
    const targetEvent = type.includes("target") || type.includes("detect") || type.includes("sensing");
    if (!targetEvent) return true;
    const targetId = this.#stringValue(
      event.targetId ??
        event.entityId ??
        event.fireSourceId ??
        event.canonicalTargetId ??
        payload.targetId ??
        payload.entityId ??
        payload.fireSourceId ??
        payload.canonicalTargetId,
    );
    const targetMeta = targetId ? this.#agentInstanceMeta.get(targetId) : undefined;
    const targetName = targetId
      ? this.#platformDisplayName(targetMeta, targetId)
      : this.#stringValue(event.targetName ?? payload.targetName ?? event.timeEventName ?? payload.timeEventName) ?? "";
    return this.#isFireSourceEntity(
      { ...(targetMeta ?? {}), ...payload, ...event },
      targetName,
      this.#domainProfileForRecord(recordSig),
    );
  }

  #dropUndefined(value: Record<string, unknown>): Record<string, unknown> {
    return Object.fromEntries(
      Object.entries(value).filter(([, entry]) => entry !== undefined),
    );
  }

  #finiteNumber(value: unknown): number | undefined {
    const numberValue = typeof value === "number" ? value : Number(value);
    return Number.isFinite(numberValue) ? numberValue : undefined;
  }

  #parentAgentIdFromPath(path: string, agentId: string): string | undefined {
    if (!path) return undefined;
    const parts = path.split("/").filter((part) => part.length > 0);
    if (parts.length <= 1) return undefined;
    const selfIndex = parts.lastIndexOf(agentId);
    if (selfIndex > 0) return parts[selfIndex - 1];
    return parts[parts.length - 2];
  }

  #assemblyTarget(
    entityId: string,
    platformMap?: Map<string, Record<string, unknown>>,
  ): {
    targetId: string;
    observedEntityId: string;
    target: Record<string, unknown> | undefined;
    observed: Record<string, unknown> | undefined;
  } {
    const observed = platformMap?.get(entityId) ?? this.#agentInstanceMeta.get(entityId);
    const path = this.#stringValue(observed?.asmParentPath)?.split("/").filter(Boolean) ?? [];
    const rootId = path.length > 1 && path[path.length - 1] === entityId ? path[0] : entityId;
    const root = platformMap?.get(rootId) ?? this.#agentInstanceMeta.get(rootId);
    const target = root ?? observed;
    return {
      targetId: root ? rootId : entityId,
      observedEntityId: entityId,
      target,
      observed,
    };
  }

  #assemblyTargetAliases(
    targetId: string,
    observedEntityId: string,
    target: Record<string, unknown> | undefined,
    domainProfile?: string,
  ): string[] {
    const childIds = [...this.#agentInstanceMeta.entries()]
      .filter(([agentId, metadata]) => {
        const path = this.#stringValue(metadata.asmParentPath)?.split("/").filter(Boolean) ?? [];
        return agentId !== targetId && path.length > 1 && path[0] === targetId;
      })
      .map(([agentId]) => agentId);
    return this.#uniqueStrings([
      this.#entityAliases(target, targetId, domainProfile),
      observedEntityId,
      childIds,
    ]);
  }

  #hasOtherAssemblyObservation(sensorId: string, targetId: string, excludedEntityId: string): boolean {
    for (const observation of this.#detectedTargets.values()) {
      if (observation.sensorId !== sensorId || observation.entityId === excludedEntityId) continue;
      if (this.#assemblyTarget(observation.entityId).targetId === targetId) return true;
    }
    return false;
  }

  #isTerminalPlatform(platform: Record<string, unknown> | undefined): boolean {
    const status = this.#stringValue(platform?.status)?.toLowerCase();
    const effect = this.#stringValue(platform?.effectState)?.toLowerCase();
    return ["removed", "destroyed", "disabled", "invalid", "dead", "inactive"].includes(status ?? "") ||
      ["destroyed", "disabled", "invalid"].includes(effect ?? "");
  }

  #findPosition(sensingData: V1SensingInfo, agentId: string) {
    if (!sensingData?.sensingInfos) return null;
    for (const info of sensingData.sensingInfos) {
      if (info.bid !== agentId) continue;
      for (const modsig of info.modsigaids ?? []) {
        for (const aid of modsig.aidinfos ?? []) {
          if (aid.bvalid && aid.alon != null && aid.alat != null) {
            return { lon: aid.alon, lat: aid.alat, hgt: aid.ahgt ?? 0 };
          }
        }
        // Also try non-bvalid entries as fallback
        for (const aid of modsig.aidinfos ?? []) {
          if (aid.alon != null && aid.alat != null) {
            return { lon: aid.alon, lat: aid.alat, hgt: aid.ahgt ?? 0 };
          }
        }
      }
    }
    return null;
  }

  #iffcodeToRole(iffcode?: string): string {
    if (!iffcode) return "unknown";
    const lower = iffcode.toLowerCase();
    if (lower.includes("red")) return "hostile";
    if (lower.includes("blue")) return "friendly";
    return iffcode;
  }

  // ── WebSocket position streaming ────────────────────────────────────

  /** Connect to the C++ engine's binary position WebSocket with heartbeat and exponential backoff. */
  async #ensureWsConnected(): Promise<void> {
    if (this.#pollClosed) return;
    if (this.#ws?.readyState === WebSocket.OPEN || this.#ws?.readyState === WebSocket.CONNECTING) return;

    // Clean up stale state from previous connection
    if (this.#ws) { try { this.#ws.close(); } catch { /* */ } this.#ws = null; }
    if (this.#wsHeartbeatTimer) { clearInterval(this.#wsHeartbeatTimer); this.#wsHeartbeatTimer = null; }

    // Ensure protobuf schema is loaded
    if (!this.#protoRoot) {
      await this.#loadProto();
      if (!this.#protoRoot) {
        this.#scheduleReconnect();
        return;
      }
    }

    // Discover WS URL if not configured (only on first attempt)
    if (!this.#wsUrl) {
      this.#wsUrl = await this.#discoverWsUrl();
      if (!this.#wsUrl) {
        console.warn("[v1-WS] auto-discovery failed — no WS URL from Hub");
        this.#scheduleReconnect();
        return;
      }
    }
    console.warn("[v1-WS] connecting to", this.#wsUrl);

    return new Promise((resolve) => {
      try {
        const ws = new WebSocket(this.#wsUrl!);
        this.#ws = ws;

        ws.on("open", () => {
          console.warn("[v1-WS] connected to", this.#wsUrl);
          this.#wsRetryCount = 0; // reset backoff on success
          // Heartbeat: ping every 30s to detect zombie connections
          this.#wsHeartbeatTimer = setInterval(() => {
            if (ws.readyState === WebSocket.OPEN) ws.ping();
          }, 30_000);
          resolve();
        });

        ws.on("message", (data: Buffer) => {
          this.#handleBinaryMessage(data);
        });

        ws.on("close", () => {
          this.#ws = null;
          if (this.#wsHeartbeatTimer) { clearInterval(this.#wsHeartbeatTimer); this.#wsHeartbeatTimer = null; }
          this.#scheduleReconnect();
        });

        ws.on("error", () => {
          const isConnecting = ws.readyState === WebSocket.CONNECTING;
          if (!isConnecting) {
            this.#ws = null;
            if (this.#wsHeartbeatTimer) { clearInterval(this.#wsHeartbeatTimer); this.#wsHeartbeatTimer = null; }
            this.#scheduleReconnect();
          }
          resolve(); // unblock getSnapshot
        });

        // Timeout: resolve after 5s even if not connected
        setTimeout(() => {
          if (this.#ws?.readyState !== WebSocket.OPEN) resolve();
        }, 5000);
      } catch {
        this.#scheduleReconnect();
        resolve();
      }
    });
  }

  #shouldLogDomainDispatchAction(recordSig: string, action: string): boolean {
    return this.#isForestFireDomain(recordSig) && [
      "NewHeading",
      "NewHeadings",
      "PolygonHeadings",
      "setAircraftSpeedHeadingHeight",
      "releaseFireSuppressionBomb",
    ].includes(action);
  }

  #isWaypointAction(action: string): boolean {
    return [
      "NewHeading",
      "NewHeadings",
      "PolygonHeadings",
    ].includes(action);
  }

  /** Exponential backoff reconnect: 3s → 6s → 12s → 24s → max 60s */
  #scheduleReconnect() {
    if (this.#pollClosed) return;
    if (this.#wsReconnectTimer) clearTimeout(this.#wsReconnectTimer);
    const delay = Math.min(3_000 * Math.pow(2, this.#wsRetryCount), 60_000);
    this.#wsRetryCount++;
    this.#wsReconnectTimer = setTimeout(() => this.#ensureWsConnected(), delay);
  }

  /** Auto-discover WebSocket URL from the Hub's /RuntimeData endpoint. */
  async #discoverWsUrl(): Promise<string | null> {
    try {
      // Get patternSig from loaded experiment
      const info = await this.#fetch(this.#hubUrl, "/AgentLoadedInfos").catch(() => null);
      const typedInfo = info as Record<string, unknown> | null;
      const patternSig =
        (typedInfo?.doeConfigSig as string | undefined) ??
        (typedInfo?.doeInstSignature as string | undefined);
      if (!patternSig) return null;

      const payloads = patternSig ? [{ patternSig }, {}] : [{}];
      for (const payload of payloads) {
        const rtData = await this.#fetch(this.#hubUrl, "/RuntimeData", {
          method: "POST",
          body: JSON.stringify(payload),
        }).catch(() => null);
        const wsUrl = (rtData as Record<string, unknown> | null)?.websocketUrl as string | undefined;
        const normalized = this.#normalizeWsUrl(wsUrl);
        if (normalized) return normalized;
      }
      return null;
    } catch {
      return null;
    }
  }

  #normalizeWsUrl(wsUrl: string | undefined): string | null {
    if (!wsUrl) return null;
    try {
      const parsed = new URL(wsUrl);
      if (parsed.hostname === "0.0.0.0") {
        parsed.hostname = "127.0.0.1";
      }
      return parsed.toString();
    } catch {
      return wsUrl;
    }
  }

  /** Lazy-load the protobuf schema for agent position messages. */
  async #loadProto(): Promise<protobuf.Root | null> {
    if (this.#protoRoot) return this.#protoRoot;
    if (this.#protoLoading) return this.#protoLoading;

    this.#protoLoading = (async () => {
      try {
        const __filename = fileURLToPath(import.meta.url);
        const __dirname = dirname(__filename);
        const protoPath = join(__dirname, "..", "..", "proto", "AgentPositionInfo.proto");
        const protoText = await readFile(protoPath, "utf8");
        return protobuf.parse(protoText).root;
      } catch {
        console.warn("[v1-WS] failed to load proto file, positions disabled");
        return null;
      }
    })();

    this.#protoRoot = await this.#protoLoading;
    this.#protoLoading = null;
    return this.#protoRoot;
  }

  /** Parse binary position data using protobuf (msg_transentityhexidxpostdata_array). */
  #handleBinaryMessage(data: Buffer): void {
    try {
      if (data.length < 16) return;

      const magic = data.readUInt32LE(0);
      if (magic !== 0xFCFDFEFF) return;

      const datatype = data.readUInt32LE(8);
      const datalen = data.readUInt32LE(12);

      if (this.#debugEventPipeline) {
        // Track message type counts (log once every 5s)
        this.#_msgCounts[datatype] = (this.#_msgCounts[datatype] ?? 0) + 1;
        if (!this.#_msgCountLogTimer) {
          this.#_msgCountLogTimer = setInterval(() => {
            const counts = this.#_msgCounts;
            if (Object.keys(counts).length > 0) {
              console.warn("[v1-WS] msg types:",
                Object.entries(counts).map(([k, v]) => `0x${Number(k).toString(16)}=${v}`).join(", "));
            }
          }, 5000);
        }
      }

      // Handle type 0x0D (position) and 0x10 (event) — both protobuf-encoded
      if ((datatype === 0x0D || datatype === 0x10) && datalen >= 2) {
        const protoBuf = Buffer.from(data.subarray(16, 16 + datalen));
        if (datatype === 0x0D) this.#parsePositionProto(protoBuf);
        else this.#parseTargetEventProto(protoBuf);
      }
    } catch {
      // ignore parse errors for individual frames
    }
  }

  /** Parse protobuf position data and cache positions. */
  #parsePositionProto(protoBuf: Uint8Array): void {
    if (!this.#protoRoot) return;

    try {
      const MessageType = this.#protoRoot.lookupType("msg.AgentPositionInfo.msg_transentityhexidxpostdata_array");
      const message = MessageType.decode(protoBuf) as unknown as Record<string, unknown>;
      const entries = message.transentityhexidxpostdata as Array<Record<string, unknown>>;
      if (!entries?.length) return;

      const now = Date.now();
      for (const entry of entries) {
        const dst = String(entry.uilddst ?? "");
        const src = String(entry.uildsrc ?? "");
        // uilddst is often "0"; prefer uildsrc as the reporting agent ID
        const agentId = dst.length > 6 ? dst : src;
        const info = entry.entityinfo as Record<string, unknown> | undefined;
        if (!info || !agentId || agentId === "0") continue;

        // Standard proto: PARAMLongitude/Latitude are double (*10^7), yaw=float(rad), speed=int32
        const lon = Number(info.PARAMLongitude ?? info.PARAM_longitude ?? 0) / 10_000_000;
        const lat = Number(info.PARAMLatitude ?? info.PARAM_latitude ?? 0) / 10_000_000;
        const hgt = Number(info.PARAMAmsl ?? info.PARAM_amsl ?? 0) / 1000;
        const yaw = Number(info.PARAMYaw ?? info.PARAM_yaw ?? 0);
        const speed = Number(info.PARAMSpeed ?? info.PARAM_speed ?? 0) / 1000;

        this.#wsPositions.set(agentId, {
          lon, lat, hgt,
          heading: yaw, // already in degrees from proto
          speed,
          ts: now,
        });
      }
    } catch {
      // ignore individual message errors
    }
  }

  /** Parse target detection events: try protobuf first, fallback to raw C struct. */
  #parseTargetEventProto(protoBuf: Uint8Array): void {
    // Try protobuf decode first
    if (this.#protoRoot) {
      try {
        const MessageType = this.#protoRoot.lookupType(
          "msg.AgentPositionInfo.msg_transeventlistdatasimple_array"
        );
        const message = MessageType.decode(protoBuf) as unknown as Record<string, unknown>;
        const entries = message.transeventlistdatasimple as Array<Record<string, unknown>>;

        if (this.#debugEventPipeline && !this.#_eventLogged) {
          this.#_eventLogged = true;
          console.warn("[v1-WS] 0x10 proto ok, entries:", entries?.length ?? 0);
        }

        if (entries?.length) {
          this.#applyEventEntries(entries);
          return;
        }
      } catch {
        // fall through to raw binary
      }
    }

    // Fallback: raw C struct parsing. internal_transformdata_define.h and the
    // nested transformdata_define.h structs are both under #pragma pack(1).
    // A transeventlistdatasimple therefore occupies exactly 481 bytes.
    const rawEventSize = 481;
    if (protoBuf.length >= rawEventSize && protoBuf.length % rawEventSize === 0) {
      try {
        const buf = Buffer.from(protoBuf);
        if (this.#debugEventPipeline && !this.#_rawLogged) {
          this.#_rawLogged = true;
          console.warn("[v1-WS] 0x10 packed raw fallback: bufLen=", buf.length,
            "entries=", buf.length / rawEventSize,
            "eventType=", buf.readInt32LE(0),
            "entityIdRaw=", buf.readBigUInt64LE(16).toString());
        }
        const eventInfoOffset = 8;
        const sensorPositionOffset = eventInfoOffset + 24;
        const entityPositionOffset = eventInfoOffset + 127;
        const distanceOffset = eventInfoOffset + 421;
        const positionLongitudeOffset = 34;
        const positionLatitudeOffset = 38;
        const positionAltitudeOffset = 42;
        const positionYawOffset = 62;
        const positionSpeedOffset = 66;

        for (let entryOffset = 0; entryOffset < buf.length; entryOffset += rawEventSize) {
          const eventType = buf.readInt32LE(entryOffset);
          if (eventType < 1 || eventType > 3) continue;

          const sensorId = buf.readBigUInt64LE(entryOffset + 8).toString();
          const entityId = buf.readBigUInt64LE(entryOffset + 16).toString();
          if (sensorId === entityId || entityId === "0") continue;
          if (!this.#hasActiveEventSession()) return;

          const targetKey = this.#targetDetectionKey(sensorId, entityId);
          const targetMeta = this.#agentInstanceMeta.get(entityId);
          if (!this.#shouldIncludeWorldTarget({
            recordSig: this.#eventRecordSig,
            entityId,
            targetMeta,
          })) {
            this.#detectedTargets.delete(targetKey);
            continue;
          }

          const occurredAtMs = Date.now();
          if (eventType === 2) {
            this.#recordWsOodaTargetEvent({ eventType, sensorId, entityId, occurredAtMs });
            this.#detectedTargets.delete(targetKey);
            continue;
          }

          const entityPosition = entryOffset + entityPositionOffset;
          const sensorPosition = entryOffset + sensorPositionOffset;
          const lon = buf.readInt32LE(entityPosition + positionLongitudeOffset) / 10_000_000;
          const lat = buf.readInt32LE(entityPosition + positionLatitudeOffset) / 10_000_000;
          const hgt = buf.readDoubleLE(entityPosition + positionAltitudeOffset) / 1000;
          const yaw = buf.readFloatLE(entityPosition + positionYawOffset);
          const speed = buf.readInt32LE(entityPosition + positionSpeedOffset) / 1000;
          const sensorLon = buf.readInt32LE(sensorPosition + positionLongitudeOffset) / 10_000_000;
          const sensorLat = buf.readInt32LE(sensorPosition + positionLatitudeOffset) / 10_000_000;
          const sensorHgt = buf.readDoubleLE(sensorPosition + positionAltitudeOffset) / 1000;
          const distance = buf.readDoubleLE(entryOffset + distanceOffset);

          const previous = this.#detectedTargets.get(targetKey);
          this.#detectedTargets.set(targetKey, {
            entityId, sensorId, recordSig: this.#eventRecordSig,
            eventType: eventType === 3 || previous?.eventType === 3 ? 3 : eventType,
            lon, lat, hgt, heading: yaw, speed, distance,
            sensorLon, sensorLat, sensorHgt,
            ts: occurredAtMs, tick: this.#tick,
          });
          this.#recordWsOodaTargetEvent({
            eventType, sensorId, entityId,
            lon, lat, hgt, heading: yaw, speed, distance,
            sensorLon, sensorLat, sensorHgt,
            occurredAtMs,
          });
        }
      } catch {
        // ignore
      }
    }
  }

  #applyEventEntries(entries: Array<Record<string, unknown>>) {
    const now = Date.now();
    for (const entry of entries) {
      const innerEvent = entry.event as Record<string, unknown> | undefined;
      const eventInfo = innerEvent?.eventifo as Record<string, unknown> | undefined;
      if (!eventInfo) continue;

      const eventType = Number(innerEvent?.eventType ?? entry.eventType ?? 0) as 0 | 1 | 2 | 3;
      const entityId = String(eventInfo.mEntityid ?? eventInfo.m_entityid ?? "");
      if (!entityId || entityId === "0") continue;

      const sensorId = String(eventInfo.mSensorid ?? eventInfo.m_sensorid ?? "");
      if (sensorId === entityId) continue;
      if (!this.#hasActiveEventSession()) continue;
      const isWatched = this.#_watchIds.has(entityId);
      const targetKey = this.#targetDetectionKey(sensorId, entityId);
      const targetMeta = this.#agentInstanceMeta.get(entityId);
      if (!this.#shouldIncludeWorldTarget({
        recordSig: this.#eventRecordSig,
        entityId,
        targetMeta,
      })) {
        this.#detectedTargets.delete(targetKey);
        continue;
      }

      if (eventType === 2) {
        if (isWatched) {
          this.#_watchHit("applyEventEntries", {
            eventType: "REMOVE", sensorId, entityId,
            detectedCount: this.#detectedTargets.size,
          });
        }
        this.#recordWsOodaTargetEvent({
          eventType,
          sensorId,
          entityId,
          occurredAtMs: now,
        });
        this.#detectedTargets.delete(targetKey);
        continue;
      }

      if (eventType !== 1 && eventType !== 3) continue;

      const posInfo = (eventInfo.mEntityposinfo ?? eventInfo.m_entityposinfo) as Record<string, unknown> | undefined;
      if (!posInfo) continue;

      const lon = Number(posInfo.PARAMLongitude ?? posInfo.PARAM_longitude ?? 0) / 10_000_000;
      const lat = Number(posInfo.PARAMLatitude ?? posInfo.PARAM_latitude ?? 0) / 10_000_000;
      const hgt = Number(posInfo.PARAMAmsl ?? posInfo.PARAM_amsl ?? 0) / 1000;
      const yaw = Number(posInfo.PARAMYaw ?? posInfo.PARAM_yaw ?? 0);
      const speed = Number(posInfo.PARAMSpeed ?? posInfo.PARAM_speed ?? 0) / 1000;
      const distance = Number(eventInfo.mDistance ?? eventInfo.m_distance ?? 0);

      const sPos = (eventInfo.mSensorposinfo ?? eventInfo.m_sensorposinfo) as Record<string, unknown> | undefined;
      const sensorLon = sPos ? (Number(sPos.PARAMLongitude ?? sPos.PARAM_longitude ?? 0) / 10_000_000) : undefined;
      const sensorLat = sPos ? (Number(sPos.PARAMLatitude ?? sPos.PARAM_latitude ?? 0) / 10_000_000) : undefined;
      const sensorHgt = sPos ? (Number(sPos.PARAMAmsl ?? sPos.PARAM_amsl ?? 0) / 1000) : undefined;

      if (isWatched) {
        this.#_watchHit("applyEventEntries", {
          eventType: ({ 1: "ADD", 3: "UPDATE" } as Record<number, string>)[eventType] ?? eventType,
          sensorId, entityId,
          detectedCount: this.#detectedTargets.size + 1,
          entityLon: lon.toFixed(6), entityLat: lat.toFixed(6),
          sensorLon: (sensorLon ?? 0).toFixed(6), sensorLat: (sensorLat ?? 0).toFixed(6),
          distance: distance.toFixed(1),
        });
      }

      const previous = this.#detectedTargets.get(targetKey);
      this.#detectedTargets.set(targetKey, {
        entityId, sensorId, recordSig: this.#eventRecordSig,
        // UPDATE confirms this sensor-target observation until REMOVE.
        eventType: eventType === 3 || previous?.eventType === 3 ? 3 : eventType,
        lon, lat, hgt, heading: yaw, speed, distance, ts: now, tick: this.#tick,
        sensorLon,
        sensorLat,
        sensorHgt,
      });
      this.#recordWsOodaTargetEvent({
        eventType,
        sensorId,
        entityId,
        lon,
        lat,
        hgt,
        heading: yaw,
        speed,
        distance,
        sensorLon,
        sensorLat,
        sensorHgt,
        occurredAtMs: now,
      });
    }
  }

  #recordWsOodaTargetEvent(input: {
    eventType: number;
    sensorId: string;
    entityId: string;
    lon?: number;
    lat?: number;
    hgt?: number;
    heading?: number;
    speed?: number;
    distance?: number;
    sensorLon?: number;
    sensorLat?: number;
    sensorHgt?: number;
    occurredAtMs: number;
  }) {
    if (!this.#hasActiveEventSession()) return;
    const recordSig = this.#eventRecordSig;
    const assembly = this.#assemblyTarget(input.entityId);
    const targetId = assembly.targetId;
    const targetMeta = assembly.target;
    const domainProfile = this.#domainProfileForRecord(recordSig);
    if (
      input.eventType === 2 &&
      targetId !== input.entityId &&
      this.#hasOtherAssemblyObservation(input.sensorId, targetId, input.entityId)
    ) {
      return;
    }
    if (input.eventType === 1 || input.eventType === 3) {
      const observation: WsTarget = {
        entityId: targetId,
        sensorId: input.sensorId,
        recordSig,
        eventType: input.eventType,
        lon: Number(input.lon ?? 0),
        lat: Number(input.lat ?? 0),
        hgt: Number(input.hgt ?? 0),
        heading: Number(input.heading ?? 0),
        speed: Number(input.speed ?? 0),
        distance: Number(input.distance ?? 0),
        ts: input.occurredAtMs,
        tick: this.#tick,
        sensorLon: input.sensorLon,
        sensorLat: input.sensorLat,
        sensorHgt: input.sensorHgt,
      };
      const bySensor = this.#observedTargetsByEntity.get(targetId) ?? new Map<string, WsTarget>();
      bySensor.set(`${input.sensorId}:${input.entityId}`, observation);
      this.#observedTargetsByEntity.set(targetId, bySensor);
    }
    const eventTypeName = ({ 1: "ADD", 2: "REMOVE", 3: "UPDATE" } as Record<number, string>)[input.eventType] ??
      String(input.eventType);
    const type = input.eventType === 2
      ? "target_removed"
      : input.eventType === 3
        ? "target_updated"
        : "target_detected";
    const location = isUsableGeographicCoordinate(Number(input.lon), Number(input.lat))
      ? {
          lon: input.lon,
          lat: input.lat,
          hgt: Number.isFinite(input.hgt) ? input.hgt : 0,
        }
      : undefined;
    const sensorLocation = isUsableGeographicCoordinate(Number(input.sensorLon), Number(input.sensorLat))
      ? {
          lon: input.sensorLon,
          lat: input.sensorLat,
          hgt: Number.isFinite(input.sensorHgt) ? input.sensorHgt : 0,
        }
      : undefined;
    const targetName = this.#platformDisplayName(targetMeta, targetId);
    const targetAliases = this.#assemblyTargetAliases(targetId, input.entityId, targetMeta, domainProfile);
    const canonicalTargetId = this.#canonicalEntityId(targetMeta, targetId, domainProfile);
    const isFireSource = this.#isFireSourceEntity(targetMeta, targetName, domainProfile);
    const stableIdentity = input.eventType === 3
      ? resolveObservedTargetIdentity(targetMeta)
      : undefined;
    const observedCanonicalTargetId = stableIdentity?.identityStatus === "resolved" || isFireSource
      ? canonicalTargetId
      : targetId;
    if (!this.#shouldIncludeWorldTarget({
      recordSig,
      entityId: targetId,
      targetMeta,
      targetName,
    })) {
      return;
    }
    const eventSequence = ++this.#wsOodaEventSeq;
    const eventId = [
      "ws_ooda",
      recordSig,
      input.sensorId,
      targetId,
      input.entityId,
      eventTypeName.toLowerCase(),
      input.occurredAtMs,
      eventSequence,
    ].join("_");
    const payload = {
      baseEventType: "GAEACTOR_DETECTION_EVENT",
      eventType: type,
      eventTypeName,
      eventTypeCode: input.eventType,
      oodaStage: "observe",
      ooda: {
        stage: "observe",
        operation: eventTypeName.toLowerCase(),
        source: "ws-target-event",
      },
      operation: eventTypeName,
      targetId,
      entityId: targetId,
      observedEntityId: targetId === input.entityId ? undefined : input.entityId,
      canonicalTargetId: observedCanonicalTargetId,
      semanticId: observedCanonicalTargetId,
      targetAliases: stableIdentity?.identityStatus === "resolved" ? targetAliases : undefined,
      targetName: stableIdentity?.targetName,
      targetType: stableIdentity?.targetType,
      targetRole: stableIdentity?.targetRole,
      semanticTags: stableIdentity?.semanticTags,
      identityStatus: stableIdentity?.identityStatus,
      identitySource: stableIdentity?.identitySource,
      identityRevision: stableIdentity?.identityRevision,
      discoveryStatus: input.eventType === 3 ? "stable" : "collecting",
      // Forest-fire scenarios use the semantic fire-source ID on ADD as the
      // observation itself; combat instance identity still waits for UPDATE.
      fireSourceId: isFireSource ? observedCanonicalTargetId : undefined,
      detectedBy: input.sensorId,
      sourceAgentId: input.sensorId,
      sensorId: input.sensorId,
      observedAt: input.occurredAtMs,
      eventSequence,
      location,
      position: location,
      detectionLocation: location,
      sensorLocation,
      heading: input.heading,
      speed: input.speed,
      distance: input.distance,
    };
    const event: RuntimeEvent = {
      eventId,
      type,
      recordSig,
      tickId: this.#tick,
      simTime: this.#tick,
      source: { subsystem: "v1-ws-ooda" },
      payload,
    };
    this.#latestEvents = [
      ...this.#latestEvents,
      {
        ...payload,
        eventId,
        type,
        recordSig,
        tickId: this.#tick,
        simTime: this.#tick,
        source: event.source,
      },
    ].slice(-100);
    this.#emit(event);
  }

  #targetDetectionKey(sensorId: string, entityId: string): string {
    return `${sensorId}:${entityId}`;
  }

  #refreshObservedIdentityMetadata(
    platforms: Array<Record<string, unknown>>,
    recordSig: string,
  ): void {
    for (const platform of platforms) {
      const agentId = String(platform.agentId ?? platform.id ?? "");
      if (!agentId) continue;
      this.#agentInstanceMeta.set(agentId, {
        ...platform,
        ...(this.#agentInstanceMeta.get(agentId) ?? {}),
      });
    }
    this.#latestEvents = this.#latestEvents.map((event) => {
      if (this.#eventRecordSigOf(event) !== recordSig || String(event.type ?? event.eventType) !== "target_updated") {
        return event;
      }
      const targetId = String(event.targetId ?? event.entityId ?? "");
      if (!targetId) return event;
      const identity = resolveObservedTargetIdentity(this.#agentInstanceMeta.get(targetId));
      return {
        ...event,
        ...identity,
        discoveryStatus: "stable",
      };
    });
  }

  /** Build targets: WS 0x10 cache first, then fallback to current-session poller events. */
  #buildWsTargets(platforms: Array<Record<string, unknown>>, recordSig: string): Array<Record<string, unknown>> {
    if (this.#strictObservations) {
      const platformMap = new Map(platforms.map((platform) => [
        String(platform.agentId ?? platform.id ?? ""), platform,
      ]).filter(([id]) => Boolean(id)) as Array<[string, Record<string, unknown>]>);
      // Preserve each sensor's own report. Instance metadata may be correlated
      // only after that sensor emits UPDATE; ADD remains anonymous/collecting.
      const groupedTargets = new Map<string, WsTarget>();
      for (const observation of this.#detectedTargets.values()) {
        if (observation.recordSig !== recordSig) continue;
        const targetId = this.#assemblyTarget(observation.entityId, platformMap).targetId;
        const key = `${observation.sensorId}:${targetId}`;
        const current = groupedTargets.get(key);
        if (!current || (observation.eventType === 3 && current.eventType !== 3) ||
          (observation.eventType === current.eventType && observation.ts >= current.ts)) {
          groupedTargets.set(key, observation);
        }
      }
      const targets: Array<Record<string, unknown>> = [...groupedTargets.values()].map((t) => {
        const assembly = this.#assemblyTarget(t.entityId, platformMap);
        const targetId = assembly.targetId;
        const targetPlatform = assembly.target;
        const identity = t.eventType === 3
          ? resolveObservedTargetIdentity(targetPlatform)
          : undefined;
        const location = this.#locationFromNumbers(t.lon, t.lat, t.hgt);
        const terminal = this.#isTerminalPlatform(targetPlatform);
        return {
          id: targetId,
          targetId,
          observedEntityId: targetId === t.entityId ? undefined : t.entityId,
          sourceAgentId: t.sensorId,
          detectedBy: t.sensorId,
          type: "detected",
          eventType: t.eventType,
          eventTypeName: t.eventType === 3 ? "UPDATE" : "ADD",
          location,
          position: location,
          distance: t.distance,
          observedAt: t.ts,
          lastUpdateTick: t.tick,
          confidence: 0.8,
          targetName: identity?.targetName,
          targetType: identity?.targetType,
          targetRole: identity?.targetRole,
          identityStatus: identity?.identityStatus,
          identitySource: identity?.identitySource,
          identityRevision: identity?.identityRevision,
          semanticTags: identity?.semanticTags,
          targetAliases: identity?.identityStatus === "resolved"
            ? this.#assemblyTargetAliases(targetId, t.entityId, targetPlatform, this.#domainProfileForRecord(recordSig))
            : undefined,
          canonicalTargetId: targetId,
          semanticId: targetId,
          discoveryStatus: terminal ? "terminal" : t.eventType === 3 ? "stable" : "collecting",
          ...this.#engineReportedEffect(targetPlatform),
        };
      });
      const visiblePairs = new Set(targets.map((target) =>
        `${String(target.sourceAgentId ?? "")}:${String(target.targetId ?? "")}`));
      for (const terminal of this.#terminalTargetRecords(recordSig)) {
        const pair = `${String(terminal.sourceAgentId ?? "")}:${String(terminal.targetId ?? "")}`;
        if (visiblePairs.has(pair)) continue;
        visiblePairs.add(pair);
        targets.push(terminal);
      }
      return targets;
    }

    const sideMap = new Map<string, string>();
    const platformMap = new Map<string, Record<string, unknown>>();
    const restrictToFireSources = this.#shouldRestrictWorldTargetsToFireSources(recordSig, platforms);
    const domainProfile = this.#domainProfileForRecord(recordSig);
    for (const p of platforms) {
      const aid = String(p.agentId ?? p.id ?? "");
      if (aid) {
        sideMap.set(aid, String(p.iffcode ?? p.group ?? ""));
        platformMap.set(aid, p);
      }
    }

    const targets: Array<Record<string, unknown>> = [];
    const seen = new Set<string>();

    // 1. WS 0x10 cache
    const latestDetectedByEntity = new Map<string, WsTarget>();
    for (const [, tgt] of this.#detectedTargets) {
      if (tgt.recordSig !== recordSig) continue;
      const assembly = this.#assemblyTarget(tgt.entityId, platformMap);
      const projectedTargetId = assembly.targetId;
      const sSide = sideMap.get(tgt.sensorId) ?? "";
      const eSide = sideMap.get(projectedTargetId) ?? sideMap.get(tgt.entityId) ?? "";
      const isWatched = tgt.sensorId === "232728568816693254" && this.#_watchIds.has(tgt.entityId);
      const dropped = sSide && eSide && sSide === eSide;
      if (isWatched) {
        this.#_watchHit("buildWsTargets", {
          entityId: tgt.entityId,
          sensorId: tgt.sensorId,
          eventType: { 1: "ADD", 2: "REMOVE", 3: "UPDATE" }[tgt.eventType] ?? tgt.eventType,
          sSide: sSide || "(unknown)",
          eSide: eSide || "(unknown)",
          outcome: dropped ? "DROPPED(sameSide)" : "INCLUDED",
          lon: tgt.lon, lat: tgt.lat,
          cacheSize: this.#detectedTargets.size,
        });
      }
      if (dropped) continue;
      const existing = latestDetectedByEntity.get(projectedTargetId);
      if (!existing || (tgt.eventType === 3 && existing.eventType !== 3)
        || (tgt.eventType === existing.eventType && tgt.ts >= existing.ts)) {
        latestDetectedByEntity.set(projectedTargetId, tgt);
      }
    }

    for (const tgt of latestDetectedByEntity.values()) {
      const assembly = this.#assemblyTarget(tgt.entityId, platformMap);
      const targetId = assembly.targetId;
      const sSide = sideMap.get(tgt.sensorId) ?? "";
      const eSide = sideMap.get(targetId) ?? sideMap.get(tgt.entityId) ?? "";
      if (seen.has(targetId)) continue;
      const sourcePlatform = platformMap.get(tgt.sensorId);
      const targetPlatform = assembly.target;
      const sourceName = this.#platformDisplayName(sourcePlatform, tgt.sensorId);
      const targetName = this.#platformDisplayName(targetPlatform, targetId);
      const targetAliases = this.#assemblyTargetAliases(targetId, tgt.entityId, targetPlatform, domainProfile);
      const canonicalTargetId = this.#canonicalEntityId(targetPlatform, targetId, domainProfile);
      const isFireSource = this.#isFireSourceEntity(targetPlatform, targetName, domainProfile);
      const stableIdentity = tgt.eventType === 3
        ? resolveObservedTargetIdentity(targetPlatform)
        : undefined;
      const observedCanonicalTargetId = stableIdentity?.identityStatus === "resolved" || isFireSource
        ? canonicalTargetId
        : targetId;
      if (restrictToFireSources && !isFireSource) continue;
      seen.add(targetId);
      const entityLocation = this.#locationFromNumbers(tgt.lon, tgt.lat, tgt.hgt) ??
        this.#platformLocation(targetPlatform);
      const sensorLocation = this.#locationFromNumbers(tgt.sensorLon, tgt.sensorLat, tgt.sensorHgt) ??
        this.#platformLocation(sourcePlatform);
      targets.push({
        id: targetId, targetId, type: isFireSource ? "fire_source" : "detected",
        observedEntityId: targetId === tgt.entityId ? undefined : tgt.entityId,
        targetType: stableIdentity?.targetType,
        targetRole: stableIdentity?.targetRole,
        semanticTags: stableIdentity?.semanticTags,
        identityStatus: stableIdentity?.identityStatus,
        identitySource: stableIdentity?.identitySource,
        identityRevision: stableIdentity?.identityRevision,
        discoveryStatus: this.#isTerminalPlatform(targetPlatform)
          ? "terminal"
          : tgt.eventType === 3 ? "stable" : "collecting",
        canonicalTargetId: observedCanonicalTargetId,
        semanticId: observedCanonicalTargetId,
        targetAliases: stableIdentity?.identityStatus === "resolved" ? targetAliases : undefined,
        fireSourceId: isFireSource ? observedCanonicalTargetId : undefined,
        label: targetName,
        targetName: stableIdentity?.targetName,
        targetShortId: this.#shortEntityId(targetId),
        targetIffcode: eSide,
        detectedBy: tgt.sensorId, sourceAgentId: tgt.sensorId, confidence: 0.8,
        sourceName,
        sourceShortId: this.#shortEntityId(tgt.sensorId),
        sourceIffcode: sSide,
        relationLabel: `${sourceName} -> ${targetName}`,
        eventTypeName: { 1: "ADD", 2: "REMOVE", 3: "UPDATE" }[tgt.eventType] ?? String(tgt.eventType),
        lastSeenMs: tgt.ts,
        lastUpdateTick: tgt.tick,
        entityLocation,
        detectionLocation: entityLocation,
        sensorLocation,
        location: entityLocation,
        position: entityLocation,
        speed: tgt.speed, heading: tgt.heading, distance: tgt.distance,
        ...this.#engineReportedEffect(targetPlatform),
      });
    }

    // A terminal target is a durable engine result. Preserve the last
    // observer-owned location after the corresponding OODA echo is removed.
    for (const terminal of this.#terminalTargetRecords(recordSig)) {
      const targetId = String(terminal.targetId ?? "");
      if (!targetId || seen.has(targetId)) continue;
      seen.add(targetId);
      targets.push(terminal);
    }

    // 2. HTTP EventsPageQuery events from poller. Resolve newest-first so an
    // older ADD cannot resurrect an entity after its latest REMOVE.
    const resolvedEventEntities = new Set<string>();
    for (const evt of [...this.#latestEvents].reverse()) {
      if (this.#eventRecordSigOf(evt) !== recordSig) continue;
      const payload = this.#isRecord(evt.payload) ? evt.payload : evt;
      const eventType = String(evt.type ?? payload.eventType ?? payload.eventTypeName ?? "").toLowerCase();
      const observedEntityId = String(payload?.agentId ?? payload?.entityId ?? "");
      const sid = String(payload?.detectedBy ?? payload?.sensorId ?? "");
      if (!observedEntityId || observedEntityId === "0" || !sid) continue;
      const assembly = this.#assemblyTarget(observedEntityId, platformMap);
      const eid = assembly.targetId;
      if (resolvedEventEntities.has(eid) || seen.has(eid)) continue;
      resolvedEventEntities.add(eid);
      if (eventType === "target_removed" || eventType.includes("remove")) continue;
      const sSide = sideMap.get(sid) ?? ""; const eSide = sideMap.get(eid) ?? "";
      if (!sSide || !eSide || sSide === eSide) continue;
      const key = eid;
      const pos = (payload?.position ?? payload?.location ?? {}) as Record<string, unknown>;
      const sourcePlatform = platformMap.get(sid);
      const targetPlatform = assembly.target;
      const sourceName = this.#platformDisplayName(sourcePlatform, sid);
      const targetName = this.#platformDisplayName(targetPlatform, eid);
      const targetAliases = this.#assemblyTargetAliases(
        eid,
        observedEntityId,
        { ...(targetPlatform ?? {}), ...payload, timeEventName: evt.timeEventName },
        domainProfile,
      );
      const canonicalTargetId = this.#canonicalEntityId(
        { ...(targetPlatform ?? {}), ...payload, timeEventName: evt.timeEventName },
        eid,
        domainProfile,
      );
      const isFireSource = this.#isFireSourceEntity(
        { ...(targetPlatform ?? {}), ...payload, timeEventName: evt.timeEventName },
        targetName,
        domainProfile,
      );
      const stableIdentity = eventType === "target_updated" || eventType.includes("update")
        ? resolveObservedTargetIdentity(targetPlatform)
        : undefined;
      const observedCanonicalTargetId = stableIdentity?.identityStatus === "resolved" || isFireSource
        ? canonicalTargetId
        : eid;
      if (restrictToFireSources && !isFireSource) continue;
      seen.add(key);
      const entityLocation = this.#locationFromRecord(pos) ??
        this.#locationFromRecord(payload) ??
        this.#platformLocation(targetPlatform);
      const sensorLocation = this.#platformLocation(sourcePlatform);
      targets.push({
        id: eid, targetId: eid, type: isFireSource ? "fire_source" : String(payload?.baseEventType ?? "detected"),
        observedEntityId: eid === observedEntityId ? undefined : observedEntityId,
        targetType: stableIdentity?.targetType,
        targetRole: stableIdentity?.targetRole,
        semanticTags: stableIdentity?.semanticTags,
        identityStatus: stableIdentity?.identityStatus,
        identitySource: stableIdentity?.identitySource,
        identityRevision: stableIdentity?.identityRevision,
        discoveryStatus: this.#isTerminalPlatform(targetPlatform)
          ? "terminal"
          : stableIdentity ? "stable" : "collecting",
        canonicalTargetId: observedCanonicalTargetId,
        semanticId: observedCanonicalTargetId,
        targetAliases: stableIdentity?.identityStatus === "resolved" ? targetAliases : undefined,
        fireSourceId: isFireSource ? observedCanonicalTargetId : undefined,
        label: String(payload?.timeEventName ?? targetName),
        targetName: stableIdentity?.targetName,
        targetShortId: this.#shortEntityId(eid),
        targetIffcode: eSide,
        detectedBy: sid, sourceAgentId: sid, confidence: 0.6,
        sourceName,
        sourceShortId: this.#shortEntityId(sid),
        sourceIffcode: sSide,
        ...this.#engineReportedEffect(targetPlatform),
        relationLabel: `${sourceName} -> ${targetName}`,
        eventTypeName: String(payload?.baseEventType ?? "detected"),
        lastSeenMs: Date.now(),
        entityLocation,
        detectionLocation: entityLocation,
        sensorLocation,
        location: entityLocation,
        position: entityLocation,
        speed: Number(payload?.speed ?? 0), heading: Number(payload?.heading ?? 0),
        distance: Number(payload?.distance ?? 0),
      });
    }

    if (this.#debugEventPipeline && !this.#_targetLogged && (targets.length > 0 || this.#detectedTargets.size > 0)) {
      this.#_targetLogged = true;
      console.warn("[v1-WS] targets built: WS-cache=", this.#detectedTargets.size, "HTTP-events=", this.#latestEvents.length, "shown=", targets.length);
    }
    return targets;
  }

  #shortEntityId(id: string): string {
    return id.length > 4 ? id.slice(-4) : id;
  }

  #agentDisplayName(agent: Record<string, unknown>, agentId: string): string {
    const label = String(agent.agentLabel ?? agent.label ?? "").trim();
    const name = String(agent.instanceName ?? agent.agentName ?? agent.name ?? "").trim();
    const shortId = this.#shortEntityId(agentId);
    if (name && name !== agentId) {
      return name.includes(shortId) ? name : `${name} ${shortId}`;
    }
    if (label && label !== agentId) {
      return `${label} ${shortId}`;
    }
    return `Agent ${shortId}`;
  }

  #platformDisplayName(platform: Record<string, unknown> | undefined, agentId: string): string {
    if (platform) {
      const displayName = String(platform.displayName ?? "").trim();
      if (displayName) return displayName;
      const label = String(platform.label ?? platform.agentLabel ?? "").trim();
      const name = String(platform.instanceName ?? platform.agentName ?? platform.name ?? "").trim();
      const shortId = this.#shortEntityId(agentId);
      if (name && name !== agentId) return name.includes(shortId) ? name : `${name} ${shortId}`;
      if (label && label !== agentId) return `${label} ${shortId}`;
    }
    return `Agent ${this.#shortEntityId(agentId)}`;
  }

  #engineReportedEffect(platform: Record<string, unknown> | undefined): Record<string, unknown> {
    if (!platform) return {};
    const effectState = this.#stringValue(platform.effectState);
    return this.#dropUndefined({
      ewSuppressed: typeof platform.ewSuppressed === "boolean" ? platform.ewSuppressed : undefined,
      radarScanState: this.#stringValue(platform.radarScanState),
      suppressionSourceAgentId: this.#stringValue(platform.suppressionSourceAgentId),
      effectState,
      effectSourceAgentId: this.#stringValue(platform.effectSourceAgentId),
      effectReason: this.#stringValue(platform.effectReason),
      engineStatus: this.#stringValue(platform.status),
      effect: effectState,
    });
  }

  #syncEngineTerminalEffects(
    agents: Array<Record<string, unknown>>,
    recordSig: string,
    tickId: number,
  ): void {
    const terminalEffects = new Set(["destroyed", "disabled", "invalid"]);
    for (const agent of agents) {
      const targetId = this.#stringValue(agent.agentId ?? agent.id);
      const effectState = this.#stringValue(agent.effectState)?.toLowerCase();
      if (!targetId || !effectState || !terminalEffects.has(effectState)) continue;
      const observations = this.#observedTargetsByEntity.get(targetId);

      const terminal: EngineTerminalTarget = {
        recordSig,
        targetId,
        status: this.#stringValue(agent.status) ?? "removed",
        effectState,
        effectReason: this.#stringValue(agent.effectReason),
        effectSourceAgentId: this.#stringValue(agent.effectSourceAgentId),
        entityRevision: this.#stringValue(agent.entityRevision),
        observedAt: Date.now(),
        tick: tickId,
        metadata: { ...agent },
      };
      this.#engineTerminalTargets.set(targetId, terminal);

      // The live AgentRuntimeState is authoritative even after an adapter
      // restart.  A destroyed target no longer emits OODA frames, so keep the
      // engine result without requiring a new observation.  Event emission
      // remains limited to sensors that actually observed the target.
      if (!observations || observations.size === 0) continue;

      const identity = resolveObservedTargetIdentity(agent);
      for (const observation of observations.values()) {
        const sensorId = observation.sensorId;
        const revision = terminal.entityRevision ?? terminal.effectState;
        const dedupeKey = [recordSig, sensorId, targetId, revision, terminal.effectState].join(":");
        if (this.#emittedEngineEffectEvents.has(dedupeKey)) continue;
        this.#emittedEngineEffectEvents.add(dedupeKey);
        const eventType = terminal.effectState === "destroyed"
          ? "target_destroyed"
          : terminal.effectState === "disabled"
            ? "target_disabled"
            : "target_effect_changed";
        const eventId = ["engine_effect", recordSig, sensorId, targetId,
          terminal.effectState, revision].join("_");
        const location = this.#locationFromNumbers(
          observation.lon,
          observation.lat,
          observation.hgt,
        );
        const payload = this.#dropUndefined({
          baseEventType: "GAEACTOR_TARGET_EFFECT",
          eventType,
          eventTypeName: eventType.toUpperCase(),
          sourceAgentId: sensorId,
          observedBy: sensorId,
          sensorId,
          detectedBy: sensorId,
          targetId,
          entityId: targetId,
          canonicalTargetId: targetId,
          semanticId: targetId,
          targetName: identity.targetName,
          targetType: identity.targetType,
          targetRole: identity.targetRole,
          identityStatus: identity.identityStatus,
          identitySource: identity.identitySource,
          identityRevision: identity.identityRevision,
          semanticTags: identity.semanticTags,
          targetAliases: identity.identityStatus === "resolved"
            ? this.#assemblyTargetAliases(targetId, targetId, agent, this.#domainProfileForRecord(recordSig))
            : undefined,
          discoveryStatus: "terminal",
          status: terminal.status,
          engineStatus: terminal.status,
          effectState: terminal.effectState,
          effect: terminal.effectState,
          effectReason: terminal.effectReason,
          effectSourceAgentId: terminal.effectSourceAgentId,
          location,
          position: location,
          observedAt: terminal.observedAt,
        });
        const event: RuntimeEvent = {
          eventId,
          type: eventType,
          recordSig,
          tickId,
          simTime: tickId,
          source: { subsystem: "v1-agent-runtime-state" },
          payload,
        };
        this.#latestEvents = [
          ...this.#latestEvents,
          { ...payload, eventId, type: eventType, recordSig, tickId, simTime: tickId, source: event.source },
        ].slice(-100);
        this.#emit(event);
      }
    }
  }

  #terminalTargetRecords(recordSig: string): Array<Record<string, unknown>> {
    const records: Array<Record<string, unknown>> = [];
    for (const terminal of this.#engineTerminalTargets.values()) {
      if (terminal.recordSig !== recordSig) continue;
      const observations = this.#observedTargetsByEntity.get(terminal.targetId);
      const identity = resolveObservedTargetIdentity(terminal.metadata);
      const fallbackLocation = this.#platformLocation(terminal.metadata);
      const evidenceSources = observations && observations.size > 0
        ? [...observations.values()].map((observation) => ({
            sensorId: observation.sensorId,
            location: this.#locationFromNumbers(observation.lon, observation.lat, observation.hgt),
            distance: observation.distance,
          }))
        : terminal.effectSourceAgentId
          ? [{
              sensorId: terminal.effectSourceAgentId,
              location: fallbackLocation,
              distance: undefined,
            }]
          : [];
      for (const evidence of evidenceSources) {
        const sensorId = evidence.sensorId;
        const location = evidence.location;
        records.push(this.#dropUndefined({
          id: terminal.targetId,
          targetId: terminal.targetId,
          canonicalTargetId: terminal.targetId,
          semanticId: terminal.targetId,
          sourceAgentId: sensorId,
          detectedBy: sensorId,
          observedBy: sensorId,
          type: "terminal_effect",
          eventType: terminal.effectState === "destroyed" ? "target_destroyed" : "target_effect_changed",
          eventTypeName: "TARGET_EFFECT_CHANGED",
          targetName: identity.targetName,
          targetType: identity.targetType,
          targetRole: identity.targetRole,
          identityStatus: identity.identityStatus,
          identitySource: identity.identitySource,
          identityRevision: identity.identityRevision,
          semanticTags: identity.semanticTags,
          targetAliases: identity.identityStatus === "resolved"
            ? this.#assemblyTargetAliases(
                terminal.targetId,
                terminal.targetId,
                terminal.metadata,
                this.#domainProfileForRecord(recordSig),
              )
            : undefined,
          discoveryStatus: "terminal",
          status: terminal.status,
          engineStatus: terminal.status,
          effectState: terminal.effectState,
          effect: terminal.effectState,
          effectReason: terminal.effectReason,
          effectSourceAgentId: terminal.effectSourceAgentId,
          location,
          position: location,
          distance: evidence.distance,
          observedAt: terminal.observedAt,
          lastUpdateTick: terminal.tick,
          confidence: 1,
        }));
      }
    }
    return records;
  }

  #platformLocation(platform: Record<string, unknown> | undefined): { lon: number; lat: number; hgt: number } | undefined {
    if (!platform) return undefined;
    const pos = platform.position as Record<string, unknown> | undefined;
    return this.#locationFromRecord(pos) ?? this.#locationFromRecord(platform);
  }

  #locationFromRecord(value: Record<string, unknown> | undefined): { lon: number; lat: number; hgt: number } | undefined {
    if (!value) return undefined;
    return this.#locationFromNumbers(
      value.lon ?? value.lng ?? value.longitude,
      value.lat ?? value.latitude,
      value.hgt ?? value.alt ?? value.height ?? 0,
    );
  }

  #locationFromNumbers(lonValue: unknown, latValue: unknown, hgtValue: unknown): { lon: number; lat: number; hgt: number } | undefined {
    const lon = Number(lonValue);
    const lat = Number(latValue);
    const hgt = Number(hgtValue ?? 0);
    if (!isUsableGeographicCoordinate(lon, lat)) return undefined;
    return { lon, lat, hgt: Number.isFinite(hgt) ? hgt : 0 };
  }

  #_targetLogged = false;

  /** Merge WS live positions into agent platform data.
   *  Only override fields that have meaningful WS data. */
  #applyWsPositions(platforms: Array<Record<string, unknown>>): void {
    if (this.#wsPositions.size === 0) return;
    for (const p of platforms) {
      const agentId = String(p.agentId ?? p.id ?? "");
      const pos = this.#wsPositions.get(agentId);
      if (!pos) continue;

      // Merge position only when the WS pair is geographically usable. Keep
      // heading/speed updates even when a producer emits a Null Island sentinel.
      const existing = (p.position as { lon: number; lat: number; hgt: number } | undefined);
      const liveLocation = this.#locationFromNumbers(pos.lon, pos.lat, pos.hgt);
      if (liveLocation) {
        p.position = liveLocation;
      } else if (existing) {
        p.position = existing;
      }
      // Always apply WS heading/speed (0 is valid: entity not turning/stationary)
      p.heading = pos.heading;
      p.speed = pos.speed;
    }
  }

  #emit(event: RuntimeEvent) {
    for (const sub of this.#subscribers) {
      try {
        sub(event);
      } catch {
        // Subscriber error — ignore
      }
    }
  }

  async #fetch(
    baseUrl: string,
    path: string,
    init?: { method?: string; body?: string; timeoutMs?: number; credential?: string },
  ): Promise<Record<string, unknown>> {
    const url = `${baseUrl}${path}`;
    const controller = new AbortController();
    const timeout = setTimeout(
      () => controller.abort(),
      init?.timeoutMs ?? this.#requestTimeoutMs,
    );

    try {
      const response = await fetch(url, {
        method: init?.method ?? "GET",
        headers: {
          "Content-Type": "application/json",
          ...(init?.credential ? { Authorization: `Bearer ${init.credential}` } : {}),
          ...(init?.body ? { "Content-Length": String(new TextEncoder().encode(init.body).length) } : {}),
        },
        body: init?.body ?? undefined,
        signal: controller.signal,
      });

      if (!response.ok) {
        const body = await response.json().catch(() => undefined) as { code?: unknown } | undefined;
        const code = typeof body?.code === "string" && /^[A-Z_]{1,80}$/.test(body.code) ? ` (${body.code})` : "";
        throw new Error(`V1 request failed: ${response.status} ${response.statusText}${code}`);
      }

      return (await response.json()) as Record<string, unknown>;
    } finally {
      clearTimeout(timeout);
    }
  }
}

/**
 * Older GAEACTOR V1 builds expose target parameters in the trusted executor
 * schema but leave entityReferences empty. Preserve the fail-closed command
 * guard while deriving the missing classification from that engine-owned
 * schema. Model-supplied parameter names are never the source of this rule.
 */
function inferLegacyEntityReferences(contract: ExecutorContract): ExecutorContract {
  const declared = Array.isArray(contract.entityReferences)
    ? contract.entityReferences
    : [];
  const inferred = inferObservedReferencePaths(contract.paramSchema);
  if (inferred.length === 0) {
    return Array.isArray(contract.entityReferences)
      ? contract
      : { ...contract, entityReferences: [] };
  }
  const existing = new Set(declared
    .filter((entry): entry is { path: string; kind: string } =>
      Boolean(entry) && typeof entry === "object" &&
      typeof entry.path === "string" && typeof entry.kind === "string")
    .map((entry) => `${entry.path}:${entry.kind}`));
  const additions = inferred
    .filter((path) => !existing.has(`${path}:observed_entity`))
    .map((path) => ({ path, kind: "observed_entity" as const }));
  if (additions.length === 0 && Array.isArray(contract.entityReferences)) return contract;
  return {
    ...contract,
    entityReferences: [...declared, ...additions],
  };
}

function inferObservedReferencePaths(
  schema: Record<string, unknown>,
  prefix = "",
): string[] {
  const paths: string[] = [];
  const properties = schema.properties;
  if (properties && typeof properties === "object" && !Array.isArray(properties)) {
    for (const [key, rawProperty] of Object.entries(properties)) {
      const path = prefix ? `${prefix}.${key}` : key;
      const normalized = key.replace(/[^a-zA-Z0-9]/g, "").toLowerCase();
      if (normalized === "targetid" || normalized.endsWith("targetid")) {
        paths.push(path);
      }
      if (rawProperty && typeof rawProperty === "object" && !Array.isArray(rawProperty)) {
        paths.push(...inferObservedReferencePaths(rawProperty as Record<string, unknown>, path));
      }
    }
  }
  const items = schema.items;
  if (items && typeof items === "object" && !Array.isArray(items)) {
    paths.push(...inferObservedReferencePaths(
      items as Record<string, unknown>,
      prefix ? `${prefix}.*` : "*",
    ));
  }
  return Array.from(new Set(paths));
}
