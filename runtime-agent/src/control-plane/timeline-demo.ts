import type {
  AuditTickRequest,
  BatchDispatchRequest,
  BatchDispatchResponse,
  RuntimeEvent,
  RuntimeSnapshot,
} from "../schemas/runtime.js";
import type { ControlPlaneGateway } from "./client.js";

type Position = {
  lon: number;
  lat: number;
  alt: number;
};

type FireSourceDefinition = {
  id: string;
  location: Position;
  requiredBombs: number;
  dropRadiusMeters: number;
};

type AircraftFrameState = {
  id: string;
  position: Position;
  status?: string;
};

type FireBombDefinition = {
  id: string;
  carrierId: string;
};

type DemoFrame = {
  tickId: number;
  simTime: number;
  uavPosition: Position;
  aircraftStates: AircraftFrameState[];
  events: RuntimeEvent[];
};

type TimelineDemoControlPlaneInput = {
  recordSig: string;
  frames?: DemoFrame[];
};

function cloneEvent(event: RuntimeEvent): RuntimeEvent {
  return JSON.parse(JSON.stringify(event)) as RuntimeEvent;
}

function cloneSnapshot(snapshot: RuntimeSnapshot): RuntimeSnapshot {
  return JSON.parse(JSON.stringify(snapshot)) as RuntimeSnapshot;
}

const FOREST_AIRPORT = {
  id: "forest-airport-001",
  name: "临安森林防火机场",
  location: { lon: 119.82, lat: 30.46, alt: 0 },
};

const FOREST_FIRE_SOURCES: FireSourceDefinition[] = [
  {
    id: "fire-source-001",
    location: { lon: 119.95, lat: 30.53, alt: 0 },
    requiredBombs: 2,
    dropRadiusMeters: 100,
  },
  {
    id: "fire-source-002",
    location: { lon: 119.985, lat: 30.545, alt: 0 },
    requiredBombs: 2,
    dropRadiusMeters: 100,
  },
];

const FIREFIGHTING_AIRCRAFT_IDS = [
  "airtanker-01",
  "airtanker-02",
  "airtanker-03",
  "airtanker-04",
  "airtanker-05",
];

const FIREFIGHTING_AIRCRAFT_VISUAL_SENSING = {
  type: "visual",
  label: "肉眼感知",
  rangeMeters: 2000,
  emwType: "visible_light",
  emgwpty: 64,
  usage: "detection",
  frqusage: 8,
  sensorCorePlugin: "sensorcluster_direct",
};

const FIRE_BOMB_DEFINITIONS: FireBombDefinition[] = FIREFIGHTING_AIRCRAFT_IDS.map(
  (carrierId, index) => ({
    id: `fire-bomb-${String(index + 1).padStart(2, "0")}`,
    carrierId,
  }),
);

function airportApronPosition(index: number): Position {
  return {
    lon: FOREST_AIRPORT.location.lon + index * 0.00008,
    lat: FOREST_AIRPORT.location.lat + index * 0.00005,
    alt: 0,
  };
}

function createAircraftStates(overrides: Partial<Record<string, Position>> = {}) {
  return FIREFIGHTING_AIRCRAFT_IDS.map((id, index) => ({
    id,
    position: overrides[id] ?? airportApronPosition(index),
    status: "ready",
  }));
}

function normalizePosition(value: unknown): Position | undefined {
  if (!value || typeof value !== "object" || Array.isArray(value)) {
    return undefined;
  }
  const record = value as Record<string, unknown>;
  const lon = Number(record.lon ?? record.lng ?? record.longitude);
  const lat = Number(record.lat ?? record.latitude);
  const alt = Number(record.alt ?? record.hgt ?? record.height ?? 0);
  if (!Number.isFinite(lon) || !Number.isFinite(lat)) {
    return undefined;
  }
  return { lon, lat, alt: Number.isFinite(alt) ? alt : 0 };
}

function distanceMeters(left: Position, right: Position): number {
  const earthRadiusMeters = 6_371_000;
  const toRadians = (value: number) => value * Math.PI / 180;
  const deltaLat = toRadians(right.lat - left.lat);
  const deltaLon = toRadians(right.lon - left.lon);
  const leftLat = toRadians(left.lat);
  const rightLat = toRadians(right.lat);
  const haversine =
    Math.sin(deltaLat / 2) ** 2 +
    Math.cos(leftLat) * Math.cos(rightLat) * Math.sin(deltaLon / 2) ** 2;
  return 2 * earthRadiusMeters * Math.atan2(Math.sqrt(haversine), Math.sqrt(1 - haversine));
}

