/**
 * Fixture Control Plane — replays pre-generated fixture frames as RuntimeSnapshots.
 *
 * Implements ControlPlaneGateway so it can be plugged into RuntimeManager
 * instead of a real LaViC control plane or the demo control planes.
 */

import type { ControlPlaneGateway } from "../../control-plane/client.js";
import type {
  AuditTickRequest,
  BatchDispatchRequest,
  BatchDispatchResponse,
  RuntimeEvent,
  RuntimeSnapshot,
} from "../../schemas/runtime.js";
import type { FixtureFrame, FixtureManifest } from "./fixture-loader.js";

type SubscribeOptions = {
  recordSig: string;
  onEvent: (event: RuntimeEvent) => void;
  onError?: (error: Error) => void;
};

type EventSubscription = {
  close: () => void;
};

export class FixtureControlPlane implements ControlPlaneGateway {
  readonly #recordSig: string;
  readonly #manifest: FixtureManifest;
  #tick = 0;
  #subscribers = new Set<(event: RuntimeEvent) => void>();
  #latestAcks: Record<string, unknown>[] = [];

  constructor(recordSig: string, manifest: FixtureManifest) {
    this.#recordSig = recordSig;
    this.#manifest = manifest;
  }

  get tickCount(): number {
    return this.#manifest.tickCount;
  }

  get scenarioName(): string {
    return this.#manifest.name;
  }

  // ── ControlPlaneGateway implementation ──────────────────────────────────

  async getCapabilities(): Promise<Record<string, unknown>> {
    return {
      runtime: { snapshot: true, events: true, dispatch: true },
      benchmark: { scenario: this.#manifest.name },
    };
  }

  async healthCheck(): Promise<{ ok: boolean; error?: string }> {
    return { ok: true };
  }

  async getCommandSchema(_name: string): Promise<Record<string, unknown>> {
    return { name: _name, version: "v1", source: "fixture-benchmark" };
  }

  async getSnapshot(): Promise<RuntimeSnapshot> {
    const idx = Math.min(this.#tick, this.#manifest.frames.length - 1);
    const frame = this.#manifest.frames[idx];
    const tickId = idx + 1;
    this.#tick = idx + 1;

    // Emit events to subscribers
    queueMicrotask(() => {
      for (const evt of frame.events) {
        this.#emit({
          eventId: String(evt.eventId),
          type: String(evt.type),
          recordSig: this.#recordSig,
          tickId,
          simTime: frame.simTime,
          source: { subsystem: "fixture-benchmark" },
          payload: evt,
        });
      }
    });

    // Build tracks from targets
    const tracks = frame.targets.map((t) => ({
      id: t.targetId,
      targetId: t.targetId,
      targetType: t.targetType,
      type: t.targetType,
      label: t.targetName,
      targetName: t.targetName,
      sourceAgentId: t.sourceAgentId,
      confidence: t.confidence,
      position: t.location,
      location: t.location,
    }));

    // Build targets in the format expected by the strike observer/commander
    const targets = frame.targets.map((t) => ({
      id: t.targetId,
      targetId: t.targetId,
      type: t.targetType,
      targetType: t.targetType,
      label: t.targetName,
      targetName: t.targetName,
      detectedBy: t.sourceAgentId,
      sourceAgentId: t.sourceAgentId,
      handleAgentIds: t.handleAgentIds,
      confidence: t.confidence,
      location: t.location,
    }));

    return {
      recordSig: this.#recordSig,
      sessionId: `benchmark_${this.#recordSig}`,
      schemaVersion: "v1",
      snapshotRef: `snap_bm_${tickId}`,
      tickTime: frame.simTime,
      simTime: frame.simTime,
      stepFreq: 1,
      platforms: frame.platforms.map((p) => ({
        id: p.id,
        agentId: p.agentId,
        label: p.label,
        role: p.role,
        group: p.group,
        status: p.status,
        capabilities: p.capabilities,
        position: p.position,
        speed: p.speed,
        heading: p.heading,
        health: p.health,
      })),
      tracks,
      targets,
      formations: [],
      resourceState: frame.resourceState.map((r) => ({
        ...r,
      })),
      recentEvents: frame.events,
      commandAcks: this.#latestAcks,
      health: { gaeactor: "ready", envSocket: true, hubHttp: true },
    };
  }