export function createForestFireDemoFrames(recordSig: string): DemoFrame[] {
  return [
    {
      tickId: 1,
      simTime: 1,
      uavPosition: { lon: 119.9, lat: 30.5, alt: 1200 },
      aircraftStates: createAircraftStates(),
      events: [
        {
          eventId: "evt_demo_position_1",
          type: "entity_position_update",
          recordSig,
          tickId: 1,
          simTime: 1,
          source: { subsystem: "timeline-demo" },
          payload: {
            entityId: "uav-01",
            role: "uav_observer",
            position: { lon: 119.9, lat: 30.5, alt: 1200 },
          },
        },
      ],
    },
    {
      tickId: 2,
      simTime: 2,
      uavPosition: { lon: 119.95, lat: 30.53, alt: 1100 },
      aircraftStates: createAircraftStates(),
      events: [
        {
          eventId: "evt_demo_position_2",
          type: "entity_position_update",
          recordSig,
          tickId: 2,
          simTime: 2,
          source: { subsystem: "timeline-demo" },
          payload: {
            entityId: "uav-01",
            role: "uav_observer",
            position: { lon: 119.95, lat: 30.53, alt: 1100 },
          },
        },
        ...FOREST_FIRE_SOURCES.map((fireSource, index) => ({
          eventId: `evt_demo_fire_${index + 1}`,
          type: "fire_source_detected",
          recordSig,
          tickId: 2,
          simTime: 2,
          source: { subsystem: "timeline-demo" },
          payload: {
            fireSourceId: fireSource.id,
            reportedBy: "uav-01",
            confidence: index === 0 ? 0.94 : 0.91,
            location: fireSource.location,
            requiredBombs: fireSource.requiredBombs,
            dropRadiusMeters: fireSource.dropRadiusMeters,
          },
        })),
      ],
    },
    {
      tickId: 3,
      simTime: 3,
      uavPosition: { lon: 119.99, lat: 30.55, alt: 1050 },
      aircraftStates: createAircraftStates({
        "airtanker-01": { ...FOREST_FIRE_SOURCES[0].location, alt: 350 },
        "airtanker-02": { ...FOREST_FIRE_SOURCES[0].location, alt: 360 },
        "airtanker-03": { ...FOREST_FIRE_SOURCES[1].location, alt: 350 },
        "airtanker-04": { ...FOREST_FIRE_SOURCES[1].location, alt: 360 },
      }),
      events: [
        {
          eventId: "evt_demo_position_3",
          type: "entity_position_update",
          recordSig,
          tickId: 3,
          simTime: 3,
          source: { subsystem: "timeline-demo" },
          payload: {
            entityId: "uav-01",
            role: "uav_observer",
            position: { lon: 119.99, lat: 30.55, alt: 1050 },
          },
        },
      ],
    },
  ];
}