  async dispatchBatch(input: BatchDispatchRequest): Promise<BatchDispatchResponse> {
    // Get current frame for context (what target is active?)
    const idx = Math.min(this.#tick - 1, this.#manifest.frames.length - 1);
    const frame = this.#manifest.frames[idx];
    const activeTargetIds = new Set(frame.targets.map((t) => t.targetId));

    const results = input.commands.map((cmd) => {
      const payload =
        cmd.payload && typeof cmd.payload === "object"
          ? (cmd.payload as Record<string, unknown>)
          : {};
      const action = String(payload.action || "");
      const rawParams =
        payload.params && typeof payload.params === "object"
          ? (payload.params as Record<string, unknown>)
          : {};
      const params = rawParams;
      const targetId = String(params.targetId || "");

      // Flight commands: always accepted
      const flightActions = ["Heading", "Height", "Speed", "flying"];
      if (flightActions.includes(action)) {
        return {
          commandId: cmd.commandId,
          status: "accepted",
          handledBy: "fixture-control-plane",
          policy: { allowed: true },
          errors: [],
        };
      }

      // ASSIGN_HANDLE_AGENTS: accepted if target is active in this frame
      if (action === "ASSIGN_HANDLE_AGENTS") {
        const validTarget =
          activeTargetIds.has(targetId);
        return {
          commandId: cmd.commandId,
          status: validTarget ? "accepted" : "rejected",
          handledBy: "fixture-control-plane",
          policy: { allowed: validTarget },
          errors: validTarget ? [] : [{ message: `Target ${targetId} not active in this phase` }],
        };
      }

      // wTWpSCUl strike: accepted if target is active
      if (action === "wTWpSCUl") {
        const validTarget =
          typeof targetId === "string" && activeTargetIds.has(targetId);
        return {
          commandId: cmd.commandId,
          status: validTarget ? "accepted" : "rejected",
          handledBy: "fixture-control-plane",
          policy: { allowed: validTarget },
          errors: validTarget ? [] : [{ message: `Target ${targetId} not active for strike` }],
        };
      }

      // Other commands: default accept
      return {
        commandId: cmd.commandId,
        status: "accepted",
        handledBy: "fixture-control-plane",
        policy: { allowed: true },
        errors: [],
      };
    });

    // Feed results back as commandAcks in next snapshot
    this.#latestAcks = results.map((r) => ({
      commandId: r.commandId,
      status: r.status,
      action: (
        input.commands.find((c) => c.commandId === r.commandId)
          ?.payload as Record<string, unknown> | undefined
      )?.action,
      agentId: (
        input.commands.find((c) => c.commandId === r.commandId)
          ?.payload as Record<string, unknown> | undefined
      )?.agent_id,
      targetId:
        (((
          input.commands.find((c) => c.commandId === r.commandId)
            ?.payload as Record<string, unknown> | undefined
        )?.params as Record<string, unknown> | undefined)?.targetId),
      handledBy: r.handledBy,
      timestamp: new Date().toISOString(),
    }));

    return {
      recordSig: input.recordSig,
      tickId: input.tickId,
      results,
    };
  }

  async auditTick(input: AuditTickRequest): Promise<Record<string, unknown>> {
    return { status: "stored", tickId: input.tickId };
  }

  subscribeEvents(options: SubscribeOptions): EventSubscription {
    if (options.recordSig !== this.#recordSig) {
      throw new Error(`Unknown recordSig: ${options.recordSig}`);
    }
    this.#subscribers.add(options.onEvent);
    return {
      close: () => {
        this.#subscribers.delete(options.onEvent);
      },
    };
  }

  // ── Private ──────────────────────────────────────────────────────────────

  #emit(event: RuntimeEvent) {
    for (const sub of this.#subscribers) {
      sub(event);
    }
  }
}