export class TimelineDemoControlPlane implements ControlPlaneGateway {
  #recordSig: string;
  #frames: DemoFrame[];
  #frameIndex = 0;
  #subscribers = new Set<(event: RuntimeEvent) => void>();
  #latestDispatchAcks: Array<Record<string, unknown>> = [];
  #auditTrail: AuditTickRequest[] = [];
  #detectedFireSourceIds = new Set<string>();
  #latestAircraftPositions = new Map<string, Position>();
  #aircraftBombs = new Map<string, number>(
    FIREFIGHTING_AIRCRAFT_IDS.map((id) => [id, 1]),
  );
  #fireBombsApplied = new Map<string, number>(
    FOREST_FIRE_SOURCES.map((source) => [source.id, 0]),
  );

  constructor(input: TimelineDemoControlPlaneInput) {
    this.#recordSig = input.recordSig;
    this.#frames = input.frames ?? createForestFireDemoFrames(input.recordSig);
  }

  async getCapabilities(): Promise<Record<string, unknown>> {
    return {
      runtime: {
        snapshot: true,
        events: true,
        dispatch: true,
        audit: true,
      },
      demo: {
        timeline: true,
        mode: "offline",
      },
    };
  }

  async healthCheck(): Promise<{ ok: boolean; error?: string }> {
    return { ok: true };
  }

  async getCommandSchema(name: string): Promise<Record<string, unknown>> {
    return {
      name,
      version: "v1",
      source: "timeline-demo",
    };
  }

  async getSnapshot(): Promise<RuntimeSnapshot> {
    const frame = this.#frames[Math.min(this.#frameIndex, this.#frames.length - 1)];
    this.#frameIndex += 1;
    this.#latestAircraftPositions = new Map(
      frame.aircraftStates.map((aircraft) => [aircraft.id, aircraft.position] as const),
    );
    const detectedFireEvents = frame.events.filter(
      (event) => event.type === "fire_source_detected",
    );
    for (const event of detectedFireEvents) {
      const fireSourceId = event.payload.fireSourceId;
      if (typeof fireSourceId === "string") {
        this.#detectedFireSourceIds.add(fireSourceId);
      }
    }

    const snapshot = cloneSnapshot({
      recordSig: this.#recordSig,
      sessionId: "timeline_demo_session",
      schemaVersion: "v1",
      snapshotRef: `snap_demo_${frame.tickId}`,
      tickTime: frame.simTime,
      simTime: frame.simTime,
      stepFreq: 1,
      platforms: [
        {
          id: "uav-01",
          role: "uav_observer",
          status: detectedFireEvents.length > 0 ? "detected_fire_source" : "searching",
          position: frame.uavPosition,
        },
        {
          id: FOREST_AIRPORT.id,
          role: "airport",
          status: "operational",
          name: FOREST_AIRPORT.name,
          position: FOREST_AIRPORT.location,
          basedAircraft: FIREFIGHTING_AIRCRAFT_IDS,
        },
        ...frame.aircraftStates.map((aircraft) => ({
          id: aircraft.id,
          role: "firefighting_aircraft",
          status:
            (this.#aircraftBombs.get(aircraft.id) ?? 0) > 0
              ? aircraft.status ?? "ready"
              : "payload_depleted",
          homeAirportId: FOREST_AIRPORT.id,
          payloadType: "fire_suppression_bomb",
          payloadCapacity: 1,
          fireBombsRemaining: this.#aircraftBombs.get(aircraft.id) ?? 0,
          sensingInfoCount: 1,
          sensingDomains: [FIREFIGHTING_AIRCRAFT_VISUAL_SENSING],
          position: aircraft.position,
        })),
        ...FIRE_BOMB_DEFINITIONS.map((bomb, index) => {
          const carrierPosition = frame.aircraftStates.find(
            (aircraft) => aircraft.id === bomb.carrierId,
          )?.position ?? airportApronPosition(index);
          const remaining = this.#aircraftBombs.get(bomb.carrierId) ?? 0;
          const defaultTarget = FOREST_FIRE_SOURCES[Math.min(index, FOREST_FIRE_SOURCES.length - 1)];
          return {
            id: bomb.id,
            agentId: bomb.id,
            label: `Fire Bomb ${String(index + 1).padStart(2, "0")}`,
            role: "fire_suppression_bomb",
            status: remaining > 0 ? "mounted_ready" : "released",
            parentAgentId: bomb.carrierId,
            asmParentPath: `${bomb.carrierId}/${bomb.id}`,
            carrierAircraftId: bomb.carrierId,
            payloadType: "fire_suppression_bomb",
            payloadRemaining: remaining > 0 ? 1 : 0,
            position: carrierPosition,
            runtimeActions: remaining > 0
              ? [
                  {
                    keyword: "releaseFireSuppressionBomb",
                    actionKey: `${bomb.id}:releaseFireSuppressionBomb`,
                    name: "释放灭火弹",
                    dynamicKind: "payload",
                    source: "timeline-demo",
                    paramsSchema: {
                      vardefs: [
                        {
                          varKeyword: "TargetFireSourceId",
                          varType: "String",
                          varDefault: [defaultTarget.id],
                        },
                        {
                          varKeyword: "TargetLoc_lon",
                          varType: "Number",
                          varDefault: [defaultTarget.location.lon],
                        },
                        {
                          varKeyword: "TargetLoc_lat",
                          varType: "Number",
                          varDefault: [defaultTarget.location.lat],
                        },
                        {
                          varKeyword: "TargetLoc_hgt",
                          varType: "Number",
                          varDefault: [defaultTarget.location.alt],
                        },
                        {
                          varKeyword: "LaunchWpk",
                          varType: "String",
                          varDefault: [`bomb_route_${index + 1}`],
                        },
                      ],
                    },
                  },
                ]
              : [],
          };
        }),
      ],
      tracks: [],
      targets: FOREST_FIRE_SOURCES.filter((source) =>
        this.#detectedFireSourceIds.has(source.id),
      ).map((source) => {
        const appliedBombs = this.#fireBombsApplied.get(source.id) ?? 0;
        const remainingBombs = Math.max(0, source.requiredBombs - appliedBombs);
        return {
          id: source.id,
          targetId: source.id,
          type: "fire_source",
          status: remainingBombs > 0 ? "burning" : "suppressed",
          location: source.location,
          lon: source.location.lon,
          lat: source.location.lat,
          height: source.location.alt,
          detectedBy: "uav-01",
          confidence: source.id === "fire-source-001" ? 0.94 : 0.91,
          requiredBombs: source.requiredBombs,
          appliedBombs,
          remainingBombs,
          dropRadiusMeters: source.dropRadiusMeters,
        };
      }),
      formations: [],
      resourceState: [
        {
          source: "timeline-demo",
          status: "ready",
          airportId: FOREST_AIRPORT.id,
          aircraftCount: FIREFIGHTING_AIRCRAFT_IDS.length,
        },
        ...frame.aircraftStates.map((aircraft) => ({
          agentId: aircraft.id,
          source: FOREST_AIRPORT.id,
          status: (this.#aircraftBombs.get(aircraft.id) ?? 0) > 0 ? "ready" : "payload_depleted",
          payloadType: "fire_suppression_bomb",
          payloadRemaining: this.#aircraftBombs.get(aircraft.id) ?? 0,
        })),
      ],
      recentEvents: frame.events.map((event) => ({
        eventId: event.eventId,
        type: event.type,
        ...event.payload,
      })),
      commandAcks: this.#latestDispatchAcks,
      health: {
        gaeactor: "ready",
        envSocket: true,
        hubHttp: false,
      },
    });

    queueMicrotask(() => {
      for (const event of frame.events) {
        this.#emit(cloneEvent(event));
      }
    });

    return snapshot;
  }

  async dispatchBatch(
    input: BatchDispatchRequest,
  ): Promise<BatchDispatchResponse> {
    const response: BatchDispatchResponse = {
      recordSig: input.recordSig,
      tickId: input.tickId,
      results: input.commands.map((command) => {
        const result = this.#applyCommand(command);
        return {
          commandId: command.commandId,
          status: result.status,
          handledBy: "timeline-demo",
          policy: {
            allowed: result.status === "APPLIED",
            ruleId: result.ruleId,
          },
          errors: result.errors,
        };
      }),
    };

    this.#latestDispatchAcks = response.results.map((result, index) => {
      const command = input.commands[index];
      const payload =
        command?.payload && typeof command.payload === "object"
          ? command.payload as Record<string, unknown>
          : {};
      const params =
        payload.params && typeof payload.params === "object"
          ? payload.params as Record<string, unknown>
          : {};
      return {
        commandId: result.commandId,
        status: result.status,
        handledBy: result.handledBy,
        action: typeof payload.action === "string" ? payload.action : undefined,
        agentId: typeof payload.agent_id === "string" ? payload.agent_id : undefined,
        targetId:
          typeof params.TargetFireSourceId === "string"
            ? params.TargetFireSourceId
            : typeof params.targetId === "string"
              ? params.targetId
              : undefined,
        params,
      };
    });

    for (const result of response.results) {
      this.#emit({
        eventId: `evt_demo_ack_${result.commandId}`,
        type: "command_ack",
        recordSig: input.recordSig,
        tickId: input.tickId,
        simTime: input.tickId,
        source: { subsystem: "timeline-demo" },
        payload: {
          ...this.#latestDispatchAcks.find((ack) => ack.commandId === result.commandId),
        },
      });
    }

    return response;
  }

  #applyCommand(command: BatchDispatchRequest["commands"][number]): {
    status: string;
    ruleId: string;
    errors: Array<Record<string, unknown>>;
  } {
    const payload =
      command.payload && typeof command.payload === "object"
        ? command.payload as Record<string, unknown>
        : {};
    const params =
      payload.params && typeof payload.params === "object"
        ? payload.params as Record<string, unknown>
        : {};
    const action = typeof payload.action === "string" ? payload.action : undefined;
    if (action === "EXECUTE_FIRE_SUPPRESSION") {
      return {
        status: "REJECTED",
        ruleId: "forest-fire-suppression-legacy-rejected",
        errors: [{ message: "unsupported legacy fire suppression action" }],
      };
    }
    if (action !== "releaseFireSuppressionBomb") {
      return { status: "APPLIED", ruleId: "timeline-demo-pass-through", errors: [] };
    }

    const bombId = typeof payload.agent_id === "string" ? payload.agent_id : undefined;
    const bomb = FIRE_BOMB_DEFINITIONS.find((definition) => definition.id === bombId);
    const aircraftId = bomb?.carrierId;
    const targetId =
      typeof params.TargetFireSourceId === "string"
        ? params.TargetFireSourceId
        : typeof params.targetId === "string"
          ? params.targetId
          : undefined;
    const fireSource = FOREST_FIRE_SOURCES.find((source) => source.id === targetId);
    const explicitLocation =
      normalizePosition(params.Location) ??
      normalizePosition(params.location) ??
      normalizePosition(params.dropLocation);
    const dropLocation =
      explicitLocation ??
      (
        Number.isFinite(Number(params.TargetLoc_lon)) &&
          Number.isFinite(Number(params.TargetLoc_lat))
          ? {
              lon: Number(params.TargetLoc_lon),
              lat: Number(params.TargetLoc_lat),
              alt: Number(params.TargetLoc_hgt ?? 0),
            }
          : undefined
      );
    const dropRadiusMeters = Number(
      params.dropRadiusMeters ??
        params.releaseRadiusMeters ??
        fireSource?.dropRadiusMeters,
    );
    const errors: Array<Record<string, unknown>> = [];

    if (!bombId || !bomb) {
      errors.push({ message: "unknown fire suppression bomb", bombId });
    }
    if (!aircraftId || !FIREFIGHTING_AIRCRAFT_IDS.includes(aircraftId)) {
      errors.push({ message: "unknown carrier aircraft", aircraftId });
    }
    if (!fireSource) {
      errors.push({ message: "unknown fire source", targetId });
    }
    if (!dropLocation) {
      errors.push({ message: "missing dropLocation" });
    }
    if (!Number.isFinite(dropRadiusMeters) || dropRadiusMeters > 100) {
      errors.push({ message: "dropRadiusMeters must be present and <= 100", dropRadiusMeters });
    }
    if (aircraftId && (this.#aircraftBombs.get(aircraftId) ?? 0) <= 0) {
      errors.push({ message: "carrier has no fire suppression bomb remaining", aircraftId });
    }
    if (fireSource && (this.#fireBombsApplied.get(fireSource.id) ?? 0) >= fireSource.requiredBombs) {
      errors.push({ message: "fire source already has required bombs", targetId: fireSource.id });
    }
    if (fireSource && dropLocation) {
      const distance = distanceMeters(dropLocation, fireSource.location);
      if (distance > fireSource.dropRadiusMeters) {
        errors.push({
          message: "dropLocation outside allowed fire-source radius",
          targetId: fireSource.id,
          distanceMeters: Math.round(distance * 10) / 10,
          maxMeters: fireSource.dropRadiusMeters,
        });
      }
    }
    if (fireSource && aircraftId) {
      const aircraftPosition = this.#latestAircraftPositions.get(aircraftId);
      if (!aircraftPosition) {
        errors.push({ message: "carrier aircraft position unavailable", aircraftId });
      } else {
        const distance = distanceMeters(aircraftPosition, fireSource.location);
        if (distance > fireSource.dropRadiusMeters) {
          errors.push({
            message: "carrier aircraft outside allowed fire-source radius",
            aircraftId,
            targetId: fireSource.id,
            distanceMeters: Math.round(distance * 10) / 10,
            maxMeters: fireSource.dropRadiusMeters,
          });
        }
      }
    }

    if (errors.length > 0 || !aircraftId || !fireSource) {
      return { status: "REJECTED", ruleId: "forest-fire-suppression", errors };
    }

    this.#aircraftBombs.set(aircraftId, (this.#aircraftBombs.get(aircraftId) ?? 1) - 1);
    this.#fireBombsApplied.set(
      fireSource.id,
      (this.#fireBombsApplied.get(fireSource.id) ?? 0) + 1,
    );
    return { status: "APPLIED", ruleId: "forest-fire-suppression", errors: [] };
  }

  async auditTick(input: AuditTickRequest): Promise<Record<string, unknown>> {
    this.#auditTrail.push(input);
    return {
      status: "stored",
      tickId: input.tickId,
      auditCount: this.#auditTrail.length,
    };
  }

  subscribeEvents(options: {
    recordSig: string;
    onEvent: (event: RuntimeEvent) => void;
    onError?: (error: Error) => void;
  }) {
    if (options.recordSig !== this.#recordSig) {
      throw new Error(`unknown recordSig for timeline demo: ${options.recordSig}`);
    }

    this.#subscribers.add(options.onEvent);
    return {
      close: () => {
        this.#subscribers.delete(options.onEvent);
      },
    };
  }

  #emit(event: RuntimeEvent) {
    for (const subscriber of this.#subscribers) {
      subscriber(event);
    }
  }
}
